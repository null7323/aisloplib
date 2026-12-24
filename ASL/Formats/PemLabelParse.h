// ASL/Formats/PemLabelParse.h
// PEM 封装标签解析
#ifndef ASL_FORMATS_PEMLABELPARSE_H
#define ASL_FORMATS_PEMLABELPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PEM 封装字段。</summary>
    struct PemLabelParseInfo
    {
        /// <summary>BEGIN 行声明的标签（如 CERTIFICATE）。</summary>
        String Label;
        /// <summary>标签与结束标签之间的内容行数。</summary>
        SizeType BodyLineCount = 0;
        /// <summary>结束标签的标签名是否与开始标签一致。</summary>
        bool IsMatched = false;
        /// <summary>是否找到结束标记行。</summary>
        bool IsClosed = false;
    };

    /// <summary>PEM 标签解析器。</summary>
    /// <remarks>
    /// 只关心结构行：以 "-----BEGIN " 开头的行提供标签，以 "-----END " 开头的行闭合
    /// 封装，两者标签去掉尾部连字符后必须相同。中间的空行不计入内容行数，
    /// CRLF 与 LF 均按行分隔处理。
    /// </remarks>
    class PemLabelParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PemLabelParse() = delete;

        /// <summary>解析 PEM 封装结构。</summary>
        /// <param name="text">文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>找到 BEGIN 行返回 true。</returns>
        static bool Parse(StringView text, PemLabelParseInfo& info)
        {
            info = PemLabelParseInfo();
            const StringView beginMark("-----BEGIN ");
            const StringView endMark("-----END ");
            SizeType index = 0;
            bool started = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType start = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(start, index - start).Trim();
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                if (!started)
                {
                    if (line.StartsWith(beginMark))
                    {
                        info.Label = ExtractLabel(line.SubString(beginMark.Length()));
                        started = true;
                    }
                    continue;
                }
                if (line.StartsWith(endMark))
                {
                    const String closing = ExtractLabel(line.SubString(endMark.Length()));
                    info.IsMatched = closing == info.Label;
                    info.IsClosed = true;
                    return true;
                }
                if (!line.IsEmpty()) { ++info.BodyLineCount; }
            }
            return started;
        }

        /// <summary>判断文本是否包含 PEM 开始标记。</summary>
        /// <param name="text">文本。</param>
        /// <returns>含 "-----BEGIN " 返回 true。</returns>
        [[nodiscard]] static bool IsPem(StringView text) noexcept
        {
            return text.IndexOf(StringView("-----BEGIN ")) != StringView::NPos;
        }

        /// <summary>从标记后的文本取出标签名。</summary>
        /// <param name="rest">去掉 "-----BEGIN " 后的剩余文本。</param>
        /// <returns>去掉尾部连字符与首尾空白的标签。</returns>
        [[nodiscard]] static String ExtractLabel(StringView rest)
        {
            SizeType length = rest.Length();
            while (length > 0 && rest.Data()[length - 1] == '-') { --length; }
            return String(rest.SubView(0, length).Trim());
        }
    };
}
#endif  // ASL_FORMATS_PEMLABELPARSE_H
