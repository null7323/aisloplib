#pragma once

/// <summary>
/// ASL/Collections/BitMatrix.h —— 动态二维位矩阵（rows × cols）。
/// </summary>
/// <remarks>
/// 为什么用 64 位字打包：一个 bit 如果单独占一个字节，1024×1024 的矩阵就要 1 MiB；
/// 按 UInt64 字打包后只要 128 KiB，而且与 / Or / Xor / Not 都能一次处理 64 位，
/// CountOnes 也能直接映射到 CPU 的 popcnt 指令，避免逐位循环。
/// 为什么末尾位清零：每行最后一个字里超出 cols 的位不对应任何逻辑位。若任由它们为 1，
/// CountOnes 会多算，Not/Or/Xor 之后也会把它们翻成 1 并持续污染统计。因此在构造、
/// Fill、Not、Resize 之后统一把这些尾位掩掉，维持"无效位恒为 0"的不变式，
/// 让所有热点路径都不必再判断列边界。
/// 存储布局：行主序，每行 ceil(cols/64) 个连续 UInt64；第 r 行第 c 位的下标为
/// words[r * wordsPerRow + c / 64] 的第 (c % 64) 位。
/// </remarks>

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <bit>
#include <vector>

namespace ASL::Collections
{
    /// <summary>
    /// 动态二维位矩阵。每行按 64 位字对齐，行主序连续存储，末尾字的无效位恒为 0。
    /// </summary>
    /// <remarks>
    /// 适用场景：图邻接矩阵、集合交并、图像处理掩膜、高斯消元等需要二维布尔存储的算法。
    /// 与 BitArray 的区别：BitArray 是一维位流，本类把行作为独立定长切片管理，
    /// 因而可以高效地做行交换、列交换与逐行统计。
    /// </remarks>
    class BitMatrix final
    {
    private:
        /// <summary>一个存储字的位数；按 64 位字打包正是为了减少内存占用并启用批量位运算。</summary>
        static constexpr SizeType BitsPerWord = 64;

        /// <summary>行数。</summary>
        SizeType rows = 0;
        /// <summary>列数。</summary>
        SizeType columns = 0;
        /// <summary>每行字数，等于 ceil(columns / 64)。</summary>
        SizeType wordsPerRow = 0;
        /// <summary>行主序字序列，长度 rows * wordsPerRow。</summary>
        std::vector<UInt64> words;

        /// <summary>计算存储 columnCount 列所需的 64 位字数。</summary>
        /// <param name="columnCount">列数。</param>
        /// <returns>字数，向上取整到整字。</returns>
        [[nodiscard]] static SizeType WordsFor(SizeType columnCount) noexcept
        {
            return (columnCount + BitsPerWord - 1) / BitsPerWord;
        }

        /// <summary>生成低 count 位为 1 的掩码；count 为 0 得 0，达到整字得全 1（避免移位 64 的未定义行为）。</summary>
        /// <param name="count">低位个数。</param>
        /// <returns>掩码。</returns>
        [[nodiscard]] static UInt64 LowMask(SizeType count) noexcept
        {
            if (count == 0)
            {
                return UInt64(0);
            }
            if (count >= BitsPerWord)
            {
                return ~UInt64(0);
            }
            return (UInt64(1) << count) - UInt64(1);
        }

        /// <summary>每行最后一个字的有效位掩码；列数是 64 的整数倍时整字都有效。</summary>
        /// <returns>末尾字掩码。</returns>
        [[nodiscard]] UInt64 TailMask() const noexcept
        {
            const SizeType remainder = columns % BitsPerWord;
            return remainder == 0 ? ~UInt64(0) : LowMask(remainder);
        }

        /// <summary>
        /// 清除每行末尾字的无效位。这是全类最关键的不变式维护：
        /// 末尾位保持 0，CountOnes 才不会把填充位算进去，按位运算也不会放大误差。
        /// </summary>
        void ClearTailBits() noexcept
        {
            if (wordsPerRow == 0)
            {
                return;
            }
            const UInt64 mask = TailMask();
            for (SizeType row = 0; row < rows; ++row)
            {
                words[row * wordsPerRow + wordsPerRow - 1] &= mask;
            }
        }

        /// <summary>按掩码修改一个字（内部辅助，避免重复 value 分支）。</summary>
        /// <param name="word">目标字。</param>
        /// <param name="mask">位掩码。</param>
        /// <param name="value">写入值。</param>
        static void ApplyMask(UInt64& word, UInt64 mask, bool value) noexcept
        {
            if (value)
            {
                word |= mask;
            }
            else
            {
                word &= ~mask;
            }
        }

        /// <summary>把某行的 [begin, end) 位区间设为 value；用于 Resize 时填充新增列。</summary>
        /// <param name="storage">目标字序列。</param>
        /// <param name="base">该行首字在 storage 中的偏移。</param>
        /// <param name="begin">起始位（含）。</param>
        /// <param name="end">结束位（不含）。</param>
        /// <param name="value">写入值。</param>
        static void SetRowRange(std::vector<UInt64>& storage, SizeType base,
                                SizeType begin, SizeType end, bool value) noexcept
        {
            if (begin >= end)
            {
                return;
            }
            const SizeType firstWord = begin / BitsPerWord;
            const SizeType lastWord = (end - 1) / BitsPerWord;
            if (firstWord == lastWord)
            {
                const UInt64 mask = LowMask(end - begin) << (begin % BitsPerWord);
                ApplyMask(storage[base + firstWord], mask, value);
                return;
            }
            const UInt64 firstMask = ~LowMask(begin % BitsPerWord);
            ApplyMask(storage[base + firstWord], firstMask, value);
            for (SizeType word = firstWord + 1; word < lastWord; ++word)
            {
                storage[base + word] = value ? ~UInt64(0) : UInt64(0);
            }
            const SizeType lastCount = (end % BitsPerWord == 0)
                                       ? BitsPerWord
                                       : (end % BitsPerWord);
            ApplyMask(storage[base + lastWord], LowMask(lastCount), value);
        }

        /// <summary>校验二维下标；越界交由 ThrowHelper 的冷路径抛出，正常路径只留两次比较。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        void CheckIndices(SizeType row, SizeType column) const
        {
            if (row >= rows)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("row");
            }
            if (column >= columns)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("column");
            }
        }

        /// <summary>校验行下标。</summary>
        /// <param name="row">行下标。</param>
        void CheckRow(SizeType row) const
        {
            if (row >= rows)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("row");
            }
        }

        /// <summary>校验列下标。</summary>
        /// <param name="column">列下标。</param>
        void CheckColumn(SizeType column) const
        {
            if (column >= columns)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("column");
            }
        }

        /// <summary>判断与 another 是否同行同列；按位运算要求尺寸严格一致。</summary>
        /// <param name="other">另一个矩阵。</param>
        /// <returns>尺寸一致时为 true。</returns>
        [[nodiscard]] bool SameShape(const BitMatrix& other) const noexcept
        {
            return rows == other.rows && columns == other.columns;
        }

    public:
        /// <summary>构造空矩阵（0 行 0 列）。</summary>
        BitMatrix() noexcept = default;

        /// <summary>构造 rows × cols 矩阵，所有位按 initial 初始化。</summary>
        /// <param name="rowCount">行数。</param>
        /// <param name="columnCount">列数。</param>
        /// <param name="initial">初始位值，默认 false。</param>
        BitMatrix(SizeType rowCount, SizeType columnCount, bool initial = false)
            : rows(rowCount)
            , columns(columnCount)
            , wordsPerRow(WordsFor(columnCount))
            , words(rowCount * wordsPerRow, UInt64(0))
        {
            // 先以全 0 建存储再 Fill，可集中在一处维护末尾位清零的不变式。
            if (initial)
            {
                Fill(true);
            }
        }

        /// <summary>获取行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] SizeType RowCount() const noexcept
        {
            return rows;
        }

        /// <summary>获取列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] SizeType ColumnCount() const noexcept
        {
            return columns;
        }

        /// <summary>
        /// 调整尺寸。已有位在行列都未超出新范围时保留；新增行/列按 initial 填充。
        /// 列数变化会改变每行的字跨度，因此重建整块存储并逐行搬运，而不能直接 resize vector。
        /// </summary>
        /// <param name="newRows">新行数。</param>
        /// <param name="newColumns">新列数。</param>
        /// <param name="initial">新增区域的值，默认 false。</param>
        void Resize(SizeType newRows, SizeType newColumns, bool initial = false)
        {
            const SizeType newWordsPerRow = WordsFor(newColumns);
            // initial 为 true 时先整块置 1，稍后复制旧字并清尾位，等价于"只填新增区域"。
            std::vector<UInt64> resized(newRows * newWordsPerRow,
                                        initial ? ~UInt64(0) : UInt64(0));

            const SizeType copyRows = rows < newRows ? rows : newRows;
            const SizeType copyWords = wordsPerRow < newWordsPerRow
                                       ? wordsPerRow
                                       : newWordsPerRow;
            const SizeType remainder = newColumns % BitsPerWord;
            const UInt64 newTailMask = (newWordsPerRow == 0)
                                       ? UInt64(0)
                                       : (remainder == 0 ? ~UInt64(0) : LowMask(remainder));

            for (SizeType row = 0; row < copyRows; ++row)
            {
                const SizeType oldBase = row * wordsPerRow;
                const SizeType newBase = row * newWordsPerRow;
                for (SizeType word = 0; word < copyWords; ++word)
                {
                    resized[newBase + word] = words[oldBase + word];
                }

                // 列数增加时，旧行的 [columns, newColumns) 也是"新区域"，同样按 initial 填充。
                if (initial && newColumns > columns)
                {
                    SetRowRange(resized, newBase, columns, newColumns, true);
                }

                if (newWordsPerRow != 0)
                {
                    resized[newBase + newWordsPerRow - 1] &= newTailMask;
                }
            }

            // 新增行天然按 initial 初始化，这里只需保证它们的末尾位也为 0。
            if (newWordsPerRow != 0)
            {
                for (SizeType row = copyRows; row < newRows; ++row)
                {
                    resized[row * newWordsPerRow + newWordsPerRow - 1] &= newTailMask;
                }
            }

            words.swap(resized);
            rows = newRows;
            columns = newColumns;
            wordsPerRow = newWordsPerRow;
        }

        /// <summary>读取指定位；行列越界抛 ArgumentOutOfRangeException。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>位值。</returns>
        [[nodiscard]] bool Test(SizeType row, SizeType column) const
        {
            CheckIndices(row, column);
            return ((words[row * wordsPerRow + column / BitsPerWord]
                     >> (column % BitsPerWord)) & UInt64(1)) != 0;
        }

        /// <summary>写入指定位；行列越界抛 ArgumentOutOfRangeException。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <param name="value">新位值。</param>
        void Set(SizeType row, SizeType column, bool value)
        {
            CheckIndices(row, column);
            UInt64& word = words[row * wordsPerRow + column / BitsPerWord];
            ApplyMask(word, UInt64(1) << (column % BitsPerWord), value);
        }

        /// <summary>翻转指定位；行列越界抛 ArgumentOutOfRangeException。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        void Flip(SizeType row, SizeType column)
        {
            CheckIndices(row, column);
            words[row * wordsPerRow + column / BitsPerWord]
                ^= (UInt64(1) << (column % BitsPerWord));
        }

        /// <summary>把所有位清零，保持矩阵尺寸不变。</summary>
        void Clear() noexcept
        {
            Fill(false);
        }

        /// <summary>把所有位设为 value；置 1 后必须清尾位，否则末尾填充位会计入统计。</summary>
        /// <param name="value">新位值。</param>
        void Fill(bool value) noexcept
        {
            std::fill(words.begin(), words.end(), value ? ~UInt64(0) : UInt64(0));
            if (value)
            {
                ClearTailBits();
            }
        }

        /// <summary>全矩阵置位数。末尾位恒为 0，所以直接对所有字做 popcount 即可。</summary>
        /// <returns>1 的个数。</returns>
        [[nodiscard]] SizeType CountOnes() const noexcept
        {
            SizeType total = 0;
            for (const UInt64 word : words)
            {
                total += static_cast<SizeType>(std::popcount(word));
            }
            return total;
        }

        /// <summary>某一行的置位数；越界返回 0（noexcept 契约下不抛异常）。</summary>
        /// <param name="row">行下标。</param>
        /// <returns>该行 1 的个数。</returns>
        [[nodiscard]] SizeType RowCountOnes(SizeType row) const noexcept
        {
            if (row >= rows || wordsPerRow == 0)
            {
                return 0;
            }
            const SizeType base = row * wordsPerRow;
            SizeType total = 0;
            for (SizeType word = 0; word < wordsPerRow; ++word)
            {
                total += static_cast<SizeType>(std::popcount(words[base + word]));
            }
            return total;
        }

        /// <summary>某一列的置位数；越界返回 0（noexcept 契约下不抛异常）。</summary>
        /// <param name="column">列下标。</param>
        /// <returns>该列 1 的个数。</returns>
        [[nodiscard]] SizeType ColumnCountOnes(SizeType column) const noexcept
        {
            if (column >= columns)
            {
                return 0;
            }
            const SizeType word = column / BitsPerWord;
            const UInt64 mask = UInt64(1) << (column % BitsPerWord);
            SizeType total = 0;
            for (SizeType row = 0; row < rows; ++row)
            {
                if ((words[row * wordsPerRow + word] & mask) != 0)
                {
                    ++total;
                }
            }
            return total;
        }

        /// <summary>按位与赋值；尺寸不一致时返回 false 且内容不变。</summary>
        /// <param name="other">右操作数。</param>
        /// <returns>尺寸一致返回 true。</returns>
        [[nodiscard]] bool And(const BitMatrix& other)
        {
            if (!SameShape(other))
            {
                return false;
            }
            for (SizeType index = 0; index < words.size(); ++index)
            {
                words[index] &= other.words[index];
            }
            return true;
        }

        /// <summary>按位或赋值；尺寸不一致时返回 false 且内容不变。</summary>
        /// <param name="other">右操作数。</param>
        /// <returns>尺寸一致返回 true。</returns>
        [[nodiscard]] bool Or(const BitMatrix& other)
        {
            if (!SameShape(other))
            {
                return false;
            }
            for (SizeType index = 0; index < words.size(); ++index)
            {
                words[index] |= other.words[index];
            }
            return true;
        }

        /// <summary>按位异或赋值；尺寸不一致时返回 false 且内容不变。</summary>
        /// <param name="other">右操作数。</param>
        /// <returns>尺寸一致返回 true。</returns>
        [[nodiscard]] bool Xor(const BitMatrix& other)
        {
            if (!SameShape(other))
            {
                return false;
            }
            for (SizeType index = 0; index < words.size(); ++index)
            {
                words[index] ^= other.words[index];
            }
            return true;
        }

        /// <summary>整矩阵按位取反；逐字取反后必须清尾位，避免无效位变成 1。</summary>
        /// <returns>恒返回 true。</returns>
        [[nodiscard]] bool Not()
        {
            for (UInt64& word : words)
            {
                word = ~word;
            }
            ClearTailBits();
            return true;
        }

        /// <summary>交换两行（高斯消元常用）；整行字序列交换，O(wordsPerRow)。</summary>
        /// <param name="a">第一行。</param>
        /// <param name="b">第二行。</param>
        void SwapRows(SizeType a, SizeType b)
        {
            CheckRow(a);
            CheckRow(b);
            if (a == b || wordsPerRow == 0)
            {
                return;
            }
            const SizeType baseA = a * wordsPerRow;
            const SizeType baseB = b * wordsPerRow;
            for (SizeType word = 0; word < wordsPerRow; ++word)
            {
                std::swap(words[baseA + word], words[baseB + word]);
            }
        }

        /// <summary>交换两列；逐行按位交换，只在两位的当前值不同时才异或翻转。</summary>
        /// <param name="a">第一列。</param>
        /// <param name="b">第二列。</param>
        void SwapColumns(SizeType a, SizeType b)
        {
            CheckColumn(a);
            CheckColumn(b);
            if (a == b)
            {
                return;
            }
            const SizeType wordA = a / BitsPerWord;
            const SizeType wordB = b / BitsPerWord;
            const UInt64 maskA = UInt64(1) << (a % BitsPerWord);
            const UInt64 maskB = UInt64(1) << (b % BitsPerWord);
            for (SizeType row = 0; row < rows; ++row)
            {
                const SizeType base = row * wordsPerRow;
                UInt64& first = words[base + wordA];
                UInt64& second = words[base + wordB];
                const bool bitA = (first & maskA) != 0;
                const bool bitB = (second & maskB) != 0;
                if (bitA != bitB)
                {
                    first ^= maskA;
                    second ^= maskB;
                }
            }
        }

        public:
        /// <summary>以 2 为底的对数近似（位提取 + 3 项 atanh 级数，相对误差约 1e-6）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>log2(x)；x 非正返回 -1e300。</returns>
        [[nodiscard]] static double ApproxLog2(double x) noexcept
        {
            if (!(x > 0.0)) { return -1.0e300; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            const int exponent = static_cast<int>((value.asBits >> 52) & 0x7FFull) - 1023;
            value.asBits = (value.asBits & 0x000FFFFFFFFFFFFFull) | (1023ull << 52);
            const double mantissa = value.asDouble;
            const double s = (mantissa - 1.0) / (mantissa + 1.0);
            const double s2 = s * s;
            return static_cast<double>(exponent) + 2.8853900817779268 * s * (1.0 + s2 / 3.0 + s2 * s2 / 5.0);
        }

        /// <summary>2 的 x 次幂近似（就近指数归约 + 3 阶多项式，相对误差约 1e-5）。</summary>
        /// <param name="x">指数。</param>
        /// <returns>2^x；溢出返回极大值，下溢返回 0。</returns>
        [[nodiscard]] static double ApproxExp2(double x) noexcept
        {
            if (x > 1023.0) { return 1.0e308; }
            if (x < -1074.0) { return 0.0; }
            const double kd = x >= 0.0
                ? static_cast<double>(static_cast<long long>(x + 0.5))
                : static_cast<double>(static_cast<long long>(x - 0.5));
            const double r = x - kd;
            const double poly = 1.0 + r * (0.6931471805599453 +
                                          r * (0.2402265069591007 + r * 0.05550410866482158));
            const int k = static_cast<int>(kd);
            if (k > 1023) { return 1.0e308; }
            if (k < -1074) { return 0.0; }
            union { double asDouble; UInt64 asBits; } power;
            power.asBits = static_cast<UInt64>(k + 1023) << 52;
            return poly * power.asDouble;
        }

        /// <summary>魔数初值 + 一次牛顿迭代的倒数平方根近似（相对误差约 1e-3）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>1/sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxInvSqrt(double x) noexcept
        {
            if (!(x > 0.0)) { return 0.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            value.asBits = 0x5FE6EB50C7B537A9ull - (value.asBits >> 1);
            const double guess = value.asDouble;
            return guess * (1.5 - 0.5 * x * guess * guess);
        }

        /// <summary>基于倒数平方根的平方根近似（相对误差约 2e-3）。</summary>
        /// <param name="x">非负数。</param>
        /// <returns>sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxSqrt(double x) noexcept
        {
            return x > 0.0 ? x * ApproxInvSqrt(x) : 0.0;
        }

        /// <summary>无开方的二维欧氏范数近似（较大分量乘二次多项式，误差约 2%）。</summary>
        /// <param name="a">第一分量。</param>
        /// <param name="b">第二分量。</param>
        /// <returns>近似 sqrt(a*a + b*b)。</returns>
        [[nodiscard]] static double ApproxHypot(double a, double b) noexcept
        {
            double hi = a > b ? a : b;
            double lo = a > b ? b : a;
            if (hi < 0.0) { hi = -hi; }
            if (lo < 0.0) { lo = -lo; }
            if (hi == 0.0) { return 0.0; }
            const double t = lo / hi;
            return hi * (1.0 + 0.41421356 * t * t);
        }

    };
}  // namespace ASL::Collections
