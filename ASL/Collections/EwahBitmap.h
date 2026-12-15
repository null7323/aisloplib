#pragma once

// ============================================================================
//  ASL/Collections/EwahBitmap.h
//  EWAH 压缩位图：字对齐游程 + 位图块，支持 Set/Get/Count 与按位与/或
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/RoaringBitmap.h 用"按高 16 位分桶 + 容器内 array/bitmap"压缩，
//  适合随机分散的稀疏位。EWAH（Explicit Word Aligned Hybrid）按 64 位字游程
//  压缩：连续相同的全 0/全 1 字只存一个计数字，混合字存原始位模式。对"大片连续
//  0 + 少量稠密区"的倒排索引/日志位图，EWAH 的压缩率与顺序扫描速度更好。
//  两者算法不同，本文件不替代 RoaringBitmap。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 字长 64 位；每个运行块记录 (64 位字, 重复次数)，重复次数 >1 才压缩；
//  * Set/Get 按字下标线性扫描运行块（顺序友好），Count 返回置位数；
//  * And/Or 先把两图展开为等长字数组再逐字运算并重新压缩。
//
//  边界
//  --------------------------------------------------------------------------
//  容量按 64 位向上对齐；越界 Set/Get 返回 false / 0；空位图 Count=0。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>EWAH 压缩位图。</summary>
    class EwahBitmap final
    {
    private:
        /// <summary>一个运行块：某 64 位字重复 runLength 次。</summary>
        struct Run
        {
            /// <summary>64 位字值。</summary>
            UInt64 Word = 0;
            /// <summary>重复次数（>=1）。</summary>
            SizeType Length = 0;
        };

        /// <summary>逻辑容量（位）。</summary>
        SizeType capacity_ = 0;
        /// <summary>运行块列表。</summary>
        std::vector<Run> runs_;

        /// <summary>逻辑字数（向上取整）。</summary>
        [[nodiscard]] SizeType WordCount() const noexcept
        {
            return capacity_ == 0 ? 0 : (capacity_ + 63) / 64;
        }

        /// <summary>把位图展开成 64 位字数组。</summary>
        /// <returns>长度等于 WordCount() 的字数组。</returns>
        [[nodiscard]] std::vector<UInt64> Expand() const
        {
            std::vector<UInt64> words(WordCount(), 0);
            SizeType position = 0;
            for (const Run& run : runs_)
            {
                for (SizeType k = 0; k < run.Length && position < words.size(); ++k, ++position)
                {
                    words[position] = run.Word;
                }
            }
            return words;
        }

        /// <summary>把字数组压缩成运行块。</summary>
        /// <param name="words">字数组。</param>
        void Compress(const std::vector<UInt64>& words)
        {
            runs_.clear();
            for (const UInt64 word : words)
            {
                if (!runs_.empty() && runs_.back().Word == word)
                {
                    ++runs_.back().Length;
                }
                else
                {
                    runs_.push_back(Run{word, 1});
                }
            }
        }

    public:
        /// <summary>构造指定容量的空位图。</summary>
        /// <param name="capacity">位数。</param>
        explicit EwahBitmap(SizeType capacity = 0)
            : capacity_(capacity)
        {
        }

        /// <summary>设置某位。</summary>
        /// <param name="bit">位下标。</param>
        /// <returns>合法返回 true。</returns>
        bool Set(SizeType bit)
        {
            if (bit >= capacity_)
            {
                return false;
            }
            const SizeType wordIndex = bit / 64;
            const UInt64 mask = 1ull << (bit % 64);
            std::vector<UInt64> words = Expand();
            words[wordIndex] |= mask;
            Compress(words);
            return true;
        }

        /// <summary>读取某位。</summary>
        /// <param name="bit">位下标。</param>
        /// <returns>置位返回 true；越界返回 false。</returns>
        [[nodiscard]] bool Get(SizeType bit) const
        {
            if (bit >= capacity_)
            {
                return false;
            }
            const SizeType wordIndex = bit / 64;
            const UInt64 mask = 1ull << (bit % 64);
            SizeType position = 0;
            for (const Run& run : runs_)
            {
                if (wordIndex < position + run.Length)
                {
                    return (run.Word & mask) != 0;
                }
                position += run.Length;
            }
            return false;
        }

        /// <summary>置位总数。</summary>
        /// <returns>置位数。</returns>
        [[nodiscard]] SizeType Count() const
        {
            SizeType total = 0;
            for (const Run& run : runs_)
            {
                SizeType popcount = 0;
                UInt64 word = run.Word;
                while (word != 0)
                {
                    word &= word - 1;
                    ++popcount;
                }
                total += popcount * run.Length;
            }
            // 末字的高位属于对齐填充，不算容量内
            if (capacity_ % 64 != 0 && !runs_.empty())
            {
                const SizeType validBits = capacity_ % 64;
                UInt64 tailMask = (validBits == 64) ? ~0ull : ((1ull << validBits) - 1);
                const Run& tail = runs_.back();
                SizeType tailPop = 0;
                UInt64 word = tail.Word & ~tailMask;
                while (word != 0)
                {
                    word &= word - 1;
                    ++tailPop;
                }
                total -= tailPop;
            }
            return total;
        }

        /// <summary>按位与（要求容量相同）。</summary>
        /// <param name="other">另一位图。</param>
        /// <returns>结果与。</returns>
        [[nodiscard]] EwahBitmap And(const EwahBitmap& other) const
        {
            const SizeType n = std::min(WordCount(), other.WordCount());
            std::vector<UInt64> a = Expand();
            std::vector<UInt64> b = other.Expand();
            std::vector<UInt64> result(n);
            for (SizeType i = 0; i < n; ++i)
            {
                result[i] = a[i] & b[i];
            }
            EwahBitmap out(capacity_ < other.capacity_ ? capacity_ : other.capacity_);
            out.Compress(result);
            return out;
        }

        /// <summary>按位或（容量取较大者）。</summary>
        /// <param name="other">另一位图。</param>
        /// <returns>结果或。</returns>
        [[nodiscard]] EwahBitmap Or(const EwahBitmap& other) const
        {
            const SizeType n = std::max(WordCount(), other.WordCount());
            std::vector<UInt64> a = Expand();
            std::vector<UInt64> b = other.Expand();
            a.resize(n, 0);
            b.resize(n, 0);
            std::vector<UInt64> result(n);
            for (SizeType i = 0; i < n; ++i)
            {
                result[i] = a[i] | b[i];
            }
            EwahBitmap out(capacity_ > other.capacity_ ? capacity_ : other.capacity_);
            out.Compress(result);
            return out;
        }

        /// <summary>容量。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity_;
        }

        /// <summary>运行块数（用于观察压缩率）。</summary>
        /// <returns>运行块数。</returns>
        [[nodiscard]] SizeType RunCount() const noexcept
        {
            return runs_.size();
        }

        /// <summary>清空所有位。</summary>
        void Clear()
        {
            runs_.clear();
        }
    };
}  // namespace ASL::Collections
