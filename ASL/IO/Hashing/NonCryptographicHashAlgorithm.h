#pragma once

// ============================================================================
//  ASL/IO/Hashing/NonCryptographicHashAlgorithm.h
//  非加密哈希的统一基类（对应 System.IO.Hashing.NonCryptographicHashAlgorithm）
//
//  设计说明
//  --------------------------------------------------------------------------
//  * .NET 里这是带虚方法的抽象类；本库采用 CRTP 静态多态，保持所有哈希器
//    「值语义、可拷贝、无虚表、可 constexpr 友好」的既有约定，零运行时开销。
//  * 派生类只需提供：
//        void Append(const void*, SizeType) noexcept;
//        void Reset() noexcept;
//        UInt32/UInt64/Hash128 GetCurrentHash() const noexcept;
//    并在 public 段写 using Base::Append; using Base::GetCurrentHash;
//    using Base::GetHashAndReset; 以把基类重载引入作用域。
//  * 字节序：与 .NET 一致，GetCurrentHashBytes / TryGetCurrentHash 写的是
//    **大端**字节序列（XxHash128 为 high64 在前、low64 在后）。
//  * Append(Stream&) 只做同步读取；按约定不提供任何异步族。
// ============================================================================

#include "../../Collections/Span.h"
#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"

#include <array>
#include <cstring>
#include <utility>

namespace ASL::IO::Hashing
{
    /// <summary>128 位哈希值（MSVC 没有 unsigned __int128，故用独立的两个 64 位字表示）</summary>
    struct Hash128
    {
        /// <summary>保存 <c>Low64</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 Low64;
        /// <summary>保存 <c>High64</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 High64;

        /// <summary>提供 <c>Hash128</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        constexpr Hash128() noexcept
            : Low64(0)
            , High64(0)
        {}

        /// <summary>提供 <c>Hash128</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="low64">其类型与用途由方法签名决定。</param>
        /// <param name="high64">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        constexpr Hash128(UInt64 low64, UInt64 high64) noexcept
            : Low64(low64)
            , High64(high64)
        {}

        /// <summary>提供 <c>operator==</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr bool operator==(const Hash128& other) const noexcept
        {
            return Low64 == other.Low64 && High64 == other.High64;
        }

        /// <summary>提供 <c>operator!=</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr bool operator!=(const Hash128& other) const noexcept
        {
            return !(*this == other);
        }
    };

    /// <summary>把 64 位无符号整数写成大端字节序列</summary>
    /// <param name="destination">目标对象或目标缓冲区。</param>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void WriteUInt64BigEndian(Byte* destination, UInt64 value) noexcept
    {
        for (SizeType i = 0; i < 8; ++i)
        {
            destination[i] = static_cast<Byte>(value >> (56 - i * 8));
        }
    }

    /// <summary>把 32 位无符号整数写成大端字节序列</summary>
    /// <param name="destination">目标对象或目标缓冲区。</param>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void WriteUInt32BigEndian(Byte* destination, UInt32 value) noexcept
    {
        for (SizeType i = 0; i < 4; ++i)
        {
            destination[i] = static_cast<Byte>(value >> (24 - i * 8));
        }
    }

    /// <summary>非加密哈希算法公共表面（CRTP，对应 System.IO.Hashing.NonCryptographicHashAlgorithm）</summary>
    /// <typeparam name="Derived">具体哈希器类型。</typeparam>
    /// <typeparam name="HashBytes">哈希值字节数。</typeparam>
    template <typename Derived, SizeType HashBytes>
    class NonCryptographicHashAlgorithm
    {
    public:
        /// <summary>保存 <c>HashLengthInBytes</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType HashLengthInBytes = HashBytes;

        /// <summary>保存 <c>HashBuffer</c> 的状态；类型与取值范围见声明。</summary>
        using HashBuffer = std::array<Byte, HashBytes>;

        /// <summary>提供 <c>Clone</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Derived Clone() const noexcept
        {
            return *static_cast<const Derived*>(this);
        }

        /// <summary>追加一段数据（Span 重载，对应 .NET 的 Append(ReadOnlySpan&lt;byte&gt;)）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Append(Collections::Span<const Byte> data) noexcept
        {
            static_cast<Derived*>(this)->Append(data.Data(), data.Count());
        }

        template <typename TStream>
            /// <summary>函数 <c>requires</c>：按参数完成对应操作。</summary>
            /// <param name="candidate">输入参数 <c>candidate</c>。</param>
            /// <param name="buffer">输入参数 <c>buffer</c>。</param>
            /// <param name="count">输入参数 <c>count</c>。</param>
            /// <returns>操作结果。</returns>
            requires requires(TStream& candidate, Byte* buffer, SizeType count)
            {
                candidate.Read(buffer, count);
            }
        /// <summary>把流读到结尾并追加（同步版本；.NET 的 AppendAsync 不在本库范围内）</summary>
        /// <param name="stream">可读流。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Append(TStream& stream)
        {
            Byte buffer[4096];
            for (;;)
            {
                const auto read = stream.Read(buffer, sizeof(buffer));
                if (read <= 0)
                {
                    break;
                }
                static_cast<Derived*>(this)->Append(buffer, static_cast<SizeType>(read));
            }
        }

        /// <summary>把当前哈希写成大端字节序列（派生类可覆盖以自定义布局）</summary>
        /// <param name="destination">至少 HashLengthInBytes 字节的输出缓冲。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteHashBytes(Byte* destination) const noexcept
        {
            const auto value = static_cast<const Derived*>(this)->GetCurrentHash();
            for (SizeType i = 0; i < HashBytes; ++i)
            {
                destination[i] = static_cast<Byte>(value >> (8 * (HashBytes - 1 - i)));
            }
        }

        /// <summary>取当前哈希的字节表示（不改变内部状态）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] HashBuffer GetCurrentHashBytes() const noexcept
        {
            HashBuffer result{};
            static_cast<const Derived*>(this)->WriteHashBytes(result.data());
            return result;
        }

        /// <summary>把当前哈希写入目标 Span，返回写入字节数</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType GetCurrentHash(Collections::Span<Byte> destination) const
        {
            SizeType written = 0;
            if (!TryGetCurrentHash(destination, written))
            {
                Runtime::ThrowHelpers::ThrowArgument("Destination too short.", "destination");
            }
            return written;
        }

        /// <summary>尝试把当前哈希写入目标 Span（不足时返回 false，不抛异常）</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="bytesWritten">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TryGetCurrentHash(Collections::Span<Byte> destination, SizeType& bytesWritten) const noexcept
        {
            if (destination.Count() < HashBytes)
            {
                bytesWritten = 0;
                return false;
            }
            static_cast<const Derived*>(this)->WriteHashBytes(destination.Data());
            bytesWritten = HashBytes;
            return true;
        }

        /// <summary>取当前哈希的字节表示并复位</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] HashBuffer GetHashAndResetBytes() noexcept
        {
            const HashBuffer result = GetCurrentHashBytes();
            static_cast<Derived*>(this)->Reset();
            return result;
        }

        /// <summary>把当前哈希写入目标 Span 并复位，返回写入字节数</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType GetHashAndReset(Collections::Span<Byte> destination)
        {
            const SizeType written = GetCurrentHash(destination);
            static_cast<Derived*>(this)->Reset();
            return written;
        }

        /// <summary>尝试把当前哈希写入目标 Span 并复位（不足时不复位，返回 false）</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="bytesWritten">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TryGetHashAndReset(Collections::Span<Byte> destination, SizeType& bytesWritten) noexcept
        {
            if (!TryGetCurrentHash(destination, bytesWritten))
            {
                return false;
            }
            static_cast<Derived*>(this)->Reset();
            return true;
        }

        /// <summary>.NET 风格的 32 位数值读取（仅 4 字节哈希可用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 GetCurrentHashAsUInt32() const noexcept
        {
            static_assert(HashBytes == 4, "GetCurrentHashAsUInt32 requires a 4-byte hash.");
            return static_cast<UInt32>(static_cast<const Derived*>(this)->GetCurrentHash());
        }

        /// <summary>.NET 风格的 64 位数值读取（仅 8 字节哈希可用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 GetCurrentHashAsUInt64() const noexcept
        {
            static_assert(HashBytes == 8, "GetCurrentHashAsUInt64 requires an 8-byte hash.");
            return static_cast<UInt64>(static_cast<const Derived*>(this)->GetCurrentHash());
        }

        template <typename... TArgs>
        /// <summary>.NET 风格的一次性计算：HashToUInt32(data, length, ...)</summary>
        /// <param name="args">转发给 Derived::Hash 的参数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 HashToUInt32(TArgs&&... args) noexcept
        {
            static_assert(HashBytes == 4, "HashToUInt32 requires a 4-byte hash.");
            return static_cast<UInt32>(Derived::Hash(std::forward<TArgs>(args)...));
        }

        template <typename... TArgs>
        /// <summary>.NET 风格的一次性计算：HashToUInt64(data, length, ...)</summary>
        /// <param name="args">转发给 Derived::Hash 的参数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 HashToUInt64(TArgs&&... args) noexcept
        {
            static_assert(HashBytes == 8, "HashToUInt64 requires an 8-byte hash.");
            return static_cast<UInt64>(Derived::Hash(std::forward<TArgs>(args)...));
        }
    };
}  // namespace ASL::IO::Hashing
