// ============================================================================
//  ASL/Compression/HuffmanTableFast.h
//  规范 Huffman 码表构建：长度计数排序、Kraft 校验与位序反转
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  解码器只需符号码长即可重建规范 Huffman 码表。逐符号排序并计算前缀
//  起点成本高；本文件先检查 Kraft 不等式防止非法码长，再按码长计数排序
//  分配规范码字，同时提供位序反转工具供位流解码对齐使用。
// ============================================================================
#ifndef ASL_COMPRESSION_HUFFMANTABLEFAST_H
#define ASL_COMPRESSION_HUFFMANTABLEFAST_H

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>规范 Huffman 码表构建与位反转工具。</summary>
    class HuffmanTableFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HuffmanTableFast() = delete;

        /// <summary>统计非零码长符号个数。</summary>
        /// <param name="lengths">码长数组。</param>
        /// <param name="alphabet">符号数。</param>
        /// <returns>码长大于 0 的符号个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType CountNonZero(const UInt8* lengths,
                                                     SizeType alphabet) noexcept
        {
            if (lengths == nullptr) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (lengths[i] != 0) { ++count; }
            }
            return count;
        }

        /// <summary>校验 Kraft 不等式（最长码长 16 位）。</summary>
        /// <param name="lengths">码长数组。</param>
        /// <param name="alphabet">符号数。</param>
        /// <returns>所有码长不超过 16 且 Kraft 和不超过 1 返回 true。</returns>
        [[nodiscard]] static bool IsKraftValid(const UInt8* lengths,
                                                 SizeType alphabet) noexcept
        {
            if (lengths == nullptr) { return false; }
            UInt64 units = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                const UInt8 bits = lengths[i];
                if (bits == 0) { continue; }
                if (bits > 16) { return false; }
                units += 1ull << (16 - bits);
                if (units > 65536ull) { return false; }
            }
            return true;
        }

        /// <summary>由码长数组生成规范 Huffman 码字。</summary>
        /// <param name="lengths">码长数组，0 表示未使用符号。</param>
        /// <param name="alphabet">符号数。</param>
        /// <param name="codes">输出码字数组，长度 alphabet。</param>
        /// <param name="sortedSymbols">按码长/符号排序的工作区，长度 alphabet。</param>
        /// <param name="blCount">长度 17 的码长计数数组。</param>
        /// <returns>Kraft 合法且参数有效返回 true；失败不改 codes。</returns>
        [[nodiscard]] static bool BuildCodes(const UInt8* lengths,
                                               SizeType alphabet,
                                               UInt16* codes,
                                               UInt32* sortedSymbols,
                                               UInt16* blCount) noexcept
        {
            if (lengths == nullptr || codes == nullptr ||
                sortedSymbols == nullptr || blCount == nullptr ||
                alphabet == 0 || !IsKraftValid(lengths, alphabet))
            {
                return false;
            }
            for (SizeType i = 0; i <= 16; ++i) { blCount[i] = 0; }
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (lengths[i] != 0) { ++blCount[lengths[i]]; }
            }
            UInt16 offset[17] = {};
            UInt16 start[17] = {};
            UInt32 code = 0;
            for (UInt32 bits = 1; bits <= 16; ++bits)
            {
                code <<= 1;
                if (code > 65536ull) { return false; }
                start[bits] = static_cast<UInt16>(code);
                offset[bits] = static_cast<UInt16>(code);
                code += blCount[bits];
                if (code > 65536ull) { return false; }
            }
            UInt16 rankStart[18] = {};
            UInt16 cursor[18] = {};
            for (UInt32 bits = 1; bits <= 16; ++bits)
            {
                rankStart[bits + 1] =
                    static_cast<UInt16>(rankStart[bits] + blCount[bits]);
                cursor[bits] = rankStart[bits];
                offset[bits] = start[bits];
            }
            const SizeType written = static_cast<SizeType>(rankStart[17]);
            for (SizeType sym = 0; sym < alphabet; ++sym)
            {
                const UInt8 bits = lengths[sym];
                if (bits != 0)
                {
                    sortedSymbols[cursor[bits]++] = static_cast<UInt32>(sym);
                }
            }
            for (SizeType k = 0; k < written; ++k)
            {
                const UInt32 sym = sortedSymbols[k];
                const UInt8 bits = lengths[sym];
                codes[sym] = offset[bits]++;
            }
            return true;
        }

        /// <summary>反转码字的最低 bits 位。</summary>
        /// <param name="code">原始码字。</param>
        /// <param name="bits">有效位数，范围 0..16。</param>
        /// <returns>反转后的码字。</returns>
        [[nodiscard]] static UInt16 BitReverse(UInt16 code,
                                                 UInt32 bits) noexcept
        {
            if (bits > 16) { return 0; }
            UInt16 reversed = 0;
            for (UInt32 i = 0; i < bits; ++i)
            {
                reversed = static_cast<UInt16>((reversed << 1) | (code & 1u));
                code = static_cast<UInt16>(code >> 1);
            }
            return reversed;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_HUFFMANTABLEFAST_H
