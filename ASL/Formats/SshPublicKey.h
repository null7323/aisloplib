// ASL/Formats/SshPublicKey.h
// OpenSSH 公钥行（authorized_keys / .pub）
#ifndef ASL_FORMATS_SSHPUBLICKEY_H
#define ASL_FORMATS_SSHPUBLICKEY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OpenSSH 公钥。</summary>
    struct SshPublicKey
    {
        /// <summary>选项串（可选，逗号分隔）。</summary>
        String Options;
        /// <summary>密钥类型（ssh-ed25519 等）。</summary>
        String KeyType;
        /// <summary>Base64 密钥数据。</summary>
        String Key;
        /// <summary>注释。</summary>
        String Comment;
    };

    /// <summary>OpenSSH 公钥解析器。</summary>
    class SshPublicKeyParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SshPublicKeyParser() = delete;
        /// <summary>解析单行公钥。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="key">输出公钥。</param>
        /// <returns>结构完整返回 true。</returns>
        static bool Parse(StringView line, SshPublicKey& key)
        {
            key = SshPublicKey();
            const StringView text = line.Trim();
            if (text.Length() == 0 || text.Data()[0] == '#') { return false; }
            SizeType cursor = 0;
            StringView fields[4];
            SizeType count = 0;
            while (cursor < text.Length() && count < 4)
            {
                const SizeType begin = cursor;
                while (cursor < text.Length() && text.Data()[cursor] != ' '
                       && text.Data()[cursor] != '\t')
                {
                    ++cursor;
                }
                if (cursor > begin) { fields[count++] = text.SubString(begin, cursor - begin); }
                while (cursor < text.Length() && (text.Data()[cursor] == ' '
                                                  || text.Data()[cursor] == '\t'))
                {
                    ++cursor;
                }
            }
            if (count < 2) { return false; }
            SizeType keyIndex = 0;
            if (IsKeyType(fields[0]))
            {
                key.KeyType = fields[0].ToString();
                keyIndex = 0;
            }
            else
            {
                if (count < 3) { return false; }
                key.Options = fields[0].ToString();
                key.KeyType = fields[1].ToString();
                keyIndex = 1;
                if (!IsKeyType(fields[1])) { return false; }
            }
            key.Key = fields[keyIndex + 1].ToString();
            if (key.Key.IsEmpty()) { return false; }
            if (keyIndex + 2 < count) { key.Comment = fields[keyIndex + 2].ToString(); }
            return true;
        }
        /// <summary>是否为已知公钥类型前缀。</summary>
        /// <param name="field">字段。</param>
        /// <returns>是密钥类型返回 true。</returns>
        [[nodiscard]] static bool IsKeyType(StringView field) noexcept
        {
            return field.StartsWith(StringView("ssh-")) || field.StartsWith(StringView("ecdsa-"))
                || field.StartsWith(StringView("sk-"));
        }
    };
}
#endif  // ASL_FORMATS_SSHPUBLICKEY_H
