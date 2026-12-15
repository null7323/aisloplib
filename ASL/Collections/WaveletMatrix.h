#pragma once

// ============================================================================
//  ASL/Collections/WaveletMatrix.h
//  小波矩阵：区间第 k 小、区间 ≤ 值计数，O(log σ) 单次查询
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/SegmentTree.h、FenwickTree 处理"下标区间 + 可交换聚合"，
//  但"区间内第 k 小 / 值域计数"要在值域上再切一层。小波矩阵把序列按每一位
//  稳定划分成 0/1 两段并在每层记录前缀零计数，用 O(n log σ) 空间换来
//  O(log σ) 的区间第 k 小与值域计数，是静态区间统计的标准结构。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 值域上界取构造时的 maximumValue，层数 = 其二进制位宽；
//  * 每层 zerosPrefix_[level][i] = 前 i 个元素中该位为 0 的个数；
//  * 查询按下标区间 [left,right]（闭）在每层折算到 0/1 子段，第 k 小按
//    "零段容量是否够 k" 决定走向；
//  * 计数 ≤ value 用同层前缀计数逐位累加 0 段贡献。
//
//  边界
//  --------------------------------------------------------------------------
//  值必须是非负整数（调用方保证）；k 越界 / 区间非法 / value < 0 时返回 0 或
//  由 bool 返回体现失败，不抛异常。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Collections
{
    /// <summary>小波矩阵：静态序列的区间第 k 小与值域计数。</summary>
    template <typename T>
    class WaveletMatrix final
    {
    private:
        /// <summary>层数（值域二进制位宽）。</summary>
        SizeType levels_ = 0;
        /// <summary>序列长度。</summary>
        SizeType length_ = 0;
        /// <summary>值域上界。</summary>
        T maximum_ = 0;
        /// <summary>每层前缀零计数，尺寸 [levels_][length_+1]。</summary>
        std::vector<std::vector<SizeType>> zerosPrefix_;
        /// <summary>每层零元素个数，用于把下标折算到 1 段。</summary>
        std::vector<SizeType> zeroCount_;

    public:
        /// <summary>从一段非负整数建矩阵。</summary>
        /// <typeparam name="Iterator">随机访问迭代器类型。</typeparam>
        /// <param name="first">首元素。</param>
        /// <param name="last">尾后元素。</param>
        template <typename Iterator>
        void Build(Iterator first, Iterator last)
        {
            length_ = static_cast<SizeType>(last - first);
            std::vector<T> current;
            current.reserve(length_);
            maximum_ = 0;
            for (Iterator it = first; it != last; ++it)
            {
                const T value = static_cast<T>(*it);
                current.push_back(value);
                if (value > maximum_)
                {
                    maximum_ = value;
                }
            }

            levels_ = 0;
            for (T probe = maximum_; probe != 0; probe >>= 1)
            {
                ++levels_;
            }
            zerosPrefix_.assign(levels_, {});
            zeroCount_.assign(levels_, 0);
            if (levels_ == 0)
            {
                return;   // 所有值都是 0，无层可建
            }

            for (SizeType level = 0; level < levels_; ++level)
            {
                const SizeType bitIndex = levels_ - 1 - level;
                std::vector<SizeType>& prefix = zerosPrefix_[level];
                prefix.assign(length_ + 1, 0);
                std::vector<T> zeros;
                std::vector<T> ones;
                zeros.reserve(length_);
                ones.reserve(length_);
                for (SizeType i = 0; i < length_; ++i)
                {
                    const bool isZero = ((current[i] >> bitIndex) & static_cast<T>(1)) == 0;
                    prefix[i + 1] = prefix[i] + (isZero ? 1u : 0u);
                    (isZero ? zeros : ones).push_back(current[i]);
                }
                zeroCount_[level] = zeros.size();
                zeros.insert(zeros.end(), ones.begin(), ones.end());
                current.swap(zeros);
            }
        }

        /// <summary>查询闭区间 [left,right] 内第 k 小（k 从 1 开始）。</summary>
        /// <param name="left">左端（含）。</param>
        /// <param name="right">右端（含）。</param>
        /// <param name="k">名次，1 表示最小。</param>
        /// <param name="output">第 k 小的值。</param>
        /// <returns>参数合法返回 true。</returns>
        bool KthSmallest(SizeType left, SizeType right, SizeType k, T& output) const
        {
            output = 0;
            if (left > right || right >= length_ || k == 0 || k > right - left + 1)
            {
                return false;
            }
            SizeType low = left;
            SizeType high = right + 1;   // 半开区间 [low, high)
            T value = 0;
            for (SizeType level = 0; level < levels_; ++level)
            {
                const SizeType zerosBeforeLow = zerosPrefix_[level][low];
                const SizeType zerosBeforeHigh = zerosPrefix_[level][high];
                const SizeType zerosInRange = zerosBeforeHigh - zerosBeforeLow;
                if (k <= zerosInRange)
                {
                    low = zerosBeforeLow;
                    high = zerosBeforeHigh;
                }
                else
                {
                    k -= zerosInRange;
                    const SizeType bitIndex = levels_ - 1 - level;
                    value |= (static_cast<T>(1) << bitIndex);
                    low = zeroCount_[level] + (low - zerosBeforeLow);
                    high = zeroCount_[level] + (high - zerosBeforeHigh);
                }
            }
            output = value;
            return true;
        }

        /// <summary>统计闭区间 [left,right] 中 ≤ value 的元素个数。</summary>
        /// <param name="left">左端（含）。</param>
        /// <param name="right">右端（含）。</param>
        /// <param name="value">阈值。</param>
        /// <returns>满足条件的元素个数；参数非法返回 0。</returns>
        [[nodiscard]] SizeType CountLessEqual(SizeType left, SizeType right, T value) const
        {
            if (left > right || right >= length_ || value < 0)
            {
                return 0;
            }
            SizeType low = left;
            SizeType high = right + 1;
            SizeType total = 0;
            for (SizeType level = 0; level < levels_; ++level)
            {
                const SizeType zerosBeforeLow = zerosPrefix_[level][low];
                const SizeType zerosBeforeHigh = zerosPrefix_[level][high];
                const SizeType zerosInRange = zerosBeforeHigh - zerosBeforeLow;
                const SizeType bitIndex = levels_ - 1 - level;
                const bool wantZero = ((value >> bitIndex) & static_cast<T>(1)) == 0;
                if (wantZero)
                {
                    // 该位阈值是 0：只能走 0 段
                    low = zerosBeforeLow;
                    high = zerosBeforeHigh;
                }
                else
                {
                    // 该位阈值是 1：0 段全部 ≤，累加后走 1 段
                    total += zerosInRange;
                    low = zeroCount_[level] + (low - zerosBeforeLow);
                    high = zeroCount_[level] + (high - zerosBeforeHigh);
                }
                if (low >= high)
                {
                    return total;
                }
            }
            total += high - low;   // 走到叶子：剩下的都等于 value
            return total;
        }

        /// <summary>序列长度。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return length_;
        }

        /// <summary>值域上界。</summary>
        /// <returns>构造时最大元素。</returns>
        [[nodiscard]] T Maximum() const noexcept
        {
            return maximum_;
        }
    };
}  // namespace ASL::Collections
