# ASL API 参考 · Geometry

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 11 |
| 类型 / 别名 | 19 |
| 方法 / 函数 | 61 |
| 字段 | 23 |
| 枚举值 | 0 |
| 符号总数 | 103 |
| 已文档化 | 103 |

## 头文件

- `ASL/Geometry/BboxContains.h`
- `ASL/Geometry/BezierCurve.h`
- `ASL/Geometry/ChebyshevDist.h`
- `ASL/Geometry/ConvexPointContainment.h`
- `ASL/Geometry/GeomPerfKernels.h`
- `ASL/Geometry/HexGrid.h`
- `ASL/Geometry/ManhattanDist.h`
- `ASL/Geometry/MinimumEnclosingBall.h`
- `ASL/Geometry/PointMidpoint.h`
- `ASL/Geometry/PolygonClipping.h`
- `ASL/Geometry/SatCollision.h`

## ASL/Geometry/BboxContains.h

#### `BboxContains`（类型）

```cpp
class BboxContains final {
```

矩形包含判定工具。

#### `BboxContains::BboxContains`（方法）

```cpp
BboxContains()
```

静态类，禁止实例化。

#### `BboxContains::Contains`（方法）

```cpp
static bool Contains(Int32 minX, Int32 minY, Int32 maxX, Int32 maxY, Int32 x, Int32 y) noexcept
```

判定点是否在闭矩形内。

- 参数 `minX`：左边界。
- 参数 `minY`：上边界。
- 参数 `maxX`：右边界。
- 参数 `maxY`：下边界。
- 参数 `x`：点横坐标。
- 参数 `y`：点纵坐标。
- 返回：包含返回 true。
#### `BboxContains::Area`（方法）

```cpp
static Int32 Area(Int32 minX, Int32 minY, Int32 maxX, Int32 maxY) noexcept
```

矩形面积（边界无效返回 0）。

- 参数 `minX`：左边界。
- 参数 `minY`：上边界。
- 参数 `maxX`：右边界。
- 参数 `maxY`：下边界。
- 返回：面积。
#### `BboxContains::Overlaps`（方法）

```cpp
static bool Overlaps(Int32 ax0, Int32 ay0, Int32 ax1, Int32 ay1, Int32 bx0, Int32 by0, Int32 bx1, Int32 by1) noexcept
```

判定两个闭矩形是否重叠。

- 参数 `ax0`：A 左边界。
- 参数 `ay0`：A 上边界。
- 参数 `ax1`：A 右边界。
- 参数 `ay1`：A 下边界。
- 参数 `bx0`：B 左边界。
- 参数 `by0`：B 上边界。
- 参数 `bx1`：B 右边界。
- 参数 `by1`：B 下边界。
- 返回：重叠返回 true。
#### `BboxContains::Center`（方法）

```cpp
static void Center(Int32 minX, Int32 minY, Int32 maxX, Int32 maxY, Int32& cx, Int32& cy) noexcept
```

求矩形中心（整数除法）。

- 参数 `minX`：左边界。
- 参数 `minY`：上边界。
- 参数 `maxX`：右边界。
- 参数 `maxY`：下边界。
- 参数 `cx`：输出中心横坐标。
- 参数 `cy`：输出中心纵坐标。
- 返回：无返回值。
## ASL/Geometry/BezierCurve.h

#### `BezierCurve`（类型）

```cpp
class BezierCurve final {
```

Bezier 曲线工具。

#### `BezierCurve::BezierCurve`（方法）

```cpp
BezierCurve()
```

构造 `BezierCurve`：按参数初始化实例。

#### `BezierCurve::EvaluateQuadratic`（方法）

```cpp
static Point2I EvaluateQuadratic(Point2I p0, Point2I p1, Point2I p2, Int32 tNumerator, Int32 tDenominator) noexcept
```

二次 Bezier 求值。

- 参数 `p0`：起点。
- 参数 `p1`：控制点。
- 参数 `p2`：终点。
- 参数 `tNumerator`：t 的分子。
- 参数 `tDenominator`：t 的分母。
- 返回：曲线上的点（四舍五入）。
#### `BezierCurve::EvaluateCubic`（方法）

```cpp
static Point2I EvaluateCubic(Point2I p0, Point2I p1, Point2I p2, Point2I p3, Int32 tNumerator, Int32 tDenominator) noexcept
```

三次 Bezier 求值。

- 参数 `p0`：起点。
- 参数 `p1`：控制点 1。
- 参数 `p2`：控制点 2。
- 参数 `p3`：终点。
- 参数 `tNumerator`：t 的分子。
- 参数 `tDenominator`：t 的分母。
- 返回：曲线上的点（四舍五入）。
#### `BezierCurve::TangentQuadratic`（方法）

```cpp
static Point2I TangentQuadratic(Point2I p0, Point2I p1, Point2I p2, Int32 tNumerator, Int32 tDenominator) noexcept
```

二次 Bezier 的切向量（导数，未归一化）。

- 参数 `p0`：起点。
- 参数 `p1`：控制点。
- 参数 `p2`：终点。
- 参数 `tNumerator`：t 的分子。
- 参数 `tDenominator`：t 的分母。
- 返回：切向量（整数截断）。
## ASL/Geometry/ChebyshevDist.h

#### `ChebyshevDist`（类型）

```cpp
class ChebyshevDist final {
```

切比雪夫距离工具。

#### `ChebyshevDist::ChebyshevDist`（方法）

```cpp
ChebyshevDist()
```

静态类，禁止实例化。

#### `ChebyshevDist::Compute`（方法）

```cpp
static Int32 Compute(Int32 x0, Int32 y0, Int32 x1, Int32 y1) noexcept
```

切比雪夫距离。

- 参数 `x0`：第一点横坐标。
- 参数 `y0`：第一点纵坐标。
- 参数 `x1`：第二点横坐标。
- 参数 `y1`：第二点纵坐标。
- 返回：距离值。
#### `ChebyshevDist::FromOrigin`（方法）

```cpp
static Int32 FromOrigin(Int32 x, Int32 y) noexcept
```

点到原点的距离。

- 参数 `x`：横坐标。
- 参数 `y`：纵坐标。
- 返回：距离值。
#### `ChebyshevDist::Within`（方法）

```cpp
static bool Within(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Int32 radius) noexcept
```

判定两点距离是否不超过半径。

- 参数 `x0`：第一点横坐标。
- 参数 `y0`：第一点纵坐标。
- 参数 `x1`：第二点横坐标。
- 参数 `y1`：第二点纵坐标。
- 参数 `radius`：半径。
- 返回：不超过返回 true。
#### `ChebyshevDist::SumThree`（方法）

```cpp
static Int32 SumThree(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Int32 x2, Int32 y2) noexcept
```

三角形两边距离之和（端点 0 到 1 加 1 到 2）。

- 参数 `x0`：起点横坐标。
- 参数 `y0`：起点纵坐标。
- 参数 `x1`：中点横坐标。
- 参数 `y1`：中点纵坐标。
- 参数 `x2`：终点横坐标。
- 参数 `y2`：终点纵坐标。
- 返回：距离之和。
## ASL/Geometry/ConvexPointContainment.h

#### `ConvexPointContainment`（类型）

```cpp
class ConvexPointContainment final {
```

凸多边形点包含判定。

#### `ConvexPointContainment::ConvexPointContainment`（方法）

```cpp
ConvexPointContainment()
```

构造 `ConvexPointContainment`：按参数初始化实例。

#### `ConvexPointContainment::Contains`（方法）

```cpp
static bool Contains(const Point2I* vertices, SizeType count, Point2I point) noexcept
```

判断点是否在凸多边形内（含边界）。

- 参数 `vertices`：顶点（一致方向）。
- 参数 `count`：顶点数。
- 参数 `point`：查询点。
- 返回：在内返回 true。
#### `ConvexPointContainment::SignedArea2`（方法）

```cpp
static Int64 SignedArea2(const Point2I* vertices, SizeType count) noexcept
```

多边形有向面积的两倍（正为逆时针）。

- 参数 `vertices`：顶点。
- 参数 `count`：顶点数。
- 返回：两倍有向面积。
## ASL/Geometry/GeomPerfKernels.h

#### `GeomPerfKernels`（类型）

```cpp
class GeomPerfKernels final {
```

几何数值与近似内核。

#### `GeomPerfKernels::GeomPerfKernels`（方法）

```cpp
GeomPerfKernels()
```

静态类，禁止实例化。

#### `GeomPerfKernels::GeomPerfKernelsApproxInvSqrt`（方法）

```cpp
static double GeomPerfKernelsApproxInvSqrt(double x) noexcept
```

快速倒数平方根（指数折半初值 + 一次 Newton 迭代，相对误差约 1e-3）。

- 参数 `x`：正实数。
- 返回：1 / sqrt(x) 的近似值；x 非正返回 0。
#### `GeomPerfKernels::GeomPerfKernelsEvaluatePoly`（方法）

```cpp
static double GeomPerfKernelsEvaluatePoly(double x, const double* c) noexcept
```

7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。

- 参数 `x`：求值点。
- 参数 `c`：8 项系数数组（从常数项起）。
- 返回：多项式值。
#### `GeomPerfKernels::GeomPerfKernelsSlidingSum`（方法）

```cpp
static void GeomPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
## ASL/Geometry/HexGrid.h

#### `HexCoord`（类型）

```cpp
struct HexCoord final {
```

轴向坐标（Q 指向东，R 指向东南）。

#### `HexCoord::Q`（字段）

```cpp
Int32 Q
```

字段 `Q`：保存所属类型的状态。

#### `HexCoord::R`（字段）

```cpp
Int32 R
```

字段 `R`：保存所属类型的状态。

#### `HexCoord::operator`（方法）

```cpp
bool operator==(const HexCoord& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `HexCoord::operator`（方法）

```cpp
bool operator!=(const HexCoord& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `HexCube`（类型）

```cpp
struct HexCube final {
```

立方坐标（X+Y+Z 必须为 0）。

#### `HexCube::X`（字段）

```cpp
Int32 X
```

字段 `X`：保存所属类型的状态。

#### `HexCube::Y`（字段）

```cpp
Int32 Y
```

字段 `Y`：保存所属类型的状态。

#### `HexCube::Z`（字段）

```cpp
Int32 Z
```

字段 `Z`：保存所属类型的状态。

#### `HexGrid`（类型）

```cpp
class HexGrid final {
```

六边形网格工具集。

#### `HexGrid::DirectionCount`（字段）

```cpp
static constexpr SizeType DirectionCount = 6
```

邻居方向数。

#### `HexGrid::HexGrid`（方法）

```cpp
HexGrid()
```

构造 `HexGrid`：按参数初始化实例。

#### `HexGrid::ToCube`（方法）

```cpp
static HexCube ToCube(HexCoord coordinate) noexcept
```

轴向坐标转立方坐标。

#### `HexGrid::FromCube`（方法）

```cpp
static HexCoord FromCube(HexCube cube) noexcept
```

立方坐标转轴向坐标（不校验 X+Y+Z）。

#### `HexGrid::IsValid`（方法）

```cpp
static bool IsValid(HexCube cube) noexcept
```

立方坐标是否满足 X+Y+Z == 0。

#### `HexGrid::Distance`（方法）

```cpp
static Int32 Distance(HexCoord left, HexCoord right) noexcept
```

两格之间的六边形距离（步数）。

#### `HexGrid::Neighbor`（方法）

```cpp
static HexCoord Neighbor(HexCoord origin, SizeType direction) noexcept
```

按方向索引取邻居；索引按 6 取模。

#### `HexGrid::Direction`（方法）

```cpp
static HexCoord Direction(SizeType index) noexcept
```

按方向索引取单位步长；索引按 6 取模。

#### `HexGrid::Add`（方法）

```cpp
static HexCoord Add(HexCoord left, HexCoord right) noexcept
```

坐标加法。

#### `HexGrid::Scale`（方法）

```cpp
static HexCoord Scale(HexCoord coordinate, Int32 factor) noexcept
```

坐标缩放。

#### `HexGrid::Round`（方法）

```cpp
static HexCoord Round(Float64 q, Float64 r) noexcept
```

把连续轴向坐标取整到最近的格。

#### `HexGrid::RoundCube`（方法）

```cpp
static HexCube RoundCube(Float64 x, Float64 y, Float64 z) noexcept
```

把连续立方坐标取整到最近的合法格。

#### `HexGrid::ToPixel`（方法）

```cpp
static void ToPixel(HexCoord coordinate, Float64 size, Float64& x, Float64& y) noexcept
```

格子中心 → 像素（pointy-top）。

#### `HexGrid::FromPixel`（方法）

```cpp
static HexCoord FromPixel(Float64 x, Float64 y, Float64 size) noexcept
```

像素 → 最近的格子。size <= 0 返回 {0,0}。

#### `HexGrid::Ring`（方法）

```cpp
static std::vector<HexCoord> Ring(HexCoord center, Int32 radius)
```

以 center 为圆心、radius 为半径的一圈格子（按方向顺序返回）。

#### `HexGrid::Spiral`（方法）

```cpp
static std::vector<HexCoord> Spiral(HexCoord center, Int32 radius)
```

从中心向外到 radius 的螺旋（按环、环内方向顺序）。

#### `HexGrid::Range`（方法）

```cpp
static std::vector<HexCoord> Range(HexCoord center, Int32 radius)
```

半径 radius 内的全部格子（实心六边形）。

#### `HexGrid::Line`（方法）

```cpp
static std::vector<HexCoord> Line(HexCoord from, HexCoord to)
```

两格之间的直线（包含端点，长度 = 距离 + 1）。

#### `HexGrid::Area`（方法）

```cpp
static Float64 Area(Float64 size) noexcept
```

外接圆半径为 size 的正六边形面积：3√3/2 · size²。

#### `HexGrid::Perimeter`（方法）

```cpp
static Float64 Perimeter(Float64 size) noexcept
```

外接圆半径为 size 的正六边形周长：6 · size。

## ASL/Geometry/ManhattanDist.h

#### `ManhattanDist`（类型）

```cpp
class ManhattanDist final {
```

曼哈顿距离工具。

#### `ManhattanDist::ManhattanDist`（方法）

```cpp
ManhattanDist()
```

静态类，禁止实例化。

#### `ManhattanDist::Compute`（方法）

```cpp
static Int32 Compute(Int32 x0, Int32 y0, Int32 x1, Int32 y1) noexcept
```

曼哈顿距离。

- 参数 `x0`：第一点横坐标。
- 参数 `y0`：第一点纵坐标。
- 参数 `x1`：第二点横坐标。
- 参数 `y1`：第二点纵坐标。
- 返回：距离值。
#### `ManhattanDist::FromOrigin`（方法）

```cpp
static Int32 FromOrigin(Int32 x, Int32 y) noexcept
```

点到原点的距离。

- 参数 `x`：横坐标。
- 参数 `y`：纵坐标。
- 返回：距离值。
#### `ManhattanDist::Within`（方法）

```cpp
static bool Within(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Int32 radius) noexcept
```

判定两点距离是否不超过半径。

- 参数 `x0`：第一点横坐标。
- 参数 `y0`：第一点纵坐标。
- 参数 `x1`：第二点横坐标。
- 参数 `y1`：第二点纵坐标。
- 参数 `radius`：半径。
- 返回：不超过返回 true。
#### `ManhattanDist::SumThree`（方法）

```cpp
static Int32 SumThree(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Int32 x2, Int32 y2) noexcept
```

三角形两边距离之和（端点 0 到 1 加 1 到 2）。

- 参数 `x0`：起点横坐标。
- 参数 `y0`：起点纵坐标。
- 参数 `x1`：中点横坐标。
- 参数 `y1`：中点纵坐标。
- 参数 `x2`：终点横坐标。
- 参数 `y2`：终点纵坐标。
- 返回：距离之和。
## ASL/Geometry/MinimumEnclosingBall.h

#### `EnclosingPoint2`（类型）

```cpp
struct EnclosingPoint2 final {
```

二维点。

#### `EnclosingPoint2::X`（字段）

```cpp
Float64 X = 0.0
```

字段 `X`：保存所属类型的状态。

#### `EnclosingPoint2::Y`（字段）

```cpp
Float64 Y = 0.0
```

字段 `Y`：保存所属类型的状态。

#### `EnclosingCircle`（类型）

```cpp
struct EnclosingCircle final {
```

二维包围圆。

#### `EnclosingCircle::Center`（字段）

```cpp
EnclosingPoint2 Center
```

字段 `Center`：保存所属类型的状态。

#### `EnclosingCircle::Radius`（字段）

```cpp
Float64 Radius = 0.0
```

字段 `Radius`：保存所属类型的状态。

#### `EnclosingCircle::Valid`（字段）

```cpp
bool Valid = false
```

字段 `Valid`：保存所属类型的状态。

#### `EnclosingPoint3`（类型）

```cpp
struct EnclosingPoint3 final {
```

三维点。

#### `EnclosingPoint3::X`（字段）

```cpp
Float64 X = 0.0
```

字段 `X`：保存所属类型的状态。

#### `EnclosingPoint3::Y`（字段）

```cpp
Float64 Y = 0.0
```

字段 `Y`：保存所属类型的状态。

#### `EnclosingPoint3::Z`（字段）

```cpp
Float64 Z = 0.0
```

字段 `Z`：保存所属类型的状态。

#### `EnclosingSphere`（类型）

```cpp
struct EnclosingSphere final {
```

三维包围球。

#### `EnclosingSphere::Center`（字段）

```cpp
EnclosingPoint3 Center
```

字段 `Center`：保存所属类型的状态。

#### `EnclosingSphere::Radius`（字段）

```cpp
Float64 Radius = 0.0
```

字段 `Radius`：保存所属类型的状态。

#### `EnclosingSphere::Valid`（字段）

```cpp
bool Valid = false
```

字段 `Valid`：保存所属类型的状态。

#### `MinimumEnclosingBall`（类型）

```cpp
class MinimumEnclosingBall final {
```

最小包围体。

#### `MinimumEnclosingBall::MinimumEnclosingBall`（方法）

```cpp
MinimumEnclosingBall()
```

构造 `MinimumEnclosingBall`：按参数初始化实例。

#### `MinimumEnclosingBall::MinimumCircle`（方法）

```cpp
static EnclosingCircle MinimumCircle( std::vector<EnclosingPoint2> points)
```

最小包围圆。

#### `MinimumEnclosingBall::MinimumSphere`（方法）

```cpp
static EnclosingSphere MinimumSphere( std::vector<EnclosingPoint3> points)
```

最小包围球。

## ASL/Geometry/PointMidpoint.h

#### `PointMidpoint`（类型）

```cpp
class PointMidpoint final {
```

二维中点工具。

#### `PointMidpoint::PointMidpoint`（方法）

```cpp
PointMidpoint()
```

静态类，禁止实例化。

#### `PointMidpoint::Of`（方法）

```cpp
static void Of(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Int32& mx, Int32& my) noexcept
```

求两点中点（整数除法向零截断）。

- 参数 `x0`：第一点横坐标。
- 参数 `y0`：第一点纵坐标。
- 参数 `x1`：第二点横坐标。
- 参数 `y1`：第二点纵坐标。
- 参数 `mx`：输出中点横坐标。
- 参数 `my`：输出中点纵坐标。
- 返回：无返回值。
#### `PointMidpoint::SquaredDistance`（方法）

```cpp
static Int32 SquaredDistance(Int32 x0, Int32 y0, Int32 x1, Int32 y1) noexcept
```

两点间欧氏距离平方（64 位防溢出后截断）。

- 参数 `x0`：第一点横坐标。
- 参数 `y0`：第一点纵坐标。
- 参数 `x1`：第二点横坐标。
- 参数 `y1`：第二点纵坐标。
- 返回：距离平方。
#### `PointMidpoint::SameX`（方法）

```cpp
static bool SameX(Int32 x0, Int32 y0, Int32 x1, Int32 y1) noexcept
```

判定两点是否共竖线。

- 参数 `x0`：第一点横坐标。
- 参数 `y0`：第一点纵坐标。
- 参数 `x1`：第二点横坐标。
- 参数 `y1`：第二点纵坐标。
- 返回：横坐标相等返回 true。
#### `PointMidpoint::SameY`（方法）

```cpp
static bool SameY(Int32 x0, Int32 y0, Int32 x1, Int32 y1) noexcept
```

判定两点是否共横线。

- 参数 `x0`：第一点横坐标。
- 参数 `y0`：第一点纵坐标。
- 参数 `x1`：第二点横坐标。
- 参数 `y1`：第二点纵坐标。
- 返回：纵坐标相等返回 true。
## ASL/Geometry/PolygonClipping.h

#### `Point2I`（类型）

```cpp
struct Point2I {
```

整数二维点。

#### `Point2I::X`（字段）

```cpp
Int32 X
```

x 坐标。

#### `Point2I::Y`（字段）

```cpp
Int32 Y
```

y 坐标。

#### `PolygonClipping`（类型）

```cpp
class PolygonClipping final {
```

Sutherland-Hodgman 裁剪器。

#### `PolygonClipping::PolygonClipping`（方法）

```cpp
PolygonClipping()
```

构造 `PolygonClipping`：按参数初始化实例。

#### `PolygonClipping::Clip`（方法）

```cpp
static SizeType Clip(const Point2I* input, SizeType count, Int32 x0, Int32 y0, Int32 x1, Int32 y1, Point2I* output) noexcept
```

把多边形裁到矩形。

- 参数 `input`：输入顶点。
- 参数 `count`：顶点数。
- 参数 `x0`：左边界。
- 参数 `y0`：上边界。
- 参数 `x1`：右边界。
- 参数 `y1`：下边界。
- 参数 `output`：输出顶点（至少 MaxPoints 容量）。
- 返回：裁剪后顶点数。
## ASL/Geometry/SatCollision.h

#### `Aabb`（类型）

```cpp
struct Aabb {
```

轴对齐包围盒。

#### `Aabb::X`（字段）

```cpp
Int32 X
```

左下角 x。

#### `Aabb::Y`（字段）

```cpp
Int32 Y
```

左下角 y。

#### `Aabb::Width`（字段）

```cpp
Int32 Width
```

宽。

#### `Aabb::Height`（字段）

```cpp
Int32 Height
```

高。

#### `SatCollision`（类型）

```cpp
class SatCollision final {
```

SAT 碰撞检测器。

#### `SatCollision::SatCollision`（方法）

```cpp
SatCollision()
```

构造 `SatCollision`：按参数初始化实例。

#### `SatCollision::Overlap`（方法）

```cpp
static bool Overlap(const Aabb& a, const Aabb& b) noexcept
```

AABB 与 AABB 是否相交。

- 参数 `a`：盒 a。
- 参数 `b`：盒 b。
- 返回：相交返回 true。
#### `SatCollision::OverlapCircle`（方法）

```cpp
static bool OverlapCircle(const Aabb& box, Int32 centerX, Int32 centerY, Int32 radius) noexcept
```

AABB 与圆是否相交。

- 参数 `box`：盒。
- 参数 `centerX`：圆心 x。
- 参数 `centerY`：圆心 y。
- 参数 `radius`：半径。
- 返回：相交返回 true。
#### `SatCollision::IntersectionArea`（方法）

```cpp
static Int64 IntersectionArea(const Aabb& a, const Aabb& b) noexcept
```

两盒交集面积。

- 参数 `a`：盒 a。
- 参数 `b`：盒 b。
- 返回：交集面积；不相交返回 0。