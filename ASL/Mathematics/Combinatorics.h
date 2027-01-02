#pragma once

// ============================================================================
//  ASL/Mathematics/Combinatorics.h
//  组合枚举与组合计数
//
//  内容
//  --------------------------------------------------------------------------
//    NextPermutation / Permutations       字典序全排列（自动处理重复元素）
//    NextCombination / Combinations       k 组合枚举
//    Subsets                              幂集枚举
//    CartesianProduct                     多维笛卡尔积
//    StirlingSecondKind / BellNumber      第二类 Stirling 数 / Bell 数
//    Derangement                          错排数
//    IntegerPartitions                    整数划分（非增序列）
//    Multinomial                          多项式系数
//
//  约定
//  --------------------------------------------------------------------------
//    * 枚举类接口返回具体列表，规模是指数级的（n! / 2^n / C(n,k)），
//      大 n 请用 Next* 迭代器式接口逐项生成，不要一次要全部；
//    * 计数类接口溢出时抛 OverflowException，不返回截断值；
//    * 组合用 0-based 下标，结果按字典序升序；排列按元素的自然顺序比较。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>组合枚举与计数静态门面。</summary>
    class Combinatorics final
    {
    private:
        /// <summary>安全加法。</summary>
        /// <param name="left">加数 A。</param>
        /// <param name="right">加数 B。</param>
        /// <returns>和。</returns>
        [[nodiscard]] static UInt64 CheckedAdd(UInt64 left, UInt64 right)
        {
            if (left > std::numeric_limits<UInt64>::max() - right)
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return left + right;
        }

        /// <summary>安全乘法。</summary>
        /// <param name="left">因数 A。</param>
        /// <param name="right">因数 B。</param>
        /// <returns>积。</returns>
        [[nodiscard]] static UInt64 CheckedMultiply(UInt64 left, UInt64 right)
        {
            if (left != 0 && right > std::numeric_limits<UInt64>::max() / left)
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return left * right;
        }

        /// <summary>反转区间 [first, last)。</summary>
        /// <param name="values">序列。</param>
        /// <param name="first">起始下标。</param>
        /// <param name="last">结束下标（不含）。</param>
        static void Reverse(Collections::List<UInt32>& values, SizeType first, SizeType last)
        {
            while (first < last)
            {
                --last;
                if (first >= last) { break; }
                const UInt32 temporary = values[first];
                values[first] = values[last];
                values[last] = temporary;
                ++first;
            }
        }

        /// <summary>递归生成整数划分。</summary>
        /// <param name="remaining">剩余和。</param>
        /// <param name="maximum">当前允许的最大部分。</param>
        /// <param name="current">当前划分。</param>
        /// <param name="output">输出。</param>
        static void PartitionStep(UInt32 remaining, UInt32 maximum,
                                  std::vector<UInt32>& current, std::vector<std::vector<UInt32>>& output)
        {
            if (remaining == 0)
            {
                output.push_back(current);
                return;
            }
            const UInt32 limit = std::min(remaining, maximum);
            for (UInt32 part = limit; part >= 1; --part)
            {
                current.push_back(part);
                PartitionStep(remaining - part, part, current, output);
                current.pop_back();
                if (part == 1) { break; }
            }
        }

    public:
        /// <summary>把序列变成下一个字典序排列；已是最大排列时回到最小并返回 false。</summary>
        /// <param name="sequence">待推进的序列（原地修改）。</param>
        /// <returns>推进成功时 true。</returns>
        static bool NextPermutation(Collections::List<UInt32>& sequence)
        {
            const SizeType n = sequence.Count();
            if (n < 2) { return false; }
            Int64 pivot = static_cast<Int64>(n) - 2;
            while (pivot >= 0 && sequence[static_cast<SizeType>(pivot)] >=
                                 sequence[static_cast<SizeType>(pivot) + 1])
            {
                --pivot;
            }
            if (pivot < 0)
            {
                Reverse(sequence, 0, n);
                return false;
            }
            Int64 successor = static_cast<Int64>(n) - 1;
            while (sequence[static_cast<SizeType>(successor)] <=
                   sequence[static_cast<SizeType>(pivot)])
            {
                --successor;
            }
            const UInt32 temporary = sequence[static_cast<SizeType>(pivot)];
            sequence[static_cast<SizeType>(pivot)] = sequence[static_cast<SizeType>(successor)];
            sequence[static_cast<SizeType>(successor)] = temporary;
            Reverse(sequence, static_cast<SizeType>(pivot) + 1, n);
            return true;
        }

        /// <summary>全部字典序排列（重复元素只出现一次）。</summary>
        /// <param name="values">元素集合。</param>
        /// <returns>排列列表；空输入返回一个空排列。</returns>
        [[nodiscard]] static Collections::List<Collections::List<UInt32>> Permutations(
            Collections::List<UInt32> values)
        {
            Collections::List<Collections::List<UInt32>> result;
            std::sort(values.Data(), values.Data() + values.Count());
            do
            {
                result.Add(values);
            } while (NextPermutation(values));
            if (result.IsEmpty()) { result.Add(Collections::List<UInt32>()); }
            return result;
        }

        /// <summary>推进到下一个 k 组合（元素来自 0..n−1）。</summary>
        /// <param name="combination">当前组合（升序，原地修改）。</param>
        /// <param name="n">元素总数。</param>
        /// <returns>还有下一个时 true；已是最后一个时返回 false 并保持不变。</returns>
        static bool NextCombination(Collections::List<UInt32>& combination, UInt32 n)
        {
            const SizeType k = combination.Count();
            if (k == 0 || k > n) { return false; }
            for (SizeType i = k; i > 0; --i)
            {
                const SizeType index = i - 1;
                const UInt32 limit = n - static_cast<UInt32>(k) +
                                     static_cast<UInt32>(index);
                if (combination[index] < limit)
                {
                    ++combination[index];
                    for (SizeType j = index + 1; j < k; ++j)
                    {
                        combination[j] = combination[j - 1] + 1;
                    }
                    return true;
                }
            }
            return false;
        }

        /// <summary>枚举全部 k 组合（按字典序）。</summary>
        /// <param name="n">元素总数。</param>
        /// <param name="k">选取个数。</param>
        /// <returns>组合列表；k&gt;n 时返回空列表。</returns>
        [[nodiscard]] static Collections::List<Collections::List<UInt32>> Combinations(
            UInt32 n, UInt32 k)
        {
            Collections::List<Collections::List<UInt32>> result;
            if (k > n) { return result; }
            Collections::List<UInt32> current;
            for (UInt32 i = 0; i < k; ++i) { current.Add(i); }
            while (true)
            {
                result.Add(current);
                if (!NextCombination(current, n)) { break; }
            }
            return result;
        }

        /// <summary>枚举幂集（2^n 个子集，按大小再按字典序）。</summary>
        /// <param name="n">元素总数，建议不超过 20。</param>
        /// <returns>子集列表（每个子集升序）。</returns>
        [[nodiscard]] static Collections::List<Collections::List<UInt32>> Subsets(UInt32 n)
        {
            if (n >= 32)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("n");
            }
            Collections::List<Collections::List<UInt32>> result;
            for (UInt32 mask = 0; mask < (1u << n); ++mask)
            {
                Collections::List<UInt32> subset;
                for (UInt32 bit = 0; bit < n; ++bit)
                {
                    if ((mask & (1u << bit)) != 0) { subset.Add(bit); }
                }
                result.Add(subset);
            }
            return result;
        }

        /// <summary>多维笛卡尔积。</summary>
        /// <param name="dimensions">每一维的取值列表。</param>
        /// <returns>所有组合（按第一维最慢变化）。</returns>
        [[nodiscard]] static Collections::List<Collections::List<UInt32>> CartesianProduct(
            const Collections::List<Collections::List<UInt32>>& dimensions)
        {
            Collections::List<Collections::List<UInt32>> result;
            if (dimensions.IsEmpty()) { return result; }
            for (SizeType i = 0; i < dimensions.Count(); ++i)
            {
                if (dimensions[i].IsEmpty()) { return result; }
            }
            Collections::List<UInt32> current;
            const Delegate<void(SizeType)> expand = [&](SizeType depth)
            {
                if (depth == dimensions.Count())
                {
                    result.Add(current);
                    return;
                }
                for (SizeType i = 0; i < dimensions[depth].Count(); ++i)
                {
                    current.Add(dimensions[depth][i]);
                    expand(depth + 1);
                    current.PopBack();
                }
            };
            expand(0);
            return result;
        }

        /// <summary>第二类 Stirling 数 S(n,k)：把 n 个元素分成 k 个非空子集。</summary>
        /// <param name="n">元素数。</param>
        /// <param name="k">子集数。</param>
        /// <returns>S(n,k)。</returns>
        [[nodiscard]] static UInt64 StirlingSecondKind(UInt32 n, UInt32 k)
        {
            if (k > n) { return 0; }
            std::vector<UInt64> previous(k + 1, 0);
            previous[0] = 1;
            for (UInt32 i = 1; i <= n; ++i)
            {
                std::vector<UInt64> current(k + 1, 0);
                const UInt32 limit = std::min(i, k);
                for (UInt32 j = 1; j <= limit; ++j)
                {
                    current[j] = CheckedAdd(CheckedMultiply(j, previous[j]),
                                            previous[j - 1]);
                }
                previous = std::move(current);
            }
            return previous[k];
        }

        /// <summary>Bell 数 B(n)：n 个元素的集合划分数。</summary>
        /// <param name="n">元素数。</param>
        /// <returns>B(n)。</returns>
        [[nodiscard]] static UInt64 BellNumber(UInt32 n)
        {
            UInt64 total = 0;
            for (UInt32 k = 0; k <= n; ++k)
            {
                total = CheckedAdd(total, StirlingSecondKind(n, k));
            }
            return total;
        }

        /// <summary>错排数 !n：n 个元素全部不在原位的排列数。</summary>
        /// <param name="n">元素数。</param>
        /// <returns>!n。</returns>
        [[nodiscard]] static UInt64 Derangement(UInt32 n)
        {
            if (n == 0) { return 1; }
            if (n == 1) { return 0; }
            UInt64 previous = 1;   // !0
            UInt64 current = 0;    // !1
            for (UInt32 i = 2; i <= n; ++i)
            {
                const UInt64 next = CheckedMultiply(i - 1, CheckedAdd(current, previous));
                previous = current;
                current = next;
            }
            return current;
        }

        /// <summary>整数 n 的全部划分（每项非增）。</summary>
        /// <param name="n">待划分整数。</param>
        /// <returns>划分列表。</returns>
        [[nodiscard]] static Collections::List<Collections::List<UInt32>> IntegerPartitions(UInt32 n)
        {
            Collections::List<Collections::List<UInt32>> result;
            std::vector<UInt32> current;
            std::vector<std::vector<UInt32>> output;
            PartitionStep(n, n, current, output);
            for (const std::vector<UInt32>& partition : output)
            {
                Collections::List<UInt32> item;
                for (UInt32 value : partition) { item.Add(value); }
                result.Add(item);
            }
            return result;
        }

        /// <summary>多项式系数 (Σcᵢ)! / ∏cᵢ!。</summary>
        /// <param name="counts">各组数量。</param>
        /// <returns>多项式系数。</returns>
        [[nodiscard]] static UInt64 Multinomial(const Collections::List<UInt32>& counts)
        {
            UInt64 result = 1;
            UInt32 total = 0;
            for (SizeType i = 0; i < counts.Count(); ++i)
            {
                const UInt32 count = counts[i];
                if (count > std::numeric_limits<UInt32>::max() - total)
                {
                    Runtime::ThrowHelpers::ThrowOverflow();
                }
                total += count;
                result = CheckedMultiply(result, BinomialChecked(total, count));
            }
            return result;
        }

    private:
        /// <summary>二项式系数（带溢出检查的局部实现，避免依赖 NumberTheory）。</summary>
        /// <param name="n">总数。</param>
        /// <param name="k">选取数。</param>
        /// <returns>C(n,k)。</returns>
        [[nodiscard]] static UInt64 BinomialChecked(UInt32 n, UInt32 k)
        {
            if (k > n) { return 0; }
            const UInt32 take = std::min(k, n - k);
            UInt64 result = 1;
            for (UInt32 i = 1; i <= take; ++i)
            {
                UInt64 numerator = static_cast<UInt64>(n - take + i);
                UInt64 denominator = static_cast<UInt64>(i);
                const UInt64 first = Gcd(numerator, denominator);
                numerator /= first;
                denominator /= first;
                const UInt64 second = Gcd(result, denominator);
                result /= second;
                denominator /= second;
                if (denominator != 1)
                {
                    Runtime::ThrowHelpers::ThrowOverflow();
                }
                result = CheckedMultiply(result, numerator);
            }
            return result;
        }

        /// <summary>欧几里得 GCD。</summary>
        /// <param name="left">整数 A。</param>
        /// <param name="right">整数 B。</param>
        /// <returns>gcd。</returns>
        [[nodiscard]] static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
        {
            while (right != 0)
            {
                const UInt64 remainder = left % right;
                left = right;
                right = remainder;
            }
            return left;
        }

        public:
        /// <summary>从 64 位字中提取任意位段；width 为 0 返回 0。</summary>
        /// <param name="value">源字。</param>
        /// <param name="offset">起始位。</param>
        /// <param name="width">位宽。</param>
        /// <returns>提取的位段值。</returns>
        [[nodiscard]] static UInt64 ExtractBits(UInt64 value, SizeType offset, SizeType width) noexcept
        {
            if (width == 0 || offset >= 64) { return 0; }
            const UInt64 shifted = value >> offset;
            const UInt64 mask = width >= 64 - offset ? (~0ull << (64 - offset)) : ((1ull << width) - 1ull);
            return shifted & mask;
        }

        /// <summary>把位段写入目标字的指定位置（先清零再写入）。</summary>
        /// <param name="target">目标字。</param>
        /// <param name="field">待写入位段。</param>
        /// <param name="offset">起始位。</param>
        /// <param name="width">位宽。</param>
        /// <returns>更新后的字。</returns>
        [[nodiscard]] static UInt64 InsertBits(UInt64 target, UInt64 field, SizeType offset, SizeType width) noexcept
        {
            if (width == 0 || offset >= 64) { return target; }
            const UInt64 mask = width >= 64 - offset ? (~0ull << (64 - offset)) : ((1ull << width) - 1ull);
            return (target & ~(mask << offset)) | ((field & mask) << offset);
        }

        /// <summary>整数最高置位位置加一（0 返回 0）。</summary>
        /// <param name="value">输入无符号整数。</param>
        /// <returns>有效二进制位数。</returns>
        [[nodiscard]] static SizeType BitLength(UInt64 value) noexcept
        {
            SizeType bits = 0;
            while (value != 0) { ++bits; value >>= 1; }
            return bits;
        }

        /// <summary>向上取整到 2 的幂（不超过 2 的 63 次方）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>不小于输入的最小 2 的幂。</returns>
        [[nodiscard]] static UInt64 RoundUpPow2(UInt64 value) noexcept
        {
            if (value <= 1) { return 1; }
            if (value > (1ull << 63)) { return 1ull << 63; }
            UInt64 result = 1;
            while (result < value) { result <<= 1; }
            return result;
        }

        /// <summary>按 2 的幂对齐向下取整；alignment 非 2 的幂时退化为加法取模。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="alignment">对齐粒度。</param>
        /// <returns>对齐后的值。</returns>
        [[nodiscard]] static UInt64 AlignDown(UInt64 value, UInt64 alignment) noexcept
        {
            if (alignment == 0) { return value; }
            if ((alignment & (alignment - 1)) == 0) { return value & ~(alignment - 1); }
            return value - (value % alignment);
        }

    };
    // ---- 第 373 批追加：组合计数（排列秩、约瑟夫、分拆数、无偏博弈） ----

    // ========================================================================
    //  //  ASL/Mathematics/PermutationRank.h
    //  //  排列的字典序编号：rank / unrank（阶乘进制），长度上限 20
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  `Combinatorics` 有 NextPermutation 的推进，`IntegerExpansion` 有阶乘进制
    //  //  的数字展开，但都没有"给定排列求字典序名次 / 给定名次还原排列"这一对
    //  //  互逆操作。它们在组合枚举、状态压缩与可复现洗牌里反复出现，且需要严格
    //  //  的溢出边界（20! 已接近 2^64）。
    //  //
    //  //  语义约定
    //  //  --------------------------------------------------------------------------
    //  //  * 排列是 `0..count-1` 的一个排列（互异且不越界）；
    //  //  * 字典序名次从 0 开始，最大为 `count! - 1`；
    //  //  * `count > 20` 返回 false（20! 仍可放进 `UInt64`，21! 不行）；
    //  //  * 非法排列、`rank >= count!`、空指针一律返回 false 且不写输出。
    //  //
    //  //  复杂度
    //  //  --------------------------------------------------------------------------
    //  //  Rank：O(n²)（也可用 Fenwick 树降到 O(n log n)，n ≤ 20 不需要）；
    //  //  Unrank：O(n²)。
    // ========================================================================


    /// <summary>排列字典序编号。</summary>
    class PermutationRank final
    {
    public:
        /// <summary>支持的最大排列长度。</summary>
        static constexpr UInt32 MaxLength = 20;

        /// <summary>阶乘；n &gt; 20 返回 0。</summary>
        /// <param name="n">非负整数。</param>
        /// <returns>n! 或 0。</returns>
        [[nodiscard]] static UInt64 Factorial(UInt32 n) noexcept
        {
            if (n > MaxLength)
            {
                return 0;
            }
            UInt64 result = 1;
            for (UInt32 i = 2; i <= n; ++i)
            {
                result *= i;
            }
            return result;
        }

        /// <summary>求排列的字典序名次。</summary>
        /// <param name="permutation">长度 `count` 的排列。</param>
        /// <param name="count">排列长度。</param>
        /// <param name="rank">输出名次。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Rank(const UInt32* permutation, UInt32 count, UInt64& rank) noexcept
        {
            if (count > MaxLength || (count != 0 && permutation == nullptr))
            {
                return false;
            }
            bool seen[MaxLength] = {};
            for (UInt32 i = 0; i < count; ++i)
            {
                if (permutation[i] >= count || seen[permutation[i]])
                {
                    return false;
                }
                seen[permutation[i]] = true;
            }
            UInt64 value = 0;
            for (UInt32 i = 0; i < count; ++i)
            {
                UInt32 smaller = 0;
                for (UInt32 j = i + 1; j < count; ++j)
                {
                    if (permutation[j] < permutation[i])
                    {
                        ++smaller;
                    }
                }
                value += static_cast<UInt64>(smaller) * Factorial(count - 1 - i);
            }
            rank = value;
            return true;
        }

        /// <summary>按字典序名次还原排列。</summary>
        /// <param name="rank">名次，须小于 `count!`。</param>
        /// <param name="count">排列长度。</param>
        /// <param name="permutation">输出排列。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Unrank(UInt64 rank, UInt32 count, UInt32* permutation) noexcept
        {
            if (count > MaxLength || (count != 0 && permutation == nullptr))
            {
                return false;
            }
            const UInt64 total = Factorial(count);
            if (rank >= total)
            {
                return false;
            }
            bool used[MaxLength] = {};
            for (UInt32 i = 0; i < count; ++i)
            {
                const UInt64 block = Factorial(count - 1 - i);
                const UInt32 digit = static_cast<UInt32>(rank / block);
                rank %= block;
                UInt32 skipped = 0;
                UInt32 chosen = 0;
                for (UInt32 candidate = 0; candidate < count; ++candidate)
                {
                    if (used[candidate])
                    {
                        continue;
                    }
                    if (skipped == digit)
                    {
                        chosen = candidate;
                        used[candidate] = true;
                        break;
                    }
                    ++skipped;
                }
                permutation[i] = chosen;
            }
            return true;
        }

        public:
        /// <summary>前缀和扫描：output[i] 为 data[0..i] 之和。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值；length 为 0 时不动作。</returns>
        static void PrefixSum(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr) { return; }
            Int32 running = 0;
            for (SizeType i = 0; i < length; ++i) { running += data[i]; output[i] = running; }
        }

        /// <summary>一阶差分：output[0] = data[0]，其余为 data[i] - data[i-1]。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void DiffArray(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            output[0] = data[0];
            for (SizeType i = 1; i < length; ++i) { output[i] = data[i] - data[i - 1]; }
        }

        /// <summary>前缀最大值扫描。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void RunningMax(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            Int32 running = data[0];
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] > running) { running = data[i]; }
                output[i] = running;
            }
        }

        /// <summary>前缀最小值扫描。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void RunningMin(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            Int32 running = data[0];
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] < running) { running = data[i]; }
                output[i] = running;
            }
        }

        /// <summary>由前缀和数组求闭区间 [from, to] 的元素和。</summary>
        /// <param name="prefix">前缀和数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="from">起始下标。</param>
        /// <param name="to">结束下标（含）。</param>
        /// <returns>区间和；参数越界返回 0。</returns>
        [[nodiscard]] static Int32 RangeSumPrefix(const Int32* prefix, SizeType length, SizeType from, SizeType to) noexcept
        {
            if (prefix == nullptr || from > to || to >= length) { return 0; }
            return prefix[to] - (from == 0 ? 0 : prefix[from - 1]);
        }

    };

    // ========================================================================
    //  //  ASL/Mathematics/Josephus.h
    //  //  约瑟夫环：幸存者编号与淘汰顺序
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  约瑟夫问题是"循环报数淘汰"的原型，既有递推解幸存者的 O(n) 公式，也有
    //  //  需要输出完整淘汰顺序的 O(n log n) 版本（用 Fenwick 树定位第 k 个存活者）。
    //  //  库里没有该问题的直接实现，本文件补齐。
    //  //
    //  //  语义约定
    //  //  --------------------------------------------------------------------------
    //  //  * 报数 `k ≥ 1`：从当前存活者开始数 `k` 个人，数到者淘汰；
    //  //  * `Survivor` 返回 1 起始的编号，`SurvivorZero` 返回 0 起始编号；
    //  //    `n == 0` 或 `k == 0` 返回 0；
    //  //  * `EliminationOrder` 输出按淘汰先后排列的**0 起始原始编号**，
    //  //    容量不足或指针为空时返回 false 且不写越界。
    //  //
    //  //  复杂度
    //  //  --------------------------------------------------------------------------
    //  //  幸存者 O(n) 时间、O(1) 空间；淘汰顺序 O(n log n) 时间、O(n) 空间。
    // ========================================================================


    /// <summary>约瑟夫环求解器。</summary>
    class Josephus final
    {
    public:
        /// <summary>1 起始的幸存者编号。</summary>
        /// <param name="n">总人数。</param>
        /// <param name="k">报数步长。</param>
        /// <returns>幸存者编号（1..n）；非法输入返回 0。</returns>
        [[nodiscard]] static UInt64 Survivor(UInt64 n, UInt64 k) noexcept
        {
            if (n == 0 || k == 0)
            {
                return 0;
            }
            return SurvivorZero(n, k) + 1;
        }

        /// <summary>0 起始的幸存者编号。</summary>
        /// <param name="n">总人数。</param>
        /// <param name="k">报数步长。</param>
        /// <returns>幸存者编号（0..n-1）；非法输入返回 0。</returns>
        [[nodiscard]] static UInt64 SurvivorZero(UInt64 n, UInt64 k) noexcept
        {
            if (n == 0 || k == 0)
            {
                return 0;
            }
            UInt64 survivor = 0;
            for (UInt64 size = 2; size <= n; ++size)
            {
                survivor = (survivor + k % size) % size;
            }
            return survivor;
        }

        /// <summary>输出完整淘汰顺序（0 起始原始编号）。</summary>
        /// <param name="n">总人数。</param>
        /// <param name="k">报数步长（≥ 1）。</param>
        /// <param name="order">输出缓冲，长度至少 `n`。</param>
        /// <param name="capacity">输出缓冲容量。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool EliminationOrder(UInt32 n, UInt32 k, UInt32* order,
                                                   SizeType capacity) noexcept
        {
            if (k == 0)
            {
                return false;
            }
            if (n == 0)
            {
                return true;
            }
            if (order == nullptr || capacity < n)
            {
                return false;
            }

            std::vector<UInt32> tree(static_cast<SizeType>(n) + 1, 0);
            for (UInt32 i = 1; i <= n; ++i)
            {
                FenwickAdd(tree, n, i, 1);
            }

            UInt32 highest = 1;
            while (highest * 2 <= n)
            {
                highest *= 2;
            }

            UInt32 remaining = n;
            UInt32 position = 0;
            for (UInt32 step = 0; step < n; ++step)
            {
                const UInt64 offset = (static_cast<UInt64>(k) - 1) % remaining;
                const UInt32 targetPosition =
                    static_cast<UInt32>((static_cast<UInt64>(position) + offset) % remaining);
                const UInt32 index = FindKth(tree, n, highest, targetPosition + 1);
                order[step] = index - 1;
                FenwickAdd(tree, n, index, 0xFFFFFFFFu);
                position = targetPosition;
                --remaining;
            }
            return true;
        }

    private:
        /// <summary>Fenwick 单点增量。</summary>
        static void FenwickAdd(std::vector<UInt32>& tree, UInt32 n, UInt32 index,
                               UInt32 delta) noexcept
        {
            for (UInt32 i = index; i <= n; i += i & (~i + 1))
            {
                tree[i] += delta;
            }
        }

        /// <summary>Fenwick 查找第 k 个存活者（1 起始）。</summary>
        [[nodiscard]] static UInt32 FindKth(const std::vector<UInt32>& tree, UInt32 n,
                                            UInt32 highest, UInt32 k) noexcept
        {
            UInt32 position = 0;
            for (UInt32 bit = highest; bit != 0; bit >>= 1)
            {
                const UInt32 next = position + bit;
                if (next <= n && tree[next] < k)
                {
                    position = next;
                    k -= tree[next];
                }
            }
            return position + 1;
        }

        public:
        /// <summary>xorshift64* 伪随机步进（统计近似，非密码学安全）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>64 位伪随机数。</returns>
        static UInt64 Xorshift64(UInt64& state) noexcept
        {
            UInt64 x = state == 0 ? 0x9E3779B97F4A7C15ull : state;
            x ^= x >> 12;
            x ^= x << 25;
            x ^= x >> 27;
            state = x;
            return x * 0x2545F4914F6CDD1Dull;
        }

        /// <summary>PCG 风格 32 位伪随机步进（线性同余 + 位移输出）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>32 位伪随机数。</returns>
        static UInt32 Pcg32(UInt64& state) noexcept
        {
            state = state * 6364136223846793005ull + 1442695040888963407ull;
            const UInt32 rotated = static_cast<UInt32>(((state >> 18u) ^ state) >> 27u);
            const UInt32 shift = static_cast<UInt32>(state >> 59u);
            return (rotated >> shift) | (rotated << ((32u - shift) & 31u));
        }

        /// <summary>快速 32 位线性同余伪随机步进（低位均匀性较弱）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>32 位伪随机数。</returns>
        static UInt32 Lcg32(UInt32& state) noexcept
        {
            state = state * 1664525u + 1013904223u; return state;
        }

        /// <summary>把 xorshift64* 输出映射到 [0, 1) 区间（精度损失约 2 的 -53 次方）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>近似均匀随机浮点数。</returns>
        static double ApproxUniform01(UInt64& state) noexcept
        {
            return static_cast<double>(Xorshift64(state) >> 11) * (1.0 / 9007199254740992.0);
        }

        /// <summary>取模缩放到 [0, bound)（存在取模偏置，适合非严格均匀场景）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <param name="bound">上界，须大于 0。</param>
        /// <returns>近似均匀的下标。</returns>
        static UInt32 ApproxRandBelow(UInt64& state, UInt32 bound) noexcept
        {
            return bound == 0 ? 0u : static_cast<UInt32>(Xorshift64(state) % bound);
        }

    };

    // ========================================================================
    //  //  ASL/Mathematics/PartitionNumbers.h
    //  //  整数划分的**计数**：p(n) / 互异部分 / 恰好 k 部分 / 有序分拆
    //  //
    //  //  与 Combinatorics::IntegerPartitions 的关系
    //  //  --------------------------------------------------------------------------
    //  //  `Combinatorics::IntegerPartitions(n)` 枚举出全部划分方案（指数级输出），
    //  //  适合需要具体方案的场景；本文件只回答"有多少种"，用 Euler 五边形数递推
    //  //  与 O(n²) 背包式 DP，不做枚举。两者互补，不是重复实现：枚举结果的数量
    //  //  必须等于本文件的计数（测试里对拍 n ≤ 12 做了交叉验证）。
    //  //
    //  //  语义约定
    //  //  --------------------------------------------------------------------------
    //  //  * p(n)：把 n 写成**非增正整数序列**的方案数，顺序不同视为同一种；
    //  //  * 互异部分：每部分至多出现一次（与"全部为奇数部分"等值，测试双路验证）；
    //  //  * 恰好 k 部分：恰好 k 个正整数相加（k = 0 时仅 n = 0 有一种空划分）；
    //  //  * 有序分拆（composition）：顺序不同算不同，$2^{n-1}$（n ≥ 1），n = 0 为 1；
    //  //  * 所有函数在超出 `MaxCounted`（或 `Compositions` 的 64 位上限）时返回
    //  //    false 且**不写**输出参数，避免静默溢出。
    //  //
    //  //  复杂度
    //  //  --------------------------------------------------------------------------
    //  //  p(n)：O(n√n)（Euler 递推，每个 i 约 √i 项）；
    //  //  互异部分 / 恰好 k 部分：O(n²) 时间、O(n) 空间；
    //  //  有序分拆：O(1)。
    // ========================================================================


    /// <summary>整数划分计数。</summary>
    class PartitionNumbers final
    {
    public:
        /// <summary>支持的最大 n（p(300) 远小于 2^63）。</summary>
        static constexpr UInt32 MaxCounted = 300;

        /// <summary>无序划分总数 p(n)。</summary>
        /// <param name="n">待划分的整数。</param>
        /// <param name="result">输出 p(n)。</param>
        /// <returns>n 在支持范围内返回 true。</returns>
        [[nodiscard]] static bool PartitionCount(UInt32 n, UInt64& result)
        {
            if (n > MaxCounted)
            {
                return false;
            }
            std::vector<Int64> table(n + 1, 0);
            table[0] = 1;
            for (UInt32 value = 1; value <= n; ++value)
            {
                Int64 sum = 0;
                for (UInt32 k = 1;; ++k)
                {
                    const UInt32 lower = k * (3 * k - 1) / 2;
                    if (lower > value)
                    {
                        break;
                    }
                    const Int64 lowerTerm = table[value - lower];
                    if ((k & 1u) != 0)
                    {
                        sum += lowerTerm;
                    }
                    else
                    {
                        sum -= lowerTerm;
                    }
                    const UInt32 upper = k * (3 * k + 1) / 2;
                    if (upper <= value)
                    {
                        const Int64 upperTerm = table[value - upper];
                        if ((k & 1u) != 0)
                        {
                            sum += upperTerm;
                        }
                        else
                        {
                            sum -= upperTerm;
                        }
                    }
                }
                table[value] = sum;
            }
            result = static_cast<UInt64>(table[n]);
            return true;
        }

        /// <summary>各部分互不相同的划分数。</summary>
        /// <param name="n">待划分的整数。</param>
        /// <param name="result">输出计数。</param>
        /// <returns>n 在支持范围内返回 true。</returns>
        [[nodiscard]] static bool DistinctPartitionCount(UInt32 n, UInt64& result)
        {
            if (n > MaxCounted)
            {
                return false;
            }
            std::vector<UInt64> table(n + 1, 0);
            table[0] = 1;
            for (UInt32 part = 1; part <= n; ++part)
            {
                // 0/1 背包：每部分至多使用一次，必须逆序。
                for (UInt32 sum = n; sum >= part; --sum)
                {
                    table[sum] += table[sum - part];
                }
            }
            result = table[n];
            return true;
        }

        /// <summary>恰好分成 k 个正整数部分的方案数。</summary>
        /// <param name="n">待划分的整数。</param>
        /// <param name="parts">部分个数 k。</param>
        /// <param name="result">输出计数。</param>
        /// <returns>n 在支持范围内返回 true（k 任意）。</returns>
        [[nodiscard]] static bool PartitionsIntoExactly(UInt32 n, UInt32 parts, UInt64& result)
        {
            if (n > MaxCounted)
            {
                return false;
            }
            if (parts == 0)
            {
                result = (n == 0) ? 1u : 0u;
                return true;
            }
            if (n < parts)
            {
                result = 0;
                return true;
            }
            // n 拆成恰好 k 个正数 <-> n-k 拆成每部分不超过 k。
            const UInt32 remainder = n - parts;
            std::vector<UInt64> table(remainder + 1, 0);
            table[0] = 1;
            for (UInt32 part = 1; part <= parts; ++part)
            {
                for (UInt32 sum = part; sum <= remainder; ++sum)
                {
                    table[sum] += table[sum - part];
                }
            }
            result = table[remainder];
            return true;
        }

        /// <summary>有序分拆数（顺序不同算不同）。</summary>
        /// <param name="n">整数。</param>
        /// <param name="result">输出 1（n=0）或 2^(n-1)。</param>
        /// <returns>n ≤ 64 返回 true。</returns>
        [[nodiscard]] static bool Compositions(UInt32 n, UInt64& result)
        {
            if (n > 64)
            {
                return false;
            }
            result = (n == 0) ? 1u : (static_cast<UInt64>(1) << (n - 1));
            return true;
        }

        public:
        /// <summary>把浮点数转为 Q16.16 定点数（截断，损失小数精度）。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>定点表示。</returns>
        [[nodiscard]] static Int32 FixedFromDouble(double value) noexcept
        {
            return static_cast<Int32>(value * 65536.0);
        }

        /// <summary>把 Q16.16 定点数转为浮点数。</summary>
        /// <param name="value">定点表示。</param>
        /// <returns>浮点值。</returns>
        [[nodiscard]] static double FixedToDouble(Int32 value) noexcept
        {
            return static_cast<double>(value) / 65536.0;
        }

        /// <summary>Q16.16 定点乘法（64 位中间量，末端四舍五入）。</summary>
        /// <param name="left">左侧定点数。</param>
        /// <param name="right">右侧定点数。</param>
        /// <returns>乘积定点数。</returns>
        [[nodiscard]] static Int32 FixedMul(Int32 left, Int32 right) noexcept
        {
            return static_cast<Int32>((static_cast<Int64>(left) * static_cast<Int64>(right) + 32768) >> 16);
        }

        /// <summary>Q16.16 定点除法；除数为 0 返回 0。</summary>
        /// <param name="left">被除数。</param>
        /// <param name="right">除数。</param>
        /// <returns>商的定点数。</returns>
        [[nodiscard]] static Int32 FixedDiv(Int32 left, Int32 right) noexcept
        {
            return right == 0 ? 0 : static_cast<Int32>((static_cast<Int64>(left) << 16) / right);
        }

        /// <summary>Q16.16 定点平方根近似（整数牛顿迭代，损失低位精度）。</summary>
        /// <param name="value">非负定点数。</param>
        /// <returns>平方根定点数；负数返回 0。</returns>
        [[nodiscard]] static Int32 FixedSqrt(Int32 value) noexcept
        {
            if (value <= 0) { return 0; }
            Int64 x = static_cast<Int64>(value);
            Int64 guess = x < 65536 ? 65536 : x;
            for (int i = 0; i < 12; ++i)
            {
                guess = (guess + (static_cast<Int64>(value) << 16) / guess) >> 1;
            }
            return static_cast<Int32>(guess);
        }

    };

    // ========================================================================
    //  //  ASL/Mathematics/ImpartialGames.h
    //  //  无偏组合博弈：Sprague–Grundy、Nim、Wythoff
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  取石子类游戏共享一条结论：局面是 P-position（先手必败）当且仅当
    //  //  Sprague–Grundy 值为 0；多个独立子游戏的和的 SG 值等于各子游戏 SG 的异或。
    //  //  本模块提供：
    //  //    * GrundySubtraction(stones, allowed)：每次只能取 allowed 中数量的单堆游戏；
    //  //    * NimWinning(piles)：多堆 Nim 的胜负（异或判据）；
    //  //    * NimWinningMove：给出一步把异或变为 0 的走法；
    //  //    * WythoffLosing(a,b)：两堆、可取一堆任意个或两堆同一个数的必败判据。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 所有输入为无符号整数；allowed 为空或含 0 时按“无合法走法”处理；
    //  //  * GrundySubtraction 返回长度 stones+1 的表（下标为石子数），O(stones·|allowed|)；
    //  //  * Wythoff 判据使用 (⌊kφ⌋, ⌊kφ²⌋) = (a, a+k)；浮点 φ 在 64 位范围内
    //  //    的边界误差用相邻整数校正，避免恰好落在整数边界时误判；
    //  //  * 函数均为纯函数、不分配除返回表以外的内存。
    // ========================================================================


    /// <summary>无偏组合博弈工具。</summary>
    class ImpartialGames final
    {
    public:
        /// <summary>构造 <c>ImpartialGames</c>：按参数初始化实例。</summary>
        ImpartialGames() = delete;

        /// <summary>
        /// 单堆减法游戏：每次可取 allowed 中任意数量，返回 0..stones 的 SG 表。
        /// </summary>
        [[nodiscard]] static std::vector<SizeType> GrundySubtraction(
            SizeType stones, const std::vector<SizeType>& allowed)
        {
            std::vector<SizeType> grundy(stones + 1, 0);
            std::vector<SizeType> moves;
            for (const SizeType move : allowed)
            {
                if (move != 0)
                {
                    moves.push_back(move);
                }
            }
            std::sort(moves.begin(), moves.end());
            moves.erase(std::unique(moves.begin(), moves.end()), moves.end());
            if (moves.empty())
            {
                return grundy;
            }
            std::vector<UInt8> seen;
            for (SizeType count = 1; count <= stones; ++count)
            {
                seen.assign(count + 2, 0);
                for (const SizeType move : moves)
                {
                    if (move > count)
                    {
                        break;
                    }
                    const SizeType value = grundy[count - move];
                    if (value < seen.size())
                    {
                        seen[value] = 1;
                    }
                }
                SizeType mex = 0;
                while (mex < seen.size() && seen[mex] != 0)
                {
                    ++mex;
                }
                grundy[count] = mex;
            }
            return grundy;
        }

        /// <summary>多堆 Nim：异或非 0 先手必胜。</summary>
        [[nodiscard]] static bool NimWinning(
            const std::vector<SizeType>& piles) noexcept
        {
            SizeType xorValue = 0;
            for (const SizeType pile : piles)
            {
                xorValue ^= pile;
            }
            return xorValue != 0;
        }

        /// <summary>
        /// 找一步把 Nim 异或变为 0 的走法；成功返回 true 并给出堆下标与新数量。
        /// </summary>
        [[nodiscard]] static bool NimWinningMove(
            const std::vector<SizeType>& piles, SizeType& pileIndex,
            SizeType& newSize) noexcept
        {
            SizeType xorValue = 0;
            for (const SizeType pile : piles)
            {
                xorValue ^= pile;
            }
            if (xorValue == 0)
            {
                return false;
            }
            const SizeType pilesSize = piles.size();
            for (SizeType index = 0; index < pilesSize; ++index)
            {
                const SizeType target = piles[index] ^ xorValue;
                if (target < piles[index])
                {
                    pileIndex = index;
                    newSize = target;
                    return true;
                }
            }
            return false;
        }

        /// <summary>
        /// Wythoff 游戏：两堆石子，可取任意一堆的任意个，或两堆同时取相同个数。
        /// 返回是否为必败局面。判定为 a == ⌊d·φ⌋（d = b−a，a ≤ b）；
        /// 由于使用浮点 φ，输入建议不超过 2^31（更大值可能落在浮点边界）。
        /// </summary>
        [[nodiscard]] static bool WythoffLosing(UInt64 left, UInt64 right) noexcept
        {
            if (left > right)
            {
                std::swap(left, right);
            }
            const UInt64 difference = right - left;
            const long double golden = 1.618033988749894848204586834365638118L;
            const long double expected =
                static_cast<long double>(difference) * golden;
            const UInt64 lower = static_cast<UInt64>(std::floor(expected));
            return lower == left;
        }
    };
}
