#pragma once

// ============================================================================
//  ASL/Numerics/ReverseAutodiff.h
//  反向模式自动微分：标量磁带 + 一次反向传播得到全部输入的梯度
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  前向差分要跑 N 次函数，反向模式只要一次前向 + 一次反向就能拿到所有输入的
//  梯度——这是训练与参数拟合的基础。本模块用定长磁带记录标量与局部导数，
//  零分配、确定性；支持加减乘除与 exp/log/sin/cos。
//
//  规则
//  * 每个操作返回一个节点下标；CreateVariable 创建输入节点；
//  * 每个节点保存前向值、两个输入下标与操作码；
//  * Backward(output) 从输出伴随值 1 开始逆序累加，得到所有节点的伴随值。
//
//  边界
//  --------------------------------------------------------------------------
//  节点上限 256；磁带满时返回 InvalidNode；Backward 前必须至少有一个节点。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

namespace ASL::Numerics
{
    /// <summary>反向自动微分磁带。</summary>
    class ReverseAutodiff final
    {
    public:
        /// <summary>最大节点数。</summary>
        static constexpr SizeType MaximumNodes = 256;
        /// <summary>非法节点下标。</summary>
        static constexpr SizeType InvalidNode = static_cast<SizeType>(-1);

    private:
        /// <summary>操作码。</summary>
        enum class Operation : UInt8
        {
            /// <summary>枚举值 <c>Variable</c>。</summary>
            Variable,
            /// <summary>枚举值 <c>Add</c>。</summary>
            Add,
            /// <summary>枚举值 <c>Subtract</c>。</summary>
            Subtract,
            /// <summary>枚举值 <c>Multiply</c>。</summary>
            Multiply,
            /// <summary>枚举值 <c>Divide</c>。</summary>
            Divide,
            /// <summary>枚举值 <c>Exponential</c>。</summary>
            Exponential,
            /// <summary>枚举值 <c>Logarithm</c>。</summary>
            Logarithm,
            /// <summary>枚举值 <c>Sine</c>。</summary>
            Sine,
            /// <summary>枚举值 <c>Cosine</c>。</summary>
            Cosine
        };

        /// <summary>磁带节点。</summary>
        struct Node final
        {
            /// <summary>前向值。</summary>
            Float64 Value = 0.0;
            /// <summary>伴随值。</summary>
            Float64 Adjoint = 0.0;
            /// <summary>输入 A。</summary>
            SizeType Left = InvalidNode;
            /// <summary>输入 B。</summary>
            SizeType Right = InvalidNode;
            /// <summary>操作。</summary>
            Operation Code = Operation::Variable;
        };

        /// <summary>节点数组。</summary>
        Node nodes_[MaximumNodes]{};
        /// <summary>节点数。</summary>
        SizeType count_ = 0;

    public:
        /// <summary>构造 <c>ReverseAutodiff</c>：按参数初始化实例。</summary>
        ReverseAutodiff() = default;

        /// <summary>创建输入变量。</summary>
        [[nodiscard]] SizeType CreateVariable(Float64 value) noexcept
        {
            return Append(Node{value, 0.0, InvalidNode, InvalidNode,
                                Operation::Variable});
        }

        /// <summary>相加。</summary>
        [[nodiscard]] SizeType Add(SizeType left, SizeType right) noexcept
        {
            if (!Valid(left) || !Valid(right)) { return InvalidNode; }
            return Append(Node{nodes_[left].Value + nodes_[right].Value, 0.0,
                                left, right, Operation::Add});
        }

        /// <summary>相减。</summary>
        [[nodiscard]] SizeType Subtract(SizeType left, SizeType right) noexcept
        {
            if (!Valid(left) || !Valid(right)) { return InvalidNode; }
            return Append(Node{nodes_[left].Value - nodes_[right].Value, 0.0,
                                left, right, Operation::Subtract});
        }

        /// <summary>相乘。</summary>
        [[nodiscard]] SizeType Multiply(SizeType left, SizeType right) noexcept
        {
            if (!Valid(left) || !Valid(right)) { return InvalidNode; }
            return Append(Node{nodes_[left].Value * nodes_[right].Value, 0.0,
                                left, right, Operation::Multiply});
        }

        /// <summary>相除。</summary>
        [[nodiscard]] SizeType Divide(SizeType left, SizeType right) noexcept
        {
            if (!Valid(left) || !Valid(right)) { return InvalidNode; }
            return Append(Node{nodes_[left].Value / nodes_[right].Value, 0.0,
                                left, right, Operation::Divide});
        }

        /// <summary>指数。</summary>
        [[nodiscard]] SizeType Exponential(SizeType input) noexcept
        {
            if (!Valid(input)) { return InvalidNode; }
            return Append(Node{std::exp(nodes_[input].Value), 0.0,
                                input, InvalidNode, Operation::Exponential});
        }

        /// <summary>自然对数。</summary>
        [[nodiscard]] SizeType Logarithm(SizeType input) noexcept
        {
            if (!Valid(input)) { return InvalidNode; }
            return Append(Node{std::log(nodes_[input].Value), 0.0,
                                input, InvalidNode, Operation::Logarithm});
        }

        /// <summary>正弦。</summary>
        [[nodiscard]] SizeType Sine(SizeType input) noexcept
        {
            if (!Valid(input)) { return InvalidNode; }
            return Append(Node{std::sin(nodes_[input].Value), 0.0,
                                input, InvalidNode, Operation::Sine});
        }

        /// <summary>余弦。</summary>
        [[nodiscard]] SizeType Cosine(SizeType input) noexcept
        {
            if (!Valid(input)) { return InvalidNode; }
            return Append(Node{std::cos(nodes_[input].Value), 0.0,
                                input, InvalidNode, Operation::Cosine});
        }

        /// <summary>从 output 反向传播。</summary>
        [[nodiscard]] bool Backward(SizeType output) noexcept
        {
            if (!Valid(output)) { return false; }
            for (SizeType i = 0; i < count_; ++i) { nodes_[i].Adjoint = 0.0; }
            nodes_[output].Adjoint = 1.0;
            for (SizeType index = count_; index > 0; --index)
            {
                const SizeType i = index - 1;
                Node& node = nodes_[i];
                if (node.Adjoint == 0.0) { continue; }
                const Float64 adjoint = node.Adjoint;
                switch (node.Code)
                {
                case Operation::Add:
                    nodes_[node.Left].Adjoint += adjoint;
                    nodes_[node.Right].Adjoint += adjoint;
                    break;
                case Operation::Subtract:
                    nodes_[node.Left].Adjoint += adjoint;
                    nodes_[node.Right].Adjoint -= adjoint;
                    break;
                case Operation::Multiply:
                    nodes_[node.Left].Adjoint += adjoint * nodes_[node.Right].Value;
                    nodes_[node.Right].Adjoint += adjoint * nodes_[node.Left].Value;
                    break;
                case Operation::Divide:
                {
                    const Float64 right = nodes_[node.Right].Value;
                    nodes_[node.Left].Adjoint += adjoint / right;
                    nodes_[node.Right].Adjoint -= adjoint * node.Value / right;
                    break;
                }
                case Operation::Exponential:
                    nodes_[node.Left].Adjoint += adjoint * node.Value;
                    break;
                case Operation::Logarithm:
                    nodes_[node.Left].Adjoint += adjoint / nodes_[node.Left].Value;
                    break;
                case Operation::Sine:
                    nodes_[node.Left].Adjoint += adjoint
                        * std::cos(nodes_[node.Left].Value);
                    break;
                case Operation::Cosine:
                    nodes_[node.Left].Adjoint += -adjoint
                        * std::sin(nodes_[node.Left].Value);
                    break;
                default:
                    break;
                }
            }
            return true;
        }

        /// <summary>节点前向值。</summary>
        [[nodiscard]] Float64 Value(SizeType index) const noexcept
        {
            return ValidNode(index) ? nodes_[index].Value : 0.0;
        }

        /// <summary>节点伴随值。</summary>
        [[nodiscard]] Float64 Adjoint(SizeType index) const noexcept
        {
            return ValidNode(index) ? nodes_[index].Adjoint : 0.0;
        }

        /// <summary>是否有效下标。</summary>
        [[nodiscard]] bool ValidNode(SizeType index) const noexcept
        {
            return index < count_;
        }

        /// <summary>清空磁带。</summary>
        void Clear() noexcept { count_ = 0; }

        /// <summary>节点数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

    private:
        /// <summary>追加节点。</summary>
        [[nodiscard]] SizeType Append(const Node& node) noexcept
        {
            if (count_ >= MaximumNodes) { return InvalidNode; }
            nodes_[count_] = node;
            return count_++;
        }

        /// <summary>单个下标是否有效。</summary>
        [[nodiscard]] bool Valid(SizeType index) const noexcept
        {
            return ValidNode(index);
        }

        /// <summary>两个下标是否都有效。</summary>
        [[nodiscard]] bool Valid(SizeType left, SizeType right) const noexcept
        {
            return ValidNode(left) && ValidNode(right);
        }
    };
}  // namespace ASL::Numerics
