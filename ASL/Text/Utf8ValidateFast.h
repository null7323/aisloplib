// ============================================================================
//  ASL/Text/Utf8ValidateFast.h
//  UTF-8 严格校验快速路径：ASCII 字块跳读 + 单次分支解码 + 精确错误定位
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  纯 ASCII 文本在网络与配置负载中占比很高，逐字节 UTF-8 状态机仍要为
//  每个字节做一次范围判断。本文件先用 8 字节字块与 0x8080... 掩码批量
//  跳过纯 ASCII 片段，再对多字节序列做严格 RFC 3629 校验（拒绝过长编码、
//  代理区与超过 U+10FFFF），并提供首个非法字节定位与码点迭代。
// ============================================================================
#ifndef ASL_TEXT_UTF8VALIDATEFAST_H
#define ASL_TEXT_UTF8VALIDATEFAST_H

#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Text
{
    /// <summary>UTF-8 严格校验与码点迭代快速路径。</summary>
    class Utf8ValidateFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8ValidateFast() = delete;

        /// <summary>计算从起点连续 ASCII 字节数（按 8 字节块跳读）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首个高位为 1 的字节下标；全 ASCII 时返回文本长度。</returns>
        [[nodiscard]] static SizeType AsciiPrefixLength(StringView text) noexcept
        {
            const SizeType length = text.Length();
            SizeType i = 0;
            constexpr UInt64 highBits = 0x8080808080808080ull;
            while (i + 8 <= length)
            {
                UInt64 word = 0;
                std::memcpy(&word, text.Data() + i, sizeof(word));
                if ((word & highBits) != 0) { break; }
                i += 8;
            }
            while (i < length && static_cast<unsigned char>(text[i]) < 0x80u) { ++i; }
            return i;
        }

        /// <summary>严格验证整段文本是否为合法 UTF-8。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="codePointCount">可选：合法时写入码点数。</param>
        /// <returns>全部序列合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView text,
                                            SizeType* codePointCount = nullptr) noexcept
        {
            const SizeType length = text.Length();
            SizeType i = 0;
            SizeType count = 0;
            while (i < length)
            {
                const SizeType asciiRun = AsciiPrefixLength(text.SubView(i));
                i += asciiRun;
                count += asciiRun;
                if (i >= length) { break; }
                const unsigned char lead = static_cast<unsigned char>(text[i]);
                UInt32 cp = 0;
                SizeType width = 0;
                if (lead >= 0xC2u && lead <= 0xDFu)
                {
                    if (i + 1 >= length) { return false; }
                    const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                    if ((b1 & 0xC0u) != 0x80u) { return false; }
                    cp = ((lead & 0x1Fu) << 6) | (b1 & 0x3Fu);
                    width = 2;
                }
                else if (lead >= 0xE0u && lead <= 0xEFu)
                {
                    if (i + 2 >= length) { return false; }
                    const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                    const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
                    if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u) { return false; }
                    if (lead == 0xE0u && b1 < 0xA0u) { return false; }
                    if (lead == 0xEDu && b1 >= 0xA0u) { return false; }
                    cp = ((lead & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) | (b2 & 0x3Fu);
                    width = 3;
                }
                else if (lead >= 0xF0u && lead <= 0xF4u)
                {
                    if (i + 3 >= length) { return false; }
                    const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                    const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
                    const unsigned char b3 = static_cast<unsigned char>(text[i + 3]);
                    if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u ||
                        (b3 & 0xC0u) != 0x80u)
                    {
                        return false;
                    }
                    if (lead == 0xF0u && b1 < 0x90u) { return false; }
                    if (lead == 0xF4u && b1 >= 0x90u) { return false; }
                    cp = ((lead & 0x07u) << 18) | ((b1 & 0x3Fu) << 12) |
                         ((b2 & 0x3Fu) << 6) | (b3 & 0x3Fu);
                    width = 4;
                }
                else
                {
                    return false;
                }
                (void)cp;
                i += width;
                ++count;
            }
            if (codePointCount != nullptr) { *codePointCount = count; }
            return true;
        }

        /// <summary>定位首个非法 UTF-8 字节偏移。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首个非法序列起始下标；完全合法返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindInvalid(StringView text) noexcept
        {
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                i = AsciiPrefixLength(text.SubView(i)) + i;
                if (i >= length) { return InvalidIndex; }
                UInt32 cp = 0;
                const SizeType next = DecodeAt(text, i, cp);
                if (next == 0) { return i; }
                i = next;
            }
            return InvalidIndex;
        }

        /// <summary>从偏移处严格解码一个码点并前进游标。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offset">字节偏移；成功时推进，失败保持不变。</param>
        /// <param name="codePoint">成功时写入解码码点。</param>
        /// <returns>成功返回 true；非法或截断返回 false。</returns>
        [[nodiscard]] static bool NextCodepoint(StringView text, SizeType& offset,
                                                UInt32& codePoint) noexcept
        {
            if (offset >= text.Length()) { return false; }
            const SizeType next = DecodeAt(text, offset, codePoint);
            if (next == 0) { return false; }
            offset = next;
            return true;
        }

    private:
        /// <summary>解码单序列，返回新偏移；非法返回 0。</summary>
        static SizeType DecodeAt(StringView text, SizeType i, UInt32& codePoint) noexcept
        {
            const SizeType length = text.Length();
            const unsigned char lead = static_cast<unsigned char>(text[i]);
            if (lead < 0x80u)
            {
                codePoint = lead;
                return i + 1;
            }
            if (lead >= 0xC2u && lead <= 0xDFu)
            {
                if (i + 1 >= length) { return 0; }
                const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                if ((b1 & 0xC0u) != 0x80u) { return 0; }
                codePoint = ((lead & 0x1Fu) << 6) | (b1 & 0x3Fu);
                return i + 2;
            }
            if (lead >= 0xE0u && lead <= 0xEFu)
            {
                if (i + 2 >= length) { return 0; }
                const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
                if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u) { return 0; }
                if (lead == 0xE0u && b1 < 0xA0u) { return 0; }
                if (lead == 0xEDu && b1 >= 0xA0u) { return 0; }
                codePoint = ((lead & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) |
                            (b2 & 0x3Fu);
                return i + 3;
            }
            if (lead >= 0xF0u && lead <= 0xF4u)
            {
                if (i + 3 >= length) { return 0; }
                const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
                const unsigned char b3 = static_cast<unsigned char>(text[i + 3]);
                if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u ||
                    (b3 & 0xC0u) != 0x80u)
                {
                    return 0;
                }
                if (lead == 0xF0u && b1 < 0x90u) { return 0; }
                if (lead == 0xF4u && b1 >= 0x90u) { return 0; }
                codePoint = ((lead & 0x07u) << 18) | ((b1 & 0x3Fu) << 12) |
                            ((b2 & 0x3Fu) << 6) | (b3 & 0x3Fu);
                return i + 4;
            }
            return 0;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_UTF8VALIDATEFAST_H
