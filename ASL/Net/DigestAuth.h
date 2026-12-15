#pragma once

// ============================================================================
//  ASL/Net/DigestAuth.h
//  HTTP Digest 认证（RFC 7616 / 2617）：challenge 解析与 Authorization 生成
//
//  背景
//  --------------------------------------------------------------------------
//  Digest 认证不传输明文密码：客户端用 HA1=H(user:realm:pass)、
//  HA2=H(method:uri) 与 nonce/nc/cnonce/qop 计算响应。本模块支持
//  algorithm=MD5 / MD5-sess 与 qop=auth（以及 RFC 2069 的无 qop 形式），
//  负责解析 `WWW-Authenticate: Digest ...` 并生成
//  `Authorization: Digest ...`。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 只支持 MD5 与 MD5-sess；SHA-256/SHA-512-256 等算法返回 false（避免
//    对调用方暗示已支持）；
//  * 有 qop 时必须提供 cnonce 且 NonceCount ≥ 1；无 qop 时忽略 nc/cnonce；
//  * challenge 必须包含 realm 与 nonce；
//  * 参数解析支持双引号转义（\" 与 \\）；大小写不敏感匹配参数名；
//  * 生成的头部字段顺序固定，便于测试与抓包对比。
// ============================================================================

#include "../Core/Types.h"
#include "../Cryptography/Hash.h"

#include <cctype>
#include <cstddef>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>Digest challenge。</summary>
    struct DigestChallenge final
    {
        /// <summary>realm。</summary>
        std::string Realm;
        /// <summary>nonce。</summary>
        std::string Nonce;
        /// <summary>opaque（可选）。</summary>
        std::string Opaque;
        /// <summary>算法（默认 MD5）。</summary>
        std::string Algorithm = "MD5";
        /// <summary>选中的 qop；空表示 RFC 2069 形式。</summary>
        std::string Qop;
        /// <summary>stale 标志。</summary>
        bool Stale = false;
    };

    /// <summary>生成 Authorization 所需的凭据。</summary>
    struct DigestCredentials final
    {
        /// <summary>用户名。</summary>
        std::string Username;
        /// <summary>密码（仅用于本地计算，不写入头部）。</summary>
        std::string Password;
        /// <summary>HTTP 方法（GET/POST…）。</summary>
        std::string Method;
        /// <summary>请求 URI（路径 + 查询）。</summary>
        std::string Uri;
        /// <summary>客户端 nonce（qop 模式必填）。</summary>
        std::string Cnonce;
        /// <summary>nonce 计数（qop 模式从 1 开始）。</summary>
        UInt32 NonceCount = 1;
    };

    /// <summary>Digest 认证工具。</summary>
    class DigestAuth final
    {
    public:
        /// <summary>构造 <c>DigestAuth</c>：按参数初始化实例。</summary>
        DigestAuth() = delete;

        /// <summary>解析 WWW-Authenticate 值（可带 "Digest " 前缀）。</summary>
        [[nodiscard]] static bool ParseChallenge(const std::string& header,
                                                 DigestChallenge& challenge)
        {
            DigestChallenge result;
            std::string text = header;
            const std::string prefix = "digest ";
            if (text.size() >= prefix.size()
                && Lower(text.substr(0, prefix.size())) == prefix)
            {
                text = text.substr(prefix.size());
            }
            std::vector<std::pair<std::string, std::string>> parameters;
            if (!ParseParameters(text, parameters))
            {
                return false;
            }
            bool hasRealm = false;
            bool hasNonce = false;
            std::string qopList;
            for (const auto& parameter : parameters)
            {
                const std::string key = Lower(parameter.first);
                if (key == "realm")
                {
                    result.Realm = parameter.second;
                    hasRealm = true;
                }
                else if (key == "nonce")
                {
                    result.Nonce = parameter.second;
                    hasNonce = true;
                }
                else if (key == "opaque")
                {
                    result.Opaque = parameter.second;
                }
                else if (key == "algorithm")
                {
                    result.Algorithm = parameter.second;
                }
                else if (key == "qop")
                {
                    qopList = parameter.second;
                }
                else if (key == "stale")
                {
                    result.Stale = Lower(parameter.second) == "true";
                }
            }
            if (!hasRealm || !hasNonce)
            {
                return false;
            }
            if (!qopList.empty())
            {
                const std::vector<std::string> options = SplitList(qopList);
                bool auth = false;
                for (const std::string& option : options)
                {
                    if (Lower(option) == "auth")
                    {
                        auth = true;
                        break;
                    }
                }
                result.Qop = auth ? "auth" : "";
                if (!auth)
                {
                    return false;  // 只实现 auth，不实现 auth-int
                }
            }
            challenge = std::move(result);
            return true;
        }

        /// <summary>计算响应值（十六进制小写）。</summary>
        [[nodiscard]] static std::string ComputeResponse(
            const DigestChallenge& challenge,
            const DigestCredentials& credentials)
        {
            const std::string algorithm = Lower(challenge.Algorithm);
            std::string ha1 = Md5Hex(credentials.Username + ":"
                                     + challenge.Realm + ":"
                                     + credentials.Password);
            if (algorithm == "md5-sess")
            {
                ha1 = Md5Hex(ha1 + ":" + challenge.Nonce + ":"
                             + credentials.Cnonce);
            }
            const std::string ha2 = Md5Hex(credentials.Method + ":"
                                           + credentials.Uri);
            if (!challenge.Qop.empty())
            {
                char count[16];
                std::snprintf(count, sizeof(count), "%08x",
                              credentials.NonceCount);
                return Md5Hex(ha1 + ":" + challenge.Nonce + ":" + count + ":"
                              + credentials.Cnonce + ":" + challenge.Qop + ":"
                              + ha2);
            }
            return Md5Hex(ha1 + ":" + challenge.Nonce + ":" + ha2);
        }

        /// <summary>生成 Authorization 头部值；失败返回 false。</summary>
        [[nodiscard]] static bool BuildAuthorization(
            const DigestChallenge& challenge,
            const DigestCredentials& credentials, std::string& header)
        {
            header.clear();
            if (challenge.Realm.empty() || challenge.Nonce.empty()
                || credentials.Username.empty() || credentials.Method.empty()
                || credentials.Uri.empty())
            {
                return false;
            }
            const std::string algorithm = Lower(challenge.Algorithm);
            if (algorithm != "md5" && algorithm != "md5-sess")
            {
                return false;
            }
            if (!challenge.Qop.empty())
            {
                if (credentials.Cnonce.empty() || credentials.NonceCount == 0)
                {
                    return false;
                }
            }
            const std::string response = ComputeResponse(challenge, credentials);
            std::string result = "Digest username=\"";
            result += Escape(credentials.Username);
            result += "\", realm=\"";
            result += Escape(challenge.Realm);
            result += "\", nonce=\"";
            result += Escape(challenge.Nonce);
            result += "\", uri=\"";
            result += Escape(credentials.Uri);
            result += "\", response=\"";
            result += response;
            result += "\", algorithm=";
            result += algorithm;
            if (!challenge.Qop.empty())
            {
                char count[16];
                std::snprintf(count, sizeof(count), "%08x",
                              credentials.NonceCount);
                result += ", qop=";
                result += challenge.Qop;
                result += ", nc=";
                result += count;
                result += ", cnonce=\"";
                result += Escape(credentials.Cnonce);
                result += "\"";
            }
            if (!challenge.Opaque.empty())
            {
                result += ", opaque=\"";
                result += Escape(challenge.Opaque);
                result += "\"";
            }
            header = std::move(result);
            return true;
        }

    private:
        /// <summary>MD5 十六进制小写。</summary>
        [[nodiscard]] static std::string Md5Hex(const std::string& text)
        {
            const auto digest = Cryptography::Md5::Compute(text.data(),
                                                           text.size());
            static const char* digits = "0123456789abcdef";
            std::string hex;
            hex.reserve(digest.Count() * 2);
            for (SizeType index = 0; index < digest.Count(); ++index)
            {
                const UInt8 byte = digest[index];
                hex.push_back(digits[(byte >> 4) & 0x0F]);
                hex.push_back(digits[byte & 0x0F]);
            }
            return hex;
        }

        /// <summary>参数列表解析：key=value / key="quoted"。</summary>
        [[nodiscard]] static bool ParseParameters(
            const std::string& text,
            std::vector<std::pair<std::string, std::string>>& parameters)
        {
            SizeType index = 0;
            while (index < text.size())
            {
                while (index < text.size()
                       && (text[index] == ' ' || text[index] == '\t'
                           || text[index] == ','))
                {
                    ++index;
                }
                if (index >= text.size())
                {
                    break;
                }
                const SizeType keyStart = index;
                while (index < text.size() && text[index] != '='
                       && text[index] != ',' && text[index] != ' ')
                {
                    ++index;
                }
                if (index >= text.size() || text[index] != '=')
                {
                    return false;
                }
                std::string key = text.substr(keyStart, index - keyStart);
                ++index;
                std::string value;
                if (index < text.size() && text[index] == '"')
                {
                    ++index;
                    bool closed = false;
                    while (index < text.size())
                    {
                        const char character = text[index++];
                        if (character == '\\' && index < text.size())
                        {
                            value.push_back(text[index++]);
                        }
                        else if (character == '"')
                        {
                            closed = true;
                            break;
                        }
                        else
                        {
                            value.push_back(character);
                        }
                    }
                    if (!closed)
                    {
                        return false;
                    }
                }
                else
                {
                    const SizeType valueStart = index;
                    while (index < text.size() && text[index] != ','
                           && text[index] != ' ')
                    {
                        ++index;
                    }
                    value = text.substr(valueStart, index - valueStart);
                }
                parameters.emplace_back(std::move(key), std::move(value));
            }
            return !parameters.empty();
        }

        /// <summary>按逗号切分（忽略空白）。</summary>
        [[nodiscard]] static std::vector<std::string> SplitList(
            const std::string& text)
        {
            std::vector<std::string> result;
            SizeType start = 0;
            for (SizeType index = 0; index <= text.size(); ++index)
            {
                if (index == text.size() || text[index] == ',')
                {
                    SizeType first = start;
                    SizeType last = index;
                    while (first < last
                           && (text[first] == ' ' || text[first] == '\t'))
                    {
                        ++first;
                    }
                    while (last > first
                           && (text[last - 1] == ' ' || text[last - 1] == '\t'))
                    {
                        --last;
                    }
                    if (last > first)
                    {
                        result.push_back(text.substr(first, last - first));
                    }
                    start = index + 1;
                }
            }
            return result;
        }

        /// <summary>转义引号与反斜杠。</summary>
        [[nodiscard]] static std::string Escape(const std::string& text)
        {
            std::string result;
            result.reserve(text.size());
            for (const char character : text)
            {
                if (character == '"' || character == '\\')
                {
                    result.push_back('\\');
                }
                result.push_back(character);
            }
            return result;
        }

        [[nodiscard]] static std::string Lower(const std::string& text)
        {
            std::string result = text;
            for (char& character : result)
            {
                character = static_cast<char>(
                    std::tolower(static_cast<unsigned char>(character)));
            }
            return result;
        }
    };
}  // namespace ASL::Net
