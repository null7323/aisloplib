// ASL/Text/Utf8ValidateFast.h
// UTF-8 合法性校验
#ifndef ASL_TEXT_UTF8VALIDATEFAST_H
#define ASL_TEXT_UTF8VALIDATEFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>UTF-8 字节序列的合法性校验。</summary>
    /// <remarks>
    /// 除了检查每个续字节的高两位是 10，还必须拒绝三类"过长编码"：
    /// 两字节序列小于 0x80、三字节小于 0x800、四字节小于 0x10000，
    /// 以及代理区 0xD800..0xDFFF 和超过 0x10FFFF 的码点。
    /// 先算出所需续字节数，再把码点从高位往低位拼起来，最后一次判定。
    /// </remarks>
    class Utf8ValidatorFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8ValidatorFast() = delete;
        /// <summary>校验整段字节是否是合法 UTF-8。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Validate(const Byte* data, SizeType length) noexcept
        {
            return InvalidOffset(data, length) == InvalidIndex;
        }
        /// <summary>定位首个非法序列的起始偏移。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>非法起点；全部合法返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType InvalidOffset(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return length == 0 ? InvalidIndex : 0; }
            SizeType index = 0;
            while (index < length)
            {
                SizeType consumed = 0;
                if (!DecodeAt(data, length, index, consumed)) { return index; }
                index += consumed;
            }
            return InvalidIndex;
        }
        /// <summary>校验并解出 index 处的码点与占用字节数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="index">起始偏移。</param>
        /// <param name="consumed">输出占用字节数（1..4）。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool DecodeAt(const Byte* data, SizeType length, SizeType index,
                                           SizeType& consumed) noexcept
        {
            consumed = 0;
            if (data == nullptr || index >= length) { return false; }
            const Byte lead = data[index];
            if (lead < 0x80)
            {
                consumed = 1;
                return true;
            }
            SizeType extra = 0;
            UInt32 code = 0;
            UInt32 minimum = 0;
            if ((lead & 0xE0u) == 0xC0u)
            {
                extra = 1;
                code = lead & 0x1Fu;
                minimum = 0x80u;
            }
            else if ((lead & 0xF0u) == 0xE0u)
            {
                extra = 2;
                code = lead & 0x0Fu;
                minimum = 0x800u;
            }
            else if ((lead & 0xF8u) == 0xF0u)
            {
                extra = 3;
                code = lead & 0x07u;
                minimum = 0x10000u;
            }
            else
            {
                return false;
            }
            if (index + extra >= length) { return false; }
            for (SizeType step = 1; step <= extra; ++step)
            {
                const Byte continuation = data[index + step];
                if ((continuation & 0xC0u) != 0x80u) { return false; }
                code = (code << 6) | (continuation & 0x3Fu);
            }
            if (code < minimum || code > 0x10FFFFu) { return false; }
            if (code >= 0xD800u && code <= 0xDFFFu) { return false; }
            consumed = extra + 1;
            return true;
        }
    };
}
#endif  // ASL_TEXT_UTF8VALIDATEFAST_H
