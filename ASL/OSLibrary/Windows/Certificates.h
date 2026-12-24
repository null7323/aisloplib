#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Certificates.h
//  系统证书存储只读枚举（CryptoAPI 薄封装）
//
//  只读语义：全部通过 CERT_STORE_READONLY_FLAG 打开，不安装/删除证书。
//    * Enumerate(storeName, machineStore) —— 枚举证书主题/颁发者/指纹/
//      序列号/有效期/是否带私钥；
//    * Count(...)                          —— 证书数量；
//    * TryFindByThumbprint(...)            —— 按 SHA-1 指纹查找（忽略大小写）。
//  时间统一换算为 Unix 秒；指纹与序列号为无分隔大写十六进制。
// ============================================================================

#include "Internal/Api.h"
#include "../../Core/Types.h"
#include "../../Collections/List.h"
#include "../../String.h"

#include <cstdio>
#include <string>
#include <vector>

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    /// <summary>一张证书的只读快照。</summary>
    struct CertificateInfo final
    {
        /// <summary>主题（RDN 全名，形如 "CN=..., O=..."）。</summary>
        String Subject;
        /// <summary>颁发者（RDN 全名）。</summary>
        String Issuer;
        /// <summary>SHA-1 指纹（40 位大写十六进制）。</summary>
        String Thumbprint;
        /// <summary>序列号（大写十六进制，已转为大端显示顺序）。</summary>
        String SerialNumber;
        /// <summary>生效时间（Unix 秒）。</summary>
        Int64 NotBeforeUnix = 0;
        /// <summary>过期时间（Unix 秒）。</summary>
        Int64 NotAfterUnix = 0;
        /// <summary>是否带有关联私钥。</summary>
        bool HasPrivateKey = false;

        /// <summary>快照是否有效（主题非空）。</summary>
        /// <returns>有效返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return !Subject.IsEmpty(); }
    };

    /// <summary>系统证书存储静态门面。</summary>
    class Certificates final
    {
    public:
        /// <summary>构造 <c>Certificates</c>：按参数初始化实例。</summary>
        Certificates() = delete;

        /// <summary>枚举一个证书存储。</summary>
        /// <param name="storeName">存储名（如 "ROOT"/"CA"/"MY"）。</param>
        /// <param name="machineStore">true = 本机存储，false = 当前用户存储。</param>
        /// <returns>证书快照列表；存储无法打开时为空。</returns>
        [[nodiscard]] static Collections::List<CertificateInfo> Enumerate(
            const String& storeName = String("ROOT"), bool machineStore = true)
        {
            Collections::List<CertificateInfo> certificates;
            const std::wstring wideName = Internal::Widen(storeName);
            if (wideName.empty()) { return certificates; }

            const DWORD flags = CERT_STORE_READONLY_FLAG |
                                (machineStore ? CERT_SYSTEM_STORE_LOCAL_MACHINE
                                              : CERT_SYSTEM_STORE_CURRENT_USER);
            HCERTSTORE store = ::CertOpenStore(CERT_STORE_PROV_SYSTEM_W, 0, 0, flags,
                                              wideName.c_str());
            if (store == nullptr) { return certificates; }

            PCCERT_CONTEXT context = nullptr;
            while ((context = ::CertEnumCertificatesInStore(store, context)) != nullptr)
            {
                CertificateInfo info;
                info.Subject = ReadName(context, CERT_NAME_RDN_TYPE);
                info.Issuer = ReadName(context, CERT_NAME_RDN_TYPE | CERT_NAME_ISSUER_FLAG);
                info.Thumbprint = ReadHexProperty(context, CERT_SHA1_HASH_PROP_ID);
                info.SerialNumber = ReadSerial(context);
                if (context->pCertInfo != nullptr)
                {
                    info.NotBeforeUnix = ToUnixSeconds(context->pCertInfo->NotBefore);
                    info.NotAfterUnix = ToUnixSeconds(context->pCertInfo->NotAfter);
                }
                DWORD keySize = 0;
                info.HasPrivateKey =
                    ::CertGetCertificateContextProperty(context, CERT_KEY_PROV_INFO_PROP_ID,
                                                        nullptr, &keySize) != 0;
                certificates.PushBack(std::move(info));
            }
            ::CertCloseStore(store, 0);
            return certificates;
        }

        /// <summary>统计存储中的证书数量。</summary>
        /// <param name="storeName">存储名。</param>
        /// <param name="machineStore">true = 本机存储。</param>
        /// <returns>数量；存储无法打开时为 0。</returns>
        [[nodiscard]] static SizeType Count(const String& storeName = String("ROOT"),
                                            bool machineStore = true)
        {
            return Enumerate(storeName, machineStore).Count();
        }

        /// <summary>按 SHA-1 指纹查找证书（忽略大小写）。</summary>
        /// <param name="thumbprint">40 位十六进制指纹。</param>
        /// <param name="result">命中的快照。</param>
        /// <param name="storeName">存储名。</param>
        /// <param name="machineStore">true = 本机存储。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool TryFindByThumbprint(const String& thumbprint,
                                                      CertificateInfo& result,
                                                      const String& storeName = String("ROOT"),
                                                      bool machineStore = true)
        {
            if (thumbprint.IsEmpty()) { return false; }
            for (const CertificateInfo& info : Enumerate(storeName, machineStore))
            {
                if (EqualsIgnoreCase(info.Thumbprint, thumbprint))
                {
                    result = info;
                    return true;
                }
            }
            return false;
        }

    private:
        /// <summary>读取证书名称字段。</summary>
        /// <param name="context">证书上下文。</param>
        /// <param name="type">CERT_NAME_* 类型（可带 CERT_NAME_ISSUER_FLAG）。</param>
        /// <returns>名称文本；失败为空串。</returns>
        [[nodiscard]] static String ReadName(PCCERT_CONTEXT context, DWORD type)
        {
            const DWORD needed =
                ::CertGetNameStringW(context, type, 0, nullptr, nullptr, 0);
            if (needed <= 1) { return String(); }
            std::vector<wchar_t> buffer(static_cast<SizeType>(needed));
            const DWORD written = ::CertGetNameStringW(context, type, 0, nullptr,
                                                      buffer.data(), needed);
            if (written <= 1) { return String(); }
            return Internal::Narrow(buffer.data(), static_cast<int>(written - 1));
        }

        /// <summary>读取二进制属性并转成大写十六进制。</summary>
        /// <param name="context">证书上下文。</param>
        /// <param name="property">CERT_*_PROP_ID。</param>
        /// <returns>十六进制文本；属性缺失为空串。</returns>
        [[nodiscard]] static String ReadHexProperty(PCCERT_CONTEXT context, DWORD property)
        {
            DWORD needed = 0;
            if (::CertGetCertificateContextProperty(context, property, nullptr, &needed) == 0 ||
                needed == 0)
            {
                return String();
            }
            std::vector<BYTE> buffer(static_cast<SizeType>(needed), 0);
            if (::CertGetCertificateContextProperty(context, property, buffer.data(),
                                                    &needed) == 0)
            {
                return String();
            }
            return ToHex(buffer.data(), static_cast<SizeType>(needed), false);
        }

        /// <summary>读取序列号（CryptoAPI 以低字节在前存储，输出时反转）。</summary>
        /// <param name="context">证书上下文。</param>
        /// <returns>大写十六进制文本。</returns>
        [[nodiscard]] static String ReadSerial(PCCERT_CONTEXT context)
        {
            if (context->pCertInfo == nullptr) { return String(); }
            const CRYPT_INTEGER_BLOB& serial = context->pCertInfo->SerialNumber;
            if (serial.pbData == nullptr || serial.cbData == 0) { return String(); }
            return ToHex(serial.pbData, static_cast<SizeType>(serial.cbData), true);
        }

        /// <summary>字节序列转大写十六进制。</summary>
        /// <param name="data">字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="reverse">是否按大端显示（反转字节序）。</param>
        /// <returns>十六进制文本。</returns>
        [[nodiscard]] static String ToHex(const BYTE* data, SizeType length, bool reverse)
        {
            if (data == nullptr || length == 0) { return String(); }
            std::string text;
            text.reserve(length * 2);
            char cell[4] = {};
            for (SizeType index = 0; index < length; ++index)
            {
                const SizeType position = reverse ? (length - 1 - index) : index;
                std::snprintf(cell, sizeof(cell), "%02X", data[position]);
                text.append(cell, 2);
            }
            return String(text.c_str(), static_cast<SizeType>(text.size()));
        }

        /// <summary>FILETIME 转 Unix 秒（1601 → 1970）。</summary>
        /// <param name="time">文件时间。</param>
        /// <returns>Unix 秒；早于 1970 时返回 0。</returns>
        [[nodiscard]] static Int64 ToUnixSeconds(const FILETIME& time)
        {
            ULARGE_INTEGER value{};
            value.LowPart = time.dwLowDateTime;
            value.HighPart = time.dwHighDateTime;
            const UInt64 epoch = 116444736000000000ULL;
            if (value.QuadPart <= epoch) { return 0; }
            return static_cast<Int64>((value.QuadPart - epoch) / 10000000ULL);
        }

        /// <summary>ASCII 忽略大小写比较。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(const String& left, const String& right)
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'a' && a <= 'z') { a = static_cast<char>(a - 'a' + 'A'); }
                if (b >= 'a' && b <= 'z') { b = static_cast<char>(b - 'a' + 'A'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
