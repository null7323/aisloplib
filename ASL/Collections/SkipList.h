#pragma once

// ============================================================================
//  ASL/Collections/SkipList.h
//  SkipList —— 跳表（有序集合，概率平衡）
//
//    * Insert(key)      —— 插入，O(log n) 期望
//    * Remove(key)      —— 删除，O(log n) 期望
//    * Contains(key)    —— 查找，O(log n) 期望
//    * TryGetFloor(key) —— 不大于 key 的最大键
//    * TryGetCeiling(key) —— 不小于 key 的最小键
//    * Range(from, to, visitor) —— 按顺序遍历半开区间 [from, to)
//    * ForEach(visitor) —— 升序（按 Compare）遍历，O(n)
//    * Clear()          —— 清空
//
//  与 SortedSet（红黑树）的分工
//  --------------------------------------------------------------------------
//  两者接口能力接近，差别在实现代价：跳表没有旋转与颜色维护，插入/删除
//  的代码路径短得多，也更容易做无锁并发扩展；代价是每层多一组指针、
//  查找依赖随机数生成器，且最坏情况（概率极低）退化为链表。有序遍历、
//  范围语义与红黑树一致。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 键唯一：重复 Insert 返回 false 且不改变集合；
//  * Compare 必须构成严格弱序（默认 std::less<Key>）；
//  * maxLevel 会被夹到 [1, 32]，层级随机提升的概率默认 0.25；
//  * 遍历：ForEach（全量）/ ForEachFrom（≥ start 起按序）/ Cursor（活视图
//    有序游标，第 140 轮；失效规则见 Cursor 注记）。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <functional>
#include <random>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>跳表（有序唯一键集合）。</summary>
    /// <typeparam name="Key">键类型。</typeparam>
    /// <typeparam name="Compare">严格弱序比较器。</typeparam>
    template <typename Key, typename Compare = std::less<Key>>
    class SkipList final
    {
    public:
        /// <summary>支持的最大层级（栈上前驱数组的容量）。</summary>
        static constexpr UInt32 MaxSupportedLevel = 32;

    private:
        /// <summary>单节点：键 + 各层后继（先声明供 Cursor 引用）。</summary>
        struct Node final
        {
            /// <summary>键。</summary>
            Key Value;
            /// <summary>各层的后继（长度等于节点层级）。</summary>
            std::vector<Node*> Next;
        };

    public:
        /// <summary>构造空跳表。</summary>
        /// <param name="maxLevel">最大层级（夹到 [1, 32]）。</param>
        /// <param name="promotionProbability">层级提升概率（0, 1)。</param>
        /// <param name="seed">随机数种子，便于复现测试。</param>
        explicit SkipList(UInt32 maxLevel = 16, Float64 promotionProbability = 0.25,
                          UInt32 seed = 0x9E3779B9u)
            : maxLevel(ClampLevel(maxLevel))
            , probability(promotionProbability > 0.0 && promotionProbability < 1.0
                              ? promotionProbability
                              : 0.25)
            , random(seed)
        {
            head = NewNode(Key{}, this->maxLevel);
        }

        /// <summary>拷贝构造（逐项插入，保持同样的层级参数）。</summary>
        /// <param name="other">源跳表。</param>
        SkipList(const SkipList& other)
            : maxLevel(other.maxLevel)
            , probability(other.probability)
            , compare(other.compare)
            , random(other.random)
        {
            head = NewNode(Key{}, maxLevel);
            other.ForEach([this](const Key& key) { Insert(key); });
        }

        /// <summary>移动构造。</summary>
        /// <param name="other">源跳表。</param>
        SkipList(SkipList&& other) noexcept
            : head(other.head)
            , level(other.level)
            , maxLevel(other.maxLevel)
            , elementCount(other.elementCount)
            , probability(other.probability)
            , compare(std::move(other.compare))
            , random(other.random)
        {
            other.head = nullptr;
            other.level = 1;
            other.elementCount = 0;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源跳表。</param>
        /// <returns>自身引用。</returns>
        SkipList& operator=(SkipList&& other) noexcept
        {
            if (this != &other)
            {
                ReleaseAll();
                head = other.head;
                level = other.level;
                maxLevel = other.maxLevel;
                probability = other.probability;
                elementCount = other.elementCount;
                compare = std::move(other.compare);
                random = other.random;
                other.head = nullptr;
                other.level = 1;
                other.elementCount = 0;
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const SkipList&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        SkipList& operator=(const SkipList&) = delete;

        /// <summary>析构：释放所有节点。</summary>
        ~SkipList() { ReleaseAll(); }

        /// <summary>插入键。</summary>
        /// <param name="key">键。</param>
        /// <returns>新增时 true；键已存在时 false。</returns>
        bool Insert(const Key& key)
        {
            Node* predecessors[MaxSupportedLevel] = {};
            Node* const existing = FindPredecessors(key, predecessors);
            if (existing != nullptr && Equivalent(existing->Value, key)) { return false; }

            const UInt32 nodeLevel = RandomLevel();
            if (nodeLevel > level)
            {
                for (UInt32 i = level; i < nodeLevel; ++i) { predecessors[i] = head; }
                level = nodeLevel;
            }
            Node* node = NewNode(key, nodeLevel);
            for (UInt32 i = 0; i < nodeLevel; ++i)
            {
                node->Next[i] = predecessors[i]->Next[i];
                predecessors[i]->Next[i] = node;
            }
            ++elementCount;
            return true;
        }

        /// <summary>删除键。</summary>
        /// <param name="key">键。</param>
        /// <returns>删除成功时 true。</returns>
        bool Remove(const Key& key)
        {
            Node* predecessors[MaxSupportedLevel] = {};
            Node* const target = FindPredecessors(key, predecessors);
            if (target == nullptr || !Equivalent(target->Value, key)) { return false; }

            for (UInt32 i = 0; i < level; ++i)
            {
                if (predecessors[i]->Next[i] != target) { break; }
                predecessors[i]->Next[i] = target->Next[i];
            }
            delete target;
            --elementCount;
            // 收回空掉的最高层，避免后续查找从空层开始
            while (level > 1 && head->Next[level - 1] == nullptr) { --level; }
            return true;
        }

        /// <summary>查找键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool Contains(const Key& key) const
        {
            Node* predecessors[MaxSupportedLevel] = {};
            Node* const found = FindPredecessors(key, predecessors);
            return found != nullptr && Equivalent(found->Value, key);
        }

        /// <summary>不大于 key 的最大键。</summary>
        /// <param name="key">上界（含）。</param>
        /// <param name="out">输出键。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool TryGetFloor(const Key& key, Key& out) const
        {
            Node* predecessors[MaxSupportedLevel] = {};
            Node* const found = FindPredecessors(key, predecessors);
            if (found != nullptr && Equivalent(found->Value, key))
            {
                out = found->Value;
                return true;
            }
            // 底层前驱就是严格小于 key 的最大节点；哨兵表示没有更小的键
            Node* const lower = predecessors[0];
            if (lower == head) { return false; }
            out = lower->Value;
            return true;
        }

        /// <summary>不小于 key 的最小键。</summary>
        /// <param name="key">下界（含）。</param>
        /// <param name="out">输出键。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool TryGetCeiling(const Key& key, Key& out) const
        {
            Node* predecessors[MaxSupportedLevel] = {};
            Node* const found = FindPredecessors(key, predecessors);
            if (found == nullptr) { return false; }
            out = found->Value;
            return true;
        }

        /// <summary>按顺序访问 [from, to) 区间的键。</summary>
        /// <typeparam name="Visitor">访问器类型。</typeparam>
        /// <param name="from">起始键（含）。</param>
        /// <param name="to">结束键（不含）。</param>
        /// <param name="visitor">访问器；签名 void(const Key&amp;)。</param>
        /// <remarks>
        /// 从 from 所在位置直接进入底层链，不从头遍历——这是跳表相对
        /// 平衡树更容易做好的地方（定位和扫描都只依赖前驱链）。
        /// </remarks>
        template <typename Visitor>
        void Range(const Key& from, const Key& to, Visitor&& visitor) const
        {
            Node* predecessors[MaxSupportedLevel] = {};
            Node* current = FindPredecessors(from, predecessors);
            while (current != nullptr && compare(current->Value, to))
            {
                visitor(current->Value);
                current = current->Next[0];
            }
        }

        /// <summary>按顺序访问所有键。</summary>
        /// <typeparam name="Visitor">访问器类型。</typeparam>
        /// <param name="visitor">访问器；签名 void(const Key&amp;)。</param>
        template <typename Visitor>
        void ForEach(Visitor&& visitor) const
        {
            for (Node* current = head->Next[0]; current != nullptr; current = current->Next[0])
            {
                visitor(current->Value);
            }
        }

        /// <summary>从第一个 ≥ start 的键起按序访问其余键。</summary>
        /// <param name="start">起点（含；没有键 ≥ start 时回调零次）。</param>
        /// <param name="visitor">访问器；签名 void(const Key&amp;)。</param>
        /// <typeparam name="Visitor">访问器类型。</typeparam>
        /// <remarks>定位走跳表层级（O(log n) 期望），遍历沿底层链表推进。</remarks>
        template <typename Visitor>
        void ForEachFrom(const Key& start, Visitor&& visitor) const
        {
            Node* predecessors[MaxSupportedLevel] = {};
            for (Node* current = FindPredecessors(start, predecessors);
                 current != nullptr; current = current->Next[0])
            {
                visitor(current->Value);
            }
        }

        /// <summary>
        /// 有序游标：定位到首个 ≥ start 的键并按序推进（**活视图**）。
        /// </summary>
        /// <remarks>
        /// 定位走跳表层级（O(log n) 期望），推进沿底层链表 O(1)。
        /// 失效规则：游标存活期间 **Remove 当前键** 会使游标悬垂（未定义
        /// 行为）；Remove 其它键不影响；Insert 落在当前位置之后的新键会
        /// 出现在后续 Advance 里（底层链表插入语义）。不需要跨修改存活的
        /// 快照语义时，本游标比"先取全量再遍历"省一次 O(n) 拷贝。
        /// </remarks>
        class Cursor final
        {
        public:
            /// <summary>从最小键开始的游标；空表时立即无效。</summary>
            explicit Cursor(const SkipList& list)
                : current_(list.head->Next[0])
            {
            }

            /// <summary>定位到第一个 ≥ start 的键；没有这样的键时立即无效。</summary>
            /// <param name="list">宿主跳表（引用必须比游标活得久）。</param>
            /// <param name="start">定位起点（含）。</param>
            explicit Cursor(const SkipList& list, const Key& start)
            {
                Node* predecessors[MaxSupportedLevel] = {};
                current_ = list.FindPredecessors(start, predecessors);
            }

            /// <summary>是否还有键可读。</summary>
            /// <returns>有效返回 true；越过末尾（或构造时空表）返回 false。</returns>
            [[nodiscard]] bool IsValid() const noexcept
            {
                return current_ != nullptr;
            }

            /// <summary>当前键。</summary>
            /// <returns>当前键引用；仅在 IsValid() 为 true 时可读。</returns>
            [[nodiscard]] const Key& Current() const noexcept
            {
                return current_->Value;
            }

            /// <summary>推进到下一个键；越过末尾后 IsValid 变 false（可重复调用）。</summary>
            void Advance()
            {
                if (current_ != nullptr)
                {
                    current_ = current_->Next[0];
                }
            }

        private:
            /// <summary>当前底层链表节点；nullptr = 已越过末尾。</summary>
            const Node* current_ = nullptr;
        };

        /// <summary>清空。</summary>
        void Clear()
        {
            ReleaseAll();
            head = NewNode(Key{}, maxLevel);
            level = 1;
            elementCount = 0;
        }

        /// <summary>元素个数。</summary>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount; }

        /// <summary>是否为空。</summary>
        /// <returns>没有元素时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return elementCount == 0; }

        /// <summary>当前最高层级（诊断用）。</summary>
        /// <returns>层级数。</returns>
        [[nodiscard]] UInt32 Level() const noexcept { return level; }

    private:
        /// <summary>节点。</summary>
        /// <summary>把层级夹到支持范围。</summary>
        /// <param name="value">请求层级。</param>
        /// <returns>[1, 32] 内的值。</returns>
        [[nodiscard]] static UInt32 ClampLevel(UInt32 value) noexcept
        {
            if (value < 1) { return 1; }
            return value > MaxSupportedLevel ? MaxSupportedLevel : value;
        }

        /// <summary>创建节点。</summary>
        /// <param name="key">键。</param>
        /// <param name="nodeLevel">层级。</param>
        /// <returns>新节点。</returns>
        [[nodiscard]] static Node* NewNode(const Key& key, UInt32 nodeLevel)
        {
            Node* node = new Node{key, std::vector<Node*>(nodeLevel, nullptr)};
            return node;
        }

        /// <summary>两个键是否等价（互不小于）。</summary>
        /// <param name="left">左键。</param>
        /// <param name="right">右键。</param>
        /// <returns>等价时 true。</returns>
        [[nodiscard]] bool Equivalent(const Key& left, const Key& right) const
        {
            return !compare(left, right) && !compare(right, left);
        }

        /// <summary>逐层下降并记录前驱。</summary>
        /// <param name="key">目标键。</param>
        /// <param name="predecessors">输出：每层的前驱节点（长度 maxLevel）。</param>
        /// <returns>底层链表中第一个不小于 key 的节点。</returns>
        [[nodiscard]] Node* FindPredecessors(const Key& key,
                                             Node** predecessors) const
        {
            Node* current = head;
            for (UInt32 i = level; i-- > 0;)
            {
                while (current->Next[i] != nullptr && compare(current->Next[i]->Value, key))
                {
                    current = current->Next[i];
                }
                predecessors[i] = current;
            }
            return current->Next[0];
        }

        /// <summary>随机层级。</summary>
        /// <returns>[1, maxLevel]。</returns>
        [[nodiscard]] UInt32 RandomLevel()
        {
            UInt32 result = 1;
            const Float64 threshold = probability * static_cast<Float64>(random.max());
            while (result < maxLevel && static_cast<Float64>(random()) < threshold)
            {
                ++result;
            }
            return result;
        }

        /// <summary>释放所有节点（含哨兵）。</summary>
        void ReleaseAll() noexcept
        {
            if (head == nullptr) { return; }
            Node* current = head;
            while (current != nullptr)
            {
                Node* next = current->Next.empty() ? nullptr : current->Next[0];
                delete current;
                current = next;
            }
            head = nullptr;
            level = 1;
            elementCount = 0;
        }

        /// <summary>哨兵节点（不存有效键）。</summary>
        Node* head = nullptr;
        /// <summary>当前最高层级。</summary>
        UInt32 level = 1;
        /// <summary>最大层级。</summary>
        UInt32 maxLevel = 16;
        /// <summary>元素个数。</summary>
        SizeType elementCount = 0;
        /// <summary>层级提升概率。</summary>
        Float64 probability = 0.25;
        /// <summary>比较器。</summary>
        Compare compare{};
        /// <summary>随机数发生器。</summary>
        std::mt19937 random;
    };
}
