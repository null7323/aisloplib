#pragma once

// ============================================================================
//  ASL/Collections/Concurrent/ConcurrentStack.h
//  并发栈（对应 System.Collections.Concurrent.ConcurrentStack）
//
//  实现取舍
//  --------------------------------------------------------------------------
//  * 采用"互斥锁 + 连续数组"而不是 Treiber 无锁栈：无锁栈的节点回收需要
//    风险指针 / epoch 回收，实现稍有偏差就是偶发的 Use-After-Free；
//    在 C++ 里，一把短临界区的互斥锁（无竞争时只有一次原子操作）已经能
//    跑到千万级 Push/Pop 每秒，而正确性是可证明的；
//  * Count 用独立原子计数维护，不需要为读计数再加锁；
//  * LIFO：Push 追加到尾部，TryPop 从尾部弹出。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../List.h"

#include <atomic>
#include <mutex>
#include <utility>

namespace ASL::Collections::Concurrent
{
    template <typename T>
    /// <summary>类型 <c>ConcurrentStack</c>：职责与用法见下列公开成员。</summary>
    class ConcurrentStack
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        List<T> items;
        /// <summary>保存 <c>count</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<SizeType> count;

    public:
        /// <summary>提供 <c>ConcurrentStack</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConcurrentStack() noexcept
            : count(0)
        {}

        /// <summary>构造 <c>ConcurrentStack</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ConcurrentStack&amp;</c>。</param>
        ConcurrentStack(const ConcurrentStack&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ConcurrentStack& operator=(const ConcurrentStack&) = delete;

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Push(const T& value)
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                items.PushBack(value);
            }
            count.fetch_add(1, std::memory_order_relaxed);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Push(T&& value)
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                items.PushBack(std::move(value));
            }
            count.fetch_add(1, std::memory_order_relaxed);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushRange(const T* values, SizeType length)
        {
            if (values == nullptr || length == 0)
            {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(mutex);
                for (SizeType i = 0; i < length; ++i)
                {
                    items.PushBack(values[i]);
                }
            }
            count.fetch_add(length, std::memory_order_relaxed);
        }

        /// <summary>尝试完成 <c>TryPop</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryPop(T& value)
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (items.IsEmpty())
                {
                    return false;
                }
                value = std::move(items[items.Count() - 1]);
                items.PopBack();
            }
            count.fetch_sub(1, std::memory_order_relaxed);
            return true;
        }

        /// <summary>移除 <c>Pop</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Pop()
        {
            T value{};
            if (!TryPop(value))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Stack is empty");
            }
            return value;
        }

        /// <summary>尝试完成 <c>TryPeek</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryPeek(T& value) const
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (items.IsEmpty())
            {
                return false;
            }
            value = items[items.Count() - 1];
            return true;
        }

        /// <summary>批量弹出（最多 maxCount 个），按弹出顺序写入 output</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="maxCount">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        SizeType TryPopRange(List<T>& output, SizeType maxCount)
        {
            std::lock_guard<std::mutex> lock(mutex);
            SizeType taken = 0;
            while (taken < maxCount && !items.IsEmpty())
            {
                output.PushBack(std::move(items[items.Count() - 1]));
                items.PopBack();
                ++taken;
            }
            if (taken > 0)
            {
                count.fetch_sub(taken, std::memory_order_relaxed);
            }
            return taken;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count.load(std::memory_order_relaxed);
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Count() == 0;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear()
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                items.Clear();
            }
            count.store(0, std::memory_order_relaxed);
        }

        /// <summary>快照（与枚举顺序一致：栈顶在前）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<T> ToList() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            List<T> snapshot;
            for (SizeType i = items.Count(); i > 0; --i)
            {
                snapshot.PushBack(items[i - 1]);
            }
            return snapshot;
        }
    };
}  // namespace ASL::Collections::Concurrent
