// ASL/Text/CaseFoldHashFast.h
// 忽略大小写的文本哈希
#ifndef ASL_TEXT_CASEFOLDHASHFAST_H
#define ASL_TEXT_CASEFOLDHASHFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>忽略 ASCII 大小写的文本哈希。</summary>
    /// <remarks>
    /// 逐字节折叠到小写后做 FNV-1a 乘法混合，末尾再用 splitmix64 的收尾函数打散，
    /// 因此 "Header" 与 "header" 得到同一个哈希，可直接用于不区分大小写的字典键。
    /// 非 ASCII 字节（UTF-8 续字节 ≥ 0x80）不参与折叠，折叠前后长度不变。
    /// </remarks>
    class CaseFoldHashFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CaseFoldHashFast() = delete;
        /// <summary>求忽略大小写的哈希。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 Hash(const char* text, SizeType length,
                                        UInt64 seed = 0) noexcept
        {
            UInt64 hash = 0xCBF29CE484222325ull ^ seed;
            if (text == nullptr) { return Finalize(hash); }
            for (SizeType index = 0; index < length; ++index)
            {
                hash = (hash ^ static_cast<UInt64>(Fold(text[index]))) * 0x100000001B3ull;
            }
            return Finalize(hash);
        }
        /// <summary>判断两段文本折叠后是否相等。</summary>
        /// <param name="left">左串。</param>
        /// <param name="leftLength">左串长度。</param>
        /// <param name="right">右串。</param>
        /// <param name="rightLength">右串长度。</param>
        /// <returns>忽略大小写相等返回 true。</returns>
        [[nodiscard]] static bool Equals(const char* left, SizeType leftLength, const char* right,
                                         SizeType rightLength) noexcept
        {
            if (left == nullptr || right == nullptr || leftLength != rightLength) { return false; }
            for (SizeType index = 0; index < leftLength; ++index)
            {
                if (Fold(left[index]) != Fold(right[index])) { return false; }
            }
            return true;
        }
        /// <summary>统计折叠后发生变化的字符个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>大写字母个数。</returns>
        [[nodiscard]] static SizeType FoldedCount(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                total += text[index] >= 'A' && text[index] <= 'Z' ? 1u : 0u;
            }
            return total;
        }
    private:
        /// <summary>把单个字符折叠为小写。</summary>
        /// <param name="value">字符。</param>
        /// <returns>折叠结果。</returns>
        static char Fold(char value) noexcept
        {
            return value >= 'A' && value <= 'Z' ? static_cast<char>(value - 'A' + 'a') : value;
        }
        /// <summary>收尾打散。</summary>
        /// <param name="hash">中间哈希。</param>
        /// <returns>打散后的哈希。</returns>
        static UInt64 Finalize(UInt64 hash) noexcept
        {
            hash ^= hash >> 33;
            hash *= 0xFF51AFD7ED558CCDull;
            hash ^= hash >> 33;
            return hash;
        }
    };
}
#endif  // ASL_TEXT_CASEFOLDHASHFAST_H
