#pragma once

// ============================================================================
//  ASL/IO/Hashing/Hashing.h
//  非加密哈希（对应 System.IO.Hashing）
//
//    Crc32     —— CRC-32/ISO-HDLC（以太网、ZIP、PNG 使用的那一个）
//    Crc32C    —— CRC-32C / Castagnoli（见 Crc32C.h）
//    Crc64     —— CRC-64/ECMA-182
//    XxHash32  —— xxHash32，短键与流式校验都很快
//    XxHash64  —— xxHash64
//    XxHash3   —— XXH3-64（见 XxHash3.h，长输入吞吐显著更高）
//    XxHash128 —— XXH3-128（见 XxHash3.h）
//    NonCryptographicHashAlgorithm —— 统一基类（Append / GetCurrentHashBytes /
//                                    TryGetCurrentHash / GetHashAndReset / Clone）
//
//  另见
//  --------------------------------------------------------------------------
//    * Checksums.h —— Adler-32（zlib）/ Fletcher-16 / Fletcher-32 / BSD sum，
//      更轻的流式校验字段，同样实现 Append / GetCurrentHash 表面；
//    * Crc32C.h    —— 硬件加速友好的 CRC-32C；
//    * XxHash3.h   —— XXH3-64 / XXH3-128。
//
//  用法（与 .NET 一致：可增量 Append，最后 GetCurrentHash / GetHashAndReset）
//  --------------------------------------------------------------------------
//      Hashing::XxHash64 hash;
//      hash.Append(data, length);
//      UInt64 value = hash.GetCurrentHash();
//
//      // 一次性计算
//      UInt64 quick = Hashing::XxHash64::Hash(data, length);
//
//  说明
//  --------------------------------------------------------------------------
//  * CRC 用查表法（表在编译期生成），xxHash 按官方参考实现逐字节/逐块处理；
//  * 这些是**校验和**，不是密码学哈希——需要抗碰撞请用 Cryptography/Hash.h；
//  * 所有类型都是值语义、可拷贝，拷贝后继续 Append 互不影响。
// ============================================================================

#include "../../Core/Math.h"
#include "../../Core/Types.h"
#include "NonCryptographicHashAlgorithm.h"

#include <array>
#include <cstring>

namespace ASL::IO::Hashing
{
    namespace Implementation
    {
        /// <summary>按位读取（小端），避免未对齐访问</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ReadUInt32LE(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>执行 <c>ReadUInt64LE</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt64 ReadUInt64LE(const Byte* data) noexcept
        {
            return static_cast<UInt64>(ReadUInt32LE(data)) |
                   (static_cast<UInt64>(ReadUInt32LE(data + 4)) << 32);
        }

        /// <summary>执行 <c>RotateLeft32</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 RotateLeft32(UInt32 value, int bits) noexcept
        {
            return (value << bits) | (value >> (32 - bits));
        }

        /// <summary>执行 <c>RotateLeft64</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt64 RotateLeft64(UInt64 value, int bits) noexcept
        {
            return (value << bits) | (value >> (64 - bits));
        }

        /// <summary>CRC-32 查表（反射多项式 0xEDB88320）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr std::array<UInt32, 256> BuildCrc32Table() noexcept
        {
            std::array<UInt32, 256> table{};
            for (UInt32 i = 0; i < 256; ++i)
            {
                UInt32 value = i;
                for (int bit = 0; bit < 8; ++bit)
                {
                    value = (value & 1u) != 0 ? (value >> 1) ^ 0xEDB88320u : (value >> 1);
                }
                table[i] = value;
            }
            return table;
        }

        /// <summary>CRC-64/ECMA-182 查表（多项式 0x42F0E1EBA9EA3693，MSB 优先）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr std::array<UInt64, 256> BuildCrc64Table() noexcept
        {
            std::array<UInt64, 256> table{};
            for (UInt64 i = 0; i < 256; ++i)
            {
                UInt64 value = i << 56;
                for (int bit = 0; bit < 8; ++bit)
                {
                    value = (value & 0x8000000000000000ull) != 0
                        ? (value << 1) ^ 0x42F0E1EBA9EA3693ull
                        : (value << 1);
                }
                table[i] = value;
            }
            return table;
        }

        /// <summary>保存 <c>Crc32Table</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr std::array<UInt32, 256> Crc32Table = BuildCrc32Table();
        /// <summary>保存 <c>Crc64Table</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr std::array<UInt64, 256> Crc64Table = BuildCrc64Table();
    }  // namespace Implementation

    // ========================================================================
    //  Crc32 —— CRC-32/ISO-HDLC
    // ========================================================================
    /// <summary>类型 <c>Crc32</c>：职责与用法见下列公开成员。</summary>
    class Crc32 final : public NonCryptographicHashAlgorithm<Crc32, 4>
    {
    private:
        /// <summary>保存 <c>Base</c> 的状态；类型与取值范围见声明。</summary>
        using Base = NonCryptographicHashAlgorithm<Crc32, 4>;

        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 state;

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>提供 <c>Crc32</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Crc32() noexcept
            : state(0xFFFFFFFFu)
        {}

        /// <summary>追加一段数据</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Append(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            UInt32 value = state;
            for (SizeType i = 0; i < length; ++i)
            {
                value = (value >> 8) ^ Implementation::Crc32Table[(value ^ bytes[i]) & 0xFFu];
            }
            state = value;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            state = 0xFFFFFFFFu;
        }

        /// <summary>当前校验和（不改变内部状态）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 GetCurrentHash() const noexcept
        {
            return state ^ 0xFFFFFFFFu;
        }

        /// <summary>取校验和并复位，便于复用同一个对象</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 GetHashAndReset() noexcept
        {
            UInt32 result = state ^ 0xFFFFFFFFu;
            Reset();
            return result;
        }

        /// <summary>一次性计算</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 Hash(const void* data, SizeType length) noexcept
        {
            Crc32 hash;
            hash.Append(data, length);
            return hash.GetCurrentHash();
        }
    };

    // ========================================================================
    //  Crc64 —— CRC-64/ECMA-182
    // ========================================================================
    /// <summary>类型 <c>Crc64</c>：职责与用法见下列公开成员。</summary>
    class Crc64 final : public NonCryptographicHashAlgorithm<Crc64, 8>
    {
    private:
        /// <summary>保存 <c>Base</c> 的状态；类型与取值范围见声明。</summary>
        using Base = NonCryptographicHashAlgorithm<Crc64, 8>;

        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 state;

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>提供 <c>Crc64</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Crc64() noexcept
            : state(0)
        {}

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Append(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            UInt64 value = state;
            for (SizeType i = 0; i < length; ++i)
            {
                value = (value << 8) ^ Implementation::Crc64Table[((value >> 56) ^ bytes[i]) & 0xFFu];
            }
            state = value;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            state = 0;
        }

        /// <summary>获取 <c>GetCurrentHash</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt64 GetCurrentHash() const noexcept
        {
            return state;
        }

        /// <summary>获取 <c>GetHashAndReset</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt64 GetHashAndReset() noexcept
        {
            UInt64 result = state;
            Reset();
            return result;
        }

        /// <summary>提供 <c>Hash</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static UInt64 Hash(const void* data, SizeType length) noexcept
        {
            Crc64 hash;
            hash.Append(data, length);
            return hash.GetCurrentHash();
        }
    };

    // ========================================================================
    //  XxHash32
    // ========================================================================
    /// <summary>类型 <c>XxHash32</c>：职责与用法见下列公开成员。</summary>
    class XxHash32 : public NonCryptographicHashAlgorithm<XxHash32, 4>
    {
    private:
        /// <summary>保存 <c>Base</c> 的状态；类型与取值范围见声明。</summary>
        using Base = NonCryptographicHashAlgorithm<XxHash32, 4>;

        /// <summary>保存 <c>Prime1</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 Prime1 = 0x9E3779B1u;
        /// <summary>保存 <c>Prime2</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 Prime2 = 0x85EBCA77u;
        /// <summary>保存 <c>Prime3</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 Prime3 = 0xC2B2AE3Du;
        /// <summary>保存 <c>Prime4</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 Prime4 = 0x27D4EB2Fu;
        /// <summary>保存 <c>Prime5</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 Prime5 = 0x165667B1u;

        /// <summary>未凑满 16 字节的尾部会留到下一次 Append</summary>
        Byte pending[16];
        /// <summary>保存 <c>pendingCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType pendingCount;
        /// <summary>保存 <c>totalLength</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 totalLength;
        /// <summary>保存 <c>accumulator1</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 accumulator1;
        /// <summary>保存 <c>accumulator2</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 accumulator2;
        /// <summary>保存 <c>accumulator3</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 accumulator3;
        /// <summary>保存 <c>accumulator4</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 accumulator4;

        /// <summary>提供 <c>ProcessBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ProcessBlock(const Byte* block) noexcept
        {
            accumulator1 = Implementation::RotateLeft32(
                accumulator1 + Implementation::ReadUInt32LE(block) * Prime2, 13) * Prime1;
            accumulator2 = Implementation::RotateLeft32(
                accumulator2 + Implementation::ReadUInt32LE(block + 4) * Prime2, 13) * Prime1;
            accumulator3 = Implementation::RotateLeft32(
                accumulator3 + Implementation::ReadUInt32LE(block + 8) * Prime2, 13) * Prime1;
            accumulator4 = Implementation::RotateLeft32(
                accumulator4 + Implementation::ReadUInt32LE(block + 12) * Prime2, 13) * Prime1;
        }

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>提供 <c>XxHash32</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XxHash32() noexcept
            : pendingCount(0)
            , totalLength(0)
            , accumulator1(Prime1 + Prime2)
            , accumulator2(Prime2)
            , accumulator3(0)
            , accumulator4(0u - Prime1)
        {}

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Append(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            totalLength += length;

            // 先把上次剩下的尾部补齐
            if (pendingCount > 0)
            {
                SizeType needed = 16 - pendingCount;
                SizeType take = length < needed ? length : needed;
                std::memcpy(pending + pendingCount, bytes, take);
                pendingCount += take;
                bytes += take;
                length -= take;
                if (pendingCount < 16)
                {
                    return;
                }
                ProcessBlock(pending);
                pendingCount = 0;
            }

            while (length >= 16)
            {
                ProcessBlock(bytes);
                bytes += 16;
                length -= 16;
            }

            if (length > 0)
            {
                std::memcpy(pending, bytes, length);
                pendingCount = length;
            }
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            pendingCount = 0;
            totalLength = 0;
            accumulator1 = Prime1 + Prime2;
            accumulator2 = Prime2;
            accumulator3 = 0;
            accumulator4 = 0u - Prime1;
        }

        /// <summary>获取 <c>GetCurrentHash</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt32 GetCurrentHash() const noexcept
        {
            UInt32 result;
            if (totalLength >= 16)
            {
                result = Implementation::RotateLeft32(accumulator1, 1) +
                         Implementation::RotateLeft32(accumulator2, 7) +
                         Implementation::RotateLeft32(accumulator3, 12) +
                         Implementation::RotateLeft32(accumulator4, 18);
            }
            else
            {
                result = accumulator3 + Prime5;
            }
            result += static_cast<UInt32>(totalLength);

            const Byte* tail = pending;
            SizeType remaining = pendingCount;

            while (remaining >= 4)
            {
                result += Implementation::ReadUInt32LE(tail) * Prime3;
                result = Implementation::RotateLeft32(result, 17) * Prime4;
                tail += 4;
                remaining -= 4;
            }
            while (remaining > 0)
            {
                result += (*tail) * Prime5;
                result = Implementation::RotateLeft32(result, 11) * Prime1;
                ++tail;
                --remaining;
            }

            // 雪崩
            result ^= result >> 15;
            result *= Prime2;
            result ^= result >> 13;
            result *= Prime3;
            result ^= result >> 16;
            return result;
        }

        /// <summary>获取 <c>GetHashAndReset</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt32 GetHashAndReset() noexcept
        {
            UInt32 result = GetCurrentHash();
            Reset();
            return result;
        }

        /// <summary>提供 <c>Hash</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static UInt32 Hash(const void* data, SizeType length, UInt32 seed = 0) noexcept
        {
            XxHash32 hash;
            if (seed != 0)
            {
                hash.accumulator1 = seed + Prime1 + Prime2;
                hash.accumulator2 = seed + Prime2;
                hash.accumulator3 = seed;
                hash.accumulator4 = seed - Prime1;
            }
            hash.Append(data, length);
            return hash.GetCurrentHash();
        }
    };

    // ========================================================================
    //  XxHash64
    // ========================================================================
    /// <summary>类型 <c>XxHash64</c>：职责与用法见下列公开成员。</summary>
    class XxHash64 : public NonCryptographicHashAlgorithm<XxHash64, 8>
    {
    private:
        /// <summary>保存 <c>Base</c> 的状态；类型与取值范围见声明。</summary>
        using Base = NonCryptographicHashAlgorithm<XxHash64, 8>;

        /// <summary>保存 <c>Prime1</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt64 Prime1 = 0x9E3779B185EBCA87ull;
        /// <summary>保存 <c>Prime2</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt64 Prime2 = 0xC2B2AE3D27D4EB4Full;
        /// <summary>保存 <c>Prime3</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt64 Prime3 = 0x165667B19E3779F9ull;
        /// <summary>保存 <c>Prime4</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt64 Prime4 = 0x85EBCA77C2B2AE63ull;
        /// <summary>保存 <c>Prime5</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt64 Prime5 = 0x27D4EB2F165667C5ull;

        Byte pending[32];
        /// <summary>保存 <c>pendingCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType pendingCount;
        /// <summary>保存 <c>totalLength</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 totalLength;
        /// <summary>保存 <c>accumulator1</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 accumulator1;
        /// <summary>保存 <c>accumulator2</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 accumulator2;
        /// <summary>保存 <c>accumulator3</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 accumulator3;
        /// <summary>保存 <c>accumulator4</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 accumulator4;

        /// <summary>提供 <c>Round</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="accumulator">其类型与用途由方法签名决定。</param>
        /// <param name="input">输入数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 Round(UInt64 accumulator, UInt64 input) noexcept
        {
            accumulator += input * Prime2;
            accumulator = Implementation::RotateLeft64(accumulator, 31);
            return accumulator * Prime1;
        }

        /// <summary>把另一个对象的内容合并进当前对象；冲突处理见实现。</summary>
        /// <param name="accumulator">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 MergeRound(UInt64 accumulator, UInt64 value) noexcept
        {
            accumulator ^= Round(0, value);
            return accumulator * Prime1 + Prime4;
        }

        /// <summary>提供 <c>ProcessBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ProcessBlock(const Byte* block) noexcept
        {
            accumulator1 = Round(accumulator1, Implementation::ReadUInt64LE(block));
            accumulator2 = Round(accumulator2, Implementation::ReadUInt64LE(block + 8));
            accumulator3 = Round(accumulator3, Implementation::ReadUInt64LE(block + 16));
            accumulator4 = Round(accumulator4, Implementation::ReadUInt64LE(block + 24));
        }

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>提供 <c>XxHash64</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XxHash64() noexcept
            : pendingCount(0)
            , totalLength(0)
            , accumulator1(Prime1 + Prime2)
            , accumulator2(Prime2)
            , accumulator3(0)
            , accumulator4(0ull - Prime1)
        {}

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Append(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            totalLength += length;

            if (pendingCount > 0)
            {
                SizeType needed = 32 - pendingCount;
                SizeType take = length < needed ? length : needed;
                std::memcpy(pending + pendingCount, bytes, take);
                pendingCount += take;
                bytes += take;
                length -= take;
                if (pendingCount < 32)
                {
                    return;
                }
                ProcessBlock(pending);
                pendingCount = 0;
            }

            while (length >= 32)
            {
                ProcessBlock(bytes);
                bytes += 32;
                length -= 32;
            }

            if (length > 0)
            {
                std::memcpy(pending, bytes, length);
                pendingCount = length;
            }
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            pendingCount = 0;
            totalLength = 0;
            accumulator1 = Prime1 + Prime2;
            accumulator2 = Prime2;
            accumulator3 = 0;
            accumulator4 = 0ull - Prime1;
        }

        /// <summary>获取 <c>GetCurrentHash</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt64 GetCurrentHash() const noexcept
        {
            UInt64 result;
            if (totalLength >= 32)
            {
                result = Implementation::RotateLeft64(accumulator1, 1) +
                         Implementation::RotateLeft64(accumulator2, 7) +
                         Implementation::RotateLeft64(accumulator3, 12) +
                         Implementation::RotateLeft64(accumulator4, 18);
                result = MergeRound(result, accumulator1);
                result = MergeRound(result, accumulator2);
                result = MergeRound(result, accumulator3);
                result = MergeRound(result, accumulator4);
            }
            else
            {
                result = accumulator3 + Prime5;
            }
            result += totalLength;

            const Byte* tail = pending;
            SizeType remaining = pendingCount;

            while (remaining >= 8)
            {
                UInt64 value = Round(0, Implementation::ReadUInt64LE(tail));
                result ^= value;
                result = Implementation::RotateLeft64(result, 27) * Prime1 + Prime4;
                tail += 8;
                remaining -= 8;
            }
            if (remaining >= 4)
            {
                result ^= static_cast<UInt64>(Implementation::ReadUInt32LE(tail)) * Prime1;
                result = Implementation::RotateLeft64(result, 23) * Prime2 + Prime3;
                tail += 4;
                remaining -= 4;
            }
            while (remaining > 0)
            {
                result ^= (*tail) * Prime5;
                result = Implementation::RotateLeft64(result, 11) * Prime1;
                ++tail;
                --remaining;
            }

            // 雪崩
            result ^= result >> 33;
            result *= Prime2;
            result ^= result >> 29;
            result *= Prime3;
            result ^= result >> 32;
            return result;
        }

        /// <summary>获取 <c>GetHashAndReset</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt64 GetHashAndReset() noexcept
        {
            UInt64 result = GetCurrentHash();
            Reset();
            return result;
        }

        /// <summary>提供 <c>Hash</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static UInt64 Hash(const void* data, SizeType length, UInt64 seed = 0) noexcept
        {
            XxHash64 hash;
            if (seed != 0)
            {
                hash.accumulator1 = seed + Prime1 + Prime2;
                hash.accumulator2 = seed + Prime2;
                hash.accumulator3 = seed;
                hash.accumulator4 = seed - Prime1;
            }
            hash.Append(data, length);
            return hash.GetCurrentHash();
        }
    };
}  // namespace ASL::IO::Hashing

// 轻量校验和与上面的 CRC / xxHash 同属一个门类，一并暴露给汇总头使用者
#include "Checksums.h"
