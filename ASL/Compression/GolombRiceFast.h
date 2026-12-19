// ============================================================================
//  ASL/Compression/GolombRiceFast.h
//  Rice 编码快速路径：商一元码 + 余数定宽低位，复用 LSB 位流读写器
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  几何分布数据（残差、索引差、图像预测）用 Rice 编码可接近熵极限：
//  每个非负整数 v 拆成商 q = v >> k 与 k 位余数 r = v & ((1<<k)-1)，
//  商写 q 个 0 加终止 1，余数写 k 位 LSB 优先。本文件复用位流读写器
//  批量输出位模式，提供按序列估计参数 k 的启发式，解码对截断与商溢出
//  严格失败且不修改输出序列。
// ============================================================================
#ifndef ASL_COMPRESSION_GOLOMBRICEFAST_H
#define ASL_COMPRESSION_GOLOMBRICEFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "BitStreamFast.h"

namespace ASL::Compression
{
    /// <summary>无符号 Rice 编码器与解码器。</summary>
    class GolombRiceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GolombRiceFast() = delete;

        /// <summary>把无符号整数序列按参数 k 编码为字节串。</summary>
        /// <param name="values">非负整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">余数位宽，范围 0..31（越界截断到 [0,31]）。</param>
        /// <returns>位打包后的字节串；空序列返回空串。</returns>
        [[nodiscard]] static String Encode(const UInt32* values, SizeType count,
                                            UInt32 k)
        {
            BitWriterFast writer;
            if (values == nullptr || count == 0) { return String(); }
            if (k > 31) { k = 31; }
            const UInt32 mask = k == 0 ? 0u : ((1u << k) - 1u);
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 value = values[i];
                UInt32 quotient = value >> k;
                while (quotient >= 32)
                {
                    (void)writer.PutBits(0u, 32);
                    quotient -= 32;
                }
                if (quotient > 0) { (void)writer.PutBits(0u, quotient); }
                (void)writer.PutBits(1u, 1);
                if (k > 0) { (void)writer.PutBits(value & mask, k); }
            }
            return writer.TakeBytes();
        }

        /// <summary>从位流解码指定个数的 Rice 编码值。</summary>
        /// <param name="stream">Encode 产生的字节串。</param>
        /// <param name="count">要解码的元素个数。</param>
        /// <param name="k">编码时使用的余数位宽（截断到 [0,31]）。</param>
        /// <param name="output">成功时覆盖写入结果；失败保持不变。</param>
        /// <returns>完整解码 count 个值且无溢出返回 true；截断/溢出返回 false。</returns>
        [[nodiscard]] static bool Decode(StringView stream, SizeType count,
                                          UInt32 k,
                                          Collections::List<UInt32>& output)
        {
            if (k > 31) { k = 31; }
            Collections::List<UInt32> decoded;
            BitReaderFast reader(stream);
            for (SizeType i = 0; i < count; ++i)
            {
                UInt64 quotient = 0;
                for (;;)
                {
                    UInt32 bit = 0;
                    if (!reader.ReadBits(1, bit)) { return false; }
                    if (bit == 1) { break; }
                    ++quotient;
                    if (quotient > 0xFFFFFFFFull) { return false; }
                }
                UInt32 remainder = 0;
                if (k > 0)
                {
                    if (!reader.ReadBits(k, remainder)) { return false; }
                }
                if (quotient > static_cast<UInt64>(0xFFFFFFFFu >> k)) { return false; }
                const UInt64 value = (quotient << k) | remainder;
                if (value > 0xFFFFFFFFull) { return false; }
                decoded.PushBack(static_cast<UInt32>(value));
            }
            output = std::move(decoded);
            return true;
        }

        /// <summary>按均值估计一个启发式 Rice 参数 k（floor(log2(mean))）。</summary>
        /// <param name="values">非负整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>0..31 的参数；空或均值 &lt; 2 返回 0。</returns>
        [[nodiscard]] static UInt32 EstimateK(const UInt32* values,
                                                SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            UInt64 sum = 0;
            for (SizeType i = 0; i < count; ++i) { sum += values[i]; }
            if (sum < static_cast<UInt64>(count) * 2ull) { return 0; }
            const UInt64 mean = sum / count;
            UInt32 k = 0;
            while ((static_cast<UInt64>(1) << (k + 1)) <= mean && k < 31) { ++k; }
            return k;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_GOLOMBRICEFAST_H
