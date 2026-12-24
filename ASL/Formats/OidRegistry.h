// ASL/Formats/OidRegistry.h
// ASN.1 OID 点分文本与常见名称
#ifndef ASL_FORMATS_OIDREGISTRY_H
#define ASL_FORMATS_OIDREGISTRY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OID 名称表与格式校验。</summary>
    class OidRegistry final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OidRegistry() = delete;
        /// <summary>OID 点分文本是否合法。</summary>
        /// <param name="text">文本（如 1.2.840.113549.1.1.11）。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            if (text.Length() == 0 || text.Length() > 128) { return false; }
            if (text.Data()[0] < '0' || text.Data()[0] > '2') { return false; }
            SizeType index = 0;
            SizeType components = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] >= '0' && text.Data()[index] <= '9')
                {
                    ++index;
                }
                if (index == begin) { return false; }
                if (index - begin > 10) { return false; }
                ++components;
                if (index == text.Length()) { break; }
                if (text.Data()[index] != '.') { return false; }
                ++index;
                if (index == text.Length()) { return false; }
            }
            return components >= 2;
        }
        /// <summary>取常见 OID 的短名。</summary>
        /// <param name="text">OID 文本。</param>
        /// <returns>名称；未知返回空串。</returns>
        [[nodiscard]] static const char* Name(StringView text) noexcept
        {
            struct Entry
            {
                const char* Oid;
                const char* Name;
            };
            static const Entry kEntries[] = {
                {"1.2.840.113549.1.1.1", "rsaEncryption"},
                {"1.2.840.113549.1.1.5", "sha1WithRSA"},
                {"1.2.840.113549.1.1.11", "sha256WithRSA"},
                {"1.2.840.113549.1.1.12", "sha384WithRSA"},
                {"1.2.840.113549.1.1.13", "sha512WithRSA"},
                {"1.2.840.10045.2.1", "ecPublicKey"},
                {"1.2.840.10045.4.3.2", "ecdsa-with-SHA256"},
                {"1.3.101.112", "ed25519"},
                {"2.5.4.3", "commonName"},
                {"2.5.4.6", "countryName"},
                {"2.5.4.7", "localityName"},
                {"2.5.4.8", "stateOrProvinceName"},
                {"2.5.4.10", "organizationName"},
                {"2.5.4.11", "organizationalUnitName"},
                {"1.2.840.113549.1.9.1", "emailAddress"},
                {"2.16.840.1.101.3.4.2.1", "sha256"},
                {"1.3.14.3.2.26", "sha1"},
            };
            for (const Entry& entry : kEntries)
            {
                if (text == StringView(entry.Oid)) { return entry.Name; }
            }
            return "";
        }
        /// <summary>分量个数。</summary>
        /// <param name="text">OID 文本。</param>
        /// <returns>分量个数；非法返回 0。</returns>
        [[nodiscard]] static SizeType ComponentCount(StringView text) noexcept
        {
            if (!IsValid(text)) { return 0; }
            SizeType count = 1;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text.Data()[index] == '.') { ++count; }
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_OIDREGISTRY_H
