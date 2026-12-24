// ASL/CodeDom/LineNumberDirective.h
// 生成 #line 行号指令并转义文件名
#ifndef ASL_CODEDOM_LINENUMBERDIRECTIVE_H
#define ASL_CODEDOM_LINENUMBERDIRECTIVE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>#line 指令格式化工具。</summary>
    class LineNumberDirective final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineNumberDirective() = delete;
        /// <summary>格式化 #line N "file" 指令行。</summary>
        /// <param name="line">行号。</param>
        /// <param name="file">源文件名（不含换行）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="newline">行尾字符。</param>
        /// <returns>输出字节数；文件名非法返回 0。</returns>
        static SizeType Format(UInt32 line, StringView file, String& output,
                               char newline = '\n')
        {
            output.Clear();
            output.Reserve(file.Length());
            const SizeType fileLength = file.Length();
            for (SizeType i = 0; i < fileLength; ++i)
            {
                if (file[i] == '\n' || file[i] == '\r' || file[i] == '\0') { return 0; }
            }
            output.Append(StringView("#line "));
            AppendUInt(line, output);
            output.Append(StringView(" \""));
            for (SizeType i = 0; i < file.Length(); ++i)
            {
                const char ch = file[i];
                if (ch == '"' || ch == '\\') { output.PushBack('\\'); }
                output.PushBack(ch);
            }
            output.PushBack('"');
            if (newline != 0) { output.PushBack(newline); }
            return output.Length();
        }
    private:
        /// <summary>追加十进制无符号整数。</summary>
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
#endif  // ASL_CODEDOM_LINENUMBERDIRECTIVE_H
