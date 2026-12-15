#pragma once

// ============================================================================
//  ASL/Buffers/ArrayBufferWriter.h
//  基于数组的可增长写入缓冲（对应 System.Buffers.ArrayBufferWriter<T>）
//
//  与 ArrayPoolBufferWriter 的区别
//  --------------------------------------------------------------------------
//  * ArrayPoolBufferWriter 从共享池租块、扩容时把旧块还回池里——适合
//    "写一段就丢掉"的高频场景（序列化单条消息之类）；
//  * ArrayBufferWriter 自己持有一块数组，扩容就换一块更大的、旧块直接释放。
//    适合"这块缓冲要长期留着、反复 Clear 复用"的场景：Clear 只把写入位置归零，
//    容量原样保留，下一次写入不再分配。
//
//  两者的公开接口刻意保持一致（GetSpan / Advance / Write / WrittenSpan），
//  因此可以在不改调用代码的前提下互换。
//
//  用法
//  --------------------------------------------------------------------------
//      Buffers::ArrayBufferWriter<Byte> writer(64);
//      auto span = writer.GetSpan(4);
//      std::memcpy(span.Data(), "abcd", 4);
//      writer.Advance(4);
//
//      writer.Clear();                 // 保留容量，written = 0
//      writer.Write(Collections::Span<const Byte>(data, count));
//      auto written = writer.WrittenSpan();
//
//  分配器
//  --------------------------------------------------------------------------
//  第二个模板参数决定底层数组怎么来，默认 Memory::DefaultAllocator<T>：
//
//      ArrayBufferWriter<Byte>                      系统分配
//      ArrayBufferWriter<Byte, ArenaAllocator<Byte>> 从调用方的 arena 拿
//
//  元素类型必须是可平凡搬迁的（Byte / char / wchar_t 之类）：扩容按字节搬，
//  不做逐个构造 / 析构。要存有生命周期的对象请用 Collections::List。
// ============================================================================

#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "../Runtime/Exceptions.h"

#include <cstdio>
#include <cstring>

namespace ASL::Buffers
{
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>ArrayBufferWriter</c>：职责与用法见下列公开成员。</summary>
    class ArrayBufferWriter
    {
        static_assert(std::is_trivially_copyable<T>::value,
                      "ArrayBufferWriter 按字节扩容，元素类型必须可平凡拷贝");

    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType = T;
        /// <summary>别名 <c>AllocatorType</c>：等价于声明中的目标类型。</summary>
        using AllocatorType = Allocator;

        /// <summary>未指定初始容量时的默认值（与 .NET 一致）</summary>
        static constexpr SizeType DefaultInitialCapacity = 256;

    private:
        /// <summary>保存 <c>storage</c> 的状态；类型与取值范围见声明。</summary>
        Memory::ArrayOwner<T, Allocator> storage;
        /// <summary>保存 <c>written</c> 的状态；类型与取值范围见声明。</summary>
        SizeType written = 0;

        /// <summary>提供 <c>EnsureCapacity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="required">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureCapacity(SizeType required)
        {
            if (required <= storage.Count())
            {
                return;
            }

            SizeType newCapacity = storage.Count() == 0 ? DefaultInitialCapacity : storage.Count();
            while (newCapacity < required)
            {
                // 翻倍；同时对半起步的极小容量给个下限，避免 1,2,4,8… 反复搬
                newCapacity = newCapacity < 8 ? newCapacity * 2 : newCapacity + newCapacity / 2;
            }

            Memory::ArrayOwner<T, Allocator> replacement(newCapacity);
            if (!replacement)
            {
                char message[128] = {};
                std::snprintf(message, sizeof(message),
                              "ArrayBufferWriter: failed to allocate %llu elements.",
                              static_cast<unsigned long long>(newCapacity));
                Runtime::ThrowHelper::Throw<Runtime::OutOfMemoryException>(String(message));
            }
            if (written > 0)
            {
                std::memcpy(replacement.Data(), storage.Data(), written * sizeof(T));
            }
            storage = std::move(replacement);
        }

    public:
        /// <summary>提供 <c>ArrayBufferWriter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArrayBufferWriter()
            : storage(DefaultInitialCapacity)
        {}

        /// <summary>提供 <c>ArrayBufferWriter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArrayBufferWriter(SizeType initialCapacity)
            : storage(initialCapacity == 0 ? DefaultInitialCapacity : initialCapacity)
        {}

        /// <summary>构造 <c>ArrayBufferWriter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ArrayBufferWriter&amp;</c>。</param>
        ArrayBufferWriter(const ArrayBufferWriter&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ArrayBufferWriter& operator=(const ArrayBufferWriter&) = delete;

        /// <summary>构造 <c>ArrayBufferWriter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>ArrayBufferWriter&amp;&amp;</c>。</param>
        ArrayBufferWriter(ArrayBufferWriter&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ArrayBufferWriter& operator=(ArrayBufferWriter&&) noexcept = default;

        // --------------------------------------------------------------------
        //  写入
        // --------------------------------------------------------------------

        /// <summary>拿一段至少 sizeHint 个元素的可写区域（超出末尾的部分不算已写入）</summary>
        /// <param name="sizeHint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::Span<T> GetSpan(SizeType sizeHint = 1)
        {
            EnsureCapacity(written + sizeHint);
            return Collections::Span<T>(storage.Data() + written, storage.Count() - written);
        }

        /// <summary>提交已写入的元素个数</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Advance(SizeType count)
        {
            if (count > storage.Count() - written)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(
                    String("ArrayBufferWriter: Advance() goes past the end of the buffer."));
            }
            written += count;
        }

        /// <summary>直接写一段（GetSpan + memcpy + Advance 的合并版）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(Collections::Span<const T> data)
        {
            if (data.IsEmpty())
            {
                return;
            }
            EnsureCapacity(written + data.Count());
            std::memcpy(storage.Data() + written, data.Data(), data.Count() * sizeof(T));
            written += data.Count();
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(T value)
        {
            EnsureCapacity(written + 1);
            storage.Data()[written] = value;
            ++written;
        }

        // --------------------------------------------------------------------
        //  查询
        // --------------------------------------------------------------------
        /// <summary>提供 <c>WrittenCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType WrittenCount() const noexcept
        {
            return written;
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return storage.Count();
        }

        /// <summary>提供 <c>FreeCapacity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType FreeCapacity() const noexcept
        {
            return storage.Count() - written;
        }

        /// <summary>已写入内容（不拷贝）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::Span<const T> WrittenSpan() const noexcept
        {
            return Collections::Span<const T>(storage.Data(), written);
        }

        /// <summary>提供 <c>Data</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Data() noexcept
        {
            return storage.Data();
        }

        /// <summary>提供 <c>Data</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* Data() const noexcept
        {
            return storage.Data();
        }

        // --------------------------------------------------------------------
        //  复位
        // --------------------------------------------------------------------

        /// <summary>只把写入位置归零，容量保留（下一次写入不再分配）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            written = 0;
        }

        /// <summary>释放底层数组；newCapacity &gt; 0 时同时申请一块新数组</summary>
        /// <param name="newCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset(SizeType newCapacity = 0)
        {
            written = 0;
            storage.Reset(newCapacity);
        }

        /// <summary>把容量收缩到恰好等于已写入长度（省内存；之后一次写入就可能要扩容）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TrimExcess()
        {
            if (written == storage.Count())
            {
                return;
            }
            if (written == 0)
            {
                storage.Reset();
                return;
            }
            Memory::ArrayOwner<T, Allocator> replacement(written);
            if (!replacement)
            {
                return;   // 收缩失败不影响正确性，保留原数组
            }
            std::memcpy(replacement.Data(), storage.Data(), written * sizeof(T));
            storage = std::move(replacement);
        }
    };
}  // namespace ASL::Buffers
