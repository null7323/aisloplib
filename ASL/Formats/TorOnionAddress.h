// ASL/Formats/TorOnionAddress.h
// Tor v3 .onion 地址
#ifndef ASL_FORMATS_TORONIONADDRESS_H
#define ASL_FORMATS_TORONIONADDRESS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>onion 地址字段。</summary>
    struct TorOnionAddressInfo
    {
        /// <summary>56 字符的 v3 主机名（不含 .onion 后缀）。</summary>
        String Host;
        /// <summary>端口；未给出为 0。</summary>
        UInt16 Port = 0;
        /// <summary>是否给出了端口。</summary>
        bool HasPort = false;
        /// <summary>是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>Tor v3 .onion 地址解析器。</summary>
    /// <remarks>
    /// v3 地址是 56 个 Base32（小写 a-z 与 2-7）字符加 ".onion"，
    /// 对应 32 字节公钥加 2 字节校验和与版本号。可带 :port。
    /// v2 的 16 字符地址已废弃，这里不识别。
    /// </remarks>
    class TorOnionAddress final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TorOnionAddress() = delete;

        /// <summary>主机名长度（不含 .onion）。</summary>
        static constexpr SizeType HostLength = 56;
        /// <summary>后缀。</summary>
        static constexpr const char* Suffix = ".onion";

        /// <summary>解析 onion 地址。</summary>
        /// <param name="address">地址文本，可带端口。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>合法返回 true。</returns>
        static bool Parse(StringView address, TorOnionAddressInfo& info)
        {
            StringView text = address.Trim();
            if (text.IsEmpty()) { return false; }
            TorOnionAddressInfo result;
            const SizeType colon = text.LastIndexOf(':');
            if (colon != StringView::NPos)
            {
                const StringView portText = text.SubString(colon + 1);
                if (portText.IsEmpty() || portText.Length() > 5) { return false; }
                SizeType port = 0;
                for (SizeType index = 0; index < portText.Length(); ++index)
                {
                    const char ch = portText.Data()[index];
                    if (ch < '0' || ch > '9') { return false; }
                    port = port * 10 + static_cast<SizeType>(ch - '0');
                }
                if (port == 0 || port > 65535) { return false; }
                result.Port = static_cast<UInt16>(port);
                result.HasPort = true;
                text = text.SubString(0, colon);
            }
            const StringView suffix(Suffix);
            if (!text.EndsWith(suffix)) { return false; }
            const StringView label = text.SubString(0, text.Length() - suffix.Length());
            if (label.Length() != HostLength || !IsBase32(label)) { return false; }
            result.Host = String(label);
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>校验 onion 地址整体（含端口）。</summary>
        /// <param name="address">地址文本。</param>
        /// <returns>合法返回 true。</returns>
        static bool Validate(StringView address)
        {
            TorOnionAddressInfo info;
            return Parse(address, info);
        }

        /// <summary>校验小写 Base32 字母表（a-z 与 2-7）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>非空且字符全部合法返回 true。</returns>
        static bool IsBase32(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                const bool alpha = ch >= 'a' && ch <= 'z';
                const bool digit = ch >= '2' && ch <= '7';
                if (!alpha && !digit) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_TORONIONADDRESS_H
