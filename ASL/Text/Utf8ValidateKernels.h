// ASL/Text/Utf8ValidateKernels.h
// 严格 UTF-8 校验与码点计数内核
#ifndef ASL_TEXT_UTF8VALIDATEKERNELS_H
#define ASL_TEXT_UTF8VALIDATEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>严格 UTF-8 校验与码点计数内核内核。</summary>
    class Utf8ValidateKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8ValidateKernels() = delete;
        /// <summary>定位首个非法 UTF-8 字节位置。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首个非法字节下标，全部合法时返回文本长度。</returns>
        [[nodiscard]] static SizeType FirstInvalid(StringView text) noexcept
        {
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const UInt8 lead = static_cast<UInt8>(text[i]);
                SizeType extra = 0;
                UInt32 code = 0;
                if (lead < 0x80u) { ++i; continue; }
                if (lead >= 0xC2u && lead <= 0xDFu) { extra = 1; code = lead & 0x1Fu; }
                else if (lead >= 0xE0u && lead <= 0xEFu) { extra = 2; code = lead & 0x0Fu; }
                else if (lead >= 0xF0u && lead <= 0xF4u) { extra = 3; code = lead & 0x07u; }
                else { return i; }
                if (i + extra >= text.Length()) { return i; }
                for (SizeType k = 1; k <= extra; ++k)
                {
                    const UInt8 byte = static_cast<UInt8>(text[i + k]);
                    if ((byte & 0xC0u) != 0x80u) { return i + k; }
                    code = (code << 6) | (byte & 0x3Fu);
                }
                if ((extra == 2 && code < 0x800u) || (extra == 3 && code < 0x10000u) ||
                    code > 0x10FFFFu || (code >= 0xD800u && code <= 0xDFFFu)) { return i; }
                i += extra + 1;
            }
            return text.Length();
        }
        /// <summary>校验文本是否为严格合法 UTF-8。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView text) noexcept
        {
            return FirstInvalid(text) == text.Length();
        }
        /// <summary>统计 UTF-8 码点数量，非法序列返回 0。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>码点数或 0。</returns>
        [[nodiscard]] static SizeType CountCodePoints(StringView text) noexcept
        {
            if (!Validate(text)) { return 0; }
            SizeType count = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const UInt8 lead = static_cast<UInt8>(text[i]);
                if ((lead & 0xC0u) != 0x80u) { ++count; }
            }
            return count;
        }
    };
}
#endif  // ASL_TEXT_UTF8VALIDATEKERNELS_H
