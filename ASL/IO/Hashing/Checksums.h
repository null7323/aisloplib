#pragma once

// ============================================================================
//  ASL/IO/Hashing/Checksums.h
//  轻量校验和（Adler-32 / Fletcher-16 / Fletcher-32 / BSD sum）
//
//  内容
//  --------------------------------------------------------------------------
//    Adler32      —— zlib / PNG / zlib 流的校验和（模 65521）
//    Fletcher16   —— 模 255 的双和校验，长突发错误检测优于简单加和
//    Fletcher32   —— 以 16 位字为单位、模 65535 的双和校验
//    BsdChecksum  —— BSD sum(1) 的 16 位循环右移加法
//
//  与既有模块的关系
//  --------------------------------------------------------------------------
//  Hashing.h 提供 CRC-32 / CRC-32C / CRC-64 / xxHash 系列，适合"强"校验与
//  分桶；这里的算法更轻，常用于流式格式的尾部校验字段。四者都实现同一套
//  Append / GetCurrentHash / GetHashAndReset / Hash 表面，可以互换使用。
//
//  设计
//  --------------------------------------------------------------------------
//  * Adler32 的 s1/s2 用条件减法代替取模，避免除法的同时保持精确；
//  * Fletcher32 按小端 16 位字处理，奇数长度时残留字节留给下一次 Append，
//    因此分段 Append 与一次性 Append 结果完全一致；
//  * Fletcher16 / Fletcher32 的单次求和周期分别取 21 / 359 字，先累加再取模，
//    既不会溢出也避免了逐字节取模；
//  * Adler32::Combine 可以把"两段数据各自的校验和 + 第二段长度"合并成
//    整段数据的校验和，便于分块并行计算后归并。
//
//  用法
//  --------------------------------------------------------------------------
//      IO::Hashing::Adler32 adler;
//      adler.Append(data, length);
//      UInt32 value = adler.GetCurrentHash();     // 与 zlib 的 adler32() 一致
//
//      UInt32 whole = IO::Hashing::Adler32::Combine(first, second, secondLength);
// ============================================================================

#include "../../Core/Types.h"
#include "NonCryptographicHashAlgorithm.h"

namespace ASL::IO::Hashing
{
    namespace ChecksumImplementation
    {
        /// <summary>Adler-32 的模数（小于 65536 的最大素数）。</summary>
        inline constexpr UInt32 AdlerBase = 65521u;

        /// <summary>Fletcher-16 的模数。</summary>
        inline constexpr UInt32 Fletcher16Base = 255u;

        /// <summary>Fletcher-32 的模数。</summary>
        inline constexpr UInt32 Fletcher32Base = 65535u;

        /// <summary>取模到指定基数的辅助函数。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="base">模数。</param>
        /// <returns>余数。</returns>
        [[nodiscard]] inline UInt32 Modulo(UInt32 value, UInt32 base) noexcept
        {
            return value >= base ? value % base : value;
        }
    }  // namespace ChecksumImplementation

    // ========================================================================
    //  Adler32
    // ========================================================================
    /// <summary>Adler-32 校验和，与 zlib 的 <c>adler32()</c> 结果一致。</summary>
    class Adler32 final : public NonCryptographicHashAlgorithm<Adler32, 4>
    {
    private:
        /// <summary>基类类型别名。</summary>
        using Base = NonCryptographicHashAlgorithm<Adler32, 4>;

        /// <summary>低 16 位累加和（模 65521）。</summary>
        UInt32 sum1;
        /// <summary>高 16 位累加和（模 65521）。</summary>
        UInt32 sum2;

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>构造空校验和（初始值与 zlib 的 adler32(0, ...) 一致）。</summary>
        Adler32() noexcept
            : sum1(1)
            , sum2(0)
        {}

        /// <summary>追加一段数据。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        void Append(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            UInt32 s1 = sum1;
            UInt32 s2 = sum2;
            for (SizeType index = 0; index < length; ++index)
            {
                s1 += bytes[index];
                if (s1 >= ChecksumImplementation::AdlerBase)
                {
                    s1 -= ChecksumImplementation::AdlerBase;
                }
                s2 += s1;
                if (s2 >= ChecksumImplementation::AdlerBase)
                {
                    s2 -= ChecksumImplementation::AdlerBase;
                }
            }
            sum1 = s1;
            sum2 = s2;
        }

        /// <summary>复位到初始状态。</summary>
        void Reset() noexcept
        {
            sum1 = 1;
            sum2 = 0;
        }

        /// <summary>当前校验和（不改变内部状态）。</summary>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] UInt32 GetCurrentHash() const noexcept
        {
            return (sum2 << 16) | sum1;
        }

        /// <summary>取校验和并复位。</summary>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] UInt32 GetHashAndReset() noexcept
        {
            const UInt32 result = GetCurrentHash();
            Reset();
            return result;
        }

        /// <summary>一次性计算。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Hash(const void* data, SizeType length) noexcept
        {
            Adler32 checksum;
            checksum.Append(data, length);
            return checksum.GetCurrentHash();
        }

        /// <summary>把两段数据的校验和合并成拼接后数据的校验和（zlib 的 adler32_combine）。</summary>
        /// <param name="first">前一段的校验和。</param>
        /// <param name="second">后一段的校验和。</param>
        /// <param name="secondLength">后一段的字节数。</param>
        /// <returns>拼接后的校验和。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 first, UInt32 second,
                                            SizeType secondLength) noexcept
        {
            const UInt32 base = ChecksumImplementation::AdlerBase;
            const UInt32 remainder = static_cast<UInt32>(secondLength % base);

            // 拼接后，后一段的 s2 整体前移了 remainder 个"前一段末尾的 s1"
            UInt32 sumA = first & 0xFFFFu;
            UInt32 sumB = (remainder * sumA) % base;

            // 后一段自己的两个和接上来；后一段的 s1 从 1 起算，拼接时要扣掉那个 1
            sumA += (second & 0xFFFFu) + base - 1u;
            sumB += (first >> 16) + (second >> 16) + base - remainder;

            if (sumA >= base)
            {
                sumA -= base;
            }
            if (sumA >= base)
            {
                sumA -= base;
            }
            if (sumB >= base * 2u)
            {
                sumB -= base * 2u;
            }
            if (sumB >= base)
            {
                sumB -= base;
            }
            return (sumB << 16) | sumA;
        }
    };

    // ========================================================================
    //  Fletcher16
    // ========================================================================
    /// <summary>Fletcher-16 校验和（模 255，输出 16 位）。</summary>
    class Fletcher16 final : public NonCryptographicHashAlgorithm<Fletcher16, 2>
    {
    private:
        /// <summary>基类类型别名。</summary>
        using Base = NonCryptographicHashAlgorithm<Fletcher16, 2>;

        /// <summary>第一个累加和。</summary>
        UInt32 sum1;
        /// <summary>第二个累加和。</summary>
        UInt32 sum2;

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>构造空校验和。</summary>
        Fletcher16() noexcept
            : sum1(0)
            , sum2(0)
        {}

        /// <summary>追加一段数据。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        void Append(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            UInt32 s1 = sum1;
            UInt32 s2 = sum2;
            // 21 字节内累积的最大值：s1 <= 21*255 = 5355，s2 <= 21*5355 = 112455，
            // 远小于 32 位上限，可以安全地攒一批再取模，减少除法次数
            for (SizeType index = 0; index < length; ++index)
            {
                s1 += bytes[index];
                s2 += s1;
                if (index % 21u == 20u)
                {
                    s1 %= ChecksumImplementation::Fletcher16Base;
                    s2 %= ChecksumImplementation::Fletcher16Base;
                }
            }
            sum1 = s1 % ChecksumImplementation::Fletcher16Base;
            sum2 = s2 % ChecksumImplementation::Fletcher16Base;
        }

        /// <summary>复位到初始状态。</summary>
        void Reset() noexcept
        {
            sum1 = 0;
            sum2 = 0;
        }

        /// <summary>当前校验和（高字节为 sum2，低字节为 sum1）。</summary>
        /// <returns>16 位校验和。</returns>
        [[nodiscard]] UInt16 GetCurrentHash() const noexcept
        {
            return static_cast<UInt16>((sum2 << 8) | sum1);
        }

        /// <summary>取校验和并复位。</summary>
        /// <returns>16 位校验和。</returns>
        [[nodiscard]] UInt16 GetHashAndReset() noexcept
        {
            const UInt16 result = GetCurrentHash();
            Reset();
            return result;
        }

        /// <summary>一次性计算。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>16 位校验和。</returns>
        [[nodiscard]] static UInt16 Hash(const void* data, SizeType length) noexcept
        {
            Fletcher16 checksum;
            checksum.Append(data, length);
            return checksum.GetCurrentHash();
        }
    };

    // ========================================================================
    //  Fletcher32
    // ========================================================================
    /// <summary>Fletcher-32 校验和（按小端 16 位字累加，模 65535）。</summary>
    class Fletcher32 final : public NonCryptographicHashAlgorithm<Fletcher32, 4>
    {
    private:
        /// <summary>基类类型别名。</summary>
        using Base = NonCryptographicHashAlgorithm<Fletcher32, 4>;

        /// <summary>第一个累加和。</summary>
        UInt32 sum1;
        /// <summary>第二个累加和。</summary>
        UInt32 sum2;
        /// <summary>跨 Append 调用残留的低字节；-1 表示当前处于字边界。</summary>
        Int32 pendingLow;
        /// <summary>当前取模批次内已累加的字数（0..358）。</summary>
        SizeType blockCount;

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>构造空校验和。</summary>
        Fletcher32() noexcept
            : sum1(0)
            , sum2(0)
            , pendingLow(-1)
            , blockCount(0)
        {}

        /// <summary>追加一段数据；奇数字节会在内部暂存，下一次追加自动接上。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        void Append(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            UInt64 s1 = sum1;
            UInt64 s2 = sum2;
            SizeType count = blockCount;
            SizeType index = 0;

            // 359 个字内累积：s1 <= 359*65535，s2 <= 359*s1，用 64 位累加器不会溢出
            auto addWord = [&](UInt32 word) noexcept
            {
                s1 += word;
                s2 += s1;
                if (++count == 359)
                {
                    s1 %= ChecksumImplementation::Fletcher32Base;
                    s2 %= ChecksumImplementation::Fletcher32Base;
                    count = 0;
                }
            };

            if (pendingLow >= 0 && length > 0)
            {
                addWord(static_cast<UInt32>(pendingLow) |
                        (static_cast<UInt32>(bytes[0]) << 8));
                pendingLow = -1;
                index = 1;
            }

            for (; index + 1 < length; index += 2)
            {
                addWord(static_cast<UInt32>(bytes[index]) |
                        (static_cast<UInt32>(bytes[index + 1]) << 8));
            }

            if (index < length)
            {
                pendingLow = bytes[index];
            }

            sum1 = static_cast<UInt32>(s1 % ChecksumImplementation::Fletcher32Base);
            sum2 = static_cast<UInt32>(s2 % ChecksumImplementation::Fletcher32Base);
            blockCount = count;
        }

        /// <summary>复位到初始状态。</summary>
        void Reset() noexcept
        {
            sum1 = 0;
            sum2 = 0;
            pendingLow = -1;
            blockCount = 0;
        }

        /// <summary>当前校验和；存在残留字节时按"低字节 + 零"补成字后计算。</summary>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] UInt32 GetCurrentHash() const noexcept
        {
            UInt32 s1 = sum1;
            UInt32 s2 = sum2;
            if (pendingLow >= 0)
            {
                const UInt32 word = static_cast<UInt32>(pendingLow);
                s1 = (s1 + word) % ChecksumImplementation::Fletcher32Base;
                s2 = (s2 + s1) % ChecksumImplementation::Fletcher32Base;
            }
            return (s2 << 16) | s1;
        }

        /// <summary>取校验和并复位。</summary>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] UInt32 GetHashAndReset() noexcept
        {
            const UInt32 result = GetCurrentHash();
            Reset();
            return result;
        }

        /// <summary>一次性计算。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Hash(const void* data, SizeType length) noexcept
        {
            Fletcher32 checksum;
            checksum.Append(data, length);
            return checksum.GetCurrentHash();
        }
    };

    // ========================================================================
    //  BsdChecksum
    // ========================================================================
    /// <summary>BSD <c>sum</c> 的 16 位校验和（循环右移后相加）。</summary>
    class BsdChecksum final : public NonCryptographicHashAlgorithm<BsdChecksum, 2>
    {
    private:
        /// <summary>基类类型别名。</summary>
        using Base = NonCryptographicHashAlgorithm<BsdChecksum, 2>;

        /// <summary>16 位累加器。</summary>
        UInt32 sum;

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>构造空校验和。</summary>
        BsdChecksum() noexcept
            : sum(0)
        {}

        /// <summary>追加一段数据。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        void Append(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            UInt32 value = sum;
            for (SizeType index = 0; index < length; ++index)
            {
                value = ((value >> 1) | ((value & 1u) << 15)) & 0xFFFFu;
                value = (value + bytes[index]) & 0xFFFFu;
            }
            sum = value;
        }

        /// <summary>复位到初始状态。</summary>
        void Reset() noexcept
        {
            sum = 0;
        }

        /// <summary>当前校验和。</summary>
        /// <returns>16 位校验和。</returns>
        [[nodiscard]] UInt16 GetCurrentHash() const noexcept
        {
            return static_cast<UInt16>(sum);
        }

        /// <summary>取校验和并复位。</summary>
        /// <returns>16 位校验和。</returns>
        [[nodiscard]] UInt16 GetHashAndReset() noexcept
        {
            const UInt16 result = GetCurrentHash();
            Reset();
            return result;
        }

        /// <summary>一次性计算。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>16 位校验和。</returns>
        [[nodiscard]] static UInt16 Hash(const void* data, SizeType length) noexcept
        {
            BsdChecksum checksum;
            checksum.Append(data, length);
            return checksum.GetCurrentHash();
        }
    };
}  // namespace ASL::IO::Hashing
