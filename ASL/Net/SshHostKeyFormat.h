// ASL/Net/SshHostKeyFormat.h
// SSH known_hosts 条目解析工具
#ifndef ASL_NET_SSHHOSTKEYFORMAT_H
#define ASL_NET_SSHHOSTKEYFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>SSH known_hosts 条目解析工具。</summary>
    class SshHostKeyFormat final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        SshHostKeyFormat() = delete;

        /// <summary>解析 known_hosts 单行（跳过注释与空行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="hosts">输出主机字段。</param>
        /// <param name="keyType">输出密钥类型。</param>
        /// <param name="base64">输出 Base64 公钥。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseLine(StringView line, String& hosts, String& keyType, String& base64) noexcept
        {
            hosts.Clear(); keyType.Clear(); base64.Clear();
            const StringView trimmed = line.Trim();
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            SizeType fields[3]; SizeType start = 0, found = 0;
            for (SizeType i = 0; i <= trimmed.Length(); ++i)
            {
                const bool sep = i == trimmed.Length() || trimmed[i] == ' ' || trimmed[i] == '\t';
                if (!sep) { continue; }
                if (i > start)
                {
                    if (found >= 3) { return false; }
                    fields[found++] = i - start;
                    if (found == 1) { hosts = String(trimmed.SubView(start, i - start)); }
                    else if (found == 2) { keyType = String(trimmed.SubView(start, i - start)); }
                    else { base64 = String(trimmed.SubView(start, i - start)); }
                }
                start = i + 1;
            }
            return found == 3 && !keyType.IsEmpty() && !base64.IsEmpty();
        }

        /// <summary>判断 known_hosts 主机字段是否为哈希形式。</summary>
        /// <param name="hosts">主机字段。</param>
        /// <returns>以竖线开头返回 true。</returns>
        [[nodiscard]] static bool IsHashedHost(StringView hosts) noexcept
        {
            return !hosts.IsEmpty() && hosts[0] == '|';
        }

        /// <summary>在逗号分隔的主机字段中查找精确匹配。</summary>
        /// <param name="hosts">主机字段。</param>
        /// <param name="host">目标主机名。</param>
        /// <returns>存在匹配返回 true。</returns>
        [[nodiscard]] static bool HostMatches(StringView hosts, StringView host) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= hosts.Length(); ++i)
            {
                if (i != hosts.Length() && hosts[i] != ',') { continue; }
                if (hosts.SubView(start, i - start) == host) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>判断是否为常见 SSH 公钥算法名。</summary>
        /// <param name="keyType">算法名。</param>
        /// <returns>已知算法返回 true。</returns>
        [[nodiscard]] static bool IsKnownKeyType(StringView keyType) noexcept
        {
            return keyType == StringView("ssh-ed25519") ||
                   keyType == StringView("ssh-rsa") ||
                   keyType == StringView("ecdsa-sha2-nistp256") ||
                   keyType == StringView("ecdsa-sha2-nistp384") ||
                   keyType == StringView("sk-ssh-ed25519@openssh.com");
        }

        /// <summary>格式化 known_hosts 条目。</summary>
        /// <param name="hosts">主机字段。</param>
        /// <param name="keyType">算法名。</param>
        /// <param name="base64">公钥文本。</param>
        /// <returns>单行条目。</returns>
        [[nodiscard]] static String FormatEntry(StringView hosts, StringView keyType, StringView base64) noexcept
        {
            return String(hosts) + String(" ") + String(keyType) + String(" ") + String(base64);
        }

    };
}
#endif  // ASL_NET_SSHHOSTKEYFORMAT_H
