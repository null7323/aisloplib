// ============================================================================
//  ASL/Text/LineEndingNormalizeFast.h
//  行尾归一化快速路径：CRLF / CR → LF，安全区段批量拷贝与原地压缩
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  跨平台文本读入后常含 CRLF 或老的 CR 行尾。逐字节 PushBack 会反复检查
//  容量并阻碍大段 memcpy。本文件先一次扫描统计转换后的精确长度，再按
//  "普通区段 Append(StringView) + 行尾单字节写" 推进；另提供原地压缩，
//  只向前移动字节、输出长度 ≤ 输入长度、零额外分配。
// ============================================================================
#ifndef ASL_TEXT_LINEENDINGNORMALIZEFAST_H
#define ASL_TEXT_LINEENDINGNORMALIZEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>行尾归一化（CRLF / CR → LF）工具。</summary>
    class LineEndingNormalizeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineEndingNormalizeFast() = delete;

        /// <summary>统计三类行尾出现次数。</summary>
        struct Counts
        {
            /// <summary>CRLF 双字节行尾个数。</summary>
            SizeType CrLf = 0;
            /// <summary>独立的 LF（非 CRLF）个数。</summary>
            SizeType Lf = 0;
            /// <summary>独立的 CR（非 CRLF）个数。</summary>
            SizeType Cr = 0;

            /// <summary>总行数（行尾总数）。</summary>
            /// <returns>CrLf + Lf + Cr。</returns>
            [[nodiscard]] SizeType Total() const noexcept
            {
                return CrLf + Lf + Cr;
            }
        };

        /// <summary>统计文本中的行尾类别。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>分类计数。</returns>
        [[nodiscard]] static Counts Count(StringView text) noexcept
        {
            Counts result;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '\r')
                {
                    if (i + 1 < text.Length() && text[i + 1] == '\n')
                    {
                        ++result.CrLf;
                        ++i;
                    }
                    else
                    {
                        ++result.Cr;
                    }
                }
                else if (text[i] == '\n')
                {
                    ++result.Lf;
                }
            }
            return result;
        }

        /// <summary>计算归一化后的精确字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>Normalize 返回的字符串长度。</returns>
        [[nodiscard]] static SizeType NormalizedLength(StringView text) noexcept
        {
            const Counts counts = Count(text);
            return text.Length() - counts.CrLf;
        }

        /// <summary>判断文本是否已全部使用 LF（不含 CR 字节）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>无 CR 返回 true。</returns>
        [[nodiscard]] static bool IsNormalized(StringView text) noexcept
        {
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '\r') { return false; }
            }
            return true;
        }

        /// <summary>归一化并追加到目标字符串（精确预留一次）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">追加目标。</param>
        static void NormalizeInto(StringView text, String& output)
        {
            const SizeType extra = NormalizedLength(text);
            if (extra == 0) { return; }
            output.Reserve(output.Length() + extra);
            SizeType safeStart = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '\r')
                {
                    if (i > safeStart)
                    {
                        output.Append(StringView(text.Data() + safeStart, i - safeStart));
                    }
                    output.PushBack('\n');
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                    safeStart = i + 1;
                }
            }
            if (text.Length() > safeStart)
            {
                output.Append(StringView(text.Data() + safeStart,
                                         text.Length() - safeStart));
            }
        }

        /// <summary>归一化文本为 LF 行尾。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>归一化结果。</returns>
        [[nodiscard]] static String Normalize(StringView text)
        {
            String output;
            NormalizeInto(text, output);
            return output;
        }

        /// <summary>原地归一化可变缓冲区，返回新的有效长度（≤ 原长度）。</summary>
        /// <param name="data">可写字符缓冲区。</param>
        /// <param name="length">原始有效长度。</param>
        /// <returns>归一化后的有效长度；data 为空时返回 0。</returns>
        static SizeType NormalizeInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType write = 0;
            for (SizeType read = 0; read < length; ++read)
            {
                const char ch = data[read];
                if (ch == '\r')
                {
                    data[write++] = '\n';
                    if (read + 1 < length && data[read + 1] == '\n') { ++read; }
                }
                else
                {
                    data[write++] = ch;
                }
            }
            return write;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_LINEENDINGNORMALIZEFAST_H
