// ASL/Text/Utf8ScanKernels.h
// UTF-8 校验与码点扫描内核
#ifndef ASL_TEXT_UTF8SCANKERNELS_H
#define ASL_TEXT_UTF8SCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>UTF-8 校验与码点扫描内核工具。</summary>
    class Utf8ScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8ScanKernels() = delete;
        /// <summary>严格校验 UTF-8（拒绝超长编码、代理区与越界码点）。</summary>
        /// <param name="text">输入字节文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                UInt32 codePoint = 0;
                SizeType consumed = 0;
                if (!DecodeOne(text, index, codePoint, consumed)) { return false; }
                index += consumed;
            }
            return true;
        }
        /// <summary>统计码点数量（按非续字节计数）。</summary>
        /// <param name="text">输入字节文本。</param>
        /// <returns>码点数量。</returns>
        [[nodiscard]] static SizeType CodePointCount(StringView text) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if ((static_cast<UInt8>(text[i]) & 0xC0u) != 0x80u) { ++total; }
            }
            return total;
        }
        /// <summary>根据首字节返回 UTF-8 序列长度。</summary>
        /// <param name="lead">首字节。</param>
        /// <returns>1-4；非法首字节返回 0。</returns>
        [[nodiscard]] static SizeType SequenceLength(UInt8 lead) noexcept
        {
            if (lead < 0x80u) { return 1; }
            if ((lead & 0xE0u) == 0xC0u) { return 2; }
            if ((lead & 0xF0u) == 0xE0u) { return 3; }
            if ((lead & 0xF8u) == 0xF0u) { return 4; }
            return 0;
        }
        /// <summary>在指定偏移处解码一个 UTF-8 码点。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="index">起始下标。</param>
        /// <param name="codePoint">输出码点。</param>
        /// <param name="consumed">输出消耗字节数。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] static bool DecodeOne(StringView text, SizeType index,
                                            UInt32& codePoint, SizeType& consumed) noexcept
        {
            codePoint = 0;
            consumed = 0;
            if (index >= text.Length()) { return false; }
            const UInt8 lead = static_cast<UInt8>(text[index]);
            const SizeType length = SequenceLength(lead);
            if (length == 0 || index + length > text.Length()) { return false; }
            UInt32 value = 0, minimum = 0;
            if (length == 1) { value = lead; }
            else if (length == 2) { value = lead & 0x1Fu; minimum = 0x80u; }
            else if (length == 3) { value = lead & 0x0Fu; minimum = 0x800u; }
            else { value = lead & 0x07u; minimum = 0x10000u; }
            for (SizeType k = 1; k < length; ++k)
            {
                const UInt8 next = static_cast<UInt8>(text[index + k]);
                if ((next & 0xC0u) != 0x80u) { return false; }
                value = (value << 6) | (next & 0x3Fu);
            }
            if (value < minimum || value > 0x10FFFFu ||
                (value >= 0xD800u && value <= 0xDFFFu)) { return false; }
            codePoint = value;
            consumed = length;
            return true;
        }
        /// <summary>判断文本是否以 UTF-8 BOM 开头。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>含 BOM 返回 true。</returns>
        [[nodiscard]] static bool HasBom(StringView text) noexcept
        {
            return text.Length() >= 3 && static_cast<UInt8>(text[0]) == 0xEFu &&
                   static_cast<UInt8>(text[1]) == 0xBBu && static_cast<UInt8>(text[2]) == 0xBFu;
        }
    };
}
#endif  // ASL_TEXT_UTF8SCANKERNELS_H
