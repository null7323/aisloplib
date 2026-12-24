// ASL/Serialization/JsonPointerEscape.h
// JSON Pointer 转义与分段工具
#ifndef ASL_SERIALIZATION_JSONPOINTERESCAPE_H
#define ASL_SERIALIZATION_JSONPOINTERESCAPE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>JSON Pointer 转义与分段工具内核。</summary>
    class JsonPointerEscape final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonPointerEscape() = delete;
        /// <summary>按 RFC 6901 转义 ~ 与 /。</summary>
        /// <param name="token">输入令牌。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Escape(StringView token, String& output)
        {
            output.Clear();
            output.Reserve(token.Length());
            const SizeType tokenLength = token.Length();
            for (SizeType i = 0; i < tokenLength; ++i)
            {
                if (token[i] == '~') { output.PushBack('~'); output.PushBack('0'); }
                else if (token[i] == '/') { output.PushBack('~'); output.PushBack('1'); }
                else { output.PushBack(token[i]); }
            }
            return output.Length();
        }
        /// <summary>还原 JSON Pointer 转义序列。</summary>
        /// <param name="token">输入令牌。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数，非法转义返回 0。</returns>
        static SizeType Unescape(StringView token, String& output)
        {
            output.Clear();
            output.Reserve(token.Length());
            const SizeType tokenLength = token.Length();
            for (SizeType i = 0; i < tokenLength; ++i)
            {
                if (token[i] == '~')
                {
                    if (i + 1 >= token.Length()) { output.Clear(); return 0; }
                    const char next = token[++i];
                    if (next == '0') { output.PushBack('~'); }
                    else if (next == '1') { output.PushBack('/'); }
                    else { output.Clear(); return 0; }
                }
                else { output.PushBack(token[i]); }
            }
            return output.Length();
        }
        /// <summary>拆分以 / 开头的 JSON Pointer 令牌。</summary>
        /// <param name="pointer">输入指针。</param>
        /// <param name="tokens">输出令牌数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>令牌数，格式非法返回 0。</returns>
        static SizeType SplitTokens(StringView pointer, String* tokens, SizeType capacity)
        {
            if (pointer.IsEmpty()) { return 0; }
            if (pointer[0] != '/') { return (pointer.Length() == 1) ? 1 : 0; }
            SizeType count = 0, i = 1;
            while (i <= pointer.Length())
            {
                SizeType end = i;
                while (end < pointer.Length() && pointer[end] != '/') { ++end; }
                if (count >= capacity) { return 0; }
                String token;
                if (!Unescape(pointer.SubView(i, end - i), token)) { return 0; }
                tokens[count++] = token;
                if (end >= pointer.Length()) { break; }
                i = end + 1;
            }
            return count;
        }
    };
}
#endif  // ASL_SERIALIZATION_JSONPOINTERESCAPE_H
