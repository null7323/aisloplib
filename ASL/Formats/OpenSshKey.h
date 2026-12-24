// ASL/Formats/OpenSshKey.h
// OpenSSH 单行公钥
#ifndef ASL_FORMATS_OPENSSHKEY_H
#define ASL_FORMATS_OPENSSHKEY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OpenSSH 公钥字段。</summary>
    struct OpenSshKeyInfo
    {
        /// <summary>算法名（如 ssh-rsa、ssh-ed25519）。</summary>
        String Algorithm;
        /// <summary>base64 公钥串的字符数。</summary>
        SizeType PayloadLength = 0;
        /// <summary>注释（通常为 user@host），可为空。</summary>
        String Comment;
    };

    /// <summary>OpenSSH 单行公钥解析器。</summary>
    /// <remarks>
    /// 格式为 "算法 base64 注释"，三段以空格分隔，注释可省略。本类只做结构与字符集
    /// 检查，不校验 base64 负载内容与密钥长度。
    /// </remarks>
    class OpenSshKey final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OpenSshKey() = delete;

        /// <summary>解析公钥首行。</summary>
        /// <param name="text">文本（多行时只看第一行）。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>算法与合法 base64 负载均存在返回 true。</returns>
        static bool Parse(StringView text, OpenSshKeyInfo& info)
        {
            info = OpenSshKeyInfo();
            SizeType end = 0;
            while (end < text.Length() && text.Data()[end] != '\n' && text.Data()[end] != '\r')
            {
                ++end;
            }
            const StringView line = text.SubString(0, end).Trim();
            const SizeType separator = line.IndexOf(' ');
            if (separator == StringView::NPos || separator == 0) { return false; }
            const StringView algorithm = line.SubView(0, separator);
            const StringView rest = line.SubView(separator + 1).Trim();
            const SizeType gap = rest.IndexOf(' ');
            const StringView payload = gap == StringView::NPos ? rest : rest.SubView(0, gap);
            if (payload.IsEmpty() || !IsBase64(payload)) { return false; }
            info.Algorithm = algorithm.ToString();
            info.PayloadLength = payload.Length();
            if (gap != StringView::NPos)
            {
                info.Comment = rest.SubView(gap + 1).Trim().ToString();
            }
            return true;
        }

        /// <summary>判断是否为 base64 字符组成。</summary>
        /// <param name="text">待检查文本。</param>
        /// <returns>非空且仅含 A-Z a-z 0-9 + / = 返回 true。</returns>
        [[nodiscard]] static bool IsBase64(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                const bool digit = ch >= '0' && ch <= '9';
                const bool upper = ch >= 'A' && ch <= 'Z';
                const bool lower = ch >= 'a' && ch <= 'z';
                if (!digit && !upper && !lower && ch != '+' && ch != '/' && ch != '=') { return false; }
            }
            return true;
        }

        /// <summary>判断算法名是否常见。</summary>
        /// <param name="algorithm">算法名。</param>
        /// <returns>RSA / Ed25519 / ECDSA / SK 系列返回 true。</returns>
        [[nodiscard]] static bool IsSupportedAlgorithm(StringView algorithm) noexcept
        {
            return algorithm == StringView("ssh-rsa") || algorithm == StringView("ssh-ed25519")
                || algorithm.StartsWith(StringView("ecdsa-"))
                || algorithm.StartsWith(StringView("sk-"));
        }
    };
}
#endif  // ASL_FORMATS_OPENSSHKEY_H
