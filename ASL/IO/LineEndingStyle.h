// ASL/IO/LineEndingStyle.h
// 行尾风格统计与主风格判定（LF / CRLF / CR）
#ifndef ASL_IO_LINEENDINGSTYLE_H
#define ASL_IO_LINEENDINGSTYLE_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::IO
{
    /// <summary>行尾计数。</summary>
    struct LineEndingCounts
    {
        /// <summary>单独 LF 数量。</summary>
        SizeType Lf = 0;
        /// <summary>CRLF 数量。</summary>
        SizeType Crlf = 0;
        /// <summary>单独 CR 数量。</summary>
        SizeType Cr = 0;
    };

    /// <summary>行尾风格检测工具。</summary>
    class LineEndingStyle final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineEndingStyle() = delete;

        /// <summary>统计行尾并给出主导风格。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="counts">输出计数（先清零）。</param>
        /// <param name="dominant">输出 "lf"、"crlf"、"cr" 或 "none"。</param>
        static void Detect(StringView text, LineEndingCounts& counts, String& dominant)
        {
            counts = LineEndingCounts();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\r')
                {
                    if (i + 1 < text.Length() && text[i + 1] == '\n')
                    {
                        ++counts.Crlf;
                        ++i;
                    }
                    else
                    {
                        ++counts.Cr;
                    }
                }
                else if (text[i] == '\n')
                {
                    ++counts.Lf;
                }
            }
            dominant.Clear();
            if (counts.Lf == 0 && counts.Crlf == 0 && counts.Cr == 0)
            {
                dominant = String("none");
            }
            else if (counts.Crlf >= counts.Lf && counts.Crlf >= counts.Cr)
            {
                dominant = String("crlf");
            }
            else if (counts.Lf >= counts.Cr)
            {
                dominant = String("lf");
            }
            else
            {
                dominant = String("cr");
            }
        }
    };
}  // namespace ASL::IO

#endif  // ASL_IO_LINEENDINGSTYLE_H
