#pragma once

// ============================================================================
//  ASL/Collections/SplayTree.h
//  SplayTree —— 伸展树（Sleator &amp; Tarjan, "Self-Adjusting Binary Search
//  Trees", Journal of the ACM 32(3):652-686, 1985）
//
//    * SplayTree()                     —— 构造空树
//    * Insert(key, value)              —— 插入；键已存在返回 false（不覆盖）
//    * InsertOrAssign(key, value)      —— 插入或覆盖；覆盖时返回 false
//    * Remove(key)                     —— 删除；不存在返回 false
//    * TryGet(key, value)              —— 查值，摊还 O(log n)
//    * Contains(key)                   —— 判存在，摊还 O(log n)
//    * Count()                         —— 元素个数，O(1)
//    * Clear()                         —— 清空（显式栈释放，避免递归爆栈）
//    * ForEach(visitor)                —— 中序升序遍历（显式栈，避免递归爆栈）
//    * Height()                        —— 树高（诊断用，空树 0、单节点 1）
//
//  算法依据（为什么它是伸展树）
//  --------------------------------------------------------------------------
//  伸展树不维护任何显式的平衡信息（无颜色、无优先级、无子树大小），只维持
//  BST 不变量：左子树键 &lt; 本节点键 &lt; 右子树键（由 Compare 定义）。它靠一条
//  简单而强大的规则自我调整：**每次访问某个节点后，通过一系列旋转把它送到
//  根**。这里的"访问"包括 Find（TryGet/Contains 内部）、Insert 命中或新建、
//  Remove 命中或未命中。
//
//  旋转分三种情形（Sleator-Tarjan 原文 §2）：
//    (1) zig       —— 父节点是根，单次旋转；
//    (2) zig-zig   —— 父节点与祖父节点的方向一致（同为左子女或同为右子女），
//                     先转祖父再转父亲；
//    (3) zig-zag   —— 方向不一致，先转父亲再转祖父。
//  本实现严格按上述顺序旋转，并在 splay 循环中**先判断祖父与父亲的方向是否
//  一致**来决定走 (2) 还是 (3)——这是 zig-zig / zig-zag 的分水岭，顺序搞反会
//  得到错误的树形（虽仍是合法 BST，但失去证明所需的势分析结构）。
//
//  摊还复杂度，以及为什么"单次可能 O(n)"
//  --------------------------------------------------------------------------
//  Sleator &amp; Tarjan 的 **Access Lemma** 表明：若给每个节点定义 rank r(x) =
//  log2 s(x)（s(x) 为以 x 为根的子树节点数），并把势函数取为 Σ r(x)，则一次
//  splay 的摊还代价 ≤ 3(r(root) - r(x)) + 1 = O(log n)。于是任意连续 m 次操作
//  的总代价为 O((m + n) log n)，即**摊还** O(log n)；这同时蕴涵了工作集定理与
//  顺序访问定理（对有序序列的访问尤其快）。
//
//  但"摊还 O(log n)"绝不等于"每次 O(log n)"：势函数允许某一次操作先"存"下
//  势、下一次再"花"掉。单次 splay 完全可能沿一条长链上行 Θ(n) 层并做 Θ(n)
//  次旋转——例如首次访问一棵刚被构造成链状的树的最深节点。因此本文件**不承诺
//  单次 O(log n)**，只承诺摊还界；Height() 是为诊断这种瞬时形态而提供的。
//  一个容易误解的推论：**升序插入 n 个键后树高可以是 n**。原因是每次插入的
//  新键都是当前最大键，落在根的右空位后一次 zig 就当根，旧树整体变成它的左
//  spine，逐次叠加成链。这与摊还界并不矛盾——那一串插入每次只需 O(1) 的实际
//  与摊还代价，势函数并未透支；只有"首次访问链底节点"才会一次付出 Θ(n) 的
//  真实旋转。反过来，对热点键的重复访问会迅速把它们聚到树顶（工作集效应，
//  实测 100 热点键反复查询后树高收敛到 O(log n)），这才是伸展树自适应的价值。
//  相对地，Treap 用随机优先级给出的是"期望 O(log n)"（高概率、与操作序列
//  无关），伸展树没有随机源，但能自适应访问局部性与顺序模式，两者侧重不同。
//
//  内存与异常约定（与 Treap 一致）
//  --------------------------------------------------------------------------
//  * 子女用 std::unique_ptr 拥有；节点内另存一个**非拥有**的 parent 裸指针，
//    仅供自底向上 splay 定位祖父/父亲。所有旋转都同步维护该指针。
//  * splay 是"逻辑 const"：它改变树形却不改变抽象值，故 const 的
//    TryGet/Contains 也会 splay；为此把 root_ 声明为 mutable。
//  * 本容器不主动抛异常，操作一律用 bool 汇报成功/失败；异常词汇表来自
//    ASL::Runtime（包含在本模块的依赖集中），但这里无需使用。
//  * 递归析构会在深树上爆栈，故 Clear() 用"值栈 + 摘子女"的显式后序释放；
//    ForEach 同样用显式栈做中序遍历。
//  * header-only，内部实现置于 ASL::Collections::Implementation。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    namespace Implementation
    {
        /// <summary>伸展树的物理节点。</summary>
        /// <remarks>
        /// left/right 为拥有型 unique_ptr；parent 为非拥有的观察者指针。为什么不
        /// 只用 unique_ptr 而额外存 parent：自底向上 splay 需要从目标节点回溯到
        /// 父亲与祖父以判定 zig / zig-zig / zig-zag，若只有向下指针就必须在每次
        /// 查找时另建一条路径栈；存一个 parent 裸指针使回溯 O(1)，且旋转时同步
        /// 维护即可保证其始终有效。Value 按值存储，每个节点都是真实数据节点。
        /// </remarks>
        /// <typeparam name="Key">键类型。</typeparam>
        /// <typeparam name="Value">关联值类型。</typeparam>
        template <typename Key, typename Value>
        struct SplayTreeNode final
        {
            /// <summary>键。</summary>
            Key key;
            /// <summary>关联值。</summary>
            Value value;
            /// <summary>左子女。</summary>
            std::unique_ptr<SplayTreeNode> left;
            /// <summary>右子女。</summary>
            std::unique_ptr<SplayTreeNode> right;
            /// <summary>父节点（非拥有，仅用于 splay 回溯）。</summary>
            SplayTreeNode* parent = nullptr;

            /// <summary>以给定键与值构造叶节点。</summary>
            SplayTreeNode(const Key& k, const Value& v)
                : key(k)
                , value(v)
            {
            }
        };
    }  // namespace Implementation

    /// <summary>
    /// 伸展树：摊还 O(log n) 的查找 / 插入 / 删除，中序遍历按 Compare 升序。
    /// 单次操作最坏 O(n)，详见文件头的摊还复杂度说明。
    /// </summary>
    /// <typeparam name="Key">键类型，需可由 Compare 比较。</typeparam>
    /// <typeparam name="Value">关联值类型，需可拷贝构造与赋值。</typeparam>
    /// <typeparam name="Compare">严格弱序比较器，默认 std::less&lt;Key&gt;。</typeparam>
    template <typename Key, typename Value, typename Compare = std::less<Key>>
    class SplayTree final
    {
        /// <summary>别名 <c>Node</c>：等价于声明中的目标类型。</summary>
        using Node = Implementation::SplayTreeNode<Key, Value>;

    public:
        /// <summary>构造空树。</summary>
        SplayTree() = default;

        /// <summary>析构：显式栈释放全部节点，避免深树递归爆栈。</summary>
        ~SplayTree() { Clear(); }

        /// <summary>构造 <c>SplayTree</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const SplayTree&amp;</c>。</param>
        SplayTree(const SplayTree&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const SplayTree&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        SplayTree& operator=(const SplayTree&) = delete;

        /// <summary>移动构造：接管另一棵树的根与计数。</summary>
        /// <param name="other">源树。</param>
        SplayTree(SplayTree&& other) noexcept
            : root_(std::move(other.root_))
            , elementCount(other.elementCount)
            , compare(std::move(other.compare))
        {
            other.elementCount = 0;
            // other.root_ 已被移走；移动后的源树可安全析构或复用。
        }

        /// <summary>移动赋值：先释放自身，再接管另一棵树。</summary>
        /// <param name="other">源树。</param>
        /// <returns>自身引用。</returns>
        SplayTree& operator=(SplayTree&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                root_ = std::move(other.root_);
                elementCount = other.elementCount;
                compare = std::move(other.compare);
                other.elementCount = 0;
            }
            return *this;
        }

        /// <summary>插入键值对。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新建节点返回 true；键已存在返回 false 且不覆盖原值。</returns>
        /// <remarks>
        /// 按 BST 规则下行，命中既有键则 splay 该键并直接返回 false；落到空位则
        /// 新建节点、挂到父节点并 splay 到根。无论命中与否都把访问节点送到根，
        /// 这正是伸展树"每次访问后调整"的核心规则。
        /// </remarks>
        bool Insert(const Key& key, const Value& value)
        {
            return InsertCore(key, value, false);
        }

        /// <summary>插入键值对；键已存在则覆盖其值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新建节点返回 true；覆盖既有值返回 false（沿用 Treap 语义）。</returns>
        /// <remarks>
        /// 与 Insert 共用下行路径，仅在命中既有键时改写 value 再 splay。覆盖不改
        /// 变键，故不影响 BST 不变量；splay 只是把该节点提到根，属正常访问调整。
        /// </remarks>
        bool InsertOrAssign(const Key& key, const Value& value)
        {
            return InsertCore(key, value, true);
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键。</param>
        /// <returns>删除成功返回 true；键不存在返回 false。</returns>
        /// <remarks>
        /// 先 FindNode 把目标 splay 到根（未命中则 splay 最后访问的节点并返回
        /// false）。命中后目标已成为根：摘下其左右子树，删除根节点，再把左子树
        /// splay 到其最大节点（此时最大节点的右子女必为空），最后把原右子树接为
        /// 该最大节点的右子女——三步 Join 保持 BST 不变量，且摊还代价由两次
        /// splay 的 Access Lemma 共同保证为 O(log n)。
        /// </remarks>
        bool Remove(const Key& key)
        {
            Node* target = FindNode(key);
            if (target == nullptr)
            {
                return false;
            }

            // target 现在就是根；摘下两棵子树并把它们的 parent 置空。
            std::unique_ptr<Node> left = std::move(root_->left);
            std::unique_ptr<Node> right = std::move(root_->right);
            if (left)
            {
                left->parent = nullptr;
            }
            if (right)
            {
                right->parent = nullptr;
            }

            // 根节点已无子女，reset 只释放它自身，不会递归析构。
            root_.reset();
            --elementCount;

            if (!left)
            {
                root_ = std::move(right);
                return true;
            }

            // 把左子树交给 root_ 临时托管，splay 其最大键到该子树根。
            root_ = std::move(left);
            Node* maximum = root_.get();
            while (maximum->right != nullptr)
            {
                maximum = maximum->right.get();
            }
            Splay(maximum);  // maximum 成为 root_，且因它是最大键，右子女为空。

            // 原右子树的所有键都大于左子树所有键，接在 maximum 右侧合法。
            root_->right = std::move(right);
            if (root_->right)
            {
                root_->right->parent = root_.get();
            }
            return true;
        }

        /// <summary>查找键对应的值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">命中时写入其值。</param>
        /// <returns>命中返回 true，否则 false（且不修改 value）。</returns>
        /// <remarks>
        /// 内部经 FindNode 完成 BST 下行与 splay。即使未命中，也会把最后访问的
        /// 节点 splay 到根——Sleator-Tarjan 的标准做法，有利于后续局部性访问。
        /// </remarks>
        [[nodiscard]] bool TryGet(const Key& key, Value& value) const
        {
            Node* node = FindNode(key);
            if (node == nullptr)
            {
                return false;
            }
            value = node->value;
            return true;
        }

        /// <summary>判断键是否存在。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        /// <remarks>走 FindNode，因此与 TryGet 一样会 splay，摊还 O(log n)。</remarks>
        [[nodiscard]] bool Contains(const Key& key) const
        {
            return FindNode(key) != nullptr;
        }

        /// <summary>元素个数。</summary>
        /// <returns>当前节点数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount; }

        /// <summary>清空容器。</summary>
        /// <remarks>
        /// 为什么不递归删除：伸展树不保证树高，最坏形态可以是链；对数十万节点
        /// 的链做递归后序析构会耗尽调用栈。这里用"值栈 + 摘走子女"实现显式后序：
        /// 每个节点入栈后先把它的子女 unique_ptr 移入栈，再让自身析构，故析构
        /// 始终是 O(1) 层，不会递归。
        /// </remarks>
        void Clear() noexcept
        {
            std::vector<std::unique_ptr<Node>> pending;
            if (root_)
            {
                pending.push_back(std::move(root_));
            }
            while (!pending.empty())
            {
                std::unique_ptr<Node> node = std::move(pending.back());
                pending.pop_back();
                if (node->left)
                {
                    pending.push_back(std::move(node->left));
                }
                if (node->right)
                {
                    pending.push_back(std::move(node->right));
                }
                // 子女已移走，node 在此析构时只释放自身。
            }
            elementCount = 0;
        }

        /// <summary>中序升序遍历所有键值对。</summary>
        /// <typeparam name="Visitor">访问器类型。</typeparam>
        /// <param name="visitor">
        /// 可接收 (const Key&amp;, const Value&amp;) 或 (const Key&amp;)；返回 bool
        /// 时 false 表示停止遍历，其余返回类型表示始终继续。
        /// </param>
        /// <remarks>
        /// BST 不变量保证"左 → 本 → 右"的中序序列按 Compare 升序。用显式栈模拟
        /// 递归，避免树高过大时爆栈。ForEach 期间不得修改容器。
        /// </remarks>
        template <typename Visitor>
        void ForEach(Visitor&& visitor) const
        {
            std::vector<const Node*> stack;
            const Node* current = root_.get();
            while (current != nullptr || !stack.empty())
            {
                while (current != nullptr)
                {
                    stack.push_back(current);
                    current = current->left.get();
                }
                current = stack.back();
                stack.pop_back();
                if (!InvokeVisitor(visitor, current->key, current->value))
                {
                    return;
                }
                current = current->right.get();
            }
        }

        /// <summary>树高（根节点记为 1，空树为 0），诊断用。</summary>
        /// <returns>根到叶的最大节点层数。</returns>
        /// <remarks>
        /// 同样用显式栈遍历而非递归：伸展树的瞬时形态可能很深，Height() 作为诊断
        /// 工具本身不应成为爆栈源。返回值用于观察"顺序插入后树高远小于 n"等性质。
        /// </remarks>
        [[nodiscard]] SizeType Height() const noexcept
        {
            if (root_ == nullptr)
            {
                return 0;
            }
            SizeType best = 0;
            std::vector<std::pair<const Node*, SizeType>> stack;
            stack.emplace_back(root_.get(), SizeType{1});
            while (!stack.empty())
            {
                const auto [node, depth] = stack.back();
                stack.pop_back();
                if (depth > best)
                {
                    best = depth;
                }
                if (node->left)
                {
                    stack.emplace_back(node->left.get(), depth + 1);
                }
                if (node->right)
                {
                    stack.emplace_back(node->right.get(), depth + 1);
                }
            }
            return best;
        }

    private:
        /// <summary>返回拥有 node 的那个 unique_ptr 槽位的引用。</summary>
        /// <param name="node">目标节点（必在树中）。</param>
        /// <returns>root_、或父节点的 left/right 之一。</returns>
        /// <remarks>
        /// 旋转要把 node 的旧槽位让给提升上来的子女。谁拥有 node 由 parent 决定：
        /// parent 为空说明 node 是根（槽位为 root_），否则按它是左/右子女取父节点
        /// 的对应 unique_ptr。该函数为 const 成员，因为 root_ 声明为 mutable，
        /// 且节点在堆上由裸指针访问——splay 只改表示不改抽象值。
        /// </remarks>
        std::unique_ptr<Node>& OwnerOf(Node* node) const noexcept
        {
            Node* p = node->parent;
            if (p == nullptr)
            {
                return root_;
            }
            if (p->left.get() == node)
            {
                return p->left;
            }
            return p->right;
        }

        /// <summary>左旋：把 node 的右子女提升为局部根。</summary>
        /// <param name="node">旋转支点。</param>
        /// <remarks>
        /// 顺序必须保证：右子女的旧左子女改挂到 node 右侧；node 改挂为右子女的左
        /// 子女；父指针与拥有槽位同步更新。用临时 unique_ptr 承接所有权，确保
        /// 全程无重复拥有、无泄漏。
        /// </remarks>
        void RotateLeft(Node* node) const noexcept
        {
            Node* parent = node->parent;
            std::unique_ptr<Node>& slot = OwnerOf(node);
            std::unique_ptr<Node> ownedNode = std::move(slot);        // slot 暂空
            std::unique_ptr<Node> ownedPivot = std::move(ownedNode->right);  // 右子女

            // pivot 的左子女 b 改挂到 node 的右侧。
            ownedNode->right = std::move(ownedPivot->left);
            if (ownedNode->right)
            {
                ownedNode->right->parent = node;
            }

            // node 成为 pivot 的左子女。
            ownedPivot->left = std::move(ownedNode);
            node->parent = ownedPivot.get();

            // pivot 接管原槽位并继承原父节点。
            ownedPivot->parent = parent;
            slot = std::move(ownedPivot);
        }

        /// <summary>右旋：把 node 的左子女提升为局部根。</summary>
        /// <param name="node">旋转支点。</param>
        /// <remarks> RotateLeft 的镜像，维护不变量的顺序相同。</remarks>
        void RotateRight(Node* node) const noexcept
        {
            Node* parent = node->parent;
            std::unique_ptr<Node>& slot = OwnerOf(node);
            std::unique_ptr<Node> ownedNode = std::move(slot);
            std::unique_ptr<Node> ownedPivot = std::move(ownedNode->left);  // 左子女

            // pivot 的右子女 b 改挂到 node 的左侧。
            ownedNode->left = std::move(ownedPivot->right);
            if (ownedNode->left)
            {
                ownedNode->left->parent = node;
            }

            // node 成为 pivot 的右子女。
            ownedPivot->right = std::move(ownedNode);
            node->parent = ownedPivot.get();

            ownedPivot->parent = parent;
            slot = std::move(ownedPivot);
        }

        /// <summary>把 node splay 到其所在树的根。</summary>
        /// <param name="node">待提升的节点。</param>
        /// <remarks>
        /// 每轮先看父节点：父为根则 zig；否则**先判断祖父与父亲的方向是否一致**——
        /// 一致走 zig-zig（先转祖父后转父亲），不一致走 zig-zag（先转父亲后转祖父）。
        /// 顺序不可交换：zig-zig 必须先转祖父，否则 node 无法一次性跨两层。循环
        /// 直到 node 无父节点，此时 OwnerOf 已把 root_ 更新为 node。摊还代价由
        /// Sleator-Tarjan Access Lemma 界定为 O(log n)，单次最坏可为 Θ(n)。
        /// </remarks>
        void Splay(Node* node) const noexcept
        {
            while (node->parent != nullptr)
            {
                Node* parent = node->parent;
                Node* grandparent = parent->parent;
                if (grandparent == nullptr)
                {
                    // zig：父节点就是根，一次旋转即可。
                    if (parent->left.get() == node)
                    {
                        RotateRight(parent);
                    }
                    else
                    {
                        RotateLeft(parent);
                    }
                }
                else
                {
                    // 关键判定：node 相对 parent 的方向，与 parent 相对
                    // grandparent 的方向是否相同。
                    const bool nodeIsLeft = (parent->left.get() == node);
                    const bool parentIsLeft = (grandparent->left.get() == parent);
                    if (nodeIsLeft == parentIsLeft)
                    {
                        // zig-zig：先转祖父，再转父亲。
                        if (nodeIsLeft)
                        {
                            RotateRight(grandparent);
                            RotateRight(parent);
                        }
                        else
                        {
                            RotateLeft(grandparent);
                            RotateLeft(parent);
                        }
                    }
                    else
                    {
                        // zig-zag：先转父亲，再转祖父。
                        if (nodeIsLeft)
                        {
                            RotateRight(parent);
                            RotateLeft(grandparent);
                        }
                        else
                        {
                            RotateLeft(parent);
                            RotateRight(grandparent);
                        }
                    }
                }
            }
            // 循环退出时 node->parent 为空且 node 已被 OwnerOf 写回 root_。
        }

        /// <summary>内部插入核心。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="assign">命中既有键时是否覆盖。</param>
        /// <returns>新建节点返回 true；命中既有键返回 false。</returns>
        bool InsertCore(const Key& key, const Value& value, bool assign)
        {
            Node* current = root_.get();
            Node* parent = nullptr;
            while (current != nullptr)
            {
                parent = current;
                if (compare(key, current->key))
                {
                    current = current->left.get();
                }
                else if (compare(current->key, key))
                {
                    current = current->right.get();
                }
                else
                {
                    // 命中：按约定覆盖或不覆盖，随后 splay 到根。
                    if (assign)
                    {
                        current->value = value;
                    }
                    Splay(current);
                    return false;
                }
            }

            auto fresh = std::make_unique<Node>(key, value);
            Node* raw = fresh.get();
            if (parent == nullptr)
            {
                root_ = std::move(fresh);
            }
            else if (compare(key, parent->key))
            {
                parent->left = std::move(fresh);
                raw->parent = parent;
            }
            else
            {
                parent->right = std::move(fresh);
                raw->parent = parent;
            }
            ++elementCount;
            Splay(raw);
            return true;
        }

        /// <summary>按 BST 规则查找键，命中或走完后都 splay 最后访问的节点。</summary>
        /// <param name="key">键。</param>
        /// <returns>命中返回该节点；未命中返回 nullptr。</returns>
        Node* FindNode(const Key& key) const
        {
            Node* current = root_.get();
            Node* lastVisited = nullptr;
            while (current != nullptr)
            {
                lastVisited = current;
                if (compare(key, current->key))
                {
                    current = current->left.get();
                }
                else if (compare(current->key, key))
                {
                    current = current->right.get();
                }
                else
                {
                    Splay(current);
                    return current;
                }
            }
            if (lastVisited != nullptr)
            {
                // 失败查找也 splay：把搜索路径末端提到根，便于重复查询同一区域。
                Splay(lastVisited);
            }
            return nullptr;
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
                              "SplayTree::ForEach visitor must accept (const Key&, const Value&) or (const Key&).");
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

        /// <summary>根节点（mutable 因为 const 查询也要 splay）。</summary>
        mutable std::unique_ptr<Node> root_;
        /// <summary>节点计数。</summary>
        SizeType elementCount = 0;
        /// <summary>键比较器。</summary>
        Compare compare{};
    };
}  // namespace ASL::Collections
