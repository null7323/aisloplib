#pragma once

// ============================================================================
//  ASL/Compression/RansCoder.h
//  静态 rANS（range Asymmetric Numeral Systems）熵编码器
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  库里的 Huffman 依赖整数位长，压缩率被“每个符号至少 1 bit”和整数码长限制；
//  Deflate 的 Huffman 也一样。rANS 用一个 32 位状态把“小数比特”连续累积起来，
//  在 O(1)/符号 的代价下逼近熵极限，适合做 BWT/上下文模型之后的后端熵编码。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 归一化频率总数为 2^12 = 4096，状态下界 2^23，按字节重归一化；
//  * 编码从后往前处理输入，解码从前往后；最终状态写在输出开头（小端 4 字节），
//    重归一化字节按产生顺序追加，解码从尾部反向消费；
//  * 模型由调用方提供（静态 order-0）。本模块不传输频率表：调用方需要把
//    频率表/原始数据统计一起序列化（通常用 256 个 UInt16 或差分编码）；
//  * 槽位表 SlotToSymbol 在 BuildModel 时一次建好，解码每个符号只做一次数组
//    查表 + 一次除法，没有搜索。
//
//  边界
//  --------------------------------------------------------------------------
//  * 空输入编码为 0 字节；Decode(空, 0) 成功；
//  * 频率为 0 的符号不能出现在输入里，否则 Encode 返回空；
//  * 归一化会把非零计数至少提升到 1，总频率严格等于 4096；
//  * 解码要求所有重归一化字节恰好消费完，多余/缺失字节都返回 false。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <vector>

namespace ASL::Compression
{
    /// <summary>rANS 静态模型：归一化频率、累积起点与槽位表。</summary>
    struct RansModel final
    {
        /// <summary>每个符号的归一化频率（总和 4096）。</summary>
        std::array<UInt16, 256> Frequency{};
        /// <summary>每个符号的累积起点。</summary>
        std::array<UInt16, 256> Start{};
        /// <summary>槽位 → 符号（长度 4096）。</summary>
        std::array<UInt8, 4096> SlotToSymbol{};
        /// <summary>总频率（固定 4096）。</summary>
        UInt32 Total = 0;
    };

    /// <summary>静态 rANS 编解码器。</summary>
    class RansCoder final
    {
    public:
        /// <summary>频率精度位数。</summary>
        static constexpr UInt32 ScaleBits = 12;
        /// <summary>归一化总频率。</summary>
        static constexpr UInt32 TotalFrequency = 1u << ScaleBits;
        /// <summary>状态下界。</summary>
        static constexpr UInt32 StateLowerBound = 1u << 23;

        /// <summary>构造 <c>RansCoder</c>：按参数初始化实例。</summary>
        RansCoder() = delete;

        /// <summary>由符号计数构建模型。</summary>
        /// <param name="counts">256 个符号的计数。</param>
        /// <param name="model">输出模型。</param>
        /// <returns>至少一个非零计数返回 true。</returns>
        [[nodiscard]] static bool BuildModel(const std::array<UInt32, 256>& counts,
                                             RansModel& model)
        {
            UInt64 totalCount = 0;
            for (UInt32 count : counts) { totalCount += count; }
            if (totalCount == 0) { return false; }

            std::array<UInt32, 256> frequency{};
            UInt32 assigned = 0;
            for (UInt32 symbol = 0; symbol < 256; ++symbol)
            {
                if (counts[symbol] == 0) { continue; }
                UInt64 scaled = static_cast<UInt64>(counts[symbol])
                    * TotalFrequency / totalCount;
                if (scaled == 0) { scaled = 1; }
                frequency[symbol] = static_cast<UInt32>(scaled);
                assigned += frequency[symbol];
            }

            // 取整误差最多 255，按小数余数补足或按最大频率削减。
            while (assigned < TotalFrequency)
            {
                UInt32 best = 256;
                UInt64 bestRemainder = 0;
                for (UInt32 symbol = 0; symbol < 256; ++symbol)
                {
                    if (counts[symbol] == 0) { continue; }
                    const UInt64 remainder =
                        (static_cast<UInt64>(counts[symbol]) * TotalFrequency)
                        % totalCount;
                    if (best == 256 || remainder > bestRemainder)
                    {
                        best = symbol;
                        bestRemainder = remainder;
                    }
                }
                if (best == 256) { return false; }
                ++frequency[best];
                ++assigned;
            }
            while (assigned > TotalFrequency)
            {
                UInt32 best = 256;
                UInt32 bestFrequency = 1;
                for (UInt32 symbol = 0; symbol < 256; ++symbol)
                {
                    if (frequency[symbol] > bestFrequency)
                    {
                        best = symbol;
                        bestFrequency = frequency[symbol];
                    }
                }
                if (best == 256) { return false; }
                --frequency[best];
                --assigned;
            }

            UInt32 cumulative = 0;
            for (UInt32 symbol = 0; symbol < 256; ++symbol)
            {
                model.Frequency[symbol] = static_cast<UInt16>(frequency[symbol]);
                model.Start[symbol] = static_cast<UInt16>(cumulative);
                for (UInt32 slot = 0; slot < frequency[symbol]; ++slot)
                {
                    model.SlotToSymbol[cumulative + slot] = static_cast<UInt8>(symbol);
                }
                cumulative += frequency[symbol];
            }
            model.Total = TotalFrequency;
            return cumulative == TotalFrequency;
        }

        /// <summary>由一段数据统计计数并构建模型。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="size">字节数。</param>
        /// <param name="model">输出模型。</param>
        /// <returns>输入非空返回 true。</returns>
        [[nodiscard]] static bool BuildModel(const UInt8* data, SizeType size,
                                             RansModel& model)
        {
            if (data == nullptr || size == 0) { return false; }
            std::array<UInt32, 256> counts{};
            for (SizeType i = 0; i < size; ++i) { ++counts[data[i]]; }
            return BuildModel(counts, model);
        }

        /// <summary>编码一段字节。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="size">字节数。</param>
        /// <param name="model">已构建的模型。</param>
        /// <returns>编码结果；输入含零频符号时为空。</returns>
        [[nodiscard]] static std::vector<UInt8> Encode(const UInt8* data, SizeType size,
                                                       const RansModel& model)
        {
            if (data == nullptr || size == 0) { return std::vector<UInt8>(); }
            std::vector<UInt8> reversed;
            reversed.reserve(size + size / 2 + 8);
            UInt32 state = StateLowerBound;
            for (SizeType i = size; i-- > 0; )
            {
                const UInt8 symbol = data[i];
                const UInt32 frequency = model.Frequency[symbol];
                if (frequency == 0) { return std::vector<UInt8>(); }
                const UInt32 start = model.Start[symbol];
                const UInt32 maximumState =
                    ((StateLowerBound >> ScaleBits) << 8) * frequency;
                while (state >= maximumState)
                {
                    reversed.push_back(static_cast<UInt8>(state & 0xFFu));
                    state >>= 8;
                }
                state = ((state / frequency) << ScaleBits) + (state % frequency)
                    + start;
            }

            std::vector<UInt8> output;
            output.reserve(reversed.size() + 4);
            output.push_back(static_cast<UInt8>(state & 0xFFu));
            output.push_back(static_cast<UInt8>((state >> 8) & 0xFFu));
            output.push_back(static_cast<UInt8>((state >> 16) & 0xFFu));
            output.push_back(static_cast<UInt8>((state >> 24) & 0xFFu));
            output.insert(output.end(), reversed.begin(), reversed.end());
            return output;
        }

        /// <summary>解码。</summary>
        /// <param name="data">编码字节。</param>
        /// <param name="size">字节数。</param>
        /// <param name="outputSize">原始字节数。</param>
        /// <param name="model">与编码一致的模型。</param>
        /// <param name="output">输出（会调整大小）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         SizeType outputSize, const RansModel& model,
                                         std::vector<UInt8>& output)
        {
            if (outputSize == 0) { return size == 0; }
            if (data == nullptr || size < 4) { return false; }
            output.resize(outputSize);
            UInt32 state = static_cast<UInt32>(data[0])
                | (static_cast<UInt32>(data[1]) << 8)
                | (static_cast<UInt32>(data[2]) << 16)
                | (static_cast<UInt32>(data[3]) << 24);
            SizeType cursor = size;
            for (SizeType i = 0; i < outputSize; ++i)
            {
                const UInt32 slot = state & (TotalFrequency - 1);
                const UInt8 symbol = model.SlotToSymbol[slot];
                const UInt32 frequency = model.Frequency[symbol];
                if (frequency == 0) { return false; }
                output[i] = symbol;
                state = frequency * (state >> ScaleBits) + slot - model.Start[symbol];
                while (state < StateLowerBound)
                {
                    if (cursor <= 4) { return false; }
                    state = (state << 8) | data[--cursor];
                }
            }
            return cursor == 4;
        }
    };
}  // namespace ASL::Compression
