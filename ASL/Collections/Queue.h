#pragma once

// ============================================================================
//  ASL/Collections/Queue.h
//  Queue<T, Allocator> —— 环形缓冲实现的 FIFO 队列
//
//  何时使用：
//    * 生产者 / 消费者之间传递任务、消息、日志条目
//    * 广度优先搜索的待访问队列
//
//  实现要点：
//    * 底层是"容量为 2 的幂"的环形数组：入队 / 出队都是 O(1)，
//      取模退化为按位与；
//    * 扩容时一次性把元素搬成线性顺序（不保留环形结构），
//      保证后续下标计算更简单；
//    * 元素搬迁沿用 List 的策略：可平凡重定位的类型直接 memmove。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"

#include <initializer_list>
#include <utility>

namespace ASL::Collections
{
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>Queue</c>：职责与用法见下列公开成员。</summary>
    class Queue
    {
    private:
        /// <summary>别名 <c>AllocTraits</c>：等价于声明中的目标类型。</summary>
        using AllocTraits = ASL::Memory::AllocatorTraits<Allocator>;

        T* slots;              // 环形数组
        SizeType headIndex;        // 队首元素所在槽位
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount;
        SizeType capacityValue;    // 恒为 2 的幂（0 表示尚未分配）

        /// <summary>保存 <c>MinimumCapacity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType MinimumCapacity = 8;

        /// <summary>提供 <c>NormalizeCapacity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="requested">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType NormalizeCapacity(SizeType requested) noexcept
        {
            SizeType target = requested < MinimumCapacity ? MinimumCapacity : requested;
            return BitOperations::RoundUpToPowerOfTwo(target);
        }

        /// <summary>提供 <c>PhysicalIndex</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="logicalIndex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType PhysicalIndex(SizeType logicalIndex) const noexcept
        {
            return (headIndex + logicalIndex) & (capacityValue - 1);
        }

        /// <summary>扩容到 newCapacity（2 的幂），并把元素整理成从 0 开始的线性序列</summary>
        /// <param name="newCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reallocate(SizeType newCapacity)
        {
            T* newSlots = AllocTraits::Allocate(newCapacity);
            if (newSlots == nullptr)
            {
                return;   // 分配失败：保持原状（容器不抛异常）
            }

            for (SizeType i = 0; i < elementCount; ++i)
            {
                T* source = slots + PhysicalIndex(i);
                ASL::Memory::MemoryOperations::ConstructAt(newSlots + i, std::move(*source));
                ASL::Memory::MemoryOperations::DestroyAt(source);
            }

            if (slots != nullptr)
            {
                AllocTraits::Deallocate(slots, capacityValue);
            }

            slots = newSlots;
            headIndex = 0;
            capacityValue = newCapacity;
        }

        /// <summary>提供 <c>EnsureCapacityForOne</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureCapacityForOne()
        {
            if (capacityValue == 0)
            {
                Reallocate(MinimumCapacity);
                return;
            }
            if (elementCount == capacityValue)
            {
                Reallocate(capacityValue * 2);
            }
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() noexcept
        {
            if (slots == nullptr)
            {
                return;
            }
            for (SizeType i = 0; i < elementCount; ++i)
            {
                ASL::Memory::MemoryOperations::DestroyAt(slots + PhysicalIndex(i));
            }
            AllocTraits::Deallocate(slots, capacityValue);
            slots = nullptr;
            headIndex = 0;
            elementCount = 0;
            capacityValue = 0;
        }

    public:
        // --------------------------------------------------------------------
        // 构造与析构
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Queue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Queue() noexcept
            : slots(nullptr)
            , headIndex(0)
            , elementCount(0)
            , capacityValue(0)
        {}

        /// <summary>提供 <c>Queue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Queue(SizeType initialCapacity)
            : Queue()
        {
            if (initialCapacity > 0)
            {
                Reallocate(NormalizeCapacity(initialCapacity));
            }
        }

        /// <summary>提供 <c>Queue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="init">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Queue(std::initializer_list<T> init)
            : Queue(init.size())
        {
            for (const T& value : init)
            {
                Enqueue(value);
            }
        }

        /// <summary>提供 <c>Queue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Queue(const Queue& other)
            : Queue(other.elementCount)
        {
            for (SizeType i = 0; i < other.elementCount; ++i)
            {
                Enqueue(other[i]);
            }
        }

        /// <summary>提供 <c>Queue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Queue(Queue&& other) noexcept
            : slots(other.slots)
            , headIndex(other.headIndex)
            , elementCount(other.elementCount)
            , capacityValue(other.capacityValue)
        {
            other.slots = nullptr;
            other.headIndex = 0;
            other.elementCount = 0;
            other.capacityValue = 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Queue& operator=(const Queue& other)
        {
            if (this != &other)
            {
                Queue temporary(other);
                Swap(temporary);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Queue& operator=(Queue&& other) noexcept
        {
            if (this != &other)
            {
                Dispose();
                slots = other.slots;
                headIndex = other.headIndex;
                elementCount = other.elementCount;
                capacityValue = other.capacityValue;
                other.slots = nullptr;
                other.headIndex = 0;
                other.elementCount = 0;
                other.capacityValue = 0;
            }
            return *this;
        }

        /// <summary>提供 <c>~Queue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Queue()
        {
            Dispose();
        }

        // --------------------------------------------------------------------
        // 基本状态
        // --------------------------------------------------------------------
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return elementCount == 0;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elementCount;
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacityValue;
        }

        // --------------------------------------------------------------------
        // 入队 / 出队
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Enqueue(const T& value)
        {
            EnsureCapacityForOne();
            ASL::Memory::MemoryOperations::ConstructAt(slots + PhysicalIndex(elementCount), value);
            ++elementCount;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Enqueue(T&& value)
        {
            EnsureCapacityForOne();
            ASL::Memory::MemoryOperations::ConstructAt(slots + PhysicalIndex(elementCount), std::move(value));
            ++elementCount;
        }

        template <typename... Args>
        /// <summary>原地构造（避免临时对象）</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T& Emplace(Args&&... args)
        {
            EnsureCapacityForOne();
            T* slot = ASL::Memory::MemoryOperations::ConstructAt(slots + PhysicalIndex(elementCount),
                                               std::forward<Args>(args)...);
            ++elementCount;
            return *slot;
        }

        /// <summary>出队；队列为空时行为未定义（请先用 IsEmpty 判断）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T Dequeue()
        {
            T value = std::move(slots[headIndex]);
            ASL::Memory::MemoryOperations::DestroyAt(slots + headIndex);
            headIndex = (headIndex + 1) & (capacityValue - 1);
            --elementCount;
            return value;
        }

        /// <summary>出队到 value；队列为空返回 false</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool TryDequeue(T& value)
        {
            if (elementCount == 0)
            {
                return false;
            }
            value = std::move(slots[headIndex]);
            ASL::Memory::MemoryOperations::DestroyAt(slots + headIndex);
            headIndex = (headIndex + 1) & (capacityValue - 1);
            --elementCount;
            return true;
        }

        /// <summary>提供 <c>Peek</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T& Peek() noexcept
        {
            return slots[headIndex];
        }

        /// <summary>提供 <c>Peek</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const T& Peek() const noexcept
        {
            return slots[headIndex];
        }

        /// <summary>尝试完成 <c>TryPeek</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryPeek(T& value) const
        {
            if (elementCount == 0)
            {
                return false;
            }
            value = slots[headIndex];
            return true;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                ASL::Memory::MemoryOperations::DestroyAt(slots + PhysicalIndex(i));
            }
            headIndex = 0;
            elementCount = 0;
        }

        /// <summary>按到达顺序访问（0 为队首）</summary>
        [[nodiscard]] T& operator[](SizeType index) noexcept
        {
            return slots[PhysicalIndex(index)];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept
        {
            return slots[PhysicalIndex(index)];
        }

        /// <summary>预分配到至少 count 个元素所需的容量</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reserve(SizeType count)
        {
            if (count > capacityValue)
            {
                Reallocate(NormalizeCapacity(count));
            }
        }

        /// <summary>把容量收缩到刚好容纳当前元素</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TrimExcess()
        {
            if (elementCount == 0)
            {
                Dispose();
                return;
            }
            SizeType target = NormalizeCapacity(elementCount);
            if (target < capacityValue)
            {
                Reallocate(target);
            }
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(Queue& other) noexcept
        {
            T* temporarySlots = slots;
            slots = other.slots;
            other.slots = temporarySlots;

            SizeType temporaryValue = headIndex;
            headIndex = other.headIndex;
            other.headIndex = temporaryValue;

            temporaryValue = elementCount;
            elementCount = other.elementCount;
            other.elementCount = temporaryValue;

            temporaryValue = capacityValue;
            capacityValue = other.capacityValue;
            other.capacityValue = temporaryValue;
        }
    };

    template <typename T, typename Allocator>
    /// <summary>交换两个队列</summary>
    /// <param name="lhs">其类型与用途由方法签名决定。</param>
    /// <param name="rhs">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void Swap(Queue<T, Allocator>& lhs, Queue<T, Allocator>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }
}  // namespace ASL::Collections
