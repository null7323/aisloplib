// ASL/Algorithms/BcdDecodeFast.h
// BCD 解码
#ifndef ASL_ALGORITHMS_BCDDECODEFAST_H
#define ASL_ALGORITHMS_BCDDECODEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把压缩 BCD 字节还原成 0..99 的十进制数。</summary>
    /// <remarks>
    /// 任一 nibble 大于 9 时该字节不是合法 BCD，解码统一返回 0 并由 IsValid 报告，
    /// 这样解码路径不必为坏数据引入额外的错误码。
    /// </remarks>
    class BcdDecodeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BcdDecodeFast() = delete;
        /// <summary>把一个 BCD 字节解码成十进制数。</summary>
        /// <param name="packed">压缩 BCD 字节。</param>
        /// <returns>0..99；非法 BCD 返回 0。</returns>
        [[nodiscard]] static ASL::Byte Byte(ASL::Byte packed) noexcept
        {
            const ASL::Byte high = static_cast<ASL::Byte>((packed >> 4) & 0x0Fu);
            const ASL::Byte low = static_cast<ASL::Byte>(packed & 0x0Fu);
            if (high > 9 || low > 9) { return 0; }
            return static_cast<ASL::Byte>(high * 10 + low);
        }
        /// <summary>批量解码。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">BCD 字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>写入的元素个数；指针为空时返回 0。</returns>
        static SizeType Array(ASL::Byte* destination, const ASL::Byte* source,
                              SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Byte(source[index]);
            }
            return count;
        }
        /// <summary>判断一个字节是否为合法 BCD。</summary>
        /// <param name="packed">待判断的字节。</param>
        /// <returns>两个 nibble 都不大于 9 时返回 true。</returns>
        [[nodiscard]] static bool IsValid(ASL::Byte packed) noexcept
        {
            return ((packed >> 4) & 0x0Fu) <= 9 && (packed & 0x0Fu) <= 9;
        }
    };
}
#endif  // ASL_ALGORITHMS_BCDDECODEFAST_H
