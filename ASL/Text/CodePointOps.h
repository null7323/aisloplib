// ASL/Text/CodePointOps.h
// UTF-8 码点扫描与边界工具
#ifndef ASL_TEXT_CODEPOINTOPS_H
#define ASL_TEXT_CODEPOINTOPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>UTF-8 码点扫描与边界工具。</summary>
    class CodePointOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodePointOps() = delete;
        /// <summary>统计 UTF-8 码点数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>码点数量（按首字节非续字节计）。</returns>
        [[nodiscard]] static SizeType Count(StringView text) noexcept
        {
            SizeType count = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if ((static_cast<UInt8>(text[i]) & 0xC0u) != 0x80u) { ++count; }
            }
            return count;
        }
        /// <summary>把码点编码为 UTF-8。</summary>
        /// <param name="code">Unicode 码点。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入字节数，非法或容量不足返回 0。</returns>
        [[nodiscard]] static SizeType Encode(UInt32 code, char* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            if (code > 0x10FFFFu || (code >= 0xD800u && code <= 0xDFFFu)) { return 0; }
            if (code < 0x80u)
            {
                if (capacity < 1) { return 0; }
                output[0] = static_cast<char>(code);
                return 1;
            }
            if (code < 0x800u)
            {
                if (capacity < 2) { return 0; }
                output[0] = static_cast<char>(0xC0u | (code >> 6));
                output[1] = static_cast<char>(0x80u | (code & 0x3Fu));
                return 2;
            }
            if (code < 0x10000u)
            {
                if (capacity < 3) { return 0; }
                output[0] = static_cast<char>(0xE0u | (code >> 12));
                output[1] = static_cast<char>(0x80u | ((code >> 6) & 0x3Fu));
                output[2] = static_cast<char>(0x80u | (code & 0x3Fu));
                return 3;
            }
            if (capacity < 4) { return 0; }
            output[0] = static_cast<char>(0xF0u | (code >> 18));
            output[1] = static_cast<char>(0x80u | ((code >> 12) & 0x3Fu));
            output[2] = static_cast<char>(0x80u | ((code >> 6) & 0x3Fu));
            output[3] = static_cast<char>(0x80u | (code & 0x3Fu));
            return 4;
        }
        /// <summary>求 from 之后下一个码点边界的字节下标。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="from">当前下标。</param>
        /// <param name="next">输出下一个边界。</param>
        /// <returns>from 小于长度返回 true。</returns>
        [[nodiscard]] static bool NextBoundary(StringView text, SizeType from, SizeType& next) noexcept
        {
            next = from;
            if (from >= text.Length()) { return false; }
            ++next;
            while (next < text.Length() && (static_cast<UInt8>(text[next]) & 0xC0u) == 0x80u) { ++next; }
            return true;
        }
    };
}
#endif  // ASL_TEXT_CODEPOINTOPS_H
