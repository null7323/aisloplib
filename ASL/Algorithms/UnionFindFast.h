// ASL/Algorithms/UnionFindFast.h
// 并查集（路径减半 + 按秩合并）
#ifndef ASL_ALGORITHMS_UNIONFINDFAST_H
#define ASL_ALGORITHMS_UNIONFINDFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>调用方持有数组的并查集。</summary>
    /// <remarks>
    /// 父指针与秩都由调用方提供，本类只做操作，不分配内存。
    /// 查找用路径减半（隔层指向祖父），一趟就把链压到接近两段；
    /// 合并按秩进行，保证树高是 O(log n)，因此单次操作的摊还代价接近常数。
    /// </remarks>
    class UnionFindFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UnionFindFast() = delete;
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
#endif  // ASL_ALGORITHMS_UNIONFINDFAST_H
