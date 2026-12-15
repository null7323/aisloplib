#pragma once

// ============================================================================
//  ASL/Algorithms/SpatialIndex.h
//  动态空间索引：BoundingBox / KdTree / RTree / Quadtree
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  ASL/Collections 里已有 68 个头（B 树、字典树、区间树、跳表、Roaring
//  Bitmap …），但全部是「一维键」结构：区间树比较的是 [low, high] 的端点，
//  不是平面区域。ASL/Mathematics/ComputationalGeometry.h 只有平面原语与凸包，
//  ASL/Imaging 与 ASL/Graphics 需要「找出所有与某矩形相交的对象」时只能自己
//  写 O(n) 扫描。缺的正是「平面点集 / 包围盒集合 + 区域查询」这一层：
//    * KdTree    —— 点云最近邻 / k 近邻 / 半径 / 矩形查询；
//    * RTree     —— 包围盒集合的重叠查询（STR 批量装载 + 二次分裂增量插入）；
//    * Quadtree  —— 容量驱动的四叉划分，适合点云与稀疏查询。
//  三者都通过 SpatialQueryStats 暴露访问节点数与比较点数，便于调用方（以及
//  单元测试）确认查询确实在做剪枝，而不是退化成线性扫描。
//
//  二维点类型复用
//  --------------------------------------------------------------------------
//  KdTree 的输入与输出点**直接复用** ASL::Mathematics::Point2&lt;Float64&gt;
//  （见 Mathematics/ComputationalGeometry.h，字段为 X 与 Y），本文件不定义
//  第二个平面点类型，避免与 Mathematics::PlanarPoint / Numerics::Vector2 形成
//  互不兼容的第三套点结构。
//
//  内容
//  --------------------------------------------------------------------------
//    SpatialQueryStats —— 查询开销计数器（NodesVisited / PointsCompared）
//    BoundingBox       —— 轴对齐包围盒（包含、相交、平方距离、面积、并集）
//    KdTree            —— 二维 k-d 树（中位数分裂构建，O(n log n)）
//    RTree             —— R 树（STR 批量装载 + Guttman 二次分裂）
//    Quadtree          —— 指针式四叉树（容量分裂 + 深度上限）
//
//  支持范围与失败语义（无异常）
//  --------------------------------------------------------------------------
//  * 全程不抛异常：失败一律用哨兵值表达 —— 索引查询返回 -1 或空 List，
//    Insert 返回 false，统计数据对象保持最后一次查询的计数；
//  * **非有限坐标（NaN / ±inf）在装载阶段被丢弃**：KdTree::Build 与
//    RTree::Build 跳过含 NaN/inf 的点或包围盒，被跳过的元素下标永远不出现在
//    任何查询结果里；Quadtree::Insert 遇到非有限坐标直接返回 false 且不存储；
//  * **非有限或倒序的查询参数被拒绝**：查询点含 NaN/inf、半径为负或 NaN、
//    查询盒含 NaN/inf 或 Min 大于 Max 时立即返回 -1 / 空 List，不做任何遍历
//    （NodesVisited 为 0）；
//  * 面积为 0 的退化包围盒（线段、单点）是**合法**输入，可参与全部查询；
//  * 坐标量级接近 ±1e308 时中点与面积可能溢出为 inf，本模组按「分量不超过
//    约 1e150」设计，不保证该类极端输入的数值正确性；
//  * 距离一律用平方距离比较（避免开方），outDistanceSquared 单位是距离平方。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Mathematics/ComputationalGeometry.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>空间索引内部使用的工具函数，调用方不应依赖其细节。</summary>
    namespace SpatialDetail
    {
        /// <summary>判断坐标是否可参与空间比较（排除 NaN 与正负无穷）。</summary> <param name="value">待检查的坐标分量。</param>
        /// <returns>有限数值返回 true，NaN 或正负无穷返回 false。</returns>
        [[nodiscard]] inline bool IsFinite(Float64 value) noexcept
        { return std::isfinite(value) != 0; }

        /// <summary>安全中点：直接相加会溢出时改用折半求和。</summary> <param name="low">区间下界。</param> <param name="high">区间上界。</param>
        /// <returns>近似中点；两个入参均为有限值时结果有限。</returns>
        [[nodiscard]] inline Float64 Midpoint(Float64 low, Float64 high) noexcept
        {
            const Float64 direct = low + (high - low) * 0.5;
            if (IsFinite(direct)) { return direct; }
            return low * 0.5 + high * 0.5;
        }
    }

    // ========================================================================
    //  SpatialQueryStats
    // ========================================================================
    /// <summary>一次空间查询的开销计数器，用来判断索引是否真的在剪枝。</summary> <remarks>三个索引对两个计数器的定义保持一致：<c>NodesVisited</c> 统计「包围盒
    /// 参与过剪枝判定」的索引节点个数（被整体剪掉的子树不再计入其内部节点）； <c>PointsCompared</c> 统计真正算过距离或做过区域包含判定的数据元素个数，例如 R 树里是叶子条目数、四叉树里是叶子中的点数。
    /// 对 n 个点的最近邻查询，正常工作的 k-d 树应给出 O(log n) 量级的 NodesVisited；若它与 n 同阶，说明结构已退化成线性扫描。</remarks>
    struct SpatialQueryStats final
    {
        /// <summary>被访问（其包围盒参与过剪枝判定）的索引节点个数。</summary>
        Int64 NodesVisited = 0;
        /// <summary>真正参与比较的数据点或叶子条目个数。</summary>
        Int64 PointsCompared = 0;

        /// <summary>把两个计数器清零，便于复用同一个统计对象。</summary>
        void Reset() noexcept
        {
            NodesVisited = 0;
            PointsCompared = 0;
        }

        /// <summary>累加另一个统计对象（多个子查询合并统计时使用）。</summary> <param name="other">被累加的统计对象。</param>
        void Accumulate(const SpatialQueryStats& other) noexcept
        {
            NodesVisited += other.NodesVisited;
            PointsCompared += other.PointsCompared;
        }
    };

    // ========================================================================
    //  BoundingBox
    // ========================================================================
    /// <summary>轴对齐包围盒（AABB）：闭区域 [MinX, MaxX] × [MinY, MaxY]。</summary> <remarks>
    /// 四个分量全部有限且 MinX 不大于 MaxX、MinY 不大于 MaxY 时称为「非空盒」。反序的盒子（Min 大于 Max）在语义上是空盒：Contains 返回 false、
    /// Intersects 返回 false、Area 返回 0、SquaredDistanceTo 返回正无穷。面积为 0 的退化盒（水平/垂直线段或单点）是合法输入，查询按**闭集**语义
    /// 处理 —— 落在边界上的点算作包含，相接的两个盒子算作相交。</remarks>
    struct BoundingBox final
    {
        /// <summary>左边界（X 最小值）。</summary>
        Float64 MinX = 0.0;
        /// <summary>下边界（Y 最小值）。</summary>
        Float64 MinY = 0.0;
        /// <summary>右边界（X 最大值）。</summary>
        Float64 MaxX = 0.0;
        /// <summary>上边界（Y 最大值）。</summary>
        Float64 MaxY = 0.0;

        /// <summary>构造「规范化」空盒（MinX/MinY 为 +inf，MaxX/MaxY 为 -inf）。</summary>
        /// <returns>与任意点做 Include 之后恰好等于该点本身的空盒。</returns>
        [[nodiscard]] static BoundingBox Empty() noexcept
        {
            const Float64 infinity = std::numeric_limits<Float64>::infinity();
            BoundingBox box;
            box.MinX = infinity;
            box.MinY = infinity;
            box.MaxX = -infinity;
            box.MaxY = -infinity;
            return box;
        }

        /// <summary>由中心点与半宽半高构造包围盒。</summary> <param name="centerX">中心横坐标。</param>
        /// <param name="centerY">中心纵坐标。</param> <param name="halfWidth">横向半宽，负值按绝对值处理。</param>
        /// <param name="halfHeight">纵向半高，负值按绝对值处理。</param> <returns>以该点为中心、边长为两倍半宽半高的包围盒。</returns>
        [[nodiscard]] static BoundingBox FromCenter(Float64 centerX, Float64 centerY,
                                                   Float64 halfWidth, Float64 halfHeight) noexcept
        {
            const Float64 width = (halfWidth < 0.0) ? -halfWidth : halfWidth;
            const Float64 height = (halfHeight < 0.0) ? -halfHeight : halfHeight;
            BoundingBox box;
            box.MinX = centerX - width;
            box.MaxX = centerX + width;
            box.MinY = centerY - height;
            box.MaxY = centerY + height;
            return box;
        }

        /// <summary>逐分量取并集（最小外接矩形）。</summary> <param name="first">第一个包围盒。</param>
        /// <param name="second">第二个包围盒。</param> <returns>同时覆盖两个入参的最小包围盒。</returns>
        /// <remarks>入参为空盒时结果等于另一个入参；两个都是空盒时结果仍是空盒。</remarks>
        [[nodiscard]] static BoundingBox Union(const BoundingBox& first,
                                              const BoundingBox& second) noexcept
        {
            BoundingBox box;
            box.MinX = (first.MinX < second.MinX) ? first.MinX : second.MinX;
            box.MinY = (first.MinY < second.MinY) ? first.MinY : second.MinY;
            box.MaxX = (first.MaxX > second.MaxX) ? first.MaxX : second.MaxX;
            box.MaxY = (first.MaxY > second.MaxY) ? first.MaxY : second.MaxY;
            return box;
        }

        /// <summary>横向跨度（MaxX 减 MinX）。</summary> <returns>宽度；空盒返回负值。</returns>
        [[nodiscard]] Float64 Width() const noexcept { return MaxX - MinX; }

        /// <summary>纵向跨度（MaxY 减 MinY）。</summary> <returns>高度；空盒返回负值。</returns>
        [[nodiscard]] Float64 Height() const noexcept { return MaxY - MinY; }

        /// <summary>中心点横坐标。</summary> <returns>MinX 与 MaxX 的中点（大坐标下不会溢出）。</returns>
        [[nodiscard]] Float64 CenterX() const noexcept { return SpatialDetail::Midpoint(MinX, MaxX); }

        /// <summary>中心点纵坐标。</summary> <returns>MinY 与 MaxY 的中点（大坐标下不会溢出）。</returns>
        [[nodiscard]] Float64 CenterY() const noexcept { return SpatialDetail::Midpoint(MinY, MaxY); }

        /// <summary>判断四个分量是否全为有限值。</summary> <returns>不含 NaN 与正负无穷时返回 true。</returns>
        [[nodiscard]] bool IsFinite() const noexcept
        {
            return SpatialDetail::IsFinite(MinX) && SpatialDetail::IsFinite(MinY) &&
                   SpatialDetail::IsFinite(MaxX) && SpatialDetail::IsFinite(MaxY);
        }

        /// <summary>判断是否是反序（空）盒。</summary> <returns>MinX 大于 MaxX 或 MinY 大于 MaxY 时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return MinX > MaxX || MinY > MaxY; }

        /// <summary>判断点是否落在闭盒内（边界算包含）。</summary> <param name="x">点的横坐标。</param> <param name="y">点的纵坐标。</param>
        /// <returns>点在盒内（含边界）返回 true；空盒恒返回 false。</returns> <remarks>坐标为 NaN 时全部比较为 false，因此返回 false，行为确定。</remarks>
        [[nodiscard]] bool Contains(Float64 x, Float64 y) const noexcept
        {
            if (IsEmpty()) { return false; }
            return x >= MinX && x <= MaxX && y >= MinY && y <= MaxY;
        }

        /// <summary>判断另一个包围盒是否被本盒完全包含。</summary> <param name="other">被检查的包围盒。</param>
        /// <returns>other 完全落在本盒内（含边界）返回 true。</returns> <remarks>空盒被任何盒子包含（含空盒本身），即 other 为空时恒返回 true。</remarks>
        [[nodiscard]] bool Contains(const BoundingBox& other) const noexcept
        {
            if (other.IsEmpty()) { return true; }
            if (IsEmpty()) { return false; }
            return other.MinX >= MinX && other.MaxX <= MaxX &&
                   other.MinY >= MinY && other.MaxY <= MaxY;
        }

        /// <summary>判断两个闭盒是否有公共部分（仅边界相接也算相交）。</summary> <param name="other">另一个包围盒。</param>
        /// <returns>存在公共点返回 true；任一为空盒返回 false。</returns>
        [[nodiscard]] bool Intersects(const BoundingBox& other) const noexcept
        {
            if (IsEmpty() || other.IsEmpty()) { return false; }
            return !(other.MinX > MaxX || other.MaxX < MinX ||
                     other.MinY > MaxY || other.MaxY < MinY);
        }

        /// <summary>计算点到本盒的最短平方距离（点在盒内时为 0）。</summary> <param name="x">点的横坐标。</param> <param name="y">点的纵坐标。</param>
        /// <returns>平方距离；空盒返回正无穷。</returns> <remarks>只有减乘运算、不做开方，可直接当作剪枝下界使用。</remarks>
        [[nodiscard]] Float64 SquaredDistanceTo(Float64 x, Float64 y) const noexcept
        {
            if (IsEmpty()) { return std::numeric_limits<Float64>::infinity(); }

            Float64 deltaX = 0.0;
            if (x < MinX) { deltaX = MinX - x; }
            else if (x > MaxX) { deltaX = x - MaxX; }

            Float64 deltaY = 0.0;
            if (y < MinY) { deltaY = MinY - y; }
            else if (y > MaxY) { deltaY = y - MaxY; }

            return deltaX * deltaX + deltaY * deltaY;
        }

        /// <summary>计算盒的面积（宽乘高）。</summary> <returns>面积；空盒或退化盒返回 0。</returns>
        [[nodiscard]] Float64 Area() const noexcept
        {
            if (IsEmpty()) { return 0.0; }
            return Width() * Height();
        }

        /// <summary>按给定边距向四周扩张（负值收缩）。</summary> <param name="margin">外扩边距；NaN 或无穷时不做任何修改。</param>
        /// <remarks>收缩过度会产生空盒而不是报错；对空盒调用不产生任何效果。</remarks>
        void Expand(float margin)
        {
            const Float64 amount = static_cast<Float64>(margin);
            if (!SpatialDetail::IsFinite(amount) || IsEmpty()) { return; }
            MinX -= amount;
            MinY -= amount;
            MaxX += amount;
            MaxY += amount;
        }

        /// <summary>把一个点并入本盒（就地扩张）。</summary> <param name="x">点的横坐标。</param> <param name="y">点的纵坐标。</param>
        /// <remarks>坐标含 NaN/无穷时不并入，行为确定；对空盒调用后恰好等于该点本身。</remarks>
        void Include(Float64 x, Float64 y) noexcept
        {
            if (!SpatialDetail::IsFinite(x) || !SpatialDetail::IsFinite(y)) { return; }
            if (x < MinX) { MinX = x; }
            if (x > MaxX) { MaxX = x; }
            if (y < MinY) { MinY = y; }
            if (y > MaxY) { MaxY = y; }
        }

        /// <summary>把另一个包围盒并入本盒（就地扩张）。</summary> <param name="other">被并入的包围盒。</param>
        /// <remarks>other 为空盒时本盒保持不变，因此可以在循环里安全累加。</remarks>
        void Include(const BoundingBox& other) noexcept
        {
            if (other.IsEmpty()) { return; }
            if (other.MinX < MinX) { MinX = other.MinX; }
            if (other.MinY < MinY) { MinY = other.MinY; }
            if (other.MaxX > MaxX) { MaxX = other.MaxX; }
            if (other.MaxY > MaxY) { MaxY = other.MaxY; }
        }
    };

    // ========================================================================
    //  KdTree
    // ========================================================================
    /// <summary>二维 k-d 树：中位数分裂，支持最近邻、k 近邻、半径与矩形查询。</summary> <remarks>构建是经典的「每层取当前区间中位数 + nth_element 原地划分」：每层对全部
    /// 区间做一次 O(长度) 的扫描与划分，共 O(log n) 层，因此总代价 O(n log n)，不会出现「每层重新排序」的 O(n log²n)。分裂轴取当前区间包围盒较长的一边（相等时取 X 轴），并列时再按
    /// (另一轴, 载荷下标) 决定顺序，因此同一输入必然生成同一棵树，查询结果顺序也是确定的。每个节点缓存子树包围盒，查询据此剪枝。点不重复存储：每个点恰好属于一个节点（存其载荷下标）。</remarks>
    class KdTree final
    {
    private:
        /// <summary>内部条目：坐标 + 调用方载荷下标，便于 nth_element 整体重排。</summary>
        struct Entry final
        {
            /// <summary>点坐标（复用 Mathematics::Point2，字段为 X 与 Y）。</summary>
            Mathematics::Point2<Float64> Point;
            /// <summary>该点在 Build 输入 List 中的原始下标。</summary>
            Int32 Payload = -1;
        };

        /// <summary>树节点：一个条目 + 左右子树 + 子树包围盒。</summary>
        struct Node final
        {
            /// <summary>本节点持有的条目在 entries_ 中的下标。</summary>
            Int32 EntryIndex = -1;
            /// <summary>左子树根节点下标，-1 表示空。</summary>
            Int32 Left = -1;
            /// <summary>右子树根节点下标，-1 表示空。</summary>
            Int32 Right = -1;
            /// <summary>本节点使用的分裂轴（0 = X，1 = Y）。</summary>
            Int32 Axis = 0;
            /// <summary>本节点子树的包围盒，用于剪枝。</summary>
            BoundingBox Bounds;
        };

        /// <summary>所有已索引的点；Build 期间会被 nth_element 原地重排。</summary>
        std::vector<Entry> entries_;
        /// <summary>节点数组，下标稳定，0 不一定是根。</summary>
        std::vector<Node> nodes_;
        /// <summary>根节点下标，-1 表示空树。</summary>
        Int32 rootIndex_ = -1;

        /// <summary>按指定轴比较条目：主轴、次轴、载荷下标，构成全序。</summary> <param name="left">左侧条目。</param>
        /// <param name="right">右侧条目。</param> <param name="axis">主轴（0 = X，1 = Y）。</param>
        /// <returns>left 严格排在 right 之前时返回 true。</returns>
        [[nodiscard]] static bool AxisLess(const Entry& left, const Entry& right, Int32 axis) noexcept
        {
            const Float64 leftPrimary = (axis == 0) ? left.Point.X : left.Point.Y;
            const Float64 rightPrimary = (axis == 0) ? right.Point.X : right.Point.Y;
            if (leftPrimary != rightPrimary) { return leftPrimary < rightPrimary; }
            const Float64 leftSecondary = (axis == 0) ? left.Point.Y : left.Point.X;
            const Float64 rightSecondary = (axis == 0) ? right.Point.Y : right.Point.X;
            if (leftSecondary != rightSecondary) { return leftSecondary < rightSecondary; }
            return left.Payload < right.Payload;
        }

        /// <summary>计算 entries_ 中 [begin, end) 区间的包围盒。</summary> <param name="begin">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）。</param> <returns>覆盖该区间全部点的最小包围盒；空区间返回空盒。</returns>
        [[nodiscard]] BoundingBox BoundsOfRange(SizeType begin, SizeType end) const noexcept
        {
            BoundingBox bounds = BoundingBox::Empty();
            for (SizeType index = begin; index < end; ++index)
            {
                bounds.Include(entries_[index].Point.X, entries_[index].Point.Y);
            }
            return bounds;
        }

        /// <summary>递归构建 [begin, end) 区间对应的子树。</summary> <param name="begin">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）。</param> <returns>子树根节点下标；空区间返回 -1。</returns>
        [[nodiscard]] Int32 BuildRange(SizeType begin, SizeType end)
        {
            if (begin >= end) { return -1; }

            const BoundingBox bounds = BoundsOfRange(begin, end);
            const Int32 axis = (bounds.Width() >= bounds.Height()) ? 0 : 1;
            const SizeType middle = begin + (end - begin) / 2;

            const auto first = entries_.begin() + static_cast<std::ptrdiff_t>(begin);
            const auto last = entries_.begin() + static_cast<std::ptrdiff_t>(end);
            std::nth_element(first, first + static_cast<std::ptrdiff_t>(middle - begin), last,
                             [axis](const Entry& left, const Entry& right) noexcept
                             {
                                 return AxisLess(left, right, axis);
                             });

            const Int32 nodeIndex = static_cast<Int32>(nodes_.size());
            nodes_.push_back(Node{});
            nodes_[static_cast<SizeType>(nodeIndex)].EntryIndex = static_cast<Int32>(middle);
            nodes_[static_cast<SizeType>(nodeIndex)].Axis = axis;
            nodes_[static_cast<SizeType>(nodeIndex)].Bounds = bounds;

            const Int32 leftChild = BuildRange(begin, middle);
            const Int32 rightChild = BuildRange(middle + 1, end);
            nodes_[static_cast<SizeType>(nodeIndex)].Left = leftChild;
            nodes_[static_cast<SizeType>(nodeIndex)].Right = rightChild;
            return nodeIndex;
        }

        /// <summary>最近邻搜索：先近后远，用节点包围盒下界剪枝。</summary> <param name="nodeIndex">当前节点下标，-1 表示空子树。</param>
        /// <param name="queryX">查询点横坐标。</param> <param name="queryY">查询点纵坐标。</param>
        /// <param name="bestDistanceSquared">当前最优平方距离（入参与出参）。</param>
        /// <param name="bestPayload">当前最优载荷下标，-1 表示尚未找到（入参与出参）。</param> <param name="stats">可选计数器，为空指针时不计数。</param>
        void NearestRecursive(Int32 nodeIndex, Float64 queryX, Float64 queryY,
                             Float64& bestDistanceSquared, Int32& bestPayload,
                             SpatialQueryStats* stats) const
        {
            if (nodeIndex < 0) { return; }

            const Node& node = nodes_[static_cast<SizeType>(nodeIndex)];
            if (stats != nullptr) { ++stats->NodesVisited; }
            if (node.Bounds.SquaredDistanceTo(queryX, queryY) > bestDistanceSquared) { return; }

            const Entry& entry = entries_[static_cast<SizeType>(node.EntryIndex)];
            const Float64 deltaX = entry.Point.X - queryX;
            const Float64 deltaY = entry.Point.Y - queryY;
            const Float64 distanceSquared = deltaX * deltaX + deltaY * deltaY;
            if (stats != nullptr) { ++stats->PointsCompared; }
            if (bestPayload < 0 || distanceSquared < bestDistanceSquared ||
                (distanceSquared == bestDistanceSquared && entry.Payload < bestPayload))
            {
                bestDistanceSquared = distanceSquared;
                bestPayload = entry.Payload;
            }

            const Float64 coordinate = (node.Axis == 0) ? queryX : queryY;
            const Float64 splitValue = (node.Axis == 0) ? entry.Point.X : entry.Point.Y;
            const bool goRightFirst = (coordinate >= splitValue);
            NearestRecursive(goRightFirst ? node.Right : node.Left, queryX, queryY,
                             bestDistanceSquared, bestPayload, stats);
            NearestRecursive(goRightFirst ? node.Left : node.Right, queryX, queryY,
                             bestDistanceSquared, bestPayload, stats);
        }

        /// <summary>k 近邻堆的比较器：距离大者、下标大者被视为「更差」。</summary> <param name="left">左侧候选（平方距离, 载荷下标）。</param>
        /// <param name="right">右侧候选（平方距离, 载荷下标）。</param>
        /// <returns>left 排在 right 之前时返回 true，配合 push_heap 得到大顶堆。</returns>
        [[nodiscard]] static bool HeapCompare(const std::pair<Float64, Int32>& left,
                                             const std::pair<Float64, Int32>& right) noexcept
        {
            if (left.first != right.first) { return left.first < right.first; }
            return left.second < right.second;
        }

        /// <summary>k 近邻搜索：用容量为 k 的大顶堆保留当前最优候选。</summary> <param name="nodeIndex">当前节点下标，-1 表示空子树。</param>
        /// <param name="queryX">查询点横坐标。</param> <param name="queryY">查询点纵坐标。</param>
        /// <param name="wanted">要保留的候选个数，必须大于 0。</param> <param name="heap">候选大顶堆，堆顶是当前最差候选。</param>
        /// <param name="stats">可选计数器，为空指针时不计数。</param>
        void KNearestRecursive(Int32 nodeIndex, Float64 queryX, Float64 queryY, SizeType wanted,
                               std::vector<std::pair<Float64, Int32>>& heap,
                               SpatialQueryStats* stats) const
        {
            if (nodeIndex < 0) { return; }

            const Node& node = nodes_[static_cast<SizeType>(nodeIndex)];
            if (stats != nullptr) { ++stats->NodesVisited; }
            if (heap.size() >= wanted && node.Bounds.SquaredDistanceTo(queryX, queryY) > heap.front().first)
            {
                return;
            }

            const Entry& entry = entries_[static_cast<SizeType>(node.EntryIndex)];
            const Float64 deltaX = entry.Point.X - queryX;
            const Float64 deltaY = entry.Point.Y - queryY;
            const Float64 distanceSquared = deltaX * deltaX + deltaY * deltaY;
            if (stats != nullptr) { ++stats->PointsCompared; }

            const std::pair<Float64, Int32> candidate(distanceSquared, entry.Payload);
            if (heap.size() < wanted)
            {
                heap.push_back(candidate);
                std::push_heap(heap.begin(), heap.end(), HeapCompare);
            }
            else if (HeapCompare(candidate, heap.front()))
            {
                std::pop_heap(heap.begin(), heap.end(), HeapCompare);
                heap.back() = candidate;
                std::push_heap(heap.begin(), heap.end(), HeapCompare);
            }

            const Float64 coordinate = (node.Axis == 0) ? queryX : queryY;
            const Float64 splitValue = (node.Axis == 0) ? entry.Point.X : entry.Point.Y;
            const bool goRightFirst = (coordinate >= splitValue);
            KNearestRecursive(goRightFirst ? node.Right : node.Left, queryX, queryY, wanted, heap, stats);
            KNearestRecursive(goRightFirst ? node.Left : node.Right, queryX, queryY, wanted, heap, stats);
        }

        /// <summary>半径查询的单点判定遍历，按「节点、左、右」前序追加结果。</summary> <param name="nodeIndex">当前节点下标，-1 表示空子树。</param>
        /// <param name="queryX">圆心横坐标。</param> <param name="queryY">圆心纵坐标。</param>
        /// <param name="radiusSquared">半径的平方。</param> <param name="result">结果载荷下标列表（闭圆盘，距离等于半径算命中）。</param>
        /// <param name="stats">可选计数器，为空指针时不计数。</param>
        void RadiusRecursive(Int32 nodeIndex, Float64 queryX, Float64 queryY, Float64 radiusSquared,
                             Collections::List<Int32>& result, SpatialQueryStats* stats) const
        {
            if (nodeIndex < 0) { return; }

            const Node& node = nodes_[static_cast<SizeType>(nodeIndex)];
            if (stats != nullptr) { ++stats->NodesVisited; }
            if (node.Bounds.SquaredDistanceTo(queryX, queryY) > radiusSquared) { return; }

            const Entry& entry = entries_[static_cast<SizeType>(node.EntryIndex)];
            const Float64 deltaX = entry.Point.X - queryX;
            const Float64 deltaY = entry.Point.Y - queryY;
            if (stats != nullptr) { ++stats->PointsCompared; }
            if (deltaX * deltaX + deltaY * deltaY <= radiusSquared) { result.Add(entry.Payload); }

            RadiusRecursive(node.Left, queryX, queryY, radiusSquared, result, stats);
            RadiusRecursive(node.Right, queryX, queryY, radiusSquared, result, stats);
        }

        /// <summary>矩形查询的遍历，按「节点、左、右」前序追加结果。</summary> <param name="nodeIndex">当前节点下标，-1 表示空子树。</param>
        /// <param name="box">查询包围盒（闭区域）。</param> <param name="result">结果载荷下标列表。</param>
        /// <param name="stats">可选计数器，为空指针时不计数。</param>
        void RangeRecursive(Int32 nodeIndex, const BoundingBox& box,
                            Collections::List<Int32>& result, SpatialQueryStats* stats) const
        {
            if (nodeIndex < 0) { return; }

            const Node& node = nodes_[static_cast<SizeType>(nodeIndex)];
            if (stats != nullptr) { ++stats->NodesVisited; }
            if (!node.Bounds.Intersects(box)) { return; }

            const Entry& entry = entries_[static_cast<SizeType>(node.EntryIndex)];
            if (stats != nullptr) { ++stats->PointsCompared; }
            if (box.Contains(entry.Point.X, entry.Point.Y)) { result.Add(entry.Payload); }

            RangeRecursive(node.Left, box, result, stats);
            RangeRecursive(node.Right, box, result, stats);
        }

    public:
        /// <summary>构造空树（尚未装载任何点）。</summary>
        KdTree() noexcept = default;

        /// <summary>清空并重新构建索引；输入中非有限的点会被丢弃。</summary> <param name="points">待索引的点集，载荷下标即元素在该 List 中的下标。</param>
        /// <remarks>复杂度 O(n log n)。坐标含 NaN 或正负无穷的点不进入索引，其下标也不会出现在任何查询结果里；重复点、共线点无需特殊处理。
        /// 构建使用递归，深度为 O(log n)，n 到 1e7 量级也不会栈溢出。</remarks>
        void Build(const Collections::List<Mathematics::Point2<Float64>>& points)
        {
            Clear();
            const SizeType total = points.Count();
            entries_.reserve(total);
            for (SizeType index = 0; index < total; ++index)
            {
                const Mathematics::Point2<Float64>& point = points[index];
                if (!SpatialDetail::IsFinite(point.X) || !SpatialDetail::IsFinite(point.Y)) { continue; }
                Entry entry;
                entry.Point = point;
                entry.Payload = static_cast<Int32>(index);
                entries_.push_back(entry);
            }

            if (entries_.empty())
            {
                entries_.clear();
                return;
            }

            nodes_.reserve(entries_.size());
            rootIndex_ = BuildRange(0, entries_.size());
        }

        /// <summary>最近邻查询。</summary> <param name="x">查询点横坐标。</param> <param name="y">查询点纵坐标。</param>
        /// <param name="outDistanceSquared">输出：最近点的平方距离；无结果时置为正无穷。</param>
        /// <returns>最近点的载荷下标；空树或查询点含 NaN/无穷时返回 -1。</returns> <remarks>距离并列时取载荷下标较小者，因此结果与遍历顺序无关。</remarks>
        [[nodiscard]] Int32 NearestNeighbor(Float64 x, Float64 y, Float64& outDistanceSquared) const
        {
            SpatialQueryStats stats;
            return NearestNeighbor(x, y, outDistanceSquared, stats);
        }

        /// <summary>带开销统计的最近邻查询。</summary> <param name="x">查询点横坐标。</param> <param name="y">查询点纵坐标。</param>
        /// <param name="outDistanceSquared">输出：最近点的平方距离；无结果时置为正无穷。</param>
        /// <param name="stats">输出：本次查询访问的节点数与比较的点数。</param> <returns>最近点的载荷下标；空树或查询点含 NaN/无穷时返回 -1。</returns>
        [[nodiscard]] Int32 NearestNeighbor(Float64 x, Float64 y, Float64& outDistanceSquared,
                                            SpatialQueryStats& stats) const
        {
            outDistanceSquared = std::numeric_limits<Float64>::infinity();
            stats.Reset();
            if (rootIndex_ < 0 || !SpatialDetail::IsFinite(x) || !SpatialDetail::IsFinite(y)) { return -1; }

            Float64 bestDistanceSquared = std::numeric_limits<Float64>::infinity();
            Int32 bestPayload = -1;
            NearestRecursive(rootIndex_, x, y, bestDistanceSquared, bestPayload, &stats);
            outDistanceSquared = bestDistanceSquared;
            return bestPayload;
        }

        /// <summary>k 近邻查询。</summary> <param name="x">查询点横坐标。</param> <param name="y">查询点纵坐标。</param>
        /// <param name="count">想要返回的个数；小于等于 0 时返回空列表。</param> <returns>按平方距离升序排列的载荷下标；点数不足时返回全部点。</returns>
        /// <remarks>距离并列时按载荷下标升序，顺序完全确定。</remarks>
        [[nodiscard]] Collections::List<Int32> KNearestNeighbors(Float64 x, Float64 y, Int32 count) const
        {
            SpatialQueryStats stats;
            return KNearestNeighbors(x, y, count, stats);
        }

        /// <summary>带开销统计的 k 近邻查询。</summary> <param name="x">查询点横坐标。</param> <param name="y">查询点纵坐标。</param>
        /// <param name="count">想要返回的个数；小于等于 0 时返回空列表。</param> <param name="stats">输出：本次查询访问的节点数与比较的点数。</param>
        /// <returns>按平方距离升序排列的载荷下标；空树或查询点非法时返回空列表。</returns>
        [[nodiscard]] Collections::List<Int32> KNearestNeighbors(Float64 x, Float64 y, Int32 count,
                                                                SpatialQueryStats& stats) const
        {
            Collections::List<Int32> result;
            stats.Reset();
            if (rootIndex_ < 0 || count <= 0 || !SpatialDetail::IsFinite(x) || !SpatialDetail::IsFinite(y))
            { return result; }

            const SizeType wanted = static_cast<SizeType>(count);
            std::vector<std::pair<Float64, Int32>> heap;
            heap.reserve((wanted < entries_.size()) ? wanted : entries_.size());
            KNearestRecursive(rootIndex_, x, y, wanted, heap, &stats);

            std::sort(heap.begin(), heap.end(), HeapCompare);
            result.Reserve(heap.size());
            for (const std::pair<Float64, Int32>& candidate : heap) { result.Add(candidate.second); }
            return result;
        }

        /// <summary>半径查询（闭圆盘，距离等于半径算命中）。</summary> <param name="x">圆心横坐标。</param> <param name="y">圆心纵坐标。</param>
        /// <param name="radius">半径；为负或为 NaN 时返回空列表。</param> <returns>圆盘内全部点的载荷下标，按树的前序遍历顺序排列。</returns>
        /// <remarks>顺序取决于树结构，对同一输入与同一查询完全确定，但没有按距离排序。</remarks>
        [[nodiscard]] Collections::List<Int32> RadiusSearch(Float64 x, Float64 y, Float64 radius) const
        {
            SpatialQueryStats stats;
            return RadiusSearch(x, y, radius, stats);
        }

        /// <summary>带开销统计的半径查询。</summary> <param name="x">圆心横坐标。</param> <param name="y">圆心纵坐标。</param>
        /// <param name="radius">半径；为负或为 NaN 时返回空列表。</param> <param name="stats">输出：本次查询访问的节点数与比较的点数。</param>
        /// <returns>圆盘内全部点的载荷下标；顺序确定但未按距离排序。</returns>
        [[nodiscard]] Collections::List<Int32> RadiusSearch(Float64 x, Float64 y, Float64 radius,
                                                           SpatialQueryStats& stats) const
        {
            Collections::List<Int32> result;
            stats.Reset();
            if (rootIndex_ < 0 || !SpatialDetail::IsFinite(x) || !SpatialDetail::IsFinite(y) ||
                std::isnan(radius) || radius < 0.0)
            { return result; }

            RadiusRecursive(rootIndex_, x, y, radius * radius, result, &stats);
            return result;
        }

        /// <summary>矩形区域查询（闭区域，边界上的点算命中）。</summary> <param name="box">查询包围盒；为空盒或含 NaN/无穷时返回空列表。</param>
        /// <returns>落在盒内的全部点的载荷下标，按树的前序遍历顺序排列。</returns>
        [[nodiscard]] Collections::List<Int32> RangeSearch(const BoundingBox& box) const
        {
            SpatialQueryStats stats;
            return RangeSearch(box, stats);
        }

        /// <summary>带开销统计的矩形区域查询。</summary> <param name="box">查询包围盒；为空盒或含 NaN/无穷时返回空列表。</param>
        /// <param name="stats">输出：本次查询访问的节点数与比较的点数。</param> <returns>落在盒内的全部点的载荷下标；顺序确定但未排序。</returns>
        [[nodiscard]] Collections::List<Int32> RangeSearch(const BoundingBox& box,
                                                          SpatialQueryStats& stats) const
        {
            Collections::List<Int32> result;
            stats.Reset();
            if (rootIndex_ < 0 || !box.IsFinite() || box.IsEmpty()) { return result; }

            RangeRecursive(rootIndex_, box, result, &stats);
            return result;
        }

        /// <summary>已索引的点数（不含 Build 时因非有限坐标被丢弃的点）。</summary> <returns>点个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>判断索引是否为空。</summary> <returns>没有任何已索引点时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return entries_.empty(); }

        /// <summary>整棵树的最小外接矩形。</summary> <returns>覆盖全部已索引点的包围盒；空树返回 BoundingBox::Empty()。</returns>
        [[nodiscard]] BoundingBox Bounds() const noexcept
        {
            if (rootIndex_ < 0) { return BoundingBox::Empty(); }
            return nodes_[static_cast<SizeType>(rootIndex_)].Bounds;
        }

        /// <summary>释放索引内容并回到空树状态（保留已分配的容量）。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            nodes_.clear();
            rootIndex_ = -1;
        }
    };

    // ========================================================================
    //  RTree
    // ========================================================================
    /// <summary>R 树：包围盒集合的重叠查询，Build 使用 STR（Sort-Tile-Recursive）批量装载。</summary> <remarks>
    /// 装载：<c>Build</c> 采用 STR —— 先按包围盒中心 X 排序、切成 S 个竖直薄片（S 为分组数目的上取整平方根），每片内再按中心 Y 排序，然后按
    /// MaxEntriesPerNode 顺序分组；上层对子节点包围盒的中心重复同样过程，直到只剩一个根节点。总代价 O(n log n)，节点填充率通常优于逐个插入。
    /// 分裂：节点溢出时执行 Guttman 的**二次分裂** —— 先选出「死区面积最大」的一对条目作种子，再反复挑出「两组扩张面积差最大」的条目分给扩张较小的一
    /// 组，并强制满足 MinEntriesPerNode 的最小填充。批量装载不会产生溢出节点，所以二次分裂由 <c>Insert</c>（STR 之外额外提供的增量插入）触发，沿父链向上传播，必要时长高根节点。
    /// 查询自顶向下剪枝：与查询盒不相交的子树整体跳过，所以 <c>SpatialQueryStats::NodesVisited</c> 远小于节点总数。</remarks>
    class RTree final
    {
    private:
        /// <summary>叶子条目：用户包围盒 + 载荷下标。</summary>
        struct Item final
        {
            /// <summary>用户提供的包围盒。</summary>
            BoundingBox Bounds;
            /// <summary>该条目在条目数组中的下标，也就是查询返回的载荷。</summary>
            Int32 Payload = -1;
        };

        /// <summary>树节点：叶子装条目下标，内部节点装子节点下标。</summary>
        struct Node final
        {
            /// <summary>本节点覆盖的最小外接矩形。</summary>
            BoundingBox Bounds;
            /// <summary>父节点下标，根为 -1。</summary>
            Int32 Parent = -1;
            /// <summary>层号：叶子为 0，根最大。</summary>
            Int32 Level = 0;
            /// <summary>叶子持有的条目下标（非叶子为空）。</summary>
            std::vector<Int32> Items;
            /// <summary>内部节点持有的子节点下标（叶子为空）。</summary>
            std::vector<Int32> Children;
        };

        /// <summary>全部叶子条目，载荷下标即条目数组下标。</summary>
        std::vector<Item> items_;
        /// <summary>节点数组，下标稳定。</summary>
        std::vector<Node> nodes_;
        /// <summary>根节点下标，-1 表示空树。</summary>
        Int32 rootIndex_ = -1;
        /// <summary>每个节点最多容纳的条目数（实际生效值不小于 2）。</summary>
        Int32 maxEntries_ = 16;
        /// <summary>每个节点至少容纳的条目数（实际生效值夹在 [1, 容量/2]）。</summary>
        Int32 minEntries_ = 8;

        /// <summary>实际生效的节点容量：至少 2，否则分裂无法推进。</summary> <returns>节点容量。</returns>
        [[nodiscard]] Int32 Capacity() const noexcept { return (maxEntries_ < 2) ? 2 : maxEntries_; }

        /// <summary>实际生效的最小填充：夹在 [1, 容量/2] 之间。</summary> <returns>最小条目数。</returns>
        [[nodiscard]] Int32 Minimum() const noexcept
        {
            const Int32 half = Capacity() / 2;
            if (minEntries_ < 1) { return 1; }
            return (minEntries_ > half) ? half : minEntries_;
        }

        /// <summary>取条目或子节点的包围盒。</summary> <param name="index">条目下标（leaf 为 true）或子节点下标（leaf 为 false）。</param>
        /// <param name="leaf">true 表示 index 是条目下标。</param> <returns>对应的包围盒引用。</returns>
        [[nodiscard]] const BoundingBox& BoxOf(Int32 index, bool leaf) const noexcept
        {
            return leaf ? items_[static_cast<SizeType>(index)].Bounds
                        : nodes_[static_cast<SizeType>(index)].Bounds;
        }

        /// <summary>计算一组条目或子节点的最小外接矩形。</summary> <param name="group">下标组。</param>
        /// <param name="leaf">true 表示组内是条目下标。</param> <returns>最小外接矩形；空组返回空盒。</returns>
        [[nodiscard]] BoundingBox BoundsOfGroup(const std::vector<Int32>& group, bool leaf) const noexcept
        {
            BoundingBox bounds = BoundingBox::Empty();
            for (Int32 index : group) { bounds.Include(BoxOf(index, leaf)); }
            return bounds;
        }

        /// <summary>沿父链向上重算包围盒（自底向上逐层并集）。</summary> <param name="nodeIndex">起始节点下标，-1 表示已到顶端。</param>
        void RefreshUpward(Int32 nodeIndex) noexcept
        {
            while (nodeIndex >= 0)
            {
                Node& node = nodes_[static_cast<SizeType>(nodeIndex)];
                const bool leaf = node.Children.empty();
                node.Bounds = leaf ? BoundsOfGroup(node.Items, true) : BoundsOfGroup(node.Children, false);
                nodeIndex = node.Parent;
            }
        }

        /// <summary>自顶向下选择插入代价最小的叶子。</summary> <param name="startIndex">起始节点（通常是根）。</param>
        /// <param name="box">待插入的包围盒。</param> <returns>选中的叶子节点下标。</returns>
        [[nodiscard]] Int32 ChooseLeaf(Int32 startIndex, const BoundingBox& box) const noexcept
        {
            Int32 current = startIndex;
            while (!nodes_[static_cast<SizeType>(current)].Children.empty())
            {
                const Node& node = nodes_[static_cast<SizeType>(current)];
                Int32 best = -1;
                Float64 bestGrowth = 0.0;
                Float64 bestArea = 0.0;
                for (Int32 child : node.Children)
                {
                    const BoundingBox& childBounds = nodes_[static_cast<SizeType>(child)].Bounds;
                    const Float64 growth = BoundingBox::Union(childBounds, box).Area() - childBounds.Area();
                    const Float64 area = childBounds.Area();
                    if (best < 0 || growth < bestGrowth || (growth == bestGrowth && area < bestArea))
                    {
                        best = child;
                        bestGrowth = growth;
                        bestArea = area;
                    }
                }
                current = best;
            }
            return current;
        }

        /// <summary>Guttman 二次分裂：把一组下标分成两个满足最小填充的组。</summary> <param name="group">待划分的下标组，长度至少为 2。</param>
        /// <param name="leaf">true 表示组内是条目下标。</param> <param name="firstGroup">输出：第一组。</param>
        /// <param name="secondGroup">输出：第二组。</param>
        void QuadraticSplit(const std::vector<Int32>& group, bool leaf,
                            std::vector<Int32>& firstGroup, std::vector<Int32>& secondGroup) const
        {
            firstGroup.clear();
            secondGroup.clear();
            const SizeType count = group.size();
            if (count == 0) { return; }
            if (count == 1)
            {
                firstGroup.push_back(group[0]);
                return;
            }

            SizeType seedFirst = 0;
            SizeType seedSecond = 1;
            Float64 worstWaste = -std::numeric_limits<Float64>::infinity();
            for (SizeType first = 0; first + 1 < count; ++first)
            {
                for (SizeType second = first + 1; second < count; ++second)
                {
                    const BoundingBox& firstBox = BoxOf(group[first], leaf);
                    const BoundingBox& secondBox = BoxOf(group[second], leaf);
                    const Float64 waste = BoundingBox::Union(firstBox, secondBox).Area() -
                                          firstBox.Area() - secondBox.Area();
                    if (waste > worstWaste)
                    {
                        worstWaste = waste;
                        seedFirst = first;
                        seedSecond = second;
                    }
                }
            }

            BoundingBox firstBounds = BoxOf(group[seedFirst], leaf);
            BoundingBox secondBounds = BoxOf(group[seedSecond], leaf);
            firstGroup.push_back(group[seedFirst]);
            secondGroup.push_back(group[seedSecond]);

            std::vector<Int32> remaining;
            remaining.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                if (index != seedFirst && index != seedSecond) { remaining.push_back(group[index]); }
            }

            const SizeType minimum = static_cast<SizeType>(Minimum());
            while (!remaining.empty())
            {
                if (firstGroup.size() + remaining.size() <= minimum)
                {
                    for (Int32 index : remaining)
                    {
                        firstGroup.push_back(index);
                        firstBounds.Include(BoxOf(index, leaf));
                    }
                    return;
                }
                if (secondGroup.size() + remaining.size() <= minimum)
                {
                    for (Int32 index : remaining)
                    {
                        secondGroup.push_back(index);
                        secondBounds.Include(BoxOf(index, leaf));
                    }
                    return;
                }

                SizeType best = 0;
                Float64 bestDifference = -1.0;
                bool bestToFirst = true;
                for (SizeType index = 0; index < remaining.size(); ++index)
                {
                    const BoundingBox& box = BoxOf(remaining[index], leaf);
                    const Float64 firstGrowth = BoundingBox::Union(firstBounds, box).Area() - firstBounds.Area();
                    const Float64 secondGrowth = BoundingBox::Union(secondBounds, box).Area() - secondBounds.Area();
                    const Float64 difference = std::fabs(firstGrowth - secondGrowth);
                    if (difference > bestDifference)
                    {
                        bestDifference = difference;
                        best = index;
                        bestToFirst = (firstGrowth <= secondGrowth);
                    }
                }

                const Int32 picked = remaining[best];
                const BoundingBox& pickedBox = BoxOf(picked, leaf);
                if (bestToFirst)
                {
                    firstGroup.push_back(picked);
                    firstBounds.Include(pickedBox);
                }
                else
                {
                    secondGroup.push_back(picked);
                    secondBounds.Include(pickedBox);
                }
                remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(best));
            }
        }

        /// <summary>分裂一个溢出节点，并把新节点挂到父链上、必要时长高根。</summary> <param name="nodeIndex">溢出节点下标，调用前其条目数已超过容量。</param>
        void SplitNode(Int32 nodeIndex)
        {
            const Int32 parent = nodes_[static_cast<SizeType>(nodeIndex)].Parent;
            const bool leaf = nodes_[static_cast<SizeType>(nodeIndex)].Children.empty();
            const std::vector<Int32> group = leaf ? nodes_[static_cast<SizeType>(nodeIndex)].Items
                                                  : nodes_[static_cast<SizeType>(nodeIndex)].Children;

            std::vector<Int32> firstGroup;
            std::vector<Int32> secondGroup;
            QuadraticSplit(group, leaf, firstGroup, secondGroup);

            if (leaf) { nodes_[static_cast<SizeType>(nodeIndex)].Items = firstGroup; }
            else
            {
                nodes_[static_cast<SizeType>(nodeIndex)].Children = firstGroup;
            }
            nodes_[static_cast<SizeType>(nodeIndex)].Bounds = BoundsOfGroup(firstGroup, leaf);

            Node sibling;
            sibling.Parent = parent;
            sibling.Level = nodes_[static_cast<SizeType>(nodeIndex)].Level;
            if (leaf) { sibling.Items = secondGroup; }
            else
            {
                sibling.Children = secondGroup;
            }
            sibling.Bounds = BoundsOfGroup(secondGroup, leaf);
            nodes_.push_back(std::move(sibling));
            const Int32 siblingIndex = static_cast<Int32>(nodes_.size() - 1);

            if (!leaf)
            {
                for (Int32 child : nodes_[static_cast<SizeType>(siblingIndex)].Children)
                {
                    nodes_[static_cast<SizeType>(child)].Parent = siblingIndex;
                }
            }

            if (parent < 0)
            {
                Node newRoot;
                newRoot.Parent = -1;
                newRoot.Level = nodes_[static_cast<SizeType>(nodeIndex)].Level + 1;
                newRoot.Children.push_back(nodeIndex);
                newRoot.Children.push_back(siblingIndex);
                newRoot.Bounds = BoundingBox::Union(nodes_[static_cast<SizeType>(nodeIndex)].Bounds,
                                                   nodes_[static_cast<SizeType>(siblingIndex)].Bounds);
                nodes_.push_back(std::move(newRoot));
                rootIndex_ = static_cast<Int32>(nodes_.size() - 1);
                nodes_[static_cast<SizeType>(nodeIndex)].Parent = rootIndex_;
                nodes_[static_cast<SizeType>(siblingIndex)].Parent = rootIndex_;
                return;
            }

            nodes_[static_cast<SizeType>(parent)].Children.push_back(siblingIndex);
            nodes_[static_cast<SizeType>(parent)].Bounds.Include(nodes_[static_cast<SizeType>(siblingIndex)].Bounds);
            if (static_cast<Int32>(nodes_[static_cast<SizeType>(parent)].Children.size()) > Capacity())
            {
                SplitNode(parent);
                return;
            }
            RefreshUpward(nodes_[static_cast<SizeType>(parent)].Parent);
        }

        /// <summary>STR 打包：按中心排序后把一组下标切成每组不超过容量的块。</summary>
        /// <typeparam name="TBoundsOf">下标到包围盒的取值器（lambda）。</typeparam> <param name="source">待分组的下标序列。</param>
        /// <param name="boundsOf">给出某个下标对应包围盒的取值器。</param> <returns>分组结果，每组长度不超过 Capacity()。</returns>
        template <typename TBoundsOf>
        [[nodiscard]] std::vector<std::vector<Int32>> PackStr(const std::vector<Int32>& source,
                                                              TBoundsOf boundsOf) const
        {
            std::vector<std::vector<Int32>> groups;
            const SizeType count = source.size();
            if (count == 0) { return groups; }

            const SizeType capacity = static_cast<SizeType>(Capacity());
            const SizeType groupCount = (count + capacity - 1) / capacity;
            if (groupCount <= 1)
            {
                groups.push_back(source);
                return groups;
            }

            SizeType sliceCount = 1;
            while (sliceCount * sliceCount < groupCount) { ++sliceCount; }

            std::vector<Int32> order = source;
            std::sort(order.begin(), order.end(),
                      [&boundsOf](Int32 left, Int32 right)
                      {
                          const BoundingBox leftBox = boundsOf(left);
                          const BoundingBox rightBox = boundsOf(right);
                          if (leftBox.CenterX() != rightBox.CenterX())
                          { return leftBox.CenterX() < rightBox.CenterX(); }
                          if (leftBox.CenterY() != rightBox.CenterY())
                          { return leftBox.CenterY() < rightBox.CenterY(); }
                          return left < right;
                      });

            const SizeType perSlice = (count + sliceCount - 1) / sliceCount;
            for (SizeType slice = 0; slice < sliceCount; ++slice)
            {
                const SizeType begin = slice * perSlice;
                if (begin >= count) { break; }
                const SizeType end = ((begin + perSlice) < count) ? (begin + perSlice) : count;

                std::sort(order.begin() + static_cast<std::ptrdiff_t>(begin),
                          order.begin() + static_cast<std::ptrdiff_t>(end),
                          [&boundsOf](Int32 left, Int32 right)
                          {
                              const BoundingBox leftBox = boundsOf(left);
                              const BoundingBox rightBox = boundsOf(right);
                              if (leftBox.CenterY() != rightBox.CenterY())
                              { return leftBox.CenterY() < rightBox.CenterY(); }
                              if (leftBox.CenterX() != rightBox.CenterX())
                              { return leftBox.CenterX() < rightBox.CenterX(); }
                              return left < right;
                          });

                for (SizeType cursor = begin; cursor < end; cursor += capacity)
                {
                    const SizeType stop = ((cursor + capacity) < end) ? (cursor + capacity) : end;
                    groups.push_back(std::vector<Int32>(order.begin() + static_cast<std::ptrdiff_t>(cursor),
                                                        order.begin() + static_cast<std::ptrdiff_t>(stop)));
                }
            }
            return groups;
        }

        /// <summary>递归搜索：与查询盒不相交的子树整体跳过。</summary> <param name="nodeIndex">当前节点下标，-1 表示空子树。</param>
        /// <param name="query">查询包围盒。</param> <param name="result">结果载荷下标列表。</param>
        /// <param name="stats">开销计数器。</param>
        void SearchInternal(Int32 nodeIndex, const BoundingBox& query,
                            Collections::List<Int32>& result, SpatialQueryStats& stats) const
        {
            if (nodeIndex < 0) { return; }

            const Node& node = nodes_[static_cast<SizeType>(nodeIndex)];
            ++stats.NodesVisited;
            if (!node.Bounds.Intersects(query)) { return; }

            if (node.Children.empty())
            {
                for (Int32 itemIndex : node.Items)
                {
                    const Item& item = items_[static_cast<SizeType>(itemIndex)];
                    ++stats.PointsCompared;
                    if (item.Bounds.Intersects(query)) { result.Add(item.Payload); }
                }
                return;
            }

            for (Int32 child : node.Children) { SearchInternal(child, query, result, stats); }
        }

    public:
        /// <summary>构造空树，使用默认容量 16 与默认最小填充 8。</summary>
        RTree() noexcept = default;

        /// <summary>构造空树并指定节点容量与最小填充。</summary> <param name="maxEntriesPerNode">每个节点最多容纳的条目数，小于 2 时按 2 处理。</param>
        /// <param name="minEntriesPerNode">每个节点至少容纳的条目数，会被夹到 [1, 容量/2]。</param>
        RTree(Int32 maxEntriesPerNode, Int32 minEntriesPerNode) noexcept
        {
            Configure(maxEntriesPerNode, minEntriesPerNode);
        }

        /// <summary>设置节点容量与最小填充，自下一次 Build 或 Insert 起生效。</summary>
        /// <param name="maxEntriesPerNode">每个节点最多容纳的条目数，小于 2 时按 2 处理。</param>
        /// <param name="minEntriesPerNode">每个节点至少容纳的条目数，会被夹到 [1, 容量/2]。</param>
        void Configure(Int32 maxEntriesPerNode, Int32 minEntriesPerNode) noexcept
        {
            maxEntries_ = (maxEntriesPerNode < 2) ? 2 : maxEntriesPerNode;
            minEntries_ = (minEntriesPerNode < 1) ? 1 : minEntriesPerNode;
            const Int32 half = maxEntries_ / 2;
            if (minEntries_ > half) { minEntries_ = half; }
            if (minEntries_ < 1) { minEntries_ = 1; }
        }

        /// <summary>当前配置的节点容量。</summary> <returns>每个节点最多容纳的条目数。</returns>
        [[nodiscard]] Int32 MaxEntriesPerNode() const noexcept { return maxEntries_; }

        /// <summary>当前配置的最小填充。</summary> <returns>每个节点至少容纳的条目数。</returns>
        [[nodiscard]] Int32 MinEntriesPerNode() const noexcept { return minEntries_; }

        /// <summary>用 STR 批量装载重建整棵树；非法包围盒会被丢弃。</summary>
        /// <param name="boxes">待索引的包围盒列表；返回的载荷是条目在**过滤后**条目数组中的下标（合法盒按其原顺序排列）。</param>
        /// <remarks>复杂度 O(n log n)。含 NaN/无穷的分量与反序（Min 大于 Max）的盒子会被跳过，其下标永远不会出现在查询结果里；面积为 0 的退化盒是合法输入。由于采用顺序切块，最后一个节点可能只有 1 个条目（低于最小填充），这不影响查询正确性。</remarks>
        void Build(const Collections::List<BoundingBox>& boxes)
        {
            items_.clear();
            nodes_.clear();
            rootIndex_ = -1;

            const SizeType total = boxes.Count();
            items_.reserve(total);
            for (SizeType index = 0; index < total; ++index)
            {
                const BoundingBox& box = boxes[index];
                if (!box.IsFinite() || box.IsEmpty()) { continue; }
                Item item;
                item.Bounds = box;
                item.Payload = static_cast<Int32>(items_.size());
                items_.push_back(item);
            }

            if (items_.empty())
            {
                items_.clear();
                return;
            }

            std::vector<Int32> order(items_.size());
            for (SizeType index = 0; index < order.size(); ++index) { order[index] = static_cast<Int32>(index); }

            const std::vector<std::vector<Int32>> leafGroups =
                PackStr(order, [this](Int32 index) { return items_[static_cast<SizeType>(index)].Bounds; });

            std::vector<Int32> level;
            level.reserve(leafGroups.size());
            for (const std::vector<Int32>& group : leafGroups)
            {
                Node node;
                node.Level = 0;
                node.Items = group;
                node.Bounds = BoundsOfGroup(group, true);
                nodes_.push_back(std::move(node));
                level.push_back(static_cast<Int32>(nodes_.size() - 1));
            }

            Int32 levelIndex = 1;
            while (level.size() > 1)
            {
                const std::vector<std::vector<Int32>> parents =
                    PackStr(level, [this](Int32 index) { return nodes_[static_cast<SizeType>(index)].Bounds; });

                std::vector<Int32> nextLevel;
                nextLevel.reserve(parents.size());
                for (const std::vector<Int32>& group : parents)
                {
                    Node node;
                    node.Level = levelIndex;
                    node.Children = group;
                    node.Bounds = BoundsOfGroup(group, false);
                    nodes_.push_back(std::move(node));
                    const Int32 parentIndex = static_cast<Int32>(nodes_.size() - 1);
                    for (Int32 child : group) { nodes_[static_cast<SizeType>(child)].Parent = parentIndex; }
                    nextLevel.push_back(parentIndex);
                }

                level.swap(nextLevel);
                ++levelIndex;
            }

            rootIndex_ = level.front();
        }

        /// <summary>增量插入一个包围盒（STR 之外的扩展路径，触发二次分裂）。</summary> <param name="box">待插入的包围盒；含 NaN/无穷或反序时被拒绝。</param>
        /// <returns>插入成功返回 true；包围盒非法返回 false 且不改变树。</returns> <remarks>
        /// 期望代价 O(log n) 的叶子选择加上 O(容量²) 的分裂运算。可与 Build 混用： Build 之后继续 Insert 会在需要时逐层分裂并长高根节点。批量建库仍推荐
        /// Build，插入路径主要用于在线追加。</remarks>
        bool Insert(const BoundingBox& box)
        {
            if (!box.IsFinite() || box.IsEmpty()) { return false; }

            Item item;
            item.Bounds = box;
            item.Payload = static_cast<Int32>(items_.size());
            items_.push_back(item);
            const Int32 itemIndex = static_cast<Int32>(items_.size() - 1);

            if (rootIndex_ < 0)
            {
                Node node;
                node.Level = 0;
                node.Items.push_back(itemIndex);
                node.Bounds = box;
                nodes_.push_back(std::move(node));
                rootIndex_ = static_cast<Int32>(nodes_.size() - 1);
                return true;
            }

            const Int32 leaf = ChooseLeaf(rootIndex_, box);
            nodes_[static_cast<SizeType>(leaf)].Items.push_back(itemIndex);
            nodes_[static_cast<SizeType>(leaf)].Bounds.Include(box);
            if (static_cast<Int32>(nodes_[static_cast<SizeType>(leaf)].Items.size()) > Capacity())
            {
                SplitNode(leaf);
            }
            else
            {
                RefreshUpward(nodes_[static_cast<SizeType>(leaf)].Parent);
            }
            return true;
        }

        /// <summary>矩形重叠查询（闭区域，仅边界相接也算命中）。</summary> <param name="query">查询包围盒；为空盒或含 NaN/无穷时返回空列表。</param>
        /// <returns>与查询盒相交的条目载荷下标，按树的前序遍历顺序排列。</returns>
        [[nodiscard]] Collections::List<Int32> Search(const BoundingBox& query) const
        {
            SpatialQueryStats stats;
            return Search(query, stats);
        }

        /// <summary>带开销统计的矩形重叠查询。</summary> <param name="query">查询包围盒；为空盒或含 NaN/无穷时返回空列表。</param>
        /// <param name="stats">输出：本次查询访问的节点数与比较的叶子条目数。</param> <returns>与查询盒相交的条目载荷下标；顺序确定但未排序。</returns>
        [[nodiscard]] Collections::List<Int32> Search(const BoundingBox& query,
                                                     SpatialQueryStats& stats) const
        {
            Collections::List<Int32> result;
            stats.Reset();
            if (rootIndex_ < 0 || !query.IsFinite() || query.IsEmpty()) { return result; }

            SearchInternal(rootIndex_, query, result, stats);
            return result;
        }

        /// <summary>点查询：返回所有包含该点的包围盒。</summary> <param name="x">查询点横坐标。</param> <param name="y">查询点纵坐标。</param>
        /// <returns>包含该点的条目载荷下标；坐标含 NaN/无穷时返回空列表。</returns>
        [[nodiscard]] Collections::List<Int32> SearchPoint(Float64 x, Float64 y) const
        {
            SpatialQueryStats stats;
            return SearchPoint(x, y, stats);
        }

        /// <summary>带开销统计的点查询。</summary> <param name="x">查询点横坐标。</param> <param name="y">查询点纵坐标。</param>
        /// <param name="stats">输出：本次查询访问的节点数与比较的叶子条目数。</param> <returns>包含该点的条目载荷下标；顺序确定但未排序。</returns>
        [[nodiscard]] Collections::List<Int32> SearchPoint(Float64 x, Float64 y,
                                                          SpatialQueryStats& stats) const
        {
            BoundingBox query;
            query.MinX = x;
            query.MaxX = x;
            query.MinY = y;
            query.MaxY = y;
            return Search(query, stats);
        }

        /// <summary>树的深度（根所在层号）。</summary> <returns>空树或只有一个叶子根时返回 0，向上每长高一层加 1。</returns>
        [[nodiscard]] Int32 Depth() const noexcept
        {
            if (rootIndex_ < 0) { return 0; }
            return nodes_[static_cast<SizeType>(rootIndex_)].Level;
        }

        /// <summary>节点总数（叶子与内部节点之和）。</summary> <returns>节点个数；空树为 0。</returns>
        [[nodiscard]] Int32 NodeCount() const noexcept { return static_cast<Int32>(nodes_.size()); }

        /// <summary>根节点的最小外接矩形。</summary> <returns>覆盖全部条目的包围盒；空树返回 BoundingBox::Empty()。</returns>
        [[nodiscard]] BoundingBox RootBounds() const noexcept
        {
            if (rootIndex_ < 0) { return BoundingBox::Empty(); }
            return nodes_[static_cast<SizeType>(rootIndex_)].Bounds;
        }

        /// <summary>已索引的条目个数（不含 Build 时被丢弃的非法包围盒）。</summary> <returns>条目个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return items_.size(); }

        /// <summary>判断索引是否为空。</summary> <returns>没有任何条目时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return items_.empty(); }

        /// <summary>清空索引并回到空树状态（保留容量配置）。</summary>
        void Clear() noexcept
        {
            items_.clear();
            nodes_.clear();
            rootIndex_ = -1;
        }
    };

    // ========================================================================
    //  Quadtree
    // ========================================================================
    /// <summary>指针式四叉树：把固定范围内的点云按容量递归细分，支持矩形与圆形查询。</summary> <remarks>
    /// 分裂：叶子的点数超过 <c>capacity</c> 且层号小于 <c>maxDepth</c> 时拆成四个象限子节点，并把原点下推到所属象限（下推会继续触发必要的分裂）。
    /// **深度耗尽策略**：到达 maxDepth 的叶子不再细分，成为「溢出桶」—— 新点仍被保存（数据不丢），但 <c>Insert</c> 返回 false，该叶子的查询退化为
    /// 线性扫描。<c>OverflowCount</c> 报告这类叶子中**全部**点的个数（含下推到该叶子后才超容的点），是「有多少点只能靠线性扫描找到」的度量。
    /// 点必须落在构造时给定的范围内：范围外的点与非有限坐标的点被直接拒绝、不存储，<c>Insert</c> 返回 false 且 <c>Count</c> 不变。
    /// 退化范围（零宽或零高）是合法的：所有点共享同一条下沉路径，深度上限照常生效，不会无限递归。</remarks>
    class Quadtree final
    {
    private:
        /// <summary>叶子中保存的点：坐标 + 载荷。</summary>
        struct Point final
        {
            /// <summary>点横坐标。</summary>
            Float64 X = 0.0;
            /// <summary>点纵坐标。</summary>
            Float64 Y = 0.0;
            /// <summary>调用方提供的载荷。</summary>
            Int32 Payload = -1;
        };

        /// <summary>四叉树节点。</summary>
        struct Node final
        {
            /// <summary>本节点覆盖的矩形。</summary>
            BoundingBox Bounds;
            /// <summary>层号：根为 0。</summary>
            Int32 Depth = 0;
            /// <summary>四个象限子节点（0 = 左下，1 = 右下，2 = 左上，3 = 右上）。</summary>
            std::array<std::unique_ptr<Node>, 4> Children{};
            /// <summary>落在本节点的点（只在叶子上非空）。</summary>
            std::vector<Point> Points;

            /// <summary>判断本节点是否没有子节点。</summary> <returns>四个象限全为空时返回 true。</returns>
            [[nodiscard]] bool IsLeaf() const noexcept
            {
                return Children[0] == nullptr && Children[1] == nullptr &&
                       Children[2] == nullptr && Children[3] == nullptr;
            }
        };

        /// <summary>根节点（始终存在，即使为空树）。</summary>
        std::unique_ptr<Node> root_;
        /// <summary>叶子容量：点数达到它之后的下一次插入触发分裂。</summary>
        Int32 capacity_ = 8;
        /// <summary>最大层号：到达后不再细分，超容叶子成为溢出桶。</summary>
        Int32 maxDepth_ = 12;
        /// <summary>已保存的点总数（含溢出桶中的点）。</summary>
        SizeType count_ = 0;
        /// <summary>当前树中出现过的最大层号。</summary>
        Int32 deepest_ = 0;
        /// <summary>根范围是否可用（构造时给了非有限值则为 false）。</summary>
        bool boundsValid_ = true;

        /// <summary>计算某个象限的子矩形，四个子区域的并恰好等于父矩形。</summary> <param name="bounds">父节点矩形。</param>
        /// <param name="quadrant">象限编号（0..3，按位 0 为 X 右半、位 1 为 Y 上半）。</param> <returns>子矩形。</returns>
        [[nodiscard]] static BoundingBox ChildBounds(const BoundingBox& bounds, Int32 quadrant) noexcept
        {
            const Float64 middleX = bounds.CenterX();
            const Float64 middleY = bounds.CenterY();
            BoundingBox child;
            if ((quadrant & 1) == 0)
            {
                child.MinX = bounds.MinX;
                child.MaxX = middleX;
            }
            else
            {
                child.MinX = middleX;
                child.MaxX = bounds.MaxX;
            }
            if ((quadrant & 2) == 0)
            {
                child.MinY = bounds.MinY;
                child.MaxY = middleY;
            }
            else
            {
                child.MinY = middleY;
                child.MaxY = bounds.MaxY;
            }
            return child;
        }

        /// <summary>判断一个点属于哪个象限（落在中线上归右侧/上侧）。</summary> <param name="bounds">父节点矩形。</param>
        /// <param name="x">点横坐标。</param> <param name="y">点纵坐标。</param>
        /// <returns>象限编号（0..3），与 ChildBounds 的划分完全一致。</returns>
        [[nodiscard]] static Int32 QuadrantOf(const BoundingBox& bounds, Float64 x, Float64 y) noexcept
        {
            Int32 quadrant = 0;
            if (x >= bounds.CenterX()) { quadrant |= 1; }
            if (y >= bounds.CenterY()) { quadrant |= 2; }
            return quadrant;
        }

        /// <summary>把叶子拆成四个象限子节点（不下推点，由调用方处理）。</summary> <param name="node">待拆分的叶子节点。</param>
        void CreateChildren(Node& node)
        {
            for (Int32 quadrant = 0; quadrant < 4; ++quadrant)
            {
                Node* child = new Node();
                child->Bounds = ChildBounds(node.Bounds, quadrant);
                child->Depth = node.Depth + 1;
                node.Children[static_cast<SizeType>(quadrant)].reset(child);
            }
            if (node.Depth + 1 > deepest_) { deepest_ = node.Depth + 1; }
        }

        /// <summary>把点放入以 node 为根的子树，必要时沿途分裂。</summary> <param name="node">当前节点。</param>
        /// <param name="point">待放入的点，必须落在 node.Bounds 内。</param>
        /// <param name="counting">true 表示这是新点（需要累加 count_）。</param> <returns>完整放入（未落进溢出桶）返回 true。</returns>
        bool InsertCore(Node& node, const Point& point, bool counting)
        {
            if (node.IsLeaf())
            {
                if (static_cast<Int32>(node.Points.size()) < capacity_)
                {
                    node.Points.push_back(point);
                    if (counting) { ++count_; }
                    return true;
                }
                if (node.Depth >= maxDepth_)
                {
                    node.Points.push_back(point);
                    if (counting) { ++count_; }
                    return false;
                }

                CreateChildren(node);
                std::vector<Point> moved;
                moved.swap(node.Points);
                bool complete = true;
                for (const Point& existing : moved)
                {
                    const Int32 quadrant = QuadrantOf(node.Bounds, existing.X, existing.Y);
                    if (!InsertCore(*node.Children[static_cast<SizeType>(quadrant)], existing, false))
                    {
                        complete = false;
                    }
                }
                const Int32 quadrant = QuadrantOf(node.Bounds, point.X, point.Y);
                if (!InsertCore(*node.Children[static_cast<SizeType>(quadrant)], point, counting))
                {
                    complete = false;
                }
                return complete;
            }

            const Int32 quadrant = QuadrantOf(node.Bounds, point.X, point.Y);
            return InsertCore(*node.Children[static_cast<SizeType>(quadrant)], point, counting);
        }
        /// <summary>矩形查询的递归实现。</summary> <param name="node">当前节点。</param> <param name="query">查询包围盒。</param>
        /// <param name="result">结果载荷列表。</param> <param name="stats">开销计数器。</param>
        void QueryInto(const Node& node, const BoundingBox& query,
                       Collections::List<Int32>& result, SpatialQueryStats& stats) const
        {
            ++stats.NodesVisited;
            if (!node.Bounds.Intersects(query)) { return; }

            for (const Point& point : node.Points)
            {
                ++stats.PointsCompared;
                if (query.Contains(point.X, point.Y)) { result.Add(point.Payload); }
            }

            for (const std::unique_ptr<Node>& child : node.Children)
            {
                if (child != nullptr) { QueryInto(*child, query, result, stats); }
            }
        }

        /// <summary>圆形查询的递归实现。</summary> <param name="node">当前节点。</param> <param name="centerX">圆心横坐标。</param>
        /// <param name="centerY">圆心纵坐标。</param> <param name="radiusSquared">半径的平方。</param>
        /// <param name="result">结果载荷列表。</param> <param name="stats">开销计数器。</param>
        void QueryCircleInto(const Node& node, Float64 centerX, Float64 centerY, Float64 radiusSquared,
                             Collections::List<Int32>& result, SpatialQueryStats& stats) const
        {
            ++stats.NodesVisited;
            if (node.Bounds.SquaredDistanceTo(centerX, centerY) > radiusSquared) { return; }

            for (const Point& point : node.Points)
            {
                ++stats.PointsCompared;
                const Float64 deltaX = point.X - centerX;
                const Float64 deltaY = point.Y - centerY;
                if (deltaX * deltaX + deltaY * deltaY <= radiusSquared) { result.Add(point.Payload); }
            }

            for (const std::unique_ptr<Node>& child : node.Children)
            {
                if (child != nullptr) { QueryCircleInto(*child, centerX, centerY, radiusSquared, result, stats); }
            }
        }

    public:
        /// <summary>构造四叉树并指定覆盖范围、叶子容量与最大深度。</summary> <param name="bounds">根覆盖矩形；反序输入会被自动规范化成有序矩形。</param>
        /// <param name="capacity">叶子容量，点数达到它之后的下一次插入触发分裂；小于 1 按 1 处理。</param>
        /// <param name="maxDepth">最大层号，根为 0；负值按 0 处理。</param> <remarks>
        /// bounds 含 NaN/无穷时进入「不可用」状态：所有 Insert 返回 false、所有查询返回空列表、Count 恒为 0，且可通过 BoundsValid 检测。这种状态是确定的，不会抛异常。
        /// </remarks>
        explicit Quadtree(const BoundingBox& bounds, Int32 capacity = 8, Int32 maxDepth = 12)
        {
            capacity_ = (capacity < 1) ? 1 : capacity;
            maxDepth_ = (maxDepth < 0) ? 0 : maxDepth;

            BoundingBox normalized = bounds;
            if (!bounds.IsFinite()) { boundsValid_ = false; }
            if (normalized.MinX > normalized.MaxX)
            {
                const Float64 temporary = normalized.MinX;
                normalized.MinX = normalized.MaxX;
                normalized.MaxX = temporary;
            }
            if (normalized.MinY > normalized.MaxY)
            {
                const Float64 temporary = normalized.MinY;
                normalized.MinY = normalized.MaxY;
                normalized.MaxY = temporary;
            }

            root_ = std::make_unique<Node>();
            root_->Bounds = normalized;
            root_->Depth = 0;
        }

        /// <summary>插入一个点。</summary> <param name="x">点横坐标。</param> <param name="y">点纵坐标。</param>
        /// <param name="payload">调用方载荷，会原样出现在查询结果里。</param> <returns>完整插入返回 true。返回 false 有两种情况，用调用前后的 Count 区分：
        /// 坐标非有限或落在根范围外时**未存储**（Count 不变）；目标叶子已达最大深度且超容时**已存入溢出桶**（Count 加 1）。</returns>
        bool Insert(Float64 x, Float64 y, Int32 payload)
        {
            if (!boundsValid_ || root_ == nullptr) { return false; }
            if (!SpatialDetail::IsFinite(x) || !SpatialDetail::IsFinite(y)) { return false; }
            if (!root_->Bounds.Contains(x, y)) { return false; }

            Point point;
            point.X = x;
            point.Y = y;
            point.Payload = payload;
            return InsertCore(*root_, point, true);
        }

        /// <summary>矩形查询（闭区域，边界上的点算命中）。</summary> <param name="box">查询包围盒；为空盒或含 NaN/无穷时返回空列表。</param>
        /// <returns>落在盒内的载荷列表，按象限 0 到 3 的深度优先顺序排列。</returns>
        [[nodiscard]] Collections::List<Int32> Query(const BoundingBox& box) const
        {
            SpatialQueryStats stats;
            return Query(box, stats);
        }

        /// <summary>带开销统计的矩形查询。</summary> <param name="box">查询包围盒；为空盒或含 NaN/无穷时返回空列表。</param>
        /// <param name="stats">输出：本次查询访问的节点数与比较的点数。</param> <returns>落在盒内的载荷列表；顺序确定但未排序。</returns>
        [[nodiscard]] Collections::List<Int32> Query(const BoundingBox& box,
                                                    SpatialQueryStats& stats) const
        {
            Collections::List<Int32> result;
            stats.Reset();
            if (!boundsValid_ || root_ == nullptr || !box.IsFinite() || box.IsEmpty()) { return result; }

            QueryInto(*root_, box, result, stats);
            return result;
        }

        /// <summary>圆形查询（闭圆盘，距离等于半径算命中）。</summary> <param name="centerX">圆心横坐标。</param>
        /// <param name="centerY">圆心纵坐标。</param> <param name="radius">半径；为负或为 NaN 时返回空列表。</param>
        /// <returns>圆盘内的载荷列表，按象限 0 到 3 的深度优先顺序排列。</returns>
        [[nodiscard]] Collections::List<Int32> QueryCircle(Float64 centerX, Float64 centerY,
                                                          Float64 radius) const
        {
            SpatialQueryStats stats;
            return QueryCircle(centerX, centerY, radius, stats);
        }

        /// <summary>带开销统计的圆形查询。</summary> <param name="centerX">圆心横坐标。</param> <param name="centerY">圆心纵坐标。</param>
        /// <param name="radius">半径；为负或为 NaN 时返回空列表。</param> <param name="stats">输出：本次查询访问的节点数与比较的点数。</param>
        /// <returns>圆盘内的载荷列表；顺序确定但未排序。</returns>
        [[nodiscard]] Collections::List<Int32> QueryCircle(Float64 centerX, Float64 centerY,
                                                          Float64 radius,
                                                          SpatialQueryStats& stats) const
        {
            Collections::List<Int32> result;
            stats.Reset();
            if (!boundsValid_ || root_ == nullptr || !SpatialDetail::IsFinite(centerX) ||
                !SpatialDetail::IsFinite(centerY) || std::isnan(radius) || radius < 0.0)
            { return result; }

            QueryCircleInto(*root_, centerX, centerY, radius * radius, result, stats);
            return result;
        }

        /// <summary>树中出现的最大层号。</summary> <returns>最大节点层号，根为 0；没有分裂过时返回 0。</returns>
        [[nodiscard]] Int32 Depth() const noexcept { return deepest_; }

        /// <summary>已保存的点数（含溢出桶中的点）。</summary> <returns>点个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>溢出桶中的点数（「只能靠线性扫描找到」的点数）。</summary> <returns>处于「已达最大深度且超容」叶子中的**全部**点个数；O(节点数) 遍历。</returns>
        [[nodiscard]] SizeType OverflowCount() const noexcept { return SpatialOverflowWalk(); }

        /// <summary>叶子容量配置。</summary> <returns>点数达到该值之后的下一次插入触发分裂。</returns>
        [[nodiscard]] Int32 Capacity() const noexcept { return capacity_; }

        /// <summary>最大深度配置。</summary> <returns>到达该层号后不再细分。</returns>
        [[nodiscard]] Int32 MaxDepth() const noexcept { return maxDepth_; }

        /// <summary>判断根范围是否可用（构造时给了非有限值时为 false）。</summary> <returns>可用返回 true；不可用时插入与查询一律失败。</returns>
        [[nodiscard]] bool BoundsValid() const noexcept { return boundsValid_; }

        /// <summary>根覆盖矩形。</summary> <returns>构造时给定的（已规范化的）矩形。</returns>
        [[nodiscard]] BoundingBox Bounds() const noexcept
        {
            if (root_ == nullptr) { return BoundingBox::Empty(); }
            return root_->Bounds;
        }

        /// <summary>清空所有点并回到只有根节点的状态（保留范围与配置）。</summary>
        void Clear() noexcept
        {
            if (root_ == nullptr) { return; }
            const BoundingBox bounds = root_->Bounds;
            root_ = std::make_unique<Node>();
            root_->Bounds = bounds;
            root_->Depth = 0;
            count_ = 0;
            deepest_ = 0;
        }

    private:
        /// <summary>从根开始统计溢出桶中的点数。</summary> <returns>位于「已达最大深度且超容」叶子中的点个数。</returns>
        [[nodiscard]] SizeType SpatialOverflowWalk() const noexcept
        {
            if (root_ == nullptr) { return 0; }
            return OverflowWalk(*root_);
        }

        /// <summary>溢出统计的递归实现。</summary> <param name="node">当前节点。</param> <returns>本子树中溢出桶的点数。</returns>
        [[nodiscard]] SizeType OverflowWalk(const Node& node) const noexcept
        {
            SizeType total = 0;
            if (node.IsLeaf())
            {
                if (node.Depth >= maxDepth_ && static_cast<Int32>(node.Points.size()) > capacity_)
                {
                    total += node.Points.size();
                }
                return total;
            }
            for (const std::unique_ptr<Node>& child : node.Children)
            {
                if (child != nullptr) { total += OverflowWalk(*child); }
            }
            return total;
        }
    };
}
