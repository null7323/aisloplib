// ASL/Cryptography/CtCompareBytes.h
// 常量时间比较
#ifndef ASL_CRYPTOGRAPHY_CTCOMPAREBYTES_H
#define ASL_CRYPTOGRAPHY_CTCOMPAREBYTES_H
#include "../Core/Types.h"
namespace ASL::Cryptography
{
    /// <summary>常量时间字节比较（供 MAC/令牌校验使用）。</summary>
    /// <remarks>
    /// 不用提前返回：差异累积到掩码里，最后一次性判定；
    /// 循环次数只取决于长度，不泄漏首个不同字节的位置。
    /// </remarks>
    class CtCompareBytes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CtCompareBytes() = delete;
        /// <summary>常量时间比较两段等长数据。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>完全相同返回 true；任一为空或长度不等返回 false。</returns>
        [[nodiscard]] static bool Equal(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            Byte difference = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                difference = static_cast<Byte>(difference | (left[i] ^ right[i]));
            }
            return difference == 0;
        }
        /// <summary>比较两段不同长度的数据（长度不等直接失败）。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftCount">左长度。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightCount">右长度。</param>
        /// <returns>长度与内容都相同返回 true。</returns>
        [[nodiscard]] static bool Equal(const Byte* left, SizeType leftCount, const Byte* right,
                                        SizeType rightCount) noexcept
        {
            if (leftCount != rightCount) { return false; }
            return Equal(left, right, leftCount);
        }
        /// <summary>返回差异掩码（0 表示相同，非 0 表示存在差异）。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>所有字节异或的按位或。</returns>
        [[nodiscard]] static Byte DifferenceMask(const Byte* left, const Byte* right,
                                                 SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0xFF; }
            Byte difference = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                difference = static_cast<Byte>(difference | (left[i] ^ right[i]));
            }
            return difference;
        }
        /// <summary>常量时间选择：flag 为真取 whenTrue，否则取 whenFalse。</summary>
        /// <param name="flag">选择位。</param>
        /// <param name="whenTrue">真值分支。</param>
        /// <param name="whenFalse">假值分支。</param>
        /// <returns>选中的值。</returns>
        [[nodiscard]] static UInt32 Select(bool flag, UInt32 whenTrue, UInt32 whenFalse) noexcept
        {
            const UInt32 mask = flag ? 0xFFFFFFFFu : 0u;
            return (whenTrue & mask) | (whenFalse & ~mask);
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_CTCOMPAREBYTES_H
