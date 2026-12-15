#pragma once

// ============================================================================
//  Extension/Algorithms/TopologicalSortClassics.h
//  课程表 II：Kahn 拓扑排序判断能否完成全部课程
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  依赖关系可否满足、编译顺序、任务调度都是拓扑排序的直接应用。Kahn 用
//  入度队列，检测"已处理节点数 == 总节点数"即可判环。本文件实现该算法，
//  可用 Python collections.deque 对拍。
//
//  实现要点
//  * 建图 + 入度数组；
//  * 入度为 0 入队，逐个弹出并减少后继入度；
//  * 处理数 < n 表示有环，返回 -1。
//
//  边界
//  --------------------------------------------------------------------------
//  n=0 返回 0；自环视为环。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>拓扑排序（课程表 II）。</summary>
    class TopologicalSortClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        TopologicalSortClassics() = delete;

        /// <summary>求可完成的课程数。</summary>
        /// <param name="courseCount">课程数。</param>
        /// <param name="from">先修课数组。</param>
        /// <param name="to">后续课数组。</param>
        /// <param name="edgeCount">边数。</param>
        /// <param name="order">输出拓扑序（容量 >= courseCount）。</param>
        /// <returns>可完成数；有环返回 -1。</returns>
        [[nodiscard]] static Int32 CountCourses(SizeType courseCount, const SizeType* from,
                                                const SizeType* to, SizeType edgeCount,
                                                SizeType* order = nullptr)
        {
            if (courseCount == 0) { return 0; }
            std::vector<std::vector<SizeType>> adjacency(courseCount);
            std::vector<SizeType> indegree(courseCount, 0);
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                if (from[i] < courseCount && to[i] < courseCount)
                {
                    adjacency[from[i]].push_back(to[i]);
                    ++indegree[to[i]];
                }
            }
            std::vector<SizeType> queue;
            queue.reserve(courseCount);
            for (SizeType i = 0; i < courseCount; ++i)
            {
                if (indegree[i] == 0) { queue.push_back(i); }
            }
            SizeType processed = 0;
            for (SizeType head = 0; head < queue.size(); ++head)
            {
                const SizeType node = queue[head];
                if (order != nullptr) { order[processed] = node; }
                ++processed;
                for (const SizeType next : adjacency[node])
                {
                    --indegree[next];
                    if (indegree[next] == 0) { queue.push_back(next); }
                }
            }
            return (processed == courseCount) ? static_cast<Int32>(processed) : -1;
        }
    };
}  // namespace ASL::Algorithms
