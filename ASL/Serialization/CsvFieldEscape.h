// ASL/Serialization/CsvFieldEscape.h
// CSV 字段转义
#ifndef ASL_SERIALIZATION_CSVFIELDESCAPE_H
#define ASL_SERIALIZATION_CSVFIELDESCAPE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>CSV 字段转义工具。</summary>
    class CsvFieldEscape final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CsvFieldEscape() = delete;
        /// <summary>必要时为 CSV 字段加双引号并把内部双引号翻倍。</summary>
        /// <param name="field">原始字段。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Escape(StringView field, String& output)
        {
            output.Clear();
            output.Reserve(field.Length());
            bool needsQuote = false;
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
            {
                const char ch = field[i];
                if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') { needsQuote = true; break; }
            }
            if (needsQuote) { output.PushBack('"'); }
            for (SizeType i = 0; i < field.Length(); ++i)
            {
                const char ch = field[i];
                if (needsQuote && ch == '"') { output.PushBack('"'); }
                output.PushBack(ch);
            }
            if (needsQuote) { output.PushBack('"'); }
            return output.Length();
        }
    };
}
#endif  // ASL_SERIALIZATION_CSVFIELDESCAPE_H
