#pragma once

// ============================================================================
//  ASL/MachineLearning/Transforms.h
//  特征变换（对应 ML.NET TransformsCatalog 的数值/类别预处理）
//
//  共同约定
//  --------------------------------------------------------------------------
//    * 都是「先 Fit 再 Transform」的两段式，Fit 只读数据表、保存每列统计量；
//      Transform 不修改输入，返回新的行 / 表。这对应 IEstimator.Fit →
//      ITransformer.Transform，便于把训练集上拟合的统计量复用到测试集
//      （避免数据泄漏）。
//    * 常量列（极差 / 标准差为 0）变换成 0，不产生 NaN 或除零。
//    * NaN 视为缺失值，只有 MissingValueImputer 会替换它。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"

#include <cmath>

namespace ASL::MachineLearning
{
    /// <summary>把每列线性缩放到 [0,1]。</summary>
    class MinMaxNormalizer final
    {
    private:
        /// <summary>每列最小值。</summary>
        MlDataView::Row minimum_;
        /// <summary>每列最大值。</summary>
        MlDataView::Row maximum_;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>从数据表统计每列的最小/最大值。</summary>
        /// <param name="data">训练数据。</param>
        void Fit(const MlDataView& data)
        {
            const SizeType columns = data.FeatureCount();
            minimum_ = MlDataView::Row();
            maximum_ = MlDataView::Row();
            for (SizeType c = 0; c < columns; ++c)
            {
                Float64 low = 0.0;
                Float64 high = 0.0;
                bool seen = false;
                for (SizeType r = 0; r < data.Count(); ++r)
                {
                    const Float64 value = data.At(r, c);
                    if (std::isnan(value)) { continue; }
                    if (!seen) { low = value; high = value; seen = true; }
                    else
                    {
                        if (value < low) { low = value; }
                        if (value > high) { high = value; }
                    }
                }
                minimum_.Add(low);
                maximum_.Add(high);
            }
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已拟合时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>每列最小值。</summary>
        /// <returns>最小值向量。</returns>
        [[nodiscard]] const MlDataView::Row& Minimum() const noexcept { return minimum_; }

        /// <summary>每列最大值。</summary>
        /// <returns>最大值向量。</returns>
        [[nodiscard]] const MlDataView::Row& Maximum() const noexcept { return maximum_; }

        /// <summary>变换单行。</summary>
        /// <param name="row">原始特征。</param>
        /// <returns>缩放后的特征。</returns>
        [[nodiscard]] MlDataView::Row Transform(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != minimum_.Count())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("MinMaxNormalizer is not fitted");
            }
            MlDataView::Row result;
            const SizeType rowCount = row.Count();
            for (SizeType c = 0; c < rowCount; ++c)
            {
                const Float64 span = maximum_[c] - minimum_[c];
                result.Add(span == 0.0 ? 0.0 : (row[c] - minimum_[c]) / span);
            }
            return result;
        }

        /// <summary>变换整表（保留标签）。</summary>
        /// <param name="data">数据表。</param>
        /// <returns>新表。</returns>
        [[nodiscard]] MlDataView Transform(const MlDataView& data) const
        {
            MlDataView result;
            const SizeType dataCount = data.Count();
            for (SizeType r = 0; r < dataCount; ++r)
            {
                result.Add(Transform(data.Features(r)), data.Label(r));
            }
            result.SetFeatureNames(data.FeatureNames());
            return result;
        }
    };

    /// <summary>标准化（z-score）：每列减去均值、除以总体标准差。</summary>
    class MeanVarianceNormalizer final
    {
    private:
        /// <summary>每列均值。</summary>
        MlDataView::Row mean_;
        /// <summary>每列总体标准差。</summary>
        MlDataView::Row deviation_;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>从数据表统计每列均值与总体标准差（忽略 NaN）。</summary>
        /// <param name="data">训练数据。</param>
        void Fit(const MlDataView& data)
        {
            const SizeType columns = data.FeatureCount();
            mean_ = MlDataView::Row();
            deviation_ = MlDataView::Row();
            for (SizeType c = 0; c < columns; ++c)
            {
                Float64 sum = 0.0;
                SizeType count = 0;
                for (SizeType r = 0; r < data.Count(); ++r)
                {
                    const Float64 value = data.At(r, c);
                    if (std::isnan(value)) { continue; }
                    sum += value;
                    ++count;
                }
                const Float64 average = count == 0 ? 0.0 : sum / static_cast<Float64>(count);
                Float64 squareSum = 0.0;
                for (SizeType r = 0; r < data.Count(); ++r)
                {
                    const Float64 value = data.At(r, c);
                    if (std::isnan(value)) { continue; }
                    const Float64 delta = value - average;
                    squareSum += delta * delta;
                }
                mean_.Add(average);
                deviation_.Add(count == 0 ? 0.0 : std::sqrt(squareSum / static_cast<Float64>(count)));
            }
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已拟合时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>每列均值。</summary>
        /// <returns>均值向量。</returns>
        [[nodiscard]] const MlDataView::Row& Mean() const noexcept { return mean_; }

        /// <summary>每列总体标准差。</summary>
        /// <returns>标准差向量。</returns>
        [[nodiscard]] const MlDataView::Row& StandardDeviation() const noexcept { return deviation_; }

        /// <summary>变换单行。</summary>
        /// <param name="row">原始特征。</param>
        /// <returns>标准化后的特征。</returns>
        [[nodiscard]] MlDataView::Row Transform(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != mean_.Count())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("MeanVarianceNormalizer is not fitted");
            }
            MlDataView::Row result;
            const SizeType rowCount = row.Count();
            for (SizeType c = 0; c < rowCount; ++c)
            {
                result.Add(deviation_[c] == 0.0 ? 0.0 : (row[c] - mean_[c]) / deviation_[c]);
            }
            return result;
        }

        /// <summary>变换整表（保留标签）。</summary>
        /// <param name="data">数据表。</param>
        /// <returns>新表。</returns>
        [[nodiscard]] MlDataView Transform(const MlDataView& data) const
        {
            MlDataView result;
            const SizeType dataCount = data.Count();
            for (SizeType r = 0; r < dataCount; ++r)
            {
                result.Add(Transform(data.Features(r)), data.Label(r));
            }
            result.SetFeatureNames(data.FeatureNames());
            return result;
        }
    };

    /// <summary>用列均值填补缺失值（NaN）。</summary>
    class MissingValueImputer final
    {
    private:
        /// <summary>每列（忽略 NaN 后的）均值。</summary>
        MlDataView::Row mean_;

    public:
        /// <summary>统计每列均值。</summary>
        /// <param name="data">训练数据。</param>
        void Fit(const MlDataView& data)
        {
            mean_ = MlDataView::Row();
            for (SizeType c = 0; c < data.FeatureCount(); ++c)
            {
                Float64 sum = 0.0;
                SizeType count = 0;
                for (SizeType r = 0; r < data.Count(); ++r)
                {
                    const Float64 value = data.At(r, c);
                    if (std::isnan(value)) { continue; }
                    sum += value;
                    ++count;
                }
                mean_.Add(count == 0 ? 0.0 : sum / static_cast<Float64>(count));
            }
        }

        /// <summary>把 NaN 换成对应列的均值。</summary>
        /// <param name="row">原始特征。</param>
        /// <returns>填补后的特征。</returns>
        [[nodiscard]] MlDataView::Row Transform(const MlDataView::Row& row) const
        {
            MlDataView::Row result;
            const SizeType rowCount = row.Count();
            for (SizeType c = 0; c < rowCount; ++c)
            {
                result.Add(std::isnan(row[c]) ? mean_[c] : row[c]);
            }
            return result;
        }
    };

    /// <summary>离散类别 → one-hot 向量（类别按升序编号）。</summary>
    class OneHotEncoder final
    {
    private:
        /// <summary>已拟合的类别值（升序）。</summary>
        MlDataView::Row categories_;

    public:
        /// <summary>从一列数值中学习类别集合。</summary>
        /// <param name="column">类别列。</param>
        void Fit(const MlDataView::Row& column)
        {
            categories_ = column;
            // 简单插入排序（类别数通常很少），避免依赖算法库的 sort
            for (SizeType i = 1; i < categories_.Count(); ++i)
            {
                const Float64 value = categories_[i];
                SizeType j = i;
                while (j > 0 && categories_[j - 1] > value)
                {
                    categories_[j] = categories_[j - 1];
                    --j;
                }
                categories_[j] = value;
            }
            SizeType unique = 0;
            for (SizeType i = 0; i < categories_.Count(); ++i)
            {
                if (unique == 0 || categories_[i] != categories_[unique - 1])
                {
                    categories_[unique++] = categories_[i];
                }
            }
            // List::RemoveAt 接受 Int32；显式收窄避免 MSVC C4267（类别数很小）
            while (categories_.Count() > unique)
            {
                categories_.RemoveAt(static_cast<Int32>(categories_.Count() - 1));
            }
        }

        /// <summary>类别数量。</summary>
        /// <returns>类别数。</returns>
        [[nodiscard]] SizeType CategoryCount() const noexcept { return categories_.Count(); }

        /// <summary>把一个类别值编码成 one-hot 向量；未知类别返回全 0。</summary>
        /// <param name="value">类别值。</param>
        /// <returns>长度等于类别数的向量。</returns>
        [[nodiscard]] MlDataView::Row Encode(Float64 value) const
        {
            MlDataView::Row result;
            const SizeType categories_Count = categories_.Count();
            for (SizeType i = 0; i < categories_Count; ++i)
            {
                result.Add(categories_[i] == value ? 1.0 : 0.0);
            }
            return result;
        }

        /// <summary>把表中某一列展开成若干 one-hot 列。</summary>
        /// <param name="data">数据表。</param>
        /// <param name="column">要展开的列下标。</param>
        /// <returns>新表（其它列原样保留）。</returns>
        [[nodiscard]] MlDataView TransformColumn(const MlDataView& data, SizeType column) const
        {
            if (column >= data.FeatureCount())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("column");
            }
            MlDataView result;
            const SizeType dataCount = data.Count();
            for (SizeType r = 0; r < dataCount; ++r)
            {
                MlDataView::Row row;
                for (SizeType c = 0; c < data.FeatureCount(); ++c)
                {
                    if (c == column)
                    {
                        const MlDataView::Row encoded = Encode(data.At(r, c));
                        for (SizeType k = 0; k < encoded.Count(); ++k) { row.Add(encoded[k]); }
                    }
                    else
                    {
                        row.Add(data.At(r, c));
                    }
                }
                result.Add(row, data.Label(r));
            }
            return result;
        }
    };

    /// <summary>二次多项式特征展开（含常数项、平方项、交叉项）。</summary>
    class PolynomialFeatures final
    {
    public:
        /// <summary>展开一行特征。</summary>
        /// <param name="row">原始特征。</param>
        /// <param name="degree">1 = 常数 + 线性项；2（默认）再加平方与交叉项。</param>
        /// <returns>展开后的特征。</returns>
        [[nodiscard]] static MlDataView::Row Expand(const MlDataView::Row& row, SizeType degree = 2)
        {
            MlDataView::Row result;
            result.Add(1.0);                  // 常数项（截距）
            for (SizeType i = 0; i < row.Count(); ++i)
            {
                result.Add(row[i]);
            }
            if (degree >= 2)
            {
                for (SizeType i = 0; i < row.Count(); ++i)
                {
                    for (SizeType j = i; j < row.Count(); ++j)
                    {
                        result.Add(row[i] * row[j]);
                    }
                }
            }
            return result;
        }
    };
}
