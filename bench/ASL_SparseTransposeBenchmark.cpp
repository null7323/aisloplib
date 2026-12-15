// ============================================================================
//  bench/ASL_SparseTransposeBenchmark.cpp
//  SpMVTranspose（逐次随机写）vs 预转置 CSR + 顺序 SpMV
//
//  用法：./build.sh sparsetransposebench
//
//  说明
//  --------------------------------------------------------------------------
//  * 4096×4096 五对角矩阵（nnz = 20474）；
//  * 先校验 A^T x 与转置矩阵 SpMV 结果一致，再计时；
//  * 单次转置成本与重复 SpMV 的收益一起打印，便于判断盈亏平衡点；
//  * 只用于同机相对比较。
// ============================================================================

#include "../ASL/Numerics/SparseKernels.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace ASL;
using namespace ASL::Numerics;

namespace
{
    using Clock = std::chrono::high_resolution_clock;

    std::uint64_t NowNanoseconds()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

    template <typename Function>
    double BestMilliseconds(Function&& function, int repetitions)
    {
        double best = 1.0e300;
        for (int i = 0; i < repetitions; ++i)
        {
            const std::uint64_t begin = NowNanoseconds();
            function();
            const std::uint64_t end = NowNanoseconds();
            const double milliseconds = static_cast<double>(end - begin) / 1.0e6;
            if (milliseconds < best) { best = milliseconds; }
        }
        return best;
    }
}  // namespace

int main()
{
    constexpr SizeType Size = 4096;
    std::vector<Float64> values;
    std::vector<UInt32> columns;
    std::vector<UInt64> rowPtr(Size + 1, 0);
    for (SizeType row = 0; row < Size; ++row)
    {
        rowPtr[row] = values.size();
        for (int offset = -2; offset <= 2; ++offset)
        {
            const Int64 column = static_cast<Int64>(row) + offset;
            if (column < 0 || column >= static_cast<Int64>(Size))
            {
                continue;
            }
            values.push_back(static_cast<Float64>(offset + 3) * 0.25
                             + static_cast<Float64>(row % 7) * 0.01);
            columns.push_back(static_cast<UInt32>(column));
        }
    }
    rowPtr[Size] = values.size();

    std::vector<Float64> transposedValues;
    std::vector<UInt32> transposedColumns;
    std::vector<UInt64> transposedRowPtr;
    const double transposeOnceMs = BestMilliseconds([&]()
    {
        (void)SparseKernels::TransposeCsr(values.data(), columns.data(), rowPtr.data(),
                                         Size, Size, transposedValues,
                                         transposedColumns, transposedRowPtr);
    }, 1);

    std::vector<Float64> x(Size);
    for (SizeType i = 0; i < Size; ++i)
    {
        x[i] = static_cast<Float64>(static_cast<Int32>(i % 29u) - 14) * 0.1;
    }
    std::vector<Float64> direct(Size);
    std::vector<Float64> materialized(Size);
    if (!SparseKernels::SpMVTranspose(values.data(), columns.data(), rowPtr.data(),
                                      Size, Size, x.data(), direct.data())
        || !SparseKernels::SpMV(transposedValues.data(), transposedColumns.data(),
                                transposedRowPtr.data(), Size, Size, x.data(),
                                materialized.data()))
    {
        std::printf("[sparsetransposebench] 调用失败\n");
        return 1;
    }
    double maxDifference = 0.0;
    for (SizeType i = 0; i < Size; ++i)
    {
        const double difference = std::fabs(direct[i] - materialized[i]);
        if (difference > maxDifference) { maxDifference = difference; }
    }
    if (maxDifference > 1.0e-12)
    {
        std::printf("[sparsetransposebench] 结果不一致：%.2e\n", maxDifference);
        return 1;
    }

    constexpr int Repetitions = 200;
    const double directMs = BestMilliseconds([&]()
    {
        for (int repeat = 0; repeat < Repetitions; ++repeat)
        {
            (void)SparseKernels::SpMVTranspose(values.data(), columns.data(),
                                               rowPtr.data(), Size, Size,
                                               x.data(), direct.data());
        }
    }, 3);
    const double materializedMs = BestMilliseconds([&]()
    {
        for (int repeat = 0; repeat < Repetitions; ++repeat)
        {
            (void)SparseKernels::SpMV(transposedValues.data(), transposedColumns.data(),
                                      transposedRowPtr.data(), Size, Size,
                                      x.data(), materialized.data());
        }
    }, 3);

    const double directPerCall = directMs * 1000.0 / Repetitions;
    const double materializedPerCall = materializedMs * 1000.0 / Repetitions;
    const double breakEven = (materializedPerCall < directPerCall)
        ? transposeOnceMs * 1000.0 / (directPerCall - materializedPerCall)
        : 0.0;

    std::printf("ASL 转置 SpMV 基准（4096² 五对角，nnz = %zu，%d 次/组）\n",
                values.size(), Repetitions);
    std::printf("--------------------------------------------------------------\n");
    std::printf("逐次 SpMVTranspose : %9.3f ms   单次 %7.2f us\n",
                directMs, directPerCall);
    std::printf("预转置 + SpMV      : %9.3f ms   单次 %7.2f us   加速 %4.2fx\n",
                materializedMs, materializedPerCall,
                materializedPerCall > 0.0 ? directPerCall / materializedPerCall : 0.0);
    std::printf("一次转置成本       : %9.3f ms\n", transposeOnceMs);
    std::printf("盈亏平衡调用次数   : %9.0f 次\n", breakEven);
    std::printf("最大结果差 %.2e\n", maxDifference);
    std::printf("--------------------------------------------------------------\n");
    return 0;
}
