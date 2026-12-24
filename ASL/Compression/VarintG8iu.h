#pragma once

// ============================================================================
//  ASL/Compression/VarintG8iu.h
//  Varint-G8IU：每 8 个整数共享一个 2 位长度控制字节
//
//  背景
//  --------------------------------------------------------------------------
//  普通 varint 每个整数单独用最高位标记结尾，解码需要逐字节分支。
//  Varint-G8IU 把最多 8 个整数编成一组：先写 2 字节控制字（小端），其中
//  8 个 2 位字段依次表示对应整数占 1..4 字节；随后按顺序写各整数的 7 位
//  小端组，最后一组最高位为 0、其余为 1。这样解码器可以一次读出 8 个
//  长度，便于 SIMD 或批量分支预测。本模块是纯标量实现，输出不补齐到
//  8 字节。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 单值上限 2^28-1（每值最多 4 个 7 位组）；
//  * 每块最多 8 个值；最后一块不足 8 个时，多余控制字段写 0 且无数据；
//  * 控制字为 2 字节小端（16 位 = 8×2 位），这是对 Google 1 位/值变体的
//    2 位扩展，便于直接支持 4 字节长度；
//  * 解码必须给出值总数，并恰好消耗全部输入，否则返回 false；
//  * 空输入编码为空输出，解码 valueCount=0 要求输入为空；
//  * 控制字段编号 0 在控制字最低 2 位，对应块内第一个值。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Compression
{
    /// <summary>Varint-G8IU 编解码器。</summary>
    class VarintG8iu final
    {
    public:
        /// <summary>块内整数数量。</summary>
        static constexpr UInt32 BlockSize = 8;
        /// <summary>单值上限（28 位）。</summary>
        static constexpr UInt32 MaximumValue = (static_cast<UInt32>(1) << 28) - 1;

        /// <summary>构造 <c>VarintG8iu</c>：按参数初始化实例。</summary>
        VarintG8iu() = delete;

        /// <summary>编码整数序列。</summary>
        /// <param name="values">待编码值，每个不超过 2^28-1。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>全部值可编码时返回 true。</returns>
        [[nodiscard]] static bool Encode(const std::vector<UInt32>& values,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            for (UInt32 value : values)
            {
                if (value > MaximumValue)
                {
                    return false;
                }
            }
            output.reserve(values.size() * 2 + 8);
            SizeType index = 0;
            const SizeType valuesSize = values.size();
            while (index < valuesSize)
            {
                const SizeType block =
                    (values.size() - index) < BlockSize
                        ? (values.size() - index)
                        : BlockSize;
                UInt16 control = 0;
                const SizeType controlIndex = output.size();
                output.push_back(0);
                output.push_back(0);
                for (SizeType slot = 0; slot < block; ++slot)
                {
                    const UInt32 value = values[index + slot];
                    const UInt32 bytes = ByteCount(value);
                    control |= static_cast<UInt16>((bytes - 1u)
                                                   << (slot * 2u));
                    for (UInt32 group = 0; group < bytes; ++group)
                    {
                        UInt8 byte = static_cast<UInt8>((value >> (group * 7u))
                                                        & 0x7Fu);
                        if (group + 1 < bytes)
                        {
                            byte |= 0x80u;
                        }
                        output.push_back(byte);
                    }
                }
                output[controlIndex] = static_cast<UInt8>(control & 0xFFu);
                output[controlIndex + 1] = static_cast<UInt8>(control >> 8);
                index += block;
            }
            return true;
        }

        /// <summary>解码指定数量的整数。</summary>
        /// <param name="data">编码字节。</param>
        /// <param name="size">字节数。</param>
        /// <param name="valueCount">期望值数量。</param>
        /// <param name="values">输出（覆盖旧内容）。</param>
        /// <returns>结构合法且恰好消耗全部输入时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         SizeType valueCount,
                                         std::vector<UInt32>& values)
        {
            values.clear();
            if (valueCount == 0)
            {
                return size == 0;
            }
            if (data == nullptr)
            {
                return false;
            }
            values.reserve(valueCount);
            SizeType offset = 0;
            SizeType produced = 0;
            while (produced < valueCount)
            {
                if (size - offset < 2)
                {
                    values.clear();
                    return false;
                }
                const UInt16 control = static_cast<UInt16>(data[offset])
                                       | (static_cast<UInt16>(data[offset + 1])
                                          << 8);
                offset += 2;
                for (UInt32 slot = 0; slot < BlockSize && produced < valueCount;
                     ++slot)
                {
                    const UInt32 bytes =
                        static_cast<UInt32>((control >> (slot * 2u)) & 0x03u)
                        + 1u;
                    if (size - offset < bytes)
                    {
                        values.clear();
                        return false;
                    }
                    UInt32 value = 0;
                    bool terminated = false;
                    for (UInt32 group = 0; group < bytes; ++group)
                    {
                        const UInt8 byte = data[offset];
                        ++offset;
                        value |= static_cast<UInt32>(byte & 0x7Fu)
                                 << (group * 7u);
                        if ((byte & 0x80u) == 0)
                        {
                            terminated = true;
                            if (group + 1 != bytes)
                            {
                                values.clear();
                                return false;
                            }
                        }
                        else if (group + 1 == bytes)
                        {
                            values.clear();
                            return false;
                        }
                    }
                    if (!terminated)
                    {
                        values.clear();
                        return false;
                    }
                    values.push_back(value);
                    ++produced;
                }
            }
            if (offset != size)
            {
                values.clear();
                return false;
            }
            return true;
        }

        /// <summary>解码指定数量的整数（vector 版本）。</summary>
        /// <param name="data">编码字节。</param>
        /// <param name="valueCount">期望值数量。</param>
        /// <param name="values">输出（覆盖旧内容）。</param>
        /// <returns>结构合法且恰好消耗全部输入时返回 true。</returns>
        [[nodiscard]] static bool Decode(const std::vector<UInt8>& data,
                                         SizeType valueCount,
                                         std::vector<UInt32>& values)
        {
            return Decode(data.data(), data.size(), valueCount, values);
        }

    private:
        /// <summary>值占用的 7 位组数。</summary>
        [[nodiscard]] static UInt32 ByteCount(UInt32 value) noexcept
        {
            if (value < (static_cast<UInt32>(1) << 7))
            {
                return 1;
            }
            if (value < (static_cast<UInt32>(1) << 14))
            {
                return 2;
            }
            if (value < (static_cast<UInt32>(1) << 21))
            {
                return 3;
            }
            return 4;
        }
    };
}  // namespace ASL::Compression
