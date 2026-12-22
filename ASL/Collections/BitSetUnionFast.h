// ASL/Collections/BitSetUnionFast.h
// 位图集合运算
#ifndef ASL_COLLECTIONS_BITSETUNIONFAST_H
#define ASL_COLLECTIONS_BITSETUNIONFAST_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>字级位图集合运算。</summary>
    /// <remarks>
    /// 并/交/差/异或都按 64 位字处理，最后一字之外不做掩码裁剪，
    /// 因此调用方应保证末尾多余位已清零；对大规模位图可省去逐位判断。
    /// </remarks>
    class BitSetUnionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitSetUnionFast() = delete;
        /// <summary>并集。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出位图。</param>
        /// <returns>写入的字数。</returns>
        static SizeType Or(const UInt64* left, const UInt64* right, SizeType words,
                           UInt64* output) noexcept
        {
            return Apply(left, right, words, output, 0);
        }
        /// <summary>交集。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出位图。</param>
        /// <returns>写入的字数。</returns>
        static SizeType And(const UInt64* left, const UInt64* right, SizeType words,
                            UInt64* output) noexcept
        {
            return Apply(left, right, words, output, 1);
        }
        /// <summary>差集（left &amp; ~right）。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出位图。</param>
        /// <returns>写入的字数。</returns>
        static SizeType AndNot(const UInt64* left, const UInt64* right, SizeType words,
                               UInt64* output) noexcept
        {
            return Apply(left, right, words, output, 2);
        }
        /// <summary>异或。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出位图。</param>
        /// <returns>写入的字数。</returns>
        static SizeType Xor(const UInt64* left, const UInt64* right, SizeType words,
                            UInt64* output) noexcept
        {
            return Apply(left, right, words, output, 3);
        }
        /// <summary>把右位图并入左位图。</summary>
        /// <param name="target">目标位图（就地修改）。</param>
        /// <param name="source">来源位图。</param>
        /// <param name="words">字数。</param>
        /// <returns>写入的字数。</returns>
        static SizeType OrInPlace(UInt64* target, const UInt64* source, SizeType words) noexcept
        {
            if (target == nullptr || source == nullptr) { return 0; }
            for (SizeType i = 0; i < words; ++i) { target[i] |= source[i]; }
            return words;
        }
        /// <summary>判断交集是否为空。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <returns>无交集返回 true。</returns>
        [[nodiscard]] static bool Intersects(const UInt64* left, const UInt64* right,
                                             SizeType words) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            for (SizeType i = 0; i < words; ++i)
            {
                if ((left[i] & right[i]) != 0) { return true; }
            }
            return false;
        }
    private:
        /// <summary>按运算码批量处理。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出。</param>
        /// <param name="op">0 或、1 与、2 差、3 异或。</param>
        /// <returns>写入的字数。</returns>
        static SizeType Apply(const UInt64* left, const UInt64* right, SizeType words,
                              UInt64* output, int op) noexcept
        {
            if (left == nullptr || right == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < words; ++i)
            {
                switch (op)
                {
                case 0: output[i] = left[i] | right[i]; break;
                case 1: output[i] = left[i] & right[i]; break;
                case 2: output[i] = left[i] & ~right[i]; break;
                default: output[i] = left[i] ^ right[i]; break;
                }
            }
            return words;
        }
    };
}
#endif  // ASL_COLLECTIONS_BITSETUNIONFAST_H
