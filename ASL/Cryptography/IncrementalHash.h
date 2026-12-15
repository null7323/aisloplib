#pragma once

// ============================================================================
//  ASL/Cryptography/IncrementalHash.h
//  增量哈希（对应 .NET 的 IncrementalHash）
//
//  解决什么问题
//  --------------------------------------------------------------------------
//  `Sha256::Compute(data, length)` 要求数据一次给全。可真实场景里数据是一段一段
//  来的：读文件的 4KB 块、收网络的包、往缓冲里追加字段。把它们先拼成一大块再
//  哈希，等于白占一倍内存；而直接拿 Sha256 对象用又会让调用方到处写
//  "Update / Final / Reset" 三件套。
//
//  IncrementalHash 把"选哪个算法"推迟到运行期（.NET 里就是这样用的：
//  算法名来自配置或协议协商），同时保持 AppendData / GetHashAndReset 两个动作：
//
//      auto hasher = IncrementalHash::CreateHash(HashAlgorithmName::Sha256);
//      while (read(...)) hasher.AppendData(buffer, count);
//      Collections::List<Byte> digest = hasher.GetHashAndReset();
//
//  实现
//  --------------------------------------------------------------------------
//  两个 Delegate：一个转发 Update，一个取摘要并复位。内部状态用
//  SharedPointer 持有，所以这两个函数对象可以随便拷贝而不共享可变状态之外的东西。
//  单次 AppendData 的额外开销就是一次间接调用——与 .NET 那边的虚函数调用同量级。
//
//  支持的算法：MD5 / SHA-1 / SHA-256 / SHA-512 / SHA3-256 / SHA3-384 /
//  SHA3-512，以及它们各自的 HMAC 形式（对应 .NET 的 CreateHMAC）。
//  SHA-3 的 HMAC 块大小取 sponge rate（HMAC-SHA3 标准做法）。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "Hash.h"
#include "Sha3.h"

#include <functional>
#include <utility>

namespace ASL::Cryptography
{
    /// <summary>
    /// 与 .NET 的 HashAlgorithmName 对应（只列本库实现了的）。
    /// 这是全库唯一的算法名枚举：IncrementalHash / Pbkdf2 / Rfc2898DeriveBytes
    /// 共用，避免同一个语义出现多个不兼容的类型。
    /// </summary>
    enum class HashAlgorithmName : Int32
    {
        /// <summary>枚举值 <c>Md5</c>。</summary>
        Md5 = 0,
        /// <summary>枚举值 <c>Sha1</c>。</summary>
        Sha1 = 1,
        /// <summary>枚举值 <c>Sha256</c>。</summary>
        Sha256 = 2,
        /// <summary>枚举值 <c>Sha512</c>。</summary>
        Sha512 = 3,
        /// <summary>枚举值 <c>Sha3_256</c>。</summary>
        Sha3_256 = 4,
        /// <summary>枚举值 <c>Sha3_384</c>。</summary>
        Sha3_384 = 5,
        /// <summary>枚举值 <c>Sha3_512</c>。</summary>
        Sha3_512 = 6,

        // .NET 风格别名（HashAlgorithmName.SHA256 / .SHA3_256 等），
        // 与库内既有的 CamelCase 命名共存，避免两种写法分裂成两个枚举。
        /// <summary>枚举值 <c>SHA1</c>。</summary>
        SHA1     = Sha1,
        /// <summary>枚举值 <c>SHA256</c>。</summary>
        SHA256   = Sha256,
        /// <summary>枚举值 <c>SHA512</c>。</summary>
        SHA512   = Sha512,
        /// <summary>枚举值 <c>SHA3_256</c>。</summary>
        SHA3_256 = Sha3_256,
        /// <summary>枚举值 <c>SHA3_384</c>。</summary>
        SHA3_384 = Sha3_384,
        /// <summary>枚举值 <c>SHA3_512</c>。</summary>
        SHA3_512 = Sha3_512,
    };

    /// <summary>类型 <c>IncrementalHash</c>：职责与用法见下列公开成员。</summary>
    class IncrementalHash
    {
    public:
        /// <summary>别名 <c>AppendFunction</c>：等价于声明中的目标类型。</summary>
        using AppendFunction = Delegate<void(const void*, SizeType)>;
        /// <summary>别名 <c>FinishFunction</c>：等价于声明中的目标类型。</summary>
        using FinishFunction = Delegate<Collections::List<Byte>()>;

    private:
        /// <summary>保存 <c>append</c> 的状态；类型与取值范围见声明。</summary>
        AppendFunction append;
        /// <summary>保存 <c>finish</c> 的状态；类型与取值范围见声明。</summary>
        FinishFunction finish;
        /// <summary>保存 <c>digestSize</c> 的状态；类型与取值范围见声明。</summary>
        SizeType digestSize = 0;

        template <typename Hasher>
        /// <summary>构造并返回 <c>MakePlain</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static IncrementalHash MakePlain()
        {
            Memory::SharedPointer<Hasher> state = Memory::MakeShared<Hasher>();
            IncrementalHash result;
            result.digestSize = Hasher::DigestSize;
            result.append = [state](const void* data, SizeType length) { state->Update(data, length); };
            result.finish = [state]() {
                Collections::List<Byte> digest;
                digest.Resize(Hasher::DigestSize);
                state->Final(digest.Data());
                state->Reset();
                return digest;
            };
            return result;
        }

        template <typename Hasher>
        /// <summary>构造并返回 <c>MakeHmac</c> 描述的新实例或结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="keyLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static IncrementalHash MakeHmac(const Byte* key, SizeType keyLength)
        {
            // 密钥要**拷一份**：调用方传的缓冲区未必比这个哈希对象活得久，
            // 而取完摘要之后还得用同一把密钥重新初始化
            Memory::SharedPointer<Collections::List<Byte>> keyCopy =
                Memory::MakeShared<Collections::List<Byte>>();
            if (keyLength != 0)
            {
                keyCopy->AddRange(key, keyLength);
            }

            Memory::SharedPointer<Hmac<Hasher>> state = Memory::MakeShared<Hmac<Hasher>>();
            state->Reset(KeyData(*keyCopy), keyCopy->Count());

            IncrementalHash result;
            result.digestSize = Hasher::DigestSize;
            result.append = [state](const void* data, SizeType length) { state->Update(data, length); };
            result.finish = [state, keyCopy]() {
                Collections::List<Byte> digest;
                digest.Resize(Hasher::DigestSize);
                state->Final(digest.Data());
                // Final 之后必须用同一把密钥重新初始化，否则下一次 Append 会接着用
                // 已经"收尾"过的 inner 状态
                state->Reset(KeyData(*keyCopy), keyCopy->Count());
                return digest;
            };
            return result;
        }

        /// <summary>空密钥时给一个非空指针，避免 memcpy(dst, nullptr, 0) 这种未定义行为</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const void* KeyData(const Collections::List<Byte>& key) noexcept
        {
            return key.Count() == 0 ? static_cast<const void*>("") : static_cast<const void*>(key.Data());
        }

    public:
        /// <summary>提供 <c>IncrementalHash</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IncrementalHash() = default;

        /// <summary>构造并返回 <c>CreateHash</c> 描述的新实例或结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static IncrementalHash CreateHash(HashAlgorithmName name)
        {
            switch (name)
            {
            case HashAlgorithmName::Md5:
                return MakePlain<Md5>();
            case HashAlgorithmName::Sha1:
                return MakePlain<Sha1>();
            case HashAlgorithmName::Sha256:
                return MakePlain<Sha256>();
            case HashAlgorithmName::Sha3_256:
                return MakePlain<Sha3_256>();
            case HashAlgorithmName::Sha3_384:
                return MakePlain<Sha3_384>();
            case HashAlgorithmName::Sha3_512:
                return MakePlain<Sha3_512>();
            case HashAlgorithmName::Sha512:
                return MakePlain<Sha512>();
            default:
                return IncrementalHash();
            }
        }

        /// <summary>构造并返回 <c>CreateHmac</c> 描述的新实例或结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="keyLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static IncrementalHash CreateHmac(HashAlgorithmName name, const Byte* key, SizeType keyLength)
        {
            if (key == nullptr && keyLength != 0)
            {
                return IncrementalHash();
            }
            switch (name)
            {
            case HashAlgorithmName::Md5:
                return MakeHmac<Md5>(key, keyLength);
            case HashAlgorithmName::Sha1:
                return MakeHmac<Sha1>(key, keyLength);
            case HashAlgorithmName::Sha256:
                return MakeHmac<Sha256>(key, keyLength);
            case HashAlgorithmName::Sha3_256:
                return MakeHmac<Sha3_256>(key, keyLength);
            case HashAlgorithmName::Sha3_384:
                return MakeHmac<Sha3_384>(key, keyLength);
            case HashAlgorithmName::Sha3_512:
                return MakeHmac<Sha3_512>(key, keyLength);
            case HashAlgorithmName::Sha512:
                return MakeHmac<Sha512>(key, keyLength);
            default:
                return IncrementalHash();
            }
        }

        /// <summary>构造是否成功（传了非法参数时为 false）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return static_cast<bool>(append);
        }

        /// <summary>摘要长度（字节）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType HashSizeInBytes() const noexcept
        {
            return digestSize;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AppendData(const void* data, SizeType length)
        {
            if (append && data != nullptr && length != 0)
            {
                append(data, length);
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AppendData(Collections::Span<const Byte> data)
        {
            AppendData(data.Data(), data.Count());
        }

        /// <summary>取摘要并把状态复位（下一次 Append 从空开始）——与 .NET 语义一致</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> GetHashAndReset()
        {
            if (!finish)
            {
                return Collections::List<Byte>();
            }
            return finish();
        }
    };
}  // namespace ASL::Cryptography
