#pragma once

/// <summary>
/// ASL/MachineLearning/Pipeline.h —— 把若干「变换器」串联、末端接一个「估计器」，
/// 对应 ML.NET 的 EstimatorChain / sklearn 的 Pipeline。
/// </summary>
/// <remarks>
/// 为什么单独成模块：Fit→Transform 的预处理与 Fit→Predict 的训练在业务上总是成对出现，
/// 把它们绑成一条链可以避免调用方手写"先变换整表、再训练"的重复样板代码。
/// </remarks>

#include "../Core/Types.h"
#include "MlDataView.h"

#include <utility>

namespace ASL::MachineLearning
{
    /// <summary>
    /// 类型安全的流水线：先用一个变换器预处理特征，再用一个估计器拟合与预测。
    /// </summary>
    /// <remarks>
    /// 为什么用类模板而不是类型擦除/虚继承：ASL 的约定是"零隐藏开销"，模板让
    /// Transform / Predict 全部内联并可静态展开，避免虚表分派与堆分配。
    /// 为什么只接一个变换器：ASL 现有变换器统一暴露 Fit + Transform(Row)，
    /// 串联多个变换器可由调用方自行嵌套 Pipeline；此处提供最小且无歧义的骨架。
    /// </remarks>
    template <typename TTransformer, typename TEstimator>
    class Pipeline final
    {
    private:
        /// <summary>预处理用的变换器（按值持有，随 Pipeline 一起 move）。</summary>
        TTransformer transformer_;

        /// <summary>末端估计器/模型。</summary>
        TEstimator estimator_;

        /// <summary>
        /// 流水线自身的拟合标记。为什么不直接返回 Transformer().IsFitted() &amp;&amp;
        /// Estimator().IsFitted()：那会要求任意 TTransformer/TEstimator 都必须提供
        /// IsFitted()（如 OneHotEncoder 就没有），限制泛用性；Fit 成功即两者都已拟合。
        /// </summary>
        bool fitted_ = false;

        /// <summary>
        /// 把数据表逐行经过变换器，生成供估计器训练/预测用的新表。
        /// </summary>
        /// <remarks>
        /// 为什么逐行调用 Transform(Row) 而不依赖整表 Transform 重载：变换器的接口契约是
        /// Transform(Row)，逐行构造只依赖该契约；同时保留标签与特征名，使估计器拿到的表
        /// 与原表结构一致。
        /// </remarks>
        /// <param name="data">原始数据表。</param>
        /// <returns>变换后的数据表（标签不变）。</returns>
        [[nodiscard]] MlDataView TransformData(const MlDataView& data) const
        {
            MlDataView transformed;
            const SizeType dataCount = data.Count();
            for (SizeType i = 0; i < dataCount; ++i)
            {
                transformed.Add(transformer_.Transform(data.Features(i)), data.Label(i));
            }
            transformed.SetFeatureNames(data.FeatureNames());
            return transformed;
        }

    public:
        /// <summary>用 move 保存变换器与估计器，避免对可能较重的模型做拷贝。</summary>
        /// <param name="transformer">预处理变换器。</param>
        /// <param name="estimator">末端估计器。</param>
        explicit Pipeline(TTransformer transformer, TEstimator estimator)
            : transformer_(std::move(transformer)), estimator_(std::move(estimator)) {}

        /// <summary>
        /// 拟合流水线：拟合变换器 → 变换整表 → 用估计器自身的默认 options 拟合模型。
        /// </summary>
        /// <remarks>
        /// 为什么不提供"默认 options 对象"：现有估计器把 options 类型写在 Fit 的默认实参里
        /// （如 LinearModelOptions），并没有 OptionsType 别名；此处直接转调 estimator_.Fit(
        /// transformed)，让估计器自己提供默认值，从而不必臆造一个不存在的类型。
        /// </remarks>
        /// <param name="data">训练数据。</param>
        void Fit(const MlDataView& data)
        {
            transformer_.Fit(data);
            estimator_.Fit(TransformData(data));
            fitted_ = true;
        }

        /// <summary>
        /// 拟合流水线，并把调用方指定的 options 原样交给估计器。
        /// </summary>
        /// <remarks>
        /// 为什么把 options 做成函数模板参数：不同估计器的 options 类型各异
        /// （LinearModelOptions / LogisticModelOptions …），用模板推导即可兼容全部估计器，
        /// 无需在 Pipeline 上绑定某个具体 options 类型。
        /// </remarks>
        /// <typeparam name="TOptions">估计器 Fit 接受的 options 类型（自动推导）。</typeparam>
        /// <param name="data">训练数据。</param>
        /// <param name="options">传给估计器的训练参数。</param>
        template <typename TOptions>
        void Fit(const MlDataView& data, const TOptions& options)
        {
            transformer_.Fit(data);
            estimator_.Fit(TransformData(data), options);
            fitted_ = true;
        }

        /// <summary>预测单行：先变换特征，再交给估计器预测。</summary>
        /// <param name="row">原始特征行。</param>
        /// <returns>预测值。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            return estimator_.Predict(transformer_.Transform(row));
        }

        /// <summary>预测整表：复用单行 Predict，保证训练与推理的变换路径完全一致。</summary>
        /// <param name="data">待预测数据表（标签被忽略）。</param>
        /// <returns>与行数等长的预测值向量。</returns>
        [[nodiscard]] MlDataView::Row Predict(const MlDataView& data) const
        {
            MlDataView::Row result;
            const SizeType dataCount = data.Count();
            for (SizeType i = 0; i < dataCount; ++i)
            {
                result.Add(Predict(data.Features(i)));
            }
            return result;
        }

        /// <summary>只读访问内部变换器（便于检查拟合出的统计量）。</summary>
        /// <returns>变换器常量引用。</returns>
        [[nodiscard]] const TTransformer& Transformer() const noexcept { return transformer_; }

        /// <summary>只读访问内部估计器（便于检查权重、损失等）。</summary>
        /// <returns>估计器常量引用。</returns>
        [[nodiscard]] const TEstimator& Estimator() const noexcept { return estimator_; }

        /// <summary>变换器与估计器是否都已成功拟合。</summary>
        /// <returns>已拟合时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }
    };

    /// <summary>
    /// 便捷工厂：从变换器与估计器构造 Pipeline，模板参数由实参自动推导。
    /// </summary>
    /// <remarks>
    /// 为什么保留第三个 TOptions 模板形参（默认 void）：满足"显式写出 options 类型"的调用点
    /// MakePipeline&lt;T,E,O&gt;(...) 的源码兼容；由于 options 已在 Fit 处按值推导，这里无需
    /// 真正使用它，默认 void 即可。
    /// </remarks>
    /// <typeparam name="TTransformer">变换器类型（推导）。</typeparam>
    /// <typeparam name="TEstimator">估计器类型（推导）。</typeparam>
    /// <typeparam name="TOptions">仅用于兼容显式模板实参，默认 void。</typeparam>
    /// <param name="transformer">预处理变换器。</param>
    /// <param name="estimator">末端估计器。</param>
    /// <returns>构造好的 Pipeline。</returns>
    template <typename TTransformer, typename TEstimator, typename TOptions = void>
    [[nodiscard]] Pipeline<TTransformer, TEstimator> MakePipeline(
        TTransformer transformer, TEstimator estimator)
    {
        return Pipeline<TTransformer, TEstimator>(
            std::move(transformer), std::move(estimator));
    }
}
