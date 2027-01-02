#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Collections/LinkedList.h
//  LinkedList<T, Allocator> —— 双向链表
//
//  何时使用：
//    * 需要在中间频繁插入 / 删除，且已持有迭代器（O(1)）
//    * 要求元素地址永久稳定（List / Deque 都会因扩容而搬移元素）
//    * 需要在容器间 O(1) 拼接（Splice）
//
//  实现要点：
//    * 节点按需分配，节点分配器由 Allocator 重绑定得到
//    * Sort 使用自底向上归并排序（O(n log n)，稳定，且不递归）
//    * 迭代器保存所属容器指针，因此 --End() 能得到尾元素
// ============================================================================

#include "../Core/Math.h"
#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Core/Utility.h"
#include "../Core/Hash.h"   // Less / Greater 谓词
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"
#include "SpecializedContainers.h"
#include "List.h"

#include <initializer_list>
#include <iterator>
#include <utility>

namespace ASL::Collections
{
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>LinkedList</c>：职责与用法见下列公开成员。</summary>
    class LinkedList
    {
    private:
        /// <summary>类型 <c>Node</c>：职责与用法见下列公开成员。</summary>
        struct Node
        {
            /// <summary>前驱节点指针；头节点为 nullptr。</summary>
            Node* previous;
            /// <summary>后继节点指针；尾节点为 nullptr。</summary>
            Node* next;
            /// <summary>就地构造的元素本体，节点一旦分配其地址不再变化。</summary>
            T value;

            template <typename... Args>
            /// <summary>
            /// 用给定参数就地构造元素，并把链接指针置空（挂链由 <c>LinkBefore</c> 负责）。
            /// </summary>
            /// <param name="args">转发给 <c>T</c> 构造函数的参数包，可为空（值初始化）。</param>
            explicit Node(Args&&... args)
                : previous(nullptr)
                , next(nullptr)
                , value(std::forward<Args>(args)...)
            {}
        };

        /// <summary>别名 <c>NodeAllocator</c>：等价于声明中的目标类型。</summary>
        using NodeAllocator = ASL::Memory::RebindAllocator<Allocator, Node>;
        /// <summary>别名 <c>NodeTraits</c>：等价于声明中的目标类型。</summary>
        using NodeTraits = ASL::Memory::AllocatorTraits<NodeAllocator>;

        /// <summary>头节点指针；空链表时为 nullptr。</summary>
        Node* head;
        /// <summary>尾节点指针；空链表时为 nullptr。用于 O(1) 的尾部插入与 <c>Back()</c>。</summary>
        Node* tail;
        /// <summary>元素个数，随挂链/摘链同步增减；<c>Count()</c> 直接返回它，不做遍历。</summary>
        SizeType elementCount;

        /// <summary>
        /// 分配一个节点并以左值拷贝构造元素。
        /// </summary>
        /// <param name="value">被拷贝的元素。</param>
        /// <returns>新节点指针；分配失败时返回 nullptr。</returns>
        /// <remarks>
        /// 返回值可能为 nullptr，而 <c>PushBack</c> / <c>PushFront</c> / <c>Insert</c> 都直接把结果交给
        /// <c>LinkBefore</c>，不检查分配失败——内存耗尽时表现为空指针解引用而非抛异常。
        /// 分配器本身若抛 <c>std::bad_alloc</c>，异常会原样向外传播。
        /// </remarks>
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

        /// <summary>
        /// 分配一个节点并以右值移动构造元素，避免插入临时对象时的多余拷贝。
        /// </summary>
        /// <param name="value">被移动的元素，调用后处于有效但未指定的状态。</param>
        /// <returns>新节点指针；分配失败时返回 nullptr。</returns>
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

        /// <summary>析构元素并归还节点内存，是摘链之后必须执行的一步。</summary>
        /// <param name="node">待销毁的节点；不得为 nullptr，也不得仍处于链中。</param>
        /// <remarks>只释放节点，不调整 <c>head</c> / <c>tail</c> / <c>elementCount</c>，因此调用前必须先 <c>Unlink</c>。</remarks>
        void DestroyNode(Node* node) noexcept
        {
            NodeTraits::Destroy(node);
            NodeTraits::Deallocate(node, 1);
        }

        /// <summary>把 node 挂到 posNode 之前</summary>
        /// <param name="posNode">插入位置的后继节点；传 nullptr 表示追加到尾部（也用于空链表）。</param>
        /// <param name="node">已构造好、尚未入链的节点。</param>
        /// <remarks>
        /// 只改指针、不分配内存，复杂度 O(1)；同时更新 <c>head</c> / <c>tail</c> 与元素计数，
        /// 因此空链表插入与首尾插入都不需要特判。
        /// </remarks>
        void LinkBefore(Node* posNode, Node* node) noexcept
        {
            node->next = posNode;
            node->previous = posNode == nullptr ? tail : posNode->previous;

            if (posNode == nullptr)
            {
                if (tail != nullptr)
                {
                    tail->next = node;
                }
                tail = node;
                if (head == nullptr)
                {
                    head = node;
                }
            }
            else
            {
                if (posNode->previous != nullptr)
                {
                    posNode->previous->next = node;
                }
                else
                {
                    head = node;
                }
                posNode->previous = node;
            }
            ++elementCount;
        }

        /// <summary>把节点从链上摘下（只改链接与计数，不析构元素）。</summary>
        /// <param name="node">要摘除的节点；必须确实在链中，否则会破坏计数与相邻节点的指针。</param>
        /// <remarks>复杂度 O(1)。摘链后节点仍持有元素，需再调用 <c>DestroyNode</c> 才不泄漏。</remarks>
        void Unlink(Node* node) noexcept
        {
            if (node->previous != nullptr)
            {
                node->previous->next = node->next;
            }
            else
            {
                head = node->next;
            }

            if (node->next != nullptr)
            {
                node->next->previous = node->previous;
            }
            else
            {
                tail = node->previous;
            }
            --elementCount;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType      = T;
        /// <summary>别名 <c>AllocatorType</c>：等价于声明中的目标类型。</summary>
        using AllocatorType  = Allocator;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType       = ASL::SizeType;
        /// <summary>别名 <c>Reference</c>：等价于声明中的目标类型。</summary>
        using Reference      = T&;
        /// <summary>别名 <c>ConstReference</c>：等价于声明中的目标类型。</summary>
        using ConstReference = const T&;

        // --------------------------------------------------------------------
        // 迭代器（双向）
        // --------------------------------------------------------------------
        template <bool IsConst>
        /// <summary>类型 <c>ListIterator</c>：职责与用法见下列公开成员。</summary>
        class ListIterator
        {
        public:
            /// <summary>别名 <c>iterator_category</c>：等价于声明中的目标类型。</summary>
            using iterator_category = std::bidirectional_iterator_tag;
            /// <summary>别名 <c>value_type</c>：等价于声明中的目标类型。</summary>
            using value_type        = T;
            /// <summary>别名 <c>difference_type</c>：等价于声明中的目标类型。</summary>
            using difference_type   = Pointer;
            /// <summary>别名 <c>pointer</c>：等价于声明中的目标类型。</summary>
            using pointer           = typename std::conditional_t<IsConst, const T*, T*>;
            /// <summary>别名 <c>reference</c>：等价于声明中的目标类型。</summary>
            using reference         = typename std::conditional_t<IsConst, const T&, T&>;

        private:
            friend class LinkedList;

            template <bool>
            friend class ListIterator;

            /// <summary>别名 <c>NodePointer</c>：等价于声明中的目标类型。</summary>
            using NodePointer = typename std::conditional_t<IsConst, const Node*, Node*>;

            /// <summary>当前指向的节点；等于 <c>End()</c> 时为 nullptr（越尾哨兵）。</summary>
            NodePointer current;
            NodePointer tailNode;   // 用于实现 --End()

            /// <summary>
            /// 由容器内部构造迭代器，同时带上尾节点以便 <c>--End()</c> 能回到最后一个元素。
            /// </summary>
            /// <param name="node">初始指向的节点，<c>End()</c> 传 nullptr。</param>
            /// <param name="lastNode">所属容器的尾节点，用于越尾回退；空容器为 nullptr。</param>
            ListIterator(NodePointer node, NodePointer lastNode) noexcept
                : current(node)
                , tailNode(lastNode)
            {}

        public:
            /// <summary>
            /// 构造一个"单态"迭代器，不关联任何容器，只能与其他单态迭代器比较或在赋值后被覆盖。
            /// </summary>
            /// <remarks>解引用或自增单态迭代器是未定义行为；容器接口返回的迭代器都带有效容器信息。</remarks>
            ListIterator() noexcept
                : current(nullptr)
                , tailNode(nullptr)
            {}

            template <bool OtherConst>
                /// <summary>由 <c>Iterator</c> 到 <c>ConstIterator</c> 的单向转换构造（仅当 <c>IsConst</c> 为 true 时可用）。</summary>
                /// <param name="OtherConst">源迭代器的常量性；反向转换（const → 非 const）不被允许。</param>
                requires (IsConst && !OtherConst)
            /// <summary>
            /// 复制 <paramref name="other"/> 指向的位置与尾节点，使 const 迭代器与源迭代器指向同一元素。
            /// </summary>
            /// <param name="other">源迭代器；必须指向同一容器（此处不做校验，混用不同容器的迭代器是未定义行为）。</param>
            /// <remarks>两个迭代器共享同一个"尾节点"提示，因此对 <c>End()</c> 的 const 转换仍然支持 <c>--</c> 回退。</remarks>
            ListIterator(const ListIterator<OtherConst>& other) noexcept
                : current(other.current)
                , tailNode(other.tailNode)
            {}

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] reference operator*() const noexcept
            {
                return current->value;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] pointer operator->() const noexcept
            {
                return &(current->value);
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            ListIterator& operator++() noexcept
            {
                current = current->next;
                return *this;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="int">输入参数 <c>int</c>。</param>
            /// <returns>操作结果。</returns>
            ListIterator operator++(int) noexcept
            {
                ListIterator temp = *this;
                current = current->next;
                return temp;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            ListIterator& operator--() noexcept
            {
                // End() 的 current 为 nullptr，此时回退到尾节点
                current = (current == nullptr) ? tailNode : current->previous;
                return *this;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="int">输入参数 <c>int</c>。</param>
            /// <returns>操作结果。</returns>
            ListIterator operator--(int) noexcept
            {
                ListIterator temp = *this;
                --(*this);
                return temp;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator==(const ListIterator& other) const noexcept
            {
                return current == other.current;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator!=(const ListIterator& other) const noexcept
            {
                return current != other.current;
            }
        };

        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator = ListIterator<false>;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = ListIterator<true>;
        /// <summary>别名 <c>ReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ReverseIterator = std::reverse_iterator<Iterator>;
        /// <summary>别名 <c>ConstReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ConstReverseIterator = std::reverse_iterator<ConstIterator>;

        // --------------------------------------------------------------------
        // 构造 / 析构
        // --------------------------------------------------------------------
        /// <summary>
        /// 构造空链表：头尾指针均为 nullptr，计数为 0，不分配任何节点。
        /// </summary>
        LinkedList() noexcept
            : head(nullptr)
            , tail(nullptr)
            , elementCount(0)
        {}

        /// <summary>
        /// 用初始化列表构造，元素按列表顺序依次追加，因此首元素即 <c>Front()</c>。
        /// </summary>
        /// <param name="init">元素列表；每个元素被拷贝一次，空列表得到空链表。</param>
        /// <remarks>元素按顺序 <c>PushBack</c>，若中途分配失败不会回滚已插入的部分。</remarks>
        LinkedList(std::initializer_list<T> init)
            : head(nullptr)
            , tail(nullptr)
            , elementCount(0)
        {
            for (const T& value : init)
            {
                PushBack(value);
            }
        }

        /// <summary>
        /// 构造含 <paramref name="count"/> 个相同元素的链表，等价于循环 <c>PushBack(value)</c>。
        /// </summary>
        /// <param name="count">元素个数，为 0 时得到空链表。</param>
        /// <param name="value">被拷贝到每个节点的元素；默认取 <c>T()</c>，因此 <c>T</c> 需可默认构造。</param>
        /// <remarks>显式构造：<c>LinkedList&lt;int&gt; list = 5;</c> 这种写法会被拒绝，需写成 <c>LinkedList&lt;int&gt; list(5);</c>。</remarks>
        explicit LinkedList(SizeType count, const T& value = T())
            : head(nullptr)
            , tail(nullptr)
            , elementCount(0)
        {
            for (SizeType i = 0; i < count; ++i)
            {
                PushBack(value);
            }
        }

        /// <summary>
        /// 深拷贝构造：按顺序复制 <paramref name="other"/> 的每个元素，节点全部重新分配。
        /// </summary>
        /// <param name="other">源链表；元素按值拷贝，因此 <c>T</c> 必须可拷贝构造。</param>
        /// <remarks>新链表与原链表不共享任何节点，元素地址也不同；迭代器不能跨容器使用。</remarks>
        LinkedList(const LinkedList& other)
            : head(nullptr)
            , tail(nullptr)
            , elementCount(0)
        {
            for (const T& value : other)
            {
                PushBack(value);
            }
        }

        /// <summary>
        /// 移动构造：直接接管 <paramref name="other"/> 的头尾指针与元素个数，O(1) 且不搬动任何节点。
        /// </summary>
        /// <param name="other">被移动的链表，构造后变为空链表（可继续使用）。</param>
        /// <remarks>元素地址保持不变，因此移动前取得的元素指针/引用仍然有效。</remarks>
        LinkedList(LinkedList&& other) noexcept
            : head(other.head)
            , tail(other.tail)
            , elementCount(other.elementCount)
        {
            other.head = nullptr;
            other.tail = nullptr;
            other.elementCount = 0;
        }

        /// <summary>
        /// 析构：逐个销毁全部节点，复杂度 O(n)；元素析构函数抛出的异常会终止析构过程。
        /// </summary>
        ~LinkedList()
        {
            Clear();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        LinkedList& operator=(const LinkedList& other)
        {
            if (this != &other)
            {
                Clear();
                for (const T& value : other)
                {
                    PushBack(value);
                }
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        LinkedList& operator=(LinkedList&& other) noexcept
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

        // --------------------------------------------------------------------
        // 元素访问
        // --------------------------------------------------------------------
        /// <summary>取得首元素的可写引用，用于就地修改第一个元素而不必先构造迭代器。</summary>
        /// <returns>头节点元素的引用。</returns>
        /// <remarks>空链表上调用是未定义行为（直接解引用空指针）；请先确认 <c>Count() &gt; 0</c> 或改用 <c>Begin()</c>。</remarks>
        [[nodiscard]] Reference Front()
        {
            return head->value;
        }

        /// <summary>取得首元素的只读引用，适用于只读遍历的常量场景。</summary>
        /// <returns>头节点元素的常量引用。</returns>
        /// <remarks>空链表上调用是未定义行为。</remarks>
        [[nodiscard]] ConstReference Front() const
        {
            return head->value;
        }

        /// <summary>取得尾元素的可写引用；链表只维护头尾指针，因此访问尾部同样是 O(1)。</summary>
        /// <returns>尾节点元素的引用。</returns>
        /// <remarks>空链表上调用是未定义行为。</remarks>
        [[nodiscard]] Reference Back()
        {
            return tail->value;
        }

        /// <summary>取得尾元素的只读引用。</summary>
        /// <returns>尾节点元素的常量引用。</returns>
        /// <remarks>空链表上调用是未定义行为。</remarks>
        [[nodiscard]] ConstReference Back() const
        {
            return tail->value;
        }

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------
        /// <summary>
        /// 在尾部追加一个元素的拷贝，是构造链表最常用的入口。
        /// </summary>
        /// <param name="value">被拷贝的元素。</param>
        /// <remarks>复杂度 O(1)（有尾指针）；每次追加都分配一个新节点，不检查分配失败。</remarks>
        void PushBack(const T& value)
        {
            LinkBefore(nullptr, CreateNode(value));
        }

        /// <summary>在尾部追加一个元素，内容通过移动构造转移，避免拷贝开销。</summary>
        /// <param name="value">被移动的元素，调用后处于有效但未指定的状态。</param>
        /// <remarks>复杂度 O(1)。</remarks>
        void PushBack(T&& value)
        {
            LinkBefore(nullptr, CreateNode(std::move(value)));
        }

        /// <summary>在头部插入一个元素的拷贝，常用于构造逆序结果或实现栈式插入。</summary>
        /// <param name="value">被拷贝的元素。</param>
        /// <remarks>复杂度 O(1)；已有元素的地址不受影响（链表不会整体搬移）。</remarks>
        void PushFront(const T& value)
        {
            LinkBefore(head, CreateNode(value));
        }

        /// <summary>在头部插入一个元素，内容通过移动构造转移。</summary>
        /// <param name="value">被移动的元素。</param>
        /// <remarks>复杂度 O(1)。</remarks>
        void PushFront(T&& value)
        {
            LinkBefore(head, CreateNode(std::move(value)));
        }

        template <typename... Args>
        /// <summary>
        /// 在尾部就地构造元素，省去"先构造临时对象再拷贝/移动"的一步，
        /// 适合元素类型构造成本高或不可拷贝的场景。
        /// </summary>
        /// <param name="args">转发给 <c>T</c> 构造函数的参数包。</param>
        /// <returns>新元素的引用，可直接链式赋值；在链表被修改或销毁前有效。</returns>
        /// <remarks>与 <c>PushBack</c> 不同，这里不检查分配结果：分配失败会直接解引用空指针。</remarks>
        Reference EmplaceBack(Args&&... args)
        {
            Node* node = NodeTraits::Allocate(1);
            NodeTraits::Construct(node, std::forward<Args>(args)...);
            LinkBefore(nullptr, node);
            return node->value;
        }

        template <typename... Args>
        /// <summary>在头部就地构造元素，语义与 <c>EmplaceBack</c> 相同，只是插入位置在首端。</summary>
        /// <param name="args">转发给 <c>T</c> 构造函数的参数包。</param>
        /// <returns>新元素的引用。</returns>
        Reference EmplaceFront(Args&&... args)
        {
            Node* node = NodeTraits::Allocate(1);
            NodeTraits::Construct(node, std::forward<Args>(args)...);
            LinkBefore(head, node);
            return node->value;
        }

        /// <summary>
        /// 删除尾部元素。与 <c>std::list::pop_back</c> 不同，空链表时是空操作而不是未定义行为。
        /// </summary>
        /// <remarks>
        /// <c>noexcept</c>：若元素析构函数抛异常会直接 <c>std::terminate</c>；
        /// 指向被删元素的迭代器与引用立即失效。
        /// </remarks>
        void PopBack() noexcept
        {
            if (tail != nullptr)
            {
                Node* node = tail;
                Unlink(node);
                DestroyNode(node);
            }
        }

        /// <summary>删除头部元素；空链表时是空操作，便于写成"边弹边判空"的循环。</summary>
        /// <remarks><c>noexcept</c> 语义与 <c>PopBack</c> 相同；指向被删元素的迭代器立即失效。</remarks>
        void PopFront() noexcept
        {
            if (head != nullptr)
            {
                Node* node = head;
                Unlink(node);
                DestroyNode(node);
            }
        }

        /// <summary>在 pos 之前插入，返回指向新元素的迭代器</summary>
        /// <param name="pos">插入位置；传 <c>End()</c> 表示追加到尾部，因此在空链表上也能正常插入。</param>
        /// <param name="value">被拷贝的元素。</param>
        /// <returns>指向新元素的迭代器，可继续用于 <c>Erase</c> 或前后移动。</returns>
        /// <remarks>
        /// 复杂度 O(1)：链表不需要像 <c>std::vector</c> 那样搬移后续元素，
        /// 且已有元素的地址与迭代器都不受影响。
        /// </remarks>
        Iterator Insert(ConstIterator pos, const T& value)
        {
            Node* posNode = const_cast<Node*>(pos.current);
            Node* node = CreateNode(value);
            LinkBefore(posNode, node);
            return Iterator(node, tail);
        }

        /// <summary>右值重载：元素被移动进节点</summary>
        /// <param name="pos">插入位置；传 <c>End()</c> 表示追加到尾部。</param>
        /// <param name="value">被移动的元素，调用后处于有效但未指定的状态。</param>
        /// <returns>指向新元素的迭代器。</returns>
        Iterator Insert(ConstIterator pos, T&& value)
        {
            Node* posNode = const_cast<Node*>(pos.current);
            Node* node = CreateNode(std::move(value));
            LinkBefore(posNode, node);
            return Iterator(node, tail);
        }

        // ----------------------------------------------------------------
        //  .NET LinkedList<T> 对齐层
        // ----------------------------------------------------------------
        /// <summary>对应 <c>LinkedList&lt;T&gt;.AddFirst</c>：在头部插入元素的拷贝。</summary>
        /// <param name="value">被拷贝的元素。</param>
        /// <remarks>与 <c>PushFront</c> 完全等价，提供 .NET 命名只是为了便于移植。</remarks>
        void AddFirst(const T& value) { PushFront(value); }
        /// <summary>对应 <c>LinkedList&lt;T&gt;.AddFirst</c> 的移动版本。</summary>
        /// <param name="value">被移动的元素。</param>
        void AddFirst(T&& value) { PushFront(std::move(value)); }
        /// <summary>对应 <c>LinkedList&lt;T&gt;.AddLast</c>：在尾部追加元素的拷贝，等价于 <c>PushBack</c>。</summary>
        /// <param name="value">被拷贝的元素。</param>
        void AddLast(const T& value) { PushBack(value); }
        /// <summary>对应 <c>LinkedList&lt;T&gt;.AddLast</c> 的移动版本。</summary>
        /// <param name="value">被移动的元素。</param>
        void AddLast(T&& value) { PushBack(std::move(value)); }

        /// <summary>对应 LinkedList.RemoveFirst：空链表时抛异常</summary>
        /// <exception cref="std::out_of_range">链表为空。</exception>
        /// <remarks>与 <c>PopFront</c> 的区别就在这里：.NET 语义下空链表是错误，而不是静默忽略。</remarks>
        void RemoveFirst()
        {
            if (head == nullptr)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("LinkedList: the list is empty");
            }
            Erase(Begin());
        }

        /// <summary>对应 LinkedList.RemoveLast：空链表时抛异常</summary>
        /// <exception cref="std::out_of_range">链表为空。</exception>
        /// <remarks>只摘尾节点并销毁，不经过迭代器，因此比 <c>Erase(--End())</c> 少一次间接寻址。</remarks>
        void RemoveLast()
        {
            if (tail == nullptr)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("LinkedList: the list is empty");
            }
            Node* node = tail;
            Unlink(node);
            DestroyNode(node);
        }

        /// <summary>对应 <c>LinkedList&lt;T&gt;.AddBefore</c>：在 <paramref name="pos"/> 之前插入，定位点为迭代器而非元素值</summary>
        /// <param name="pos">插入位置的后继；传 <c>End()</c> 等同于追加到尾部。</param>
        /// <param name="value">被拷贝的元素。</param>
        /// <returns>指向新元素的迭代器。</returns>
        /// <remarks>内部即 <c>Insert</c>；<paramref name="pos"/> 必须属于本链表。</remarks>
        Iterator AddBefore(ConstIterator pos, const T& value) { return Insert(pos, value); }
        /// <summary>对应 <c>LinkedList&lt;T&gt;.AddBefore</c> 的移动版本。</summary>
        /// <param name="pos">插入位置的后继；传 <c>End()</c> 等同于追加到尾部。</param>
        /// <param name="value">被移动的元素。</param>
        /// <returns>指向新元素的迭代器。</returns>
        Iterator AddBefore(ConstIterator pos, T&& value) { return Insert(pos, std::move(value)); }
        /// <summary>
        /// 对应 <c>LinkedList&lt;T&gt;.AddAfter</c>：在 <paramref name="pos"/> 之后插入。
        /// </summary>
        /// <param name="pos">插入位置的前驱；<b>不能是 <c>End()</c></b>（否则会先自增空指针）。</param>
        /// <param name="value">被拷贝的元素。</param>
        /// <returns>指向新元素的迭代器。</returns>
        /// <remarks>实现为"先自增到后继再插入"，因此 <paramref name="pos"/> 是尾元素时等价于 <c>PushBack</c>。</remarks>
        Iterator AddAfter(ConstIterator pos, const T& value)
        {
            ConstIterator next = pos;
            ++next;
            return Insert(next, value);
        }
        /// <summary>对应 <c>LinkedList&lt;T&gt;.AddAfter</c> 的移动版本。</summary>
        /// <param name="pos">插入位置的前驱；不能是 <c>End()</c>。</param>
        /// <param name="value">被移动的元素。</param>
        /// <returns>指向新元素的迭代器。</returns>
        Iterator AddAfter(ConstIterator pos, T&& value)
        {
            ConstIterator next = pos;
            ++next;
            return Insert(next, std::move(value));
        }

        /// <summary>删除 pos 处元素，返回后继</summary>
        /// <param name="pos">要删除的位置；必须可解引用，即不能是 <c>End()</c>，且必须属于本链表。</param>
        /// <returns>指向被删元素之后那个元素的迭代器；删除尾元素时返回 <c>End()</c>，可安全用于循环遍历。</returns>
        /// <remarks>只使被删元素的迭代器/引用失效，其他元素不受影响；复杂度 O(1)。</remarks>
        Iterator Erase(ConstIterator pos)
        {
            Node* node = const_cast<Node*>(pos.current);
            Node* next = node->next;
            Unlink(node);
            DestroyNode(node);
            return Iterator(next, tail);
        }

        /// <summary>删除所有等于 value 的元素，返回删除个数</summary>
        /// <param name="value">比较目标；用 <c>operator==</c> 逐元素比较，因此 <c>T</c> 必须支持相等比较。</param>
        /// <returns>实际删除的元素个数；没有匹配时返回 0，链表保持不变。</returns>
        /// <remarks>
        /// 一次遍历完成，复杂度 O(n)（<c>std::list::remove</c> 同样是线性，但这里不做迭代器版本）；
        /// 所有匹配项都会被删除，而不是只删第一个。
        /// </remarks>
        SizeType Remove(const T& value)
        {
            SizeType removed = 0;
            Node* current = head;
            while (current != nullptr)
            {
                Node* next = current->next;
                if (current->value == value)
                {
                    Unlink(current);
                    DestroyNode(current);
                    ++removed;
                }
                current = next;
            }
            return removed;
        }

        template <typename Predicate>
        /// <summary>删除满足谓词的元素，返回删除个数</summary>
        /// <param name="predicate">判定函数，签名为 <c>bool(const T&amp;)</c>；返回 true 的元素被删除。</param>
        /// <returns>实际删除的元素个数。</returns>
        /// <remarks>
        /// 实现为"先记住后继再删当前"，因此谓词内部不能依赖已被删除的节点；
        /// 谓词抛异常时已删除的部分不会回滚。复杂度 O(n)。
        /// </remarks>
        SizeType RemoveIf(Predicate predicate)
        {
            SizeType removed = 0;
            Node* current = head;
            while (current != nullptr)
            {
                Node* next = current->next;
                if (predicate(current->value))
                {
                    Unlink(current);
                    DestroyNode(current);
                    ++removed;
                }
                current = next;
            }
            return removed;
        }

        /// <summary>删除相邻重复元素，返回删除个数</summary>
        /// <returns>删除的元素个数；元素数量少于 2 时直接返回 0。</returns>
        /// <remarks>
        /// 只比较相邻元素（等价于 <c>std::list::unique</c> 的无谓词版本），
        /// 因此不相邻的重复项不会被删除——需要全局去重时先 <c>Sort()</c> 再调用。
        /// 复杂度 O(n)，比较用 <c>operator==</c>。
        /// </remarks>
        SizeType Unique()
        {
            if (elementCount < 2)
            {
                return 0;
            }
            SizeType removed = 0;
            Node* current = head->next;
            while (current != nullptr)
            {
                Node* next = current->next;
                if (current->previous->value == current->value)
                {
                    Unlink(current);
                    DestroyNode(current);
                    ++removed;
                }
                current = next;
            }
            return removed;
        }

        /// <summary>原地反转</summary>
        /// <remarks>
        /// 逐个交换节点的 <c>next</c> / <c>previous</c> 后互换头尾指针：O(n) 时间、O(1) 额外空间，
        /// 不分配也不搬移元素，因此元素地址与已有迭代器仍然有效（只是遍历顺序反了）。
        /// </remarks>
        void Reverse() noexcept
        {
            Node* current = head;
            while (current != nullptr)
            {
                Node* temp = current->next;
                current->next = current->previous;
                current->previous = temp;
                current = temp;
            }
            Node* temp = head;
            head = tail;
            tail = temp;
        }

        /// <summary>把 other 的所有元素拼接到 pos 之前（O(1)，不涉及元素拷贝）</summary>
        /// <param name="pos">拼接位置的后继；传 <c>End()</c> 表示把 other 接在尾部。</param>
        /// <param name="other">被搬空的链表；成功后变为空链表，其节点整体转入本链表。不得是本对象自身。</param>
        /// <remarks>
        /// 只改指针，与元素个数无关，因此是常数时间；
        /// other 中元素的地址与迭代器保持有效，但它们此后属于本链表，不能再用 other 的接口操作。
        /// </remarks>
        void Splice(ConstIterator pos, LinkedList& other)
        {
            if (other.head == nullptr)
            {
                return;
            }

            Node* first = other.head;
            Node* last = other.tail;
            SizeType count = other.elementCount;

            other.head = nullptr;
            other.tail = nullptr;
            other.elementCount = 0;

            Node* posNode = const_cast<Node*>(pos.current);
            if (posNode == nullptr)
            {
                // 拼到末尾
                if (tail != nullptr)
                {
                    tail->next = first;
                    first->previous = tail;
                }
                else
                {
                    head = first;
                }
                tail = last;
            }
            else
            {
                last->next = posNode;
                if (posNode->previous != nullptr)
                {
                    posNode->previous->next = first;
                    first->previous = posNode->previous;
                }
                else
                {
                    head = first;
                }
                posNode->previous = last;
            }
            elementCount += count;
        }

        template <typename Compare>
        /// <summary>归并另一个已排序链表（both must be sorted by the same comparator）</summary>
        /// <param name="other">已按同一比较器升序排列的链表；合并后变为空链表。与 <c>this</c> 相同则直接返回。</param>
        /// <param name="compare">严格弱序比较器，签名为 <c>bool(const T&amp;, const T&amp;)</c>；返回 true 表示第一个参数应排在前面。</param>
        /// <remarks>
        /// 1. 复杂度 O(n + m)，只重连指针、不分配节点、不拷贝元素；
        /// 2. 只有 <c>compare(a, b)</c> 为真时才取 other 的元素，相等元素优先保留本链表的，因此合并是稳定的；
        /// 3. 前提是两条链都已按同一规则排好序，否则结果无序。
        /// </remarks>
        void Merge(LinkedList& other, Compare compare)
        {
            if (this == &other || other.head == nullptr)
            {
                return;
            }

            Node* first1 = head;
            Node* first2 = other.head;
            head = nullptr;
            tail = nullptr;
            elementCount = 0;

            while (first1 != nullptr && first2 != nullptr)
            {
                Node* picked;
                if (compare(first2->value, first1->value))
                {
                    picked = first2;
                    first2 = first2->next;
                }
                else
                {
                    picked = first1;
                    first1 = first1->next;
                }
                picked->previous = tail;
                if (tail != nullptr)
                {
                    tail->next = picked;
                }
                else
                {
                    head = picked;
                }
                tail = picked;
                ++elementCount;
            }

            Node* rest = (first1 != nullptr) ? first1 : first2;
            while (rest != nullptr)
            {
                Node* next = rest->next;
                rest->previous = tail;
                if (tail != nullptr)
                {
                    tail->next = rest;
                }
                else
                {
                    head = rest;
                }
                tail = rest;
                ++elementCount;
                rest = next;
            }

            if (tail != nullptr)
            {
                tail->next = nullptr;
            }
            other.head = nullptr;
            other.tail = nullptr;
            other.elementCount = 0;
        }

        /// <summary>按 <c>ASL::Less&lt;T&gt;</c> 归并另一个已升序排序的链表，等价于 <c>Merge(other, Less&lt;T&gt;())</c>。</summary>
        /// <param name="other">已按 <c>operator&lt;</c> 升序排列的链表；合并后为空。要求 <c>T</c> 支持小于比较。</param>
        /// <remarks>合并前请确认两条链的排序规则一致，否则结果无序。</remarks>
        void Merge(LinkedList& other)
        {
            Merge(other, ASL::Less<T>());
        }

        template <typename Compare>
        /// <summary>
        /// 稳定排序：自底向上归并，O(n log n)，无递归
        ///
        /// 实现说明：先把节点指针收集到临时数组里排序，再按序重新链接。
        /// 这样只搬动“链接关系”而不重新分配节点，因此与有状态分配器
        /// （对象池 / 区域分配器）完全兼容。
        /// </summary>
        /// <param name="compare">严格弱序比较器，签名为 <c>bool(const T&amp;, const T&amp;)</c>；返回 true 表示第一个参数应排在前面。</param>
        /// <remarks>
        /// 稳定：相等元素保持原有相对顺序；只重连指针，元素地址不变，已有迭代器仍指向同一元素。
        /// </remarks>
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
                        // 稳定性关键：只有“后者严格更小”时才先取后者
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

            // 按排序结果重新链接
            for (SizeType i = 0; i < total; ++i)
            {
                nodes[i]->previous = (i == 0) ? nullptr : nodes[i - 1];
                nodes[i]->next = (i + 1 == total) ? nullptr : nodes[i + 1];
            }
            head = nodes[0];
            tail = nodes[total - 1];
        }

        /// <summary>按 <c>ASL::Less&lt;T&gt;</c> 升序排序，等价于 <c>Sort(Less&lt;T&gt;())</c>；要求 <c>T</c> 支持小于比较。</summary>
        /// <remarks>同样稳定、不递归，额外使用 O(n) 的指针暂存空间。</remarks>
        void Sort()
        {
            Sort(ASL::Less<T>());
        }

        /// <summary>
        /// 销毁全部节点并把头尾指针与计数复位，链表回到刚构造的状态，但保留分配器实例。
        /// </summary>
        /// <remarks>
        /// 复杂度 O(n)；不释放已分配的其他资源（元素析构函数负责）。
        /// <c>noexcept</c>：元素析构若抛异常会直接 <c>std::terminate</c>。
        /// 常用于复用对象、或析构函数与移动赋值前的清理。
        /// </remarks>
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

        /// <summary>
        /// 与另一个链表交换内容：只交换头尾指针与计数，O(1)，不搬动节点。
        /// </summary>
        /// <param name="other">交换对象；允许是 <c>this</c>（自交换无副作用）。</param>
        /// <remarks>
        /// 交换后两边的元素地址都不变，但迭代器与元素指针的"归属"随内容一起转移，
        /// 原有迭代器应视为属于交换后的另一个对象。
        /// </remarks>
        void Swap(LinkedList& other) noexcept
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
        // 迭代器 / 状态
        // --------------------------------------------------------------------
        /// <summary>取得指向首元素的可写迭代器；空链表时等于 <c>End()</c>。</summary>
        /// <returns>首元素迭代器；调用方需自行判空（<c>Begin() != End()</c>）后才能解引用。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            return Iterator(head, tail);
        }

        /// <summary>取得指向首元素的只读迭代器，用于常量容器或只读遍历。</summary>
        /// <returns>首元素常量迭代器；空链表时等于 <c>End()</c>。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            return ConstIterator(head, tail);
        }

        /// <summary>显式取得只读版首迭代器，避免在非 const 容器上依赖重载选择。</summary>
        /// <returns>首元素常量迭代器。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept
        {
            return ConstIterator(head, tail);
        }

        /// <summary>
        /// 取得越尾哨兵迭代器：其内部节点指针为 nullptr，但额外记住尾节点，
        /// 因此 <c>--End()</c> 能正确回到最后一个元素。
        /// </summary>
        /// <returns>越尾迭代器；空链表时 <c>--End()</c> 仍是未定义行为。</returns>
        [[nodiscard]] Iterator End() noexcept
        {
            return Iterator(nullptr, tail);
        }

        /// <summary>取得只读的越尾哨兵迭代器。</summary>
        /// <returns>越尾常量迭代器。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return ConstIterator(nullptr, tail);
        }

        /// <summary>显式取得只读的越尾哨兵迭代器。</summary>
        /// <returns>越尾常量迭代器。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return ConstIterator(nullptr, tail);
        }

        /// <summary>取得反向遍历的起始位置，即"最后一个元素"对应的反向迭代器。</summary>
        /// <returns>基于 <c>End()</c> 构造的反向迭代器；空链表时等于 <c>REnd()</c>。</returns>
        [[nodiscard]] ReverseIterator RBegin() noexcept
        {
            return ReverseIterator(End());
        }

        /// <summary>取得只读的反向起始位置。</summary>
        /// <returns>基于 <c>End()</c> 构造的只读反向迭代器。</returns>
        [[nodiscard]] ConstReverseIterator RBegin() const noexcept
        {
            return ConstReverseIterator(End());
        }

        /// <summary>取得反向遍历的终点（首元素之前的位置）。</summary>
        /// <returns>基于 <c>Begin()</c> 构造的反向迭代器。</returns>
        [[nodiscard]] ReverseIterator REnd() noexcept
        {
            return ReverseIterator(Begin());
        }

        /// <summary>取得只读的反向终点。</summary>
        /// <returns>基于 <c>Begin()</c> 构造的只读反向迭代器。</returns>
        [[nodiscard]] ConstReverseIterator REnd() const noexcept
        {
            return ConstReverseIterator(Begin());
        }

        /// <summary>判断链表是否没有元素。</summary>
        /// <returns>元素个数为 0 时返回 true；只读计数，不做遍历，O(1)。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return elementCount == 0;
        }

        /// <summary>取得元素个数，是 O(1) 的计数器读取而非遍历统计。</summary>
        /// <returns>当前元素数量，类型为 <c>ASL::SizeType</c>。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elementCount;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const LinkedList& other) const
        {
            if (elementCount != other.elementCount)
            {
                return false;
            }
            ConstIterator it1 = Begin();
            ConstIterator it2 = other.Begin();
            for (; it1 != End(); ++it1, ++it2)
            {
                if (!(*it1 == *it2))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const LinkedList& other) const
        {
            return !(*this == other);
        }
    };

    template <typename T, typename Allocator>
    /// <summary>
    /// 交换两个链表的全部内容，是 <c>lhs.Swap(rhs)</c> 的命名空间级写法，
    /// 便于与 <c>std::swap</c> 的调用形式保持一致（ADL 可见）。
    /// </summary>
    /// <param name="lhs">左操作数。</param>
    /// <param name="rhs">右操作数；允许与 <paramref name="lhs"/> 是同一个对象。</param>
    /// <remarks>O(1)，只交换头尾指针与计数，不搬动任何节点，因此元素地址保持不变。</remarks>
    inline void Swap(LinkedList<T, Allocator>& lhs, LinkedList<T, Allocator>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Collections
