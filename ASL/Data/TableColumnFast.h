// ============================================================================
//  ASL/Data/TableColumnFast.h
//  数值列统计快速路径：最小/最大/总和/均值/总体方差单遍或两遍计算
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  表格分析、监控指标与数据质量概览需要对 Int64 列做基础统计。逐列调用
//  多个通用算法会产生多趟遍历；本文件一次遍历得到最小/最大/总和，再以
//  第二遍计算总体方差（避免 E[x^2]-E[x]^2 在均值大、方差小时灾难性抵消），
//  全部写入调用方提供的 Stats 结构，空列给出确定零值。
// ============================================================================
#ifndef ASL_DATA_TABLECOLUMNFAST_H
#define ASL_DATA_TABLECOLUMNFAST_H

#include "../Core/Types.h"

namespace ASL::Data
{
    /// <summary>数值列统计计算器。</summary>
    class TableColumnFast final
    {
    public:
        /// <summary>整列描述统计结果。</summary>
        struct Stats
        {
            /// <summary>样本元素个数。</summary>
            SizeType Count = 0;
            /// <summary>最小值（空列为 0）。</summary>
            Int64 Min = 0;
            /// <summary>最大值（空列为 0）。</summary>
            Int64 Max = 0;
            /// <summary>元素总和（模 2^64 环绕语义，Int64 精确累加可能溢出）。</summary>
            Int64 Sum = 0;
            /// <summary>算术均值（空列为 0）。</summary>
            double Mean = 0.0;
            /// <summary>总体方差（除以 Count；空列/单元素为 0）。</summary>
            double Variance = 0.0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        TableColumnFast() = delete;

        /// <summary>计算列的基础统计信息。</summary>
        /// <param name="data">Int64 数据数组（count 为 0 时可为空）。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">统计结果（覆盖写入）。</param>
        static void Analyze(const Int64* data, SizeType count, Stats& output)
        {
            Stats result;
            result.Count = count;
            if (data == nullptr || count == 0)
            {
                output = result;
                return;
            }
            Int64 minimum = data[0];
            Int64 maximum = data[0];
            Int64 sum = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                const Int64 value = data[i];
                if (value < minimum) { minimum = value; }
                if (value > maximum) { maximum = value; }
                sum = static_cast<Int64>(static_cast<UInt64>(sum) +
                                         static_cast<UInt64>(value));
            }
            result.Min = minimum;
            result.Max = maximum;
            result.Sum = sum;
            const double mean = static_cast<double>(sum) / static_cast<double>(count);
            result.Mean = mean;
            double squared = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double difference = static_cast<double>(data[i]) - mean;
                squared += difference * difference;
            }
            result.Variance = squared / static_cast<double>(count);
            output = result;
        }

        /// <summary>计算数组元素总和。</summary>
        /// <param name="data">数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>总和；空数组返回 0。</returns>
        [[nodiscard]] static Int64 Sum(const Int64* data, SizeType count) noexcept
        {
            Int64 sum = 0;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                sum = static_cast<Int64>(static_cast<UInt64>(sum) +
                                         static_cast<UInt64>(data[i]));
            }
            return sum;
        }

        /// <summary>计算数组算术均值。</summary>
        /// <param name="data">数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>均值；空数组返回 0。</returns>
        [[nodiscard]] static double Mean(const Int64* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0.0; }
            return static_cast<double>(Sum(data, count)) / static_cast<double>(count);
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_TABLECOLUMNFAST_H
