#pragma once

/// <summary>
/// ASL/Mathematics/HyperLogLogSketchSketch.h
/// HyperLogLogSketch —— 流式去重基数估计（Flajolet et al., 2007）
/// </summary>
/// <remarks>
/// 为什么需要它
/// 精确统计一个流里「不同元素」的个数需要保存所有元素（O(n) 空间），
/// 面对大规模日志 / 网络流无法承受。HyperLogLogSketch 只保留 m = 2^p 个
/// UInt8 寄存器（p=12 时约 4 KB），空间与基数无关，且估计精度只由 p 决定：
/// 标准误差约为 1.04 / sqrt(m)，p=12 时约 1.6%。
/// </remarks>
/// <remarks>
/// 数学依据
/// 把每个元素均匀哈希到 [0,1)：将其二进制展开中「前导零个数 + 1」记为 ρ。
/// P(ρ >= k) = 2^-(k-1)。每个桶只记录观测到的最大 ρ；若某桶的 ρ = k，
/// 说明流中至少有一个元素落在该桶且以 2^-k 的概率产生这么长的零串。
/// 取所有桶的调和平均再乘修正系数 alpha，即得基数的无偏估计：
///     E = alpha * m^2 / sum(2^-register[i])
/// 小基数时调和平均偏倚较大，改用线性计数（LogLog 的初始空桶比例法）：
///     E_small = m * ln(m / V)，V = 零寄存器个数。
/// 该修正是可选的：去掉它大基数估计仍然正确，只是小基数段方差变大。
/// </remarks>
/// <remarks>
/// 确定性
/// 元素先经 splitmix64 的雪崩终态混合，高 p 位分桶、低位算 ρ；
/// 字符串先经 FNV-1a 64 折叠成 UInt64，再走同一路径。
/// 无随机数、无进程内状态：同一元素序列必得同一寄存器快照。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>
#include <cstdint>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>HyperLogLogSketch 内部原语，独立命名空间以免与 Sketches.h 的同类辅助冲突。</summary>
    namespace HyperLogLogSketchDetail
    {
        /// <summary>
        /// splitmix64 的雪崩终态（finalizer）：把相邻整数打散为近似独立均匀值。
        /// 混合是确定性的可逆双射，因此不会改变「等值元素落同一桶」的性质。
        /// </summary>
        /// <param name="value">待混合的 64 位整数。</param>
        /// <returns>混合后的 64 位值，近似均匀分布。</returns>
        [[nodiscard]] inline UInt64 Mix64(UInt64 value) noexcept
        {
            UInt64 z = value;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            return z ^ (z >> 31);
        }

        /// <summary>
        /// 统计 value 的有效 width 位中从最高有效位起连续的零个数。
        /// count 位之外的位应已被移位腾空；width 为 0 时返回 0。
        /// </summary>
        /// <param name="value">有效位已对齐到 UInt64 高端的输入值。</param>
        /// <param name="width">有效位宽，取值为 64 - precision。</param>
        /// <returns>前导零数量，范围 [0, width]。</returns>
        [[nodiscard]] inline UInt8 CountLeadingZeros(UInt64 value, UInt8 width) noexcept
        {
            UInt8 count = 0;
            const UInt64 top = 1ull << 63;
            while (count < width && (value & top) == 0)
            {
                ++count;
                value <<= 1;
            }
            return count;
        }

        /// <summary>逐字节 FNV-1a 64 位哈希，把字符串折叠成一个 UInt64。</summary>
        /// <param name="data">字节起始指针，length 为 0 时允许为 nullptr。</param>
        /// <param name="length">字节数。</param>
        /// <returns>FNV-1a 64 位哈希值。</returns>
        [[nodiscard]] inline UInt64 Fnv1a64(const char* data, SizeType length) noexcept
        {
            UInt64 hash = 0xCBF29CE484222325ull;
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= static_cast<UInt64>(static_cast<unsigned char>(data[i]));
                hash *= 0x100000001B3ull;
            }
            return hash;
        }

        /// <summary>
        /// HyperLogLogSketch 的偏差修正系数 alpha：小 m 用 Flajolet 论文给出的分段常数，
        /// m >= 128 时用渐近式 0.7213 / (1 + 1.079 / m)。
        /// </summary>
        /// <param name="registerCount">寄存器数量 m = 2^p。</param>
        /// <returns>alpha 修正系数。</returns>
        [[nodiscard]] inline Float64 Alpha(SizeType registerCount) noexcept
        {
            switch (registerCount)
            {
                case 16: return 0.673;
                case 32: return 0.697;
                case 64: return 0.709;
                default: break;
            }
            const Float64 m = static_cast<Float64>(registerCount);
            return 0.7213 / (1.0 + 1.079 / m);
        }

        /// <summary>把精度钳制到论文推荐区间 [4,16]：过小误差过大，过大内存不划算。</summary>
        /// <param name="precision">请求精度。</param>
        /// <returns>位于 [4,16] 的精度。</returns>
        [[nodiscard]] inline UInt32 ClampPrecision(UInt32 precision) noexcept
        {
            if (precision < 4u) { return 4u; }
            if (precision > 16u) { return 16u; }
            return precision;
        }
    }

    /// <summary>
    /// HyperLogLogSketch 基数估计器：以 O(2^p) 空间估计流中不同元素的数量。
    /// 寄存器只取最大值，故重复元素不影响估计（幂等），可对同一流反复插入。
    /// </summary>
    class HyperLogLogSketch final
    {
    private:
        /// <summary>每桶一个寄存器，记录观测到的最大「前导零数 + 1」，0 表示空桶。</summary>
        std::vector<UInt8> registers_;
        /// <summary>已钳制到 [4,16] 的精度 p，寄存器数为 1 &lt;&lt; p。</summary>
        UInt32 precision_ = 12u;

        /// <summary>
        /// 用已混合的哈希值更新寄存器：高 p 位分桶，剩余 64-p 位算 ρ 并取最大。
        /// </summary>
        /// <param name="hash">已过 splitmix64 混合的 64 位值。</param>
        void AddHash(UInt64 hash) noexcept
        {
            const UInt8 width = static_cast<UInt8>(64u - precision_);
            const SizeType index = static_cast<SizeType>(hash >> width);
            const UInt64 remainder = hash << precision_;
            const UInt8 rank = static_cast<UInt8>(
                HyperLogLogSketchDetail::CountLeadingZeros(remainder, width) + 1u);
            if (rank > registers_[index])
            {
                registers_[index] = rank;
            }
        }

    public:
        /// <summary>
        /// 构造空估计器。精度 p 决定寄存器数 2^p 与精度（标准误差约 1.04/sqrt(2^p)）。
        /// 区间外输入静默钳制到 [4,16]，避免非法构造打断流式管线。
        /// </summary>
        /// <param name="precision">精度 p，有效范围 [4,16]，默认 12。</param>
        explicit HyperLogLogSketch(UInt32 precision = 12u)
            : registers_(static_cast<SizeType>(1) << HyperLogLogSketchDetail::ClampPrecision(precision), 0u)
            , precision_(HyperLogLogSketchDetail::ClampPrecision(precision))
        {
        }

        /// <summary>
        /// 加入一个 64 位整数：先经 splitmix64 混合，再取高位分桶、低位算 ρ。
        /// </summary>
        /// <param name="value">待加入的整数，等值输入只会被计入一次。</param>
        void Add(UInt64 value)
        {
            AddHash(HyperLogLogSketchDetail::Mix64(value));
        }

        /// <summary>
        /// 加入一个字符串：先按 FNV-1a 64 折叠为 UInt64，再走与 Add(UInt64) 相同的路径。
        /// </summary>
        /// <param name="value">待加入的 UTF-8 字符串视图，不拷贝内容。</param>
        void Add(StringView value)
        {
            Add(HyperLogLogSketchDetail::Fnv1a64(value.Data(), value.Length()));
        }

        /// <summary>
        /// 估计不同元素个数：alpha*m^2/sum(2^-register)，
        /// 小基数段（估计值 &lt;= 2.5m 且存在空桶）改用线性计数修正以消除偏倚。
        /// 空估计器经线性计数修正后恰为 0。
        /// </summary>
        /// <returns>基数估计值；空估计器返回 0。</returns>
        [[nodiscard]] double Estimate() const noexcept
        {
            const SizeType m = registers_.size();
            Float64 sum = 0.0;
            SizeType zeros = 0;
            for (UInt8 value : registers_)
            {
                sum += std::exp2(-static_cast<Float64>(value));
                if (value == 0)
                {
                    ++zeros;
                }
            }
            const Float64 registerCount = static_cast<Float64>(m);
            double estimate = HyperLogLogSketchDetail::Alpha(m) * registerCount * registerCount / sum;
            /// <remarks>小基数线性计数修正：可选的精度优化，去掉它大基数估计仍然成立。</remarks>
            if (estimate <= 2.5 * registerCount && zeros > 0)
            {
                estimate = registerCount * std::log(registerCount / static_cast<Float64>(zeros));
            }
            return estimate;
        }

        /// <summary>返回已钳制到 [4,16] 的精度 p。</summary>
        /// <returns>精度 p。</returns>
        [[nodiscard]] UInt32 Precision() const noexcept { return precision_; }

        /// <summary>清空所有寄存器，回到空估计器状态。</summary>
        void Reset() noexcept
        {
            /// <remarks>逐元素清零，避免为本单头文件额外引入 &lt;algorithm&gt;。</remarks>
            for (UInt8& value : registers_)
            {
                value = 0u;
            }
        }
    };
}
