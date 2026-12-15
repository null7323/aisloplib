#pragma once

// ============================================================================
//  ASL/Memory/AllocationDiagnostics.h
//  CountingAllocator<T, Base> —— 分配行为统计门面
//
//  用途
//  --------------------------------------------------------------------------
//    * 想知道某个容器到底申请了几次内存、峰值占用多少、有没有泄漏，把它
//      的分配器换成 CountingAllocator 即可，不用改业务代码：
//          List<int, CountingAllocator<int>> list;
//          auto snapshot = CountingAllocator<int>::Snapshot();
//    * 可与任意分配器组合，包括多线程版本：
//          CountingAllocator<int, SynchronizedAllocator<int, PoolAllocator<int, 4096>>>
//          CountingAllocator<int, ThreadLocalPoolAllocator<int>>
//    * 计数全部是原子操作，多线程下也准确；统计本身不改变分配语义，
//      count == 0 / 分配失败都如实计入。
//
//  注意
//  --------------------------------------------------------------------------
//    * 统计状态是**每模板实例一份**的进程级单例（与 AllocatorTraits 的
//      Instance() 语义一致），同一类型被多个容器使用时看到的是合计值。
//    * CurrentBytes 按"请求字节数"计算（count * sizeof(T)），池分配器实际
//      可能占用更多（槽对齐、块头），这里衡量的是业务侧请求量。
//    * 包装器本身**不加锁**：若 Base 不是线程安全的，请先套
//      SynchronizedAllocator。计数用原子，不会掩盖底层竞态。
// ============================================================================

#include "../Core/Types.h"
#include "Allocator.h"

#include <atomic>
#include <type_traits>
#include <utility>

namespace ASL::Memory
{
    /// <summary>分配统计快照（所有字段都是无符号计数）。</summary>
    struct AllocationCounters
    {
        /// <summary>成功分配次数。</summary>
        UInt64 AllocationCalls = 0;
        /// <summary>释放次数。</summary>
        UInt64 DeallocationCalls = 0;
        /// <summary>分配失败次数（底层返回 nullptr）。</summary>
        UInt64 FailedAllocations = 0;
        /// <summary>累计成功分配的字节数。</summary>
        UInt64 TotalAllocatedBytes = 0;
        /// <summary>当前仍在外面的字节数。</summary>
        UInt64 CurrentBytes = 0;
        /// <summary>历史峰值字节数。</summary>
        UInt64 PeakBytes = 0;
        /// <summary>当前仍在外面的分配块数。</summary>
        UInt64 CurrentBlocks = 0;
        /// <summary>历史峰值块数。</summary>
        UInt64 PeakBlocks = 0;

        /// <summary>当前是否刚好收支平衡（可能仍有漏释放的字节）。</summary>
        /// <returns>块数与字节数都为 0 时 true。</returns>
        [[nodiscard]] bool IsBalanced() const noexcept
        {
            return CurrentBlocks == 0 && CurrentBytes == 0;
        }
    };

    /// <summary>把分配统计叠加到任意既有分配器之上。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="BaseAllocator">底层分配器；ValueType 必须等于 T。</typeparam>
    template <typename T, typename BaseAllocator = FreeAllocator<T>>
    class CountingAllocator
    {
        static_assert(std::is_same_v<typename BaseAllocator::ValueType, T>,
                      "BaseAllocator::ValueType must match T.");

    private:
        /// <summary>进程级统计状态（原子，线程安全）。</summary>
        struct State
        {
            /// <summary>成功分配次数。</summary>
            std::atomic<UInt64> allocationCalls{0};
            /// <summary>释放次数。</summary>
            std::atomic<UInt64> deallocationCalls{0};
            /// <summary>失败次数。</summary>
            std::atomic<UInt64> failedAllocations{0};
            /// <summary>累计分配字节。</summary>
            std::atomic<UInt64> totalBytes{0};
            /// <summary>当前字节。</summary>
            std::atomic<UInt64> currentBytes{0};
            /// <summary>峰值字节。</summary>
            std::atomic<UInt64> peakBytes{0};
            /// <summary>当前块数。</summary>
            std::atomic<UInt64> currentBlocks{0};
            /// <summary>峰值块数。</summary>
            std::atomic<UInt64> peakBlocks{0};
            /// <summary>底层分配器实例。</summary>
            BaseAllocator base;
        };

        /// <summary>每模板实例一份的状态。</summary>
        /// <returns>状态引用。</returns>
        static State& GetState()
        {
            static State state;
            return state;
        }

        /// <summary>把 value 推到原子最大值。</summary>
        /// <param name="target">目标原子变量。</param>
        /// <param name="value">候选值。</param>
        static void RaisePeak(std::atomic<UInt64>& target, UInt64 value) noexcept
        {
            UInt64 observed = target.load(std::memory_order_relaxed);
            while (observed < value &&
                   !target.compare_exchange_weak(observed, value,
                                                 std::memory_order_relaxed,
                                                 std::memory_order_relaxed))
            {}
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        /// <summary>重绑定到其它元素类型（连带重绑定底层分配器）。</summary>
        template <typename U>
        struct Rebind
        {
            /// <summary>重绑定后的分配器类型。</summary>
            using Other = CountingAllocator<U, RebindAllocator<BaseAllocator, U>>;
        };

        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnCopyAssignment = false;
        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnMoveAssignment = false;
        /// <summary>分配器传播策略。</summary>
        static constexpr bool PropagateOnSwap = false;
        /// <summary>所有实例共享同一进程级状态。</summary>
        static constexpr bool IsAlwaysEqual = true;

        /// <summary>构造包装器（无成员状态）。</summary>
        CountingAllocator() noexcept = default;

        /// <summary>转发分配请求并记账。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>首元素地址；失败返回 nullptr。</returns>
        [[nodiscard]] T* Allocate(SizeType count)
        {
            State& state = GetState();
            T* result = state.base.Allocate(count);
            if (result == nullptr)
            {
                if (count != 0)
                {
                    state.failedAllocations.fetch_add(1, std::memory_order_relaxed);
                }
                return nullptr;
            }
            const UInt64 bytes = static_cast<UInt64>(count) * static_cast<UInt64>(sizeof(T));
            state.allocationCalls.fetch_add(1, std::memory_order_relaxed);
            state.totalBytes.fetch_add(bytes, std::memory_order_relaxed);
            const UInt64 currentBytes = state.currentBytes.fetch_add(bytes, std::memory_order_relaxed) + bytes;
            const UInt64 currentBlocks = state.currentBlocks.fetch_add(1, std::memory_order_relaxed) + 1;
            RaisePeak(state.peakBytes, currentBytes);
            RaisePeak(state.peakBlocks, currentBlocks);
            return result;
        }

        /// <summary>转发释放请求并记账。</summary>
        /// <param name="ptr">元素地址。</param>
        /// <param name="count">元素个数。</param>
        void Deallocate(T* ptr, SizeType count) noexcept
        {
            if (ptr == nullptr || count == 0)
            {
                return;
            }
            State& state = GetState();
            const UInt64 bytes = static_cast<UInt64>(count) * static_cast<UInt64>(sizeof(T));
            state.deallocationCalls.fetch_add(1, std::memory_order_relaxed);
            state.currentBytes.fetch_sub(bytes, std::memory_order_relaxed);
            state.currentBlocks.fetch_sub(1, std::memory_order_relaxed);
            state.base.Deallocate(ptr, count);
        }

        /// <summary>单次分配上限。</summary>
        /// <returns>元素个数上限。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return AllocatorTraits<BaseAllocator>::MaxSize();
        }

        /// <summary>读取当前统计快照。</summary>
        /// <returns>快照值。</returns>
        [[nodiscard]] static AllocationCounters Snapshot() noexcept
        {
            State& state = GetState();
            AllocationCounters counters;
            counters.AllocationCalls = state.allocationCalls.load(std::memory_order_relaxed);
            counters.DeallocationCalls = state.deallocationCalls.load(std::memory_order_relaxed);
            counters.FailedAllocations = state.failedAllocations.load(std::memory_order_relaxed);
            counters.TotalAllocatedBytes = state.totalBytes.load(std::memory_order_relaxed);
            counters.CurrentBytes = state.currentBytes.load(std::memory_order_relaxed);
            counters.PeakBytes = state.peakBytes.load(std::memory_order_relaxed);
            counters.CurrentBlocks = state.currentBlocks.load(std::memory_order_relaxed);
            counters.PeakBlocks = state.peakBlocks.load(std::memory_order_relaxed);
            return counters;
        }

        /// <summary>把所有计数清零（不改变已分配的内存）。</summary>
        static void ResetCounters() noexcept
        {
            State& state = GetState();
            state.allocationCalls.store(0, std::memory_order_relaxed);
            state.deallocationCalls.store(0, std::memory_order_relaxed);
            state.failedAllocations.store(0, std::memory_order_relaxed);
            state.totalBytes.store(0, std::memory_order_relaxed);
            state.currentBytes.store(0, std::memory_order_relaxed);
            state.peakBytes.store(0, std::memory_order_relaxed);
            state.currentBlocks.store(0, std::memory_order_relaxed);
            state.peakBlocks.store(0, std::memory_order_relaxed);
        }
    };
}
