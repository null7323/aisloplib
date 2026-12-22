// ASL/Text/Utf8LengthFast.h
// UTF-8 码点计数与截断
#ifndef ASL_TEXT_UTF8LENGTHFAST_H
#define ASL_TEXT_UTF8LENGTHFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>UTF-8 码点计数、编码长度与安全截断。</summary>
    /// <remarks>
    /// 计数只看首字节的高位模式：0xxxxxxx 记 1 字节、110 记 2、1110 记 3、11110 记 4，
    /// 续字节 10xxxxxx 直接跳过，因此不用解码码点就能得到码点数。
    /// 截断必须停在字符边界上，否则会把多字节序列切成两半，产生非法 UTF-8。
    /// </remarks>
    class Utf8LengthFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8LengthFast() = delete;
        /// <summary>统计码点个数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>码点个数。</returns>
        [[nodiscard]] static SizeType CodePointCount(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                total += (data[index] & 0xC0u) != 0x80u ? 1u : 0u;
            }
            return total;
        }
        /// <summary>求一个码点编码成 UTF-8 后的字节数。</summary>
        /// <param name="codePoint">码点。</param>
        /// <returns>1..4；超过 0x10FFFF 返回 0。</returns>
        [[nodiscard]] static SizeType EncodedLength(UInt32 codePoint) noexcept
        {
            if (codePoint < 0x80u) { return 1; }
            if (codePoint < 0x800u) { return 2; }
            if (codePoint < 0x10000u) { return 3; }
            if (codePoint <= 0x10FFFFu) { return 4; }
            return 0;
        }
        /// <summary>把上限回退到最近的字符边界。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="limit">期望的字节上限。</param>
        /// <returns>不超过 limit 的合法边界。</returns>
        [[nodiscard]] static SizeType TruncateBoundary(const Byte* data, SizeType length,
                                                       SizeType limit) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType end = limit < length ? limit : length;
            SizeType steps = 0;
            while (end > 0 && (data[end] & 0xC0u) == 0x80u && steps < 3)
            {
                --end;
                ++steps;
            }
            return end;
        }
        /// <summary>求字节偏移对应的码点序号。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">字节偏移。</param>
        /// <returns>码点序号（从 0 开始）。</returns>
        [[nodiscard]] static SizeType CodePointIndexOf(const Byte* data, SizeType length,
                                                       SizeType offset) noexcept
        {
            if (data == nullptr || offset > length) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < offset; ++index)
            {
                total += (data[index] & 0xC0u) != 0x80u ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_TEXT_UTF8LENGTHFAST_H
