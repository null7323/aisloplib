// ASL/Serialization/ChecksumKernels.h
// CRC32/Adler32/Fletcher 校验内核
#ifndef ASL_SERIALIZATION_CHECKSUMKERNELS_H
#define ASL_SERIALIZATION_CHECKSUMKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>CRC32/Adler32/Fletcher 校验内核工具。</summary>
    class ChecksumKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ChecksumKernels() = delete;
        /// <summary>计算标准 CRC-32（IEEE 802.3，反射多项式 0xEDB88320）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位校验值。</returns>
        [[nodiscard]] static UInt32 Crc32(const UInt8* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= data[i];
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }
        /// <summary>计算 Adler-32 校验值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">初始值，默认 1。</param>
        /// <returns>32 位校验值。</returns>
        [[nodiscard]] static UInt32 Adler32(const UInt8* data, SizeType length, UInt32 seed = 1u) noexcept
        {
            if (data == nullptr) { return seed; }
            UInt32 a = seed & 0xFFFFu;
            UInt32 b = (seed >> 16) & 0xFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                a = (a + data[i]) % 65521u;
                b = (b + a) % 65521u;
            }
            return (b << 16) | a;
        }
        /// <summary>计算 Fletcher-16 校验值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>16 位校验值。</returns>
        [[nodiscard]] static UInt16 Fletcher16(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            UInt32 sum1 = 0, sum2 = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                sum1 = (sum1 + data[i]) % 255u;
                sum2 = (sum2 + sum1) % 255u;
            }
            return static_cast<UInt16>((sum2 << 8) | sum1);
        }
        /// <summary>计算字节累加和（32 位回绕）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>累加和。</returns>
        [[nodiscard]] static UInt32 Sum32(const UInt8* data, SizeType length) noexcept
        {
            UInt32 total = 0;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i) { total += data[i]; }
            return total;
        }
        /// <summary>计算字节异或值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>异或结果。</returns>
        [[nodiscard]] static UInt8 XorBytes(const UInt8* data, SizeType length) noexcept
        {
            UInt8 value = 0;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i) { value = static_cast<UInt8>(value ^ data[i]); }
            return value;
        }

        public:
        /// <summary>xorshift64* 伪随机步进（统计近似，非密码学安全）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>64 位伪随机数。</returns>
        static UInt64 Xorshift64(UInt64& state) noexcept
        {
            UInt64 x = state == 0 ? 0x9E3779B97F4A7C15ull : state;
            x ^= x >> 12;
            x ^= x << 25;
            x ^= x >> 27;
            state = x;
            return x * 0x2545F4914F6CDD1Dull;
        }

        /// <summary>PCG 风格 32 位伪随机步进（线性同余 + 位移输出）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>32 位伪随机数。</returns>
        static UInt32 Pcg32(UInt64& state) noexcept
        {
            state = state * 6364136223846793005ull + 1442695040888963407ull;
            const UInt32 rotated = static_cast<UInt32>(((state >> 18u) ^ state) >> 27u);
            const UInt32 shift = static_cast<UInt32>(state >> 59u);
            return (rotated >> shift) | (rotated << ((32u - shift) & 31u));
        }

        /// <summary>快速 32 位线性同余伪随机步进（低位均匀性较弱）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>32 位伪随机数。</returns>
        static UInt32 Lcg32(UInt32& state) noexcept
        {
            state = state * 1664525u + 1013904223u; return state;
        }

        /// <summary>把 xorshift64* 输出映射到 [0, 1) 区间（精度损失约 2 的 -53 次方）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>近似均匀随机浮点数。</returns>
        static double ApproxUniform01(UInt64& state) noexcept
        {
            return static_cast<double>(Xorshift64(state) >> 11) * (1.0 / 9007199254740992.0);
        }

        /// <summary>取模缩放到 [0, bound)（存在取模偏置，适合非严格均匀场景）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <param name="bound">上界，须大于 0。</param>
        /// <returns>近似均匀的下标。</returns>
        static UInt32 ApproxRandBelow(UInt64& state, UInt32 bound) noexcept
        {
            return bound == 0 ? 0u : static_cast<UInt32>(Xorshift64(state) % bound);
        }

    };
}
#endif  // ASL_SERIALIZATION_CHECKSUMKERNELS_H
