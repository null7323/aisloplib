#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Collections/CircularBuffer.h
//  CircularBuffer<T> —— Boost.CircularBuffer 风格的定容环形缓冲
//
//  语义
//  --------------------------------------------------------------------------
//  * 容量在构造时固定；满后再 PushBack 会覆盖最旧的元素（front 前移），
//    PushFront 会覆盖最新的元素。这与 Queue 的"满了就扩容"不同，适合
//    滑动窗口、最近 N 条日志、遥测采样这类只需要保留最新数据的场景。
//  * 逻辑下标 i 映射到物理下标 (head + i) mod capacity；front/back 的增删
//    都是 O(1) 且不搬移任何元素。
//  * Rotate 只移动 head（环形结构天然支持整体轮转）；Linearize 才真正把
//    元素搬成一段连续内存，之后 Data() 可直接交给 Span / memcpy。
//
//  与库内其他容器一致：分配器作为模板参数（类型级静态实例），元素用
//  MemoryOperations::ConstructAt / DestroyAt 原地构造与销毁，不要求 T 可默认构造。
// ============================================================================

#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"
#include "List.h"

#include <stdexcept>
#include <utility>

namespace ASL::Collections
{
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>CircularBuffer</c>：职责与用法见下列公开成员。</summary>
    class CircularBuffer
    {
    private:
        /// <summary>别名 <c>AllocTraits</c>：等价于声明中的目标类型。</summary>
        using AllocTraits = ASL::Memory::AllocatorTraits<Allocator>;

        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        T* buffer = nullptr;
        /// <summary>保存 <c>capacityValue</c> 的状态；类型与取值范围见声明。</summary>
        SizeType capacityValue = 0;
        /// <summary>保存 <c>head</c> 的状态；类型与取值范围见声明。</summary>
        SizeType head = 0;
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount = 0;

        /// <summary>物理下标的下一个槽位。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType NextIndex(SizeType index) const noexcept
        {
            return index + 1 == capacityValue ? 0 : index + 1;
        }

        /// <summary>物理下标的上一个槽位。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType PrevIndex(SizeType index) const noexcept
        {
            return index == 0 ? capacityValue - 1 : index - 1;
        }

        /// <summary>从 start 前进 delta 个物理槽位（delta 会先按容量取模）。</summary>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <param name="delta">增量；正负号表示方向。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Advance(SizeType start, SizeType delta) const noexcept
        {
            if (capacityValue == 0) { return 0; }
            const SizeType step = delta % capacityValue;
            const SizeType sum = start + step;
            return sum >= capacityValue ? sum - capacityValue : sum;
        }

        /// <summary>逻辑下标 → 物理下标。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Physical(SizeType index) const noexcept
        {
            return Advance(head, index);
        }

        /// <summary>反转逻辑区间 [first, last) 内的元素（用交换，不分配内存）。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ReverseRange(SizeType first, SizeType last)
        {
            while (first + 1 < last)
            {
                --last;
                std::swap(buffer[Physical(first)], buffer[Physical(last)]);
                ++first;
            }
        }

        /// <summary>释放全部元素与缓冲区。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Release() noexcept
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                ASL::Memory::MemoryOperations::DestroyAt(buffer + Advance(head, i));
            }
            if (buffer != nullptr)
            {
                AllocTraits::Deallocate(buffer, capacityValue);
            }
            buffer = nullptr;
            capacityValue = 0;
            head = 0;
            elementCount = 0;
        }

    public:
        /// <summary>构造指定容量的环形缓冲。</summary>
        /// <param name="capacity">容量（元素个数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CircularBuffer(SizeType capacity)
            : capacityValue(capacity)
        {
            if (capacity != 0)
            {
                buffer = AllocTraits::Allocate(capacity);
            }
        }

        /// <summary>深拷贝构造。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CircularBuffer(const CircularBuffer& other)
            : capacityValue(other.capacityValue)
        {
            if (capacityValue != 0)
            {
                buffer = AllocTraits::Allocate(capacityValue);
            }
            SizeType constructed = 0;
            try
            {
                for (; constructed < other.elementCount; ++constructed)
                {
                    ASL::Memory::MemoryOperations::ConstructAt(buffer + constructed,
                                                               other[constructed]);
                }
            }
            catch (...)
            {
                for (SizeType i = 0; i < constructed; ++i)
                {
                    ASL::Memory::MemoryOperations::DestroyAt(buffer + i);
                }
                if (buffer != nullptr)
                {
                    AllocTraits::Deallocate(buffer, capacityValue);
                }
                buffer = nullptr;
                throw;
            }
            elementCount = other.elementCount;
        }

        /// <summary>移动构造：窃取对方的缓冲区。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CircularBuffer(CircularBuffer&& other) noexcept
            : buffer(other.buffer)
            , capacityValue(other.capacityValue)
            , head(other.head)
            , elementCount(other.elementCount)
        {
            other.buffer = nullptr;
            other.capacityValue = 0;
            other.head = 0;
            other.elementCount = 0;
        }

        /// <summary>提供 <c>~CircularBuffer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~CircularBuffer() noexcept
        {
            Release();
        }

        /// <summary>拷贝赋值（复制-交换，异常安全）。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CircularBuffer& operator=(const CircularBuffer& other)
        {
            if (this != &other)
            {
                CircularBuffer copy(other);
                Swap(copy);
            }
            return *this;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CircularBuffer& operator=(CircularBuffer&& other) noexcept
        {
            if (this != &other)
            {
                Release();
                buffer = other.buffer;
                capacityValue = other.capacityValue;
                head = other.head;
                elementCount = other.elementCount;
                other.buffer = nullptr;
                other.capacityValue = 0;
                other.head = 0;
                other.elementCount = 0;
            }
            return *this;
        }

        /// <summary>交换两个缓冲区的内容。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(CircularBuffer& other) noexcept
        {
            T* temporaryBuffer = buffer;
            buffer = other.buffer;
            other.buffer = temporaryBuffer;
            std::swap(capacityValue, other.capacityValue);
            std::swap(head, other.head);
            std::swap(elementCount, other.elementCount);
        }

        /// <summary>容量。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacityValue; }

        /// <summary>当前元素个数。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount; }

        /// <summary>是否为空。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return elementCount == 0; }

        /// <summary>是否已满。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsFull() const noexcept { return capacityValue != 0 && elementCount == capacityValue; }

        /// <summary>首元素（调用方保证非空）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& Front() noexcept { return buffer[head]; }

        /// <summary>首元素（只读）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T& Front() const noexcept { return buffer[head]; }

        /// <summary>末元素（调用方保证非空）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& Back() noexcept { return buffer[Physical(elementCount - 1)]; }

        /// <summary>末元素（只读）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T& Back() const noexcept { return buffer[Physical(elementCount - 1)]; }

        /// <summary>按逻辑下标取元素（无边界检查）。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& operator[](SizeType index) noexcept { return buffer[Physical(index)]; }

        /// <summary>按逻辑下标取元素（只读，无边界检查）。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept { return buffer[Physical(index)]; }

        /// <summary>按逻辑下标取元素（越界抛 std::out_of_range）。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& At(SizeType index)
        {
            if (index >= elementCount)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("CircularBuffer: index");
            }
            return buffer[Physical(index)];
        }

        /// <summary>尾部追加；满时覆盖最旧的元素。</summary>
        /// <param name="value">待追加的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushBack(const T& value)
        {
            EmplaceBack(value);
        }

        /// <summary>尾部追加（移动语义）。</summary>
        /// <param name="value">待追加的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushBack(T&& value)
        {
            EmplaceBack(std::move(value));
        }

        /// <summary>头部追加；满时覆盖最新的元素。</summary>
        /// <param name="value">待追加的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushFront(const T& value)
        {
            EmplaceFront(value);
        }

        template <typename... Args>
        /// <summary>原地构造并追加到尾部。</summary>
        /// <param name="args">构造参数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EmplaceBack(Args&&... args)
        {
            if (capacityValue == 0) { return; }
            if (elementCount == capacityValue)
            {
                buffer[head] = T(std::forward<Args>(args)...);
                head = NextIndex(head);
                return;
            }
            ASL::Memory::MemoryOperations::ConstructAt(buffer + Advance(head, elementCount),
                                                       std::forward<Args>(args)...);
            ++elementCount;
        }

        template <typename... Args>
        /// <summary>原地构造并追加到头部。</summary>
        /// <param name="args">构造参数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EmplaceFront(Args&&... args)
        {
            if (capacityValue == 0) { return; }
            const SizeType newHead = PrevIndex(head);
            if (elementCount == capacityValue)
            {
                buffer[newHead] = T(std::forward<Args>(args)...);
                head = newHead;
                return;
            }
            ASL::Memory::MemoryOperations::ConstructAt(buffer + newHead,
                                                       std::forward<Args>(args)...);
            head = newHead;
            ++elementCount;
        }

        /// <summary>移除首元素。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PopFront() noexcept
        {
            if (elementCount == 0) { return; }
            ASL::Memory::MemoryOperations::DestroyAt(buffer + head);
            head = NextIndex(head);
            --elementCount;
        }

        /// <summary>移除末元素。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PopBack() noexcept
        {
            if (elementCount == 0) { return; }
            ASL::Memory::MemoryOperations::DestroyAt(buffer + Physical(elementCount - 1));
            --elementCount;
        }

        /// <summary>清空所有元素（容量不变）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                ASL::Memory::MemoryOperations::DestroyAt(buffer + Advance(head, i));
            }
            elementCount = 0;
            head = 0;
        }

        /// <summary>整体轮转：新的 front 是原来的第 delta 个元素。</summary>
        /// <remarks>
        /// 不能直接移动 head：只有缓冲区满时，物理占用窗口才覆盖整个环；
        /// 未满时移动 head 会让逻辑下标指到尚未构造的槽位。这里用
        /// "三段反转"做原地 std::rotate，head 不变、无需分配内存。
        /// </remarks>
        /// <param name="delta">轮转量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Rotate(SizeType delta)
        {
            if (elementCount < 2) { return; }
            const SizeType shift = delta % elementCount;
            if (shift == 0) { return; }
            ReverseRange(0, shift);
            ReverseRange(shift, elementCount);
            ReverseRange(0, elementCount);
        }

        /// <summary>改变容量；超出新容量时丢弃最旧的元素（Boost 口径）。</summary>
        /// <param name="newCapacity">新容量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCapacity(SizeType newCapacity)
        {
            if (newCapacity == capacityValue) { return; }
            T* newBuffer = newCapacity == 0 ? nullptr : AllocTraits::Allocate(newCapacity);
            const SizeType keep = elementCount < newCapacity ? elementCount : newCapacity;
            const SizeType skip = elementCount - keep;
            SizeType constructed = 0;
            try
            {
                for (; constructed < keep; ++constructed)
                {
                    ASL::Memory::MemoryOperations::ConstructAt(newBuffer + constructed,
                                                               (*this)[skip + constructed]);
                }
            }
            catch (...)
            {
                for (SizeType i = 0; i < constructed; ++i)
                {
                    ASL::Memory::MemoryOperations::DestroyAt(newBuffer + i);
                }
                if (newBuffer != nullptr)
                {
                    AllocTraits::Deallocate(newBuffer, newCapacity);
                }
                throw;
            }
            Clear();
            if (buffer != nullptr)
            {
                AllocTraits::Deallocate(buffer, capacityValue);
            }
            buffer = newBuffer;
            capacityValue = newCapacity;
            head = 0;
            elementCount = keep;
        }

        /// <summary>物理缓冲区起点（只有线性化之后才表示首元素）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Data() noexcept { return buffer == nullptr ? nullptr : buffer + head; }

        /// <summary>物理缓冲区起点（只读）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* Data() const noexcept { return buffer == nullptr ? nullptr : buffer + head; }

        /// <summary>元素是否已经占据一段连续内存。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsLinearized() const noexcept
        {
            return head == 0 || head + elementCount <= capacityValue;
        }

        /// <summary>把元素搬到从物理下标 0 开始的连续区间，之后可直接当 Span 用。</summary>
        /// <returns>线性化后的起始指针。</returns>
        [[nodiscard]] T* Linearize()
        {
            if (IsLinearized() && head == 0) { return buffer; }
            T* newBuffer = capacityValue == 0 ? nullptr : AllocTraits::Allocate(capacityValue);
            SizeType constructed = 0;
            try
            {
                for (; constructed < elementCount; ++constructed)
                {
                    ASL::Memory::MemoryOperations::ConstructAt(newBuffer + constructed,
                                                               (*this)[constructed]);
                }
            }
            catch (...)
            {
                for (SizeType i = 0; i < constructed; ++i)
                {
                    ASL::Memory::MemoryOperations::DestroyAt(newBuffer + i);
                }
                if (newBuffer != nullptr)
                {
                    AllocTraits::Deallocate(newBuffer, capacityValue);
                }
                throw;
            }
            Clear();
            if (buffer != nullptr)
            {
                AllocTraits::Deallocate(buffer, capacityValue);
            }
            buffer = newBuffer;
            head = 0;
            elementCount = constructed;
            return buffer;
        }

        /// <summary>线性查找，返回逻辑下标；未找到返回 SizeType(-1)。</summary>
        /// <param name="value">待查找的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOf(const T& value) const
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                if ((*this)[i] == value) { return i; }
            }
            return static_cast<SizeType>(-1);
        }

        /// <summary>是否包含某个值。</summary>
        /// <param name="value">待查找的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            return IndexOf(value) != static_cast<SizeType>(-1);
        }

        template <typename TAction>
        /// <summary>按逻辑顺序遍历所有元素。</summary>
        /// <param name="action">对每个元素调用的可调用对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ForEach(TAction action) const
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                action((*this)[i]);
            }
        }

        /// <summary>按逻辑顺序导出一份独立副本。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<T> ToArray() const
        {
            List<T> result;
            result.Reserve(elementCount);
            for (SizeType i = 0; i < elementCount; ++i)
            {
                result.PushBack((*this)[i]);
            }
            return result;
        }
    };
}  // namespace ASL::Collections
