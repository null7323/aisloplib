// ASL/Serialization/Base64DecodeTable.h
// Base64 解码字符判定
#ifndef ASL_SERIALIZATION_BASE64DECODETABLE_H
#define ASL_SERIALIZATION_BASE64DECODETABLE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>Base64 字符判定与尺寸估算。</summary>
    /// <remarks>
    /// 标准字母表（A-Z a-z 0-9 + /）与 URL 安全变体（- _）共用一套判定，
    /// 解码前的合法性检查可以一次扫描完成，避免逐字符重复判断。
    /// </remarks>
    class Base64DecodeTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base64DecodeTable() = delete;
        /// <summary>字符对应的 6 位值。</summary>
        /// <param name="ch">字符。</param>
        /// <param name="urlSafe">是否接受 URL 安全字母表。</param>
        /// <returns>0-63；非法返回 -1。</returns>
        [[nodiscard]] static Int32 Value(char ch, bool urlSafe = true) noexcept
        {
            if (ch >= 'A' && ch <= 'Z') { return ch - 'A'; }
            if (ch >= 'a' && ch <= 'z') { return ch - 'a' + 26; }
            if (ch >= '0' && ch <= '9') { return ch - '0' + 52; }
            if (ch == '+') { return 62; }
            if (ch == '/') { return 63; }
            if (urlSafe)
            {
                if (ch == '-') { return 62; }
                if (ch == '_') { return 63; }
            }
            return -1;
        }
        /// <summary>校验整段文本是否可解码。</summary>
        /// <param name="text">文本。</param>
        /// <param name="urlSafe">是否接受 URL 安全字母表。</param>
        /// <returns>合法返回 true（允许末尾 0-2 个 '='）。</returns>
        [[nodiscard]] static bool Validate(StringView text, bool urlSafe = true) noexcept
        {
            if (text.Length() == 0 || text.Length() % 4 != 0) { return false; }
            SizeType padding = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text.Data()[i];
                if (ch == '=')
                {
                    ++padding;
                    continue;
                }
                if (padding > 0) { return false; }
                if (Value(ch, urlSafe) < 0) { return false; }
            }
            return padding <= 2;
        }
        /// <summary>解码后的字节数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节数；长度非法返回 0。</returns>
        [[nodiscard]] static SizeType DecodedSize(StringView text) noexcept
        {
            if (text.Length() == 0 || text.Length() % 4 != 0) { return 0; }
            SizeType padding = 0;
            for (SizeType i = text.Length(); i > 0; --i)
            {
                if (text.Data()[i - 1] != '=') { break; }
                ++padding;
            }
            return text.Length() / 4 * 3 - padding;
        }
        /// <summary>估算编码后长度（含填充）。</summary>
        /// <param name="byteCount">原始字节数。</param>
        /// <returns>Base64 文本长度。</returns>
        [[nodiscard]] static SizeType EncodedSize(SizeType byteCount) noexcept
        {
            return (byteCount + 2) / 3 * 4;
        }
    };
}
#endif  // ASL_SERIALIZATION_BASE64DECODETABLE_H
