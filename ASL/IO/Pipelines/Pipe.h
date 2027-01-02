#pragma once

// ============================================================================
//  ASL/IO/Pipelines/Pipe.h
//  管道式读写缓冲（对应 System.IO.Pipelines）
//
//  它解决什么问题
//  --------------------------------------------------------------------------
//  在网络 / 文件解析里，"读多少"与"处理多少"往往不是一回事：一次 Read 可能
//  读到半个消息，也可能读到三个消息。Pipe 把两者解耦：
//      写端 Append → Flush；读端 ReadAsync → 处理 → AdvanceTo(consumed)
//  读端没消费的数据留在缓冲里，下次继续；写端超过 PauseWriterThreshold 时
//  FlushAsync 会阻塞（回压），避免生产者把内存打爆。
//
//  与 .NET 的差异（明确说明）
//  --------------------------------------------------------------------------
//  * ReadOnlySequence 在这里是"一段连续内存"，不是多段链表：实现简单、
//    切分零拷贝；跨段拼接的场景请用 ToArray()；
//  * 同一时刻只允许一个未完成的 ReadAsync（.NET 允许排队）；
//  * FlushAsync 的回压是同步等待（内部用条件变量），返回值仍是已完成的 Task；
//  * 所有权：Pipe 唯一持有状态（unique_ptr），读写端与流适配器只持非拥有指针，
//    因此它们都必须比 Pipe 活得短——这正好对应"管道是一个作用域内资源"。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Delegate.h"
#include "../../Core/Types.h"
#include "../../Memory/Pointer.h"
#include "../../Runtime/Exceptions.h"
#include "../../Threading/CancellationToken.h"
#include "../../Threading/Task.h"
#include "../../Threading/TaskExtensions.h"
#include "../Stream.h"

#include <condition_variable>
#include <cstring>
#include <memory>
#include <mutex>
#include <thread>

namespace ASL::IO::Pipelines
{
    // ========================================================================
    //  SequencePosition
    // ========================================================================
    /// <summary>类型 <c>SequencePosition</c>：职责与用法见下列公开成员。</summary>
    struct SequencePosition
    {
        /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
        SizeType Value;

        /// <summary>提供 <c>SequencePosition</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SequencePosition() noexcept
            : Value(0)
        {}

        /// <summary>提供 <c>SequencePosition</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SequencePosition(SizeType value) noexcept
            : Value(value)
        {}
    };

    // ========================================================================
    //  ReadOnlySequence —— 一段只读的连续字节
    // ========================================================================
    /// <summary>类型 <c>ReadOnlySequence</c>：职责与用法见下列公开成员。</summary>
    class ReadOnlySequence
    {
    private:
        /// <summary>保存 <c>data</c> 的状态；类型与取值范围见声明。</summary>
        const Byte* data;
        /// <summary>保存 <c>length</c> 的状态；类型与取值范围见声明。</summary>
        SizeType length;

    public:
        /// <summary>执行 <c>ReadOnlySequence</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ReadOnlySequence() noexcept
            : data(nullptr)
            , length(0)
        {}

        /// <summary>执行 <c>ReadOnlySequence</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <param name="size">大小（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ReadOnlySequence(const Byte* pointer, SizeType size) noexcept
            : data(pointer)
            , length(size)
        {}

        /// <summary>提供 <c>Data</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Byte* Data() const noexcept
        {
            return data;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return length;
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return length == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Byte operator[](SizeType index) const noexcept
        {
            return data[index];
        }

        /// <summary>获取 <c>GetPosition</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SequencePosition GetPosition(SizeType offset) const noexcept
        {
            return SequencePosition(offset);
        }

        /// <summary>提供 <c>Slice</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReadOnlySequence Slice(SizeType offset, SizeType count) const noexcept
        {
            if (offset > length)
            {
                return ReadOnlySequence();
            }
            SizeType available = length - offset;
            SizeType actual = count < available ? count : available;
            return ReadOnlySequence(data + offset, actual);
        }

        /// <summary>提供 <c>ToArray</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Collections::List<Byte> ToArray() const
        {
            Collections::List<Byte> result;
            if (length > 0)
            {
                result.PushRange(data, length);
            }
            return result;
        }
    };

    // ========================================================================
    //  ReadResult / FlushResult
    // ========================================================================
    /// <summary>类型 <c>ReadResult</c>：职责与用法见下列公开成员。</summary>
    struct ReadResult
    {
        /// <summary>保存 <c>Buffer</c> 的状态；类型与取值范围见声明。</summary>
        ReadOnlySequence Buffer;
        /// <summary>保存 <c>IsCanceled</c> 的状态；类型与取值范围见声明。</summary>
        bool IsCanceled;
        /// <summary>保存 <c>IsCompleted</c> 的状态；类型与取值范围见声明。</summary>
        bool IsCompleted;

        /// <summary>执行 <c>ReadResult</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ReadResult() noexcept
            : IsCanceled(false)
            , IsCompleted(false)
        {}

        /// <summary>执行 <c>ReadResult</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="canceled">其类型与用途由方法签名决定。</param>
        /// <param name="completed">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ReadResult(ReadOnlySequence buffer, bool canceled, bool completed) noexcept
            : Buffer(buffer)
            , IsCanceled(canceled)
            , IsCompleted(completed)
        {}
    };

    /// <summary>类型 <c>FlushResult</c>：职责与用法见下列公开成员。</summary>
    struct FlushResult
    {
        /// <summary>保存 <c>IsCanceled</c> 的状态；类型与取值范围见声明。</summary>
        bool IsCanceled;
        /// <summary>保存 <c>IsCompleted</c> 的状态；类型与取值范围见声明。</summary>
        bool IsCompleted;

        /// <summary>提供 <c>FlushResult</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FlushResult() noexcept
            : IsCanceled(false)
            , IsCompleted(false)
        {}

        /// <summary>提供 <c>FlushResult</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="canceled">其类型与用途由方法签名决定。</param>
        /// <param name="completed">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FlushResult(bool canceled, bool completed) noexcept
            : IsCanceled(canceled)
            , IsCompleted(completed)
        {}
    };

    // ========================================================================
    //  PipeOptions
    // ========================================================================
    /// <summary>类型 <c>PipeOptions</c>：职责与用法见下列公开成员。</summary>
    class PipeOptions
    {
    public:
        SizeType PauseWriterThreshold;    ///< 缓冲超过此值时写端阻塞
        SizeType ResumeWriterThreshold;   ///< 缓冲降到此值以下时唤醒写端

        /// <summary>提供 <c>PipeOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PipeOptions() noexcept
            : PauseWriterThreshold(64 * 1024)
            , ResumeWriterThreshold(32 * 1024)
        {}

        /// <summary>提供 <c>PipeOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pauseThreshold">其类型与用途由方法签名决定。</param>
        /// <param name="resumeThreshold">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PipeOptions(SizeType pauseThreshold, SizeType resumeThreshold) noexcept
            : PauseWriterThreshold(pauseThreshold)
            , ResumeWriterThreshold(resumeThreshold)
        {}
    };

    namespace Implementation
    {
        /// <summary>管道状态：由 Pipe 唯一持有，读写两端只持指针</summary>
        struct PipeState
        {
            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            mutable std::mutex mutex;
            /// <summary>保存 <c>dataAvailable</c> 的状态；类型与取值范围见声明。</summary>
            std::condition_variable dataAvailable;
            /// <summary>保存 <c>spaceAvailable</c> 的状态；类型与取值范围见声明。</summary>
            std::condition_variable spaceAvailable;
            /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> buffer;
            /// <summary>保存 <c>consumedOffset</c> 的状态；类型与取值范围见声明。</summary>
            SizeType consumedOffset;
            /// <summary>保存 <c>options</c> 的状态；类型与取值范围见声明。</summary>
            PipeOptions options;
            /// <summary>保存 <c>readerCompleted</c> 的状态；类型与取值范围见声明。</summary>
            bool readerCompleted;
            /// <summary>保存 <c>writerCompleted</c> 的状态；类型与取值范围见声明。</summary>
            bool writerCompleted;
            /// <summary>保存 <c>readCanceled</c> 的状态；类型与取值范围见声明。</summary>
            bool readCanceled;
            /// <summary>保存 <c>flushCanceled</c> 的状态；类型与取值范围见声明。</summary>
            bool flushCanceled;
            /// <summary>保存 <c>pendingReads</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Threading::TaskCompletionSource<ReadResult>> pendingReads;

            /// <summary>提供 <c>PipeState</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="pipeOptions">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit PipeState(const PipeOptions& pipeOptions)
                : consumedOffset(0)
                , options(pipeOptions)
                , readerCompleted(false)
                , writerCompleted(false)
                , readCanceled(false)
                , flushCanceled(false)
            {}

            /// <summary>提供 <c>Available</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] SizeType Available() const noexcept
            {
                return buffer.Count() - consumedOffset;
            }

            /// <summary>当前可读的一段连续内存（只读）</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] ReadOnlySequence AvailableSequence() const noexcept
            {
                const Byte* base = buffer.Data();
                if (base != nullptr)
                {
                    base += consumedOffset;
                }
                return ReadOnlySequence(base, Available());
            }

            /// <summary>把所有挂起的读端唤醒；真正的完成动作推到锁外执行，避免重入死锁</summary>
            void CompletePendingReadsLocked(bool canceled,
                                            Collections::List<Delegate<void()>>& deferred)
            {
                while (!pendingReads.IsEmpty())
                {
                    Threading::TaskCompletionSource<ReadResult> waiter = pendingReads[0];
                    pendingReads.Erase(pendingReads.Begin());
                    ReadResult result(AvailableSequence(), canceled, writerCompleted);
                    deferred.PushBack([waiter, result]() mutable { waiter.TrySetResult(result); });
                }
            }

            /// <summary>提供 <c>Compact</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Compact()
            {
                if (consumedOffset == 0)
                {
                    return;
                }
                if (consumedOffset >= buffer.Count())
                {
                    buffer.Clear();
                    consumedOffset = 0;
                    return;
                }
                // 消费过半才搬移，避免每次 Advance 都 O(n)
                if (consumedOffset * 2 >= buffer.Count())
                {
                    std::memmove(buffer.Data(), buffer.Data() + consumedOffset,
                                 buffer.Count() - consumedOffset);
                    buffer.Resize(buffer.Count() - consumedOffset);
                    consumedOffset = 0;
                }
            }
        };
        /// <summary>统一在锁外执行延迟完成的动作</summary>
        inline void RunDeferred(Collections::List<Delegate<void()>>& deferred) noexcept
        {
            for (SizeType i = 0; i < deferred.Count(); ++i)
            {
                deferred[i]();
            }
            deferred.Clear();
        }
    }  // namespace Implementation

    class PipeReader;
    class PipeWriter;
    class PipeReadStream;
    class PipeWriteStream;

    // ========================================================================
    //  PipeReader
    // ========================================================================
    /// <summary>类型 <c>PipeReader</c>：职责与用法见下列公开成员。</summary>
    class PipeReader
    {
    private:
        Implementation::PipeState* state;   // 非拥有：由 Pipe 唯一持有

        friend class Pipe;

        /// <summary>提供 <c>PipeReader</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pipeState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PipeReader(Implementation::PipeState* pipeState) noexcept
            : state(pipeState)
        {}

        /// <summary>提供 <c>AvailableSequenceLocked</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReadOnlySequence AvailableSequenceLocked() const noexcept
        {
            const Byte* base = state->buffer.Data();
            if (base != nullptr)
            {
                base += state->consumedOffset;
            }
            return ReadOnlySequence(base, state->Available());
        }

        /// <summary>构造并返回 <c>BuildResultLocked</c> 描述的新实例或结果。</summary>
        /// <param name="canceled">其类型与用途由方法签名决定。</param>
        /// <param name="completed">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReadResult BuildResultLocked(bool canceled, bool completed) const
        {
            return ReadResult(AvailableSequenceLocked(), canceled, completed);
        }

    public:
        /// <summary>读取：有数据立即完成；无数据则挂起，直到写端写入、完成或取消</summary>
        [[nodiscard]] Threading::Task<ReadResult> ReadAsync(
            Threading::CancellationToken token = Threading::CancellationToken())
        {
            Threading::TaskCompletionSource<ReadResult> source;
            std::unique_lock<std::mutex> lock(state->mutex);

            if (token.IsCancellationRequested())
            {
                ReadResult result = BuildResultLocked(true, state->writerCompleted);
                lock.unlock();
                source.TrySetResult(result);
                return source.GetTask();
            }
            if (state->readCanceled)
            {
                state->readCanceled = false;
                ReadResult result = BuildResultLocked(true, state->writerCompleted);
                lock.unlock();
                source.TrySetResult(result);
                return source.GetTask();
            }
            if (state->Available() > 0 || state->writerCompleted || state->readerCompleted)
            {
                ReadResult result = BuildResultLocked(false, state->writerCompleted);
                lock.unlock();
                source.TrySetResult(result);
                return source.GetTask();
            }

            // 没有数据：登记待完成读取，由写端 Flush / Complete 或取消推进。
            // 不创建线程，也就没有"任务比管道活得久"的生命周期问题。
            state->pendingReads.PushBack(source);
            lock.unlock();

            if (token.CanBeCanceled())
            {
                // 取消回调把该等待者标记为已取消；真正的结果交给下一次读
                Threading::TaskCompletionSource<ReadResult> captured = source;
                token.Register([captured]() mutable
                {
                    ReadResult canceledResult;
                    canceledResult.IsCanceled = true;
                    captured.TrySetResult(canceledResult);
                });
            }

            return source.GetTask();
        }

        /// <summary>同步读取，等价于 ReadAsync(...).Result()（不推荐在高并发路径使用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReadResult Read()
        {
            return ReadAsync().Result();
        }

        /// <summary>告诉 Pipe 已消费的字节数（相对当前缓冲起点）</summary>
        /// <param name="consumed">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AdvanceTo(SequencePosition consumed)
        {
            AdvanceTo(consumed, consumed);
        }

        /// <summary>函数 <c>AdvanceTo</c>：按参数完成对应操作。</summary>
        /// <param name="consumed">输入参数 <c>consumed</c>。</param>
        /// <param name="arg2">输入参数 <c>SequencePosition  examined</c>。</param>
        /// <returns>操作结果。</returns>
        void AdvanceTo(SequencePosition consumed, SequencePosition /*examined*/)
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            SizeType offset = consumed.Value;
            SizeType available = state->Available();
            if (offset > available)
            {
                offset = available;
            }
            state->consumedOffset += offset;
            state->Compact();
            state->spaceAvailable.notify_all();
        }

        /// <summary>取消挂起的读取（挂起中的读端与下一次 ReadAsync 都看到 IsCanceled = true）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CancelPendingRead()
        {
            Collections::List<Delegate<void()>> deferred;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->readCanceled = true;
                state->CompletePendingReadsLocked(true, deferred);
            }
            state->dataAvailable.notify_all();
            Implementation::RunDeferred(deferred);
        }

        /// <summary>读端完成：写端后续 FlushAsync 会看到 IsCompleted</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Complete()
        {
            Collections::List<Delegate<void()>> deferred;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->readerCompleted = true;
                state->CompletePendingReadsLocked(false, deferred);
            }
            state->dataAvailable.notify_all();
            state->spaceAvailable.notify_all();
            Implementation::RunDeferred(deferred);
        }

        /// <summary>适配成 Stream（只读）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] PipeReadStream AsStream();
    };

    // ========================================================================
    //  PipeWriter
    // ========================================================================
    /// <summary>类型 <c>PipeWriter</c>：职责与用法见下列公开成员。</summary>
    class PipeWriter
    {
    private:
        Implementation::PipeState* state;   // 非拥有：由 Pipe 唯一持有

        friend class Pipe;

        /// <summary>提供 <c>PipeWriter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pipeState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PipeWriter(Implementation::PipeState* pipeState) noexcept
            : state(pipeState)
        {}

    public:
        /// <summary>追加数据到缓冲（不唤醒读端，FlushAsync 才唤醒）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(const Byte* data, SizeType length)
        {
            if (data == nullptr || length == 0)
            {
                return;
            }
            std::lock_guard<std::mutex> lock(state->mutex);
            if (state->writerCompleted)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Pipe writer already completed");
            }
            state->buffer.PushRange(data, length);
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(const Collections::List<Byte>& data)
        {
            Write(data.Data(), data.Count());
        }

        /// <summary>刷新：数据对读端可见；缓冲超过 PauseWriterThreshold 时阻塞到降下来</summary>
        [[nodiscard]] Threading::Task<FlushResult> FlushAsync(
            Threading::CancellationToken token = Threading::CancellationToken())
        {
            std::unique_lock<std::mutex> lock(state->mutex);
            state->dataAvailable.notify_all();

            // 数据已经可见：先唤醒挂起的读端（必须在回压等待之前，
            // 否则"写端等空间 / 读端等数据"会互相卡死）
            Collections::List<Delegate<void()>> deferred;
            state->CompletePendingReadsLocked(false, deferred);

            if (state->options.PauseWriterThreshold > 0 &&
                state->Available() >= state->options.PauseWriterThreshold)
            {
                lock.unlock();
                Implementation::RunDeferred(deferred);
                lock.lock();
                state->spaceAvailable.wait(lock, [this, &token]()
                {
                    return state->Available() <= state->options.ResumeWriterThreshold ||
                           state->readerCompleted || token.IsCancellationRequested();
                });
            }
            else
            {
                lock.unlock();
                Implementation::RunDeferred(deferred);
                lock.lock();
            }

            bool canceled = state->flushCanceled || token.IsCancellationRequested();
            state->flushCanceled = false;
            FlushResult result(canceled, state->readerCompleted);
            lock.unlock();

            Threading::TaskCompletionSource<FlushResult> source;
            source.TrySetResult(result);
            return source.GetTask();
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] FlushResult Flush()
        {
            return FlushAsync().Result();
        }

        /// <summary>提供 <c>CancelPendingFlush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void CancelPendingFlush()
        {
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->flushCanceled = true;
            }
            state->spaceAvailable.notify_all();
        }

        /// <summary>写端完成：读端读空后收到 IsCompleted</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Complete()
        {
            Collections::List<Delegate<void()>> deferred;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->writerCompleted = true;
                state->CompletePendingReadsLocked(false, deferred);
            }
            state->dataAvailable.notify_all();
            state->spaceAvailable.notify_all();
            Implementation::RunDeferred(deferred);
        }

        /// <summary>适配成 Stream（只写）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] PipeWriteStream AsStream();
    };

    // ========================================================================
    //  Pipe
    // ========================================================================
    /// <summary>类型 <c>Pipe</c>：职责与用法见下列公开成员。</summary>
    class Pipe
    {
    private:
        // 状态唯一持有：Pipe 移动后读写端持有的指针仍然有效
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        Memory::UniquePointer<Implementation::PipeState> state;
        /// <summary>保存 <c>reader</c> 的状态；类型与取值范围见声明。</summary>
        PipeReader reader;
        /// <summary>保存 <c>writer</c> 的状态；类型与取值范围见声明。</summary>
        PipeWriter writer;

    public:
        /// <summary>提供 <c>Pipe</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="options">可选项；默认值表示采用实现推荐的默认行为。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Pipe(const PipeOptions& options = PipeOptions())
            : state(Memory::MakeUnique<Implementation::PipeState>(options))
            , reader(state.Get())
            , writer(state.Get())
        {}

        // 管道是独占资源：只可移动，不可复制
        /// <summary>构造 <c>Pipe</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Pipe&amp;</c>。</param>
        Pipe(const Pipe&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Pipe& operator=(const Pipe&) = delete;
        /// <summary>构造 <c>Pipe</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Pipe&amp;&amp;</c>。</param>
        Pipe(Pipe&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Pipe& operator=(Pipe&&) noexcept = default;

        /// <summary>提供 <c>Reader</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] PipeReader& Reader() noexcept
        {
            return reader;
        }

        /// <summary>提供 <c>Writer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] PipeWriter& Writer() noexcept
        {
            return writer;
        }

        /// <summary>重置缓冲（两端都完成后调用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset();

        /// <summary>提供 <c>BufferedBytes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType BufferedBytes() const
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            return state->Available();
        }
    };

    // ========================================================================
    //  Stream 适配器
    // ========================================================================
    /// <summary>类型 <c>PipeReadStream</c>：职责与用法见下列公开成员。</summary>
    class PipeReadStream final : public Stream
    {
    private:
        Implementation::PipeState* state;   // 非拥有：由 Pipe 唯一持有

    public:
        /// <summary>提供 <c>PipeReadStream</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pipeState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PipeReadStream(Implementation::PipeState* pipeState) noexcept
            : state(pipeState)
        {}

        /// <summary>判断当前对象能否执行 <c>CanRead</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return true;
        }

        /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return false;
        }

        /// <summary>判断当前对象能否执行 <c>CanSeek</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return false;
        }

        /// <summary>提供 <c>Position</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Position() const override
        {
            return -1;
        }

        /// <summary>函数 <c>SetPosition</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  position</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool SetPosition(Int64 /*position*/) override
        {
            return false;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Length() const override
        {
            return -1;
        }

        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) override
        {
            std::unique_lock<std::mutex> lock(state->mutex);
            state->dataAvailable.wait(lock, [this]()
            {
                return state->Available() > 0 || state->writerCompleted || state->readerCompleted;
            });
            if (state->Available() == 0)
            {
                return StreamEnd;
            }
            SizeType count = state->Available() < capacity ? state->Available() : capacity;
            std::memcpy(buffer, state->buffer.Data() + state->consumedOffset, count);
            state->consumedOffset += count;
            state->Compact();
            state->spaceAvailable.notify_all();
            return static_cast<Int64>(count);
        }

        /// <summary>函数 <c>Write</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const void*  buffer</c>。</param>
        /// <param name="arg2">输入参数 <c>SizeType  length</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int64 Write(const void* /*buffer*/, SizeType /*length*/) override
        {
            return StreamError;
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Flush() override
        {
            return true;
        }

        /// <summary>函数 <c>Seek</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  offset</c>。</param>
        /// <param name="arg2">输入参数 <c>int  origin</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int64 Seek(Int64 /*offset*/, int /*origin*/) override
        {
            return StreamError;
        }
    };

    /// <summary>类型 <c>PipeWriteStream</c>：职责与用法见下列公开成员。</summary>
    class PipeWriteStream final : public Stream
    {
    private:
        Implementation::PipeState* state;   // 非拥有：由 Pipe 唯一持有

    public:
        /// <summary>提供 <c>PipeWriteStream</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pipeState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PipeWriteStream(Implementation::PipeState* pipeState) noexcept
            : state(pipeState)
        {}

        /// <summary>判断当前对象能否执行 <c>CanRead</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return false;
        }

        /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return true;
        }

        /// <summary>判断当前对象能否执行 <c>CanSeek</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return false;
        }

        /// <summary>提供 <c>Position</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Position() const override
        {
            return -1;
        }

        /// <summary>函数 <c>SetPosition</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  position</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool SetPosition(Int64 /*position*/) override
        {
            return false;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Length() const override
        {
            return -1;
        }

        /// <summary>函数 <c>Read</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>void*  buffer</c>。</param>
        /// <param name="arg2">输入参数 <c>SizeType  capacity</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int64 Read(void* /*buffer*/, SizeType /*capacity*/) override
        {
            return StreamError;
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->buffer.PushRange(static_cast<const Byte*>(buffer), length);
            }
            state->dataAvailable.notify_all();
            return static_cast<Int64>(length);
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Flush() override
        {
            std::unique_lock<std::mutex> lock(state->mutex);
            if (state->options.PauseWriterThreshold > 0 &&
                state->Available() >= state->options.PauseWriterThreshold)
            {
                state->spaceAvailable.wait(lock, [this]()
                {
                    return state->Available() <= state->options.ResumeWriterThreshold ||
                           state->readerCompleted;
                });
            }
            return true;
        }

        /// <summary>函数 <c>Seek</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  offset</c>。</param>
        /// <param name="arg2">输入参数 <c>int  origin</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int64 Seek(Int64 /*offset*/, int /*origin*/) override
        {
            return StreamError;
        }
    };

    // ========================================================================
    //  内联实现：把两端与 Pipe 连起来
    // ========================================================================
    /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void Pipe::Reset()
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        state->buffer.Clear();
        state->consumedOffset = 0;
        state->readerCompleted = false;
        state->writerCompleted = false;
        state->readCanceled = false;
        state->flushCanceled = false;
        state->pendingReads.Clear();
    }

    /// <summary>函数 <c>AsStream</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline PipeReadStream PipeReader::AsStream()
    {
        return PipeReadStream(state);
    }

    /// <summary>函数 <c>AsStream</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline PipeWriteStream PipeWriter::AsStream()
    {
        return PipeWriteStream(state);
    }
}  // namespace ASL::IO::Pipelines
