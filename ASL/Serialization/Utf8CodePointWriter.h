// ASL/Serialization/Utf8CodePointWriter.h
// Unicode 码点追加为 UTF-8 字节序列
#ifndef ASL_SERIALIZATION_UTF8CODEPOINTWRITER_H
#define ASL_SERIALIZATION_UTF8CODEPOINTWRITER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>UTF-8 码点写入工具。</summary>
    class Utf8CodePointWriter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8CodePointWriter() = delete;
        /// <summary>判断码点是否可编码。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <returns>非代理且不超过 0x10FFFF 返回 true。</returns>
        [[nodiscard]] static bool IsValid(UInt32 codePoint) noexcept
        {
            return codePoint <= 0x10FFFFu && !(codePoint >= 0xD800u && codePoint <= 0xDFFFu);
        }
        /// <summary>返回码点的 UTF-8 编码字节数。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <returns>1..4；非法返回 0。</returns>
        [[nodiscard]] static SizeType Length(UInt32 codePoint) noexcept
        {
            if (!IsValid(codePoint)) { return 0; }
            if (codePoint <= 0x7Fu) { return 1; }
            if (codePoint <= 0x7FFu) { return 2; }
            if (codePoint <= 0xFFFFu) { return 3; }
            return 4;
        }
        /// <summary>把码点追加到字符串。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>追加字节数；非法码点返回 0。</returns>
        static SizeType Append(UInt32 codePoint, String& output)
        {
            const SizeType len = Length(codePoint);
            if (len == 1)
            {
                output.PushBack(static_cast<char>(codePoint));
            }
            else if (len == 2)
            {
                output.PushBack(static_cast<char>(0xC0u | (codePoint >> 6)));
                output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
            else if (len == 3)
            {
                output.PushBack(static_cast<char>(0xE0u | (codePoint >> 12)));
                output.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
            else if (len == 4)
            {
                output.PushBack(static_cast<char>(0xF0u | (codePoint >> 18)));
                output.PushBack(static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
            return len;
        }
    };
}
#endif  // ASL_SERIALIZATION_UTF8CODEPOINTWRITER_H
