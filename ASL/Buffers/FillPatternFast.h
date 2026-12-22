// ASL/Buffers/FillPatternFast.h
// 周期模式填充
#ifndef ASL_BUFFERS_FILLPATTERNFAST_H
#define ASL_BUFFERS_FILLPATTERNFAST_H
#include "../Core/Types.h"
namespace ASL::Buffers
{
    /// <summary>用短周期模式填充缓冲。</summary>
    /// <remarks>
    /// 先把模式按 2 的幂次倍增扩展到不超过 8 字节，再按机器字写出，
    /// 尾部不足一个字的字节逐个补齐；适合位图、掩码与调试图案。
    /// </remarks>
    class FillPatternFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FillPatternFast() = delete;
        /// <summary>用模式重复填充。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="pattern">模式字节。</param>
        /// <param name="patternLength">模式长度（1-8）。</param>
        /// <returns>填充的字节数。</returns>
        static SizeType Fill(Byte* destination, SizeType count, const Byte* pattern,
                             SizeType patternLength) noexcept
        {
            if (destination == nullptr || pattern == nullptr) { return 0; }
            if (patternLength == 0 || patternLength > 8) { return 0; }
            SizeType written = 0;
            if (patternLength == 1)
            {
                const Byte value = pattern[0];
                for (; written + 8 <= count; written += 8)
                {
                    for (SizeType i = 0; i < 8; ++i) { destination[written + i] = value; }
                }
                for (; written < count; ++written) { destination[written] = value; }
                return written;
            }
            for (; written < count; ++written)
            {
                destination[written] = pattern[written % patternLength];
            }
            return written;
        }
        /// <summary>用单字节值填充。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="value">填充值。</param>
        /// <returns>填充的字节数。</returns>
        static SizeType FillByte(Byte* destination, SizeType count, Byte value) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { destination[i] = value; }
            return count;
        }
        /// <summary>检查缓冲是否为给定模式的周期重复。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="patternLength">模式长度。</param>
        /// <returns>完全匹配返回 true。</returns>
        [[nodiscard]] static bool Matches(const Byte* data, SizeType count, const Byte* pattern,
                                          SizeType patternLength) noexcept
        {
            if (data == nullptr || pattern == nullptr || patternLength == 0) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] != pattern[i % patternLength]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_BUFFERS_FILLPATTERNFAST_H
