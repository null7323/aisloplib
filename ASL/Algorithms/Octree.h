#pragma once

// ============================================================================
//  ASL/Algorithms/Octree.h
//  三维八叉树：容量驱动划分、球体/包围盒范围查询、最近邻与 k 近邻
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Algorithms/SpatialIndex.h 已有 KdTree / RTree / Quadtree，覆盖了二维点云与
//  包围盒，但没有三维：图形、点云配准、三维碰撞查询只能退回 O(n) 线性扫描。
//  本文件补上容量驱动的八叉划分，与 Quadtree 使用同一套剪枝思路。
//
//  点类型复用
//  --------------------------------------------------------------------------
//  直接复用 ASL::Numerics::Vector3（X/Y/Z 三个 Float32 分量），不定义第三个
//  三维点结构。每个点额外携带一个 SizeType 用户下标，查询结果返回该下标，
//  因此调用方可以用它回指自己的对象数组。
//
//  失败语义
//  --------------------------------------------------------------------------
//  非有限坐标（NaN / inf）在插入时被拒绝；查询参数含 NaN、半径为负、盒的
//  Min 大于 Max 时直接返回空结果。空树的最近邻返回 false。
//
//  复杂度
//  --------------------------------------------------------------------------
//  插入均摊 O(log n)（深度受 maxDepth 限制）；范围查询为 O(log n + k)，
//  退化输入（全部点重合）因深度上限退化为 O(n)，不会无限分裂。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Numerics/Geometry.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <memory>

namespace ASL::Algorithms
{
    /// <summary>八叉树查询命中：用户下标与到查询点的距离平方。</summary>
    struct OctreeHit final
    {
        /// <summary>插入时提供的用户下标。</summary>
        SizeType UserIndex = 0;
        /// <summary>到查询点的距离平方，单位为坐标单位的平方。</summary>
        Float32 DistanceSquared = 0.0f;
    };

    // ========================================================================
    //  Octree
    // ========================================================================
    /// <summary>容量驱动的三维八叉树，支持范围查询与最近邻。</summary>
    /// <remarks>
    /// 树在插入过程中增量分裂，节点超过 <c>capacity</c> 且未达 <c>maxDepth</c> 时
    /// 把已有点和新点一起按八分重新分配。根节点包围盒固定，插入落在盒外的点会被
    /// 拒绝——这样查询剪枝才有确定的空间边界。
    /// </remarks>
    class Octree final
    {
    private:
        /// <summary>一个树节点。</summary>
        struct Node
        {
            /// <summary>节点中心。</summary>
            Numerics::Vector3 Center;
            /// <summary>节点在三个轴上的半边长。</summary>
            Numerics::Vector3 HalfSize;
            /// <summary>尚未下推到子节点的点。</summary>
            Collections::List<SizeType> Indices;
            /// <summary>八个子节点，按 (x>=c) + 2(y>=c) + 4(z>=c) 编号。</summary>
            std::array<std::unique_ptr<Node>, 8> Children;
        };

        /// <summary>根节点包围盒中心。</summary>
        Numerics::Vector3 center_;
        /// <summary>根节点半边长。</summary>
        Numerics::Vector3 halfSize_;
        /// <summary>单节点容量，超过后分裂。</summary>
        SizeType capacity_;
        /// <summary>最大深度，防止重合点导致无限分裂。</summary>
        SizeType maxDepth_;
        /// <summary>所有已插入点的坐标，按用户下标索引；重复下标会覆盖。</summary>
        Collections::List<Numerics::Vector3> points_;
        /// <summary>根节点。</summary>
        std::unique_ptr<Node> root_;

        /// <summary>判断坐标三分量是否都是有限值。</summary>
        /// <param name="point">待检查点。</param>
        /// <returns>有限返回 true。</returns>
        [[nodiscard]] static bool IsFinite(const Numerics::Vector3& point) noexcept
        {
            return std::isfinite(point.X) && std::isfinite(point.Y) && std::isfinite(point.Z);
        }

        /// <summary>判断点是否落在给定包围盒内（含边界）。</summary>
        /// <param name="point">点。</param>
        /// <param name="center">盒中心。</param>
        /// <param name="half">半边长。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool Contains(const Numerics::Vector3& point,
                                           const Numerics::Vector3& center,
                                           const Numerics::Vector3& half) noexcept
        {
            return point.X >= center.X - half.X && point.X <= center.X + half.X &&
                   point.Y >= center.Y - half.Y && point.Y <= center.Y + half.Y &&
                   point.Z >= center.Z - half.Z && point.Z <= center.Z + half.Z;
        }

        /// <summary>点到盒子的距离平方；点在盒内时为 0。</summary>
        /// <param name="point">点。</param>
        /// <param name="boxCenter">盒中心。</param>
        /// <param name="half">半边长。</param>
        /// <returns>距离平方。</returns>
        [[nodiscard]] static Float32 DistanceSquaredToBox(const Numerics::Vector3& point,
                                                          const Numerics::Vector3& boxCenter,
                                                          const Numerics::Vector3& half) noexcept
        {
            Float32 squared = 0.0f;
            const Float32 axes[3] = {point.X, point.Y, point.Z};
            const Float32 centers[3] = {boxCenter.X, boxCenter.Y, boxCenter.Z};
            const Float32 halves[3] = {half.X, half.Y, half.Z};
            for (int axis = 0; axis < 3; ++axis)
            {
                const Float32 low = centers[axis] - halves[axis];
                const Float32 high = centers[axis] + halves[axis];
                const Float32 delta = (axes[axis] < low) ? (low - axes[axis])
                                    : ((axes[axis] > high) ? (axes[axis] - high) : 0.0f);
                squared += delta * delta;
            }
            return squared;
        }

        /// <summary>计算点在某个节点的八分编号。</summary>
        /// <param name="point">点。</param>
        /// <param name="node">目标节点。</param>
        /// <returns>0~7 的子节点编号。</returns>
        [[nodiscard]] static SizeType Octant(const Numerics::Vector3& point, const Node& node) noexcept
        {
            SizeType index = 0;
            if (point.X >= node.Center.X) { index |= 1u; }
            if (point.Y >= node.Center.Y) { index |= 2u; }
            if (point.Z >= node.Center.Z) { index |= 4u; }
            return index;
        }

        /// <summary>创建新子节点。</summary>
        /// <param name="parent">父节点。</param>
        /// <param name="octant">子节点编号。</param>
        /// <returns>新节点。</returns>
        [[nodiscard]] static std::unique_ptr<Node> MakeChild(const Node& parent, SizeType octant)
        {
            auto child = std::make_unique<Node>();
            child->HalfSize.X = parent.HalfSize.X * 0.5f;
            child->HalfSize.Y = parent.HalfSize.Y * 0.5f;
            child->HalfSize.Z = parent.HalfSize.Z * 0.5f;
            child->Center.X = parent.Center.X + (((octant & 1u) != 0) ? child->HalfSize.X : -child->HalfSize.X);
            child->Center.Y = parent.Center.Y + (((octant & 2u) != 0) ? child->HalfSize.Y : -child->HalfSize.Y);
            child->Center.Z = parent.Center.Z + (((octant & 4u) != 0) ? child->HalfSize.Z : -child->HalfSize.Z);
            return child;
        }

        /// <summary>把超容量的节点分裂一层。</summary>
        /// <param name="node">待分裂节点。</param>
        /// <param name="depth">当前深度。</param>
        void Split(Node& node, SizeType depth)
        {
            if (depth >= maxDepth_ || node.HalfSize.X <= 0.0f ||
                node.HalfSize.Y <= 0.0f || node.HalfSize.Z <= 0.0f)
            {
                return;
            }
            for (SizeType i = 0; i < node.Indices.Count(); ++i)
            {
                const Numerics::Vector3& point = points_[node.Indices[i]];
                const SizeType octant = Octant(point, node);
                if (node.Children[octant] == nullptr)
                {
                    node.Children[octant] = MakeChild(node, octant);
                }
                node.Children[octant]->Indices.Add(node.Indices[i]);
            }
            node.Indices.Clear();
            (void)depth;
        }

        /// <summary>插入一个已确认合法的下标。</summary>
        /// <param name="node">当前节点。</param>
        /// <param name="index">点下标。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>成功返回 true。</returns>
        bool InsertInto(Node& node, SizeType index, SizeType depth)
        {
            const Numerics::Vector3& point = points_[index];
            if (!Contains(point, node.Center, node.HalfSize))
            {
                return false;
            }
            if (node.Children[0] != nullptr || node.Children[1] != nullptr ||
                node.Children[2] != nullptr || node.Children[3] != nullptr ||
                node.Children[4] != nullptr || node.Children[5] != nullptr ||
                node.Children[6] != nullptr || node.Children[7] != nullptr)
            {
                const SizeType octant = Octant(point, node);
                if (node.Children[octant] == nullptr)
                {
                    node.Children[octant] = MakeChild(node, octant);
                }
                return InsertInto(*node.Children[octant], index, depth + 1);
            }

            for (SizeType i = 0; i < node.Indices.Count(); ++i)
            {
                if (node.Indices[i] == index)
                {
                    return true;   // 同一用户下标重复插入：坐标已更新，不重复存储
                }
            }
            node.Indices.Add(index);
            if (node.Indices.Count() > capacity_)
            {
                Split(node, depth);
            }
            return true;
        }

        /// <summary>递归清除某个用户下标在整棵树中的全部残留。</summary>
        /// <param name="node">当前节点。</param>
        /// <param name="index">要清除的用户下标。</param>
        /// <remarks>
        /// 重复插入同一 userIndex 时必须先用新坐标走一遍这条清理：
        /// 旧坐标可能已经随节点分裂下推到另一棵子树里，只在 InsertInto 的
        /// 落点去重会把旧子树里的那份留下，导致同一个下标被查询命中两次。
        /// 清理是幂等的——对从未插入过的下标（Resize 出来的空洞）无副作用。
        /// </remarks>
        void RemoveIndexFromTree(Node& node, SizeType index)
        {
            node.Indices.RemoveAll([index](SizeType value) { return value == index; });
            for (const auto& child : node.Children)
            {
                if (child != nullptr)
                {
                    RemoveIndexFromTree(*child, index);
                }
            }
        }

        /// <summary>收集球形范围内的点。</summary>
        /// <param name="node">当前节点。</param>
        /// <param name="query">球心。</param>
        /// <param name="radiusSquared">半径平方。</param>
        /// <param name="indices">命中下标。</param>
        void CollectSphere(const Node& node, const Numerics::Vector3& query,
                           Float32 radiusSquared, Collections::List<SizeType>& indices) const
        {
            if (DistanceSquaredToBox(query, node.Center, node.HalfSize) > radiusSquared)
            {
                return;
            }
            for (SizeType i = 0; i < node.Indices.Count(); ++i)
            {
                const Numerics::Vector3& point = points_[node.Indices[i]];
                const Float32 dx = point.X - query.X;
                const Float32 dy = point.Y - query.Y;
                const Float32 dz = point.Z - query.Z;
                if (dx * dx + dy * dy + dz * dz <= radiusSquared)
                {
                    indices.Add(node.Indices[i]);
                }
            }
            for (const auto& child : node.Children)
            {
                if (child != nullptr)
                {
                    CollectSphere(*child, query, radiusSquared, indices);
                }
            }
        }

        /// <summary>收集包围盒范围内的点。</summary>
        /// <param name="node">当前节点。</param>
        /// <param name="low">盒下界。</param>
        /// <param name="high">盒上界。</param>
        /// <param name="indices">命中下标。</param>
        void CollectBox(const Node& node, const Numerics::Vector3& low,
                        const Numerics::Vector3& high, Collections::List<SizeType>& indices) const
        {
            const Numerics::Vector3 boxCenter((low.X + high.X) * 0.5f,
                                               (low.Y + high.Y) * 0.5f,
                                               (low.Z + high.Z) * 0.5f);
            const Numerics::Vector3 boxHalf((high.X - low.X) * 0.5f,
                                             (high.Y - low.Y) * 0.5f,
                                             (high.Z - low.Z) * 0.5f);
            if (DistanceSquaredToBox(boxCenter, node.Center, node.HalfSize) >
                boxHalf.X * boxHalf.X + boxHalf.Y * boxHalf.Y + boxHalf.Z * boxHalf.Z)
            {
                return;   // 两盒外接球不相交，必然无交集
            }
            for (SizeType i = 0; i < node.Indices.Count(); ++i)
            {
                const Numerics::Vector3& point = points_[node.Indices[i]];
                if (point.X >= low.X && point.X <= high.X &&
                    point.Y >= low.Y && point.Y <= high.Y &&
                    point.Z >= low.Z && point.Z <= high.Z)
                {
                    indices.Add(node.Indices[i]);
                }
            }
            for (const auto& child : node.Children)
            {
                if (child != nullptr)
                {
                    CollectBox(*child, low, high, indices);
                }
            }
        }

        /// <summary>遍历所有节点与点，收集候选近邻。</summary>
        /// <param name="node">当前节点。</param>
        /// <param name="query">查询点。</param>
        /// <param name="hits">候选结果。</param>
        void CollectCandidates(const Node& node, const Numerics::Vector3& query,
                               Collections::List<OctreeHit>& hits) const
        {
            for (SizeType i = 0; i < node.Indices.Count(); ++i)
            {
                const Numerics::Vector3& point = points_[node.Indices[i]];
                const Float32 dx = point.X - query.X;
                const Float32 dy = point.Y - query.Y;
                const Float32 dz = point.Z - query.Z;
                OctreeHit hit;
                hit.UserIndex = node.Indices[i];
                hit.DistanceSquared = dx * dx + dy * dy + dz * dz;
                hits.Add(hit);
            }
            for (const auto& child : node.Children)
            {
                if (child != nullptr)
                {
                    CollectCandidates(*child, query, hits);
                }
            }
        }

    public:
        /// <summary>构造八叉树。</summary>
        /// <param name="rootCenter">根盒中心。</param>
        /// <param name="rootHalfSize">根盒三个轴的半边长，必须为正。</param>
        /// <param name="nodeCapacity">单节点容量，至少 1。</param>
        /// <param name="maximumDepth">最大深度，至少 1。</param>
        explicit Octree(const Numerics::Vector3& rootCenter,
                        const Numerics::Vector3& rootHalfSize,
                        SizeType nodeCapacity = 8, SizeType maximumDepth = 12)
            : center_(rootCenter)
            , halfSize_(rootHalfSize)
            , capacity_(nodeCapacity < 1 ? 1 : nodeCapacity)
            , maxDepth_(maximumDepth < 1 ? 1 : maximumDepth)
        {
            root_ = std::make_unique<Node>();
            root_->Center = center_;
            root_->HalfSize = halfSize_;
        }

        /// <summary>插入一个点。</summary>
        /// <param name="point">三维坐标。</param>
        /// <param name="userIndex">调用方下标，查询结果中原样返回。</param>
        /// <returns>坐标合法且落在根盒内返回 true。</returns>
        /// <remarks>
        /// 同一 <paramref name="userIndex"/> 再次插入会更新坐标并把点移到正确节点，
        /// 不会出现同一个用户下标命中两次。
        /// </remarks>
        bool Insert(const Numerics::Vector3& point, SizeType userIndex)
        {
            if (!IsFinite(point) || !IsFinite(center_) || !IsFinite(halfSize_) ||
                halfSize_.X <= 0.0f || halfSize_.Y <= 0.0f || halfSize_.Z <= 0.0f)
            {
                return false;
            }
            // 校验全部通过后再改状态：失败插入不能扩大点数组，否则 PointCount()
            // 会把从未进树的点也算进去。
            if (!Contains(point, center_, halfSize_))
            {
                return false;
            }
            // 先清除旧坐标在树中的全部残留，再用新坐标插入；否则同一 userIndex
            // 若在分裂后换到别的八分区，旧子树里那份会留下并被重复命中。
            RemoveIndexFromTree(*root_, userIndex);
            if (userIndex >= points_.Count())
            {
                points_.Resize(userIndex + 1);
            }
            points_[userIndex] = point;
            return InsertInto(*root_, userIndex, 0);
        }

        /// <summary>球形范围查询。</summary>
        /// <param name="query">球心。</param>
        /// <param name="radius">半径，必须非负且有限。</param>
        /// <param name="indices">输出命中下标。</param>
        /// <returns>命中数量。</returns>
        SizeType RangeSphere(const Numerics::Vector3& query, Float32 radius,
                             Collections::List<SizeType>& indices) const
        {
            indices.Clear();
            if (!IsFinite(query) || !std::isfinite(radius) || radius < 0.0f)
            {
                return 0;
            }
            CollectSphere(*root_, query, radius * radius, indices);
            return indices.Count();
        }

        /// <summary>轴对齐包围盒查询。</summary>
        /// <param name="low">盒下界。</param>
        /// <param name="high">盒上界。</param>
        /// <param name="indices">输出命中下标。</param>
        /// <returns>命中数量。</returns>
        SizeType RangeBox(const Numerics::Vector3& low, const Numerics::Vector3& high,
                          Collections::List<SizeType>& indices) const
        {
            indices.Clear();
            if (!IsFinite(low) || !IsFinite(high) ||
                low.X > high.X || low.Y > high.Y || low.Z > high.Z)
            {
                return 0;
            }
            CollectBox(*root_, low, high, indices);
            return indices.Count();
        }

        /// <summary>最近邻查询。</summary>
        /// <param name="query">查询点。</param>
        /// <param name="hit">输出命中。</param>
        /// <returns>树非空且参数合法返回 true。</returns>
        bool Nearest(const Numerics::Vector3& query, OctreeHit& hit) const
        {
            Collections::List<OctreeHit> hits;
            return KNearest(query, 1, hits) && hits.Count() != 0 ? (hit = hits[0], true) : false;
        }

        /// <summary>k 近邻查询，按距离平方升序。</summary>
        /// <param name="query">查询点。</param>
        /// <param name="count">需要的近邻个数。</param>
        /// <param name="hits">输出命中，按距离升序。</param>
        /// <returns>至少找到一个近邻返回 true。</returns>
        /// <remarks>
        /// 先收集全部候选再排序，而不是维护有界堆：实现更简单且结果确定，
        /// 代价是查询时间为 O(n + n log n)。需要大规模高吞吐 KNN 时请用 KdTree。
        /// </remarks>
        bool KNearest(const Numerics::Vector3& query, SizeType count,
                      Collections::List<OctreeHit>& hits) const
        {
            hits.Clear();
            hits.Reserve(count);
            if (!IsFinite(query) || points_.IsEmpty())
            {
                return false;
            }
            Collections::List<OctreeHit> candidates;
            CollectCandidates(*root_, query, candidates);
            std::sort(candidates.Begin(), candidates.End(),
                      [](const OctreeHit& left, const OctreeHit& right)
                      {
                          if (left.DistanceSquared != right.DistanceSquared)
                          {
                              return left.DistanceSquared < right.DistanceSquared;
                          }
                          return left.UserIndex < right.UserIndex;
                      });
            const SizeType limit = (count < candidates.Count()) ? count : candidates.Count();
            for (SizeType i = 0; i < limit; ++i)
            {
                hits.Add(candidates[i]);
            }
            return limit != 0;
        }

        /// <summary>已插入点的数量（按用户下标上限计）。</summary>
        /// <returns>点数组长度。</returns>
        [[nodiscard]] SizeType PointCount() const noexcept
        {
            return points_.Count();
        }
    };
}  // namespace ASL::Algorithms
