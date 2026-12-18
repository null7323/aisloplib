#pragma once

// ============================================================================
//  ASL/Formats/Ubjson.h
//  Universal Binary JSON（UBJSON Draft 12）读写
//
//  支持：N/T/F/Z 标量标记，i/U/I/u/l/L 整数，d/D 浮点，C 字符，S 字符串，
//        A/O 动态容器，[/] 与 {/} 强类型优化容器，H 大长度标记。
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法结构返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstring>
#include <limits>

namespace ASL::Formats
{
    /// <summary>UBJSON 值类型。</summary>
    enum class UbjsonType
    {
        /// <summary>空值（N）。</summary>
        Null,
        /// <summary>布尔值（T/F）。</summary>
        Boolean,
        /// <summary>有符号整数（i/I/l）。</summary>
        Int,
        /// <summary>无符号整数（U/u/L）。</summary>
        UInt,
        /// <summary>浮点数（d/D）。</summary>
        Float,
        /// <summary>单字符（C）。</summary>
        Char,
        /// <summary>UTF-8 字符串（S）。</summary>
        String,
        /// <summary>数组（A 或 []）。</summary>
        Array,
        /// <summary>对象（O 或 {}）。</summary>
        Object
    };

    /// <summary>UBJSON 值节点；对象键名保存在 Keys，值保存在 Items（按位置对应）。</summary>
    struct UbjsonValue
    {
        /// <summary>值类型。</summary>
        UbjsonType Type = UbjsonType::Null;
        /// <summary>布尔值。</summary>
        bool Boolean = false;
        /// <summary>有符号整数值。</summary>
        Int64 IntValue = 0;
        /// <summary>无符号整数值。</summary>
        UInt64 UIntValue = 0;
        /// <summary>浮点数值。</summary>
        double FloatValue = 0.0;
        /// <summary>字符值。</summary>
        char CharValue = '\0';
        /// <summary>字符串值。</summary>
        String Text;
        /// <summary>对象键名列表（仅 Object 使用）。</summary>
        Collections::List<String> Keys;
        /// <summary>数组元素或对象值列表。</summary>
        Collections::List<UbjsonValue> Items;
    };

    /// <summary>Universal Binary JSON 编解码器。</summary>
    class Ubjson final
    {
    public:
        /// <summary>解析二进制 UBJSON 文档；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, UbjsonValue& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SizeType offset = 0;
            UbjsonValue parsed;
            if (!ReadValue(input, offset, parsed, error, 0)) { return false; }
            SkipNoOps(input, offset);
            if (offset != input.Length())
            {
                return Fail(error, "trailing bytes after document");
            }
            output = std::move(parsed);
            return true;
        }

        /// <summary>写出二进制 UBJSON 文档；结构非法时返回空串。</summary>
        [[nodiscard]] static String Write(const UbjsonValue& value)
        {
            String output;
            if (!WriteValue(value, output, 0)) { return String(); }
            return output;
        }

    private:
        static constexpr SizeType MaxDepth = 128;

        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        static void SkipNoOps(StringView input, SizeType& offset)
        {
            while (offset < input.Length() && input[offset] == 'Z') { ++offset; }
        }

        [[nodiscard]] static SizeType WidthOf(char marker)
        {
            switch (marker)
            {
            case 'i': case 'U': case 'C': return 1;
            case 'I': case 'u': case 'd': return 2;
            case 'l': case 'L': case 'D': return 8;
            default: return 0;
            }
        }

        [[nodiscard]] static bool ReadUInt64(StringView input, SizeType& offset,
                                             SizeType count, UInt64& value,
                                             String* error)
        {
            if (count == 0 || count > 8 || offset + count > input.Length())
            {
                return Fail(error, "truncated integer");
            }
            UInt64 result = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                result = (result << 8) |
                         static_cast<UInt64>(static_cast<unsigned char>(input[offset + i]));
            }
            offset += count;
            value = result;
            return true;
        }

        [[nodiscard]] static bool ReadLength(StringView input, SizeType& offset,
                                             SizeType& length, String* error)
        {
            if (offset >= input.Length()) { return Fail(error, "missing length"); }
            char marker = input[offset++];
            const bool huge = marker == 'H';
            if (huge)
            {
                if (offset >= input.Length()) { return Fail(error, "missing huge length type"); }
                marker = input[offset++];
                if (WidthOf(marker) == 0 || marker == 'd' || marker == 'D' || marker == 'C')
                {
                    return Fail(error, "invalid huge length type");
                }
            }
            UInt64 value = 0;
            if (marker >= '0' && marker <= '9')
            {
                if (huge) { return Fail(error, "invalid huge length type"); }
                value = static_cast<UInt64>(marker - '0');
            }
            else if (marker == 'i' || marker == 'U' || marker == 'I' ||
                     marker == 'u' || marker == 'l' || marker == 'L')
            {
                if (!ReadUInt64(input, offset, WidthOf(marker), value, error)) { return false; }
                if (marker == 'i')
                {
                    const Int64 signedValue = static_cast<Int8>(value & 0xFFu);
                    if (signedValue < 0) { return Fail(error, "negative length"); }
                    value = static_cast<UInt64>(signedValue);
                }
                else if (marker == 'I')
                {
                    const Int64 signedValue = static_cast<Int16>(value & 0xFFFFu);
                    if (signedValue < 0) { return Fail(error, "negative length"); }
                    value = static_cast<UInt64>(signedValue);
                }
                else if (marker == 'l')
                {
                    const Int64 signedValue = static_cast<Int64>(value);
                    if (signedValue < 0) { return Fail(error, "negative length"); }
                    value = static_cast<UInt64>(signedValue);
                }
            }
            else
            {
                return Fail(error, "invalid length marker");
            }
            if (value > static_cast<UInt64>(std::numeric_limits<SizeType>::max()))
            {
                return Fail(error, "length overflow");
            }
            length = static_cast<SizeType>(value);
            return true;
        }

        [[nodiscard]] static bool ReadValue(StringView input, SizeType& offset,
                                            UbjsonValue& output, String* error,
                                            SizeType depth)
        {
            if (depth > MaxDepth) { return Fail(error, "nesting too deep"); }
            SkipNoOps(input, offset);
            if (offset >= input.Length()) { return Fail(error, "unexpected end of input"); }
            const char marker = input[offset++];
            UbjsonValue value;
            switch (marker)
            {
            case 'N':
                value.Type = UbjsonType::Null;
                break;
            case 'T':
                value.Type = UbjsonType::Boolean;
                value.Boolean = true;
                break;
            case 'F':
                value.Type = UbjsonType::Boolean;
                value.Boolean = false;
                break;
            case 'Z':
                return Fail(error, "unexpected no-op");
            case 'i':
            case 'U':
            case 'I':
            case 'u':
            case 'l':
            case 'L':
            {
                UInt64 raw = 0;
                if (!ReadUInt64(input, offset, WidthOf(marker), raw, error)) { return false; }
                if (marker == 'i' || marker == 'I' || marker == 'l')
                {
                    value.Type = UbjsonType::Int;
                    if (marker == 'i') { value.IntValue = static_cast<Int8>(raw & 0xFFu); }
                    else if (marker == 'I') { value.IntValue = static_cast<Int16>(raw & 0xFFFFu); }
                    else { value.IntValue = static_cast<Int64>(raw); }
                }
                else
                {
                    value.Type = UbjsonType::UInt;
                    value.UIntValue = raw;
                }
                break;
            }
            case 'd':
            case 'D':
            {
                UInt64 bits = 0;
                if (!ReadUInt64(input, offset, WidthOf(marker), bits, error))
                {
                    return Fail(error, "truncated float");
                }
                if (marker == 'd')
                {
                    const UInt32 narrow = static_cast<UInt32>(bits);
                    float f32 = 0.0f;
                    std::memcpy(&f32, &narrow, sizeof(float));
                    value.FloatValue = static_cast<double>(f32);
                }
                else
                {
                    double f64 = 0.0;
                    std::memcpy(&f64, &bits, sizeof(double));
                    value.FloatValue = f64;
                }
                value.Type = UbjsonType::Float;
                break;
            }
            case 'C':
                if (offset >= input.Length()) { return Fail(error, "truncated char"); }
                value.Type = UbjsonType::Char;
                value.CharValue = input[offset++];
                break;
            case 'S':
            {
                if (!ReadString(input, offset, value.Text, error)) { return false; }
                value.Type = UbjsonType::String;
                break;
            }
            case '[':
                return ParseArray(input, offset, output, error, depth);
            case '{':
                return ParseObject(input, offset, output, error, depth);
            default:
                return Fail(error, "invalid UBJSON marker");
            }
            output = std::move(value);
            return true;
        }

        [[nodiscard]] static bool ReadContainerOptions(StringView input, SizeType& offset,
                                                       char& typeMarker, bool& hasType,
                                                       bool& hasCount, SizeType& count,
                                                       String* error)
        {
            typeMarker = '\0';
            hasType = false;
            hasCount = false;
            count = 0;
            SkipNoOps(input, offset);
            if (offset < input.Length() && input[offset] == '$')
            {
                ++offset;
                if (offset >= input.Length()) { return Fail(error, "missing container type"); }
                typeMarker = input[offset++];
                hasType = true;
                if (typeMarker == 'Z') { return Fail(error, "invalid container type"); }
            }
            SkipNoOps(input, offset);
            if (offset < input.Length() && input[offset] == '#')
            {
                ++offset;
                if (!ReadLength(input, offset, count, error)) { return false; }
                hasCount = true;
            }
            if (hasType && !hasCount) { return Fail(error, "type requires count"); }
            return true;
        }

        [[nodiscard]] static bool ParseArray(StringView input, SizeType& offset,
                                             UbjsonValue& output, String* error,
                                             SizeType depth)
        {
            char typeMarker = '\0';
            bool hasType = false;
            bool hasCount = false;
            SizeType count = 0;
            if (!ReadContainerOptions(input, offset, typeMarker, hasType, hasCount,
                                      count, error))
            {
                return false;
            }
            output.Type = UbjsonType::Array;
            for (SizeType i = 0; ; ++i)
            {
                if (hasCount)
                {
                    if (i == count) { break; }
                }
                else
                {
                    SkipNoOps(input, offset);
                    if (offset >= input.Length()) { return Fail(error, "unclosed array"); }
                    if (input[offset] == ']') { ++offset; break; }
                }
                UbjsonValue item;
                if (hasType)
                {
                    if (!ReadTypedValue(input, offset, typeMarker, item, error, depth + 1))
                    {
                        return false;
                    }
                }
                else if (!ReadValue(input, offset, item, error, depth + 1))
                {
                    return false;
                }
                output.Items.PushBack(std::move(item));
            }
            if (hasCount)
            {
                SkipNoOps(input, offset);
                if (offset < input.Length() && input[offset] == ']')
                {
                    return Fail(error, "unexpected end marker with count");
                }
            }
            return true;
        }

        [[nodiscard]] static bool ParseObject(StringView input, SizeType& offset,
                                              UbjsonValue& output, String* error,
                                              SizeType depth)
        {
            char typeMarker = '\0';
            bool hasType = false;
            bool hasCount = false;
            SizeType count = 0;
            if (!ReadContainerOptions(input, offset, typeMarker, hasType, hasCount,
                                      count, error))
            {
                return false;
            }
            output.Type = UbjsonType::Object;
            for (SizeType i = 0; ; ++i)
            {
                if (hasCount)
                {
                    if (i == count) { break; }
                }
                else
                {
                    SkipNoOps(input, offset);
                    if (offset >= input.Length()) { return Fail(error, "unclosed object"); }
                    if (input[offset] == '}') { ++offset; break; }
                }
                String key;
                if (!ReadRawStringKey(input, offset, key, error)) { return false; }
                UbjsonValue item;
                if (hasType)
                {
                    if (!ReadTypedValue(input, offset, typeMarker, item, error, depth + 1))
                    {
                        return false;
                    }
                }
                else if (!ReadValue(input, offset, item, error, depth + 1))
                {
                    return false;
                }
                output.Keys.PushBack(std::move(key));
                output.Items.PushBack(std::move(item));
            }
            if (hasCount)
            {
                SkipNoOps(input, offset);
                if (offset < input.Length() && input[offset] == '}')
                {
                    return Fail(error, "unexpected end marker with count");
                }
            }
            return true;
        }

        [[nodiscard]] static bool ReadRawScalar(StringView input, SizeType& offset,
                                                char marker, UbjsonValue& output,
                                                String* error)
        {
            switch (marker)
            {
            case 'N':
                output.Type = UbjsonType::Null;
                return true;
            case 'T':
                output.Type = UbjsonType::Boolean;
                output.Boolean = true;
                return true;
            case 'F':
                output.Type = UbjsonType::Boolean;
                output.Boolean = false;
                return true;
            case 'i': case 'U': case 'I': case 'u': case 'l': case 'L':
            {
                UInt64 raw = 0;
                if (!ReadUInt64(input, offset, WidthOf(marker), raw, error)) { return false; }
                if (marker == 'i' || marker == 'I' || marker == 'l')
                {
                    output.Type = UbjsonType::Int;
                    if (marker == 'i') { output.IntValue = static_cast<Int8>(raw & 0xFFu); }
                    else if (marker == 'I') { output.IntValue = static_cast<Int16>(raw & 0xFFFFu); }
                    else { output.IntValue = static_cast<Int64>(raw); }
                }
                else
                {
                    output.Type = UbjsonType::UInt;
                    output.UIntValue = raw;
                }
                return true;
            }
            case 'd': case 'D':
            {
                UInt64 bits = 0;
                if (!ReadUInt64(input, offset, WidthOf(marker), bits, error)) { return false; }
                if (marker == 'd')
                {
                    const UInt32 narrow = static_cast<UInt32>(bits);
                    float f32 = 0.0f;
                    std::memcpy(&f32, &narrow, sizeof(float));
                    output.FloatValue = static_cast<double>(f32);
                }
                else
                {
                    double f64 = 0.0;
                    std::memcpy(&f64, &bits, sizeof(double));
                    output.FloatValue = f64;
                }
                output.Type = UbjsonType::Float;
                return true;
            }
            case 'C':
                if (offset >= input.Length()) { return Fail(error, "truncated char"); }
                output.Type = UbjsonType::Char;
                output.CharValue = input[offset++];
                return true;
            case 'S':
            {
                SizeType length = 0;
                if (!ReadLength(input, offset, length, error)) { return false; }
                if (offset + length > input.Length()) { return Fail(error, "truncated string"); }
                output.Type = UbjsonType::String;
                output.Text = String(StringView(input.Data() + offset, length));
                offset += length;
                return true;
            }
            default:
                return Fail(error, "invalid typed value marker");
            }
        }

        [[nodiscard]] static bool ReadTypedValue(StringView input, SizeType& offset,
                                                 char marker, UbjsonValue& output,
                                                 String* error, SizeType /*depth*/)
        {
            return ReadRawScalar(input, offset, marker, output, error);
        }

        [[nodiscard]] static bool ReadString(StringView input, SizeType& offset,
                                             String& output, String* error)
        {
            if (offset < input.Length() && input[offset] == 'S') { ++offset; }
            SizeType length = 0;
            if (!ReadLength(input, offset, length, error)) { return false; }
            if (offset + length > input.Length()) { return Fail(error, "truncated string"); }
            output = String(StringView(input.Data() + offset, length));
            offset += length;
            return true;
        }

        [[nodiscard]] static bool ReadRawStringKey(StringView input, SizeType& offset,
                                                   String& output, String* error)
        {
            SizeType length = 0;
            if (!ReadLength(input, offset, length, error)) { return false; }
            if (offset + length > input.Length()) { return Fail(error, "truncated key"); }
            output = String(StringView(input.Data() + offset, length));
            offset += length;
            return true;
        }

        [[nodiscard]] static bool AppendRawLength(SizeType length, String& output)
        {
            if (length <= 9)
            {
                output.PushBack(static_cast<char>('0' + length));
                return true;
            }
            if (length <= 0xFFFFu)
            {
                output.PushBack('u');
                AppendUInt(static_cast<UInt64>(length), 2, output);
                return true;
            }
            output.PushBack('L');
            AppendUInt(static_cast<UInt64>(length), 4, output);
            return true;
        }

        [[nodiscard]] static bool AppendLength(char prefix, SizeType length, String& output)
        {
            output.PushBack(prefix);
            return AppendRawLength(length, output);
        }

        static void AppendUInt(UInt64 value, SizeType width, String& output)
        {
            for (SizeType shift = (width - 1) * 8; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }

        [[nodiscard]] static bool WriteValue(const UbjsonValue& value, String& output,
                                             SizeType depth)
        {
            if (depth > MaxDepth) { return false; }
            switch (value.Type)
            {
            case UbjsonType::Null:
                output.PushBack('N');
                return true;
            case UbjsonType::Boolean:
                output.PushBack(value.Boolean ? 'T' : 'F');
                return true;
            case UbjsonType::Int:
                if (value.IntValue >= -128 && value.IntValue <= 127)
                {
                    output.PushBack('i');
                    AppendUInt(static_cast<UInt64>(static_cast<UInt8>(
                        static_cast<Int8>(value.IntValue))), 1, output);
                }
                else if (value.IntValue >= -32768 && value.IntValue <= 32767)
                {
                    output.PushBack('I');
                    AppendUInt(static_cast<UInt64>(static_cast<UInt16>(
                        static_cast<Int16>(value.IntValue))), 2, output);
                }
                else
                {
                    output.PushBack('l');
                    AppendUInt(static_cast<UInt64>(value.IntValue), 8, output);
                }
                return true;
            case UbjsonType::UInt:
                if (value.UIntValue <= 0xFFu)
                {
                    output.PushBack('U');
                    AppendUInt(value.UIntValue, 1, output);
                }
                else if (value.UIntValue <= 0xFFFFu)
                {
                    output.PushBack('u');
                    AppendUInt(value.UIntValue, 2, output);
                }
                else
                {
                    output.PushBack('L');
                    AppendUInt(value.UIntValue, 8, output);
                }
                return true;
            case UbjsonType::Float:
            {
                const double number = value.FloatValue;
                UInt64 bits = 0;
                std::memcpy(&bits, &number, sizeof(double));
                output.PushBack('D');
                AppendUInt(bits, 8, output);
                return true;
            }
            case UbjsonType::Char:
                output.PushBack('C');
                output.PushBack(value.CharValue);
                return true;
            case UbjsonType::String:
                if (!AppendLength('S', value.Text.Length(), output)) { return false; }
                output.Append(value.Text);
                return true;
            case UbjsonType::Array:
                output.PushBack('[');
                for (SizeType i = 0; i < value.Items.Count(); ++i)
                {
                    if (!WriteValue(value.Items[i], output, depth + 1)) { return false; }
                }
                output.PushBack(']');
                return true;
            case UbjsonType::Object:
                if (value.Keys.Count() != value.Items.Count()) { return false; }
                output.PushBack('{');
                for (SizeType i = 0; i < value.Items.Count(); ++i)
                {
                    if (!AppendRawLength(value.Keys[i].Length(), output)) { return false; }
                    output.Append(value.Keys[i]);
                    if (!WriteValue(value.Items[i], output, depth + 1)) { return false; }
                }
                output.PushBack('}');
                return true;
            default:
                return false;
            }
        }
    };
}  // namespace ASL::Formats
