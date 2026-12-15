#pragma once

// ============================================================================
//  ASL/Mathematics/Symbolic.h
//  符号计算 DAG：化简、符号求导、求值、反向梯度、公共子表达式合并
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  AutoDiff 里的 ReverseTape 是"数值 + 磁带"，只能对一次具体输入求梯度；
//  BigFloat/BigInt 处理的是数值精度；这里补的是**表达式层**的能力：
//
//    * 把表达式建成不可变 DAG（节点按创建顺序拓扑排列，子节点编号更小）；
//    * 构造时做常量折叠与恒等式化简（x+0、x*1、x^0、0*x、--x 等）；
//    * 结构哈希（hash-consing）自动合并公共子表达式；
//    * Differentiate 生成简化后的符号导数；
//    * Evaluate 一次求值，Gradient 用反向模式一次算出所有变量的偏导。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 按实数域处理：0/x 化简为 0、pow(0,0) 化简为 1，隐含假设分母/底数不在
//    奇点；需要 IEEE 特殊值语义时请直接用 Evaluate 而不要依赖化简结果；
//  * 常量折叠使用 std::pow/std::log 等，域外输入会产生 NaN/Inf 并向下传播；
//  * 变量用下标标识，变量表缺省值按 0 处理；求值时传入的变量表可短于最大下标；
//  * 导数在加入 DAG 时同样经过化简与 CSE，因此 d(x*x) 与 2*x 可共享节点。
//
//  复杂度
//  --------------------------------------------------------------------------
//  * 构造 / 求值 / 反向梯度：O(节点数)，节点编号即拓扑序，无需递归遍历；
//  * Differentiate：先扫描全部节点做一次动态规划，再返回根节点；
//  * 内存：每个节点约 40 字节，外加哈希表索引。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Text/LexicalCast.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>符号表达式 DAG。</summary>
    class SymbolicGraph final
    {
    public:
        /// <summary>节点编号。</summary>
        using NodeId = UInt32;
        /// <summary>无效节点编号。</summary>
        static constexpr NodeId InvalidNode = static_cast<NodeId>(-1);

        /// <summary>可复用的求值/梯度工作区（避免每次调用分配节点数组）。</summary>
        struct SymbolicWorkspace final
        {
            /// <summary>节点值缓存。</summary>
            std::vector<Float64> Values;
            /// <summary>反向梯度的伴随缓存。</summary>
            std::vector<Float64> Adjoints;
        };

    private:
        /// <summary>节点运算种类。</summary>
        enum class OpKind : UInt8
        {
            /// <summary>枚举值 <c>Constant</c>。</summary>
            Constant = 0,
            /// <summary>枚举值 <c>Variable</c>。</summary>
            Variable = 1,
            /// <summary>枚举值 <c>Add</c>。</summary>
            Add = 2,
            /// <summary>枚举值 <c>Subtract</c>。</summary>
            Subtract = 3,
            /// <summary>枚举值 <c>Multiply</c>。</summary>
            Multiply = 4,
            /// <summary>枚举值 <c>Divide</c>。</summary>
            Divide = 5,
            /// <summary>枚举值 <c>Power</c>。</summary>
            Power = 6,
            /// <summary>枚举值 <c>Negate</c>。</summary>
            Negate = 7,
            /// <summary>枚举值 <c>Sin</c>。</summary>
            Sin = 8,
            /// <summary>枚举值 <c>Cos</c>。</summary>
            Cos = 9,
            /// <summary>枚举值 <c>Exp</c>。</summary>
            Exp = 10,
            /// <summary>枚举值 <c>Log</c>。</summary>
            Log = 11,
            /// <summary>枚举值 <c>Sqrt</c>。</summary>
            Sqrt = 12
        };

        /// <summary>一个 DAG 节点。</summary>
        struct Node final
        {
            /// <summary>字段 <c>Kind</c>：保存所属类型的状态。</summary>
            OpKind Kind = OpKind::Constant;
            /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
            NodeId Left = InvalidNode;
            /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
            NodeId Right = InvalidNode;
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            Float64 Value = 0.0;
            /// <summary>字段 <c>Variable</c>：保存所属类型的状态。</summary>
            UInt32 Variable = 0;
        };

        /// <summary>结构哈希键。</summary>
        struct NodeKey final
        {
            /// <summary>字段 <c>Kind</c>：保存所属类型的状态。</summary>
            OpKind Kind = OpKind::Constant;
            /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
            NodeId Left = InvalidNode;
            /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
            NodeId Right = InvalidNode;
            /// <summary>字段 <c>Variable</c>：保存所属类型的状态。</summary>
            UInt32 Variable = 0;
            /// <summary>字段 <c>Bits</c>：保存所属类型的状态。</summary>
            UInt64 Bits = 0;

            /// <summary>逐字段相等。</summary>
            /// <param name="other">另一个键。</param>
            /// <returns>全部字段相同返回 true。</returns>
            [[nodiscard]] bool operator==(const NodeKey& other) const noexcept
            {
                return Kind == other.Kind && Left == other.Left && Right == other.Right
                    && Variable == other.Variable && Bits == other.Bits;
            }
        };

        /// <summary>结构哈希。</summary>
        struct NodeKeyHash final
        {
            /// <summary>混合哈希。</summary>
            /// <param name="key">结构键。</param>
            /// <returns>哈希值。</returns>
            [[nodiscard]] std::size_t operator()(const NodeKey& key) const noexcept
            {
                UInt64 hash = static_cast<UInt64>(key.Kind) * 0x9E3779B97F4A7C15ull;
                hash ^= static_cast<UInt64>(key.Left) * 0xC2B2AE3D27D4EB4Full;
                hash ^= static_cast<UInt64>(key.Right) * 0x165667B19E3779F9ull;
                hash ^= static_cast<UInt64>(key.Variable) * 0x85EBCA77C2B2AE63ull;
                hash ^= key.Bits * 0xD6E8FEB86659FD93ull;
                hash ^= (hash >> 33);
                return static_cast<std::size_t>(hash);
            }
        };

        std::vector<Node> nodes_;
        std::unordered_map<NodeKey, NodeId, NodeKeyHash> intern_;

        /// <summary>把 -0.0 归一为 +0.0，便于常量 CSE。</summary>
        static Float64 Normalize(Float64 value) noexcept
        {
            return (value == 0.0) ? 0.0 : value;
        }

        /// <summary>查询节点是否为常量。</summary>
        [[nodiscard]] bool TryGetConstant(NodeId id, Float64& value) const noexcept
        {
            if (!IsValid(id) || nodes_[id].Kind != OpKind::Constant) { return false; }
            value = nodes_[id].Value;
            return true;
        }

        /// <summary>插入或复用节点。</summary>
        [[nodiscard]] NodeId Intern(const Node& node)
        {
            NodeKey key;
            key.Kind = node.Kind;
            key.Left = node.Left;
            key.Right = node.Right;
            key.Variable = node.Variable;
            key.Bits = (node.Kind == OpKind::Constant)
                ? std::bit_cast<UInt64>(node.Value) : 0;
            const auto found = intern_.find(key);
            if (found != intern_.end()) { return found->second; }
            nodes_.push_back(node);
            const NodeId id = static_cast<NodeId>(nodes_.size() - 1);
            intern_.emplace(key, id);
            return id;
        }

        /// <summary>构造常量节点。</summary>
        [[nodiscard]] NodeId MakeConstant(Float64 value)
        {
            Node node;
            node.Kind = OpKind::Constant;
            node.Value = Normalize(value);
            return Intern(node);
        }

        /// <summary>构造一元节点（不做化简）。</summary>
        [[nodiscard]] NodeId MakeUnaryRaw(OpKind kind, NodeId operand)
        {
            Node node;
            node.Kind = kind;
            node.Left = operand;
            return Intern(node);
        }

        /// <summary>构造二元节点（不做化简）。</summary>
        [[nodiscard]] NodeId MakeBinaryRaw(OpKind kind, NodeId left, NodeId right)
        {
            Node node;
            node.Kind = kind;
            node.Left = left;
            node.Right = right;
            return Intern(node);
        }

        /// <summary>计算一元函数常量。</summary>
        static Float64 FoldUnary(OpKind kind, Float64 value) noexcept
        {
            switch (kind)
            {
            case OpKind::Negate: return -value;
            case OpKind::Sin: return std::sin(value);
            case OpKind::Cos: return std::cos(value);
            case OpKind::Exp: return std::exp(value);
            case OpKind::Log: return std::log(value);
            case OpKind::Sqrt: return std::sqrt(value);
            default: return value;
            }
        }

        /// <summary>计算二元运算常量。</summary>
        static Float64 FoldBinary(OpKind kind, Float64 left, Float64 right) noexcept
        {
            switch (kind)
            {
            case OpKind::Add: return left + right;
            case OpKind::Subtract: return left - right;
            case OpKind::Multiply: return left * right;
            case OpKind::Divide: return left / right;
            case OpKind::Power: return std::pow(left, right);
            default: return 0.0;
            }
        }

        /// <summary>只计算 root 及其子节点（编号 ≤ root）的值。</summary>
        void EvaluateInto(NodeId root, const std::vector<Float64>& variables,
                          std::vector<Float64>& values) const
        {
            if (values.size() <= root) { values.resize(root + 1); }
            for (SizeType i = 0; i <= root; ++i)
            {
                const Node& node = nodes_[i];
                switch (node.Kind)
                {
                case OpKind::Constant:
                    values[i] = node.Value;
                    break;
                case OpKind::Variable:
                    values[i] = (node.Variable < variables.size())
                        ? variables[node.Variable] : 0.0;
                    break;
                case OpKind::Add:
                    values[i] = values[node.Left] + values[node.Right];
                    break;
                case OpKind::Subtract:
                    values[i] = values[node.Left] - values[node.Right];
                    break;
                case OpKind::Multiply:
                    values[i] = values[node.Left] * values[node.Right];
                    break;
                case OpKind::Divide:
                    values[i] = values[node.Left] / values[node.Right];
                    break;
                case OpKind::Power:
                {
                    const Node& exponentNode = nodes_[node.Right];
                    const Float64 base = values[node.Left];
                    if (exponentNode.Kind == OpKind::Constant)
                    {
                        // 常见整数/半整数指数走乘法或 sqrt，避免通用 pow。
                        const Float64 exponent = exponentNode.Value;
                        if (exponent == 2.0) { values[i] = base * base; }
                        else if (exponent == 3.0) { values[i] = base * base * base; }
                        else if (exponent == 0.5) { values[i] = std::sqrt(base); }
                        else { values[i] = std::pow(base, exponent); }
                    }
                    else
                    {
                        values[i] = std::pow(base, values[node.Right]);
                    }
                    break;
                }
                default:
                    values[i] = FoldUnary(node.Kind, values[node.Left]);
                    break;
                }
            }
        }

        /// <summary>ToString 的递归实现。</summary>
        void FormatNode(NodeId id, StringBuilder& builder) const
        {
            const Node& node = nodes_[id];
            switch (node.Kind)
            {
            case OpKind::Constant:
                builder.Append(Text::LexicalCastDetail::ToText(node.Value));
                return;
            case OpKind::Variable:
                builder.Append('x').Append(node.Variable);
                return;
            case OpKind::Add:
                builder.Append('(');
                FormatNode(node.Left, builder);
                builder.Append(" + ");
                FormatNode(node.Right, builder);
                builder.Append(')');
                return;
            case OpKind::Subtract:
                builder.Append('(');
                FormatNode(node.Left, builder);
                builder.Append(" - ");
                FormatNode(node.Right, builder);
                builder.Append(')');
                return;
            case OpKind::Multiply:
                builder.Append('(');
                FormatNode(node.Left, builder);
                builder.Append(" * ");
                FormatNode(node.Right, builder);
                builder.Append(')');
                return;
            case OpKind::Divide:
                builder.Append('(');
                FormatNode(node.Left, builder);
                builder.Append(" / ");
                FormatNode(node.Right, builder);
                builder.Append(')');
                return;
            case OpKind::Power:
                builder.Append('(');
                FormatNode(node.Left, builder);
                builder.Append(" ^ ");
                FormatNode(node.Right, builder);
                builder.Append(')');
                return;
            case OpKind::Negate:
                builder.Append("(-");
                FormatNode(node.Left, builder);
                builder.Append(')');
                return;
            case OpKind::Sin: builder.Append("sin("); break;
            case OpKind::Cos: builder.Append("cos("); break;
            case OpKind::Exp: builder.Append("exp("); break;
            case OpKind::Log: builder.Append("log("); break;
            default: builder.Append("sqrt("); break;
            }
            FormatNode(node.Left, builder);
            builder.Append(')');
        }

    public:
        /// <summary>构造 <c>SymbolicGraph</c>：按参数初始化实例。</summary>
        SymbolicGraph() = default;

        /// <summary>节点是否有效。</summary>
        /// <param name="id">节点编号。</param>
        /// <returns>编号落在 DAG 内返回 true。</returns>
        [[nodiscard]] bool IsValid(NodeId id) const noexcept
        {
            return id != InvalidNode && id < nodes_.size();
        }

        /// <summary>节点数。</summary>
        /// <returns>当前 DAG 的节点总数。</returns>
        [[nodiscard]] SizeType NodeCount() const noexcept { return nodes_.size(); }

        /// <summary>常量。</summary>
        /// <param name="value">数值。</param>
        /// <returns>常量节点。</returns>
        [[nodiscard]] NodeId Constant(Float64 value) { return MakeConstant(value); }

        /// <summary>变量。</summary>
        /// <param name="variable">变量下标。</param>
        /// <returns>变量节点。</returns>
        [[nodiscard]] NodeId Variable(UInt32 variable)
        {
            Node node;
            node.Kind = OpKind::Variable;
            node.Variable = variable;
            return Intern(node);
        }

        /// <summary>加法（含 x+0 化简与常量折叠）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Add(NodeId left, NodeId right)
        {
            if (!IsValid(left) || !IsValid(right)) { return InvalidNode; }
            Float64 a = 0.0, b = 0.0;
            const bool constantA = TryGetConstant(left, a);
            const bool constantB = TryGetConstant(right, b);
            if (constantA && constantB) { return MakeConstant(a + b); }
            if (constantA && a == 0.0) { return right; }
            if (constantB && b == 0.0) { return left; }
            if (left == right) { return Multiply(MakeConstant(2.0), left); }
            // 交换律规范化，便于 CSE
            if (left > right) { std::swap(left, right); }
            return MakeBinaryRaw(OpKind::Add, left, right);
        }

        /// <summary>减法（含 x-0、x-x 化简）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Subtract(NodeId left, NodeId right)
        {
            if (!IsValid(left) || !IsValid(right)) { return InvalidNode; }
            Float64 a = 0.0, b = 0.0;
            const bool constantA = TryGetConstant(left, a);
            const bool constantB = TryGetConstant(right, b);
            if (constantA && constantB) { return MakeConstant(a - b); }
            if (constantB && b == 0.0) { return left; }
            if (left == right) { return MakeConstant(0.0); }
            if (constantA && a == 0.0) { return Negate(right); }
            return MakeBinaryRaw(OpKind::Subtract, left, right);
        }

        /// <summary>乘法（含 0/1/-1 化简与常量折叠）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Multiply(NodeId left, NodeId right)
        {
            if (!IsValid(left) || !IsValid(right)) { return InvalidNode; }
            Float64 a = 0.0, b = 0.0;
            const bool constantA = TryGetConstant(left, a);
            const bool constantB = TryGetConstant(right, b);
            if (constantA && constantB) { return MakeConstant(a * b); }
            if ((constantA && a == 0.0) || (constantB && b == 0.0))
            {
                return MakeConstant(0.0);
            }
            if (constantA && a == 1.0) { return right; }
            if (constantB && b == 1.0) { return left; }
            if (constantA && a == -1.0) { return Negate(right); }
            if (constantB && b == -1.0) { return Negate(left); }
            if (left > right) { std::swap(left, right); }
            return MakeBinaryRaw(OpKind::Multiply, left, right);
        }

        /// <summary>除法（含 /1、0/x 化简）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Divide(NodeId left, NodeId right)
        {
            if (!IsValid(left) || !IsValid(right)) { return InvalidNode; }
            Float64 a = 0.0, b = 0.0;
            const bool constantA = TryGetConstant(left, a);
            const bool constantB = TryGetConstant(right, b);
            if (constantA && constantB) { return MakeConstant(a / b); }
            if (constantB && b == 1.0) { return left; }
            if (constantB && b == -1.0) { return Negate(left); }
            if (constantA && a == 0.0) { return MakeConstant(0.0); }
            if (left == right) { return MakeConstant(1.0); }
            return MakeBinaryRaw(OpKind::Divide, left, right);
        }

        /// <summary>乘方（含 ^0、^1 化简）。</summary>
        /// <param name="base">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Power(NodeId base, NodeId exponent)
        {
            if (!IsValid(base) || !IsValid(exponent)) { return InvalidNode; }
            Float64 a = 0.0, b = 0.0;
            const bool constantA = TryGetConstant(base, a);
            const bool constantB = TryGetConstant(exponent, b);
            if (constantA && constantB) { return MakeConstant(std::pow(a, b)); }
            if (constantB && b == 0.0) { return MakeConstant(1.0); }
            if (constantB && b == 1.0) { return base; }
            if (constantA && (a == 1.0 || a == 0.0)) { return MakeConstant(a); }
            return MakeBinaryRaw(OpKind::Power, base, exponent);
        }

        /// <summary>取负（含双重取负与常量折叠）。</summary>
        /// <param name="operand">操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Negate(NodeId operand)
        {
            if (!IsValid(operand)) { return InvalidNode; }
            Float64 value = 0.0;
            if (TryGetConstant(operand, value)) { return MakeConstant(-value); }
            const Node& node = nodes_[operand];
            if (node.Kind == OpKind::Negate) { return node.Left; }
            return MakeUnaryRaw(OpKind::Negate, operand);
        }

        /// <summary>正弦。</summary>
        /// <param name="operand">操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Sin(NodeId operand)
        {
            if (!IsValid(operand)) { return InvalidNode; }
            Float64 value = 0.0;
            if (TryGetConstant(operand, value)) { return MakeConstant(std::sin(value)); }
            return MakeUnaryRaw(OpKind::Sin, operand);
        }

        /// <summary>余弦。</summary>
        /// <param name="operand">操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Cos(NodeId operand)
        {
            if (!IsValid(operand)) { return InvalidNode; }
            Float64 value = 0.0;
            if (TryGetConstant(operand, value)) { return MakeConstant(std::cos(value)); }
            return MakeUnaryRaw(OpKind::Cos, operand);
        }

        /// <summary>指数。</summary>
        /// <param name="operand">操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Exp(NodeId operand)
        {
            if (!IsValid(operand)) { return InvalidNode; }
            Float64 value = 0.0;
            if (TryGetConstant(operand, value)) { return MakeConstant(std::exp(value)); }
            return MakeUnaryRaw(OpKind::Exp, operand);
        }

        /// <summary>自然对数。</summary>
        /// <param name="operand">操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Log(NodeId operand)
        {
            if (!IsValid(operand)) { return InvalidNode; }
            Float64 value = 0.0;
            if (TryGetConstant(operand, value)) { return MakeConstant(std::log(value)); }
            return MakeUnaryRaw(OpKind::Log, operand);
        }

        /// <summary>平方根。</summary>
        /// <param name="operand">操作数。</param>
        /// <returns>结果节点。</returns>
        [[nodiscard]] NodeId Sqrt(NodeId operand)
        {
            if (!IsValid(operand)) { return InvalidNode; }
            Float64 value = 0.0;
            if (TryGetConstant(operand, value)) { return MakeConstant(std::sqrt(value)); }
            return MakeUnaryRaw(OpKind::Sqrt, operand);
        }

        /// <summary>符号求导。</summary>
        /// <param name="root">要求导的表达式。</param>
        /// <param name="variable">变量下标。</param>
        /// <returns>化简后的导数；输入无效时返回 InvalidNode。</returns>
        [[nodiscard]] NodeId Differentiate(NodeId root, UInt32 variable)
        {
            if (!IsValid(root)) { return InvalidNode; }
            const SizeType count = nodes_.size();
            std::vector<NodeId> derivatives(count, InvalidNode);
            const NodeId zero = MakeConstant(0.0);
            const NodeId one = MakeConstant(1.0);
            const NodeId two = MakeConstant(2.0);

            for (SizeType i = 0; i < count; ++i)
            {
                // 复制节点：Make* 可能使 nodes_ 扩容，不能持有引用。
                const Node node = nodes_[i];
                switch (node.Kind)
                {
                case OpKind::Constant:
                    derivatives[i] = zero;
                    break;
                case OpKind::Variable:
                    derivatives[i] = (node.Variable == variable) ? one : zero;
                    break;
                case OpKind::Add:
                    derivatives[i] = Add(derivatives[node.Left], derivatives[node.Right]);
                    break;
                case OpKind::Subtract:
                    derivatives[i] = Subtract(derivatives[node.Left], derivatives[node.Right]);
                    break;
                case OpKind::Multiply:
                    derivatives[i] = Add(
                        Multiply(derivatives[node.Left], node.Right),
                        Multiply(node.Left, derivatives[node.Right]));
                    break;
                case OpKind::Divide:
                {
                    const NodeId numerator = Subtract(
                        Multiply(derivatives[node.Left], node.Right),
                        Multiply(node.Left, derivatives[node.Right]));
                    derivatives[i] = Divide(numerator, Multiply(node.Right, node.Right));
                    break;
                }
                case OpKind::Power:
                {
                    Float64 exponent = 0.0;
                    if (TryGetConstant(node.Right, exponent))
                    {
                        const NodeId coefficient = MakeConstant(exponent);
                        const NodeId reduced = MakeConstant(exponent - 1.0);
                        derivatives[i] = Multiply(
                            Multiply(coefficient, Power(node.Left, reduced)),
                            derivatives[node.Left]);
                    }
                    else
                    {
                        const NodeId value = Power(node.Left, node.Right);
                        const NodeId first = Multiply(derivatives[node.Right],
                                                      Log(node.Left));
                        const NodeId second = Divide(
                            Multiply(node.Right, derivatives[node.Left]), node.Left);
                        derivatives[i] = Multiply(value, Add(first, second));
                    }
                    break;
                }
                case OpKind::Negate:
                    derivatives[i] = Negate(derivatives[node.Left]);
                    break;
                case OpKind::Sin:
                    derivatives[i] = Multiply(Cos(node.Left), derivatives[node.Left]);
                    break;
                case OpKind::Cos:
                    derivatives[i] = Negate(Multiply(Sin(node.Left),
                                                     derivatives[node.Left]));
                    break;
                case OpKind::Exp:
                    derivatives[i] = Multiply(Exp(node.Left), derivatives[node.Left]);
                    break;
                case OpKind::Log:
                    derivatives[i] = Divide(derivatives[node.Left], node.Left);
                    break;
                default:
                    derivatives[i] = Divide(
                        derivatives[node.Left],
                        Multiply(two, Sqrt(node.Left)));
                    break;
                }
            }
            return derivatives[root];
        }

        /// <summary>求值。</summary>
        /// <param name="root">表达式根。</param>
        /// <param name="variables">变量值表（缺失按 0 处理）。</param>
        /// <returns>数值结果；根无效时返回 0。</returns>
        [[nodiscard]] Float64 Evaluate(NodeId root,
                                       const std::vector<Float64>& variables) const
        {
            if (!IsValid(root)) { return 0.0; }
            SymbolicWorkspace workspace;
            return Evaluate(root, variables, workspace);
        }

        /// <summary>求值（复用工作区，适合热路径）。</summary>
        /// <param name="root">表达式根。</param>
        /// <param name="variables">变量值表（缺失按 0 处理）。</param>
        /// <param name="workspace">可复用的节点值缓存。</param>
        /// <returns>数值结果；根无效时返回 0。</returns>
        [[nodiscard]] Float64 Evaluate(NodeId root, const std::vector<Float64>& variables,
                                       SymbolicWorkspace& workspace) const
        {
            if (!IsValid(root)) { return 0.0; }
            EvaluateInto(root, variables, workspace.Values);
            return workspace.Values[root];
        }

        /// <summary>反向模式梯度：一次算出所有变量的偏导。</summary>
        /// <param name="root">表达式根。</param>
        /// <param name="variables">变量值表。</param>
        /// <param name="gradient">输出梯度（按最大变量下标 + 1 扩容）。</param>
        /// <returns>成功返回 true；根无效返回 false。</returns>
        [[nodiscard]] bool Gradient(NodeId root, const std::vector<Float64>& variables,
                                    std::vector<Float64>& gradient) const
        {
            SymbolicWorkspace workspace;
            return Gradient(root, variables, gradient, workspace);
        }

        /// <summary>反向模式梯度（复用工作区）。</summary>
        /// <param name="root">表达式根。</param>
        /// <param name="variables">变量值表。</param>
        /// <param name="gradient">输出梯度。</param>
        /// <param name="workspace">可复用的节点值与伴随缓存。</param>
        /// <returns>成功返回 true；根无效返回 false。</returns>
        [[nodiscard]] bool Gradient(NodeId root, const std::vector<Float64>& variables,
                                    std::vector<Float64>& gradient,
                                    SymbolicWorkspace& workspace) const
        {
            if (!IsValid(root)) { return false; }
            EvaluateInto(root, variables, workspace.Values);
            const std::vector<Float64>& values = workspace.Values;
            std::vector<Float64>& adjoints = workspace.Adjoints;
            if (adjoints.size() <= root) { adjoints.resize(root + 1); }
            std::fill(adjoints.begin(),
                      adjoints.begin() + static_cast<std::ptrdiff_t>(root + 1), 0.0);
            adjoints[root] = 1.0;

            for (SizeType i = root + 1; i-- > 0; )
            {
                const Float64 g = adjoints[i];
                if (g == 0.0) { continue; }
                const Node node = nodes_[i];
                switch (node.Kind)
                {
                case OpKind::Constant:
                    break;
                case OpKind::Variable:
                    break;
                case OpKind::Add:
                    adjoints[node.Left] += g;
                    adjoints[node.Right] += g;
                    break;
                case OpKind::Subtract:
                    adjoints[node.Left] += g;
                    adjoints[node.Right] -= g;
                    break;
                case OpKind::Multiply:
                    adjoints[node.Left] += g * values[node.Right];
                    adjoints[node.Right] += g * values[node.Left];
                    break;
                case OpKind::Divide:
                {
                    const Float64 denominator = values[node.Right];
                    adjoints[node.Left] += g / denominator;
                    adjoints[node.Right] -= g * values[node.Left]
                        / (denominator * denominator);
                    break;
                }
                case OpKind::Power:
                {
                    const Float64 base = values[node.Left];
                    const Node& exponentNode = nodes_[node.Right];
                    if (exponentNode.Kind == OpKind::Constant)
                    {
                        const Float64 exponent = exponentNode.Value;
                        if (base != 0.0)
                        {
                            Float64 slope = 1.0;
                            if (exponent == 2.0) { slope = 2.0 * base; }
                            else if (exponent == 3.0) { slope = 3.0 * base * base; }
                            else if (exponent == 0.5) { slope = 0.5 / std::sqrt(base); }
                            else { slope = exponent * std::pow(base, exponent - 1.0); }
                            adjoints[node.Left] += g * slope;
                        }
                    }
                    else
                    {
                        const Float64 exponent = values[node.Right];
                        if (base != 0.0)
                        {
                            adjoints[node.Left] += g * exponent
                                * std::pow(base, exponent - 1.0);
                        }
                        if (base > 0.0)
                        {
                            adjoints[node.Right] += g * std::pow(base, exponent)
                                * std::log(base);
                        }
                    }
                    break;
                }
                case OpKind::Negate:
                    adjoints[node.Left] -= g;
                    break;
                case OpKind::Sin:
                    adjoints[node.Left] += g * std::cos(values[node.Left]);
                    break;
                case OpKind::Cos:
                    adjoints[node.Left] -= g * std::sin(values[node.Left]);
                    break;
                case OpKind::Exp:
                    adjoints[node.Left] += g * std::exp(values[node.Left]);
                    break;
                case OpKind::Log:
                    adjoints[node.Left] += g / values[node.Left];
                    break;
                default:
                    adjoints[node.Left] += g / (2.0 * std::sqrt(values[node.Left]));
                    break;
                }
            }

            UInt32 variableCount = 0;
            for (SizeType i = 0; i <= root; ++i)
            {
                const Node& node = nodes_[i];
                if (node.Kind == OpKind::Variable && node.Variable >= variableCount)
                {
                    variableCount = node.Variable + 1;
                }
            }
            gradient.assign(variableCount, 0.0);
            for (SizeType i = 0; i <= root; ++i)
            {
                const Node& node = nodes_[i];
                if (node.Kind == OpKind::Variable && node.Variable < gradient.size())
                {
                    gradient[node.Variable] += adjoints[i];
                }
            }
            return true;
        }

        /// <summary>格式化为可读表达式。</summary>
        /// <param name="root">表达式根。</param>
        /// <returns>中缀文本；根无效时返回空串。</returns>
        [[nodiscard]] String ToString(NodeId root) const
        {
            if (!IsValid(root)) { return String(); }
            StringBuilder builder;
            FormatNode(root, builder);
            return builder.ToString();
        }
    };
}  // namespace ASL::Mathematics
