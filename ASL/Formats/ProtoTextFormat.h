// ASL/Formats/ProtoTextFormat.h
// Protocol Buffers 文本格式（字段: 值）
#ifndef ASL_FORMATS_PROTOTEXTFORMAT_H
#define ASL_FORMATS_PROTOTEXTFORMAT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>文本格式中的一条字段。</summary>
    struct ProtoTextField
    {
        /// <summary>字段名（可含点路径前缀）。</summary>
        String Name;
        /// <summary>字段值（字符串保留引号内原文，去掉引号）。</summary>
        String Value;
        /// <summary>嵌套深度（按花括号计）。</summary>
        Int32 Depth = 0;
    };

    /// <summary>protobuf 文本格式解析器。</summary>
    class ProtoTextFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ProtoTextFormat() = delete;
        /// <summary>解析文本格式。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="fields">输出字段列表（先清空）。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, Collections::List<ProtoTextField>& fields,
                          String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            fields.Clear();
            fields.Reserve(text.Length());
            Int32 depth = 0;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text.Data()[index];
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == ',' || ch == ';')
                {
                    ++index;
                    continue;
                }
                if (ch == '#')
                {
                    while (index < text.Length() && text.Data()[index] != '\n') { ++index; }
                    continue;
                }
                if (ch == '}')
                {
                    if (depth <= 0)
                    {
                        if (error != nullptr) { *error = String("花括号不匹配"); }
                        fields.Clear();
                        return false;
                    }
                    --depth;
                    ++index;
                    continue;
                }
                const SizeType nameBegin = index;
                while (index < text.Length() && (IsNameChar(text.Data()[index])))
                {
                    ++index;
                }
                if (index == nameBegin)
                {
                    if (error != nullptr) { *error = String("非法字段名"); }
                    fields.Clear();
                    return false;
                }
                const String name = text.SubString(nameBegin, index - nameBegin).ToString();
                while (index < text.Length() && (text.Data()[index] == ' ' || text.Data()[index] == '\t'))
                {
                    ++index;
                }
                if (index < text.Length() && text.Data()[index] == '{')
                {
                    ++depth;
                    ++index;
                    ProtoTextField nested;
                    nested.Name = name;
                    nested.Depth = depth - 1;
                    fields.PushBack(nested);
                    continue;
                }
                if (index >= text.Length() || text.Data()[index] != ':')
                {
                    if (error != nullptr) { *error = String("缺少冒号"); }
                    fields.Clear();
                    return false;
                }
                ++index;
                while (index < text.Length() && (text.Data()[index] == ' ' || text.Data()[index] == '\t'))
                {
                    ++index;
                }
                ProtoTextField field;
                field.Name = name;
                field.Depth = depth;
                if (index < text.Length() && text.Data()[index] == '{')
                {
                    ++depth;
                    ++index;
                    fields.PushBack(field);
                    continue;
                }
                if (index < text.Length() && (text.Data()[index] == '"' || text.Data()[index] == '\''))
                {
                    const char quote = text.Data()[index];
                    ++index;
                    SizeType valueBegin = index;
                    while (index < text.Length() && text.Data()[index] != quote) { ++index; }
                    field.Value = text.SubString(valueBegin, index - valueBegin).ToString();
                    if (index < text.Length()) { ++index; }
                }
                else
                {
                    const SizeType valueBegin = index;
                    while (index < text.Length() && text.Data()[index] != ' '
                           && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                    {
                        ++index;
                    }
                    field.Value = text.SubString(valueBegin, index - valueBegin).ToString();
                }
                fields.PushBack(field);
            }
            if (depth != 0)
            {
                if (error != nullptr) { *error = String("花括号不匹配"); }
                fields.Clear();
                return false;
            }
            return true;
        }
        /// <summary>按字段名取第一个值。</summary>
        /// <param name="fields">字段列表。</param>
        /// <param name="name">字段名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool Find(const Collections::List<ProtoTextField>& fields,
                                       StringView name, String& value)
        {
            for (SizeType index = 0; index < fields.Count(); ++index)
            {
                if (fields[index].Name == String(name))
                {
                    value = fields[index].Value;
                    return true;
                }
            }
            return false;
        }
    private:
        /// <summary>字段名字符（字母、数字、下划线、点）。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsNameChar(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')
                || (ch >= '0' && ch <= '9') || ch == '_' || ch == '.';
        }
    };
}
#endif  // ASL_FORMATS_PROTOTEXTFORMAT_H
