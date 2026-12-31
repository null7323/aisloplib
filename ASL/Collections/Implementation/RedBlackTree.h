#pragma once

// ============================================================================
//  ASL/Collections/Implementation/RedBlackTree.h
//  红黑树内核 —— SortedDictionary 与 Set 的公共实现
//
//  为什么用红黑树而不是跳表 / B 树：
//    * 最坏情况 O(log n) 保证（AVL 查找略快但插入删除旋转更多）
//    * 节点即元素，无需额外数组，内存局部性优于跳表
//    * 迭代有序，且迭代器在插入 / 删除其它元素时不失效
//
//  哨兵设计：
//    树内嵌一个 header 节点（不含值）：
//      header.parent  == 根节点
//      header.left    == 最左节点（Begin）
//      header.right   == 最右节点（--End 的结果）
//    这样 End() 就是一个稳定的迭代器，且左右边界维护是 O(1)。
//
//  模板参数：
//    Key         —— 键类型
//    Value       —— 节点存储的值（SortedDictionary 为 Pair<const Key, T>，Set 为 Key）
//    KeyExtractor—— 从 Value 取出 Key 的函数对象
//    Compare     —— 严格弱序比较器
//    Allocator   —— 分配器（会被重绑定到节点类型）
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Traits.h"
#include "../../Core/Utility.h"
#include "../../Memory/Allocator.h"
#include "../../Memory/Memory.h"
#include "KeyExtractor.h"

#include <compare>
#include <iterator>
#include <utility>

namespace ASL::Collections::Implementation
{
    // ------------------------------------------------------------------------
    // 节点：基类只含链接与颜色，便于 header 复用（header 不需要 Value）
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>TreeNodeBase</c>：职责与用法见下列公开成员。</summary>
    struct TreeNodeBase
    {
        /// <summary>保存 <c>parent</c> 的状态；类型与取值范围见声明。</summary>
        TreeNodeBase* parent;
        /// <summary>保存 <c>left</c> 的状态；类型与取值范围见声明。</summary>
        TreeNodeBase* left;
        /// <summary>保存 <c>right</c> 的状态；类型与取值范围见声明。</summary>
        TreeNodeBase* right;
        /// <summary>保存 <c>red</c> 的状态；类型与取值范围见声明。</summary>
        bool red;

        /// <summary>提供 <c>TreeNodeBase</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TreeNodeBase() noexcept
            : parent(nullptr)
            , left(nullptr)
            , right(nullptr)
            , red(true)
        {}

        /// <summary>提供 <c>Minimum</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TreeNodeBase* Minimum(TreeNodeBase* node) noexcept
        {
            while (node->left != nullptr)
            {
                node = node->left;
            }
            return node;
        }

        /// <summary>提供 <c>Maximum</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TreeNodeBase* Maximum(TreeNodeBase* node) noexcept
        {
            while (node->right != nullptr)
            {
                node = node->right;
            }
            return node;
        }

        /// <summary>后继：end()（header）的前进无意义，由调用方保证</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TreeNodeBase* Increment(TreeNodeBase* node) noexcept
        {
            if (node->right != nullptr)
            {
                node = node->right;
                while (node->left != nullptr)
                {
                    node = node->left;
                }
                return node;
            }

            TreeNodeBase* parent = node->parent;
            while (node == parent->right)
            {
                node = parent;
                parent = parent->parent;
            }
            // 若 node 是根节点且其右子树为空，则 parent 是 header，node->right != parent 成立
            if (node->right != parent)
            {
                node = parent;
            }
            return node;
        }

        /// <summary>前驱：对 header（end()）返回最右节点</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TreeNodeBase* Decrement(TreeNodeBase* node) noexcept
        {
            if (node->red && node->parent->parent == node)
            {
                // node 是 header
                return node->right;
            }
            if (node->left != nullptr)
            {
                node = node->left;
                while (node->right != nullptr)
                {
                    node = node->right;
                }
                return node;
            }

            TreeNodeBase* parent = node->parent;
            while (node == parent->left)
            {
                node = parent;
                parent = parent->parent;
            }
            return parent;
        }
    };

    template <typename Value>
    /// <summary>类型 <c>TreeNode</c>：职责与用法见下列公开成员。</summary>
    struct TreeNode : TreeNodeBase
    {
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        Value value;

        template <typename... Args>
        /// <summary>提供 <c>TreeNode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TreeNode(Args&&... args)
            : TreeNodeBase()
            , value(std::forward<Args>(args)...)
        {}
    };

    // ------------------------------------------------------------------------
    // 树迭代器
    // ------------------------------------------------------------------------
    template <typename Value, bool IsConst>
    /// <summary>类型 <c>TreeIterator</c>：职责与用法见下列公开成员。</summary>
    class TreeIterator
    {
    public:
        /// <summary>别名 <c>iterator_category</c>：等价于声明中的目标类型。</summary>
        using iterator_category = std::bidirectional_iterator_tag;
        /// <summary>别名 <c>value_type</c>：等价于声明中的目标类型。</summary>
        using value_type        = Value;
        /// <summary>别名 <c>difference_type</c>：等价于声明中的目标类型。</summary>
        using difference_type   = Pointer;
        /// <summary>别名 <c>pointer</c>：等价于声明中的目标类型。</summary>
        using pointer           = typename std::conditional_t<IsConst, const Value*, Value*>;
        /// <summary>别名 <c>reference</c>：等价于声明中的目标类型。</summary>
        using reference         = typename std::conditional_t<IsConst, const Value&, Value&>;

    private:
        /// <summary>保存 <c>node</c> 的状态；类型与取值范围见声明。</summary>
        TreeNodeBase* node;

        /// <summary>提供 <c>TreeIterator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="nodePointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TreeIterator(TreeNodeBase* nodePointer) noexcept
            : node(nodePointer)
        {}

        template <typename, typename, typename, typename, typename>
        friend class RedBlackTree;

        template <typename, bool>
        friend class TreeIterator;

        /// <summary>提供 <c>Base</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TreeNodeBase* Base() const noexcept
        {
            return node;
        }

    public:
        /// <summary>提供 <c>TreeIterator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TreeIterator() noexcept
            : node(nullptr)
        {}

        template <bool OtherConst>
            /// <summary>提供 <c>requires</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="OtherConst">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            requires (IsConst && !OtherConst)
        /// <summary>提供 <c>TreeIterator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TreeIterator(const TreeIterator<Value, OtherConst>& other) noexcept
            : node(other.node)
        {}

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] reference operator*() const noexcept
        {
            return static_cast<TreeNode<Value>*>(node)->value;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] pointer operator->() const noexcept
        {
            return &(static_cast<TreeNode<Value>*>(node)->value);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        TreeIterator& operator++() noexcept
        {
            node = TreeNodeBase::Increment(node);
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="int">输入参数 <c>int</c>。</param>
        /// <returns>操作结果。</returns>
        TreeIterator operator++(int) noexcept
        {
            TreeIterator temp = *this;
            node = TreeNodeBase::Increment(node);
            return temp;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        TreeIterator& operator--() noexcept
        {
            node = TreeNodeBase::Decrement(node);
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="int">输入参数 <c>int</c>。</param>
        /// <returns>操作结果。</returns>
        TreeIterator operator--(int) noexcept
        {
            TreeIterator temp = *this;
            node = TreeNodeBase::Decrement(node);
            return temp;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const TreeIterator& other) const noexcept
        {
            return node == other.node;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const TreeIterator& other) const noexcept
        {
            return node != other.node;
        }
    };

    // ------------------------------------------------------------------------
    // 红黑树
    // ------------------------------------------------------------------------
    template <typename Key, typename Value, typename KeyExtractor, typename Compare, typename Allocator>
    /// <summary>类型 <c>RedBlackTree</c>：职责与用法见下列公开成员。</summary>
    class RedBlackTree
    {
    private:
        /// <summary>别名 <c>Node</c>：等价于声明中的目标类型。</summary>
        using Node = TreeNode<Value>;
        /// <summary>别名 <c>NodeAllocator</c>：等价于声明中的目标类型。</summary>
        using NodeAllocator = ASL::Memory::RebindAllocator<Allocator, Node>;
        /// <summary>别名 <c>NodeTraits</c>：等价于声明中的目标类型。</summary>
        using NodeTraits = ASL::Memory::AllocatorTraits<NodeAllocator>;

        TreeNodeBase header;      // 哨兵节点
        /// <summary>保存 <c>nodeCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType nodeCount;
        /// <summary>保存 <c>comparator</c> 的状态；类型与取值范围见声明。</summary>
        ASL_NO_UNIQUE_ADDRESS Compare comparator;
        /// <summary>保存 <c>keyExtractor</c> 的状态；类型与取值范围见声明。</summary>
        ASL_NO_UNIQUE_ADDRESS KeyExtractor keyExtractor;
        /// <summary>保存 <c>nodeAllocator</c> 的状态；类型与取值范围见声明。</summary>
        ASL_NO_UNIQUE_ADDRESS NodeAllocator nodeAllocator;

        /// <summary>获取 <c>GetRoot</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] TreeNodeBase* GetRoot() const noexcept
        {
            return header.parent;
        }

        /// <summary>获取 <c>GetLeftmost</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] TreeNodeBase* GetLeftmost() const noexcept
        {
            return header.left;
        }

        /// <summary>获取 <c>GetRightmost</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] TreeNodeBase* GetRightmost() const noexcept
        {
            return header.right;
        }

        /// <summary>提供 <c>KeyOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Key& KeyOf(const Value& value) const
        {
            return keyExtractor(value);
        }

        /// <summary>提供 <c>KeyOfNode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Key& KeyOfNode(TreeNodeBase* node) const
        {
            return keyExtractor(static_cast<Node*>(node)->value);
        }

        /// <summary>提供 <c>AllocateNode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Node* AllocateNode(const Value& value)
        {
            Node* node = NodeTraits::Allocate(nodeAllocator, 1);
            if (node == nullptr)
            {
                return nullptr;
            }
            NodeTraits::Construct(nodeAllocator, node, value);
            return node;
        }

        template <typename... Args>
        /// <summary>提供 <c>AllocateNodeInPlace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Node* AllocateNodeInPlace(Args&&... args)
        {
            Node* node = NodeTraits::Allocate(nodeAllocator, 1);
            if (node == nullptr)
            {
                return nullptr;
            }
            NodeTraits::Construct(nodeAllocator, node, std::forward<Args>(args)...);
            return node;
        }

        /// <summary>提供 <c>DeallocateNode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DeallocateNode(TreeNodeBase* node) noexcept
        {
            Node* typed = static_cast<Node*>(node);
            NodeTraits::Destroy(nodeAllocator, typed);
            NodeTraits::Deallocate(nodeAllocator, typed, 1);
        }

        // --------------------------------------------------------------------
        // 旋转（处理 header：根的 parent 指向 header）
        // --------------------------------------------------------------------
        /// <summary>提供 <c>RotateLeft</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RotateLeft(TreeNodeBase* x) noexcept
        {
            TreeNodeBase* y = x->right;
            x->right = y->left;
            if (y->left != nullptr)
            {
                y->left->parent = x;
            }
            y->parent = x->parent;

            if (x == GetRoot())
            {
                header.parent = y;
            }
            else if (x == x->parent->left)
            {
                x->parent->left = y;
            }
            else
            {
                x->parent->right = y;
            }

            y->left = x;
            x->parent = y;
        }

        /// <summary>提供 <c>RotateRight</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RotateRight(TreeNodeBase* x) noexcept
        {
            TreeNodeBase* y = x->left;
            x->left = y->right;
            if (y->right != nullptr)
            {
                y->right->parent = x;
            }
            y->parent = x->parent;

            if (x == GetRoot())
            {
                header.parent = y;
            }
            else if (x == x->parent->right)
            {
                x->parent->right = y;
            }
            else
            {
                x->parent->left = y;
            }

            y->right = x;
            x->parent = y;
        }

        /// <summary>插入后修复颜色与平衡</summary>
        /// <param name="z">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void InsertFixup(TreeNodeBase* z) noexcept
        {
            while (z != GetRoot() && z->parent->red)
            {
                TreeNodeBase* grand = z->parent->parent;
                if (z->parent == grand->left)
                {
                    TreeNodeBase* uncle = grand->right;
                    if (uncle != nullptr && uncle->red)
                    {
                        z->parent->red = false;
                        uncle->red = false;
                        grand->red = true;
                        z = grand;
                    }
                    else
                    {
                        if (z == z->parent->right)
                        {
                            z = z->parent;
                            RotateLeft(z);
                        }
                        z->parent->red = false;
                        z->parent->parent->red = true;
                        RotateRight(z->parent->parent);
                    }
                }
                else
                {
                    TreeNodeBase* uncle = grand->left;
                    if (uncle != nullptr && uncle->red)
                    {
                        z->parent->red = false;
                        uncle->red = false;
                        grand->red = true;
                        z = grand;
                    }
                    else
                    {
                        if (z == z->parent->left)
                        {
                            z = z->parent;
                            RotateRight(z);
                        }
                        z->parent->red = false;
                        z->parent->parent->red = true;
                        RotateLeft(z->parent->parent);
                    }
                }
            }
            TreeNodeBase* root = GetRoot();
            if (root != nullptr)
            {
                root->red = false;
            }
        }

        /// <summary>删除节点并修复平衡；返回被摘除的节点（调用方负责释放）</summary>
        /// <param name="z">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TreeNodeBase* EraseAndRebalance(TreeNodeBase* z) noexcept
        {
            TreeNodeBase* y = z;
            TreeNodeBase* x = nullptr;
            TreeNodeBase* xParent = nullptr;

            if (y->left == nullptr)
            {
                x = y->right;
            }
            else if (y->right == nullptr)
            {
                x = y->left;
            }
            else
            {
                y = y->right;
                while (y->left != nullptr)
                {
                    y = y->left;
                }
                x = y->right;
            }

            if (y != z)
            {
                // 用后继 y 顶替 z 的位置（z 有两个孩子，不可能是边界节点）
                z->left->parent = y;
                y->left = z->left;

                if (y != z->right)
                {
                    xParent = y->parent;
                    if (x != nullptr)
                    {
                        x->parent = y->parent;
                    }
                    y->parent->left = x;
                    y->right = z->right;
                    z->right->parent = y;
                }
                else
                {
                    xParent = y;
                }

                if (GetRoot() == z)
                {
                    header.parent = y;
                }
                else if (z->parent->left == z)
                {
                    z->parent->left = y;
                }
                else
                {
                    z->parent->right = y;
                }
                y->parent = z->parent;

                bool tempRed = y->red;
                y->red = z->red;
                z->red = tempRed;

                y = z;   // 现在 y 指向真正要摘除的节点
            }
            else
            {
                xParent = y->parent;
                if (x != nullptr)
                {
                    x->parent = y->parent;
                }
                if (GetRoot() == z)
                {
                    header.parent = x;
                }
                else if (z->parent->left == z)
                {
                    z->parent->left = x;
                }
                else
                {
                    z->parent->right = x;
                }

                if (GetLeftmost() == z)
                {
                    header.left = (z->right == nullptr) ? z->parent : TreeNodeBase::Minimum(x);
                }
                if (GetRightmost() == z)
                {
                    header.right = (z->left == nullptr) ? z->parent : TreeNodeBase::Maximum(x);
                }
            }

            // 只有摘除黑色节点才破坏黑高，需要修复
            if (!y->red)
            {
                while (x != GetRoot() && (x == nullptr || !x->red))
                {
                    if (x == xParent->left)
                    {
                        TreeNodeBase* sibling = xParent->right;
                        if (sibling->red)
                        {
                            sibling->red = false;
                            xParent->red = true;
                            RotateLeft(xParent);
                            sibling = xParent->right;
                        }
                        if ((sibling->left == nullptr || !sibling->left->red) &&
                            (sibling->right == nullptr || !sibling->right->red))
                        {
                            sibling->red = true;
                            x = xParent;
                            xParent = xParent->parent;
                        }
                        else
                        {
                            if (sibling->right == nullptr || !sibling->right->red)
                            {
                                if (sibling->left != nullptr)
                                {
                                    sibling->left->red = false;
                                }
                                sibling->red = true;
                                RotateRight(sibling);
                                sibling = xParent->right;
                            }
                            sibling->red = xParent->red;
                            xParent->red = false;
                            if (sibling->right != nullptr)
                            {
                                sibling->right->red = false;
                            }
                            RotateLeft(xParent);
                            break;
                        }
                    }
                    else
                    {
                        TreeNodeBase* sibling = xParent->left;
                        if (sibling->red)
                        {
                            sibling->red = false;
                            xParent->red = true;
                            RotateRight(xParent);
                            sibling = xParent->left;
                        }
                        if ((sibling->right == nullptr || !sibling->right->red) &&
                            (sibling->left == nullptr || !sibling->left->red))
                        {
                            sibling->red = true;
                            x = xParent;
                            xParent = xParent->parent;
                        }
                        else
                        {
                            if (sibling->left == nullptr || !sibling->left->red)
                            {
                                if (sibling->right != nullptr)
                                {
                                    sibling->right->red = false;
                                }
                                sibling->red = true;
                                RotateLeft(sibling);
                                sibling = xParent->left;
                            }
                            sibling->red = xParent->red;
                            xParent->red = false;
                            if (sibling->left != nullptr)
                            {
                                sibling->left->red = false;
                            }
                            RotateRight(xParent);
                            break;
                        }
                    }
                }
                if (x != nullptr)
                {
                    x->red = false;
                }
            }

            --nodeCount;
            return z;
        }

        /// <summary>递归释放整棵树</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DestroySubtree(TreeNodeBase* node) noexcept
        {
            while (node != nullptr)
            {
                DestroySubtree(node->right);
                TreeNodeBase* leftChild = node->left;
                DeallocateNode(node);
                node = leftChild;
            }
        }

    public:
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator = TreeIterator<Value, false>;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = TreeIterator<Value, true>;

        /// <summary>提供 <c>RedBlackTree</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RedBlackTree()
            : header()
            , nodeCount(0)
            , comparator()
            , keyExtractor()
            , nodeAllocator()
        {
            // header 标记为红色用于 Decrement 的自我识别
            header.red = true;
            header.parent = nullptr;
            header.left = &header;
            header.right = &header;
        }

        /// <summary>提供 <c>RedBlackTree</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit RedBlackTree(const Compare& compare)
            : header()
            , nodeCount(0)
            , comparator(compare)
            , keyExtractor()
            , nodeAllocator()
        {
            header.red = true;
            header.parent = nullptr;
            header.left = &header;
            header.right = &header;
        }

        /// <summary>提供 <c>RedBlackTree</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RedBlackTree(const RedBlackTree& other)
            : header()
            , nodeCount(0)
            , comparator(other.comparator)
            , keyExtractor(other.keyExtractor)
            , nodeAllocator()
        {
            header.red = true;
            header.parent = nullptr;
            header.left = &header;
            header.right = &header;
            for (ConstIterator it = other.Begin(); it != other.End(); ++it)
            {
                InsertEqual(*it);
            }
        }

        /// <summary>提供 <c>RedBlackTree</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RedBlackTree(RedBlackTree&& other) noexcept
            : header()
            , nodeCount(other.nodeCount)
            , comparator(std::move(other.comparator))
            , keyExtractor(std::move(other.keyExtractor))
            , nodeAllocator(std::move(other.nodeAllocator))
        {
            header.red = true;
            if (other.nodeCount == 0)
            {
                header.parent = nullptr;
                header.left = &header;
                header.right = &header;
            }
            else
            {
                header.parent = other.header.parent;
                header.left = other.header.left;
                header.right = other.header.right;
                header.parent->parent = &header;

                other.header.parent = nullptr;
                other.header.left = &other.header;
                other.header.right = &other.header;
                other.nodeCount = 0;
            }
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        RedBlackTree& operator=(const RedBlackTree& other)
        {
            if (this != &other)
            {
                Clear();
                comparator = other.comparator;
                for (ConstIterator it = other.Begin(); it != other.End(); ++it)
                {
                    InsertEqual(*it);
                }
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        RedBlackTree& operator=(RedBlackTree&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                nodeCount = other.nodeCount;
                comparator = std::move(other.comparator);
                if (other.nodeCount != 0)
                {
                    header.parent = other.header.parent;
                    header.left = other.header.left;
                    header.right = other.header.right;
                    header.parent->parent = &header;

                    other.header.parent = nullptr;
                    other.header.left = &other.header;
                    other.header.right = &other.header;
                    other.nodeCount = 0;
                }
            }
            return *this;
        }

        /// <summary>提供 <c>~RedBlackTree</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~RedBlackTree()
        {
            Clear();
        }

        // --------------------------------------------------------------------
        // 迭代器
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            return Iterator(header.left);
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            return ConstIterator(header.left);
        }

        /// <summary>提供 <c>CBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept
        {
            return ConstIterator(header.left);
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator End() noexcept
        {
            return Iterator(const_cast<TreeNodeBase*>(&header));
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return ConstIterator(const_cast<TreeNodeBase*>(&header));
        }

        /// <summary>提供 <c>CEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return ConstIterator(const_cast<TreeNodeBase*>(&header));
        }

        // --------------------------------------------------------------------
        // 查找
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Iterator Find(const Key& key)
        {
            TreeNodeBase* node = GetRoot();
            // 每个节点只取一次键引用（原来两次比较各取一次），并且在比较器是
            // std::less<Key> 且 Key 支持三路比较时用 `<=>` 一次定序：
            // 从「每层两次 operator<」降到「每层一次比较」，红黑树查找的层数成本直接减半。
            if constexpr (std::is_same_v<Compare, std::less<Key>> &&
                          std::three_way_comparable<Key>)
            {
                while (node != nullptr)
                {
                    const Key& nodeKey = KeyOfNode(node);
                    const auto order = (key <=> nodeKey);
                    if (order < 0)
                    {
                        node = node->left;
                    }
                    else if (order > 0)
                    {
                        node = node->right;
                    }
                    else
                    {
                        return Iterator(node);
                    }
                }
                return End();
            }
            while (node != nullptr)
            {
                const Key& nodeKey = KeyOfNode(node);
                if (comparator(key, nodeKey))
                {
                    node = node->left;
                }
                else if (comparator(nodeKey, key))
                {
                    node = node->right;
                }
                else
                {
                    return Iterator(node);
                }
            }
            return End();
        }

        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstIterator Find(const Key& key) const
        {
            TreeNodeBase* node = GetRoot();
            while (node != nullptr)
            {
                if (comparator(key, KeyOfNode(node)))
                {
                    node = node->left;
                }
                else if (comparator(KeyOfNode(node), key))
                {
                    node = node->right;
                }
                else
                {
                    return ConstIterator(node);
                }
            }
            return End();
        }

        /// <summary>第一个不小于 key 的位置</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Iterator LowerBound(const Key& key)
        {
            TreeNodeBase* node = GetRoot();
            TreeNodeBase* result = const_cast<TreeNodeBase*>(&header);
            while (node != nullptr)
            {
                if (!comparator(KeyOfNode(node), key))
                {
                    result = node;
                    node = node->left;
                }
                else
                {
                    node = node->right;
                }
            }
            return Iterator(result);
        }

        /// <summary>提供 <c>LowerBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator LowerBound(const Key& key) const
        {
            TreeNodeBase* node = GetRoot();
            TreeNodeBase* result = const_cast<TreeNodeBase*>(&header);
            while (node != nullptr)
            {
                if (!comparator(KeyOfNode(node), key))
                {
                    result = node;
                    node = node->left;
                }
                else
                {
                    node = node->right;
                }
            }
            return ConstIterator(result);
        }

        /// <summary>第一个大于 key 的位置</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator UpperBound(const Key& key)
        {
            TreeNodeBase* node = GetRoot();
            TreeNodeBase* result = const_cast<TreeNodeBase*>(&header);
            while (node != nullptr)
            {
                if (comparator(key, KeyOfNode(node)))
                {
                    result = node;
                    node = node->left;
                }
                else
                {
                    node = node->right;
                }
            }
            return Iterator(result);
        }

        /// <summary>提供 <c>UpperBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator UpperBound(const Key& key) const
        {
            TreeNodeBase* node = GetRoot();
            TreeNodeBase* result = const_cast<TreeNodeBase*>(&header);
            while (node != nullptr)
            {
                if (comparator(key, KeyOfNode(node)))
                {
                    result = node;
                    node = node->left;
                }
                else
                {
                    node = node->right;
                }
            }
            return ConstIterator(result);
        }

        /// <summary>返回 <c>CountKey</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType CountKey(const Key& key) const
        {
            ConstIterator lower = LowerBound(key);
            SizeType result = 0;
            while (lower != End() && !comparator(key, keyExtractor(*lower)))
            {
                ++result;
                ++lower;
            }
            return result;
        }

        /// <summary>把节点挂到 parent 的指定方向并完成插入修复</summary>
        /// <param name="newNode">其类型与用途由方法签名决定。</param>
        /// <param name="parent">其类型与用途由方法签名决定。</param>
        /// <param name="insertLeft">其类型与用途由方法签名决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        Iterator AttachNode(Node* newNode, TreeNodeBase* parent, bool insertLeft)
        {
            newNode->parent = parent;
            newNode->left = nullptr;
            newNode->right = nullptr;
            newNode->red = true;

            if (parent == &header)
            {
                header.parent = newNode;
                header.left = newNode;
                header.right = newNode;
            }
            else if (insertLeft)
            {
                parent->left = newNode;
                if (parent == header.left)
                {
                    header.left = newNode;
                }
            }
            else
            {
                parent->right = newNode;
                if (parent == header.right)
                {
                    header.right = newNode;
                }
            }

            InsertFixup(newNode);
            ++nodeCount;
            return Iterator(newNode);
        }

        /// <summary>插入（允许重复键）：返回新节点迭代器</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        Iterator InsertEqual(const Value& value)
        {
            TreeNodeBase* node = GetRoot();
            TreeNodeBase* parent = const_cast<TreeNodeBase*>(&header);
            bool goLeft = true;

            while (node != nullptr)
            {
                parent = node;
                goLeft = comparator(KeyOf(value), KeyOfNode(node));
                node = goLeft ? node->left : node->right;
            }

            Node* newNode = AllocateNode(value);
            if (newNode == nullptr)
            {
                return End();
            }
            return AttachNode(newNode, parent, goLeft);
        }

        /// <summary>插入（键唯一）：已存在则返回 {已存在节点, false}</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        Pair<Iterator, bool> InsertUnique(const Value& value)
        {
            TreeNodeBase* node = GetRoot();
            TreeNodeBase* parent = const_cast<TreeNodeBase*>(&header);
            bool goLeft = true;

            while (node != nullptr)
            {
                parent = node;
                goLeft = comparator(KeyOf(value), KeyOfNode(node));
                node = goLeft ? node->left : node->right;
            }

            Iterator insertionPoint(parent);
            if (goLeft)
            {
                // parent 的键 >= value：若 parent 是最左节点则必定可插入
                if (insertionPoint == Begin())
                {
                    Node* newNode = AllocateNode(value);
                    if (newNode == nullptr)
                    {
                        return Pair<Iterator, bool>(End(), false);
                    }
                    return Pair<Iterator, bool>(AttachNode(newNode, parent, true), true);
                }
                --insertionPoint;   // 回退到前驱
            }

            // 若前驱（或 parent）与 value 等价，则视为重复
            if (comparator(keyExtractor(*insertionPoint), KeyOf(value)))
            {
                Node* newNode = AllocateNode(value);
                if (newNode == nullptr)
                {
                    return Pair<Iterator, bool>(End(), false);
                }
                return Pair<Iterator, bool>(AttachNode(newNode, parent, goLeft), true);
            }
            return Pair<Iterator, bool>(insertionPoint, false);
        }

        template <typename... Args>
        /// <summary>就地构造（键唯一）</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        Pair<Iterator, bool> EmplaceUnique(Args&&... args)
        {
            Node* newNode = AllocateNodeInPlace(std::forward<Args>(args)...);
            if (newNode == nullptr)
            {
                return Pair<Iterator, bool>(End(), false);
            }

            const Key& key = KeyOf(newNode->value);
            TreeNodeBase* node = GetRoot();
            TreeNodeBase* parent = const_cast<TreeNodeBase*>(&header);
            bool goLeft = true;

            while (node != nullptr)
            {
                parent = node;
                goLeft = comparator(key, KeyOfNode(node));
                node = goLeft ? node->left : node->right;
            }

            Iterator insertionPoint(parent);
            if (goLeft)
            {
                if (insertionPoint == Begin())
                {
                    return Pair<Iterator, bool>(AttachNode(newNode, parent, true), true);
                }
                --insertionPoint;
            }

            if (comparator(keyExtractor(*insertionPoint), key))
            {
                return Pair<Iterator, bool>(AttachNode(newNode, parent, goLeft), true);
            }

            // 键重复：销毁刚构造的节点
            DeallocateNode(newNode);
            return Pair<Iterator, bool>(insertionPoint, false);
        }

        /// <summary>删除迭代器所指节点，返回后继</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        Iterator Erase(Iterator position)
        {
            TreeNodeBase* node = position.node;
            TreeNodeBase* next = TreeNodeBase::Increment(node);
            DeallocateNode(EraseAndRebalance(node));
            return Iterator(next);
        }

        /// <summary>删除所有键等于 key 的节点，返回删除个数</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        SizeType EraseKey(const Key& key)
        {
            SizeType removed = 0;
            Iterator lower = LowerBound(key);
            while (lower != End() && !comparator(key, keyExtractor(*lower)))
            {
                lower = Erase(lower);
                ++removed;
            }
            return removed;
        }

        /// <summary>清空</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        void Clear() noexcept
        {
            DestroySubtree(GetRoot());
            header.parent = nullptr;
            header.left = &header;
            header.right = &header;
            nodeCount = 0;
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(RedBlackTree& other) noexcept
        {
            if (nodeCount == 0 && other.nodeCount == 0)
            {
                return;
            }
            if (nodeCount == 0)
            {
                // 只有 other 非空：搬过来
                header.parent = other.header.parent;
                header.left = other.header.left;
                header.right = other.header.right;
                header.parent->parent = &header;
            }
            else if (other.nodeCount == 0)
            {
                other.header.parent = header.parent;
                other.header.left = header.left;
                other.header.right = header.right;
                other.header.parent->parent = &other.header;
            }
            else
            {
                TreeNodeBase* tempRoot = header.parent;
                header.parent = other.header.parent;
                other.header.parent = tempRoot;

                TreeNodeBase* tempLeft = header.left;
                header.left = other.header.left;
                other.header.left = tempLeft;

                TreeNodeBase* tempRight = header.right;
                header.right = other.header.right;
                other.header.right = tempRight;

                header.parent->parent = &header;
                other.header.parent->parent = &other.header;
            }

            SizeType tempCount = nodeCount;
            nodeCount = other.nodeCount;
            other.nodeCount = tempCount;

            using std::swap;
            swap(comparator, other.comparator);
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return nodeCount == 0;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return nodeCount;
        }

        /// <summary>校验红黑性质（供测试与断言使用；复杂度 O(n)）</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] bool VerifyIntegrity() const
        {
            if (nodeCount == 0)
            {
                return header.parent == nullptr && header.left == &header && header.right == &header;
            }
            if (GetRoot()->red)
            {
                return false;
            }

            // 沿最左路径统计黑色节点数（注意：根的 parent 指回 header，必须以此为终点）
            SizeType blackHeight = 0;
            for (TreeNodeBase* node = GetLeftmost(); node != &header; node = node->parent)
            {
                if (!node->red)
                {
                    ++blackHeight;
                }
            }
            return VerifySubtree(GetRoot(), blackHeight, 0);
        }

    private:
        /// <summary>校验输入是否满足 <c>VerifySubtree</c> 描述的约束。</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <param name="expectedBlackHeight">其类型与用途由方法签名决定。</param>
        /// <param name="currentBlack">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool VerifySubtree(TreeNodeBase* node, SizeType expectedBlackHeight, SizeType currentBlack) const
        {
            if (node == nullptr)
            {
                // 每条根 → 空链的路径上，黑色节点数必须一致
                return currentBlack == expectedBlackHeight;
            }
            // 红色节点不能有红色孩子
            if (node->red)
            {
                if (node->left != nullptr && node->left->red)
                {
                    return false;
                }
                if (node->right != nullptr && node->right->red)
                {
                    return false;
                }
            }
            SizeType nextBlack = currentBlack + (node->red ? 0 : 1);
            return VerifySubtree(node->left, expectedBlackHeight, nextBlack) &&
                   VerifySubtree(node->right, expectedBlackHeight, nextBlack);
        }
    };

}  // namespace ASL::Collections::Implementation
