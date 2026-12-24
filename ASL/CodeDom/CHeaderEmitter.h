#pragma once

// ============================================================================
//  ASL/CodeDom/CHeaderEmitter.h
//  C 头文件代码生成 —— 由结构体/枚举模型生成带 include guard 的 .h 片段
//
//  生成内容
//  --------------------------------------------------------------------------
//  * <c>#ifndef GUARD / #define GUARD</c> 与结尾 <c>#endif /* GUARD */</c>；
//  * 固定包含 <c>&lt;stdint.h&gt;</c>，模型使用 bool 时追加 <c>&lt;stdbool.h&gt;</c>；
//  * typedef struct（可加 <c>#pragma pack(push, 1)</c> / <c>#pragma pack(pop)</c>）；
//  * typedef enum（末项不带逗号，支持每项注释与显式枚举值）。
//
//  失败语义
//  --------------------------------------------------------------------------
//  guard 为空/非法、类型或成员名非法、成员缺类型或重名、枚举无值或值重名时
//  返回 false，输出保持不变。
// ============================================================================

#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>C 结构体字段描述。</summary>
    struct CField final
    {
        /// <summary>字段类型（常用语言类型名或 C 类型名）。</summary>
        String Type;
        /// <summary>字段名。</summary>
        String Name;
        /// <summary>字段行尾注释（/* ... */）。</summary>
        String Comment;
    };

    /// <summary>C 结构体描述。</summary>
    struct CStruct final
    {
        /// <summary>结构体名（同时作为 typedef 名）。</summary>
        String Name;
        /// <summary>结构体注释。</summary>
        String Comment;
        /// <summary>是否按 1 字节对齐包装。</summary>
        bool Packed = false;
        /// <summary>字段列表。</summary>
        Collections::List<CField> Fields;
    };

    /// <summary>C 枚举成员描述。</summary>
    struct CEnumValue final
    {
        /// <summary>枚举常量名。</summary>
        String Name;
        /// <summary>显式枚举值。</summary>
        Int64 Value = 0;
        /// <summary>成员注释。</summary>
        String Comment;
    };

    /// <summary>C 枚举描述。</summary>
    struct CEnum final
    {
        /// <summary>枚举类型名。</summary>
        String Name;
        /// <summary>枚举注释。</summary>
        String Comment;
        /// <summary>枚举成员列表（至少一项）。</summary>
        Collections::List<CEnumValue> Values;
    };

    /// <summary>C 头文件模型。</summary>
    struct CHeaderModel final
    {
        /// <summary>include guard 宏名。</summary>
        String Guard;
        /// <summary>结构体列表。</summary>
        Collections::List<CStruct> Structs;
        /// <summary>枚举列表。</summary>
        Collections::List<CEnum> Enums;
    };

    /// <summary>C 头文件代码生成器。</summary>
    class CHeaderEmitter final
    {
    public:
        /// <summary>生成 C 头文件片段。</summary>
        /// <param name="model">头文件模型。</param>
        /// <param name="output">输出：生成的源码；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Emit(const CHeaderModel& model, String& output,
                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (model.Guard.IsEmpty())
            {
                return Fail(error, "guard must not be empty");
            }
            if (!IsValidIdentifier(StringView(model.Guard)))
            {
                return Fail(error, "invalid guard name: ", model.Guard);
            }
            bool needsBool = false;
            for (SizeType i = 0; i < model.Structs.Count(); ++i)
            {
                const CStruct& item = model.Structs[i];
                if (!IsValidIdentifier(StringView(item.Name)))
                {
                    return Fail(error, "invalid struct name: ", item.Name);
                }
                for (SizeType j = 0; j < i; ++j)
                {
                    if (model.Structs[j].Name == item.Name)
                    {
                        return Fail(error, "duplicate struct: ", item.Name);
                    }
                }
                for (SizeType k = 0; k < item.Fields.Count(); ++k)
                {
                    const CField& field = item.Fields[k];
                    if (!IsValidIdentifier(StringView(field.Name)))
                    {
                        return Fail(error, "invalid field name: ", field.Name);
                    }
                    if (field.Type.IsEmpty())
                    {
                        return Fail(error, "field missing type: ", field.Name);
                    }
                    for (SizeType m = 0; m < k; ++m)
                    {
                        if (item.Fields[m].Name == field.Name)
                        {
                            return Fail(error, "duplicate field: ", field.Name);
                        }
                    }
                    if (MapTypeInternal(StringView(field.Type)).Contains(StringView("bool")))
                    {
                        needsBool = true;
                    }
                }
            }
            for (SizeType i = 0; i < model.Enums.Count(); ++i)
            {
                const CEnum& item = model.Enums[i];
                if (!IsValidIdentifier(StringView(item.Name)))
                {
                    return Fail(error, "invalid enum name: ", item.Name);
                }
                if (item.Values.IsEmpty())
                {
                    return Fail(error, "enum requires at least one value: ", item.Name);
                }
                for (SizeType k = 0; k < item.Values.Count(); ++k)
                {
                    const CEnumValue& value = item.Values[k];
                    if (!IsValidIdentifier(StringView(value.Name)))
                    {
                        return Fail(error, "invalid enum value: ", value.Name);
                    }
                    for (SizeType m = 0; m < k; ++m)
                    {
                        if (item.Values[m].Name == value.Name)
                        {
                            return Fail(error, "duplicate enum value: ", value.Name);
                        }
                    }
                }
            }

            String text("#ifndef ");
            text.Append(model.Guard);
            text.Append(String("\n#define "));
            text.Append(model.Guard);
            text.Append(String("\n\n#include <stdint.h>\n"));
            if (needsBool) { text.Append(String("#include <stdbool.h>\n")); }
            text.PushBack('\n');
            for (SizeType i = 0; i < model.Structs.Count(); ++i)
            {
                const CStruct& item = model.Structs[i];
                if (item.Packed) { text.Append(String("#pragma pack(push, 1)\n")); }
                if (!item.Comment.IsEmpty())
                {
                    text.Append(String("/* "));
                    text.Append(item.Comment);
                    text.Append(String(" */\n"));
                }
                text.Append(String("typedef struct "));
                text.Append(item.Name);
                text.Append(String(" {\n"));
                for (SizeType k = 0; k < item.Fields.Count(); ++k)
                {
                    const CField& field = item.Fields[k];
                    text.Append(String("    "));
                    text.Append(MapTypeInternal(StringView(field.Type)));
                    text.PushBack(' ');
                    text.Append(field.Name);
                    text.PushBack(';');
                    if (!field.Comment.IsEmpty())
                    {
                        text.Append(String(" /* "));
                        text.Append(field.Comment);
                        text.Append(String(" */"));
                    }
                    text.PushBack('\n');
                }
                text.Append(String("} "));
                text.Append(item.Name);
                text.Append(String(";\n"));
                if (item.Packed) { text.Append(String("#pragma pack(pop)\n")); }
                text.PushBack('\n');
            }
            for (SizeType i = 0; i < model.Enums.Count(); ++i)
            {
                const CEnum& item = model.Enums[i];
                if (!item.Comment.IsEmpty())
                {
                    text.Append(String("/* "));
                    text.Append(item.Comment);
                    text.Append(String(" */\n"));
                }
                text.Append(String("typedef enum "));
                text.Append(item.Name);
                text.Append(String(" {\n"));
                for (SizeType k = 0; k < item.Values.Count(); ++k)
                {
                    const CEnumValue& value = item.Values[k];
                    if (!value.Comment.IsEmpty())
                    {
                        text.Append(String("    /* "));
                        text.Append(value.Comment);
                        text.Append(String(" */\n"));
                    }
                    text.Append(String("    "));
                    text.Append(value.Name);
                    text.Append(String(" = "));
                    text.Append(FormatInt(value.Value));
                    if (k + 1 < item.Values.Count()) { text.PushBack(','); }
                    text.PushBack('\n');
                }
                text.Append(String("} "));
                text.Append(item.Name);
                text.Append(String(";\n\n"));
            }
            text.Append(String("#endif /* "));
            text.Append(model.Guard);
            text.Append(String(" */\n"));
            output = std::move(text);
            return true;
        }

        /// <summary>把常用类型名映射为 C 类型。</summary>
        /// <param name="type">类型名。</param>
        /// <returns>C 类型名。</returns>
        [[nodiscard]] static String MapType(StringView type)
        {
            return MapTypeInternal(type);
        }

        /// <summary>判断是否为合法 C 标识符。</summary>
        /// <param name="name">标识符文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidIdentifier(StringView name) noexcept
        {
            if (name.IsEmpty()) { return false; }
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                const char ch = name[i];
                const bool alpha = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
                const bool digit = ch >= '0' && ch <= '9';
                if (i == 0 ? !alpha : !(alpha || digit)) { return false; }
            }
            return true;
        }

    private:
        /// <summary>映射类型名。</summary>
        /// <param name="type">类型名。</param>
        /// <returns>C 类型名。</returns>
        [[nodiscard]] static String MapTypeInternal(StringView type)
        {
            if (type == StringView("Int8")) { return String("int8_t"); }
            if (type == StringView("UInt8") || type == StringView("Byte")) { return String("uint8_t"); }
            if (type == StringView("Int16")) { return String("int16_t"); }
            if (type == StringView("UInt16")) { return String("uint16_t"); }
            if (type == StringView("Int32")) { return String("int32_t"); }
            if (type == StringView("UInt32")) { return String("uint32_t"); }
            if (type == StringView("Int64")) { return String("int64_t"); }
            if (type == StringView("UInt64")) { return String("uint64_t"); }
            if (type == StringView("Float32")) { return String("float"); }
            if (type == StringView("Float64")) { return String("double"); }
            if (type == StringView("Boolean")) { return String("bool"); }
            if (type == StringView("Char")) { return String("char"); }
            if (type == StringView("String")) { return String("char*"); }
            if (type == StringView("Bytes")) { return String("uint8_t*"); }
            if (type == StringView("DateTime")) { return String("int64_t"); }
            if (type == StringView("Object")) { return String("void*"); }
            return String(type);
        }

        /// <summary>格式化十进制整数。</summary>
        /// <param name="value">整数。</param>
        /// <returns>十进制文本。</returns>
        [[nodiscard]] static String FormatInt(Int64 value)
        {
            if (value == 0) { return String("0"); }
            String text;
            bool negative = value < 0;
            UInt64 magnitude = negative ? static_cast<UInt64>(-(value + 1)) + 1ULL
                                        : static_cast<UInt64>(value);
            char buffer[24];
            int count = 0;
            do
            {
                buffer[count++] = static_cast<char>('0' + magnitude % 10);
                magnitude /= 10;
            } while (magnitude > 0);
            if (negative) { text.PushBack('-'); }
            while (count > 0) { text.PushBack(buffer[--count]); }
            return text;
        }

        /// <summary>写入错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="message">固定消息。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        /// <summary>写入带细节的错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="prefix">消息前缀。</param>
        /// <param name="detail">细节文本。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const char* prefix, const String& detail)
        {
            if (error != nullptr)
            {
                String message(prefix);
                message.Append(detail);
                *error = std::move(message);
            }
            return false;
        }
    };
}  // namespace ASL::CodeDom
