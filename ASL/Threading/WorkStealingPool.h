#pragma once

// ============================================================================
//  ASL/Threading/WorkStealingPool.h
//  工作窃取任务池：每 worker 一个双端队列（本地 LIFO、窃取 FIFO）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Threading/ 有 ThreadPool（共享队列），但共享队列在核数多时争用严重。
//  工作窃取让每个 worker 优先处理自己队列尾部（LIFO 利于缓存），空闲时从
//  别人的头部偷（FIFO 利于负载均衡）。本文件提供**单线程可测的调度语义**
//  （不含真实线程/原子），可用 Python 模拟对拍。
//
//  实现要点
//  * 每 worker 一个 deque；Push 到尾、本地 Pop 从尾（LIFO）；
//  * Steal 从"最长的其他队列"头部取（FIFO）；
//  * 空队列返回 -1 表示无任务。
//
//  边界
//  --------------------------------------------------------------------------
//  workerCount>=1；真实多线程版本需自行加锁/原子（本文件只建模调度顺序）。
// ============================================================================

#include "../Core/Types.h"

#include <deque>
#include <vector>

namespace ASL::Threading
{
    /// <summary>工作窃取任务池（单线程语义模型）。</summary>
    class WorkStealingPool final
    {
    private:
        /// <summary>每 worker 的双端队列。</summary>
        std::vector<std::deque<Int64>> queues_;

    public:
        /// <summary>构造任务池。</summary>
        /// <param name="workerCount">worker 数。</param>
        explicit WorkStealingPool(SizeType workerCount)
            : queues_(workerCount < 1 ? 1 : workerCount)
        {
        }

        /// <summary>提交任务到指定 worker 的尾部。</summary>
        /// <param name="worker">worker 下标。</param>
        /// <param name="task">任务标识。</param>
        void Push(SizeType worker, Int64 task)
        {
            if (worker >= queues_.size()) { worker = 0; }
            queues_[worker].push_back(task);
        }

        /// <summary>本地取任务（LIFO，从尾部）。</summary>
        /// <param name="worker">worker 下标。</param>
        /// <returns>任务标识；空返回 -1。</returns>
        [[nodiscard]] Int64 PopLocal(SizeType worker)
        {
            if (worker >= queues_.size() || queues_[worker].empty()) { return -1; }
            const Int64 task = queues_[worker].back();
            queues_[worker].pop_back();
            return task;
        }

        /// <summary>从最长的其他队列头部窃取（FIFO）。</summary>
        /// <param name="thief">窃取者下标。</param>
        /// <returns>任务标识；无可窃取返回 -1。</returns>
        [[nodiscard]] Int64 Steal(SizeType thief)
        {
            SizeType best = queues_.size();
            SizeType bestLength = 0;
            for (SizeType i = 0; i < queues_.size(); ++i)
            {
                if (i == thief) { continue; }
                if (queues_[i].size() > bestLength)
                {
                    bestLength = queues_[i].size();
                    best = i;
                }
            }
            if (best >= queues_.size() || queues_[best].empty()) { return -1; }
            const Int64 task = queues_[best].front();
            queues_[best].pop_front();
            return task;
        }

        /// <summary>总任务数。</summary>
        [[nodiscard]] SizeType TotalTasks() const noexcept
        {
            SizeType total = 0;
            for (const auto& queue : queues_) { total += queue.size(); }
            return total;
        }
    };
}  // namespace ASL::Threading
