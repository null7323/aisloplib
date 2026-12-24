// ASL/CodeDom/CommentHeaderFormat.h
// 生成文件头注释块（File / Author / Copyright）
#ifndef ASL_CODEDOM_COMMENTHEADERFORMAT_H
#define ASL_CODEDOM_COMMENTHEADERFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>文件头注释格式化工具。</summary>
    class CommentHeaderFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CommentHeaderFormat() = delete;
        /// <summary>生成标准文件头注释。</summary>
        /// <param name="title">文件标题（非空且不含换行）。</param>
        /// <param name="author">作者（不含换行）。</param>
        /// <param name="year">版权年份。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数；参数非法返回 0。</returns>
        static SizeType Format(StringView title, StringView author, UInt32 year,
                               String& output)
        {
            output.Clear();
            output.Reserve(author.Length());
            if (title.IsEmpty() || HasNewline(title) || HasNewline(author)) { return 0; }
            AppendLine(StringView("File: "), title, output);
            AppendLine(StringView("Author: "), author, output);
            output.Append(StringView("// Copyright (c) "));
            AppendUInt(year, output);
            output.PushBack('\n');
            return output.Length();
        }
    private:
        /// <summary>行内是否含换行或 NUL。</summary>
        /// <param name="text">文本。</param>
        /// <returns>含非法字符返回 true。</returns>
        [[nodiscard]] static bool HasNewline(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\n' || text[i] == '\r' || text[i] == '\0') { return true; }
            }
            return false;
        }
        /// <summary>追加一行 // Label + 值。</summary>
        /// <param name="label">标签文本。</param>
        /// <param name="value">值文本。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendLine(StringView label, StringView value, String& output)
        {
            output.Append(StringView("// "));
            const SizeType labelLength = label.Length();
            for (SizeType i = 0; i < labelLength; ++i) { output.PushBack(label[i]); }
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i) { output.PushBack(value[i]); }
            output.PushBack('\n');
        }
        /// <summary>追加十进制整数。</summary>
        /// <param name="value">值。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendUInt(UInt32 value, String& output)
        {
            char buffer[12];
            SizeType n = 0;
            do
            {
                buffer[n++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0);
            while (n > 0) { output.PushBack(buffer[--n]); }
        }
    };
}
#endif  // ASL_CODEDOM_COMMENTHEADERFORMAT_H
