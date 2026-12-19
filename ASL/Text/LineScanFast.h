// ============================================================================
//  ASL/Text/LineScanFast.h
//  零拷贝行游标：统一处理 LF / CRLF / CR 行尾与末行无换行
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志、CSV 记录与配置文件逐行扫描时，常见做法先按 '\n' 切分再手工去掉
//  末尾 '\r'，会产生容器分配并遗漏独立 CR 行尾。本文件以游标推进：
//  每行返回指向原缓冲的 StringView，自动吞掉 CRLF 的 CR 与 LF，支持独立
//  CR 行尾，且末尾换行不会产生多余空行；另提供行计数与按下标定位。
// ============================================================================
#ifndef ASL_TEXT_LINESCANFAST_H
#define ASL_TEXT_LINESCANFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>零拷贝逐行扫描游标工具。</summary>
    class LineScanFast final
    {
    public:
        /// <summary>扫描状态：源文本、当前偏移与已读行号。</summary>
        struct Cursor
        {
            /// <summary>源文本视图。</summary>
            StringView Source;
            /// <summary>下一行起始字节偏移。</summary>
            SizeType Offset = 0;
            /// <summary>已返回行数（从 0 开始计数）。</summary>
            SizeType LineIndex = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        LineScanFast() = delete;

        /// <summary>创建指向文本起点的行游标。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>初始游标。</returns>
        [[nodiscard]] static Cursor Begin(StringView text) noexcept
        {
            return Cursor{text, 0, 0};
        }

        /// <summary>读取下一行内容（不含行尾换行符）。</summary>
        /// <param name="cursor">读写游标，成功后推进到下一行。</param>
        /// <param name="line">输出行视图；结束后清空。</param>
        /// <returns>读到一行返回 true；到达末尾返回 false。</returns>
        static bool Next(Cursor& cursor, StringView& line) noexcept
        {
            const SizeType length = cursor.Source.Length();
            if (cursor.Offset >= length)
            {
                cursor.Offset = length;
                line = StringView();
                return false;
            }
            const SizeType start = cursor.Offset;
            SizeType pos = start;
            while (pos < length && cursor.Source[pos] != '\n' && cursor.Source[pos] != '\r')
            {
                ++pos;
            }
            line = cursor.Source.SubView(start, pos - start);
            if (pos < length)
            {
                if (cursor.Source[pos] == '\r' && pos + 1 < length &&
                    cursor.Source[pos + 1] == '\n')
                {
                    pos += 2;
                }
                else
                {
                    ++pos;
                }
            }
            cursor.Offset = pos;
            ++cursor.LineIndex;
            return true;
        }

        /// <summary>统计文本行数（空文本为 0，末尾换行不额外计行）。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>行数。</returns>
        [[nodiscard]] static SizeType Count(StringView text) noexcept
        {
            Cursor cursor = Begin(text);
            StringView line;
            SizeType count = 0;
            while (Next(cursor, line)) { ++count; }
            return count;
        }

        /// <summary>收集全部行视图。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>行视图列表，生命周期与 text 一致。</returns>
        [[nodiscard]] static Collections::List<StringView> Collect(StringView text)
        {
            Collections::List<StringView> lines;
            Cursor cursor = Begin(text);
            StringView line;
            while (Next(cursor, line)) { lines.PushBack(line); }
            return lines;
        }

        /// <summary>按零基行号取单行视图。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="lineIndex">目标行号（从 0 开始）。</param>
        /// <param name="line">命中行视图。</param>
        /// <returns>行号存在返回 true，否则 false 且不修改 line。</returns>
        [[nodiscard]] static bool LineAt(StringView text, SizeType lineIndex,
                                          StringView& line) noexcept
        {
            Cursor cursor = Begin(text);
            StringView current;
            while (Next(cursor, current))
            {
                if (cursor.LineIndex - 1 == lineIndex)
                {
                    line = current;
                    return true;
                }
            }
            return false;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_LINESCANFAST_H
