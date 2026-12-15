#pragma once

// ============================================================================
//  ASL/Text/Encodings/WebEncoders.h
//  Web 场景的文本编码器（对应 System.Text.Encodings.Web）
//
//  三种编码器的差别
//  --------------------------------------------------------------------------
//    HtmlEncoder        —— 把 < > & " ' + 换成 HTML 实体，防止 XSS
//    JavaScriptEncoder  —— 把结果转义成可以安全放进 JS/JSON 字符串字面量
//    UrlEncoder         —— 把字符转成 %XX（UTF-8 字节的百分号编码）
//
//  .NET 的对应行为（本库刻意保持一致）
//  --------------------------------------------------------------------------
//  * HtmlEncoder.Default 连 '+' 也编码成 &#x2B;：这是为了堵住早期的
//    UTF-7 XSS 绕过，与 ASP.NET Core 的行为一致；
//  * JavaScriptEncoder.Default 把换行、引号、反斜杠、< > & + ` 以及
//    U+2028/U+2029 全部转成 \uXXXX（而不是 \n 之类的短转义）；
//    UnsafeRelaxedJsonEscaping 只转义 " \ 和控制字符，输出更紧凑，
//    但只能用在"已经确定安全"的 JSON 场景；
//  * UrlEncoder.Default 只保留 RFC 3986 的 unreserved 集合（字母数字 - . _ ~），
//    空格编码为 %20 而不是 '+'。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "../Unicode.h"

namespace ASL::Text::Encodings
{
    // ========================================================================
    //  TextEncoderSettings —— 允许 / 禁止某些码点
    // ========================================================================
    /// <summary>类型 <c>TextEncoderSettings</c>：职责与用法见下列公开成员。</summary>
    class TextEncoderSettings
    {
    private:
        /// <summary>保存 <c>allowed</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<UnicodeRange> allowed;
        /// <summary>保存 <c>forbidden</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<UnicodeRange> forbidden;
        /// <summary>保存 <c>allowAll</c> 的状态；类型与取值范围见声明。</summary>
        bool allowAll;

        [[nodiscard]] static bool InRanges(const Collections::List<UnicodeRange>& ranges,
                                           UInt32 codePoint)
        {
            for (const UnicodeRange& range : ranges)
            {
                if (range.Contains(codePoint))
                {
                    return true;
                }
            }
            return false;
        }

    public:
        /// <summary>提供 <c>TextEncoderSettings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TextEncoderSettings()
            : allowAll(true)
        {}

        /// <summary>只允许给定区间（多次调用是并集）</summary>
        /// <param name="range">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AllowRange(UnicodeRange range)
        {
            allowAll = false;
            allowed.PushBack(range);
        }

        /// <summary>提供 <c>AllowRanges</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="ranges">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AllowRanges(const Collections::List<UnicodeRange>& ranges)
        {
            for (const UnicodeRange& range : ranges)
            {
                AllowRange(range);
            }
        }

        /// <summary>提供 <c>AllowCharacter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AllowCharacter(UInt32 codePoint)
        {
            AllowRange(UnicodeRange{ codePoint, 1 });
        }

        /// <summary>提供 <c>ForbidRange</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="range">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ForbidRange(UnicodeRange range)
        {
            forbidden.PushBack(range);
        }

        /// <summary>提供 <c>ForbidCharacter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ForbidCharacter(UInt32 codePoint)
        {
            ForbidRange(UnicodeRange{ codePoint, 1 });
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear()
        {
            allowed.Clear();
            forbidden.Clear();
            allowAll = true;
        }

        /// <summary>是否"默认全允许"（没有任何白名单限制）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool AllowsAll() const noexcept
        {
            return allowAll && forbidden.IsEmpty();
        }

        /// <summary>判断 <c>IsAllowed</c> 描述的条件是否成立。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsAllowed(UInt32 codePoint) const
        {
            if (InRanges(forbidden, codePoint))
            {
                return false;
            }
            if (allowAll)
            {
                return true;
            }
            return InRanges(allowed, codePoint);
        }
    };

    // ========================================================================
    //  TextEncoder
    // ========================================================================
    /// <summary>类型 <c>TextEncoder</c>：职责与用法见下列公开成员。</summary>
    class TextEncoder
    {
    protected:
        /// <summary>保存 <c>settings</c> 的状态；类型与取值范围见声明。</summary>
        TextEncoderSettings settings;

    public:
        /// <summary>提供 <c>TextEncoder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="encoderSettings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TextEncoder(const TextEncoderSettings& encoderSettings)
            : settings(encoderSettings)
        {}

        /// <summary>提供 <c>~TextEncoder</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~TextEncoder() = default;

        /// <summary>构造 <c>TextEncoder</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TextEncoder&amp;</c>。</param>
        TextEncoder(const TextEncoder&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TextEncoder& operator=(const TextEncoder&) = delete;

        /// <summary>提供 <c>Settings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const TextEncoderSettings& Settings() const noexcept
        {
            return settings;
        }

        /// <summary>编码后的字符串（输入是 UTF-8 的 String）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String Encode(const String& value) const = 0;

        /// <summary>输出长度的上界（用于预分配）</summary>
        /// <param name="inputLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual SizeType MaxOutputLength(SizeType inputLength) const noexcept = 0;
    };

    namespace Implementation
    {
        /// <summary>把码点写成 &amp;#xNNNN; 形式</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <param name="html">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendNumericReference(StringBuilder& builder, UInt32 codePoint, bool html)
        {
            builder.Append(html ? '&' : '\\');
            if (html)
            {
                builder.Append('#');
                builder.Append('x');
            }
            else
            {
                builder.Append('u');
            }
            char digits[8];
            Int32 count = 0;
            for (Int32 shift = 12; shift >= 0; shift -= 4)
            {
                UInt32 nibble = (codePoint >> shift) & 0xF;
                digits[count++] = static_cast<char>(nibble < 10 ? '0' + nibble : 'A' + (nibble - 10));
            }
            builder.Append(digits, static_cast<SizeType>(count));
            if (html)
            {
                builder.Append(';');
            }
        }

        /// <summary>UTF-8 百分号编码（大写十六进制）</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendPercentEncoded(StringBuilder& builder, const char* data, SizeType length)
        {
            static constexpr char HexDigits[] = "0123456789ABCDEF";
            for (SizeType i = 0; i < length; ++i)
            {
                Byte value = static_cast<Byte>(data[i]);
                builder.Append('%');
                builder.Append(HexDigits[value >> 4]);
                builder.Append(HexDigits[value & 0x0F]);
            }
        }
    }  // namespace Implementation

    // ========================================================================
    //  HtmlEncoder
    // ========================================================================
    /// <summary>类型 <c>HtmlEncoder</c>：职责与用法见下列公开成员。</summary>
    class HtmlEncoder final : public TextEncoder
    {
    private:
        /// <summary>提供 <c>HtmlEncoder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="encoderSettings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit HtmlEncoder(const TextEncoderSettings& encoderSettings)
            : TextEncoder(encoderSettings)
        {}

        /// <summary>判断 <c>IsHtmlSensitive</c> 描述的条件是否成立。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsHtmlSensitive(UInt32 codePoint) noexcept
        {
            return codePoint == '&' || codePoint == '<' || codePoint == '>' || codePoint == '"' ||
                   codePoint == '\'' || codePoint == '+';
        }

    public:
        /// <summary>默认实例：只转义 HTML 敏感字符，其余 Unicode 原样输出</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static const HtmlEncoder& Default()
        {
            static const HtmlEncoder encoder{ TextEncoderSettings() };
            return encoder;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="encoderSettings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static HtmlEncoder Create(const TextEncoderSettings& encoderSettings)
        {
            return HtmlEncoder(encoderSettings);
        }

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Encode(const String& value) const override
        {
            return EncodeInternal(value);
        }

        /// <summary>提供 <c>MaxOutputLength</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="inputLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MaxOutputLength(SizeType inputLength) const noexcept override
        {
            // 最坏情况：每个字节都变成 &#x10FFFF;（10 字节）
            return inputLength * 10 + 1;
        }

    private:
        /// <summary>真正的实现：逐码点写出，保持顺序与原始字节</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String EncodeInternal(const String& value) const
        {
            StringBuilder builder;
            const char* data = value.Data();
            SizeType length = value.Length();
            SizeType index = 0;
            while (index < length)
            {
                UInt32 codePoint = 0;
                SizeType consumed = ::ASL::Text::Utf8Codec::DecodeUtf8(data + index, length - index, codePoint);
                if (consumed == 0)
                {
                    codePoint = static_cast<UInt8>(data[index]);
                    consumed = 1;
                }

                switch (codePoint)
                {
                case '&': builder.Append("&amp;"); break;
                case '<': builder.Append("&lt;"); break;
                case '>': builder.Append("&gt;"); break;
                case '"': builder.Append("&quot;"); break;
                case '\'': builder.Append("&#x27;"); break;
                case '+': builder.Append("&#x2B;"); break;
                default:
                    if (!settings.IsAllowed(codePoint))
                    {
                        Implementation::AppendNumericReference(builder, codePoint, true);
                    }
                    else
                    {
                        builder.Append(data + index, consumed);
                    }
                    break;
                }
                index += consumed;
            }
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  JavaScriptEncoder
    // ========================================================================
    /// <summary>类型 <c>JavaScriptEncoder</c>：职责与用法见下列公开成员。</summary>
    class JavaScriptEncoder final : public TextEncoder
    {
    private:
        /// <summary>保存 <c>relaxed</c> 的状态；类型与取值范围见声明。</summary>
        bool relaxed;

        /// <summary>提供 <c>JavaScriptEncoder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="encoderSettings">其类型与用途由方法签名决定。</param>
        /// <param name="relaxedMode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        JavaScriptEncoder(const TextEncoderSettings& encoderSettings, bool relaxedMode)
            : TextEncoder(encoderSettings)
            , relaxed(relaxedMode)
        {}

        /// <summary>提供 <c>NeedsEscapeDefault</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool NeedsEscapeDefault(UInt32 codePoint) noexcept
        {
            if (codePoint < 0x20 || codePoint == 0x7F)
            {
                return true;
            }
            switch (codePoint)
            {
            case '"':
            case '\'':
            case '\\':
            case '<':
            case '>':
            case '&':
            case '+':
            case '`':
            case 0x2028:
            case 0x2029:
                return true;
            default:
                return false;
            }
        }

    public:
        /// <summary>提供 <c>Default</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const JavaScriptEncoder& Default()
        {
            static const JavaScriptEncoder encoder{ TextEncoderSettings(), false };
            return encoder;
        }

        /// <summary>只转义 " \ 与控制字符；输出紧凑但必须确保内容不被当作 HTML 解析</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const JavaScriptEncoder& UnsafeRelaxedJsonEscaping()
        {
            static const JavaScriptEncoder encoder{ TextEncoderSettings(), true };
            return encoder;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="encoderSettings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JavaScriptEncoder Create(const TextEncoderSettings& encoderSettings)
        {
            return JavaScriptEncoder(encoderSettings, false);
        }

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Encode(const String& value) const override
        {
            StringBuilder builder;
            const char* data = value.Data();
            SizeType length = value.Length();
            SizeType index = 0;
            while (index < length)
            {
                UInt32 codePoint = 0;
                SizeType consumed = ::ASL::Text::Utf8Codec::DecodeUtf8(data + index, length - index, codePoint);
                if (consumed == 0)
                {
                    codePoint = static_cast<UInt8>(data[index]);
                    consumed = 1;
                }

                bool escape = relaxed ? (codePoint < 0x20 || codePoint == '"' || codePoint == '\\' ||
                                         codePoint == 0x7F || codePoint == 0x2028 || codePoint == 0x2029)
                                      : (NeedsEscapeDefault(codePoint) || !settings.IsAllowed(codePoint));

                if (!escape)
                {
                    builder.Append(data + index, consumed);
                }
                else if (codePoint == '"')
                {
                    builder.Append("\\\"");
                }
                else if (codePoint == '\\')
                {
                    builder.Append("\\\\");
                }
                else if (codePoint > 0xFFFF)
                {
                    // 非 BMP：写成代理对，与 .NET 一致
                    UInt32 adjusted = codePoint - 0x10000;
                    UInt32 high = 0xD800 + (adjusted >> 10);
                    UInt32 low = 0xDC00 + (adjusted & 0x3FF);
                    Implementation::AppendNumericReference(builder, high, false);
                    Implementation::AppendNumericReference(builder, low, false);
                }
                else
                {
                    Implementation::AppendNumericReference(builder, codePoint, false);
                }
                index += consumed;
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>MaxOutputLength</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="inputLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MaxOutputLength(SizeType inputLength) const noexcept override
        {
            return inputLength * 12 + 1;
        }
    };

    // ========================================================================
    //  UrlEncoder
    // ========================================================================
    /// <summary>类型 <c>UrlEncoder</c>：职责与用法见下列公开成员。</summary>
    class UrlEncoder final : public TextEncoder
    {
    private:
        /// <summary>提供 <c>UrlEncoder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="encoderSettings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit UrlEncoder(const TextEncoderSettings& encoderSettings)
            : TextEncoder(encoderSettings)
        {}

        /// <summary>判断 <c>IsUnreserved</c> 描述的条件是否成立。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsUnreserved(UInt32 codePoint) noexcept
        {
            if (codePoint >= 'A' && codePoint <= 'Z')
            {
                return true;
            }
            if (codePoint >= 'a' && codePoint <= 'z')
            {
                return true;
            }
            if (codePoint >= '0' && codePoint <= '9')
            {
                return true;
            }
            return codePoint == '-' || codePoint == '.' || codePoint == '_' || codePoint == '~';
        }

    public:
        /// <summary>提供 <c>Default</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const UrlEncoder& Default()
        {
            static const UrlEncoder encoder{ TextEncoderSettings() };
            return encoder;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="encoderSettings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UrlEncoder Create(const TextEncoderSettings& encoderSettings)
        {
            return UrlEncoder(encoderSettings);
        }

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Encode(const String& value) const override
        {
            StringBuilder builder;
            const char* data = value.Data();
            SizeType length = value.Length();
            SizeType index = 0;
            while (index < length)
            {
                UInt32 codePoint = 0;
                SizeType consumed = ::ASL::Text::Utf8Codec::DecodeUtf8(data + index, length - index, codePoint);
                if (consumed == 0)
                {
                    codePoint = static_cast<UInt8>(data[index]);
                    consumed = 1;
                }

                if (IsUnreserved(codePoint) && settings.IsAllowed(codePoint))
                {
                    builder.Append(data + index, consumed);
                }
                else
                {
                    // 百分号编码按 UTF-8 字节进行（一个汉字 → 3 个 %XX）
                    Implementation::AppendPercentEncoded(builder, data + index, consumed);
                }
                index += consumed;
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>MaxOutputLength</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="inputLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MaxOutputLength(SizeType inputLength) const noexcept override
        {
            return inputLength * 3 + 1;
        }
    };
}  // namespace ASL::Text::Encodings
