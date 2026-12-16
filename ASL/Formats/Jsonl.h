// ============================================================================
//  ASL/Formats/Jsonl.h
//  JSON Lines（换行分隔 JSON）读写。
//
//    * 每行一个独立 JSON 值；空行默认跳过，可选跳过 '#' 注释行；
//    * 错误信息带 1 基行号，便于定位坏行；
//    * 可限制单行最大长度，防止超长行拖垮解析；
//    * 任意一行非法则整体失败且不修改输出；
//    * 写出为一行一个紧凑 JSON，末尾带换行。
// ============================================================================
#ifndef ASL_FORMATS_JSONL_H
#define ASL_FORMATS_JSONL_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Serialization/Json.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>JSON Lines 解析选项。</summary>
    struct JsonlOptions
    {
        /// <summary>跳过空白行（默认开启）。</summary>
        bool SkipBlankLines = true;
        /// <summary>跳过以 '#' 开头的注释行。</summary>
        bool AllowComments = false;
        /// <summary>单行最大字节数；0 表示不限。</summary>
        SizeType MaxLineLength = 0;
    };

    /// <summary>JSON Lines 编解码器。</summary>
    class Jsonl final
    {
    public:
        /// <summary>解析多行 JSON。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="values">输出值列表；失败时保持不变。</param>
        /// <param name="options">解析选项。</param>
        /// <param name="error">可选错误说明（含行号）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, Collections::List<Serialization::JsonValue>& values,
                          const JsonlOptions& options = JsonlOptions(),
                          String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Serialization::JsonValue> parsed;
            SizeType index = 0;
            Int32 lineNumber = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text.Data()[end] != '\n') { ++end; }
                StringView line = text.SubString(index, end - index);
                if (!line.IsEmpty() && line.Data()[line.Length() - 1] == '\r')
                {
                    line = StringView(line.Data(), line.Length() - 1);
                }
                ++lineNumber;
                const StringView trimmed = line.Trim();
                const bool isBlank = trimmed.IsEmpty();
                const bool isComment = !isBlank && trimmed.Data()[0] == '#';
                if (!(isBlank && options.SkipBlankLines) &&
                    !(isComment && options.AllowComments))
                {
                    if (options.MaxLineLength != 0 && line.Length() > options.MaxLineLength)
                    {
                        SetLineError(error, lineNumber, "行长度超限");
                        return false;
                    }
                    Serialization::JsonValue value;
                    String parseError;
                    if (!Serialization::JsonValue::TryParse(String(line), value, &parseError))
                    {
                        SetLineError(error, lineNumber,
                                     parseError.IsEmpty() ? String("JSON 非法")
                                                          : parseError);
                        return false;
                    }
                    parsed.PushBack(std::move(value));
                }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            values = std::move(parsed);
            return true;
        }

        /// <summary>解析单行 JSON。</summary>
        /// <param name="line">一行文本。</param>
        /// <param name="value">输出值。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool TryParseLine(StringView line, Serialization::JsonValue& value,
                                 String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            return Serialization::JsonValue::TryParse(String(line), value, error);
        }

        /// <summary>按行写出 JSON。</summary>
        /// <param name="values">值列表。</param>
        /// <returns>每行一个紧凑 JSON，末尾带换行。</returns>
        static String Write(const Collections::List<Serialization::JsonValue>& values)
        {
            String text;
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                text.Append(values[index].ToText(false));
                text.PushBack('\n');
            }
            return text;
        }

    private:
        /// <summary>拼接带行号的错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="lineNumber">行号（1 基）。</param>
        /// <param name="message">说明。</param>
        static void SetLineError(String* error, Int32 lineNumber, const String& message)
        {
            if (error == nullptr) { return; }
            String text("第 ");
            AppendInt(text, lineNumber);
            text.Append(" 行：");
            text.Append(message);
            *error = std::move(text);
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendInt(String& text, Int32 value)
        {
            if (value <= 0)
            {
                text.PushBack('0');
                return;
            }
            char buffer[12];
            SizeType length = 0;
            while (value > 0 && length < 12)
            {
                buffer[length++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            while (length > 0) { text.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_JSONL_H
