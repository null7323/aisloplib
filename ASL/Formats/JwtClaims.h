// ASL/Formats/JwtClaims.h
// JWT 声明解码
#ifndef ASL_FORMATS_JWTCLAIMS_H
#define ASL_FORMATS_JWTCLAIMS_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JWT 三段结构。</summary>
    struct JwtClaims
    {
        /// <summary>头部 JSON 原文。</summary>
        String Header;
        /// <summary>载荷 JSON 原文。</summary>
        String Payload;
        /// <summary>签名段原文（未校验）。</summary>
        String Signature;
        /// <summary>签名段是否非空。</summary>
        bool HasSignature = false;

        /// <summary>拆分并解码头部/载荷（不做签名校验）。</summary>
        /// <param name="token">紧凑序列化 JWT。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView token, JwtClaims& claims, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const SizeType first = token.IndexOf(StringView("."));
            if (first == InvalidIndex)
            {
                if (error != nullptr) { *error = String("缺少 '.' 分隔"); }
                return false;
            }
            const SizeType second = token.SubString(first + 1).IndexOf(StringView("."));
            if (second == InvalidIndex)
            {
                if (error != nullptr) { *error = String("段数不足"); }
                return false;
            }
            const SizeType secondAbsolute = first + 1 + second;
            JwtClaims result;
            if (!DecodeBase64Url(token.SubString(0, first), result.Header))
            {
                if (error != nullptr) { *error = String("头部解码失败"); }
                return false;
            }
            if (!DecodeBase64Url(token.SubString(first + 1, secondAbsolute - first - 1),
                                 result.Payload))
            {
                if (error != nullptr) { *error = String("载荷解码失败"); }
                return false;
            }
            const StringView signature = token.SubString(secondAbsolute + 1);
            result.Signature = signature.ToString();
            result.HasSignature = signature.Length() > 0;
            claims = std::move(result);
            return true;
        }
        /// <summary>读取字符串声明。</summary>
        /// <param name="name">声明名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool GetClaim(const char* name, String& value) const
        {
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(Payload, document)) { return false; }
            Serialization::JsonElement element;
            const Serialization::JsonElement root = document.RootElement();
            if (!root.TryGetProperty(name, element)) { return false; }
            if (element.IsString()) { value = element.GetString(); return true; }
            if (element.IsNumber())
            {
                value = element.GetRawText();
                return true;
            }
            return false;
        }
        /// <summary>读取数值声明（如 exp/iat）。</summary>
        /// <param name="name">声明名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool GetNumber(const char* name, Int64& value) const
        {
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(Payload, document)) { return false; }
            Serialization::JsonElement element;
            const Serialization::JsonElement root = document.RootElement();
            if (!root.TryGetProperty(name, element) || !element.IsNumber()) { return false; }
            value = element.GetInt64();
            return true;
        }
    private:
        /// <summary>Base64URL 解码为文本。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="output">输出文本。</param>
        /// <returns>成功返回 true。</returns>
        static bool DecodeBase64Url(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            UInt32 buffer = 0;
            int bits = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch == '=') { break; }
                Int32 value = 0;
                if (ch >= 'A' && ch <= 'Z') { value = ch - 'A'; }
                else if (ch >= 'a' && ch <= 'z') { value = ch - 'a' + 26; }
                else if (ch >= '0' && ch <= '9') { value = ch - '0' + 52; }
                else if (ch == '-') { value = 62; }
                else if (ch == '_') { value = 63; }
                else { return false; }
                buffer = (buffer << 6) | static_cast<UInt32>(value);
                bits += 6;
                if (bits >= 8)
                {
                    bits -= 8;
                    output.PushBack(static_cast<char>((buffer >> bits) & 0xFFu));
                }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_JWTCLAIMS_H
