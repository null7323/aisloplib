#pragma once

// ============================================================================
//  ASL/Collections/BTree.h
//  BTree<Key, Value, Compare, MinDegree> —— m 阶平衡查找树（CLRS 第 18 章
//  minimum degree t 版本）
//
//    * Insert(key, value)         —— 插入，键已存在返回 false（INSERT 语义）
//    * InsertOrAssign(key, value) —— 插入或覆盖（ASSIGN / upsert 语义）
//    * Remove(key)                —— 删除，O(log_t n)
//    * TryGet(key, value)         —— 查找取值，O(log_t n)
//    * Contains(key)              —— 查找存在性，O(log_t n)
//    * Count()                    —— 元素个数，O(1)
//    * Clear()                    —— 清空，O(n) 析构所有节点
//    * ForEach(visitor)           —— 中序遍历（键升序），visitor 返回 false 可提前终止
//    * Height()                   —— 树高，便于验证平衡不变量
//
//  为什么选择 CLRS 的 minimum-degree t 模型
//  --------------------------------------------------------------------------
//  经典"m 阶 B-Tree"常以"最大子女数 m"描述，CLRS 第 18 章改用 minimum
//  degree t：每个非根节点关键字数在 [t-1, 2t-1] 之间，内部节点子女数 =
//  关键字数 + 1。所有叶子保持同一深度是核心不变量，因此树高上界为
//  O(log_t n) —— 与 m 阶描述等价，但分裂/借位/合并的判定条件只用 t 一个
//  常量，实现更不容易出错。MinDegree 即 t，必须 >= 2（t=1 时 t-1=0 会让
//  非根节点允许 0 个关键字，破坏查找树性质）。
//
//  存储布局
//  --------------------------------------------------------------------------
//  节点的 keys 与 values 是两个等长的 vector（values 元素是
//  std::optional<Value>，于是 Value 无需可默认构造）；内部节点的 children
//  长度为 keys.size()+1，叶子为空。关键字按 Compare 升序排列，节点内部用
//  二分查找定位。所有节点由本容器用 new/delete 持有；本类禁用拷贝/移动，
//  避免浅拷贝造成双重释放。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 键唯一：Insert 遇到已存在键返回 false 且不改动原值；
//  * Compare 必须构成严格弱序（默认 std::less<Key>）；
//  * ForEach 期间不得修改容器；visitor 接收 (const Key&, const Value&)，
//    也兼容只接收 (const Key&) 的调用形式；返回 bool 时 false 表示提前终止。
// ============================================================================

#include "../Core/Types.h"

#include <functional>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    namespace Implementation
    {
        /// <summary>
        /// B-Tree 的物理节点。keys[i] 与 values[i] 成对出现；内部节点有
        /// keys.size()+1 个 children，叶子节点的 children 为空。
        /// </summary>
        /// <remarks>
        /// 用 std::optional&lt;Value&gt; 存放关联值，是为了让 Value 不必可默认构造：
        /// 分裂/借位/合并时只是搬运 optional，不需要占位用的默认 Value。
        /// 这是对 CLRS 中"每个关键字携带一个卫星数据"的存储层实现选择。
        /// </remarks>
        /// <typeparam name="Key">键类型。</typeparam>
        /// <typeparam name="Value">关联值类型。</typeparam>
        template <typename Key, typename Value>
        struct BTreeNode final
        {
            /// <summary>升序排列的关键字序列。</summary>
            std::vector<Key> keys;
            /// <summary>与 keys 一一对应的关联值（用 optional 避免要求默认构造）。</summary>
            std::vector<std::optional<Value>> values;
            /// <summary>子女指针；叶子为空，内部节点长度为 keys.size()+1。</summary>
            std::vector<BTreeNode*> children;
            /// <summary>是否为叶子。</summary>
            bool leaf = true;
        };
    }  // namespace Implementation

    /// <summary>
    /// B-Tree：m 阶平衡查找树，采用 CLRS 第 18 章 minimum degree t 定义。
    /// 查找 / 插入 / 删除均为 O(log_t n)，中序遍历按 Compare 升序。
    /// </summary>
    /// <typeparam name="Key">键类型，需可由 Compare 比较。</typeparam>
    /// <typeparam name="Value">关联值类型，需可拷贝构造 / 拷贝赋值。</typeparam>
    /// <typeparam name="Compare">严格弱序比较器，默认 std::less&lt;Key&gt;。</typeparam>
    /// <typeparam name="MinDegree">最小度 t，必须 >= 2；默认 32（适合内存索引）。</typeparam>
    template <typename Key,
              typename Value,
              typename Compare = std::less<Key>,
              UInt16 MinDegree = 32>
    class BTree final
    {
        static_assert(MinDegree >= 2,
                      "ASL::Collections::BTree requires MinDegree (t) >= 2 per CLRS Chapter 18.");

    private:
        /// <summary>别名 <c>Node</c>：等价于声明中的目标类型。</summary>
        using Node = Implementation::BTreeNode<Key, Value>;

        // CLRS：非根节点关键字数 ∈ [t-1, 2t-1]；t=MinDegree。
        static constexpr SizeType MinimumKeys = static_cast<SizeType>(MinDegree) - 1;
        static constexpr SizeType MaximumKeys = static_cast<SizeType>(MinDegree) * 2 - 1;
        // 递归删除的前置条件：子进程至少要有 t 个关键字，才能承受再次下探。
        static constexpr SizeType SafeKeys = MinimumKeys + 1;

        /// <summary>Fill 的结果：是否把目标关键字所在的子树与兄弟合并、以及合并方向。</summary>
        enum class FillOutcome : UInt8
        {
            /// <summary>枚举值 <c>None</c>。</summary>
            None,
            /// <summary>枚举值 <c>MergedWithRight</c>。</summary>
            MergedWithRight,
            /// <summary>枚举值 <c>MergedWithLeft</c>。</summary>
            MergedWithLeft,
        };

        /// <summary>根节点；空树时为 nullptr。</summary>
        Node* root = nullptr;
        /// <summary>比较器实例。</summary>
        Compare compare{};
        /// <summary>元素总数，维护为 O(1) 查询，避免每次 Count 都做 O(n) 遍历。</summary>
        SizeType elementCount = 0;

    public:
        /// <summary>
        /// 构造空树。
        /// </summary>
        /// <remarks>
        /// 对应 CLRS 的 B-TREE-CREATE：分配一个 0 关键字的叶子作为根。
        /// 这里延迟到首次 Insert 才真正 new，使得 Clear() 后仍可继续插入，
        /// 且 noexcept 的 Clear 不会因分配而抛异常。
        /// </remarks>
        BTree() = default;

        /// <summary>析构：递归释放所有节点。</summary>
        ~BTree() { Clear(); }

        /// <summary>构造 <c>BTree</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const BTree&amp;</c>。</param>
        BTree(const BTree&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const BTree&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BTree& operator=(const BTree&) = delete;
        /// <summary>构造 <c>BTree</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>BTree&amp;&amp;</c>。</param>
        BTree(BTree&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>BTree&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BTree& operator=(BTree&&) = delete;

        /// <summary>
        /// 插入键值对；若键已存在返回 false，且不改动原有值（INSERT 语义）。
        /// </summary>
        /// <param name="key">待插入的键。</param>
        /// <param name="value">待插入的关联值。</param>
        /// <returns>真正插入了新键返回 true；键已存在返回 false。</returns>
        /// <remarks>
        /// 采用 CLRS B-TREE-INSERT 的自顶向下分裂：若根已满先分裂根（树长高一层），
        /// 随后 InsertNonFull 保证下探经过的每个节点都不是满节点，从而插入永远不会
        /// 产生超过 2t-1 个关键字的节点，所有叶子深度保持一致。
        /// </remarks>
        bool Insert(const Key& key, const Value& value)
        {
            return InsertCore(key, value, false);
        }

        /// <summary>
        /// 插入或覆盖：键不存在则插入，键存在则用 value 覆盖其关联值（ASSIGN / upsert 语义）。
        /// </summary>
        /// <param name="key">待插入或更新的键。</param>
        /// <param name="value">写入的关联值。</param>
        /// <returns>插入了新键返回 true；覆盖已有键的值返回 false。</returns>
        /// <remarks>
        /// 与 std::map::insert_or_assign 一致：返回值表示"是否发生了插入"。
        /// 分裂策略与 Insert 完全相同，仅在命中已有键时改为写入而非拒绝。
        /// </remarks>
        bool InsertOrAssign(const Key& key, const Value& value)
        {
            return InsertCore(key, value, true);
        }

        /// <summary>
        /// 删除指定键。
        /// </summary>
        /// <param name="key">待删除的键。</param>
        /// <returns>删除成功返回 true；键不存在返回 false。</returns>
        /// <remarks>
        /// CLRS B-TREE-DELETE：下探前用 Fill 保证子进程至少有 t 个关键字，
        /// 因此除根之外的节点删除后不会低于 t-1 个关键字。命中内部节点关键字时，
        /// 用前驱/后继替换或先将两个子女合并（含 parent 分隔关键字）再递归删除。
        /// 若根被删空且仍有子女，则将其唯一子女提升为新根，树高随之减一。
        /// </remarks>
        bool Remove(const Key& key)
        {
            if (root == nullptr || !Contains(key))
            {
                return false;
            }

            DeleteFromNode(root, key);

            // 根是唯一允许关键字数低于 t-1 的节点；为空且非叶时收缩一层。
            if (root->keys.empty() && !root->leaf && !root->children.empty())
            {
                Node* oldRoot = root;
                root = root->children[0];
                oldRoot->children.clear();  // 摘除新根，避免随旧根一起被释放
                delete oldRoot;
            }

            --elementCount;
            return true;
        }

        /// <summary>
        /// 查找指定键并取出其关联值。
        /// </summary>
        /// <param name="key">待查找的键。</param>
        /// <param name="value">命中时写入关联值的输出参数。</param>
        /// <returns>找到返回 true，否则返回 false。</returns>
        /// <remarks>
        /// 沿 CLRS B-TREE-SEARCH 的路径下降：节点内二分定位（O(log t)），
        /// 每层选一个子女（共 O(log_t n) 层），命中即取值。
        /// </remarks>
        bool TryGet(const Key& key, Value& value) const
        {
            const Node* node = root;
            while (node != nullptr)
            {
                const SizeType i = LowerBound(node, key);
                if (i < node->keys.size() && KeysEqual(node->keys[i], key))
                {
                    // 已存在的键必携带有效值（分裂/借位/合并只搬运、不制造空 optional）。
                    value = *node->values[i];
                    return true;
                }
                if (node->leaf)
                {
                    return false;
                }
                node = node->children[i];
            }
            return false;
        }

        /// <summary>
        /// 判断指定键是否存在。
        /// </summary>
        /// <param name="key">待查找的键。</param>
        /// <returns>存在返回 true，否则返回 false。</returns>
        /// <remarks>与 TryGet 共用同一条查找路径，只是不做值的拷贝。</remarks>
        bool Contains(const Key& key) const
        {
            const Node* node = root;
            while (node != nullptr)
            {
                const SizeType i = LowerBound(node, key);
                if (i < node->keys.size() && KeysEqual(node->keys[i], key))
                {
                    return true;
                }
                if (node->leaf)
                {
                    return false;
                }
                node = node->children[i];
            }
            return false;
        }

        /// <summary>返回元素个数，O(1)。</summary>
        /// <returns>当前键值对数量。</returns>
        /// <remarks>用计数器而非遍历，因为树的节点是分散分配的，遍历成本 O(n)。</remarks>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elementCount;
        }

        /// <summary>
        /// 清空整棵树。
        /// </summary>
        /// <remarks>
        /// 空树满足"所有叶子同深度"的不变量（只有一个隐式叶子层）。
        /// 释放后 root 置空，下次 Insert 会重新分配一个叶子根，故本函数可为 noexcept。
        /// </remarks>
        void Clear() noexcept
        {
            DestroySubtree(root);
            root = nullptr;
            elementCount = 0;
        }

        /// <summary>
        /// 中序遍历所有键值对，按 Compare 升序；支持 visitor 返回 bool 提前终止。
        /// </summary>
        /// <param name="visitor">
        /// 访问器，可接收 (const Key&amp;, const Value&amp;) 或 (const Key&amp;)；
        /// 返回 bool 时，false 表示停止遍历，其余返回类型表示始终继续。
        /// </param>
        /// <remarks>
        /// B-Tree 的查找树性质（CLRS 性质 2）保证：对任意节点，左子女全部关键字 &lt; 本节点关键字
        /// &lt; 右子女全部关键字，因此"左子女 → 本关键字 → 右子女"的中序序列天然升序。
        /// </remarks>
        template <typename Visitor>
        void ForEach(Visitor&& visitor) const
        {
            InOrder(root, visitor);
        }

        /// <summary>
        /// 返回树高（根节点记为 1，空树为 0）。
        /// </summary>
        /// <returns>根到叶的节点层数。</returns>
        /// <remarks>
        /// 沿最左路径即可测得高度。由于所有叶子同深度，任何路径长度都等于树高；
        /// 该值应为 O(log_t n)，可用于调试时验证平衡不变量。
        /// </remarks>
        [[nodiscard]] UInt32 Height() const noexcept
        {
            UInt32 height = 0;
            const Node* node = root;
            while (node != nullptr)
            {
                ++height;
                if (node->leaf)
                {
                    break;
                }
                node = node->children.empty() ? nullptr : node->children[0];
            }
            return height;
        }

    private:
        // --------------------------------------------------------------------
        // 查找辅助
        // --------------------------------------------------------------------

        /// <summary>节点内二分：返回第一个不小于 key 的关键字下标。</summary>
        /// <param name="node">待搜索的节点。</param>
        /// <param name="key">目标键。</param>
        /// <returns>下界下标，范围 [0, keys.size()]。</returns>
        /// <remarks>节点内关键字有序，二分把每层开销从 O(t) 降到 O(log t)。</remarks>
        [[nodiscard]] SizeType LowerBound(const Node* node, const Key& key) const
        {
            SizeType low = 0;
            SizeType high = node->keys.size();
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (compare(node->keys[mid], key))
                {
                    low = mid + 1;
                }
                else
                {
                    high = mid;
                }
            }
            return low;
        }

        /// <summary>按 Compare 判断两键等价（互不严格小于）。</summary>
        /// <param name="left">左键。</param>
        /// <param name="right">右键。</param>
        /// <returns>等价返回 true。</returns>
        /// <remarks>严格弱序下 !a&lt;b &amp;&amp; !b&lt;a 即等价，避免依赖 operator==。</remarks>
        [[nodiscard]] bool KeysEqual(const Key& left, const Key& right) const
        {
            return !compare(left, right) && !compare(right, left);
        }

        // --------------------------------------------------------------------
        // 插入辅助
        // --------------------------------------------------------------------

        /// <summary>插入主流程：必要时分裂满根，再调用 InsertNonFull。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="assign">命中已有键时是否覆盖。</param>
        /// <returns>发生插入返回 true；仅覆盖或拒绝返回 false。</returns>
        bool InsertCore(const Key& key, const Value& value, bool assign)
        {
            if (root == nullptr)
            {
                root = new Node();
            }

            if (root->keys.size() == MaximumKeys)
            {
                // 根满：新建一个空根并把旧根挂为子女，再分裂旧根 —— 树高 +1。
                Node* newRoot = new Node();
                newRoot->leaf = false;
                newRoot->children.push_back(root);
                SplitChild(newRoot, 0, root);
                root = newRoot;
            }

            const bool inserted = InsertNonFull(root, key, value, assign);
            if (inserted)
            {
                ++elementCount;
            }
            return inserted;
        }

        /// <summary>向一个非满节点插入（CLRS B-TREE-INSERT-NONFULL）。</summary>
        /// <param name="node">保证未满的节点。</param>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="assign">命中已有键时是否覆盖。</param>
        /// <returns>插入了新键返回 true，否则 false。</returns>
        bool InsertNonFull(Node* node, const Key& key, const Value& value, bool assign)
        {
            SizeType i = LowerBound(node, key);
            if (i < node->keys.size() && KeysEqual(node->keys[i], key))
            {
                if (assign)
                {
                    node->values[i] = value;
                }
                return false;
            }

            if (node->leaf)
            {
                node->keys.insert(node->keys.begin() + i, key);
                node->values.insert(node->values.begin() + i, std::optional<Value>(value));
                return true;
            }

            // 下探前若子女已满，先分裂；这保证递归收到的永远是非满节点。
            if (node->children[i]->keys.size() == MaximumKeys)
            {
                SplitChild(node, i, node->children[i]);
                // 分裂后中间关键字已提升到 node->keys[i]，重新判定方向。
                if (compare(key, node->keys[i]))
                {
                    // key < 提升关键字：仍在左侧子女 i。
                }
                else if (compare(node->keys[i], key))
                {
                    ++i;  // key > 提升关键字：进入右侧新子女 i+1。
                }
                else
                {
                    if (assign)
                    {
                        node->values[i] = value;
                    }
                    return false;  // key 恰为被提升的关键字，说明它原本已存在。
                }
            }

            return InsertNonFull(node->children[i], key, value, assign);
        }

        /// <summary>把满子女一分为二，中间关键字与值提升到父节点（CLRS B-TREE-SPLIT-CHILD）。</summary>
        /// <param name="parent">父节点。</param>
        /// <param name="index">待分裂子女在 parent->children 中的下标。</param>
        /// <param name="child">满子女（含 2t-1 个关键字）。</param>
        /// <remarks>
        /// 下标 t-1 的关键字提升；左侧保留 [0, t-2]，右侧保留 [t, 2t-2]，各 t-1 个，
        /// 恰好满足非根节点下限。子女数组以 t 为界切分，保持"子女数 = 关键字数+1"。
        /// </remarks>
        void SplitChild(Node* parent, SizeType index, Node* child)
        {
            const SizeType t = static_cast<SizeType>(MinDegree);
            Node* right = new Node();
            right->leaf = child->leaf;

            // 提升中间关键字及其关联值。
            parent->keys.insert(parent->keys.begin() + index, child->keys[t - 1]);
            parent->values.insert(parent->values.begin() + index, child->values[t - 1]);
            parent->children.insert(parent->children.begin() + index + 1, right);

            right->keys.assign(child->keys.begin() + t, child->keys.end());
            right->values.assign(child->values.begin() + t, child->values.end());
            child->keys.resize(t - 1);
            child->values.resize(t - 1);

            if (!child->leaf)
            {
                right->children.assign(child->children.begin() + t, child->children.end());
                child->children.resize(t);
            }
        }

        // --------------------------------------------------------------------
        // 删除辅助
        // --------------------------------------------------------------------

        /// <summary>把父节点分隔关键字与两个相邻子女合并为一个节点。</summary>
        /// <param name="node">父节点。</param>
        /// <param name="index">左子女下标；index+1 为右子女。</param>
        /// <remarks>
        /// 合并后左子女含 (t-1) + 1 + (t-1) = 2t-1 个关键字，是合法的满节点；
        /// 从父节点摘掉一个关键字和一个子女指针，并释放右子女（CLRS B-TREE-MERGE-CHILDREN）。
        /// </remarks>
        void MergeChildren(Node* node, SizeType index)
        {
            Node* left = node->children[index];
            Node* right = node->children[index + 1];

            left->keys.push_back(node->keys[index]);
            left->values.push_back(node->values[index]);
            left->keys.insert(left->keys.end(), right->keys.begin(), right->keys.end());
            left->values.insert(left->values.end(), right->values.begin(), right->values.end());
            if (!right->leaf)
            {
                left->children.insert(left->children.end(), right->children.begin(), right->children.end());
            }

            node->keys.erase(node->keys.begin() + index);
            node->values.erase(node->values.begin() + index);
            node->children.erase(node->children.begin() + index + 1);
            delete right;
        }

        /// <summary>从右兄弟借一个关键字（CLRS B-TREE-BORROW-FROM-RIGHT）。</summary>
        /// <param name="node">父节点。</param>
        /// <param name="index">目标子女下标。</param>
        /// <remarks>
        /// 父分隔关键字下移到目标子女末尾，右兄弟首关键字上移到父节点，
        /// 右兄弟的首子女（若内部节点）转给目标子女末尾，保持所有子女数正确。
        /// </remarks>
        void BorrowFromRight(Node* node, SizeType index)
        {
            Node* child = node->children[index];
            Node* sibling = node->children[index + 1];

            child->keys.push_back(node->keys[index]);
            child->values.push_back(node->values[index]);
            node->keys[index] = sibling->keys[0];
            node->values[index] = sibling->values[0];
            sibling->keys.erase(sibling->keys.begin());
            sibling->values.erase(sibling->values.begin());
            if (!sibling->leaf)
            {
                child->children.push_back(sibling->children[0]);
                sibling->children.erase(sibling->children.begin());
            }
        }

        /// <summary>从左兄弟借一个关键字（CLRS B-TREE-BORROW-FROM-LEFT）。</summary>
        /// <param name="node">父节点。</param>
        /// <param name="index">目标子女下标。</param>
        /// <remarks>与 BorrowFromRight 镜像：父分隔关键字下移到目标子女开头，左兄弟末关键字上移。</remarks>
        void BorrowFromLeft(Node* node, SizeType index)
        {
            Node* child = node->children[index];
            Node* sibling = node->children[index - 1];

            child->keys.insert(child->keys.begin(), node->keys[index - 1]);
            child->values.insert(child->values.begin(), node->values[index - 1]);
            node->keys[index - 1] = sibling->keys.back();
            node->values[index - 1] = sibling->values.back();
            sibling->keys.pop_back();
            sibling->values.pop_back();
            if (!sibling->leaf)
            {
                child->children.insert(child->children.begin(), sibling->children.back());
                sibling->children.pop_back();
            }
        }

        /// <summary>保证第 index 个子女至少有 t 个关键字（CLRS B-TREE-FILL）。</summary>
        /// <param name="node">父节点。</param>
        /// <param name="index">目标子女下标。</param>
        /// <returns>合并方向；用于更新递归时应进入的子女下标。</returns>
        /// <remarks>
        /// 优先向右/左兄弟借位（兄弟有 >= t 个关键字时），否则与一个兄弟合并；
        /// 合并会删掉一个子女，因此返回方向让调用方找到合并后的正确子树。
        /// </remarks>
        FillOutcome Fill(Node* node, SizeType index)
        {
            if (node->children[index]->keys.size() >= SafeKeys)
            {
                return FillOutcome::None;
            }

            if (index + 1 < node->children.size() && node->children[index + 1]->keys.size() >= SafeKeys)
            {
                BorrowFromRight(node, index);
                return FillOutcome::None;
            }
            if (index > 0 && node->children[index - 1]->keys.size() >= SafeKeys)
            {
                BorrowFromLeft(node, index);
                return FillOutcome::None;
            }

            if (index + 1 < node->children.size())
            {
                MergeChildren(node, index);
                return FillOutcome::MergedWithRight;
            }
            MergeChildren(node, index - 1);
            return FillOutcome::MergedWithLeft;
        }

        /// <summary>删除内部节点第 index 个关键字（CLRS B-TREE-DELETE-FROM-INTERNAL）。</summary>
        /// <param name="node">内部节点。</param>
        /// <param name="index">待删关键字下标。</param>
        /// <param name="key">待删关键字（== node-&gt;keys[index]）。</param>
        /// <remarks>
        /// 若左/右子女有 >= t 个关键字，用前驱/后继替换并在该子女中递归删除；
        /// 否则两子女都是 t-1 个，先合并再在合并节点中删除 key。
        /// </remarks>
        void DeleteFromInternal(Node* node, SizeType index, const Key& key)
        {
            Node* left = node->children[index];
            Node* right = node->children[index + 1];

            if (left->keys.size() >= SafeKeys)
            {
                Node* cursor = left;
                while (!cursor->leaf)
                {
                    cursor = cursor->children[cursor->keys.size()];  // 一路向右到最大关键字
                }
                const Key predecessor = cursor->keys.back();
                node->keys[index] = predecessor;
                node->values[index] = *cursor->values.back();
                DeleteFromNode(left, predecessor);
            }
            else if (right->keys.size() >= SafeKeys)
            {
                Node* cursor = right;
                while (!cursor->leaf)
                {
                    cursor = cursor->children[0];  // 一路向左到最小关键字
                }
                const Key successor = cursor->keys[0];
                node->keys[index] = successor;
                node->values[index] = *cursor->values[0];
                DeleteFromNode(right, successor);
            }
            else
            {
                MergeChildren(node, index);
                DeleteFromNode(node->children[index], key);
            }
        }

        /// <summary>在子树中删除 key（CLRS B-TREE-DELETE 的递归体）。</summary>
        /// <param name="node">当前子树根。</param>
        /// <param name="key">待删关键字。</param>
        /// <remarks>
        /// 命中关键字：叶子直接擦除，内部节点交给 DeleteFromInternal。
        /// 未命中：叶子说明不存在直接返回；内部节点先 Fill 目标子女再递归，
        /// 从而保证除根外任何节点删除后不会下溢到 t-1 以下。
        /// </remarks>
        void DeleteFromNode(Node* node, const Key& key)
        {
            const SizeType i = LowerBound(node, key);
            if (i < node->keys.size() && KeysEqual(node->keys[i], key))
            {
                if (node->leaf)
                {
                    node->keys.erase(node->keys.begin() + i);
                    node->values.erase(node->values.begin() + i);
                }
                else
                {
                    DeleteFromInternal(node, i, key);
                }
                return;
            }

            if (node->leaf)
            {
                return;  // 关键字不在本子树
            }

            Node* child = node->children[i];
            if (child->keys.size() == MinimumKeys)
            {
                const FillOutcome outcome = Fill(node, i);
                if (outcome == FillOutcome::MergedWithRight)
                {
                    child = node->children[i];
                }
                else if (outcome == FillOutcome::MergedWithLeft)
                {
                    child = node->children[i - 1];
                }
            }
            DeleteFromNode(child, key);
        }

        // --------------------------------------------------------------------
        // 遍历 / 生命周期辅助
        // --------------------------------------------------------------------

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
                              "BTree::ForEach visitor must accept (const Key&, const Value&) or (const Key&).");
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

        /// <summary>中序遍历子树：左子女 → 本关键字 → 右子女。</summary>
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

            const SizeType count = node->keys.size();
            if (node->leaf)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    if (!InvokeVisitor(visitor, node->keys[i], *node->values[i]))
                    {
                        return false;
                    }
                }
                return true;
            }

            for (SizeType i = 0; i < count; ++i)
            {
                if (!InOrder(node->children[i], visitor))
                {
                    return false;
                }
                if (!InvokeVisitor(visitor, node->keys[i], *node->values[i]))
                {
                    return false;
                }
            }
            return InOrder(node->children[count], visitor);
        }

        /// <summary>递归释放子树所有节点。</summary>
        /// <param name="node">子树根。</param>
        /// <remarks>后序遍历，先释放子女再释放自身，确保不遗留悬空指针。</remarks>
        static void DestroySubtree(Node* node) noexcept
        {
            if (node == nullptr)
            {
                return;
            }
            for (Node* child : node->children)
            {
                DestroySubtree(child);
            }
            delete node;
        }
    };
}  // namespace ASL::Collections
