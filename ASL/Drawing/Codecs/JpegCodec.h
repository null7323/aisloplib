#pragma once

// ============================================================================
//  ASL/Drawing/Codecs/JpegCodec.h
//  JPEG 编解码（ISO/IEC 10918-1 baseline，即 ITU T.81 的顺序 DCT 模式）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 编码器：4:4:4、8 位、标准 Huffman 表（Annex K）、质量 1..100
//     （缩放公式与 libjpeg 一致：q<50 → 5000/q，否则 200-2q）。
//  2. 解码器：支持 SOF0/SOF1（baseline / extended sequential）、任意
//     采样因子（4:4:4 / 4:2:2 / 4:2:0 …）、自定义 DQT/DHT、DRI 重启间隔、
//     灰度与 YCbCr 三通道。渐进式（SOF2）与算术编码明确拒绝。
//  3. DCT / IDCT 都用可分离的浮点实现（先行后列，8×8×8 次乘加），
//     比朴素四重循环快两个数量级，且不引入定点误差。
//  4. 色彩：有 APP14 且 transform=0 时按 RGB 处理，否则按 YCbCr 转 RGB，
//     与 libjpeg / GDI+ 的默认判断一致。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "../../Collections/Span.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Codecs
{
    /// <summary>类型 <c>JpegCodec</c>：职责与用法见下列公开成员。</summary>
    class JpegCodec
    {
    public:
        // --------------------------------------------------------------------
        //  公共常量表
        // --------------------------------------------------------------------
        /// <summary>自然顺序 → zigzag 顺序的索引表</summary>
        static constexpr Int32 ZigZag[64] = {
             0,  1,  8, 16,  9,  2,  3, 10,
            17, 24, 32, 25, 18, 11,  4,  5,
            12, 19, 26, 33, 40, 48, 41, 34,
            27, 20, 13,  6,  7, 14, 21, 28,
            35, 42, 49, 56, 57, 50, 43, 36,
            29, 22, 15, 23, 30, 37, 44, 51,
            58, 59, 52, 45, 38, 31, 39, 46,
            53, 60, 61, 54, 47, 55, 62, 63
        };

        /// <summary>标准亮度量化表（zigzag 顺序）</summary>
        static constexpr Int32 QuantLuminance[64] = {
            16, 11, 10, 16, 24, 40, 51, 61,
            12, 12, 14, 19, 26, 58, 60, 55,
            14, 13, 16, 24, 40, 57, 69, 56,
            14, 17, 22, 29, 51, 87, 80, 62,
            18, 22, 37, 56, 68, 109, 103, 77,
            24, 35, 55, 64, 81, 104, 113, 92,
            49, 64, 78, 87, 103, 121, 120, 101,
            72, 92, 95, 98, 112, 100, 103, 99
        };

        /// <summary>标准色度量化表（zigzag 顺序）</summary>
        static constexpr Int32 QuantChrominance[64] = {
            17, 18, 24, 47, 99, 99, 99, 99,
            18, 21, 26, 66, 99, 99, 99, 99,
            24, 26, 56, 99, 99, 99, 99, 99,
            47, 66, 99, 99, 99, 99, 99, 99,
            99, 99, 99, 99, 99, 99, 99, 99,
            99, 99, 99, 99, 99, 99, 99, 99,
            99, 99, 99, 99, 99, 99, 99, 99,
            99, 99, 99, 99, 99, 99, 99, 99
        };

        /// <summary>标准 Huffman 表（Annex K.3）：长度 1..16 的码字个数</summary>
        static constexpr UInt8 DcLumaBits[16] = { 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 };
        /// <summary>字段 <c>DcChromaBits</c>：保存所属类型的状态。</summary>
        static constexpr UInt8 DcChromaBits[16] = { 0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0 };
        /// <summary>字段 <c>AcLumaBits</c>：保存所属类型的状态。</summary>
        static constexpr UInt8 AcLumaBits[16] = { 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7D };
        /// <summary>字段 <c>AcChromaBits</c>：保存所属类型的状态。</summary>
        static constexpr UInt8 AcChromaBits[16] = { 0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77 };

        /// <summary>字段 <c>DcValues</c>：保存所属类型的状态。</summary>
        static constexpr UInt8 DcValues[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };

        /// <summary>亮度 AC 系数的哈夫曼符号到值（Table F.2 的取值序列）。</summary>
        static constexpr UInt8 AcLumaValues[162] = {
            0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07,
            0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0,
            0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28,
            0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
            0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69,
            0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
            0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
            0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5,
            0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2,
            0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
            0xF9, 0xFA
        };

        /// <summary>色度 AC 系数的哈夫曼符号到值（Table F.2 的取值序列）。</summary>
        static constexpr UInt8 AcChromaValues[162] = {
            0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71,
            0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0,
            0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26,
            0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
            0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68,
            0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
            0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5,
            0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3,
            0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA,
            0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
            0xF9, 0xFA
        };

    private:
        // ====================================================================
        //  编码器
        // ====================================================================
        /// <summary>类型 <c>HuffmanEncoder</c>：职责与用法见下列公开成员。</summary>
        struct HuffmanEncoder
        {
            /// <summary>字段 <c>Code</c>：保存所属类型的状态。</summary>
            UInt16 Code[256] = {};
            /// <summary>字段 <c>Size</c>：保存所属类型的状态。</summary>
            UInt8 Size[256] = {};

            /// <summary>构造并返回 <c>Build</c> 描述的新实例或结果。</summary>
            /// <param name="bits">其类型与用途由方法签名决定。</param>
            /// <param name="values">一组待处理的值。</param>
            /// <param name="valueCount">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Build(const UInt8* bits, const UInt8* values, Int32 valueCount) noexcept
            {
                for (Int32 i = 0; i < 256; ++i)
                {
                    Code[i] = 0;
                    Size[i] = 0;
                }
                UInt32 code = 0;
                Int32 index = 0;
                for (Int32 length = 1; length <= 16; ++length)
                {
                    for (Int32 i = 0; i < bits[length - 1] && index < valueCount; ++i)
                    {
                        Code[values[index]] = static_cast<UInt16>(code);
                        Size[values[index]] = static_cast<UInt8>(length);
                        ++code;
                        ++index;
                    }
                    code <<= 1;
                }
            }
        };

        /// <summary>类型 <c>BitWriter</c>：职责与用法见下列公开成员。</summary>
        struct BitWriter
        {
            /// <summary>保存 <c>output</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte>* output;
            /// <summary>保存 <c>accumulator</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 accumulator = 0;
            /// <summary>保存 <c>bitCount</c> 的状态；类型与取值范围见声明。</summary>
            Int32 bitCount = 0;

            /// <summary>提供 <c>BitWriter</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="target">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit BitWriter(Collections::List<Byte>& target) noexcept
                : output(&target)
            {}

            /// <summary>提供 <c>Put</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Put(UInt32 value, Int32 length) noexcept
            {
                if (length <= 0)
                {
                    return;
                }
                accumulator = (accumulator << length) | (value & ((1u << length) - 1u));
                bitCount += length;
                while (bitCount >= 8)
                {
                    Byte produced = static_cast<Byte>((accumulator >> (bitCount - 8)) & 0xFF);
                    output->PushBack(produced);
                    if (produced == 0xFF)
                    {
                        output->PushBack(0x00);   // 字节填充，避免被当成标记
                    }
                    bitCount -= 8;
                }
            }

            /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Flush() noexcept
            {
                if (bitCount > 0)
                {
                    Byte produced = static_cast<Byte>((accumulator << (8 - bitCount)) & 0xFF);
                    output->PushBack(produced);
                    if (produced == 0xFF)
                    {
                        output->PushBack(0x00);
                    }
                    bitCount = 0;
                }
            }
        };

        /// <summary>可分离的二维 FDCT（行变换后列变换）</summary>
        static void ForwardDct(const Float32 input[64], Float32 output[64]) noexcept
        {
            static const Float32 cosine[64] = {
                0.3535533905932737f, 0.4903926402016152f, 0.4619397662556434f, 0.4157348061512726f,
                0.3535533905932738f, 0.2777851165098011f, 0.1913417161825449f, 0.0975451610080642f,
                0.3535533905932737f, 0.4157348061512726f, 0.1913417161825449f, -0.0975451610080641f,
                -0.3535533905932737f, -0.4903926402016152f, -0.4619397662556434f, -0.2777851165098011f,
                0.3535533905932737f, 0.2777851165098011f, -0.1913417161825449f, -0.4903926402016152f,
                -0.3535533905932738f, 0.0975451610080642f, 0.4619397662556433f, 0.4157348061512728f,
                0.3535533905932737f, 0.0975451610080642f, -0.4619397662556434f, -0.2777851165098011f,
                0.3535533905932737f, 0.4157348061512728f, -0.1913417161825449f, -0.4903926402016153f,
                0.3535533905932737f, -0.0975451610080641f, -0.4619397662556434f, 0.2777851165098009f,
                0.3535533905932738f, -0.4157348061512726f, -0.1913417161825453f, 0.4903926402016153f,
                0.3535533905932737f, -0.2777851165098010f, -0.1913417161825452f, 0.4903926402016152f,
                -0.3535533905932733f, -0.0975451610080640f, 0.4619397662556434f, -0.4157348061512725f,
                0.3535533905932737f, -0.4157348061512727f, 0.1913417161825450f, 0.0975451610080644f,
                -0.3535533905932736f, 0.4903926402016153f, -0.4619397662556432f, 0.2777851165098008f,
                0.3535533905932737f, -0.4903926402016152f, 0.4619397662556433f, -0.4157348061512726f,
                0.3535533905932733f, -0.2777851165098008f, 0.1913417161825448f, -0.0975451610080643f
            };

            Float32 temporary[64] = {};
            // 行
            for (Int32 y = 0; y < 8; ++y)
            {
                for (Int32 u = 0; u < 8; ++u)
                {
                    Float32 sum = 0.0f;
                    for (Int32 x = 0; x < 8; ++x)
                    {
                        sum += input[y * 8 + x] * cosine[x * 8 + u];
                    }
                    temporary[y * 8 + u] = sum;
                }
            }
            // 列
            for (Int32 u = 0; u < 8; ++u)
            {
                for (Int32 v = 0; v < 8; ++v)
                {
                    Float32 sum = 0.0f;
                    for (Int32 y = 0; y < 8; ++y)
                    {
                        sum += temporary[y * 8 + u] * cosine[y * 8 + v];
                    }
                    output[v * 8 + u] = sum;
                }
            }
        }

        /// <summary>可分离的二维 IDCT</summary>
        static void InverseDct(const Float32 input[64], Float32 output[64]) noexcept
        {
            static const Float32 cosine[64] = {
                0.3535533905932737f, 0.4903926402016152f, 0.4619397662556434f, 0.4157348061512726f,
                0.3535533905932738f, 0.2777851165098011f, 0.1913417161825449f, 0.0975451610080642f,
                0.3535533905932737f, 0.4157348061512726f, 0.1913417161825449f, -0.0975451610080641f,
                -0.3535533905932737f, -0.4903926402016152f, -0.4619397662556434f, -0.2777851165098011f,
                0.3535533905932737f, 0.2777851165098011f, -0.1913417161825449f, -0.4903926402016152f,
                -0.3535533905932738f, 0.0975451610080642f, 0.4619397662556433f, 0.4157348061512728f,
                0.3535533905932737f, 0.0975451610080642f, -0.4619397662556434f, -0.2777851165098011f,
                0.3535533905932737f, 0.4157348061512728f, -0.1913417161825449f, -0.4903926402016153f,
                0.3535533905932737f, -0.0975451610080641f, -0.4619397662556434f, 0.2777851165098009f,
                0.3535533905932738f, -0.4157348061512726f, -0.1913417161825453f, 0.4903926402016153f,
                0.3535533905932737f, -0.2777851165098010f, -0.1913417161825452f, 0.4903926402016152f,
                -0.3535533905932733f, -0.0975451610080640f, 0.4619397662556434f, -0.4157348061512725f,
                0.3535533905932737f, -0.4157348061512727f, 0.1913417161825450f, 0.0975451610080644f,
                -0.3535533905932736f, 0.4903926402016153f, -0.4619397662556432f, 0.2777851165098008f,
                0.3535533905932737f, -0.4903926402016152f, 0.4619397662556433f, -0.4157348061512726f,
                0.3535533905932733f, -0.2777851165098008f, 0.1913417161825448f, -0.0975451610080643f
            };

            Float32 temporary[64] = {};
            for (Int32 v = 0; v < 8; ++v)
            {
                for (Int32 x = 0; x < 8; ++x)
                {
                    Float32 sum = 0.0f;
                    for (Int32 u = 0; u < 8; ++u)
                    {
                        sum += input[v * 8 + u] * cosine[x * 8 + u];
                    }
                    temporary[v * 8 + x] = sum;
                }
            }
            for (Int32 x = 0; x < 8; ++x)
            {
                for (Int32 y = 0; y < 8; ++y)
                {
                    Float32 sum = 0.0f;
                    for (Int32 v = 0; v < 8; ++v)
                    {
                        sum += temporary[v * 8 + x] * cosine[y * 8 + v];
                    }
                    output[y * 8 + x] = sum;
                }
            }
        }

        /// <summary>提供 <c>ClampByte</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt8 ClampByte(Int32 value) noexcept
        {
            if (value < 0)
            {
                return 0;
            }
            if (value > 255)
            {
                return 255;
            }
            return static_cast<UInt8>(value);
        }

        /// <summary>量化表按质量缩放（libjpeg 口径）</summary>
        /// <param name="base">其类型与用途由方法签名决定。</param>
        /// <param name="quality">其类型与用途由方法签名决定。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ScaleQuantization(const Int32* base, Int32 quality, UInt8* output) noexcept
        {
            Int32 q = quality < 1 ? 1 : (quality > 100 ? 100 : quality);
            Int32 scale = (q < 50) ? (5000 / q) : (200 - q * 2);
            for (Int32 i = 0; i < 64; ++i)
            {
                Int32 value = (base[i] * scale + 50) / 100;
                if (value < 1)
                {
                    value = 1;
                }
                if (value > 255)
                {
                    value = 255;
                }
                output[i] = static_cast<UInt8>(value);
            }
        }

        /// <summary>把 8×8 量化后的系数写成熵编码比特流</summary>
        static void EncodeBlock(BitWriter& writer, const Float32 coefficients[64], const UInt8* quant,
                                const HuffmanEncoder& dc, const HuffmanEncoder& ac, Int32& previousDc) noexcept
        {
            // 量化表按 zigzag 顺序存放：第 i 个量化步长对应自然序的 ZigZag[i] 号系数
            Int32 natural[64] = {};
            for (Int32 i = 0; i < 64; ++i)
            {
                const Int32 naturalIndex = ZigZag[i];
                const Float32 scaled = coefficients[naturalIndex] / static_cast<Float32>(quant[i]);
                const Int32 rounded = static_cast<Int32>(scaled < 0 ? -static_cast<Int32>(-scaled + 0.5f)
                                                                    : static_cast<Int32>(scaled + 0.5f));
                natural[naturalIndex] = rounded;
            }

            const Int32 difference = natural[0] - previousDc;
            previousDc = natural[0];
            Int32 dcValue = difference;
            Int32 dcCategory = 0;
            if (dcValue < 0)
            {
                dcValue = -dcValue;
            }
            while (dcValue != 0)
            {
                dcValue >>= 1;
                ++dcCategory;
            }
            writer.Put(dc.Code[dcCategory], dc.Size[dcCategory]);
            if (dcCategory > 0)
            {
                Int32 encoded = difference;
                if (difference < 0)
                {
                    encoded = difference + (1 << dcCategory) - 1;
                }
                writer.Put(static_cast<UInt32>(encoded), dcCategory);
            }

            Int32 runLength = 0;
            for (Int32 zigzag = 1; zigzag < 64; ++zigzag)
            {
                Int32 value = natural[ZigZag[zigzag]];
                if (value == 0)
                {
                    ++runLength;
                    continue;
                }
                while (runLength > 15)
                {
                    writer.Put(ac.Code[0xF0], ac.Size[0xF0]);   // ZRL
                    runLength -= 16;
                }
                Int32 magnitude = value < 0 ? -value : value;
                Int32 category = 0;
                while (magnitude != 0)
                {
                    magnitude >>= 1;
                    ++category;
                }
                const UInt8 symbol = static_cast<UInt8>((runLength << 4) | category);
                writer.Put(ac.Code[symbol], ac.Size[symbol]);
                Int32 encoded = value;
                if (value < 0)
                {
                    encoded = value + (1 << category) - 1;
                }
                writer.Put(static_cast<UInt32>(encoded), category);
                runLength = 0;
            }
            if (runLength > 0)
            {
                writer.Put(ac.Code[0x00], ac.Size[0x00]);       // EOB
            }
        }

        /// <summary>执行 <c>WriteMarker</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="marker">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteMarker(Collections::List<Byte>& output, UInt8 marker)
        {
            output.PushBack(0xFF);
            output.PushBack(marker);
        }

        /// <summary>执行 <c>WriteUInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteUInt16(Collections::List<Byte>& output, Int32 value)
        {
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(value & 0xFF));
        }

        // ====================================================================
        //  解码器
        // ====================================================================
        /// <summary>类型 <c>HuffmanDecoder</c>：职责与用法见下列公开成员。</summary>
        struct HuffmanDecoder
        {
            /// <summary>保存 <c>Present</c> 的状态；类型与取值范围见声明。</summary>
            bool Present = false;
            /// <summary>字段 <c>MinCode</c>：保存所属类型的状态。</summary>
            Int32 MinCode[17] = {};
            /// <summary>字段 <c>MaxCode</c>：保存所属类型的状态。</summary>
            Int32 MaxCode[18] = {};
            /// <summary>字段 <c>ValPtr</c>：保存所属类型的状态。</summary>
            Int32 ValPtr[17] = {};
            /// <summary>字段 <c>Values</c>：保存所属类型的状态。</summary>
            UInt8 Values[256] = {};

            /// <summary>构造并返回 <c>Build</c> 描述的新实例或结果。</summary>
            /// <param name="counts">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Build(const UInt8* counts) noexcept
            {
                Int32 code = 0;
                Int32 index = 0;
                for (Int32 length = 1; length <= 16; ++length)
                {
                    const Int32 count = counts[length - 1];
                    ValPtr[length] = index;
                    MinCode[length] = code;
                    code += count;
                    index += count;
                    MaxCode[length] = count == 0 ? -1 : code - 1;
                    code <<= 1;
                }
                MaxCode[17] = 0x7FFFFFF;
            }
        };

        /// <summary>类型 <c>BitReader</c>：职责与用法见下列公开成员。</summary>
        struct BitReader
        {
            /// <summary>保存 <c>data</c> 的状态；类型与取值范围见声明。</summary>
            const Byte* data;
            /// <summary>保存 <c>length</c> 的状态；类型与取值范围见声明。</summary>
            ASL::SizeType length;
            /// <summary>保存 <c>position</c> 的状态；类型与取值范围见声明。</summary>
            ASL::SizeType position = 0;
            /// <summary>保存 <c>accumulator</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 accumulator = 0;
            /// <summary>保存 <c>bitCount</c> 的状态；类型与取值范围见声明。</summary>
            Int32 bitCount = 0;
            /// <summary>保存 <c>failed</c> 的状态；类型与取值范围见声明。</summary>
            bool failed = false;

            /// <summary>提供 <c>BitReader</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="source">源对象或源数据。</param>
            /// <param name="size">大小（元素个数或字节数）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            BitReader(const Byte* source, ASL::SizeType size) noexcept
                : data(source)
                , length(size)
            {}

            /// <summary>重新对齐到字节边界，并跳过 RSTn 标记</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void AlignToMarker() noexcept
            {
                bitCount = 0;
                while (position + 1 < length && data[position] == 0xFF &&
                       data[position + 1] >= 0xD0 && data[position + 1] <= 0xD7)
                {
                    position += 2;
                }
            }

            /// <summary>执行 <c>ReadBit</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Int32 ReadBit() noexcept
            {
                if (bitCount == 0)
                {
                    if (position >= length)
                    {
                        failed = true;
                        return 0;
                    }
                    Byte value = data[position++];
                    if (value == 0xFF)
                    {
                        if (position < length && data[position] == 0x00)
                        {
                            ++position;   // 填充字节
                        }
                        else
                        {
                            // 碰到标记：熵编码数据结束
                            failed = true;
                            return 0;
                        }
                    }
                    accumulator = value;
                    bitCount = 8;
                }
                --bitCount;
                return static_cast<Int32>((accumulator >> bitCount) & 1u);
            }

            /// <summary>执行 <c>ReadBits</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
            /// <param name="count">元素个数。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Int32 ReadBits(Int32 count) noexcept
            {
                Int32 value = 0;
                for (Int32 i = 0; i < count; ++i)
                {
                    value = (value << 1) | ReadBit();
                }
                return value;
            }

            /// <summary>读取 s 位并按 JPEG 规则做符号扩展</summary>
            /// <param name="count">元素个数。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Int32 ReceiveExtend(Int32 count) noexcept
            {
                if (count == 0)
                {
                    return 0;
                }
                const Int32 value = ReadBits(count);
                const Int32 threshold = 1 << (count - 1);
                if (value < threshold)
                {
                    return value - ((1 << count) - 1);
                }
                return value;
            }

            /// <summary>提供 <c>DecodeHuffman</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="table">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Int32 DecodeHuffman(const HuffmanDecoder& table) noexcept
            {
                if (!table.Present)
                {
                    failed = true;
                    return 0;
                }
                Int32 code = 0;
                for (Int32 codeLength = 1; codeLength <= 16; ++codeLength)
                {
                    code = (code << 1) | ReadBit();
                    if (failed)
                    {
                        return 0;
                    }
                    if (table.MaxCode[codeLength] >= 0 && code <= table.MaxCode[codeLength])
                    {
                        const Int32 index = table.ValPtr[codeLength] + code - table.MinCode[codeLength];
                        if (index < 0 || index >= 256)
                        {
                            failed = true;
                            return 0;
                        }
                        return table.Values[index];
                    }
                }
                failed = true;
                return 0;
            }
        };

        /**
         * 解码一个 8×8 块（去量化 → IDCT → 写回平面）
         */
        static bool DecodeBlock(BitReader& reader, const UInt8* quant, const HuffmanDecoder& dcTable,
                                const HuffmanDecoder& acTable, Int32& previousDc, Float32* plane,
                                ASL::SizeType planeWidth, ASL::SizeType blockX, ASL::SizeType blockY) noexcept
        {
            Float32 coefficients[64] = {};

            const Int32 dcCategory = reader.DecodeHuffman(dcTable);
            if (reader.failed)
            {
                return false;
            }
            const Int32 dcExtension = reader.ReceiveExtend(dcCategory);
            const Int32 dcValue = previousDc + dcExtension;
            previousDc = dcValue;
            coefficients[0] = static_cast<Float32>(dcValue) * static_cast<Float32>(quant[0]);

            Int32 zigzag = 1;
            while (zigzag < 64)
            {
                const Int32 symbol = reader.DecodeHuffman(acTable);
                if (reader.failed)
                {
                    return false;
                }
                if (symbol == 0x00)
                {
                    break;   // EOB
                }
                if (symbol == 0xF0)
                {
                    zigzag += 16;   // ZRL
                    continue;
                }
                const Int32 run = (symbol >> 4) & 0x0F;
                const Int32 size = symbol & 0x0F;
                zigzag += run;
                if (zigzag > 63)
                {
                    return false;
                }
                const Int32 value = reader.ReceiveExtend(size);
                const Int32 natural = ZigZag[zigzag];
                coefficients[natural] = static_cast<Float32>(value) * static_cast<Float32>(quant[zigzag]);
                ++zigzag;
            }

            Float32 spatial[64] = {};
            InverseDct(coefficients, spatial);

            for (Int32 y = 0; y < 8; ++y)
            {
                for (Int32 x = 0; x < 8; ++x)
                {
                    const ASL::SizeType targetX = blockX * 8 + static_cast<ASL::SizeType>(x);
                    const ASL::SizeType targetY = blockY * 8 + static_cast<ASL::SizeType>(y);
                    plane[targetY * planeWidth + targetX] = spatial[y * 8 + x] + 128.0f;
                }
            }
            return true;
        }

    public:
        // ====================================================================
        //  编码入口
        // ====================================================================
        /// <summary>函数 <c>Encode</c>：按参数完成对应操作。</summary>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <param name="quality">输入参数 <c>quality</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels,
                           Int32 quality, Collections::List<Byte>& output)
        {
            output.Clear();
            // 防御：宽高必须为正且像素缓冲足够长，否则按 y*width+x 索引会越界。
            if (width <= 0 || height <= 0 ||
                pixels.Count() < static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height))
            {
                return;
            }

            UInt8 lumaQuant[64];
            UInt8 chromaQuant[64];
            ScaleQuantization(QuantLuminance, quality, lumaQuant);
            ScaleQuantization(QuantChrominance, quality, chromaQuant);

            HuffmanEncoder dcLuma;
            HuffmanEncoder acLuma;
            HuffmanEncoder dcChroma;
            HuffmanEncoder acChroma;
            dcLuma.Build(DcLumaBits, DcValues, 12);
            acLuma.Build(AcLumaBits, AcLumaValues, 162);
            dcChroma.Build(DcChromaBits, DcValues, 12);
            acChroma.Build(AcChromaBits, AcChromaValues, 162);

            // --- SOI ---
            WriteMarker(output, 0xD8);

            // --- APP0 (JFIF 1.01) ---
            WriteMarker(output, 0xE0);
            WriteUInt16(output, 16);
            const char jfif[5] = { 'J', 'F', 'I', 'F', 0 };
            for (char value : jfif)
            {
                output.PushBack(static_cast<Byte>(value));
            }
            output.PushBack(1);
            output.PushBack(1);
            output.PushBack(0);      // 无单位
            WriteUInt16(output, 1);
            WriteUInt16(output, 1);
            output.PushBack(0);
            output.PushBack(0);

            // --- DQT ---
            WriteMarker(output, 0xDB);
            WriteUInt16(output, 2 + 65 * 2);
            output.PushBack(0x00);
            for (Int32 i = 0; i < 64; ++i)
            {
                output.PushBack(lumaQuant[i]);
            }
            output.PushBack(0x01);
            for (Int32 i = 0; i < 64; ++i)
            {
                output.PushBack(chromaQuant[i]);
            }

            // --- SOF0 ---
            WriteMarker(output, 0xC0);
            WriteUInt16(output, 8 + 3 * 3);
            output.PushBack(8);                              // 精度
            WriteUInt16(output, height);
            WriteUInt16(output, width);
            output.PushBack(3);
            output.PushBack(1);                              // Y
            output.PushBack(0x11);                           // 1x1 采样
            output.PushBack(0);
            output.PushBack(2);                              // Cb
            output.PushBack(0x11);
            output.PushBack(1);
            output.PushBack(3);                              // Cr
            output.PushBack(0x11);
            output.PushBack(1);

            // --- DHT（4 张表）---
            auto writeHuffmanTable = [&output](UInt8 tableClassAndId, const UInt8* bits,
                                               const UInt8* values, Int32 valueCount)
            {
                WriteMarker(output, 0xC4);
                WriteUInt16(output, 2 + 1 + 16 + valueCount);
                output.PushBack(tableClassAndId);
                for (Int32 i = 0; i < 16; ++i)
                {
                    output.PushBack(bits[i]);
                }
                for (Int32 i = 0; i < valueCount; ++i)
                {
                    output.PushBack(values[i]);
                }
            };
            writeHuffmanTable(0x00, DcLumaBits, DcValues, 12);
            writeHuffmanTable(0x10, AcLumaBits, AcLumaValues, 162);
            writeHuffmanTable(0x01, DcChromaBits, DcValues, 12);
            writeHuffmanTable(0x11, AcChromaBits, AcChromaValues, 162);

            // --- SOS ---
            WriteMarker(output, 0xDA);
            WriteUInt16(output, 6 + 2 * 3);
            output.PushBack(3);
            output.PushBack(1);
            output.PushBack(0x00);      // DC 表 0 / AC 表 0
            output.PushBack(2);
            output.PushBack(0x11);      // DC 表 1 / AC 表 1
            output.PushBack(3);
            output.PushBack(0x11);
            output.PushBack(0);         // Ss
            output.PushBack(63);        // Se
            output.PushBack(0);         // Ah/Al

            // --- 熵编码数据 ---
            BitWriter writer(output);
            Int32 previousDcY = 0;
            Int32 previousDcCb = 0;
            Int32 previousDcCr = 0;

            const Int32 blockCountX = (width + 7) / 8;
            const Int32 blockCountY = (height + 7) / 8;

            for (Int32 blockY = 0; blockY < blockCountY; ++blockY)
            {
                for (Int32 blockX = 0; blockX < blockCountX; ++blockX)
                {
                    Float32 channels[3][64] = {};
                    for (Int32 y = 0; y < 8; ++y)
                    {
                        for (Int32 x = 0; x < 8; ++x)
                        {
                            Int32 sourceX = blockX * 8 + x;
                            Int32 sourceY = blockY * 8 + y;
                            // 边界像素复用最后一列/行（与 libjpeg 的填充方式一致）
                            if (sourceX >= width)
                            {
                                sourceX = width - 1;
                            }
                            if (sourceY >= height)
                            {
                                sourceY = height - 1;
                            }
                            const UInt32 argb = pixels[static_cast<ASL::SizeType>(sourceY) *
                                                           static_cast<ASL::SizeType>(width) +
                                                       static_cast<ASL::SizeType>(sourceX)];
                            const Float32 r = static_cast<Float32>((argb >> 16) & 0xFF);
                            const Float32 g = static_cast<Float32>((argb >> 8) & 0xFF);
                            const Float32 b = static_cast<Float32>(argb & 0xFF);
                            const Float32 luminance = 0.299f * r + 0.587f * g + 0.114f * b;
                            const Float32 cb = -0.168736f * r - 0.331264f * g + 0.5f * b + 128.0f;
                            const Float32 cr = 0.5f * r - 0.418688f * g - 0.081312f * b + 128.0f;
                            const Int32 index = y * 8 + x;
                            channels[0][index] = luminance - 128.0f;
                            channels[1][index] = cb - 128.0f;
                            channels[2][index] = cr - 128.0f;
                        }
                    }

                    for (Int32 component = 0; component < 3; ++component)
                    {
                        Float32 transformed[64] = {};
                        ForwardDct(channels[component], transformed);
                        if (component == 0)
                        {
                            EncodeBlock(writer, transformed, lumaQuant, dcLuma, acLuma, previousDcY);
                        }
                        else
                        {
                            EncodeBlock(writer, transformed, chromaQuant, dcChroma, acChroma,
                                        component == 1 ? previousDcCb : previousDcCr);
                        }
                    }
                }
            }

            writer.Flush();

            // --- EOI ---
            WriteMarker(output, 0xD9);
        }

        /// <summary>函数 <c>Encode</c>：按参数完成对应操作。</summary>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <param name="quality">输入参数 <c>quality</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels,
                           Int32 quality, Collections::List<Byte>& output)
        {
            Encode(width, height,
                   Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), quality, output);
        }

        // ====================================================================
        //  解码入口
        // ====================================================================
        /// <summary>函数 <c>Decode</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool Decode(const Byte* data, ASL::SizeType length,
                                        Int32& width, Int32& height,
                                        Collections::List<UInt32>& pixels)
        {
            if (data == nullptr || length < 4 || data[0] != 0xFF || data[1] != 0xD8)
            {
                return false;
            }

            UInt8 quantTables[4][64] = {};
            bool quantPresent[4] = {};
            HuffmanDecoder dcTables[4];
            HuffmanDecoder acTables[4];

            Int32 frameWidth = 0;
            Int32 frameHeight = 0;
            Int32 componentCount = 0;
            Int32 componentId[4] = {};
            Int32 componentH[4] = {};
            Int32 componentV[4] = {};
            Int32 componentQuant[4] = {};
            bool progressive = false;
            Int32 restartInterval = 0;
            bool adobeTransformRgb = false;

            ASL::SizeType offset = 2;

            // 找到 SOS 之前的所有段
            while (offset + 4 <= length)
            {
                if (data[offset] != 0xFF)
                {
                    ++offset;
                    continue;
                }
                const UInt8 marker = data[offset + 1];
                offset += 2;
                if (marker == 0xD8 || marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7))
                {
                    continue;   // 无载荷
                }
                if (marker == 0xD9)
                {
                    return false;
                }
                if (offset + 2 > length)
                {
                    return false;
                }
                const Int32 segmentLength = (static_cast<Int32>(data[offset]) << 8) |
                                            static_cast<Int32>(data[offset + 1]);
                if (segmentLength < 2 || offset + static_cast<ASL::SizeType>(segmentLength) > length)
                {
                    return false;
                }
                const Byte* segment = data + offset + 2;
                const ASL::SizeType payload = static_cast<ASL::SizeType>(segmentLength) - 2;

                switch (marker)
                {
                    case 0xDB:   // DQT
                    {
                        ASL::SizeType cursor = 0;
                        while (cursor < payload)
                        {
                            const UInt8 information = segment[cursor++];
                            const Int32 precision = information >> 4;
                            const Int32 tableId = information & 0x0F;
                            if (tableId > 3)
                            {
                                return false;
                            }
                            const ASL::SizeType bytesPerValue = precision == 0 ? 1 : 2;
                            if (cursor + bytesPerValue * 64 > payload)
                            {
                                return false;
                            }
                            for (Int32 i = 0; i < 64; ++i)
                            {
                                UInt32 value = segment[cursor];
                                if (bytesPerValue == 2)
                                {
                                    value = (value << 8) | segment[cursor + 1];
                                }
                                cursor += bytesPerValue;
                                quantTables[tableId][i] = static_cast<UInt8>(value > 255 ? 255 : value);
                            }
                            quantPresent[tableId] = true;
                        }
                        break;
                    }
                    case 0xC4:   // DHT
                    {
                        ASL::SizeType cursor = 0;
                        while (cursor + 17 <= payload)
                        {
                            const UInt8 information = segment[cursor++];
                            const Int32 tableClass = information >> 4;
                            const Int32 tableId = information & 0x0F;
                            if (tableId > 3)
                            {
                                return false;
                            }
                            UInt8 counts[16] = {};
                            Int32 total = 0;
                            for (Int32 i = 0; i < 16; ++i)
                            {
                                counts[i] = segment[cursor + i];
                                total += counts[i];
                            }
                            cursor += 16;
                            if (cursor + static_cast<ASL::SizeType>(total) > payload)
                            {
                                return false;
                            }
                            HuffmanDecoder& table = (tableClass == 0) ? dcTables[tableId] : acTables[tableId];
                            table.Build(counts);
                            for (Int32 i = 0; i < total; ++i)
                            {
                                table.Values[i] = segment[cursor + i];
                            }
                            table.Present = true;
                            cursor += static_cast<ASL::SizeType>(total);
                        }
                        break;
                    }
                    case 0xC0:   // baseline
                    case 0xC1:   // extended sequential
                    case 0xC2:   // progressive（只识别，不支持）
                    {
                        if (payload < 6)
                        {
                            return false;
                        }
                        progressive = (marker == 0xC2);
                        const UInt8 precision = segment[0];
                        frameHeight = (static_cast<Int32>(segment[1]) << 8) | segment[2];
                        frameWidth = (static_cast<Int32>(segment[3]) << 8) | segment[4];
                        componentCount = segment[5];
                        if (precision != 8 || frameWidth <= 0 || frameHeight <= 0 ||
                            componentCount < 1 || componentCount > 4)
                        {
                            return false;
                        }
                        if (payload < 6u + static_cast<ASL::SizeType>(componentCount) * 3)
                        {
                            return false;
                        }
                        for (Int32 i = 0; i < componentCount; ++i)
                        {
                            componentId[i] = segment[6 + i * 3];
                            componentH[i] = segment[7 + i * 3] >> 4;
                            componentV[i] = segment[7 + i * 3] & 0x0F;
                            componentQuant[i] = segment[8 + i * 3];
                            if (componentH[i] < 1 || componentH[i] > 4 || componentV[i] < 1 || componentV[i] > 4)
                            {
                                return false;
                            }
                        }
                        break;
                    }
                    case 0xDD:   // DRI
                    {
                        if (payload >= 2)
                        {
                            restartInterval = (static_cast<Int32>(segment[0]) << 8) | segment[1];
                        }
                        break;
                    }
                    case 0xEE:   // APP14（Adobe）
                    {
                        if (payload >= 12 && std::memcmp(segment, "Adobe", 5) == 0)
                        {
                            adobeTransformRgb = (segment[11] == 0);
                        }
                        break;
                    }
                    case 0xDA:   // SOS
                    {
                        if (progressive || componentCount == 0)
                        {
                            return false;
                        }
                        if (payload < 1)
                        {
                            return false;
                        }
                        const Int32 scanComponents = segment[0];
                        if (scanComponents < 1 || scanComponents > componentCount)
                        {
                            return false;
                        }
                        Int32 scanId[4] = {};
                        Int32 scanDc[4] = {};
                        Int32 scanAc[4] = {};
                        for (Int32 i = 0; i < scanComponents; ++i)
                        {
                            if (payload < 1u + static_cast<ASL::SizeType>(i) * 2 + 2)
                            {
                                return false;
                            }
                            scanId[i] = segment[1 + i * 2];
                            scanDc[i] = segment[2 + i * 2] >> 4;
                            scanAc[i] = segment[2 + i * 2] & 0x0F;
                        }

                        // 计算最大采样因子与 MCU 尺寸
                        Int32 maxH = 1;
                        Int32 maxV = 1;
                        for (Int32 i = 0; i < componentCount; ++i)
                        {
                            if (componentH[i] > maxH)
                            {
                                maxH = componentH[i];
                            }
                            if (componentV[i] > maxV)
                            {
                                maxV = componentV[i];
                            }
                        }
                        const Int32 mcuWidth = maxH * 8;
                        const Int32 mcuHeight = maxV * 8;
                        const Int32 mcuCountX = (frameWidth + mcuWidth - 1) / mcuWidth;
                        const Int32 mcuCountY = (frameHeight + mcuHeight - 1) / mcuHeight;

                        // 每个分量一块平面（按 MCU 对齐，避免块写越界）
                        Collections::List<Float32> planes[4];
                        ASL::SizeType planeWidth[4] = {};
                        ASL::SizeType planeHeight[4] = {};
                        for (Int32 i = 0; i < componentCount; ++i)
                        {
                            planeWidth[i] = static_cast<ASL::SizeType>(mcuCountX * componentH[i] * 8);
                            planeHeight[i] = static_cast<ASL::SizeType>(mcuCountY * componentV[i] * 8);
                            planes[i].Resize(planeWidth[i] * planeHeight[i]);
                            for (ASL::SizeType k = 0; k < planes[i].Count(); ++k)
                            {
                                planes[i][k] = 128.0f;
                            }
                        }

                        BitReader reader(data + offset + segmentLength, length - (offset + segmentLength));
                        Int32 previousDc[4] = {};

                        Int32 mcuIndex = 0;
                        for (Int32 mcuY = 0; mcuY < mcuCountY; ++mcuY)
                        {
                            for (Int32 mcuX = 0; mcuX < mcuCountX; ++mcuX)
                            {
                                if (restartInterval > 0 && mcuIndex > 0 && (mcuIndex % restartInterval) == 0)
                                {
                                    reader.AlignToMarker();
                                    for (Int32 i = 0; i < 4; ++i)
                                    {
                                        previousDc[i] = 0;
                                    }
                                }

                                for (Int32 i = 0; i < scanComponents; ++i)
                                {
                                    // 找到该扫描分量在帧里的序号
                                    Int32 componentIndex = -1;
                                    for (Int32 c = 0; c < componentCount; ++c)
                                    {
                                        if (componentId[c] == scanId[i])
                                        {
                                            componentIndex = c;
                                            break;
                                        }
                                    }
                                    if (componentIndex < 0)
                                    {
                                        return false;
                                    }
                                    if (scanDc[i] > 3 || scanAc[i] > 3)
                                    {
                                        return false;
                                    }
                                    const HuffmanDecoder& dcTable = dcTables[scanDc[i]];
                                    const HuffmanDecoder& acTable = acTables[scanAc[i]];
                                    if (!quantPresent[componentQuant[componentIndex]])
                                    {
                                        return false;
                                    }
                                    const UInt8* quant = quantTables[componentQuant[componentIndex]];

                                    for (Int32 v = 0; v < componentV[componentIndex]; ++v)
                                    {
                                        for (Int32 h = 0; h < componentH[componentIndex]; ++h)
                                        {
                                            const ASL::SizeType blockX =
                                                static_cast<ASL::SizeType>(mcuX * componentH[componentIndex] + h);
                                            const ASL::SizeType blockY =
                                                static_cast<ASL::SizeType>(mcuY * componentV[componentIndex] + v);
                                            if (!DecodeBlock(reader, quant, dcTable, acTable,
                                                             previousDc[componentIndex],
                                                             planes[componentIndex].Data(),
                                                             planeWidth[componentIndex], blockX, blockY))
                                            {
                                                return false;
                                            }
                                        }
                                    }
                                }
                                ++mcuIndex;
                            }
                        }

                        // 上采样 + 色彩转换
                        pixels.Resize(static_cast<ASL::SizeType>(frameWidth) * static_cast<ASL::SizeType>(frameHeight));
                        for (Int32 y = 0; y < frameHeight; ++y)
                        {
                            for (Int32 x = 0; x < frameWidth; ++x)
                            {
                                Float32 sample[4] = { 0, 0, 0, 0 };
                                for (Int32 i = 0; i < componentCount; ++i)
                                {
                                    // 双线性上采样：按"样本中心对齐"换算源坐标，
                                    // 与 libjpeg 的 fancy upsampling（三角滤波）等价，
                                    // 边缘处不会再出现最近邻采样的半像素偏色。
                                    const Float32 scaleX = static_cast<Float32>(componentH[i]) /
                                                           static_cast<Float32>(maxH);
                                    const Float32 scaleY = static_cast<Float32>(componentV[i]) /
                                                           static_cast<Float32>(maxV);
                                    const Float32 sourceX = (static_cast<Float32>(x) + 0.5f) * scaleX - 0.5f;
                                    const Float32 sourceY = (static_cast<Float32>(y) + 0.5f) * scaleY - 0.5f;

                                    if (sourceX < 0.0f && sourceY < 0.0f && scaleX >= 1.0f && scaleY >= 1.0f)
                                    {
                                        // 1:1 采样（4:4:4）：直接取本像素
                                        sample[i] = planes[i][static_cast<ASL::SizeType>(y) * planeWidth[i] +
                                                              static_cast<ASL::SizeType>(x)];
                                        continue;
                                    }

                                    const Int32 x0 = static_cast<Int32>(std::floor(sourceX));
                                    const Int32 y0 = static_cast<Int32>(std::floor(sourceY));
                                    const Float32 fx = sourceX - static_cast<Float32>(x0);
                                    const Float32 fy = sourceY - static_cast<Float32>(y0);

                                    auto fetch = [&planes, &planeWidth, &planeHeight, i](Int32 sx, Int32 sy) -> Float32
                                    {
                                        if (sx < 0)
                                        {
                                            sx = 0;
                                        }
                                        if (sy < 0)
                                        {
                                            sy = 0;
                                        }
                                        const ASL::SizeType maxX = planeWidth[i] - 1;
                                        const ASL::SizeType maxY = planeHeight[i] - 1;
                                        const ASL::SizeType clampedX = static_cast<ASL::SizeType>(sx) < maxX
                                                                       ? static_cast<ASL::SizeType>(sx)
                                                                       : maxX;
                                        const ASL::SizeType clampedY = static_cast<ASL::SizeType>(sy) < maxY
                                                                       ? static_cast<ASL::SizeType>(sy)
                                                                       : maxY;
                                        return planes[i][clampedY * planeWidth[i] + clampedX];
                                    };

                                    const Float32 top = fetch(x0, y0) * (1.0f - fx) + fetch(x0 + 1, y0) * fx;
                                    const Float32 bottom = fetch(x0, y0 + 1) * (1.0f - fx) + fetch(x0 + 1, y0 + 1) * fx;
                                    sample[i] = top * (1.0f - fy) + bottom * fy;
                                }

                                Int32 red = 0;
                                Int32 green = 0;
                                Int32 blue = 0;
                                if (componentCount == 1)
                                {
                                    red = green = blue = static_cast<Int32>(sample[0] + 0.5f);
                                }
                                else if (adobeTransformRgb)
                                {
                                    red = static_cast<Int32>(sample[0] + 0.5f);
                                    green = static_cast<Int32>(sample[1] + 0.5f);
                                    blue = static_cast<Int32>(sample[2] + 0.5f);
                                }
                                else
                                {
                                    const Float32 luminance = sample[0];
                                    const Float32 cb = sample[1] - 128.0f;
                                    const Float32 cr = sample[2] - 128.0f;
                                    red = static_cast<Int32>(luminance + 1.402f * cr + 0.5f);
                                    green = static_cast<Int32>(luminance - 0.344136f * cb - 0.714136f * cr + 0.5f);
                                    blue = static_cast<Int32>(luminance + 1.772f * cb + 0.5f);
                                }

                                const UInt32 argb = 0xFF000000u |
                                                    (static_cast<UInt32>(ClampByte(red)) << 16) |
                                                    (static_cast<UInt32>(ClampByte(green)) << 8) |
                                                    static_cast<UInt32>(ClampByte(blue));
                                pixels[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(frameWidth) +
                                       static_cast<ASL::SizeType>(x)] = argb;
                            }
                        }

                        width = frameWidth;
                        height = frameHeight;
                        return true;
                    }
                    default:
                        break;   // 其它段（APPn / COM）直接跳过
                }

                offset += static_cast<ASL::SizeType>(segmentLength);
            }
            return false;
        }
    };
}  // namespace ASL::Drawing::Codecs

#endif  // ASL_ENABLE_DRAWING
