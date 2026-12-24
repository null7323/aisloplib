// ASL/Formats/JsoncStrip.h
// JSONC 注释剥离与尾逗号清理
#ifndef ASL_FORMATS_JSONCSTRIP_H
#define ASL_FORMATS_JSONCSTRIP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>配置选项。</summary>
    struct JsoncStripOptions
    {
        /// <summary>是否删除尾随逗号。</summary>
        bool RemoveTrailingCommas = true;
        /// <summary>是否把注释替换为空格（保留偏移，便于错误定位）。</summary>
        bool PreserveOffsets = false;
    };

    /// <summary>JSONC（带注释 JSON）转换为标准 JSON。</summary>
    class JsoncStrip final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsoncStrip() = delete;
        /// <summary>去除注释与（可选）尾随逗号。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出文本（先清空）。</param>
        /// <param name="options">选项。</param>
        /// <returns>成功返回 true；字符串未闭合返回 false。</returns>
        static bool Convert(StringView text, String& output,
                            const JsoncStripOptions& options = JsoncStripOptions())
        {
            output.Clear();
            output.Reserve(text.Length());
            SizeType index = 0;
            bool inString = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text.Data()[index];
                if (inString)
                {
                    output.PushBack(ch);
                    if (ch == '\\' && index + 1 < text.Length())
                    {
                        output.PushBack(text.Data()[index + 1]);
                        index += 2;
                        continue;
                    }
                    if (ch == '"') { inString = false; }
                    ++index;
                    continue;
                }
                if (ch == '"')
                {
                    inString = true;
                    output.PushBack(ch);
                    ++index;
                    continue;
                }
                if (ch == '/' && index + 1 < text.Length())
                {
                    const char next = text.Data()[index + 1];
                    if (next == '/')
                    {
                        while (index < text.Length() && text.Data()[index] != '\n') { ++index; }
                        if (options.PreserveOffsets) { output.PushBack(' '); }
                        continue;
                    }
                    if (next == '*')
                    {
                        index += 2;
                        while (index + 1 < text.Length()
                               && !(text.Data()[index] == '*' && text.Data()[index + 1] == '/'))
                        {
                            if (options.PreserveOffsets && text.Data()[index] == '\n')
                            {
                                output.PushBack('\n');
                            }
                            ++index;
                        }
                        if (index + 1 >= text.Length()) { return false; }
                        index += 2;
                        if (options.PreserveOffsets) { output.PushBack(' '); }
                        continue;
                    }
                }
                if (options.RemoveTrailingCommas && ch == ',')
                {
                    SizeType lookahead = index + 1;
                    while (lookahead < text.Length()
                           && (text.Data()[lookahead] == ' ' || text.Data()[lookahead] == '\t'
                               || text.Data()[lookahead] == '\r' || text.Data()[lookahead] == '\n'))
                    {
                        ++lookahead;
                    }
                    if (lookahead < text.Length()
                        && (text.Data()[lookahead] == '}' || text.Data()[lookahead] == ']'))
                    {
                        if (options.PreserveOffsets) { output.PushBack(' '); }
                        ++index;
                        continue;
                    }
                }
                output.PushBack(ch);
                ++index;
            }
            return !inString;
        }
        /// <summary>统计注释行数（不修改文本）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>注释条数。</returns>
        [[nodiscard]] static SizeType CountComments(StringView text)
        {
            SizeType total = 0;
            SizeType index = 0;
            bool inString = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text.Data()[index];
                if (inString)
                {
                    if (ch == '\\') { index += 2; continue; }
                    if (ch == '"') { inString = false; }
                    ++index;
                    continue;
                }
                if (ch == '"')
                {
                    inString = true;
                    ++index;
                    continue;
                }
                if (ch == '/' && index + 1 < text.Length())
                {
                    if (text.Data()[index + 1] == '/')
                    {
                        ++total;
                        while (index < text.Length() && text.Data()[index] != '\n') { ++index; }
                        continue;
                    }
                    if (text.Data()[index + 1] == '*')
                    {
                        ++total;
                        index += 2;
                        while (index + 1 < text.Length()
                               && !(text.Data()[index] == '*' && text.Data()[index + 1] == '/'))
                        {
                            ++index;
                        }
                        index += 2;
                        continue;
                    }
                }
                ++index;
            }
            return total;
        }
    };
}
#endif  // ASL_FORMATS_JSONCSTRIP_H
