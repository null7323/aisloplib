// ASL/Formats/PgpArmor.h
// PGP ASCII armor
#ifndef ASL_FORMATS_PGPARMOR_H
#define ASL_FORMATS_PGPARMOR_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PGP armor 块摘要。</summary>
    struct PgpArmorBlock
    {
        /// <summary>块类型（如 PGP PUBLIC KEY BLOCK）。</summary>
        String Type;
        /// <summary>是否含头部字段。</summary>
        bool HasHeaders = false;
        /// <summary>Base64 负载长度（不含换行）。</summary>
        SizeType PayloadLength = 0;
        /// <summary>校验和行是否存在。</summary>
        bool HasChecksum = false;
        /// <summary>是否正确闭合。</summary>
        bool Complete = false;
    };

    /// <summary>PGP armor 解析器。</summary>
    class PgpArmor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PgpArmor() = delete;
        /// <summary>解析 armor 块结构。</summary>
        /// <param name="text">文本。</param>
        /// <param name="block">输出摘要。</param>
        /// <returns>找到 BEGIN 行返回 true。</returns>
        static bool Parse(StringView text, PgpArmorBlock& block)
        {
            block = PgpArmorBlock();
            SizeType index = 0;
            bool started = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin);
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                const StringView trimmed = line.Trim();
                if (trimmed.StartsWith(StringView("-----BEGIN ")))
                {
                    if (started) { continue; }
                    started = true;
                    SizeType end = trimmed.Length();
                    while (end > 11 && trimmed.Data()[end - 1] == '-') { --end; }
                    block.Type = trimmed.SubString(11, end - 11).Trim().ToString();
                    continue;
                }
                if (!started) { continue; }
                if (trimmed.StartsWith(StringView("-----END ")))
                {
                    block.Complete = true;
                    return true;
                }
                if (trimmed.Length() == 0) { continue; }
                if (trimmed.Data()[0] == '=')
                {
                    block.HasChecksum = true;
                    continue;
                }
                if (trimmed.IndexOf(StringView(":")) != InvalidIndex && block.PayloadLength == 0)
                {
                    block.HasHeaders = true;
                    continue;
                }
                block.PayloadLength += trimmed.Length();
            }
            return started;
        }
        /// <summary>是否为 armor 文本。</summary>
        /// <param name="text">文本。</param>
        /// <returns>含 BEGIN 行返回 true。</returns>
        [[nodiscard]] static bool IsArmored(StringView text) noexcept
        {
            return text.IndexOf(StringView("-----BEGIN PGP ")) != InvalidIndex;
        }
    };
}
#endif  // ASL_FORMATS_PGPARMOR_H
