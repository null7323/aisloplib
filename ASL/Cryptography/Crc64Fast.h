// ============================================================================
//  ASL/Cryptography/Crc64Fast.h
//  CRC-64/XZ 切片八字节表快速路径：64 位余数 + 流式分段更新
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  大文件校验与内容寻址偏爱 64 位 CRC 以降低碰撞概率，CRC-64/XZ（ECMA-182
//  反射多项式 0xC96C5795D7870F42）是常见选择。通用参数化实现每次调用都做
//  位宽与反射分支；本文件固定该多项式并预生成 8×256 个 UInt64 切片表，
//  每 8 字节做八次查表异或，同时提供与流式读取匹配的增量状态接口。
// ============================================================================
#ifndef ASL_CRYPTOGRAPHY_CRC64FAST_H
#define ASL_CRYPTOGRAPHY_CRC64FAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
    /// <summary>CRC-64/XZ 切片表快速实现。</summary>
    class Crc64Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc64Fast() = delete;

        /// <summary>CRC-64/XZ 初始内部状态（全 1）。</summary>
        /// <returns>未取反初始余数。</returns>
        [[nodiscard]] static UInt64 Init() noexcept { return ~0ull; }

        /// <summary>CRC-64/XZ 终点取反。</summary>
        /// <param name="state">Update 返回的内部状态。</param>
        /// <returns>最终校验值。</returns>
        [[nodiscard]] static UInt64 Finalize(UInt64 state) noexcept
        {
            return state ^ ~0ull;
        }

        /// <summary>按 8 字节切片更新 CRC-64/XZ 内部状态。</summary>
        /// <param name="state">当前状态（首次传 Init()）。</param>
        /// <param name="data">字节起点（length 为 0 时可为空）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的内部状态。</returns>
        [[nodiscard]] static UInt64 Update(UInt64 state, const UInt8* data,
                                            SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return state; }
            const UInt64 (*table)[256] = Table();
            SizeType i = 0;
            for (; i + 8 <= length; i += 8)
            {
                UInt64 word = 0;
                for (SizeType k = 0; k < 8; ++k)
                {
                    word |= static_cast<UInt64>(data[i + k]) << (k * 8);
                }
                state ^= word;
                state = table[7][state & 0xFFu] ^
                        table[6][(state >> 8) & 0xFFu] ^
                        table[5][(state >> 16) & 0xFFu] ^
                        table[4][(state >> 24) & 0xFFu] ^
                        table[3][(state >> 32) & 0xFFu] ^
                        table[2][(state >> 40) & 0xFFu] ^
                        table[1][(state >> 48) & 0xFFu] ^
                        table[0][(state >> 56) & 0xFFu];
            }
            for (; i < length; ++i)
            {
                state = (state >> 8) ^ table[0][(state ^ data[i]) & 0xFFu];
            }
            return state;
        }

        /// <summary>计算 CRC-64/XZ 校验值。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>64 位校验值；空输入返回 0。</returns>
        [[nodiscard]] static UInt64 Compute(const UInt8* data,
                                             SizeType length) noexcept
        {
            return Finalize(Update(Init(), data, length));
        }

        /// <summary>计算字符串字节的 CRC-64/XZ 校验值。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>64 位校验值。</returns>
        [[nodiscard]] static UInt64 Compute(StringView text) noexcept
        {
            return Compute(reinterpret_cast<const UInt8*>(text.Data()),
                           text.Length());
        }

    private:
        static const UInt64 (*Table())[256]
        {
            struct Tables
            {
                UInt64 values[8][256];
                Tables()
                {
                    constexpr UInt64 polynomial = 0xC96C5795D7870F42ull;
                    for (UInt64 n = 0; n < 256; ++n)
                    {
                        UInt64 c = n;
                        for (int k = 0; k < 8; ++k)
                        {
                            c = (c & 1ull) != 0 ? (polynomial ^ (c >> 1)) : (c >> 1);
                        }
                        values[0][n] = c;
                    }
                    for (int slice = 1; slice < 8; ++slice)
                    {
                        for (UInt64 n = 0; n < 256; ++n)
                        {
                            const UInt64 previous = values[slice - 1][n];
                            values[slice][n] = (previous >> 8) ^
                                values[0][previous & 0xFFu];
                        }
                    }
                }
            };
            static const Tables tables;
            return tables.values;
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_CRC64FAST_H
