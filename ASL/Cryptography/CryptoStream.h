#pragma once

// ============================================================================
//  ASL/Cryptography/CryptoStream.h
//  流式加解密（对应 System.Security.Cryptography.CryptoStream）
//
//  为什么用 ChaCha20 而不是 CBC
//  --------------------------------------------------------------------------
//  .NET 的 CryptoStream 架在 ICryptoTransform 上，默认 CBC + PKCS#7：必须把
//  整份明文收齐才能补最后一块，读方向也要"预读一块"才知道哪块是尾块，
//  所以很难做成真正的增量流。这里改用 ChaCha20（RFC 8439）的 CTR 式
//  keystream：加解密都是 XOR，长度任意、没有填充、没有尾部块，Read/Write
//  每次处理多少字节都行，且下游写多少就立刻输出多少。
//
//  关键的"跨调用分块"处理
//  --------------------------------------------------------------------------
//  keystream 以 64 字节为一块生成，但调用方可能一次只 Write(7) 或
//  Read(1)。所以这里缓存当前块 + 块内偏移，而不是像 ChaCha20::Process
//  那样每次都从起始 counter 重新生成——后者连续调用两次会得到同一段
//  keystream（nonce 重用，直接破坏机密性）。
//
//  用法
//  --------------------------------------------------------------------------
//      Byte key[32] = {...}, nonce[12] = {...};
//      IO::MemoryStream cipherText;
//      {
//          CryptoStream encryptor(cipherText, CryptoStreamMode::Write, key, nonce);
//          encryptor.Write(plain, plainLength);
//          encryptor.FlushFinalBlock();
//      }
//      cipherText.SetPosition(0);
//      CryptoStream decryptor(cipherText, CryptoStreamMode::Read, key, nonce);
//      char buffer[256];
//      Int64 n = decryptor.Read(buffer, sizeof(buffer));
//
//  * 不接管 inner 的生命周期；inner 必须先定位到密文/明文起点。
//  * 同一个流实例只能读或只能写，且同一 (key, nonce) 绝不能加密两份数据。
//  * 安全提示：ChaCha20 **不提供认证**，密文可被篡改而不被发现。需要抗篡改
//    时请配 HMAC（见 IncrementalHash.h）或直接用 AesGcm。
// ============================================================================

#include "../IO/Stream.h"
#include "Symmetric.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>类型 <c>CryptoStreamMode</c>：职责与用法见下列公开成员。</summary>
    enum class CryptoStreamMode : UInt8
    {
        /// <summary>枚举值 <c>Read</c>。</summary>
        Read = 0,    // 从 inner 读密文，向上游交付明文
        /// <summary>枚举值 <c>Write</c>。</summary>
        Write = 1    // 上游写入明文，向 inner 输出密文
    };

    /// <summary>类型 <c>CryptoStream</c>：职责与用法见下列公开成员。</summary>
    class CryptoStream : public IO::Stream
    {
    private:
        /// <summary>保存 <c>inner</c> 的状态；类型与取值范围见声明。</summary>
        IO::Stream* inner;
        /// <summary>保存 <c>mode</c> 的状态；类型与取值范围见声明。</summary>
        CryptoStreamMode mode;
        ChaCha20 cipher;         // 展开后的 key/nonce 状态，只构造一次
        /// <summary>保存 <c>blockCounter</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 blockCounter;
        Byte keystream[64];
        SizeType keyPosition;       // 64 表示当前块已用尽，需要生成下一块
        /// <summary>保存 <c>finalized</c> 的状态；类型与取值范围见声明。</summary>
        bool finalized;

        /// <summary>
        /// 把 [data, data + length) 与 keystream 异或，并推进块计数与块内偏移。
        /// 读写共用同一份逻辑，所以加解密天然互逆。
        /// </summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Transform(Byte* data, SizeType length) noexcept
        {
            SizeType index = 0;
            while (index < length)
            {
                if (keyPosition == 64)
                {
                    cipher.GenerateKeystreamBlock(blockCounter, keystream);
                    ++blockCounter;
                    keyPosition = 0;
                }

                const SizeType available = 64 - keyPosition;
                const SizeType remaining = length - index;
                const SizeType chunk = (remaining < available) ? remaining : available;
                for (SizeType i = 0; i < chunk; ++i)
                {
                    data[index + i] = static_cast<Byte>(data[index + i] ^ keystream[keyPosition + i]);
                }
                keyPosition += chunk;
                index += chunk;
            }
        }

    public:
        /// <summary>counter 是起始块号（默认 0）；读写两侧必须一致。</summary>
        CryptoStream(IO::Stream& innerStream, CryptoStreamMode streamMode,
                     const Byte streamKey[32], const Byte streamNonce[12],
                     UInt32 counter = 0)
            : inner(&innerStream)
            , mode(streamMode)
            , cipher(streamKey, streamNonce, 0)
            , blockCounter(counter)
            , keyPosition(64)
            , finalized(false)
        {
        }

        /// <summary>构造 <c>CryptoStream</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const CryptoStream&amp;</c>。</param>
        CryptoStream(const CryptoStream&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        CryptoStream& operator=(const CryptoStream&) = delete;

        /// <summary>判断当前对象能否执行 <c>CanRead</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return mode == CryptoStreamMode::Read && !finalized;
        }

        /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return mode == CryptoStreamMode::Write && !finalized;
        }

        /// <summary>判断当前对象能否执行 <c>CanSeek</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return false;   // keystream 位置不可回退，回退会造成 nonce 重用
        }

        /// <summary>提供 <c>Position</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Position() const override
        {
            return -1;
        }

        /// <summary>函数 <c>SetPosition</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  position</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool SetPosition(Int64 /*position*/) override
        {
            return false;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Length() const override
        {
            return -1;
        }

        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) override
        {
            if (mode != CryptoStreamMode::Read || finalized)
            {
                return IO::StreamError;
            }
            if (capacity == 0)
            {
                return IO::StreamEnd;
            }
            const Int64 count = inner->Read(buffer, capacity);
            if (count <= 0)
            {
                return count;
            }
            // 原地异或：不需要把密文先拷到中间缓冲
            Transform(static_cast<Byte*>(buffer), static_cast<SizeType>(count));
            return count;
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            if (mode != CryptoStreamMode::Write || finalized)
            {
                return IO::StreamError;
            }
            if (length == 0)
            {
                return 0;
            }

            const Byte* source = static_cast<const Byte*>(buffer);
            Byte scratch[4096];
            SizeType done = 0;
            while (done < length)
            {
                const SizeType chunk = ((length - done) < sizeof(scratch))
                                       ? (length - done)
                                       : static_cast<SizeType>(sizeof(scratch));
                std::memcpy(scratch, source + done, chunk);
                Transform(scratch, chunk);

                SizeType committed = 0;
                while (committed < chunk)
                {
                    const Int64 written = inner->Write(scratch + committed, chunk - committed);
                    if (written <= 0)
                    {
                        return (done > 0) ? static_cast<Int64>(done) : IO::StreamError;
                    }
                    committed += static_cast<SizeType>(written);
                }
                done += chunk;
            }
            return static_cast<Int64>(done);
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Flush() override
        {
            return inner->Flush();
        }

        /// <summary>
        /// ChaCha20 没有尾部块，这里只是把缓冲刷干净并封口，防止后续再写。
        /// 保留这个名字是为了让 .NET 迁移代码里的 FlushFinalBlock() 直接可用。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool FlushFinalBlock()
        {
            const bool flushed = Flush();
            finalized = true;
            return flushed;
        }

        /// <summary>函数 <c>Seek</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  offset</c>。</param>
        /// <param name="arg2">输入参数 <c>int  origin</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int64 Seek(Int64 /*offset*/, int /*origin*/) override
        {
            return IO::StreamError;
        }
    };
}  // namespace ASL::Cryptography
