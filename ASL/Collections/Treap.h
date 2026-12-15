#pragma once

// ============================================================================
//  ASL/Collections/Treap.h
//  Treap —— 随机优先二叉搜索树（Seidel &amp; Aragon, "Randomized Search Trees",
//  Algorithmica 16(4/5):464-497, 1996）
//
//    * Treap()                         —— 构造空树，PRNG 固定种子
//    * Insert(key, value)              —— 插入；键已存在返回 false（不覆盖）
//    * InsertOrAssign(key, value)      —— 插入或覆盖既有值
//    * Remove(key)                     —— 删除；不存在返回 false
//    * TryGet(key, value)              —— 查值，O(log n) 期望
//    * Contains(key)                   —— 判存在，O(log n) 期望
//    * Count()                         —— 元素个数，O(1)
//    * Clear()                         —— 清空并复位 PRNG
//    * ForEach(visitor)                —— 中序升序遍历，支持 bool 提前终止
//    * Height()                        —— 树高（诊断用，验证 O(log n)）
//
//  算法依据（为什么它是 Treap）
//  --------------------------------------------------------------------------
//  Treap 同时维持两条不变量：
//    (1) BST 不变量：左子树键 &lt; 本节点键 &lt; 右子树键（由 Compare 定义）；
//    (2) 堆不变量：每个节点的 priority 严格高于其两个子女（本实现取"大者
//        在上"的 max-heap 约定）。
//  创建节点时为其抽取一个随机 priority，之后不再改变。于是树的形状与键的
//  插入顺序解耦：给定同一组键，期望形状等同于"按 priority 排序后依次插入
//  得到的笛卡尔树"。Seidel &amp; Aragon 证明，只要 priority 独立同分布于
//  连续区间，树高期望为 O(log n)，与输入是否有序无关——这正是对抗"有序
//  输入把普通 BST 退化成链表"的关键。
//
//  插入：先按 BST 规则落到叶子，再沿路径向上按堆不变量旋转（bubble-up）。
//  删除：按 BST 规则找到目标，通过与较高 priority 子女旋转把它逐步下沉到
//  叶子后摘除（rotation-down）——这是 Seidel-Aragon 原文给出的删除过程。
//  两个过程涉及的旋转次数期望均为 O(1)（几何分布），故单次操作期望 O(log n)。
//
//  随机源（可复现性）
//  --------------------------------------------------------------------------
//  采用内建 splitmix64 风格的 PRNG，单一 64 位状态、固定种子，绝不使用
//  std::random_device（其输出不可复现，也会让测试形状随机漂移）。固定种子
//  意味着同样的插入序列总得到同一棵树；Clear() 复位种子，使"清空再重建"
//  完全可复现。priority 只在真正新建节点时才抽取，因此重复键的 Insert /
//  InsertOrAssign 不会消耗随机序列，形状不受重复操作干扰。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 键唯一：Compare 必须构成严格弱序（默认 std::less&lt;Key&gt;）；
//  * 每个节点都是真实数据节点，Value 直接按值存储（不像 BTree 的内部节点
//    只是分隔键，需要 optional 占位来避免要求默认构造），故本实现无需
//    std::optional 即可持有任意可拷贝构造的 Value；
//  * ForEach 期间不得修改容器；visitor 接收 (const Key&amp;, const Value&amp;)
//    或 (const Key&amp;)，返回 bool 时 false 提前终止；
//  * header-only，内部实现置于 ASL::Collections::Implementation。
// ============================================================================

#include "../Core/Types.h"

#include <functional>
#include <utility>

namespace ASL::Collections
{
    namespace Implementation
    {
        /// <summary>
        /// splitmix64 风格的确定性 64 位 PRNG，为 Treap 节点生成 priority。
        /// </summary>
        /// <remarks>
        /// 为什么是 splitmix64：它是基于计数器的发生器——每一步先把一个固定的
        /// 黄金比例常数加到状态上，再用异或移位与两个 32 位魔数做雪崩混合。状态
        /// 空间为 2^64 且加数与其互素，因而覆盖全部 2^64 个状态（全周期），天然
        /// 给出近似独立同分布的 64 位输出。相比 std::mt19937（状态大、结果依赖实现）
        /// 和 std::random_device（不可复现），它只有 8 字节状态、跨编译器结果一致，
        /// 恰好满足"固定种子下树形可复现"的测试诉求。输出被当作 priority 直接比较
        /// 大小，不需要归一化到浮点区间。
        /// </remarks>
        struct TreapRandom final
        {
            /// <summary>初始种子（固定，保证可复现）。</summary>
            static constexpr UInt64 Seed = 0x243F6A8885A308D3ull;

            /// <summary>每一步加到状态上的黄金比例常数（splitmix64 增量）。</summary>
            static constexpr UInt64 Gamma = 0x9E3779B97F4A7C15ull;

            /// <summary>当前状态。</summary>
            UInt64 state = Seed;

            /// <summary>抽取下一个 priority。</summary>
            /// <returns>混合后的 64 位伪随机数。</returns>
            UInt64 NextPriority() noexcept
            {
                UInt64 z = (state += Gamma);
                z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
                z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
                return z ^ (z >> 31);
            }

            /// <summary>复位到固定种子，使 Clear() 后重建的树形可复现。</summary>
            void Reset() noexcept { state = Seed; }
        };

        /// <summary>Treap 的物理节点。</summary>
        /// <remarks>
        /// priority 在构造时一次性抽取、终生不变。Value 直接按值存储：Treap 的每个
        /// 节点都对应一个真实键（不存在"只做分隔、不存卫星数据"的内部节点），因此
        /// 与 BTree 不同，这里不需要 optional 占位，也不要求 Value 可默认构造。
        /// </remarks>
        /// <typeparam name="Key">键类型。</typeparam>
        /// <typeparam name="Value">关联值类型。</typeparam>
        template <typename Key, typename Value>
        struct TreapNode final
        {
            /// <summary>键。</summary>
            Key key;
            /// <summary>关联值。</summary>
            Value value;
            /// <summary>随机优先级；大者在堆中更靠上。</summary>
            UInt64 priority;
            /// <summary>左子女。</summary>
            TreapNode* left = nullptr;
            /// <summary>右子女。</summary>
            TreapNode* right = nullptr;

            /// <summary>以给定键、值与优先级构造节点。</summary>
            TreapNode(const Key& k, const Value& v, UInt64 p)
                : key(k)
                , value(v)
                , priority(p)
            {
            }
        };
    }  // namespace Implementation

    /// <summary>
    /// Treap：随机优先二叉搜索树。期望 O(log n) 的查找 / 插入 / 删除，
    /// 中序遍历按 Compare 升序。
    /// </summary>
    /// <typeparam name="Key">键类型，需可由 Compare 比较。</typeparam>
    /// <typeparam name="Value">关联值类型，需可拷贝构造与赋值。</typeparam>
    /// <typeparam name="Compare">严格弱序比较器，默认 std::less&lt;Key&gt;。</typeparam>
    template <typename Key, typename Value, typename Compare = std::less<Key>>
    class Treap final
    {
        /// <summary>别名 <c>Node</c>：等价于声明中的目标类型。</summary>
        using Node = Implementation::TreapNode<Key, Value>;

    public:
        /// <summary>构造空树；PRNG 置于固定种子。</summary>
        Treap() = default;

        /// <summary>析构：释放全部节点。</summary>
        ~Treap() { DestroySubtree(root); }

        /// <summary>构造 <c>Treap</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Treap&amp;</c>。</param>
        Treap(const Treap&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Treap&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Treap& operator=(const Treap&) = delete;

        /// <summary>移动构造：接管另一棵树的根节点与状态。</summary>
        /// <param name="other">源树。</param>
        Treap(Treap&& other) noexcept
            : root(other.root)
            , elementCount(other.elementCount)
            , compare(std::move(other.compare))
            , random(other.random)
        {
            other.root = nullptr;
            other.elementCount = 0;
            other.random.Reset();
        }

        /// <summary>移动赋值：先释放自身，再接管另一棵树。</summary>
        /// <param name="other">源树。</param>
        /// <returns>自身引用。</returns>
        Treap& operator=(Treap&& other) noexcept
        {
            if (this != &other)
            {
                DestroySubtree(root);
                root = other.root;
                elementCount = other.elementCount;
                compare = std::move(other.compare);
                random = other.random;
                other.root = nullptr;
                other.elementCount = 0;
                other.random.Reset();
            }
            return *this;
        }

        /// <summary>插入键值对。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新建节点返回 true；键已存在返回 false 且不覆盖原值。</returns>
        /// <remarks>
        /// 沿 BST 路径下行到空位后新建节点并抽取 priority，再在回溯时按堆不变量
        /// 向上旋转（bubble-up）。重复键不会到达空位，因而不会消耗随机数。
        /// </remarks>
        bool Insert(const Key& key, const Value& value)
        {
            bool inserted = false;
            root = InsertNode(root, key, value, inserted, false);
            if (inserted)
            {
                ++elementCount;
            }
            return inserted;
        }

        /// <summary>插入键值对；键已存在则覆盖其值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新建节点返回 true；覆盖既有值返回 false。</returns>
        /// <remarks>
        /// 与 Insert 共用同一条旋转插入路径，仅在命中既有键时改写 value。覆盖
        /// 不改变键也不改变 priority，故不影响树形或随机序列。
        /// </remarks>
        bool InsertOrAssign(const Key& key, const Value& value)
        {
            bool inserted = false;
            root = InsertNode(root, key, value, inserted, true);
            if (inserted)
            {
                ++elementCount;
            }
            return inserted;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键。</param>
        /// <returns>删除成功返回 true；键不存在返回 false。</returns>
        /// <remarks>
        /// 命中目标后，让它与 priority 更高的子女旋转，逐步下沉到叶子再摘除
        /// （Seidel-Aragon 的 rotation-down 删除）。旋转只沿一条路径进行，
        /// 期望步数 O(1)，整体仍为 O(log n) 期望。
        /// </remarks>
        bool Remove(const Key& key)
        {
            bool removed = false;
            root = RemoveNode(root, key, removed);
            if (removed)
            {
                --elementCount;
            }
            return removed;
        }

        /// <summary>查找键对应的值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">命中时写入其值。</param>
        /// <returns>命中返回 true，否则 false（且不修改 value）。</returns>
        [[nodiscard]] bool TryGet(const Key& key, Value& value) const
        {
            const Node* current = root;
            while (current != nullptr)
            {
                if (compare(key, current->key))
                {
                    current = current->left;
                }
                else if (compare(current->key, key))
                {
                    current = current->right;
                }
                else
                {
                    value = current->value;
                    return true;
                }
            }
            return false;
        }

        /// <summary>判断键是否存在。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const Key& key) const
        {
            const Node* current = root;
            while (current != nullptr)
            {
                if (compare(key, current->key))
                {
                    current = current->left;
                }
                else if (compare(current->key, key))
                {
                    current = current->right;
                }
                else
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>元素个数。</summary>
        /// <returns>当前节点数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount; }

        /// <summary>清空容器，并把 PRNG 复位到固定种子。</summary>
        /// <remarks>复位保证 Clear() 之后以相同序列重建可得到完全相同的树形。</remarks>
        void Clear() noexcept
        {
            DestroySubtree(root);
            root = nullptr;
            elementCount = 0;
            random.Reset();
        }

        /// <summary>中序升序遍历所有键值对。</summary>
        /// <typeparam name="Visitor">访问器类型。</typeparam>
        /// <param name="visitor">
        /// 可接收 (const Key&amp;, const Value&amp;) 或 (const Key&amp;)；返回 bool
        /// 时 false 表示停止遍历，其余返回类型表示始终继续。
        /// </param>
        /// <remarks>
        /// BST 不变量（左 &lt; 本 &lt; 右）保证"左 → 本 → 右"的中序序列按 Compare 升序。
        /// 递归深度等于树高，期望 O(log n)。
        /// </remarks>
        template <typename Visitor>
        void ForEach(Visitor&& visitor) const
        {
            InOrder(root, visitor);
        }

        /// <summary>树高（根节点记为 1，空树为 0），诊断用。</summary>
        /// <returns>根到叶的最大节点层数。</returns>
        [[nodiscard]] UInt32 Height() const noexcept { return HeightOf(root); }

    private:
        /// <summary>左旋：把 node 的右子女提升为局部根。</summary>
        /// <param name="node">旋转支点。</param>
        /// <returns>旋转后的局部根。</returns>
        static Node* RotateLeft(Node* node) noexcept
        {
            Node* pivot = node->right;
            node->right = pivot->left;
            pivot->left = node;
            return pivot;
        }

        /// <summary>右旋：把 node 的左子女提升为局部根。</summary>
        /// <param name="node">旋转支点。</param>
        /// <returns>旋转后的局部根。</returns>
        static Node* RotateRight(Node* node) noexcept
        {
            Node* pivot = node->left;
            node->left = pivot->right;
            pivot->right = node;
            return pivot;
        }

        /// <summary>旋转插入的递归核心。</summary>
        /// <param name="node">当前子树根。</param>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="inserted">回传是否新建了节点。</param>
        /// <param name="assignExisting">命中既有键时是否覆盖其值。</param>
        /// <returns>调整后的子树根。</returns>
        Node* InsertNode(Node* node, const Key& key, const Value& value,
                         bool& inserted, bool assignExisting)
        {
            if (node == nullptr)
            {
                inserted = true;
                // 只有真正新建节点才抽取 priority：重复键不消耗随机序列。
                return new Node(key, value, random.NextPriority());
            }

            if (compare(key, node->key))
            {
                node->left = InsertNode(node->left, key, value, inserted, assignExisting);
                // 堆不变量被子节点打破时立即旋转；若插入是重复键，左子女未变且
                // 其 priority 本就低于本节点，条件为假，不会产生多余旋转。
                if (node->left->priority > node->priority)
                {
                    node = RotateRight(node);
                }
            }
            else if (compare(node->key, key))
            {
                node->right = InsertNode(node->right, key, value, inserted, assignExisting);
                if (node->right->priority > node->priority)
                {
                    node = RotateLeft(node);
                }
            }
            else
            {
                // 键相等：不新建节点，不抽取 priority。
                if (assignExisting)
                {
                    node->value = value;
                }
            }
            return node;
        }

        /// <summary>旋转下沉删除的递归核心。</summary>
        /// <param name="node">当前子树根。</param>
        /// <param name="key">待删键。</param>
        /// <param name="removed">回传是否命中并删除。</param>
        /// <returns>调整后的子树根。</returns>
        Node* RemoveNode(Node* node, const Key& key, bool& removed)
        {
            if (node == nullptr)
            {
                return nullptr;
            }

            if (compare(key, node->key))
            {
                node->left = RemoveNode(node->left, key, removed);
            }
            else if (compare(node->key, key))
            {
                node->right = RemoveNode(node->right, key, removed);
            }
            else
            {
                removed = true;
                if (node->left == nullptr)
                {
                    Node* right = node->right;
                    delete node;
                    return right;
                }
                if (node->right == nullptr)
                {
                    Node* left = node->left;
                    delete node;
                    return left;
                }

                // 两子女俱全：把 priority 更高的子女旋上来，目标节点随之下降一层；
                // 旋后目标位于 node->right（左旋则为 node->left），继续对它下沉。
                if (node->left->priority > node->right->priority)
                {
                    node = RotateRight(node);
                    node->right = RemoveNode(node->right, key, removed);
                }
                else
                {
                    node = RotateLeft(node);
                    node->left = RemoveNode(node->left, key, removed);
                }
            }
            return node;
        }

        /// <summary>后序遍历释放子树。</summary>
        /// <param name="node">子树根。</param>
        static void DestroySubtree(Node* node) noexcept
        {
            if (node == nullptr)
            {
                return;
            }
            DestroySubtree(node->left);
            DestroySubtree(node->right);
            delete node;
        }

        /// <summary>计算子树高度。</summary>
        /// <param name="node">子树根。</param>
        /// <returns>节点层数。</returns>
        static UInt32 HeightOf(const Node* node) noexcept
        {
            if (node == nullptr)
            {
                return 0;
            }
            const UInt32 left = HeightOf(node->left);
            const UInt32 right = HeightOf(node->right);
            return 1 + (left > right ? left : right);
        }

        /// <summary>调用 visitor，兼容返回 bool（提前终止）与 void 两种形式。</summary>
        /// <param name="visitor">访问器。</param>
        /// <param name="key">当前键。</param>
        /// <param name="value">当前值。</param>
        /// <returns>是否继续遍历。</returns>
        template <typename Visitor>
        static bool InvokeVisitor(Visitor& visitor, const Key& key, const Value& value)
        {
            if constexpr (std::is_invocable_v<Visitor&, const Key&, const Value&>)
            {
                using Result = std::invoke_result_t<Visitor&, const Key&, const Value&>;
                if constexpr (std::is_same_v<std::decay_t<Result>, bool>)
                {
                    return visitor(key, value);
                }
                else
                {
                    visitor(key, value);
                    return true;
                }
            }
            else
            {
                static_assert(std::is_invocable_v<Visitor&, const Key&>,
                              "Treap::ForEach visitor must accept (const Key&, const Value&) or (const Key&).");
                using Result = std::invoke_result_t<Visitor&, const Key&>;
                if constexpr (std::is_same_v<std::decay_t<Result>, bool>)
                {
                    return visitor(key);
                }
                else
                {
                    visitor(key);
                    return true;
                }
            }
        }

        /// <summary>中序遍历子树：左 → 本 → 右。</summary>
        /// <param name="node">子树根。</param>
        /// <param name="visitor">访问器。</param>
        /// <returns>visitor 要求继续返回 true，要求终止返回 false。</returns>
        template <typename Visitor>
        static bool InOrder(const Node* node, Visitor& visitor)
        {
            if (node == nullptr)
            {
                return true;
            }
            if (!InOrder(node->left, visitor))
            {
                return false;
            }
            if (!InvokeVisitor(visitor, node->key, node->value))
            {
                return false;
            }
            return InOrder(node->right, visitor);
        }

        /// <summary>根节点。</summary>
        Node* root = nullptr;
        /// <summary>节点计数。</summary>
        SizeType elementCount = 0;
        /// <summary>键比较器。</summary>
        Compare compare{};
        /// <summary>确定性 PRNG。</summary>
        Implementation::TreapRandom random{};
    };
}  // namespace ASL::Collections
