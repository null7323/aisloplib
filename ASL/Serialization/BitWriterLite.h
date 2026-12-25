// ASL/Serialization/BitWriterLite.h
// 低位优先位写入器
#ifndef ASL_SERIALIZATION_BITWRITERLITE_H
#define ASL_SERIALIZATION_BITWRITERLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>低位优先位写入器工具。</summary>
    class BitWriterLite final
    {
    public:
        /// <summary>构造绑定到缓冲区的位写入器。</summary>
        /// <param name="buffer">输出字节缓冲区。</param>
        /// <param name="capacity">缓冲区字节容量。</param>
        BitWriterLite(UInt8* buffer, SizeType capacity) noexcept
            : buffer_(buffer), capacity_(capacity)
        {
        }
        /// <summary>写入低 bits 位（低位优先装入字节流）。</summary>
        /// <param name="value">取值来源。</param>
        /// <param name="bits">写入位数（0-32）。</param>
        /// <returns>成功返回 true；位宽越界或容量不足返回 false。</returns>
        [[nodiscard]] bool PutBits(UInt32 value, UInt8 bits) noexcept
        {
            if (bits > 32 || buffer_ == nullptr) { overflow_ = true; return false; }
            if (bitCount_ + bits > capacity_ * 8u) { overflow_ = true; return false; }
            for (UInt8 i = 0; i < bits; ++i)
            {
                const SizeType position = bitCount_ + i;
                const UInt8 mask = static_cast<UInt8>(1u << (position & 7u));
                if (((value >> i) & 1u) != 0) { buffer_[position >> 3] |= mask; }
                else { buffer_[position >> 3] = static_cast<UInt8>(buffer_[position >> 3] & static_cast<UInt8>(~mask)); }
            }
            bitCount_ += bits;
            return true;
        }
        /// <summary>写入一个完整字节。</summary>
        /// <param name="value">字节值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool PutByte(UInt8 value) noexcept
        {
            return PutBits(value, 8);
        }
        /// <summary>返回已写入的位数。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] SizeType BitCount() const noexcept { return bitCount_; }
        /// <summary>返回已占用的完整及部分字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType ByteCount() const noexcept { return (bitCount_ + 7u) / 8u; }
        /// <summary>是否存在越界写入尝试。</summary>
        /// <returns>发生过溢出返回 true。</returns>
        [[nodiscard]] bool IsOverflow() const noexcept { return overflow_; }
        /// <summary>重置写入位置与溢出标记（不清空缓冲区）。</summary>
        /// <returns>无返回值。</returns>
        void Reset() noexcept
        {
            bitCount_ = 0;
            overflow_ = false;
        }
    private:
        UInt8* buffer_;
        SizeType capacity_;
        SizeType bitCount_ = 0;
        bool overflow_ = false;

        public:
        /// <summary>Welford 单遍在线方差状态更新（数值稳定）。</summary>
        /// <param name="mean">当前均值（原地更新）。</param>
        /// <param name="m2">平方差累加（原地更新）。</param>
        /// <param name="count">样本数（原地更新）。</param>
        /// <param name="sample">新样本。</param>
        /// <returns>无返回值。</returns>
        static void WelfordUpdate(double& mean, double& m2, SizeType& count, double sample) noexcept
        {
            ++count;
            const double delta = sample - mean;
            mean += delta / static_cast<double>(count);
            m2 += delta * (sample - mean);
        }

        /// <summary>由 Welford 状态得到样本方差。</summary>
        /// <param name="m2">平方差累加。</param>
        /// <param name="count">样本数。</param>
        /// <returns>样本方差；样本不足两个返回 0。</returns>
        [[nodiscard]] static double WelfordVariance(double m2, SizeType count) noexcept
        {
            return count < 2 ? 0.0 : m2 / static_cast<double>(count - 1);
        }

        /// <summary>最近秩分位数近似（要求输入已排序，不做插值）。</summary>
        /// <param name="data">已排序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="quantile">分位比例，0 到 1。</param>
        /// <returns>近似分位数；空数组返回 0。</returns>
        [[nodiscard]] static double ApproxQuantile(const double* data, SizeType length, double quantile) noexcept
        {
            if (data == nullptr || length == 0) { return 0.0; }
            if (quantile <= 0.0) { return data[0]; }
            if (quantile >= 1.0) { return data[length - 1]; }
            const double rank = quantile * static_cast<double>(length - 1);
            const SizeType index = static_cast<SizeType>(rank + 0.5);
            return data[index < length ? index : length - 1];
        }

        /// <summary>单遍指数移动平均更新（alpha 在 0 到 1 之间）。</summary>
        /// <param name="ema">当前 EMA（原地更新）。</param>
        /// <param name="sample">新样本。</param>
        /// <param name="alpha">平滑系数。</param>
        /// <returns>更新后的 EMA。</returns>
        static double StreamingEma(double& ema, double sample, double alpha) noexcept
        {
            ema += (sample - ema) * alpha; return ema;
        }

        /// <summary>单遍扫描同时给出最小值和最大值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="low">输出最小值。</param>
        /// <param name="high">输出最大值。</param>
        /// <returns>无返回值；空数组输出 0。</returns>
        static void MinMaxScan(const double* data, SizeType length, double& low, double& high) noexcept
        {
            if (data == nullptr || length == 0) { low = 0.0; high = 0.0; return; }
            double lo = data[0], hi = data[0];
            for (SizeType i = 1; i < length; ++i)
            {
                if (data[i] < lo) { lo = data[i]; }
                if (data[i] > hi) { hi = data[i]; }
            }
            low = lo; high = hi;
        }

    };
}
#endif  // ASL_SERIALIZATION_BITWRITERLITE_H
