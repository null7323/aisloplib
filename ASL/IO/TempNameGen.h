// ASL/IO/TempNameGen.h
// 临时文件名生成与清洗
#ifndef ASL_IO_TEMPNAMEGEN_H
#define ASL_IO_TEMPNAMEGEN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>临时文件名生成与清洗工具。</summary>
    class TempNameGen final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TempNameGen() = delete;
        /// <summary>生成确定性的临时文件名。</summary>
        /// <param name="processId">进程号。</param>
        /// <param name="counter">计数器。</param>
        /// <param name="timestamp">时间戳。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Build(UInt64 processId, UInt64 counter, UInt64 timestamp, String& output)
        {
            output.Clear();
            output.Append(StringView("tmp-"));
            AppendUInt(processId, output);
            output.PushBack('-');
            AppendUInt(counter, output);
            output.PushBack('-');
            AppendUInt(timestamp, output);
            return output.Length();
        }
        /// <summary>生成带扩展名的临时文件名（扩展名可带或不带点）。</summary>
        /// <param name="processId">进程号。</param>
        /// <param name="counter">计数器。</param>
        /// <param name="timestamp">时间戳。</param>
        /// <param name="extension">扩展名。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType BuildWithExtension(UInt64 processId, UInt64 counter, UInt64 timestamp,
                                           StringView extension, String& output)
        {
            (void)Build(processId, counter, timestamp, output);
            SizeType start = 0;
            if (!extension.IsEmpty() && extension[0] == '.') { start = 1; }
            if (start < extension.Length())
            {
                output.PushBack('.');
                for (SizeType i = start; i < extension.Length(); ++i) { output.PushBack(extension[i]); }
            }
            return output.Length();
        }
        /// <summary>把任意文本清洗为安全文件名字符。</summary>
        /// <param name="candidate">候选名称。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Sanitize(StringView candidate, String& output)
        {
            output.Clear();
            output.Reserve(candidate.Length());
            const SizeType candidateLength = candidate.Length();
            for (SizeType i = 0; i < candidateLength; ++i)
            {
                const char ch = candidate[i];
                const bool safe = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                    (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-';
                output.PushBack(safe ? ch : '_');
            }
            return output.Length();
        }
        /// <summary>判断名称是否不含路径分隔符且不是特殊目录名。</summary>
        /// <param name="name">候选名称。</param>
        /// <returns>安全返回 true。</returns>
        [[nodiscard]] static bool IsSafeName(StringView name) noexcept
        {
            if (name.IsEmpty() || name == StringView(".") || name == StringView("..")) { return false; }
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                const char ch = name[i];
                if (ch == '/' || ch == '\\' || ch == ':' || ch == '\0') { return false; }
            }
            return true;
        }
    private:
        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="value">数值。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendUInt(UInt64 value, String& output)
        {
            char digits[24] = {};
            SizeType count = 0;
            do { digits[count++] = static_cast<char>('0' + (value % 10ull)); value /= 10ull; }
            while (value > 0);
            while (count > 0) { output.PushBack(digits[--count]); }
        }
    };
}
#endif  // ASL_IO_TEMPNAMEGEN_H
