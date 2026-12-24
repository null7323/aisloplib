// ASL/Text/Utf16Surrogate.h
// UTF-16 代理对与 UTF-8 转换
#ifndef ASL_TEXT_UTF16SURROGATE_H
#define ASL_TEXT_UTF16SURROGATE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>UTF-16 代理对与 UTF-8 转换工具。</summary>
    class Utf16Surrogate final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf16Surrogate() = delete;
        /// <summary>判断是否为高代理项。</summary>
        /// <param name="value">16 位码元。</param>
        /// <returns>高代理项返回 true。</returns>
        [[nodiscard]] static bool IsHighSurrogate(UInt16 value) noexcept
        {
            return value >= 0xD800u && value <= 0xDBFFu;
        }
        /// <summary>判断是否为低代理项。</summary>
        /// <param name="value">16 位码元。</param>
        /// <returns>低代理项返回 true。</returns>
        [[nodiscard]] static bool IsLowSurrogate(UInt16 value) noexcept
        {
            return value >= 0xDC00u && value <= 0xDFFFu;
        }
        /// <summary>把 Unicode 码点编码为 1-2 个 UTF-16 码元。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <param name="units">输出至少 2 个码元的数组。</param>
        /// <returns>写入码元数；非法码点返回 0。</returns>
        [[nodiscard]] static SizeType Encode(UInt32 codePoint, UInt16 units[2]) noexcept
        {
            if (units == nullptr) { return 0; }
            if (codePoint <= 0xFFFFu)
            {
                if (codePoint >= 0xD800u && codePoint <= 0xDFFFu) { return 0; }
                units[0] = static_cast<UInt16>(codePoint);
                return 1;
            }
            if (codePoint > 0x10FFFFu) { return 0; }
            const UInt32 value = codePoint - 0x10000u;
            units[0] = static_cast<UInt16>(0xD800u + (value >> 10));
            units[1] = static_cast<UInt16>(0xDC00u + (value & 0x3FFu));
            return 2;
        }
        /// <summary>从 UTF-16 码元解码一个码点。</summary>
        /// <param name="units">码元数组。</param>
        /// <param name="count">码元数量。</param>
        /// <param name="codePoint">输出码点。</param>
        /// <param name="consumed">输出消耗码元数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt16* units, SizeType count,
                                           UInt32& codePoint, SizeType& consumed) noexcept
        {
            codePoint = 0;
            consumed = 0;
            if (units == nullptr || count == 0) { return false; }
            const UInt16 first = units[0];
            if (first < 0xD800u || first > 0xDFFFu)
            {
                codePoint = first;
                consumed = 1;
                return true;
            }
            if (!IsHighSurrogate(first) || count < 2 || !IsLowSurrogate(units[1])) { return false; }
            codePoint = 0x10000u + ((static_cast<UInt32>(first) - 0xD800u) << 10) +
                        (static_cast<UInt32>(units[1]) - 0xDC00u);
            consumed = 2;
            return true;
        }
        /// <summary>把 UTF-16 码元序列转换为 UTF-8 文本。</summary>
        /// <param name="units">码元数组。</param>
        /// <param name="count">码元数量。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数；含非法代理项返回 0 并清空。</returns>
        static SizeType ToUtf8(const UInt16* units, SizeType count, String& output)
        {
            output.Clear();
            output.Reserve(count);
            SizeType index = 0;
            while (index < count)
            {
                UInt32 codePoint = 0;
                SizeType consumed = 0;
                if (!Decode(units + index, count - index, codePoint, consumed))
                {
                    output.Clear();
                    return 0;
                }
                index += consumed;
                if (codePoint < 0x80u) { output.PushBack(static_cast<char>(codePoint)); }
                else if (codePoint < 0x800u)
                {
                    output.PushBack(static_cast<char>(0xC0u | (codePoint >> 6)));
                    output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
                }
                else if (codePoint < 0x10000u)
                {
                    output.PushBack(static_cast<char>(0xE0u | (codePoint >> 12)));
                    output.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                    output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
                }
                else
                {
                    output.PushBack(static_cast<char>(0xF0u | (codePoint >> 18)));
                    output.PushBack(static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)));
                    output.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                    output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
                }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_UTF16SURROGATE_H
