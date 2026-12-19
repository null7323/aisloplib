// ============================================================================
//  ASL/Cryptography/Crc32Fast.h
//  CRC-32 / CRC-32C 切片四字节表快速路径：单次 4 字节推进 + 流式状态
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用参数化 Crc::Compute 需要逐参数分支，而 CRC-32（IEEE）与 CRC-32C
//  （Castagnoli）是最常见且反射输入/输出的固定多项式。本文件预生成
//  4×256 项的切片表，每次把 4 字节与当前余数合并后四次查表异或推进，
//  吞吐明显高于逐字节表；同时将状态与初/终异或暴露为标准增量接口。
// ============================================================================
#ifndef ASL_CRYPTOGRAPHY_CRC32FAST_H
#define ASL_CRYPTOGRAPHY_CRC32FAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
    /// <summary>CRC-32（IEEE）与 CRC-32C（Castagnoli）固定多项式快速实现。</summary>
    class Crc32Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc32Fast() = delete;

        /// <summary>CRC-32 初始余数（0xFFFFFFFF）。</summary>
        /// <returns>未取反的初始状态。</returns>
        [[nodiscard]] static UInt32 Init() noexcept { return 0xFFFFFFFFu; }

        /// <summary>CRC-32 终点取反。</summary>
        /// <param name="state">Update 返回的内部状态。</param>
        /// <returns>最终校验值。</returns>
        [[nodiscard]] static UInt32 Finalize(UInt32 state) noexcept
        {
            return state ^ 0xFFFFFFFFu;
        }

        /// <summary>按 4 字节切片更新 CRC-32（IEEE 多项式 0xEDB88320）内部状态。</summary>
        /// <param name="state">当前内部状态（首次传 Init()）。</param>
        /// <param name="data">字节起点（length 为 0 时可为空）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的内部状态。</returns>
        [[nodiscard]] static UInt32 UpdateIso(UInt32 state, const UInt8* data,
                                               SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return state; }
            const UInt32 (*table)[256] = Table(false);
            SizeType i = 0;
            for (; i + 4 <= length; i += 4)
            {
                const UInt32 word = static_cast<UInt32>(data[i]) |
                    (static_cast<UInt32>(data[i + 1]) << 8) |
                    (static_cast<UInt32>(data[i + 2]) << 16) |
                    (static_cast<UInt32>(data[i + 3]) << 24);
                state ^= word;
                state = table[3][state & 0xFFu] ^
                        table[2][(state >> 8) & 0xFFu] ^
                        table[1][(state >> 16) & 0xFFu] ^
                        table[0][(state >> 24) & 0xFFu];
            }
            for (; i < length; ++i)
            {
                state = (state >> 8) ^ table[0][(state ^ data[i]) & 0xFFu];
            }
            return state;
        }

        /// <summary>按 4 字节切片更新 CRC-32C（Castagnoli 多项式 0x82F63B78）。</summary>
        /// <param name="state">当前内部状态（首次传 Init()）。</param>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的内部状态。</returns>
        [[nodiscard]] static UInt32 UpdateCastagnoli(UInt32 state,
                                                      const UInt8* data,
                                                      SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return state; }
            const UInt32 (*table)[256] = Table(true);
            SizeType i = 0;
            for (; i + 4 <= length; i += 4)
            {
                const UInt32 word = static_cast<UInt32>(data[i]) |
                    (static_cast<UInt32>(data[i + 1]) << 8) |
                    (static_cast<UInt32>(data[i + 2]) << 16) |
                    (static_cast<UInt32>(data[i + 3]) << 24);
                state ^= word;
                state = table[3][state & 0xFFu] ^
                        table[2][(state >> 8) & 0xFFu] ^
                        table[1][(state >> 16) & 0xFFu] ^
                        table[0][(state >> 24) & 0xFFu];
            }
            for (; i < length; ++i)
            {
                state = (state >> 8) ^ table[0][(state ^ data[i]) & 0xFFu];
            }
            return state;
        }

        /// <summary>计算 CRC-32（IEEE）校验值。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位校验值；空输入返回 0。</returns>
        [[nodiscard]] static UInt32 ComputeIso(const UInt8* data,
                                                SizeType length) noexcept
        {
            return Finalize(UpdateIso(Init(), data, length));
        }

        /// <summary>计算 CRC-32C（Castagnoli）校验值。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位校验值；空输入返回 0。</returns>
        [[nodiscard]] static UInt32 ComputeCastagnoli(const UInt8* data,
                                                       SizeType length) noexcept
        {
            return Finalize(UpdateCastagnoli(Init(), data, length));
        }

        /// <summary>计算字符串字节的 CRC-32（IEEE）校验值。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>32 位校验值。</returns>
        [[nodiscard]] static UInt32 ComputeIso(StringView text) noexcept
        {
            return ComputeIso(reinterpret_cast<const UInt8*>(text.Data()),
                              text.Length());
        }

    private:
        static const UInt32 (*Table(bool castagnoli))[256]
        {
            struct Tables
            {
                UInt32 iso[4][256];
                UInt32 castagnoli[4][256];
                Tables()
                {
                    Build(iso, 0xEDB88320u);
                    Build(castagnoli, 0x82F63B78u);
                }
                static void Build(UInt32 table[4][256], UInt32 polynomial)
                {
                    for (UInt32 n = 0; n < 256; ++n)
                    {
                        UInt32 c = n;
                        for (int k = 0; k < 8; ++k)
                        {
                            c = (c & 1u) != 0 ? (polynomial ^ (c >> 1)) : (c >> 1);
                        }
                        table[0][n] = c;
                    }
                    for (int slice = 1; slice < 4; ++slice)
                    {
                        for (UInt32 n = 0; n < 256; ++n)
                        {
                            const UInt32 previous = table[slice - 1][n];
                            table[slice][n] = (previous >> 8) ^
                                table[0][previous & 0xFFu];
                        }
                    }
                }
            };
            static const Tables tables;
            return castagnoli ? tables.castagnoli : tables.iso;
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_CRC32FAST_H
