// ASL/Runtime/ParsedArgsLite.h
// 轻量命令行参数解析工具
#ifndef ASL_RUNTIME_PARSEDARGSLITE_H
#define ASL_RUNTIME_PARSEDARGSLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>轻量命令行参数解析工具内核。</summary>
    class ParsedArgsLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ParsedArgsLite() = delete;
        /// <summary>判断参数是否匹配 --name 或 --name= 形式。</summary>
        /// <param name="arg">命令行参数。</param>
        /// <param name="option">选项名（不含前导 --）。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool StartsWithOption(StringView arg, StringView option) noexcept
        {
            if (!arg.StartsWith(StringView("--"))) { return false; }
            const StringView body = arg.SubView(2);
            if (body.Length() == option.Length()) { return body == option; }
            return body.Length() > option.Length() && body[option.Length()] == '=' &&
                   body.SubView(0, option.Length()) == option;
        }
        /// <summary>提取 --name=value 中的值。</summary>
        /// <param name="arg">命令行参数。</param>
        /// <param name="option">选项名。</param>
        /// <param name="value">输出值视图。</param>
        /// <returns>存在等号形式返回 true。</returns>
        [[nodiscard]] static bool OptionValue(StringView arg, StringView option, StringView& value) noexcept
        {
            if (!StartsWithOption(arg, option)) { return false; }
            const StringView body = arg.SubView(2 + option.Length());
            if (body.IsEmpty() || body[0] != '=') { return false; }
            value = body.SubView(1);
            return true;
        }
        /// <summary>按空白拆分命令行文本并支持双引号。</summary>
        /// <param name="line">输入文本。</param>
        /// <param name="output">输出参数数组。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>参数数量，容量不足或引号未闭合返回 0。</returns>
        static SizeType SplitArgs(StringView line, String* output, SizeType capacity)
        {
            SizeType count = 0, i = 0;
            const SizeType lineLength = line.Length();
            while (i < lineLength)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                if (i >= line.Length()) { break; }
                if (count >= capacity) { return 0; }
                String word;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t')
                {
                    if (line[i] == '"')
                    {
                        ++i;
                        bool closed = false;
                        while (i < line.Length())
                        {
                            if (line[i] == '"') { ++i; closed = true; break; }
                            word.PushBack(line[i++]);
                        }
                        if (!closed) { return 0; }
                    }
                    else { word.PushBack(line[i++]); }
                }
                output[count++] = word;
            }
            return count;
        }
    };
}
#endif  // ASL_RUNTIME_PARSEDARGSLITE_H
