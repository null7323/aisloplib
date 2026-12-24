#pragma once

/// <summary>
/// ASL/Memory/AddressRange.h —— 地址区间的集合运算（内存映射 / 页表 / 缓冲区覆盖判断）。
/// </summary>
/// <remarks>
/// 与 MemoryView 的分工
/// --------------------
/// MemoryView 表达"一个地址区间上的一扇窗口"，关注窗口内的有界读写；本模块把地址
/// 区间当作集合元素，关注多个区间之间的覆盖、相交、并集与差集。
///
/// 为什么用半开区间 [Start, End)
/// ------------------------------
/// 1. 相邻区间 [0,10) 与 [10,20) 首尾相接但不重叠：交集为空、并集可直接拼成
///    [0,20)。若用闭区间，相邻端点会被算作重叠，必须到处引入 +1/-1，在地址
///    空间上极易算错；
/// 2. 长度就是 End - Start，无需 +1；空区间自然表示为 Start == End；
/// 3. 与 C++ 迭代器、std::ranges、memcpy 的 [first, last) 语义一致。
///
/// 为什么地址算术用 NativeUnsignedInteger 而不是指针
/// --------------------------------------------------
/// void*（IntPtr/UIntPtr）上的指针算术是标准未定义行为；std::uintptr_t 上的整数
/// 加减则完全定义良好。本模块只保存整数端点，永不解引用、永不取地址算术。
///
/// 为什么避免 End 溢出
/// --------------------
/// End 可能取到地址空间上界（如 UINTPTR_MAX），任何 Start + Length 都可能回绕。
/// 因此所有判断都直接比较已保存的端点：用 End &gt;= other.Start 判断先后，用
/// Start &lt; other.End 判断交集，全程不做端点加法。
///
/// 规范化不变量（AddressRangeSet 的核心）
/// --------------------------------------
/// 内部 List&lt;AddressRange&gt; 恒满足：
///   1. 按 Start 严格升序（Start_i &lt; Start_{i+1}）；
///   2. 互不重叠且不相邻（End_i &lt; Start_{i+1}，注意是严格小于）；
///   3. 不含空区间（Start &lt; End）。
/// 因此 End 也严格递增，可对 Start 和 End 二分；所有集合运算只需在这条已规范化
/// 的序列上做双指针扫描，结果天然保持不变量。
/// </remarks>

#include "../Core/Types.h"
#include "../Collections/List.h"

#include <algorithm>
#include <initializer_list>

namespace ASL::Memory
{
    /// <summary>
    /// 半开地址区间 [Start, End)：包含 Start、不包含 End。
    /// 端点用 NativeUnsignedInteger 保存，避免对 void* 做指针算术；
    /// 长度由减法得到，空区间自然表示为 Start == End。
    /// </summary>
    struct AddressRange final
    {
        /// <summary>区间首地址（含）。</summary>
        NativeUnsignedInteger Start = 0;

        /// <summary>区间末地址（不含）。可取地址空间上界，因为永不对它做加法。</summary>
        NativeUnsignedInteger End = 0;

        /// <summary>Start == End 即空区间；倒置区间（Start &gt; End）非法，同样按空处理以保证 Length 不回绕。</summary>
        /// <returns>为 true 时不代表任何地址。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Start >= End;
        }

        /// <summary>区间长度 End - Start；半开区间无需 +1，空区间返回 0。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] NativeUnsignedInteger Length() const noexcept
        {
            return IsEmpty() ? 0 : (End - Start);
        }

        /// <summary>单地址包含判断：Start &lt;= address &lt; End。直接比较端点，不做 Start + Length。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <returns>地址是否落在本区间内。</returns>
        [[nodiscard]] bool Contains(NativeUnsignedInteger address) const noexcept
        {
            return address >= Start && address < End;
        }

        /// <summary>区间包含判断：other 非空且整体落在本区间内。空区间不代表任何地址，按约定返回 false。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>是否完全覆盖 other。</returns>
        [[nodiscard]] bool Contains(const AddressRange& other) const noexcept
        {
            return !other.IsEmpty() && other.Start >= Start && other.End <= End;
        }

        /// <summary>交集非空判断：两个非空半开区间重叠当且仅当 Start &lt; other.End 且 other.Start &lt; End；首尾相接不算重叠。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>是否有非空交集。</returns>
        [[nodiscard]] bool Overlaps(const AddressRange& other) const noexcept
        {
            return !IsEmpty() && !other.IsEmpty() &&
                   Start < other.End && other.Start < End;
        }

        /// <summary>两个区间相等当且仅当两个端点都相同。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>是否相等。</returns>
        [[nodiscard]] bool operator==(const AddressRange& other) const noexcept = default;
    };

    /// <summary>
    /// 规范化地址区间集合：内部 List 恒按 Start 升序、互不重叠且不相邻、不含空区间。
    /// 所有查询用二分，所有集合运算在这条已规范化序列上做双指针扫描。
    /// </summary>
    class AddressRangeSet final
    {
    private:
        /// <summary>规范化区间表；不变量见类注释。List 的迭代器即裸指针，便于二分与区间擦除。</summary>
        Collections::List<AddressRange> ranges_;

    public:
        /// <summary>构造空集合。</summary>
        AddressRangeSet() noexcept = default;

        /// <summary>逐个 Add 初始化，因此无序、重叠、相邻、空区间的输入都会被规范化。</summary>
        /// <param name="ranges">其类型与用途由方法签名决定。</param>
        explicit AddressRangeSet(std::initializer_list<AddressRange> ranges)
        {
            for (const AddressRange& range : ranges)
            {
                Add(range);
            }
        }

        /// <summary>
        /// 加入一个区间并保持规范化。先用二分找到首个 End &gt;= range.Start 的下标
        /// （此前区间都严格位于左侧且不相邻），再顺序吞掉所有 Start &lt;= 当前合并 End
        /// 的区间——这同时覆盖重叠与首尾相接两种情况。
        /// </summary>
        /// <param name="range">其类型与用途由方法签名决定。</param>
        void Add(const AddressRange& range)
        {
            if (range.IsEmpty())
            {
                return;
            }

            const SizeType count = ranges_.Count();
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (ranges_[middle].End < range.Start)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }

            NativeUnsignedInteger mergedStart = range.Start;
            NativeUnsignedInteger mergedEnd = range.End;
            SizeType last = low;
            while (last < count && ranges_[last].Start <= mergedEnd)
            {
                mergedStart = std::min(mergedStart, ranges_[last].Start);
                mergedEnd = std::max(mergedEnd, ranges_[last].End);
                ++last;
            }

            const AddressRange merged{mergedStart, mergedEnd};
            if (last == low)
            {
                // 没有可合并项：追加到末尾或插入到二分定位的插槽。
                if (low == count)
                {
                    ranges_.PushBack(merged);
                }
                else
                {
                    ranges_.Insert(ranges_.Begin() + low, merged);
                }
            }
            else
            {
                // 覆盖首项、擦除被吞掉的后续项，只移动一次尾部。
                ranges_[low] = merged;
                ranges_.Erase(ranges_.Begin() + low + 1, ranges_.Begin() + last);
            }
        }

        /// <summary>单地址包含判断：二分找到首个 End &gt; address 的区间，再验证其 Start &lt;= address。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <returns>该地址是否被集合覆盖。</returns>
        [[nodiscard]] bool Contains(NativeUnsignedInteger address) const noexcept
        {
            SizeType low = 0;
            SizeType high = ranges_.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (ranges_[middle].End <= address)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return low < ranges_.Count() && ranges_[low].Start <= address;
        }

        /// <summary>
        /// 区间包含判断：找到覆盖 range.Start 的那个区间即可——规范化后区间互不相邻，
        /// 一个区间不可能跨两个元素，所以只需检查它的 End &gt;= range.End。
        /// </summary>
        /// <param name="range">其类型与用途由方法签名决定。</param>
        /// <returns>集合是否覆盖整个 range。</returns>
        [[nodiscard]] bool Contains(const AddressRange& range) const noexcept
        {
            if (range.IsEmpty())
            {
                return false;
            }
            SizeType low = 0;
            SizeType high = ranges_.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (ranges_[middle].End <= range.Start)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return low < ranges_.Count() &&
                   ranges_[low].Start <= range.Start &&
                   ranges_[low].End >= range.End;
        }

        /// <summary>相交判断：跳过 End &lt;= range.Start 的区间，剩余首个区间只要 Start &lt; range.End 就有交集。</summary>
        /// <param name="range">其类型与用途由方法签名决定。</param>
        /// <returns>集合是否与 range 有非空交集。</returns>
        [[nodiscard]] bool Overlaps(const AddressRange& range) const noexcept
        {
            if (range.IsEmpty())
            {
                return false;
            }
            SizeType low = 0;
            SizeType high = ranges_.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (ranges_[middle].End <= range.Start)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return low < ranges_.Count() && ranges_[low].Start < range.End;
        }

        /// <summary>交集：双指针取两表当前区间的较大 Start 与较小 End，非空则加入结果；每次推进 End 较小的一方。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>规范化后的交集集合。</returns>
        [[nodiscard]] AddressRangeSet Intersect(const AddressRangeSet& other) const
        {
            AddressRangeSet result;
            SizeType i = 0;
            SizeType j = 0;
            while (i < ranges_.Count() && j < other.ranges_.Count())
            {
                const AddressRange& left = ranges_[i];
                const AddressRange& right = other.ranges_[j];
                const NativeUnsignedInteger start = std::max(left.Start, right.Start);
                const NativeUnsignedInteger end = std::min(left.End, right.End);
                if (start < end)
                {
                    result.Add(AddressRange{start, end});
                }
                if (left.End < right.End)
                {
                    ++i;
                }
                else if (right.End < left.End)
                {
                    ++j;
                }
                else
                {
                    ++i;
                    ++j;
                }
            }
            return result;
        }

        /// <summary>并集：双指针按 Start 归并两表，逐个 Add；Add 会把重叠/相邻的片段合成一段。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>规范化后的并集集合。</returns>
        [[nodiscard]] AddressRangeSet Union(const AddressRangeSet& other) const
        {
            AddressRangeSet result;
            SizeType i = 0;
            SizeType j = 0;
            while (i < ranges_.Count() || j < other.ranges_.Count())
            {
                AddressRange next;
                if (i >= ranges_.Count())
                {
                    next = other.ranges_[j++];
                }
                else if (j >= other.ranges_.Count())
                {
                    next = ranges_[i++];
                }
                else if (ranges_[i].Start <= other.ranges_[j].Start)
                {
                    next = ranges_[i++];
                }
                else
                {
                    next = other.ranges_[j++];
                }
                result.Add(next);
            }
            return result;
        }

        /// <summary>
        /// 差集：对本表每个区间，跳过 End &lt;= 当前余段 Start 的裁剪段，依次裁掉重叠
        /// 部分并把余段左端点推进到裁剪段 End；剩余片段加入结果。
        /// </summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>规范化后的差集集合。</returns>
        [[nodiscard]] AddressRangeSet Subtract(const AddressRangeSet& other) const
        {
            AddressRangeSet result;
            SizeType j = 0;
            const SizeType ranges_Count = ranges_.Count();
            for (SizeType i = 0; i < ranges_Count; ++i)
            {
                AddressRange remainder = ranges_[i];
                while (j < other.ranges_.Count() && other.ranges_[j].End <= remainder.Start)
                {
                    ++j;
                }
                for (SizeType k = j; k < other.ranges_.Count() && other.ranges_[k].Start < remainder.End; ++k)
                {
                    const AddressRange& cut = other.ranges_[k];
                    if (cut.Start > remainder.Start)
                    {
                        result.Add(AddressRange{remainder.Start, cut.Start});
                    }
                    if (cut.End > remainder.Start)
                    {
                        remainder.Start = cut.End;
                    }
                    if (remainder.Start >= remainder.End)
                    {
                        break;
                    }
                }
                if (remainder.Start < remainder.End)
                {
                    result.Add(remainder);
                }
            }
            return result;
        }

        /// <summary>总覆盖长度：规范化后区间互不重叠，直接求和即集合并集的长度。</summary>
        /// <returns>所有区间长度之和。</returns>
        [[nodiscard]] NativeUnsignedInteger TotalLength() const noexcept
        {
            NativeUnsignedInteger total = 0;
            for (const AddressRange& range : ranges_)
            {
                total += range.Length();
            }
            return total;
        }

        /// <summary>规范化后的区间个数。</summary>
        /// <returns>元素数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return ranges_.Count();
        }

        /// <summary>暴露内部规范化区间表（只读），便于遍历与断言不变量。</summary>
        /// <returns>常量引用。</returns>
        [[nodiscard]] const Collections::List<AddressRange>& Ranges() const noexcept
        {
            return ranges_;
        }

        /// <summary>清空集合，保留 List 的缓冲区容量。</summary>
        void Clear() noexcept
        {
            ranges_.Clear();
        }
    };
}  // namespace ASL::Memory
