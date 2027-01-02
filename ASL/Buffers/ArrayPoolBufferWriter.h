#pragma once

// ============================================================================
//  ASL/Buffers/ArrayPoolBufferWriter.h
//  基于池的可增长写入缓冲
//
//  用法
//  --------------------------------------------------------------------------
//  与 .NET 的 IBufferWriter<byte> 使用方式相同：先 GetSpan 拿一段可写区域，
//  写完 Advance(n) 提交：
//
//      Buffers::ArrayPoolBufferWriter<Byte> writer;
//      auto span = writer.GetSpan(4);
//      std::memcpy(span.Data(), "abcd", 4);
//      writer.Advance(4);
//      auto written = writer.WrittenSpan();
//
//  扩容策略：容量翻倍并从 ArrayPool 租新块，旧块立即归还；
//  析构时自动归还可写缓冲，调用方不需要手动释放。
//
//  分配器
//  --------------------------------------------------------------------------
//  第二个模板参数透传给 ArrayPool，默认 Memory::DefaultAllocator<T>：
//
//      ArrayPoolBufferWriter<Byte>                       默认（共享池 + 系统分配）
//      ArrayPoolBufferWriter<Byte, MyAllocator<Byte>>    自定义分配器
//      ArrayPoolBufferWriter<Byte> writer(customPool);   指定一个池实例
//
//  注意：扩容时按字节搬迁，因此 T 必须是可平凡拷贝的类型（Byte / Char 之类）。
//  需要按对象搬迁的缓冲请直接用 Collections::List。
// ============================================================================

#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "../Runtime/Exceptions.h"
#include "ArrayPool.h"

#include <cstdio>
#include <cstring>

namespace ASL::Buffers
{
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>ArrayPoolBufferWriter</c>：职责与用法见下列公开成员。</summary>
    class ArrayPoolBufferWriter
    {
    public:
        /// <summary>别名 <c>PoolType</c>：等价于声明中的目标类型。</summary>
        using PoolType = ArrayPool<T, Allocator>;

    private:
        /// <summary>保存 <c>pool</c> 的状态；类型与取值范围见声明。</summary>
        PoolType* pool;
        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        T* buffer;
        /// <summary>保存 <c>capacity</c> 的状态；类型与取值范围见声明。</summary>
        SizeType capacity;
        /// <summary>保存 <c>written</c> 的状态；类型与取值范围见声明。</summary>
        SizeType written;

        /// <summary>提供 <c>EnsureCapacity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="required">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureCapacity(SizeType required)
        {
            if (required <= capacity)
            {
                return;
            }
            SizeType newCapacity = capacity == 0 ? 16 : capacity;
            while (newCapacity < required)
            {
                newCapacity <<= 1;
            }

            SizeType actualLength = 0;
            T* replacement = pool->Rent(newCapacity, actualLength);
            if (replacement == nullptr)
            {
                char message[128] = {};
                std::snprintf(message, sizeof(message),
                              "ArrayPoolBufferWriter: the pool failed to rent %llu elements.",
                              static_cast<unsigned long long>(newCapacity));
                Runtime::ThrowHelper::Throw<Runtime::OutOfMemoryException>(String(message));
            }
            if (written > 0 && buffer != nullptr)
            {
                std::memcpy(replacement, buffer, written * sizeof(T));
            }
            if (buffer != nullptr)
            {
                pool->Return(buffer, capacity);
            }
            buffer = replacement;
            capacity = actualLength;
        }

    public:
        /// <summary>用共享池</summary>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArrayPoolBufferWriter(SizeType initialCapacity = 256)
            : pool(&PoolType::Shared())
            , buffer(nullptr)
            , capacity(0)
            , written(0)
        {
            if (initialCapacity > 0)
            {
                EnsureCapacity(initialCapacity);
            }
        }

        /// <summary>用指定的池实例（池的生命周期必须覆盖本对象）</summary>
        /// <param name="customPool">其类型与用途由方法签名决定。</param>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArrayPoolBufferWriter(PoolType& customPool, SizeType initialCapacity = 256)
            : pool(&customPool)
            , buffer(nullptr)
            , capacity(0)
            , written(0)
        {
            if (initialCapacity > 0)
            {
                EnsureCapacity(initialCapacity);
            }
        }

        /// <summary>提供 <c>~ArrayPoolBufferWriter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ArrayPoolBufferWriter()
        {
            if (buffer != nullptr)
            {
                pool->Return(buffer, capacity);
            }
        }

        /// <summary>构造 <c>ArrayPoolBufferWriter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ArrayPoolBufferWriter&amp;</c>。</param>
        ArrayPoolBufferWriter(const ArrayPoolBufferWriter&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ArrayPoolBufferWriter& operator=(const ArrayPoolBufferWriter&) = delete;

        /// <summary>取一段至少 sizeHint 个元素的可写区域；不足时自动扩容</summary>
        /// <param name="sizeHint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::Span<T> GetSpan(SizeType sizeHint = 1)
        {
            EnsureCapacity(written + (sizeHint == 0 ? 1 : sizeHint));
            return Collections::Span<T>(buffer + written, capacity - written);
        }

        /// <summary>提交已经写入的元素个数</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Advance(SizeType count)
        {
            if (written + count > capacity)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("count");
            }
            written += count;
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(const T* data, SizeType count)
        {
            if (data == nullptr || count == 0)
            {
                return;
            }
            auto span = GetSpan(count);
            std::memcpy(span.Data(), data, count * sizeof(T));
            Advance(count);
        }

        /// <summary>提供 <c>WrittenSpan</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::Span<const T> WrittenSpan() const noexcept
        {
            return Collections::Span<const T>(buffer, written);
        }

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
            return capacity;
        }

        /// <summary>清空已写内容（保留底层缓冲，供下一轮复用）</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        void Clear() noexcept
        {
            written = 0;
        }
    };
}  // namespace ASL::Buffers
