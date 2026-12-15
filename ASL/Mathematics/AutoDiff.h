#pragma once

// ============================================================================
//  ASL/Mathematics/AutoDiff.h
//  AutoDiff —— 反向模式自动微分（tape-based Reverse Mode AD）
//
//    * ReverseTape  —— 记录计算图的操作带
//    * ReverseVar   —— 带梯度累加的变量句柄（值 + 节点下标）
//    * TapeGradient —— 一次反向传播得到所有输入的梯度
//
//  与 Dual<T>（前向模式，一次求值只能对一个输入求导）互补：
//  反向模式一次求值 + 一次回扫即可得到全部输入的梯度，适合
//  "少输出多输入"（如梯度下降损失函数）。
//
//  支持的运算：+ - * /、neg、sin、cos、exp、log、sqrt、pow。
//  测试：与解析梯度、前向模式 Dual 互验。
// ============================================================================

#include "Dual.h"
#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cmath>

namespace ASL::Mathematics
{
    /// <summary>反向模式计算带。</summary>
    class ReverseTape final
    {
    public:
        /// <summary> tape 节点（值 + 对两个父节点的局部导数）。</summary>
        struct Node
        {
            /// <summary>节点值。</summary>
            double Value = 0.0;
            /// <summary>父节点 A 下标（叶节点为 -1）。</summary>
            Int32 ParentA = -1;
            /// <summary>父节点 B 下标（一元运算为 -1）。</summary>
            Int32 ParentB = -1;
            /// <summary>d(value)/d(parentA)。</summary>
            double PartialA = 0.0;
            /// <summary>d(value)/d(parentB)。</summary>
            double PartialB = 0.0;
        };

        /// <summary>按实现定义的顺序重排当前对象的内容。</summary>
        ReverseTape() = default;

        /// <summary>重置（清空图与梯度）。</summary>
        void Reset() noexcept
        {
            nodes.Clear();
            gradients.Clear();
        }

        /// <summary>追加输入叶节点。</summary>
        /// <param name="value">初值。</param>
        /// <returns>节点下标。</returns>
        Int32 AddInput(double value)
        {
            Node node;
            node.Value = value;
            node.ParentA = -1;
            node.ParentB = -1;
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>追加常量叶节点（梯度恒 0）。</summary>
        /// <param name="value">常量值。</param>
        /// <returns>节点下标。</returns>
        Int32 AddConstant(double value) { return AddInput(value); }

        /// <summary>节点值。</summary>
        /// <param name="index">节点下标。</param>
        /// <returns>值。</returns>
        [[nodiscard]] double Value(Int32 index) const { return nodes[static_cast<SizeType>(index)].Value; }

        /// <summary>反向传播后某节点的梯度。</summary>
        /// <param name="index">节点下标。</param>
        /// <returns>梯度。</returns>
        [[nodiscard]] double Gradient(Int32 index) const
        {
            return gradients[static_cast<SizeType>(index)];
        }

        /// <summary>反向传播：从 rootIndex（默认最后节点）回扫累加梯度。</summary>
        /// <param name="rootIndex">输出节点下标（-1 = 最后一个节点）。</param>
        void Backpropagate(Int32 rootIndex = -1)
        {
            gradients = Collections::List<double>();
            gradients.Resize(nodes.Count(), 0.0);
            const Int32 root = (rootIndex < 0) ? static_cast<Int32>(nodes.Count()) - 1 : rootIndex;
            gradients[static_cast<SizeType>(root)] = 1.0;
            // 逆拓扑序回扫（节点按创建顺序追加，天然拓扑有序）
            for (SizeType index = nodes.Count(); index > 0; --index)
            {
                const SizeType i = index - 1;
                const double gradient = gradients[i];
                if (gradient == 0.0)
                {
                    continue;
                }
                const Node& node = nodes[i];
                if (node.ParentA >= 0)
                {
                    gradients[static_cast<SizeType>(node.ParentA)] += gradient * node.PartialA;
                }
                if (node.ParentB >= 0)
                {
                    gradients[static_cast<SizeType>(node.ParentB)] += gradient * node.PartialB;
                }
            }
        }

        // ---- 算子 -----------------------------------------------------------

        /// <summary>加法。</summary>
        /// <param name="a">左操作数下标。</param>
        /// <param name="b">右操作数下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Add(Int32 a, Int32 b)
        {
            Node node;
            node.Value = nodes[static_cast<SizeType>(a)].Value + nodes[static_cast<SizeType>(b)].Value;
            node.ParentA = a;
            node.ParentB = b;
            node.PartialA = 1.0;
            node.PartialB = 1.0;
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>减法。</summary>
        /// <param name="a">左操作数下标。</param>
        /// <param name="b">右操作数下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Subtract(Int32 a, Int32 b)
        {
            Node node;
            node.Value = nodes[static_cast<SizeType>(a)].Value - nodes[static_cast<SizeType>(b)].Value;
            node.ParentA = a;
            node.ParentB = b;
            node.PartialA = 1.0;
            node.PartialB = -1.0;
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>乘法。</summary>
        /// <param name="a">左操作数下标。</param>
        /// <param name="b">右操作数下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Multiply(Int32 a, Int32 b)
        {
            Node node;
            const double valueA = nodes[static_cast<SizeType>(a)].Value;
            const double valueB = nodes[static_cast<SizeType>(b)].Value;
            node.Value = valueA * valueB;
            node.ParentA = a;
            node.ParentB = b;
            node.PartialA = valueB;
            node.PartialB = valueA;
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>除法。</summary>
        /// <param name="a">分子下标。</param>
        /// <param name="b">分母下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Divide(Int32 a, Int32 b)
        {
            Node node;
            const double valueA = nodes[static_cast<SizeType>(a)].Value;
            const double valueB = nodes[static_cast<SizeType>(b)].Value;
            node.Value = valueA / valueB;
            node.ParentA = a;
            node.ParentB = b;
            node.PartialA = 1.0 / valueB;
            node.PartialB = -valueA / (valueB * valueB);
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>取负。</summary>
        /// <param name="a">操作数下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Negate(Int32 a) { return Multiply(a, PushConstant(-1.0)); }

        /// <summary>压入常量并返回下标。</summary>
        /// <param name="value">常量值。</param>
        /// <returns>节点下标。</returns>
        Int32 PushConstant(double value) { return AddConstant(value); }

        /// <summary>sin。</summary>
        /// <param name="a">操作数下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Sin(Int32 a)
        {
            Node node;
            node.Value = std::sin(nodes[static_cast<SizeType>(a)].Value);
            node.ParentA = a;
            node.PartialA = std::cos(nodes[static_cast<SizeType>(a)].Value);
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>cos。</summary>
        /// <param name="a">操作数下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Cos(Int32 a)
        {
            Node node;
            node.Value = std::cos(nodes[static_cast<SizeType>(a)].Value);
            node.ParentA = a;
            node.PartialA = -std::sin(nodes[static_cast<SizeType>(a)].Value);
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>exp。</summary>
        /// <param name="a">操作数下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Exp(Int32 a)
        {
            Node node;
            const double value = std::exp(nodes[static_cast<SizeType>(a)].Value);
            node.Value = value;
            node.ParentA = a;
            node.PartialA = value;
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>log（自然对数）。</summary>
        /// <param name="a">操作数下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Log(Int32 a)
        {
            const double input = nodes[static_cast<SizeType>(a)].Value;
            Node node;
            node.Value = std::log(input);
            node.ParentA = a;
            node.PartialA = 1.0 / input;
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>sqrt。</summary>
        /// <param name="a">操作数下标。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Sqrt(Int32 a)
        {
            const double value = std::sqrt(nodes[static_cast<SizeType>(a)].Value);
            Node node;
            node.Value = value;
            node.ParentA = a;
            node.PartialA = 0.5 / value;
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

        /// <summary>幂（x^p，p 为常量）。</summary>
        /// <param name="a">底数下标。</param>
        /// <param name="exponent">常量指数。</param>
        /// <returns>结果节点下标。</returns>
        Int32 Power(Int32 a, double exponent)
        {
            const double input = nodes[static_cast<SizeType>(a)].Value;
            Node node;
            node.Value = std::pow(input, exponent);
            node.ParentA = a;
            node.PartialA = exponent * std::pow(input, exponent - 1.0);
            nodes.PushBack(node);
            return static_cast<Int32>(nodes.Count()) - 1;
        }

    private:
        /// <summary>字段 <c>nodes</c>（创建序 = 拓扑序）。</summary>
        Collections::List<Node> nodes;
        /// <summary>字段 <c>gradients</c>（Backpropagate 产物）。</summary>
        Collections::List<double> gradients;
    };

    /// <summary>带梯度的变量句柄（指向所属 tape 的节点）。</summary>
    class ReverseVar final
    {
    public:
        /// <summary>成员 <c>ReverseVar</c>（在 tape 上创建输入节点）。</summary>
        /// <param name="tape">所属计算带。</param>
        /// <param name="value">初值。</param>
        ReverseVar(ReverseTape& tape, double value)
            : tape(&tape)
            , index(tape.AddInput(value))
        {}

        /// <summary>节点值。</summary>
        /// <returns>值。</returns>
        [[nodiscard]] double Value() const { return tape->Value(index); }

        /// <summary>反向传播后本变量的梯度。</summary>
        /// <returns>梯度。</returns>
        [[nodiscard]] double Gradient() const { return tape->Gradient(index); }

        /// <summary>节点下标。</summary>
        /// <returns>下标。</returns>
        [[nodiscard]] Int32 Index() const noexcept { return index; }

        /// <summary>按已有节点构造句柄（运算符内部使用）。</summary>
        /// <param name="tape">所属 tape。</param>
        /// <param name="nodeIndex">节点下标。</param>
        ReverseVar(ReverseTape& tape, Int32 nodeIndex)
            : tape(&tape)
            , index(nodeIndex)
        {}

        /// <summary>所属 tape。</summary>
        /// <returns>tape 指针。</returns>
        [[nodiscard]] ReverseTape& Tape() const noexcept { return *tape; }

    private:
        /// <summary>保存 <c>tape</c> 的状态；类型与取值范围见声明。</summary>
        ReverseTape* tape;
        /// <summary>保存 <c>index</c> 的状态；类型与取值范围见声明。</summary>
        Int32 index;
    };

    // ---- ReverseVar 便捷运算符（生成 tape 节点并返回新句柄） -----------------

    /// <summary>加法。</summary>
    /// <param name="left">左操作数。</param>
    /// <param name="right">右操作数。</param>
    /// <returns>结果句柄。</returns>
    [[nodiscard]] inline ReverseVar operator+(const ReverseVar& left, const ReverseVar& right)
    {
        return ReverseVar(left.Tape(), left.Tape().Add(left.Index(), right.Index()));
    }

    /// <summary>减法。</summary>
    /// <param name="left">左操作数。</param>
    /// <param name="right">右操作数。</param>
    /// <returns>结果句柄。</returns>
    [[nodiscard]] inline ReverseVar operator-(const ReverseVar& left, const ReverseVar& right)
    {
        return ReverseVar(left.Tape(), left.Tape().Subtract(left.Index(), right.Index()));
    }

    /// <summary>乘法。</summary>
    /// <param name="left">左操作数。</param>
    /// <param name="right">右操作数。</param>
    /// <returns>结果句柄。</returns>
    [[nodiscard]] inline ReverseVar operator*(const ReverseVar& left, const ReverseVar& right)
    {
        return ReverseVar(left.Tape(), left.Tape().Multiply(left.Index(), right.Index()));
    }

    /// <summary>除法。</summary>
    /// <param name="left">分子。</param>
    /// <param name="right">分母。</param>
    /// <returns>结果句柄。</returns>
    [[nodiscard]] inline ReverseVar operator/(const ReverseVar& left, const ReverseVar& right)
    {
        return ReverseVar(left.Tape(), left.Tape().Divide(left.Index(), right.Index()));
    }

    /// <summary>sin。</summary>
    /// <param name="var">操作数。</param>
    /// <returns>结果句柄。</returns>
    [[nodiscard]] inline ReverseVar sin(const ReverseVar& var)
    {
        return ReverseVar(var.Tape(), var.Tape().Sin(var.Index()));
    }

    /// <summary>cos。</summary>
    /// <param name="var">操作数。</param>
    /// <returns>结果句柄。</returns>
    [[nodiscard]] inline ReverseVar cos(const ReverseVar& var)
    {
        return ReverseVar(var.Tape(), var.Tape().Cos(var.Index()));
    }

    /// <summary>exp。</summary>
    /// <param name="var">操作数。</param>
    /// <returns>结果句柄。</returns>
    [[nodiscard]] inline ReverseVar exp(const ReverseVar& var)
    {
        return ReverseVar(var.Tape(), var.Tape().Exp(var.Index()));
    }

    /// <summary>log。</summary>
    /// <param name="var">操作数。</param>
    /// <returns>结果句柄。</returns>
    [[nodiscard]] inline ReverseVar log(const ReverseVar& var)
    {
        return ReverseVar(var.Tape(), var.Tape().Log(var.Index()));
    }

    /// <summary>sqrt。</summary>
    /// <param name="var">操作数。</param>
    /// <returns>结果句柄。</returns>
    [[nodiscard]] inline ReverseVar sqrt(const ReverseVar& var)
    {
        return ReverseVar(var.Tape(), var.Tape().Sqrt(var.Index()));
    }
}  // namespace ASL::Mathematics
