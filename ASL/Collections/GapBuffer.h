#pragma once

// ============================================================================
//  ASL/Collections/GapBuffer.h
//  GapBuffer —— 面向「光标附近反复编辑」的间隙缓冲
//
//  与既有容器的分工
//  --------------------------------------------------------------------------
//    String / StringBuilder  追加、拼接、格式化最优；中间插入需要搬移后半段；
//    List<T>                 通用序列，任意位置插入 O(n)；
//    GapBuffer               在光标处插入 / 删除是 O(改动长度)，只有**移动光标**
//                            才需要搬移，典型编辑负载下比 List 少一个数量级搬运。
//                            代价是内容分两段存放，不能给出连续 Span。
//
//  性能约定
//  --------------------------------------------------------------------------
//  * 单块连续存储（Collections::List），扩容一次分配、几何增长；
//  * 平凡元素用 memmove 搬移间隙，非平凡元素按方向逐个赋值避免自我覆盖；
//  * operator[] 是一次比较 + 一次偏移，无分支预测之外的额外开销；
//  * 所有写入都复用已有间隙，只有间隙不足才重分配。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 光标位置 ∈ [0, Count()]，Insert 在光标处插入并前移光标；
//  * Delete 删除光标**右侧** n 项，Backspace 删除光标**左侧** n 项；
//    超出可用长度时裁剪到可用长度，不抛异常；
//  * 逻辑下标按「前缀 + 后缀」顺序；At 越界抛 ArgumentOutOfRange；
//  * T 需可默认构造（间隙槽位由 List::Resize 值初始化）与可拷贝赋值。
// ============================================================================

#include "List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cstring>
#include <type_traits>
#include <utility>

namespace ASL::Collections
{
    /// <summary>间隙缓冲：在光标附近编辑的 O(1) 摊还序列。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    class GapBuffer final
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        /// <summary>字段 <c>DefaultGap</c>：保存所属类型的状态。</summary>
        static constexpr SizeType DefaultGap = 32;

        /// <summary>构造 <c>GapBuffer</c>：按参数初始化实例。</summary>
        GapBuffer() = default;

        /// <summary>构造并用已有序列初始化，光标置于末尾。</summary>
        GapBuffer(const T* source, SizeType count)
        {
            Assign(source, count);
        }

        /// <summary>重建内容，光标置于末尾。</summary>
        void Assign(const T* source, SizeType count)
        {
            buffer.Clear();
            buffer.Resize(count + DefaultGap);
            if (count > 0 && source != nullptr)
            {
                CopyForward(buffer.Data(), source, count);
            }
            gapStart = count;
            gapEnd = count + DefaultGap;
        }

        /// <summary>预留下标容量（含间隙），避免反复扩容。</summary>
        void Reserve(SizeType logicalCapacity)
        {
            if (logicalCapacity <= Count()) { return; }
            EnsureGap(logicalCapacity - Count());
        }

        /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return buffer.Count() - (gapEnd - gapStart);
        }

        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return Count() == 0; }
        /// <summary>函数 <c>Cursor</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Cursor() const noexcept { return gapStart; }
        /// <summary>函数 <c>GapLength</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType GapLength() const noexcept { return gapEnd - gapStart; }

        /// <summary>移动光标；只有跨越间隙时才搬数据。</summary>
        void SetCursor(SizeType position)
        {
            const SizeType count = Count();
            if (position > count)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }
            if (position == gapStart) { return; }

            T* data = buffer.Data();
            const SizeType gapLength = gapEnd - gapStart;
            if (position < gapStart)
            {
                // 把前缀尾部 [position, gapStart) 挪到间隙末尾之前
                const SizeType moving = gapStart - position;
                const SizeType destination = gapEnd - moving;
                MoveWithin(data + destination, data + position, moving, false);
                gapStart = position;
                gapEnd = destination;
            }
            else
            {
                // 把后缀头部 [gapEnd, gapEnd + moving) 挪到间隙开头
                const SizeType moving = position - gapStart;
                MoveWithin(data + gapStart, data + gapEnd, moving, true);
                gapStart = position;
                gapEnd = position + gapLength;
            }
        }

        /// <summary>在光标处插入一段数据，光标前移到插入内容之后。</summary>
        void Insert(const T* source, SizeType count)
        {
            if (count == 0) { return; }
            EnsureGap(count);
            if (source != nullptr)
            {
                CopyForward(buffer.Data() + gapStart, source, count);
            }
            gapStart += count;
        }

        /// <summary>在光标处插入单个元素。</summary>
        void Insert(const T& value)
        {
            EnsureGap(1);
            buffer[gapStart] = value;
            ++gapStart;
        }

        /// <summary>删除光标右侧至多 count 个元素（光标不动）。</summary>
        /// <returns>实际删除的个数。</returns>
        SizeType Delete(SizeType count) noexcept
        {
            const SizeType available = buffer.Count() - gapEnd;
            const SizeType removed = (count < available) ? count : available;
            gapEnd += removed;
            return removed;
        }

        /// <summary>删除光标左侧至多 count 个元素（光标回退）。</summary>
        /// <returns>实际删除的个数。</returns>
        SizeType Backspace(SizeType count) noexcept
        {
            const SizeType removed = (count < gapStart) ? count : gapStart;
            gapStart -= removed;
            return removed;
        }

        /// <summary>无边界检查的逻辑下标访问。</summary>
        [[nodiscard]] T& operator[](SizeType index) noexcept
        {
            return buffer[(index < gapStart) ? index : index + GapLength()];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept
        {
            return buffer[(index < gapStart) ? index : index + GapLength()];
        }

        /// <summary>带边界检查的逻辑下标访问。</summary>
        [[nodiscard]] T& At(SizeType index)
        {
            if (index >= Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return (*this)[index];
        }

        /// <summary>按逻辑顺序拷贝到目标；返回写入个数，容量不足时返回 0。</summary>
        SizeType CopyTo(T* destination, SizeType capacity) const
        {
            const SizeType count = Count();
            if (capacity < count) { return 0; }
            if (count == 0) { return 0; }
            const T* data = buffer.Data();
            CopyForward(destination, data, gapStart);
            CopyForward(destination + gapStart, data + gapEnd, count - gapStart);
            return count;
        }

        /// <summary>按逻辑顺序导出为 ASL 序列容器（主接口）。</summary>
        [[nodiscard]] List<T> ToList() const
        {
            List<T> result;
            result.Resize(Count());
            CopyTo(result.Data(), result.Count());
            return result;
        }

        /// <summary>按逻辑顺序遍历。</summary>
        template <typename Visitor>
        void ForEach(Visitor&& visitor) const
        {
            const T* data = buffer.Data();
            for (SizeType i = 0; i < gapStart; ++i) { visitor(data[i]); }
            for (SizeType i = gapEnd; i < buffer.Count(); ++i) { visitor(data[i]); }
        }

        /// <summary>字符缓冲的文本导出（仅 T = char 可用）。</summary>
        template <typename U = T>
        [[nodiscard]] String ToString() const
            requires (std::is_same_v<U, T> && std::is_same_v<T, char>)
        {
            String result;
            /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            const SizeType count = Count();
            /// <summary>函数 <c>Reserve</c>：按参数完成对应操作。</summary>
            /// <param name="count">输入参数 <c>count</c>。</param>
            /// <returns>操作结果。</returns>
            result.Reserve(count);
            /// <summary>函数 <c>Data</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            const T* data = buffer.Data();
            if (gapStart > 0) { result.Append(data, gapStart); }
            if (count > gapStart) { result.Append(data + gapEnd, count - gapStart); }
            return result;
        }

        /// <summary>清空内容但保留已分配容量与间隙。</summary>
        void Clear() noexcept
        {
            gapStart = 0;
            gapEnd = buffer.Count();
        }

        /// <summary>函数 <c>Swap</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        void Swap(GapBuffer& other) noexcept
        {
            buffer.Swap(other.buffer);
            std::swap(gapStart, other.gapStart);
            std::swap(gapEnd, other.gapEnd);
        }

    private:
        /// <summary>平凡类型直接 memmove（自动处理重叠）；否则按方向逐个赋值。</summary>
        static void MoveWithin(T* destination, T* source, SizeType count, bool forward)
        {
            if (count == 0 || destination == source) { return; }
            if constexpr (std::is_trivially_copyable_v<T>)
            {
                std::memmove(static_cast<void*>(destination),
                             static_cast<const void*>(source), count * sizeof(T));
            }
            else
            {
                if (forward)
                {
                    for (SizeType i = 0; i < count; ++i) { destination[i] = std::move(source[i]); }
                }
                else
                {
                    for (SizeType i = count; i > 0; --i)
                    {
                        destination[i - 1] = std::move(source[i - 1]);
                    }
                }
            }
        }

        static void CopyForward(T* destination, const T* source, SizeType count)
        {
            if (count == 0 || destination == source) { return; }
            if constexpr (std::is_trivially_copyable_v<T>)
            {
                std::memcpy(static_cast<void*>(destination),
                            static_cast<const void*>(source), count * sizeof(T));
            }
            else
            {
                for (SizeType i = 0; i < count; ++i) { destination[i] = source[i]; }
            }
        }

        /// <summary>确保间隙至少能容纳 required 个元素；必要时整体重建。</summary>
        void EnsureGap(SizeType required)
        {
            if (GapLength() >= required) { return; }
            const SizeType count = Count();
            SizeType newGap = (DefaultGap > required) ? DefaultGap : required;
            const SizeType grown = count / 2 + DefaultGap;
            if (grown > newGap) { newGap = grown; }

            List<T> next;
            next.Resize(count + newGap);
            T* destination = next.Data();
            const T* source = buffer.Data();
            CopyForward(destination, source, gapStart);
            CopyForward(destination + gapStart + newGap, source + gapEnd,
                        buffer.Count() - gapEnd);
            buffer.Swap(next);
            gapEnd = gapStart + newGap;
        }

        List<T> buffer;
        SizeType gapStart = 0;
        SizeType gapEnd = 0;
    };

    template <typename T>
    /// <summary>函数 <c>Swap</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    void Swap(GapBuffer<T>& left, GapBuffer<T>& right) noexcept
    {
        left.Swap(right);
    }
}  // namespace ASL::Collections
