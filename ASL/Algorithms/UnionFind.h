#pragma once

// ============================================================================
//  ASL/Algorithms/UnionFind.h
//  UnionFind —— 并查集（Disjoint Set Union，CLRS 第 21 章）
//
//  用途
//  --------------------------------------------------------------------------
//  维护 0..n-1 这些元素的一个动态划分，支持两种操作：
//    * Find(x)        返回 x 所在集合的代表元（同时压缩路径）；
//    * Union(a, b)    把 a、b 所在的两个集合合并成一个。
//  典型场景：Kruskal 最小生成树、连通分量统计、等价类合并、图像连通域标记、
//  编译器里的类型/变量等价约束、网络节点可达性。
//
//  复杂度
//  --------------------------------------------------------------------------
//  本实现同时使用 **按大小合并**（union by size）与 **路径压缩**（path
//  compression）：
//    * 按大小合并保证任意时刻树高不超过 log2(n)：每次把较小的树挂到较大的
//      树根下，被挂树中每个元素的深度最多 +1，而它所在集合的大小至少翻倍，
//      所以任何元素被"加深"的次数不超过 log2(n)。
//    * 路径压缩在 Find 时把查找路径上的每个节点直接挂到根上，之后访问这些
//      节点就是 O(1)。
//  两者结合后，m 次操作的摊还代价是 O(m * α(n))，其中 α 是反阿克曼函数，
//  对任何可想象的 n（远小于 2^65536）都有 α(n) <= 4。也就是说实际性能接近
//  常数，且这个上界是**摊还**的：单次 Find 仍可能走 O(log n) 步，但把压缩
//  成本摊到后续操作上就非常低。
//
//  为什么 Find 用迭代而不是递归
//  --------------------------------------------------------------------------
//  路径压缩的递归写法（Find(parent[x]) 后再回填）在树很深时会消耗与深度
//  成正比的栈帧。按大小合并虽然把树高限制在 log n，但本类接受外部传入的
//  任意合并序列，且栈空间在嵌入式 / 线程栈较小的环境里非常有限；一条极端
//  的链（反复 Union(i, i+1) 再配合"只 Find 末端"的访问模式）足以让递归版
//  在压缩生效前爆栈。迭代版用"先走到根，再沿原路径回填"的两趟写法，空间
//  复杂度 O(1)，且第一次 Find 就能把整条链压平。
//
//  存储布局
//  --------------------------------------------------------------------------
//  使用两个 std::vector<SizeType>：
//    * parent[i]：i 的父节点；根节点满足 parent[root] == root（自环）。
//    * sizes[i] ：仅当 i 是根时有效，表示该集合的元素个数；非根位置的值
//                 在合并后不再维护（省一次写），读取前必须先用 Find 拿到根。
//  另一种经典写法是用单个数组存"负大小"（根存 -size，非根存 parent），
//  内存减半、缓存局部性更好；代价是每次读写都要判断正负，可读性和调试
//  友好度明显下降。本模块优先可读性，选择双数组。
//
//  用法
//  --------------------------------------------------------------------------
//      ASL::Algorithms::UnionFind sets(10);
//      sets.Union(0, 1);
//      sets.Union(1, 2);                 // {0,1,2}
//      bool same = sets.Connected(0, 2); // true
//      auto size = sets.ComponentSize(0);// 3
//      auto parts = sets.ComponentCount();// 8
//
//  约定
//  --------------------------------------------------------------------------
//  * 元素编号是 [0, Count()) 的半开区间；越界抛 ArgumentOutOfRangeException；
//  * Union(a, a) 以及已同集合的合并返回 false，不改变任何状态；
//  * 本类不线程安全：多个线程并发 Find 会同时写 parent（路径压缩），需要
//    调用方自行加锁，或每个线程各自持有一份。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>并查集（Disjoint Set Union）：按大小合并 + 路径压缩，摊还 O(α(n))。</summary>
    /// <remarks>
    /// 集合用有根树表示，根即代表元。构造后每个元素自成一棵单节点树；
    /// Union 把一棵树的根挂到另一棵树的根下，Find 负责把访问路径压平。
    /// </remarks>
    class UnionFind final
    {
    public:
        /// <summary>构造一个包含 <paramref name="count"/> 个单元素集合的并查集。</summary>
        /// <param name="count">元素个数，元素编号为 [0, count)。</param>
        /// <remarks>count 为 0 时得到空并查集，后续所有查询都会因越界而抛出。</remarks>
        explicit UnionFind(SizeType count)
            : parents(count)
            , sizes(count, static_cast<SizeType>(1))
            , componentCount(count)
        {
            // 每个元素自成一棵单节点树：根指向自己。
            for (SizeType index = 0; index < count; ++index)
            {
                parents[index] = index;
            }
        }

        /// <summary>查找元素所在集合的代表元，并对查找路径做压缩。</summary>
        /// <param name="element">元素编号，必须小于 Count()。</param>
        /// <returns>该集合的根节点编号。</returns>
        /// <exception cref="Runtime::ArgumentOutOfRangeException">element 越界。</exception>
        /// <remarks>
        /// 采用两趟迭代：第一趟只读地走到根，第二趟把路径上所有节点的 parent
        /// 直接改成根。相比递归写法不会消耗 O(深度) 的栈帧，因此面对长链也
        /// 不会爆栈；同时首次 Find 就把整条路径压平，后续访问接近 O(1)。
        /// </remarks>
        [[nodiscard]] SizeType Find(SizeType element)
        {
            ValidateElement(element);

            // 第一趟：沿 parent 走到根。根的特征是 parent[root] == root。
            SizeType root = element;
            while (parents[root] != root)
            {
                root = parents[root];
            }

            // 第二趟：把路径上的每个节点直接挂到根上（路径压缩）。
            // 先保存 next 再改写 parent[current]，避免丢失继续上行的指针。
            SizeType current = element;
            while (parents[current] != root)
            {
                const SizeType next = parents[current];
                parents[current] = root;
                current = next;
            }

            return root;
        }

        /// <summary>合并两个元素所在的集合。</summary>
        /// <param name="a">第一个元素编号。</param>
        /// <param name="b">第二个元素编号。</param>
        /// <returns>两个集合原本不同、发生合并时返回 true；已同集合返回 false。</returns>
        /// <exception cref="Runtime::ArgumentOutOfRangeException">a 或 b 越界。</exception>
        /// <remarks>
        /// 按集合大小合并：把较小的树根挂到较大树根下，使树高保持 O(log n)。
        /// 若不做这一步，仅靠路径压缩在某些合并顺序下仍会退化成链。a == b 时
        /// 两个根相同，自然返回 false，无需特殊分支。
        /// </remarks>
        [[nodiscard]] bool Union(SizeType a, SizeType b)
        {
            SizeType rootA = Find(a);
            SizeType rootB = Find(b);
            if (rootA == rootB)
            {
                return false;
            }

            // 保证 rootA 是较大的集合，随后把 rootB 挂到 rootA 下。
            // 用临时变量交换，避免为一处交换引入额外头文件。
            if (sizes[rootA] < sizes[rootB])
            {
                const SizeType temporary = rootA;
                rootA = rootB;
                rootB = temporary;
            }

            parents[rootB] = rootA;
            sizes[rootA] += sizes[rootB];
            // sizes[rootB] 自此失效（rootB 不再是根），读取前必须经 Find 定位根。
            --componentCount;
            return true;
        }

        /// <summary>判断两个元素是否属于同一集合。</summary>
        /// <param name="a">第一个元素编号。</param>
        /// <param name="b">第二个元素编号。</param>
        /// <returns>同集合返回 true，否则返回 false。</returns>
        /// <exception cref="Runtime::ArgumentOutOfRangeException">a 或 b 越界。</exception>
        /// <remarks>比较两个代表元即可；顺带触发路径压缩，后续查询更快。</remarks>
        [[nodiscard]] bool Connected(SizeType a, SizeType b)
        {
            return Find(a) == Find(b);
        }

        /// <summary>获取元素所在集合的元素个数。</summary>
        /// <param name="element">元素编号，必须小于 Count()。</param>
        /// <returns>该集合的大小（含 element 自身）。</returns>
        /// <exception cref="Runtime::ArgumentOutOfRangeException">element 越界。</exception>
        /// <remarks>只有根节点保存有效的大小，所以先 Find 再读 sizes。</remarks>
        [[nodiscard]] SizeType ComponentSize(SizeType element)
        {
            return sizes[Find(element)];
        }

        /// <summary>获取当前连通分量（集合）的数量。</summary>
        /// <returns>互不相交的集合个数；初始等于 Count()，每次成功 Union 减一。</returns>
        /// <remarks>用计数器增量维护，避免每次遍历统计，查询为 O(1)。</remarks>
        [[nodiscard]] SizeType ComponentCount() const noexcept
        {
            return componentCount;
        }

        /// <summary>获取元素总数。</summary>
        /// <returns>构造时传入的 count。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return parents.size();
        }

        /// <summary>把并查集恢复为"每个元素各成一个集合"的初始状态。</summary>
        /// <remarks>
        /// 不释放缓冲区，只重写 parent / size 并重置计数，适合在循环中复用
        /// 同一个对象（例如对多张图的边集反复跑 Kruskal），避免反复分配。
        /// </remarks>
        void Reset() noexcept
        {
            const SizeType count = parents.size();
            for (SizeType index = 0; index < count; ++index)
            {
                parents[index] = index;
                sizes[index] = 1;
            }
            componentCount = count;
        }

    private:
        /// <summary>校验元素编号落在 [0, Count()) 内，否则抛出越界异常。</summary>
        /// <param name="element">待校验的元素编号。</param>
        /// <exception cref="Runtime::ArgumentOutOfRangeException">element 越界。</exception>
        void ValidateElement(SizeType element) const
        {
            // 冷路径：把抛异常收敛到 ThrowHelper 的 noinline 函数里，
            // 使 Find 的热路径只留下一次比较与一次可选调用。
            if (element >= parents.size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("element");
            }
        }

        std::vector<SizeType> parents;   ///< parent[i] 为 i 的父节点；根节点 parent[root] == root。
        std::vector<SizeType> sizes;     ///< 仅根节点有效：该集合的元素个数。
        SizeType componentCount;         ///< 当前集合个数，成功 Union 时自减。
        public:
        /// <summary>初始化父指针（每个元素自成一棵树）。</summary>
        /// <param name="parent">父指针数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>初始化的元素个数。</returns>
        static SizeType Init(UInt32* parent, SizeType count) noexcept
        {
            if (parent == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                parent[index] = static_cast<UInt32>(index);
            }
            return count;
        }
        /// <summary>求所在树的根（路径减半）。</summary>
        /// <param name="parent">父指针数组。</param>
        /// <param name="node">起始结点。</param>
        /// <returns>根结点。</returns>
        static UInt32 Find(UInt32* parent, UInt32 node) noexcept
        {
            while (parent[node] != node)
            {
                parent[node] = parent[parent[node]];
                node = parent[node];
            }
            return node;
        }
        /// <summary>合并两个集合。</summary>
        /// <param name="parent">父指针数组。</param>
        /// <param name="rank">秩数组，可由 InitRank 初始化。</param>
        /// <param name="left">结点一。</param>
        /// <param name="right">结点二。</param>
        /// <returns>原本不在同一集合（发生了合并）返回 true。</returns>
        static bool Union(UInt32* parent, UInt8* rank, UInt32 left, UInt32 right) noexcept
        {
            UInt32 rootLeft = Find(parent, left);
            UInt32 rootRight = Find(parent, right);
            if (rootLeft == rootRight) { return false; }
            if (rank[rootLeft] < rank[rootRight])
            {
                const UInt32 swap = rootLeft;
                rootLeft = rootRight;
                rootRight = swap;
            }
            parent[rootRight] = rootLeft;
            if (rank[rootLeft] == rank[rootRight]) { ++rank[rootLeft]; }
            return true;
        }
        /// <summary>初始化秩数组。</summary>
        /// <param name="rank">秩数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>初始化的元素个数。</returns>
        static SizeType InitRank(UInt8* rank, SizeType count) noexcept
        {
            if (rank == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index) { rank[index] = 0; }
            return count;
        }
        /// <summary>统计集合个数（根结点数量）。</summary>
        /// <param name="parent">父指针数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>集合个数。</returns>
        [[nodiscard]] static SizeType CountRoots(const UInt32* parent, SizeType count) noexcept
        {
            if (parent == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += parent[index] == index ? 1u : 0u;
            }
            return total;
        }
        /// <summary>判断两个结点是否连通。</summary>
        /// <param name="parent">父指针数组。</param>
        /// <param name="left">结点一。</param>
        /// <param name="right">结点二。</param>
        /// <returns>连通返回 true。</returns>
        [[nodiscard]] static bool Connected(UInt32* parent, UInt32 left, UInt32 right) noexcept
        {
            return Find(parent, left) == Find(parent, right);
        }
    };
}
