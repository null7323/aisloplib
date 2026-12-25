#pragma once

// ============================================================================
//  ASL/Diagnostics/Benchmark.h
//  微基准测试架（BenchmarkDotNet 的精简对应物）
//
//    * BenchmarkCaseResult —— 单个用例的统计（均值 / 中位数 / 分位数 /
//                             最小 / 最大 / 吞吐）
//    * BenchmarkRunner     —— 分批测量：预热 → N 批（每批固定迭代数）→
//                             统计批均值的中位数等；批间隔离 GC 影响
//                             （Reset 站点由调用方在用例里自行处理）。
//
//  测量方法（与 BenchmarkDotNet 的 Strategy 相似）：
//    * 每批运行 iterations 次被测调用，Stopwatch 计批总耗时；
//    * 批均值 = 批耗时 / 迭代数，作为一次"样本"；
//    * 报告基于批均值的分布（中位数 / P95 / 最小），比单次循环均值
//      抗干扰得多。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Stopwatch.h"
#include "../Time/TimeSpan.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace ASL::Diagnostics
{
    /// <summary>基准用例的统计结果。</summary>
    struct BenchmarkResult
    {
        /// <summary>用例名。</summary>
        String Name;
        /// <summary>每批迭代数。</summary>
        SizeType IterationsPerBatch = 0;
        /// <summary>实际批数。</summary>
        SizeType Batches = 0;
        /// <summary>批均值的中位数（纳秒 / 次调用）。</summary>
        double MedianNanoseconds = 0.0;
        /// <summary>批均值的均值。</summary>
        double MeanNanoseconds = 0.0;
        /// <summary>批均值最小值。</summary>
        double MinNanoseconds = 0.0;
        /// <summary>批均值最大值。</summary>
        double MaxNanoseconds = 0.0;
        /// <summary>95 分位批均值。</summary>
        double P95Nanoseconds = 0.0;
        /// <summary>标准差（批均值）。</summary>
        double StandardDeviation = 0.0;
        /// <summary>按中位数折算的每秒调用次数。</summary>
        double OperationsPerSecond = 0.0;
    };

    /// <summary>基准选项。</summary>
    struct BenchmarkOptions
    {
        /// <summary>预热迭代数（不计入统计）。</summary>
        SizeType WarmupIterations = 64;
        /// <summary>每批迭代数。</summary>
        SizeType IterationsPerBatch = 256;
        /// <summary>批数（决定统计样本量）。</summary>
        SizeType Batches = 12;
    };

    /// <summary>基准执行器。</summary>
    class BenchmarkRunner final
    {
    public:
        /// <summary>禁用实例化，运行入口是静态函数。</summary>
        BenchmarkRunner() = delete;

        /// <summary>运行一个基准用例。fn(iterationIndex) 会被反复调用。</summary>
        /// <typeparam name="TCallback">可调用对象（接受 SizeType 迭代下标）。</typeparam>
        /// <param name="name">用例名。</param>
        /// <param name="callback">被测操作。</param>
        /// <param name="options">选项。</param>
        /// <returns>统计结果。</returns>
        template <typename TCallback>
        [[nodiscard]] static BenchmarkResult Run(const StringView& name, TCallback callback,
                                                 const BenchmarkOptions& options = BenchmarkOptions())
        {
            // 预热（JIT / 缓存 / 分支预测）
            for (SizeType index = 0; index < options.WarmupIterations; ++index)
            {
                callback(index);
            }

            Collections::List<double> samples;
            samples.Reserve(options.Batches);

            for (SizeType batch = 0; batch < options.Batches; ++batch)
            {
                Stopwatch watch;
                watch.Restart();
                for (SizeType index = 0; index < options.IterationsPerBatch; ++index)
                {
                    callback(batch * options.IterationsPerBatch + index);
                }
                watch.Stop();
                // 批均值（纳秒 / 次）；最小分辨率为 100ns tick，
                // 极快的用例按 1 tick 下限计，避免 0 值破坏统计
                const Int64 ticks = watch.ElapsedTicks();
                const double batchNanoseconds =
                    static_cast<double>((ticks > 0) ? ticks : 1) * 100.0 /
                    static_cast<double>(options.IterationsPerBatch);
                samples.PushBack(batchNanoseconds);
            }

            return Summarize(name, samples, options.IterationsPerBatch, options.Batches);
        }

        /// <summary>对照两个用例：返回 faster 相对 slower 的加速比（≥1）。</summary>
        /// <param name="baseline">基准用例结果。</param>
        /// <param name="candidate">候选用例结果。</param>
        /// <returns>加速比（baseline.Median / candidate.Median）。</returns>
        [[nodiscard]] static double Speedup(const BenchmarkResult& baseline,
                                            const BenchmarkResult& candidate) noexcept
        {
            if (candidate.MedianNanoseconds <= 0.0)
            {
                return 0.0;
            }
            return baseline.MedianNanoseconds / candidate.MedianNanoseconds;
        }

    private:
        /// <summary>汇总批均值样本。</summary>
        /// <param name="name">用例名。</param>
        /// <param name="samples">批均值样本（纳秒 / 次）。</param>
        /// <param name="iterations">每批迭代数。</param>
        /// <param name="batches">批数。</param>
        /// <returns>统计结果。</returns>
        [[nodiscard]] static BenchmarkResult Summarize(const StringView& name,
                                                       Collections::List<double>& samples,
                                                       SizeType iterations, SizeType batches)
        {
            BenchmarkResult result;
            result.Name = String(name);
            result.IterationsPerBatch = iterations;
            result.Batches = batches;
            if (samples.IsEmpty())
            {
                return result;
            }
            Collections::List<double> sorted = samples;
            Sort(sorted);

            double sum = 0.0;
            for (SizeType index = 0; index < sorted.Count(); ++index)
            {
                sum += sorted[index];
            }
            const double count = static_cast<double>(sorted.Count());
            result.MeanNanoseconds = sum / count;
            result.MinNanoseconds = sorted[0];
            result.MaxNanoseconds = sorted[sorted.Count() - 1];
            result.MedianNanoseconds =
                (sorted.Count() % 2 == 1)
                    ? sorted[sorted.Count() / 2]
                    : (sorted[sorted.Count() / 2 - 1] + sorted[sorted.Count() / 2]) / 2.0;
            // P95：取上 95% 位置（线性插值）
            const double position95 = 0.95 * static_cast<double>(sorted.Count() - 1);
            const SizeType lower = static_cast<SizeType>(position95);
            const SizeType upper = static_cast<SizeType>(position95 + 1.0);
            if (upper >= sorted.Count())
            {
                result.P95Nanoseconds = sorted[sorted.Count() - 1];
            }
            else
            {
                const double fraction = position95 - static_cast<double>(lower);
                result.P95Nanoseconds = sorted[lower] * (1.0 - fraction) +
                                        sorted[upper] * fraction;
            }
            // 标准差
            double varianceSum = 0.0;
            for (SizeType index = 0; index < sorted.Count(); ++index)
            {
                const double difference = sorted[index] - result.MeanNanoseconds;
                varianceSum += difference * difference;
            }
            result.StandardDeviation = std::sqrt(varianceSum / count);
            result.OperationsPerSecond =
                result.MedianNanoseconds > 0.0
                    ? 1.0e9 / result.MedianNanoseconds
                    : 0.0;
            return result;
        }

        /// <summary>插入排序（样本量小，稳定且无额外分配）。</summary>
        /// <param name="values">样本列表（就地排序）。</param>
        static void Sort(Collections::List<double>& values)
        {
            for (SizeType index = 1; index < values.Count(); ++index)
            {
                const double key = values[index];
                SizeType hole = index;
                while (hole > 0 && values[hole - 1] > key)
                {
                    values[hole] = values[hole - 1];
                    --hole;
                }
                values[hole] = key;
            }
        }

        public:
        /// <summary>查表取 4 位值的十六进制小写字符。</summary>
        /// <param name="value">低 4 位有效的值。</param>
        /// <returns>对应十六进制字符。</returns>
        [[nodiscard]] static char LoHexDigit(UInt8 value) noexcept
        {
            static constexpr char kDigits[] = "0123456789abcdef"; return kDigits[value & 0x0Fu];
        }

        /// <summary>十六进制字符转 4 位值；非法字符返回 255。</summary>
        /// <param name="value">十六进制字符。</param>
        /// <returns>0 到 15 的值或 255。</returns>
        [[nodiscard]] static UInt8 FromHexDigit(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return static_cast<UInt8>(value - '0'); }
            if (value >= 'a' && value <= 'f') { return static_cast<UInt8>(value - 'a' + 10); }
            if (value >= 'A' && value <= 'F') { return static_cast<UInt8>(value - 'A' + 10); }
            return 255u;
        }

        /// <summary>分支友好的十进制位数计算（按 10 的幂二分）。</summary>
        /// <param name="value">无符号整数。</param>
        /// <returns>十进制位数，0 返回 1。</returns>
        [[nodiscard]] static SizeType DecimalDigits(UInt64 value) noexcept
        {
            if (value < 10ull) { return 1; }
            SizeType digits = 1;
            UInt64 threshold = 10ull;
            while (value >= threshold && threshold <= 10000000000000000000ull / 10ull)
            {
                ++digits;
                threshold *= 10ull;
            }
            return digits;
        }

        /// <summary>把无符号整数写成十进制字节序列（不写结尾空字符）。</summary>
        /// <param name="value">无符号整数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">缓冲区容量。</param>
        /// <returns>实际写入字符数；容量不足返回 0。</returns>
        [[nodiscard]] static SizeType WriteDecimal(UInt64 value, char* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            const SizeType digits = DecimalDigits(value);
            if (digits > capacity) { return 0; }
            for (SizeType i = digits; i > 0; --i)
            {
                output[i - 1] = static_cast<char>('0' + value % 10ull);
                value /= 10ull;
            }
            return digits;
        }

        /// <summary>解析十进制数字前缀，遇到非数字停止。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">输入长度。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>消费的字符数。</returns>
        [[nodiscard]] static SizeType ParseDecimalPrefix(const char* text, SizeType length, UInt64& value) noexcept
        {
            value = 0;
            if (text == nullptr) { return 0; }
            SizeType index = 0;
            for (; index < length; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { break; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (value > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { break; }
                value = value * 10ull + digit;
            }
            return index;
        }

    };
}  // namespace ASL::Diagnostics
