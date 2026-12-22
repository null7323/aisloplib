// ASL/Algorithms/CompareBlocksFast.h
// 字典序块比较
#ifndef ASL_ALGORITHMS_COMPAREBLOCKSFAST_H
#define ASL_ALGORITHMS_COMPAREBLOCKSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按无符号字节的字典序比较。</summary>
    /// <remarks>
    /// 先算出公共长度，循环里不再做长度检查；比较一律提升为无符号字节，
    /// 避免高位字节在 signed char 下变成负数导致排序与 UTF-8 字节序不一致。
    /// </remarks>
    class CompareBlocksFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CompareBlocksFast() = delete;
        /// <summary>按字典序比较两段字节。</summary>
        /// <param name="left">左串。</param>
        /// <param name="leftCount">左串长度。</param>
        /// <param name="right">右串。</param>
        /// <param name="rightCount">右串长度。</param>
        /// <returns>左小返回 -1，相等返回 0，左大返回 1。</returns>
        [[nodiscard]] static Int32 Compare(const char* left, SizeType leftCount, const char* right,
                                           SizeType rightCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return left == right ? 0 : (left == nullptr ? -1 : 1); }
            const SizeType common = leftCount < rightCount ? leftCount : rightCount;
            for (SizeType index = 0; index < common; ++index)
            {
                const UInt32 a = static_cast<Byte>(left[index]);
                const UInt32 b = static_cast<Byte>(right[index]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (leftCount == rightCount) { return 0; }
            return leftCount < rightCount ? -1 : 1;
        }
        /// <summary>求公共前缀长度。</summary>
        /// <param name="left">左串。</param>
        /// <param name="leftCount">左串长度。</param>
        /// <param name="right">右串。</param>
        /// <param name="rightCount">右串长度。</param>
        /// <returns>公共前缀的字节数。</returns>
        [[nodiscard]] static SizeType CommonPrefixLength(const char* left, SizeType leftCount,
                                                         const char* right,
                                                         SizeType rightCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            const SizeType common = leftCount < rightCount ? leftCount : rightCount;
            SizeType index = 0;
            while (index < common && left[index] == right[index]) { ++index; }
            return index;
        }
        /// <summary>忽略 ASCII 大小写比较两段字节。</summary>
        /// <param name="left">左串。</param>
        /// <param name="leftCount">左串长度。</param>
        /// <param name="right">右串。</param>
        /// <param name="rightCount">右串长度。</param>
        /// <returns>忽略大小写后相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(const char* left, SizeType leftCount,
                                                   const char* right,
                                                   SizeType rightCount) noexcept
        {
            if (left == nullptr || right == nullptr || leftCount != rightCount) { return false; }
            for (SizeType index = 0; index < leftCount; ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
        /// <summary>判断一段字节是否以另一段为前缀。</summary>
        /// <param name="text">待检查字节。</param>
        /// <param name="textCount">字节数。</param>
        /// <param name="prefix">前缀。</param>
        /// <param name="prefixCount">前缀字节数。</param>
        /// <returns>是前缀返回 true。</returns>
        [[nodiscard]] static bool StartsWith(const char* text, SizeType textCount,
                                             const char* prefix, SizeType prefixCount) noexcept
        {
            if (text == nullptr || prefix == nullptr || prefixCount > textCount) { return false; }
            return CommonPrefixLength(text, textCount, prefix, prefixCount) == prefixCount;
        }
    };
}
#endif  // ASL_ALGORITHMS_COMPAREBLOCKSFAST_H
