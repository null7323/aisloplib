#pragma once

// ============================================================================
//  ASL/Net/Security/Tls13Client.h
//  TLS 1.3 客户端（RFC 8446，1-RTT 完整握手）
//
//  为什么要单开一个文件而不是塞进 SslStream
//  --------------------------------------------------------------------------
//  SslStream 实现的是 TLS 1.2 + RSA 密钥交换：记录层带 8 字节显式 nonce、
//  AAD 里含序列号、密钥调度走 PRF。TLS 1.3 的记录层和密钥调度与之正交
//  （nonce = iv ⊕ seq，AAD 就是 5 字节记录头，密钥走 HKDF-Expand-Label），
//  硬塞进同一个状态机只会让两条路径互相污染。这里按“记录层 + 握手状态机”
//  独立实现，SslStream 保持原样。
//
//  已实现
//  --------------------------------------------------------------------------
//  * 密码套件：TLS_AES_128_GCM_SHA256（0x1301），AEAD 为 AES-128-GCM
//  * 密钥交换：X25519（group 0x001D），单次 ClientHello key_share
//  * 签名算法：rsa_pss_rsae_sha256（0x0804）——TLS 1.3 禁止 PKCS#1 v1.5，
//    因此 CertificateVerify 走 RSA-PSS
//  * 握手消息：ClientHello / ServerHello / EncryptedExtensions / Certificate /
//    CertificateVerify / Finished（服务端与客户端双向校验）
//  * 记录层：加密应用数据、忽略 ChangeCipherSpec（兼容模式）、忽略
//    NewSessionTicket、处理 KeyUpdate
//
//  明确不支持（都会给出明确异常，而不是静默降级）
//  --------------------------------------------------------------------------
//  * HelloRetryRequest（x25519 几乎不会被拒，遇到就报错）
//  * ECDSA 证书（本库 X509 只解析 RSA SubjectPublicKeyInfo）
//  * PSK / 会话恢复 / 0-RTT / 客户端证书
//  * 证书链的信任链验证：默认只校验 CertificateVerify 的签名（证明持有
//    私钥）+ 主机名校验由调用方决定，链验证可用 X509Certificates 自行做
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../../IO/Stream.h"
#include "../../Cryptography/Curves.h"
#include "../../Cryptography/Random.h"
#include "../../Cryptography/Hash.h"
#include "../../Cryptography/Rsa.h"
#include "../../Cryptography/Symmetric.h"
#include "../../Security/Cryptography/X509Certificates.h"

#include <cstring>

namespace ASL::Net::Security
{
    /// <summary>类型 <c>Tls13Exception</c>：职责与用法见下列公开成员。</summary>
    class Tls13Exception : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>Tls13Exception</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Tls13Exception() noexcept
            : Runtime::SystemException(String("TLS 1.3 error"))
        {}

        /// <summary>提供 <c>Tls13Exception</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Tls13Exception(String text) noexcept
            : Runtime::SystemException(std::move(text))
        {}

        /// <summary>提供 <c>Tls13Exception</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="alertCode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Tls13Exception(String text, Int32 alertCode) noexcept
            : Runtime::SystemException(std::move(text))
            , alert(alertCode)
        {}

        /// <summary>收到的告警码（0 表示不是由对端告警触发的）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 AlertCode() const noexcept
        {
            return alert;
        }

        /// <summary>设置 <c>SetAlertCode</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAlertCode(Int32 value) noexcept
        {
            alert = value;
        }

    private:
        /// <summary>保存 <c>alert</c> 的状态；类型与取值范围见声明。</summary>
        Int32 alert = 0;
    };

    // ========================================================================
    //  Tls13Client
    // ========================================================================
    /// <summary>类型 <c>Tls13Client</c>：职责与用法见下列公开成员。</summary>
    class Tls13Client
    {
    public:
        // ---- 常量 ----------------------------------------------------------
        /// <summary>保存 <c>CipherAes128GcmSha256</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt16 CipherAes128GcmSha256 = 0x1301;
        /// <summary>保存 <c>GroupX25519</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt16 GroupX25519 = 0x001D;
        /// <summary>保存 <c>SchemeRsaPssRsaeSha256</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt16 SchemeRsaPssRsaeSha256 = 0x0804;

        /// <summary>保存 <c>ContentChangeCipherSpec</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte ContentChangeCipherSpec = 20;
        /// <summary>保存 <c>ContentAlert</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte ContentAlert = 21;
        /// <summary>保存 <c>ContentHandshake</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte ContentHandshake = 22;
        /// <summary>保存 <c>ContentApplicationData</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte ContentApplicationData = 23;

        /// <summary>保存 <c>HandshakeClientHello</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte HandshakeClientHello = 1;
        /// <summary>保存 <c>HandshakeServerHello</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte HandshakeServerHello = 2;
        /// <summary>保存 <c>HandshakeNewSessionTicket</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte HandshakeNewSessionTicket = 4;
        /// <summary>保存 <c>HandshakeEncryptedExtensions</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte HandshakeEncryptedExtensions = 8;
        /// <summary>保存 <c>HandshakeCertificate</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte HandshakeCertificate = 11;
        /// <summary>保存 <c>HandshakeCertificateVerify</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte HandshakeCertificateVerify = 15;
        /// <summary>保存 <c>HandshakeFinished</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte HandshakeFinished = 20;
        /// <summary>保存 <c>HandshakeKeyUpdate</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Byte HandshakeKeyUpdate = 24;

        /// <summary>保存 <c>TagSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType TagSize = 16;

    private:
        /// <summary>类型 <c>RecordKeys</c>：职责与用法见下列公开成员。</summary>
        struct RecordKeys
        {
            /// <summary>保存 <c>key</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> key;
            /// <summary>保存 <c>iv</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> iv;
            /// <summary>保存 <c>sequence</c> 的状态；类型与取值范围见声明。</summary>
            UInt64 sequence = 0;
            /// <summary>保存 <c>active</c> 的状态；类型与取值范围见声明。</summary>
            bool active = false;
        };

        /// <summary>保存 <c>transport</c> 的状态；类型与取值范围见声明。</summary>
        IO::Stream& transport;
        /// <summary>保存 <c>leaveOpen</c> 的状态；类型与取值范围见声明。</summary>
        bool leaveOpen;

        /// <summary>保存 <c>authenticated</c> 的状态；类型与取值范围见声明。</summary>
        bool authenticated = false;
        /// <summary>保存 <c>peerClosed</c> 的状态；类型与取值范围见声明。</summary>
        bool peerClosed = false;
        /// <summary>保存 <c>serverName</c> 的状态；类型与取值范围见声明。</summary>
        String serverName;
        /// <summary>保存 <c>cipherSuite</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 cipherSuite = 0;
        /// <summary>保存 <c>negotiatedProtocol</c> 的状态；类型与取值范围见声明。</summary>
        String negotiatedProtocol;
        /// <summary>保存 <c>tlsVersionText</c> 的状态；类型与取值范围见声明。</summary>
        String tlsVersionText;

        Byte clientRandom[32] = {};
        Byte legacySessionId[32] = {};
        Collections::List<Byte> transcript;      // 已完成的握手消息拼接
        Collections::List<Byte> handshakeBuffer; // 已解密、待解析的握手字节
        Collections::List<Byte> pendingAppData;  // 已解密、尚未被读走的应用数据
        /// <summary>保存 <c>pendingOffset</c> 的状态；类型与取值范围见声明。</summary>
        SizeType pendingOffset = 0;
        /// <summary>保存 <c>serverCertificateDer</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> serverCertificateDer;
        /// <summary>保存 <c>serverCertificate</c> 的状态；类型与取值范围见声明。</summary>
        ASL::Security::Cryptography::X509Certificates::X509Certificate2 serverCertificate;

        /// <summary>保存 <c>readKeys</c> 的状态；类型与取值范围见声明。</summary>
        RecordKeys readKeys;
        /// <summary>保存 <c>writeKeys</c> 的状态；类型与取值范围见声明。</summary>
        RecordKeys writeKeys;

        // ---- 字节工具 ------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendUInt16(Collections::List<Byte>& output, UInt16 value)
        {
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(value & 0xFF));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendUInt24(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(value & 0xFF));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendBytes(Collections::List<Byte>& output, const Byte* data, SizeType length)
        {
            for (SizeType i = 0; i < length; ++i)
            {
                output.PushBack(data[i]);
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendString(Collections::List<Byte>& output, const String& text)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                output.PushBack(static_cast<Byte>(text[i]));
            }
        }

        /// <summary>执行 <c>ReadUInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
        }

        /// <summary>执行 <c>ReadUInt24</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 ReadUInt24(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 16) | (static_cast<UInt32>(data[1]) << 8) |
                   data[2];
        }

        // ---- 传输层 --------------------------------------------------------
        /// <summary>执行 <c>ReadExactly</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ReadExactly(void* data, SizeType length)
        {
            Byte* bytes = static_cast<Byte*>(data);
            SizeType total = 0;
            while (total < length)
            {
                const Int64 result = transport.Read(bytes + total, length - total);
                if (result <= 0)
                {
                    return false;
                }
                total += static_cast<SizeType>(result);
            }
            return true;
        }

        /// <summary>执行 <c>WriteAll</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteAll(const void* data, SizeType length)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            SizeType written = 0;
            while (written < length)
            {
                const Int64 result = transport.Write(bytes + written, length - written);
                if (result <= 0)
                {
                    Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: transport write failed"));
                }
                written += static_cast<SizeType>(result);
            }
        }

        // ---- AEAD ----------------------------------------------------------
        /// <summary>nonce = iv ⊕ seq（seq 放在最后 8 字节，大端）</summary>
        static void BuildNonce(const Collections::List<Byte>& iv, UInt64 sequence, Byte nonce[12])
        {
            std::memcpy(nonce, iv.Data(), 12);
            for (SizeType i = 0; i < 8; ++i)
            {
                nonce[4 + i] = static_cast<Byte>(nonce[4 + i] ^
                                                 ((sequence >> (56 - i * 8)) & 0xFF));
            }
        }

        /// <summary>写一个加密记录；innerType 是 TLS 1.3 的内层内容类型</summary>
        /// <param name="innerType">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteProtected(Byte innerType, const Byte* data, SizeType length)
        {
            Collections::List<Byte> plaintext;
            plaintext.Resize(length + 1);
            if (length > 0)
            {
                std::memcpy(plaintext.Data(), data, length);
            }
            plaintext[length] = innerType;

            Byte nonce[12];
            BuildNonce(writeKeys.iv, writeKeys.sequence, nonce);

            const SizeType cipherLength = plaintext.Count() + TagSize;
            Byte header[5];
            header[0] = ContentApplicationData;   // TLS 1.3 外层一律 23
            header[1] = 0x03;
            header[2] = 0x03;
            header[3] = static_cast<Byte>((cipherLength >> 8) & 0xFF);
            header[4] = static_cast<Byte>(cipherLength & 0xFF);

            Collections::List<Byte> ciphertext;
            ciphertext.Resize(cipherLength);
            Byte tag[TagSize];

            ASL::Cryptography::AesGcm gcm(writeKeys.key.Data(), 16);
            gcm.Encrypt(plaintext.Data(), plaintext.Count(), nonce, header, 5,
                        ciphertext.Data(), tag);
            for (SizeType i = 0; i < TagSize; ++i)
            {
                ciphertext[plaintext.Count() + i] = tag[i];
            }
            ++writeKeys.sequence;

            WriteAll(header, 5);
            WriteAll(ciphertext.Data(), ciphertext.Count());
        }

        /// <summary>执行 <c>WritePlain</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WritePlain(Byte type, const Byte* data, SizeType length)
        {
            Byte header[5];
            header[0] = type;
            header[1] = 0x03;
            header[2] = 0x03;
            header[3] = static_cast<Byte>((length >> 8) & 0xFF);
            header[4] = static_cast<Byte>(length & 0xFF);
            WriteAll(header, 5);
            if (length > 0)
            {
                WriteAll(data, length);
            }
        }

        /// <summary>读一个记录，返回内层内容类型；明文写入 content</summary>
        /// <param name="innerType">其类型与用途由方法签名决定。</param>
        /// <param name="content">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ReadRecord(Byte& innerType, Collections::List<Byte>& content)
        {
            for (;;)
            {
                Byte header[5];
                if (!ReadExactly(header, 5))
                {
                    return false;
                }
                const Byte outerType = header[0];
                const SizeType length = (static_cast<SizeType>(header[3]) << 8) | header[4];

                // 兼容模式下的 ChangeCipherSpec 即使握手密钥已生效也仍是明文，
                // 必须先于解密判断排除（加密记录的外层类型恒为 23）
                if (outerType == ContentChangeCipherSpec)
                {
                    Collections::List<Byte> ignored;
                    ignored.Resize(length);
                    if (length > 0 && !ReadExactly(ignored.Data(), length))
                    {
                        return false;
                    }
                    continue;
                }

                Collections::List<Byte> fragment;
                fragment.Resize(length);
                if (length > 0 && !ReadExactly(fragment.Data(), length))
                {
                    return false;
                }

                if (!readKeys.active)
                {
                    // 明文的 ServerHello 阶段只会出现 handshake / CCS / alert
                    if (outerType == ContentChangeCipherSpec)
                    {
                        continue;
                    }
                    if (outerType == ContentAlert)
                    {
                        return HandleAlert(fragment);
                    }
                    innerType = outerType;
                    content = std::move(fragment);
                    return true;
                }

                if (length < TagSize + 1)
                {
                    Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: encrypted record is too short"));
                }
                const SizeType cipherLength = length - TagSize;

                Byte nonce[12];
                BuildNonce(readKeys.iv, readKeys.sequence, nonce);
                Byte tag[TagSize];
                std::memcpy(tag, fragment.Data() + cipherLength, TagSize);

                Collections::List<Byte> plaintext;
                plaintext.Resize(cipherLength);
                ASL::Cryptography::AesGcm gcm(readKeys.key.Data(), 16);
                if (!gcm.Decrypt(fragment.Data(), cipherLength, nonce, header, 5, tag,
                                 plaintext.Data()))
                {
                    Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: record authentication failed"));
                }
                ++readKeys.sequence;

                // 去掉尾部的补零，最后一个非零字节是内层类型
                SizeType end = plaintext.Count();
                while (end > 0 && plaintext[end - 1] == 0)
                {
                    --end;
                }
                if (end == 0)
                {
                    Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: record has no content type"));
                }
                const Byte type = plaintext[end - 1];
                content.Clear();
                for (SizeType i = 0; i + 1 < end; ++i)
                {
                    content.PushBack(plaintext[i]);
                }
                if (type == ContentChangeCipherSpec)
                {
                    continue;   // 兼容模式的哑 CCS
                }
                if (type == ContentAlert)
                {
                    return HandleAlert(content);
                }
                innerType = type;
                return true;
            }
        }

        /// <summary>处理告警：close_notify（description 0）当正常关闭，其余按致命错误抛出</summary>
        /// <param name="payload">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool HandleAlert(const Collections::List<Byte>& payload)
        {
            Int32 description = 0;
            if (payload.Count() >= 2)
            {
                description = static_cast<Int32>(payload[1] & 0xFF);
            }
            if (description == 0)
            {
                peerClosed = true;
                return false;
            }
            Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: peer sent a fatal alert"), description);
        }

        // ---- 握手消息 ------------------------------------------------------
        static Collections::List<Byte> EncodeHandshake(Byte type,
                                                       const Collections::List<Byte>& body)
        {
            Collections::List<Byte> message;
            message.PushBack(type);
            AppendUInt24(message, static_cast<UInt32>(body.Count()));
            AppendBytes(message, body.Data(), body.Count());
            return message;
        }

        /// <summary>发送握手消息并记入 transcript</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SendHandshake(Byte type, const Collections::List<Byte>& body)
        {
            const Collections::List<Byte> message = EncodeHandshake(type, body);
            if (writeKeys.active)
            {
                WriteProtected(ContentHandshake, message.Data(), message.Count());
            }
            else
            {
                WritePlain(ContentHandshake, message.Data(), message.Count());
            }
            AppendBytes(transcript, message.Data(), message.Count());
        }

        /// <summary>读取一条完整的握手消息（不自动写入 transcript）</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ReadHandshake(Byte& type, Collections::List<Byte>& body)
        {
            for (;;)
            {
                while (handshakeBuffer.Count() < 4)
                {
                    Byte innerType = 0;
                    Collections::List<Byte> content;
                    if (!ReadRecord(innerType, content))
                    {
                        return false;
                    }
                    if (innerType == ContentHandshake)
                    {
                        AppendBytes(handshakeBuffer, content.Data(), content.Count());
                    }
                    else if (innerType == ContentApplicationData)
                    {
                        // 握手期间的前 0-RTT 数据不接受
                        Runtime::ThrowHelper::Throw<Tls13Exception>(
                            String("TLS 1.3: unexpected application data during handshake"));
                    }
                }

                const SizeType length = ReadUInt24(handshakeBuffer.Data() + 1);
                const SizeType total = 4 + length;
                while (handshakeBuffer.Count() < total)
                {
                    Byte innerType = 0;
                    Collections::List<Byte> content;
                    if (!ReadRecord(innerType, content))
                    {
                        return false;
                    }
                    if (innerType == ContentHandshake)
                    {
                        AppendBytes(handshakeBuffer, content.Data(), content.Count());
                    }
                    else if (innerType == ContentApplicationData)
                    {
                        Runtime::ThrowHelper::Throw<Tls13Exception>(
                            String("TLS 1.3: unexpected application data during handshake"));
                    }
                }

                type = handshakeBuffer[0];
                body.Clear();
                for (SizeType i = 0; i < length; ++i)
                {
                    body.PushBack(handshakeBuffer[4 + i]);
                }

                // 从缓冲区里移除这条消息
                Collections::List<Byte> rest;
                for (SizeType i = total; i < handshakeBuffer.Count(); ++i)
                {
                    rest.PushBack(handshakeBuffer[i]);
                }
                handshakeBuffer = std::move(rest);
                return true;
            }
        }

        /// <summary>提供 <c>TranscriptHash</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> TranscriptHash() const
        {
            return ASL::Cryptography::Sha256::Compute(
                transcript.IsEmpty() ? nullptr : transcript.Data(), transcript.Count());
        }

        // ---- 密钥调度 ------------------------------------------------------
        void InstallHandshakeKeys(const Collections::List<Byte>& clientSecret,
                                  const Collections::List<Byte>& serverSecret)
        {
            Collections::List<Byte> key;
            Collections::List<Byte> iv;
            ASL::Cryptography::Tls13Schedule::TrafficKeys(serverSecret, 16, key, iv);
            readKeys.key = key;
            readKeys.iv = iv;
            readKeys.sequence = 0;
            readKeys.active = true;

            ASL::Cryptography::Tls13Schedule::TrafficKeys(clientSecret, 16, key, iv);
            writeKeys.key = key;
            writeKeys.iv = iv;
            writeKeys.sequence = 0;
            writeKeys.active = true;
        }

        /// <summary>finished_key = HKDF-Expand-Label(secret, "finished", "", 32)</summary>
        [[nodiscard]] static Collections::List<Byte> FinishedKey(
            const Collections::List<Byte>& trafficSecret)
        {
            return ASL::Cryptography::Tls13Schedule::ExpandLabel(
                trafficSecret, String("finished"), Collections::List<Byte>(), 32);
        }

        [[nodiscard]] static Collections::List<Byte> FinishedVerifyData(
            const Collections::List<Byte>& trafficSecret, const Collections::List<Byte>& hash)
        {
            const Collections::List<Byte> finishedKey = FinishedKey(trafficSecret);
            ASL::Cryptography::Hmac<ASL::Cryptography::Sha256> hmac;
            hmac.Reset(finishedKey.Data(), finishedKey.Count());
            if (!hash.IsEmpty())
            {
                hmac.Update(hash.Data(), hash.Count());
            }
            Byte digest[ASL::Cryptography::Sha256::DigestSize];
            hmac.Final(digest);
            Collections::List<Byte> result;
            for (Byte value : digest)
            {
                result.PushBack(value);
            }
            return result;
        }

        // ---- ClientHello ---------------------------------------------------
        /// <summary>提供 <c>SendClientHello</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="clientKeyShare">其类型与用途由方法签名决定。</param>
        /// <param name="keyShareLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SendClientHello(const Byte* clientKeyShare, SizeType keyShareLength)
        {
            Collections::List<Byte> body;
            AppendUInt16(body, 0x0303);                     // legacy_version = TLS 1.2
            AppendBytes(body, clientRandom, 32);
            body.PushBack(32);                              // legacy_session_id
            AppendBytes(body, legacySessionId, 32);

            AppendUInt16(body, 2);                          // cipher_suites 长度
            AppendUInt16(body, CipherAes128GcmSha256);

            body.PushBack(1);                               // compression_methods
            body.PushBack(0);                               // null

            Collections::List<Byte> extensions;

            // server_name（SNI）
            if (!serverName.IsEmpty())
            {
                Collections::List<Byte> name;
                AppendString(name, serverName);
                Collections::List<Byte> entry;
                entry.PushBack(0);                          // host_name
                AppendUInt16(entry, static_cast<UInt16>(name.Count()));
                AppendBytes(entry, name.Data(), name.Count());

                Collections::List<Byte> data;
                AppendUInt16(data, static_cast<UInt16>(entry.Count()));
                AppendBytes(data, entry.Data(), entry.Count());

                AppendUInt16(extensions, 0x0000);
                AppendUInt16(extensions, static_cast<UInt16>(data.Count()));
                AppendBytes(extensions, data.Data(), data.Count());
            }

            // supported_groups：只要 x25519
            {
                Collections::List<Byte> data;
                AppendUInt16(data, 2);
                AppendUInt16(data, GroupX25519);
                AppendUInt16(extensions, 0x000A);
                AppendUInt16(extensions, static_cast<UInt16>(data.Count()));
                AppendBytes(extensions, data.Data(), data.Count());
            }

            // signature_algorithms：TLS 1.3 只认 rsa_pss_*
            {
                Collections::List<Byte> data;
                AppendUInt16(data, 2);
                AppendUInt16(data, SchemeRsaPssRsaeSha256);
                AppendUInt16(extensions, 0x000D);
                AppendUInt16(extensions, static_cast<UInt16>(data.Count()));
                AppendBytes(extensions, data.Data(), data.Count());
            }

            // supported_versions：0x0304
            {
                Collections::List<Byte> data;
                data.PushBack(2);
                AppendUInt16(data, 0x0304);
                AppendUInt16(extensions, 0x002B);
                AppendUInt16(extensions, static_cast<UInt16>(data.Count()));
                AppendBytes(extensions, data.Data(), data.Count());
            }

            // key_share：一个 x25519 条目
            {
                Collections::List<Byte> shares;
                AppendUInt16(shares, GroupX25519);
                AppendUInt16(shares, static_cast<UInt16>(keyShareLength));
                AppendBytes(shares, clientKeyShare, keyShareLength);

                Collections::List<Byte> data;
                AppendUInt16(data, static_cast<UInt16>(shares.Count()));
                AppendBytes(data, shares.Data(), shares.Count());

                AppendUInt16(extensions, 0x0033);
                AppendUInt16(extensions, static_cast<UInt16>(data.Count()));
                AppendBytes(extensions, data.Data(), data.Count());
            }

            AppendUInt16(body, static_cast<UInt16>(extensions.Count()));
            AppendBytes(body, extensions.Data(), extensions.Count());

            SendHandshake(HandshakeClientHello, body);
        }

        // ---- 证书 ----------------------------------------------------------
        /// <summary>从输入构造或解析出 <c>ParseCertificate</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ParseCertificate(const Collections::List<Byte>& body)
        {
            if (body.Count() < 4)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: truncated Certificate message"));
            }
            const SizeType contextLength = body[0];
            SizeType offset = 1 + contextLength;
            if (offset + 3 > body.Count())
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: malformed Certificate message"));
            }
            const SizeType listLength = ReadUInt24(body.Data() + offset);
            offset += 3;
            if (offset + listLength > body.Count() || listLength < 3)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: malformed certificate list"));
            }

            bool first = true;
            SizeType cursor = offset;
            const SizeType listEnd = offset + listLength;
            while (cursor + 3 <= listEnd)
            {
                const SizeType certLength = ReadUInt24(body.Data() + cursor);
                cursor += 3;
                if (cursor + certLength > listEnd)
                {
                    Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: truncated certificate entry"));
                }
                if (first)
                {
                    serverCertificateDer.Clear();
                    for (SizeType i = 0; i < certLength; ++i)
                    {
                        serverCertificateDer.PushBack(body[cursor + i]);
                    }
                    first = false;
                }
                cursor += certLength;
                if (cursor + 2 > listEnd)
                {
                    break;
                }
                const SizeType extensionLength = ReadUInt16(body.Data() + cursor);
                cursor += 2 + extensionLength;
            }

            if (serverCertificateDer.IsEmpty())
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: server did not send a certificate"));
            }
            serverCertificate =
                ASL::Security::Cryptography::X509Certificates::X509Certificate2::CreateFromDer(
                    serverCertificateDer.Data(), serverCertificateDer.Count());
            if (!serverCertificate.HasRsaPublicKey())
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(
                    String("TLS 1.3: server certificate does not carry an RSA public key "
                           "(ECDSA chains are not supported)"));
            }
        }

        // ---- CertificateVerify ---------------------------------------------
        /// <summary>校验输入是否满足 <c>VerifyCertificateVerify</c> 描述的约束。</summary>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void VerifyCertificateVerify(const Collections::List<Byte>& body)
        {
            if (body.Count() < 4)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: truncated CertificateVerify message"));
            }
            const UInt16 scheme = ReadUInt16(body.Data());
            const SizeType signatureLength = ReadUInt16(body.Data() + 2);
            if (4 + signatureLength > body.Count())
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: truncated CertificateVerify signature"));
            }
            if (scheme != SchemeRsaPssRsaeSha256)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(
                    String("TLS 1.3: unsupported CertificateVerify algorithm "
                           "(only rsa_pss_rsae_sha256 is supported)"));
            }

            // 待签名内容：64 个空格 || "TLS 1.3, server CertificateVerify" || 0x00 || Hash
            Collections::List<Byte> signed_;
            signed_.Resize(64, static_cast<Byte>(0x20));
            const char* context = "TLS 1.3, server CertificateVerify";
            for (SizeType i = 0; context[i] != '\0'; ++i)
            {
                signed_.PushBack(static_cast<Byte>(context[i]));
            }
            signed_.PushBack(0x00);
            const Collections::List<Byte> hash = TranscriptHash();
            AppendBytes(signed_, hash.Data(), hash.Count());

            const Collections::List<Byte> digest =
                ASL::Cryptography::Sha256::Compute(signed_.Data(), signed_.Count());

            const ASL::Cryptography::RsaPublicKey publicKey = serverCertificate.GetRSAPublicKey();
            if (!ASL::Cryptography::RsaPss::VerifyHash(publicKey, digest.Data(), digest.Count(),
                                                       body.Data() + 4, signatureLength, 32))
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(
                    String("TLS 1.3: server CertificateVerify signature is invalid"));
            }
        }

        // ---- Finished ------------------------------------------------------
        void VerifyServerFinished(const Collections::List<Byte>& body,
                                  const Collections::List<Byte>& serverHandshakeSecret)
        {
            const Collections::List<Byte> hash = TranscriptHash();
            const Collections::List<Byte> expected = FinishedVerifyData(serverHandshakeSecret, hash);
            if (body.Count() != expected.Count())
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: malformed Finished message"));
            }
            Byte difference = 0;
            for (SizeType i = 0; i < expected.Count(); ++i)
            {
                difference = static_cast<Byte>(difference | (body[i] ^ expected[i]));
            }
            if (difference != 0)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: server Finished verification failed"));
            }
        }

    public:
        /// <summary>提供 <c>Tls13Client</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="transportStream">其类型与用途由方法签名决定。</param>
        /// <param name="leaveOpenTransport">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Tls13Client(IO::Stream& transportStream, bool leaveOpenTransport = false)
            : transport(transportStream)
            , leaveOpen(leaveOpenTransport)
            , tlsVersionText(String("TLS 1.3"))
        {}

        /// <summary>提供 <c>~Tls13Client</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Tls13Client()
        {
            if (!leaveOpen)
            {
                transport.Flush();
            }
        }

        /// <summary>构造 <c>Tls13Client</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Tls13Client&amp;</c>。</param>
        Tls13Client(const Tls13Client&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Tls13Client& operator=(const Tls13Client&) = delete;

        // ---- 状态查询 ------------------------------------------------------
        /// <summary>判断 <c>IsAuthenticated</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsAuthenticated() const noexcept
        {
            return authenticated;
        }

        /// <summary>提供 <c>NegotiatedTlsVersion</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& NegotiatedTlsVersion() const noexcept
        {
            return tlsVersionText;
        }

        /// <summary>提供 <c>NegotiatedCipherSuite</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt16 NegotiatedCipherSuite() const noexcept
        {
            return cipherSuite;
        }

        /// <summary>提供 <c>ApplicationProtocol</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ApplicationProtocol() const noexcept
        {
            return negotiatedProtocol;
        }

        /// <summary>提供 <c>ServerCertificateDer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& ServerCertificateDer() const noexcept
        {
            return serverCertificateDer;
        }

        [[nodiscard]] const ASL::Security::Cryptography::X509Certificates::X509Certificate2&
        /// <summary>提供 <c>ServerCertificate</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ServerCertificate() const noexcept
        {
            return serverCertificate;
        }

        // ---- 握手 ----------------------------------------------------------
        /// <summary>提供 <c>AuthenticateAsClient</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="targetHost">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AuthenticateAsClient(const String& targetHost)
        {
            if (authenticated)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: this client is already authenticated"));
            }
            serverName = targetHost;

            ASL::Cryptography::SystemRandom::FillBytes(clientRandom, 32);
            ASL::Cryptography::SystemRandom::FillBytes(legacySessionId, 32);

            ASL::Cryptography::X25519KeyExchange keyExchange;
            const Collections::List<Byte>& clientPublic = keyExchange.PublicKey();
            SendClientHello(clientPublic.Data(), clientPublic.Count());

            // ---- ServerHello ----
            Byte type = 0;
            Collections::List<Byte> body;
            if (!ReadHandshake(type, body))
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(
                    String("TLS 1.3: the server closed the connection right after ClientHello "
                           "(usually means no shared cipher suite or signature algorithm; this "
                           "client only supports RSA certificates with rsa_pss_rsae_sha256)"));
            }
            if (type != HandshakeServerHello)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: expected ServerHello"));
            }
            if (body.Count() < 38)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: truncated ServerHello"));
            }

            // 检测 HelloRetryRequest（server_random 是固定常量）
            {
                static const Byte helloRetryRandom[32] = {
                    0xCF, 0x21, 0xAD, 0x74, 0xE5, 0x9A, 0x61, 0x11, 0xBE, 0x1D, 0x8C, 0x02,
                    0x1E, 0x65, 0xB8, 0x91, 0xC2, 0xA2, 0x11, 0x16, 0x7A, 0xBB, 0x8C, 0x5E,
                    0x07, 0x9E, 0x09, 0xE2, 0xC8, 0xA8, 0x33, 0x9C
                };
                Byte difference = 0;
                for (SizeType i = 0; i < 32; ++i)
                {
                    difference = static_cast<Byte>(difference | (body[2 + i] ^ helloRetryRandom[i]));
                }
                if (difference == 0)
                {
                    Runtime::ThrowHelper::Throw<Tls13Exception>(
                        String("TLS 1.3: server sent HelloRetryRequest, which is not supported"));
                }
            }

            const SizeType sessionIdLength = body[34];
            SizeType cursor = 35 + sessionIdLength;
            if (cursor + 3 > body.Count())
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: malformed ServerHello"));
            }
            cipherSuite = ReadUInt16(body.Data() + cursor);
            cursor += 3;   // cipher_suite + compression_method

            if (cipherSuite != CipherAes128GcmSha256)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(
                    String("TLS 1.3: server selected an unsupported cipher suite"));
            }
            if (cursor + 2 > body.Count())
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: ServerHello has no extensions"));
            }
            const SizeType extensionLength = ReadUInt16(body.Data() + cursor);
            cursor += 2;
            if (cursor + extensionLength > body.Count())
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: truncated ServerHello extensions"));
            }

            bool versionOk = false;
            bool haveServerKey = false;
            Collections::List<Byte> serverKeyShare;
            const SizeType extensionEnd = cursor + extensionLength;
            while (cursor + 4 <= extensionEnd)
            {
                const UInt16 extensionType = ReadUInt16(body.Data() + cursor);
                const SizeType dataLength = ReadUInt16(body.Data() + cursor + 2);
                cursor += 4;
                if (cursor + dataLength > extensionEnd)
                {
                    Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: malformed ServerHello extension"));
                }
                if (extensionType == 0x002B && dataLength == 2)
                {
                    versionOk = (ReadUInt16(body.Data() + cursor) == 0x0304);
                }
                else if (extensionType == 0x0033 && dataLength >= 4)
                {
                    const UInt16 group = ReadUInt16(body.Data() + cursor);
                    const SizeType keyLength = ReadUInt16(body.Data() + cursor + 2);
                    if (group != GroupX25519)
                    {
                        Runtime::ThrowHelper::Throw<Tls13Exception>(
                            String("TLS 1.3: server chose an unsupported key share group"));
                    }
                    if (4 + keyLength > dataLength)
                    {
                        Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: truncated server key share"));
                    }
                    serverKeyShare.Clear();
                    for (SizeType i = 0; i < keyLength; ++i)
                    {
                        serverKeyShare.PushBack(body[cursor + 4 + i]);
                    }
                    haveServerKey = true;
                }
                cursor += dataLength;
            }

            if (!versionOk)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: server did not confirm TLS 1.3"));
            }
            if (!haveServerKey || serverKeyShare.Count() != 32)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: server did not provide an x25519 key share"));
            }

            {
                const Collections::List<Byte> message = EncodeHandshake(type, body);
                AppendBytes(transcript, message.Data(), message.Count());
            }

            // ---- ECDHE 共享密钥 ----
            Collections::List<Byte> sharedSecret;
            if (!keyExchange.TryDeriveSharedSecret(serverKeyShare.Data(), serverKeyShare.Count(),
                                                   sharedSecret))
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: server key share produced a zero secret"));
            }

            // ---- 握手密钥 ----
            const Collections::List<Byte> earlySecret =
                ASL::Cryptography::Tls13Schedule::EmptyEarlySecret();
            const Collections::List<Byte> handshakeSecret =
                ASL::Cryptography::Tls13Schedule::HandshakeSecret(earlySecret, sharedSecret);
            const Collections::List<Byte> helloHash = TranscriptHash();
            const Collections::List<Byte> clientHandshakeSecret =
                ASL::Cryptography::Tls13Schedule::DeriveSecret(handshakeSecret,
                                                               String("c hs traffic"), helloHash);
            const Collections::List<Byte> serverHandshakeSecret =
                ASL::Cryptography::Tls13Schedule::DeriveSecret(handshakeSecret,
                                                               String("s hs traffic"), helloHash);
            InstallHandshakeKeys(clientHandshakeSecret, serverHandshakeSecret);

            // ---- EncryptedExtensions ----
            if (!ReadHandshake(type, body) || type != HandshakeEncryptedExtensions)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: expected EncryptedExtensions"));
            }
            {
                // 只解析 ALPN，其余扩展忽略
                if (body.Count() >= 2)
                {
                    const SizeType total = ReadUInt16(body.Data());
                    SizeType offset = 2;
                    const SizeType end = 2 + total;
                    while (offset + 4 <= end && offset + 4 <= body.Count())
                    {
                        const UInt16 extensionType = ReadUInt16(body.Data() + offset);
                        const SizeType dataLength = ReadUInt16(body.Data() + offset + 2);
                        offset += 4;
                        // 协议名长度必须落在扩展数据内：恶意服务器可声明
                        // protocolLength=0xFFFF 而只给 3 字节数据，无此守卫
                        // 下方拷贝循环会越界读 body 之外最多 ~252 字节
                        if (extensionType == 0x0010 && dataLength >= 3 &&
                            offset + dataLength <= body.Count())
                        {
                            const SizeType protocolLength = ReadUInt16(body.Data() + offset + 1);
                            if (protocolLength + 1 <= dataLength)
                            {
                                char protocol[256] = {};
                                const SizeType copyLength =
                                    (protocolLength < 255) ? protocolLength : 255;
                                for (SizeType i = 0; i < copyLength; ++i)
                                {
                                    protocol[i] = static_cast<char>(body[offset + 3 + i]);
                                }
                                negotiatedProtocol = String(protocol, copyLength);
                            }
                        }
                        offset += dataLength;
                    }
                }
            }
            {
                const Collections::List<Byte> message = EncodeHandshake(type, body);
                AppendBytes(transcript, message.Data(), message.Count());
            }

            // ---- Certificate ----
            if (!ReadHandshake(type, body) || type != HandshakeCertificate)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: expected Certificate"));
            }
            ParseCertificate(body);
            {
                const Collections::List<Byte> message = EncodeHandshake(type, body);
                AppendBytes(transcript, message.Data(), message.Count());
            }

            // ---- CertificateVerify ----
            if (!ReadHandshake(type, body) || type != HandshakeCertificateVerify)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: expected CertificateVerify"));
            }
            VerifyCertificateVerify(body);
            {
                const Collections::List<Byte> message = EncodeHandshake(type, body);
                AppendBytes(transcript, message.Data(), message.Count());
            }

            // ---- server Finished ----
            if (!ReadHandshake(type, body) || type != HandshakeFinished)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: expected Finished"));
            }
            VerifyServerFinished(body, serverHandshakeSecret);
            {
                const Collections::List<Byte> message = EncodeHandshake(type, body);
                AppendBytes(transcript, message.Data(), message.Count());
            }

            // 此后服务端的记录都用应用密钥（NewSessionTicket 也是）
            const Collections::List<Byte> afterServerFinishedHash = TranscriptHash();
            const Collections::List<Byte> derivedSecret =
                ASL::Cryptography::Tls13Schedule::DeriveSecret(
                    handshakeSecret, String("derived"),
                    ASL::Cryptography::Tls13Schedule::EmptyTranscriptHash());
            Collections::List<Byte> zeros;
            zeros.Resize(32, static_cast<Byte>(0));
            const Collections::List<Byte> masterSecret =
                ASL::Cryptography::HkdfSha256::Extract(derivedSecret.Data(),
                                                       derivedSecret.Count(),
                                                       zeros.Data(), zeros.Count());
            const Collections::List<Byte> clientAppSecret =
                ASL::Cryptography::Tls13Schedule::DeriveSecret(masterSecret,
                                                               String("c ap traffic"),
                                                               afterServerFinishedHash);
            const Collections::List<Byte> serverAppSecret =
                ASL::Cryptography::Tls13Schedule::DeriveSecret(masterSecret,
                                                               String("s ap traffic"),
                                                               afterServerFinishedHash);

            // ---- client Finished（用客户端握手密钥）----
            const Collections::List<Byte> clientVerifyData =
                FinishedVerifyData(clientHandshakeSecret, TranscriptHash());
            SendHandshake(HandshakeFinished, clientVerifyData);

            // ---- 切换到应用密钥 ----
            {
                Collections::List<Byte> key;
                Collections::List<Byte> iv;
                ASL::Cryptography::Tls13Schedule::TrafficKeys(serverAppSecret, 16, key, iv);
                readKeys.key = key;
                readKeys.iv = iv;
                readKeys.sequence = 0;
                readKeys.active = true;

                ASL::Cryptography::Tls13Schedule::TrafficKeys(clientAppSecret, 16, key, iv);
                writeKeys.key = key;
                writeKeys.iv = iv;
                writeKeys.sequence = 0;
                writeKeys.active = true;
            }

            authenticated = true;
        }

        // ---- 应用数据 ------------------------------------------------------
        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int64 Read(void* buffer, SizeType capacity)
        {
            if (!authenticated)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: handshake has not completed"));
            }
            while (pendingOffset >= pendingAppData.Count())
            {
                pendingAppData.Clear();
                pendingOffset = 0;

                Byte innerType = 0;
                Collections::List<Byte> content;
                if (!ReadRecord(innerType, content))
                {
                    return 0;
                }
                if (innerType == ContentApplicationData)
                {
                    pendingAppData = std::move(content);
                    break;
                }
                else if (innerType == ContentHandshake)
                {
                    // 握手后消息：NewSessionTicket / KeyUpdate。
                    // 递归写法（return Read(...)）在恶意服务器持续发送 NST 时
                    // 会堆栈溢出——改为循环继续取下一个记录。
                    if (!content.IsEmpty())
                    {
                        const Byte messageType = content[0];
                        if (messageType == HandshakeKeyUpdate)
                        {
                            RotateKeys(0x01);   // update_requested
                        }
                        else if (messageType != HandshakeNewSessionTicket)
                        {
                            Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: unexpected post-handshake "
                                                        "message"));
                        }
                    }
                    continue;   // 继续取下一个记录
                }
                else
                {
                    Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: unexpected record type"));
                }
            }

            const SizeType available = pendingAppData.Count() - pendingOffset;
            const SizeType take = available < capacity ? available : capacity;
            Byte* output = static_cast<Byte*>(buffer);
            for (SizeType i = 0; i < take; ++i)
            {
                output[i] = pendingAppData[pendingOffset + i];
            }
            pendingOffset += take;
            return static_cast<Int64>(take);
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(const void* data, SizeType length)
        {
            if (!authenticated)
            {
                Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: handshake has not completed"));
            }
            if (length == 0)
            {
                return;
            }
            const Byte* bytes = static_cast<const Byte*>(data);
            SizeType offset = 0;
            // 单条记录明文上限 2^14
            while (offset < length)
            {
                const SizeType chunk = (length - offset > 16384) ? 16384 : (length - offset);
                WriteProtected(ContentApplicationData, bytes + offset, chunk);
                offset += chunk;
            }
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Flush()
        {
            transport.Flush();
        }

        /// <summary>提供 <c>Shutdown</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Shutdown()
        {
            if (!leaveOpen)
            {
                transport.Flush();
            }
            authenticated = false;
        }

    private:
        /// <summary>KeyUpdate：本客户端不做密钥轮换，但必须明确报错而不是继续用旧密钥</summary>
        [[noreturn]] void RotateKeys(Byte requestUpdate)
        {
            (void)requestUpdate;
            Runtime::ThrowHelper::Throw<Tls13Exception>(String("TLS 1.3: KeyUpdate is not supported by this client"));
        }
    };
}  // namespace ASL::Net::Security
