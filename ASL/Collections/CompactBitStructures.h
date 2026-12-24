#pragma once

// ============================================================================
//  ASL/Collections/CompactBitStructures.h
//  紧凑位结构：RankSelectBitvector / BitSet2D / RoaringBitmap / BitpackedVector
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  四种结构都用位打包节省空间：秩/选择位向量、二维位图、Roaring 位图、位压缩向量。
//  共享「64 位字 + popcount + 边界字处理」的骨架。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace ASL::Collections
{
    // ========================================================================
    //  //  ASL/Collections/RankSelectBitvector.h
    //  //  简洁位向量：rank1(pos) 与 select1(k)，O(1)/O(log n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 下有 DynamicBitset / PackedBitset / RoaringBitmap / EwahBitmap /
    //  //  BitSet2D，但都只支持"取位/置位/计数"，不支持**前缀秩**与**第 k 个 1 的位置**。
    //  //  这两个操作是简洁数据结构（ succinct tree、FM-index、小波矩阵）的基础。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 位存在 32 位字数组；rank1(pos) 用前缀字计数和 + 末字 popcount；
    //  //  * select1(k) 先在字级计数数组上二分找到所在字，再逐位扫描定位；
    //  //  *构造时一次性算好字级前缀和，查询不修改状态。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  pos 范围 [0, bitCount]；k 范围 [0, ones-1]；越界返回 -1/0。
    // ========================================================================


    /// <summary>支持 rank/select 的位向量。</summary>
    class RankSelectBitvector final
    {
    private:
        /// <summary>位数据（32 位字）。</summary>
        std::vector<UInt32> words_;
        /// <summary>有效位数。</summary>
        SizeType bitCount_ = 0;
        /// <summary>字级前缀 1 计数，prefix_[i] = 前 i 个字的 1 数。</summary>
        std::vector<SizeType> prefix_;
        /// <summary>总 1 数。</summary>
        SizeType ones_ = 0;

    public:
        /// <summary>从字数组构造。</summary>
        /// <param name="words">32 位字。</param>
        /// <param name="wordCount">字数。</param>
        RankSelectBitvector(const UInt32* words, SizeType wordCount)
        {
            words_.assign(words, words + wordCount);
            bitCount_ = wordCount * 32;
            prefix_.assign(wordCount + 1, 0);
            for (SizeType i = 0; i < wordCount; ++i)
            {
                UInt32 value = words_[i];
                SizeType count = 0;
                while (value != 0)
                {
                    value &= value - 1;
                    ++count;
                }
                prefix_[i + 1] = prefix_[i] + count;
            }
            ones_ = prefix_[wordCount];
        }

        /// <summary>前置 1 的个数。</summary>
        /// <param name="position">位置（0..bitCount）。</param>
        /// <returns>rank1(position)；越界返回 0。</returns>
        [[nodiscard]] SizeType Rank1(SizeType position) const
        {
            if (position > bitCount_)
            {
                return 0;
            }
            const SizeType wordIndex = position / 32;
            const SizeType offset = position % 32;
            SizeType result = prefix_[wordIndex];
            if (offset > 0)
            {
                const UInt32 mask = (offset == 32) ? ~0u : ((1u << offset) - 1);
                UInt32 value = words_[wordIndex] & mask;
                while (value != 0)
                {
                    value &= value - 1;
                    ++result;
                }
            }
            return result;
        }

        /// <summary>第 k 个 1 的下标（0 起）。</summary>
        /// <param name="k">次序。</param>
        /// <returns>下标；不存在返回 npos。</returns>
        [[nodiscard]] SizeType Select1(SizeType k) const
        {
            if (k >= ones_)
            {
                return static_cast<SizeType>(-1);
            }
            // 找最小的 wordIndex 使 prefix_[wordIndex+1] > k
            SizeType low = 0;
            SizeType high = words_.size();
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (prefix_[mid + 1] <= k)
                {
                    low = mid + 1;
                }
                else
                {
                    high = mid;
                }
            }
            SizeType remaining = k - prefix_[low] + 1;
            for (SizeType bit = 0; bit < 32; ++bit)
            {
                if ((words_[low] & (1u << bit)) != 0)
                {
                    --remaining;
                    if (remaining == 0)
                    {
                        return low * 32 + bit;
                    }
                }
            }
            return static_cast<SizeType>(-1);
        }

        /// <summary>有效位数。</summary>
        [[nodiscard]] SizeType BitCount() const noexcept { return bitCount_; }
        /// <summary>置位数。</summary>
        [[nodiscard]] SizeType Ones() const noexcept { return ones_; }
    };

    // ========================================================================
    //  //  ASL/Collections/BitSet2D.h
    //  //  二维位图：行/列计数与随机访问，用于稀疏矩阵标记、位图索引、游戏网格
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 下的 DynamicBitset / PackedBitset / RoaringBitmap / EwahBitmap
    //  //  都是一维位集合。二维场景（棋盘、栅格地图、关系矩阵、协方差稀疏结构）
    //  //  用一维位图要么手动算 row*cols+col，要么每次遍历全表统计行列数。本文件
    //  //  提供按 (row,col) 寻址、行/列计数 O(1)（用每行每列的计数缓存）的二维位图。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 每个 64 位字存一行的一段；行列计数用独立的计数器数组增量维护；
    //  //  * Set(row,col) 幂等（重复设置不重复计数）；Get 读位；
    //  //  * RowCount / ColumnCount 直接返回缓存值 O(1)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  越界 Set/Get 返回 false/0；rows/cols 至少 1；Clear 重置计数。
    // ========================================================================


    /// <summary>二维位图（行主序，行列计数缓存）。</summary>
    class BitSet2D final
    {
    private:
        /// <summary>行数。</summary>
        SizeType rows_ = 0;
        /// <summary>列数。</summary>
        SizeType cols_ = 0;
        /// <summary>每行的 64 位字数。</summary>
        SizeType wordsPerRow_ = 0;
        /// <summary>位存储。</summary>
        std::vector<UInt64> words_;
        /// <summary>每行置位数。</summary>
        std::vector<UInt32> rowCounts_;
        /// <summary>每列置位数。</summary>
        std::vector<UInt32> colCounts_;
        /// <summary>总置位数。</summary>
        SizeType total_ = 0;

    public:
        /// <summary>构造二维位图。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        BitSet2D(SizeType rows, SizeType cols)
            : rows_(rows < 1 ? 1 : rows)
            , cols_(cols < 1 ? 1 : cols)
            , wordsPerRow_((cols_ + 63) / 64)
            , words_(rows_ * wordsPerRow_, 0)
            , rowCounts_(rows_, 0)
            , colCounts_(cols_, 0)
        {
        }

        /// <summary>设置一位（幂等）。</summary>
        /// <param name="row">行。</param>
        /// <param name="col">列。</param>
        /// <returns>合法返回 true。</returns>
        bool Set(SizeType row, SizeType col)
        {
            if (row >= rows_ || col >= cols_)
            {
                return false;
            }
            UInt64& word = words_[row * wordsPerRow_ + col / 64];
            const UInt64 mask = 1ull << (col % 64);
            if ((word & mask) == 0)
            {
                word |= mask;
                ++rowCounts_[row];
                ++colCounts_[col];
                ++total_;
            }
            return true;
        }

        /// <summary>读取一位。</summary>
        /// <param name="row">行。</param>
        /// <param name="col">列。</param>
        /// <returns>置位返回 true；越界返回 false。</returns>
        [[nodiscard]] bool Get(SizeType row, SizeType col) const
        {
            if (row >= rows_ || col >= cols_)
            {
                return false;
            }
            const UInt64 word = words_[row * wordsPerRow_ + col / 64];
            return (word & (1ull << (col % 64))) != 0;
        }

        /// <summary>清除一位。</summary>
        /// <param name="row">行。</param>
        /// <param name="col">列。</param>
        /// <returns>合法返回 true。</returns>
        bool Reset(SizeType row, SizeType col)
        {
            if (row >= rows_ || col >= cols_)
            {
                return false;
            }
            UInt64& word = words_[row * wordsPerRow_ + col / 64];
            const UInt64 mask = 1ull << (col % 64);
            if ((word & mask) != 0)
            {
                word &= ~mask;
                --rowCounts_[row];
                --colCounts_[col];
                --total_;
            }
            return true;
        }

        /// <summary>总置位数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return total_; }
        /// <summary>某行置位数。</summary>
        [[nodiscard]] UInt32 RowCount(SizeType row) const
        {
            return row < rows_ ? rowCounts_[row] : 0;
        }
        /// <summary>某列置位数。</summary>
        [[nodiscard]] UInt32 ColumnCount(SizeType col) const
        {
            return col < cols_ ? colCounts_[col] : 0;
        }
        /// <summary>行数。</summary>
        [[nodiscard]] SizeType Rows() const noexcept { return rows_; }
        /// <summary>列数。</summary>
        [[nodiscard]] SizeType Columns() const noexcept { return cols_; }

        /// <summary>清空所有位与计数。</summary>
        void Clear()
        {
            for (auto& word : words_)
            {
                word = 0;
            }
            for (auto& count : rowCounts_)
            {
                count = 0;
            }
            for (auto& count : colCounts_)
            {
                count = 0;
            }
            total_ = 0;
        }
    };

    // ========================================================================
    //  RoaringBitmap
    // ========================================================================


    /// <summary>类型 <c>RoaringBitmap</c>：职责与用法见下列公开成员。</summary>
    class RoaringBitmap
    {
    private:
        std::vector<UInt32> values;

        static bool ReadVarUInt(const std::vector<UInt8>& data, SizeType& offset, UInt64& value)
        {
            value = 0;
            for (UInt32 shift = 0; shift < 64; shift += 7)
            {
                if (offset >= data.size()) return false;
                UInt8 byte = data[offset++];
                if (shift == 63 && (byte & 0xFE) != 0) return false;
                value |= static_cast<UInt64>(byte & 0x7F) << shift;
                if ((byte & 0x80) == 0) return true;
            }
            return false;
        }

        static void WriteVarUInt(std::vector<UInt8>& data, UInt64 value)
        {
            while (value >= 0x80)
            {
                data.push_back(static_cast<UInt8>(value) | 0x80);
                value >>= 7;
            }
            data.push_back(static_cast<UInt8>(value));
        }

        [[nodiscard]] static UInt32 Checksum(const UInt8* data, SizeType length) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= data[i];
                hash *= 16777619u;
            }
            return hash;
        }

    public:
        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Add(UInt32 value)
        {
            auto it = std::lower_bound(values.begin(), values.end(), value);
            if (it != values.end() && *it == value) return false;
            values.insert(it, value);
            return true;
        }

        /// <summary>函数 <c>Remove</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Remove(UInt32 value)
        {
            auto it = std::lower_bound(values.begin(), values.end(), value);
            if (it == values.end() || *it != value) return false;
            values.erase(it);
            return true;
        }

        /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Contains(UInt32 value) const
        {
            return std::binary_search(values.begin(), values.end(), value);
        }

        /// <summary>函数 <c>Cardinality</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Cardinality() const noexcept { return values.size(); }

        /// <summary>函数 <c>Rank</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Rank(UInt32 value) const noexcept
        {
            return static_cast<SizeType>(std::upper_bound(values.begin(), values.end(), value) - values.begin());
        }

        /// <summary>函数 <c>Select</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Select(SizeType index, UInt32& value) const noexcept
        {
            if (index >= values.size()) return false;
            value = values[index];
            return true;
        }

        /// <summary>函数 <c>And</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] RoaringBitmap And(const RoaringBitmap& other) const
        {
            RoaringBitmap result;
            std::set_intersection(values.begin(), values.end(), other.values.begin(), other.values.end(), std::back_inserter(result.values));
            return result;
        }

        /// <summary>函数 <c>Or</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] RoaringBitmap Or(const RoaringBitmap& other) const
        {
            RoaringBitmap result;
            std::set_union(values.begin(), values.end(), other.values.begin(), other.values.end(), std::back_inserter(result.values));
            return result;
        }

        /// <summary>函数 <c>Xor</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] RoaringBitmap Xor(const RoaringBitmap& other) const
        {
            RoaringBitmap result;
            std::set_symmetric_difference(values.begin(), values.end(), other.values.begin(), other.values.end(), std::back_inserter(result.values));
            return result;
        }

        /// <summary>函数 <c>Serialize</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] std::vector<UInt8> Serialize() const
        {
            std::vector<UInt8> data{'X', 'R', 'B', 1};
            WriteVarUInt(data, values.size());
            UInt64 previous = 0;
            const SizeType valuesSize = values.size();
            for (SizeType i = 0; i < valuesSize; ++i)
            {
                UInt64 current = values[i];
                WriteVarUInt(data, i == 0 ? current : current - previous);
                previous = current;
            }
            const UInt32 checksum = Checksum(data.data(), data.size());
            for (SizeType i = 0; i < 4; ++i)
            {
                data.push_back(static_cast<UInt8>(checksum >> (i * 8)));
            }
            return data;
        }

        /// <summary>函数 <c>TryDeserialize</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="result">输入参数 <c>result</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryDeserialize(const UInt8* data, SizeType length, RoaringBitmap& result)
        {
            if (data == nullptr || length < 9 || data[0] != 'X' || data[1] != 'R' || data[2] != 'B' || data[3] != 1) return false;
            const UInt32 expectedChecksum = static_cast<UInt32>(data[length - 4]) |
                (static_cast<UInt32>(data[length - 3]) << 8) |
                (static_cast<UInt32>(data[length - 2]) << 16) |
                (static_cast<UInt32>(data[length - 1]) << 24);
            if (Checksum(data, length - 4) != expectedChecksum) return false;
            std::vector<UInt8> input(data, data + length - 4);
            SizeType offset = 4;
            UInt64 count = 0;
            if (!ReadVarUInt(input, offset, count) || count > static_cast<UInt64>(length)) return false;

            RoaringBitmap parsed;
            parsed.values.reserve(static_cast<SizeType>(count));
            UInt64 previous = 0;
            for (UInt64 i = 0; i < count; ++i)
            {
                UInt64 delta = 0;
                if (!ReadVarUInt(input, offset, delta)) return false;
                if (i != 0 && delta == 0) return false;
                if (delta > (std::numeric_limits<UInt32>::max)() - previous) return false;
                UInt64 current = i == 0 ? delta : previous + delta;
                if (current > (std::numeric_limits<UInt32>::max)()) return false;
                parsed.values.push_back(static_cast<UInt32>(current));
                previous = current;
            }
            // 编码必须严格消费到末尾；允许校验失败时不修改 result。
            if (offset != input.size()) return false;
            result.values.swap(parsed.values);
            return true;
        }

        /// <summary>函数 <c>TryDeserialize</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="result">输入参数 <c>result</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryDeserialize(const std::vector<UInt8>& data, RoaringBitmap& result)
        {
            return TryDeserialize(data.data(), data.size(), result);
        }
    };

    // ========================================================================
    //  BitpackedVector
    // ========================================================================


    /// <summary>定宽位压缩向量：把 UInt32 元素按 1..32 位紧凑打包到 UInt64 字中。</summary>
    class BitpackedVector final
    {
    public:
        /// <summary>构造位压缩向量，全部元素初始化为 0。</summary>
        /// <param name="bitsPerValue">每个元素占用的位数；小于 1 钳制为 1，大于 32 钳制为 32。</param>
        /// <param name="count">初始元素个数，默认 0。</param>
        explicit BitpackedVector(UInt32 bitsPerValue, SizeType count = 0)
            : bitsPerValue(ClampBits(bitsPerValue))
            , elementCount(count)
            , words(WordsFor(count, ClampBits(bitsPerValue)))
        {
        }

        /// <summary>返回钳制后的每元素位宽。</summary>
        /// <returns>位宽，取值 1..32。</returns>
        [[nodiscard]] UInt32 BitsPerValue() const noexcept
        {
            return bitsPerValue;
        }

        /// <summary>返回当前元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elementCount;
        }

        /// <summary>读取指定下标的元素，越界返回 0。</summary>
        /// <param name="index">元素下标。</param>
        /// <returns>元素值（高位已按位宽截断）。</returns>
        [[nodiscard]] UInt32 Get(SizeType index) const
        {
            if (index >= elementCount)
            {
                return 0;
            }

            const SizeType bitPos = index * static_cast<SizeType>(bitsPerValue);
            const SizeType wordIndex = bitPos / static_cast<SizeType>(BitsPerWord);
            const UInt32 bitOffset = static_cast<UInt32>(bitPos % BitsPerWord);

            UInt64 packed = words[wordIndex] >> bitOffset;
            if (bitOffset + bitsPerValue > BitsPerWord)
            {
                // 元素跨越 64 位字边界：高位在下一个字，左移到当前字的低位区。
                packed |= words[wordIndex + 1] << (BitsPerWord - bitOffset);
            }
            return static_cast<UInt32>(packed & ValueMask());
        }

        /// <summary>写入指定下标的元素，越界时静默忽略。</summary>
        /// <param name="index">元素下标。</param>
        /// <param name="value">新值，只有低 BitsPerValue() 位被保存。</param>
        void Set(SizeType index, UInt32 value)
        {
            if (index >= elementCount)
            {
                return;
            }

            const SizeType bitPos = index * static_cast<SizeType>(bitsPerValue);
            const SizeType wordIndex = bitPos / static_cast<SizeType>(BitsPerWord);
            const UInt32 bitOffset = static_cast<UInt32>(bitPos % BitsPerWord);
            const UInt64 mask = ValueMask();
            const UInt64 truncated = static_cast<UInt64>(value) & mask;

            // mask << bitOffset 自然截断到字尾，正是当前字中属于该元素的位掩码。
            const UInt64 lowMask = mask << bitOffset;
            words[wordIndex] &= ~lowMask;
            words[wordIndex] |= truncated << bitOffset;

            if (bitOffset + bitsPerValue > BitsPerWord)
            {
                // 跨字：下一个字的低位属于该元素的高位部分。
                const UInt32 highBits = bitOffset + bitsPerValue - BitsPerWord;
                const UInt64 highMask = (UInt64{1} << highBits) - 1;
                words[wordIndex + 1] &= ~highMask;
                words[wordIndex + 1] |= truncated >> (BitsPerWord - bitOffset);
            }
        }

        /// <summary>改变元素个数：保留旧值，新增元素置 0，缩容后再次扩容也不会读到旧值。</summary>
        /// <param name="count">新的元素个数。</param>
        void Resize(SizeType count)
        {
            const SizeType requiredWords = WordsFor(count, bitsPerValue);
            words.resize(requiredWords, UInt64{0});

            if (requiredWords != 0)
            {
                const SizeType usedBits = count * static_cast<SizeType>(bitsPerValue);
                const UInt32 bitInLastWord = static_cast<UInt32>(usedBits % BitsPerWord);
                if (bitInLastWord != 0)
                {
                    // 尾部位清零，维持“Count 之外的位恒为 0”不变式。
                    const UInt64 tailMask = ~UInt64{0} << bitInLastWord;
                    words[requiredWords - 1] &= ~tailMask;
                }
            }
            elementCount = count;
        }

    private:
        /// <summary>每个 UInt64 字包含的位数。</summary>
        static constexpr UInt32 BitsPerWord = 64;

        /// <summary>字段 bitsPerValue：钳制后的每元素位宽。</summary>
        UInt32 bitsPerValue;

        /// <summary>字段 elementCount：当前元素个数。</summary>
        SizeType elementCount;

        /// <summary>字段 words：按位打包的 64 位字数组。</summary>
        std::vector<UInt64> words;

        /// <summary>把位宽钳制到 [1,32]。</summary>
        /// <param name="bits">原始位宽。</param>
        /// <returns>钳制后的位宽。</returns>
        [[nodiscard]] static UInt32 ClampBits(UInt32 bits) noexcept
        {
            if (bits < 1)
            {
                return 1;
            }
            if (bits > 32)
            {
                return 32;
            }
            return bits;
        }

        /// <summary>计算容纳 count 个元素所需的字数；按完整字分块，避免乘法溢出。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="bits">钳制后的位宽。</param>
        /// <returns>需要的 UInt64 字数量。</returns>
        [[nodiscard]] static SizeType WordsFor(SizeType count, UInt32 bits) noexcept
        {
            if (count == 0)
            {
                return 0;
            }
            const SizeType valuesPerWord = static_cast<SizeType>(BitsPerWord / bits); // 恒 >= 1
            const SizeType fullWords = count / valuesPerWord;
            const SizeType rest = count % valuesPerWord;
            const SizeType restBits = rest * static_cast<SizeType>(bits); // 恒 < 64
            return fullWords + (restBits + static_cast<SizeType>(BitsPerWord) - 1) /
                                   static_cast<SizeType>(BitsPerWord);
        }

        /// <summary>返回“低 bitsPerValue 位为 1”的掩码。</summary>
        /// <returns>UInt64 掩码。</returns>
        [[nodiscard]] UInt64 ValueMask() const noexcept
        {
            return (UInt64{1} << bitsPerValue) - 1;
        }
    };

}  // namespace ASL::Collections
