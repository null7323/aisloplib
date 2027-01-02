#pragma once

// ============================================================================
//  ASL/Collections/ForwardLinkedList.h
//  ForwardLinkedList<T, Allocator> —— 单向链表
//
//  何时使用：
//    * 只需要单向遍历，且想要比 LinkedList 更小的每元素内存开销
//      （节点只多一个指针，双向链表是两个）
//    * 头部插入 / 删除是主要操作（均 O(1)）
//    * 需要元素地址稳定（节点一旦分配就不会搬移）
//
//  与 LinkedList（双向链表）的差异：
//    * 迭代器只能前进，没有 operator--
//    * InsertAfter / EraseAfter 是 O(1)，而"前插 / 前删"需要 O(n) 定位前驱
//    * 下标版 Insert / Erase / RemoveAt 都要先走一遍找前驱，O(n)
//    * PopBack 是 O(n)（要找尾前驱），双向链表是 O(1)
//    * Sort 同样是自底向上归并（稳定、O(n log n)），实现上复用节点数组
//
//  实现要点：
//    * 保存 tail 指针，PushBack / AddLast 保持 O(1)
//    * 节点按需分配，节点分配器由 Allocator 重绑定得到
// ============================================================================

#include "../Core/Math.h"
#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Core/Utility.h"
#include "../Core/Hash.h"   // Less / Greater 谓词
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"
#include "../Runtime/Exceptions.h"
#include "SpecializedContainers.h"
#include "List.h"

#include <initializer_list>
#include <iterator>
#include <utility>

namespace ASL::Collections
{
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>ForwardLinkedList</c>：职责与用法见下列公开成员。</summary>
    class ForwardLinkedList
    {
    private:
        /// <summary>类型 <c>Node</c>：职责与用法见下列公开成员。</summary>
        struct Node
        {
            /// <summary>后继节点；尾节点的 next 为 nullptr。</summary>
            Node* next;
            /// <summary>元素值。</summary>
            T value;

            template <typename... Args>
            /// <summary>用参数包构造节点。</summary>
            /// <param name="args">转发给 T 构造函数的参数。</param>
            explicit Node(Args&&... args)
                : next(nullptr)
                , value(std::forward<Args>(args)...)
            {}
        };

        /// <summary>别名 <c>NodeAllocator</c>：等价于声明中的目标类型。</summary>
        using NodeAllocator = ASL::Memory::RebindAllocator<Allocator, Node>;
        /// <summary>别名 <c>NodeTraits</c>：等价于声明中的目标类型。</summary>
        using NodeTraits = ASL::Memory::AllocatorTraits<NodeAllocator>;

        /// <summary>首节点；空链表为 nullptr。</summary>
        Node* head;
        /// <summary>尾节点；空链表为 nullptr（用于 O(1) 尾插）。</summary>
        Node* tail;
        /// <summary>元素个数。</summary>
        SizeType elementCount;

        /// <summary>分配并构造节点（拷贝值）。</summary>
        /// <param name="value">元素值。</param>
        /// <returns>新节点；分配失败返回 nullptr。</returns>
        Node* CreateNode(const T& value)
        {
            Node* node = NodeTraits::Allocate(1);
            if (node == nullptr)
            {
                return nullptr;
            }
            NodeTraits::Construct(node, value);
            return node;
        }

        /// <summary>分配并构造节点（移动值）。</summary>
        /// <param name="value">元素值。</param>
        /// <returns>新节点；分配失败返回 nullptr。</returns>
        Node* CreateNode(T&& value)
        {
            Node* node = NodeTraits::Allocate(1);
            if (node == nullptr)
            {
                return nullptr;
            }
            NodeTraits::Construct(node, std::move(value));
            return node;
        }

        /// <summary>析构并释放节点。</summary>
        /// <param name="node">待释放的节点。</param>
        void DestroyNode(Node* node) noexcept
        {
            NodeTraits::Destroy(node);
            NodeTraits::Deallocate(node, 1);
        }

        /// <summary>把新节点插到指定节点之后（O(1)）。</summary>
        /// <param name="posNode">前驱节点，不能为 nullptr。</param>
        /// <param name="node">新节点。</param>
        void LinkAfter(Node* posNode, Node* node) noexcept
        {
            node->next = posNode->next;
            posNode->next = node;
            if (posNode == tail)
            {
                tail = node;
            }
            ++elementCount;
        }

        /// <summary>把节点链挂到指定节点之后（Splice 核心，不检查归属）。</summary>
        /// <param name="posNode">前驱节点，不能为 nullptr。</param>
        /// <param name="firstNode">外来链的首节点。</param>
        /// <param name="lastNode">外来链的尾节点。</param>
        /// <param name="count">外来链的节点数。</param>
        void LinkRangeAfter(Node* posNode, Node* firstNode, Node* lastNode, SizeType count) noexcept
        {
            lastNode->next = posNode->next;
            posNode->next = firstNode;
            if (posNode == tail)
            {
                tail = lastNode;
            }
            elementCount += count;
        }

        /// <summary>摘除 posNode 的后继节点（O(1)）。</summary>
        /// <param name="posNode">前驱节点。</param>
        /// <returns>被摘除的节点。</returns>
        Node* UnlinkAfter(Node* posNode) noexcept
        {
            Node* victim = posNode->next;
            posNode->next = victim->next;
            if (victim == tail)
            {
                tail = posNode;
            }
            --elementCount;
            return victim;
        }

        /// <summary>按下标定位节点（O(n)）。</summary>
        /// <param name="index">元素下标。</param>
        /// <returns>对应节点。</returns>
        Node* NodeAt(SizeType index) const
        {
            Node* node = head;
            for (SizeType i = 0; i < index; ++i)
            {
                node = node->next;
            }
            return node;
        }

        template <typename TValue>
        /// <summary>下标版插入的共用实现。</summary>
        /// <param name="index">插入位置（0..Count()）。</param>
        /// <param name="value">待插入值。</param>
        void InsertAt(SizeType index, TValue&& value)
        {
            if (index > elementCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            if (index == 0)
            {
                PushFront(std::forward<TValue>(value));
                return;
            }
            Node* previous = NodeAt(index - 1);
            Node* node = CreateNode(std::forward<TValue>(value));
            if (node == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            LinkAfter(previous, node);
        }

    public:
        // --------------------------------------------------------------------
        // 迭代器（单向，只能前进）
        // --------------------------------------------------------------------
        template <bool IsConst>
        /// <summary>类型 <c>ForwardIterator</c>：职责与用法见下列公开成员。</summary>
        class ForwardIterator
        {
        public:
            /// <summary>别名 <c>NodeType</c>：等价于声明中的目标类型。</summary>
            using NodeType = std::conditional_t<IsConst, const Node, Node>;
            /// <summary>别名 <c>value_type</c>：等价于声明中的目标类型。</summary>
            using value_type = std::conditional_t<IsConst, const T, T>;
            /// <summary>别名 <c>reference</c>：等价于声明中的目标类型。</summary>
            using reference = value_type&;
            /// <summary>别名 <c>pointer</c>：等价于声明中的目标类型。</summary>
            using pointer = value_type*;
            /// <summary>别名 <c>iterator_category</c>：等价于声明中的目标类型。</summary>
            using iterator_category = std::forward_iterator_tag;
            /// <summary>别名 <c>difference_type</c>：等价于声明中的目标类型。</summary>
            using difference_type = std::ptrdiff_t;

        private:
            /// <summary>当前节点；End() 为 nullptr。</summary>
            NodeType* current;

            /// <summary>从节点构造迭代器（仅容器可用）。</summary>
            /// <param name="node">起始节点。</param>
            explicit ForwardIterator(NodeType* node) noexcept
                : current(node)
            {}

            friend class ForwardLinkedList;

        public:
            /// <summary>构造空迭代器。</summary>
            ForwardIterator() noexcept
                : current(nullptr)
            {}

            template <bool OtherConst>
                /// <summary>约束：仅允许从非常量迭代器构造常量迭代器。</summary>
                requires (IsConst && !OtherConst)
            /// <summary>从非常量迭代器转换（仅允许常量化方向）。</summary>
            /// <param name="other">源迭代器。</param>
            ForwardIterator(const ForwardIterator<OtherConst>& other) noexcept
                : current(other.current)
            {}

            /// <summary>解引用。</summary>
            /// <returns>元素引用。</returns>
            [[nodiscard]] reference operator*() const noexcept
            {
                return current->value;
            }

            /// <summary>成员访问。</summary>
            /// <returns>元素指针。</returns>
            [[nodiscard]] pointer operator->() const noexcept
            {
                return &(current->value);
            }

            /// <summary>前移一格。</summary>
            /// <returns>自身引用。</returns>
            ForwardIterator& operator++() noexcept
            {
                current = current->next;
                return *this;
            }

            /// <summary>前移一格（后置）。</summary>
            /// <returns>移动前的迭代器。</returns>
            ForwardIterator operator++(int) noexcept
            {
                ForwardIterator temp = *this;
                current = current->next;
                return temp;
            }

            /// <summary>相等比较。</summary>
            /// <param name="other">另一个迭代器。</param>
            /// <returns>指向同一节点时为 true。</returns>
            [[nodiscard]] bool operator==(const ForwardIterator& other) const noexcept
            {
                return current == other.current;
            }

            /// <summary>不等比较。</summary>
            /// <param name="other">另一个迭代器。</param>
            /// <returns>指向不同节点时为 true。</returns>
            [[nodiscard]] bool operator!=(const ForwardIterator& other) const noexcept
            {
                return current != other.current;
            }
        };

        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator = ForwardIterator<false>;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = ForwardIterator<true>;

        // --------------------------------------------------------------------
        // 构造 / 析构
        // --------------------------------------------------------------------
        /// <summary>构造空链表。</summary>
        ForwardLinkedList() noexcept
            : head(nullptr)
            , tail(nullptr)
            , elementCount(0)
        {}

        /// <summary>从初始化列表构造。</summary>
        /// <param name="init">初始元素。</param>
        ForwardLinkedList(std::initializer_list<T> init)
            : head(nullptr)
            , tail(nullptr)
            , elementCount(0)
        {
            for (const T& value : init)
            {
                PushBack(value);
            }
        }

        /// <summary>构造包含 count 个 value 副本的链表。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="value">填充值。</param>
        explicit ForwardLinkedList(SizeType count, const T& value = T())
            : head(nullptr)
            , tail(nullptr)
            , elementCount(0)
        {
            for (SizeType i = 0; i < count; ++i)
            {
                PushBack(value);
            }
        }

        /// <summary>拷贝构造。</summary>
        /// <param name="other">源链表。</param>
        ForwardLinkedList(const ForwardLinkedList& other)
            : head(nullptr)
            , tail(nullptr)
            , elementCount(0)
        {
            for (const T& value : other)
            {
                PushBack(value);
            }
        }

        /// <summary>移动构造（O(1)，源链表置空）。</summary>
        /// <param name="other">源链表。</param>
        ForwardLinkedList(ForwardLinkedList&& other) noexcept
            : head(other.head)
            , tail(other.tail)
            , elementCount(other.elementCount)
        {
            other.head = nullptr;
            other.tail = nullptr;
            other.elementCount = 0;
        }

        /// <summary>析构并释放所有节点。</summary>
        ~ForwardLinkedList() noexcept
        {
            Clear();
        }

        /// <summary>拷贝赋值。</summary>
        /// <param name="other">源链表。</param>
        /// <returns>自身引用。</returns>
        ForwardLinkedList& operator=(const ForwardLinkedList& other)
        {
            if (this != &other)
            {
                ForwardLinkedList copy(other);
                Swap(copy);
            }
            return *this;
        }

        /// <summary>移动赋值（O(1)）。</summary>
        /// <param name="other">源链表。</param>
        /// <returns>自身引用。</returns>
        ForwardLinkedList& operator=(ForwardLinkedList&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                head = other.head;
                tail = other.tail;
                elementCount = other.elementCount;
                other.head = nullptr;
                other.tail = nullptr;
                other.elementCount = 0;
            }
            return *this;
        }

        /// <summary>从初始化列表赋值。</summary>
        /// <param name="init">初始元素。</param>
        /// <returns>自身引用。</returns>
        ForwardLinkedList& operator=(std::initializer_list<T> init)
        {
            ForwardLinkedList copy(init);
            Swap(copy);
            return *this;
        }

        // --------------------------------------------------------------------
        // 元素访问
        // --------------------------------------------------------------------
        /// <summary>首元素。</summary>
        /// <returns>元素引用。</returns>
        [[nodiscard]] T& Front() noexcept
        {
            return head->value;
        }

        /// <summary>首元素（只读）。</summary>
        /// <returns>元素引用。</returns>
        [[nodiscard]] const T& Front() const noexcept
        {
            return head->value;
        }

        /// <summary>尾元素。</summary>
        /// <returns>元素引用。</returns>
        [[nodiscard]] T& Back() noexcept
        {
            return tail->value;
        }

        /// <summary>尾元素（只读）。</summary>
        /// <returns>元素引用。</returns>
        [[nodiscard]] const T& Back() const noexcept
        {
            return tail->value;
        }

        // --------------------------------------------------------------------
        // 容量 / 状态
        // --------------------------------------------------------------------
        /// <summary>元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elementCount;
        }

        /// <summary>是否为空。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return elementCount == 0;
        }

        // --------------------------------------------------------------------
        // 头尾操作
        // --------------------------------------------------------------------
        /// <summary>头插（拷贝，O(1)）。</summary>
        /// <param name="value">元素值。</param>
        void PushFront(const T& value)
        {
            Node* node = CreateNode(value);
            if (node == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            node->next = head;
            head = node;
            if (tail == nullptr)
            {
                tail = node;
            }
            ++elementCount;
        }

        /// <summary>头插（移动，O(1)）。</summary>
        /// <param name="value">元素值。</param>
        void PushFront(T&& value)
        {
            Node* node = CreateNode(std::move(value));
            if (node == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            node->next = head;
            head = node;
            if (tail == nullptr)
            {
                tail = node;
            }
            ++elementCount;
        }

        /// <summary>尾插（拷贝，O(1)）。</summary>
        /// <param name="value">元素值。</param>
        void PushBack(const T& value)
        {
            if (tail == nullptr)
            {
                PushFront(value);
                return;
            }
            Node* node = CreateNode(value);
            if (node == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            LinkAfter(tail, node);
        }

        /// <summary>尾插（移动，O(1)）。</summary>
        /// <param name="value">元素值。</param>
        void PushBack(T&& value)
        {
            if (tail == nullptr)
            {
                PushFront(std::move(value));
                return;
            }
            Node* node = CreateNode(std::move(value));
            if (node == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            LinkAfter(tail, node);
        }

        /// <summary>删除首元素（O(1)）；空链表为空操作。</summary>
        void PopFront() noexcept
        {
            if (head == nullptr)
            {
                return;
            }
            Node* node = head;
            head = node->next;
            if (head == nullptr)
            {
                tail = nullptr;
            }
            DestroyNode(node);
            --elementCount;
        }

        /// <summary>删除尾元素。单链表需要 O(n) 找尾前驱；空链表为空操作。</summary>
        void PopBack() noexcept
        {
            if (tail == nullptr)
            {
                return;
            }
            if (head == tail)
            {
                PopFront();
                return;
            }
            Node* previous = head;
            while (previous->next != tail)
            {
                previous = previous->next;
            }
            DestroyNode(UnlinkAfter(previous));
        }

        /// <summary>头插（.NET AddFirst 别名）。</summary>
        /// <param name="value">元素值。</param>
        void AddFirst(const T& value) { PushFront(value); }

        /// <summary>头插（.NET AddFirst 别名，移动版）。</summary>
        /// <param name="value">元素值。</param>
        void AddFirst(T&& value) { PushFront(std::move(value)); }

        /// <summary>尾插（.NET AddLast 别名）。</summary>
        /// <param name="value">元素值。</param>
        void AddLast(const T& value) { PushBack(value); }

        /// <summary>尾插（.NET AddLast 别名，移动版）。</summary>
        /// <param name="value">元素值。</param>
        void AddLast(T&& value) { PushBack(std::move(value)); }

        /// <summary>尾插（.NET List 风格别名）。</summary>
        /// <param name="value">元素值。</param>
        void Add(const T& value) { PushBack(value); }

        /// <summary>尾插（.NET List 风格别名，移动版）。</summary>
        /// <param name="value">元素值。</param>
        void Add(T&& value) { PushBack(std::move(value)); }

        /// <summary>删除首元素（.NET RemoveFirst 别名）。</summary>
        void RemoveFirst() { PopFront(); }

        /// <summary>删除尾元素（.NET RemoveLast 别名，O(n)）。</summary>
        void RemoveLast() { PopBack(); }

        // --------------------------------------------------------------------
        // 迭代器位置操作（O(1)）
        // --------------------------------------------------------------------
        /// <summary>把元素插到 pos 之后（O(1)，移动版）。</summary>
        /// <param name="pos">前驱位置，不能是 End()。</param>
        /// <param name="value">元素值。</param>
        /// <returns>指向新元素的迭代器。</returns>
        Iterator InsertAfter(ConstIterator pos, T&& value)
        {
            if (pos.current == nullptr)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("InsertAfter 不接受 End 迭代器");
            }
            Node* node = CreateNode(std::move(value));
            if (node == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            LinkAfter(const_cast<Node*>(pos.current), node);
            return Iterator(node);
        }

        /// <summary>把元素插到 pos 之后（O(1)，拷贝版）。</summary>
        /// <param name="pos">前驱位置，不能是 End()。</param>
        /// <param name="value">元素值。</param>
        /// <returns>指向新元素的迭代器。</returns>
        Iterator InsertAfter(ConstIterator pos, const T& value)
        {
            if (pos.current == nullptr)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("InsertAfter 不接受 End 迭代器");
            }
            Node* node = CreateNode(value);
            if (node == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            LinkAfter(const_cast<Node*>(pos.current), node);
            return Iterator(node);
        }

        /// <summary>删除 pos 之后的元素（O(1)）。</summary>
        /// <param name="pos">前驱位置，其之后必须存在元素。</param>
        /// <returns>指向被删元素原后继的迭代器。</returns>
        Iterator EraseAfter(ConstIterator pos)
        {
            if (pos.current == nullptr || pos.current->next == nullptr)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("EraseAfter 需要一个带后继的位置");
            }
            Node* victim = UnlinkAfter(const_cast<Node*>(pos.current));
            Node* following = victim->next;
            DestroyNode(victim);
            return Iterator(following);
        }

        // --------------------------------------------------------------------
        // 下标操作（O(n) 定位）
        // --------------------------------------------------------------------
        /// <summary>在下标 index 处插入（拷贝版）。index == Count() 等价尾插。</summary>
        /// <param name="index">插入位置（0..Count()）。</param>
        /// <param name="value">元素值。</param>
        void Insert(SizeType index, const T& value)
        {
            InsertAt(index, value);
        }

        /// <summary>在下标 index 处插入（移动版）。index == Count() 等价尾插。</summary>
        /// <param name="index">插入位置（0..Count()）。</param>
        /// <param name="value">元素值。</param>
        void Insert(SizeType index, T&& value)
        {
            InsertAt(index, std::move(value));
        }

        /// <summary>从下标 index 起连续插入 count 个元素。</summary>
        /// <param name="index">起始插入位置（0..Count()）。</param>
        /// <param name="values">元素数组。</param>
        /// <param name="count">元素个数。</param>
        void InsertRange(SizeType index, const T* values, SizeType count)
        {
            if (index > elementCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            // 先整体定位到起点前驱，然后沿链尾随插入，避免每次重新走 O(n)
            Node* previous = nullptr;
            if (index > 0)
            {
                previous = NodeAt(index - 1);
            }
            for (SizeType i = 0; i < count; ++i)
            {
                Node* node = CreateNode(values[i]);
                if (node == nullptr)
                {
                    Runtime::ThrowHelpers::ThrowOutOfMemory();
                }
                if (previous == nullptr)
                {
                    node->next = head;
                    head = node;
                    if (tail == nullptr)
                    {
                        tail = node;
                    }
                    ++elementCount;
                }
                else
                {
                    LinkAfter(previous, node);
                }
                previous = node;
            }
        }

        /// <summary>删除下标 index 处的元素。</summary>
        /// <param name="index">元素下标。</param>
        void Erase(SizeType index)
        {
            if (index >= elementCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            if (index == 0)
            {
                PopFront();
                return;
            }
            Node* previous = NodeAt(index - 1);
            DestroyNode(UnlinkAfter(previous));
        }

        /// <summary>删除 [index, index + count) 范围内的元素。</summary>
        /// <param name="index">起始下标。</param>
        /// <param name="count">最多删除的元素个数；超出末尾时自动截断。</param>
        void EraseRange(SizeType index, SizeType count)
        {
            if (index > elementCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            const SizeType available = elementCount - index;
            if (count > available)
            {
                count = available;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                Erase(index);
            }
        }

        /// <summary>删除下标 index 处的元素（.NET 风格别名）。</summary>
        /// <param name="index">元素下标。</param>
        void RemoveAt(SizeType index)
        {
            Erase(index);
        }

        // --------------------------------------------------------------------
        // 值删除 / 去重
        // --------------------------------------------------------------------
        /// <summary>删除所有等于 value 的元素，返回删除个数。</summary>
        /// <param name="value">目标值。</param>
        /// <returns>删除的元素个数。</returns>
        SizeType Remove(const T& value)
        {
            SizeType removed = 0;
            Node* previous = nullptr;
            Node* current = head;
            while (current != nullptr)
            {
                Node* next = current->next;
                if (current->value == value)
                {
                    if (previous == nullptr)
                    {
                        head = next;
                        if (head == nullptr)
                        {
                            tail = nullptr;
                        }
                    }
                    else
                    {
                        previous->next = next;
                        if (current == tail)
                        {
                            tail = previous;
                        }
                    }
                    DestroyNode(current);
                    --elementCount;
                    ++removed;
                }
                else
                {
                    previous = current;
                }
                current = next;
            }
            return removed;
        }

        template <typename Predicate>
        /// <summary>删除满足谓词的元素，返回删除个数。</summary>
        /// <param name="predicate">一元谓词。</param>
        /// <returns>删除的元素个数。</returns>
        SizeType RemoveIf(Predicate predicate)
        {
            SizeType removed = 0;
            Node* previous = nullptr;
            Node* current = head;
            while (current != nullptr)
            {
                Node* next = current->next;
                if (predicate(current->value))
                {
                    if (previous == nullptr)
                    {
                        head = next;
                        if (head == nullptr)
                        {
                            tail = nullptr;
                        }
                    }
                    else
                    {
                        previous->next = next;
                        if (current == tail)
                        {
                            tail = previous;
                        }
                    }
                    DestroyNode(current);
                    --elementCount;
                    ++removed;
                }
                else
                {
                    previous = current;
                }
                current = next;
            }
            return removed;
        }

        /// <summary>删除相邻重复元素（保留每组第一个），返回删除个数。</summary>
        /// <returns>删除的元素个数。</returns>
        SizeType Unique()
        {
            if (elementCount < 2)
            {
                return 0;
            }
            SizeType removed = 0;
            Node* previous = head;
            Node* current = head->next;
            while (current != nullptr)
            {
                Node* next = current->next;
                if (previous->value == current->value)
                {
                    previous->next = next;
                    if (current == tail)
                    {
                        tail = previous;
                    }
                    DestroyNode(current);
                    --elementCount;
                    ++removed;
                }
                else
                {
                    previous = current;
                }
                current = next;
            }
            return removed;
        }

        // --------------------------------------------------------------------
        // 重排
        // --------------------------------------------------------------------
        /// <summary>原地反转（O(n)，指针反向）。</summary>
        void Reverse() noexcept
        {
            Node* previous = nullptr;
            Node* current = head;
            tail = head;
            while (current != nullptr)
            {
                Node* next = current->next;
                current->next = previous;
                previous = current;
                current = next;
            }
            head = previous;
        }

        template <typename Compare>
        /// <summary>稳定排序（自底向上归并，O(n log n)，不递归）。</summary>
        /// <param name="compare">严格弱序比较器。</param>
        void Sort(Compare compare)
        {
            if (elementCount < 2)
            {
                return;
            }

            List<Node*> nodes;
            List<Node*> buffer;
            nodes.Reserve(elementCount);
            buffer.Resize(elementCount);

            for (Node* node = head; node != nullptr; node = node->next)
            {
                nodes.PushBack(node);
            }

            SizeType total = nodes.Count();
            for (SizeType width = 1; width < total; width <<= 1)
            {
                for (SizeType left = 0; left < total; left += width * 2)
                {
                    SizeType middle = ASL::Math::Min(left + width, total);
                    SizeType right = ASL::Math::Min(left + width * 2, total);
                    SizeType i = left;
                    SizeType j = middle;
                    SizeType k = left;

                    while (i < middle && j < right)
                    {
                        // 稳定性关键：只有"后者严格更小"时才先取后者
                        if (compare(nodes[j]->value, nodes[i]->value))
                        {
                            buffer[k++] = nodes[j++];
                        }
                        else
                        {
                            buffer[k++] = nodes[i++];
                        }
                    }
                    while (i < middle)
                    {
                        buffer[k++] = nodes[i++];
                    }
                    while (j < right)
                    {
                        buffer[k++] = nodes[j++];
                    }
                    for (SizeType t = left; t < right; ++t)
                    {
                        nodes[t] = buffer[t];
                    }
                }
            }

            // 按排序结果重新链接（单链表只需要 next）
            for (SizeType i = 0; i < total; ++i)
            {
                nodes[i]->next = (i + 1 == total) ? nullptr : nodes[i + 1];
            }
            head = nodes[0];
            tail = nodes[total - 1];
        }

        /// <summary>稳定排序（默认小于比较）。</summary>
        void Sort()
        {
            Sort(ASL::Less<T>());
        }

        template <typename Compare>
        /// <summary>把 other 按序并入本链表（节点直接搬移，other 变空）。</summary>
        /// <param name="other">源链表；两链表都必须已按 compare 有序。</param>
        /// <param name="compare">严格弱序比较器。</param>
        void Merge(ForwardLinkedList& other, Compare compare)
        {
            if (this == &other || other.head == nullptr)
            {
                return;
            }
            Node* first = nullptr;
            Node* last = nullptr;
            Node* a = head;
            Node* b = other.head;

            while (a != nullptr && b != nullptr)
            {
                // 稳定性：相等时优先保留本链表元素
                if (compare(b->value, a->value))
                {
                    if (first == nullptr)
                    {
                        first = b;
                    }
                    else
                    {
                        last->next = b;
                    }
                    last = b;
                    b = b->next;
                }
                else
                {
                    if (first == nullptr)
                    {
                        first = a;
                    }
                    else
                    {
                        last->next = a;
                    }
                    last = a;
                    a = a->next;
                }
            }
            while (b != nullptr)
            {
                if (first == nullptr)
                {
                    first = b;
                }
                else
                {
                    last->next = b;
                }
                last = b;
                b = b->next;
            }
            while (a != nullptr)
            {
                last->next = a;
                last = a;
                a = a->next;
            }

            head = first;
            tail = last;
            last->next = nullptr;
            elementCount += other.elementCount;
            other.head = nullptr;
            other.tail = nullptr;
            other.elementCount = 0;
        }

        /// <summary>把 other 按序并入本链表（默认小于比较）。</summary>
        /// <param name="other">源链表。</param>
        void Merge(ForwardLinkedList& other)
        {
            Merge(other, ASL::Less<T>());
        }

        /// <summary>把 other 的全部节点搬到 pos 之后（O(1)，other 变空）。</summary>
        /// <param name="pos">前驱位置，不能是 End()。</param>
        /// <param name="other">源链表；不能是自身。</param>
        void SpliceAfter(ConstIterator pos, ForwardLinkedList& other)
        {
            if (this == &other || other.head == nullptr)
            {
                return;
            }
            if (pos.current == nullptr)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("SpliceAfter 不接受 End 迭代器");
            }
            LinkRangeAfter(const_cast<Node*>(pos.current), other.head, other.tail, other.elementCount);
            other.head = nullptr;
            other.tail = nullptr;
            other.elementCount = 0;
        }

        // --------------------------------------------------------------------
        // 清空 / 交换
        // --------------------------------------------------------------------
        /// <summary>清空并释放所有节点。</summary>
        void Clear() noexcept
        {
            Node* current = head;
            while (current != nullptr)
            {
                Node* next = current->next;
                DestroyNode(current);
                current = next;
            }
            head = nullptr;
            tail = nullptr;
            elementCount = 0;
        }

        /// <summary>与 another 交换内部状态（O(1)）。</summary>
        /// <param name="other">目标链表。</param>
        void Swap(ForwardLinkedList& other) noexcept
        {
            Node* tempHead = head;
            head = other.head;
            other.head = tempHead;

            Node* tempTail = tail;
            tail = other.tail;
            other.tail = tempTail;

            SizeType tempCount = elementCount;
            elementCount = other.elementCount;
            other.elementCount = tempCount;
        }

        // --------------------------------------------------------------------
        // 迭代器
        // --------------------------------------------------------------------
        /// <summary>首迭代器。</summary>
        /// <returns>指向首元素的迭代器。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            return Iterator(head);
        }

        /// <summary>首迭代器（只读）。</summary>
        /// <returns>指向首元素的常量迭代器。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            return ConstIterator(head);
        }

        /// <summary>首迭代器（只读，显式版本）。</summary>
        /// <returns>指向首元素的常量迭代器。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept
        {
            return ConstIterator(head);
        }

        /// <summary>尾后迭代器。</summary>
        /// <returns>End 哨兵。</returns>
        [[nodiscard]] Iterator End() noexcept
        {
            return Iterator(nullptr);
        }

        /// <summary>尾后迭代器（只读）。</summary>
        /// <returns>End 哨兵。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return ConstIterator(nullptr);
        }

        /// <summary>尾后迭代器（只读，显式版本）。</summary>
        /// <returns>End 哨兵。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return ConstIterator(nullptr);
        }
    };
}
