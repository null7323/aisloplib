// ASL/Diagnostics/LogTemplateHash.h
// 日志模板归一化与哈希工具
#ifndef ASL_DIAGNOSTICS_LOGTEMPLATEHASH_H
#define ASL_DIAGNOSTICS_LOGTEMPLATEHASH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志模板归一化与哈希工具内核。</summary>
    class LogTemplateHash final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogTemplateHash() = delete;
        /// <summary>把连续数字与十六进制串替换为占位标记以生成日志模板。</summary>
        /// <param name="message">输入日志文本。</param>
        /// <param name="output">输出模板（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Normalize(StringView message, String& output)
        {
            output.Clear();
            output.Reserve(message.Length());
            const SizeType messageLength = message.Length();
            for (SizeType i = 0; i < messageLength;)
            {
                if (message[i] >= '0' && message[i] <= '9')
                {
                    while (i < message.Length() && ((message[i] >= '0' && message[i] <= '9') ||
                                                    (message[i] >= 'a' && message[i] <= 'f') ||
                                                    (message[i] >= 'A' && message[i] <= 'F'))) { ++i; }
                    for (SizeType k = 0; k < 3; ++k) { output.PushBack(k == 0 ? '<' : (k == 1 ? 'N' : '>')); }
                }
                else { output.PushBack(message[i++]); }
            }
            return output.Length();
        }
        /// <summary>计算模板字符串 FNV-1a 哈希。</summary>
        /// <param name="templateText">输入模板。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 Hash(StringView templateText) noexcept
        {
            UInt32 hash = 0x811C9DC5u;
            const SizeType templateTextLength = templateText.Length();
            for (SizeType i = 0; i < templateTextLength; ++i)
            {
                hash ^= static_cast<UInt32>(static_cast<UInt8>(templateText[i]));
                hash *= 0x01000193u;
            }
            return hash;
        }
        /// <summary>判断两条日志是否属于同一模板。</summary>
        /// <param name="a">第一条日志。</param>
        /// <param name="b">第二条日志。</param>
        /// <returns>模板相同返回 true。</returns>
        [[nodiscard]] static bool SameTemplate(StringView a, StringView b) noexcept
        {
            String ta, tb;
            Normalize(a, ta);
            Normalize(b, tb);
            return ta == tb;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGTEMPLATEHASH_H
