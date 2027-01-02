#pragma once

// ============================================================================
//  ASL/Graphics/Bvh.h
//  AABB 包围盒层次（BVH）：构建与最近命中射线遍历
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Graphics/ 下有光栅化、颜色、纹理与计算管线，但没有射线求交加速结构。
//  光线追踪、拾取（picking）、视锥/遮挡查询都需要「一堆 AABB + 最近命中」。
//  本文件用中位数分割构建无隐式内存分配的平坦节点树，射线遍历只做
//  分支与栈操作，适合每帧重建或静态场景复用。
//
//  构建策略
//  --------------------------------------------------------------------------
//  * 每次取节点包围盒最长轴，按盒子中心排序后对半分（中位数分割）；
//  * 叶子最多 4 个盒子，减少遍历分支；
//  * 盒子 min > max 视为非法，Build 直接失败；空输入也返回 false；
//  * 节点与盒子顺序在一次 Build 内确定，构建后只读，可多线程共享遍历。
//
//  遍历语义
//  --------------------------------------------------------------------------
//  * 方向分量为 0 时按「平行于该轴」处理，不会产生除零；
//  * 命中距离是参数 t（`origin + t * direction`，方向不归一化），必须落在
//    [0, maxDistance]；距离相同（1e-5 内）取盒子下标较小者；
//  * 未命中时 primitive 返回 `InvalidPrimitive`，distance 不变；
//  * 法线/材质等信息由调用方按下标从自己的盒子数组取。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Graphics
{
    class Bvh;
    class Frustum;

    /// <summary>用视锥遍历 BVH，把可见盒子下标写入 visible。</summary>
    /// <param name="bvh">包围盒层次。</param>
    /// <param name="frustum">视锥（需已成功构建）。</param>
    /// <param name="visible">输出下标数组。</param>
    /// <param name="capacity">输出容量。</param>
    /// <returns>实际写入的下标数（容量不足时截断）。</returns>
    /// <remarks>定义在 Graphics/Frustum.h；放在这里是为了让 Bvh 声明友元。</remarks>
    [[nodiscard]] SizeType CullBvh(const Bvh& bvh, const Frustum& frustum,
                                   UInt32* visible, SizeType capacity);

    /// <summary>BVH 构建策略。</summary>
    enum class BvhBuildStrategy : UInt8
    {
        /// <summary>最长轴中位数分割（快，质量中等）。</summary>
        Median = 0,
        /// <summary>分箱 SAH（构建慢，查询通常更优）。</summary>
        Sah = 1
    };

    /// <summary>轴对齐包围盒（AABB）。</summary>
    struct BvhAabb final
    {
        /// <summary>最小角。</summary>
        Float32 Min[3] = {0.0f, 0.0f, 0.0f};
        /// <summary>最大角。</summary>
        Float32 Max[3] = {0.0f, 0.0f, 0.0f};
    };

    /// <summary>4 条射线的 SoA 包（按轴存放，便于 4 路同时判定）。</summary>
    struct BvhRayPacket final
    {
        /// <summary>起点，Origin[axis][lane]。</summary>
        Float32 Origin[3][4] = {};
        /// <summary>方向，Direction[axis][lane]（无需归一化，但不能全零）。</summary>
        Float32 Direction[3][4] = {};
        /// <summary>每条射线的最大距离。</summary>
        Float32 MaxDistance[4] = {};
        /// <summary>有效射线数（0~4，超过 4 按 4 处理）。</summary>
        UInt32 Count = 0;
    };

    /// <summary>包内单条射线的命中结果。</summary>
    struct BvhHit final
    {
        /// <summary>盒子下标；未命中为 0xFFFFFFFF。</summary>
        UInt32 Primitive = 0xFFFFFFFFu;
        /// <summary>命中距离（参数 t）。</summary>
        Float32 Distance = 0.0f;
    };

    /// <summary>包围盒层次（最近命中）。</summary>
    class Bvh final
    {
    public:
        /// <summary>函数 <c>CullBvh</c>：按参数完成对应操作。</summary>
        /// <param name="bvh">输入参数 <c>bvh</c>。</param>
        /// <param name="frustum">输入参数 <c>frustum</c>。</param>
        /// <param name="visible">输入参数 <c>visible</c>。</param>
        /// <param name="capacity">输入参数 <c>capacity</c>。</param>
        /// <returns>操作结果。</returns>
        friend SizeType CullBvh(const Bvh& bvh, const Frustum& frustum,
                                UInt32* visible, SizeType capacity);

        /// <summary>未命中哨兵。</summary>
        static constexpr UInt32 InvalidPrimitive = 0xFFFFFFFFu;
        /// <summary>叶子容量。</summary>
        static constexpr UInt32 LeafCapacity = 4;

        /// <summary>构建 BVH（默认中位数分割）。</summary>
        bool Build(const BvhAabb* boxes, SizeType count)
        {
            return Build(boxes, count, BvhBuildStrategy::Median);
        }

        /// <summary>按指定策略构建 BVH。</summary>
        /// <param name="boxes">包围盒数组。</param>
        /// <param name="count">包围盒数量。</param>
        /// <param name="strategy">构建策略。</param>
        /// <returns>输入合法返回 true；否则清空并返回 false。</returns>
        bool Build(const BvhAabb* boxes, SizeType count, BvhBuildStrategy strategy)
        {
            nodes_.clear();
            boxes_.clear();
            indices_.clear();
            count_ = 0;
            depth_ = 0;
            strategy_ = strategy;
            if (boxes == nullptr || count == 0 || count > static_cast<SizeType>(InvalidPrimitive))
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (!IsValid(boxes[i]))
                {
                    return false;
                }
            }
            boxes_.assign(boxes, boxes + count);
            indices_.resize(count);
            for (SizeType i = 0; i < count; ++i)
            {
                indices_[i] = static_cast<UInt32>(i);
            }
            nodes_.reserve(count * 2);
            if (strategy == BvhBuildStrategy::Sah)
            {
                (void)BuildRangeSah(0, static_cast<UInt32>(count), 0);
            }
            else
            {
                (void)BuildRange(0, static_cast<UInt32>(count), 0);
            }
            count_ = count;
            return true;
        }

        /// <summary>盒子数量。</summary>
        [[nodiscard]] SizeType PrimitiveCount() const noexcept { return count_; }

        /// <summary>节点数量。</summary>
        [[nodiscard]] SizeType NodeCount() const noexcept { return nodes_.size(); }

        /// <summary>树深度（根为 1；空树为 0）。</summary>
        [[nodiscard]] SizeType Depth() const noexcept { return depth_; }

        /// <summary>根节点包围盒。</summary>
        [[nodiscard]] const BvhAabb& Bounds() const noexcept
        {
            static const BvhAabb empty;
            return nodes_.empty() ? empty : nodes_[0].Bounds;
        }

        /// <summary>最近一次构建使用的策略。</summary>
        [[nodiscard]] BvhBuildStrategy Strategy() const noexcept { return strategy_; }

        /// <summary>更新一个盒子的几何（拓扑不变）。</summary>
        /// <param name="index">盒子下标。</param>
        /// <param name="box">新包围盒。</param>
        /// <returns>下标合法且盒子有效返回 true。</returns>
        bool UpdateBox(UInt32 index, const BvhAabb& box) noexcept
        {
            if (index >= count_ || !IsValid(box))
            {
                return false;
            }
            boxes_[index] = box;
            return true;
        }

        /// <summary>重算所有节点包围盒（拓扑不变，适用于动态物体）。</summary>
        /// <returns>树非空返回 true。</returns>
        bool Refit() noexcept
        {
            if (nodes_.empty())
            {
                return false;
            }
            // 节点按父先于子的顺序创建，逆序即可先算子再算父。
            for (SizeType i = nodes_.size(); i-- > 0; )
            {
                Node& node = nodes_[i];
                if (node.Count != 0)
                {
                    node.Bounds = boxes_[indices_[node.Start]];
                    for (UInt32 k = 1; k < node.Count; ++k)
                    {
                        node.Bounds = Merge(node.Bounds, boxes_[indices_[node.Start + k]]);
                    }
                }
                else
                {
                    node.Bounds = Merge(nodes_[node.Left].Bounds, nodes_[node.Right].Bounds);
                }
            }
            return true;
        }

        /// <summary>最近命中射线求交。</summary>
        /// <param name="origin">射线起点。</param>
        /// <param name="direction">射线方向（无需归一化，但不能全零）。</param>
        /// <param name="maxDistance">最大命中距离。</param>
        /// <param name="primitive">输出盒子下标。</param>
        /// <param name="distance">输出命中距离。</param>
        /// <returns>命中返回 true；未命中或参数非法返回 false。</returns>
        [[nodiscard]] bool Intersect(const Float32 origin[3], const Float32 direction[3],
                                     Float32 maxDistance, UInt32& primitive,
                                     Float32& distance) const noexcept
        {
            if (nodes_.empty() || origin == nullptr || direction == nullptr
                || (direction[0] == 0.0f && direction[1] == 0.0f && direction[2] == 0.0f)
                || maxDistance < 0.0f)
            {
                return false;
            }
            UInt32 bestPrimitive = InvalidPrimitive;
            Float32 bestDistance = maxDistance;
            if (!Traverse(0, origin, direction, bestDistance, bestPrimitive))
            {
                return false;
            }
            primitive = bestPrimitive;
            distance = bestDistance;
            return true;
        }

        /// <summary>遮挡查询：只判断 [0, maxDistance] 内是否有命中。</summary>
        /// <param name="origin">射线起点。</param>
        /// <param name="direction">射线方向（不能全零）。</param>
        /// <param name="maxDistance">最大距离。</param>
        /// <returns>存在命中返回 true；否则或参数非法返回 false。</returns>
        /// <remarks>
        /// 命中任意一个盒子即可返回，不比较最近距离；阴影/可见性判断应优先用它，
        /// 通常比最近命中遍历更早结束。
        /// </remarks>
        [[nodiscard]] bool IntersectAny(const Float32 origin[3], const Float32 direction[3],
                                        Float32 maxDistance) const noexcept
        {
            if (nodes_.empty() || origin == nullptr || direction == nullptr
                || (direction[0] == 0.0f && direction[1] == 0.0f && direction[2] == 0.0f)
                || maxDistance < 0.0f)
            {
                return false;
            }
            return TraverseAny(0, origin, direction, maxDistance);
        }

        /// <summary>4 路射线包求交（共享遍历，减少重复节点测试）。</summary>
        /// <param name="rays">射线包（Count 个有效通道）。</param>
        /// <param name="hits">输出 4 个通道的命中结果；未命中通道写回 InvalidPrimitive。</param>
        /// <returns>命中通道位掩码（bit i 对应通道 i）。</returns>
        /// <remarks>
        /// 包内射线通常来自相邻像素，经过的节点高度重合；共享一次节点包围盒
        /// 测试比逐条调用 Intersect 少做大量重复工作。方向全零或最大距离为负的
        /// 通道按未命中处理，不影响其他通道。
        /// </remarks>
        [[nodiscard]] UInt8 IntersectPacket(const BvhRayPacket& rays, BvhHit* hits) const noexcept
        {
            if (nodes_.empty() || hits == nullptr || rays.Count == 0)
            {
                return 0;
            }
            UInt32 count = rays.Count;
            if (count > 4)
            {
                count = 4;
            }
            PacketLanes lanes;
            Float32 best[4] = {};
            UInt32 bestPrimitive[4] = {};
            UInt8 active = 0;
            for (UInt32 lane = 0; lane < count; ++lane)
            {
                hits[lane] = BvhHit{};
                bestPrimitive[lane] = InvalidPrimitive;
                for (int axis = 0; axis < 3; ++axis)
                {
                    lanes.Origin[lane][axis] = rays.Origin[axis][lane];
                    lanes.Direction[lane][axis] = rays.Direction[axis][lane];
                }
                const bool degenerate = lanes.Direction[lane][0] == 0.0f
                    && lanes.Direction[lane][1] == 0.0f
                    && lanes.Direction[lane][2] == 0.0f;
                if (degenerate || rays.MaxDistance[lane] < 0.0f)
                {
                    continue;
                }
                active = static_cast<UInt8>(active | (1u << lane));
                best[lane] = rays.MaxDistance[lane];
            }
            if (active == 0)
            {
                return 0;
            }
            UInt8 hitMask = 0;
            const UInt8 rootMask = PacketBoxMask(nodes_[0].Bounds, lanes, count, active, best);
            if (rootMask != 0)
            {
                TraversePacket(0, rootMask, lanes, count, best, bestPrimitive, hitMask);
            }
            for (UInt32 lane = 0; lane < count; ++lane)
            {
                if (bestPrimitive[lane] != InvalidPrimitive)
                {
                    hits[lane].Primitive = bestPrimitive[lane];
                    hits[lane].Distance = best[lane];
                }
            }
            return hitMask;
        }

        /// <summary>按由近到远的顺序访问射线经过的所有叶子盒子。</summary>
        /// <typeparam name="Visitor">bool(UInt32 primitive)，返回 false 中止遍历。</typeparam>
        /// <param name="origin">射线起点。</param>
        /// <param name="direction">射线方向（不能全零）。</param>
        /// <param name="maxDistance">候选盒子的最大进入距离。</param>
        /// <param name="visitor">访问器。</param>
        /// <returns>遍历完成返回 true；参数非法或访问器中止返回 false。</returns>
        /// <remarks>
        /// 只做包围盒筛选，不比较最近命中；调用方在访问器里对真实几何求交。
        /// 用于网格射线查询、可见性收集等需要“候选集合”的场景。
        /// </remarks>
        template <typename Visitor>
        [[nodiscard]] bool ForEachCandidate(const Float32 origin[3], const Float32 direction[3],
                                            Float32 maxDistance, Visitor&& visitor) const
        {
            if (nodes_.empty() || origin == nullptr || direction == nullptr
                || (direction[0] == 0.0f && direction[1] == 0.0f && direction[2] == 0.0f)
                || maxDistance < 0.0f)
            {
                return false;
            }
            Float32 entry = 0.0f;
            if (!IntersectBox(nodes_[0].Bounds, origin, direction, maxDistance, entry))
            {
                return true;
            }
            return TraverseCandidates(0, origin, direction, maxDistance, visitor);
        }

    private:
        /// <summary>候选遍历递归（近子节点优先）。</summary>
        template <typename Visitor>
        [[nodiscard]] bool TraverseCandidates(UInt32 nodeIndex, const Float32 origin[3],
                                              const Float32 direction[3], Float32 limit,
                                              Visitor& visitor) const
        {
            const Node& node = nodes_[nodeIndex];
            Float32 entry = 0.0f;
            if (!IntersectBox(node.Bounds, origin, direction, limit, entry))
            {
                return true;
            }
            if (node.Count != 0)
            {
                for (UInt32 i = 0; i < node.Count; ++i)
                {
                    const UInt32 primitive = indices_[node.Start + i];
                    Float32 hitEntry = 0.0f;
                    if (IntersectBox(boxes_[primitive], origin, direction, limit, hitEntry))
                    {
                        if (!visitor(primitive))
                        {
                            return false;
                        }
                    }
                }
                return true;
            }
            Float32 leftEntry = 0.0f;
            Float32 rightEntry = 0.0f;
            const bool hitLeft = IntersectBox(nodes_[node.Left].Bounds, origin, direction,
                                              limit, leftEntry);
            const bool hitRight = IntersectBox(nodes_[node.Right].Bounds, origin, direction,
                                               limit, rightEntry);
            if (hitLeft && hitRight)
            {
                if (leftEntry <= rightEntry)
                {
                    return TraverseCandidates(node.Left, origin, direction, limit, visitor)
                        && TraverseCandidates(node.Right, origin, direction, limit, visitor);
                }
                return TraverseCandidates(node.Right, origin, direction, limit, visitor)
                    && TraverseCandidates(node.Left, origin, direction, limit, visitor);
            }
            if (hitLeft)
            {
                return TraverseCandidates(node.Left, origin, direction, limit, visitor);
            }
            if (hitRight)
            {
                return TraverseCandidates(node.Right, origin, direction, limit, visitor);
            }
            return true;
        }

        /// <summary>包内射线的标量缓存（避免逐节点从 SoA 取值）。</summary>
        struct PacketLanes final
        {
            Float32 Origin[4][3] = {};
            Float32 Direction[4][3] = {};
        };

        /// <summary>一个节点包围盒对包内各通道的命中掩码。</summary>
        [[nodiscard]] static UInt8 PacketBoxMask(const BvhAabb& box, const PacketLanes& lanes,
                                                 UInt32 count, UInt8 active,
                                                 const Float32* best) noexcept
        {
            UInt8 mask = 0;
            for (UInt32 lane = 0; lane < count; ++lane)
            {
                if ((active & (1u << lane)) == 0)
                {
                    continue;
                }
                Float32 entry = 0.0f;
                if (IntersectBox(box, lanes.Origin[lane], lanes.Direction[lane],
                                 best[lane], entry))
                {
                    mask = static_cast<UInt8>(mask | (1u << lane));
                }
            }
            return mask;
        }

        /// <summary>统计掩码中的通道数。</summary>
        [[nodiscard]] static UInt32 MaskCount(UInt8 mask) noexcept
        {
            UInt32 count = 0;
            while (mask != 0)
            {
                count += static_cast<UInt32>(mask & 1u);
                mask = static_cast<UInt8>(mask >> 1);
            }
            return count;
        }

        /// <summary>节点。</summary>
        struct Node final
        {
            /// <summary>字段 <c>Bounds</c>：保存所属类型的状态。</summary>
            BvhAabb Bounds;
            /// <summary>左子节点（内部节点）。</summary>
            UInt32 Left = InvalidPrimitive;
            /// <summary>右子节点（内部节点）。</summary>
            UInt32 Right = InvalidPrimitive;
            /// <summary>叶子起始（indices_ 下标）。</summary>
            UInt32 Start = 0;
            /// <summary>叶子数量；0 表示内部节点。</summary>
            UInt32 Count = 0;
        };

        /// <summary>盒子是否合法。</summary>
        [[nodiscard]] static bool IsValid(const BvhAabb& box) noexcept
        {
            for (int axis = 0; axis < 3; ++axis)
            {
                if (box.Min[axis] > box.Max[axis])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>合并两个包围盒。</summary>
        [[nodiscard]] static BvhAabb Merge(const BvhAabb& a, const BvhAabb& b) noexcept
        {
            BvhAabb result;
            for (int axis = 0; axis < 3; ++axis)
            {
                result.Min[axis] = (a.Min[axis] < b.Min[axis]) ? a.Min[axis] : b.Min[axis];
                result.Max[axis] = (a.Max[axis] > b.Max[axis]) ? a.Max[axis] : b.Max[axis];
            }
            return result;
        }

        /// <summary>盒子中心在指定轴上的值。</summary>
        [[nodiscard]] static Float32 Center(const BvhAabb& box, int axis) noexcept
        {
            return (box.Min[axis] + box.Max[axis]) * 0.5f;
        }

        /// <summary>包围盒表面积（SAH 代价用）。</summary>
        [[nodiscard]] static Float32 Area(const BvhAabb& box) noexcept
        {
            const Float32 dx = box.Max[0] - box.Min[0];
            const Float32 dy = box.Max[1] - box.Min[1];
            const Float32 dz = box.Max[2] - box.Min[2];
            return 2.0f * (dx * dy + dy * dz + dz * dx);
        }

        /// <summary>递归构建区间 [start, end)。</summary>
        UInt32 BuildRange(UInt32 start, UInt32 end, SizeType depth)
        {
            const UInt32 nodeIndex = static_cast<UInt32>(nodes_.size());
            nodes_.push_back(Node{});
            Node node;
            node.Bounds = boxes_[indices_[start]];
            for (UInt32 i = start + 1; i < end; ++i)
            {
                node.Bounds = Merge(node.Bounds, boxes_[indices_[i]]);
            }
            if (depth + 1 > depth_)
            {
                depth_ = depth + 1;
            }
            if (end - start <= LeafCapacity)
            {
                node.Start = start;
                node.Count = end - start;
                nodes_[nodeIndex] = node;
                return nodeIndex;
            }
            // 最长轴分割。
            int axis = 0;
            Float32 axisLength = node.Bounds.Max[0] - node.Bounds.Min[0];
            for (int candidate = 1; candidate < 3; ++candidate)
            {
                const Float32 length = node.Bounds.Max[candidate] - node.Bounds.Min[candidate];
                if (length > axisLength)
                {
                    axisLength = length;
                    axis = candidate;
                }
            }
            const UInt32 middle = start + (end - start) / 2;
            std::nth_element(indices_.begin() + start, indices_.begin() + middle,
                             indices_.begin() + end, [this, axis](UInt32 left, UInt32 right)
                             {
                                 const Float32 l = Center(boxes_[left], axis);
                                 const Float32 r = Center(boxes_[right], axis);
                                 if (l != r) { return l < r; }
                                 return left < right;
                             });
            node.Left = BuildRange(start, middle, depth + 1);
            node.Right = BuildRange(middle, end, depth + 1);
            nodes_[nodeIndex] = node;
            return nodeIndex;
        }

        /// <summary>分箱 SAH 递归构建（12 个箱，按最长轴逐轴评估）。</summary>
        UInt32 BuildRangeSah(UInt32 start, UInt32 end, SizeType depth)
        {
            const UInt32 nodeIndex = static_cast<UInt32>(nodes_.size());
            nodes_.push_back(Node{});
            Node node;
            node.Bounds = boxes_[indices_[start]];
            for (UInt32 i = start + 1; i < end; ++i)
            {
                node.Bounds = Merge(node.Bounds, boxes_[indices_[i]]);
            }
            if (depth + 1 > depth_)
            {
                depth_ = depth + 1;
            }
            if (end - start <= LeafCapacity)
            {
                node.Start = start;
                node.Count = end - start;
                nodes_[nodeIndex] = node;
                return nodeIndex;
            }

            constexpr UInt32 BinCount = 12;
            int bestAxis = -1;
            Float32 bestCost = 0.0f;
            Float32 bestSplit = 0.0f;
            for (int axis = 0; axis < 3; ++axis)
            {
                Float32 minCenter = 1.0e30f;
                Float32 maxCenter = -1.0e30f;
                for (UInt32 i = start; i < end; ++i)
                {
                    const Float32 center = Center(boxes_[indices_[i]], axis);
                    if (center < minCenter) { minCenter = center; }
                    if (center > maxCenter) { maxCenter = center; }
                }
                const Float32 extent = maxCenter - minCenter;
                if (extent <= 0.0f)
                {
                    continue;
                }
                struct Bin final
                {
                    UInt32 Count = 0;
                    BvhAabb Bounds;
                    bool Used = false;
                };
                Bin bins[BinCount];
                const Float32 scale = static_cast<Float32>(BinCount) / extent;
                for (UInt32 i = start; i < end; ++i)
                {
                    const UInt32 primitive = indices_[i];
                    const Float32 center = Center(boxes_[primitive], axis);
                    UInt32 bin = static_cast<UInt32>((center - minCenter) * scale);
                    if (bin >= BinCount) { bin = BinCount - 1; }
                    ++bins[bin].Count;
                    bins[bin].Bounds = bins[bin].Used
                        ? Merge(bins[bin].Bounds, boxes_[primitive])
                        : boxes_[primitive];
                    bins[bin].Used = true;
                }
                Float32 leftArea[BinCount] = {};
                UInt32 leftCount[BinCount] = {};
                BvhAabb leftBounds;
                bool leftAny = false;
                UInt32 running = 0;
                for (UInt32 bin = 0; bin < BinCount; ++bin)
                {
                    if (bins[bin].Used)
                    {
                        leftBounds = leftAny ? Merge(leftBounds, bins[bin].Bounds) : bins[bin].Bounds;
                        leftAny = true;
                    }
                    running += bins[bin].Count;
                    leftCount[bin] = running;
                    leftArea[bin] = leftAny ? Area(leftBounds) : 0.0f;
                }
                Float32 rightArea[BinCount] = {};
                UInt32 rightCount[BinCount] = {};
                BvhAabb rightBounds;
                bool rightAny = false;
                running = 0;
                for (UInt32 bin = BinCount; bin-- > 0; )
                {
                    if (bins[bin].Used)
                    {
                        rightBounds = rightAny ? Merge(rightBounds, bins[bin].Bounds) : bins[bin].Bounds;
                        rightAny = true;
                    }
                    running += bins[bin].Count;
                    rightCount[bin] = running;
                    rightArea[bin] = rightAny ? Area(rightBounds) : 0.0f;
                }
                for (UInt32 split = 0; split + 1 < BinCount; ++split)
                {
                    if (leftCount[split] == 0 || rightCount[split + 1] == 0)
                    {
                        continue;
                    }
                    const Float32 cost = static_cast<Float32>(leftCount[split]) * leftArea[split]
                        + static_cast<Float32>(rightCount[split + 1]) * rightArea[split + 1];
                    if (bestAxis < 0 || cost < bestCost)
                    {
                        bestAxis = axis;
                        bestCost = cost;
                        bestSplit = minCenter + static_cast<Float32>(split + 1) / scale;
                    }
                }
            }

            SizeType middle = 0;
            if (bestAxis >= 0)
            {
                const auto split = std::partition(indices_.begin() + start, indices_.begin() + end,
                    [this, bestAxis, bestSplit](UInt32 primitive)
                    {
                        return Center(boxes_[primitive], bestAxis) <= bestSplit;
                    });
                middle = static_cast<SizeType>(split - indices_.begin());
            }
            if (middle == 0 || middle == start || middle == end)
            {
                // 所有中心落在同一个分箱：退回最长轴中位数分割。
                int axis = 0;
                Float32 axisLength = node.Bounds.Max[0] - node.Bounds.Min[0];
                for (int candidate = 1; candidate < 3; ++candidate)
                {
                    const Float32 length = node.Bounds.Max[candidate] - node.Bounds.Min[candidate];
                    if (length > axisLength)
                    {
                        axisLength = length;
                        axis = candidate;
                    }
                }
                middle = start + (end - start) / 2;
                std::nth_element(indices_.begin() + start, indices_.begin() + middle,
                                 indices_.begin() + end, [this, axis](UInt32 left, UInt32 right)
                                 {
                                     const Float32 l = Center(boxes_[left], axis);
                                     const Float32 r = Center(boxes_[right], axis);
                                     if (l != r) { return l < r; }
                                     return left < right;
                                 });
            }
            const UInt32 middleIndex = static_cast<UInt32>(middle);
            node.Left = BuildRangeSah(start, middleIndex, depth + 1);
            node.Right = BuildRangeSah(middleIndex, end, depth + 1);
            nodes_[nodeIndex] = node;
            return nodeIndex;
        }

        /// <summary>射线与 AABB 求交，返回进入距离。</summary>
        [[nodiscard]] static bool IntersectBox(const BvhAabb& box, const Float32 origin[3],
                                               const Float32 direction[3], Float32 limit,
                                               Float32& entry) noexcept
        {
            // 变量名不用 near/far：Windows SDK 把它们定义为宏，先包含 Drawing/IO 等头
            // 之后再包含本头会展开成非法记号（实测 include 顺序相关编译失败）。
            Float32 nearDistance = 0.0f;
            Float32 farDistance = limit;
            for (int axis = 0; axis < 3; ++axis)
            {
                if (direction[axis] == 0.0f)
                {
                    if (origin[axis] < box.Min[axis] || origin[axis] > box.Max[axis])
                    {
                        return false;
                    }
                    continue;
                }
                const Float32 inverse = 1.0f / direction[axis];
                Float32 first = (box.Min[axis] - origin[axis]) * inverse;
                Float32 second = (box.Max[axis] - origin[axis]) * inverse;
                if (first > second)
                {
                    const Float32 temporary = first;
                    first = second;
                    second = temporary;
                }
                if (first > nearDistance) { nearDistance = first; }
                if (second < farDistance) { farDistance = second; }
                if (nearDistance > farDistance) { return false; }
            }
            entry = nearDistance;
            return true;
        }

        /// <summary>遍历节点找最近命中。</summary>
        bool Traverse(UInt32 nodeIndex, const Float32 origin[3], const Float32 direction[3],
                      Float32& bestDistance, UInt32& bestPrimitive) const noexcept
        {            const Node& node = nodes_[nodeIndex];
            Float32 entry = 0.0f;
            if (!IntersectBox(node.Bounds, origin, direction, bestDistance, entry))
            {
                return false;
            }
            bool found = false;
            if (node.Count != 0)
            {
                for (UInt32 i = 0; i < node.Count; ++i)
                {
                    const UInt32 primitive = indices_[node.Start + i];
                    Float32 hitDistance = 0.0f;
                    if (!IntersectBox(boxes_[primitive], origin, direction, bestDistance, hitDistance))
                    {
                        continue;
                    }
                    if (hitDistance < bestDistance - 1.0e-5f
                        || (hitDistance <= bestDistance + 1.0e-5f && primitive < bestPrimitive))
                    {
                        bestDistance = hitDistance;
                        bestPrimitive = primitive;
                        found = true;
                    }
                }
                return found;
            }
            // 先访问进入距离较近的子节点，减少无用遍历。
            const Node& leftNode = nodes_[node.Left];
            const Node& rightNode = nodes_[node.Right];
            Float32 leftEntry = 0.0f;
            Float32 rightEntry = 0.0f;
            const bool hitLeft = IntersectBox(leftNode.Bounds, origin, direction, bestDistance, leftEntry);
            const bool hitRight = IntersectBox(rightNode.Bounds, origin, direction, bestDistance, rightEntry);
            if (hitLeft && hitRight)
            {
                if (leftEntry <= rightEntry)
                {
                    found |= Traverse(node.Left, origin, direction, bestDistance, bestPrimitive);
                    found |= Traverse(node.Right, origin, direction, bestDistance, bestPrimitive);
                }
                else
                {
                    found |= Traverse(node.Right, origin, direction, bestDistance, bestPrimitive);
                    found |= Traverse(node.Left, origin, direction, bestDistance, bestPrimitive);
                }
            }
            else if (hitLeft)
            {
                found = Traverse(node.Left, origin, direction, bestDistance, bestPrimitive);
            }
            else if (hitRight)
            {
                found = Traverse(node.Right, origin, direction, bestDistance, bestPrimitive);
            }
            return found;
        }

        /// <summary>遮挡遍历：找到一个命中立即返回。</summary>
        bool TraverseAny(UInt32 nodeIndex, const Float32 origin[3], const Float32 direction[3],
                         Float32 limit) const noexcept
        {
            const Node& node = nodes_[nodeIndex];
            Float32 entry = 0.0f;
            if (!IntersectBox(node.Bounds, origin, direction, limit, entry))
            {
                return false;
            }
            if (node.Count != 0)
            {
                for (UInt32 i = 0; i < node.Count; ++i)
                {
                    if (IntersectBox(boxes_[indices_[node.Start + i]], origin, direction,
                                     limit, entry))
                    {
                        return true;
                    }
                }
                return false;
            }
            const Node& leftNode = nodes_[node.Left];
            const Node& rightNode = nodes_[node.Right];
            Float32 leftEntry = 0.0f;
            Float32 rightEntry = 0.0f;
            const bool hitLeft = IntersectBox(leftNode.Bounds, origin, direction, limit, leftEntry);
            const bool hitRight = IntersectBox(rightNode.Bounds, origin, direction, limit, rightEntry);
            if (hitLeft && hitRight)
            {
                if (leftEntry <= rightEntry)
                {
                    return TraverseAny(node.Left, origin, direction, limit)
                        || TraverseAny(node.Right, origin, direction, limit);
                }
                return TraverseAny(node.Right, origin, direction, limit)
                    || TraverseAny(node.Left, origin, direction, limit);
            }
            if (hitLeft)
            {
                return TraverseAny(node.Left, origin, direction, limit);
            }
            if (hitRight)
            {
                return TraverseAny(node.Right, origin, direction, limit);
            }
            return false;
        }

        /// <summary>包遍历：父节点已确认 nodeMask 命中，直接进入子树。</summary>
        void TraversePacket(UInt32 nodeIndex, UInt8 nodeMask, const PacketLanes& lanes,
                            UInt32 count, Float32 best[4], UInt32 bestPrimitive[4],
                            UInt8& hitMask) const noexcept
        {
            const Node& node = nodes_[nodeIndex];
            if (node.Count != 0)
            {
                for (UInt32 i = 0; i < node.Count; ++i)
                {
                    const UInt32 primitive = indices_[node.Start + i];
                    for (UInt32 lane = 0; lane < count; ++lane)
                    {
                        if ((nodeMask & (1u << lane)) == 0)
                        {
                            continue;
                        }
                        Float32 hitDistance = 0.0f;
                        if (!IntersectBox(boxes_[primitive], lanes.Origin[lane],
                                          lanes.Direction[lane], best[lane], hitDistance))
                        {
                            continue;
                        }
                        if (hitDistance < best[lane] - 1.0e-5f
                            || (hitDistance <= best[lane] + 1.0e-5f
                                && primitive < bestPrimitive[lane]))
                        {
                            best[lane] = hitDistance;
                            bestPrimitive[lane] = primitive;
                            hitMask = static_cast<UInt8>(hitMask | (1u << lane));
                        }
                    }
                }
                return;
            }
            const UInt8 leftMask = PacketBoxMask(nodes_[node.Left].Bounds, lanes, count,
                                                 nodeMask, best);
            const UInt8 rightMask = PacketBoxMask(nodes_[node.Right].Bounds, lanes, count,
                                                  nodeMask, best);
            // 命中通道更多的子树优先，让 best 尽早收紧。
            if (MaskCount(leftMask) >= MaskCount(rightMask))
            {
                if (leftMask != 0)
                {
                    TraversePacket(node.Left, leftMask, lanes, count, best, bestPrimitive, hitMask);
                }
                if (rightMask != 0)
                {
                    TraversePacket(node.Right, rightMask, lanes, count, best, bestPrimitive, hitMask);
                }
            }
            else
            {
                TraversePacket(node.Right, rightMask, lanes, count, best, bestPrimitive, hitMask);
                if (leftMask != 0)
                {
                    TraversePacket(node.Left, leftMask, lanes, count, best, bestPrimitive, hitMask);
                }
            }
        }

        std::vector<BvhAabb> boxes_;
        std::vector<UInt32> indices_;
        std::vector<Node> nodes_;
        SizeType count_ = 0;
        SizeType depth_ = 0;
        BvhBuildStrategy strategy_ = BvhBuildStrategy::Median;
    };
}  // namespace ASL::Graphics
