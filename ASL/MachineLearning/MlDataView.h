#pragma once

// ============================================================================
//  ASL/MachineLearning/MlDataView.h
//  MlDataView —— 监督学习用的内存表格
//
//  与 ML.NET 的对应关系
//  --------------------------------------------------------------------------
//    ML.NET 的 IDataView 是列式 + 惰性求值的通用数据管道；本库是 header-only
//    的轻量数值层，因此这里实现为「行式特征矩阵 + 标签列」的 JIT 内存表，
//    保留最常用的几个数据操作：TrainTestSplit / Shuffle / CrossValidationFold /
//    Filter / GetColumn。所有随机过程都接受 seed，结果可复现。
//
//  命名：本体已有 ASL::Data::DataView（.NET DataTable 的视图）。为避免
//  `using namespace` 时的歧义，这里叫 MlDataView。
//
//  约定
//  --------------------------------------------------------------------------
//    * 每行是一个 Float64 特征向量，所有行维度必须一致；
//    * 标签也是 Float64：分类用 0/1/2…，回归用任意实数，聚类可填 0；
//    * Fit / Transform 系列接口都接受 const MlDataView&，不修改输入。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Convert.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <initializer_list>
#include <random>
#include <utility>

namespace ASL::MachineLearning
{
    /// <summary>监督学习数据表：特征矩阵 + 标签列。</summary>
    class MlDataView final
    {
    public:
        /// <summary>一行特征。</summary>
        using Row = Collections::List<Float64>;

    private:
        /// <summary>特征矩阵（行式）。</summary>
        Collections::List<Row> rows_;
        /// <summary>标签列。</summary>
        Collections::List<Float64> labels_;
        /// <summary>特征列名（可为空）。</summary>
        Collections::List<String> featureNames_;
        /// <summary>特征维度。</summary>
        SizeType featureCount_ = 0;

        /// <summary>把索引序列对应的行复制到新表。</summary>
        /// <param name="indices">行索引序列。</param>
        /// <returns>子集表。</returns>
        [[nodiscard]] MlDataView Subset(const Collections::List<SizeType>& indices) const
        {
            MlDataView result;
            result.featureCount_ = featureCount_;
            result.featureNames_ = featureNames_;
            const SizeType indicesCount = indices.Count();
            for (SizeType i = 0; i < indicesCount; ++i)
            {
                result.rows_.Add(rows_[indices[i]]);
                result.labels_.Add(labels_[indices[i]]);
            }
            return result;
        }

    public:
        /// <summary>构造空表。</summary>
        MlDataView() = default;

        /// <summary>追加一行（List 版本）。</summary>
        /// <param name="features">特征向量。</param>
        /// <param name="label">标签。</param>
        void Add(const Row& features, Float64 label)
        {
            if (featureCount_ == 0)
            {
                featureCount_ = features.Count();
            }
            if (features.Count() != featureCount_)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("features");
            }
            rows_.Add(features);
            labels_.Add(label);
        }

        /// <summary>追加一行（初始化列表版本）。</summary>
        /// <param name="features">特征向量。</param>
        /// <param name="label">标签。</param>
        void Add(std::initializer_list<Float64> features, Float64 label)
        {
            Add(Row(features), label);
        }

        /// <summary>行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return rows_.Count();
        }

        /// <summary>是否为空表。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return rows_.IsEmpty();
        }

        /// <summary>特征维度。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] SizeType FeatureCount() const noexcept
        {
            return featureCount_;
        }

        /// <summary>读取某行特征。</summary>
        /// <param name="row">行下标。</param>
        /// <returns>特征向量。</returns>
        [[nodiscard]] const Row& Features(SizeType row) const
        {
            return rows_[row];
        }

        /// <summary>读取某个特征值。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>特征值。</returns>
        [[nodiscard]] Float64 At(SizeType row, SizeType column) const
        {
            return rows_[row][column];
        }

        /// <summary>读取某行标签。</summary>
        /// <param name="row">行下标。</param>
        /// <returns>标签。</returns>
        [[nodiscard]] Float64 Label(SizeType row) const
        {
            return labels_[row];
        }

        /// <summary>全部标签（只读）。</summary>
        /// <returns>标签列。</returns>
        [[nodiscard]] const Collections::List<Float64>& Labels() const noexcept
        {
            return labels_;
        }

        /// <summary>取出某一列的全部值。</summary>
        /// <param name="column">列下标。</param>
        /// <returns>列向量。</returns>
        [[nodiscard]] Row GetColumn(SizeType column) const
        {
            Row result;
            const SizeType rows_Count = rows_.Count();
            for (SizeType i = 0; i < rows_Count; ++i)
            {
                result.Add(rows_[i][column]);
            }
            return result;
        }

        /// <summary>设置特征名（数量应等于 FeatureCount()）。</summary>
        /// <param name="names">列名。</param>
        void SetFeatureNames(const Collections::List<String>& names)
        {
            featureNames_ = names;
        }

        /// <summary>读取特征名。</summary>
        /// <returns>列名列表。</returns>
        [[nodiscard]] const Collections::List<String>& FeatureNames() const noexcept
        {
            return featureNames_;
        }

        /// <summary>Fisher-Yates 洗牌（确定性，同 seed 同结果）。</summary>
        /// <param name="seed">随机种子。</param>
        /// <returns>洗牌后的新表。</returns>
        [[nodiscard]] MlDataView Shuffled(UInt32 seed) const
        {
            Collections::List<SizeType> indices;
            const SizeType rows_Count = rows_.Count();
            for (SizeType i = 0; i < rows_Count; ++i)
            {
                indices.Add(i);
            }
            std::mt19937 generator(seed);
            for (SizeType i = indices.Count(); i > 1; --i)
            {
                std::uniform_int_distribution<SizeType> distribution(0, i - 1);
                const SizeType pick = distribution(generator);
                const SizeType temp = indices[i - 1];
                indices[i - 1] = indices[pick];
                indices[pick] = temp;
            }
            return Subset(indices);
        }

        /// <summary>按比例划分训练集 / 测试集（先洗牌）。</summary>
        /// <param name="testFraction">测试集比例，自动夹到 [0,1]。</param>
        /// <param name="training">训练集输出。</param>
        /// <param name="testing">测试集输出。</param>
        /// <param name="seed">随机种子。</param>
        void Split(Float64 testFraction, MlDataView& training, MlDataView& testing,
                   UInt32 seed = 42) const
        {
            MlDataView shuffled = Shuffled(seed);
            if (testFraction < 0.0) { testFraction = 0.0; }
            if (testFraction > 1.0) { testFraction = 1.0; }
            const SizeType testCount = static_cast<SizeType>(shuffled.Count() * testFraction);
            training = MlDataView();
            testing = MlDataView();
            for (SizeType i = 0; i < shuffled.Count(); ++i)
            {
                if (i < testCount)
                {
                    testing.Add(shuffled.Features(i), shuffled.Label(i));
                }
                else
                {
                    training.Add(shuffled.Features(i), shuffled.Label(i));
                }
            }
            training.SetFeatureNames(featureNames_);
            testing.SetFeatureNames(featureNames_);
        }

        /// <summary>取 k 折交叉验证中的第 foldIndex 折（fold 为测试集）。</summary>
        /// <param name="folds">折数，至少 2。</param>
        /// <param name="foldIndex">折下标 [0, folds)。</param>
        /// <param name="training">训练集输出。</param>
        /// <param name="testing">验证集输出。</param>
        /// <param name="seed">随机种子。</param>
        void CrossValidationFold(SizeType folds, SizeType foldIndex, MlDataView& training,
                                 MlDataView& testing, UInt32 seed = 42) const
        {
            if (folds < 2 || foldIndex >= folds)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("folds/foldIndex");
            }
            MlDataView shuffled = Shuffled(seed);
            training = MlDataView();
            testing = MlDataView();
            for (SizeType i = 0; i < shuffled.Count(); ++i)
            {
                if (i % folds == foldIndex)
                {
                    testing.Add(shuffled.Features(i), shuffled.Label(i));
                }
                else
                {
                    training.Add(shuffled.Features(i), shuffled.Label(i));
                }
            }
            training.SetFeatureNames(featureNames_);
            testing.SetFeatureNames(featureNames_);
        }

        template <typename Predicate>
        /// <summary>按标签谓词筛选行。</summary>
        /// <param name="predicate">接收 (features, label) 的谓词。</param>
        /// <returns>新表。</returns>
        [[nodiscard]] MlDataView Filter(Predicate predicate) const
        {
            MlDataView result;
            result.SetFeatureNames(featureNames_);
            const SizeType rows_Count = rows_.Count();
            for (SizeType i = 0; i < rows_Count; ++i)
            {
                if (predicate(rows_[i], labels_[i]))
                {
                    result.Add(rows_[i], labels_[i]);
                }
            }
            return result;
        }

        /// <summary>简短的 schema 描述。</summary>
        /// <returns>"rows x features (labeled)" 形式文本。</returns>
        [[nodiscard]] String Describe() const
        {
            String text = Runtime::Convert::ToString(static_cast<UInt64>(Count()));
            text.PushBack('x');
            text.Append(Runtime::Convert::ToString(static_cast<UInt64>(FeatureCount())));
            text.Append(String(" features"));
            return text;
        }
    };
}
