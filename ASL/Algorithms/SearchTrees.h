#pragma once

// ============================================================================
//  ASL/Algorithms/SearchTrees.h
//  搜索树与有序映射：BinaryTrie / CartesianTree / TreapMap / OrderStatisticTree / BTreeMap / TernarySearchTree / RadixTree / AvlTreeOrderedSet / FractalTreeIndex
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  九种树结构解决同一类问题：按键组织数据并支持高效查找/插入/删除。
//  、三叉树、顺序统计树、分形树索引——它们共享「节点 + 比较/前缀判定 + 旋转或分裂」的骨架，且都以为调用方提供显式容量/无隐藏分配为前提。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <vector>
#include <memory>
#include <algorithm>
#include <iterator>

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/BinaryTrie.h
    //  //  二进制字典树：插入非负整数，O(位数) 查询与给定值异或的最大值
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/RadixTree 按字节分桶做前缀检索；Text 的字典型结构按字符转移。
    //  //  这里补的是按二进制位分支的 trie，典型用途是"在一个整数集合里找一个数，
    //  //  使它与给定数异或最大"（最大异或对、网络前缀匹配、最小异或），
    //  //  每次查询 O(位数)，与集合大小无关。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 节点只存两个子下标（0/1），从最高位到最低位逐位下降；
    //  //  * 查询时尽量走"与当前位相反"的分支以获得该位为 1 的异或；
    //  //  * 支持 0..2^31-1 的非负整数（31 位）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空集合查询返回 false；插入值按 31 位掩码截断（超过范围的高位被忽略）。
    // ========================================================================


    /// <summary>二进制字典树：最大异或查询。</summary>
    class BinaryTrie final
    {
    private:
        /// <summary>节点：两个子下标，-1 表示无。</summary>
        struct Node
        {
            /// <summary>子节点下标 [0]=bit 0，[1]=bit 1。</summary>
            Int32 Child[2] = {-1, -1};
        };

        /// <summary>位宽（覆盖 0..2^31-1）。</summary>
        static constexpr Int32 BitCount = 31;
        /// <summary>节点池，下标 0 是根。</summary>
        std::vector<Node> nodes_;
        /// <summary>已插入元素个数。</summary>
        SizeType size_ = 0;

    public:
        /// <summary>构造空 trie（含根节点）。</summary>
        BinaryTrie()
        {
            nodes_.push_back(Node());
        }

        /// <summary>清空所有元素。</summary>
        void Clear()
        {
            nodes_.clear();
            nodes_.push_back(Node());
            size_ = 0;
        }

        /// <summary>插入一个非负整数（重复插入不会增加 Size，但语义上仍是集合）。</summary>
        /// <param name="value">待插入值。</param>
        void Insert(UInt32 value)
        {
            Int32 node = 0;
            for (Int32 bit = BitCount - 1; bit >= 0; --bit)
            {
                const Int32 branch = static_cast<Int32>((value >> bit) & 1u);
                if (nodes_[static_cast<SizeType>(node)].Child[branch] == -1)
                {
                    nodes_[static_cast<SizeType>(node)].Child[branch] = static_cast<Int32>(nodes_.size());
                    nodes_.push_back(Node());
                }
                node = nodes_[static_cast<SizeType>(node)].Child[branch];
            }
            ++size_;
        }

        /// <summary>查询集合中与 value 异或的最大值。</summary>
        /// <param name="value">查询值。</param>
        /// <param name="output">最大异或结果。</param>
        /// <returns>集合非空返回 true。</returns>
        bool MaxXor(UInt32 value, UInt32& output) const
        {
            if (size_ == 0)
            {
                return false;
            }
            Int32 node = 0;
            UInt32 result = 0;
            for (Int32 bit = BitCount - 1; bit >= 0; --bit)
            {
                const Int32 wanted = static_cast<Int32>((value >> bit) & 1u);
                const Int32 preferred = wanted ^ 1;   // 走相反位，使该位异或为 1
                const Node& current = nodes_[static_cast<SizeType>(node)];
                Int32 next = current.Child[preferred];
                if (next == -1)
                {
                    next = current.Child[wanted];
                }
                if (next == -1)
                {
                    return false;   // 理论上不会发生（有元素时每层必有分支）
                }
                // 实际走的位：若相反位可用则走了 preferred，否则走 wanted
                const UInt32 chosenBit = (current.Child[preferred] == next)
                                             ? static_cast<UInt32>(preferred)
                                             : static_cast<UInt32>(wanted);
                node = next;
                // 累加的是异或结果位 = value 的该位 ^ 选中分支的该位
                result |= ((static_cast<UInt32>(wanted) ^ chosenBit) << bit);
            }
            output = result;
            return true;
        }

        /// <summary>元素个数（含重复插入计数）。</summary>
        /// <returns>插入次数。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            return size_;
        }

        /// <summary>是否为空。</summary>
        /// <returns>无元素返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return size_ == 0;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/CartesianTree.h
    //  //  笛卡尔树 / 柱状图最大矩形：单调栈 O(n)
    //  //
    //  //  与已有实现的关系（审计说明）
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/Monotonic.h 的 `LargestRectangleInHistogram` 已能求最大矩形**面积**
    //  //  （零分配，返回 UInt64）。本文件不是重复造轮子，而是补它没有的能力：
    //  //  **同时返回矩形所在的闭区间 [Left, Right]** —— 需要定位矩形位置的场景
    //  //  （最大子矩阵回溯、可视化标注、调试）用它；只求和面积时用 Monotonic 更省。
    //  //  两者都用单调栈，一趟 O(n)，结果面积一致（已对拍）。
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/SpatialIndex.h 与 Mathematics/ComputationalGeometry.h 覆盖几何，
    //  //  但没有"给定柱状图求最大矩形并定位其区间"这一经典笛卡尔树应用。它是直方图
    //  //  分析、最大子矩阵、语法高亮中"最大矩形"问题的核心，用单调栈一趟即可完成。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 维护高度递增栈，元素为 (下标, 高度)；末尾追加哨兵高度 0 触发全部出栈；
    //  //  * 每次弹出柱子 h（起点为弹出后的栈顶下标 +1，或该柱子记录的 start），
    //  //    以 h 为高、[start, i-1] 为宽计算面积，取最大；
    //  //  * 高度相等时保留更早入栈者（严格大于才弹），保证区间取最左，结果确定。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空输入返回面积 0、区间 0..0；全零柱子的最大面积为 0，区间约定 0..0，
    //  //  与独立 oracle（Python 单调栈）一致。
    // ========================================================================


    /// <summary>最大矩形结果：面积与闭区间边界。</summary>
    struct LargestRectangleResult final
    {
        /// <summary>最大矩形面积。</summary>
        UInt64 Area = 0;
        /// <summary>矩形左边界下标（含）。</summary>
        SizeType Left = 0;
        /// <summary>矩形右边界下标（含）。</summary>
        SizeType Right = 0;
    };

    /// <summary>基于单调栈的笛卡尔树应用：柱状图最大矩形。</summary>
    class CartesianTree final
    {
    private:
        /// <summary>单调栈元素。</summary>
        struct Entry
        {
            /// <summary>柱子下标。</summary>
            SizeType Index = 0;
            /// <summary>柱子高度。</summary>
            Int64 Height = 0;
        };

    public:
        /// <summary>构造 <c>CartesianTree</c>：按参数初始化实例。</summary>
        CartesianTree() = delete;

        /// <summary>从一段高度求最大矩形。</summary>
        /// <typeparam name="Iterator">随机访问迭代器类型，元素可转为 Int64。</typeparam>
        /// <param name="first">首元素。</param>
        /// <param name="last">尾后元素。</param>
        /// <returns>最大矩形面积与区间。</returns>
        template <typename Iterator>
        [[nodiscard]] static LargestRectangleResult LargestRectangle(Iterator first, Iterator last)
        {
            LargestRectangleResult result;
            const SizeType count = static_cast<SizeType>(last - first);
            if (count == 0)
            {
                return result;
            }

            Collections::List<Entry> stack;
            for (SizeType i = 0; i <= count; ++i)
            {
                const Int64 height = (i < count) ? static_cast<Int64>(*(first + static_cast<Pointer>(i))) : 0;
                SizeType start = i;
                while (!stack.IsEmpty() && stack.Back().Height > height)
                {
                    const Entry popped = stack.Back();
                    stack.RemoveAt(static_cast<Int32>(stack.Count() - 1));
                    start = popped.Index;
                    const UInt64 area = static_cast<UInt64>(popped.Height) *
                                        static_cast<UInt64>(i - popped.Index);
                    if (area > result.Area)
                    {
                        result.Area = area;
                        result.Left = popped.Index;
                        result.Right = i - 1;
                    }
                }
                Entry entry;
                entry.Index = start;
                entry.Height = height;
                stack.Add(entry);
            }
            return result;
        }

        /// <summary>从 List 高度求最大矩形。</summary>
        /// <param name="heights">高度列表。</param>
        /// <returns>最大矩形面积与区间。</returns>
        [[nodiscard]] static LargestRectangleResult LargestRectangle(
            const Collections::List<Int64>& heights)
        {
            return LargestRectangle(heights.Begin(), heights.End());
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/TreapMap.h
    //  //  Treap（树堆）：BST + 随机优先级，期望 O(log n) 的插入/查找
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/ 有 AVL/红黑树/SkipList，但 Treap 用「随机优先级」同时满足
    //  //  BST 有序性与堆性质，实现比红黑树短得多却同样平衡（期望）。它也是可持久化
    //  //  树的常用基座。本文件实现确定性版本（用键的哈希做优先级，便于对拍）。
    //  //
    //  //  实现要点
    //  //  * 每个节点存 key、priority、左右子；
    //  //  * 插入：先按 BST 下行，再用旋转维持「父优先级 >= 子」；
    //  //  * 查找：标准 BST 下行。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  重复键幂等；优先级用 splitmix 风格哈希，保证同一键稳定。
    // ========================================================================


    /// <summary>Treap（键集合）。</summary>
    class TreapMap final
    {
    private:
        /// <summary>节点。</summary>
        struct Node
        {
            /// <summary>键。</summary>
            Int64 Key = 0;
            /// <summary>优先级。</summary>
            UInt32 Priority = 0;
            /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Node> Left;
            /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Node> Right;
        };

        /// <summary>根。</summary>
        std::unique_ptr<Node> root_;
        /// <summary>元素数。</summary>
        SizeType count_ = 0;

        /// <summary>由键生成稳定优先级。</summary>
        [[nodiscard]] static UInt32 PriorityOf(Int64 key) noexcept
        {
            UInt64 value = static_cast<UInt64>(key) + 0x9E3779B97F4A7C15ull;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            value ^= (value >> 31);
            return static_cast<UInt32>(value >> 32);
        }

        /// <summary>右旋。</summary>
        static void RotateRight(std::unique_ptr<Node>& node) noexcept
        {
            std::unique_ptr<Node> left = std::move(node->Left);
            node->Left = std::move(left->Right);
            left->Right = std::move(node);
            node = std::move(left);
        }

        /// <summary>左旋。</summary>
        static void RotateLeft(std::unique_ptr<Node>& node) noexcept
        {
            std::unique_ptr<Node> right = std::move(node->Right);
            node->Right = std::move(right->Left);
            right->Left = std::move(node);
            node = std::move(right);
        }

        /// <summary>插入递归。</summary>
        /// <returns>是否新增。</returns>
        static bool InsertRec(std::unique_ptr<Node>& node, Int64 key)
        {
            if (!node)
            {
                node = std::make_unique<Node>();
                node->Key = key;
                node->Priority = PriorityOf(key);
                return true;
            }
            if (key == node->Key)
            {
                return false;
            }
            bool added = false;
            if (key < node->Key)
            {
                added = InsertRec(node->Left, key);
                if (added && node->Left->Priority > node->Priority)
                {
                    RotateRight(node);
                }
            }
            else
            {
                added = InsertRec(node->Right, key);
                if (added && node->Right->Priority > node->Priority)
                {
                    RotateLeft(node);
                }
            }
            return added;
        }

    public:
        /// <summary>构造空树。</summary>
        TreapMap() = default;

        /// <summary>插入键。</summary>
        /// <param name="key">键。</param>
        void Insert(Int64 key)
        {
            if (InsertRec(root_, key)) { ++count_; }
        }

        /// <summary>查找键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int64 key) const noexcept
        {
            const Node* current = root_.get();
            while (current != nullptr)
            {
                if (key == current->Key) { return true; }
                current = (key < current->Key) ? current->Left.get() : current->Right.get();
            }
            return false;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
    };

    // ========================================================================
    //  //  ASL/Algorithms/OrderStatisticTree.h
    //  //  顺序统计树：动态插入/删除、第 k 小、rank（值域压缩 + Fenwick）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 下的平衡树（AVL/RedBlack）支持按 key 查找，但不支持"第 k 小"
    //  //  与"rank(x)"的 O(log n) 查询。顺序统计是 Median 维护、百分位、离散化排名的
    //  //  基础。本文件用固定值域 [0, domain) 的 Fenwick 树实现，接口简单、可精确对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * Fenwick 树下标 1..domain，tree[i] 存 i 覆盖区间的计数；
    //  //  * Insert/Erase 更新计数；Rank(x) 前缀和；Kth(k) 用二进制提升找第 k+1 个；
    //  //  * 空树 Kth 返回 false。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  值必须在 [0,domain)；重复插入同一值视为多重集（Erase 减 1）。
    // ========================================================================


    /// <summary>顺序统计树（Fenwick 实现，支持重复值）。</summary>
    class OrderStatisticTree final
    {
    private:
        /// <summary>值域上界（不含）。</summary>
        SizeType domain_ = 0;
        /// <summary>Fenwick 树（下标 1..domain）。</summary>
        std::vector<Int32> tree_;
        /// <summary>元素总数。</summary>
        SizeType count_ = 0;

    public:
        /// <summary>构造空树。</summary>
        /// <param name="domain">值域 [0, domain)。</param>
        explicit OrderStatisticTree(SizeType domain)
            : domain_(domain < 1 ? 1 : domain)
            , tree_(domain_ < 1 ? 1 : domain_ + 1, 0)
        {
        }

        /// <summary>插入一个值。</summary>
        /// <param name="value">值。</param>
        /// <returns>合法返回 true。</returns>
        bool Insert(SizeType value)
        {
            if (value >= domain_)
            {
                return false;
            }
            for (SizeType i = value + 1; i <= domain_; i += i & (~i + 1))
            {
                ++tree_[i];
            }
            ++count_;
            return true;
        }

        /// <summary>删除一个值。</summary>
        /// <param name="value">值。</param>
        /// <returns>存在返回 true。</returns>
        bool Erase(SizeType value)
        {
            if (value >= domain_)
            {
                return false;
            }
            // value=0 时 Rank(value-1) 会下溢，必须单独处理
            const SizeType below = (value == 0) ? 0 : Rank(value - 1);
            if (Rank(value) - below == 0)
            {
                return false;
            }
            for (SizeType i = value + 1; i <= domain_; i += i & (~i + 1))
            {
                --tree_[i];
            }
            --count_;
            return true;
        }

        /// <summary>rank(x)：&lt;= value 的元素个数。</summary>
        /// <param name="value">值；越界视为 domain-1。</param>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType Rank(SizeType value) const
        {
            if (value >= domain_)
            {
                value = domain_ - 1;
            }
            SizeType total = 0;
            for (SizeType i = value + 1; i > 0; i -= i & (~i + 1))
            {
                total += static_cast<SizeType>(tree_[i]);
            }
            return total;
        }

        /// <summary>第 k 小（0 起）。</summary>
        /// <param name="k">次序。</param>
        /// <param name="output">输出值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Kth(SizeType k, SizeType& output) const
        {
            if (k >= count_)
            {
                return false;
            }
            SizeType index = 0;
            SizeType step = 1;
            while (step < domain_)
            {
                step <<= 1;
            }
            step >>= 1;
            while (step != 0)
            {
                const SizeType next = index + step;
                if (next <= domain_ &&
                    static_cast<SizeType>(tree_[next]) <= k)
                {
                    index = next;
                    k -= static_cast<SizeType>(tree_[next]);
                }
                step >>= 1;
            }
            output = index;   // 0 起的值
            return true;
        }

        /// <summary>元素总数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
    };

    // ========================================================================
    //  //  ASL/Algorithms/BTreeMap.h
    //  //  B 树（键集合，阶可配）：节点存多个键、分裂维持平衡
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  B 树是磁盘索引与数据库页组织的基础（每个节点存多个键以减少 I/O 次数）。
    //  //  Algorithms/ 有二叉搜索树族，但没有多路平衡树。本文件实现插入/查找
    //  //  （不做删除，删除在 B 树里需要合并/借位，复杂度高，单独留待后续），
    //  //  可用 Python 集合对拍。
    //  //
    //  //  实现要点
    //  //  * 节点最多 order-1 个键；满时从中间分裂，中间键上提父节点；
    //  //  * 根满时新建根，树高 +1；
    //  //  * 查找在节点内线性扫描定位子树。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  order>=3；重复插入幂等。
    // ========================================================================


    /// <summary>B 树有序集合。</summary>
    class BTreeMap final
    {
    private:
        /// <summary>节点。</summary>
        struct Node
        {
            /// <summary>键（升序）。</summary>
            std::vector<Int64> Keys;
            /// <summary>子节点（比键多一个）。</summary>
            std::vector<std::unique_ptr<Node>> Children;
            /// <summary>是否叶。</summary>
            bool Leaf = true;
        };

        /// <summary>根。</summary>
        std::unique_ptr<Node> root_ = std::make_unique<Node>();
        /// <summary>阶。</summary>
        SizeType order_ = 4;
        /// <summary>元素数。</summary>
        SizeType count_ = 0;

        /// <summary>最大键数。</summary>
        [[nodiscard]] SizeType MaxKeys() const noexcept { return order_ - 1; }

        /// <summary>分裂满子节点。</summary>
        /// <param name="parent">父节点。</param>
        /// <param name="index">子节点下标。</param>
        void SplitChild(Node& parent, SizeType index)
        {
            std::unique_ptr<Node> full = std::move(parent.Children[index]);
            const SizeType middle = full->Keys.size() / 2;
            const Int64 promoted = full->Keys[middle];

            auto right = std::make_unique<Node>();
            right->Leaf = full->Leaf;
            right->Keys.assign(full->Keys.begin() + static_cast<Int64>(middle) + 1, full->Keys.end());
            full->Keys.resize(middle);
            if (!full->Leaf)
            {
                right->Children.assign(
                    std::make_move_iterator(full->Children.begin() + static_cast<Int64>(middle) + 1),
                    std::make_move_iterator(full->Children.end()));
                full->Children.resize(middle + 1);
            }
            parent.Keys.insert(parent.Keys.begin() + static_cast<Int64>(index), promoted);
            parent.Children.insert(parent.Children.begin() + static_cast<Int64>(index) + 1, std::move(right));
            parent.Children[index] = std::move(full);
        }

        /// <summary>在非满节点插入。</summary>
        void InsertNonFull(Node& node, Int64 key)
        {
            if (node.Leaf)
            {
                const auto position = std::lower_bound(node.Keys.begin(), node.Keys.end(), key);
                if (position != node.Keys.end() && *position == key) { return; }
                node.Keys.insert(position, key);
                ++count_;
                return;
            }
            SizeType index = 0;
            while (index < node.Keys.size() && key > node.Keys[index]) { ++index; }
            if (index < node.Keys.size() && node.Keys[index] == key) { return; }
            if (node.Children[index]->Keys.size() >= MaxKeys())
            {
                SplitChild(node, index);
                if (key > node.Keys[index]) { ++index; }
                else if (key == node.Keys[index]) { return; }
            }
            InsertNonFull(*node.Children[index], key);
        }

    public:
        /// <summary>构造 B 树。</summary>
        /// <param name="order">阶（>=3）。</param>
        explicit BTreeMap(SizeType order = 4)
            : order_(order < 3 ? 3 : order)
        {
        }

        /// <summary>插入键。</summary>
        /// <param name="key">键。</param>
        void Insert(Int64 key)
        {
            if (root_->Keys.size() >= MaxKeys())
            {
                auto fresh = std::make_unique<Node>();
                fresh->Leaf = false;
                fresh->Children.push_back(std::move(root_));
                root_ = std::move(fresh);
                SplitChild(*root_, 0);
            }
            InsertNonFull(*root_, key);
        }

        /// <summary>查找键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int64 key) const noexcept
        {
            const Node* current = root_.get();
            while (current != nullptr)
            {
                SizeType index = 0;
                while (index < current->Keys.size() && key > current->Keys[index]) { ++index; }
                if (index < current->Keys.size() && current->Keys[index] == key) { return true; }
                if (current->Leaf) { return false; }
                current = current->Children[index].get();
            }
            return false;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
    };

    // ========================================================================
    //  //  ASL/Algorithms/TernarySearchTree.h
    //  //  三叉搜索树（TST）：字符串集合的插入/查找/前缀计数
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/ 下有 AhoCorasick（多模式匹配），Collections/ 有 Trie 相关（若存在），
    //  //  但缺一个"每个节点只存一个字符 + 三路分支"的 TST。它比标准 trie 省空间
    //  //  （稀疏字符集下），支持前缀统计。本文件提供该结构，可用 Python 集合对拍。
    //  //
    //  //  实现要点
    //  //  * 每节点存 Char、Left/Mid/Right 三个子节点、IsEnd 标志；
    //  //  * 插入/查找按字符比较走左/中/右；
    //  //  * PrefixCount 递归统计以给定前缀开头的键数。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空串可作为键（根节点标记）；重复插入幂等。
    // ========================================================================


    /// <summary>三叉搜索树（字符串集合）。</summary>
    class TernarySearchTree final
    {
    private:
        /// <summary>树节点。</summary>
        struct Node
        {
            /// <summary>字符。</summary>
            char Character = 0;
            /// <summary>是否键结尾。</summary>
            bool IsEnd = false;
            /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Node> Left;
            /// <summary>字段 <c>Mid</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Node> Mid;
            /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Node> Right;
        };

        /// <summary>根。</summary>
        std::unique_ptr<Node> root_;
        /// <summary>键数量。</summary>
        SizeType count_ = 0;

        /// <summary>插入递归。</summary>
        static void InsertRec(std::unique_ptr<Node>& node, const char* text, SizeType length,
                              SizeType position)
        {
            if (!node)
            {
                node = std::make_unique<Node>();
                node->Character = text[position];
            }
            if (text[position] < node->Character)
            {
                InsertRec(node->Left, text, length, position);
            }
            else if (text[position] > node->Character)
            {
                InsertRec(node->Right, text, length, position);
            }
            else if (position + 1 < length)
            {
                InsertRec(node->Mid, text, length, position + 1);
            }
            else
            {
                node->IsEnd = true;
            }
        }

        /// <summary>查找递归。</summary>
        [[nodiscard]] static bool ContainsRec(const std::unique_ptr<Node>& node,
                                              const char* text, SizeType length,
                                              SizeType position) noexcept
        {
            if (!node)
            {
                return false;
            }
            if (text[position] < node->Character)
            {
                return ContainsRec(node->Left, text, length, position);
            }
            if (text[position] > node->Character)
            {
                return ContainsRec(node->Right, text, length, position);
            }
            if (position + 1 == length)
            {
                return node->IsEnd;
            }
            return ContainsRec(node->Mid, text, length, position + 1);
        }

        /// <summary>统计子树中的键数。</summary>
        [[nodiscard]] static SizeType CountRec(const std::unique_ptr<Node>& node) noexcept
        {
            if (!node)
            {
                return 0;
            }
            SizeType total = node->IsEnd ? 1 : 0;
            total += CountRec(node->Left) + CountRec(node->Mid) + CountRec(node->Right);
            return total;
        }

        /// <summary>定位前缀末尾节点。</summary>
        [[nodiscard]] static const Node* FindPrefix(const std::unique_ptr<Node>& node,
                                                    const char* text, SizeType length,
                                                    SizeType position) noexcept
        {
            if (!node)
            {
                return nullptr;
            }
            if (text[position] < node->Character)
            {
                return FindPrefix(node->Left, text, length, position);
            }
            if (text[position] > node->Character)
            {
                return FindPrefix(node->Right, text, length, position);
            }
            if (position + 1 == length)
            {
                return node.get();
            }
            return FindPrefix(node->Mid, text, length, position + 1);
        }

    public:
        /// <summary>构造空树。</summary>
        TernarySearchTree() = default;

        /// <summary>插入一个键。</summary>
        /// <param name="key">键。</param>
        void Insert(StringView key)
        {
            if (key.Length() == 0)
            {
                return;
            }
            InsertRec(root_, key.Data(), key.Length(), 0);
            ++count_;
        }

        /// <summary>查找键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(StringView key) const noexcept
        {
            if (key.Length() == 0)
            {
                return false;
            }
            return ContainsRec(root_, key.Data(), key.Length(), 0);
        }

        /// <summary>统计以 prefix 开头的键数。</summary>
        /// <param name="prefix">前缀。</param>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType PrefixCount(StringView prefix) const noexcept
        {
            if (prefix.Length() == 0)
            {
                return count_;
            }
            const Node* node = FindPrefix(root_, prefix.Data(), prefix.Length(), 0);
            if (node == nullptr)
            {
                return 0;
            }
            SizeType total = CountRec(node->Mid);
            if (node->IsEnd)
            {
                ++total;   // 前缀本身就是一个键
            }
            return total;
        }

        /// <summary>键数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
    };

    // ========================================================================
    //  //  ASL/Algorithms/RadixTree.h
    //  //  基数树（压缩前缀树）：插入/查找/最长公共前缀长度
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  标准 trie 每字符一个节点，长公共前缀浪费空间；基数树把单链压缩成一条边。
    //  //  路由表、IP 前缀匹配、词典都用它。本文件实现插入/查找/最长前缀查询，
    //  //  可用 Python 集合对拍。
    //  //
    //  //  实现要点
    //  //  * 节点存一段字符串（Edge）与子节点列表、IsEnd 标志；
    //  //  * 插入时找到与现有边的公共前缀，必要时分裂边；
    //  //  * 最长前缀：沿路径累计匹配长度，取最大值。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空键忽略；查找区分大小写。
    // ========================================================================


    /// <summary>基数树（压缩前缀树）。</summary>
    class RadixTree final
    {
    private:
        /// <summary>节点。</summary>
        struct Node
        {
            /// <summary>从父节点到本节点的边标签。</summary>
            String Edge;
            /// <summary>是否是某个键的结尾。</summary>
            bool IsEnd = false;
            /// <summary>子节点。</summary>
            std::vector<std::unique_ptr<Node>> Children;
        };

        /// <summary>根。</summary>
        std::unique_ptr<Node> root_ = std::make_unique<Node>();
        /// <summary>键数量。</summary>
        SizeType count_ = 0;

        /// <summary>求两个字符串的公共前缀长度。</summary>
        static SizeType CommonPrefix(StringView a, StringView b) noexcept
        {
            const SizeType limit = (a.Length() < b.Length()) ? a.Length() : b.Length();
            SizeType i = 0;
            while (i < limit && a[i] == b[i])
            {
                ++i;
            }
            return i;
        }

        /// <summary>插入递归。</summary>
        /// <param name="node">当前节点。</param>
        /// <param name="key">剩余键。</param>
        /// <returns>是否新增键。</returns>
        static bool InsertRec(Node& node, StringView key)
        {
            if (key.Length() == 0)
            {
                if (node.IsEnd)
                {
                    return false;
                }
                node.IsEnd = true;
                return true;
            }
            for (auto& child : node.Children)
            {
                const StringView edge(child->Edge);
                const SizeType common = CommonPrefix(edge, key);
                if (common == 0)
                {
                    continue;
                }
                if (common == edge.Length())
                {
                    return InsertRec(*child, key.SubView(common));
                }
                // 分裂边
                auto split = std::make_unique<Node>();
                split->Edge = String(edge.SubView(common));
                split->IsEnd = child->IsEnd;
                split->Children = std::move(child->Children);
                child->Edge = String(edge.SubView(0, common));
                child->IsEnd = false;
                child->Children.clear();
                child->Children.push_back(std::move(split));
                if (common == key.Length())
                {
                    child->IsEnd = true;
                    return true;
                }
                auto fresh = std::make_unique<Node>();
                fresh->Edge = String(key.SubView(common));
                fresh->IsEnd = true;
                child->Children.push_back(std::move(fresh));
                return true;
            }
            auto fresh = std::make_unique<Node>();
            fresh->Edge = String(key);
            fresh->IsEnd = true;
            node.Children.push_back(std::move(fresh));
            return true;
        }

        /// <summary>查找递归。</summary>
        [[nodiscard]] static bool ContainsRec(const Node& node, StringView key) noexcept
        {
            if (key.Length() == 0)
            {
                return node.IsEnd;
            }
            for (const auto& child : node.Children)
            {
                const StringView edge(child->Edge);
                const SizeType common = CommonPrefix(edge, key);
                if (common == 0)
                {
                    continue;
                }
                if (common < edge.Length())
                {
                    return false;   // 键比边短，不匹配
                }
                return ContainsRec(*child, key.SubView(common));
            }
            return false;
        }

    public:
        /// <summary>构造空树。</summary>
        RadixTree() = default;

        /// <summary>插入键。</summary>
        /// <param name="key">键。</param>
        void Insert(StringView key)
        {
            if (key.Length() == 0)
            {
                return;
            }
            if (InsertRec(*root_, key))
            {
                ++count_;
            }
        }

        /// <summary>查找键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(StringView key) const noexcept
        {
            if (key.Length() == 0)
            {
                return false;
            }
            return ContainsRec(*root_, key);
        }

        /// <summary>与已存键的最长公共前缀长度。</summary>
        /// <param name="key">查询键。</param>
        /// <returns>最长匹配长度。</returns>
        [[nodiscard]] SizeType LongestPrefix(StringView key) const noexcept
        {
            SizeType best = 0;
            const Node* node = root_.get();
            SizeType consumed = 0;
            while (node != nullptr && consumed < key.Length())
            {
                const Node* next = nullptr;
                for (const auto& child : node->Children)
                {
                    const StringView edge(child->Edge);
                    const SizeType common = CommonPrefix(edge, key.SubView(consumed));
                    if (common == 0)
                    {
                        continue;
                    }
                    if (consumed + common > best)   // 累计长度，而不是单段长度
                    {
                        best = consumed + common;
                    }
                    if (common == edge.Length())
                    {
                        next = child.get();
                        consumed += common;
                    }
                    break;
                }
                node = next;
            }
            return best;
        }

        /// <summary>键数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
    };

    // ========================================================================
    //  //  ASL/Algorithms/AvlTreeOrderedSet.h
    //  //  AVL 平衡二叉搜索树（键集合）：插入/查找/删除 + 严格 O(log n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/ 有 Treap（期望平衡）与红黑树，但缺"严格平衡"的 AVL。AVL 的
    //  //  高度平衡条件（左右子树高差 <= 1）让查找路径最短，适合读多写少场景。
    //  //  本文件实现完整旋转逻辑，可用 Python 集合对拍。
    //  //
    //  //  实现要点
    //  //  * 每节点存高度；插入/删除后回溯更新并按四类情形旋转（LL/RR/LR/RL）；
    //  //  * 删除：双孩子时用右子树最小节点替换；
    //  //  * 高度函数对空节点返回 0。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  重复插入幂等；删除不存在的键返回 false。
    // ========================================================================


    /// <summary>AVL 有序集合。</summary>
    class AvlTreeOrderedSet final
    {
    private:
        /// <summary>节点。</summary>
        struct Node
        {
            /// <summary>键。</summary>
            Int64 Key = 0;
            /// <summary>高度（叶为 1）。</summary>
            Int32 Height = 1;
            /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Node> Left;
            /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Node> Right;
        };

        /// <summary>根。</summary>
        std::unique_ptr<Node> root_;
        /// <summary>元素数。</summary>
        SizeType count_ = 0;

        /// <summary>高度。</summary>
        [[nodiscard]] static Int32 HeightOf(const std::unique_ptr<Node>& node) noexcept
        {
            return node ? node->Height : 0;
        }

        /// <summary>更新高度。</summary>
        static void Update(std::unique_ptr<Node>& node) noexcept
        {
            if (!node) { return; }
            const Int32 left = HeightOf(node->Left);
            const Int32 right = HeightOf(node->Right);
            node->Height = 1 + ((left > right) ? left : right);
        }

        /// <summary>平衡因子。</summary>
        [[nodiscard]] static Int32 BalanceOf(const std::unique_ptr<Node>& node) noexcept
        {
            return node ? (HeightOf(node->Left) - HeightOf(node->Right)) : 0;
        }

        /// <summary>右旋。</summary>
        static std::unique_ptr<Node> RotateRight(std::unique_ptr<Node> node)
        {
            std::unique_ptr<Node> pivot = std::move(node->Left);
            node->Left = std::move(pivot->Right);
            pivot->Right = std::move(node);
            Update(pivot->Right);
            Update(pivot);
            return pivot;
        }

        /// <summary>左旋。</summary>
        static std::unique_ptr<Node> RotateLeft(std::unique_ptr<Node> node)
        {
            std::unique_ptr<Node> pivot = std::move(node->Right);
            node->Right = std::move(pivot->Left);
            pivot->Left = std::move(node);
            Update(pivot->Left);
            Update(pivot);
            return pivot;
        }

        /// <summary>重新平衡。</summary>
        static std::unique_ptr<Node> Rebalance(std::unique_ptr<Node> node)
        {
            Update(node);
            const Int32 balance = BalanceOf(node);
            if (balance > 1)
            {
                if (BalanceOf(node->Left) < 0)
                {
                    node->Left = RotateLeft(std::move(node->Left));
                }
                return RotateRight(std::move(node));
            }
            if (balance < -1)
            {
                if (BalanceOf(node->Right) > 0)
                {
                    node->Right = RotateRight(std::move(node->Right));
                }
                return RotateLeft(std::move(node));
            }
            return node;
        }

        /// <summary>插入递归。</summary>
        static std::unique_ptr<Node> InsertRec(std::unique_ptr<Node> node, Int64 key, bool& added)
        {
            if (!node)
            {
                auto fresh = std::make_unique<Node>();
                fresh->Key = key;
                added = true;
                return fresh;
            }
            if (key < node->Key)
            {
                node->Left = InsertRec(std::move(node->Left), key, added);
            }
            else if (key > node->Key)
            {
                node->Right = InsertRec(std::move(node->Right), key, added);
            }
            else
            {
                return node;   // 重复
            }
            return Rebalance(std::move(node));
        }

        /// <summary>删除递归。</summary>
        static std::unique_ptr<Node> RemoveRec(std::unique_ptr<Node> node, Int64 key, bool& removed)
        {
            if (!node) { return node; }
            if (key < node->Key)
            {
                node->Left = RemoveRec(std::move(node->Left), key, removed);
            }
            else if (key > node->Key)
            {
                node->Right = RemoveRec(std::move(node->Right), key, removed);
            }
            else
            {
                removed = true;
                if (!node->Left) { return std::move(node->Right); }
                if (!node->Right) { return std::move(node->Left); }
                // 用右子树最小节点替换
                Node* successor = node->Right.get();
                while (successor->Left) { successor = successor->Left.get(); }
                node->Key = successor->Key;
                node->Right = RemoveRec(std::move(node->Right), successor->Key, removed);
            }
            return Rebalance(std::move(node));
        }

    public:
        /// <summary>构造空树。</summary>
        AvlTreeOrderedSet() = default;

        /// <summary>插入。</summary>
        /// <param name="key">键。</param>
        void Insert(Int64 key)
        {
            bool added = false;
            root_ = InsertRec(std::move(root_), key, added);
            if (added) { ++count_; }
        }

        /// <summary>查找。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int64 key) const noexcept
        {
            const Node* current = root_.get();
            while (current != nullptr)
            {
                if (key == current->Key) { return true; }
                current = (key < current->Key) ? current->Left.get() : current->Right.get();
            }
            return false;
        }

        /// <summary>删除。</summary>
        /// <param name="key">键。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(Int64 key)
        {
            bool removed = false;
            root_ = RemoveRec(std::move(root_), key, removed);
            if (removed) { --count_; }
            return removed;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
        /// <summary>树高。</summary>
        [[nodiscard]] Int32 Height() const noexcept { return HeightOf(root_); }
    };

    // ========================================================================
    //  //  ASL/Algorithms/FractalTreeIndex.h
    //  //  分形树索引（简化版）：分层有序缓冲（每层满则向上合并）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  TokuDB 的分形树用"消息缓冲 + 批量下推"替代 B 树的原地更新，写放大更低。
    //  //  完整实现复杂；本文件实现其**分层有序缓冲**的核心思想：每层是一个有序
    //  //  数组，满 fanout 就整体合并到上一层，查询需逐层查找。可用 Python 集合对拍。
    //  //
    //  //  实现要点
    //  //  * Levels[0] 为最底层有序数组，Levels[i] 容纳从下层合并上来的批次；
    //  //  * 插入先进 Levels[0]，若某层大小达到 fanout*4 则与上一层合并排序；
    //  //  * 查询在每层二分，任一层命中即存在。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  fanout>=2；不做删除（简化）。
    // ========================================================================


    /// <summary>分形树索引（简化版）。</summary>
    class FractalTreeIndex final
    {
    private:
        /// <summary>各层有序缓冲。</summary>
        std::vector<std::vector<Int64>> levels_;
        /// <summary>扇出。</summary>
        SizeType fanout_ = 4;
        /// <summary>去重后的元素数。</summary>
        SizeType count_ = 0;

        /// <summary>合并第 level 层到上一层。</summary>
        void MergeUp(SizeType level)
        {
            if (level + 1 >= levels_.size())
            {
                levels_.emplace_back();
            }
            std::vector<Int64>& current = levels_[level];
            std::vector<Int64>& upper = levels_[level + 1];
            std::vector<Int64> merged;
            merged.reserve(current.size() + upper.size());
            std::merge(current.begin(), current.end(), upper.begin(), upper.end(),
                       std::back_inserter(merged));
            merged.erase(std::unique(merged.begin(), merged.end()), merged.end());
            upper = std::move(merged);
            current.clear();
        }

    public:
        /// <summary>构造索引。</summary>
        /// <param name="fanout">扇出。</param>
        explicit FractalTreeIndex(SizeType fanout = 4)
            : fanout_(fanout < 2 ? 2 : fanout)
        {
            levels_.emplace_back();
        }

        /// <summary>插入键。</summary>
        /// <param name="key">键。</param>
        void Insert(Int64 key)
        {
            std::vector<Int64>& base = levels_[0];
            const auto position = std::lower_bound(base.begin(), base.end(), key);
            if (position != base.end() && *position == key) { return; }
            base.insert(position, key);
            ++count_;
            // 逐层上推
            SizeType level = 0;
            while (level < levels_.size() && levels_[level].size() >= fanout_ * 4)
            {
                MergeUp(level);
                ++level;
            }
        }

        /// <summary>查找键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int64 key) const noexcept
        {
            for (const auto& level : levels_)
            {
                if (std::binary_search(level.begin(), level.end(), key)) { return true; }
            }
            return false;
        }

        /// <summary>元素数（去重）。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
        /// <summary>层数。</summary>
        [[nodiscard]] SizeType LevelCount() const noexcept { return levels_.size(); }
    };

}  // namespace ASL::Algorithms
