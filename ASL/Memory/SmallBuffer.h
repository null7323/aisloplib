// ============================================================================
//  ASL/Memory/SmallBuffer.h
//  SmallBuffer：内联小缓冲 + 按需升级到堆
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  编码器、压缩器、解析器里大量存在"临时字节缓冲"：绝大多数不超过几百字节，
//  却每次都要 new/delete。这既是分配器压力，也是缓存局部性问题。SmallBuffer
//  把 <= InlineCapacity 的数据放在对象内部（栈上），超过才升级到堆，并把
//  旧内容搬过去；升级后不再退回内联（与 LLVM SmallVector 的取舍一致：
//  避免抖动，语义更好预测）。
//
//  语义
//  --------------------------------------------------------------------------
//    * Resize 增大会把新增字节清零；缩小时只改 Size，不释放堆；
//    * Clear 只把 Size 置 0，容量与内联状态不变；
//    * 只允许移动，不允许拷贝（避免隐式的大块复制）；
//    * 元素类型固定为 Byte（无构造/析构语义，可安全用 memcpy）。
// ============================================================================
#ifndef ASL_MEMORY_SMALLBUFFER_H
#define ASL_MEMORY_SMALLBUFFER_H

#include "../Collections/Span.h"
#include "../Core/Types.h"

#include <cstring>
#include <utility>

namespace ASL::Memory
{
    /// <summary>内联小缓冲：小数据不上堆，超出后升级为堆分配。</summary>
    /// <typeparam name="InlineCapacity">内联容量（字节）。</typeparam>
    template <SizeType InlineCapacity = 256>
    class SmallBuffer final
    {
    public:
        /// <summary>构造空缓冲（完全内联）。</summary>
        SmallBuffer() noexcept = default;

        /// <summary>构造并调整到指定大小（新增字节清零）。</summary>
        /// <param name="size">初始字节数。</param>
        explicit SmallBuffer(SizeType size) { Resize(size); }

        /// <summary>析构并释放可能存在的堆缓冲。</summary>
        ~SmallBuffer() { delete[] heap; }

        /// <summary>禁止拷贝构造（避免隐式大块复制）。</summary>
        /// <param name="other">源对象。</param>
        SmallBuffer(const SmallBuffer& other) = delete;

        /// <summary>禁止拷贝赋值。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>自身引用。</returns>
        SmallBuffer& operator=(const SmallBuffer& other) = delete;

        /// <summary>移动构造：把堆块直接转交。</summary>
        /// <param name="other">源对象；构造后变为空且内联。</param>
        SmallBuffer(SmallBuffer&& other) noexcept { MoveFrom(other); }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源对象；赋值后变为空且内联。</param>
        /// <returns>自身引用。</returns>
        SmallBuffer& operator=(SmallBuffer&& other) noexcept
        {
            if (this == &other) { return *this; }
            delete[] heap;
            heap = nullptr;
            size = 0;
            capacity = 0;
            MoveFrom(other);
            return *this;
        }

        /// <summary>可写数据指针（内联或堆）。</summary>
        /// <returns>指针；Size 为 0 时仍可读，但不应解引用。</returns>
        [[nodiscard]] Byte* Data() noexcept { return heap != nullptr ? heap : inlineStorage; }

        /// <summary>只读数据指针。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] const Byte* Data() const noexcept
        {
            return heap != nullptr ? heap : inlineStorage;
        }

        /// <summary>当前字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return size; }

        /// <summary>当前容量。</summary>
        /// <returns>容量（字节）。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return heap != nullptr ? capacity : InlineCapacity;
        }

        /// <summary>是否仍在使用内联存储。</summary>
        /// <returns>内联返回 true。</returns>
        [[nodiscard]] bool IsInline() const noexcept { return heap == nullptr; }

        /// <summary>是否为空。</summary>
        /// <returns>Size 为 0 返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return size == 0; }

        /// <summary>只读视图。</summary>
        /// <returns>覆盖 [0, Size) 的 Span。</returns>
        [[nodiscard]] Collections::Span<const Byte> AsSpan() const noexcept
        {
            return Collections::Span<const Byte>(Data(), size);
        }

        /// <summary>清空内容（保留容量与存储状态）。</summary>
        void Clear() noexcept { size = 0; }

        /// <summary>确保容量至少为指定值。</summary>
        /// <param name="newCapacity">目标容量。</param>
        void Reserve(SizeType newCapacity)
        {
            if (newCapacity <= Capacity()) { return; }
            Byte* fresh = new Byte[newCapacity];
            if (size > 0) { std::memcpy(fresh, Data(), size); }
            delete[] heap;
            heap = fresh;
            capacity = newCapacity;
        }

        /// <summary>调整大小（增大时新增字节清零）。</summary>
        /// <param name="newSize">目标字节数。</param>
        void Resize(SizeType newSize)
        {
            if (newSize > Capacity())
            {
                SizeType grown = Capacity() * 2;
                if (grown < newSize) { grown = newSize; }
                Reserve(grown);
            }
            if (newSize > size)
            {
                std::memset(Data() + size, 0, newSize - size);
            }
            size = newSize;
        }

        /// <summary>追加一段字节。</summary>
        /// <param name="data">来源指针（可与自身缓冲重叠时行为未定义）。</param>
        /// <param name="count">字节数。</param>
        void Append(const Byte* data, SizeType count)
        {
            if (count == 0) { return; }
            Resize(size + count);
            std::memcpy(Data() + size - count, data, count);
        }

        /// <summary>下标访问（不做越界检查）。</summary>
        /// <param name="index">下标。</param>
        /// <returns>字节引用。</returns>
        [[nodiscard]] Byte& operator[](SizeType index) noexcept { return Data()[index]; }

        /// <summary>下标访问（不做越界检查）。</summary>
        /// <param name="index">下标。</param>
        /// <returns>字节常量引用。</returns>
        [[nodiscard]] const Byte& operator[](SizeType index) const noexcept
        {
            return Data()[index];
        }

    private:
        /// <summary>从另一个对象窃取存储。</summary>
        /// <param name="other">源对象。</param>
        void MoveFrom(SmallBuffer& other) noexcept
        {
            if (other.heap != nullptr)
            {
                heap = other.heap;
                size = other.size;
                capacity = other.capacity;
                other.heap = nullptr;
                other.size = 0;
                other.capacity = 0;
                return;
            }
            size = other.size;
            if (size > 0)
            {
                std::memcpy(inlineStorage, other.inlineStorage, size);
            }
            other.size = 0;
        }

        /// <summary>内联存储。</summary>
        Byte inlineStorage[InlineCapacity] = {};
        /// <summary>堆存储（为空表示仍内联）。</summary>
        Byte* heap = nullptr;
        /// <summary>已用字节数。</summary>
        SizeType size = 0;
        /// <summary>堆容量（仅 heap 非空时有效）。</summary>
        SizeType capacity = 0;
    };
}  // namespace ASL::Memory

#endif  // ASL_MEMORY_SMALLBUFFER_H
