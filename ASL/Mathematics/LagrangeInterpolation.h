#pragma once

// ============================================================================
//  ASL/Mathematics/LagrangeInterpolation.h
//  Lagrange 插值：重心权重（barycentric）形式，支持单点与批量求值
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Mathematics/Interpolation.h 已有 NewtonInterpolator（差商表）与分段样条，
//  但没有显式的 Lagrange 插值入口。两者数学上等价，数值行为却不同：
//  重心形式在"节点固定、多次求值"时只需一次 O(n) 权重预计算，每次求值 O(n)，
//  且要评估某个新节点的影响只需改一个权重；差商表则在节点变化时要整体重建。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 权重 w_i = 1 / prod_{j != i} (x_i - x_j)，用 O(n²) 计算一次；
//  * 求值 p(x) = sum_i (w_i / (x - x_i) * y_i) / sum_i (w_i / (x - x_i))；
//  * x 恰好等于某节点时直接返回该节点值（避免除零，也保证插值条件精确成立）；
//  * 节点必须两两不同；输入会按横坐标排序，使结果不依赖调用方给的顺序。
//
//  边界
//  --------------------------------------------------------------------------
//  少于 2 个节点 / 长度不匹配 / 重复节点 / 含 NaN 或 inf 的坐标都会报错。
//  x 落在节点之外是正常的（外推），不做任何裁剪。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <cmath>

namespace ASL::Mathematics
{
    /// <summary>重心形式的 Lagrange 插值器。</summary>
    /// <typeparam name="T">浮点类型（Float32 / Float64）。</typeparam>
    template <typename T>
    class LagrangeInterpolator final
    {
    private:
        /// <summary>排序后的节点横坐标。</summary>
        Collections::List<T> nodes_;
        /// <summary>对应纵坐标。</summary>
        Collections::List<T> values_;
        /// <summary>重心权重。</summary>
        Collections::List<T> weights_;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

        /// <summary>生成统一的错误串。</summary>
        /// <param name="message">原因。</param>
        /// <param name="error">输出。</param>
        static void Fail(const char* message, String& error)
        {
            error = String("LagrangeInterpolator: ") + String(message);
        }

    public:
        /// <summary>构造空插值器。</summary>
        LagrangeInterpolator() = default;

        /// <summary>用一组互异节点拟合插值多项式。</summary>
        /// <param name="nodes">横坐标。</param>
        /// <param name="values">纵坐标，与 nodes 等长。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 按横坐标升序排序后再算权重：这让输入顺序不影响结果，也让
        /// "x 恰好命中节点"的线性查找可以提前退出。
        /// </remarks>
        bool Fit(const Collections::List<T>& nodes, const Collections::List<T>& values, String& error)
        {
            error = String();
            fitted_ = false;
            nodes_.Clear();
            values_.Clear();
            weights_.Clear();
            if (nodes.Count() < 2 || nodes.Count() != values.Count())
            {
                Fail("need at least two nodes with matching value count", error);
                return false;
            }
            for (SizeType i = 0; i < nodes.Count(); ++i)
            {
                if (!std::isfinite(static_cast<double>(nodes[i])) ||
                    !std::isfinite(static_cast<double>(values[i])))
                {
                    Fail("non-finite node or value", error);
                    return false;
                }
            }

            struct Pair
            {
                T X;
                T Y;
            };
            Collections::List<Pair> sorted;
            for (SizeType i = 0; i < nodes.Count(); ++i)
            {
                Pair item;
                item.X = nodes[i];
                item.Y = values[i];
                sorted.Add(item);
            }
            std::sort(sorted.Begin(), sorted.End(),
                      [](const Pair& left, const Pair& right) { return left.X < right.X; });
            for (SizeType i = 1; i < sorted.Count(); ++i)
            {
                if (sorted[i].X == sorted[i - 1].X)
                {
                    Fail("duplicate node", error);
                    return false;
                }
            }

            for (SizeType i = 0; i < sorted.Count(); ++i)
            {
                nodes_.Add(sorted[i].X);
                values_.Add(sorted[i].Y);
            }
            weights_.Reserve(nodes_.Count());
            for (SizeType i = 0; i < nodes_.Count(); ++i)
            {
                T product = static_cast<T>(1);
                for (SizeType j = 0; j < nodes_.Count(); ++j)
                {
                    if (i == j)
                    {
                        continue;
                    }
                    product *= (nodes_[i] - nodes_[j]);
                }
                weights_.Add(static_cast<T>(1) / product);
            }
            fitted_ = true;
            return true;
        }

        /// <summary>在一点求值。</summary>
        /// <param name="x">求值点，可落在节点区间之外（外推）。</param>
        /// <returns>插值多项式在 x 处的值；未 Fit 返回 0。</returns>
        /// <remarks>
        /// 命中节点时直接返回原值：既避免除零，也保证插值条件 p(x_i)=y_i
        /// 精确成立，而不是"约等于"。
        /// </remarks>
        [[nodiscard]] T Evaluate(const T& x) const noexcept
        {
            if (!fitted_)
            {
                return static_cast<T>(0);
            }
            const SizeType nodes_Count = nodes_.Count();
            for (SizeType i = 0; i < nodes_Count; ++i)
            {
                if (x == nodes_[i])
                {
                    return values_[i];
                }
            }

            T numerator = static_cast<T>(0);
            T denominator = static_cast<T>(0);
            for (SizeType i = 0; i < nodes_.Count(); ++i)
            {
                const T term = weights_[i] / (x - nodes_[i]);
                numerator += term * values_[i];
                denominator += term;
            }
            return numerator / denominator;
        }

        /// <summary>批量求值。</summary>
        /// <param name="positions">求值点。</param>
        /// <param name="output">输出容器，调用前清空。</param>
        /// <returns>输出个数。</returns>
        SizeType EvaluateBatch(const Collections::List<T>& positions, Collections::List<T>& output) const
        {
            output.Clear();
            output.Reserve(positions.Count());
            const SizeType positionsCount = positions.Count();
            for (SizeType i = 0; i < positionsCount; ++i)
            {
                output.Add(Evaluate(positions[i]));
            }
            return output.Count();
        }

        /// <summary>节点数量。</summary>
        /// <returns>已拟合的节点数，未 Fit 返回 0。</returns>
        [[nodiscard]] SizeType NodeCount() const noexcept
        {
            return nodes_.Count();
        }

        /// <summary>是否可用。</summary>
        /// <returns>成功 Fit 后返回 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept
        {
            return fitted_;
        }

        /// <summary>清空拟合状态。</summary>
        void Clear() noexcept
        {
            nodes_.Clear();
            values_.Clear();
            weights_.Clear();
            fitted_ = false;
        }
    };
}  // namespace ASL::Mathematics
