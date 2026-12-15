// ============================================================================
//  bench/ASL_SparseBenchmark.cpp
//  CSR 稀疏内核 vs 稠密基线：SpMV / SpMVTranspose / SpMM
//
//  用法：./build.sh sparsebench
//
//  说明
//  --------------------------------------------------------------------------
//  * 4096×4096 五对角带状矩阵（每行 5 个非零元），稠密存储约 134 MB；
//  * 同一矩阵分别用 CSR 与稠密行优先实现做向量乘，比较耗时；
//  * 先在 256×256 上抽样校验两者结果一致，再计时；
//  * 每项跑 5 遍取最小值，只用于同机相对比较。
// ============================================================================

#include "../ASL/Numerics/SparseKernels.h"

#include <chrono>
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

    /// <summary>构造五对角矩阵（稠密 + CSR 两种表示）。</summary>
    void BuildBanded(SizeType size, std::vector<Float64>& dense, std::vector<Float64>& values,
                     std::vector<UInt32>& columns, std::vector<UInt64>& rowPtr)
    {
        dense.assign(size * size, 0.0);
        values.clear();
        columns.clear();
        rowPtr.assign(size + 1, 0);
        for (SizeType row = 0; row < size; ++row)
        {
            rowPtr[row] = static_cast<UInt64>(values.size());
            for (int offset = -2; offset <= 2; ++offset)
            {
                const Int64 column = static_cast<Int64>(row) + offset;
                if (column < 0 || column >= static_cast<Int64>(size))
                {
                    continue;
                }
                const Float64 value = static_cast<Float64>(offset + 3) * 0.25
                    + static_cast<Float64>(row % 7) * 0.01;
                dense[row * size + static_cast<SizeType>(column)] = value;
                values.push_back(value);
                columns.push_back(static_cast<UInt32>(column));
            }
        }
        rowPtr[size] = static_cast<UInt64>(values.size());
    }

    /// <summary>稠密矩阵向量乘基线。</summary>
    void DenseSpMV(const std::vector<Float64>& dense, SizeType size,
                   const std::vector<Float64>& x, std::vector<Float64>& y)
    {
        for (SizeType row = 0; row < size; ++row)
        {
            Float64 sum = 0.0;
            const Float64* rowValues = dense.data() + row * size;
            for (SizeType column = 0; column < size; ++column)
            {
                sum += rowValues[column] * x[column];
            }
            y[row] = sum;
        }
    }

    /// <summary>稠密矩阵乘稠密矩阵（行优先）。</summary>
    void DenseSpMM(const std::vector<Float64>& a, SizeType rows, SizeType cols,
                   const std::vector<Float64>& b, SizeType denseColumns,
                   std::vector<Float64>& output)
    {
        for (SizeType row = 0; row < rows; ++row)
        {
            for (SizeType j = 0; j < denseColumns; ++j)
            {
                Float64 sum = 0.0;
                for (SizeType column = 0; column < cols; ++column)
                {
                    sum += a[row * cols + column] * b[column * denseColumns + j];
                }
                output[row * denseColumns + j] = sum;
            }
        }
    }
}  // namespace

int main()
{
    constexpr SizeType Size = 4096;
    constexpr SizeType DenseColumns = 8;

    std::vector<Float64> dense;
    std::vector<Float64> values;
    std::vector<UInt32> columns;
    std::vector<UInt64> rowPtr;
    BuildBanded(Size, dense, values, columns, rowPtr);

    std::vector<Float64> x(Size);
    for (SizeType i = 0; i < Size; ++i)
    {
        x[i] = static_cast<Float64>(static_cast<Int32>(i % 23u) - 11) * 0.1;
    }

    // 小规模抽样校验：稀疏与稠密逐项一致。
    {
        constexpr SizeType Small = 256;
        std::vector<Float64> smallDense;
        std::vector<Float64> smallValues;
        std::vector<UInt32> smallColumns;
        std::vector<UInt64> smallRowPtr;
        BuildBanded(Small, smallDense, smallValues, smallColumns, smallRowPtr);
        std::vector<Float64> smallX(Small);
        for (SizeType i = 0; i < Small; ++i)
        {
            smallX[i] = static_cast<Float64>(i % 13u) - 6.0;
        }
        std::vector<Float64> reference(Small);
        std::vector<Float64> actual(Small);
        DenseSpMV(smallDense, Small, smallX, reference);
        if (!SparseKernels::SpMV(smallValues.data(), smallColumns.data(), smallRowPtr.data(),
                                 Small, Small, smallX.data(), actual.data()))
        {
            std::printf("[sparsebench] SpMV 校验调用失败\n");
            return 1;
        }
        for (SizeType i = 0; i < Small; ++i)
        {
            if (actual[i] != reference[i])
            {
                std::printf("[sparsebench] SpMV 与稠密结果不一致：%zu\n",
                            static_cast<size_t>(i));
                return 1;
            }
        }
    }

    std::vector<Float64> y(Size);
    std::vector<Float64> transposed(Size);
    std::vector<Float64> sparseY(Size);

    const double denseMV = BestMilliseconds([&]()
    {
        DenseSpMV(dense, Size, x, y);
    }, 5);
    const double sparseMV = BestMilliseconds([&]()
    {
        (void)SparseKernels::SpMV(values.data(), columns.data(), rowPtr.data(),
                                  Size, Size, x.data(), sparseY.data());
    }, 5);

    std::vector<Float64> denseB(Size * DenseColumns);
    for (SizeType i = 0; i < denseB.size(); ++i)
    {
        denseB[i] = static_cast<Float64>(static_cast<Int32>(i % 17u) - 8) * 0.5;
    }
    std::vector<Float64> denseC(Size * DenseColumns);
    std::vector<Float64> sparseC(Size * DenseColumns);

    const double denseMM = BestMilliseconds([&]()
    {
        DenseSpMM(dense, Size, Size, denseB, DenseColumns, denseC);
    }, 5);
    const double sparseMM = BestMilliseconds([&]()
    {
        (void)SparseKernels::SpMM(values.data(), columns.data(), rowPtr.data(),
                                  Size, Size, denseB.data(), DenseColumns, sparseC.data());
    }, 5);

    const double transposeMs = BestMilliseconds([&]()
    {
        (void)SparseKernels::SpMVTranspose(values.data(), columns.data(), rowPtr.data(),
                                          Size, Size, x.data(), transposed.data());
    }, 5);

    std::printf("ASL 稀疏内核基准（4096x4096 五对角，nnz = %zu）\n",
                static_cast<size_t>(values.size()));
    std::printf("--------------------------------------------------------------\n");
    std::printf("SpMV 稠密行优先       : %9.3f ms   基线\n", denseMV);
    std::printf("SpMV CSR              : %9.3f ms   加速 %8.1fx\n",
                sparseMV, sparseMV > 0.0 ? denseMV / sparseMV : 0.0);
    std::printf("SpMM 稠密 8 列        : %9.3f ms   基线\n", denseMM);
    std::printf("SpMM CSR × 稠密 8 列  : %9.3f ms   加速 %8.1fx\n",
                sparseMM, sparseMM > 0.0 ? denseMM / sparseMM : 0.0);
    std::printf("SpMVTranspose CSR     : %9.3f ms\n", transposeMs);
    std::printf("--------------------------------------------------------------\n");
    std::printf("说明：收益主要来自 O(nnz) 与 O(n^2) 的复杂度差；\n");
    std::printf("      稠密基线受内存带宽限制，稀疏内核受间接寻址限制。\n");
    return 0;
}
