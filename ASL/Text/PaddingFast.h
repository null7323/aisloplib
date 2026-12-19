// ============================================================================
//  ASL/Text/PaddingFast.h
//  文本填充快速路径：单次预留 + 批量填充字符 + 数字零填充
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志对齐列、表格固定列宽与编号补零常需要左/右/居中填充。逐字符拼接
//  会产生多次边界检查；本文件计算精确输出长度后一次预留，把填充部分
//  连续写入再追加原文，居中时奇数余量右侧多 1；另提供有符号整数的
//  零填充（符号计入宽度，如 -0042），溢出宽度时保持完整数字。
// ============================================================================
#ifndef ASL_TEXT_PADDINGFAST_H
#define ASL_TEXT_PADDINGFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>字符串与数字填充格式化工具。</summary>
    class PaddingFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PaddingFast() = delete;

        /// <summary>左侧填充直到达到指定宽度并追加到输出。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标字节宽度。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="fill">填充字节，默认空格。</param>
        static void AppendLeft(StringView text, SizeType width, String& output,
                                char fill = ' ')
        {
            if (text.Length() >= width) { output.Append(text); return; }
            const SizeType pad = width - text.Length();
            output.Reserve(output.Length() + width);
            AppendFill(fill, pad, output);
            output.Append(text);
        }

        /// <summary>右侧填充直到达到指定宽度并追加到输出。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标字节宽度。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="fill">填充字节。</param>
        static void AppendRight(StringView text, SizeType width, String& output,
                                 char fill = ' ')
        {
            if (text.Length() >= width) { output.Append(text); return; }
            const SizeType pad = width - text.Length();
            output.Reserve(output.Length() + width);
            output.Append(text);
            AppendFill(fill, pad, output);
        }

        /// <summary>两侧填充使其居中（奇数余量右侧多 1）。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标字节宽度。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="fill">填充字节。</param>
        static void AppendCenter(StringView text, SizeType width, String& output,
                                  char fill = ' ')
        {
            if (text.Length() >= width) { output.Append(text); return; }
            const SizeType pad = width - text.Length();
            const SizeType left = pad / 2;
            const SizeType right = pad - left;
            output.Reserve(output.Length() + width);
            AppendFill(fill, left, output);
            output.Append(text);
            AppendFill(fill, right, output);
        }

        /// <summary>左侧填充并返回新字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标宽度。</param>
        /// <param name="fill">填充字节。</param>
        /// <returns>填充结果。</returns>
        [[nodiscard]] static String Left(StringView text, SizeType width,
                                          char fill = ' ')
        {
            String output;
            AppendLeft(text, width, output, fill);
            return output;
        }

        /// <summary>右侧填充并返回新字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标宽度。</param>
        /// <param name="fill">填充字节。</param>
        /// <returns>填充结果。</returns>
        [[nodiscard]] static String Right(StringView text, SizeType width,
                                           char fill = ' ')
        {
            String output;
            AppendRight(text, width, output, fill);
            return output;
        }

        /// <summary>居中填充并返回新字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标宽度。</param>
        /// <param name="fill">填充字节。</param>
        /// <returns>填充结果。</returns>
        [[nodiscard]] static String Center(StringView text, SizeType width,
                                            char fill = ' ')
        {
            String output;
            AppendCenter(text, width, output, fill);
            return output;
        }

        /// <summary>把有符号整数按指定最小宽度零填充并追加。</summary>
        /// <param name="value">有符号整数。</param>
        /// <param name="width">最小总字符数（负号计入宽度）。</param>
        /// <param name="output">追加目标。</param>
        static void AppendZeroPadded(Int64 value, SizeType width, String& output)
        {
            char reversed[20];
            SizeType digits = 0;
            UInt64 magnitude = 0;
            if (value < 0)
            {
                magnitude = static_cast<UInt64>(-(value + 1)) + 1ull;
            }
            else
            {
                magnitude = static_cast<UInt64>(value);
            }
            if (magnitude == 0)
            {
                reversed[digits++] = '0';
            }
            else
            {
                while (magnitude != 0)
                {
                    reversed[digits++] = static_cast<char>('0' + (magnitude % 10));
                    magnitude /= 10;
                }
            }
            const SizeType total = digits + (value < 0 ? 1 : 0);
            output.Reserve(output.Length() + (total > width ? total : width));
            if (value < 0) { output.PushBack('-'); }
            if (width > total)
            {
                AppendFill('0', width - total, output);
            }
            while (digits > 0) { output.PushBack(reversed[--digits]); }
        }

    private:
        static void AppendFill(char fill, SizeType count, String& output)
        {
            for (SizeType i = 0; i < count; ++i) { output.PushBack(fill); }
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_PADDINGFAST_H
