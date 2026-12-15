#pragma once

// ============================================================================
//  ASL/Collections/PersistentVector.h
//  持久化向量：32 叉前缀树 + 路径复制（结构共享）
//
//  背景
//  --------------------------------------------------------------------------
//  撤销/重做、版本快照、函数式更新需要「旧版本永远不变，新版本只复制一条
//  路径」。本模块实现 Clojure 风格 PersistentVector：
//    * 每个内部节点 32 个孩子，叶节点最多 32 个元素；
//    * Push/Set 返回新版本，只复制根到目标叶的一条路径（O(log32 n)）；
//    * 旧版本与新版本共享未修改的子树，因此内存开销与修改量成正比；
//    * Pop 只缩小长度（不回收路径，后续 Push 会覆盖尾部槽位）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * T 需可拷贝构造/默认构造；节点用 std::shared_ptr 共享（引用计数原子）；
//  * Get 越界返回 false；operator[] 不做边界检查；
//  * Push 超出 SizeType 表示范围时行为未定义（实际不可能触发）；
//  * 所有版本互相独立，修改一个版本不会影响另一个版本；
//  * 不提供迭代器（按索引访问即可，避免迭代器失效语义复杂化）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  Get O(log32 n)；Push/Set O(log32 n) 次节点拷贝；Pop O(1)；
//  最坏节点数 O(32·n/32) = O(n)，但版本间共享。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>持久化向量（32 叉前缀树）。</summary>
    template <typename T>
    class PersistentVector final
    {
        static_assert(std::is_copy_constructible_v<T>,
                      "PersistentVector 要求 T 可拷贝构造");
        static_assert(std::is_default_constructible_v<T>,
                      "PersistentVector 要求 T 可默认构造");

    public:
        /// <summary>空向量。</summary>
        PersistentVector() = default;

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>是否为空。</summary>
        [[nodiscard]] bool Empty() const noexcept { return size_ == 0; }

        /// <summary>按索引读取；越界返回 false。</summary>
        [[nodiscard]] bool Get(SizeType index, T& value) const noexcept
        {
            if (index >= size_)
            {
                return false;
            }
            value = ElementAt(index);
            return true;
        }

        /// <summary>按索引读取（不做边界检查）。</summary>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept
        {
            return ElementAt(index);
        }

        /// <summary>追加元素，返回新版本。</summary>
        [[nodiscard]] PersistentVector Push(const T& value) const
        {
            PersistentVector result;
            result.size_ = size_ + 1;
            if (size_ == 0)
            {
                result.depth_ = 1;
                result.root_ = MakeLeaf(0, value);
                return result;
            }
            const SizeType capacity = Capacity(depth_);
            if (size_ == capacity)
            {
                auto newRoot = std::make_shared<Node>();
                newRoot->Leaf = false;
                newRoot->Children[0] = root_;
                result.depth_ = depth_ + 1;
                result.root_ = Insert(newRoot, result.depth_, size_, value);
            }
            else
            {
                result.depth_ = depth_;
                result.root_ = Insert(root_, depth_, size_, value);
            }
            return result;
        }

        /// <summary>覆盖指定位置，返回新版本；越界原样返回。</summary>
        [[nodiscard]] PersistentVector Set(SizeType index, const T& value) const
        {
            if (index >= size_)
            {
                return *this;
            }
            PersistentVector result;
            result.size_ = size_;
            result.depth_ = depth_;
            result.root_ = Update(root_, depth_, index, value);
            return result;
        }

        /// <summary>去掉末尾元素，返回新版本；空向量原样返回。</summary>
        [[nodiscard]] PersistentVector Pop() const
        {
            if (size_ == 0)
            {
                return *this;
            }
            PersistentVector result;
            result.size_ = size_ - 1;
            result.depth_ = depth_;
            result.root_ = root_;
            return result;
        }

        /// <summary>导出为普通数组。</summary>
        [[nodiscard]] std::vector<T> ToVector() const
        {
            std::vector<T> values;
            values.reserve(size_);
            for (SizeType index = 0; index < size_; ++index)
            {
                values.push_back(ElementAt(index));
            }
            return values;
        }

    private:
        static constexpr SizeType Branch = 32;
        static constexpr SizeType BranchBits = 5;

        /// <summary>类型 <c>Node</c>：职责与用法见下列公开成员。</summary>
        struct Node final
        {
            /// <summary>字段 <c>Leaf</c>：保存所属类型的状态。</summary>
            bool Leaf = true;
            std::array<std::shared_ptr<Node>, Branch> Children{};
            std::array<T, Branch> Values{};
        };

        /// <summary>别名 <c>NodePtr</c>：等价于声明中的目标类型。</summary>
        using NodePtr = std::shared_ptr<Node>;

        /// <summary>depth 层的容量 32^depth。</summary>
        [[nodiscard]] static SizeType Capacity(SizeType depth) noexcept
        {
            SizeType capacity = 1;
            for (SizeType level = 0; level < depth; ++level)
            {
                capacity *= Branch;
            }
            return capacity;
        }

        /// <summary>新建只含一个元素的叶。</summary>
        [[nodiscard]] static NodePtr MakeLeaf(SizeType offset, const T& value)
        {
            auto leaf = std::make_shared<Node>();
            leaf->Leaf = true;
            leaf->Values[offset % Branch] = value;
            return leaf;
        }

        /// <summary>第 depth 层的偏移量（叶子层为 0）。</summary>
        [[nodiscard]] static SizeType ShiftFor(SizeType depth) noexcept
        {
            return (depth - 1) * BranchBits;
        }

        /// <summary>沿路径取元素。</summary>
        [[nodiscard]] const T& ElementAt(SizeType index) const noexcept
        {
            const Node* node = root_.get();
            for (SizeType depth = depth_; depth > 1; --depth)
            {
                const SizeType shift = ShiftFor(depth);
                node = node->Children[(index >> shift) & (Branch - 1)].get();
            }
            return node->Values[index & (Branch - 1)];
        }

        /// <summary>路径复制写入；空子树自动创建。</summary>
        [[nodiscard]] static NodePtr Insert(const NodePtr& node, SizeType depth,
                                            SizeType index, const T& value)
        {
            NodePtr copy = node;
            if (depth == 1)
            {
                if (!copy)
                {
                    copy = std::make_shared<Node>();
                    copy->Leaf = true;
                }
                else
                {
                    copy = std::make_shared<Node>(*node);
                }
                copy->Values[index & (Branch - 1)] = value;
                return copy;
            }
            copy = node ? std::make_shared<Node>(*node) : std::make_shared<Node>();
            copy->Leaf = false;
            const SizeType child = (index >> ShiftFor(depth)) & (Branch - 1);
            copy->Children[child] = Insert(node ? node->Children[child] : nullptr,
                                           depth - 1, index, value);
            return copy;
        }

        /// <summary>路径复制覆盖。</summary>
        [[nodiscard]] static NodePtr Update(const NodePtr& node, SizeType depth,
                                            SizeType index, const T& value)
        {
            NodePtr copy = std::make_shared<Node>(*node);
            if (depth == 1)
            {
                copy->Values[index & (Branch - 1)] = value;
                return copy;
            }
            const SizeType child = (index >> ShiftFor(depth)) & (Branch - 1);
            copy->Children[child] = Update(node->Children[child], depth - 1,
                                           index, value);
            return copy;
        }

        NodePtr root_;
        SizeType size_ = 0;
        SizeType depth_ = 1;
    };
}  // namespace ASL::Collections
