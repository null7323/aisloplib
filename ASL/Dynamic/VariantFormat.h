#pragma once

// ============================================================================
//  ASL/Dynamic/VariantFormat.h
//  Variant 文本格式化、标量解析、全序比较与哈希
//
//  规则
//  --------------------------------------------------------------------------
//  * ToText：Empty → "(empty)"；Integer 十进制；Real 最多 6 位小数并去除尾零；
//    Boolean → true/false；Text 原样（quoteText 为 true 时加引号并转义 \ " \n \t）；
//    Pointer → "0x" + 小写十六进制地址；
//  * TryParse：修剪空白后识别 true/false、十进制整数、带小数或指数的实数，
//    其余视为失败且不修改输出；
//  * Compare：Integer/Real 之间按数值比较（2 与 2.0 相等）；同类型文本按字节序、
//    布尔 false < true、指针按地址；跨类型按 VariantKind 枚举顺序；
//  * Hash：相等（Compare==0）的数值共享同一哈希（统一按浮点位模式）。
// ============================================================================

#include "Variant.h"

#include <cstdio>
#include <cstring>

namespace ASL::Dynamic
{
    /// <summary>Variant 文本格式化、解析、比较与哈希工具。</summary>
    class VariantFormat final
    {
    public:
        /// <summary>把 Variant 格式化为可读文本。</summary>
        /// <param name="value">输入变体。</param>
        /// <param name="quoteText">为 true 时文本值加双引号并转义控制字符。</param>
        /// <returns>格式化文本。</returns>
        [[nodiscard]] static String ToText(const Variant& value, bool quoteText = false)
        {
            switch (value.Kind())
            {
            case VariantKind::Empty:
                return String("(empty)");
            case VariantKind::Integer:
                return FormatInt(value.AsInt64());
            case VariantKind::Real:
                return FormatReal(value.AsDouble());
            case VariantKind::Boolean:
                return value.AsBool() ? String("true") : String("false");
            case VariantKind::Text:
            case VariantKind::View:
                return quoteText ? QuoteText(value.AsView()) : String(value.AsView());
            case VariantKind::Pointer:
                return FormatPointer(value.AsPointer());
            default:
                return String("(empty)");
            }
        }

        /// <summary>尝试解析文本为布尔、整数或实数（失败不修改输出）。</summary>
        /// <param name="text">输入文本（前后空白忽略）。</param>
        /// <param name="output">输出：解析结果。</param>
        /// <returns>识别成功返回 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, Variant& output)
        {
            const StringView trimmed = text.Trim();
            if (trimmed == StringView("true"))
            {
                output = Variant(true);
                return true;
            }
            if (trimmed == StringView("false"))
            {
                output = Variant(false);
                return true;
            }
            Int64 integer = 0;
            if (TryParseInt(trimmed, integer))
            {
                output = Variant(integer);
                return true;
            }
            Float64 real = 0.0;
            if (TryParseReal(trimmed, real))
            {
                output = Variant(real);
                return true;
            }
            return false;
        }

        /// <summary>严格解析十进制整数（可带 +/- 符号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出：整数值；失败时不变。</param>
        /// <returns>合法整数返回 true。</returns>
        [[nodiscard]] static bool TryParseInt(StringView text, Int64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            SizeType index = 0;
            bool negative = false;
            if (text[index] == '-' || text[index] == '+')
            {
                negative = text[index] == '-';
                ++index;
            }
            if (index >= text.Length()) { return false; }
            UInt64 magnitude = 0;
            for (; index < text.Length(); ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (magnitude > (static_cast<UInt64>(9223372036854775807LL) - digit) / 10ULL)
                {
                    return false;
                }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                if (magnitude == 9223372036854775808ULL)
                {
                    output = static_cast<Int64>(-9223372036854775807LL - 1);
                    return true;
                }
                output = -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>解析实数（整数、小数或科学计数法形式）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出：浮点值；失败时不变。</param>
        /// <returns>合法实数返回 true。</returns>
        [[nodiscard]] static bool TryParseReal(StringView text, Float64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            SizeType index = 0;
            bool negative = false;
            if (text[index] == '-' || text[index] == '+')
            {
                negative = text[index] == '-';
                ++index;
            }
            bool digits = false;
            Float64 value = 0.0;
            while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
            {
                value = value * 10.0 + static_cast<Float64>(text[index] - '0');
                ++index;
                digits = true;
            }
            if (index < text.Length() && text[index] == '.')
            {
                ++index;
                if (index >= text.Length() || text[index] < '0' || text[index] > '9')
                {
                    return false;
                }
                Float64 scale = 0.1;
                while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
                {
                    value += static_cast<Float64>(text[index] - '0') * scale;
                    scale *= 0.1;
                    ++index;
                    digits = true;
                }
            }
            if (!digits) { return false; }
            if (index < text.Length() && (text[index] == 'e' || text[index] == 'E'))
            {
                ++index;
                bool expNegative = false;
                if (index < text.Length() && (text[index] == '+' || text[index] == '-'))
                {
                    expNegative = text[index] == '-';
                    ++index;
                }
                if (index >= text.Length() || text[index] < '0' || text[index] > '9')
                {
                    return false;
                }
                int exponent = 0;
                while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
                {
                    exponent = exponent * 10 + (text[index] - '0');
                    if (exponent > 308) { return false; }
                    ++index;
                }
                for (int step = 0; step < exponent; ++step)
                {
                    value = expNegative ? value * 0.1 : value * 10.0;
                }
            }
            if (index != text.Length()) { return false; }
            output = negative ? -value : value;
            return true;
        }

        /// <summary>按文档化规则比较两个 Variant。</summary>
        /// <param name="left">左侧值。</param>
        /// <param name="right">右侧值。</param>
        /// <returns>负数表示 left 小，0 表示相等，正数表示 left 大。</returns>
        [[nodiscard]] static int Compare(const Variant& left, const Variant& right) noexcept
        {
            const bool leftNumber = IsNumeric(left.Kind());
            const bool rightNumber = IsNumeric(right.Kind());
            if (leftNumber && rightNumber)
            {
                if (left.Kind() == VariantKind::Integer && right.Kind() == VariantKind::Integer)
                {
                    const Int64 a = left.AsInt64();
                    const Int64 b = right.AsInt64();
                    return a < b ? -1 : (a > b ? 1 : 0);
                }
                const Float64 a = left.Kind() == VariantKind::Integer
                                      ? static_cast<Float64>(left.AsInt64()) : left.AsDouble();
                const Float64 b = right.Kind() == VariantKind::Integer
                                      ? static_cast<Float64>(right.AsInt64()) : right.AsDouble();
                return a < b ? -1 : (a > b ? 1 : 0);
            }
            const VariantKind leftKind = NormalizedKind(left.Kind());
            const VariantKind rightKind = NormalizedKind(right.Kind());
            if (leftKind != rightKind)
            {
                return static_cast<int>(leftKind) < static_cast<int>(rightKind) ? -1 : 1;
            }
            switch (leftKind)
            {
            case VariantKind::Empty:
                return 0;
            case VariantKind::Boolean:
            {
                const bool a = left.AsBool();
                const bool b = right.AsBool();
                return a == b ? 0 : (a ? 1 : -1);
            }
            case VariantKind::Text:
            case VariantKind::View:
                return CompareText(left.AsView(), right.AsView());
            case VariantKind::Pointer:
            {
                const UInt64 a = reinterpret_cast<UInt64>(left.AsPointer());
                const UInt64 b = reinterpret_cast<UInt64>(right.AsPointer());
                return a < b ? -1 : (a > b ? 1 : 0);
            }
            default:
                return 0;
            }
        }

        /// <summary>计算 Variant 的 FNV-1a 64 位哈希（与 Compare 相等语义一致）。</summary>
        /// <param name="value">输入变体。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 Hash(const Variant& value) noexcept
        {
            const VariantKind kind = NormalizedKind(value.Kind());
            UInt64 hash = 1469598103934665603ULL;
            if (IsNumeric(value.Kind()))
            {
                hash = MixByte(hash, 0x7Fu);   // 数值类型共享同一标签
                const Float64 number = value.Kind() == VariantKind::Integer
                                           ? static_cast<Float64>(value.AsInt64()) : value.AsDouble();
                UInt64 bits = 0;
                static_assert(sizeof(bits) == sizeof(number), "double size mismatch");
                std::memcpy(&bits, &number, sizeof(bits));
                for (int shift = 0; shift < 64; shift += 8)
                {
                    hash = MixByte(hash, static_cast<UInt8>((bits >> shift) & 0xFFu));
                }
                return hash;
            }
            hash = MixByte(hash, static_cast<UInt8>(kind));
            if (kind == VariantKind::Boolean)
            {
                return MixByte(hash, value.AsBool() ? 1u : 0u);
            }
            if (kind == VariantKind::Pointer)
            {
                const UInt64 address = reinterpret_cast<UInt64>(value.AsPointer());
                for (int shift = 0; shift < 64; shift += 8)
                {
                    hash = MixByte(hash, static_cast<UInt8>((address >> shift) & 0xFFu));
                }
                return hash;
            }
            if (kind == VariantKind::Text || kind == VariantKind::View)
            {
                const StringView text = value.AsView();
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    hash = MixByte(hash, static_cast<UInt8>(text[i]));
                }
            }
            return hash;
        }

    private:
        /// <summary>判断是否为数值类型。</summary>
        /// <param name="kind">变体类型。</param>
        /// <returns>Integer 或 Real 返回 true。</returns>
        [[nodiscard]] static bool IsNumeric(VariantKind kind) noexcept
        {
            return kind == VariantKind::Integer || kind == VariantKind::Real;
        }

        /// <summary>把 Text/View 归一为同一类型用于比较与哈希。</summary>
        /// <param name="kind">原类型。</param>
        /// <returns>归一化类型。</returns>
        [[nodiscard]] static VariantKind NormalizedKind(VariantKind kind) noexcept
        {
            return kind == VariantKind::View ? VariantKind::Text : kind;
        }

        /// <summary>FNV-1a 混入单字节。</summary>
        /// <param name="hash">当前哈希。</param>
        /// <param name="value">字节。</param>
        /// <returns>新哈希。</returns>
        [[nodiscard]] static UInt64 MixByte(UInt64 hash, UInt8 value) noexcept
        {
            hash ^= value;
            hash *= 1099511628211ULL;
            return hash;
        }

        /// <summary>按字节序比较文本。</summary>
        /// <param name="left">左侧文本。</param>
        /// <param name="right">右侧文本。</param>
        /// <returns>比较结果。</returns>
        [[nodiscard]] static int CompareText(StringView left, StringView right) noexcept
        {
            const SizeType common = left.Length() < right.Length() ? left.Length() : right.Length();
            for (SizeType i = 0; i < common; ++i)
            {
                const UInt8 a = static_cast<UInt8>(left[i]);
                const UInt8 b = static_cast<UInt8>(right[i]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            return left.Length() < right.Length() ? -1 : (left.Length() > right.Length() ? 1 : 0);
        }

        /// <summary>格式化十进制整数。</summary>
        /// <param name="value">整数。</param>
        /// <returns>十进制文本。</returns>
        [[nodiscard]] static String FormatInt(Int64 value)
        {
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "%lld", static_cast<long long>(value));
            return String(buffer);
        }

        /// <summary>格式化实数：最多 6 位小数并去除尾零。</summary>
        /// <param name="value">浮点数。</param>
        /// <returns>文本。</returns>
        [[nodiscard]] static String FormatReal(Float64 value)
        {
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer), "%.6f", static_cast<double>(value));
            String text(buffer);
            if (text.IndexOf('.') != InvalidIndex)
            {
                while (!text.IsEmpty() && text[text.Length() - 1] == '0')
                {
                    text = String(text.SubView(0, text.Length() - 1));
                }
                if (!text.IsEmpty() && text[text.Length() - 1] == '.')
                {
                    text = String(text.SubView(0, text.Length() - 1));
                }
            }
            if (text == String("-0")) { return String("0"); }
            return text;
        }

        /// <summary>格式化文本为带引号转义的 JSON 风格文本。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>带双引号文本。</returns>
        [[nodiscard]] static String QuoteText(StringView text)
        {
            String output("\"");
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                switch (ch)
                {
                case '\\': output.Append(String("\\\\")); break;
                case '"': output.Append(String("\\\"")); break;
                case '\n': output.Append(String("\\n")); break;
                case '\t': output.Append(String("\\t")); break;
                default: output.PushBack(ch); break;
                }
            }
            output.PushBack('"');
            return output;
        }

        /// <summary>格式化指针地址为 0x 小写十六进制。</summary>
        /// <param name="pointer">指针。</param>
        /// <returns>地址文本。</returns>
        [[nodiscard]] static String FormatPointer(void* pointer)
        {
            const UInt64 address = reinterpret_cast<UInt64>(pointer);
            char buffer[19];
            buffer[0] = '0';
            buffer[1] = 'x';
            const char* digits = "0123456789abcdef";
            for (int i = 0; i < 16; ++i)
            {
                const int shift = (15 - i) * 4;
                buffer[2 + i] = digits[(address >> shift) & 0xFu];
            }
            buffer[18] = '\0';
            return String(buffer);
        }
    };
}  // namespace ASL::Dynamic
