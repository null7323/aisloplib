// ============================================================================
//  ASL/Text/AnsiStripFast.h
//  ANSI 转义序列剥离：CSI/OSC 与双字符 ESC 扫描，可见长度统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  终端彩色日志与进度控制在写入文件、搜索或统计列宽前需要去掉 ANSI
//  转义序列。逐字节正则既慢又容易漏掉 OSC 的 BEL/ST 终止符；本文件
//  用单遍状态识别 CSI（ESC [ ... 结束字节）、OSC（ESC ] ... BEL/ST）和
//  双字符 ESC，其余字节原样保留，并提供 HasAnsi 与 VisibleLength。
// ============================================================================
#ifndef ASL_TEXT_ANSISTRIPFAST_H
#define ASL_TEXT_ANSISTRIPFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ANSI 终端转义序列剥离与可见长度工具。</summary>
    class AnsiStripFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AnsiStripFast() = delete;

        /// <summary>剥离 ANSI 转义序列。</summary>
        /// <param name="text">含终端控制序列的文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>可见字节数。</returns>
        [[nodiscard]] static SizeType Strip(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            SizeType i = 0;
            const SizeType length = text.Length();
            while (i < length)
            {
                if (ConsumeEscape(text, i)) { continue; }
                output.PushBack(text[i++]);
            }
            return output.Length();
        }

        /// <summary>判断文本是否包含 ANSI 转义序列。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>存在至少一个转义序列返回 true。</returns>
        [[nodiscard]] static bool HasAnsi(StringView text) noexcept
        {
            SizeType i = 0;
            bool found = false;
            while (i < text.Length())
            {
                if (ConsumeEscape(text, i)) { found = true; }
                else { ++i; }
            }
            return found;
        }

        /// <summary>统计剥离转义序列后的可见字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>可见字节数。</returns>
        [[nodiscard]] static SizeType VisibleLength(StringView text) noexcept
        {
            SizeType i = 0;
            SizeType visible = 0;
            while (i < text.Length())
            {
                if (ConsumeEscape(text, i)) { continue; }
                ++visible;
                ++i;
            }
            return visible;
        }

    private:
        [[nodiscard]] static bool ConsumeEscape(StringView text,
                                                  SizeType& i) noexcept
        {
            const SizeType length = text.Length();
            if (i >= length || text[i] != '\x1B') { return false; }
            SizeType pos = i + 1;
            if (pos >= length)
            {
                i = length;
                return true;
            }
            const char kind = text[pos];
            if (kind == '[')
            {
                ++pos;
                while (pos < length)
                {
                    const unsigned char ch = static_cast<unsigned char>(text[pos++]);
                    if (ch >= 0x40 && ch <= 0x7E) { break; }
                }
                i = pos;
                return true;
            }
            if (kind == ']')
            {
                ++pos;
                while (pos < length)
                {
                    if (text[pos] == '\x07')
                    {
                        ++pos;
                        break;
                    }
                    if (text[pos] == '\x1B' && pos + 1 < length &&
                        text[pos + 1] == '\\')
                    {
                        pos += 2;
                        break;
                    }
                    ++pos;
                }
                i = pos;
                return true;
            }
            i = pos + 1;
            return true;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_ANSISTRIPFAST_H
