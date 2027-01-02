#pragma once

// ============================================================================
//  ASL/Net/Security/SslStream.h
//  TLS 1.2 客户端 / 服务端 —— 对应 System.Net.Security.SslStream
//
//  支持的协议子集
//  --------------------------------------------------------------------------
//  * TLS 1.2（记录层版本 0x0303）
//  * 密码套件：TLS_RSA_WITH_AES_128_GCM_SHA256（0x009C）
//      - 密钥交换：RSA（PKCS#1 v1.5 加密预主密钥）
//      - 记录保护：AES-128-GCM，显式 nonce = 记录序号
//      - PRF：P_SHA256；Finished 校验值 12 字节
//  * 客户端与服务端双向握手（服务端用于本地回环与嵌入式场景）
//
//  不支持（显式说明）
//  --------------------------------------------------------------------------
//  * ECDHE / DHE 密钥交换、会话恢复、客户端证书、ALPN、SNI 扩展
//  * 证书链校验 / 吊销检查（只验证自签名证书的自签名；其余仅解析）
//
//  TLS 1.3 在哪
//  --------------------------------------------------------------------------
//  在同一个目录的 Tls13Client.h：1-RTT 完整握手、X25519 + RSA-PSS 验签、
//  AES-128-GCM 记录层，客户端角色。TLS 1.3 的记录层与密钥调度同本文件
//  不是一套东西，因此没有硬塞进 SslStream 的状态机。
//  * 重协商、压缩、记录层分片（单条记录上限 16KB，超出由上层分片）
//
//  用法
//  --------------------------------------------------------------------------
//      Network::TcpClient client;
//      client.Connect("example.com", 443);
//      Net::Security::SslStream ssl(client.GetStream());
//      ssl.AuthenticateAsClient("example.com");
//      ssl.Write(request.Data(), request.Count());
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Runtime/Exceptions.h"
#include "../../Runtime/Convert.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../../IO/Stream.h"
#include "../../Cryptography/Hash.h"
#include "../../Cryptography/Random.h"
#include "../../Cryptography/Rsa.h"
#include "../../Cryptography/Symmetric.h"
#include "../../Security/Cryptography/X509Certificates.h"

#include <cstring>

namespace ASL::Net::Security
{
    /// <summary>类型 <c>TlsException</c>：职责与用法见下列公开成员。</summary>
    class TlsException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>TlsException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TlsException() noexcept : Runtime::SystemException(String("TLS error")) {}
        /// <summary>提供 <c>TlsException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TlsException(String text) noexcept : Runtime::SystemException(std::move(text)) {}
    };

    namespace Implementation
    {
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendUInt16(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(value & 0xFF));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendUInt24(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(value & 0xFF));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendUInt32(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(value & 0xFF));
        }

        /// <summary>执行 <c>ReadUInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ReadUInt16(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 8) | data[1];
        }

        /// <summary>执行 <c>ReadUInt24</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ReadUInt24(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 16) | (static_cast<UInt32>(data[1]) << 8) |
                   data[2];
        }

        /// <summary>执行 <c>ReadUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | data[3];
        }

        /// <summary>函数 <c>HmacSha256</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline Collections::List<Byte> HmacSha256(const Collections::List<Byte>& key,
                                                                const Collections::List<Byte>& data)
        {
            ASL::Cryptography::Hmac<ASL::Cryptography::Sha256> hmac;
            hmac.Reset(key.Data(), key.Count());
            if (!data.IsEmpty())
            {
                hmac.Update(data.Data(), data.Count());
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

        /// <summary>TLS 1.2 PRF（P_SHA256）</summary>
        [[nodiscard]] inline Collections::List<Byte> Prf(const Collections::List<Byte>& secret,
                                                         const char* label,
                                                         const Collections::List<Byte>& seed,
                                                         SizeType length)
        {
            Collections::List<Byte> labelSeed;
            for (SizeType i = 0; label[i] != '\0'; ++i)
            {
                labelSeed.PushBack(static_cast<Byte>(label[i]));
            }
            for (SizeType i = 0; i < seed.Count(); ++i)
            {
                labelSeed.PushBack(seed[i]);
            }

            Collections::List<Byte> result;
            Collections::List<Byte> blockSeed = HmacSha256(secret, labelSeed);   // A(1)
            while (result.Count() < length)
            {
                Collections::List<Byte> input = blockSeed;
                for (SizeType i = 0; i < labelSeed.Count(); ++i)
                {
                    input.PushBack(labelSeed[i]);
                }
                Collections::List<Byte> block = HmacSha256(secret, input);
                for (SizeType i = 0; i < block.Count() && result.Count() < length; ++i)
                {
                    result.PushBack(block[i]);
                }
                blockSeed = HmacSha256(secret, blockSeed);
            }
            return result;
        }

        /// <summary>执行 <c>Sha256Of</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Collections::List<Byte> Sha256Of(const Collections::List<Byte>& data)
        {
            const Collections::List<Byte> digest = ASL::Cryptography::Sha256::Compute(
                data.IsEmpty() ? nullptr : data.Data(), data.Count());
            return digest;
        }

        /// <summary>执行 <c>RandomBytes</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Collections::List<Byte> RandomBytes(SizeType count)
        {
            Collections::List<Byte> result;
            result.Resize(count, static_cast<Byte>(0));
            ASL::Cryptography::SystemRandom::FillBytes(result.Data(), count);
            return result;
        }
    }  // namespace Implementation

    // ========================================================================
    //  SslStream
    // ========================================================================
    /// <summary>类型 <c>SslStream</c>：职责与用法见下列公开成员。</summary>
    class SslStream
    {
    public:
        /// <summary>提供 <c>SslStream</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="innerStream">其类型与用途由方法签名决定。</param>
        /// <param name="leaveOpen">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SslStream(IO::Stream& innerStream, bool leaveOpen = false)
            : inner(innerStream)
            , leaveOpenStream(leaveOpen)
        {}

        /// <summary>提供 <c>~SslStream</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~SslStream() { Close(); }

        /// <summary>构造 <c>SslStream</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const SslStream&amp;</c>。</param>
        SslStream(const SslStream&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        SslStream& operator=(const SslStream&) = delete;

        // ---- 握手 ----------------------------------------------------------
        /// <summary>提供 <c>AuthenticateAsClient</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="targetHost">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AuthenticateAsClient(const String& targetHost)
        {
            EnsureNotAuthenticated();
            remoteCertificate = ASL::Security::Cryptography::X509Certificates::X509Certificate2();

            clientRandom = Implementation::RandomBytes(32);
            SendClientHello();
            ReceiveServerFlight();

            if (!haveServerRandom || !haveCertificate || !havePublicKey)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Server did not send a usable RSA certificate."));
            }
            VerifyRemoteCertificate(targetHost);

            // 预主密钥：版本号 + 46 字节随机数
            Collections::List<Byte> premaster;
            premaster.PushBack(0x03);
            premaster.PushBack(0x03);
            const Collections::List<Byte> filler = Implementation::RandomBytes(46);
            for (SizeType i = 0; i < filler.Count(); ++i)
            {
                premaster.PushBack(filler[i]);
            }

            const Collections::List<Byte> encrypted =
                ASL::Cryptography::Rsa::Encrypt(serverPublicKey, premaster.Data(), premaster.Count());

            Collections::List<Byte> clientKeyExchange;
            Implementation::AppendUInt16(clientKeyExchange,
                                         static_cast<UInt32>(encrypted.Count()));
            for (SizeType i = 0; i < encrypted.Count(); ++i)
            {
                clientKeyExchange.PushBack(encrypted[i]);
            }
            SendHandshake(16, clientKeyExchange);

            DeriveKeys(premaster, false);

            SendChangeCipherSpec();
            writeKeys.active = true;
            writeKeys.sequence = 0;

            const Collections::List<Byte> clientVerify = ComputeVerifyData("client finished");
            SendHandshake(20, clientVerify);

            // 服务端 CCS + Finished
            ReadChangeCipherSpec();
            readKeys.active = true;
            readKeys.sequence = 0;

            Byte type = 0;
            Collections::List<Byte> body;
            if (!ReceiveHandshake(type, body) || type != 20)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Expected the server Finished message."));
            }
            // ReceiveHandshake 已把这条 Finished 计入历史，校验时要排除它本身
            const Collections::List<Byte> expected =
                ComputeVerifyData("server finished", 4 + body.Count());
            if (!EqualBytes(body, expected))
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Server Finished verification failed."));
            }

            authenticated = true;
        }

        /// <summary>函数 <c>AuthenticateAsServer</c>：按参数完成对应操作。</summary>
        /// <param name="certificate">输入参数 <c>certificate</c>。</param>
        /// <param name="privateKey">输入参数 <c>privateKey</c>。</param>
        /// <returns>操作结果。</returns>
        void AuthenticateAsServer(
            const ASL::Security::Cryptography::X509Certificates::X509Certificate2& certificate,
            const ASL::Cryptography::RsaPrivateKey& privateKey)
        {
            EnsureNotAuthenticated();
            remoteCertificate = ASL::Security::Cryptography::X509Certificates::X509Certificate2();

            Byte type = 0;
            Collections::List<Byte> body;
            if (!ReceiveHandshake(type, body) || type != 1)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Expected ClientHello."));
            }
            // 解析 ClientHello：version(2) random(32) sessionId
            if (body.Count() < 35)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Malformed ClientHello."));
            }
            clientRandom.Clear();
            for (SizeType i = 2; i < 34; ++i)
            {
                clientRandom.PushBack(body[i]);
            }

            serverRandom = Implementation::RandomBytes(32);

            // ServerHello
            Collections::List<Byte> serverHello;
            Implementation::AppendUInt16(serverHello, 0x0303);
            for (SizeType i = 0; i < serverRandom.Count(); ++i)
            {
                serverHello.PushBack(serverRandom[i]);
            }
            serverHello.PushBack(0);                       // 空 session id
            Implementation::AppendUInt16(serverHello, 0x009C);
            serverHello.PushBack(0);                       // 压缩方法 null
            Implementation::AppendUInt16(serverHello, 0);  // 无扩展
            SendHandshake(2, serverHello);

            // Certificate
            Collections::List<Byte> certificateBody;
            const Collections::List<Byte>& der = certificate.RawData();
            Collections::List<Byte> entry;
            Implementation::AppendUInt24(entry, static_cast<UInt32>(der.Count()));
            for (SizeType i = 0; i < der.Count(); ++i)
            {
                entry.PushBack(der[i]);
            }
            Implementation::AppendUInt24(certificateBody, static_cast<UInt32>(entry.Count()));
            for (SizeType i = 0; i < entry.Count(); ++i)
            {
                certificateBody.PushBack(entry[i]);
            }
            SendHandshake(11, certificateBody);

            // ServerHelloDone
            SendHandshake(14, Collections::List<Byte>());

            // ClientKeyExchange
            if (!ReceiveHandshake(type, body) || type != 16)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Expected ClientKeyExchange."));
            }
            if (body.Count() < 3)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Malformed ClientKeyExchange."));
            }
            const UInt32 encryptedLength = Implementation::ReadUInt16(body.Data());
            if (2 + encryptedLength > body.Count())
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Truncated ClientKeyExchange."));
            }
            Collections::List<Byte> premaster;
            if (!ASL::Cryptography::Rsa::Decrypt(privateKey, body.Data() + 2, encryptedLength,
                                                 premaster))
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Failed to decrypt the premaster secret."));
            }

            DeriveKeys(premaster, true);

            ReadChangeCipherSpec();
            readKeys.active = true;
            readKeys.sequence = 0;

            if (!ReceiveHandshake(type, body) || type != 20)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Expected the client Finished message."));
            }
            const Collections::List<Byte> expectedClient =
                ComputeVerifyData("client finished", 4 + body.Count());
            if (!EqualBytes(body, expectedClient))
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Client Finished verification failed."));
            }

            SendChangeCipherSpec();
            writeKeys.active = true;
            writeKeys.sequence = 0;
            SendHandshake(20, ComputeVerifyData("server finished"));

            authenticated = true;
        }

        // ---- 状态 ----------------------------------------------------------
        /// <summary>判断 <c>IsAuthenticated</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsAuthenticated() const noexcept { return authenticated; }
        /// <summary>判断 <c>IsEncrypted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEncrypted() const noexcept { return writeKeys.active; }

        /// <summary>提供 <c>NegotiatedProtocol</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String NegotiatedProtocol() const
        {
            return authenticated ? String("TLS 1.2") : String();
        }

        /// <summary>提供 <c>NegotiatedCipherSuite</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String NegotiatedCipherSuite() const
        {
            return authenticated ? String("TLS_RSA_WITH_AES_128_GCM_SHA256") : String();
        }

        [[nodiscard]] const ASL::Security::Cryptography::X509Certificates::X509Certificate2&
        /// <summary>提供 <c>RemoteCertificate</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RemoteCertificate() const noexcept
        {
            return remoteCertificate;
        }

        // ---- 应用数据 ------------------------------------------------------
        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int64 Write(const void* buffer, SizeType length)
        {
            if (!authenticated)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("TLS handshake has not completed."));
            }
            const Byte* data = static_cast<const Byte*>(buffer);
            SizeType written = 0;
            while (written < length)
            {
                const SizeType chunk = (length - written) > MaxPlaintext ? MaxPlaintext
                                                                     : (length - written);
                Collections::List<Byte> payload;
                for (SizeType i = 0; i < chunk; ++i)
                {
                    payload.PushBack(data[written + i]);
                }
                WriteRecord(23, payload);
                written += chunk;
            }
            if (!inner.Flush())
            {
                return -1;
            }
            return static_cast<Int64>(length);
        }

        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int64 Read(void* buffer, SizeType capacity)
        {
            if (!authenticated)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("TLS handshake has not completed."));
            }
            if (pendingReadOffset < pendingRead.Count())
            {
                return CopyPending(buffer, capacity);
            }

            Byte* output = static_cast<Byte*>(buffer);
            for (;;)
            {
                Byte type = 0;
                Collections::List<Byte> payload;
                if (!ReadRecord(type, payload))
                {
                    return 0;
                }
                if (type == 23)
                {
                    pendingRead = std::move(payload);
                    pendingReadOffset = 0;
                    return CopyPending(output, capacity);
                }
                if (type == 21)
                {
                    // 告警：close_notify 视为结束
                    if (payload.Count() >= 2 && payload[1] == 0)
                    {
                        return 0;
                    }
                    Runtime::ThrowHelper::Throw<TlsException>(String("Received a fatal TLS alert."));
                }
                // 其它类型（握手）忽略
            }
        }

        /// <summary>执行 <c>ReadAtLeast</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="minimum">其类型与用途由方法签名决定。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SizeType ReadAtLeast(void* buffer, SizeType minimum, SizeType capacity)
        {
            Byte* output = static_cast<Byte*>(buffer);
            SizeType total = 0;
            while (total < minimum && total < capacity)
            {
                const Int64 read = Read(output + total, capacity - total);
                if (read <= 0)
                {
                    break;
                }
                total += static_cast<SizeType>(read);
            }
            return total;
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Flush()
        {
            (void)inner.Flush();
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close()
        {
            if (closed)
            {
                return;
            }
            closed = true;
            authenticated = false;
            if (!leaveOpenStream)
            {
                inner.Flush();
            }
        }

    private:
        /// <summary>保存 <c>MaxPlaintext</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType MaxPlaintext = 16384;
        /// <summary>保存 <c>RecordHeaderSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType RecordHeaderSize = 5;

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

        // ---- 工具 ----------------------------------------------------------
        /// <summary>提供 <c>EnsureNotAuthenticated</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureNotAuthenticated() const
        {
            if (authenticated)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("This SslStream is already authenticated."));
            }
        }

        [[nodiscard]] static bool EqualBytes(const Collections::List<Byte>& left,
                                             const Collections::List<Byte>& right) noexcept
        {
            if (left.Count() != right.Count())
            {
                return false;
            }
            Byte difference = 0;
            for (SizeType i = 0; i < left.Count(); ++i)
            {
                difference = static_cast<Byte>(difference | (left[i] ^ right[i]));
            }
            return difference == 0;
        }

        /// <summary>提供 <c>CopyPending</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int64 CopyPending(void* buffer, SizeType capacity)
        {
            const SizeType available = pendingRead.Count() - pendingReadOffset;
            const SizeType take = available < capacity ? available : capacity;
            Byte* output = static_cast<Byte*>(buffer);
            for (SizeType i = 0; i < take; ++i)
            {
                output[i] = pendingRead[pendingReadOffset + i];
            }
            pendingReadOffset += take;
            if (pendingReadOffset >= pendingRead.Count())
            {
                pendingRead.Clear();
                pendingReadOffset = 0;
            }
            return static_cast<Int64>(take);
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
                const Int64 result = inner.Write(bytes + written, length - written);
                if (result <= 0)
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("Transport write failed."));
                }
                written += static_cast<SizeType>(result);
            }
        }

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
                const Int64 result = inner.Read(bytes + total, length - total);
                if (result <= 0)
                {
                    return false;
                }
                total += static_cast<SizeType>(result);
            }
            return true;
        }

        // ---- 记录层 --------------------------------------------------------
        /// <summary>执行 <c>WriteRecord</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="payload">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteRecord(Byte type, const Collections::List<Byte>& payload)
        {
            Collections::List<Byte> fragment;
            if (writeKeys.active)
            {
                Byte nonce[12];
                std::memcpy(nonce, writeKeys.iv.Data(), 4);
                for (SizeType i = 0; i < 8; ++i)
                {
                    nonce[4 + i] = static_cast<Byte>((writeKeys.sequence >> (56 - i * 8)) & 0xFF);
                }

                Byte additional[13];
                for (SizeType i = 0; i < 8; ++i)
                {
                    additional[i] = static_cast<Byte>((writeKeys.sequence >> (56 - i * 8)) & 0xFF);
                }
                additional[8] = type;
                additional[9] = 0x03;
                additional[10] = 0x03;
                additional[11] = static_cast<Byte>((payload.Count() >> 8) & 0xFF);
                additional[12] = static_cast<Byte>(payload.Count() & 0xFF);

                ASL::Cryptography::AesGcm gcm(writeKeys.key.Data(), 16);
                Collections::List<Byte> ciphertext;
                ciphertext.Resize(payload.Count(), static_cast<Byte>(0));
                Byte tag[16];
                gcm.Encrypt(payload.Data(), payload.Count(), nonce, additional, 13,
                            ciphertext.Data(), tag);

                for (SizeType i = 0; i < 8; ++i)
                {
                    fragment.PushBack(nonce[4 + i]);
                }
                for (SizeType i = 0; i < ciphertext.Count(); ++i)
                {
                    fragment.PushBack(ciphertext[i]);
                }
                for (SizeType i = 0; i < 16; ++i)
                {
                    fragment.PushBack(tag[i]);
                }
                ++writeKeys.sequence;
            }
            else
            {
                fragment = payload;
            }

            Byte header[RecordHeaderSize];
            header[0] = type;
            header[1] = 0x03;
            header[2] = 0x03;
            header[3] = static_cast<Byte>((fragment.Count() >> 8) & 0xFF);
            header[4] = static_cast<Byte>(fragment.Count() & 0xFF);
            WriteAll(header, RecordHeaderSize);
            if (!fragment.IsEmpty())
            {
                WriteAll(fragment.Data(), fragment.Count());
            }
        }

        /// <summary>执行 <c>ReadRecord</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="payload">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ReadRecord(Byte& type, Collections::List<Byte>& payload)
        {
            Byte header[RecordHeaderSize];
            if (!ReadExactly(header, RecordHeaderSize))
            {
                return false;
            }
            type = header[0];
            const SizeType length = (static_cast<SizeType>(header[3]) << 8) | header[4];
            if (length == 0)
            {
                payload.Clear();
                return true;
            }

            Collections::List<Byte> fragment;
            fragment.Resize(length, static_cast<Byte>(0));
            if (!ReadExactly(fragment.Data(), length))
            {
                return false;
            }

            payload.Clear();
            if (!readKeys.active)
            {
                payload = std::move(fragment);
                return true;
            }
            if (length < 8 + 16)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Encrypted record is too short."));
            }
            const SizeType cipherLength = length - 8 - 16;
            Byte nonce[12];
            std::memcpy(nonce, readKeys.iv.Data(), 4);
            for (SizeType i = 0; i < 8; ++i)
            {
                nonce[4 + i] = fragment[i];
            }
            Byte additional[13];
            for (SizeType i = 0; i < 8; ++i)
            {
                additional[i] = static_cast<Byte>((readKeys.sequence >> (56 - i * 8)) & 0xFF);
            }
            additional[8] = type;
            additional[9] = 0x03;
            additional[10] = 0x03;
            additional[11] = static_cast<Byte>((cipherLength >> 8) & 0xFF);
            additional[12] = static_cast<Byte>(cipherLength & 0xFF);

            ASL::Cryptography::AesGcm gcm(readKeys.key.Data(), 16);
            Collections::List<Byte> plaintext;
            plaintext.Resize(cipherLength, static_cast<Byte>(0));
            if (!gcm.Decrypt(fragment.Data() + 8, cipherLength, nonce, additional, 13,
                             fragment.Data() + 8 + cipherLength, plaintext.Data()))
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Record authentication failed."));
            }
            ++readKeys.sequence;
            payload = std::move(plaintext);
            return true;
        }

        // ---- 握手消息 ------------------------------------------------------
        /// <summary>提供 <c>SendHandshake</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SendHandshake(Byte type, const Collections::List<Byte>& body)
        {
            Collections::List<Byte> message;
            message.PushBack(type);
            Implementation::AppendUInt24(message, static_cast<UInt32>(body.Count()));
            for (SizeType i = 0; i < body.Count(); ++i)
            {
                message.PushBack(body[i]);
            }
            for (SizeType i = 0; i < message.Count(); ++i)
            {
                handshakeHistory.PushBack(message[i]);
            }
            WriteRecord(22, message);
        }

        /// <summary>提供 <c>ReceiveHandshake</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ReceiveHandshake(Byte& type, Collections::List<Byte>& body)
        {
            for (;;)
            {
                if (handshakeBuffer.Count() >= 4)
                {
                    const SizeType length = Implementation::ReadUInt24(handshakeBuffer.Data() + 1);
                    if (handshakeBuffer.Count() >= 4 + length)
                    {
                        type = handshakeBuffer[0];
                        body.Clear();
                        for (SizeType i = 0; i < length; ++i)
                        {
                            body.PushBack(handshakeBuffer[4 + i]);
                        }
                        // 从缓冲区移除这条消息
                        for (SizeType i = 0; i < 4 + length; ++i)
                        {
                            handshakeHistory.PushBack(handshakeBuffer[i]);
                        }
                        Collections::List<Byte> remaining;
                        for (SizeType i = 4 + length; i < handshakeBuffer.Count(); ++i)
                        {
                            remaining.PushBack(handshakeBuffer[i]);
                        }
                        handshakeBuffer = std::move(remaining);
                        return true;
                    }
                }

                Byte recordType = 0;
                Collections::List<Byte> payload;
                if (!ReadRecord(recordType, payload))
                {
                    return false;
                }
                if (recordType == 22)
                {
                    for (SizeType i = 0; i < payload.Count(); ++i)
                    {
                        handshakeBuffer.PushBack(payload[i]);
                    }
                    continue;
                }
                if (recordType == 21)
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("TLS alert during handshake."));
                }
                // 其它记录（CCS 等）不应出现在这里
            }
        }

        /// <summary>提供 <c>SendChangeCipherSpec</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SendChangeCipherSpec()
        {
            Collections::List<Byte> payload;
            payload.PushBack(0x01);
            WriteRecord(20, payload);
        }

        /// <summary>执行 <c>ReadChangeCipherSpec</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ReadChangeCipherSpec()
        {
            Byte type = 0;
            Collections::List<Byte> payload;
            for (;;)
            {
                if (!ReadRecord(type, payload))
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("Connection closed before ChangeCipherSpec."));
                }
                if (type == 20)
                {
                    if (payload.Count() != 1 || payload[0] != 0x01)
                    {
                        Runtime::ThrowHelper::Throw<TlsException>(String("Malformed ChangeCipherSpec."));
                    }
                    return;
                }
                if (type == 21)
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("TLS alert before ChangeCipherSpec."));
                }
            }
        }

        // ---- 客户端的服务端飞行 --------------------------------------------
        /// <summary>提供 <c>SendClientHello</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SendClientHello()
        {
            Collections::List<Byte> body;
            Implementation::AppendUInt16(body, 0x0303);
            for (SizeType i = 0; i < clientRandom.Count(); ++i)
            {
                body.PushBack(clientRandom[i]);
            }
            body.PushBack(0);                                  // 空 session id
            Implementation::AppendUInt16(body, 2);             // 套件数量 × 2
            Implementation::AppendUInt16(body, 0x009C);        // TLS_RSA_WITH_AES_128_GCM_SHA256
            body.PushBack(1);                                  // 压缩方法数量
            body.PushBack(0);                                  // null 压缩
            Implementation::AppendUInt16(body, 0);             // 无扩展
            SendHandshake(1, body);
        }

        /// <summary>提供 <c>ReceiveServerFlight</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ReceiveServerFlight()
        {
            for (;;)
            {
                Byte type = 0;
                Collections::List<Byte> body;
                if (!ReceiveHandshake(type, body))
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("Connection closed during handshake."));
                }
                if (type == 2)
                {
                    ParseServerHello(body);
                }
                else if (type == 11)
                {
                    ParseCertificate(body);
                }
                else if (type == 12)
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("Server requested a key exchange this client does not "
                                              "support (only RSA key transport)."));
                }
                else if (type == 14)
                {
                    return;
                }
                else if (type == 13)
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("Server requested a client certificate."));
                }
            }
        }

        /// <summary>从输入构造或解析出 <c>ParseServerHello</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ParseServerHello(const Collections::List<Byte>& body)
        {
            if (body.Count() < 38)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Malformed ServerHello."));
            }
            const UInt32 version = Implementation::ReadUInt16(body.Data());
            if (version != 0x0303)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Server does not support TLS 1.2."));
            }
            serverRandom.Clear();
            for (SizeType i = 2; i < 34; ++i)
            {
                serverRandom.PushBack(body[i]);
            }
            const SizeType sessionIdLength = body[34];
            SizeType cursor = 35 + sessionIdLength;
            if (cursor + 3 > body.Count())
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Truncated ServerHello."));
            }
            const UInt32 cipherSuite = Implementation::ReadUInt16(body.Data() + cursor);
            if (cipherSuite != 0x009C)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Server selected an unsupported cipher suite."));
            }
            haveServerRandom = true;
        }

        /// <summary>从输入构造或解析出 <c>ParseCertificate</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ParseCertificate(const Collections::List<Byte>& body)
        {
            if (body.Count() < 6)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Malformed Certificate message."));
            }
            const SizeType listLength = Implementation::ReadUInt24(body.Data());
            if (3 + listLength > body.Count() || listLength < 3)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Truncated Certificate message."));
            }
            const SizeType certificateLength = Implementation::ReadUInt24(body.Data() + 3);
            if (6 + certificateLength > body.Count())
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Truncated certificate."));
            }
            try
            {
                remoteCertificate =
                    ASL::Security::Cryptography::X509Certificates::X509Certificate2::CreateFromDer(
                        body.Data() + 6, certificateLength);
                if (remoteCertificate.HasRsaPublicKey())
                {
                    serverPublicKey = remoteCertificate.GetRSAPublicKey();
                    havePublicKey = true;
                }
                haveCertificate = true;
            }
            catch (const std::exception& error)
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Failed to parse the server certificate: ") +
                                   String(error.what()));
            }
        }

        /// <summary>校验输入是否满足 <c>VerifyRemoteCertificate</c> 描述的约束。</summary>
        /// <param name="targetHost">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void VerifyRemoteCertificate(const String& targetHost)
        {
            // 没有信任库：自签名证书至少校验自身签名；其余只做解析（不构建链）
            if (remoteCertificate.IsSelfSigned() && !remoteCertificate.Verify())
            {
                Runtime::ThrowHelper::Throw<TlsException>(String("Server certificate signature is invalid."));
            }
            if (targetHost.IsEmpty())
            {
                return;
            }
            const String& subject = remoteCertificate.Subject();
            const String marker = String("CN=") + targetHost;
            if (!subject.Contains(marker))
            {
                // 允许通配符 *.example.com
                const SizeType star = subject.IndexOf(String("CN=*."));
                if (star == InvalidIndex)
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("Certificate name does not match host: ") + targetHost);
                }
                const SizeType dot = targetHost.IndexOf('.');
                if (dot == InvalidIndex)
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("Certificate name does not match host: ") + targetHost);
                }
                const String suffix = targetHost.SubString(dot + 1, targetHost.Length() - dot - 1);
                if (!subject.Contains(suffix))
                {
                    Runtime::ThrowHelper::Throw<TlsException>(String("Certificate name does not match host: ") + targetHost);
                }
            }
        }

        // ---- 密钥派生 ------------------------------------------------------
        /// <summary>提供 <c>DeriveKeys</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="premaster">其类型与用途由方法签名决定。</param>
        /// <param name="serverSide">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DeriveKeys(const Collections::List<Byte>& premaster, bool serverSide)
        {
            Collections::List<Byte> seed;
            for (SizeType i = 0; i < clientRandom.Count(); ++i)
            {
                seed.PushBack(clientRandom[i]);
            }
            for (SizeType i = 0; i < serverRandom.Count(); ++i)
            {
                seed.PushBack(serverRandom[i]);
            }
            masterSecret = Implementation::Prf(premaster, "master secret", seed, 48);

            Collections::List<Byte> expansionSeed;
            for (SizeType i = 0; i < serverRandom.Count(); ++i)
            {
                expansionSeed.PushBack(serverRandom[i]);
            }
            for (SizeType i = 0; i < clientRandom.Count(); ++i)
            {
                expansionSeed.PushBack(clientRandom[i]);
            }
            const Collections::List<Byte> keyBlock = Implementation::Prf(masterSecret, "key expansion",
                                                                         expansionSeed, 40);
            Collections::List<Byte> clientKey;
            Collections::List<Byte> serverKey;
            Collections::List<Byte> clientIv;
            Collections::List<Byte> serverIv;
            for (SizeType i = 0; i < 16; ++i) { clientKey.PushBack(keyBlock[i]); }
            for (SizeType i = 16; i < 32; ++i) { serverKey.PushBack(keyBlock[i]); }
            for (SizeType i = 32; i < 36; ++i) { clientIv.PushBack(keyBlock[i]); }
            for (SizeType i = 36; i < 40; ++i) { serverIv.PushBack(keyBlock[i]); }

            if (serverSide)
            {
                readKeys.key = std::move(clientKey);
                readKeys.iv = std::move(clientIv);
                writeKeys.key = std::move(serverKey);
                writeKeys.iv = std::move(serverIv);
            }
            else
            {
                writeKeys.key = std::move(clientKey);
                writeKeys.iv = std::move(clientIv);
                readKeys.key = std::move(serverKey);
                readKeys.iv = std::move(serverIv);
            }
        }

        /// <summary>Finished 的 verify_data；extraLength 用于剔除刚收到的 Finished 本身</summary>
        [[nodiscard]] Collections::List<Byte> ComputeVerifyData(const char* label,
                                                                 SizeType extraLength = 0) const
        {
            Collections::List<Byte> history;
            const SizeType count = handshakeHistory.Count() > extraLength
                                   ? handshakeHistory.Count() - extraLength
                                   : handshakeHistory.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                history.PushBack(handshakeHistory[i]);
            }
            const Collections::List<Byte> digest = Implementation::Sha256Of(history);
            return Implementation::Prf(masterSecret, label, digest, 12);
        }

        /// <summary>保存 <c>inner</c> 的状态；类型与取值范围见声明。</summary>
        IO::Stream& inner;
        /// <summary>保存 <c>leaveOpenStream</c> 的状态；类型与取值范围见声明。</summary>
        bool leaveOpenStream = false;
        /// <summary>保存 <c>authenticated</c> 的状态；类型与取值范围见声明。</summary>
        bool authenticated = false;
        /// <summary>保存 <c>closed</c> 的状态；类型与取值范围见声明。</summary>
        bool closed = false;

        /// <summary>保存 <c>clientRandom</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> clientRandom;
        /// <summary>保存 <c>serverRandom</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> serverRandom;
        /// <summary>保存 <c>masterSecret</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> masterSecret;
        /// <summary>保存 <c>handshakeHistory</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> handshakeHistory;
        /// <summary>保存 <c>handshakeBuffer</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> handshakeBuffer;
        /// <summary>保存 <c>pendingRead</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> pendingRead;
        /// <summary>保存 <c>pendingReadOffset</c> 的状态；类型与取值范围见声明。</summary>
        SizeType pendingReadOffset = 0;

        /// <summary>保存 <c>readKeys</c> 的状态；类型与取值范围见声明。</summary>
        RecordKeys readKeys;
        /// <summary>保存 <c>writeKeys</c> 的状态；类型与取值范围见声明。</summary>
        RecordKeys writeKeys;

        /// <summary>保存 <c>remoteCertificate</c> 的状态；类型与取值范围见声明。</summary>
        ASL::Security::Cryptography::X509Certificates::X509Certificate2 remoteCertificate;
        /// <summary>保存 <c>serverPublicKey</c> 的状态；类型与取值范围见声明。</summary>
        ASL::Cryptography::RsaPublicKey serverPublicKey;
        /// <summary>保存 <c>haveServerRandom</c> 的状态；类型与取值范围见声明。</summary>
        bool haveServerRandom = false;
        /// <summary>保存 <c>haveCertificate</c> 的状态；类型与取值范围见声明。</summary>
        bool haveCertificate = false;
        /// <summary>保存 <c>havePublicKey</c> 的状态；类型与取值范围见声明。</summary>
        bool havePublicKey = false;
    };

}  // namespace ASL::Net::Security
