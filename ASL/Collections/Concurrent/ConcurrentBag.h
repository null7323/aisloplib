#pragma once

// ============================================================================
//  ASL/Collections/Concurrent/ConcurrentBag.h
//  无序并发袋（对应 System.Collections.Concurrent.ConcurrentBag）
//
//  语义
//  --------------------------------------------------------------------------
//  * Add 不保证顺序，TryTake 取到哪个元素也不保证（.NET 是"取本线程最近
//    放进去的"，这里简化为"取尾部"）；
//  * 适合"生产者与消费者不关心顺序"的场景，比如任务调度、对象池；
//  * 需要顺序时请用 ConcurrentQueue / ConcurrentStack。
// ============================================================================

#include "../../Core/Types.h"
#include "../List.h"

#include <atomic>
#include <mutex>
#include <utility>

namespace ASL::Collections::Concurrent
{
    template <typename T>
    /// <summary>类型 <c>ConcurrentBag</c>：职责与用法见下列公开成员。</summary>
    class ConcurrentBag
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        List<T> items;
        /// <summary>保存 <c>count</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<SizeType> count;

    public:
        /// <summary>提供 <c>ConcurrentBag</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConcurrentBag() noexcept
            : count(0)
        {}

        /// <summary>构造 <c>ConcurrentBag</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ConcurrentBag&amp;</c>。</param>
        ConcurrentBag(const ConcurrentBag&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ConcurrentBag& operator=(const ConcurrentBag&) = delete;

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const T& value)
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
        void Add(T&& value)
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                items.PushBack(std::move(value));
            }
            count.fetch_add(1, std::memory_order_relaxed);
        }

        /// <summary>尝试完成 <c>TryTake</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryTake(T& value)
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

        /// <summary>提供 <c>ToList</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] List<T> ToList() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return items;
        }
    };
}  // namespace ASL::Collections::Concurrent
