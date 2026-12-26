# ASL API 参考 · Graphics

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 44 |
| 类型 / 别名 | 544 |
| 方法 / 函数 | 1761 |
| 字段 | 1080 |
| 枚举值 | 188 |
| 符号总数 | 3573 |
| 已文档化 | 3573 |

## 头文件

- `ASL/Graphics/Bvh.h`
- `ASL/Graphics/CollisionKernels.h`
- `ASL/Graphics/ColorScience.h`
- `ASL/Graphics/Frustum.h`
- `ASL/Graphics/FrustumBatch.h`
- `ASL/Graphics/GpuBufferPerfKernels.h`
- `ASL/Graphics/Graphics.h`
- `ASL/Graphics/GraphicsAdvanced.h`
- `ASL/Graphics/GraphicsDevice.h`
- `ASL/Graphics/GraphicsTypes.h`
- `ASL/Graphics/MeshTopology.h`
- `ASL/Graphics/Rasterization.h`
- `ASL/Graphics/RayIntersection.h`
- `ASL/Graphics/TextureLoader.h`
- `ASL/Graphics/TriangleMesh.h`
- `ASL/Graphics/VertexTransformKernels.h`
- `ASL/Graphics/Com/ComPtr.h`
- `ASL/Graphics/Compute/ArgumentBuffer.h`
- `ASL/Graphics/Compute/BindGroupLayout.h`
- `ASL/Graphics/Compute/ComputeDispatchPlans.h`
- `ASL/Graphics/Compute/ComputeProfiling.h`
- `ASL/Graphics/Compute/FrameGraph.h`
- `ASL/Graphics/Compute/HeapSuballocator.h`
- `ASL/Graphics/Compute/PipelineState.h`
- `ASL/Graphics/Compute/RenderGraphCompiler.h`
- `ASL/Graphics/Compute/ShaderResources.h`
- `ASL/Graphics/Direct3D11/D3D11Advanced.h`
- `ASL/Graphics/Direct3D11/D3D11Backend.h`
- `ASL/Graphics/Direct3D11/D3D11Compute.h`
- `ASL/Graphics/Direct3D11/D3D11Tessellation.h`
- `ASL/Graphics/Direct3D12/D3D12Advanced.h`
- `ASL/Graphics/Direct3D12/D3D12Backend.h`
- `ASL/Graphics/Direct3D12/D3D12Workloads.h`
- `ASL/Graphics/Direct3D9/D3D9Advanced.h`
- `ASL/Graphics/Direct3D9/D3D9Backend.h`
- `ASL/Graphics/OpenGL/Gl46.h`
- `ASL/Graphics/OpenGL/GlContext.h`
- `ASL/Graphics/OpenGL/OpenGLBackend.h`
- `ASL/Graphics/Ui/UiControls.h`
- `ASL/Graphics/Ui/UiElement.h`
- `ASL/Graphics/Ui/UiFontData.h`
- `ASL/Graphics/Ui/UiRenderer.h`
- `ASL/Graphics/Ui/UiWindow.h`
- `ASL/Graphics/Vulkan/VulkanBackend.h`

## ASL/Graphics/Bvh.h

#### `CullBvh`（方法）

```cpp
SizeType CullBvh(const Bvh& bvh, const Frustum& frustum, UInt32* visible, SizeType capacity)
```

用视锥遍历 BVH，把可见盒子下标写入 visible。

- 参数 `bvh`：包围盒层次。
- 参数 `frustum`：视锥（需已成功构建）。
- 参数 `visible`：输出下标数组。
- 参数 `capacity`：输出容量。
- 返回：实际写入的下标数（容量不足时截断）。
- 说明：定义在 Graphics/Frustum.h；放在这里是为了让 Bvh 声明友元。
#### `BvhBuildStrategy`（类型）

```cpp
enum class BvhBuildStrategy : UInt8 {
```

BVH 构建策略。

#### `Median`（枚举值）

```cpp
Median = 0
```

最长轴中位数分割（快，质量中等）。

#### `Sah`（枚举值）

```cpp
Sah = 1
```

分箱 SAH（构建慢，查询通常更优）。

#### `BvhAabb`（类型）

```cpp
struct BvhAabb final {
```

轴对齐包围盒（AABB）。

#### `BvhAabb::Min`（字段）

```cpp
Float32 Min[3] = {0.0f, 0.0f, 0.0f}
```

最小角。

#### `BvhAabb::Max`（字段）

```cpp
Float32 Max[3] = {0.0f, 0.0f, 0.0f}
```

最大角。

#### `BvhRayPacket`（类型）

```cpp
struct BvhRayPacket final {
```

4 条射线的 SoA 包（按轴存放，便于 4 路同时判定）。

#### `BvhRayPacket::MaxDistance`（字段）

```cpp
Float32 MaxDistance[4] = {}
```

每条射线的最大距离。

#### `BvhRayPacket::Count`（字段）

```cpp
UInt32 Count
```

有效射线数（0~4，超过 4 按 4 处理）。

#### `BvhHit`（类型）

```cpp
struct BvhHit final {
```

包内单条射线的命中结果。

#### `BvhHit::Primitive`（字段）

```cpp
UInt32 Primitive = 0xFFFFFFFFu
```

盒子下标；未命中为 0xFFFFFFFF。

#### `BvhHit::Distance`（字段）

```cpp
Float32 Distance = 0.0f
```

命中距离（参数 t）。

#### `Bvh`（类型）

```cpp
class Bvh final {
```

包围盒层次（最近命中）。

#### `Bvh::CullBvh`（方法）

```cpp
friend SizeType CullBvh(const Bvh& bvh, const Frustum& frustum, UInt32* visible, SizeType capacity)
```

函数 `CullBvh`：按参数完成对应操作。

- 参数 `bvh`：输入参数 `bvh`。
- 参数 `frustum`：输入参数 `frustum`。
- 参数 `visible`：输入参数 `visible`。
- 参数 `capacity`：输入参数 `capacity`。
- 返回：操作结果。
#### `Bvh::InvalidPrimitive`（字段）

```cpp
static constexpr UInt32 InvalidPrimitive = 0xFFFFFFFFu
```

未命中哨兵。

#### `Bvh::LeafCapacity`（字段）

```cpp
static constexpr UInt32 LeafCapacity = 4
```

叶子容量。

#### `Bvh::Build`（方法）

```cpp
bool Build(const BvhAabb* boxes, SizeType count)
```

构建 BVH（默认中位数分割）。

#### `Bvh::Build`（方法）

```cpp
bool Build(const BvhAabb* boxes, SizeType count, BvhBuildStrategy strategy)
```

按指定策略构建 BVH。

- 参数 `boxes`：包围盒数组。
- 参数 `count`：包围盒数量。
- 参数 `strategy`：构建策略。
- 返回：输入合法返回 true；否则清空并返回 false。
#### `Bvh::PrimitiveCount`（方法）

```cpp
SizeType PrimitiveCount() const noexcept
```

盒子数量。

#### `Bvh::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

节点数量。

#### `Bvh::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

树深度（根为 1；空树为 0）。

#### `Bvh::Bounds`（方法）

```cpp
const BvhAabb& Bounds() const noexcept
```

根节点包围盒。

#### `Bvh::Strategy`（方法）

```cpp
BvhBuildStrategy Strategy() const noexcept
```

最近一次构建使用的策略。

#### `Bvh::UpdateBox`（方法）

```cpp
bool UpdateBox(UInt32 index, const BvhAabb& box) noexcept
```

更新一个盒子的几何（拓扑不变）。

- 参数 `index`：盒子下标。
- 参数 `box`：新包围盒。
- 返回：下标合法且盒子有效返回 true。
#### `Bvh::Refit`（方法）

```cpp
bool Refit() noexcept
```

重算所有节点包围盒（拓扑不变，适用于动态物体）。

- 返回：树非空返回 true。
#### `Bvh::Intersect`（方法）

```cpp
bool Intersect(const Float32 origin[3], const Float32 direction[3], Float32 maxDistance, UInt32& primitive, Float32& distance) const noexcept
```

最近命中射线求交。

- 参数 `origin`：射线起点。
- 参数 `direction`：射线方向（无需归一化，但不能全零）。
- 参数 `maxDistance`：最大命中距离。
- 参数 `primitive`：输出盒子下标。
- 参数 `distance`：输出命中距离。
- 返回：命中返回 true；未命中或参数非法返回 false。
#### `Bvh::IntersectAny`（方法）

```cpp
bool IntersectAny(const Float32 origin[3], const Float32 direction[3], Float32 maxDistance) const noexcept
```

遮挡查询：只判断 [0, maxDistance] 内是否有命中。

- 参数 `origin`：射线起点。
- 参数 `direction`：射线方向（不能全零）。
- 参数 `maxDistance`：最大距离。
- 返回：存在命中返回 true；否则或参数非法返回 false。
- 说明：命中任意一个盒子即可返回，不比较最近距离；阴影/可见性判断应优先用它， 通常比最近命中遍历更早结束。
#### `Bvh::IntersectPacket`（方法）

```cpp
UInt8 IntersectPacket(const BvhRayPacket& rays, BvhHit* hits) const noexcept
```

4 路射线包求交（共享遍历，减少重复节点测试）。

- 参数 `rays`：射线包（Count 个有效通道）。
- 参数 `hits`：输出 4 个通道的命中结果；未命中通道写回 InvalidPrimitive。
- 返回：命中通道位掩码（bit i 对应通道 i）。
- 说明：包内射线通常来自相邻像素，经过的节点高度重合；共享一次节点包围盒 测试比逐条调用 Intersect 少做大量重复工作。方向全零或最大距离为负的 通道按未命中处理，不影响其他通道。
#### `Bvh::ForEachCandidate`（方法）

```cpp
bool ForEachCandidate(const Float32 origin[3], const Float32 direction[3], Float32 maxDistance, Visitor&& visitor) const
```

按由近到远的顺序访问射线经过的所有叶子盒子。

- 参数 `origin`：射线起点。
- 参数 `direction`：射线方向（不能全零）。
- 参数 `maxDistance`：候选盒子的最大进入距离。
- 参数 `visitor`：访问器。
- 类型参数 `Visitor`：bool(UInt32 primitive)，返回 false 中止遍历。
- 返回：遍历完成返回 true；参数非法或访问器中止返回 false。
- 说明：只做包围盒筛选，不比较最近命中；调用方在访问器里对真实几何求交。 用于网格射线查询、可见性收集等需要“候选集合”的场景。
## ASL/Graphics/CollisionKernels.h

#### `SpherePacket4`（类型）

```cpp
struct SpherePacket4 final {
```

4 个球体的 SoA 包。

#### `CollisionKernels`（类型）

```cpp
class CollisionKernels final {
```

批量碰撞检测内核。

#### `CollisionKernels::LaneCount`（字段）

```cpp
static constexpr UInt32 LaneCount = 4
```

一次处理的对数。

#### `CollisionKernels::CollisionKernels`（方法）

```cpp
CollisionKernels()
```

构造 `CollisionKernels`：按参数初始化实例。

#### `CollisionKernels::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2。

#### `CollisionKernels::SphereSphere`（方法）

```cpp
static void SphereSphere(const SpherePacket4& left, const SpherePacket4& right, bool* hit) noexcept
```

球-球批量判定。

#### `CollisionKernels::AabbAabb`（方法）

```cpp
static void AabbAabb(const BoxPacket4& left, const BoxPacket4& right, bool* hit) noexcept
```

盒-盒批量判定（三轴区间相交）。

#### `CollisionKernels::SphereAabb`（方法）

```cpp
static void SphereAabb(const SpherePacket4& sphere, const BoxPacket4& box, bool* hit) noexcept
```

球-盒批量判定（球心夹到盒内求最近点）。

## ASL/Graphics/ColorScience.h

#### `RgbColor`（类型）

```cpp
struct RgbColor {
```

RGB 颜色。

#### `RgbColor::R`（字段）

```cpp
UInt8 R
```

红。

#### `RgbColor::G`（字段）

```cpp
UInt8 G
```

绿。

#### `RgbColor::B`（字段）

```cpp
UInt8 B
```

蓝。

#### `HslColor`（类型）

```cpp
struct HslColor {
```

HSL 颜色（整数万分比）。

#### `HslColor::Hue`（字段）

```cpp
Int32 Hue
```

色相 0..36000（0.01 度）。

#### `HslColor::Saturation`（字段）

```cpp
Int32 Saturation
```

饱和度 0..10000。

#### `HslColor::Lightness`（字段）

```cpp
Int32 Lightness
```

亮度 0..10000。

#### `ColorScience`（类型）

```cpp
class ColorScience final {
```

颜色科学工具集。

#### `ColorScience::ColorScience`（方法）

```cpp
ColorScience()
```

构造 `ColorScience`：按参数初始化实例。

#### `ColorScience::ToHsl`（方法）

```cpp
static HslColor ToHsl(RgbColor color) noexcept
```

RGB 转 HSL。

- 参数 `color`：RGB。
- 返回：HSL（万分比）。
#### `ColorScience::FromHsl`（方法）

```cpp
static RgbColor FromHsl(HslColor hsl) noexcept
```

HSL 转 RGB。

- 参数 `hsl`：HSL。
- 返回：RGB。
#### `ColorScience::SrgbToLinearTimes10000`（方法）

```cpp
static Int32 SrgbToLinearTimes10000(UInt8 srgb) noexcept
```

sRGB 分量线性化（输出万分比，便于对拍）。

- 参数 `srgb`：0..255 分量。
- 返回：线性值 * 10000。
#### `ColorScience::RelativeLuminanceTimes10000`（方法）

```cpp
static Int32 RelativeLuminanceTimes10000(RgbColor color) noexcept
```

WCAG 相对亮度（输出万分比）。

- 参数 `color`：RGB。
- 返回：亮度 * 10000。
#### `ColorScience::ContrastRatioTimes100`（方法）

```cpp
static Int32 ContrastRatioTimes100(RgbColor first, RgbColor second) noexcept
```

WCAG 对比度（输出百分之一，即 21.00 -> 2100）。

- 参数 `first`：颜色 1。
- 参数 `second`：颜色 2。
- 返回：对比度 * 100。
## ASL/Graphics/Frustum.h

#### `FrustumPlane`（类型）

```cpp
struct FrustumPlane final {
```

视锥平面（A·x + B·y + C·z + D >= 0 为内侧）。

#### `FrustumPlane::A`（字段）

```cpp
Float32 A = 0.0f
```

法线 X。

#### `FrustumPlane::B`（字段）

```cpp
Float32 B = 0.0f
```

法线 Y。

#### `FrustumPlane::C`（字段）

```cpp
Float32 C = 0.0f
```

法线 Z。

#### `FrustumPlane::D`（字段）

```cpp
Float32 D = 0.0f
```

常数项。

#### `FrustumContainment`（类型）

```cpp
enum class FrustumContainment : UInt8 {
```

包围体与视锥的关系。

#### `Outside`（枚举值）

```cpp
Outside = 0
```

完全不可见。

#### `Intersecting`（枚举值）

```cpp
Intersecting = 1
```

与至少一个平面相交。

#### `Inside`（枚举值）

```cpp
Inside = 2
```

完全可见。

#### `Frustum`（类型）

```cpp
class Frustum final {
```

视锥（6 个归一化平面）。

#### `Frustum::BuildFromViewProjection`（方法）

```cpp
bool BuildFromViewProjection(const Float32* matrix) noexcept
```

从行优先视图投影矩阵构建视锥。

- 参数 `matrix`：16 个 Float32，行优先，列向量约定。
- 返回：成功返回 true；退化矩阵返回 false。
#### `Frustum::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否已成功构建。

#### `Frustum::Plane`（方法）

```cpp
const FrustumPlane& Plane(SizeType index) const noexcept
```

第 index 个平面（0 左、1 右、2 下、3 上、4 近、5 远）。

#### `Frustum::TestAabb`（方法）

```cpp
FrustumContainment TestAabb(const BvhAabb& box) const noexcept
```

判定 AABB 与视锥的关系。

#### `Frustum::IntersectsAabb`（方法）

```cpp
bool IntersectsAabb(const BvhAabb& box) const noexcept
```

AABB 是否至少部分可见。

#### `Frustum::TestSphere`（方法）

```cpp
FrustumContainment TestSphere(const Float32 center[3], Float32 radius) const noexcept
```

判定球体与视锥的关系。

#### `Frustum::CullAabbs`（方法）

```cpp
SizeType CullAabbs(const BvhAabb* boxes, SizeType count, UInt32* visible, SizeType capacity) const noexcept
```

批量剔除 AABB，把可见下标写入 visible。

- 参数 `boxes`：包围盒数组。
- 参数 `count`：数量。
- 参数 `visible`：输出下标数组；可为空。
- 参数 `capacity`：输出容量。
- 返回：实际写入的下标数（容量不足时截断）。
#### `CullBvh`（方法）

```cpp
inline SizeType CullBvh(const Bvh& bvh, const Frustum& frustum, UInt32* visible, SizeType capacity)
```

视锥 + BVH 的层次剔除：先整节点判可见，再逐叶盒子确认。

## ASL/Graphics/FrustumBatch.h

#### `BoxPacket4`（类型）

```cpp
struct BoxPacket4 final {
```

四个 AABB 的 SoA 包。

#### `FrustumBatch`（类型）

```cpp
class FrustumBatch final {
```

批量视锥剔除内核。

#### `FrustumBatch::PlaneCount`（字段）

```cpp
static constexpr UInt32 PlaneCount = 6
```

平面数。

#### `FrustumBatch::LaneCount`（字段）

```cpp
static constexpr UInt32 LaneCount = 4
```

一次处理的盒子数。

#### `FrustumBatch::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2。

#### `FrustumBatch::FrustumBatch`（方法）

```cpp
FrustumBatch()
```

构造 `FrustumBatch`：按参数初始化实例。

#### `FrustumBatch::Cull4`（方法）

```cpp
static void Cull4(const FrustumPlane* planes, const BoxPacket4& boxes, bool* visible) noexcept
```

判定四个盒子，可见性写入 visible[4]。

#### `FrustumBatch::CountVisible`（方法）

```cpp
static UInt32 CountVisible(const FrustumPlane* planes, const BoxPacket4& boxes) noexcept
```

返回可见盒子数。

## ASL/Graphics/GpuBufferPerfKernels.h

#### `GpuBufferPerfKernels`（类型）

```cpp
class GpuBufferPerfKernels final {
```

图形缓冲缩放与位统计内核。

#### `GpuBufferPerfKernels::GpuBufferPerfKernels`（方法）

```cpp
GpuBufferPerfKernels()
```

静态类，禁止实例化。

#### `GpuBufferPerfKernels::GpuBufferPerfKernelsPrefixSum`（方法）

```cpp
static void GpuBufferPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
```

就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `dst`：输出前缀和数组。
- 返回：无。
#### `GpuBufferPerfKernels::GpuBufferPerfKernelsPopCountWords`（方法）

```cpp
static SizeType GpuBufferPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `GpuBufferPerfKernels::GpuBufferPerfKernelsHash64`（方法）

```cpp
static UInt64 GpuBufferPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Graphics/GraphicsDevice.h

#### `GraphicsObject`（类型）

```cpp
class GraphicsObject {
```

所有 GPU 对象的基类：提供侵入式引用计数。

- 说明：初始引用计数为 1（创建即持有一份），由 Ref<T> 负责增减。 计数归零时 delete this，因此派生类析构必须是虚函数且能安全释放原生资源。
#### `GraphicsObject::GraphicsObject`（方法）

```cpp
GraphicsObject() noexcept
```

构造 `GraphicsObject`：按参数初始化实例。

#### `GraphicsObject::GraphicsObject`（方法）

```cpp
GraphicsObject(const GraphicsObject&)
```

构造 `GraphicsObject`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const GraphicsObject&`。
#### `GraphicsObject::operator`（方法）

```cpp
GraphicsObject& operator=(const GraphicsObject&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const GraphicsObject&`。
- 返回：操作结果。
#### `GraphicsObject::~GraphicsObject`（方法）

```cpp
virtual ~GraphicsObject()
```

虚析构：确保通过基类指针释放原生资源。

#### `GraphicsObject::AddRef`（方法）

```cpp
void AddRef() const noexcept
```

增加引用计数。

#### `GraphicsObject::Release`（方法）

```cpp
void Release() const noexcept
```

减少引用计数，归零时销毁自身。

#### `GraphicsObject::ReferenceCount`（方法）

```cpp
UInt32 ReferenceCount() const noexcept
```

当前引用计数（调试用）。

- 返回：计数。
#### `GraphicsObject::NativeHandle`（方法）

```cpp
virtual void* NativeHandle() const noexcept
```

后端原始指针（调试/互操作用；不要保存）。

- 返回：原生对象指针，可能为 nullptr。
#### `Ref`（类型）

```cpp
class Ref {
```

侵入式引用计数指针。可空、可拷贝、可移动，移动后源置空。 与 ComPtr 的差别：用 `->` 前需要判空（不自动创建）。

- 类型参数 `T`：GraphicsObject 派生类型。
#### `Ref::Ref`（方法）

```cpp
Ref() noexcept
```

空指针。

#### `Ref::Ref`（方法）

```cpp
Ref(std::nullptr_t) noexcept
```

从 nullptr 构造。

#### `Ref::Ref`（方法）

```cpp
explicit Ref(T* pointer) noexcept : object(pointer)
```

接管一个已经持有引用的裸指针（引用计数不再增加）。

- 参数 `pointer`：新对象指针（计数 1）。
#### `Ref::Ref`（方法）

```cpp
Ref(const Ref& other) noexcept : object(other.object)
```

拷贝：增加引用。

- 参数 `other`：源。
#### `Ref::Ref`（方法）

```cpp
Ref(Ref&& other) noexcept : object(other.object)
```

移动：转移所有权。

- 参数 `other`：源。
#### `Ref::Ref`（方法）

```cpp
Ref(const Ref<U>& other) noexcept : object(other.Get())
```

由派生类指针上转到基类指针（增加一次引用）。

- 参数 `other`：源指针。
- 类型参数 `U`：派生类型。
#### `Ref::~Ref`（方法）

```cpp
~Ref()
```

析构：释放引用。

#### `Ref::operator`（方法）

```cpp
Ref& operator=(const Ref& other) noexcept
```

拷贝赋值。

- 参数 `other`：源。
- 返回：自身。
#### `Ref::operator`（方法）

```cpp
Ref& operator=(Ref&& other) noexcept
```

移动赋值。

- 参数 `other`：源。
- 返回：自身。
#### `Ref::operator`（方法）

```cpp
Ref& operator=(T* pointer) noexcept
```

接管裸指针（先释放旧对象）。

- 参数 `pointer`：新对象指针（计数 1）。
- 返回：自身。
#### `Ref::Reset`（方法）

```cpp
void Reset() noexcept
```

置空并释放。

#### `Ref::Detach`（方法）

```cpp
T* Detach() noexcept
```

放弃所有权并返回裸指针（引用计数不变）。

- 返回：裸指针。
#### `Ref::Get`（方法）

```cpp
T* Get() const noexcept
```

取裸指针（不转移所有权）。

- 返回：裸指针，可能为空。
#### `Ref::operator`（方法）

```cpp
T* operator->() const noexcept
```

成员访问。

- 返回：对象指针。
#### `Ref::operator`（方法）

```cpp
T& operator*() const noexcept
```

解引用。

- 返回：对象引用。
#### `Ref::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

有效性判定。

- 返回：非空返回 true。
#### `Ref::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：空返回 true。
#### `Ref::operator`（方法）

```cpp
bool operator==(const Ref& other) const noexcept
```

比较。

- 参数 `other`：另一指针。
- 返回：相等返回 true。
#### `Ref::operator`（方法）

```cpp
bool operator!=(const Ref& other) const noexcept
```

比较。

- 参数 `other`：另一指针。
- 返回：不等返回 true。
#### `MakeRef`（方法）

```cpp
Ref<T> MakeRef(Args&&... args)
```

构造一个 Ref（写作 MakeRef<Impl>(args...)，与 std::make_shared 对称）。

- 参数 `args`：参数包。
- 类型参数 `T`：目标类型。
- 类型参数 `Args`：构造参数。
- 返回：持有唯一引用的 Ref。
#### `IBuffer`（类型）

```cpp
class IBuffer : public GraphicsObject {
```

缓冲区。

#### `IBuffer::Desc`（方法）

```cpp
virtual const BufferDesc& Desc() const noexcept
```

描述。

- 返回：创建时的描述。
#### `IBuffer::Update`（方法）

```cpp
virtual bool Update(const void* data, SizeType size, SizeType offset = 0)
```

更新内容（Dynamic 缓冲会映射后写入）。

- 参数 `data`：源数据。
- 参数 `size`：字节数。
- 参数 `offset`：目标内偏移。
- 返回：成功返回 true。
#### `IBuffer::Read`（方法）

```cpp
virtual bool Read(void* destination, SizeType size, SizeType offset = 0)
```

从缓冲读数据（仅 Readback / 动态映射缓冲支持；GPU 缓冲需先拷贝）。

- 参数 `destination`：输出缓冲。
- 参数 `size`：读取字节数。
- 参数 `offset`：读取偏移。
- 返回：成功返回 true。
#### `ITexture`（类型）

```cpp
class ITexture : public GraphicsObject {
```

纹理。

#### `ITexture::Desc`（方法）

```cpp
virtual const TextureDesc& Desc() const noexcept
```

描述。

- 返回：创建时的描述。
#### `IShader`（类型）

```cpp
class IShader : public GraphicsObject {
```

着色器。

#### `IShader::Stage`（方法）

```cpp
virtual ShaderStage Stage() const noexcept
```

阶段。

- 返回：着色器阶段。
#### `IPipeline`（类型）

```cpp
class IPipeline : public GraphicsObject {
```

管线状态对象。

#### `IPipeline::Desc`（方法）

```cpp
virtual const PipelineDesc& Desc() const noexcept
```

描述。

- 返回：创建时的描述。
#### `ICommandList`（类型）

```cpp
class ICommandList : public GraphicsObject {
```

命令列表：录制渲染通道与绘制。

- 说明：一次只允许一个活动渲染通道；EndRenderPass 之后命令可被后端提交。 参数一律用裸指针（不增引用），调用方保证资源在提交前存活。
#### `ICommandList::BeginRenderPass`（方法）

```cpp
virtual void BeginRenderPass(const RenderPassDesc& desc)
```

开始渲染通道（绑定并清除目标）。

- 参数 `desc`：通道参数。
#### `ICommandList::EndRenderPass`（方法）

```cpp
virtual void EndRenderPass()
```

结束当前渲染通道。

#### `ICommandList::SetPipeline`（方法）

```cpp
virtual void SetPipeline(IPipeline* pipeline)
```

绑定管线。

- 参数 `pipeline`：管线对象。
#### `ICommandList::SetViewport`（方法）

```cpp
virtual void SetViewport(const Viewport& viewport)
```

设置视口。

- 参数 `viewport`：视口。
#### `ICommandList::SetScissor`（方法）

```cpp
virtual void SetScissor(const RectI& rect)
```

设置裁剪矩形（像素）。

- 参数 `rect`：矩形。
#### `ICommandList::SetVertexBuffer`（方法）

```cpp
virtual void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0)
```

绑定顶点缓冲。

- 参数 `buffer`：缓冲区。
- 参数 `offset`：起始字节偏移。
#### `ICommandList::SetIndexBuffer`（方法）

```cpp
virtual void SetIndexBuffer(IBuffer* buffer, IndexFormat format)
```

绑定索引缓冲。

- 参数 `buffer`：缓冲区。
- 参数 `format`：索引格式。
#### `ICommandList::SetConstantBuffer`（方法）

```cpp
virtual void SetConstantBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer)
```

绑定常量缓冲。

- 参数 `stage`：阶段。
- 参数 `slot`：槽位。
- 参数 `buffer`：缓冲区。
#### `ICommandList::SetTexture`（方法）

```cpp
virtual void SetTexture(ShaderStage stage, UInt32 slot, ITexture* texture)
```

绑定纹理。

- 参数 `stage`：阶段。
- 参数 `slot`：槽位。
- 参数 `texture`：纹理（可 nullptr 解绑）。
#### `ICommandList::SetSampler`（方法）

```cpp
virtual void SetSampler(ShaderStage stage, UInt32 slot, const SamplerDesc& sampler)
```

绑定采样器。

- 参数 `stage`：阶段。
- 参数 `slot`：槽位。
- 参数 `sampler`：采样器描述。
#### `ICommandList::SetShaderResourceBuffer`（方法）

```cpp
virtual void SetShaderResourceBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer)
```

把缓冲绑定为着色器资源（SRV；计算管线读结构化缓冲）。

- 参数 `stage`：阶段。
- 参数 `slot`：槽位（t 寄存器号）。
- 参数 `buffer`：缓冲（Stride 决定结构化步长）。
#### `ICommandList::SetUnorderedAccessBuffer`（方法）

```cpp
virtual void SetUnorderedAccessBuffer(UInt32 slot, IBuffer* buffer)
```

把缓冲绑定为可读写资源（UAV；计算管线写结果）。

- 参数 `slot`：槽位（u 寄存器号）。
- 参数 `buffer`：缓冲（须以 UnorderedAccess 创建）。
#### `ICommandList::Dispatch`（方法）

```cpp
virtual void Dispatch(UInt32 x, UInt32 y, UInt32 z)
```

执行计算着色器 Dispatch（须先绑定计算管线）。

- 参数 `x`：X 组数。
- 参数 `y`：Y 组数。
- 参数 `z`：Z 组数。
#### `ICommandList::CopyBuffer`（方法）

```cpp
virtual void CopyBuffer(IBuffer* destination, IBuffer* source)
```

整块缓冲拷贝（GPU 侧；用于 UAV → Readback 回读）。

- 参数 `destination`：目标缓冲。
- 参数 `source`：源缓冲。
#### `ICommandList::Draw`（方法）

```cpp
virtual void Draw(UInt32 vertexCount, UInt32 firstVertex = 0)
```

绘制。

- 参数 `vertexCount`：顶点数。
- 参数 `firstVertex`：起始顶点。
#### `ICommandList::DrawIndexed`（方法）

```cpp
virtual void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0, Int32 baseVertex = 0)
```

索引绘制。

- 参数 `indexCount`：索引数。
- 参数 `firstIndex`：起始索引。
- 参数 `baseVertex`：基顶点偏移。
#### `ICommandList::CopyTexture`（方法）

```cpp
virtual void CopyTexture(ITexture* destination, ITexture* source)
```

把纹理内容复制到回读纹理（用于 ReadTexture）。

- 参数 `destination`：回读纹理。
- 参数 `source`：源纹理。
#### `ICommandList::Flush`（方法）

```cpp
virtual void Flush()
```

提交并等待完成（简化同步模型；后端可空实现）。

#### `ISwapChain`（类型）

```cpp
class ISwapChain : public GraphicsObject {
```

交换链（绑定原生窗口）。

#### `ISwapChain::Present`（方法）

```cpp
virtual void Present(bool vsync = true)
```

呈现。

- 参数 `vsync`：是否垂直同步。
#### `ISwapChain::Resize`（方法）

```cpp
virtual void Resize(UInt32 width, UInt32 height)
```

调整尺寸。

- 参数 `width`：宽。
- 参数 `height`：高。
#### `ISwapChain::BackBuffer`（方法）

```cpp
virtual ITexture* BackBuffer()
```

当前后台缓冲（作为渲染目标）。

- 返回：纹理。
#### `ISwapChain::Width`（方法）

```cpp
virtual UInt32 Width() const noexcept
```

宽。

- 返回：像素。
#### `ISwapChain::Height`（方法）

```cpp
virtual UInt32 Height() const noexcept
```

高。

- 返回：像素。
#### `IGpuTimer`（类型）

```cpp
class IGpuTimer : public GraphicsObject {
```

GPU 计时器：测量 Begin 与 End 之间那段 GPU 侧耗时。

- 说明：刻意只提供"区间耗时"而不是"绝对时间戳"：绝对时间戳的基准各后端不同 （D3D 用 QPC 频率、GL 用 GPU 时钟），跨后端不可比；区间耗时统一换算成 纳秒，可以直接比较、累加、做帧预算判断。 使用约束： * Begin/End 之间的命令必须真的提交到 GPU（同一命令列表/上下文）； * 结果有延迟，`TryGetElapsedNanoseconds` 在 GPU 尚未完成时返回 false， 调用方应在"上一帧"的计时器上取结果，而不是当帧立刻取。
#### `IGpuTimer::Begin`（方法）

```cpp
virtual void Begin()
```

开始计时（记录起点）。

#### `IGpuTimer::End`（方法）

```cpp
virtual void End()
```

结束计时（记录终点）。

#### `IGpuTimer::TryGetElapsedNanoseconds`（方法）

```cpp
virtual bool TryGetElapsedNanoseconds(UInt64& nanoseconds)
```

取区间耗时（纳秒）。

- 参数 `nanoseconds`：输出：纳秒。
- 返回：结果已就绪且有效返回 true；否则 false（调用方稍后重试）。
#### `IGraphicsDevice`（类型）

```cpp
class IGraphicsDevice : public GraphicsObject {
```

图形设备：所有 GPU 资源的工厂。

#### `IGraphicsDevice::Info`（方法）

```cpp
virtual const AdapterInfo& Info() const noexcept
```

适配器信息。

- 返回：信息引用。
#### `IGraphicsDevice::CreateBuffer`（方法）

```cpp
virtual Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr)
```

创建缓冲区。

- 参数 `desc`：描述。
- 参数 `initialData`：初始数据（可为 nullptr）。
- 返回：缓冲区。
#### `IGraphicsDevice::CreateTexture`（方法）

```cpp
virtual Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData = nullptr)
```

创建纹理。

- 参数 `desc`：描述。
- 参数 `initialData`：初始像素（紧密排列，行跨度 = Width*Bpp）。
- 返回：纹理。
#### `IGraphicsDevice::CreateShader`（方法）

```cpp
virtual Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode, SizeType size)
```

用原始字节码创建着色器。

- 参数 `stage`：阶段。
- 参数 `bytecode`：字节码。
- 参数 `size`：字节数。
- 返回：着色器。
#### `IGraphicsDevice::CompileShader`（方法）

```cpp
virtual Ref<IShader> CompileShader(ShaderStage stage, const char* source, const char* entryPoint, const char* profile, String* errorText = nullptr)
```

从源码编译着色器（Direct3D 用 HLSL，OpenGL 用 GLSL）。

- 参数 `stage`：阶段。
- 参数 `source`：源码（UTF-8）。
- 参数 `entryPoint`：入口函数名。
- 参数 `profile`：配置：HLSL 如 "vs_5_0"；OpenGL 忽略。
- 参数 `errorText`：失败时返回编译日志。
- 返回：着色器；失败返回空 Ref。
- 说明：编译走平台编译器（Direct3D 是运行期 D3DCompile），**栈开销由编译器/驱动决定**： 实测默认 1 MB 栈、调用链已经较深时可能栈溢出（表现为没有 SEH 输出的静默崩溃）。 宿主若在深调用链里编译着色器，应预留更大栈（本库测试与构建脚本统一 16 MB）。 生产代码的正确做法仍是启动期一次性编译并缓存，而不是每帧编译。
#### `IGraphicsDevice::CreatePipeline`（方法）

```cpp
virtual Ref<IPipeline> CreatePipeline(const PipelineDesc& desc)
```

创建管线。

- 参数 `desc`：描述（着色器以 IShader* 放入 const void* 字段）。
- 返回：管线。
#### `IGraphicsDevice::CreateCommandList`（方法）

```cpp
virtual Ref<ICommandList> CreateCommandList()
```

创建命令列表。

- 返回：命令列表。
#### `IGraphicsDevice::CreateSwapChain`（方法）

```cpp
virtual Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height)
```

创建交换链（绑定原生窗口句柄）。

- 参数 `nativeWindow`：HWND / 原生窗口。
- 参数 `width`：宽。
- 参数 `height`：高。
- 返回：交换链。
#### `IGraphicsDevice::ReadTexture`（方法）

```cpp
virtual bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels)
```

把纹理读回 CPU（RGBA8 紧密排列）。

- 参数 `texture`：源纹理。
- 参数 `pixels`：输出缓冲（会被 resize 为 Width*Height*4）。
- 返回：成功返回 true。
#### `IGraphicsDevice::SupportsFeature`（方法）

```cpp
virtual bool SupportsFeature(Feature feature) const noexcept
```

查询后端能力。

- 参数 `feature`：能力项。
- 返回：支持返回 true。
- 说明：默认全部返回 false：新后端没显式声明前，调用方不会误以为可用。
#### `IGraphicsDevice::ResolveTexture`（方法）

```cpp
virtual bool ResolveTexture(ITexture* destination, ITexture* source)
```

把多重采样的源解析（resolve）到单采样的目标。

- 参数 `destination`：目标（单采样）。
- 参数 `source`：源（多重采样）。
- 返回：成功返回 true。
- 说明：只有 `SupportsFeature(Feature::MultisampleTargets)` 为真的后端实现它。 不支持的实现返回 false，而不是退化成 CopyTexture——MSAA 与普通拷贝在 D3D 里是两条不同路径，混淆会得到"有内容但边缘不对"的结果。
#### `IGraphicsDevice::SupportsGpuTiming`（方法）

```cpp
virtual bool SupportsGpuTiming() const noexcept
```

本后端是否支持 GPU 计时。

- 返回：支持返回 true。
- 说明：这是 `SupportsFeature(Feature::GpuTiming)` 的便捷别名，不是独立开关： 两个答案必须永远一致，否则会出现"查询说不支持、创建却成功"的分叉。
#### `IGraphicsDevice::CreateGpuTimer`（方法）

```cpp
virtual Ref<IGpuTimer> CreateGpuTimer()
```

创建 GPU 计时器。

- 返回：计时器；不支持时为空。
- 说明：不支持的平台返回空 Ref（调用方据此跳过 profiling，而不是抛异常）。
#### `IGraphicsDevice::WaitForIdle`（方法）

```cpp
virtual void WaitForIdle()
```

等待 GPU 空闲。

#### `IGraphicsDevice::BackendName`（方法）

```cpp
virtual const char* BackendName() const noexcept
```

后端名称（调试）。

- 返回：静态字符串。
#### `IGraphicsDevice::Language`（方法）

```cpp
virtual ShaderLanguage Language() const noexcept
```

本后端接受的着色器源语言。

- 返回：语言。
- 说明：上层（如 UiRenderer）据此在 HLSL / GLSL 两套内置源码之间切换， 而不需要用字符串比较后端名字。
#### `DeviceCreator`（别名）

```cpp
using DeviceCreator = Ref<IGraphicsDevice> (*)(const DeviceCreateOptions&, String*)
```

后端创建函数签名。

#### `BackendEntry`（类型）

```cpp
struct BackendEntry {
```

注册项。

#### `BackendEntry::Api`（字段）

```cpp
GraphicsApi Api
```

字段 `Api`：保存所属类型的状态。

#### `BackendEntry::Name`（字段）

```cpp
const char* Name
```

字段 `Name`：保存所属类型的状态。

#### `BackendEntry::Create`（字段）

```cpp
DeviceCreator Create
```

字段 `Create`：保存所属类型的状态。

#### `BackendRegistry`（方法）

```cpp
inline std::vector<BackendEntry>& BackendRegistry()
```

全局注册表（函数内静态，保证跨 TU 唯一）。

- 返回：注册表引用。
#### `RegisterBackend`（方法）

```cpp
inline void RegisterBackend(GraphicsApi api, const char* name, DeviceCreator creator)
```

注册一个后端（同 API 重复注册时后者覆盖前者）。

- 参数 `api`：后端。
- 参数 `name`：名称。
- 参数 `creator`：创建函数。
#### `FindBackend`（方法）

```cpp
inline const BackendEntry* FindBackend(GraphicsApi api)
```

查找后端。

- 参数 `api`：后端。
- 返回：注册项；不存在返回 nullptr。
#### `AvailableBackends`（方法）

```cpp
inline std::vector<GraphicsApi> AvailableBackends()
```

当前已注册的后端（用于探测可用性）。

- 返回：后端列表。
#### `ParseGraphicsApi`（方法）

```cpp
inline GraphicsApi ParseGraphicsApi(const char* name) noexcept
```

把字符串转换成后端枚举（用于配置/脚本）。

- 参数 `name`：名称：auto/d3d11/opengl/vulkan（大小写不敏感）。
- 返回：后端。
#### `CreateGraphicsDevice`（方法）

```cpp
inline Ref<IGraphicsDevice> CreateGraphicsDevice(const DeviceCreateOptions& options, String* errorText = nullptr)
```

创建图形设备。后端按以下规则选择： 1. options.Api 非 Auto 时只用该后端（未注册或失败则抛异常）； 2. Auto 时按 Direct3D11 → OpenGL → Vulkan 顺序尝试第一个可用的。

- 参数 `options`：创建参数。
- 参数 `errorText`：可选：失败原因汇总。
- 返回：设备。
## ASL/Graphics/GraphicsTypes.h

#### `GraphicsException`（类型）

```cpp
class GraphicsException : public Runtime::Exception {
```

图形层错误。Code 保留后端原始错误码： Direct3D 是 HRESULT、Vulkan 是 VkResult、OpenGL 是 GL 错误枚举， 便于用户按后端查文档。

#### `GraphicsException::GraphicsException`（方法）

```cpp
GraphicsException(String message, Int32 code = 0) : Runtime::Exception(std::move(message), code) , backendCode(code)
```

构造。

- 参数 `message`：描述文本。
- 参数 `code`：后端原始错误码。
#### `GraphicsException::BackendCode`（方法）

```cpp
Int32 BackendCode() const noexcept
```

后端原始错误码（HRESULT / VkResult / GLenum）。

- 返回：错误码。
#### `FormatErrorCode`（方法）

```cpp
inline String FormatErrorCode(Int32 code)
```

把 32 位错误码格式化成 "0x887A0001" 形式，便于日志。

- 参数 `code`：错误码。
- 返回：十六进制文本。
#### `GraphicsApi`（类型）

```cpp
enum class GraphicsApi : UInt8 {
```

图形后端。

#### `Auto`（枚举值）

```cpp
Auto = 0
```

由实现自动选择（优先 Direct3D 11）。

#### `Direct3D11`（枚举值）

```cpp
Direct3D11 = 1
```

Direct3D 11（Windows 10/11 必有，兼容性最好）。

#### `OpenGL`（枚举值）

```cpp
OpenGL = 2
```

OpenGL 3.3+ 核心配置（运行时装载函数指针，不用 1.1 固定管线）。

#### `Vulkan`（枚举值）

```cpp
Vulkan = 3
```

Vulkan 1.0+（运行时动态装载 vulkan-1.dll）。

#### `Direct3D12`（枚举值）

```cpp
Direct3D12 = 4
```

Direct3D 12（Windows 10+；需要 d3d12.dll）。

#### `Direct3D9`（枚举值）

```cpp
Direct3D9 = 5
```

Direct3D 9（XP 至今全平台可用；SM3，兼容老机器与虚拟机）。

#### `ToString`（方法）

```cpp
inline const char* ToString(GraphicsApi api) noexcept
```

后端名称。

- 参数 `api`：后端。
- 返回：静态字符串。
#### `Format`（类型）

```cpp
enum class Format : UInt8 {
```

像素/顶点元素格式。名称与 DXGI_FORMAT 的常用子集一一对应。

#### `Unknown`（枚举值）

```cpp
Unknown = 0
```

未知格式。

#### `R8Unorm`（枚举值）

```cpp
R8Unorm
```

单通道 8 位无符号（覆盖率/遮罩）。

#### `Rg8Unorm`（枚举值）

```cpp
Rg8Unorm
```

8 位无符号归一化 ×2（法线/UV 压缩）。

#### `Rgba8Unorm`（枚举值）

```cpp
Rgba8Unorm
```

RGBA 各 8 位无符号归一化 —— 最常用的颜色格式。

#### `Rgba8UnormSrgb`（枚举值）

```cpp
Rgba8UnormSrgb
```

RGBA 8 位，sRGB 采样/写入（正确的 gamma 空间混合）。

#### `Bgra8Unorm`（枚举值）

```cpp
Bgra8Unorm
```

BGRA 8 位 —— Direct2D / 系统位图的交换格式。

#### `R16Float`（枚举值）

```cpp
R16Float
```

单个 16 位浮点（深度/灰度图）。

#### `Rgba16Float`（枚举值）

```cpp
Rgba16Float
```

RGBA 各 16 位浮点（HDR 渲染目标）。

#### `R32Float`（枚举值）

```cpp
R32Float
```

单个 32 位浮点。

#### `Rg32Float`（枚举值）

```cpp
Rg32Float
```

两个 32 位浮点（float2 位置 / UV）。

#### `Rgb32Float`（枚举值）

```cpp
Rgb32Float
```

三个 32 位浮点（float3 法线 / 位置）。

#### `Rgba32Float`（枚举值）

```cpp
Rgba32Float
```

RGBA 各 32 位浮点（高精度离屏 / 计算）。

#### `R32Uint`（枚举值）

```cpp
R32Uint
```

单个 32 位无符号整数（ID 缓冲 / 拾取）。

#### `Depth24Stencil8`（枚举值）

```cpp
Depth24Stencil8
```

24 位深度 + 8 位模板。

#### `Depth32Float`（枚举值）

```cpp
Depth32Float
```

32 位浮点深度。

#### `BytesPerPixel`（方法）

```cpp
constexpr UInt32 BytesPerPixel(Format format) noexcept
```

格式的通道位数（用于计算行跨度）；未知格式返回 0。

- 参数 `format`：格式。
- 返回：每像素字节数。
#### `IsDepthFormat`（方法）

```cpp
constexpr bool IsDepthFormat(Format format) noexcept
```

是否为深度/模板格式。

- 参数 `format`：格式。
- 返回：深度格式返回 true。
#### `IsSrgbFormat`（方法）

```cpp
constexpr bool IsSrgbFormat(Format format) noexcept
```

是否为 sRGB 格式（采样时自动做 gamma 解码）。

- 参数 `format`：格式。
- 返回：sRGB 格式返回 true。
#### `Color`（类型）

```cpp
struct Color {
```

线性空间的 RGBA 颜色（0..1）。

#### `Color::R`（字段）

```cpp
Float32 R = 0.0f
```

红。

#### `Color::G`（字段）

```cpp
Float32 G = 0.0f
```

绿。

#### `Color::B`（字段）

```cpp
Float32 B = 0.0f
```

蓝。

#### `Color::A`（字段）

```cpp
Float32 A = 1.0f
```

透明度。

#### `Color::Color`（方法）

```cpp
constexpr Color() noexcept
```

默认构造：不透明黑。

#### `Color::Color`（方法）

```cpp
constexpr Color(Float32 r, Float32 g, Float32 b, Float32 a = 1.0f) noexcept : R(r), G(g), B(b), A(a)
```

按分量构造。

- 参数 `r`：红。
- 参数 `g`：绿。
- 参数 `b`：蓝。
- 参数 `a`：透明度。
#### `Color::FromArgb`（方法）

```cpp
static constexpr Color FromArgb(UInt32 argb) noexcept
```

从 0xAARRGGBB 构造（与 Drawing.Color 的存储一致）。

- 参数 `argb`：打包颜色。
- 返回：线性颜色。
#### `Color::ToArgb`（方法）

```cpp
UInt32 ToArgb() const noexcept
```

转成 0xAARRGGBB。

- 返回：打包颜色。
#### `Color::Premultiplied`（方法）

```cpp
Color Premultiplied() const noexcept
```

按分量乘 alpha（用于预乘输出）。

- 返回：预乘颜色。
#### `Color::Modulate`（方法）

```cpp
Color Modulate(const Color& other) const noexcept
```

逐分量相乘（着色）。

- 参数 `other`：另一颜色。
- 返回：乘积。
#### `Colors`（类型）

```cpp
struct Colors {
```

常见颜色的静态常量（与 WPF 命名一致）。

#### `RectF`（类型）

```cpp
struct RectF {
```

浮点矩形（左上原点，Y 向下，与 WPF 一致）。

#### `RectF::X`（字段）

```cpp
Float32 X = 0.0f
```

左。

#### `RectF::Y`（字段）

```cpp
Float32 Y = 0.0f
```

上。

#### `RectF::Width`（字段）

```cpp
Float32 Width = 0.0f
```

宽。

#### `RectF::Height`（字段）

```cpp
Float32 Height = 0.0f
```

高。

#### `RectF::RectF`（方法）

```cpp
constexpr RectF() noexcept
```

构造 `RectF`：按参数初始化实例。

#### `RectF::RectF`（方法）

```cpp
constexpr RectF(Float32 x, Float32 y, Float32 width, Float32 height) noexcept : X(x), Y(y), Width(width), Height(height)
```

构造 `RectF`：按参数初始化实例。

- 参数 `x`：输入参数 `x`。
- 参数 `y`：输入参数 `y`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
#### `RectF::Right`（方法）

```cpp
constexpr Float32 Right() const noexcept
```

函数 `Right`：按参数完成对应操作。

- 返回：操作结果。
#### `RectF::Bottom`（方法）

```cpp
constexpr Float32 Bottom() const noexcept
```

函数 `Bottom`：按参数完成对应操作。

- 返回：操作结果。
#### `RectF::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `RectF::Intersect`（方法）

```cpp
constexpr RectF Intersect(const RectF& other) const noexcept
```

求交集；无交集时返回空矩形。

- 参数 `other`：另一矩形。
- 返回：交集。
#### `RectF::Contains`（方法）

```cpp
constexpr bool Contains(Float32 px, Float32 py) const noexcept
```

包含点判定（右/下边界视为在外）。

- 参数 `px`：横坐标。
- 参数 `py`：纵坐标。
- 返回：包含返回 true。
#### `RectI`（类型）

```cpp
struct RectI {
```

整数矩形（像素对齐的裁剪/视口）。

#### `RectI::X`（字段）

```cpp
Int32 X
```

字段 `X`：保存所属类型的状态。

#### `RectI::Y`（字段）

```cpp
Int32 Y
```

字段 `Y`：保存所属类型的状态。

#### `RectI::Width`（字段）

```cpp
Int32 Width
```

字段 `Width`：保存所属类型的状态。

#### `RectI::Height`（字段）

```cpp
Int32 Height
```

字段 `Height`：保存所属类型的状态。

#### `RectI::RectI`（方法）

```cpp
constexpr RectI() noexcept
```

构造 `RectI`：按参数初始化实例。

#### `RectI::RectI`（方法）

```cpp
constexpr RectI(Int32 x, Int32 y, Int32 width, Int32 height) noexcept : X(x), Y(y), Width(width), Height(height)
```

构造 `RectI`：按参数初始化实例。

- 参数 `x`：输入参数 `x`。
- 参数 `y`：输入参数 `y`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
#### `RectI::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `RectI::Right`（方法）

```cpp
constexpr Int32 Right() const noexcept
```

函数 `Right`：按参数完成对应操作。

- 返回：操作结果。
#### `RectI::Bottom`（方法）

```cpp
constexpr Int32 Bottom() const noexcept
```

函数 `Bottom`：按参数完成对应操作。

- 返回：操作结果。
#### `RectI::FromRectF`（方法）

```cpp
static RectI FromRectF(const RectF& rect) noexcept
```

由浮点矩形按外扩取整得到（保证不裁掉半像素）。

- 参数 `rect`：浮点矩形。
- 返回：整数矩形。
#### `Viewport`（类型）

```cpp
struct Viewport {
```

视口。

#### `Viewport::X`（字段）

```cpp
Float32 X = 0.0f
```

字段 `X`：保存所属类型的状态。

#### `Viewport::Y`（字段）

```cpp
Float32 Y = 0.0f
```

字段 `Y`：保存所属类型的状态。

#### `Viewport::Width`（字段）

```cpp
Float32 Width = 0.0f
```

字段 `Width`：保存所属类型的状态。

#### `Viewport::Height`（字段）

```cpp
Float32 Height = 0.0f
```

字段 `Height`：保存所属类型的状态。

#### `Viewport::MinDepth`（字段）

```cpp
Float32 MinDepth = 0.0f
```

字段 `MinDepth`：保存所属类型的状态。

#### `Viewport::MaxDepth`（字段）

```cpp
Float32 MaxDepth = 1.0f
```

字段 `MaxDepth`：保存所属类型的状态。

#### `Topology`（类型）

```cpp
enum class Topology : UInt8 {
```

图元拓扑。

#### `TriangleList`（枚举值）

```cpp
TriangleList = 0
```

枚举值 `TriangleList`。

#### `TriangleStrip`（枚举值）

```cpp
TriangleStrip
```

枚举值 `TriangleStrip`。

#### `LineList`（枚举值）

```cpp
LineList
```

枚举值 `LineList`。

#### `LineStrip`（枚举值）

```cpp
LineStrip
```

枚举值 `LineStrip`。

#### `PointList`（枚举值）

```cpp
PointList
```

枚举值 `PointList`。

#### `BlendMode`（类型）

```cpp
enum class BlendMode : UInt8 {
```

混合模式（与 WPF 的 BitmapEffect/合成语义对应）。

#### `Opaque`（枚举值）

```cpp
Opaque = 0
```

不透明（覆盖写入）。

#### `AlphaBlend`（枚举值）

```cpp
AlphaBlend
```

标准 alpha 混合：src*srcA + dst*(1-srcA)。

#### `Premultiplied`（枚举值）

```cpp
Premultiplied
```

预乘 alpha：src + dst*(1-srcA)。

#### `Additive`（枚举值）

```cpp
Additive
```

相加（高光/粒子）。

#### `CullMode`（类型）

```cpp
enum class CullMode : UInt8 {
```

剔除模式。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Front`（枚举值）

```cpp
Front
```

枚举值 `Front`。

#### `Back`（枚举值）

```cpp
Back
```

枚举值 `Back`。

#### `CompareFunction`（类型）

```cpp
enum class CompareFunction : UInt8 {
```

深度比较函数。

#### `Never`（枚举值）

```cpp
Never = 0
```

枚举值 `Never`。

#### `Less`（枚举值）

```cpp
Less
```

枚举值 `Less`。

#### `Equal`（枚举值）

```cpp
Equal
```

枚举值 `Equal`。

#### `LessOrEqual`（枚举值）

```cpp
LessOrEqual
```

枚举值 `LessOrEqual`。

#### `Greater`（枚举值）

```cpp
Greater
```

枚举值 `Greater`。

#### `NotEqual`（枚举值）

```cpp
NotEqual
```

枚举值 `NotEqual`。

#### `GreaterOrEqual`（枚举值）

```cpp
GreaterOrEqual
```

枚举值 `GreaterOrEqual`。

#### `Always`（枚举值）

```cpp
Always
```

枚举值 `Always`。

#### `ShaderLanguage`（类型）

```cpp
enum class ShaderLanguage : UInt8 {
```

着色器源语言（决定上层该提供哪份源码）。

#### `Hlsl`（枚举值）

```cpp
Hlsl = 0
```

Direct3D 的 HLSL（着色器模型 5.0+，支持 cbuffer 与 SV_ 语义）。

#### `Glsl`（枚举值）

```cpp
Glsl
```

OpenGL 的 GLSL。

#### `SpirV`（枚举值）

```cpp
SpirV
```

Vulkan 的 SPIR-V 字节码。

#### `HlslSm3`（枚举值）

```cpp
HlslSm3
```

Direct3D 9 的 HLSL（着色器模型 3.0）。

- 说明：SM3 与 SM5 的写法不兼容，必须单独一档： * 没有 `cbuffer`，常量用 `: register(c0)`； * 没有 `SV_Position` / `SV_Target`，要用 `POSITION0` / `COLOR0`； * 纹理与采样器合一（`sampler2D` + `tex2D`），没有分开的 `Texture2D` / `SamplerState`； * 顶点输出只能有 1 个位置 + 2 个颜色 + 8 个其它寄存器。 上层据此在 HLSL / HLSL-SM3 / GLSL 三份内置源码之间切换。
#### `ShaderStage`（类型）

```cpp
enum class ShaderStage : UInt8 {
```

着色器阶段。

#### `Vertex`（枚举值）

```cpp
Vertex = 0
```

枚举值 `Vertex`。

#### `Pixel`（枚举值）

```cpp
Pixel
```

枚举值 `Pixel`。

#### `Compute`（枚举值）

```cpp
Compute
```

枚举值 `Compute`。

#### `IndexFormat`（类型）

```cpp
enum class IndexFormat : UInt8 {
```

索引格式。

#### `UInt16`（枚举值）

```cpp
UInt16 = 0
```

枚举值 `UInt16`。

#### `UInt32`（枚举值）

```cpp
UInt32
```

枚举值 `UInt32`。

#### `Feature`（类型）

```cpp
enum class Feature : UInt8 {
```

后端能力项（用 `IGraphicsDevice::SupportsFeature` 查询）。

- 说明：这些能力在各后端之间差异很大，且**不能靠类型系统表达**：D3D9 没有 GPU 时间戳、OpenGL 没有交换链、本库的 Vulkan 后端没有管线。与其让调用方去猜或 试错，不如让后端如实回答。返回 false 时对应接口要么给空对象、要么抛异常， 绝不静默降级。
#### `TextureCopy`（枚举值）

```cpp
TextureCopy = 0
```

CopyTexture 真实可用（不是空实现）。

#### `GpuTiming`（枚举值）

```cpp
GpuTiming
```

CreateGpuTimer 可用（能取到 GPU 区间耗时）。

#### `MultisampleTargets`（枚举值）

```cpp
MultisampleTargets
```

SampleCount > 1 的渲染目标可用（配合 ResolveTexture）。

#### `SwapChain`（枚举值）

```cpp
SwapChain
```

CreateSwapChain 可用（能绑定窗口呈现）。

#### `ComputeShaders`（枚举值）

```cpp
ComputeShaders
```

计算着色器 / UAV 可用。

#### `ToString`（方法）

```cpp
inline const char* ToString(Feature feature) noexcept
```

能力项名称（日志用）。

- 参数 `feature`：能力项。
- 返回：静态字符串。
#### `BufferKind`（类型）

```cpp
enum class BufferKind : UInt8 {
```

缓冲区用途。

#### `Vertex`（枚举值）

```cpp
Vertex = 0
```

枚举值 `Vertex`。

#### `Index`（枚举值）

```cpp
Index
```

枚举值 `Index`。

#### `Constant`（枚举值）

```cpp
Constant
```

常量缓冲（要求 256 字节对齐）。

#### `Structured`（枚举值）

```cpp
Structured
```

结构化缓冲（存储缓冲 / 实例数据）。

#### `Readback`（枚举值）

```cpp
Readback
```

可被 CPU 读回的缓冲（回读用）。

#### `UnorderedAccess`（枚举值）

```cpp
UnorderedAccess
```

计算着色器可读写缓冲（UAV；配合 Structured 使用）。

#### `BufferDesc`（类型）

```cpp
struct BufferDesc {
```

缓冲区描述。

#### `BufferDesc::Kind`（字段）

```cpp
BufferKind Kind = BufferKind::Vertex
```

用途。

#### `BufferDesc::Size`（字段）

```cpp
SizeType Size
```

字节数。

#### `BufferDesc::Stride`（字段）

```cpp
UInt32 Stride
```

元素步长（顶点缓冲必填；结构化缓冲是结构体大小）。

#### `BufferDesc::Dynamic`（字段）

```cpp
bool Dynamic = false
```

是否允许频繁整块更新（Dynamic）；否则按静态处理。

#### `BufferDesc::UnorderedAccess`（字段）

```cpp
bool UnorderedAccess = false
```

是否允许计算着色器读写（UAV 绑定；Structured 缓冲用）。

#### `BufferDesc::UnorderedAccessStructured`（方法）

```cpp
static BufferDesc UnorderedAccessStructured(SizeType elementCount, UInt32 elementStride) noexcept
```

构造：计算着色器可读写结构化缓冲（UAV）。

- 参数 `elementCount`：元素数。
- 参数 `elementStride`：结构体大小（字节）。
- 返回：描述。
#### `BufferDesc::Vertex`（方法）

```cpp
static BufferDesc Vertex(SizeType size, UInt32 stride, bool dynamic = true) noexcept
```

构造：顶点缓冲。

- 参数 `size`：字节数。
- 参数 `stride`：顶点步长。
- 参数 `dynamic`：是否动态。
- 返回：描述。
#### `BufferDesc::Index`（方法）

```cpp
static BufferDesc Index(SizeType count, bool wide = false) noexcept
```

构造：索引缓冲。

- 参数 `count`：索引个数。
- 参数 `wide`：是否 32 位索引。
- 返回：描述。
#### `BufferDesc::Constant`（方法）

```cpp
static BufferDesc Constant(SizeType size, bool dynamic = true) noexcept
```

构造：常量缓冲。

- 参数 `size`：字节数（建议 256 的倍数，便于跨后端对齐）。
- 参数 `dynamic`：是否每帧更新。
- 返回：描述。
#### `TextureKind`（类型）

```cpp
enum class TextureKind : UInt8 {
```

纹理用途。

#### `ShaderResource`（枚举值）

```cpp
ShaderResource = 0
```

仅采样。

#### `RenderTarget`（枚举值）

```cpp
RenderTarget
```

渲染目标（可采样）。

#### `DepthStencil`（枚举值）

```cpp
DepthStencil
```

深度模板。

#### `Readback`（枚举值）

```cpp
Readback
```

CPU 可读回（staging）。

#### `TextureDesc`（类型）

```cpp
struct TextureDesc {
```

纹理描述。

#### `TextureDesc::Width`（字段）

```cpp
UInt32 Width
```

宽（像素）。

#### `TextureDesc::Height`（字段）

```cpp
UInt32 Height
```

高（像素）。

#### `TextureDesc::PixelFormat`（字段）

```cpp
Format PixelFormat = Format::Rgba8Unorm
```

像素格式。

#### `TextureDesc::Kind`（字段）

```cpp
TextureKind Kind = TextureKind::ShaderResource
```

用途。

#### `TextureDesc::MipLevels`（字段）

```cpp
UInt16 MipLevels = 1
```

mip 级数（1 表示只有基础层）。

#### `TextureDesc::SampleCount`（字段）

```cpp
UInt8 SampleCount = 1
```

多重采样数（1 表示不采样）。

#### `TextureDesc::Texture2D`（方法）

```cpp
static TextureDesc Texture2D(UInt32 width, UInt32 height, Format format, TextureKind kind = TextureKind::ShaderResource) noexcept
```

构造：二维纹理。

- 参数 `width`：宽。
- 参数 `height`：高。
- 参数 `format`：格式。
- 参数 `kind`：用途。
- 返回：描述。
#### `TextureDesc::RowPitch`（方法）

```cpp
UInt32 RowPitch() const noexcept
```

行跨度（字节，紧密排列）。

- 返回：字节数。
#### `SamplerDesc`（类型）

```cpp
struct SamplerDesc {
```

采样器描述（过滤 + 寻址）。

#### `SamplerDesc::Linear`（字段）

```cpp
bool Linear = true
```

线性过滤（否则最近邻）。

#### `SamplerDesc::RepeatU`（字段）

```cpp
bool RepeatU = false
```

U 方向重复（否则夹取）。

#### `SamplerDesc::RepeatV`（字段）

```cpp
bool RepeatV = false
```

V 方向重复（否则夹取）。

#### `SamplerDesc::MaxAnisotropy`（字段）

```cpp
UInt8 MaxAnisotropy = 1
```

各向异性等级（1 = 关闭）。

#### `SamplerDesc::LinearClamp`（方法）

```cpp
static SamplerDesc LinearClamp() noexcept
```

线性夹取（UI 默认）。

- 返回：描述。
#### `SamplerDesc::PointClamp`（方法）

```cpp
static SamplerDesc PointClamp() noexcept
```

最近邻夹取（像素艺术 / 字形图集）。

- 返回：描述。
#### `InputElement`（类型）

```cpp
struct InputElement {
```

顶点输入元素（语义 + 格式 + 偏移）。

#### `InputElement::Semantic`（字段）

```cpp
const char* Semantic = nullptr
```

语义名（POSITION / COLOR / TEXCOORD）。

#### `InputElement::SemanticIndex`（字段）

```cpp
UInt32 SemanticIndex
```

语义索引。

#### `InputElement::ElementFormat`（字段）

```cpp
Format ElementFormat = Format::Rgba32Float
```

元素格式。

#### `InputElement::Offset`（字段）

```cpp
UInt32 Offset
```

字节偏移。

#### `InputElement::Slot`（字段）

```cpp
UInt32 Slot
```

输入槽（0 = 每顶点，1 = 每实例）。

#### `PipelineDesc`（类型）

```cpp
struct PipelineDesc {
```

渲染管线描述：着色器 + 固定状态 + 输入布局。

#### `PipelineDesc::VertexShader`（字段）

```cpp
const void* VertexShader = nullptr
```

顶点着色器对象指针（不持有引用，创建时读取）。

#### `PipelineDesc::PixelShader`（字段）

```cpp
const void* PixelShader = nullptr
```

像素着色器对象指针。

#### `PipelineDesc::ComputeShader`（字段）

```cpp
const void* ComputeShader = nullptr
```

计算着色器对象指针（非空 = 计算管线；忽略顶点/像素）。

#### `PipelineDesc::Layout`（字段）

```cpp
std::vector<InputElement> Layout
```

输入布局（空表示不使用顶点输入，如全屏三角形）。

#### `PipelineDesc::VertexStride`（字段）

```cpp
UInt32 VertexStride
```

顶点步长。

#### `PipelineDesc::PrimitiveTopology`（字段）

```cpp
Topology PrimitiveTopology = Topology::TriangleList
```

图元拓扑。

#### `PipelineDesc::Blend`（字段）

```cpp
BlendMode Blend = BlendMode::AlphaBlend
```

混合模式。

#### `PipelineDesc::Cull`（字段）

```cpp
CullMode Cull = CullMode::None
```

剔除模式。

#### `PipelineDesc::DepthTest`（字段）

```cpp
bool DepthTest = false
```

是否启用深度测试。

#### `PipelineDesc::DepthWrite`（字段）

```cpp
bool DepthWrite = false
```

是否写入深度。

#### `PipelineDesc::DepthFunction`（字段）

```cpp
CompareFunction DepthFunction = CompareFunction::LessOrEqual
```

深度比较函数。

#### `PipelineDesc::AlphaToCoverage`（字段）

```cpp
bool AlphaToCoverage = false
```

是否做 alpha 裁剪（字幕/图标可关）。

#### `RenderPassDesc`（类型）

```cpp
struct RenderPassDesc {
```

渲染通道的清除参数。

#### `RenderPassDesc::ColorTarget`（字段）

```cpp
const void* ColorTarget = nullptr
```

颜色目标（nullptr 表示只清深度）。

#### `RenderPassDesc::DepthTarget`（字段）

```cpp
const void* DepthTarget = nullptr
```

深度目标（可为 nullptr）。

#### `RenderPassDesc::ClearColor`（字段）

```cpp
Color ClearColor = Colors::Black
```

清除颜色。

#### `RenderPassDesc::ClearColorTarget`（字段）

```cpp
bool ClearColorTarget = true
```

是否清除颜色。

#### `RenderPassDesc::ClearDepth`（字段）

```cpp
bool ClearDepth = true
```

是否清除深度。

#### `RenderPassDesc::DepthValue`（字段）

```cpp
Float32 DepthValue = 1.0f
```

清除深度值。

#### `AdapterInfo`（类型）

```cpp
struct AdapterInfo {
```

设备/适配器信息。

#### `AdapterInfo::Api`（字段）

```cpp
GraphicsApi Api = GraphicsApi::Auto
```

实际使用的后端。

#### `AdapterInfo::Name`（字段）

```cpp
String Name
```

适配器名称（UTF-8）。

#### `AdapterInfo::VendorId`（字段）

```cpp
UInt32 VendorId
```

厂商 ID（PCI）。

#### `AdapterInfo::DeviceId`（字段）

```cpp
UInt32 DeviceId
```

设备 ID（PCI）。

#### `AdapterInfo::DedicatedMemory`（字段）

```cpp
UInt64 DedicatedMemory
```

专用显存字节数（0 表示未知）。

#### `AdapterInfo::Software`（字段）

```cpp
bool Software = false
```

是否为软件光栅器（WARP / llvmpipe / lavapipe）。

#### `AdapterInfo::DriverVersion`（字段）

```cpp
String DriverVersion
```

驱动/API 版本文本。

#### `AdapterInfo::ToDisplayString`（方法）

```cpp
String ToDisplayString() const
```

一行摘要，便于日志。

- 返回：文本。
- 说明：这里刻意不用 `String::Format`：它实现在 Text/StringFormat.h， 会把整套格式化机制拖进每个包含图形头的 TU。十进制拼接十几行就够。
#### `AdapterInfo::Decimal`（方法）

```cpp
static String Decimal(UInt64 value)
```

无符号整数转十进制文本（ToDisplayString 专用）。

- 参数 `value`：值。
- 返回：文本。
#### `DeviceCreateOptions`（类型）

```cpp
struct DeviceCreateOptions {
```

设备创建参数。

#### `DeviceCreateOptions::Api`（字段）

```cpp
GraphicsApi Api = GraphicsApi::Auto
```

期望后端；Auto 表示按平台优先级自动挑选。

#### `DeviceCreateOptions::PreferHardware`（字段）

```cpp
bool PreferHardware = true
```

优先硬件设备（否则允许软件光栅器）。

#### `DeviceCreateOptions::EnableDebugLayer`（字段）

```cpp
bool EnableDebugLayer = false
```

启用后端调试层（D3D11 debug / GL debug output）。

#### `DeviceCreateOptions::AdapterIndex`（字段）

```cpp
UInt32 AdapterIndex
```

适配器序号（多 GPU 时选择）。

#### `DeviceCreateOptions::Headless`（字段）

```cpp
bool Headless = true
```

无需窗口即可用（离屏渲染/测试）。

## ASL/Graphics/MeshTopology.h

#### `MeshEdge`（类型）

```cpp
struct MeshEdge final {
```

一条无向边的一次出现。

#### `MeshEdge::First`（字段）

```cpp
UInt32 First
```

较小顶点。

#### `MeshEdge::Second`（字段）

```cpp
UInt32 Second
```

较大顶点。

#### `MeshEdge::Triangle`（字段）

```cpp
UInt32 Triangle
```

所属三角形下标。

#### `MeshTopology`（类型）

```cpp
class MeshTopology final {
```

网格拓扑分析。

#### `MeshTopology::MeshTopology`（方法）

```cpp
MeshTopology()
```

构造 `MeshTopology`：按参数初始化实例。

#### `MeshTopology::BuildEdges`（方法）

```cpp
static SizeType BuildEdges(const UInt32* indices, SizeType triangleCount, std::vector<MeshEdge>& edges)
```

构建排序后的边表（每个三角形 3 条边）。

- 参数 `indices`：三角形索引（3 × triangleCount）。
- 参数 `triangleCount`：三角形个数。
- 参数 `edges`：输出边表，按 (First, Second, Triangle) 排序。
- 返回：边出现次数（3 × triangleCount）；参数非法返回 0。
#### `MeshTopology::ClassifyEdges`（方法）

```cpp
static bool ClassifyEdges(const std::vector<MeshEdge>& edges, SizeType& boundary, SizeType& nonManifold) noexcept
```

统计边界边与非流形边。

- 参数 `edges`：BuildEdges 产生的有序边表。
- 参数 `boundary`：输出边界边数（只出现一次）。
- 参数 `nonManifold`：输出非流形边数（出现三次及以上）。
- 返回：边表为空返回 false。
#### `MeshTopology::CountComponents`（方法）

```cpp
static SizeType CountComponents(SizeType vertexCount, const UInt32* indices, SizeType triangleCount)
```

统计连通分量数（并查集，只统计被三角形引用的顶点）。

## ASL/Graphics/Rasterization.h

#### `Rasterization`（类型）

```cpp
class Rasterization final {
```

光栅化算法集。

#### `Rasterization::Rasterization`（方法）

```cpp
Rasterization()
```

构造 `Rasterization`：按参数初始化实例。

#### `Rasterization::Dither1D`（方法）

```cpp
static void Dither1D(const UInt8* input, SizeType count, UInt8* output) noexcept
```

1D Floyd-Steinberg 抖动（2 级量化）。

- 参数 `input`：输入灰度。
- 参数 `count`：像素数。
- 参数 `output`：输出数组（容量 >= count）。
#### `Rasterization::NearestPaletteIndex`（方法）

```cpp
static SizeType NearestPaletteIndex(RgbColor color, const UInt8* palette, SizeType paletteSize) noexcept
```

调色板最近色（欧氏距离平方）。

- 参数 `color`：目标色。
- 参数 `palette`：扁平 RGB 三元组。
- 参数 `paletteSize`：颜色数。
- 返回：最近色下标；空调色板返回 0。
#### `Rasterization::BresenhamLine`（方法）

```cpp
static SizeType BresenhamLine(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Int32* output, SizeType capacity) noexcept
```

Bresenham 直线（含两端点）。

- 参数 `x0`：起点 x。
- 参数 `y0`：起点 y。
- 参数 `x1`：终点 x。
- 参数 `y1`：终点 y。
- 参数 `output`：输出点对（x,y 交替）。
- 参数 `capacity`：输出容量（点数）。
- 返回：写入点数。
#### `Rasterization::MidpointCircle`（方法）

```cpp
static SizeType MidpointCircle(Int32 centerX, Int32 centerY, Int32 radius, Int32* output, SizeType capacity) noexcept
```

中点圆（八向对称去重）。

- 参数 `centerX`：圆心 x。
- 参数 `centerY`：圆心 y。
- 参数 `radius`：半径。
- 参数 `output`：输出点对。
- 参数 `capacity`：输出容量（点数）。
- 返回：写入点数（可能少于理论 8*半径）。
## ASL/Graphics/RayIntersection.h

#### `RayIntersection`（类型）

```cpp
class RayIntersection final {
```

射线求交与方向计算。

#### `RayIntersection::RayIntersection`（方法）

```cpp
RayIntersection()
```

构造 `RayIntersection`：按参数初始化实例。

#### `RayIntersection::RayTriangle`（方法）

```cpp
static bool RayTriangle(const Float32 origin[3], const Float32 direction[3], const Float32 v0[3], const Float32 v1[3], const Float32 v2[3], Float32 maxDistance, bool cullBackfaces, Float32& distance, Float32& u, Float32& v) noexcept
```

Möller-Trumbore 射线三角形求交。

- 参数 `origin`：射线起点。
- 参数 `direction`：射线方向。
- 参数 `v0`：三角形顶点 0。
- 参数 `v1`：三角形顶点 1。
- 参数 `v2`：三角形顶点 2。
- 参数 `maxDistance`：最大命中距离。
- 参数 `cullBackfaces`：是否剔除背面。
- 参数 `distance`：输出命中距离 t。
- 参数 `u`：输出重心坐标 u（对应 v1）。
- 参数 `v`：输出重心坐标 v（对应 v2）。
- 返回：命中返回 true。
#### `RayIntersection::RaySphere`（方法）

```cpp
static bool RaySphere(const Float32 origin[3], const Float32 direction[3], const Float32 center[3], Float32 radius, Float32 maxDistance, Float32& distance) noexcept
```

射线球体求交（取最小非负根）。

#### `RayIntersection::RayPlane`（方法）

```cpp
static bool RayPlane(const Float32 origin[3], const Float32 direction[3], const Float32 normal[3], Float32 offset, Float32 maxDistance, Float32& distance) noexcept
```

射线平面求交（平面方程 n·x = offset）。

#### `RayIntersection::Reflect`（方法）

```cpp
static void Reflect(const Float32 direction[3], const Float32 normal[3], Float32 result[3]) noexcept
```

反射方向（direction、normal 单位向量）。

#### `RayIntersection::Refract`（方法）

```cpp
static bool Refract(const Float32 direction[3], const Float32 normal[3], Float32 eta, Float32 result[3]) noexcept
```

折射方向（direction、normal 单位向量，n 朝向入射侧）。

- 参数 `eta`：入射折射率 / 出射折射率。
- 参数 `result`：输出方向。
- 返回：发生全反射返回 false（result 不写）。
#### `RayIntersection::SchlickFresnel`（方法）

```cpp
static Float32 SchlickFresnel(Float32 cosTheta, Float32 f0) noexcept
```

Schlick 菲涅尔近似。

#### `RayIntersection::TriangleNormal`（方法）

```cpp
static bool TriangleNormal(const Float32 v0[3], const Float32 v1[3], const Float32 v2[3], Float32 normal[3]) noexcept
```

三角形单位法线（逆时针为正面）。

- 返回：三角形退化返回 false。
## ASL/Graphics/TextureLoader.h

#### `CreateTextureFromRgba`（方法）

```cpp
inline Ref<ITexture> CreateTextureFromRgba(IGraphicsDevice& device, UInt32 width, UInt32 height, const UInt8* rgba, String* errorText = nullptr)
```

把 RGBA8 紧密排列的像素上传为纹理。

- 参数 `device`：设备。
- 参数 `width`：宽。
- 参数 `height`：高。
- 参数 `rgba`：像素（长度必须为 width*height*4）。
- 参数 `errorText`：失败原因。
- 返回：纹理；失败返回空。
#### `LoadTextureFromPng`（方法）

```cpp
inline Ref<ITexture> LoadTextureFromPng(IGraphicsDevice& device, const void* data, SizeType size, String* errorText = nullptr)
```

解码 PNG 字节并上传为纹理。

- 参数 `device`：设备。
- 参数 `data`：PNG 文件字节。
- 参数 `size`：字节数。
- 参数 `errorText`：失败原因。
- 返回：纹理；失败返回空。
- 说明：PngCodec 解出来的是 0xAARRGGBB 的 32 位值，这里转成 RGBA8 字节序， 与 `Format::Rgba8Unorm` 的约定一致。
## ASL/Graphics/TriangleMesh.h

#### `TriangleMesh`（类型）

```cpp
class TriangleMesh final {
```

只读三角网格。

#### `TriangleMesh::Build`（方法）

```cpp
bool Build(const Float32* positions, SizeType vertexCount, const UInt32* indices, SizeType indexCount)
```

从顶点与索引构建（拷贝数据）。

- 返回：输入合法返回 true。
#### `TriangleMesh::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否已成功构建。

#### `TriangleMesh::VertexCount`（方法）

```cpp
SizeType VertexCount() const noexcept
```

顶点数。

#### `TriangleMesh::TriangleCount`（方法）

```cpp
SizeType TriangleCount() const noexcept
```

三角形数。

#### `TriangleMesh::Bounds`（方法）

```cpp
const BvhAabb& Bounds() const noexcept
```

包围盒。

#### `TriangleMesh::Positions`（方法）

```cpp
const Float32* Positions() const noexcept
```

顶点位置（3 × VertexCount 个 Float32）。

#### `TriangleMesh::Indices`（方法）

```cpp
const UInt32* Indices() const noexcept
```

索引（3 × TriangleCount 个 UInt32）。

#### `TriangleMesh::ComputeFaceNormals`（方法）

```cpp
SizeType ComputeFaceNormals(Float32* normals) const noexcept
```

计算面法线（每个三角形一个单位向量）。

- 返回：退化三角形个数；参数非法返回 0 且不写输出。
#### `TriangleMesh::ComputeVertexNormals`（方法）

```cpp
SizeType ComputeVertexNormals(Float32* normals) const noexcept
```

计算顶点法线（面积加权平均后归一化）。

- 返回：法线为零的顶点个数；参数非法返回 0 且不写输出。
#### `TriangleMesh::BuildBvh`（方法）

```cpp
bool BuildBvh(Bvh& bvh) const
```

为每个三角形构建包围盒并生成 BVH（顺序与索引一致）。

- 返回：网格有效且构建成功返回 true。
#### `TriangleMesh::IntersectRayAccelerated`（方法）

```cpp
bool IntersectRayAccelerated(const Bvh& bvh, const Float32 origin[3], const Float32 direction[3], Float32 maxDistance, UInt32& triangle, Float32& distance, Float32& u, Float32& v) const noexcept
```

射线与网格的最近命中（BVH 候选筛选）。

- 参数 `bvh`：由本网格 BuildBvh 生成的层次（顺序必须一致）。
#### `TriangleMesh::IntersectRay`（方法）

```cpp
bool IntersectRay(const Float32 origin[3], const Float32 direction[3], Float32 maxDistance, UInt32& triangle, Float32& distance, Float32& u, Float32& v) const noexcept
```

射线与网格的最近命中（全量遍历）。

## ASL/Graphics/VertexTransformKernels.h

#### `VertexPacket4`（类型）

```cpp
struct VertexPacket4 final {
```

4 个顶点的 SoA 包（Position[axis][lane]）。

#### `VertexTransformKernels`（类型）

```cpp
class VertexTransformKernels final {
```

顶点变换内核。

#### `VertexTransformKernels::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2。

#### `VertexTransformKernels::VertexTransformKernels`（方法）

```cpp
VertexTransformKernels()
```

构造 `VertexTransformKernels`：按参数初始化实例。

#### `VertexTransformKernels::TransformPositions`（方法）

```cpp
static void TransformPositions(const Float32* matrix, const VertexPacket4& input, VertexPacket4& output) noexcept
```

变换 4 个位置（含平移列）。

#### `VertexTransformKernels::TransformNormals`（方法）

```cpp
static void TransformNormals(const Float32* normalMatrix, const VertexPacket4& input, VertexPacket4& output) noexcept
```

变换 4 个法线（3x3 线性部分，不归一化）。

#### `VertexTransformKernels::NormalizeNormals`（方法）

```cpp
static void NormalizeNormals(VertexPacket4& packet) noexcept
```

逐 lane 归一化法线；长度为 0 时输出 0。

## ASL/Graphics/Com/ComPtr.h

#### `ComPtr`（类型）

```cpp
class ComPtr {
```

COM 接口的 RAII 包装。

- 类型参数 `T`：COM 接口类型（必须提供 AddRef / Release）。
- 说明：刻意不引入 wrl.h / ComPtrRef：这里只需要"持有 + 释放 + 取地址"三件事， 拖进微软的模板丛林会让每个包含图形后端的 TU 都多编译几千行。
#### `ComPtr::ComPtr`（方法）

```cpp
ComPtr() noexcept
```

空指针。

#### `ComPtr::ComPtr`（方法）

```cpp
ComPtr(std::nullptr_t) noexcept
```

从 nullptr 构造。

- 参数 `value`：空指针。
#### `ComPtr::ComPtr`（方法）

```cpp
explicit ComPtr(T* pointer) noexcept : pointer(pointer)
```

接管一个已持有引用的指针（不 AddRef）。

- 参数 `pointer`：接口指针。
#### `ComPtr::ComPtr`（方法）

```cpp
ComPtr(const ComPtr& other) noexcept : pointer(other.pointer)
```

拷贝：增加引用。

- 参数 `other`：源。
#### `ComPtr::ComPtr`（方法）

```cpp
ComPtr(ComPtr&& other) noexcept : pointer(other.pointer)
```

移动：转移所有权并置空源。

- 参数 `other`：源。
#### `ComPtr::~ComPtr`（方法）

```cpp
~ComPtr()
```

析构：释放引用。

#### `ComPtr::operator`（方法）

```cpp
ComPtr& operator=(const ComPtr& other) noexcept
```

拷贝赋值。

- 参数 `other`：源。
- 返回：自身。
#### `ComPtr::operator`（方法）

```cpp
ComPtr& operator=(ComPtr&& other) noexcept
```

移动赋值。

- 参数 `other`：源。
- 返回：自身。
#### `ComPtr::operator`（方法）

```cpp
ComPtr& operator=(T* value) noexcept
```

接管裸指针（先释放旧值，不 AddRef）。

- 参数 `value`：已持有引用的指针。
- 返回：自身。
#### `ComPtr::Reset`（方法）

```cpp
void Reset() noexcept
```

释放并置空。

#### `ComPtr::Release`（方法）

```cpp
void Release() noexcept
```

Reset 的别名（与 WRL 的叫法保持一致）。

#### `ComPtr::Attach`（方法）

```cpp
void Attach(T* value) noexcept
```

接管一个已持有引用的指针（不 AddRef）。

- 参数 `value`：指针。
#### `ComPtr::Detach`（方法）

```cpp
T* Detach() noexcept
```

放弃所有权并返回裸指针（引用计数不变）。

- 返回：指针。
#### `ComPtr::Get`（方法）

```cpp
T* Get() const noexcept
```

取裸指针。

- 返回：指针（可能为空）。
#### `ComPtr::GetAddressOf`（方法）

```cpp
T** GetAddressOf() noexcept
```

取地址供 CreateXxx 写入（**不**释放旧值，WRL 语义）。

- 返回：指针的地址。
#### `ComPtr::GetAddressOf`（方法）

```cpp
T* const* GetAddressOf() const noexcept
```

取地址供 const 上下文使用（不释放）。

- 返回：指针的地址。
#### `ComPtr::ReleaseAndGetAddressOf`（方法）

```cpp
T** ReleaseAndGetAddressOf() noexcept
```

先释放再取地址（复用同一个 ComPtr 反复创建时用）。

- 返回：指针的地址。
#### `ComPtr::Swap`（方法）

```cpp
void Swap(ComPtr& other) noexcept
```

交换两个指针。

- 参数 `other`：另一个。
#### `ComPtr::operator`（方法）

```cpp
T* operator->() const noexcept
```

接口指针解引用。

- 返回：指针。
#### `ComPtr::operator`（方法）

```cpp
T& operator*() const noexcept
```

解引用（拿到接口引用）。

- 返回：接口引用。
#### `ComPtr::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否非空。

- 返回：非空返回 true。
#### `ComPtr::operator`（方法）

```cpp
bool operator==(const ComPtr& other) const noexcept
```

相等比较。

- 参数 `other`：另一个。
- 返回：相同返回 true。
#### `ComPtr::operator`（方法）

```cpp
bool operator!=(const ComPtr& other) const noexcept
```

不等比较。

- 参数 `other`：另一个。
- 返回：不同返回 true。
#### `ComPtr::operator`（方法）

```cpp
bool operator==(std::nullptr_t value) const noexcept
```

与 nullptr 比较。

- 参数 `value`：空指针。
- 返回：为空返回 true。
#### `ComPtr::operator`（方法）

```cpp
bool operator!=(std::nullptr_t value) const noexcept
```

与 nullptr 比较。

- 参数 `value`：空指针。
- 返回：非空返回 true。
#### `ComPtr::As`（方法）

```cpp
ComPtr<U> As() const noexcept
```

QueryInterface 成另一种接口。

- 类型参数 `U`：目标接口。
- 返回：新接口；不支持时为空。
- 说明：用 `__uuidof(U)` 取 IID；失败返回空指针（不抛异常——探测能力时 "不支持"是正常结果，不是错误）。
#### `ComPtr::As`（方法）

```cpp
bool As(ComPtr<U>& result) const noexcept
```

QueryInterface 到另一种接口，结果写进调用方给的 ComPtr。

- 参数 `result`：输出：新接口（失败时被清空）。
- 类型参数 `U`：目标接口。
- 返回：支持该接口返回 true。
- 说明：这是 WRL 的经典写法（`if (ca.As(one)) { ... }`），与无参的 `As<U>()` 并存：前者不产生临时对象，适合热路径； 后者写法更短，适合一次性场景。
#### `ComPtr::AsIID`（方法）

```cpp
ComPtr<IUnknown> AsIID(const IID& iid) const noexcept
```

按显式 IID 做 QueryInterface（接口没有 uuid 注解时用）。

- 参数 `iid`：接口 IID。
- 返回：新接口；不支持时为空。
#### `Attach`（方法）

```cpp
ComPtr<T> Attach(T* value) noexcept
```

用一个已持有引用的裸指针构造 ComPtr（显式接管）。

- 参数 `value`：裸指针。
- 类型参数 `T`：接口类型。
- 返回：ComPtr。
#### `ThrowIfFailed`（方法）

```cpp
inline void ThrowIfFailed(HRESULT result, const char* what)
```

HRESULT 失败时抛 GraphicsException（消息带动作名与错误码文本）。

- 参数 `result`：HRESULT。
- 参数 `what`：动作描述（通常是接口方法名）。
#### `Hex`（方法）

```cpp
inline String Hex(UInt32 result)
```

把 32 位值转成 8 位十六进制文本（日志/错误信息用）。

- 参数 `result`：值（HRESULT / VkResult / GLenum 都按 32 位看）。
- 返回：文本。
## ASL/Graphics/Compute/ArgumentBuffer.h

#### `ArgumentBuffer`（类型）

```cpp
class ArgumentBuffer final {
```

按布局写入的零分配参数缓冲。

#### `ArgumentBuffer::ArgumentBuffer`（方法）

```cpp
ArgumentBuffer(void* buffer, UInt64 capacity, ShaderLayout layout = ShaderLayout::Std140) noexcept : buffer_(static_cast<unsigned char*>(buffer)) , capacity_(capacity) , layout_(layout)
```

构造并清零。

#### `ArgumentBuffer::Reset`（方法）

```cpp
void Reset() noexcept
```

重新开始并清零。

#### `ArgumentBuffer::SetLayout`（方法）

```cpp
void SetLayout(ShaderLayout layout) noexcept
```

切换布局（会重置）。

#### `ArgumentBuffer::Layout`（方法）

```cpp
ShaderLayout Layout() const noexcept
```

目标布局。

#### `ArgumentBuffer::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否可用。

#### `ArgumentBuffer::WriteFloat`（方法）

```cpp
UInt64 WriteFloat(Float32 value) noexcept
```

写 float。

#### `ArgumentBuffer::WriteInt32`（方法）

```cpp
UInt64 WriteInt32(Int32 value) noexcept
```

写 int32。

#### `ArgumentBuffer::WriteUInt32`（方法）

```cpp
UInt64 WriteUInt32(UInt32 value) noexcept
```

写 uint32。

#### `ArgumentBuffer::WriteBool`（方法）

```cpp
UInt64 WriteBool(bool value) noexcept
```

写布尔（4 字节，0/1）。

#### `ArgumentBuffer::WriteVec2`（方法）

```cpp
UInt64 WriteVec2(Float32 x, Float32 y) noexcept
```

写 vec2。

#### `ArgumentBuffer::WriteVec3`（方法）

```cpp
UInt64 WriteVec3(Float32 x, Float32 y, Float32 z) noexcept
```

写 vec3（12 字节，按 16 对齐，尾部不自动补齐）。

#### `ArgumentBuffer::WriteVec4`（方法）

```cpp
UInt64 WriteVec4(Float32 x, Float32 y, Float32 z, Float32 w) noexcept
```

写 vec4。

#### `ArgumentBuffer::WriteMat4`（方法）

```cpp
UInt64 WriteMat4(const Float32* values) noexcept
```

写 4x4 矩阵（16 个 float，列主序由调用方保证）。

#### `ArgumentBuffer::WriteBytes`（方法）

```cpp
UInt64 WriteBytes(const void* data, UInt64 bytes) noexcept
```

写原始字节块（按 4 字节对齐）。

#### `ArgumentBuffer::AlignTo`（方法）

```cpp
UInt64 AlignTo(UInt64 alignment) noexcept
```

手动对齐（返回对齐后的游标）。

#### `ArgumentBuffer::Offset`（方法）

```cpp
UInt64 Offset() const noexcept
```

当前游标。

#### `ArgumentBuffer::Alignment`（方法）

```cpp
UInt64 Alignment() const noexcept
```

结构体对齐。

#### `ArgumentBuffer::Size`（方法）

```cpp
UInt64 Size() const noexcept
```

按对齐收尾后的总大小。

#### `ArgumentBuffer::Remaining`（方法）

```cpp
UInt64 Remaining() const noexcept
```

剩余容量。

#### `ArgumentBuffer::Capacity`（方法）

```cpp
UInt64 Capacity() const noexcept
```

容量。

## ASL/Graphics/Compute/BindGroupLayout.h

#### `BindingKind`（类型）

```cpp
enum class BindingKind : UInt8 {
```

绑定资源类别。

#### `UniformBuffer`（枚举值）

```cpp
UniformBuffer = 0
```

常量/统一缓冲。

#### `StorageBuffer`（枚举值）

```cpp
StorageBuffer = 1
```

存储缓冲（UAV/SSBO）。

#### `Sampler`（枚举值）

```cpp
Sampler = 2
```

采样器。

#### `SampledTexture`（枚举值）

```cpp
SampledTexture = 3
```

采样纹理。

#### `StorageTexture`（枚举值）

```cpp
StorageTexture = 4
```

存储纹理。

#### `CombinedImageSampler`（枚举值）

```cpp
CombinedImageSampler = 5
```

采样器+纹理合并（GL 风格）。

#### `ShaderStageMask`（类型）

```cpp
enum class ShaderStageMask : UInt8 {
```

阶段可见性位。

#### `Vertex`（枚举值）

```cpp
Vertex = 1u << 0
```

顶点阶段。

#### `Fragment`（枚举值）

```cpp
Fragment = 1u << 1
```

片元阶段。

#### `Compute`（枚举值）

```cpp
Compute = 1u << 2
```

计算阶段。

#### `BindGroupErrors`（类型）

```cpp
enum class BindGroupErrors : UInt32 {
```

布局错误位（一位一因）。

#### `None`（枚举值）

```cpp
None = 0
```

无错误。

#### `DuplicateSlot`（枚举值）

```cpp
DuplicateSlot = 1u << 0
```

槽位重复。

#### `ZeroCount`（枚举值）

```cpp
ZeroCount = 1u << 1
```

数量为 0。

#### `EmptyStageMask`（枚举值）

```cpp
EmptyStageMask = 1u << 2
```

阶段掩码为空。

#### `TooManyBindings`（枚举值）

```cpp
TooManyBindings = 1u << 3
```

绑定条数超过上限。

#### `SlotOutOfRange`（枚举值）

```cpp
SlotOutOfRange = 1u << 4
```

槽位编号越界。

#### `ExceedsSamplers`（枚举值）

```cpp
ExceedsSamplers = 1u << 5
```

采样器数量超限。

#### `ExceedsTextures`（枚举值）

```cpp
ExceedsTextures = 1u << 6
```

纹理数量超限。

#### `ExceedsBuffers`（枚举值）

```cpp
ExceedsBuffers = 1u << 7
```

缓冲数量超限。

#### `operator`（方法）

```cpp
constexpr BindGroupErrors operator|(BindGroupErrors left, BindGroupErrors right) noexcept
```

取错误位（便于组合）。

#### `HasError`（方法）

```cpp
constexpr bool HasError(BindGroupErrors value, BindGroupErrors flag) noexcept
```

是否含指定错误位。

#### `BindingLimits`（类型）

```cpp
struct BindingLimits final {
```

设备描述符上限（0 表示不检查该类）。

#### `BindingLimits::MaxSamplers`（字段）

```cpp
UInt32 MaxSamplers = 16
```

每阶段采样器上限。

#### `BindingLimits::MaxTextures`（字段）

```cpp
UInt32 MaxTextures = 16
```

每阶段纹理上限。

#### `BindingLimits::MaxBuffers`（字段）

```cpp
UInt32 MaxBuffers = 8
```

每阶段缓冲上限。

#### `BindingEntry`（类型）

```cpp
struct BindingEntry final {
```

一条绑定声明。

#### `BindingEntry::Slot`（字段）

```cpp
UInt32 Slot
```

槽位编号。

#### `BindingEntry::Kind`（字段）

```cpp
BindingKind Kind = BindingKind::UniformBuffer
```

资源类别。

#### `BindingEntry::Count`（字段）

```cpp
UInt32 Count = 1
```

数组元素个数（>=1）。

#### `BindingEntry::StageMask`（字段）

```cpp
UInt8 StageMask
```

阶段掩码（见 ShaderStageMask）。

#### `BindGroupLayout`（类型）

```cpp
class BindGroupLayout final {
```

绑定组布局。

#### `BindGroupLayout::MaximumBindings`（字段）

```cpp
static constexpr SizeType MaximumBindings = 16
```

最多绑定条数。

#### `BindGroupLayout::MaximumSlot`（字段）

```cpp
static constexpr UInt32 MaximumSlot = 32
```

槽位编号上限（不含）。

#### `BindGroupLayout::BindGroupLayout`（方法）

```cpp
BindGroupLayout()
```

构造 `BindGroupLayout`：按参数初始化实例。

#### `BindGroupLayout::Add`（方法）

```cpp
BindGroupErrors Add(const BindingEntry& entry) noexcept
```

添加一条绑定；成功返回 None，否则返回原因位。

#### `BindGroupLayout::Count`（方法）

```cpp
SizeType Count() const noexcept
```

绑定条数。

#### `BindGroupLayout::At`（方法）

```cpp
const BindingEntry& At(SizeType index) const noexcept
```

第 index 条绑定（越界返回默认值）。

#### `BindGroupLayout::DescriptorCount`（方法）

```cpp
UInt64 DescriptorCount(BindingKind kind) const noexcept
```

某一类别的描述符总数。

#### `BindGroupLayout::TotalDescriptors`（方法）

```cpp
UInt64 TotalDescriptors() const noexcept
```

所有描述符总数（合并类按一份算，仅用于展示）。

#### `BindGroupLayout::Validate`（方法）

```cpp
BindGroupErrors Validate(const BindingLimits& limits) const noexcept
```

按上限校验，返回超限位。

#### `BindGroupLayout::Key`（方法）

```cpp
UInt64 Key() const noexcept
```

布局键：同键必同布局（槽位、类别、数量、阶段顺序固定）。

#### `BindGroupLayout::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

## ASL/Graphics/Compute/ComputeDispatchPlans.h

#### `DispatchDecision`（类型）

```cpp
struct DispatchDecision final {
```

派发决策结果。

#### `DispatchDecision::Dispatch`（字段）

```cpp
ComputeDispatch Dispatch
```

最终线程网格。

#### `DispatchDecision::LocalX`（字段）

```cpp
UInt32 LocalX = 1
```

X 方向每组线程数。

#### `DispatchDecision::LocalY`（字段）

```cpp
UInt32 LocalY = 1
```

Y 方向每组线程数。

#### `DispatchDecision::NeedsBoundsCheck`（字段）

```cpp
bool NeedsBoundsCheck = false
```

是否需要边界保护。

#### `DispatchDecision::IsValid`（字段）

```cpp
bool IsValid = false
```

是否满足硬件限制。

#### `DispatchDecision::Covered`（字段）

```cpp
UInt64 Covered
```

覆盖的元素数（含越界部分）。

#### `ClampPreferredThreads`（方法）

```cpp
constexpr UInt32 ClampPreferredThreads(UInt32 preferred, const ComputeLimits& limits) noexcept
```

把建议线程数夹到硬件上限。

#### `PlanDispatch1D`（方法）

```cpp
constexpr DispatchDecision PlanDispatch1D(UInt64 elements, UInt32 preferredThreads, const ComputeLimits& limits) noexcept
```

一维派发策略。

#### `PlanDispatch2D`（方法）

```cpp
constexpr DispatchDecision PlanDispatch2D(UInt64 width, UInt64 height, UInt32 preferredThreads, const ComputeLimits& limits) noexcept
```

二维派发策略：Y 尽量吃满线程预算，但不超过问题高度。

#### `TilePlan`（类型）

```cpp
struct TilePlan final {
```

一维分块结果。

#### `TilePlan::TileCount`（字段）

```cpp
UInt64 TileCount
```

总块数。

#### `TilePlan::TailSize`（字段）

```cpp
UInt32 TailSize
```

最后一块的元素数。

#### `TilePlan::LastTileStart`（字段）

```cpp
UInt64 LastTileStart
```

最后一块的起始下标。

#### `Tile1D`（方法）

```cpp
constexpr TilePlan Tile1D(UInt64 total, UInt32 tileSize) noexcept
```

一维分块。

#### `NextPowerOfTwo`（方法）

```cpp
constexpr UInt64 NextPowerOfTwo(UInt64 value) noexcept
```

不小于 value 的最小 2 的幂（0 与 1 都返回 1）。

#### `ReductionLevels`（方法）

```cpp
constexpr UInt32 ReductionLevels(UInt64 count) noexcept
```

并行归约到单值需要的层数（n 个元素）。

#### `ScanSteps`（方法）

```cpp
constexpr UInt32 ScanSteps(UInt64 count) noexcept
```

Blelloch 扫描需要的步数（填充到 2 的幂后取对数）。

#### `MaxGroupsPerSM`（方法）

```cpp
constexpr UInt32 MaxGroupsPerSM(UInt32 threadsPerGroup, UInt32 maxThreadsPerSM, UInt64 sharedBytesPerGroup, UInt64 sharedBytesPerSM) noexcept
```

每个 SM 最多可驻留的线程组数（受线程数与共享内存双重限制）。

#### `OccupancyBasisPoints`（方法）

```cpp
constexpr UInt32 OccupancyBasisPoints(UInt32 activeThreads, UInt32 maxThreadsPerSM) noexcept
```

占用率（基点：10000 = 100%）。

#### `TransferMicroseconds`（方法）

```cpp
constexpr UInt64 TransferMicroseconds(UInt64 byteCount, UInt32 bandwidthGBps) noexcept
```

按带宽估算传输耗时下界（微秒，整数向下取整）。

#### `QueueTask`（类型）

```cpp
struct QueueTask final {
```

队列任务定义。

#### `QueueTask::Priority`（字段）

```cpp
UInt32 Priority
```

优先级（大者优先）。

#### `QueueTask::DependsOn`（字段）

```cpp
UInt32 DependsOn = 0xFFFFFFFFu
```

依赖的任务下标。

#### `QueueTask::Cost`（字段）

```cpp
UInt32 Cost
```

成本（任意整数，调度时不改变顺序）。

#### `QueueScheduler`（类型）

```cpp
class QueueScheduler final {
```

确定性队列调度器。

#### `QueueScheduler::NoDependency`（字段）

```cpp
static constexpr UInt32 NoDependency = 0xFFFFFFFFu
```

无依赖标记。

#### `QueueScheduler::MaximumTasks`（字段）

```cpp
static constexpr SizeType MaximumTasks = 16
```

最多任务数。

#### `QueueScheduler::QueueScheduler`（方法）

```cpp
QueueScheduler()
```

构造 `QueueScheduler`：按参数初始化实例。

#### `QueueScheduler::Add`（方法）

```cpp
bool Add(const QueueTask& task) noexcept
```

添加任务；满表返回 false。

#### `QueueScheduler::Add`（方法）

```cpp
bool Add(UInt32 priority, UInt32 dependsOn, UInt32 cost) noexcept
```

添加任务（便捷重载）。

#### `QueueScheduler::Schedule`（方法）

```cpp
bool Schedule() noexcept
```

计算调度顺序；成环返回 false 且不改写结果。

#### `QueueScheduler::OrderAt`（方法）

```cpp
UInt32 OrderAt(SizeType index) const noexcept
```

调度后第 index 位的任务下标（越界返回 NoDependency）。

#### `QueueScheduler::ScheduledCount`（方法）

```cpp
SizeType ScheduledCount() const noexcept
```

已排入任务数。

#### `QueueScheduler::SkipCount`（方法）

```cpp
UInt32 SkipCount() const noexcept
```

累计跳过次数（饥饿指标）。

#### `QueueScheduler::TotalCost`（方法）

```cpp
UInt64 TotalCost() const noexcept
```

累计成本。

#### `QueueScheduler::TaskCount`（方法）

```cpp
SizeType TaskCount() const noexcept
```

任务数。

#### `QueueScheduler::HighestPriorityIndex`（方法）

```cpp
UInt32 HighestPriorityIndex() const noexcept
```

最高优先级任务的注册下标（空表返回 NoDependency）。

#### `QueueScheduler::Clear`（方法）

```cpp
void Clear() noexcept
```

清空任务与结果。

#### `ReductionPlan`（类型）

```cpp
struct ReductionPlan final {
```

归约规划。

#### `ReductionPlan::Elements`（字段）

```cpp
UInt64 Elements
```

输入元素数。

#### `ReductionPlan::ThreadsPerGroup`（字段）

```cpp
UInt32 ThreadsPerGroup = 1
```

每组线程数。

#### `ReductionPlan::ItemsPerThread`（字段）

```cpp
UInt32 ItemsPerThread = 1
```

每线程处理元素数。

#### `ReductionPlan::Threads`（字段）

```cpp
UInt64 Threads
```

参与第一层的线程数。

#### `ReductionPlan::Groups`（字段）

```cpp
UInt64 Groups
```

线程组数（也是部分和个数）。

#### `ReductionPlan::Stages`（字段）

```cpp
UInt32 Stages
```

总层数（含第一层）。

#### `ReductionPlan::SharedBytes`（字段）

```cpp
UInt64 SharedBytes
```

每组共享内存字节数。

#### `ReductionPlan::NeedsSecondPass`（字段）

```cpp
bool NeedsSecondPass = false
```

是否需要跨组第二趟。

#### `PlanReduction`（方法）

```cpp
constexpr ReductionPlan PlanReduction(UInt64 elements, UInt32 threadsPerGroup, UInt32 itemsPerThread) noexcept
```

规划并行归约。

#### `ScanPlan`（类型）

```cpp
struct ScanPlan final {
```

前缀扫描规划。

#### `ScanPlan::Elements`（字段）

```cpp
UInt64 Elements
```

输入元素数。

#### `ScanPlan::PaddedElements`（字段）

```cpp
UInt64 PaddedElements
```

填充后的元素数（块容量整数倍）。

#### `ScanPlan::Groups`（字段）

```cpp
UInt64 Groups
```

块数（也是块和个数）。

#### `ScanPlan::LookbackLevels`（字段）

```cpp
UInt32 LookbackLevels
```

块和回看层数。

#### `ScanPlan::TempBytes`（字段）

```cpp
UInt64 TempBytes
```

块和临时缓冲字节数（16 字节对齐）。

#### `ScanPlan::RequiresLookback`（字段）

```cpp
bool RequiresLookback = false
```

是否需要跨块回看。

#### `PlanScan`（方法）

```cpp
constexpr ScanPlan PlanScan(UInt64 elements, UInt32 threadsPerGroup, UInt32 itemsPerThread) noexcept
```

规划前缀扫描（Blelloch 风格的分块 + 回看）。

#### `HistogramPlan`（类型）

```cpp
struct HistogramPlan final {
```

直方图规划：共享内存是否放得下所有桶。

#### `HistogramPlan::Bins`（字段）

```cpp
UInt32 Bins
```

桶数。

#### `HistogramPlan::Groups`（字段）

```cpp
UInt32 Groups
```

线程组数。

#### `HistogramPlan::SharedBytesPerGroup`（字段）

```cpp
UInt64 SharedBytesPerGroup
```

每组共享内存字节数。

#### `HistogramPlan::FitsSharedMemory`（字段）

```cpp
bool FitsSharedMemory = false
```

是否满足共享内存上限。

#### `PlanHistogram`（方法）

```cpp
constexpr HistogramPlan PlanHistogram(UInt32 bins, UInt32 groups, UInt64 sharedBytesLimit) noexcept
```

规划共享内存直方图。

#### `KernelGraph`（类型）

```cpp
class KernelGraph final {
```

内核依赖图。

#### `KernelGraph::ResourceBits`（字段）

```cpp
static constexpr UInt32 ResourceBits = 8
```

有效资源位数。

#### `KernelGraph::KernelGraph`（方法）

```cpp
KernelGraph()
```

构造 `KernelGraph`：按参数初始化实例。

#### `KernelGraph::AddPass`（方法）

```cpp
bool AddPass(StringView name, UInt32 reads, UInt32 writes)
```

添加 pass；名字重复或为空返回 false。

#### `KernelGraph::PassCount`（方法）

```cpp
SizeType PassCount() const noexcept
```

pass 数。

#### `KernelGraph::ReadsOf`（方法）

```cpp
UInt32 ReadsOf(SizeType index) const noexcept
```

第 index 个 pass 的读掩码（越界返回 0）。

#### `KernelGraph::WritesOf`（方法）

```cpp
UInt32 WritesOf(SizeType index) const noexcept
```

第 index 个 pass 的写掩码（越界返回 0）。

#### `KernelGraph::HasCycle`（方法）

```cpp
bool HasCycle() const
```

是否存在环。

#### `KernelGraph::BuildOrder`（方法）

```cpp
bool BuildOrder(std::vector<SizeType>& output) const
```

拓扑排序；成环返回 false 且不改写 output。

#### `KernelGraph::BarrierCount`（方法）

```cpp
SizeType BarrierCount(const std::vector<SizeType>& order) const
```

按给定顺序，相邻 pass 之间需要屏障的次数。

#### `KernelGraph::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `KernelCatalogEntry`（类型）

```cpp
struct KernelCatalogEntry final {
```

内核目录条目。

#### `KernelCatalogEntry::Name`（字段）

```cpp
String Name
```

内核名。

#### `KernelCatalogEntry::SignatureKey`（字段）

```cpp
UInt64 SignatureKey
```

签名键（来自 KernelSignature 或自定义哈希）。

#### `KernelCatalogEntry::DispatchKey`（字段）

```cpp
UInt64 DispatchKey
```

派发键（来自 ComputeDispatch）。

#### `ComputeKernelCatalog`（类型）

```cpp
class ComputeKernelCatalog final {
```

计算内核目录。

#### `ComputeKernelCatalog::MaximumEntries`（字段）

```cpp
static constexpr SizeType MaximumEntries = 16
```

最多条目数。

#### `ComputeKernelCatalog::MaximumNameBytes`（字段）

```cpp
static constexpr SizeType MaximumNameBytes = 63
```

名字最大字节数。

#### `ComputeKernelCatalog::ComputeKernelCatalog`（方法）

```cpp
ComputeKernelCatalog()
```

构造 `ComputeKernelCatalog`：按参数初始化实例。

#### `ComputeKernelCatalog::Register`（方法）

```cpp
bool Register(StringView name, UInt64 signatureKey, UInt64 dispatchKey) noexcept
```

注册内核；重名、空名或满表返回 false。

#### `ComputeKernelCatalog::Find`（方法）

```cpp
const KernelCatalogEntry* Find(StringView name) const noexcept
```

按名查找；不存在返回 nullptr。

#### `ComputeKernelCatalog::IndexOf`（方法）

```cpp
Int32 IndexOf(StringView name) const noexcept
```

按名取下标；不存在返回 -1。

#### `ComputeKernelCatalog::Count`（方法）

```cpp
SizeType Count() const noexcept
```

条目数。

#### `ComputeKernelCatalog::Remove`（方法）

```cpp
bool Remove(StringView name) noexcept
```

删除一个内核；不存在返回 false。

#### `ComputeKernelCatalog::VariantKey`（方法）

```cpp
UInt32 VariantKey(StringView name) const noexcept
```

某内核的变体键（不存在返回 0）。

#### `ComputeKernelCatalog::Fingerprint`（方法）

```cpp
UInt32 Fingerprint() const noexcept
```

目录指纹（空目录也有确定的非零值）。

#### `ComputeKernelCatalog::Clear`（方法）

```cpp
void Clear() noexcept
```

清空目录。

## ASL/Graphics/Compute/ComputeProfiling.h

#### `Bottleneck`（类型）

```cpp
enum class Bottleneck : UInt8 {
```

瓶颈类型。

#### `Balanced`（枚举值）

```cpp
Balanced = 0
```

算力与带宽同时受限（拐点）。

#### `Compute`（枚举值）

```cpp
Compute = 1
```

算力受限。

#### `Memory`（枚举值）

```cpp
Memory = 2
```

带宽受限。

#### `RooflineResult`（类型）

```cpp
struct RooflineResult final {
```

Roofline 分析结果（全整数，单位为微秒）。

#### `RooflineResult::ComputeMicroseconds`（字段）

```cpp
UInt64 ComputeMicroseconds
```

按峰值算力换算的耗时（微秒）。

#### `RooflineResult::MemoryMicroseconds`（字段）

```cpp
UInt64 MemoryMicroseconds
```

按峰值带宽换算的耗时（微秒）。

#### `RooflineResult::MinimumMicroseconds`（字段）

```cpp
UInt64 MinimumMicroseconds
```

理论下界（两者较大值，微秒）。

#### `RooflineResult::Bound`（字段）

```cpp
Bottleneck Bound = Bottleneck::Balanced
```

瓶颈判定。

#### `RooflineResult::ArithmeticIntensityMilli`（字段）

```cpp
UInt64 ArithmeticIntensityMilli
```

算术强度 ×1000（FLOP/Byte）。

#### `AnalyzeRoofline`（方法）

```cpp
constexpr RooflineResult AnalyzeRoofline(UInt64 flops, UInt64 bytes, UInt32 peakGflops, UInt32 bandwidthGBps) noexcept
```

分析一次内核的理论下界与瓶颈。

#### `SpeedOfLightBasisPoints`（方法）

```cpp
constexpr UInt32 SpeedOfLightBasisPoints(UInt64 minimumMicroseconds, UInt64 measuredMicroseconds) noexcept
```

达成率（基点）：理论下界 / 实测耗时。

#### `RidgePointMilli`（方法）

```cpp
constexpr UInt64 RidgePointMilli(UInt32 peakGflops, UInt32 bandwidthGBps) noexcept
```

拐点算术强度 ×1000：超过它才可能转为算力受限。

#### `CoalescingResult`（类型）

```cpp
struct CoalescingResult final {
```

一次访存合并分析的结果。

#### `CoalescingResult::Transactions`（字段）

```cpp
UInt32 Transactions
```

缓存行事务数。

#### `CoalescingResult::EfficiencyBasisPoints`（字段）

```cpp
UInt32 EfficiencyBasisPoints
```

带宽效率（基点，10000 = 100%）。

#### `CoalescingResult::BankConflicts`（字段）

```cpp
UInt32 BankConflicts
```

共享内存 bank 冲突数。

#### `CoalescingResult::RequestedBytes`（字段）

```cpp
UInt64 RequestedBytes
```

请求字节数。

#### `CoalescingResult::DistinctLines`（字段）

```cpp
UInt32 DistinctLines
```

不同缓存行数。

#### `MemoryCoalescingModel`（类型）

```cpp
class MemoryCoalescingModel final {
```

访存合并模型。

#### `MemoryCoalescingModel::LaneCount`（字段）

```cpp
static constexpr UInt32 LaneCount = 32
```

固定 warp 宽度。

#### `MemoryCoalescingModel::BankCount`（字段）

```cpp
static constexpr UInt32 BankCount = 32
```

共享内存 bank 数。

#### `MemoryCoalescingModel::DefaultCacheLine`（字段）

```cpp
static constexpr UInt32 DefaultCacheLine = 128
```

默认缓存行字节数。

#### `MemoryCoalescingModel::MemoryCoalescingModel`（方法）

```cpp
MemoryCoalescingModel()
```

构造 `MemoryCoalescingModel`：按参数初始化实例。

#### `MemoryCoalescingModel::Analyze`（方法）

```cpp
static constexpr CoalescingResult Analyze( const UInt32* addresses, UInt32 elementBytes = 4, UInt32 cacheLineBytes = DefaultCacheLine) noexcept
```

分析 32 个 lane 的访问地址。

#### `FenceTracker`（类型）

```cpp
class FenceTracker final {
```

栅栏跟踪器（纯整数，无 GPU 调用）。

#### `FenceTracker::MaximumPending`（字段）

```cpp
static constexpr SizeType MaximumPending = 32
```

最多跟踪的待处理提交。

#### `FenceTracker::FenceTracker`（方法）

```cpp
FenceTracker()
```

构造 `FenceTracker`：按参数初始化实例。

#### `FenceTracker::Submit`（方法）

```cpp
void Submit(UInt64 value) noexcept
```

提交一个栅栏值；非单调或表满时忽略。

#### `FenceTracker::Complete`（方法）

```cpp
void Complete(UInt64 value) noexcept
```

推进 GPU 已完成值。

#### `FenceTracker::IsReady`（方法）

```cpp
bool IsReady(UInt64 value) const noexcept
```

该值是否已被 GPU 完成。

#### `FenceTracker::PendingCount`（方法）

```cpp
SizeType PendingCount() const noexcept
```

仍待 GPU 完成的提交数。

#### `FenceTracker::LastSubmitted`（方法）

```cpp
UInt64 LastSubmitted() const noexcept
```

最后提交值（无提交返回 0）。

#### `FenceTracker::LastCompleted`（方法）

```cpp
UInt64 LastCompleted() const noexcept
```

GPU 已完成值。

#### `FenceTracker::Lag`（方法）

```cpp
UInt64 Lag() const noexcept
```

提交与完成之间的滞后值。

#### `FenceTracker::IsStalled`（方法）

```cpp
bool IsStalled(UInt64 threshold) const noexcept
```

滞后是否超过阈值（用于 CPU 侧节流）。

#### `FenceTracker::ClearPending`（方法）

```cpp
void ClearPending() noexcept
```

清空提交历史（不改动已完成值）。

#### `TimestampProfiler`（类型）

```cpp
class TimestampProfiler final {
```

GPU 时间戳环形分析器。

#### `TimestampProfiler::Capacity`（字段）

```cpp
static constexpr SizeType Capacity = 8
```

窗口容量。

#### `TimestampProfiler::TimestampProfiler`（方法）

```cpp
TimestampProfiler()
```

构造 `TimestampProfiler`：按参数初始化实例。

#### `TimestampProfiler::Begin`（方法）

```cpp
void Begin(UInt64 timestamp) noexcept
```

开始计时（纳秒时间戳）。

#### `TimestampProfiler::End`（方法）

```cpp
void End(UInt64 timestamp) noexcept
```

结束计时并纳入样本；未 Begin 时忽略。

#### `TimestampProfiler::SampleCount`（方法）

```cpp
SizeType SampleCount() const noexcept
```

当前样本数。

#### `TimestampProfiler::TotalNanoseconds`（方法）

```cpp
UInt64 TotalNanoseconds() const noexcept
```

样本总纳秒。

#### `TimestampProfiler::MinMicroseconds`（方法）

```cpp
UInt64 MinMicroseconds() const noexcept
```

最小样本（微秒）。

#### `TimestampProfiler::MaxMicroseconds`（方法）

```cpp
UInt64 MaxMicroseconds() const noexcept
```

最大样本（微秒）。

#### `TimestampProfiler::MedianMicroseconds`（方法）

```cpp
UInt64 MedianMicroseconds() const noexcept
```

中位数（微秒，偶数时取偏大值）。

#### `TimestampProfiler::AverageMicroseconds`（方法）

```cpp
UInt64 AverageMicroseconds() const noexcept
```

平均值（微秒，整数除法）。

#### `TimestampProfiler::WrapCount`（方法）

```cpp
UInt32 WrapCount() const noexcept
```

被覆盖的样本数。

#### `TimestampProfiler::Reset`（方法）

```cpp
void Reset() noexcept
```

清空统计。

#### `UploadRing`（类型）

```cpp
class UploadRing final {
```

逐帧上传环。

#### `UploadRing::MaximumAllocations`（字段）

```cpp
static constexpr SizeType MaximumAllocations = 32
```

最多跟踪的活跃分配。

#### `UploadRing::UploadRing`（方法）

```cpp
constexpr UploadRing(UInt64 capacity, UInt32 retention) noexcept : capacity_(capacity) , retention_(retention)
```

构造容量为 capacity、回收延迟 retention 帧的上传环。

#### `UploadRing::BeginFrame`（方法）

```cpp
void BeginFrame(UInt32 frame) noexcept
```

推进到 frame，回收到期分配。

#### `UploadRing::Allocate`（方法）

```cpp
UInt64 Allocate(UInt64 size, UInt64 alignment = 1) noexcept
```

对齐分配；失败返回 InvalidOffset。

#### `UploadRing::LiveBytes`（方法）

```cpp
UInt64 LiveBytes() const noexcept
```

当前驻留字节。

#### `UploadRing::RetiredBytes`（方法）

```cpp
UInt64 RetiredBytes() const noexcept
```

累计回收字节。

#### `UploadRing::AllocationCount`（方法）

```cpp
SizeType AllocationCount() const noexcept
```

活跃分配数。

#### `UploadRing::WrapCount`（方法）

```cpp
UInt32 WrapCount() const noexcept
```

回绕次数。

#### `UploadRing::Cursor`（方法）

```cpp
UInt64 Cursor() const noexcept
```

当前写游标。

#### `UploadRing::Frame`（方法）

```cpp
UInt32 Frame() const noexcept
```

当前帧。

#### `UploadRing::Capacity`（方法）

```cpp
UInt64 Capacity() const noexcept
```

容量。

#### `UploadRing::CanAllocate`（方法）

```cpp
bool CanAllocate(UInt64 size) const noexcept
```

不分配，判断当前能否放下 size 字节。

#### `UploadRing::Reset`（方法）

```cpp
void Reset() noexcept
```

清空统计与分配。

#### `ResourceState`（类型）

```cpp
enum class ResourceState : UInt8 {
```

资源状态（子集，覆盖常见用途）。

#### `Common`（枚举值）

```cpp
Common = 0
```

通用/未定义。

#### `ShaderRead`（枚举值）

```cpp
ShaderRead = 1
```

着色器只读（SRV）。

#### `UnorderedAccess`（枚举值）

```cpp
UnorderedAccess = 2
```

无序访问（UAV）。

#### `RenderTarget`（枚举值）

```cpp
RenderTarget = 3
```

渲染目标。

#### `DepthWrite`（枚举值）

```cpp
DepthWrite = 4
```

深度写入。

#### `CopySource`（枚举值）

```cpp
CopySource = 5
```

拷贝源。

#### `CopyDest`（枚举值）

```cpp
CopyDest = 6
```

拷贝目标。

#### `IsReadOnlyState`（方法）

```cpp
constexpr bool IsReadOnlyState(ResourceState state) noexcept
```

状态是否只读。

#### `BarrierPlanner`（类型）

```cpp
class BarrierPlanner final {
```

屏障规划器。

#### `BarrierPlanner::MaximumResources`（字段）

```cpp
static constexpr UInt32 MaximumResources = 8
```

最多跟踪的资源数。

#### `BarrierPlanner::BarrierPlanner`（方法）

```cpp
BarrierPlanner()
```

构造 `BarrierPlanner`：按参数初始化实例。

#### `BarrierPlanner::SetState`（方法）

```cpp
void SetState(UInt32 resource, ResourceState state) noexcept
```

直接设置状态（初始化用，不计屏障）。

#### `BarrierPlanner::StateOf`（方法）

```cpp
ResourceState StateOf(UInt32 resource) const noexcept
```

当前状态（越界返回 Common）。

#### `BarrierPlanner::RequiresBarrier`（方法）

```cpp
bool RequiresBarrier(UInt32 resource, ResourceState required) noexcept
```

判断是否需要屏障：返回 true 表示状态不同（需要迁移）。

#### `BarrierPlanner::Apply`（方法）

```cpp
void Apply(UInt32 resource, ResourceState target) noexcept
```

提交一次状态迁移；状态未变计为冗余。

#### `BarrierPlanner::BarrierCount`（方法）

```cpp
UInt32 BarrierCount() const noexcept
```

已提交屏障数。

#### `BarrierPlanner::RedundantCount`（方法）

```cpp
UInt32 RedundantCount() const noexcept
```

冗余提交数。

#### `BarrierPlanner::HazardCount`（方法）

```cpp
UInt32 HazardCount() const noexcept
```

冒险数。

#### `BarrierPlanner::Reset`（方法）

```cpp
void Reset() noexcept
```

重置全部计数与状态。

#### `ComputeBackend`（类型）

```cpp
enum class ComputeBackend : UInt8 {
```

计算后端标签（纯描述，不引入任何后端头文件）。

#### `Generic`（枚举值）

```cpp
Generic = 0
```

未指定 / 通用。

#### `D3D11`（枚举值）

```cpp
D3D11 = 1
```

Direct3D 11。

#### `D3D12`（枚举值）

```cpp
D3D12 = 2
```

Direct3D 12。

#### `Vulkan`（枚举值）

```cpp
Vulkan = 3
```

Vulkan。

#### `Wgsl`（枚举值）

```cpp
Wgsl = 4
```

WebGPU。

#### `OpenCL`（枚举值）

```cpp
OpenCL = 5
```

OpenCL。

#### `ComputeDispatch`（类型）

```cpp
struct ComputeDispatch final {
```

线程网格描述。

#### `ComputeDispatch::GroupsX`（字段）

```cpp
UInt32 GroupsX
```

X 方向线程组数。

#### `ComputeDispatch::GroupsY`（字段）

```cpp
UInt32 GroupsY
```

Y 方向线程组数。

#### `ComputeDispatch::GroupsZ`（字段）

```cpp
UInt32 GroupsZ
```

Z 方向线程组数。

#### `ComputeDispatch::ThreadsPerGroupX`（字段）

```cpp
UInt32 ThreadsPerGroupX = 1
```

每组 X 线程数。

#### `ComputeDispatch::ThreadsPerGroupY`（字段）

```cpp
UInt32 ThreadsPerGroupY = 1
```

每组 Y 线程数。

#### `ComputeDispatch::ThreadsPerGroupZ`（字段）

```cpp
UInt32 ThreadsPerGroupZ = 1
```

每组 Z 线程数。

#### `ComputeDispatch::ThreadsPerGroup`（方法）

```cpp
constexpr UInt64 ThreadsPerGroup() const noexcept
```

每组线程数。

#### `ComputeDispatch::TotalThreads`（方法）

```cpp
constexpr UInt64 TotalThreads() const noexcept
```

总线程数（组数 * 每组线程数）。

#### `ComputeDispatch::IsValid`（方法）

```cpp
constexpr bool IsValid() const noexcept
```

每组线程数是否落在常见上限内，且组数非负。

#### `CeilDivide`（方法）

```cpp
constexpr UInt32 CeilDivide(UInt32 value, UInt32 divisor) noexcept
```

向上取整除法（divisor 为 0 时返回 0）。

#### `MakeDispatch`（方法）

```cpp
constexpr ComputeDispatch MakeDispatch(UInt32 globalX, UInt32 globalY, UInt32 globalZ, UInt32 localX, UInt32 localY, UInt32 localZ) noexcept
```

由全局线程数与每组线程数构造 dispatch。

#### `BufferBinding`（类型）

```cpp
struct BufferBinding final {
```

一条缓冲绑定描述。

#### `BufferBinding::Slot`（字段）

```cpp
UInt32 Slot
```

寄存器 / 描述符槽位。

#### `BufferBinding::ByteWidth`（字段）

```cpp
UInt64 ByteWidth
```

字节宽度。

#### `BufferBinding::Stride`（字段）

```cpp
UInt64 Stride = 1
```

结构化缓冲的元素步长（非结构化可填 1）。

#### `BufferBinding::ReadOnly`（字段）

```cpp
bool ReadOnly = true
```

是否只读。

#### `KernelSignature`（类型）

```cpp
struct KernelSignature final {
```

内核签名：最多 8 条绑定。

#### `KernelSignature::MaximumBindings`（字段）

```cpp
static constexpr SizeType MaximumBindings = 8
```

最大绑定数。

#### `KernelSignature::BindingCount`（字段）

```cpp
SizeType BindingCount
```

实际使用条数。

#### `KernelSignature::IsValid`（方法）

```cpp
constexpr bool IsValid() const noexcept
```

槽位不重复且步长非零时合法。

#### `KernelSignature::IsValidBinding`（方法）

```cpp
static constexpr bool IsValidBinding(const BufferBinding& binding) noexcept
```

单条绑定是否合法。

#### `ComputeLimits`（类型）

```cpp
struct ComputeLimits final {
```

常见硬件限制（可按设备实际能力覆盖）。

#### `ComputeLimits::MaxThreadsPerGroup`（字段）

```cpp
UInt32 MaxThreadsPerGroup = 1024
```

每组最大线程数。

#### `ComputeLimits::MaxGroupsPerDimension`（字段）

```cpp
UInt32 MaxGroupsPerDimension = 65535
```

单维最大线程组数。

#### `ComputeLimits::MaxBindings`（字段）

```cpp
SizeType MaxBindings = KernelSignature::MaximumBindings
```

最大绑定数。

#### `FitsLimits`（方法）

```cpp
constexpr bool FitsLimits(const ComputeDispatch& dispatch, const ComputeLimits& limits) noexcept
```

dispatch 是否满足硬件上限。

#### `AlignTo`（方法）

```cpp
constexpr UInt64 AlignTo(UInt64 value, UInt64 alignment) noexcept
```

向上对齐到 alignment（非 2 的幂同样适用）。

## ASL/Graphics/Compute/FrameGraph.h

#### `FrameGraph`（类型）

```cpp
class FrameGraph final {
```

帧图编译器。

#### `FrameGraph::MaximumPasses`（字段）

```cpp
static constexpr UInt32 MaximumPasses = 16
```

最大 pass 数。

#### `FrameGraph::MaximumResources`（字段）

```cpp
static constexpr UInt32 MaximumResources = 8
```

最大资源数（受 32 位掩码限制，这里取 8 便于表述）。

#### `FrameGraph::InvalidIndex`（字段）

```cpp
static constexpr Int32 InvalidIndex = -1
```

无效索引。

#### `FrameGraph::FrameGraph`（方法）

```cpp
FrameGraph()
```

构造 `FrameGraph`：按参数初始化实例。

#### `FrameGraph::AddResource`（方法）

```cpp
Int32 AddResource(UInt64 size, UInt64 alignment = 16, bool persistent = false) noexcept
```

添加资源，返回索引；超限返回 InvalidIndex。

#### `FrameGraph::AddPass`（方法）

```cpp
Int32 AddPass(UInt32 reads, UInt32 writes) noexcept
```

添加 pass，返回索引；超限返回 InvalidIndex。

#### `FrameGraph::Compile`（方法）

```cpp
bool Compile() noexcept
```

编译；成环返回 false。

#### `FrameGraph::PassCount`（方法）

```cpp
UInt32 PassCount() const noexcept
```

pass 数。

#### `FrameGraph::ResourceCount`（方法）

```cpp
UInt32 ResourceCount() const noexcept
```

资源数。

#### `FrameGraph::IsCompiled`（方法）

```cpp
bool IsCompiled() const noexcept
```

是否已成功编译。

#### `FrameGraph::BarrierCount`（方法）

```cpp
UInt32 BarrierCount() const noexcept
```

屏障数。

#### `FrameGraph::PeakBytes`（方法）

```cpp
UInt64 PeakBytes() const noexcept
```

峰值字节。

#### `FrameGraph::OrderAt`（方法）

```cpp
UInt32 OrderAt(UInt32 position) const noexcept
```

序中第 position 位的 pass 索引（越界返回 0）。

#### `FrameGraph::OffsetOf`（方法）

```cpp
UInt64 OffsetOf(UInt32 resource) const noexcept
```

资源偏移（越界返回 0）。

#### `FrameGraph::FirstUse`（方法）

```cpp
UInt32 FirstUse(UInt32 resource) const noexcept
```

资源首次使用（越界返回 0）。

#### `FrameGraph::LastUse`（方法）

```cpp
UInt32 LastUse(UInt32 resource) const noexcept
```

资源最后使用（越界返回 0）。

#### `FrameGraph::Clear`（方法）

```cpp
void Clear() noexcept
```

清空图与结果。

## ASL/Graphics/Compute/HeapSuballocator.h

#### `HeapSuballocator`（类型）

```cpp
class HeapSuballocator final {
```

堆子分配器（首次适配）。

#### `HeapSuballocator::MaximumBlocks`（字段）

```cpp
static constexpr SizeType MaximumBlocks = 48
```

最大同时存在的空闲块数。

#### `HeapSuballocator::HeapSuballocator`（方法）

```cpp
explicit constexpr HeapSuballocator(UInt64 totalBytes, UInt64 defaultAlignment = 256) noexcept : total_(totalBytes) , defaultAlignment_((defaultAlignment == 0) ? 1 : defaultAlignment)
```

构造一个容量为 totalBytes 的堆。

#### `HeapSuballocator::Reset`（方法）

```cpp
constexpr void Reset() noexcept
```

重置为空堆。

#### `HeapSuballocator::Allocate`（方法）

```cpp
UInt64 Allocate(UInt64 size, UInt64 alignment = 0) noexcept
```

分配；失败返回 InvalidOffset。alignment 为 0 时用默认对齐。

#### `HeapSuballocator::Free`（方法）

```cpp
bool Free(UInt64 offset) noexcept
```

释放某次分配返回的偏移；不存在返回 false。

#### `HeapSuballocator::Used`（方法）

```cpp
UInt64 Used() const noexcept
```

当前占用字节。

#### `HeapSuballocator::PeakUsed`（方法）

```cpp
UInt64 PeakUsed() const noexcept
```

峰值占用字节。

#### `HeapSuballocator::LargestFreeBlock`（方法）

```cpp
UInt64 LargestFreeBlock() const noexcept
```

最大空闲块字节数。

#### `HeapSuballocator::FreeBlockCount`（方法）

```cpp
SizeType FreeBlockCount() const noexcept
```

空闲块数量。

#### `HeapSuballocator::Capacity`（方法）

```cpp
UInt64 Capacity() const noexcept
```

总容量。

#### `HeapSuballocator::FragmentationBasisPoints`（方法）

```cpp
UInt32 FragmentationBasisPoints() const noexcept
```

碎片率（基点）：10000 表示所有空闲都分散，0 表示完全连续。

## ASL/Graphics/Compute/PipelineState.h

#### `PrimitiveTopology`（类型）

```cpp
enum class PrimitiveTopology : UInt8 {
```

图元拓扑。

#### `PointList`（枚举值）

```cpp
PointList = 0
```

点列表。

#### `LineList`（枚举值）

```cpp
LineList = 1
```

线段列表。

#### `LineStrip`（枚举值）

```cpp
LineStrip = 2
```

线段带。

#### `TriangleList`（枚举值）

```cpp
TriangleList = 3
```

三角形列表。

#### `TriangleStrip`（枚举值）

```cpp
TriangleStrip = 4
```

三角形带。

#### `CullMode`（类型）

```cpp
enum class CullMode : UInt8 {
```

剔除模式。

#### `None`（枚举值）

```cpp
None = 0
```

不剔除。

#### `Back`（枚举值）

```cpp
Back = 1
```

剔除背面。

#### `Front`（枚举值）

```cpp
Front = 2
```

剔除正面。

#### `FillMode`（类型）

```cpp
enum class FillMode : UInt8 {
```

填充模式。

#### `Solid`（枚举值）

```cpp
Solid = 0
```

实体填充。

#### `Wireframe`（枚举值）

```cpp
Wireframe = 1
```

线框。

#### `ComparisonFunction`（类型）

```cpp
enum class ComparisonFunction : UInt8 {
```

比较函数。

#### `Always`（枚举值）

```cpp
Always = 0
```

总通过。

#### `Never`（枚举值）

```cpp
Never = 1
```

永不通过。

#### `Less`（枚举值）

```cpp
Less = 2
```

小于。

#### `LessEqual`（枚举值）

```cpp
LessEqual = 3
```

小于等于。

#### `Equal`（枚举值）

```cpp
Equal = 4
```

等于。

#### `NotEqual`（枚举值）

```cpp
NotEqual = 5
```

不等于。

#### `GreaterEqual`（枚举值）

```cpp
GreaterEqual = 6
```

大于等于。

#### `Greater`（枚举值）

```cpp
Greater = 7
```

大于。

#### `BlendOperation`（类型）

```cpp
enum class BlendOperation : UInt8 {
```

混合运算。

#### `Add`（枚举值）

```cpp
Add = 0
```

相加。

#### `Subtract`（枚举值）

```cpp
Subtract = 1
```

相减（源 - 目标）。

#### `ReverseSubtract`（枚举值）

```cpp
ReverseSubtract = 2
```

相减（目标 - 源）。

#### `Min`（枚举值）

```cpp
Min = 3
```

取较小。

#### `Max`（枚举值）

```cpp
Max = 4
```

取较大。

#### `PipelineErrors`（类型）

```cpp
enum class PipelineErrors : UInt32 {
```

管线校验错误位（一位一因，可组合）。

#### `None`（枚举值）

```cpp
None = 0
```

无错误。

#### `InvalidSampleCount`（枚举值）

```cpp
InvalidSampleCount = 1u << 0
```

样本数不在 1/2/4/8/16 内。

#### `EmptyWriteMask`（枚举值）

```cpp
EmptyWriteMask = 1u << 1
```

启用的混合目标写掩码为 0。

#### `InvalidBlendOperation`（枚举值）

```cpp
InvalidBlendOperation = 1u << 2
```

启用的混合目标使用了非法混合运算。

#### `StencilWithoutDepth`（枚举值）

```cpp
StencilWithoutDepth = 1u << 3
```

开启模板但未开启深度。

#### `DepthWriteWithoutTest`（枚举值）

```cpp
DepthWriteWithoutTest = 1u << 4
```

开启深度写入但未开启深度测试。

#### `DepthBiasOutOfRange`（枚举值）

```cpp
DepthBiasOutOfRange = 1u << 5
```

深度偏移超出 [-16, 15]。

#### `RestartOnPointList`（枚举值）

```cpp
RestartOnPointList = 1u << 6
```

点列表开启了图元重启（无意义）。

#### `InvalidTargetCount`（枚举值）

```cpp
InvalidTargetCount = 1u << 7
```

渲染目标数不在 1..8 内。

#### `operator`（方法）

```cpp
constexpr PipelineErrors operator|(PipelineErrors left, PipelineErrors right) noexcept
```

取错误位。

#### `HasError`（方法）

```cpp
constexpr bool HasError(PipelineErrors value, PipelineErrors flag) noexcept
```

是否含指定错误位。

#### `RasterizerState`（类型）

```cpp
struct RasterizerState final {
```

光栅化状态。

#### `RasterizerState::Fill`（字段）

```cpp
FillMode Fill = FillMode::Solid
```

填充模式。

#### `RasterizerState::Cull`（字段）

```cpp
CullMode Cull = CullMode::Back
```

剔除模式。

#### `RasterizerState::FrontCounterClockwise`（字段）

```cpp
bool FrontCounterClockwise = false
```

正面是否为逆时针。

#### `RasterizerState::DepthClip`（字段）

```cpp
bool DepthClip = true
```

是否裁剪深度。

#### `RasterizerState::DepthBias`（字段）

```cpp
Int32 DepthBias
```

常量深度偏移（-16..15）。

#### `RasterizerState::SlopeScaledDepthBias`（字段）

```cpp
Float32 SlopeScaledDepthBias = 0.0f
```

斜率相关深度偏移。

#### `RasterizerState::DepthBiasClamp`（字段）

```cpp
Float32 DepthBiasClamp = 0.0f
```

深度偏移钳制。

#### `DepthStencilState`（类型）

```cpp
struct DepthStencilState final {
```

深度/模板状态。

#### `DepthStencilState::DepthEnable`（字段）

```cpp
bool DepthEnable = true
```

是否启用深度测试。

#### `DepthStencilState::DepthWrite`（字段）

```cpp
bool DepthWrite = true
```

是否写入深度。

#### `DepthStencilState::DepthFunc`（字段）

```cpp
ComparisonFunction DepthFunc = ComparisonFunction::Less
```

深度比较函数。

#### `DepthStencilState::StencilEnable`（字段）

```cpp
bool StencilEnable = false
```

是否启用模板。

#### `DepthStencilState::StencilReadMask`（字段）

```cpp
UInt8 StencilReadMask = 0xFF
```

模板读掩码。

#### `DepthStencilState::StencilWriteMask`（字段）

```cpp
UInt8 StencilWriteMask = 0xFF
```

模板写掩码。

#### `BlendTarget`（类型）

```cpp
struct BlendTarget final {
```

单个渲染目标的混合状态。

#### `BlendTarget::Enable`（字段）

```cpp
bool Enable = false
```

是否启用混合。

#### `BlendTarget::WriteMask`（字段）

```cpp
UInt8 WriteMask = 0x0F
```

写掩码（RGBA 四位）。

#### `BlendTarget::ColorOperation`（字段）

```cpp
BlendOperation ColorOperation = BlendOperation::Add
```

颜色混合运算。

#### `BlendTarget::AlphaOperation`（字段）

```cpp
BlendOperation AlphaOperation = BlendOperation::Add
```

Alpha 混合运算。

#### `BlendState`（类型）

```cpp
struct BlendState final {
```

混合状态（最多 8 个目标）。

#### `BlendState::MaximumTargets`（字段）

```cpp
static constexpr UInt32 MaximumTargets = 8
```

最大目标数。

#### `BlendState::TargetCount`（字段）

```cpp
UInt32 TargetCount = 1
```

实际目标数。

#### `BlendState::AlphaToCoverage`（字段）

```cpp
bool AlphaToCoverage = false
```

是否启用 alpha-to-coverage。

#### `PipelineState`（类型）

```cpp
struct PipelineState final {
```

完整管线状态。

#### `PipelineState::Topology`（字段）

```cpp
PrimitiveTopology Topology = PrimitiveTopology::TriangleList
```

图元拓扑。

#### `PipelineState::SampleCount`（字段）

```cpp
UInt32 SampleCount = 1
```

样本数。

#### `PipelineState::PrimitiveRestart`（字段）

```cpp
bool PrimitiveRestart = false
```

是否启用图元重启（仅带索引时有效）。

#### `Validate`（方法）

```cpp
constexpr PipelineErrors Validate(const PipelineState& state) noexcept
```

校验管线状态，返回错误位组合。

#### `StateKey`（方法）

```cpp
constexpr UInt64 StateKey(const PipelineState& state) noexcept
```

状态键：字段顺序固定，用于排序与去重（浮点不参与）。

#### `DefaultOpaque`（方法）

```cpp
constexpr PipelineState DefaultOpaque() noexcept
```

不透明预设：深度测试+写入、无混合、背面剔除。

#### `DefaultTransparent`（方法）

```cpp
constexpr PipelineState DefaultTransparent() noexcept
```

透明预设：混合开启、不写深度、双面。

## ASL/Graphics/Compute/RenderGraphCompiler.h

#### `RenderGraphQueue`（类型）

```cpp
enum class RenderGraphQueue : UInt8 {
```

执行队列。

#### `Graphics`（枚举值）

```cpp
Graphics = 0
```

图形队列（渲染目标写入）。

#### `Compute`（枚举值）

```cpp
Compute = 1
```

计算队列（无序访问写入）。

#### `Copy`（枚举值）

```cpp
Copy = 2
```

拷贝队列（拷贝源/目标）。

#### `RenderGraphResource`（类型）

```cpp
struct RenderGraphResource final {
```

资源声明。

#### `RenderGraphResource::Size`（字段）

```cpp
UInt64 Size
```

字节尺寸。

#### `RenderGraphResource::Alignment`（字段）

```cpp
UInt64 Alignment = 16
```

起始对齐（0 视为 1）。

#### `RenderGraphResource::Persistent`（字段）

```cpp
bool Persistent = false
```

是否贯穿整帧（生命周期强制覆盖全部 pass）。

#### `RenderGraphResource::Output`（字段）

```cpp
bool Output = false
```

是否帧输出：写它的 pass 不会被剔除。

#### `RenderGraphPass`（类型）

```cpp
struct RenderGraphPass final {
```

pass 声明。

#### `RenderGraphPass::Name`（字段）

```cpp
String Name
```

名称（仅诊断用）。

#### `RenderGraphPass::Reads`（字段）

```cpp
std::vector<UInt32> Reads
```

读取的资源下标。

#### `RenderGraphPass::Writes`（字段）

```cpp
std::vector<UInt32> Writes
```

写入的资源下标。

#### `RenderGraphPass::Queue`（字段）

```cpp
RenderGraphQueue Queue = RenderGraphQueue::Graphics
```

提交到哪条队列。

#### `RenderGraphPass::Cost`（字段）

```cpp
Float64 Cost = 1.0
```

估算耗时（任意统一单位，仅用于队列调度）。

#### `RenderGraphPass::SideEffect`（字段）

```cpp
bool SideEffect = false
```

是否有图外副作用（跳过剔除）。

#### `RenderGraphBarrier`（类型）

```cpp
struct RenderGraphBarrier final {
```

一条屏障记录：在 Pass 之前把 Resource 从 Before 迁移到 After。

#### `RenderGraphBarrier::Resource`（字段）

```cpp
UInt32 Resource
```

资源下标。

#### `RenderGraphBarrier::Before`（字段）

```cpp
ResourceState Before = ResourceState::Common
```

迁移前状态。

#### `RenderGraphBarrier::After`（字段）

```cpp
ResourceState After = ResourceState::Common
```

迁移后状态。

#### `RenderGraphBarrier::Pass`（字段）

```cpp
UInt32 Pass
```

屏障所属的 pass（在该 pass 之前执行）。

#### `RenderGraphPassTiming`（类型）

```cpp
struct RenderGraphPassTiming final {
```

一个 pass 的调度时间。

#### `RenderGraphPassTiming::Start`（字段）

```cpp
Float64 Start = 0.0
```

开始时间。

#### `RenderGraphPassTiming::Finish`（字段）

```cpp
Float64 Finish = 0.0
```

结束时间。

#### `RenderGraphStats`（类型）

```cpp
struct RenderGraphStats final {
```

编译统计。

#### `RenderGraphStats::InputPasses`（字段）

```cpp
UInt32 InputPasses
```

输入 pass 数。

#### `RenderGraphStats::KeptPasses`（字段）

```cpp
UInt32 KeptPasses
```

保留 pass 数。

#### `RenderGraphStats::CulledPasses`（字段）

```cpp
UInt32 CulledPasses
```

剔除 pass 数。

#### `RenderGraphStats::Barriers`（字段）

```cpp
UInt32 Barriers
```

屏障数。

#### `RenderGraphStats::PeakBytes`（字段）

```cpp
UInt64 PeakBytes
```

别名后的峰值字节。

#### `RenderGraphStats::TotalBytes`（字段）

```cpp
UInt64 TotalBytes
```

被保留 pass 触及的资源字节总和。

#### `RenderGraphStats::AliasedBytes`（字段）

```cpp
UInt64 AliasedBytes
```

别名节省的字节（TotalBytes - PeakBytes）。

#### `RenderGraphStats::AliasedResources`（字段）

```cpp
UInt32 AliasedResources
```

与其他资源共享偏移的资源个数。

#### `RenderGraphStats::Makespan`（字段）

```cpp
Float64 Makespan = 0.0
```

三队列并行后的估算总时长。

#### `RenderGraphStats::GraphicsBusy`（字段）

```cpp
Float64 GraphicsBusy = 0.0
```

图形队列忙碌时间。

#### `RenderGraphStats::ComputeBusy`（字段）

```cpp
Float64 ComputeBusy = 0.0
```

计算队列忙碌时间。

#### `RenderGraphStats::CopyBusy`（字段）

```cpp
Float64 CopyBusy = 0.0
```

拷贝队列忙碌时间。

#### `RenderGraphCompiler`（类型）

```cpp
class RenderGraphCompiler final {
```

可扩展渲染图编译器。

#### `RenderGraphCompiler::RenderGraphCompiler`（方法）

```cpp
RenderGraphCompiler()
```

构造 `RenderGraphCompiler`：按参数初始化实例。

#### `RenderGraphCompiler::AddResource`（方法）

```cpp
UInt32 AddResource(RenderGraphResource resource)
```

添加资源。

- 参数 `resource`：资源声明。
- 返回：资源下标。
#### `RenderGraphCompiler::AddPass`（方法）

```cpp
UInt32 AddPass(RenderGraphPass pass)
```

添加 pass。

- 参数 `pass`：pass 声明。
- 返回：pass 下标。
#### `RenderGraphCompiler::AddDependency`（方法）

```cpp
void AddDependency(UInt32 before, UInt32 after)
```

添加显式顺序约束：before 必须在 after 之前执行。

- 参数 `before`：先执行的 pass 下标。
- 参数 `after`：后执行的 pass 下标。
- 说明：只在两个 pass 都被保留时生效；与资源依赖一起参与拓扑排序。
#### `RenderGraphCompiler::Clear`（方法）

```cpp
void Clear() noexcept
```

清空输入与全部编译结果。

#### `RenderGraphCompiler::Compile`（方法）

```cpp
bool Compile(String* error = nullptr)
```

编译整张图。

- 参数 `error`：失败原因（可为空）。
- 返回：成功返回 true；资源越界或成环返回 false。
#### `RenderGraphCompiler::IsCompiled`（方法）

```cpp
bool IsCompiled() const noexcept
```

是否已有成功编译结果。

- 返回：编译成功返回 true。
#### `RenderGraphCompiler::ExecutionOrder`（方法）

```cpp
const std::vector<UInt32>& ExecutionOrder() const noexcept
```

执行顺序（保留 pass 的原始下标）。

- 返回：拓扑序列表。
#### `RenderGraphCompiler::CulledPasses`（方法）

```cpp
const std::vector<UInt32>& CulledPasses() const noexcept
```

被剔除的 pass 下标。

- 返回：剔除列表。
#### `RenderGraphCompiler::Barriers`（方法）

```cpp
const std::vector<RenderGraphBarrier>& Barriers() const noexcept
```

屏障序列。

- 返回：按执行顺序排列的屏障。
#### `RenderGraphCompiler::Offsets`（方法）

```cpp
const std::vector<UInt64>& Offsets() const noexcept
```

资源别名偏移。

- 返回：与资源下标对应的偏移。
#### `RenderGraphCompiler::FirstUse`（方法）

```cpp
const std::vector<UInt32>& FirstUse() const noexcept
```

资源首次使用位置。

- 返回：与资源下标对应的位置。
#### `RenderGraphCompiler::LastUse`（方法）

```cpp
const std::vector<UInt32>& LastUse() const noexcept
```

资源最后使用位置。

- 返回：与资源下标对应的位置。
#### `RenderGraphCompiler::Timings`（方法）

```cpp
const std::vector<RenderGraphPassTiming>& Timings() const noexcept
```

每个 pass 的调度时间（按原始下标）。

- 返回：时间表。
#### `RenderGraphCompiler::Stats`（方法）

```cpp
const RenderGraphStats& Stats() const noexcept
```

编译统计。

- 返回：统计快照。
#### `RenderGraphCompiler::PassCount`（方法）

```cpp
UInt32 PassCount() const noexcept
```

输入 pass 数。

- 返回：pass 数量。
#### `RenderGraphCompiler::ResourceCount`（方法）

```cpp
UInt32 ResourceCount() const noexcept
```

输入资源数。

- 返回：资源数量。
## ASL/Graphics/Compute/ShaderResources.h

#### `RoundUp`（方法）

```cpp
constexpr UInt64 RoundUp(UInt64 value, UInt64 alignment) noexcept
```

向上取整到 alignment。

#### `BufferView`（类型）

```cpp
struct BufferView final {
```

GPU 缓冲视图（纯描述符）。

#### `BufferView::Capacity`（字段）

```cpp
UInt64 Capacity
```

容量字节数。

#### `BufferView::Offset`（字段）

```cpp
UInt64 Offset
```

相对缓冲起点的偏移。

#### `BufferView::Stride`（字段）

```cpp
UInt64 Stride
```

单元素步长。

#### `BufferView::Count`（字段）

```cpp
UInt64 Count
```

元素数。

#### `BufferView::ByteLength`（方法）

```cpp
constexpr UInt64 ByteLength() const noexcept
```

字节长度。

#### `BufferView::IsValid`（方法）

```cpp
constexpr bool IsValid() const noexcept
```

是否合法（不越界、非零尺寸）。

#### `BufferView::OffsetOf`（方法）

```cpp
constexpr UInt64 OffsetOf(UInt64 index) const noexcept
```

第 index 项的字节偏移（不检查下标）。

#### `BufferView::Contains`（方法）

```cpp
constexpr bool Contains(UInt64 index) const noexcept
```

是否包含该下标。

#### `BufferView::Subview`（方法）

```cpp
constexpr BufferView Subview(UInt64 index, UInt64 count) const noexcept
```

取子视图；越界返回全零视图。

#### `BufferView::AlignedOffset`（方法）

```cpp
constexpr UInt64 AlignedOffset() const noexcept
```

按 16 字节对齐的起点（规划提示）。

#### `BufferView::RemainingBytes`（方法）

```cpp
constexpr UInt64 RemainingBytes() const noexcept
```

视图末尾到容量末尾的剩余字节（越界时返回 0）。

#### `DescriptorKind`（类型）

```cpp
enum class DescriptorKind : UInt8 {
```

描述符类别。

#### `CbvSrv`（枚举值）

```cpp
CbvSrv = 0
```

常量缓冲 / 着色器资源视图。

#### `Uav`（枚举值）

```cpp
Uav = 1
```

无序访问视图。

#### `Sampler`（枚举值）

```cpp
Sampler = 2
```

采样器。

#### `RenderTarget`（枚举值）

```cpp
RenderTarget = 3
```

渲染目标视图。

#### `DepthStencil`（枚举值）

```cpp
DepthStencil = 4
```

深度模板视图。

#### `DescriptorPool`（类型）

```cpp
class DescriptorPool final {
```

描述符池。

#### `DescriptorPool::KindCount`（字段）

```cpp
static constexpr UInt32 KindCount = 5
```

类别数。

#### `DescriptorPool::MaximumSlots`（字段）

```cpp
static constexpr UInt32 MaximumSlots = 32
```

每类最大槽数（受 UInt32 位图限制）。

#### `DescriptorPool::InvalidSlot`（字段）

```cpp
static constexpr UInt32 InvalidSlot = 0xFFFFFFFFu
```

分配失败返回值。

#### `DescriptorPool::DescriptorPool`（方法）

```cpp
explicit constexpr DescriptorPool(const UInt32 (&capacities)[KindCount]) noexcept
```

按容量构造；容量会被夹到 [0, 32]。

#### `DescriptorPool::Allocate`（方法）

```cpp
UInt32 Allocate(UInt32 kind, UInt32 count) noexcept
```

找连续 count 个空槽，返回起始槽；失败返回 InvalidSlot。

#### `DescriptorPool::Free`（方法）

```cpp
bool Free(UInt32 kind, UInt32 base) noexcept
```

释放一段（以起始槽标识）；非起始槽或已空返回 false。

#### `DescriptorPool::Used`（方法）

```cpp
UInt32 Used(UInt32 kind) const noexcept
```

已用槽数。

#### `DescriptorPool::FreeCount`（方法）

```cpp
UInt32 FreeCount(UInt32 kind) const noexcept
```

空闲槽数。

#### `DescriptorPool::Peak`（方法）

```cpp
UInt32 Peak(UInt32 kind) const noexcept
```

历史峰值占用槽数。

#### `DescriptorPool::FirstFree`（方法）

```cpp
UInt32 FirstFree(UInt32 kind) const noexcept
```

首个空闲槽（全满返回 InvalidSlot）。

#### `DescriptorPool::CanAllocate`（方法）

```cpp
bool CanAllocate(UInt32 kind, UInt32 count) const noexcept
```

不修改池，判断能否分配连续 count 槽。

#### `DescriptorPool::Reset`（方法）

```cpp
void Reset() noexcept
```

清空所有槽与峰值。

#### `ShaderLayout`（类型）

```cpp
enum class ShaderLayout : UInt8 {
```

目标着色器布局。

#### `Std140`（枚举值）

```cpp
Std140 = 0
```

std140（常量缓冲，数组/结构体 16 字节对齐）。

#### `Std430`（枚举值）

```cpp
Std430 = 1
```

std430（存储缓冲，自然对齐）。

#### `Wgsl`（枚举值）

```cpp
Wgsl = 2
```

WGSL（WebGPU）。

#### `ParameterType`（类型）

```cpp
enum class ParameterType : UInt8 {
```

参数类型。

#### `Float`（枚举值）

```cpp
Float = 0
```

32 位浮点。

#### `Int32`（枚举值）

```cpp
Int32 = 1
```

32 位有符号整数。

#### `UInt32`（枚举值）

```cpp
UInt32 = 2
```

32 位无符号整数。

#### `Bool`（枚举值）

```cpp
Bool = 3
```

布尔（按 4 字节存放）。

#### `Vec2`（枚举值）

```cpp
Vec2 = 4
```

二维向量。

#### `Vec3`（枚举值）

```cpp
Vec3 = 5
```

三维向量。

#### `Vec4`（枚举值）

```cpp
Vec4 = 6
```

四维向量。

#### `Mat3`（枚举值）

```cpp
Mat3 = 7
```

3x3 矩阵。

#### `Mat4`（枚举值）

```cpp
Mat4 = 8
```

4x4 矩阵。

#### `TypeLayout`（类型）

```cpp
struct TypeLayout final {
```

类型布局：尺寸与对齐。

#### `TypeLayout::Size`（字段）

```cpp
UInt32 Size
```

字节尺寸。

#### `TypeLayout::Alignment`（字段）

```cpp
UInt32 Alignment = 1
```

字节对齐。

#### `LayoutOf`（方法）

```cpp
constexpr TypeLayout LayoutOf(ParameterType type, ShaderLayout layout) noexcept
```

类型在指定布局下的尺寸与对齐。

#### `ArrayStride`（方法）

```cpp
constexpr UInt64 ArrayStride(ParameterType element, ShaderLayout layout) noexcept
```

数组元素步长。

#### `ArrayAlignment`（方法）

```cpp
constexpr UInt64 ArrayAlignment(ParameterType element, ShaderLayout layout) noexcept
```

数组整体的对齐要求。

#### `StructAlignment`（方法）

```cpp
constexpr UInt64 StructAlignment(UInt64 maximumMemberAlignment, ShaderLayout layout) noexcept
```

结构体对齐：std140 强制 16，其余取成员最大对齐。

#### `LayoutBuilder`（类型）

```cpp
class LayoutBuilder final {
```

增量布局构建器（零分配，纯值语义）。

#### `LayoutBuilder::LayoutBuilder`（方法）

```cpp
explicit constexpr LayoutBuilder(ShaderLayout layout = ShaderLayout::Std140, UInt64 baseOffset = 0) noexcept : layout_(layout) , cursor_(baseOffset)
```

构造；baseOffset 用于嵌套在已有偏移之后。

#### `LayoutBuilder::Reset`（方法）

```cpp
constexpr void Reset(ShaderLayout layout, UInt64 baseOffset = 0) noexcept
```

重置布局类型与起始偏移。

#### `LayoutBuilder::Add`（方法）

```cpp
constexpr UInt64 Add(ParameterType type) noexcept
```

追加一个成员，返回其偏移。

#### `LayoutBuilder::AddArray`（方法）

```cpp
constexpr UInt64 AddArray(ParameterType element, UInt32 count) noexcept
```

追加数组，返回首元素偏移。

#### `LayoutBuilder::AddStruct`（方法）

```cpp
constexpr UInt64 AddStruct(UInt64 alignment, UInt64 size) noexcept
```

追加嵌套结构体（已知其对齐与大小），返回偏移。

#### `LayoutBuilder::Offset`（方法）

```cpp
constexpr UInt64 Offset() const noexcept
```

当前已写入字节数（未按结构体对齐收尾）。

#### `LayoutBuilder::Alignment`（方法）

```cpp
constexpr UInt64 Alignment() const noexcept
```

结构体对齐。

#### `LayoutBuilder::Size`（方法）

```cpp
constexpr UInt64 Size() const noexcept
```

结构体总大小（按对齐收尾）。

#### `LayoutBuilder::Layout`（方法）

```cpp
constexpr ShaderLayout Layout() const noexcept
```

当前布局。

#### `PermutationTable`（类型）

```cpp
class PermutationTable final {
```

着色器变体开关表。

#### `PermutationTable::MaximumFlags`（字段）

```cpp
static constexpr SizeType MaximumFlags = 16
```

最多开关数。

#### `PermutationTable::PermutationTable`（方法）

```cpp
PermutationTable()
```

构造 `PermutationTable`：按参数初始化实例。

#### `PermutationTable::DefineFlag`（方法）

```cpp
bool DefineFlag(UInt32 bit) noexcept
```

注册一个开关位；重复或已满返回 false。

#### `PermutationTable::FlagCount`（方法）

```cpp
SizeType FlagCount() const noexcept
```

已注册开关数。

#### `PermutationTable::HasFlag`（方法）

```cpp
bool HasFlag(UInt32 bit) const noexcept
```

该位是否已注册。

#### `PermutationTable::IsValidMask`（方法）

```cpp
bool IsValidMask(UInt32 mask) const noexcept
```

掩码是否只用到已注册位。

#### `PermutationTable::SetFlagCount`（方法）

```cpp
SizeType SetFlagCount(UInt32 mask) const noexcept
```

掩码中已注册位的个数。

#### `PermutationTable::CombinationCount`（方法）

```cpp
UInt64 CombinationCount() const noexcept
```

组合数：2^已注册数量。

#### `PermutationTable::KeywordText`（方法）

```cpp
String KeywordText(UInt32 mask) const
```

生成关键字文本（按位号升序、空格分隔）。

#### `PermutationTable::VariantKey`（方法）

```cpp
UInt32 VariantKey(UInt32 mask) const
```

变体键：对关键字文本做 FNV-1a，取低 32 位。

#### `SubresourceRange`（类型）

```cpp
struct SubresourceRange final {
```

纹理子资源范围（mip × 数组层）。

#### `SubresourceRange::MipBase`（字段）

```cpp
UInt32 MipBase
```

起始 mip。

#### `SubresourceRange::MipCount`（字段）

```cpp
UInt32 MipCount
```

mip 层数。

#### `SubresourceRange::SliceBase`（字段）

```cpp
UInt32 SliceBase
```

起始数组层。

#### `SubresourceRange::SliceCount`（字段）

```cpp
UInt32 SliceCount
```

数组层数。

#### `SubresourceRange::Normalize`（方法）

```cpp
constexpr bool Normalize(UInt32 totalMips, UInt32 totalSlices) noexcept
```

归一化到资源实际尺寸；非法时整个范围归零并返回 false。

#### `SubresourceRange::IsValid`（方法）

```cpp
constexpr bool IsValid() const noexcept
```

是否有效（非空）。

#### `SubresourceRange::Count`（方法）

```cpp
constexpr UInt64 Count() const noexcept
```

子资源总数。

#### `SubresourceRange::Overlaps`（方法）

```cpp
static constexpr bool Overlaps(const SubresourceRange& left, const SubresourceRange& right) noexcept
```

两个范围是否重叠（mip 与 slice 同时相交）。

#### `SubresourceRange::Contains`（方法）

```cpp
static constexpr bool Contains(const SubresourceRange& outer, const SubresourceRange& inner) noexcept
```

outer 是否完整包含 inner。

#### `SubresourceRange::IntersectionCount`（方法）

```cpp
static constexpr UInt64 IntersectionCount( const SubresourceRange& left, const SubresourceRange& right) noexcept
```

交集子资源数（不相交为 0）。

#### `SubresourceRange::MipAt`（方法）

```cpp
constexpr UInt32 MipAt(UInt64 index) const noexcept
```

扁平索引对应的 mip（越界返回 MipBase）。

#### `SubresourceRange::SliceAt`（方法）

```cpp
constexpr UInt32 SliceAt(UInt64 index) const noexcept
```

扁平索引对应的数组层（越界返回 SliceBase）。

#### `DefaultRowPitchAlignment`（字段）

```cpp
inline constexpr UInt32 DefaultRowPitchAlignment = 256
```

默认行间距对齐（D3D12/Vulkan 的通用要求）。

#### `MipLevelCount`（方法）

```cpp
constexpr UInt32 MipLevelCount(UInt32 width, UInt32 height) noexcept
```

完整 mip 链的层数。

#### `MipDimension`（方法）

```cpp
constexpr UInt32 MipDimension(UInt32 base, UInt32 level) noexcept
```

第 level 级 mip 的尺寸（宽高各自独立减半，不小于 1）。

#### `RowPitch`（方法）

```cpp
constexpr UInt64 RowPitch(UInt32 width, UInt32 bytesPerBlock, UInt32 blockWidth, UInt32 alignment = DefaultRowPitchAlignment) noexcept
```

行间距：按块宽折算后向上对齐。

#### `SliceSize`（方法）

```cpp
constexpr UInt64 SliceSize(UInt32 width, UInt32 height, UInt32 bytesPerBlock, UInt32 blockWidth, UInt32 blockHeight, UInt32 mipLevels) noexcept
```

单个数组切片的字节数（含全部 mip）。

#### `TotalSize`（方法）

```cpp
constexpr UInt64 TotalSize(UInt32 width, UInt32 height, UInt32 bytesPerBlock, UInt32 blockWidth, UInt32 blockHeight, UInt32 mipLevels, UInt32 arraySize) noexcept
```

整个资源字节数（切片 * 数组层数）。

#### `SubresourceIndex`（方法）

```cpp
constexpr UInt32 SubresourceIndex(UInt32 mipLevel, UInt32 arraySlice, UInt32 mipLevels) noexcept
```

子资源索引。

#### `BytesPerBlock`（方法）

```cpp
constexpr UInt32 BytesPerBlock(UInt32 bytesPerPixel, UInt32 blockWidth, UInt32 blockHeight) noexcept
```

常用格式的字节每块（BC 系列按 4x4 块计）。

#### `TransientResource`（类型）

```cpp
struct TransientResource final {
```

一条瞬态资源需求。

#### `TransientResource::Size`（字段）

```cpp
UInt64 Size
```

字节尺寸。

#### `TransientResource::Alignment`（字段）

```cpp
UInt64 Alignment = 16
```

起始对齐（0 视为 1）。

#### `TransientResource::FirstUse`（字段）

```cpp
UInt32 FirstUse
```

首次使用 pass 下标。

#### `TransientResource::LastUse`（字段）

```cpp
UInt32 LastUse
```

最后使用 pass 下标（闭区间）。

#### `TransientAllocator`（类型）

```cpp
class TransientAllocator final {
```

瞬态资源别名分配器。

#### `TransientAllocator::TransientAllocator`（方法）

```cpp
TransientAllocator()
```

构造 `TransientAllocator`：按参数初始化实例。

#### `TransientAllocator::Plan`（方法）

```cpp
static UInt64 Plan(const TransientResource* resources, SizeType count, UInt64* offsets)
```

规划偏移；返回峰值字节数。

- 参数 `resources`：资源列表。
- 参数 `count`：条目数。
- 参数 `offsets`：输出偏移（容量 >= count，可为空）。
#### `IndirectCommandKind`（类型）

```cpp
enum class IndirectCommandKind : UInt8 {
```

间接命令类型。

#### `Dispatch`（枚举值）

```cpp
Dispatch = 0
```

计算派发（12 字节）。

#### `Draw`（枚举值）

```cpp
Draw = 1
```

非索引绘制（16 字节）。

#### `DrawIndexed`（枚举值）

```cpp
DrawIndexed = 2
```

索引绘制（20 字节）。

#### `IndirectDispatch`（类型）

```cpp
struct IndirectDispatch final {
```

间接派发参数。

#### `IndirectDispatch::GroupsX`（字段）

```cpp
UInt32 GroupsX
```

X 组数。

#### `IndirectDispatch::GroupsY`（字段）

```cpp
UInt32 GroupsY
```

Y 组数。

#### `IndirectDispatch::GroupsZ`（字段）

```cpp
UInt32 GroupsZ
```

Z 组数。

#### `IndirectDraw`（类型）

```cpp
struct IndirectDraw final {
```

非索引绘制参数。

#### `IndirectDraw::VertexCount`（字段）

```cpp
UInt32 VertexCount
```

顶点数。

#### `IndirectDraw::InstanceCount`（字段）

```cpp
UInt32 InstanceCount
```

实例数。

#### `IndirectDraw::FirstVertex`（字段）

```cpp
UInt32 FirstVertex
```

首顶点。

#### `IndirectDraw::FirstInstance`（字段）

```cpp
UInt32 FirstInstance
```

首实例。

#### `IndirectCommandLayout`（类型）

```cpp
class IndirectCommandLayout final {
```

间接命令布局工具。

#### `IndirectCommandLayout::IndirectCommandLayout`（方法）

```cpp
IndirectCommandLayout()
```

构造 `IndirectCommandLayout`：按参数初始化实例。

#### `IndirectCommandLayout::CommandBytes`（方法）

```cpp
static constexpr UInt32 CommandBytes(IndirectCommandKind kind) noexcept
```

单条命令的字节数。

#### `IndirectCommandLayout::RequiredBytes`（方法）

```cpp
static constexpr UInt64 RequiredBytes(IndirectCommandKind kind, UInt64 count) noexcept
```

count 条命令所需字节数。

#### `IndirectCommandLayout::AlignOffset`（方法）

```cpp
static constexpr UInt64 AlignOffset(UInt64 offset, UInt64 alignment) noexcept
```

把偏移向上对齐。

#### `IndirectCommandLayout::WriteDispatch`（方法）

```cpp
static bool WriteDispatch(void* buffer, UInt64 capacity, UInt64 offset, const IndirectDispatch& arguments) noexcept
```

写入 dispatch 参数；容量不足返回 false。

#### `IndirectCommandLayout::ReadDispatch`（方法）

```cpp
static IndirectDispatch ReadDispatch(const void* buffer, UInt64 capacity, UInt64 offset) noexcept
```

读回 dispatch 参数；越界返回全零。

#### `IndirectCommandLayout::WriteDraw`（方法）

```cpp
static bool WriteDraw(void* buffer, UInt64 capacity, UInt64 offset, const IndirectDraw& arguments) noexcept
```

写入 draw 参数；容量不足返回 false。

#### `IndirectCommandLayout::ReadDraw`（方法）

```cpp
static IndirectDraw ReadDraw(const void* buffer, UInt64 capacity, UInt64 offset) noexcept
```

读回 draw 参数；越界返回全零。

## ASL/Graphics/Direct3D11/D3D11Advanced.h

#### `ComPtr`（别名）

```cpp
using ComPtr = ASL::Graphics::Com::ComPtr<T>
```

COM 智能指针（共用实现见 `Graphics/Com/ComPtr.h`）。

- 类型参数 `T`：COM 接口类型。
#### `D3D11InputElementDesc`（类型）

```cpp
struct D3D11InputElementDesc {
```

输入布局中的一个元素（对应一个 HLSL 语义）。

#### `D3D11InputElementDesc::SemanticName`（字段）

```cpp
const char* SemanticName = nullptr
```

语义名（不含索引），例如 "POSITION"。必须指向生命周期覆盖 Build 的字符串。

#### `D3D11InputElementDesc::SemanticIndex`（字段）

```cpp
UInt32 SemanticIndex
```

语义索引，例如 TEXCOORD1 的 1。

#### `D3D11InputElementDesc::Format`（字段）

```cpp
DXGI_FORMAT Format = DXGI_FORMAT_R32G32B32_FLOAT
```

元素格式，决定读取的分量与类型。

#### `D3D11InputElementDesc::InputSlot`（字段）

```cpp
UInt32 InputSlot
```

输入槽号（0..15）。顶点数据通常用 0，实例数据用 1。

#### `D3D11InputElementDesc::AlignedByteOffset`（字段）

```cpp
UInt32 AlignedByteOffset = 0xFFFFFFFFu
```

相对槽起始的字节偏移；0xFFFFFFFF 表示由构建器按前面的元素累加。

#### `D3D11InputElementDesc::PerInstance`（字段）

```cpp
bool PerInstance = false
```

是否每实例前进一次（而非每顶点）。

#### `D3D11InputElementDesc::InstanceStepRate`（字段）

```cpp
UInt32 InstanceStepRate = 1
```

实例步进率：每多少个实例前进一次；PerInstance 为 false 时被忽略。

#### `InputSlotCapacity`（字段）

```cpp
inline constexpr UInt32 InputSlotCapacity = 16
```

IA 阶段的输入槽上限：D3D11 固定为 16 个槽位（槽号 0..15）， 超出这个范围的 InputSlot 会被 CreateInputLayout 直接拒绝。

#### `InputElementCapacity`（字段）

```cpp
inline constexpr SizeType InputElementCapacity = 32
```

单个输入布局的元素上限。D3D11 的输入签名以每寄存器 4 个分量为单位， 实际可表达的独立语义远少于这个数，32 是一个保守且不会触发驱动差异的上限。

#### `RenderTargetCapacity`（字段）

```cpp
inline constexpr SizeType RenderTargetCapacity = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT
```

同时绑定的渲染目标上限（D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT）。

#### `UnsignedText`（方法）

```cpp
inline String UnsignedText(UInt64 value)
```

无符号整数转十进制文本（避免为日志信息引入 StringFormat 依赖）。

- 参数 `value`：待转换的数值。
- 返回：不含前导零的十进制表示；0 返回 "0"。
#### `HexText`（方法）

```cpp
inline String HexText(UInt32 value)
```

32 位值转 "0xXXXXXXXX" 形式的固定宽度十六进制文本。

- 参数 `value`：待转换的数值（HRESULT / 特性等级 / 标志位都按位看）。
- 返回：10 个字符：前缀 "0x" 加 8 位大写十六进制。
#### `AppendField`（方法）

```cpp
inline void AppendField(String& text, const char* label, UInt64 value)
```

按 "label = value\n" 追加一行键值对，供各 ToText 汇总使用。

- 参数 `text`：被追加的目标。
- 参数 `label`：字段名，直接写入（要求是 ASCII 字面量）。
- 参数 `value`：数值。
#### `PackArgb`（方法）

```cpp
inline UInt32 PackArgb(UInt32 red, UInt32 green, UInt32 blue, UInt32 alpha) noexcept
```

把 8 位分量打包成 0xAARRGGBB。

- 参数 `red`：红通道。
- 参数 `green`：绿通道。
- 参数 `blue`：蓝通道。
- 参数 `alpha`：透明度通道。
- 返回：0xAARRGGBB 像素值。
#### `QuantizeUnorm`（方法）

```cpp
inline UInt32 QuantizeUnorm(Float32 value) noexcept
```

把 0..1 的浮点分量量化成 8 位（含钳制与四舍五入）。

- 参数 `value`：浮点分量。
- 返回：0..255 的整数值。
#### `HalfToSingle`（方法）

```cpp
inline Float32 HalfToSingle(UInt16 half) noexcept
```

半精度（IEEE 754 binary16）转单精度。

- 参数 `half`：16 位原始位型。
- 返回：等值的单精度浮点。
#### `FormatByteSize`（方法）

```cpp
inline UInt32 FormatByteSize(DXGI_FORMAT format) noexcept
```

DXGI 格式的每像素字节数（仅覆盖输入布局与回读用到的常见格式）。

- 参数 `format`：DXGI 格式。
- 返回：字节数；格式不受支持时返回 0，调用方据此报错。
#### `FormatHlslType`（方法）

```cpp
inline const char* FormatHlslType(DXGI_FORMAT format) noexcept
```

把输入布局格式映射成等价宽度与类型类的 HLSL 类型名。

- 参数 `format`：DXGI 格式。
- 返回：形如 "float3" / "uint4" 的字面量；不受支持时返回 nullptr。
- 说明：该映射只用于生成"输入签名桩"（见 `MakeInputSignatureBlob`）： D3D11 的 CreateInputLayout 必须拿到一段已编译着色器的输入签名， 而 Build() 的调用方只想描述布局、并不持有 VS。桩函数的签名与布局 一一对应，因此 D3D 的校验结果与实际使用时的校验等价。 UNORM/SNORM 输入在着色器里就是 float，所以映射到 float 家族。
#### `InferInputFormat`（方法）

```cpp
inline DXGI_FORMAT InferInputFormat(D3D_REGISTER_COMPONENT_TYPE component, BYTE mask) noexcept
```

由反射的组件类型 + 掩码推出等价的 DXGI 输入格式。

- 参数 `component`：输入签名的寄存器组件类型。
- 参数 `mask`：分量掩码：bit0=x、bit1=y、bit2=z、bit3=w。
- 返回：对应的 DXGI 格式；组合无法表达时返回 DXGI_FORMAT_UNKNOWN。
- 说明：16 位格式没有 R16G16B16 这一档，三位分量只能退化成 R16G16B16A16 （多出来的 alpha 分量在布局里是多余的字节，但着色器只读 .xyz， 结果正确；换成任何其它 16 位三通道写法都不合法）。
#### `MakeInputSignatureBlob`（方法）

```cpp
inline bool MakeInputSignatureBlob(const D3D11InputElementDesc* elements, SizeType count, String& error, ComPtr<ID3DBlob>& blob)
```

编译一段"输入签名桩"顶点着色器，供 Build() 在无字节码时建布局。

- 参数 `elements`：输入元素描述（语义名与格式必须已就绪）。
- 参数 `count`：元素个数。
- 参数 `error`：输出：失败原因。
- 参数 `blob`：输出：编译产物（其输入签名与元素一一对应）。
- 返回：编译成功返回 true。
- 说明：D3D11 的 CreateInputLayout 不接受空签名（实测返回 E_INVALIDARG）， 因此"只有布局描述、没有 VS"的场景必须自己造一个签名。这里按元素 生成结构体并编译成 vs_4_0：签名块与设备特性等级无关，用 4_0 是为了 让 10_0 级别的设备也能走通 Build()。 桩函数不读取参数，实测未使用的输入参数仍会完整保留在签名块里。
#### `RowToArgb`（方法）

```cpp
inline bool RowToArgb(const UInt8* row, UInt32 width, DXGI_FORMAT format, UInt32* destination) noexcept
```

把一行像素数据转换成 0xAARRGGBB。

- 参数 `row`：源行起始地址（紧密排列，无额外填充）。
- 参数 `width`：该行的像素个数。
- 参数 `format`：源格式，仅支持 8 位 RGBA/BGRA 与 RGBA 16F/32F。
- 参数 `destination`：输出缓冲，至少 width 个元素。
- 返回：格式受支持并完成转换返回 true。
- 说明：回读路径统一输出 0xAARRGGBB，是为了让调用方无论目标格式是 R8G8B8A8 还是 B8G8R8A8 都能用同一套断言（也避免了在测试里到处写通道交换）。
#### `NarrowWide`（方法）

```cpp
inline void NarrowWide(const wchar_t* source, SizeType capacity, char* destination) noexcept
```

把 WCHAR 适配器名压成 ASCII（非 ASCII 字符替换为 '?'）。

- 参数 `source`：以 0 结尾的宽字符串。
- 参数 `capacity`：目标缓冲的字符数（含结尾 0）。
- 参数 `destination`：目标缓冲。
- 说明：与后端 DescribeAdapter 的做法一致：厂商名都是 ASCII，为一个显示名 引入 UTF-8 转换层不划算；非 ASCII 部分显式变成 '?' 而不是截断， 便于人眼判断"这里本来有非 ASCII 字符"。
#### `HasInstanceSuffix`（方法）

```cpp
inline bool HasInstanceSuffix(const char* name) noexcept
```

判断语义名（已去掉尾部数字）是否以 INSTANCE 结尾。

- 参数 `name`：语义名。
- 返回：以 INSTANCE 结尾（ASCII 不区分大小写）返回 true。
#### `SplitSemantic`（方法）

```cpp
inline void SplitSemantic(const char* name, String& base, UInt32& index)
```

拆出语义名的尾部数字（"TEXCOORD1" → "TEXCOORD" + 1）。

- 参数 `name`：完整语义名。
- 参数 `base`：输出：去掉尾部数字的部分。
- 参数 `index`：输出：尾部数字；没有数字时为 0。
#### `D3D11ReflectedBinding`（类型）

```cpp
struct D3D11ReflectedBinding {
```

反射出的一个着色器绑定（常量缓冲区 / 资源 / 输入参数共用）。

- 说明：三类信息共用一个结构是为了让日志与断言只写一次；字段的语义随来源变化： 常量缓冲区填 `Size`（字节）与 `Flags`（D3D_SHADER_BUFFER_FLAGS）， 资源填 `BindCount`（数组元素个数）与 `Flags`（D3D_SHADER_INPUT_FLAGS）， 输入参数只填 `Name` 与 `BindPoint`（输入寄存器序号）。
#### `D3D11ReflectedBinding::Name`（字段）

```cpp
String Name
```

名称。常量缓冲区是 CB 名，资源是变量名，输入参数是语义名（含语义索引）。

#### `D3D11ReflectedBinding::BindPoint`（字段）

```cpp
UInt32 BindPoint
```

绑定槽位。输入参数上是寄存器序号（r0、r1…）。

#### `D3D11ReflectedBinding::BindCount`（字段）

```cpp
UInt32 BindCount
```

绑定数量：资源数组的 `BindCount`，非数组为 1；常量缓冲区与输入参数恒为 1。

#### `D3D11ReflectedBinding::Size`（字段）

```cpp
UInt32 Size
```

常量缓冲区的字节大小（含编译器补齐到 16 字节的部分）；其它类型为 0。

#### `D3D11ReflectedBinding::Flags`（字段）

```cpp
UInt32 Flags
```

原始标志位：常量缓冲区取 D3D_SHADER_BUFFER_FLAGS，资源取 D3D_SHADER_INPUT_FLAGS。

#### `D3D11ShaderReflection`（类型）

```cpp
class D3D11ShaderReflection final {
```

着色器反射结果：常量缓冲区、绑定资源、输入签名的人读快照。

- 说明：反射对象本身（ID3D11ShaderReflection）只在 Reflect 期间存在：这里把需要 的信息全部拷贝成值，因此结果可以长期保存、跨线程读取，也不会拖住设备。 输入签名的"槽位"信息在 D3D 的签名描述里并不存在（D3D11 的签名只给 寄存器号），`InputSlotCount` 因此按"不同寄存器号的个数"估算， 这正好等于无实例化时实际用到的槽数上界。
#### `D3D11ShaderReflection::Reflect`（方法）

```cpp
static bool Reflect(const void* bytecode, SizeType size, D3D11ShaderReflection& out, String& error)
```

对已编译的着色器字节码做反射。

- 参数 `bytecode`：D3DCompile 产物或等价签名的字节码首地址。
- 参数 `size`：字节码长度。
- 参数 `out`：输出：反射结果（失败时被清空）。
- 参数 `error`：输出：失败原因。
- 返回：反射成功返回 true。
- 说明：只接受 D3D11 着色器（vs_5_0/gs_5_0/ps_5_0 等）；D3D9 字节码或非着色器 blob 会让 D3DReflect 返回 E_INVALIDARG，这里翻译成 false + 文本。
#### `D3D11ShaderReflection::ConstantBuffers`（方法）

```cpp
const Collections::List<D3D11ReflectedBinding>& ConstantBuffers() const noexcept
```

常量缓冲区列表，顺序与着色器声明顺序一致。

- 返回：只读列表；未成功反射时为空。
#### `D3D11ShaderReflection::BoundResources`（方法）

```cpp
const Collections::List<D3D11ReflectedBinding>& BoundResources() const noexcept
```

绑定资源列表（纹理、采样器、结构化缓冲等）。

- 返回：只读列表；未成功反射时为空。
#### `D3D11ShaderReflection::InputParameters`（方法）

```cpp
const Collections::List<D3D11ReflectedBinding>& InputParameters() const noexcept
```

输入签名参数列表，只填名称与寄存器序号。

- 返回：只读列表；像素着色器同样会有输入参数（其插值器输入）。
#### `D3D11ShaderReflection::InputSlotCount`（方法）

```cpp
UInt32 InputSlotCount() const noexcept
```

输入签名占用的槽数估算（不同寄存器号个数的上界）。

- 返回：没有任何输入参数时为 0。
#### `D3D11ShaderReflection::InputFormat`（方法）

```cpp
DXGI_FORMAT InputFormat(SizeType index) const noexcept
```

第 index 个输入参数对应的布局格式。

- 参数 `index`：输入参数序号（与 InputParameters 同序）。
- 返回：由寄存器组件类型与分量掩码推出的 DXGI 格式；越界返回 DXGI_FORMAT_UNKNOWN。
- 说明：单独出一份而不是塞进 `D3D11ReflectedBinding`：那个结构被常量缓冲区 与资源绑定复用，加一个"只对输入有意义"的字段会让另外两类出现永远为 UNKNOWN 的死字段。输入布局构建器（BuildFromShader）用这个值直接喂给 CreateInputLayout，避免二次反射。
#### `D3D11ShaderReflection::ToText`（方法）

```cpp
String ToText() const
```

生成人读摘要，用于日志与测试断言。

- 返回：多行文本：首行计数，随后每个输入参数与每个常量缓冲区一行。
#### `D3D11ShaderReflection::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否反射成功过（Reset 之后为 false）。

- 返回：成功反射返回 true。
#### `D3D11ShaderReflection::Reset`（方法）

```cpp
void Reset() noexcept
```

清空所有结果，回到未反射状态。

#### `D3D11VertexDeclaration`（类型）

```cpp
class D3D11VertexDeclaration final {
```

输入布局构建器：把元素描述翻译成 ID3D11InputLayout 并维护每槽 stride。

- 说明：两件事容易出错，这里统一处理： 1. `AlignedByteOffset` 用 0xFFFFFFFF 时按同槽前面的元素累加，累加结果 再向上对齐到 4 字节（D3D11 对偏移的对齐要求比"下一个字节"严格， 对齐后 R8/R16 元素排在后面也不会被驱动拒绝）； 2. 每槽 stride 取"该槽所有元素末尾的最大值"，调用方拿它去 IASetVertexBuffers，不必自己重算。 实例化只影响 InputSlotClass 与 InstanceDataStepRate，不影响偏移累加方式。
#### `D3D11VertexDeclaration::Build`（方法）

```cpp
bool Build(ID3D11Device* device, const D3D11InputElementDesc* elements, SizeType count, String& error)
```

按元素数组建立输入布局，并自动推导偏移与每槽 stride。

- 参数 `device`：创建布局用的设备。
- 参数 `elements`：元素数组，顺序即着色器输入签名的声明顺序。
- 参数 `count`：元素个数（1..32）。
- 参数 `error`：输出：失败原因（成功时清空）。
- 返回：布局创建成功返回 true。
- 说明：该重载不持有顶点着色器，因此内部会编译一段签名桩来满足 CreateInputLayout 对"必须有输入签名"的要求（详见 `Detail::MakeInputSignatureBlob`）。已有 VS 字节码时优先用 `BuildFromShader`：省一次编译，并让 D3D 直接按真实签名校验。 失败时对象保持 Reset 后的状态，不会留下半成品布局。
#### `D3D11VertexDeclaration::BuildFromShader`（方法）

```cpp
bool BuildFromShader(ID3D11Device* device, const void* shaderBytecode, SizeType bytecodeSize, bool instancedSecondSlot, String& error)
```

从已编译的顶点着色器字节码反射出输入签名并建立布局。

- 参数 `device`：创建布局用的设备。
- 参数 `shaderBytecode`：已编译着色器的字节码首地址。
- 参数 `bytecodeSize`：字节码长度。
- 参数 `instancedSecondSlot`：是否把实例数据放到槽 1。
- 参数 `error`：输出：失败原因（成功时清空）。
- 返回：布局创建成功返回 true。
- 说明：语义到槽位的判定规则（instancedSecondSlot 为 true 时生效，按顺序）： 1. 语义名（去掉尾部数字）以 `INSTANCE` 结尾 → 槽 1、每实例； 2. 语义索引 > 0（例如 TEXCOORD1）→ 槽 1、每实例； 3. 前两条都没命中时，把**最后一个元素**当作实例数据放进槽 1 —— 调用方已经明确说"存在第二槽实例流"，而最常见的 (顶点流, 实例流) 两槽布局就是把实例属性写在结构体末尾。该兜底是确定性的，不是启发式。 其余元素一律进槽 0、按顶点步进。 格式由寄存器组件类型（FLOAT32/UINT32/...）与分量掩码推出，16 位三通道 没有对应格式，退化到 R16G16B16A16（见 Detail::InferInputFormat）。
#### `D3D11VertexDeclaration::Raw`（方法）

```cpp
ID3D11InputLayout* Raw() const noexcept
```

原生输入布局。

- 返回：指针；未构建或已 Reset 时为 nullptr。
#### `D3D11VertexDeclaration::Stride`（方法）

```cpp
UInt32 Stride(UInt32 slot) const noexcept
```

指定槽的顶点步长。

- 参数 `slot`：槽号。
- 返回：该槽所有元素占用的字节数；槽未使用或越界时为 0。
#### `D3D11VertexDeclaration::SlotCount`（方法）

```cpp
UInt32 SlotCount() const noexcept
```

布局实际使用的槽数（最大槽号 + 1）。

- 返回：未构建时为 0。
#### `D3D11VertexDeclaration::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有可用布局。

- 返回：CreateInputLayout 成功过返回 true。
#### `D3D11VertexDeclaration::Reset`（方法）

```cpp
void Reset() noexcept
```

释放布局并清零 stride 表。

#### `D3D11GeometryPipeline`（类型）

```cpp
class D3D11GeometryPipeline final {
```

VS + GS + PS 三段管线（几何着色器可选）。

- 说明：编译目标是 vs_5_0 / gs_5_0 / ps_5_0，因此要求设备特性等级 11_0 以上 （WARP 满足）。gs_5_0 的几何着色器必须显式给 `maxvertexcount`， 且输出拓扑由 HLSL 的 `[instance]` 调用决定，本层不做限制。 GS 段是"可空"的：gsEntry 传 nullptr 时 GSSetShader(nullptr) 落到固定功能 直通路径，可当普通 VS/PS 管线用。输入布局不由本类管理（GS 的输入布局 仍来自 VS 签名），需要时用 D3D11VertexDeclaration 并在 Bind 之前绑定。
#### `D3D11GeometryPipeline::Build`（方法）

```cpp
bool Build(ID3D11Device* device, const char* hlslSource, const char* vsEntry, const char* gsEntry, const char* psEntry, String& error)
```

编译并创建三段着色器。

- 参数 `device`：设备。
- 参数 `hlslSource`：同一份 HLSL 源码（三段入口可以写在一个文件里）。
- 参数 `vsEntry`：顶点着色器入口名，必需。
- 参数 `gsEntry`：几何着色器入口名；nullptr 表示没有 GS 段。
- 参数 `psEntry`：像素着色器入口名，必需。
- 参数 `error`：输出：失败原因（含 D3DCompile 的诊断文本）。
- 返回：全部必需阶段创建成功返回 true。
- 说明：任一阶段编译或创建失败都会 Reset 掉已经建好的阶段，避免留下"能 Bind 但行为依赖上次状态"的半成品；编译错误的完整文本会写进 error。
#### `D3D11GeometryPipeline::Bind`（方法）

```cpp
void Bind(ID3D11DeviceContext* context) const
```

把三段着色器绑到立即上下文（GS 为空时显式解绑）。

- 参数 `context`：目标上下文；nullptr 时不做任何事。
- 说明：只改着色器阶段，不动输入布局、拓扑、视口与状态对象：这些属于调用方的 绘制状态。GS 为空时调用 GSSetShader(nullptr, nullptr, 0) 是必需的—— 否则上下文上残留的上一个几何着色器会继续生效。
#### `D3D11GeometryPipeline::VertexShader`（方法）

```cpp
ID3D11VertexShader* VertexShader() const noexcept
```

顶点着色器接口。

- 返回：指针；未构建时为 nullptr。
#### `D3D11GeometryPipeline::GeometryShader`（方法）

```cpp
ID3D11GeometryShader* GeometryShader() const noexcept
```

几何着色器接口。

- 返回：指针；gsEntry 为 nullptr 或未构建时为 nullptr。
#### `D3D11GeometryPipeline::PixelShader`（方法）

```cpp
ID3D11PixelShader* PixelShader() const noexcept
```

像素着色器接口。

- 返回：指针；未构建时为 nullptr。
#### `D3D11GeometryPipeline::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

VS 与 PS 是否都已创建（GS 可选，不参与判断）。

- 返回：可 Bind 返回 true。
#### `D3D11GeometryPipeline::Reset`（方法）

```cpp
void Reset() noexcept
```

释放三段着色器。

#### `D3D11MultiRenderTargets`（类型）

```cpp
class D3D11MultiRenderTargets final {
```

一组同尺寸颜色目标（MRT），可选共享一个深度模板缓冲。

- 说明：每张颜色目标同时带 RTV 与 SRV：渲染完可以直接当纹理采样（例如延迟渲染的 G-Buffer）。D3D11 不允许同一资源同时绑定为 RTV 和 SRV，所以在采样之前 必须先 `Unbind`（这也是 Unbind 单独存在的原因）。 深度格式固定 D32_FLOAT：调用方只给颜色格式，混用 D24S8 会让"要不要清 模板"变成隐含约定，这里干脆不提供。
#### `D3D11MultiRenderTargets::Create`（方法）

```cpp
bool Create(ID3D11Device* device, UInt32 width, UInt32 height, SizeType count, DXGI_FORMAT format, bool withDepth = true)
```

创建 count 张颜色目标（含 SRV）与可选深度缓冲。

- 参数 `device`：设备。
- 参数 `width`：宽度（像素，必须大于 0）。
- 参数 `height`：高度（像素，必须大于 0）。
- 参数 `count`：颜色目标数量（1..8）。
- 参数 `format`：颜色格式，需支持渲染目标（如 R8G8B8A8_UNORM）。
- 参数 `withDepth`：是否附带 D32_FLOAT 深度缓冲。
- 返回：全部资源创建成功返回 true；任何一步失败都会 Self-Reset。
- 说明：多采样不在这里做：MSAA 与 MRT 同时使用时解析规则（逐目标 Resolve） 差异很大，交给 D3D11MsaaResolver 单独处理。
#### `D3D11MultiRenderTargets::Bind`（方法）

```cpp
void Bind(ID3D11DeviceContext* context, ID3D11DepthStencilView* depthOverride = nullptr) const
```

把全部颜色目标（以及深度）绑定到输出合并阶段。

- 参数 `context`：上下文；nullptr 时不做任何事。
- 参数 `depthOverride`：可选：替换内部深度视图（例如借用主交换链的深度）。
- 说明：不设置视口与裁剪矩形——MRT 常被用作"渲染到纹理"，视口由调用方按 自己的绘制范围决定。绑定后同一批目标不能再作为 SRV 读取。
#### `D3D11MultiRenderTargets::Unbind`（方法）

```cpp
void Unbind(ID3D11DeviceContext* context) const
```

解绑全部渲染目标与深度。

- 参数 `context`：上下文；nullptr 时不做任何事。
- 说明：解绑是采样这些目标的前提：D3D11 运行时不检查"同一资源既绑 RTV 又绑 SRV"，但驱动会静默丢弃写入或直接让调试层报错。
#### `D3D11MultiRenderTargets::Count`（方法）

```cpp
SizeType Count() const noexcept
```

颜色目标数量。

- 返回：创建时的 count；Reset 后为 0。
#### `D3D11MultiRenderTargets::ColorTarget`（方法）

```cpp
ID3D11RenderTargetView* ColorTarget(SizeType index) const noexcept
```

取第 index 张颜色目标的渲染目标视图。

- 参数 `index`：目标序号。
- 返回：指针；越界时为 nullptr。
#### `D3D11MultiRenderTargets::ColorSrv`（方法）

```cpp
ID3D11ShaderResourceView* ColorSrv(SizeType index) const noexcept
```

取第 index 张颜色目标的着色器资源视图。

- 参数 `index`：目标序号。
- 返回：指针；越界时为 nullptr。
#### `D3D11MultiRenderTargets::ColorTexture`（方法）

```cpp
ID3D11Texture2D* ColorTexture(SizeType index) const noexcept
```

取第 index 张颜色目标的纹理对象。

- 参数 `index`：目标序号。
- 返回：指针；越界时为 nullptr。
#### `D3D11MultiRenderTargets::DepthView`（方法）

```cpp
ID3D11DepthStencilView* DepthView() const noexcept
```

深度模板视图。

- 返回：指针；withDepth 为 false 或未创建时为 nullptr。
#### `D3D11MultiRenderTargets::Download`（方法）

```cpp
bool Download(ID3D11DeviceContext* context, SizeType index, Collections::List<UInt32>& pixels) const
```

把第 index 张颜色目标回读到 CPU（0xAARRGGBB）。

- 参数 `context`：上下文（必须与目标同设备）。
- 参数 `index`：目标序号。
- 参数 `pixels`：输出：width*height 个像素，按行优先、自上而下。
- 返回：回读成功返回 true（格式不受支持或索引越界返回 false）。
- 说明：路径是 CopyResource 到 STAGING 纹理再 Map——D3D11 不允许直接 Map 一个 DEFAULT 用途的渲染目标，STAGING 是唯一可用于 CPU 读取的用途。staging 纹理每次都新建：它的尺寸随调用方的目标尺寸变化，缓存起来反而容易 在 Resize 之后读到上一次的内容。 会隐式等待 GPU 完成（Map 直到拷贝结束才返回），属于同步读回。
#### `D3D11MultiRenderTargets::Reset`（方法）

```cpp
void Reset() noexcept
```

释放全部目标、视图与深度。

#### `D3D11CubeTexture`（类型）

```cpp
class D3D11CubeTexture final {
```

立方体贴图：6 个面共用一个资源，UploadFace 逐面上传。

- 说明：面序固定为 D3D 的约定：0=+X、1=-X、2=+Y、3=-Y、4=+Z、5=-Z。 资源带 D3D11_RESOURCE_MISC_TEXTURECUBE，SRV 维度是 TextureCube； 每个面在资源里都是独立子资源，索引公式 D3D11CalcSubresource(mip, face, mipLevels) 必须由上传方算对，否则会把数据写进别的面（表现为"某个面 采样出来是另一个面的内容"，极难靠肉眼看出来）。 只支持 0xAARRGGBB 输入且仅上传 mip 0：本类面向程序化生成/测试， 完整 mip 链应由离线工具链产出。
#### `D3D11CubeTexture::Create`（方法）

```cpp
bool Create(ID3D11Device* device, UInt32 size, DXGI_FORMAT format, UInt32 mipLevels = 1)
```

创建立方体贴图资源与 SRV。

- 参数 `device`：设备。
- 参数 `size`：边长（像素，必须大于 0）。
- 参数 `format`：格式（需为 SRV 可用的颜色格式，调用方保证 4 字节/像素）。
- 参数 `mipLevels`：mip 级数；只在 UploadFace 写 mip 0。
- 返回：资源与 SRV 都创建成功返回 true。
- 说明：尺寸不必是 2 的幂（D3D11 支持任意尺寸立方体），但 mipLevels > 1 时 只有 mip 0 有内容，其余级别是未初始化的，采样时请把 MaxLOD 设为 0 或自己补全。
#### `D3D11CubeTexture::UploadFace`（方法）

```cpp
bool UploadFace(ID3D11DeviceContext* context, UInt32 face, const UInt32* pixels)
```

上传一个面的 mip 0 数据。

- 参数 `context`：上下文（必须与资源同设备）。
- 参数 `face`：面序号 0..5（+X,-X,+Y,-Y,+Z,-Z）。
- 参数 `pixels`：size×size 个 0xAARRGGBB 像素，行优先。
- 返回：上传成功返回 true（未创建或面号越界返回 false）。
- 说明：内部走 UpdateSubresource：它同步拷贝，调用返回后源内存即可复用。 SysMemPitch 必须是 size*4（紧密排列），因为入参就只接受紧密布局。
#### `D3D11CubeTexture::Srv`（方法）

```cpp
ID3D11ShaderResourceView* Srv() const noexcept
```

着色器资源视图。

- 返回：指针；未创建时为 nullptr。
#### `D3D11CubeTexture::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有可用立方体贴图。

- 返回：资源与 SRV 都存在返回 true。
#### `D3D11CubeTexture::Reset`（方法）

```cpp
void Reset() noexcept
```

释放资源与 SRV。

#### `D3D11VolumeTexture`（类型）

```cpp
class D3D11VolumeTexture final {
```

3D（体积）纹理：逐 depth 切片上传 0xAARRGGBB 像素。

- 说明：体积纹理的每个切片在资源内部是"三维盒子的一段"，不能用 UpdateSubresource 的 subresource 索引逐层写（那会一次覆盖整块）， 必须给出 D3D11_BOX 的 front/back 才能在不解压整块的前提下只写一层。 本类固定 mipLevels = 1、无 mip 链，与程序化体数据（噪声、SDF）的用法一致。
#### `D3D11VolumeTexture::Create`（方法）

```cpp
bool Create(ID3D11Device* device, UInt32 width, UInt32 height, UInt32 depth, DXGI_FORMAT format)
```

创建 3D 纹理与 SRV。

- 参数 `device`：设备。
- 参数 `width`：宽。
- 参数 `height`：高。
- 参数 `depth`：切片数。
- 参数 `format`：格式（4 字节/像素的颜色格式）。
- 返回：资源与 SRV 都创建成功返回 true。
#### `D3D11VolumeTexture::UploadSlice`（方法）

```cpp
bool UploadSlice(ID3D11DeviceContext* context, UInt32 slice, const UInt32* pixels)
```

上传一个 depth 切片。

- 参数 `context`：上下文（必须与资源同设备）。
- 参数 `slice`：切片序号（0..depth-1）。
- 参数 `pixels`：width×height 个 0xAARRGGBB 像素，行优先。
- 返回：上传成功返回 true（未创建或切片越界返回 false）。
- 说明：SysMemPitch = width*4，SysMemSlicePitch = width*height*4：单切片写入时 只有一层数据，所以 slice pitch 必须正好是一层的字节数，否则驱动会读到 缓冲区之外。
#### `D3D11VolumeTexture::Srv`（方法）

```cpp
ID3D11ShaderResourceView* Srv() const noexcept
```

着色器资源视图。

- 返回：指针；未创建时为 nullptr。
#### `D3D11VolumeTexture::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有可用体积纹理。

- 返回：资源与 SRV 都存在返回 true。
#### `D3D11VolumeTexture::Reset`（方法）

```cpp
void Reset() noexcept
```

释放资源与 SRV。

#### `D3D11OcclusionQuery`（类型）

```cpp
class D3D11OcclusionQuery final {
```

遮挡查询：统计绘制后通过深度测试的样本数（像素数 × 采样数）。

- 说明：用途是剔除（"这个包围盒有没有被挡住"），所以结果通常延后一帧读取。 Create 会把设备的立即上下文存下来：D3D11 的 GetData 只有上下文能调用， 而 Create 的签名里没有上下文参数，GetImmediateContext 拿到的正是 D3D11CreateDevice 建出来的那个（本库的后端就是这种建法）。 一个查询对象同一时间只能有一个未完成的 Begin/End 对；重复 Begin 是 未定义行为，本类不做保护。
#### `D3D11OcclusionQuery::Create`（方法）

```cpp
bool Create(ID3D11Device* device)
```

创建遮挡查询并捕获设备的立即上下文。

- 参数 `device`：设备。
- 返回：查询对象创建成功返回 true。
#### `D3D11OcclusionQuery::Begin`（方法）

```cpp
void Begin(ID3D11DeviceContext* context)
```

开始统计。

- 参数 `context`：执行绘制的上下文；传 nullptr 时用 Create 捕获的立即上下文。
- 说明：Begin 与 End 之间的所有绘制都会被计数；中间如果切换了渲染目标， 计数会跨目标累加（D3D11 的语义如此），需要分开统计就各用各的查询。
#### `D3D11OcclusionQuery::End`（方法）

```cpp
void End(ID3D11DeviceContext* context)
```

结束统计，把结果交给 GPU 异步写回。

- 参数 `context`：执行绘制的上下文；传 nullptr 时用 Create 捕获的立即上下文。
#### `D3D11OcclusionQuery::TryGetSamples`（方法）

```cpp
bool TryGetSamples(UInt32& out) const
```

非阻塞读取样本数。

- 参数 `out`：输出：通过深度测试的样本数；未就绪时不被修改。
- 返回：结果已就绪返回 true；仍在 GPU 上执行返回 false。
- 说明：D3D11 的遮挡查询结果是 `UINT64`（D3D9 才是 32 位）：传 sizeof(UINT) 给 GetData 会直接得到 E_INVALIDARG，这是从 D3D9 迁移过来最常见的坑， 所以这里按 64 位读、对外仍给 UInt32（样本数超过 2^32 只可能是极端场景， 按上限钳制）。 用 D3D11_ASYNC_GETDATA_DONOTFLUSH 才是真正的"非阻塞"：它不会为了这次 查询去提交命令缓冲，因此可以安全地在每帧末尾轮询。
#### `D3D11OcclusionQuery::GetSamplesBlocking`（方法）

```cpp
bool GetSamplesBlocking(ID3D11DeviceContext* context, UInt32& out, UInt32 maxSpins = 1000) const
```

阻塞直到结果可用。

- 参数 `context`：执行绘制的上下文；传 nullptr 时用 Create 捕获的立即上下文。
- 参数 `out`：输出：样本数。
- 参数 `maxSpins`：最多自旋次数，防止驱动异常时死等。
- 返回：拿到结果返回 true；自旋耗尽或调用失败返回 false。
- 说明：实现是"Flush + 轮询 + Sleep(0)"：D3D11 的 GetData 即使传 0 标志也不会 真的把 CPU 卡在 GPU 上（实测 WARP 会一直返回 S_FALSE），必须主动让出 时间片让光栅器的工作线程推进。实测 8x8 全屏三角形在 WARP 上约 150 次 自旋后拿到结果，默认 1000 次留了足够余量；GPU 更慢时调用方可以加大。 取到结果后查询对象可立即复用。
#### `D3D11OcclusionQuery::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有可用查询对象。

- 返回：查询对象存在返回 true。
#### `D3D11OcclusionQuery::Reset`（方法）

```cpp
void Reset() noexcept
```

释放查询对象与上下文引用。

#### `D3D11DynamicBuffer`（类型）

```cpp
class D3D11DynamicBuffer final {
```

每帧覆写的缓冲：D3D11_USAGE_DYNAMIC + CPU_ACCESS_WRITE。

- 说明：两种映射模式的区别是这套 API 的全部意义： * `WRITE_DISCARD` 让驱动"放弃"旧内容并给一块新内存，整块覆写用 它，可以连续每帧调用而不与 GPU 争用同一块内存； * `WRITE_NO_OVERWRITE` 追加写在旧内容之后，适合一帧内多次追加 （例如把本帧所有 Draw 的常量打包进一个大 CB），但它**不能**在 Discard 之前使用——驱动不知道该从哪里开始写。 本类用 writeOffset 跟踪追加位置：Discard 成功会把游标重置到本次写入 之后，NoOverwrite 只在剩余容量足够时前进。 常量缓冲区还有一条硬件约束：ByteWidth 必须是 16 的倍数，这里不自动 取整（那会让 Capacity 与调用方的预期不一致），由调用方保证。
#### `D3D11DynamicBuffer::Create`（方法）

```cpp
bool Create(ID3D11Device* device, SizeType byteSize, UInt32 bindFlags)
```

创建动态缓冲。

- 参数 `device`：设备。
- 参数 `byteSize`：容量（字节，必须大于 0；常量缓冲需为 16 的倍数）。
- 参数 `bindFlags`：绑定标志（D3D11_BIND_VERTEX_BUFFER / INDEX_BUFFER / CONSTANT_BUFFER）。
- 返回：创建成功返回 true。
#### `D3D11DynamicBuffer::WriteDiscard`（方法）

```cpp
bool WriteDiscard(ID3D11DeviceContext* context, const void* data, SizeType byteSize)
```

整块覆写（D3D11_MAP_WRITE_DISCARD）。

- 参数 `context`：上下文。
- 参数 `data`：源数据。
- 参数 `byteSize`：写入字节数（不能超过 Capacity）。
- 返回：写入成功返回 true；超出容量或参数非法返回 false 且不改游标。
- 说明：成功后追加游标被设为 byteSize，随后的 NoOverwrite 从那里继续。 源数据在 Unmap 之前必须保持有效（本函数内同步拷贝，返回后即可释放）。
#### `D3D11DynamicBuffer::WriteNoOverwrite`（方法）

```cpp
bool WriteNoOverwrite(ID3D11DeviceContext* context, const void* data, SizeType byteSize)
```

追加写（D3D11_MAP_WRITE_NO_OVERWRITE）。

- 参数 `context`：上下文。
- 参数 `data`：源数据。
- 参数 `byteSize`：写入字节数。
- 返回：容量足够返回 true；否则返回 false 且不改游标。
- 说明：必须在至少一次 WriteDiscard 之后调用：NoOverwrite 的语义是"从上次 写到的位置往后写"，而游标只有 Discard 会初始化。Map 返回的指针指向 缓冲起点，所以实际写入位置是 pData + writeOffset。 写入量不是 16 的倍数时，下一次常量缓冲读取可能跨越无效区域——这是 调用方布局的责任，本类只管字节搬运。
#### `D3D11DynamicBuffer::Raw`（方法）

```cpp
ID3D11Buffer* Raw() const noexcept
```

原生缓冲。

- 返回：指针；未创建或已 Reset 时为 nullptr。
#### `D3D11DynamicBuffer::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量（字节）。

- 返回：Create 时的 byteSize；Reset 后为 0。
#### `D3D11DynamicBuffer::Reset`（方法）

```cpp
void Reset() noexcept
```

释放缓冲并清零容量与游标。

#### `D3D11MsaaResolver`（类型）

```cpp
class D3D11MsaaResolver final {
```

多重采样渲染目标 + 单采样解析目标。

- 说明：D3D11 不能直接读取多采样纹理（不能 Map、不能 CopyResource），要拿到 CPU 可读的结果只有两条路：配一个同尺寸的单采样资源做 ResolveSubresource， 或者直接让驱动在 Resolve 时降采样。本类同时准备好单采样纹理与 SRV， 于是"解析后采样"和"解析后回读"都只是两步调用。 采样数必须是设备支持的值（2/4/8/16，且格式相关）；不合法时 CreateTexture2D 返回 E_INVALIDARG，这里翻译成 false。
#### `D3D11MsaaResolver::Create`（方法）

```cpp
bool Create(ID3D11Device* device, UInt32 width, UInt32 height, DXGI_FORMAT format, UInt32 sampleCount)
```

创建多采样目标、其 RTV、单采样解析目标与其 SRV。

- 参数 `device`：设备。
- 参数 `width`：宽。
- 参数 `height`：高。
- 参数 `format`：颜色格式（必须同时支持 RT 与 SRV）。
- 参数 `sampleCount`：采样数，必须大于 1。
- 返回：全部资源创建成功返回 true。
#### `D3D11MsaaResolver::MsaaTexture`（方法）

```cpp
ID3D11Texture2D* MsaaTexture() const noexcept
```

多采样纹理。

- 返回：指针；未创建时为 nullptr。
#### `D3D11MsaaResolver::MsaaRtv`（方法）

```cpp
ID3D11RenderTargetView* MsaaRtv() const noexcept
```

多采样纹理的渲染目标视图。

- 返回：指针；未创建时为 nullptr。
#### `D3D11MsaaResolver::Resolve`（方法）

```cpp
void Resolve(ID3D11DeviceContext* context) const
```

把多采样内容解析到单采样纹理。

- 参数 `context`：上下文（必须与资源同设备）。
- 说明：ResolveSubresource 要求源与目标尺寸、格式一致，目标必须是单采样； 本类在 Create 时就把这些都固定下来，所以这里不需要校验。 解析是 GPU 端操作，之后立刻读 ResolvedSrv 之前不要在同一个上下文里 继续写多采样目标（顺序由命令队列保证，但读回要等 GPU 完成）。
#### `D3D11MsaaResolver::ResolvedTexture`（方法）

```cpp
ID3D11Texture2D* ResolvedTexture() const noexcept
```

解析后的单采样纹理。

- 返回：指针；未创建时为 nullptr。
#### `D3D11MsaaResolver::ResolvedSrv`（方法）

```cpp
ID3D11ShaderResourceView* ResolvedSrv() const noexcept
```

解析后纹理的着色器资源视图。

- 返回：指针；未创建时为 nullptr。
#### `D3D11MsaaResolver::Download`（方法）

```cpp
bool Download(ID3D11DeviceContext* context, Collections::List<UInt32>& pixels) const
```

把解析结果回读到 CPU（0xAARRGGBB）。

- 参数 `context`：上下文。
- 参数 `pixels`：输出：width*height 个像素，行优先。
- 返回：回读成功返回 true。
- 说明：必须先 Resolve：多采样纹理本身不能 CopyResource 到 STAGING （维度不一致，D3D11 直接拒绝）。这里只拷 resolvedTexture， 因此调用顺序是 Resolve → Download。
#### `D3D11MsaaResolver::Reset`（方法）

```cpp
void Reset() noexcept
```

释放全部资源与视图。

#### `D3D11DeviceDiagnostics`（类型）

```cpp
struct D3D11DeviceDiagnostics {
```

设备状态快照：特性等级、是否 WARP、显存、适配器名、设备移除原因。

- 说明：这些信息只在排障时用，因此做成"一次性取值 + 纯文本输出"的值类型： 不持有设备引用，可以在设备销毁后继续传递。 GetDeviceRemovedReason 在设备正常时返回 S_OK，此时 DeviceRemovedReason 为空 （而不是"S_OK"），让"这行有没有内容"本身就是判断依据。
#### `D3D11DeviceDiagnostics::FeatureLevel`（字段）

```cpp
UInt32 FeatureLevel
```

原始 D3D_FEATURE_LEVEL 数值（例如 0xB000 表示 11_0；WARP 支持 11_1）。

#### `D3D11DeviceDiagnostics::IsWarp`（字段）

```cpp
bool IsWarp = false
```

是否为软件光栅器（WARP 或其它软件适配器）。

#### `D3D11DeviceDiagnostics::DedicatedVideoMemory`（字段）

```cpp
UInt64 DedicatedVideoMemory
```

专用显存（字节）；DXGI 查询失败时为 0。

#### `D3D11DeviceDiagnostics::SharedSystemMemory`（字段）

```cpp
UInt64 SharedSystemMemory
```

共享系统内存（字节）；DXGI 查询失败时为 0。

#### `D3D11DeviceDiagnostics::AdapterName`（字段）

```cpp
String AdapterName
```

适配器描述（非 ASCII 字符被替换为 '?'）。

#### `D3D11DeviceDiagnostics::DeviceRemovedReason`（字段）

```cpp
String DeviceRemovedReason
```

设备移除原因的人读文本；设备正常时为空串。

#### `D3D11DeviceDiagnostics::Query`（方法）

```cpp
static D3D11DeviceDiagnostics Query(ID3D11Device* device)
```

采集一次设备状态。

- 参数 `device`：设备；nullptr 时返回全默认值。
- 返回：状态快照（DXGI 查询失败时对应字段保持 0/空，不报错）。
#### `D3D11DeviceDiagnostics::ToText`（方法）

```cpp
String ToText() const
```

生成人读摘要，用于日志与测试断言。

- 返回：多行文本，首行固定包含 "FeatureLevel"。
## ASL/Graphics/Direct3D11/D3D11Backend.h

#### `ComPtr`（别名）

```cpp
using ComPtr = ASL::Graphics::Com::ComPtr<T>
```

COM 智能指针（共用实现见 `Graphics/Com/ComPtr.h`）。

- 类型参数 `T`：COM 接口类型。
- 说明：本文件里的取地址一律写 `ReleaseAndGetAddressOf()`：D3D11 后端最初的 私有实现就是"先释放再写"，保持它可以让这次去重成为纯重构（行为零变化）。 共享版默认的 `GetAddressOf()` 采用 WRL 语义（不释放），供新代码使用。
#### `ASL::Graphics::Com::ThrowIfFailed`（别名）

```cpp
using ASL::Graphics::Com::ThrowIfFailed
```

HRESULT 检查（实现在 Graphics/Com/ComPtr.h）。

#### `ToDxgi`（方法）

```cpp
inline DXGI_FORMAT ToDxgi(Format format) noexcept
```

DXGI 格式映射。

- 参数 `format`：中立格式。
- 返回：DXGI_FORMAT。
#### `ToBlend`（方法）

```cpp
inline D3D11_BLEND ToBlend(BlendMode mode) noexcept
```

混合模式映射。

- 参数 `mode`：中立模式。
- 返回：D3D11 混合模式。
#### `ToComparison`（方法）

```cpp
inline D3D11_COMPARISON_FUNC ToComparison(CompareFunction function) noexcept
```

比较函数映射。

- 参数 `function`：中立函数。
- 返回：D3D11 比较函数。
#### `ToTopology`（方法）

```cpp
inline D3D11_PRIMITIVE_TOPOLOGY ToTopology(Topology topology) noexcept
```

拓扑映射。

- 参数 `topology`：中立拓扑。
- 返回：D3D11 拓扑。
#### `D3D11Buffer`（类型）

```cpp
class D3D11Buffer final : public IBuffer {
```

D3D11 缓冲区。

#### `D3D11Buffer::D3D11Buffer`（方法）

```cpp
D3D11Buffer(ComPtr<ID3D11Buffer> buffer, BufferDesc desc) noexcept : buffer(std::move(buffer)) , desc(desc)
```

构造 `D3D11Buffer`：按参数初始化实例。

- 参数 `buffer`：输入参数 `buffer`。
- 参数 `desc`：输入参数 `desc`。
#### `D3D11Buffer::Desc`（方法）

```cpp
const BufferDesc& Desc() const noexcept override
```

函数 `Desc`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Buffer::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Buffer::Update`（方法）

```cpp
bool Update(const void* data, SizeType size, SizeType offset = 0) override
```

函数 `Update`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `size`：输入参数 `size`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `D3D11Buffer::BindContext`（方法）

```cpp
void BindContext(ID3D11DeviceContext* context) noexcept
```

绑定立即上下文（由设备在创建时注入，用于 Update）。

- 参数 `context`：上下文。
#### `D3D11Buffer::Read`（方法）

```cpp
bool Read(void* destination, SizeType size, SizeType offset = 0) override
```

原生缓冲区。

- 参数 `destination`：输出缓冲。
- 参数 `size`：读取字节数。
- 参数 `offset`：读取偏移。
- 返回：指针。
#### `D3D11Buffer::Raw`（方法）

```cpp
ID3D11Buffer* Raw() const noexcept
```

函数 `Raw`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Texture`（类型）

```cpp
class D3D11Texture final : public ITexture {
```

D3D11 纹理（带按用途创建的视图）。

#### `D3D11Texture::D3D11Texture`（方法）

```cpp
D3D11Texture(ComPtr<ID3D11Texture2D> texture, TextureDesc desc) noexcept : texture(std::move(texture)) , desc(desc)
```

构造 `D3D11Texture`：按参数初始化实例。

- 参数 `texture`：输入参数 `texture`。
- 参数 `desc`：输入参数 `desc`。
#### `D3D11Texture::Desc`（方法）

```cpp
const TextureDesc& Desc() const noexcept override
```

函数 `Desc`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Texture::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Texture::Raw`（方法）

```cpp
ID3D11Texture2D* Raw() const noexcept
```

原生纹理。

- 返回：指针。
#### `D3D11Texture::ShaderView`（方法）

```cpp
ID3D11ShaderResourceView* ShaderView() const noexcept
```

着色器资源视图（可能为空）。

- 返回：指针。
#### `D3D11Texture::RenderTargetView`（方法）

```cpp
ID3D11RenderTargetView* RenderTargetView() const noexcept
```

渲染目标视图（可能为空）。

- 返回：指针。
#### `D3D11Texture::DepthStencilView`（方法）

```cpp
ID3D11DepthStencilView* DepthStencilView() const noexcept
```

深度模板视图（可能为空）。

- 返回：指针。
#### `D3D11Texture::BindViews`（方法）

```cpp
void BindViews(ComPtr<ID3D11ShaderResourceView> srv, ComPtr<ID3D11RenderTargetView> rtv, ComPtr<ID3D11DepthStencilView> dsv) noexcept
```

注入视图与上下文（设备创建时调用）。

#### `D3D11Shader`（类型）

```cpp
class D3D11Shader final : public IShader {
```

D3D11 着色器（保留字节码 blob 以便建输入布局）。

#### `D3D11Shader::D3D11Shader`（方法）

```cpp
D3D11Shader(ShaderStage stage, ComPtr<ID3D11DeviceChild> shader, ComPtr<ID3DBlob> blob) noexcept : stage(stage) , shader(std::move(shader)) , blob(std::move(blob))
```

构造 `D3D11Shader`：按参数初始化实例。

- 参数 `stage`：输入参数 `stage`。
- 参数 `shader`：输入参数 `shader`。
- 参数 `blob`：输入参数 `blob`。
#### `D3D11Shader::Stage`（方法）

```cpp
ShaderStage Stage() const noexcept override
```

函数 `Stage`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Shader::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Shader::Bytecode`（方法）

```cpp
ID3DBlob* Bytecode() const noexcept
```

字节码（用于输入布局签名）。

- 返回：blob 指针，可能为空。
#### `D3D11Shader::AsVertex`（方法）

```cpp
ID3D11VertexShader* AsVertex() const noexcept
```

顶点着色器接口。

- 返回：指针，可能为空。
#### `D3D11Shader::AsPixel`（方法）

```cpp
ID3D11PixelShader* AsPixel() const noexcept
```

像素着色器接口。

- 返回：指针，可能为空。
#### `D3D11Pipeline`（类型）

```cpp
class D3D11Pipeline final : public IPipeline {
```

D3D11 管线状态。

#### `D3D11Pipeline::D3D11Pipeline`（方法）

```cpp
D3D11Pipeline(PipelineDesc desc, ComPtr<ID3D11VertexShader> vertexShader, ComPtr<ID3D11PixelShader> pixelShader, ComPtr<ID3D11InputLayout> inputLayout, ComPtr<ID3D11RasterizerState> rasterizer, ComPtr<ID3D11BlendState> blend, ComPtr<ID3D11DepthStencilState> depth) noexcept : desc(std::move(desc))...
```

构造 `D3D11Pipeline`：按参数初始化实例。

- 参数 `desc`：输入参数 `desc`。
- 参数 `vertexShader`：输入参数 `vertexShader`。
- 参数 `pixelShader`：输入参数 `pixelShader`。
- 参数 `inputLayout`：输入参数 `inputLayout`。
- 参数 `rasterizer`：输入参数 `rasterizer`。
- 参数 `blend`：输入参数 `blend`。
- 参数 `depth`：输入参数 `depth`。
#### `D3D11Pipeline::Desc`（方法）

```cpp
const PipelineDesc& Desc() const noexcept override
```

函数 `Desc`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Pipeline::VertexShader`（方法）

```cpp
ID3D11VertexShader* VertexShader() const noexcept
```

函数 `VertexShader`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Pipeline::PixelShader`（方法）

```cpp
ID3D11PixelShader* PixelShader() const noexcept
```

函数 `PixelShader`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Pipeline::InputLayout`（方法）

```cpp
ID3D11InputLayout* InputLayout() const noexcept
```

函数 `InputLayout`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Pipeline::Rasterizer`（方法）

```cpp
ID3D11RasterizerState* Rasterizer() const noexcept
```

函数 `Rasterizer`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Pipeline::Blend`（方法）

```cpp
ID3D11BlendState* Blend() const noexcept
```

函数 `Blend`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Pipeline::Depth`（方法）

```cpp
ID3D11DepthStencilState* Depth() const noexcept
```

函数 `Depth`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11GpuTimer`（方法）

```cpp
D3D11GpuTimer(ComPtr<ID3D11Device> device, ComPtr<ID3D11DeviceContext> context) : context(std::move(context))
```

构造并创建三个查询对象。

- 参数 `device`：原生设备（持有引用）。
- 参数 `context`：立即上下文（持有引用）。
#### `IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否创建成功。

- 返回：三个查询都在返回 true。
#### `Begin`（方法）

```cpp
void Begin() override
```

记录起点。

#### `End`（方法）

```cpp
void End() override
```

记录终点。

#### `TryGetElapsedNanoseconds`（方法）

```cpp
bool TryGetElapsedNanoseconds(UInt64& nanoseconds) override
```

取区间耗时。

- 参数 `nanoseconds`：输出：纳秒。
- 返回：就绪且有效返回 true。
#### `context`（字段）

```cpp
ComPtr<ID3D11DeviceContext> context
```

字段 `context`：保存所属类型的状态。

#### `disjoint`（字段）

```cpp
ComPtr<ID3D11Query> disjoint
```

字段 `disjoint`：保存所属类型的状态。

#### `beginQuery`（字段）

```cpp
ComPtr<ID3D11Query> beginQuery
```

字段 `beginQuery`：保存所属类型的状态。

#### `endQuery`（字段）

```cpp
ComPtr<ID3D11Query> endQuery
```

字段 `endQuery`：保存所属类型的状态。

#### `D3D11CommandList`（类型）

```cpp
class D3D11CommandList final : public ICommandList {
```

D3D11 命令列表（包装立即上下文）。

#### `D3D11CommandList::D3D11CommandList`（方法）

```cpp
D3D11CommandList(ComPtr<ID3D11Device> device, ComPtr<ID3D11DeviceContext> context) noexcept : nativeDevice(std::move(device)) , context(std::move(context))
```

构造 `D3D11CommandList`：按参数初始化实例。

- 参数 `device`：输入参数 `device`。
- 参数 `context`：输入参数 `context`。
#### `D3D11CommandList::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11CommandList::BeginRenderPass`（方法）

```cpp
void BeginRenderPass(const RenderPassDesc& desc) override
```

函数 `BeginRenderPass`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 返回：操作结果。
#### `D3D11CommandList::EndRenderPass`（方法）

```cpp
void EndRenderPass() override
```

函数 `EndRenderPass`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11CommandList::SetPipeline`（方法）

```cpp
void SetPipeline(IPipeline* pipeline) override
```

函数 `SetPipeline`：按参数完成对应操作。

- 参数 `pipeline`：输入参数 `pipeline`。
- 返回：操作结果。
#### `D3D11CommandList::SetViewport`（方法）

```cpp
void SetViewport(const Viewport& viewport) override
```

函数 `SetViewport`：按参数完成对应操作。

- 参数 `viewport`：输入参数 `viewport`。
- 返回：操作结果。
#### `D3D11CommandList::SetScissor`（方法）

```cpp
void SetScissor(const RectI& rect) override
```

函数 `SetScissor`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 返回：操作结果。
#### `D3D11CommandList::SetVertexBuffer`（方法）

```cpp
void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0) override
```

函数 `SetVertexBuffer`：按参数完成对应操作。

- 参数 `buffer`：输入参数 `buffer`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `D3D11CommandList::SetIndexBuffer`（方法）

```cpp
void SetIndexBuffer(IBuffer* buffer, IndexFormat format) override
```

函数 `SetIndexBuffer`：按参数完成对应操作。

- 参数 `buffer`：输入参数 `buffer`。
- 参数 `format`：输入参数 `format`。
- 返回：操作结果。
#### `D3D11CommandList::SetConstantBuffer`（方法）

```cpp
void SetConstantBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
```

函数 `SetConstantBuffer`：按参数完成对应操作。

- 参数 `stage`：输入参数 `stage`。
- 参数 `slot`：输入参数 `slot`。
- 参数 `buffer`：输入参数 `buffer`。
- 返回：操作结果。
#### `D3D11CommandList::SetTexture`（方法）

```cpp
void SetTexture(ShaderStage stage, UInt32 slot, ITexture* texture) override
```

函数 `SetTexture`：按参数完成对应操作。

- 参数 `stage`：输入参数 `stage`。
- 参数 `slot`：输入参数 `slot`。
- 参数 `texture`：输入参数 `texture`。
- 返回：操作结果。
#### `D3D11CommandList::SetSampler`（方法）

```cpp
void SetSampler(ShaderStage stage, UInt32 slot, const SamplerDesc& sampler) override
```

函数 `SetSampler`：按参数完成对应操作。

- 参数 `stage`：输入参数 `stage`。
- 参数 `slot`：输入参数 `slot`。
- 参数 `sampler`：输入参数 `sampler`。
- 返回：操作结果。
#### `D3D11CommandList::SetShaderResourceBuffer`（方法）

```cpp
void SetShaderResourceBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
```

把结构化缓冲绑定为 SRV（计算管线读）。

- 参数 `stage`：阶段。
- 参数 `slot`：槽位。
- 参数 `buffer`：缓冲。
#### `D3D11CommandList::SetUnorderedAccessBuffer`（方法）

```cpp
void SetUnorderedAccessBuffer(UInt32 slot, IBuffer* buffer) override
```

把缓冲绑定为 UAV（计算管线写）。

- 参数 `slot`：槽位。
- 参数 `buffer`：缓冲。
#### `D3D11CommandList::Dispatch`（方法）

```cpp
void Dispatch(UInt32 x, UInt32 y, UInt32 z) override
```

计算 Dispatch（context->Dispatch）。

- 参数 `x`：X 组数。
- 参数 `y`：Y 组数。
- 参数 `z`：Z 组数。
#### `D3D11CommandList::CopyBuffer`（方法）

```cpp
void CopyBuffer(IBuffer* destination, IBuffer* source) override
```

整块缓冲拷贝（ID3D11DeviceContext::CopyResource）。

- 参数 `destination`：目标缓冲。
- 参数 `source`：源缓冲。
#### `D3D11CommandList::Draw`（方法）

```cpp
void Draw(UInt32 vertexCount, UInt32 firstVertex = 0) override
```

函数 `Draw`：按参数完成对应操作。

- 参数 `vertexCount`：输入参数 `vertexCount`。
- 参数 `firstVertex`：输入参数 `firstVertex`。
- 返回：操作结果。
#### `D3D11CommandList::DrawIndexed`（方法）

```cpp
void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0, Int32 baseVertex = 0) override
```

函数 `DrawIndexed`：按参数完成对应操作。

- 参数 `indexCount`：输入参数 `indexCount`。
- 参数 `firstIndex`：输入参数 `firstIndex`。
- 参数 `baseVertex`：输入参数 `baseVertex`。
- 返回：操作结果。
#### `D3D11CommandList::CopyTexture`（方法）

```cpp
void CopyTexture(ITexture* destination, ITexture* source) override
```

函数 `CopyTexture`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `source`：输入参数 `source`。
- 返回：操作结果。
#### `D3D11CommandList::Flush`（方法）

```cpp
void Flush() override
```

函数 `Flush`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11CommandList::Context`（方法）

```cpp
ID3D11DeviceContext* Context() const noexcept
```

原生上下文（供交换链 Present 使用）。

- 返回：指针。
#### `D3D11SwapChain`（类型）

```cpp
class D3D11SwapChain final : public ISwapChain {
```

D3D11 交换链。

- 说明：flip-model 交换链的 Resize 必须先释放全部后台缓冲引用再 ResizeBuffers， 否则 DXGI 返回 DXGI_ERROR_INVALID_CALL。这里把"释放 + 重建包装"封在内部， 对外只暴露 Resize(w,h)，调用方无需关心视图生命周期。
#### `D3D11SwapChain::D3D11SwapChain`（方法）

```cpp
D3D11SwapChain(ComPtr<ID3D11Device> device, ComPtr<IDXGISwapChain1> swapChain, ComPtr<ID3D11Texture2D> backBuffer, UInt32 width, UInt32 height) noexcept : device(std::move(device)) , swapChain(std::move(swapChain)) , backBuffer(std::move(backBuffer)) , width(width) , height(height)
```

构造 `D3D11SwapChain`：按参数初始化实例。

- 参数 `device`：输入参数 `device`。
- 参数 `swapChain`：输入参数 `swapChain`。
- 参数 `backBuffer`：输入参数 `backBuffer`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
#### `D3D11SwapChain::Present`（方法）

```cpp
void Present(bool vsync = true) override
```

函数 `Present`：按参数完成对应操作。

- 参数 `vsync`：输入参数 `vsync`。
- 返回：操作结果。
#### `D3D11SwapChain::Resize`（方法）

```cpp
void Resize(UInt32 newWidth, UInt32 newHeight) override
```

函数 `Resize`：按参数完成对应操作。

- 参数 `newWidth`：输入参数 `newWidth`。
- 参数 `newHeight`：输入参数 `newHeight`。
- 返回：操作结果。
#### `D3D11SwapChain::BackBuffer`（方法）

```cpp
ITexture* BackBuffer() override
```

函数 `BackBuffer`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11SwapChain::Width`（方法）

```cpp
UInt32 Width() const noexcept override
```

函数 `Width`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11SwapChain::Height`（方法）

```cpp
UInt32 Height() const noexcept override
```

函数 `Height`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11SwapChain::Raw`（方法）

```cpp
IDXGISwapChain1* Raw() const noexcept
```

原生交换链。

- 返回：指针。
#### `D3D11Device`（类型）

```cpp
class D3D11Device final : public IGraphicsDevice {
```

Direct3D 11 设备。

#### `D3D11Device::D3D11Device`（方法）

```cpp
D3D11Device(ComPtr<ID3D11Device> device, ComPtr<ID3D11DeviceContext> context, AdapterInfo info) noexcept : device(std::move(device)) , context(std::move(context)) , info(std::move(info))
```

构造 `D3D11Device`：按参数初始化实例。

- 参数 `device`：输入参数 `device`。
- 参数 `context`：输入参数 `context`。
- 参数 `info`：输入参数 `info`。
#### `D3D11Device::~D3D11Device`（方法）

```cpp
~D3D11Device() override
```

析构：先解除上下文绑定再释放设备。

- 说明：直接 Release 一个"状态仍然绑着资源"的立即上下文，会让某些驱动在 销毁路径上访问已经释放的视图（表现为进程退出/切换设备时的偶发崩溃， 且与堆布局相关、极难复现）。ClearState + Flush 是 D3D11 的标准清理顺序。
#### `D3D11Device::Info`（方法）

```cpp
const AdapterInfo& Info() const noexcept override
```

函数 `Info`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Device::BackendName`（方法）

```cpp
const char* BackendName() const noexcept override
```

函数 `BackendName`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Device::CreateBuffer`（方法）

```cpp
Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) override
```

函数 `CreateBuffer`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 参数 `initialData`：输入参数 `initialData`。
- 返回：操作结果。
#### `D3D11Device::CreateTexture`（方法）

```cpp
Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData = nullptr) override
```

函数 `CreateTexture`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 参数 `initialData`：输入参数 `initialData`。
- 返回：操作结果。
#### `D3D11Device::CreateShader`（方法）

```cpp
Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode, SizeType size) override
```

函数 `CreateShader`：按参数完成对应操作。

- 参数 `stage`：输入参数 `stage`。
- 参数 `bytecode`：输入参数 `bytecode`。
- 参数 `size`：输入参数 `size`。
- 返回：操作结果。
#### `D3D11Device::CompileShader`（方法）

```cpp
Ref<IShader> CompileShader(ShaderStage stage, const char* source, const char* entryPoint, const char* profile, String* errorText = nullptr) override
```

函数 `CompileShader`：按参数完成对应操作。

- 参数 `stage`：输入参数 `stage`。
- 参数 `source`：输入参数 `source`。
- 参数 `entryPoint`：输入参数 `entryPoint`。
- 参数 `profile`：输入参数 `profile`。
- 参数 `errorText`：输入参数 `errorText`。
- 返回：操作结果。
#### `D3D11Device::CreatePipeline`（方法）

```cpp
Ref<IPipeline> CreatePipeline(const PipelineDesc& desc) override
```

函数 `CreatePipeline`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 返回：操作结果。
#### `D3D11Device::CreateCommandList`（方法）

```cpp
Ref<ICommandList> CreateCommandList() override
```

函数 `CreateCommandList`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Device::CreateSwapChain`（方法）

```cpp
Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height) override
```

函数 `CreateSwapChain`：按参数完成对应操作。

- 参数 `nativeWindow`：输入参数 `nativeWindow`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 返回：操作结果。
#### `D3D11Device::ReadTexture`（方法）

```cpp
bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override
```

函数 `ReadTexture`：按参数完成对应操作。

- 参数 `texture`：输入参数 `texture`。
- 参数 `pixels`：输入参数 `pixels`。
- 返回：操作结果。
#### `D3D11Device::SupportsFeature`（方法）

```cpp
bool SupportsFeature(Feature feature) const noexcept override
```

查询后端能力。

- 参数 `feature`：能力项。
- 返回：D3D11 支持的能力。
#### `D3D11Device::ResolveTexture`（方法）

```cpp
bool ResolveTexture(ITexture* destination, ITexture* source) override
```

解析多重采样目标到单采样目标。

- 参数 `destination`：目标（单采样）。
- 参数 `source`：源（多重采样）。
- 返回：成功返回 true。
#### `D3D11Device::CreateGpuTimer`（方法）

```cpp
Ref<IGpuTimer> CreateGpuTimer() override
```

创建 GPU 计时器。

- 返回：计时器；查询创建失败时为空。
#### `D3D11Device::WaitForIdle`（方法）

```cpp
void WaitForIdle() override
```

函数 `WaitForIdle`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D11Device::Raw`（方法）

```cpp
ID3D11Device* Raw() const noexcept
```

原生设备。

- 返回：指针。
#### `D3D11Device::RawContext`（方法）

```cpp
ID3D11DeviceContext* RawContext() const noexcept
```

原生上下文。

- 返回：指针。
#### `DescribeAdapter`（方法）

```cpp
inline AdapterInfo DescribeAdapter(IDXGIAdapter1* adapter)
```

读取适配器描述。

- 参数 `adapter`：DXGI 适配器。
- 返回：适配器信息。
#### `CreateD3D11Device`（方法）

```cpp
inline Ref<IGraphicsDevice> CreateD3D11Device(const DeviceCreateOptions& options, String* errorText = nullptr)
```

创建 Direct3D 11 设备（硬件失败时按配置回退 WARP）。

- 参数 `options`：创建参数。
- 参数 `errorText`：失败原因。
- 返回：设备；失败返回空。
## ASL/Graphics/Direct3D11/D3D11Compute.h

#### `Ptr`（别名）

```cpp
using Ptr = ASL::Graphics::Com::ComPtr<T>
```

COM 智能指针的短别名（仅本头内部使用，避免与后端别名混用）。

#### `ShaderProfile`（字段）

```cpp
inline constexpr const char* ShaderProfile = "cs_5_0"
```

计算着色器统一使用的着色器模型。

- 说明：固定 cs_5_0 的理由：cs_4_0 / cs_4_1 不支持 RWTexture 的部分类型化写入， 且要求设备开启 10.x 的 CS4x 兼容选项；本层既然用 typed UAV 纹理， 就统一按 11.0 的着色器模型编译，让"编译通过"与"能跑"保持一致。
#### `MaxUavSlots`（字段）

```cpp
inline constexpr UInt32 MaxUavSlots = D3D11_PS_CS_UAV_REGISTER_COUNT
```

D3D11 的 UAV 槽位上限（PS 与 CS 共用 8 个寄存器）。

#### `DeviceOf`（方法）

```cpp
inline Ptr<ID3D11Device> DeviceOf(ID3D11DeviceContext* context) noexcept
```

从上下文反查设备（借用一次引用，由 ComPtr 负责释放）。

- 参数 `context`：立即上下文；为空时返回空指针。
- 返回：设备指针；失败为空。
#### `CreateStagingBuffer`（方法）

```cpp
inline Ptr<ID3D11Buffer> CreateStagingBuffer(ID3D11Device* device, UInt32 byteWidth, UInt32 stride, UInt32 cpuAccess) noexcept
```

创建与目标缓冲"兼容"的 CPU 中转缓冲。

- 参数 `device`：创建资源的设备。
- 参数 `byteWidth`：字节数，必须与目标缓冲一致。
- 参数 `stride`：结构化元素的跨度，必须与目标缓冲一致。
- 参数 `cpuAccess`：D3D11_CPU_ACCESS_WRITE 或 D3D11_CPU_ACCESS_READ。
- 返回：staging 缓冲；失败为空。
- 说明：CopyResource / CopySubresourceRegion 要求源与目标的"资源类型、尺寸、 结构化标志、元素跨度"全部一致，任何一项不同都会被立即上下文拒绝 （DEBUG 层报 "incompatible resource"）。所以这里把 MiscFlags 与 StructureByteStride 一并写成结构化，而不是留 0。
#### `DxgiPixelBytes`（方法）

```cpp
inline UInt32 DxgiPixelBytes(DXGI_FORMAT format) noexcept
```

DXGI 格式的单像素字节数；未知格式返回 0。

- 参数 `format`：DXGI 格式。
- 返回：字节数。
#### `IsSupportedUavFormat`（方法）

```cpp
inline bool IsSupportedUavFormat(DXGI_FORMAT format) noexcept
```

判断格式能否作为 typed UAV 纹理使用。

- 参数 `format`：DXGI 格式。
- 返回：支持返回 true。
- 说明：只放行"typed UAV store 列表中确定可用、且回读语义无歧义"的四种： 8 位四通道（最常见的可视化输出）、32 位整数/浮点（计数与距离场）、 128 位浮点（累加缓冲）。16 位与单通道 8 位格式被排除，因为 Download 统一产出"每像素一个 32 位字"，它们需要额外的打包约定。
#### `D3DCompileOptions`（类型）

```cpp
struct D3DCompileOptions {
```

D3DCompile 的调用参数。

- 说明：Flags1 / Flags2 直接透传 D3DCOMPILE_* 位标志，本层只额外补上 D3DCOMPILE_ENABLE_STRICTNESS（计算着色器里类型不匹配比图形管线更难 通过像素结果发现，宁可编译期就报错）。
#### `D3DCompileOptions::SkipOptimization`（字段）

```cpp
bool SkipOptimization = false
```

禁止优化（调试期让寄存器分配保持一一对应，便于对照反汇编）。

#### `D3DCompileOptions::Debug`（字段）

```cpp
bool Debug = false
```

生成调试信息并要求驱动保留中间代码。

#### `D3DCompileOptions::Flags1`（字段）

```cpp
UInt32 Flags1
```

D3DCOMPILE_* 的 Flags1 位组合。

#### `D3DCompileOptions::Flags2`（字段）

```cpp
UInt32 Flags2
```

D3DCOMPILE_* 的 Flags2 位组合（如 D3DCOMPILE_IEEE_STRICTNESS）。

#### `D3D11ComputeShader`（类型）

```cpp
class D3D11ComputeShader final {
```

计算着色器对象（cs_5_0）。

- 说明：只保留编译后的 ID3D11ComputeShader，不保留字节码 blob：D3D11 不需要 计算着色器的签名来做输入布局，留着 blob 只会白占内存。
#### `D3D11ComputeShader::Compile`（方法）

```cpp
static bool Compile(ID3D11Device* device, const char* hlslSource, const char* entryPoint, D3D11ComputeShader& out, String& error, const char* sourceName = "compute.hlsl", const D3DCompileOptions* options = nullptr)
```

编译 HLSL 源码并创建计算着色器。

- 参数 `device`：创建设备；为空直接失败。
- 参数 `hlslSource`：以 NUL 结尾的源码文本。
- 参数 `entryPoint`：入口函数名（如 "main"）。
- 参数 `out`：输出：成功时有效，失败时被 Reset 成无效状态。
- 参数 `error`：失败时写入 D3DCompile 的完整诊断文本（含行号与列号）。
- 参数 `sourceName`：编译诊断里显示的源文件名，便于在日志里定位。
- 参数 `options`：编译参数；为空时按 _DEBUG 自动选择优化级别。
- 返回：编译并创建设备对象都成功时返回 true。
- 说明：失败分两种：D3DCompile 返回失败（语法/类型错误，error 里有编译器消息）， 或者编译器成功但 CreateComputeShader 失败（着色器模型与设备不匹配， 例如在 FL10_0 且未开启 CS4x 的设备上跑 cs_5_0）。后者 error 里写的是 HRESULT 的十六进制码，因为此时没有编译器文本可抄。
#### `D3D11ComputeShader::Raw`（方法）

```cpp
ID3D11ComputeShader* Raw() const noexcept
```

原生计算着色器接口。

- 返回：指针；未编译成功时为空。
#### `D3D11ComputeShader::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有可绑定的设备对象。

- 返回：编译成功返回 true。
#### `D3D11ComputeShader::LastError`（方法）

```cpp
const String& LastError() const noexcept
```

最近一次失败的诊断文本。

- 返回：成功编译后为空字符串的引用。
#### `D3D11ComputeShader::Reset`（方法）

```cpp
void Reset() noexcept
```

释放设备对象并清空诊断文本。

#### `D3D11StructuredBuffer`（类型）

```cpp
class D3D11StructuredBuffer final {
```

GPU 端结构化缓冲（SRV + UAV 一体），适合"计算写、计算读、CPU 校验"的流程。

- 类型参数 `T`：元素类型；必须是平凡可拷贝的定长结构。
- 说明：存储用 D3D11_USAGE_DEFAULT：这是 GPU 读写带宽最高的用途，也是唯一 能同时挂 SRV 与 UAV 的用途。DEFAULT 资源不能 Map，所以 Update 走 "写 staging → CopySubresourceRegion"，Download 走 "CopyResource → Map staging"。两条路径的 staging 都按尺寸缓存， 反复回读不会每次申请显存。
#### `D3D11StructuredBuffer::Create`（方法）

```cpp
bool Create(ID3D11Device* device, SizeType elementCount, const T* initialData = nullptr, bool allowUnorderedAccess = true)
```

创建缓冲并建立 SRV / UAV。

- 参数 `device`：创建设备；为空直接失败。
- 参数 `elementCount`：元素个数，必须大于 0。
- 参数 `initialData`：可选的初始数据，长度按 elementCount 计。
- 参数 `allowUnorderedAccess`：是否额外建立 UAV（只读数据设为 false 可省一个视图）。
- 返回：缓冲与全部请求的视图都建立成功时返回 true。
- 说明：元素跨度必须是 4 的倍数：D3D11 的结构化缓冲以 32 位字为单位寻址， 跨度不对齐时 CreateBuffer 会被判为参数错误。三字节的结构体请自行 补一个填充字段，而不是指望驱动补齐。
#### `D3D11StructuredBuffer::Update`（方法）

```cpp
bool Update(ID3D11DeviceContext* context, const T* data, SizeType count, SizeType firstElement = 0)
```

从 CPU 覆盖一段连续元素。

- 参数 `context`：立即上下文（DEFAULT 用途的资源只能由上下文搬运）。
- 参数 `data`：源数据，长度至少 count 个元素。
- 参数 `count`：元素个数。
- 参数 `firstElement`：目标起始元素下标。
- 返回：参数合法且拷贝提交成功时返回 true。
- 说明：为什么不用 UpdateSubresource：它同样要求分块尺寸是 64 字节的倍数 （完整 mip 之外的约束），小范围写入很容易踩到。这里统一走 staging + CopySubresourceRegion，语义只受"偏移按字节、区域按元素" 约束，调用方不需要算 4x4 块。
#### `D3D11StructuredBuffer::Download`（方法）

```cpp
bool Download(ID3D11DeviceContext* context, T* out, SizeType count) const
```

同步回读到 CPU（内部 CopyResource + Map(READ)）。

- 参数 `context`：立即上下文；为空直接失败。
- 参数 `out`：目标数组，长度至少 count 个元素。
- 参数 `count`：要读回的元素个数，不得超过缓冲长度。
- 返回：读回成功时返回 true；未创建或 count 超出范围返回 false。
- 说明：这是阻塞式回读：Map(D3D11_MAP_READ) 会一直等到 GPU 完成之前提交的 全部命令。放在每帧末尾做校验可以，放进渲染循环热路径会拖垮帧率 —— 需要非阻塞时请改用 ID3D11Query(EVENT) 配合 GetData(..., 0) 轮询。
#### `D3D11StructuredBuffer::Srv`（方法）

```cpp
ID3D11ShaderResourceView* Srv() const noexcept
```

只读视图，用于把整个缓冲绑到 CS 的 t# 寄存器。

- 返回：指针；未创建时为空。
#### `D3D11StructuredBuffer::Uav`（方法）

```cpp
ID3D11UnorderedAccessView* Uav() const noexcept
```

可写视图，用于把整个缓冲绑到 CS 的 u# 寄存器。

- 返回：指针；以 allowUnorderedAccess=false 创建时为空。
#### `D3D11StructuredBuffer::Raw`（方法）

```cpp
ID3D11Buffer* Raw() const noexcept
```

原生缓冲，用于 CopyResource 或绑定为间接参数缓冲。

- 返回：指针；未创建时为空。
#### `D3D11StructuredBuffer::ElementCount`（方法）

```cpp
SizeType ElementCount() const noexcept
```

元素个数（创建时请求的数量，不随 Update 范围变化）。

- 返回：元素个数。
#### `D3D11StructuredBuffer::ByteSize`（方法）

```cpp
SizeType ByteSize() const noexcept
```

缓冲的总字节数（等于 ElementCount() 乘以元素字节数）。

- 返回：字节数。
#### `D3D11StructuredBuffer::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有可绑定的缓冲对象。

- 返回：创建成功返回 true。
#### `D3D11StructuredBuffer::Reset`（方法）

```cpp
void Reset() noexcept
```

释放缓冲、两个视图以及两块 staging 缓存。

#### `D3D11RwTexture`（类型）

```cpp
class D3D11RwTexture final {
```

可写纹理（UAV + SRV 同时存在），用于计算着色器输出图像 / 高度场 / 距离场。

- 说明：与 D3D11Backend 的 D3D11Texture 分开实现，而不是复用它，原因有两个： 1) 那个类的视图是按 TextureKind 决定的（RenderTarget / ShaderResource）， 没有 UAV 分支，加进去会让图形路径也要处理 UAV 生命周期； 2) 计算输出只需要 mip 0、单采样、单数组层，复用会带来一堆用不上的描述字段。
#### `D3D11RwTexture::Create`（方法）

```cpp
bool Create(ID3D11Device* device, UInt32 width, UInt32 height, DXGI_FORMAT format)
```

创建 2D 纹理并建立 UAV / SRV。

- 参数 `device`：创建设备；为空直接失败。
- 参数 `width`：宽度，1..16384。
- 参数 `height`：高度，1..16384。
- 参数 `format`：像素格式；只接受 typed UAV store 列表中确定可用的四种。
- 返回：纹理与两个视图都建立成功时返回 true。
- 说明：不上 CPUAccessFlags、不上 mip 链：计算输出是"一次写、之后当 SRV 采样"， 多 mip 需要额外的 GenerateMips 调用，本层不做。回读走 staging 拷贝， 因此不需要 CPU 可写的主存储。
#### `D3D11RwTexture::Uav`（方法）

```cpp
ID3D11UnorderedAccessView* Uav() const noexcept
```

可写视图，绑定到 CS 的 u# 寄存器。

- 返回：指针；未创建时为空。
#### `D3D11RwTexture::Srv`（方法）

```cpp
ID3D11ShaderResourceView* Srv() const noexcept
```

只读视图，绑定到 CS/PS 的 t# 寄存器。

- 返回：指针；未创建时为空。
#### `D3D11RwTexture::Raw`（方法）

```cpp
ID3D11Texture2D* Raw() const noexcept
```

原生纹理，用于 CopyResource / CopySubresourceRegion。

- 返回：指针；未创建时为空。
#### `D3D11RwTexture::Download`（方法）

```cpp
bool Download(ID3D11DeviceContext* context, Collections::List<UInt32>& pixels) const
```

把纹理回读成"每像素一个 32 位字"的数组。

- 参数 `context`：立即上下文；为空直接失败。
- 参数 `pixels`：输出：长度为 Width() 乘以 Height() 的像素数组。
- 返回：回读并转换成功时返回 true。
- 说明：转换规则按格式分两类，避免"同一份数据有两种解释"： 4 字节格式（R8G8B8A8_UNORM / R32_UINT / R32_FLOAT）原样拷成一个 32 位字 —— 8 位格式下 R 在最低字节，32 位格式下保留原始位模式供调用方自行解释； 16 字节格式（R32G32B32A32_FLOAT）先把每个通道钳制到 0..1 再量化成 8 位 RGBA 打包，用于可视化浮点结果。
#### `D3D11RwTexture::Width`（方法）

```cpp
UInt32 Width() const noexcept
```

纹理宽度（创建时指定，不随视图变化）。

- 返回：像素宽度。
#### `D3D11RwTexture::Height`（方法）

```cpp
UInt32 Height() const noexcept
```

纹理高度（创建时指定，不随视图变化）。

- 返回：像素高度。
#### `D3D11RwTexture::Format`（方法）

```cpp
DXGI_FORMAT Format() const noexcept
```

创建时使用的 DXGI 格式。

- 返回：格式；未创建时为 DXGI_FORMAT_UNKNOWN。
#### `D3D11RwTexture::Reset`（方法）

```cpp
void Reset() noexcept
```

释放纹理、两个视图与回读 staging。

#### `D3D11ComputePass`（类型）

```cpp
class D3D11ComputePass final {
```

计算管线的绑定器：把着色器、常量缓冲、SRV、UAV 挂到 CS 阶段并派发。

- 说明：这是一个"薄"封装：每次 Set 都直接落到立即上下文，不做状态缓存。 理由与图形后端一致 —— D3D11 的驱动层自己会过滤重复绑定， 在上层再缓存一份只会让"调用方以为解绑了、实际还挂着"的情况更难排查。 生命周期：本对象持有上下文的引用，但**不**在析构时清理上下文状态。 计算 pass 结束后需要复位哪些槽位，由调用方按自己的管线决定 （例如接下来要画图形时，CS 的 UAV 必须已经解绑，否则 D3D11 会拒绝 把同一资源绑成 RTV/SRV）。
#### `D3D11ComputePass::D3D11ComputePass`（方法）

```cpp
explicit D3D11ComputePass(ID3D11DeviceContext* context) noexcept
```

绑定到一个立即上下文。

- 参数 `context`：上下文；为空时所有操作都变成无副作用的空操作。
- 说明：这里 AddRef 一次而不是借用裸指针：计算 pass 常常活过创建它的函数， 借用会让"设备先销毁、pass 后使用"变成悬垂调用，而不是安全的空操作。
#### `D3D11ComputePass::SetShader`（方法）

```cpp
void SetShader(const D3D11ComputeShader& shader)
```

设置 CS 阶段的着色器。

- 参数 `shader`：已编译成功的着色器；无效时等同于解绑。
- 说明：传入无效着色器会显式解绑（CSSetShader(nullptr, ...)），因为"上一次派发 的着色器还挂着"比"没有着色器"更危险：后者派发会被立即上下文直接拒绝， 前者会静默跑错逻辑。
#### `D3D11ComputePass::SetConstantBuffer`（方法）

```cpp
void SetConstantBuffer(UInt32 slot, ID3D11Buffer* buffer)
```

把常量缓冲绑定到 CS 的 b# 寄存器。

- 参数 `slot`：寄存器槽位，0..13。
- 参数 `buffer`：常量缓冲；nullptr 表示解绑该槽。
#### `D3D11ComputePass::SetSrv`（方法）

```cpp
void SetSrv(UInt32 slot, ID3D11ShaderResourceView* srv)
```

把资源绑定到 CS 的 t# 寄存器。

- 参数 `slot`：寄存器槽位，0..127。
- 参数 `srv`：视图；nullptr 表示解绑该槽。
- 说明：同一资源若此刻还挂在 u# 上，D3D11 允许调用但会在 DEBUG 层报 "resource is already bound for write"，并且读取结果是未定义的。 正确顺序是 UnbindUavs() 之后再绑 SRV。
#### `D3D11ComputePass::SetUav`（方法）

```cpp
void SetUav(UInt32 slot, ID3D11UnorderedAccessView* uav, UInt32 initialCount = 0xFFFFFFFFu)
```

把资源绑定到 CS 的 u# 寄存器。

- 参数 `slot`：寄存器槽位，0..7。
- 参数 `uav`：视图；nullptr 表示解绑该槽。
- 参数 `initialCount`：Rasterizer 无关的 UAV 计数器初值；0xFFFFFFFF 表示保持驱动当前值。
- 说明：initialCount 只对 AppendStructuredBuffer / ConsumeStructuredBuffer 有意义， 普通 RWStructuredBuffer 与 RWTexture 会忽略它。仍然透传而不是传 nullptr， 是为了让"想重置计数器"的调用方不必再开一条 API。
#### `D3D11ComputePass::ClearUav`（方法）

```cpp
void ClearUav(UInt32 slot, const UInt32 values[4])
```

用无符号整数语义清空某个 UAV 槽位指向的整个资源。

- 参数 `slot`：已绑定的 UAV 槽位。
- 参数 `values`：四个分量；多于资源通道数的部分被忽略。
- 说明：D3D11 只有 ClearUnorderedAccessViewUint 与 ClearUnorderedAccessViewFloat 两条路径， 且要求视图格式与调用匹配。本函数固定走 Uint 版本：8 位归一化与整数格式 都能正确清零，浮点格式请直接 Dispatch 一个清屏着色器，或自行把浮点位模式 传进来（驱动会按位解释，不保证通过 DEBUG 层校验）。
#### `D3D11ComputePass::Dispatch`（方法）

```cpp
void Dispatch(UInt32 groupsX, UInt32 groupsY = 1, UInt32 groupsZ = 1)
```

提交一次计算派发。

- 参数 `groupsX`：X 方向的线程组数。
- 参数 `groupsY`：Y 方向的线程组数。
- 参数 `groupsZ`：Z 方向的线程组数。
- 说明：任一方向为 0 时 D3D11 会静默跳过（不算错误），这里也照做，只累计 实际提交的组数。组数上限 65535，超过会被立即上下文丢弃并留下 DEBUG 层警告 —— 需要更大规模时请把工作拆成多次派发。
#### `D3D11ComputePass::UnbindUavs`（方法）

```cpp
void UnbindUavs()
```

解绑当前已绑定的全部 UAV 槽位。

- 说明：为什么必须提供这个动作：D3D11 的立即上下文会跟踪"资源当前绑在哪个 管线的哪个槽"，同一资源从 UAV 解绑之前不能再作为 SRV 读取， 否则读取结果未定义（DEBUG 层只给警告，Release 下静默出错）。 典型的多趟计算（写 → 读 → 再写）必须每趟之间调用一次。 实现上用槽位区间批量解绑：D3D11 没有单槽解绑之外的"全部清空"接口， 逐个槽调用会把驱动调用次数放大 8 倍，而一次传满 nullptr 的数组就能清完。 必须传"全是 nullptr 的数组"而不是直接把 ppUnorderedAccessViews 传 NULL： 传 NULL 时 WARP 的校验层会按 NumUAVs 解引用该指针并崩溃（实测在 Windows 11 + WARP 上稳定复现），所以这里填一个定长零数组。
#### `D3D11ComputePass::DispatchedGroups`（方法）

```cpp
UInt64 DispatchedGroups() const noexcept
```

本对象累计提交的线程组总数（X 乘 Y 乘 Z 的累加）。

- 返回：组数；从未成功派发时为 0。
#### `D3D11ComputePass::Context`（方法）

```cpp
ID3D11DeviceContext* Context() const noexcept
```

绑定的立即上下文。

- 返回：指针；构造时传入空则为空。
#### `D3D11ComputeDiagnostics`（类型）

```cpp
struct D3D11ComputeDiagnostics {
```

计算管线的能力快照。

- 说明：这些数字一部分来自设备能力（线程组上限），一部分来自 API 常量 （槽位数量）。把它们一次性收集起来，调用方就不必在派发前反复查询， 也方便把"这台机器能跑多大的计算"打进日志。 注意 D3D11 没有"D3D11_FEATURE_COMPUTE"这类单一开关：计算支持要看 特性级别是否为 11.0 以上，或者 10.x 设备是否开启了 CS4x 兼容选项。
#### `D3D11ComputeDiagnostics::SupportsComputeShader`（字段）

```cpp
bool SupportsComputeShader = false
```

设备能否创建并运行计算着色器。

#### `D3D11ComputeDiagnostics::MaxThreadsPerGroup`（字段）

```cpp
UInt32 MaxThreadsPerGroup
```

单个线程组的最大线程数（X 乘 Y 乘 Z 不得超过它）。

#### `D3D11ComputeDiagnostics::MaxGroupCountX`（字段）

```cpp
UInt32 MaxGroupCountX
```

X 方向单次派发的最大组数。

#### `D3D11ComputeDiagnostics::MaxGroupCountY`（字段）

```cpp
UInt32 MaxGroupCountY
```

Y 方向单次派发的最大组数。

#### `D3D11ComputeDiagnostics::MaxGroupCountZ`（字段）

```cpp
UInt32 MaxGroupCountZ
```

Z 方向单次派发的最大组数。

#### `D3D11ComputeDiagnostics::MaxDispatch`（字段）

```cpp
UInt32 MaxDispatch
```

单次 Dispatch 的最大组数上限（三个方向的公共上限）。

#### `D3D11ComputeDiagnostics::MaxUavSlots`（字段）

```cpp
UInt32 MaxUavSlots
```

CS 可绑定的 UAV 槽位数。

#### `D3D11ComputeDiagnostics::MaxSrvSlots`（字段）

```cpp
UInt32 MaxSrvSlots
```

CS 可绑定的 SRV 槽位数。

#### `D3D11ComputeDiagnostics::Query`（方法）

```cpp
static D3D11ComputeDiagnostics Query(ID3D11Device* device)
```

查询设备的计算能力。

- 参数 `device`：设备；为空时返回全零且 SupportsComputeShader 为 false。
- 返回：能力快照。
- 说明：分三段判断： 1) D3D11_FEATURE_D3D10_X_HARDWARE_OPTIONS 的 ComputeShaders_Plus_RawAndStructuredBuffers_Via_Shader_4_x 在 11.0 以上设备上恒为 TRUE，在 10.x 设备上反映是否支持 CS4x； 2) D3D11_FEATURE_D3D11_OPTIONS 只有 11.x 设备才查询成功 （10.x 返回 E_INVALIDARG），用来确认"确实是完整 11 级设备"； 3) 线程组上限按特性级别给：11.0 与 CS4.1 是 1024/1024/64， CS4.0 是 768/768/64。
#### `D3D11ComputeDiagnostics::ToText`（方法）

```cpp
String ToText() const
```

把快照格式化成多行文本（每行一个事实，便于直接写日志）。

- 返回：文本；未查询过的快照会如实报告"不支持"。
## ASL/Graphics/Direct3D11/D3D11Tessellation.h

#### `ComPtr`（别名）

```cpp
using ComPtr = ASL::Graphics::Com::ComPtr<T>
```

COM 智能指针（共用实现见 `Graphics/Com/ComPtr.h`）。

- 类型参数 `T`：COM 接口类型。
#### `ResolveFlags`（方法）

```cpp
inline void ResolveFlags(const D3DCompileOptions* options, UInt32& flags1, UInt32& flags2) noexcept
```

解析 D3DCompile 的标志位，未给选项时按 _DEBUG 选默认优化级别。

- 参数 `options`：调用方选项，可为空。
- 参数 `flags1`：输出：Flags1 位组合。
- 参数 `flags2`：输出：Flags2 位组合。
- 说明：ENABLE_STRICTNESS 总是打开：细分管线的 HS 与 DS 签名必须逐字段对齐， 宽松类型提升会让编译通过却在 Draw 时才被驱动以签名不匹配拒绝。
#### `CompileStage`（方法）

```cpp
inline bool CompileStage(const char* source, const char* entry, const char* profile, UInt32 flags1, UInt32 flags2, ComPtr<ID3DBlob>& bytecode, String& error)
```

把一段 HLSL 源码编译成指定入口与 profile 的字节码。

- 参数 `source`：以 NUL 结尾的完整 HLSL 源码。
- 参数 `entry`：入口函数名。
- 参数 `profile`：着色器模型，例如 hs_5_0。
- 参数 `flags1`：D3DCompile 的 Flags1。
- 参数 `flags2`：D3DCompile 的 Flags2。
- 参数 `bytecode`：输出：成功时的字节码；失败时为空。
- 参数 `error`：输出：失败时写入编译器诊断原文。
- 返回：编译成功且拿到非空 blob 时返回 true。
- 说明：诊断 blob 以 NUL 结尾且可能带 CRLF，这里原样搬运，调用方打印出来 可以直接对上源码行号；D3DCompile 成功但 blob 为空同样算失败， 因为随后按空指针调 CreateXxxShader 只会在驱动层崩溃。
#### `D3D11TessellationPipeline`（类型）

```cpp
class D3D11TessellationPipeline final {
```

从同一份 HLSL 源码构建 VS + HS + DS + PS 四个阶段的设备对象。

- 说明：四个阶段共用一份源码，避免多文件编译出的签名因为宏定义不同而失配。 HS 与 DS 要么同时给出、要么都不给：只提供其中一个会在 Draw 时触发 D3D11_MESSAGE_ID_DEVICE_DRAW_HS_DS_*_MISMATCH，因此这里直接退化成 VS + PS，而不是留下一个看似有效、实际无法绘制的管线。 Bind 始终把四个阶段都写一遍；未编译的阶段写入空指针，从而保证 从细分管线切换到 VS+PS 管线时不会残留上一次的 HS/DS 状态。
#### `D3D11TessellationPipeline::Build`（方法）

```cpp
bool Build(ID3D11Device* device, const char* hlslSource, const char* vsEntry, const char* hsEntry, const char* dsEntry, const char* psEntry, String& error, const D3DCompileOptions* options = nullptr)
```

编译源码并构建到本对象；失败时本对象处于无效状态。

- 参数 `device`：创建着色器的设备，为空直接失败。
- 参数 `hlslSource`：同一份 HLSL 源码，必须包含 VS 与 PS 入口。
- 参数 `vsEntry`：顶点着色器入口，使用 vs_5_0。
- 参数 `hsEntry`：外壳着色器入口，使用 hs_5_0；为空表示不细分。
- 参数 `dsEntry`：域着色器入口，使用 ds_5_0；为空表示不细分。
- 参数 `psEntry`：像素着色器入口，使用 ps_5_0。
- 参数 `error`：输出：D3DCompile 诊断或 CreateXxxShader 的 HRESULT。
- 参数 `options`：编译选项，为空时按 _DEBUG 选择默认优化级别。
- 返回：四个需要的着色器都成功创建时返回 true。
- 说明：失败分两类：D3DCompile 拒绝源码时 error 是带行号的编译器文本； 编译通过但设备不认着色器模型（例如 FL10_0 设备 + 5_0 profile）时， error 是 CreateXxxShader 返回的 HRESULT 十六进制码。 本对象是非静态成员方法，因为签名中的 static 与"没有输出对象" 互相矛盾；静态工厂形式见下方的同名重载。
#### `D3D11TessellationPipeline::Build`（方法）

```cpp
static bool Build(ID3D11Device* device, const char* hlslSource, const char* vsEntry, const char* hsEntry, const char* dsEntry, const char* psEntry, D3D11TessellationPipeline& out, String& error, const D3DCompileOptions* options = nullptr)
```

静态工厂：把编译结果写入显式给出的输出对象。

- 参数 `device`：创建着色器的设备。
- 参数 `hlslSource`：完整 HLSL 源码。
- 参数 `vsEntry`：顶点着色器入口。
- 参数 `hsEntry`：外壳着色器入口，可为空。
- 参数 `dsEntry`：域着色器入口，可为空。
- 参数 `psEntry`：像素着色器入口。
- 参数 `out`：输出：成功时持有四个阶段的对象。
- 参数 `error`：输出：失败原因。
- 参数 `options`：编译选项。
- 返回：构建成功返回 true。
- 说明：与成员版本共享同一实现，只是把 this 换成 out，便于工厂式调用。
#### `D3D11TessellationPipeline::Bind`（方法）

```cpp
void Bind(ID3D11DeviceContext* context) const
```

把四个阶段一次写入设备上下文。

- 参数 `context`：目标设备上下文，为空时直接返回。
- 说明：同时设置 VS/HS/DS/PS 是刻意的：D3D11 的着色器阶段是独立状态槽， 只设置自己拥有的阶段会让上一次绘制留下的 HS/DS 继续参与细分。 本方法不设置输入布局、拓扑、常量缓冲或 VB/IB，这些由调用方在 Draw 之前按 D3D11 状态机顺序设置。
#### `D3D11TessellationPipeline::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有可绑定的顶点与像素着色器。

- 返回：VS 与 PS 都不为空时返回 true，HS/DS 是可选阶段。
#### `D3D11TessellationPipeline::Reset`（方法）

```cpp
void Reset() noexcept
```

释放四个阶段的设备对象，使管线回到无效状态。

- 说明：不影响已绑定在设备上下文上的引用，上下文会自行持有对象。
#### `D3D11TessellationState`（类型）

```cpp
class D3D11TessellationState final {
```

反射 HS 字节码，给出 HS 到 DS 阶段的控制点数与细分域。

- 说明：控制点数直接来自 D3D11_SHADER_DESC::cControlPoints（即 HLSL 里 outputcontrolpoints(N) 编译进 HS 声明的值），细分域来自 TessellatorDomain。这里不把常量缓冲的变量当成控制点数量：cbuffer 里的 tessellation factor 只能在运行时读取，反射阶段拿不到它的值。 输入/输出签名逐个取描述符，确保反射计数与签名实际内容一致。
#### `D3D11TessellationState::Reflect`（方法）

```cpp
static bool Reflect(ID3D11Device* device, const void* hsBytecode, SizeType size, D3D11TessellationState& out, String& error)
```

对已编译的 HS 字节码做反射。

- 参数 `device`：用于检查特性级别的设备，必须支持 D3D_FEATURE_LEVEL_11_0。
- 参数 `hsBytecode`：hs_5_0 编译产物。
- 参数 `size`：字节码长度。
- 参数 `out`：输出：反射结果，失败时被清空。
- 参数 `error`：输出：失败原因与 HRESULT 十六进制码。
- 返回：字节码确实是 HS 且控制点数、细分域都有效时返回 true。
- 说明：非 HS 字节码（VS/PS/DS）会在版本类型检查处被拒绝，因为它没有 HS 到 DS 的控制点概念。特性级别低于 11_0 的设备无法执行细分， 即使反射成功也不能用于绘制，因此这里提前失败。
#### `D3D11TessellationState::ControlPointsOut`（方法）

```cpp
UInt32 ControlPointsOut() const noexcept
```

HS 输出给 DS 的控制点数量。

- 返回：1..32；未成功反射时返回 0。
#### `D3D11TessellationState::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

反射是否成功。

- 返回：拿到可用 HS 描述时返回 true。
#### `D3D11TessellationState::Topology`（方法）

```cpp
D3D11_TESSELLATOR_DOMAIN Topology() const noexcept
```

HS 声明的细分域。

- 返回：D3D11_TESSELLATOR_DOMAIN_TRI / QUAD / ISOLINE；无效时为 UNDEFINED。
#### `D3D11TessellationState::InputParameterCount`（方法）

```cpp
UInt32 InputParameterCount() const noexcept
```

HS 输入签名参数个数。

- 返回：反射到的输入参数数量。
#### `D3D11TessellationState::OutputParameterCount`（方法）

```cpp
UInt32 OutputParameterCount() const noexcept
```

HS 输出签名参数个数。

- 返回：反射到的输出参数数量。
#### `D3D11TessellationState::PatchConstantCount`（方法）

```cpp
UInt32 PatchConstantCount() const noexcept
```

HS patch 常量签名参数个数。

- 返回：不随控制点重复的 patch 常量数量。
#### `D3D11TessellationDraw`（类型）

```cpp
class D3D11TessellationDraw final {
```

把输入装配器切到 patch 列表拓扑并按 patch 数发起绘制。

- 说明：本类不持有输入布局、顶点缓冲或索引缓冲：D3D11 的 IASetInputLayout / IASetVertexBuffers / IASetIndexBuffer 属于调用方状态，必须在绘制前 自行设置，并且 stride 要与每个控制点的结构大小一致。绘制结束后 应把拓扑改回 D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST，否则后续普通 Draw 的输入装配解释仍然停留在 patch 模式。
#### `D3D11TessellationDraw::SetPatchTopology`（方法）

```cpp
bool SetPatchTopology(ID3D11DeviceContext* context, UInt32 controlPointsPerPatch) noexcept
```

设置与每个 patch 的控制点数对应的拓扑。

- 参数 `context`：目标立即上下文或延迟上下文。
- 参数 `controlPointsPerPatch`：每个 patch 的控制点数，必须在 1..32。
- 返回：参数合法且已设置拓扑时返回 true；否则不改动上下文状态并返回 false。
- 说明：D3D11_PRIMITIVE_TOPOLOGY_1_CONTROL_POINT_PATCHLIST 到 _32_CONTROL_POINT_PATCHLIST 在 d3dcommon.h 中从 33 连续排到 64， 因此偏移 32 加控制点数就是正确的枚举值。越界不设置是刻意的： 传 33 时如果折算成别的图元类型，驱动会接受一个语义完全错误的绘制。
#### `D3D11TessellationDraw::DrawPatches`（方法）

```cpp
void DrawPatches(ID3D11DeviceContext* context, UInt32 vertexCountPerPatch, UInt32 patchCount) noexcept
```

按非索引方式提交若干 patch。

- 参数 `context`：已经设置好着色器、输入布局与顶点缓冲的上下文。
- 参数 `vertexCountPerPatch`：每个 patch 的控制点数，等于 VB 中每 patch 的顶点数。
- 参数 `patchCount`：本批提交的 patch 数量。
- 说明：传给 ID3D11DeviceContext::Draw 的是两者之积，因为该 API 的单位始终是 顶点；patch 的划分由当前 IA 拓扑负责。顶点缓冲必须至少提供 乘积个控制点，否则越界读取由调用方负责避免。
#### `D3D11TessellationDraw::DrawIndexedPatches`（方法）

```cpp
void DrawIndexedPatches(ID3D11DeviceContext* context, UInt32 indexCountPerPatch, UInt32 patchCount) noexcept
```

按索引方式提交若干 patch。

- 参数 `context`：已经设置好着色器、输入布局、VB 与 IB 的上下文。
- 参数 `indexCountPerPatch`：每个 patch 的索引数，必须与拓扑控制点数一致。
- 参数 `patchCount`：本批提交的 patch 数量。
- 说明：传给 DrawIndexed 的是索引总数；StartIndexLocation 固定为 0、 BaseVertexLocation 固定为 0，需要偏移的调用方应自行调整 IB 内容。 索引格式由之前绑定的 IASetIndexBuffer 决定，本方法不改动它。
#### `D3D11DeferredContext`（类型）

```cpp
class D3D11DeferredContext final {
```

包装 ID3D11Device::CreateDeferredContext 的结果与已完成命令列表计数。

- 说明：延迟上下文可以在工作线程上独立录制，不必持有设备上的全局锁； 但 Finish 产出的命令列表必须在主线程 Execute 之后才可见，这个 同步点（例如队列 + 条件变量）由调用方实现，本类不提供线程安全。 每个实例只应由一个录制线程使用。
#### `D3D11DeferredContext::Create`（方法）

```cpp
bool Create(ID3D11Device* device, String& error, UInt32 flags = 0)
```

从设备创建延迟上下文。

- 参数 `device`：创建设备；以 D3D11_CREATE_DEVICE_SINGLETHREADED 创建的设备不支持延迟上下文。
- 参数 `error`：输出：失败时的 HRESULT 十六进制码。
- 参数 `flags`：透传给 CreateDeferredContext 的标志，通常为 0。
- 返回：拿到非空上下文时返回 true。
- 说明：单线程设备会让 CreateDeferredContext 返回 S_FALSE 且上下文为空； S_FALSE 不是 FAILED，所以这里额外检查空指针，不能只看 HRESULT。 成功时已完成列表计数归零，便于统计一轮录制周期产生的列表。
#### `D3D11DeferredContext::Context`（方法）

```cpp
ID3D11DeviceContext* Context() const noexcept
```

取原生延迟上下文指针。

- 返回：创建成功时非空；否则为空。
#### `D3D11DeferredContext::Finish`（方法）

```cpp
bool Finish(ID3D11CommandList** outList, String& error)
```

结束当前录制并取出命令列表，随后可以开始新一轮录制。

- 参数 `outList`：输出：调用方拥有的命令列表接口，需要自行 Release。
- 参数 `error`：输出：失败时的 HRESULT 十六进制码。
- 返回：命令列表成功产出时返回 true 并递增已完成计数。
- 说明：内部以 RestoreDeferredContextState 为 0 调用 FinishCommandList， 即不依赖上一轮遗留状态；调用方应在每轮录制开始重新设置所需的 着色器、目标与状态。命令列表的所有权归调用方，本类不保存它。
#### `D3D11DeferredContext::FinishedListCount`（方法）

```cpp
UInt32 FinishedListCount() const noexcept
```

本实例成功完成的录制轮数。

- 返回：自 Create 以来 Finish 成功的次数。
#### `D3D11DeferredContext::Reset`（方法）

```cpp
void Reset() noexcept
```

释放延迟上下文并把计数归零。

- 说明：不会释放已交给调用方的命令列表。
#### `D3D11DeferredExecutor`（类型）

```cpp
class D3D11DeferredExecutor final {
```

在立即上下文上执行延迟上下文产出的命令列表。

- 说明：D3D11 允许同一命令列表多次执行，但每次执行都按当前立即上下文的 状态解释；本方法不会替调用方保存或重建状态。ExecuteCommandList 的 RestoreState 参数控制执行完后是否恢复立即上下文原有状态，默认不恢复。 命令列表必须由调用方在不再使用后 Release。
#### `D3D11DeferredExecutor::Execute`（方法）

```cpp
static void Execute(ID3D11DeviceContext* immediate, ID3D11CommandList* list, bool restoreState = false) noexcept
```

把命令列表提交给立即上下文。

- 参数 `immediate`：立即上下文，为空时什么也不做。
- 参数 `list`：已完成的命令列表，为空时什么也不做。
- 参数 `restoreState`：执行后是否恢复立即上下文状态。
- 说明：空指针直接返回，避免在 Present 之后才暴露出空提交导致的黑屏。
#### `D3D11StreamOutputStage`（类型）

```cpp
class D3D11StreamOutputStage final {
```

绑定与解绑流输出目标缓冲。

- 说明：目标缓冲创建时必须带 D3D11_BIND_STREAM_OUTPUT，并且不能同时绑定为 着色器资源或无序访问视图，否则 SOSetTargets 会被驱动拒绝。D3D11 的 SO 状态保存在设备上下文上，绘制完应显式解绑，避免后续 VS 写入 仍在生命周期内但已被复用的缓冲。
#### `D3D11StreamOutputStage::BindTargets`（方法）

```cpp
static bool BindTargets(ID3D11DeviceContext* context, UInt32 slot, ID3D11Buffer* buffer) noexcept
```

把一个缓冲绑定到指定 SO 槽位。

- 参数 `context`：目标上下文。
- 参数 `slot`：起始槽位，必须在 0..3。
- 参数 `buffer`：带 STREAM_OUTPUT 绑定的缓冲，为空等价解绑。
- 返回：上下文有效且槽位合法时返回 true。
- 说明：写入偏移固定为 0；需要在缓冲中部续写的调用方应改用 SOSetTargets 原 API。
#### `D3D11StreamOutputStage::UnbindTargets`（方法）

```cpp
static void UnbindTargets(ID3D11DeviceContext* context) noexcept
```

解绑全部四个 SO 槽位。

- 参数 `context`：目标上下文，为空时什么也不做。
- 说明：一次性解绑可避免只清空部分槽位时剩余的 SO 目标继续接收顶点。
## ASL/Graphics/Direct3D12/D3D12Advanced.h

#### `HResultText`（方法）

```cpp
inline String HResultText(HRESULT result, const char* what)
```

把 HRESULT 与动作名拼成一条错误文本。

- 参数 `result`：失败的 HRESULT。
- 参数 `what`：动作描述（通常是接口方法名，可为空）。
- 返回：形如 `ID3D12Device::CreateFence failed (0x80070057)` 的文本。
#### `BlobText`（方法）

```cpp
inline String BlobText(ID3DBlob* blob)
```

取 ID3DBlob 里的文本（D3D12 序列化错误信息）。

- 参数 `blob`：错误 blob，可为空。
- 返回：去掉尾部 NUL 的文本；blob 为空时返回空串。
#### `BufferResourceDesc`（方法）

```cpp
inline D3D12_RESOURCE_DESC BufferResourceDesc(UInt64 byteSize) noexcept
```

构造 ROW_MAJOR 缓冲资源描述（不依赖 d3dx12.h）。

- 参数 `byteSize`：缓冲字节数，调用方保证大于 0。
- 返回：资源描述。
#### `WaitForFence`（方法）

```cpp
inline bool WaitForFence(ID3D12Fence* fence, HANDLE event, UInt64 value, String& error)
```

在 fence 上等待指定值（含 SetEventOnCompletion + WaitForSingleObject）。

- 参数 `fence`：fence，非空。
- 参数 `event`：手动/自动重置事件句柄，非空。
- 参数 `value`：等待完成的 fence 值。
- 参数 `error`：失败时写入原因。
- 返回：已完成返回 true。
- 说明：已完成时直接返回，不触碰事件对象；否则阻塞直到 GPU 推进到该值。 这里用 INFINITE：调用点都是"必须等到结果"的语义（回读、复位分配器）， 加超时只会把设备丢失伪装成超时错误。
#### `ExecuteAndWait`（方法）

```cpp
inline bool ExecuteAndWait(ID3D12CommandQueue* queue, ID3D12GraphicsCommandList* list, ID3D12Fence* fence, HANDLE event, UInt64& fenceValue, String& error)
```

提交一条命令列表、Signal 一个递增的 fence 值并等待它完成。

- 参数 `queue`：命令队列，非空。
- 参数 `list`：已 Close 的命令列表，非空。
- 参数 `fence`：fence，非空。
- 参数 `event`：事件句柄，非空。
- 参数 `fenceValue`：输入输出：当前 fence 值，函数内自增后 Signal。
- 参数 `error`：失败时写入原因。
- 返回：GPU 已执行完该列表返回 true。
#### `D3D12DescriptorAllocator`（类型）

```cpp
class D3D12DescriptorAllocator final {
```

一个描述符堆 + 线性游标分配器。

- 说明：语义刻意做成"帧内线性分配 + 整帧回卷"： 分配 O(1)，不维护空闲链表，因此没有碎片整理逻辑； `Reset` 只把游标拨回 0，**不**等待 GPU、**不**复用 已被覆盖的描述符——调用方必须保证上一帧写入这块堆的描述符已经不再被 GPU 读取（通常意味着调用 Reset 前已经等过该帧的 fence，或者描述符堆 本身按帧轮转）； 堆对象归本类所有，句柄（CPU/GPU）只在堆存活期间有效。
#### `D3D12DescriptorAllocator::Create`（方法）

```cpp
bool Create(ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE type, UInt32 descriptorCount, bool shaderVisible)
```

创建描述符堆。

- 参数 `device`：设备，非空。
- 参数 `type`：堆类型：CBV_SRV_UAV / SAMPLER / RTV / DSV。
- 参数 `descriptorCount`：描述符数量，至少 1。
- 参数 `shaderVisible`：是否允许着色器直接索引（仅 CBV_SRV_UAV 与 SAMPLER 支持）。
- 返回：成功返回 true；参数非法或创建设备堆失败返回 false。
- 说明：重复调用会先释放旧堆；RTV/DSV 堆传 shaderVisible=true 会被 D3D12 拒绝。
#### `D3D12DescriptorAllocator::Allocate`（方法）

```cpp
bool Allocate(UInt32 count, D3D12_CPU_DESCRIPTOR_HANDLE& cpu, D3D12_GPU_DESCRIPTOR_HANDLE& gpu)
```

从游标处分配一段连续描述符。

- 参数 `count`：描述符数量，至少 1。
- 参数 `cpu`：输出：起始 CPU 句柄（失败时不改写）。
- 参数 `gpu`：输出：起始 GPU 句柄；非着色器可见堆上写入 0。
- 返回：空间足够返回 true，否则 false 且游标不动。
- 说明：不做回收：本帧释放的描述符要等下一次 `Reset` 才能再分配。 因此"用完立刻还回去"的用法在这里不成立，需要复用的调用方请自己缓存句柄。
#### `D3D12DescriptorAllocator::Reset`（方法）

```cpp
void Reset() noexcept
```

游标回卷到 0。

- 说明：不等待 GPU、不清空堆内容。调用前必须确认本帧在此堆上创建的所有描述符 都已不再被 GPU 读取（典型做法：与某个 fence 值配对，等到该值后再 Reset）。
#### `D3D12DescriptorAllocator::Heap`（方法）

```cpp
ID3D12DescriptorHeap* Heap() const noexcept
```

底层堆。

- 返回：堆指针；未创建时为空。
#### `D3D12DescriptorAllocator::Capacity`（方法）

```cpp
UInt32 Capacity() const noexcept
```

堆容量（描述符个数）。

- 返回：创建时传入的数量；未创建时为 0。
#### `D3D12DescriptorAllocator::AllocatedCount`（方法）

```cpp
UInt32 AllocatedCount() const noexcept
```

已分配（游标位置）的描述符个数。

- 返回：下一次 `Reset` 前的分配总量。
#### `D3D12DescriptorAllocator::DescriptorSize`（方法）

```cpp
UInt32 DescriptorSize() const noexcept
```

单个描述符的字节步长（由设备按堆类型提供）。

- 返回：步长；未创建时为 0。
#### `D3D12DescriptorAllocator::CpuHandle`（方法）

```cpp
D3D12_CPU_DESCRIPTOR_HANDLE CpuHandle(UInt32 index) const noexcept
```

按序号取 CPU 句柄（调试与断言用）。

- 参数 `index`：描述符序号，必须小于 `Capacity`。
- 返回：CPU 句柄；越界或未创建时返回空句柄。
#### `D3D12DescriptorAllocator::GpuHandle`（方法）

```cpp
D3D12_GPU_DESCRIPTOR_HANDLE GpuHandle(UInt32 index) const noexcept
```

按序号取 GPU 句柄（调试与断言用）。

- 参数 `index`：描述符序号，必须小于 `Capacity`。
- 返回：GPU 句柄；越界、未创建或堆非着色器可见时返回 0。
#### `D3D12RootParamKind`（类型）

```cpp
enum class D3D12RootParamKind : UInt8 {
```

根参数种类（中性枚举，避免调用方直接拼 D3D12_ROOT_PARAMETER）。

#### `ConstantBufferView`（枚举值）

```cpp
ConstantBufferView
```

根 CBV（64 位 GPU 地址直接进根参数）。

#### `ShaderResourceView`（枚举值）

```cpp
ShaderResourceView
```

根 SRV（64 位 GPU 地址直接进根参数）。

#### `UnorderedAccessView`（枚举值）

```cpp
UnorderedAccessView
```

根 UAV（64 位 GPU 地址直接进根参数）。

#### `DescriptorTable`（枚举值）

```cpp
DescriptorTable
```

描述符表（一张表一个范围，范围参数见 `D3D12RootParamDesc`）。

#### `RootConstants`（枚举值）

```cpp
RootConstants
```

根常量（32 位值内联在根参数里）。

#### `RootDescriptor32BitConstants`（枚举值）

```cpp
RootDescriptor32BitConstants
```

与 RootConstants 等价：D3D12 只有 32BIT_CONSTANTS 一种根常量形态。

#### `D3D12RootParamDesc`（类型）

```cpp
struct D3D12RootParamDesc {
```

单个根参数的中性描述。

#### `D3D12RootParamDesc::Kind`（字段）

```cpp
D3D12RootParamKind Kind = D3D12RootParamKind::ConstantBufferView
```

参数种类。

#### `D3D12RootParamDesc::Visibility`（字段）

```cpp
D3D12_SHADER_VISIBILITY Visibility = D3D12_SHADER_VISIBILITY_ALL
```

可见的着色器阶段。

#### `D3D12RootParamDesc::ShaderRegister`（字段）

```cpp
UInt32 ShaderRegister
```

起始着色器寄存器（b/t/u 的编号），根常量同样使用它。

#### `D3D12RootParamDesc::RegisterSpace`（字段）

```cpp
UInt32 RegisterSpace
```

寄存器空间。

#### `D3D12RootParamDesc::DescriptorCount`（字段）

```cpp
UInt32 DescriptorCount = 1
```

DescriptorTable 时的描述符数量；0 会被夹成 1（D3D12 拒绝零长度范围）。

#### `D3D12RootParamDesc::RangeType`（字段）

```cpp
D3D12_DESCRIPTOR_RANGE_TYPE RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV
```

DescriptorTable 时的范围类型（CBV/SRV/UAV/SAMPLER）。

#### `D3D12RootParamDesc::ConstantCount`（字段）

```cpp
UInt32 ConstantCount
```

RootConstants / 32BitConstants 时的 32 位常量个数；0 会被夹成 1。

#### `D3D12RootParamDesc::Flags`（字段）

```cpp
D3D12_ROOT_DESCRIPTOR_FLAGS Flags = D3D12_ROOT_DESCRIPTOR_FLAG_NONE
```

根描述符（CBV/SRV/UAV）的访问标志；对其它种类无意义。

#### `D3D12RootSignatureBuilder`（类型）

```cpp
class D3D12RootSignatureBuilder final {
```

增量式根签名构建器。

- 说明：为什么用根签名 1.1：`D3D12RootParamDesc::Flags`（例如 `DATA_VOLATILE` / `DATA_STATIC_WHILE_SET_AT_EXECUTE`）只存在于 `D3D12_ROOT_DESCRIPTOR1` 里，1.0 的 `D3D12_ROOT_DESCRIPTOR` 没有 这个字段。因此这里组装 1.1 的结构体，走 `D3D12SerializeVersionedRootSignature`（而不是 1.0 的 `D3D12SerializeRootSignature`）。代价是运行期需要 Windows 10 1809+ 的 D3D12 运行时；在更旧的系统上 CreateRootSignature 会返回 E_INVALIDARG。 生命周期是这里最容易踩的坑，写清楚： `AddParameter` 里把描述符范围追加进成员 `ranges`（`Collections::List<D3D12_DESCRIPTOR_RANGE1>`）， 并把"第几个范围"记在平行的索引表里；此时**不能**把 `&ranges[i]` 当作长期有效的指针——List 扩容会搬家； `Build` 在序列化前调用 `BindDescriptorRanges` 重新计算所有 `pDescriptorRanges`，之后到 `D3D12SerializeRootSignature` 返回为止不再改动 ranges， 因此指针在整个序列化调用期间有效； 序列化完成后指针即失效（ranges 可能因后续 AddParameter 扩容）， 但根签名对象已经是设备的独立副本，不再依赖这里的任何内存。 参数或采样器在 `Build` 之后变更会让缓存的签名失效（内部直接 释放），需要再次调用 `Build`。
#### `D3D12RootSignatureBuilder::D3D12RootSignatureBuilder`（方法）

```cpp
explicit D3D12RootSignatureBuilder(bool allowInputLayout = false) : allowInputLayout(allowInputLayout)
```

构造空构建器。

- 参数 `allowInputLayout`：为 true 时 Build 会附加 `ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT`（图形流水线必须；计算流水线不能带）。
#### `D3D12RootSignatureBuilder::AddParameter`（方法）

```cpp
void AddParameter(const D3D12RootParamDesc& parameter)
```

追加一个根参数。

- 参数 `parameter`：参数描述。
- 说明：追加顺序即根参数的索引顺序（录制时 `SetGraphicsRootDescriptorTable` / `SetComputeRootConstantBufferView` 等方法的第一个参数）。 非法的 Count（0）会被夹成 1 而不是被丢弃：丢弃会让后续参数索引整体偏移， 那种错误在运行期表现为"参数绑到了错误的槽"，比编译期失败难查得多。
#### `D3D12RootSignatureBuilder::AddStaticSampler`（方法）

```cpp
void AddStaticSampler(const D3D12_STATIC_SAMPLER_DESC& sampler)
```

追加一个静态采样器。

- 参数 `sampler`：完整的静态采样器描述（寄存器、空间、过滤、寻址都由调用方给定）。
- 说明：静态采样器内嵌在根签名里，不需要采样器堆；与采样器描述符表不能占用同一寄存器。
#### `D3D12RootSignatureBuilder::SetFlags`（方法）

```cpp
void SetFlags(D3D12_ROOT_SIGNATURE_FLAGS flags)
```

设置根签名标志。

- 参数 `flags`：标志位；`ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT` 也可由构造函数的 allowInputLayout 自动补上（两者取并集）。
#### `D3D12RootSignatureBuilder::Build`（方法）

```cpp
bool Build(ID3D12Device* device, String& error)
```

序列化并创建设备侧的根签名对象。

- 参数 `device`：设备，非空。
- 参数 `error`：失败时写入 D3D12 序列化器或 CreateRootSignature 的错误文本。
- 返回：图形根签名创建成功返回 true。
- 说明：成功后顺带尝试创建计算版本（标志里去掉 ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT）， 失败不影响返回值——纯图形根签名在计算流水线上本来就不可绑定。
#### `D3D12RootSignatureBuilder::Raw`（方法）

```cpp
ID3D12RootSignature* Raw() const noexcept
```

图形根签名。

- 返回：签名指针；未 Build 或失败时为空。
- 说明：指针归本对象所有，本对象析构后失效；需要长期持有时请自行 AddRef。
#### `D3D12RootSignatureBuilder::RawCompute`（方法）

```cpp
ID3D12RootSignature* RawCompute() const noexcept
```

计算根签名（同一批参数，标志里去掉输入布局）。

- 返回：签名指针；Build 未成功或计算版本创建失败时为空。
#### `D3D12RootSignatureBuilder::ParameterCount`（方法）

```cpp
UInt32 ParameterCount() const noexcept
```

已添加的根参数个数。

- 返回：参数数量（等于根参数索引上限）。
#### `D3D12RootSignatureBuilder::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否已有可用的图形根签名。

- 返回：Build 成功返回 true。
#### `D3D12BarrierBatch`（类型）

```cpp
class D3D12BarrierBatch final {
```

屏障累积器：把一帧里零散的转换攒成一次 ResourceBarrier 调用。

- 说明：只负责攒和一次性提交，**不**记录资源当前状态（那是 `D3D12ResourceStateTracker` 的事），也**不**做任何等待。 同一资源在一帧里被转换多次时，这里会原样下发多条屏障——重复转换由 D3D12 视为合法但无意义，真正的去重请配合状态跟踪器使用。
#### `D3D12BarrierBatch::Transition`（方法）

```cpp
void Transition(ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after, UInt32 subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES)
```

追加一条状态转换屏障。

- 参数 `resource`：资源，非空（传空会被忽略）。
- 参数 `before`：当前状态，必须是资源真实状态，否则调试层报错且可能黑屏。
- 参数 `after`：目标状态。
- 参数 `subresource`：子资源序号，默认全部子资源。
#### `D3D12BarrierBatch::Aliasing`（方法）

```cpp
void Aliasing(ID3D12Resource* before, ID3D12Resource* after)
```

追加一条别名屏障（同一块堆上两个资源交接）。

- 参数 `before`：即将被覆盖的资源。
- 参数 `after`：即将被使用的资源。
- 说明：两个资源必须来自同一个 placed resource 堆；提交后 before 的内容立即失效。
#### `D3D12BarrierBatch::Uav`（方法）

```cpp
void Uav(ID3D12Resource* resource, UInt32 subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES)
```

追加一条 UAV 屏障（同一资源被读写交替时保证可见性）。

- 参数 `resource`：资源，非空。
- 参数 `subresource`：子资源序号，默认全部。
#### `D3D12BarrierBatch::Flush`（方法）

```cpp
void Flush(ID3D12GraphicsCommandList* list)
```

一次性把累积的屏障交给命令列表，然后清空。

- 参数 `list`：命令列表，非空；必须处于 recording 状态。
- 说明：空批次不会调用 ResourceBarrier（D3D12 不接受 NumBarriers=0）。
#### `D3D12BarrierBatch::PendingCount`（方法）

```cpp
SizeType PendingCount() const noexcept
```

待提交的屏障条数。

- 返回：自上次 Flush/Clear 以来累积的条数。
#### `D3D12BarrierBatch::Clear`（方法）

```cpp
void Clear() noexcept
```

丢弃所有累积的屏障（不提交）。

#### `D3D12BarrierBatch::Reserve`（方法）

```cpp
void Reserve(SizeType count)
```

预留容量，避免帧内累积时反复扩容。

- 参数 `count`：预计的屏障条数。
#### `D3D12FrameRing`（类型）

```cpp
class D3D12FrameRing final {
```

N 帧并行环：每帧一个命令分配器 + 一个 fence 值。

- 说明：典型用法（frameCount = 2 或 3）： ring.BeginFrame(list, error); // 等上一轮同槽的 GPU 工作，复位分配器与列表 ... 录制 ... list->Close(); ring.EndFrame(queue); // 提交由调用方做，这里只 Signal 记值 分工必须记清楚： `BeginFrame` 负责等待与复位（分配器 + 命令列表）， 它**不**提交、不 Close； `EndFrame` 只推进 fence 值与帧索引，**不**执行 ExecuteCommandLists——提交时机由调用方掌握（通常是 Close 之后立刻提交）； 帧索引在 EndFrame 里前进，因此同一槽位至少隔 frameCount 帧才会被 再次复位，这就是多帧并行的全部意义。 命令列表对象不属于本类：同一条列表可以每帧重复使用（BeginFrame 会 Reset 它）， 也可以每帧换一条，只要它们共用这里的分配器轮转即可。
#### `D3D12FrameRing::D3D12FrameRing`（方法）

```cpp
D3D12FrameRing() noexcept
```

构造空环。

#### `D3D12FrameRing::~D3D12FrameRing`（方法）

```cpp
~D3D12FrameRing()
```

析构：先等 GPU 跑完所有已提交帧，再释放 fence 与事件。

- 说明：这里主动 WaitAll 而不是交给调用方，是因为漏等会让 fence 与事件在 GPU 仍在使用时被 CloseHandle/Release；代价是析构可能阻塞，但那条路径 本来就意味着调用方没有正确收尾。
#### `D3D12FrameRing::D3D12FrameRing`（方法）

```cpp
D3D12FrameRing(const D3D12FrameRing&)
```

构造 `D3D12FrameRing`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const D3D12FrameRing&`。
#### `D3D12FrameRing::operator`（方法）

```cpp
D3D12FrameRing& operator=(const D3D12FrameRing&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const D3D12FrameRing&`。
- 返回：操作结果。
#### `D3D12FrameRing::Create`（方法）

```cpp
bool Create(ID3D12Device* device, ID3D12CommandQueue* queue, UInt32 frameCount)
```

创建 fence、事件对象与每帧的命令分配器。

- 参数 `device`：设备，非空。
- 参数 `queue`：命令队列（仅校验非空：fence 与队列解耦，Signal 在 EndFrame 里做）。
- 参数 `frameCount`：帧数，通常 2 或 3；0 视为非法。
- 返回：全部对象创建成功返回 true。
- 说明：重复调用会先释放旧资源（内部先 WaitAll）。
#### `D3D12FrameRing::BeginFrame`（方法）

```cpp
bool BeginFrame(ID3D12GraphicsCommandList* list, String& error)
```

开始一帧：等上一轮同槽的 GPU 工作完成，复位分配器并 Reset 命令列表。

- 参数 `list`：要复用的命令列表，非空且当前必须处于关闭状态（刚创建或上一帧已 Close）。
- 参数 `error`：失败时写入原因（等待失败、Reset 失败等）。
- 返回：成功返回 true。
- 说明：这里等待的是"该槽位上一帧提交的 fence 值"，不是全局最新值——这正是 多帧并行的关键：帧 0 只等帧 0 的旧工作，而帧 1 可以同时留在 GPU 上。 命令列表的 PSO 被重置为 nullptr，调用方需要在录制时重新 SetPipelineState。
#### `D3D12FrameRing::EndFrame`（方法）

```cpp
void EndFrame(ID3D12CommandQueue* queue)
```

结束一帧：把当前帧的 fence 值排进队列，并前进到下一槽位。

- 参数 `queue`：命令队列，非空。
- 说明：必须在调用方执行 ExecuteCommandLists **之后**调用，否则 fence 记录的 是"提交之前"的位置，下一轮 BeginFrame 会在 GPU 仍在读该分配器时复位它。 Signal 失败只可能来自设备丢失，这里无返回值可报告，下一个等待点会失败。
#### `D3D12FrameRing::WaitAll`（方法）

```cpp
void WaitAll()
```

阻塞等待所有已提交的帧完成。

- 说明：析构、Create、重置前都会调用；空闲状态下是纯比较，不触碰事件对象。
#### `D3D12FrameRing::CurrentFrameIndex`（方法）

```cpp
UInt32 CurrentFrameIndex() const noexcept
```

当前帧槽位。

- 返回：[0, FrameCount()) 的下标。
#### `D3D12FrameRing::FrameCount`（方法）

```cpp
UInt32 FrameCount() const noexcept
```

帧数。

- 返回：Create 时传入的 frameCount；未创建时为 0。
#### `D3D12FrameRing::CompletedFenceValue`（方法）

```cpp
UInt64 CompletedFenceValue() const noexcept
```

GPU 已完成到的 fence 值。

- 返回：GetCompletedValue 结果；未创建时为 0。
#### `D3D12FrameRing::Reset`（方法）

```cpp
void Reset() noexcept
```

释放全部资源（不等待）。

- 说明：直接释放是安全的（D3D12 允许在使用中 Release 对象，驱动自己保活）， 但下一帧的分配器复位会失败，因此正常路径请先 `WaitAll`； 析构函数已经替调用方做过这件事。
#### `D3D12TimestampQuery`（类型）

```cpp
class D3D12TimestampQuery final {
```

时间戳查询：按槽位记录 GPU 时钟，按 (2k, 2k+1) 配对换算成毫秒。

- 说明：与 D3D12Backend.h 里的 `D3D12GpuTimer` 不同，这里不隐藏命令列表： 调用方自己往自己的列表里插 `Begin`/`End`， 时间戳因此可以和任意 GPU 工作混排在同一条队列上。 槽位语义：一次 `Begin` 和一次 `End` 各写一个**不同**的 槽位，`Resolve` 把连续的槽位按 (0,1)、(2,3)… 配对成一段区间。 采样槽位总数必须是偶数，否则最后一对无法成段。
#### `D3D12TimestampQuery::D3D12TimestampQuery`（方法）

```cpp
D3D12TimestampQuery() noexcept
```

构造空对象。

#### `D3D12TimestampQuery::~D3D12TimestampQuery`（方法）

```cpp
~D3D12TimestampQuery()
```

析构：释放查询堆、回读缓冲与等待用的事件对象。

#### `D3D12TimestampQuery::D3D12TimestampQuery`（方法）

```cpp
D3D12TimestampQuery(const D3D12TimestampQuery&)
```

构造 `D3D12TimestampQuery`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const D3D12TimestampQuery&`。
#### `D3D12TimestampQuery::operator`（方法）

```cpp
D3D12TimestampQuery& operator=(const D3D12TimestampQuery&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const D3D12TimestampQuery&`。
- 返回：操作结果。
#### `D3D12TimestampQuery::Create`（方法）

```cpp
bool Create(ID3D12Device* device, ID3D12CommandQueue* queue, UInt32 count)
```

创建时间戳查询堆、回读缓冲与内部 fence。

- 参数 `device`：设备，非空。
- 参数 `queue`：命令队列，用于取时间戳频率（GetTimestampFrequency）。
- 参数 `count`：槽位数量，至少 2 且建议为偶数。
- 返回：全部资源创建成功返回 true。
#### `D3D12TimestampQuery::Begin`（方法）

```cpp
void Begin(ID3D12GraphicsCommandList* list, UInt32 index)
```

在列表里给某个槽位打一个起点时间戳。

- 参数 `list`：录制中的命令列表，非空。
- 参数 `index`：槽位序号，必须小于 `Count`。
- 说明：D3D12 只有 EndQuery 一种时间戳写入方式，Begin/End 在这里是对称的两个入口： 谁写哪个槽位由调用方决定，`Resolve` 只按槽位奇的偶配对。
#### `D3D12TimestampQuery::End`（方法）

```cpp
void End(ID3D12GraphicsCommandList* list, UInt32 index)
```

在列表里给某个槽位打一个终点时间戳。

- 参数 `list`：录制中的命令列表，非空。
- 参数 `index`：槽位序号，必须小于 `Count`。
#### `D3D12TimestampQuery::Resolve`（方法）

```cpp
bool Resolve(ID3D12Device* device, ID3D12CommandQueue* queue, ID3D12GraphicsCommandList* list, Collections::List<double>& milliseconds, String& error)
```

解析所有已配对的槽位，得到每段毫秒数。

- 参数 `device`：设备（当前实现只用于参数校验）。
- 参数 `queue`：命令队列，用来执行 resolve 并 Signal fence。
- 参数 `list`：**未关闭**的命令列表；本方法会 ResolveQueryData、Close、提交并等待。
- 参数 `milliseconds`：输出：每段的毫秒数（先清空）。
- 参数 `error`：失败时写入原因。
- 返回：至少解析出一段返回 true。
- 说明：关键副作用有两个，调用方必须知道： 该命令列表在本方法返回时**已经 Close 并被提交**，复用前必须 Reset； 本方法在 CPU 上阻塞，直到队列执行完这条列表——回读缓冲只有那时才能 安全 Map。这是"解析即同步"的取舍：换取调用方不必自己管 fence。
#### `D3D12TimestampQuery::Count`（方法）

```cpp
UInt32 Count() const noexcept
```

槽位数量。

- 返回：Create 时传入的 count。
#### `D3D12TimestampQuery::Reset`（方法）

```cpp
void Reset() noexcept
```

释放全部资源并清空记录（不等待；正常路径请先 Resolve 完成）。

#### `D3D12OcclusionQuery`（类型）

```cpp
class D3D12OcclusionQuery final {
```

遮挡查询：判断一段绘制是否产生了可见像素。

- 说明：与时间戳不同，遮挡查询有明确的 BeginQuery/EndQuery 配对，槽位可以乱序使用； `Resolve` 返回每个槽位的样本数（0 表示被完全遮挡）。 查询必须记录在 DIRECT 类型的列表上（COPY/COMPUTE 队列不支持遮挡查询）。
#### `D3D12OcclusionQuery::D3D12OcclusionQuery`（方法）

```cpp
D3D12OcclusionQuery() noexcept
```

构造空对象。

#### `D3D12OcclusionQuery::~D3D12OcclusionQuery`（方法）

```cpp
~D3D12OcclusionQuery()
```

析构：释放查询堆、回读缓冲与等待用的事件对象。

#### `D3D12OcclusionQuery::D3D12OcclusionQuery`（方法）

```cpp
D3D12OcclusionQuery(const D3D12OcclusionQuery&)
```

构造 `D3D12OcclusionQuery`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const D3D12OcclusionQuery&`。
#### `D3D12OcclusionQuery::operator`（方法）

```cpp
D3D12OcclusionQuery& operator=(const D3D12OcclusionQuery&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const D3D12OcclusionQuery&`。
- 返回：操作结果。
#### `D3D12OcclusionQuery::Create`（方法）

```cpp
bool Create(ID3D12Device* device, UInt32 count)
```

创建遮挡查询堆、回读缓冲与内部 fence。

- 参数 `device`：设备，非空。
- 参数 `count`：槽位数量，至少 1。
- 返回：全部资源创建成功返回 true。
#### `D3D12OcclusionQuery::Begin`（方法）

```cpp
void Begin(ID3D12GraphicsCommandList* list, UInt32 index)
```

开始一个槽位的遮挡统计。

- 参数 `list`：录制中的命令列表，非空。
- 参数 `index`：槽位序号，必须小于 `Count`。
- 说明：同一个槽位在 Begin 与 End 之间不能再 Begin；不得跨命令列表配对。
#### `D3D12OcclusionQuery::End`（方法）

```cpp
void End(ID3D12GraphicsCommandList* list, UInt32 index)
```

结束一个槽位的遮挡统计。

- 参数 `list`：录制中的命令列表，非空。
- 参数 `index`：槽位序号，必须小于 `Count`。
#### `D3D12OcclusionQuery::Resolve`（方法）

```cpp
bool Resolve(ID3D12Device* device, ID3D12CommandQueue* queue, ID3D12GraphicsCommandList* list, Collections::List<UInt64>& samples, String& error)
```

解析所有槽位的遮挡样本。

- 参数 `device`：设备（当前实现只用于参数校验）。
- 参数 `queue`：命令队列，用来执行 resolve 并 Signal fence。
- 参数 `list`：**未关闭**的命令列表；本方法会 ResolveQueryData、Close、提交并等待。
- 参数 `samples`：输出：每个槽位的可见样本数（先清空）。
- 参数 `error`：失败时写入原因。
- 返回：解析成功返回 true。
- 说明：与时间戳版本相同的两条副作用：返回时该列表已被 Close 并提交； 本方法阻塞到 GPU 执行完，回读缓冲此后才可安全 Map。
#### `D3D12OcclusionQuery::Count`（方法）

```cpp
UInt32 Count() const noexcept
```

槽位数量。

- 返回：Create 时传入的 count。
#### `D3D12OcclusionQuery::Reset`（方法）

```cpp
void Reset() noexcept
```

释放全部资源（不等待；正常路径请先 Resolve 完成）。

#### `D3D12DebugMarkers`（类型）

```cpp
class D3D12DebugMarkers final {
```

调试标记与调试层消息（RenderDoc / PIX / GPU 验证层用）。

- 说明：BeginEvent/EndEvent/SetMarker 在 D3D12 里不是所有 SDK 版本都挂在同一个接口上： Windows 10 SDK 14393（含 ID3D12GraphicsCommandList1）把这三个方法 定义在 `ID3D12GraphicsCommandList1` 上； 较新的 SDK 把它们上移到了基接口 `ID3D12GraphicsCommandList`。 因此这里统一按"QueryInterface 到 ID3D12GraphicsCommandList1 再调用"的方式写： 两代 SDK 都成立（新 SDK 上该方法由基类继承）。用 `__ID3D12GraphicsCommandList1_INTERFACE_DEFINED__` 做编译期探测， 不存在的 SDK 上退化为空实现，保证同一个头文件在旧 SDK 下也能编译通过。 代价：每次标记都会做一次 QueryInterface（原子自增），因此只适合调试构建。 发布构建里这些调用会被 PIX 运行时的空实现吞掉，但 QI 的成本仍在， 建议在 Release 里用宏整体包掉。
#### `D3D12DebugMarkers::Begin`（方法）

```cpp
static void Begin(ID3D12GraphicsCommandList* list, const char* label)
```

开启一个标记区间。

- 参数 `list`：命令列表，非空。
- 参数 `label`：ASCII 标签（含结尾 NUL 一起提交），非空。
#### `D3D12DebugMarkers::End`（方法）

```cpp
static void End(ID3D12GraphicsCommandList* list)
```

关闭最近一个标记区间。

- 参数 `list`：命令列表，非空。
#### `D3D12DebugMarkers::SetMarker`（方法）

```cpp
static void SetMarker(ID3D12GraphicsCommandList* list, const char* label)
```

插入一个瞬时标记（不构成区间）。

- 参数 `list`：命令列表，非空。
- 参数 `label`：ASCII 标签，非空。
#### `D3D12DebugMarkers::EnableDebugLayerMessages`（方法）

```cpp
static bool EnableDebugLayerMessages(ID3D12Device* device, String& firstMessage)
```

开启调试层并读取第一条已存储的调试消息。

- 参数 `device`：设备，必须是以 `D3D12_CREATE_DEVICE_FLAG` 的 DEBUG 方式创建的。
- 参数 `firstMessage`：输出：首条消息的严重级别 + 描述；没有消息时写入空串。
- 返回：拿到 `ID3D12InfoQueue` 并成功读到消息返回 true。
- 说明：D3D12 没有进程级消息队列：`ID3D12InfoQueue` 只能从设备 QueryInterface 得到， 因此真正能取消息的是这个带 device 的重载。本方法**不清空**队列， 调用方读完可以自己 `ClearStoredMessages`，否则同一条消息会被反复读到。
#### `D3D12DebugMarkers::EnableDebugLayerMessages`（方法）

```cpp
static bool EnableDebugLayerMessages(String& firstMessage)
```

校验并开启调试层（不读取消息）。

- 参数 `firstMessage`：输出：失败原因或"调试层已开启"的说明。
- 返回：系统提供 `ID3D12Debug` 且已调用 EnableDebugLayer 返回 true。
- 说明：调试层必须在创建设备**之前**开启，否则设备不会带 InfoQueue。 本重载无法读取消息（没有设备句柄），要取消息请用带 device 的版本。
#### `D3D12UploadBuffer`（类型）

```cpp
class D3D12UploadBuffer final {
```

UPLOAD 堆上的常驻映射缓冲（CPU 写、GPU 读）。

- 说明：创建时 Map 一次并保持映射到析构，因此 `Write` 只是 memcpy， 没有 Map/Unmap 开销——这是上传缓冲唯一合理的用法（UPLOAD 堆本来就允许长期映射）。 同步约定：`Write` 写进去的内容对 GPU 可见的时机是"包含后续 拷贝命令的那条命令列表被执行时"。因此同一块内存在一帧里被写两次、 而两次写入各自的拷贝命令都在同一帧排队时，第二次写入会**提前**覆盖第一次 的数据（CPU 写不受 GPU 执行顺序约束）。需要连续覆盖同一块内存时， 请按帧轮转多块上传缓冲，或者等对应 fence 完成后再写。
#### `D3D12UploadBuffer::D3D12UploadBuffer`（方法）

```cpp
D3D12UploadBuffer() noexcept
```

构造空对象。

#### `D3D12UploadBuffer::~D3D12UploadBuffer`（方法）

```cpp
~D3D12UploadBuffer()
```

析构：解除映射并释放资源。

#### `D3D12UploadBuffer::D3D12UploadBuffer`（方法）

```cpp
D3D12UploadBuffer(const D3D12UploadBuffer&)
```

构造 `D3D12UploadBuffer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const D3D12UploadBuffer&`。
#### `D3D12UploadBuffer::operator`（方法）

```cpp
D3D12UploadBuffer& operator=(const D3D12UploadBuffer&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const D3D12UploadBuffer&`。
- 返回：操作结果。
#### `D3D12UploadBuffer::Create`（方法）

```cpp
bool Create(ID3D12Device* device, UInt64 byteSize)
```

创建 UPLOAD 堆缓冲并建立常驻映射。

- 参数 `device`：设备，非空。
- 参数 `byteSize`：字节数，至少 1。
- 返回：创建并 Map 成功返回 true。
#### `D3D12UploadBuffer::Write`（方法）

```cpp
bool Write(const void* data, UInt64 byteSize, UInt64 offset, D3D12_GPU_VIRTUAL_ADDRESS& gpuAddress)
```

把数据 memcpy 到映射内存并给出对应的 GPU 地址。

- 参数 `data`：源数据，非空。
- 参数 `byteSize`：字节数。
- 参数 `offset`：缓冲内偏移（不要求 256 对齐，只有作为拷贝目标/源时才对偏移有约束）。
- 参数 `gpuAddress`：输出：`GetGPUVirtualAddress() + offset`。
- 返回：范围合法且已映射返回 true。
#### `D3D12UploadBuffer::CopyToBuffer`（方法）

```cpp
bool CopyToBuffer(ID3D12GraphicsCommandList* list, ID3D12Resource* destination, UInt64 byteSize, UInt64 destinationOffset = 0)
```

把缓冲起始处的一段数据拷贝到目标资源。

- 参数 `list`：录制中的命令列表，非空。
- 参数 `destination`：目标资源，必须处于 COPY_DEST 状态（转换由调用方负责）。
- 参数 `byteSize`：字节数，不能超过缓冲容量。
- 参数 `destinationOffset`：目标资源内偏移；D3D12 要求它是 512 的倍数。
- 返回：参数合法返回 true（命令只是被录制，GPU 尚未执行）。
- 说明：源偏移固定为 0：需要拷贝子区间时，用 `Write` 的 offset 把数据 摆到缓冲起始处，或自行改用 CopyBufferRegion。
#### `D3D12UploadBuffer::Raw`（方法）

```cpp
ID3D12Resource* Raw() const noexcept
```

底层资源。

- 返回：资源指针；未创建时为空。
#### `D3D12UploadBuffer::Reset`（方法）

```cpp
void Reset() noexcept
```

解除映射并释放资源。

- 说明：不等待 GPU：资源被 Release 时驱动会负责保活到 GPU 用完为止， 但此后 `Write` 与 `CopyToBuffer` 都会失败。
#### `D3D12ReadbackBuffer`（类型）

```cpp
class D3D12ReadbackBuffer final {
```

READBACK 堆缓冲（GPU 写、CPU 读）。

- 说明：与上传缓冲相反，这里不做常驻映射：`Read` 每次都 Map/Unmap， 因为 READBACK 堆在 GPU 执行完之前读到的可能是旧数据，把"什么时候可以读" 显式压在调用方身上（先等 fence，再 Read）比藏一个常驻指针更安全。
#### `D3D12ReadbackBuffer::D3D12ReadbackBuffer`（方法）

```cpp
D3D12ReadbackBuffer() noexcept
```

构造空对象。

#### `D3D12ReadbackBuffer::~D3D12ReadbackBuffer`（方法）

```cpp
~D3D12ReadbackBuffer()
```

析构：释放资源。

#### `D3D12ReadbackBuffer::D3D12ReadbackBuffer`（方法）

```cpp
D3D12ReadbackBuffer(const D3D12ReadbackBuffer&)
```

构造 `D3D12ReadbackBuffer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const D3D12ReadbackBuffer&`。
#### `D3D12ReadbackBuffer::operator`（方法）

```cpp
D3D12ReadbackBuffer& operator=(const D3D12ReadbackBuffer&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const D3D12ReadbackBuffer&`。
- 返回：操作结果。
#### `D3D12ReadbackBuffer::Create`（方法）

```cpp
bool Create(ID3D12Device* device, UInt64 byteSize)
```

创建 READBACK 堆缓冲。

- 参数 `device`：设备，非空。
- 参数 `byteSize`：字节数，至少 1。
- 返回：创建成功返回 true。
#### `D3D12ReadbackBuffer::CopyFromBuffer`（方法）

```cpp
bool CopyFromBuffer(ID3D12GraphicsCommandList* list, ID3D12Resource* source, UInt64 byteSize, UInt64 sourceOffset = 0)
```

录制一条从源资源到本缓冲的拷贝。

- 参数 `list`：录制中的命令列表，非空。
- 参数 `source`：源资源，必须处于 COPY_SOURCE 状态。
- 参数 `byteSize`：字节数，不能超过本缓冲容量。
- 参数 `sourceOffset`：源资源内偏移；D3D12 要求它是 512 的倍数。
- 返回：参数合法返回 true（命令只是被录制，GPU 尚未执行）。
#### `D3D12ReadbackBuffer::Read`（方法）

```cpp
bool Read(void* destination, UInt64 byteSize, UInt64 offset = 0) const
```

阻塞读取（内部 Map/Unmap 一次）。

- 参数 `destination`：目标内存，非空。
- 参数 `byteSize`：字节数。
- 参数 `offset`：本缓冲内偏移。
- 返回：范围合法且 Map 成功返回 true。
- 说明：调用前必须确认 GPU 已经执行完包含 `CopyFromBuffer` 的命令列表 （fence 已 Signal 且 CPU 已等到）。READBACK 堆没有"自动同步"： 提前读只会拿到未定义内容，调试层通常也不会报错。
#### `D3D12ReadbackBuffer::Raw`（方法）

```cpp
ID3D12Resource* Raw() const noexcept
```

底层资源。

- 返回：资源指针；未创建时为空。
#### `D3D12ReadbackBuffer::Reset`（方法）

```cpp
void Reset() noexcept
```

释放资源。

#### `D3D12ResourceStateTracker`（类型）

```cpp
class D3D12ResourceStateTracker final {
```

记录每个资源当前所处的状态，把重复转换吃掉。

- 说明：存储用 `Collections::List` 线性查找而不是哈希表：跟踪的资源数量在 一个渲染器里通常是个位数到几十个（每帧真正需要跨状态复用的就那些）， 线性比较的常数比一次哈希计算还小，也省掉指针作键时"资源被销毁但表里还在" 的清理负担——那类悬垂键恰恰是哈希表方案最难查的问题。 不变量：表里存的永远是"最后一次成功登记/转换之后的状态"。 因此 `Require` 命中同状态时什么都不做， `Require` 命中不同状态时下发一条转换并立刻更新记录。
#### `D3D12ResourceStateTracker::Track`（方法）

```cpp
void Track(ID3D12Resource* resource, D3D12_RESOURCE_STATES initialState)
```

登记资源的初始状态。

- 参数 `resource`：资源，非空。
- 参数 `initialState`：资源创建时（或当前）真实所处的状态。
- 说明：重复登记会覆盖旧记录——这是"资源被重新创建/重置"后的更新入口。
#### `D3D12ResourceStateTracker::Require`（方法）

```cpp
void Require(ID3D12Resource* resource, D3D12_RESOURCE_STATES state, D3D12BarrierBatch& batch)
```

确保资源处于目标状态，必要时把转换塞进批次。

- 参数 `resource`：资源，非空。
- 参数 `state`：目标状态。
- 参数 `batch`：屏障批次；只有真正需要转换时才会被写入。
- 说明：未登记过的资源按 `COMMON` 起点处理。这对缓冲总是正确（缓冲的 COMMON 就是可读写），对纹理则可能不对——纹理创建在 COPY_DEST 后 不经过显式转换直接当 COMMON 用，调试层会报"状态不匹配"。 因此纹理请在创建后立刻 `Track` 真实初态。
#### `D3D12ResourceStateTracker::StateOf`（方法）

```cpp
D3D12_RESOURCE_STATES StateOf(ID3D12Resource* resource) const noexcept
```

查询资源记录的当前状态。

- 参数 `resource`：资源，可为空。
- 返回：记录的状态；未登记或传空时返回 `COMMON`。
#### `D3D12ResourceStateTracker::Forget`（方法）

```cpp
void Forget(ID3D12Resource* resource) noexcept
```

删除一条记录。

- 参数 `resource`：资源，可为空。
- 说明：资源被销毁前调用，避免之后指针被复用造成误判。与末尾元素交换后弹出，O(1)。
#### `D3D12ResourceStateTracker::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有记录。

## ASL/Graphics/Direct3D12/D3D12Backend.h

#### `ComPtr`（别名）

```cpp
using ComPtr = ASL::Graphics::Com::ComPtr<T>
```

COM 智能指针（共用实现见 `Graphics/Com/ComPtr.h`）。

- 类型参数 `T`：COM 接口类型。
#### `ToD3D12Comparison`（方法）

```cpp
inline D3D12_COMPARISON_FUNC ToD3D12Comparison(CompareFunction function) noexcept
```

把中性比较函数映射为 D3D12 枚举。

- 参数 `function`：中性比较函数，取值见 `CompareFunction`。
- 返回：对应的 D3D12_COMPARISON_FUNC；未知取值退化为 LESS_EQUAL。
- 说明：D3D12_COMPARISON_FUNC 没有 0 值（NEVER 是 1），零初始化的描述结构会留下非法枚举， 因此这里必须给出确定映射，而不是依赖结构体默认值。
#### `ToD3D12TopologyType`（方法）

```cpp
inline D3D12_PRIMITIVE_TOPOLOGY_TYPE ToD3D12TopologyType(Topology topology) noexcept
```

把中性拓扑映射为 PSO 需要的拓扑类型。

- 参数 `topology`：中性拓扑。
- 返回：D3D12_PRIMITIVE_TOPOLOGY_TYPE；未知取值退化为 TRIANGLE。
- 说明：PSO 只描述"图元类型"，是否带 strip 由命令列表的 IASetPrimitiveTopology 决定， 所以 strip 与对应的 list 归到同一类型。
#### `ToDxgi`（方法）

```cpp
inline DXGI_FORMAT ToDxgi(Format format) noexcept
```

像素格式 → DXGI（与 D3D11 后端同表）。

- 参数 `format`：中性格式。
- 返回：DXGI_FORMAT。
#### `MakeBufferDesc`（方法）

```cpp
inline D3D12_RESOURCE_DESC MakeBufferDesc(UINT64 sizeInBytes) noexcept
```

构造 D3D12 缓冲资源描述（无 d3dx12.h，手写）。

- 参数 `sizeInBytes`：缓冲字节数。
- 返回：资源描述。
#### `ToNativeTopology`（方法）

```cpp
inline D3D_PRIMITIVE_TOPOLOGY ToNativeTopology(Topology topology) noexcept
```

拓扑 → D3D_PRIMITIVE_TOPOLOGY。

- 参数 `topology`：中性拓扑。
- 返回：原生拓扑。
#### `ToNativeCompare`（方法）

```cpp
inline D3D12_COMPARISON_FUNC ToNativeCompare(CompareFunction function) noexcept
```

比较函数 → D3D12_COMPARISON_FUNC。

- 参数 `function`：中性比较。
- 返回：原生比较。
#### `ASL::Graphics::Com::ThrowIfFailed`（别名）

```cpp
using ASL::Graphics::Com::ThrowIfFailed
```

HRESULT 检查（实现在 Graphics/Com/ComPtr.h）。

#### `CreateRootSignatureBlob`（方法）

```cpp
inline ComPtr<ID3DBlob> CreateRootSignatureBlob(ID3D12Device* device)
```

根签名描述（静态布局：CBV 表 / SRV 表 / 采样器表）。

- 返回：序列化后的根签名 blob（调用方释放）。
#### `CreateComputeRootSignatureBlob`（方法）

```cpp
inline ComPtr<ID3DBlob> CreateComputeRootSignatureBlob(ID3D12Device* device)
```

构造计算根签名 blob：SRV（t0）+ UAV（u0）两个根描述符参数。

- 参数 `device`：设备。
- 返回：序列化后的根签名。
#### `D3D12GpuTimer`（方法）

```cpp
explicit D3D12GpuTimer(D3D12Device& owner)
```

构造并创建查询堆、命令列表与回读缓冲。

- 参数 `owner`：所属设备。
#### `IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否创建成功。

- 返回：全部资源就绪返回 true。
#### `Begin`（方法）

```cpp
void Begin() override
```

记录起点。

#### `End`（方法）

```cpp
void End() override
```

记录终点并解析结果。

#### `TryGetElapsedNanoseconds`（方法）

```cpp
bool TryGetElapsedNanoseconds(UInt64& nanoseconds) override
```

取区间耗时（纳秒）。

- 参数 `nanoseconds`：输出。
- 返回：结果已解析返回 true。
#### `Record`（方法）

```cpp
bool Record(UInt32 index, bool resolve)
```

把一条时间戳（可选地把两条一起 resolve）录进队列。

- 参数 `index`：查询槽（0 = 起点，1 = 终点）。
- 参数 `resolve`：是否顺带 resolve 到回读缓冲。
- 返回：成功返回 true。
#### `owner`（字段）

```cpp
D3D12Device* owner = nullptr
```

字段 `owner`：保存所属类型的状态。

#### `heap`（字段）

```cpp
ComPtr<ID3D12QueryHeap> heap
```

字段 `heap`：保存所属类型的状态。

#### `allocator`（字段）

```cpp
ComPtr<ID3D12CommandAllocator> allocator
```

字段 `allocator`：保存所属类型的状态。

#### `list`（字段）

```cpp
ComPtr<ID3D12GraphicsCommandList> list
```

字段 `list`：保存所属类型的状态。

#### `readback`（字段）

```cpp
ComPtr<ID3D12Resource> readback
```

字段 `readback`：保存所属类型的状态。

#### `frequency`（字段）

```cpp
UInt64 frequency
```

字段 `frequency`：保存所属类型的状态。

#### `elapsedNanoseconds`（字段）

```cpp
UInt64 elapsedNanoseconds
```

字段 `elapsedNanoseconds`：保存所属类型的状态。

#### `resolved`（字段）

```cpp
bool resolved = false
```

字段 `resolved`：保存所属类型的状态。

#### `D3D12Device`（类型）

```cpp
class D3D12Device final : public IGraphicsDevice {
```

D3D12 设备实现。

#### `D3D12Device::D3D12Device`（方法）

```cpp
D3D12Device(ComPtr<ID3D12Device> device, const String& adapterName, bool software) : device(device)
```

提供 `D3D12Device` 相关的功能；具体语义见实现。

- 参数 `device`：原生设备。
- 参数 `adapterName`：适配器名。
- 参数 `software`：是否软件光栅器。
#### `D3D12Device::~D3D12Device`（方法）

```cpp
~D3D12Device() override
```

析构。

#### `D3D12Device::Info`（方法）

```cpp
const AdapterInfo& Info() const noexcept override
```

适配器信息。

- 返回：信息引用。
#### `D3D12Device::BackendName`（方法）

```cpp
const char* BackendName() const noexcept override
```

后端名。

- 返回：静态字符串。
#### `D3D12Device::Raw`（方法）

```cpp
ID3D12Device* Raw() const noexcept
```

原生设备。

- 返回：ID3D12Device 指针。
#### `D3D12Device::RootSignature`（方法）

```cpp
ID3D12RootSignature* RootSignature() const noexcept
```

根签名。

- 返回：根签名。
#### `D3D12Device::Queue`（方法）

```cpp
ID3D12CommandQueue* Queue() const noexcept
```

命令队列。

- 返回：命令队列。
#### `D3D12Device::ResourceHeap`（方法）

```cpp
ID3D12DescriptorHeap* ResourceHeap() const noexcept
```

SRV/CBV/UAV 描述符堆。

- 返回：堆。
#### `D3D12Device::RtvHeap`（方法）

```cpp
ID3D12DescriptorHeap* RtvHeap() const noexcept
```

RTV 描述符堆。

- 返回：堆。
#### `D3D12Device::DsvHeap`（方法）

```cpp
ID3D12DescriptorHeap* DsvHeap() const noexcept
```

DSV 描述符堆。

- 返回：堆。
#### `D3D12Device::RtvSize`（方法）

```cpp
UINT RtvSize() const noexcept
```

RTV 描述符步长。

- 返回：步长。
#### `D3D12Device::DsvSize`（方法）

```cpp
UINT DsvSize() const noexcept
```

DSV 描述符步长。

- 返回：步长。
#### `D3D12Device::AllocateRtv`（方法）

```cpp
UINT AllocateRtv() noexcept
```

分配一个 RTV 描述符下标。

- 返回：下标。
#### `D3D12Device::AllocateDsv`（方法）

```cpp
UINT AllocateDsv() noexcept
```

分配一个 DSV 描述符下标。

- 返回：下标。
#### `D3D12Device::ShaderVisibleCpu`（方法）

```cpp
D3D12_CPU_DESCRIPTOR_HANDLE ShaderVisibleCpu(UInt32 slot)
```

着色器可见堆 CPU 句柄（CBV 段，b[slot]）。

- 参数 `slot`：槽位 0..7。
- 返回：CPU 句柄。
#### `D3D12Device::ShaderVisibleSrvCpu`（方法）

```cpp
D3D12_CPU_DESCRIPTOR_HANDLE ShaderVisibleSrvCpu(UInt32 slot)
```

着色器可见堆 SRV 段 CPU 句柄（t[slot]，偏移 8 起）。

- 参数 `slot`：槽位 0..7。
- 返回：CPU 句柄。
#### `D3D12Device::ShaderVisibleGpu`（方法）

```cpp
D3D12_GPU_DESCRIPTOR_HANDLE ShaderVisibleGpu(UInt32 slot)
```

着色器可见堆 GPU 句柄。

- 参数 `slot`：绝对槽位。
- 返回：GPU 句柄。
#### `D3D12Device::SamplerCpu`（方法）

```cpp
D3D12_CPU_DESCRIPTOR_HANDLE SamplerCpu(UInt32 slot)
```

着色器可见采样器堆 CPU 句柄（s[slot]）。

- 参数 `slot`：槽位 0..15。
- 返回：CPU 句柄。
#### `D3D12Device::SamplerGpuBase`（方法）

```cpp
D3D12_GPU_DESCRIPTOR_HANDLE SamplerGpuBase()
```

着色器可见采样器堆 GPU 句柄（表基址）。

- 返回：GPU 句柄。
#### `D3D12Device::ShaderVisibleSamplerHeap`（方法）

```cpp
ID3D12DescriptorHeap* ShaderVisibleSamplerHeap() const noexcept
```

着色器可见采样器堆（命令列表 SetDescriptorHeaps 用）。

- 返回：ID3D12DescriptorHeap。
#### `D3D12Device::AllocateShaderVisibleSrv`（方法）

```cpp
UINT AllocateShaderVisibleSrv() noexcept
```

分配一个着色器可见 SRV 槽。

- 返回：绝对槽位。
#### `D3D12Device::ShaderVisibleHeap`（方法）

```cpp
ID3D12DescriptorHeap* ShaderVisibleHeap() const noexcept
```

着色器可见堆（命令列表 SetDescriptorHeaps 用）。

- 返回：ID3D12DescriptorHeap。
#### `D3D12Device::ComputeRootSignature`（方法）

```cpp
ID3D12RootSignature* ComputeRootSignature() const noexcept
```

计算根签名（计算管线 SetComputeRootSignature 用）。

- 返回：ID3D12RootSignature。
#### `D3D12Device::ComputeVisibleUavHeap`（方法）

```cpp
ID3D12DescriptorHeap* ComputeVisibleUavHeap() const noexcept
```

计算可见 UAV 堆（Dispatch SetDescriptorHeaps 用）。

- 返回：ID3D12DescriptorHeap。
#### `D3D12Device::ComputeVisibleUavGpu`（方法）

```cpp
D3D12_GPU_DESCRIPTOR_HANDLE ComputeVisibleUavGpu()
```

计算可见 UAV 表的 GPU 句柄（资源堆槽 16 起）。

- 返回：GPU 句柄。
#### `D3D12Device::SupportsFeature`（方法）

```cpp
bool SupportsFeature(Feature feature) const noexcept override
```

查询后端能力。

- 参数 `feature`：能力项。
- 返回：D3D12 已实现的能力。
#### `D3D12Device::ResolveTexture`（方法）

```cpp
bool ResolveTexture(ITexture* destination, ITexture* source) override
```

解析多重采样目标到单采样目标（类外实现，需要 D3D12Texture 完整定义）。

- 参数 `destination`：目标（单采样）。
- 参数 `source`：源（多重采样）。
- 返回：成功返回 true。
#### `D3D12Device::CreateGpuTimer`（方法）

```cpp
Ref<IGpuTimer> CreateGpuTimer() override
```

创建 GPU 计时器。

- 返回：计时器；资源创建失败时为空。
#### `D3D12Device::WaitForIdle`（方法）

```cpp
void WaitForIdle() override
```

函数 `WaitForIdle`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D12Device::UploadTexture`（方法）

```cpp
void UploadTexture(ID3D12Resource* texture, const TextureDesc& desc, const void* initialData, D3D12_RESOURCE_STATES stateBefore, D3D12_RESOURCE_STATES stateAfter)
```

把数据经 upload 堆复制进默认堆纹理，并落到目标状态。

- 参数 `texture`：目标纹理。
- 参数 `desc`：纹理描述。
- 参数 `initialData`：像素。
- 参数 `stateBefore`：上传前状态。
- 参数 `stateAfter`：上传后状态。
#### `D3D12Device::UploadBuffer`（方法）

```cpp
void UploadBuffer(ID3D12Resource* buffer, const void* data, SizeType size)
```

静态缓冲初始化上传。

- 参数 `buffer`：目标缓冲。
- 参数 `data`：数据。
- 参数 `size`：字节数。
#### `D3D12Device::GetRtvFor`（方法）

```cpp
D3D12_CPU_DESCRIPTOR_HANDLE GetRtvFor(ID3D12Resource* texture)
```

惰性创建/复用 RTV。

- 参数 `texture`：纹理。
- 返回：CPU 描述符句柄。
#### `D3D12Device::GetDsvFor`（方法）

```cpp
D3D12_CPU_DESCRIPTOR_HANDLE GetDsvFor(ID3D12Resource* texture)
```

惰性创建/复用 DSV。

- 参数 `texture`：纹理。
- 返回：CPU 描述符句柄。
#### `D3D12Device::CreateBuffer`（方法）

```cpp
Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData) override
```

函数 `CreateBuffer`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 参数 `initialData`：输入参数 `initialData`。
- 返回：操作结果。
#### `D3D12Device::CreateTexture`（方法）

```cpp
Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData) override
```

函数 `CreateTexture`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 参数 `initialData`：输入参数 `initialData`。
- 返回：操作结果。
#### `D3D12Device::CreateShader`（方法）

```cpp
Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode, SizeType size) override
```

函数 `CreateShader`：按参数完成对应操作。

- 参数 `stage`：输入参数 `stage`。
- 参数 `bytecode`：输入参数 `bytecode`。
- 参数 `size`：输入参数 `size`。
- 返回：操作结果。
#### `D3D12Device::CompileShader`（方法）

```cpp
Ref<IShader> CompileShader(ShaderStage stage, const char* source, const char* entryPoint, const char* profile, String* errorText) override
```

函数 `CompileShader`：按参数完成对应操作。

- 参数 `stage`：输入参数 `stage`。
- 参数 `source`：输入参数 `source`。
- 参数 `entryPoint`：输入参数 `entryPoint`。
- 参数 `profile`：输入参数 `profile`。
- 参数 `errorText`：输入参数 `errorText`。
- 返回：操作结果。
#### `D3D12Device::CreatePipeline`（方法）

```cpp
Ref<IPipeline> CreatePipeline(const PipelineDesc& desc) override
```

函数 `CreatePipeline`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 返回：操作结果。
#### `D3D12Device::CreateCommandList`（方法）

```cpp
Ref<ICommandList> CreateCommandList() override
```

函数 `CreateCommandList`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D12Device::CreateSwapChain`（方法）

```cpp
Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height) override
```

函数 `CreateSwapChain`：按参数完成对应操作。

- 参数 `nativeWindow`：输入参数 `nativeWindow`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 返回：操作结果。
#### `D3D12Device::ReadTexture`（方法）

```cpp
bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override
```

函数 `ReadTexture`：按参数完成对应操作。

- 参数 `texture`：输入参数 `texture`。
- 参数 `pixels`：输入参数 `pixels`。
- 返回：操作结果。
#### `D3D12Device::CreatePipelineState`（方法）

```cpp
ComPtr<ID3D12PipelineState> CreatePipelineState( const PipelineDesc& keyDesc, const Collections::List<Byte>& vertexBytecode, const Collections::List<Byte>& pixelBytecode, DXGI_FORMAT rtvFormat, DXGI_FORMAT dsvFormat, UINT sampleCount)
```

创建 PSO（带 RTV/DSV 格式键）。

- 参数 `keyDesc`：管线描述。
- 参数 `vertexBytecode`：顶点字节码。
- 参数 `pixelBytecode`：像素字节码。
- 参数 `rtvFormat`：RTV 格式。
- 参数 `dsvFormat`：DSV 格式。
- 返回：PSO。
#### `D3D12Device::D3D12GpuTimer`（字段）

```cpp
friend class D3D12GpuTimer
```

GPU 计时器需要直接往队列排时间戳。

#### `D3D12Device::device`（字段）

```cpp
ComPtr<ID3D12Device> device
```

保存 `device` 的状态；类型与取值范围见声明。

#### `D3D12Device::device4`（字段）

```cpp
ComPtr<ID3D12Device4> device4
```

保存 `device4` 的状态；类型与取值范围见声明。

#### `D3D12Device::queue`（字段）

```cpp
ComPtr<ID3D12CommandQueue> queue
```

保存 `queue` 的状态；类型与取值范围见声明。

#### `D3D12Device::rootSignature`（字段）

```cpp
ComPtr<ID3D12RootSignature> rootSignature
```

保存 `rootSignature` 的状态；类型与取值范围见声明。

#### `D3D12Device::computeRootSignature`（字段）

```cpp
ComPtr<ID3D12RootSignature> computeRootSignature
```

字段 `computeRootSignature`（计算管线用：CBV/SRV/UAV 表）。

#### `D3D12Device::fence`（字段）

```cpp
ComPtr<ID3D12Fence> fence
```

保存 `fence` 的状态；类型与取值范围见声明。

#### `D3D12Device::fenceValue`（字段）

```cpp
UINT64 fenceValue
```

保存 `fenceValue` 的状态；类型与取值范围见声明。

#### `D3D12Device::fenceEvent`（字段）

```cpp
HANDLE fenceEvent = nullptr
```

保存 `fenceEvent` 的状态；类型与取值范围见声明。

#### `D3D12Device::resourceHeap`（字段）

```cpp
ComPtr<ID3D12DescriptorHeap> resourceHeap
```

字段 `resourceHeap`（非着色器可见的持久 SRV/RTV/DSV 源）。

#### `D3D12Device::rtvHeap`（字段）

```cpp
ComPtr<ID3D12DescriptorHeap> rtvHeap
```

保存 `rtvHeap` 的状态；类型与取值范围见声明。

#### `D3D12Device::dsvHeap`（字段）

```cpp
ComPtr<ID3D12DescriptorHeap> dsvHeap
```

保存 `dsvHeap` 的状态；类型与取值范围见声明。

#### `D3D12Device::samplerHeap`（字段）

```cpp
ComPtr<ID3D12DescriptorHeap> samplerHeap
```

保存 `samplerHeap` 的状态；类型与取值范围见声明。

#### `D3D12Device::shaderVisibleHeap`（字段）

```cpp
ComPtr<ID3D12DescriptorHeap> shaderVisibleHeap
```

保存 `shaderVisibleHeap` 的状态；类型与取值范围见声明。

#### `D3D12Device::shaderVisibleSamplerHeap`（字段）

```cpp
ComPtr<ID3D12DescriptorHeap> shaderVisibleSamplerHeap
```

保存 `shaderVisibleSamplerHeap` 的状态；类型与取值范围见声明。

#### `D3D12Device::info`（字段）

```cpp
AdapterInfo info
```

保存 `info` 的状态；类型与取值范围见声明。

#### `D3D12Device::rtvSize`（字段）

```cpp
UINT rtvSize
```

保存 `rtvSize` 的状态；类型与取值范围见声明。

#### `D3D12Device::dsvSize`（字段）

```cpp
UINT dsvSize
```

保存 `dsvSize` 的状态；类型与取值范围见声明。

#### `D3D12Device::rtvAllocated`（字段）

```cpp
UINT rtvAllocated
```

保存 `rtvAllocated` 的状态；类型与取值范围见声明。

#### `D3D12Device::dsvAllocated`（字段）

```cpp
UINT dsvAllocated
```

保存 `dsvAllocated` 的状态；类型与取值范围见声明。

#### `D3D12Device::srvSize`（字段）

```cpp
UINT srvSize
```

保存 `srvSize` 的状态；类型与取值范围见声明。

#### `D3D12Device::samplerSize`（字段）

```cpp
UINT samplerSize
```

保存 `samplerSize` 的状态；类型与取值范围见声明。

#### `D3D12Device::srvAllocated`（字段）

```cpp
UINT srvAllocated
```

保存 `srvAllocated` 的状态；类型与取值范围见声明。

#### `D3D12Device::cbvAllocated`（字段）

```cpp
UINT cbvAllocated
```

保存 `cbvAllocated` 的状态；类型与取值范围见声明。

#### `D3D12Buffer`（类型）

```cpp
class D3D12Buffer final : public IBuffer {
```

D3D12 缓冲。

#### `D3D12Buffer::D3D12Buffer`（方法）

```cpp
D3D12Buffer(const BufferDesc& desc, ComPtr<ID3D12Resource> resource, void* mapped) noexcept : desc(desc) , resource(std::move(resource)) , mappedPointer(mapped)
```

提供 `D3D12Buffer` 相关的功能；具体语义见实现。

- 参数 `desc`：描述。
- 参数 `resource`：原生资源。
- 参数 `mapped`：upload 堆的持久映射（Dynamic 时非空）。
#### `D3D12Buffer::CurrentState`（方法）

```cpp
D3D12_RESOURCE_STATES CurrentState() const noexcept
```

当前资源状态。

- 返回：D3D12 资源状态。
#### `D3D12Buffer::SetCurrentState`（方法）

```cpp
void SetCurrentState(D3D12_RESOURCE_STATES state) noexcept
```

更新状态跟踪。

- 参数 `state`：新状态。
#### `D3D12Buffer::~D3D12Buffer`（方法）

```cpp
~D3D12Buffer() override
```

析构。

#### `D3D12Buffer::Desc`（方法）

```cpp
const BufferDesc& Desc() const noexcept override
```

描述。

- 返回：描述。
#### `D3D12Buffer::Update`（方法）

```cpp
bool Update(const void* data, SizeType size, SizeType offset = 0) override
```

更新内容。

- 参数 `data`：源数据。
- 参数 `size`：字节数。
- 参数 `offset`：偏移。
- 返回：成功返回 true。
#### `D3D12Buffer::Read`（方法）

```cpp
bool Read(void* destination, SizeType size, SizeType offset = 0) override
```

从缓冲读数据（Readback 缓冲的 CPU 映射读取）。

- 参数 `destination`：输出缓冲。
- 参数 `size`：读取字节数。
- 参数 `offset`：读取偏移。
- 返回：成功返回 true。
#### `D3D12Buffer::Raw`（方法）

```cpp
ID3D12Resource* Raw() const noexcept
```

函数 `Raw`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D12Texture`（类型）

```cpp
class D3D12Texture final : public ITexture {
```

D3D12 纹理。

#### `D3D12Texture::D3D12Texture`（方法）

```cpp
D3D12Texture(const TextureDesc& desc, ComPtr<ID3D12Resource> resource) noexcept : desc(desc) , resource(std::move(resource))
```

提供 `D3D12Texture` 相关的功能；具体语义见实现。

- 参数 `desc`：描述。
- 参数 `resource`：原生资源。
#### `D3D12Texture::CurrentState`（方法）

```cpp
D3D12_RESOURCE_STATES CurrentState() const noexcept
```

当前资源状态（屏障跟踪用）。

- 返回：D3D12 资源状态。
#### `D3D12Texture::SetCurrentState`（方法）

```cpp
void SetCurrentState(D3D12_RESOURCE_STATES state) noexcept
```

更新状态跟踪。

- 参数 `state`：新状态。
#### `D3D12Texture::~D3D12Texture`（方法）

```cpp
~D3D12Texture() override
```

析构。

#### `D3D12Texture::Desc`（方法）

```cpp
const TextureDesc& Desc() const noexcept override
```

描述。

- 返回：描述。
#### `D3D12Texture::Raw`（方法）

```cpp
ID3D12Resource* Raw() const noexcept
```

原生资源。

- 返回：ID3D12Resource。
#### `D3D12Texture::GpuSrv`（方法）

```cpp
D3D12_GPU_DESCRIPTOR_HANDLE GpuSrv() const noexcept
```

SRV 描述符（GPU 可见堆内）。

- 返回：GPU 句柄。
#### `D3D12Texture::SetGpuSrv`（方法）

```cpp
void SetGpuSrv(D3D12_GPU_DESCRIPTOR_HANDLE handle) noexcept
```

设置 SRV 描述符。

- 参数 `handle`：GPU 句柄。
#### `D3D12Shader`（类型）

```cpp
class D3D12Shader final : public IShader {
```

D3D12 着色器（字节码）。

#### `D3D12Shader::D3D12Shader`（方法）

```cpp
D3D12Shader(ShaderStage stage, const void* bytecode, SizeType size) : stage(stage)
```

提供 `D3D12Shader` 相关的功能；具体语义见实现。

- 参数 `stage`：阶段。
- 参数 `bytecode`：字节码。
- 参数 `size`：字节数。
#### `D3D12Shader::Stage`（方法）

```cpp
ShaderStage Stage() const noexcept override
```

阶段。

- 返回：阶段。
#### `D3D12Shader::Bytecode`（方法）

```cpp
const Collections::List<Byte>& Bytecode() const noexcept
```

字节码。

- 返回：字节列表。
#### `D3D12Pipeline`（类型）

```cpp
class D3D12Pipeline final : public IPipeline {
```

D3D12 管线（惰性 PSO）。

#### `D3D12Pipeline::D3D12Pipeline`（方法）

```cpp
D3D12Pipeline(const PipelineDesc& desc) noexcept : desc(desc)
```

提供 `D3D12Pipeline` 相关的功能；具体语义见实现。

- 参数 `desc`：描述。
#### `D3D12Pipeline::~D3D12Pipeline`（方法）

```cpp
~D3D12Pipeline() override
```

析构。

#### `D3D12Pipeline::Desc`（方法）

```cpp
const PipelineDesc& Desc() const noexcept override
```

描述。

- 返回：描述。
#### `D3D12Pipeline::Raw`（方法）

```cpp
ID3D12PipelineState* Raw() const noexcept
```

已缓存的 PSO（惰性创建产物）。

- 返回：PSO 指针。
#### `D3D12Pipeline::CacheState`（方法）

```cpp
void CacheState(ComPtr<ID3D12PipelineState> state) noexcept
```

缓存 PSO。

- 参数 `state`：PSO。
#### `D3D12Pipeline::CachedRtvFormat`（方法）

```cpp
DXGI_FORMAT CachedRtvFormat() const noexcept
```

缓存的 RTV 格式（PSO 键的一部分）。

- 返回：格式。
#### `D3D12Pipeline::CachedSampleCount`（方法）

```cpp
UINT CachedSampleCount() const noexcept
```

缓存的采样数（PSO 与 RTV 采样数必须一致）。

- 返回：采样数。
#### `D3D12Pipeline::CachedDsvFormat`（方法）

```cpp
DXGI_FORMAT CachedDsvFormat() const noexcept
```

缓存的 DSV 格式。

- 返回：格式。
#### `D3D12Pipeline::CacheFormats`（方法）

```cpp
void CacheFormats(DXGI_FORMAT rtv, DXGI_FORMAT dsv, UINT samples) noexcept
```

记录缓存键的格式。

- 参数 `rtv`：RTV 格式。
- 参数 `dsv`：DSV 格式。
#### `D3D12Pipeline::TakeVertexBytecode`（方法）

```cpp
Collections::List<Byte> TakeVertexBytecode() const
```

缓存的顶点着色器字节码（PSO 创建需要）。

- 返回：字节码。
#### `D3D12Pipeline::TakePixelBytecode`（方法）

```cpp
Collections::List<Byte> TakePixelBytecode() const
```

缓存的像素着色器字节码。

- 返回：字节码。
#### `D3D12Pipeline::TakeComputeBytecode`（方法）

```cpp
Collections::List<Byte> TakeComputeBytecode() const
```

缓存的计算着色器字节码。

- 返回：字节码。
#### `D3D12Pipeline::IsCompute`（方法）

```cpp
bool IsCompute() const noexcept
```

是否为计算管线（desc.ComputeShader 非空）。

- 返回：计算管线返回 true。
#### `D3D12Pipeline::CacheBytecode`（方法）

```cpp
void CacheBytecode(Collections::List<Byte> vertex, Collections::List<Byte> pixel)
```

缓存着色器字节码（CreatePipeline 时读取）。

- 参数 `vertex`：顶点字节码。
- 参数 `pixel`：像素字节码。
#### `D3D12CommandList`（类型）

```cpp
class D3D12CommandList final : public ICommandList {
```

D3D12 命令列表（录制 + Flush 提交）。

#### `D3D12CommandList::D3D12CommandList`（方法）

```cpp
D3D12CommandList(D3D12Device* device) : device(device)
```

提供 `D3D12CommandList` 相关的功能；具体语义见实现。

- 参数 `device`：设备。
#### `D3D12CommandList::~D3D12CommandList`（方法）

```cpp
~D3D12CommandList() override
```

析构。

#### `D3D12CommandList::BeginRenderPass`（方法）

```cpp
void BeginRenderPass(const RenderPassDesc& desc) override
```

开始渲染通道（OMSetRenderTargets + 清除 + 状态转换）。

- 参数 `desc`：通道描述。
#### `D3D12CommandList::EndRenderPass`（方法）

```cpp
void EndRenderPass() override
```

结束渲染通道（提交并等待）。

#### `D3D12CommandList::SetPipeline`（方法）

```cpp
void SetPipeline(IPipeline* pipeline) override
```

绑定管线（惰性 PSO 创建；计算/图形分支）。

- 参数 `pipeline`：管线对象。
#### `D3D12CommandList::SetViewport`（方法）

```cpp
void SetViewport(const Viewport& viewport) override
```

设置视口。

#### `D3D12CommandList::SetScissor`（方法）

```cpp
void SetScissor(const RectI& rect) override
```

设置裁剪矩形。

#### `D3D12CommandList::SetVertexBuffer`（方法）

```cpp
void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0) override
```

绑定顶点缓冲。

#### `D3D12CommandList::SetIndexBuffer`（方法）

```cpp
void SetIndexBuffer(IBuffer* buffer, IndexFormat format) override
```

绑定索引缓冲。

#### `D3D12CommandList::SetConstantBuffer`（方法）

```cpp
void SetConstantBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
```

绑定常量缓冲（写进着色器可见堆 b[slot]）。

#### `D3D12CommandList::SetTexture`（方法）

```cpp
void SetTexture(ShaderStage stage, UInt32 slot, ITexture* texture) override
```

绑定纹理（SRV 描述符于 t[slot]）。

#### `D3D12CommandList::SetSampler`（方法）

```cpp
void SetSampler(ShaderStage stage, UInt32 slot, const SamplerDesc& sampler) override
```

绑定采样器（写入着色器可见采样器堆的 s[slot]）。

- 参数 `stage`：着色阶段（D3D12 的采样器表对所有阶段可见，此参数被忽略）。
- 参数 `slot`：采样器槽位 0..7。
- 参数 `sampler`：采样器描述。
- 说明：根签名把 s0..s7 声明成描述符表（不是静态采样器），所以这里必须真的写进堆里。 早先该函数是空实现且 BindTables 也没绑定采样器表，采样时等于没有采样器—— 属于 D3D12 未定义行为：像素边缘随机差异，严重时直接移除设备（0x887A0005）。
#### `D3D12CommandList::SetShaderResourceBuffer`（方法）

```cpp
void SetShaderResourceBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
```

把结构化缓冲绑定为 SRV（根描述符方式）。

#### `D3D12CommandList::SetUnorderedAccessBuffer`（方法）

```cpp
void SetUnorderedAccessBuffer(UInt32 slot, IBuffer* buffer) override
```

把缓冲绑定为 UAV（根描述符方式）。

#### `D3D12CommandList::Draw`（方法）

```cpp
void Draw(UInt32 vertexCount, UInt32 firstVertex = 0) override
```

绘制（graphics 根签名描述符表）。

#### `D3D12CommandList::DrawIndexed`（方法）

```cpp
void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0, Int32 baseVertex = 0) override
```

索引绘制。

#### `D3D12CommandList::Dispatch`（方法）

```cpp
void Dispatch(UInt32 x, UInt32 y, UInt32 z) override
```

计算 Dispatch（根描述符方案：SRV/UAV 用 GPU VA）。

- 说明：根签名参数 0 = SRV、参数 1 = UAV（见 CreateComputeRootSignatureBlob）， 两者必须各绑各的槽位；把 UAV 绑到参数 0 会覆盖 SRV 绑定（历史 bug）。 SRV/UAV 缓冲须显式转换到 NON_PIXEL_SHADER_RESOURCE / UNORDERED_ACCESS 状态——缓冲虽可从 COMMON 隐式提升，但显式转换不依赖驱动行为且状态 跟踪可保持一致；Dispatch 后 UAV 转回 COMMON 以便后续 COPY_SOURCE。
#### `D3D12CommandList::CopyBuffer`（方法）

```cpp
void CopyBuffer(IBuffer* destination, IBuffer* source) override
```

整块缓冲拷贝（状态转换 + CopyBufferRegion）。

- 说明：源/目标状态都取自资源状态跟踪，不假设 COMMON—— 例如刚 Dispatch 过的 SRV 缓冲仍在 NON_PIXEL_SHADER_RESOURCE 状态。
#### `D3D12CommandList::CopyTexture`（方法）

```cpp
void CopyTexture(ITexture* destination, ITexture* source) override
```

复制纹理。

#### `D3D12CommandList::Flush`（方法）

```cpp
void Flush() override
```

提交并等待完成。

#### `D3D12CommandList::SetTopology`（方法）

```cpp
void SetTopology(Topology topology) noexcept
```

当前拓扑。

#### `D3D12SwapChain`（类型）

```cpp
class D3D12SwapChain final : public ISwapChain {
```

D3D12 交换链（FLIP_DISCARD）。

#### `D3D12SwapChain::D3D12SwapChain`（方法）

```cpp
D3D12SwapChain(D3D12Device* device, void* nativeWindow, UInt32 width, UInt32 height)
```

提供 `D3D12SwapChain` 相关的功能；具体语义见实现。

- 参数 `device`：所属设备。
- 参数 `nativeWindow`：HWND。
- 参数 `width`：宽。
- 参数 `height`：高。
#### `D3D12SwapChain::~D3D12SwapChain`（方法）

```cpp
~D3D12SwapChain() override
```

析构。

#### `D3D12SwapChain::BackBuffer`（方法）

```cpp
ITexture* BackBuffer() override
```

当前后台缓冲。

- 返回：纹理。
#### `D3D12SwapChain::Present`（方法）

```cpp
void Present(bool vsync = true) override
```

呈现。

- 参数 `vsync`：垂直同步。
#### `D3D12SwapChain::Width`（方法）

```cpp
UInt32 Width() const noexcept override
```

交换链宽度。

#### `D3D12SwapChain::Height`（方法）

```cpp
UInt32 Height() const noexcept override
```

交换链高度。

#### `D3D12SwapChain::Resize`（方法）

```cpp
void Resize(UInt32 width, UInt32 height) override
```

调整交换链大小。

- 参数 `width`：宽。
- 参数 `height`：高。
#### `D3D12SwapChain::Raw`（方法）

```cpp
IDXGISwapChain3* Raw() const noexcept
```

底层交换链。

- 返回：IDXGISwapChain3。
#### `CreateBuffer`（方法）

```cpp
inline Ref<IBuffer> D3D12Device::CreateBuffer(const BufferDesc& desc, const void* initialData)
```

创建缓冲区。

#### `CreateTexture`（方法）

```cpp
inline Ref<ITexture> D3D12Device::CreateTexture(const TextureDesc& desc, const void* initialData)
```

创建纹理。

#### `CreateShader`（方法）

```cpp
inline Ref<IShader> D3D12Device::CreateShader(ShaderStage stage, const void* bytecode, SizeType size)
```

用原始字节码创建着色器。

#### `CompileShader`（方法）

```cpp
inline Ref<IShader> D3D12Device::CompileShader(ShaderStage stage, const char* source, const char* entryPoint, const char* profile, String* errorText)
```

从源码编译着色器（HLSL，d3dcompiler）。

#### `CreatePipeline`（方法）

```cpp
inline Ref<IPipeline> D3D12Device::CreatePipeline(const PipelineDesc& desc)
```

创建管线（字节码缓存，PSO 惰性）。

#### `CreateCommandList`（方法）

```cpp
inline Ref<ICommandList> D3D12Device::CreateCommandList()
```

创建命令列表。

#### `CreateSwapChain`（方法）

```cpp
inline Ref<ISwapChain> D3D12Device::CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height)
```

创建交换链。

#### `ReadTexture`（方法）

```cpp
inline bool D3D12Device::ReadTexture(ITexture* texture, std::vector<UInt8>& pixels)
```

把纹理读回 CPU。

#### `DescribeAdapter`（方法）

```cpp
inline AdapterInfo DescribeAdapter(IDXGIAdapter1* adapter)
```

读取适配器描述。

- 参数 `adapter`：DXGI 适配器。
- 返回：适配器信息。
#### `HrText`（方法）

```cpp
inline String HrText(HRESULT hr)
```

HRESULT → 错误文本。

- 参数 `hr`：HRESULT。
- 返回："0x80070057" 形式文本。
#### `CreateD3D12Device`（方法）

```cpp
inline Ref<IGraphicsDevice> CreateD3D12Device(const DeviceCreateOptions& options, String* errorText = nullptr)
```

创建 Direct3D 12 设备（硬件失败时按配置回退 WARP）。

- 参数 `options`：创建参数。
- 参数 `errorText`：失败原因。
- 返回：设备；失败返回空。
#### `CreatePipelineState`（方法）

```cpp
inline Com::ComPtr<ID3D12PipelineState> D3D12Device::CreatePipelineState( const PipelineDesc& keyDesc, const Collections::List<Byte>& vertexBytecode, const Collections::List<Byte>& pixelBytecode, DXGI_FORMAT rtvFormat, DXGI_FORMAT dsvFormat, UINT sampleCount)
```

创建 PSO（计算/图形分支；包含 MSAA 采样数）。

#### `ResolveTexture`（方法）

```cpp
inline bool D3D12Device::ResolveTexture(ITexture* destination, ITexture* source)
```

多重采样纹理解析（ResolveMSAA）。

#### `D3D12GpuTimer`（方法）

```cpp
inline D3D12GpuTimer::D3D12GpuTimer(D3D12Device& ownerDevice) : owner(&ownerDevice)
```

函数 `D3D12GpuTimer`：按参数完成对应操作。

- 参数 `ownerDevice`：输入参数 `ownerDevice`。
- 返回：操作结果。
#### `IsValid`（方法）

```cpp
inline bool D3D12GpuTimer::IsValid() const noexcept
```

函数 `IsValid`：按参数完成对应操作。

- 返回：操作结果。
#### `Begin`（方法）

```cpp
inline void D3D12GpuTimer::Begin()
```

函数 `Begin`：按参数完成对应操作。

- 返回：操作结果。
#### `End`（方法）

```cpp
inline void D3D12GpuTimer::End()
```

函数 `End`：按参数完成对应操作。

- 返回：操作结果。
#### `Record`（方法）

```cpp
inline bool D3D12GpuTimer::Record(UInt32 index, bool resolve)
```

函数 `Record`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 参数 `resolve`：输入参数 `resolve`。
- 返回：操作结果。
#### `TryGetElapsedNanoseconds`（方法）

```cpp
inline bool D3D12GpuTimer::TryGetElapsedNanoseconds(UInt64& elapsed)
```

函数 `TryGetElapsedNanoseconds`：按参数完成对应操作。

- 参数 `elapsed`：输入参数 `elapsed`。
- 返回：操作结果。
## ASL/Graphics/Direct3D12/D3D12Workloads.h

#### `HResultText`（方法）

```cpp
inline String HResultText(HRESULT result, const char* what)
```

把失败的 HRESULT 与动作名拼成错误文本。

- 参数 `result`：失败的 HRESULT。
- 参数 `what`：动作描述，通常是接口方法名，可为空。
- 返回：形如 `ID3D12Device::MakeResident failed (0x80070057)` 的文本。
#### `WaitForFence`（方法）

```cpp
inline bool WaitForFence(ID3D12Fence* fence, HANDLE event, UInt64 value, String& error)
```

阻塞等待 fence 到达指定值（SetEventOnCompletion + WaitForSingleObject）。

- 参数 `fence`：fence，非空。
- 参数 `event`：事件句柄，非空。
- 参数 `value`：目标 fence 值。
- 参数 `error`：失败时写入原因，成功时清空。
- 返回：已到达目标值返回 true。
- 说明：已完成时直接返回，不触碰事件；否则用 INFINITE 阻塞。本文件的调用点都是 "必须拿到结果"的语义（驻留完成、析构前排空），加超时只会把设备丢失 伪装成超时错误。调用方需保证 event 同时没有被别的等待使用。
#### `WaitForFenceQuiet`（方法）

```cpp
inline bool WaitForFenceQuiet(ID3D12Fence* fence, HANDLE event, UInt64 value) noexcept
```

无错误文本的 fence 等待，供 noexcept 的清理路径使用。

- 参数 `fence`：fence，非空。
- 参数 `event`：事件句柄，非空。
- 参数 `value`：目标 fence 值。
- 返回：已到达或等待成功返回 true。
- 说明：不分配 String，可在 Reset 与析构中安全调用。
#### `AddRefAndAttach`（方法）

```cpp
void AddRefAndAttach(Com::ComPtr<T>& slot, T* pointer) noexcept
```

把借入的 COM 指针变成自己持有的一份引用。

- 参数 `slot`：目标智能指针，旧值会被释放。
- 参数 `pointer`：调用方借入的指针，可为空。
- 类型参数 `T`：COM 接口类型。
- 说明：`ComPtr::operator=(T*)` 与 `Attach` 都是接管语义（不 AddRef）。直接把外部 指针交给它们，析构时会多 Release 一次。这里先 AddRef 再 Attach，引用 计数才回到"本对象持有一份"的平衡状态。
#### `AlignUp256`（方法）

```cpp
inline bool AlignUp256(UInt64 value, UInt64& result) noexcept
```

把字节数向上取整到 256 的倍数。

- 参数 `value`：原始字节数。
- 参数 `result`：输出：对齐后的字节数，失败时置零。
- 返回：没有溢出且成功对齐返回 true。
#### `BufferDesc`（方法）

```cpp
inline D3D12_RESOURCE_DESC BufferDesc(UInt64 byteSize) noexcept
```

构造 ROW_MAJOR 缓冲资源描述（不依赖 d3dx12.h）。

- 参数 `byteSize`：缓冲字节数，调用方保证大于零。
- 返回：资源描述。
#### `UploadHeap`（方法）

```cpp
inline D3D12_HEAP_PROPERTIES UploadHeap() noexcept
```

构造 UPLOAD 堆属性（单适配器节点）。

- 返回：堆属性。
#### `UIntText`（方法）

```cpp
inline String UIntText(UInt64 value)
```

无符号整数转十进制文本（不依赖区域设置）。

- 参数 `value`：待转换的值。
- 返回：十进制文本。
#### `ShaderModelName`（方法）

```cpp
inline const char* ShaderModelName(D3D_SHADER_MODEL model) noexcept
```

着色器模型的短名。

- 参数 `model`：着色器模型枚举值。
- 返回：形如 `6.5` 的文本；未知值返回 `unknown`。
- 说明：每个分支用 `#if defined` 保护，老 SDK 缺少高版本枚举时仍可编译。
#### `D3D12BundleRecorder`（类型）

```cpp
class D3D12BundleRecorder final {
```

把若干命令列表录制成可复用的 D3D12 bundle。

- 说明：同步责任：Begin 返回的列表已处于录制态，调用方直接写命令；End 负责 Close。 bundle 对应的 GPU 工作必须由调用方在命令队列上 fence 等待完成后，才能 Reset 本对象或释放底层资源；本类不提交、不等待。 资源生命周期：Create 借入的三个接口各自 AddRef 后持有；Bundle 与 Begin 返回的裸指针非拥有，Reset 或析构后失效。每个 bundle 配一个独立的 COMMAND_LIST_TYPE_BUNDLE 分配器，分配器随 bundle 一起存活到 Reset。 失败语义：Create 的 error 写入具体原因；Begin 失败返回空指针；End 在 Close 失败时返回 false 且保留活动列表，调用方可重试或 Reset。
#### `D3D12BundleRecorder::Create`（方法）

```cpp
bool Create(ID3D12Device* device, ID3D12PipelineState* pso, ID3D12RootSignature* rootSignature, String& error)
```

初始化录制器，记录设备、PSO 与根签名的自有引用。

- 参数 `device`：设备，非空。
- 参数 `pso`：录 bundle 时使用的流水线状态，可为空（由调用方后续设置）。
- 参数 `rootSignature`：根签名，可为空（bundle 继承父列表的根签名）。
- 参数 `error`：失败时写入原因，成功时清空。
- 返回：成功返回 true；device 为空时返回 false。
- 说明：重复调用会先 Reset，丢弃此前录好的 bundle。
#### `D3D12BundleRecorder::Begin`（方法）

```cpp
ID3D12GraphicsCommandList* Begin()
```

取一个处于录制状态的 bundle 命令列表。

- 返回：可立即写入命令的列表；未 Create 或创建资源失败返回空。
- 说明：D3D12 的 bundle 列表在创建后即为 open 状态，无需再调用 Begin 之类的方法； 调用方直接执行 Draw/Copy 等命令，随后调用 End 结束。重复 Begin 而不 End 会返回同一个列表，不会额外创建资源。
#### `D3D12BundleRecorder::End`（方法）

```cpp
bool End()
```

关闭当前 bundle 并登记进可复用列表。

- 返回：关闭并登记成功返回 true；没有活动列表或 Close 失败返回 false。
- 说明：Close 失败时活动列表保持原样，便于调用方重试。
#### `D3D12BundleRecorder::Bundle`（方法）

```cpp
ID3D12CommandList* Bundle(UInt32 index) const noexcept
```

按索引取一个已关闭的 bundle。

- 参数 `index`：零基索引。
- 返回：bundle 指针，越界返回空；指针归本对象所有。
#### `D3D12BundleRecorder::BundleCount`（方法）

```cpp
UInt32 BundleCount() const noexcept
```

已登记的 bundle 数量。

- 返回：成功 End 的次数。
#### `D3D12BundleRecorder::Reset`（方法）

```cpp
void Reset() noexcept
```

释放所有 bundle、分配器与借入的接口。

- 说明：只释放引用，不等待 GPU；调用方需先确保没有命令列表正在执行这些 bundle。 复位后可再次 Create。
#### `D3D12BundleRecorder::~D3D12BundleRecorder`（方法）

```cpp
~D3D12BundleRecorder()
```

析构时释放全部资源。

#### `ExecuteBundles`（方法）

```cpp
inline void ExecuteBundles(ID3D12GraphicsCommandList* list, ID3D12CommandList* const* bundles, UInt32 count)
```

在一个图形命令列表上按序执行一组 bundle。

- 参数 `list`：处于录制状态且非 bundle 类型的图形命令列表，非空。
- 参数 `bundles`：已关闭的 bundle 数组，可含空项。
- 参数 `count`：数组长度。
- 说明：同步责任：调用方保证 list 处于 open 状态、数组中的 bundle 已 End 且 与 list 的根签名兼容；提交与 fence 等待同样由调用方负责。本函数不检查 bundle 是否处于可执行状态，空指针项会被跳过。
#### `Create`（方法）

```cpp
inline bool D3D12BundleRecorder::Create(ID3D12Device* device, ID3D12PipelineState* pso, ID3D12RootSignature* rootSignature, String& error)
```

函数 `Create`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `pso`：输入参数 `pso`。
- 参数 `rootSignature`：输入参数 `rootSignature`。
- 参数 `error`：输入参数 `error`。
- 返回：操作结果。
#### `Begin`（方法）

```cpp
inline ID3D12GraphicsCommandList* D3D12BundleRecorder::Begin()
```

函数 `Begin`：按参数完成对应操作。

- 返回：操作结果。
#### `End`（方法）

```cpp
inline bool D3D12BundleRecorder::End()
```

函数 `End`：按参数完成对应操作。

- 返回：操作结果。
#### `Bundle`（方法）

```cpp
inline ID3D12CommandList* D3D12BundleRecorder::Bundle(UInt32 index) const noexcept
```

函数 `Bundle`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `BundleCount`（方法）

```cpp
inline UInt32 D3D12BundleRecorder::BundleCount() const noexcept
```

函数 `BundleCount`：按参数完成对应操作。

- 返回：操作结果。
#### `Reset`（方法）

```cpp
inline void D3D12BundleRecorder::Reset() noexcept
```

函数 `Reset`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D12ResidencyManager`（类型）

```cpp
class D3D12ResidencyManager final {
```

显式管理一组 ID3D12Pageable 的驻留状态。

- 说明：同步责任：Add 优先走 ID3D12Device3::EnqueueMakeResident（SDK 可用时）， 用 queue->Wait 让后续 GPU 工作等待驻留，并额外做一次 CPU 等待，保证 Add 返回时资源确实驻留——调用方拿不到内部 fence，无法自行等待。SDK 不可用时 退化为同步 ID3D12Device::MakeResident，此时 queue 参数不参与调用。 资源生命周期：集合只记录裸指针，不 AddRef；调用方必须在 Remove/EvictAll/ Reset 之前保持这些资源存活。Reset 仅清空记账，不主动 Evict。 失败语义：重复 Add 同一资源直接返回 true 且不再 MakeResident；Remove 对未记账资源返回 false；Evict 失败时记录不变，便于重试。
#### `D3D12ResidencyManager::Add`（方法）

```cpp
bool Add(ID3D12Device* device, ID3D12CommandQueue* queue, ID3D12Pageable* resource, String& error)
```

把一个资源置为驻留并记录。

- 参数 `device`：设备，非空。
- 参数 `queue`：命令队列，用于 EnqueueMakeResident 路径的 GPU 等待，可为空。
- 参数 `resource`：要驻留的 pageable 对象，非空。
- 参数 `error`：失败时写入原因，成功时清空。
- 返回：资源已驻留返回 true；参数非法或 MakeResident 失败返回 false。
- 说明：若 ID3D12Device3 可用则走异步 EnqueueMakeResident 并等待其 fence； 老 SDK / 老驱动不支持时明确退化为同步 MakeResident（见文件内实现注释）。
#### `D3D12ResidencyManager::Remove`（方法）

```cpp
bool Remove(ID3D12Device* device, ID3D12Pageable* resource)
```

把一个资源逐出并取消记账。

- 参数 `device`：设备，非空。
- 参数 `resource`：之前 Add 过的资源。
- 返回：资源曾被记账且 Evict 成功返回 true；未记账或 Evict 失败返回 false。
#### `D3D12ResidencyManager::EvictAll`（方法）

```cpp
void EvictAll(ID3D12Device* device)
```

逐出全部已记账资源并清空集合。

- 参数 `device`：设备，为空或集合为空时直接返回。
- 说明：逐出是尽力而为；集合无论 Evict 成败都会被清空。
#### `D3D12ResidencyManager::ResidentCount`（方法）

```cpp
SizeType ResidentCount() const noexcept
```

当前记账的驻留资源数。

- 返回：已成功 Add 且未 Remove 的资源数量。
#### `D3D12ResidencyManager::Reset`（方法）

```cpp
void Reset() noexcept
```

清空记账与内部 fence，不逐出资源。

- 说明：资源本身仍由调用方持有且保持驻留，直到调用方自己 Evict 或释放它们。
#### `D3D12ResidencyManager::~D3D12ResidencyManager`（方法）

```cpp
~D3D12ResidencyManager()
```

析构时清理内部 fence 与事件句柄。

#### `Add`（方法）

```cpp
inline bool D3D12ResidencyManager::Add(ID3D12Device* device, ID3D12CommandQueue* queue, ID3D12Pageable* resource, String& error)
```

函数 `Add`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `queue`：输入参数 `queue`。
- 参数 `resource`：输入参数 `resource`。
- 参数 `error`：输入参数 `error`。
- 返回：操作结果。
#### `Remove`（方法）

```cpp
inline bool D3D12ResidencyManager::Remove(ID3D12Device* device, ID3D12Pageable* resource)
```

函数 `Remove`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `resource`：输入参数 `resource`。
- 返回：操作结果。
#### `EvictAll`（方法）

```cpp
inline void D3D12ResidencyManager::EvictAll(ID3D12Device* device)
```

函数 `EvictAll`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 返回：操作结果。
#### `ResidentCount`（方法）

```cpp
inline SizeType D3D12ResidencyManager::ResidentCount() const noexcept
```

函数 `ResidentCount`：按参数完成对应操作。

- 返回：操作结果。
#### `Reset`（方法）

```cpp
inline void D3D12ResidencyManager::Reset() noexcept
```

函数 `Reset`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D12UploadBatch`（类型）

```cpp
class D3D12UploadBatch final {
```

把多个小上传合并到单个 upload heap，按 256 字节对齐切分。

- 说明：同步责任：Write 只写 CPU 映射内存，不产生 GPU 命令；FlushTo 把各段录成 CopyBufferRegion，调用方负责 Close / Execute / fence 等待，并负责把目标 buffer 置于 D3D12_RESOURCE_STATE_COPY_DEST。GPU 完成前不得 Reset 或析构。 资源生命周期：Create 分配并持久 Map 一个 UPLOAD 堆；析构时 Unmap 并释放。 Reset 只回到起点复用同一堆，保留映射。 失败语义：容量不足、未 Create、空数据指针都让 Write 返回 false 且不改动游标； FlushTo 返回实际录制的 CopyBufferRegion 数量，参数非法返回 0。
#### `D3D12UploadBatch::Create`（方法）

```cpp
bool Create(ID3D12Device* device, UInt64 capacityBytes, String& error)
```

分配并映射一个 upload heap。

- 参数 `device`：设备，非空。
- 参数 `capacityBytes`：堆容量，必须大于零。
- 参数 `error`：失败时写入原因，成功时清空。
- 返回：成功返回 true。
- 说明：重复 Create 会先释放旧的映射与堆，并清空已写段。
#### `D3D12UploadBatch::Write`（方法）

```cpp
bool Write(const void* data, UInt64 byteSize, D3D12_GPU_VIRTUAL_ADDRESS& address)
```

写入一段数据并返回其 GPU 虚拟地址。

- 参数 `data`：源数据，byteSize 大于零时不能为空。
- 参数 `byteSize`：源数据字节数。
- 参数 `address`：输出：写入位置的 GPU 虚拟地址，失败时不变。
- 返回：剩余容量足够且映射有效返回 true；容量不足返回 false。
- 说明：每次写入都从 256 字节边界开始，游标按向上取整后的长度前进；因此两段 16 与 32 字节写入会占用 256 + 256 = 512 字节。GPU 地址在整个批次内稳定。
#### `D3D12UploadBatch::FlushTo`（方法）

```cpp
UInt32 FlushTo(ID3D12GraphicsCommandList* list, ID3D12Resource* destination, UInt64 offset = 0)
```

把已写各段复制到目标 buffer。

- 参数 `list`：处于录制状态的命令列表，非空。
- 参数 `destination`：目标 buffer，非空且处于 COPY_DEST 状态。
- 参数 `offset`：目标 buffer 中的起始偏移。
- 返回：实际录制的 CopyBufferRegion 数量；参数非法返回零。
- 说明：只复制真实写入的字节，不复制段间对齐空隙。
#### `D3D12UploadBatch::UsedBytes`（方法）

```cpp
UInt64 UsedBytes() const noexcept
```

已消耗的字节数（对齐后的游标）。

- 返回：当前批次已占用的堆字节数，始终为 256 的倍数。
#### `D3D12UploadBatch::Reset`（方法）

```cpp
void Reset() noexcept
```

回到堆起点复用，清空段记录但保留映射。

#### `D3D12UploadBatch::~D3D12UploadBatch`（方法）

```cpp
~D3D12UploadBatch()
```

析构时解除映射并释放 upload 堆。

#### `Create`（方法）

```cpp
inline bool D3D12UploadBatch::Create(ID3D12Device* device, UInt64 capacityBytes, String& error)
```

函数 `Create`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `capacityBytes`：输入参数 `capacityBytes`。
- 参数 `error`：输入参数 `error`。
- 返回：操作结果。
#### `Write`（方法）

```cpp
inline bool D3D12UploadBatch::Write(const void* data, UInt64 byteSize, D3D12_GPU_VIRTUAL_ADDRESS& address)
```

函数 `Write`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `byteSize`：输入参数 `byteSize`。
- 参数 `address`：输入参数 `address`。
- 返回：操作结果。
#### `FlushTo`（方法）

```cpp
inline UInt32 D3D12UploadBatch::FlushTo(ID3D12GraphicsCommandList* list, ID3D12Resource* destination, UInt64 offset)
```

函数 `FlushTo`：按参数完成对应操作。

- 参数 `list`：输入参数 `list`。
- 参数 `destination`：输入参数 `destination`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `UsedBytes`（方法）

```cpp
inline UInt64 D3D12UploadBatch::UsedBytes() const noexcept
```

函数 `UsedBytes`：按参数完成对应操作。

- 返回：操作结果。
#### `Reset`（方法）

```cpp
inline void D3D12UploadBatch::Reset() noexcept
```

函数 `Reset`：按参数完成对应操作。

- 返回：操作结果。
#### `ReleaseMapped`（方法）

```cpp
inline void D3D12UploadBatch::ReleaseMapped() noexcept
```

函数 `ReleaseMapped`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D12ShaderModelCaps`（类型）

```cpp
struct D3D12ShaderModelCaps {
```

设备支持的着色器模型与 mesh shader / work graph 档位。

- 说明：全部字段由 CheckFeatureSupport 探测得到；查询失败或运行时不支持的项保持 缺省值（false / 0），不抛异常。高版本枚举与特性枚举都按 SDK 用 `#if defined` 保护，老 SDK 上对应分支会被编译器跳过。
#### `D3D12ShaderModelCaps::HighestShaderModel`（字段）

```cpp
D3D_SHADER_MODEL HighestShaderModel = D3D_SHADER_MODEL_5_1
```

设备报告的最高着色器模型，缺省为 5.1。

#### `D3D12ShaderModelCaps::MeshShadersSupported`（字段）

```cpp
bool MeshShadersSupported = false
```

是否支持 mesh shader（档位非零）。

#### `D3D12ShaderModelCaps::WorkGraphsSupported`（字段）

```cpp
bool WorkGraphsSupported = false
```

是否支持 work graphs（档位非零）。

#### `D3D12ShaderModelCaps::MeshShaderTier`（字段）

```cpp
UInt32 MeshShaderTier
```

mesh shader 档位的原始整数值，零表示不支持。

#### `D3D12ShaderModelCaps::Query`（方法）

```cpp
static D3D12ShaderModelCaps Query(ID3D12Device* device)
```

在指定设备上查询能力。

- 参数 `device`：设备，非空；为空时返回缺省值。
- 返回：填充后的能力结构。
- 说明：着色器模型从 6.7 逐档向下试到 5.1，取第一个查询成功的档位； mesh shader 读 OPTIONS7（老 SDK 字段名为 MeshShaderTier）， work graph 读 OPTIONS21（若该 SDK 定义了对应枚举）。
#### `D3D12ShaderModelCaps::ToText`（方法）

```cpp
String ToText() const
```

把能力序列化为可读文本。

- 返回：包含四个字段的非空文本。
#### `Query`（方法）

```cpp
inline D3D12ShaderModelCaps D3D12ShaderModelCaps::Query(ID3D12Device* device)
```

函数 `Query`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 返回：操作结果。
#### `ToText`（方法）

```cpp
inline String D3D12ShaderModelCaps::ToText() const
```

函数 `ToText`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D12CopyQueue`（类型）

```cpp
class D3D12CopyQueue final {
```

带 fence 与事件的自管理 COPY 队列，用于异步上传。

- 说明：同步责任：Upload 立即提交 CopyBufferRegion 并 Signal 一个递增 fence， 返回给调用方的 fence 值需由调用方传给 Wait 才能安全复用目标 buffer； 析构前 Reset 会 Signal 并等待所有未完成提交，保证不会在 GPU 仍读取临时 upload 资源时释放它们。每次 Upload 换一个新的命令分配器，旧分配器与 临时 upload 资源被打上 fence 标记，Wait 到对应值后才释放。 资源生命周期：device、queue、list、fence、event 全部自持；借入的 device 先 AddRef 再 Attach。目标 buffer 由调用方持有，至少要活到 Wait 返回。 失败语义：Create / Upload / Wait 在参数非法或接口调用失败时返回 false 并写入 error（Wait 无 error 参数，直接返回 false）。
#### `D3D12CopyQueue::Create`（方法）

```cpp
bool Create(ID3D12Device* device, String& error)
```

创建 COPY 命令队列、命令列表、fence 与事件。

- 参数 `device`：设备，非空。
- 参数 `error`：失败时写入原因，成功时清空。
- 返回：全部资源创建成功返回 true。
- 说明：重复 Create 会先 Reset，排空并释放上一次的资源。
#### `D3D12CopyQueue::Upload`（方法）

```cpp
bool Upload(ID3D12Resource* destination, const void* data, UInt64 byteSize, UInt64 destinationOffset, UInt64& fenceValue, String& error)
```

把一段 CPU 数据异步上传到目标 buffer。

- 参数 `destination`：目标 buffer，非空且处于 COPY_DEST 状态。
- 参数 `data`：源数据，byteSize 大于零时不能为空。
- 参数 `byteSize`：上传字节数，必须大于零。
- 参数 `destinationOffset`：目标 buffer 中的偏移。
- 参数 `fenceValue`：输出：本次提交对应的 fence 值。
- 参数 `error`：失败时写入原因，成功时清空。
- 返回：成功提交返回 true。
- 说明：内部创建临时 UPLOAD 资源并立即 memcpy，随后录制 CopyBufferRegion、 ExecuteCommandLists 与 Signal。调用方必须为目标 buffer 留出从 destinationOffset 起 byteSize 字节的空间，并在 Wait 之前保持其存活。
#### `D3D12CopyQueue::Wait`（方法）

```cpp
bool Wait(UInt64 fenceValue)
```

等待指定提交在 GPU 上完成，并释放已完成的临时资源。

- 参数 `fenceValue`：Upload 返回的 fence 值。
- 返回：已完成返回 true；未初始化或该值从未被 Signal 返回 false。
- 说明：可以等待较早的值；所有标记不大于该值的临时资源都会被释放。
#### `D3D12CopyQueue::Reset`（方法）

```cpp
void Reset() noexcept
```

排空所有未完成提交并释放全部资源。

- 说明：尽力 Signal + 等待当前 fence 值，再释放命令列表、分配器、fence、队列 与事件。复位后可再次 Create。
#### `D3D12CopyQueue::~D3D12CopyQueue`（方法）

```cpp
~D3D12CopyQueue()
```

析构时先排空 GPU 工作再释放资源。

#### `Create`（方法）

```cpp
inline bool D3D12CopyQueue::Create(ID3D12Device* device, String& error)
```

函数 `Create`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `error`：输入参数 `error`。
- 返回：操作结果。
#### `Upload`（方法）

```cpp
inline bool D3D12CopyQueue::Upload(ID3D12Resource* destination, const void* data, UInt64 byteSize, UInt64 destinationOffset, UInt64& fenceValueOut, String& error)
```

函数 `Upload`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `data`：输入参数 `data`。
- 参数 `byteSize`：输入参数 `byteSize`。
- 参数 `destinationOffset`：输入参数 `destinationOffset`。
- 参数 `fenceValueOut`：输入参数 `fenceValueOut`。
- 参数 `error`：输入参数 `error`。
- 返回：操作结果。
#### `Wait`（方法）

```cpp
inline bool D3D12CopyQueue::Wait(UInt64 fenceValueToWait)
```

函数 `Wait`：按参数完成对应操作。

- 参数 `fenceValueToWait`：输入参数 `fenceValueToWait`。
- 返回：操作结果。
#### `Reset`（方法）

```cpp
inline void D3D12CopyQueue::Reset() noexcept
```

函数 `Reset`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Graphics/Direct3D9/D3D9Advanced.h

#### `ComPtr`（别名）

```cpp
using ComPtr = ASL::Graphics::Com::ComPtr<T>
```

COM 智能指针（共用实现见 `Graphics/Com/ComPtr.h`）。

- 类型参数 `T`：COM 接口类型。
#### `AppendDecimal`（方法）

```cpp
inline void AppendDecimal(String& text, UInt64 value)
```

把十进制无符号整数追加到字符串末尾。

- 参数 `text`：目标文本。
- 参数 `value`：数值。
- 说明：本库的 String 没有数字格式化入口（避免为了几条日志拖进 `<charconv>`）， 而这里的输出全是调试文本，手写一个 20 字节的倒序累加就够。
#### `AppendHex32`（方法）

```cpp
inline void AppendHex32(String& text, UInt32 value)
```

把 32 位值追加成 `0xXXXXXXXX` 形式。

- 参数 `text`：目标文本（前后可直接拼接）。
- 参数 `value`：数值。
#### `VertexElementSize`（方法）

```cpp
inline UInt32 VertexElementSize(D3DDECLTYPE type) noexcept
```

顶点元素类型在顶点缓冲里占用的字节数。

- 参数 `type`：声明类型。
- 返回：字节数；未知类型返回 0。
- 说明：D3D9 没有提供查询这个映射的接口（D3DX 的 GetDeclLength 属于 D3DX9）， 而计算每流 stride 必须知道它，所以在这里穷举一次。返回 0 表示不是 合法的顶点元素类型（调用方应当拒绝这份声明）。
#### `IsArgb32Format`（方法）

```cpp
inline bool IsArgb32Format(D3DFORMAT format) noexcept
```

是否为 32 位颜色格式（按 D3DCOLOR 的 0xAARRGGBB 读出一个 DWORD）。

- 参数 `format`：D3D9 格式。
- 返回：是 32 位 ARGB 系列返回 true。
- 说明：回读接口对外承诺的像素布局是 0xAARRGGBB，这只有在每像素 4 字节的 颜色格式上才成立。其它格式（L8 / 浮点 / 深度）需要各自的解包规则， 与其在这里悄悄给出错误的数值，不如让调用方明确知道不支持。
#### `FourCcCtab`（字段）

```cpp
inline constexpr UInt32 FourCcCtab = 0x42415443u; // 'C','T','A','B'
```

'CTAB' 四字符标记（小端存储，按数值比较）。

#### `ShaderCommentOpcode`（字段）

```cpp
inline constexpr UInt32 ShaderCommentOpcode = 0xFFFEu
```

SM2 及以上的注释块 opcode（`D3DSIO_COMMENT`）。

- 说明：注意：d3d9types.h 里 `D3DSIO_COMMENT` 的值是 `0xFFFE`，不是 SM1.x 的 14 号指令。两者都是"注释令牌 + 若干 DWORD 负载"，本解析器 都接受，但 CTAB 只会出现在 0xFFFE 的块里（SM1 没有常量表）。
#### `ShaderLegacyCommentOpcode`（字段）

```cpp
inline constexpr UInt32 ShaderLegacyCommentOpcode = 0x000Eu
```

SM1.x 的注释指令 opcode（`D3DSIO_COMMENT` 的旧值）。

#### `ShaderEndOpcode`（字段）

```cpp
inline constexpr UInt32 ShaderEndOpcode = 0xFFFFu
```

着色器结束令牌的 opcode（`D3DSIO_END`）。

#### `CtabFourCcBytes`（字段）

```cpp
inline constexpr UInt32 CtabFourCcBytes = 4
```

'CTAB' 四字符本身占的字节数。

#### `CtabTableHeaderBytes`（字段）

```cpp
inline constexpr UInt32 CtabTableHeaderBytes = 28
```

CTAB 表头字节数：Size/Creator/Version/Constants/ConstantInfo/Flags/Target 七个 DWORD。

- 说明：实测（d3dcompiler_47，vs_3_0）这里填的 Size 是 `28`，即表头自身的 字节数，**不含** 'CTAB' 四字符、也不含后面的常量信息数组与字符串。 因此它不能当作整块长度使用，块的真实长度只有注释令牌的负载长度知道。
#### `CtabConstantInfoBytes`（字段）

```cpp
inline constexpr UInt32 CtabConstantInfoBytes = 20
```

单个常量信息项的字节数。

- 说明：实测为 20 字节：Name(4) + RegisterSet(2) + RegisterIndex(2) + RegisterCount(4) + TypeInfo(4) + Reserved(4)。注意 `RegisterSet` 是 `D3DXREGISTER_SET` 枚举值而不是字符串偏移，`RegisterIndex` 紧随其后占一个 WORD——D3DX9 文档里"RegisterSet 是字符串偏移"的说法 与实际字节码不符，这里以实测布局为准。
#### `CtabTypeInfoBytes`（字段）

```cpp
inline constexpr UInt32 CtabTypeInfoBytes = 16
```

单个类型信息项（`D3DXSHADER_TYPEINFO`）的字节数。

- 说明：Class(WORD) + Type(WORD) + Rows/Columns/Elements/StructMembers(WORD) + StructMemberInfo(DWORD)。
#### `CtabMaxConstants`（字段）

```cpp
inline constexpr UInt32 CtabMaxConstants = 4096
```

常量个数的合理性上限，避免损坏的字节码让解析器分配巨量内存。

#### `RegisterSetName`（方法）

```cpp
inline String RegisterSetName(UInt16 registerSet)
```

把 `D3DXREGISTER_SET` 枚举翻译成文本。

- 参数 `registerSet`：枚举值。
- 返回：文本；越界值返回 "unknown"。
- 说明：枚举值来自 d3dx9shader.h（本库不包含该头）：0 bool、1 int4、2 float4、 3 sampler。文本沿用着色器里的叫法，便于直接和 HLSL 声明对照。
#### `ReadUInt32`（方法）

```cpp
inline UInt32 ReadUInt32(const UInt8* bytes) noexcept
```

按小端读一个 32 位值。

- 参数 `bytes`：起始位置，至少 4 字节可读。
- 返回：数值。
- 说明：逐字节拼接而不是 `*reinterpret_cast<const UInt32*>`：字节码虽然 通常是 4 字节对齐的，但 Parse 允许传入任意缓冲区（例如从文件读进 std::vector<UInt8> 后偏移一个字节），未对齐读取在严格对齐的平台上 是未定义行为。
#### `ReadUInt16`（方法）

```cpp
inline UInt16 ReadUInt16(const UInt8* bytes) noexcept
```

按小端读一个 16 位值。

- 参数 `bytes`：起始位置，至少 2 字节可读。
- 返回：数值。
#### `ReadCString`（方法）

```cpp
inline bool ReadCString(const UInt8* table, SizeType tableSize, UInt32 offset, String& out)
```

读一个以 NUL 结尾的字符串（偏移相对 CTAB 表头起点）。

- 参数 `table`：表头起点（'CTAB' 之后那个 DWORD）。
- 参数 `tableSize`：从表头起点到块尾的可用字节数。
- 参数 `offset`：相对表头起点的偏移。
- 参数 `out`：输出文本。
- 返回：偏移合法且找到 NUL 返回 true。
- 说明：CTAB 里的所有字符串都是"表内偏移"，没有长度字段，因此必须自己从 块尾向前找 NUL。找不到 NUL 说明块被截断，必须报错而不是读过界。
#### `D3D9VertexElementDesc`（类型）

```cpp
struct D3D9VertexElementDesc {
```

顶点声明里的一项（Stream / Offset / Type / Usage 的友好版本）。

- 说明：与 `D3DVERTEXELEMENT9` 字段一一对应，额外带一个 `StreamFrequency`：它不是声明本身的一部分，而是绘制时通过 `SetStreamSourceFreq` 施加在流上的分频系数。
#### `D3D9VertexElementDesc::Stream`（字段）

```cpp
UInt16 Stream
```

流索引（0..15）。

#### `D3D9VertexElementDesc::Offset`（字段）

```cpp
UInt16 Offset
```

流内字节偏移。

#### `D3D9VertexElementDesc::Type`（字段）

```cpp
D3DDECLTYPE Type = D3DDECLTYPE_FLOAT3
```

元素类型（决定分量个数与编码）。

#### `D3D9VertexElementDesc::Usage`（字段）

```cpp
D3DDECLUSAGE Usage = D3DDECLUSAGE_POSITION
```

用途（D3D9 的语义是封闭枚举，没有自定义语义字符串）。

#### `D3D9VertexElementDesc::UsageIndex`（字段）

```cpp
UInt8 UsageIndex
```

用途索引，对应着色器里的 POSITION0 / TEXCOORD1 等后缀。

#### `D3D9VertexElementDesc::StreamFrequency`（字段）

```cpp
UInt8 StreamFrequency
```

流分频：0 = 每顶点前进一次，1 = 每实例前进一次。

#### `D3D9VertexDeclaration`（类型）

```cpp
class D3D9VertexDeclaration final {
```

顶点声明对象（`IDirect3DVertexDeclaration9` 的所有者）。

- 说明：D3D9 的顶点声明是独立于着色器的设备状态：着色器只声明"从 v0 起读什么 寄存器"，声明才决定这些寄存器从哪条流的第几个字节来。两者不匹配时 不会报错，只会画出错误结果——所以本类同时保存元素表，用于计算 stride。
#### `D3D9VertexDeclaration::Build`（方法）

```cpp
bool Build(IDirect3DDevice9* device, const D3D9VertexElementDesc* elements, SizeType count)
```

用元素表创建声明。

- 参数 `device`：设备。
- 参数 `elements`：元素表（至少 1 项）。
- 参数 `count`：元素个数。
- 返回：成功返回 true。
- 说明：内部补上 `D3DDECL_END()` 结束项； 为 0、 元素表为空、类型未知或设备为空时直接失败，不创建半成品对象。
#### `D3D9VertexDeclaration::Stride`（方法）

```cpp
UInt32 Stride(UInt32 stream) const noexcept
```

自动计算某条流的 stride。

- 参数 `stream`：流索引。
- 返回：该流的顶点步长（字节）。
- 说明：取该流所有元素中 `Offset + 元素字节数` 的最大值。紧密排列的 布局下它就等于"按元素类型大小累加"，而调用方若用 Offset 手工塞了 对齐填充，这里也仍然正确。没有元素的流返回 0。
#### `D3D9VertexDeclaration::Raw`（方法）

```cpp
IDirect3DVertexDeclaration9* Raw() const noexcept
```

原生声明对象。

- 返回：指针；未构建时为空。
#### `D3D9VertexDeclaration::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否已成功构建。

- 返回：有原生对象返回 true。
#### `D3D9VertexDeclaration::Reset`（方法）

```cpp
void Reset() noexcept
```

释放声明与元素表。

#### `D3D9VertexDeclaration::Bind`（方法）

```cpp
void Bind(IDirect3DDevice9* device) const
```

绑定声明并复位所有分频（内部 `SetVertexDeclaration`）。

- 参数 `device`：设备。
- 说明：除绑定声明外，还会为每个涉及到的流写一次 `SetStreamSourceFreq`： 标记为实例化的流写 `D3DSTREAMSOURCE_INSTANCEDATA | freq`，其余流 写回 1。后者不是多余的——分频是设备状态，上一次实例化绘制留下的 值会一直生效，若不在非实例化绘制前复位就会每 N 个实例才前进一次。
#### `D3D9VertexDeclaration::BindInstanced`（方法）

```cpp
bool BindInstanced(IDirect3DDevice9* device, UInt32 instanceCount) const
```

绑定声明并设置实例化绘制的实例数。

- 参数 `device`：设备。
- 参数 `instanceCount`：实例数。
- 返回：绑定成功返回 true。
- 说明：实例化绘制要求"索引数据流"（通常是流 0）带 `D3DSTREAMSOURCE_INDEXEDDATA | instanceCount`，其余实例化流带 `D3DSTREAMSOURCE_INSTANCEDATA | freq`。`instanceCount` 只占 低 30 位，超出部分会被 D3D9 忽略，这里先按 0x3FFFFFFF 截断。
#### `Build`（方法）

```cpp
inline bool D3D9VertexDeclaration::Build(IDirect3DDevice9* device, const D3D9VertexElementDesc* elements, SizeType count)
```

函数 `Build`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `elements`：输入参数 `elements`。
- 参数 `count`：输入参数 `count`。
- 返回：操作结果。
#### `Stride`（方法）

```cpp
inline UInt32 D3D9VertexDeclaration::Stride(UInt32 stream) const noexcept
```

函数 `Stride`：按参数完成对应操作。

- 参数 `stream`：输入参数 `stream`。
- 返回：操作结果。
#### `Bind`（方法）

```cpp
inline void D3D9VertexDeclaration::Bind(IDirect3DDevice9* device) const
```

函数 `Bind`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 返回：操作结果。
#### `BindInstanced`（方法）

```cpp
inline bool D3D9VertexDeclaration::BindInstanced(IDirect3DDevice9* device, UInt32 instanceCount) const
```

函数 `BindInstanced`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `instanceCount`：输入参数 `instanceCount`。
- 返回：操作结果。
#### `D3D9StateBlock`（类型）

```cpp
class D3D9StateBlock final {
```

设备状态块（捕获 / 回放整套或单条状态）。

- 说明：D3D9 的状态机是全局的，没有 D3D11 的管线状态对象，因此"临时改一段状态 再恢复"必须靠状态块或手工快照。本类同时提供两条路径： `Capture`：整块捕获（D3DSBT_ALL），由驱动负责保存与恢复， 覆盖 render state / 采样器状态 / 纹理绑定 / 顶点声明 / 着色器常量等。 `RecordRenderState`：只记一条 render state 的当前值， 回放时逐条 `SetRenderState`。
#### `D3D9StateBlock::Capture`（方法）

```cpp
bool Capture(IDirect3DDevice9* device, D3DSTATEBLOCKTYPE type = D3DSBT_ALL)
```

捕获整块状态。

- 参数 `device`：设备。
- 参数 `type`：捕获粒度（ALL / VERTEXSTATE / PIXELSTATE）。
- 返回：成功返回 true。
#### `D3D9StateBlock::RecordRenderState`（方法）

```cpp
void RecordRenderState(IDirect3DDevice9* device, D3DRENDERSTATETYPE state)
```

只记录一条 render state 的当前值。

- 参数 `device`：设备。
- 参数 `state`：render state 枚举。
- 说明：为什么不用状态块：`IDirect3DStateBlock9` 只支持 D3DSBT_ALL / VERTEXSTATE / PIXELSTATE 三种粒度，无法"只捕获 D3DRS_ZENABLE"。 用它去近似会连带捕获几十条状态，回放时把调用方刚刚设置好的其它 状态一起冲掉，副作用远大于收益。这里改为读当前值做快照，回放时 只写这一条——行为只取决于 D3D9 的 Get/SetRenderState 本身，不依赖 驱动对状态块的具体实现（不同驱动对状态块内部保存哪些状态并不一致）。
#### `D3D9StateBlock::Apply`（方法）

```cpp
bool Apply(IDirect3DDevice9* device) const
```

回放捕获的状态与记录的 render state。

- 参数 `device`：设备。
- 返回：至少回放了一项且全部成功返回 true。
- 说明：先 Apply 状态块（若有），再逐条回放记录的 render state——单条记录 的优先级更高，因为它代表调用方明确要求恢复的那一条。
#### `D3D9StateBlock::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有原生状态块。

- 返回：有原生对象返回 true；只做了 RecordRenderState 时为 false。
#### `D3D9StateBlock::RecordedStateCount`（方法）

```cpp
UInt32 RecordedStateCount() const noexcept
```

已记录的 render state 条数。

- 返回：条数（同一个 state 重复记录只保留最后一次）。
#### `D3D9StateBlock::Reset`（方法）

```cpp
void Reset() noexcept
```

释放状态块与记录表。

#### `Capture`（方法）

```cpp
inline bool D3D9StateBlock::Capture(IDirect3DDevice9* device, D3DSTATEBLOCKTYPE type)
```

函数 `Capture`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `type`：输入参数 `type`。
- 返回：操作结果。
#### `RecordRenderState`（方法）

```cpp
inline void D3D9StateBlock::RecordRenderState(IDirect3DDevice9* device, D3DRENDERSTATETYPE state)
```

函数 `RecordRenderState`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `state`：输入参数 `state`。
- 返回：操作结果。
#### `Apply`（方法）

```cpp
inline bool D3D9StateBlock::Apply(IDirect3DDevice9* device) const
```

函数 `Apply`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 返回：操作结果。
#### `D3D9RenderTarget`（类型）

```cpp
class D3D9RenderTarget final {
```

离屏渲染目标（颜色纹理 + 可选深度表面 + 回读）。

- 说明：绑定/解绑不保存原目标：D3D9 的 GetRenderTarget 需要额外 AddRef 才能 长期持有，而"恢复到哪个目标"只有调用方知道（可能是交换链后备缓冲， 也可能是上一层渲染目标）。需要嵌套渲染时由调用方自行保存与恢复。
#### `D3D9RenderTarget::Create`（方法）

```cpp
bool Create(IDirect3DDevice9* device, UInt32 width, UInt32 height, D3DFORMAT format = D3DFMT_A8R8G8B8, bool withDepth = true)
```

创建离屏颜色目标。

- 参数 `device`：设备。
- 参数 `width`：宽（像素，必须 > 0）。
- 参数 `height`：高（像素，必须 > 0）。
- 参数 `format`：颜色格式，必须是 32 位 ARGB 系列才能回读。
- 参数 `withDepth`：是否附带深度模板表面。
- 返回：成功返回 true。
- 说明：颜色纹理固定建在 D3DPOOL_DEFAULT + D3DUSAGE_RENDERTARGET（D3D9 的 硬约束：渲染目标不能是 MANAGED 池）。深度表面用 D3DFMT_D24S8，它是 唯一在所有 HAL 上都被保证可用的深度模板格式。设备丢失后这些资源 全部失效，必须先 `Reset` 再重建。
#### `D3D9RenderTarget::Bind`（方法）

```cpp
bool Bind(IDirect3DDevice9* device, UInt32 targetIndex = 0)
```

把本目标绑定到指定索引，并把视口设成整张目标。

- 参数 `device`：设备。
- 参数 `targetIndex`：渲染目标索引（0..3）。
- 返回：成功返回 true。
#### `D3D9RenderTarget::Unbind`（方法）

```cpp
bool Unbind(IDirect3DDevice9* device)
```

解绑：把 0 号渲染目标与深度表面都置空。

- 参数 `device`：设备。
- 返回：两个调用都成功返回 true。
- 说明：置空之后设备不能继续绘制，调用方必须紧接着绑定一个有效目标 （通常是交换链的后备缓冲）。
#### `D3D9RenderTarget::Texture`（方法）

```cpp
IDirect3DTexture9* Texture() const noexcept
```

颜色纹理。

- 返回：指针；未创建时为空。
#### `D3D9RenderTarget::Surface`（方法）

```cpp
IDirect3DSurface9* Surface() const noexcept
```

颜色表面的 level-0（即绑定用的那个）。

- 返回：指针；未创建时为空。
#### `D3D9RenderTarget::DepthSurface`（方法）

```cpp
IDirect3DSurface9* DepthSurface() const noexcept
```

深度模板表面。

- 返回：指针；创建时未要求深度则为空。
#### `D3D9RenderTarget::Download`（方法）

```cpp
bool Download(IDirect3DDevice9* device, Collections::List<UInt32>& pixels) const
```

回读成 0xAARRGGBB 像素数组（行优先、紧密排列）。

- 参数 `device`：设备。
- 参数 `pixels`：输出：宽×高 个像素，按行优先排列。
- 返回：成功返回 true。
- 说明：路径是 GetRenderTargetData（GPU 侧 copy 到 SYSTEMMEM 中转表面）→ LockRect → 按 Pitch 逐行拷贝。直接对 DEFAULT 池表面 LockRect 是非法的， 这正是必须多一张中转表面的原因；中转表面每次调用都临时创建， 回读本身是调试/校验用途，不值得为它长期占用系统内存。 目标必须是 32 位 ARGB 系列格式，其它格式返回 false——0xAARRGGBB 这个 输出约定对 L8 / 浮点格式没有意义。
#### `D3D9RenderTarget::Reset`（方法）

```cpp
void Reset() noexcept
```

释放全部原生资源。

#### `D3D9RenderTarget::Width`（方法）

```cpp
UInt32 Width() const noexcept
```

宽。

- 返回：像素宽；未创建时为 0。
#### `D3D9RenderTarget::Height`（方法）

```cpp
UInt32 Height() const noexcept
```

高。

- 返回：像素高；未创建时为 0。
#### `Create`（方法）

```cpp
inline bool D3D9RenderTarget::Create(IDirect3DDevice9* device, UInt32 width, UInt32 height, D3DFORMAT format, bool withDepth)
```

函数 `Create`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 参数 `format`：输入参数 `format`。
- 参数 `withDepth`：输入参数 `withDepth`。
- 返回：操作结果。
#### `Bind`（方法）

```cpp
inline bool D3D9RenderTarget::Bind(IDirect3DDevice9* device, UInt32 targetIndex)
```

函数 `Bind`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `targetIndex`：输入参数 `targetIndex`。
- 返回：操作结果。
#### `Unbind`（方法）

```cpp
inline bool D3D9RenderTarget::Unbind(IDirect3DDevice9* device)
```

函数 `Unbind`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 返回：操作结果。
#### `Download`（方法）

```cpp
inline bool D3D9RenderTarget::Download(IDirect3DDevice9* device, Collections::List<UInt32>& pixels) const
```

函数 `Download`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `pixels`：输入参数 `pixels`。
- 返回：操作结果。
#### `D3D9OcclusionQuery`（类型）

```cpp
class D3D9OcclusionQuery final {
```

遮挡查询（统计通过深度测试的像素数）。

- 说明：D3D9 的查询结果天然滞后：驱动要等 GPU 真正执行到 END 才能给出计数， 因此 `TryGetPixels` 是"现在有就取、没有就等下次"的语义， 阻塞式等待必须由调用方自己控制（否则一次查询就可能卡住整个帧）。 查询对象与设备绑定，设备 Reset 后必须重建。
#### `D3D9OcclusionQuery::Create`（方法）

```cpp
bool Create(IDirect3DDevice9* device)
```

创建查询对象。

- 参数 `device`：设备。
- 返回：成功返回 true。
#### `D3D9OcclusionQuery::Begin`（方法）

```cpp
void Begin(IDirect3DDevice9* device)
```

开始统计（`D3DISSUE_BEGIN`）。

- 参数 `device`：设备。
- 说明：BEGIN 与 END 之间只能包含绘制调用；期间不能再开始第二次查询， 也不能插入 Present。嵌套使用必须用多个查询对象。
#### `D3D9OcclusionQuery::End`（方法）

```cpp
void End(IDirect3DDevice9* device)
```

结束统计（`D3DISSUE_END`）。

- 参数 `device`：设备。
#### `D3D9OcclusionQuery::TryGetPixels`（方法）

```cpp
bool TryGetPixels(UInt32& out) const
```

非阻塞取结果。

- 参数 `out`：输出：通过的像素数。
- 返回：本次拿到了结果返回 true。
- 说明：内部用 `D3DGETDATA_FLUSH`：它会顺手把驱动的命令缓冲推给 GPU， 否则在驱动攒批时永远拿不到 S_OK。返回值仍是 S_FALSE（未完成）或 设备丢失错误，此时不写 ，调用方应下一帧再试。
#### `D3D9OcclusionQuery::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否已创建。

- 返回：有原生对象返回 true。
#### `D3D9OcclusionQuery::Reset`（方法）

```cpp
void Reset() noexcept
```

释放查询对象。

#### `Create`（方法）

```cpp
inline bool D3D9OcclusionQuery::Create(IDirect3DDevice9* device)
```

函数 `Create`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 返回：操作结果。
#### `Begin`（方法）

```cpp
inline void D3D9OcclusionQuery::Begin(IDirect3DDevice9* device)
```

函数 `Begin`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 返回：操作结果。
#### `End`（方法）

```cpp
inline void D3D9OcclusionQuery::End(IDirect3DDevice9* device)
```

函数 `End`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 返回：操作结果。
#### `TryGetPixels`（方法）

```cpp
inline bool D3D9OcclusionQuery::TryGetPixels(UInt32& out) const
```

函数 `TryGetPixels`：按参数完成对应操作。

- 参数 `out`：输入参数 `out`。
- 返回：操作结果。
#### `D3D9ConstantInfo`（类型）

```cpp
struct D3D9ConstantInfo {
```

常量表里的一项。

- 说明：`Class` / `Type` 保留 D3DXPC_* / D3DXPT_* 的原始值，不在这里 翻译成枚举：本库不依赖 D3DX9，而这两个字段的语义（标量/向量/矩阵/对象， 以及基础类型）由着色器编译器决定，原样透出更利于调用方自己解释。
#### `D3D9ConstantInfo::Name`（字段）

```cpp
String Name
```

常量名（着色器里的标识符）。

#### `D3D9ConstantInfo::RegisterSet`（字段）

```cpp
String RegisterSet
```

寄存器集合名：由 `D3DXREGISTER_SET` 枚举翻译而来。

- 说明：取值 "bool" / "int" / "float" / "sampler"。这不是字节码里的字符串： 实测该字段是 2 字节枚举（0..3），块内并不存在 "float" 这样的文本。
#### `D3D9ConstantInfo::RegisterIndex`（字段）

```cpp
UInt32 RegisterIndex
```

起始寄存器索引（sampler 是 stage 号，其余是 c#/b#/i# 的 #）。

#### `D3D9ConstantInfo::RegisterCount`（字段）

```cpp
UInt32 RegisterCount
```

占用的寄存器个数（矩阵按 4 个/行）。

#### `D3D9ConstantInfo::Class`（字段）

```cpp
UInt32 Class
```

D3DXPC_* 原始值：0 标量、1 向量、2/3 矩阵行/列主序、4 对象、5 结构体。

#### `D3D9ConstantInfo::Type`（字段）

```cpp
UInt32 Type
```

D3DXPT_* 原始值：0 void、1 bool、2 int、3 float、4 string、5 texture 等。

#### `D3D9ConstantTable`（类型）

```cpp
class D3D9ConstantTable final {
```

着色器字节码里的常量表（CTAB）解析器。

- 说明：为什么自己解析：D3DXGetShaderConstantTable 属于 D3DX9，而 D3DX9 自 Vista 起不再随系统分发；本库的其他部分也都不链接 d3dx9_*.dll。CTAB 的布局是 稳定的公开事实，解析它只需要几十行边界检查。 二进制布局（全部小端，字段偏移均以 'CTAB' 之后那个 DWORD 为基准）： [0] DWORD Version 0xFFFE03xx = vs_3_0，0xFFFF03xx = ps_3_0 [4..] 指令令牌流，每条 = 1 + (token >> 24 & 0x0F) 个 DWORD 注释令牌：opcode 0xFFFE，负载长度 = (token >> 16) & 0x7FFF 个 DWORD 负载首 4 字节为 'CTAB' 时，后面就是常量表 CTAB 块（相对 'CTAB' 四字符；表中偏移均相对下面的表头起点）： +0 DWORD 'CTAB' -- 以下为表头（实测 Size = 28，即表头自身字节数）-- +0 DWORD Size 表头字节数（28），不是整块长度 +4 DWORD Creator 创建者字符串偏移 +8 DWORD Version 与首令牌相同 +12 DWORD Constants 常量个数 +16 DWORD ConstantInfo 常量信息数组偏移（实测 28，紧跟表头） +20 DWORD Flags +24 DWORD Target 目标名（"vs_3_0"）偏移 -- 常量信息数组，每项 20 字节 -- +0 DWORD Name 常量名字符串偏移 +4 WORD RegisterSet D3DXREGISTER_SET（0 bool / 1 int / 2 float / 3 sampler） +6 WORD RegisterIndex 起始寄存器号 +8 DWORD RegisterCount 寄存器个数 +12 DWORD TypeInfo 类型信息偏移 +16 DWORD Reserved -- TypeInfo（16 字节）-- +0 WORD Class +2 WORD Type +4..+10 四个 WORD（Rows/Columns/Elements/ StructMembers）+12 DWORD StructMemberInfo 偏移 上述 20 字节的常量信息项与"RegisterSet 是枚举"这两点，是用 d3dcompiler_47 编译 vs_3_0 后逐字节核对出来的；D3DX9 文档里 24 字节、 RegisterSet 为字符串偏移的说法与实际字节码不符。所有字符串都是 "偏移 + NUL 结尾"，没有长度字段，因此每个偏移都要校验，任何越界都必须 失败而不是继续读——损坏的字节码通常来自旧版编译器或被截断的文件， 静默读出乱码比直接报错难查得多。
#### `D3D9ConstantTable::Parse`（方法）

```cpp
static bool Parse(const void* bytecode, SizeType bytecodeSize, D3D9ConstantTable& out, String& error)
```

解析 vs_3_0 / ps_3_0 字节码里的 CTAB。

- 参数 `bytecode`：着色器字节码起始地址。
- 参数 `bytecodeSize`：字节码长度（字节）。
- 参数 `out`：输出：解析结果（失败时被清空）。
- 参数 `error`：输出：失败原因（中文、可直接展示）。
- 返回：成功返回 true。
- 说明：只接受 SM3 及以上（低 16 位的 major >= 3）：SM1/SM2 没有常量表注释块。 找不到 CTAB 也算失败——那说明字节码是 stripped 的（某些优化等级会 去掉注释），此时调用方必须自己记录常量名与寄存器映射。
#### `D3D9ConstantTable::Constants`（方法）

```cpp
const Collections::List<D3D9ConstantInfo>& Constants() const noexcept
```

解析出的常量列表。

- 返回：列表引用（按着色器声明顺序）。
#### `D3D9ConstantTable::TryFind`（方法）

```cpp
bool TryFind(const StringView& name, UInt32& registerIndex, UInt32& registerCount) const
```

按名字查常量所在的寄存器区间。

- 参数 `name`：常量名（区分大小写，与 HLSL 一致）。
- 参数 `registerIndex`：输出：起始寄存器。
- 参数 `registerCount`：输出：寄存器个数。
- 返回：找到返回 true。
#### `D3D9ConstantTable::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否解析成功过。

- 返回：成功解析返回 true。
#### `D3D9ConstantTable::Version`（方法）

```cpp
UInt32 Version() const noexcept
```

版本号原始值（例如 vs_3_0 的 0xFFFE0300）。

- 返回：版本令牌。
#### `D3D9ConstantTable::Target`（方法）

```cpp
const String& Target() const noexcept
```

目标名（例如 "vs_3_0"）；字节码未提供时为空。

- 返回：文本。
#### `D3D9ConstantTable::ToText`（方法）

```cpp
String ToText() const
```

渲染成多行文本（调试 / 日志用）。

- 返回：形如 `CTAB vs_3_0 (2 constants)` 加每个常量一行的文本。
#### `D3D9ConstantTable::Reset`（方法）

```cpp
void Reset() noexcept
```

清空解析结果。

#### `Parse`（方法）

```cpp
inline bool D3D9ConstantTable::Parse(const void* bytecode, SizeType bytecodeSize, D3D9ConstantTable& out, String& error)
```

函数 `Parse`：按参数完成对应操作。

- 参数 `bytecode`：输入参数 `bytecode`。
- 参数 `bytecodeSize`：输入参数 `bytecodeSize`。
- 参数 `out`：输入参数 `out`。
- 参数 `error`：输入参数 `error`。
- 返回：操作结果。
#### `ParseBlock`（方法）

```cpp
inline bool D3D9ConstantTable::ParseBlock(const UInt8* block, SizeType blockSize, D3D9ConstantTable& out, String& error)
```

函数 `ParseBlock`：按参数完成对应操作。

- 参数 `block`：输入参数 `block`。
- 参数 `blockSize`：输入参数 `blockSize`。
- 参数 `out`：输入参数 `out`。
- 参数 `error`：输入参数 `error`。
- 返回：操作结果。
#### `TryFind`（方法）

```cpp
inline bool D3D9ConstantTable::TryFind(const StringView& name, UInt32& registerIndex, UInt32& registerCount) const
```

函数 `TryFind`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `registerIndex`：输入参数 `registerIndex`。
- 参数 `registerCount`：输入参数 `registerCount`。
- 返回：操作结果。
#### `ToText`（方法）

```cpp
inline String D3D9ConstantTable::ToText() const
```

函数 `ToText`：按参数完成对应操作。

- 返回：操作结果。
#### `D3D9MultisampleHelper`（类型）

```cpp
class D3D9MultisampleHelper final {
```

多重采样能力查询与交换链参数协商。

- 说明：D3D9 没有"随便给个采样数，驱动自己挑"的机制：能否用 4x 取决于 (适配器, 设备类型, 后台缓冲格式, 窗口/全屏) 这个四元组，必须逐个查询。 另外多重采样只在 D3DSWAPEFFECT_DISCARD 的交换链上合法。
#### `D3D9MultisampleHelper::SupportsMultisample`（方法）

```cpp
static bool SupportsMultisample(IDirect3D9* d3d, UINT adapter, D3DDEVTYPE type, D3DFORMAT format, D3DMULTISAMPLE_TYPE requested, DWORD& qualityLevels)
```

查询设备对给定格式支持的多采样类型。

- 参数 `d3d`：IDirect3D9。
- 参数 `adapter`：适配器序号。
- 参数 `type`：设备类型（HAL / REF）。
- 参数 `format`：后台缓冲格式。
- 参数 `requested`：请求的多采样类型。
- 参数 `qualityLevels`：输出：该类型可用的质量级别数（0 表示不可用）。
- 返回：支持返回 true。
#### `D3D9MultisampleHelper::ApplyToPresentParameters`（方法）

```cpp
static void ApplyToPresentParameters(IDirect3D9* d3d, UINT adapter, D3DDEVTYPE type, D3DPRESENT_PARAMETERS& params, D3DMULTISAMPLE_TYPE requested)
```

在 present params 上设置多采样（不支持时退化为 NONE）。

- 参数 `d3d`：IDirect3D9。
- 参数 `adapter`：适配器序号。
- 参数 `type`：设备类型。
- 参数 `params`：present params（就地修改）。
- 参数 `requested`：请求的多采样类型。
- 说明：交换链不是 D3DSWAPEFFECT_DISCARD 时强制 NONE：D3D9 明确禁止在 flip/copy 交换链上开多重采样，硬设会让 CreateDevice 失败。
#### `SupportsMultisample`（方法）

```cpp
inline bool D3D9MultisampleHelper::SupportsMultisample(IDirect3D9* d3d, UINT adapter, D3DDEVTYPE type, D3DFORMAT format, D3DMULTISAMPLE_TYPE requested, DWORD& qualityLevels)
```

函数 `SupportsMultisample`：按参数完成对应操作。

- 参数 `d3d`：输入参数 `d3d`。
- 参数 `adapter`：输入参数 `adapter`。
- 参数 `type`：输入参数 `type`。
- 参数 `format`：输入参数 `format`。
- 参数 `requested`：输入参数 `requested`。
- 参数 `qualityLevels`：输入参数 `qualityLevels`。
- 返回：操作结果。
#### `ApplyToPresentParameters`（方法）

```cpp
inline void D3D9MultisampleHelper::ApplyToPresentParameters( IDirect3D9* d3d, UINT adapter, D3DDEVTYPE type, D3DPRESENT_PARAMETERS& params, D3DMULTISAMPLE_TYPE requested)
```

函数 `ApplyToPresentParameters`：按参数完成对应操作。

- 参数 `d3d`：输入参数 `d3d`。
- 参数 `adapter`：输入参数 `adapter`。
- 参数 `type`：输入参数 `type`。
- 参数 `params`：输入参数 `params`。
- 参数 `requested`：输入参数 `requested`。
- 返回：操作结果。
#### `D3D9DeviceLostGuard`（类型）

```cpp
class D3D9DeviceLostGuard final {
```

设备丢失判定与重置。

- 说明：典型循环：每帧开头 `Check`；返回 'O' 就正常渲染，'L' 就 睡一会儿再查（不能 Reset），'R' 则先释放所有 D3DPOOL_DEFAULT 资源， 再 `Reset`，然后重建资源并重新上传 MANAGED 以外的内容。
#### `D3D9DeviceLostGuard::Check`（方法）

```cpp
static char Check(IDirect3DDevice9* device)
```

查询设备协作级别。

- 参数 `device`：设备。
- 返回：'O' 正常可绘制；'R' 需要 Reset；'L' 已丢失，只能等待（含设备为空 或其它未预期错误，此时同样不能 Reset）。
#### `D3D9DeviceLostGuard::Reset`（方法）

```cpp
static bool Reset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS& params)
```

Reset 设备并把后备缓冲清干净。

- 参数 `device`：设备。
- 参数 `params`：present params（需与当前窗口/交换链一致）。
- 返回：Reset 成功返回 true。
- 说明：Reset 会销毁所有 D3DPOOL_DEFAULT 资源并把状态机复位，本函数不做 资源重建（那需要知道资源清单）。Reset 之后这里只清一次颜色缓冲， 避免调用方在重建完成前看到上一帧的残留。
#### `D3D9DeviceLostGuard::DescribeHresult`（方法）

```cpp
static String DescribeHresult(long hresult)
```

把 HRESULT 变成可读文本（错误码名称 + 十六进制）。

- 参数 `hresult`：HRESULT（按 32 位看）。
- 返回：文本，例如 `D3DERR_DEVICELOST (0x88760868)`。
#### `Check`（方法）

```cpp
inline char D3D9DeviceLostGuard::Check(IDirect3DDevice9* device)
```

函数 `Check`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 返回：操作结果。
#### `Reset`（方法）

```cpp
inline bool D3D9DeviceLostGuard::Reset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS& params)
```

函数 `Reset`：按参数完成对应操作。

- 参数 `device`：输入参数 `device`。
- 参数 `params`：输入参数 `params`。
- 返回：操作结果。
#### `DescribeHresult`（方法）

```cpp
inline String D3D9DeviceLostGuard::DescribeHresult(long hresult)
```

函数 `DescribeHresult`：按参数完成对应操作。

- 参数 `hresult`：输入参数 `hresult`。
- 返回：操作结果。
## ASL/Graphics/Direct3D9/D3D9Backend.h

#### `ComPtr`（别名）

```cpp
using ComPtr = ASL::Graphics::Com::ComPtr<T>
```

COM 智能指针（共用实现见 `Graphics/Com/ComPtr.h`）。

- 类型参数 `T`：COM 接口类型。
#### `ASL::Graphics::Com::Hex`（别名）

```cpp
using ASL::Graphics::Com::Hex
```

十六进制文本（实现在 Graphics/Com/ComPtr.h）。

#### `ASL::Graphics::Com::ThrowIfFailed`（别名）

```cpp
using ASL::Graphics::Com::ThrowIfFailed
```

HRESULT 检查（实现在 Graphics/Com/ComPtr.h）。

#### `ToD3DFormat`（方法）

```cpp
inline D3DFORMAT ToD3DFormat(Format format) noexcept
```

D3D9 纹理格式映射。

- 参数 `format`：中立格式。
- 返回：D3D9 格式；不支持返回 D3DFMT_UNKNOWN。
#### `ToDeclType`（方法）

```cpp
inline D3DDECLTYPE ToDeclType(Format format) noexcept
```

D3D9 顶点元素类型映射。

- 参数 `format`：中立格式。
- 返回：声明类型；不支持返回 D3DDECLTYPE_UNUSED。
#### `EqualsIgnoreCase`（方法）

```cpp
inline bool EqualsIgnoreCase(const char* left, const char* right) noexcept
```

不区分大小写的字符串相等（语义名比较）。

- 参数 `left`：左。
- 参数 `right`：右。
- 返回：相等返回 true。
#### `MapSemantic`（方法）

```cpp
inline bool MapSemantic(const char* semantic, UInt32 index, D3DDECLUSAGE& usage, BYTE& usageIndex) noexcept
```

把中立语义名映射到 D3DDECLUSAGE。

- 参数 `semantic`：语义名。
- 参数 `index`：语义索引。
- 参数 `usage`：输出：用途。
- 参数 `usageIndex`：输出：用途索引。
- 返回：支持返回 true。
- 说明：D3D9 的用途枚举是封闭的，没有 D3D11 那样的自定义语义字符串。 UiRenderer 使用的 PARAMS / EXTRA 在这里固定借 TEXCOORD1 / TEXCOORD2， 配套的 SM3 着色器（UiRenderer 的 kHlslSm3Vertex）按同一别名声明。
#### `ToMultisampleType`（方法）

```cpp
inline D3DMULTISAMPLE_TYPE ToMultisampleType(UInt32 samples) noexcept
```

采样数映射到 D3D9 的多重采样类型。

- 参数 `samples`：采样数。
- 返回：类型；不支持返回 D3DMULTISAMPLE_NONE。
#### `ToD3DColor`（方法）

```cpp
inline D3DCOLOR ToD3DColor(const Color& color) noexcept
```

D3DCOLOR 打包（0xAARRGGBB）。

- 参数 `color`：颜色。
- 返回：D3DCOLOR。
#### `HiddenWindowClass`（方法）

```cpp
inline const char* HiddenWindowClass() noexcept
```

D3D9 设备工厂的隐藏窗口类名。

#### `HiddenWindowProc`（方法）

```cpp
inline LRESULT CALLBACK HiddenWindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
```

隐藏窗口的窗口过程（什么都不做）。

- 参数 `window`：窗口。
- 参数 `message`：消息。
- 参数 `wparam`：参数。
- 参数 `lparam`：参数。
- 返回：默认处理结果。
#### `D3D9Buffer`（方法）

```cpp
D3D9Buffer(BufferDesc desc, Detail::ComPtr<IDirect3DVertexBuffer9> vertexBuffer, Detail::ComPtr<IDirect3DIndexBuffer9> indexBuffer) noexcept : desc(desc) , vertexBuffer(std::move(vertexBuffer)) , indexBuffer(std::move(indexBuffer))
```

构造顶点/索引缓冲。

- 参数 `desc`：描述。
- 参数 `vertexBuffer`：顶点缓冲（可为空）。
- 参数 `indexBuffer`：索引缓冲（可为空）。
#### `D3D9Buffer`（方法）

```cpp
explicit D3D9Buffer(BufferDesc desc) : desc(desc) , shadow(desc.Size, 0)
```

构造常量缓冲（无 GPU 对象）。

- 参数 `desc`：描述。
#### `Desc`（方法）

```cpp
const BufferDesc& Desc() const noexcept override
```

描述。

- 返回：描述。
#### `Update`（方法）

```cpp
bool Update(const void* data, SizeType size, SizeType offset = 0) override
```

更新内容。

- 参数 `data`：源数据。
- 参数 `size`：字节数。
- 参数 `offset`：目标偏移。
- 返回：成功返回 true。
#### `VertexRaw`（方法）

```cpp
IDirect3DVertexBuffer9* VertexRaw() const noexcept
```

顶点缓冲原生指针。

- 返回：指针（可为空）。
#### `IndexRaw`（方法）

```cpp
IDirect3DIndexBuffer9* IndexRaw() const noexcept
```

索引缓冲原生指针。

- 返回：指针（可为空）。
#### `Shadow`（方法）

```cpp
const std::vector<UInt8>& Shadow() const noexcept
```

常量缓冲的影子数据（仅 Constant 类型有意义）。

- 返回：字节数组。
#### `NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

原生指针（顶点/索引缓冲）。

- 返回：指针。
#### `desc`（字段）

```cpp
BufferDesc desc
```

字段 `desc`：保存所属类型的状态。

#### `vertexBuffer`（字段）

```cpp
Detail::ComPtr<IDirect3DVertexBuffer9> vertexBuffer
```

字段 `vertexBuffer`：保存所属类型的状态。

#### `indexBuffer`（字段）

```cpp
Detail::ComPtr<IDirect3DIndexBuffer9> indexBuffer
```

字段 `indexBuffer`：保存所属类型的状态。

#### `D3D9Texture`（类型）

```cpp
class D3D9Texture final : public ITexture {
```

D3D9 纹理。

- 说明：三种来源：纹理对象（level 0 surface）、深度模板 surface、交换链后台缓冲 surface。三者统一暴露 `Surface()`，因为 D3D9 的渲染目标绑定、 回读与 StretchRect 都只认 IDirect3DSurface9。
#### `D3D9Texture::D3D9Texture`（方法）

```cpp
D3D9Texture(TextureDesc desc, Detail::ComPtr<IDirect3DTexture9> texture, Detail::ComPtr<IDirect3DSurface9> surface, D3DFORMAT nativeFormat) noexcept : desc(desc) , texture(std::move(texture)) , surface(std::move(surface)) , nativeFormat(nativeFormat)
```

由纹理对象构造（缓存 level-0 surface）。

- 参数 `desc`：描述。
- 参数 `texture`：纹理。
- 参数 `surface`：level-0 surface。
- 参数 `nativeFormat`：原生格式。
#### `D3D9Texture::D3D9Texture`（方法）

```cpp
D3D9Texture(TextureDesc desc, Detail::ComPtr<IDirect3DSurface9> surface, D3DFORMAT nativeFormat) noexcept : desc(desc) , surface(std::move(surface)) , nativeFormat(nativeFormat)
```

由裸 surface 构造（深度的 surface / 交换链后台缓冲）。

- 参数 `desc`：描述。
- 参数 `surface`：surface。
- 参数 `nativeFormat`：原生格式。
#### `D3D9Texture::Desc`（方法）

```cpp
const TextureDesc& Desc() const noexcept override
```

描述。

- 返回：描述。
#### `D3D9Texture::Surface`（方法）

```cpp
IDirect3DSurface9* Surface() const noexcept
```

level-0 surface。

- 返回：指针（可能为空）。
#### `D3D9Texture::Raw`（方法）

```cpp
IDirect3DTexture9* Raw() const noexcept
```

纹理对象（surface-only 时为空）。

- 返回：指针。
#### `D3D9Texture::NativeFormat`（方法）

```cpp
D3DFORMAT NativeFormat() const noexcept
```

原生格式。

- 返回：D3D9 格式。
#### `D3D9Texture::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

原生指针（优先返回纹理对象）。

- 返回：指针。
#### `D3D9Shader`（类型）

```cpp
class D3D9Shader final : public IShader {
```

D3D9 着色器（VS 3.0 / PS 3.0）。

#### `D3D9Shader::D3D9Shader`（方法）

```cpp
D3D9Shader(Detail::ComPtr<IDirect3DVertexShader9> shader) noexcept : vertexShader(std::move(shader))
```

构造顶点着色器。

- 参数 `shader`：对象。
#### `D3D9Shader::D3D9Shader`（方法）

```cpp
D3D9Shader(Detail::ComPtr<IDirect3DPixelShader9> shader) noexcept : pixelShader(std::move(shader))
```

构造像素着色器。

- 参数 `shader`：对象。
#### `D3D9Shader::Stage`（方法）

```cpp
ShaderStage Stage() const noexcept override
```

阶段。

- 返回：阶段。
#### `D3D9Shader::VertexRaw`（方法）

```cpp
IDirect3DVertexShader9* VertexRaw() const noexcept
```

顶点着色器原生指针。

- 返回：指针（像素着色器时为空）。
#### `D3D9Shader::PixelRaw`（方法）

```cpp
IDirect3DPixelShader9* PixelRaw() const noexcept
```

像素着色器原生指针。

- 返回：指针（顶点着色器时为空）。
#### `D3D9Shader::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

原生指针。

- 返回：指针。
#### `D3D9Pipeline`（类型）

```cpp
class D3D9Pipeline final : public IPipeline {
```

D3D9 管线。

#### `D3D9Pipeline::D3D9Pipeline`（方法）

```cpp
D3D9Pipeline(PipelineDesc desc, IDirect3DDevice9* device) : desc(std::move(desc))
```

构造。

- 参数 `desc`：描述（着色器以 IShader* 放入 const void* 字段）。
- 参数 `device`：设备（用于创建顶点声明）。
#### `D3D9Pipeline::Desc`（方法）

```cpp
const PipelineDesc& Desc() const noexcept override
```

描述。

- 返回：描述。
#### `D3D9Pipeline::Declaration`（方法）

```cpp
IDirect3DVertexDeclaration9* Declaration() const noexcept
```

顶点声明。

- 返回：指针（可为空）。
#### `D3D9Pipeline::VertexShaderRaw`（方法）

```cpp
IDirect3DVertexShader9* VertexShaderRaw() const noexcept
```

顶点着色器。

- 返回：指针。
#### `D3D9Pipeline::PixelShaderRaw`（方法）

```cpp
IDirect3DPixelShader9* PixelShaderRaw() const noexcept
```

像素着色器。

- 返回：指针。
#### `D3D9Pipeline::ApplyStates`（方法）

```cpp
void ApplyStates(IDirect3DDevice9* device) const noexcept
```

把本管线的固定状态写入设备（D3D9 没有 PSO，只能逐个设）。

- 参数 `device`：设备。
#### `D3D9Pipeline::Bind`（方法）

```cpp
void Bind(IDirect3DDevice9* device) const noexcept
```

把着色器与顶点声明绑定到设备。

- 参数 `device`：设备。
#### `D3D9CommandList`（类型）

```cpp
class D3D9CommandList final : public ICommandList {
```

D3D9 命令列表：所有调用立即作用到设备（D3D9 没有延迟录制）。

#### `D3D9CommandList::D3D9CommandList`（方法）

```cpp
explicit D3D9CommandList(Detail::ComPtr<IDirect3DDevice9> device) noexcept : device(std::move(device))
```

构造。

- 参数 `device`：原生设备（本对象持有引用）。
#### `D3D9CommandList::BeginRenderPass`（方法）

```cpp
void BeginRenderPass(const RenderPassDesc& desc) override
```

开始渲染通道。

- 参数 `desc`：通道参数。
#### `D3D9CommandList::EndRenderPass`（方法）

```cpp
void EndRenderPass() override
```

结束渲染通道。

#### `D3D9CommandList::SetPipeline`（方法）

```cpp
void SetPipeline(IPipeline* pipeline) override
```

绑定管线。

- 参数 `pipeline`：管线。
#### `D3D9CommandList::SetViewport`（方法）

```cpp
void SetViewport(const Viewport& viewport) override
```

设置视口。

- 参数 `viewport`：视口。
#### `D3D9CommandList::SetScissor`（方法）

```cpp
void SetScissor(const RectI& rect) override
```

设置裁剪矩形。

- 参数 `rect`：矩形。
#### `D3D9CommandList::SetVertexBuffer`（方法）

```cpp
void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0) override
```

绑定顶点缓冲。

- 参数 `buffer`：缓冲。
- 参数 `offset`：偏移。
#### `D3D9CommandList::SetIndexBuffer`（方法）

```cpp
void SetIndexBuffer(IBuffer* buffer, IndexFormat format) override
```

绑定索引缓冲。

- 参数 `buffer`：缓冲。
- 参数 `format`：格式。
#### `D3D9CommandList::SetConstantBuffer`（方法）

```cpp
void SetConstantBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
```

记录常量缓冲（绘制时上传到寄存器）。

- 参数 `stage`：阶段。
- 参数 `slot`：槽位。
- 参数 `buffer`：缓冲。
#### `D3D9CommandList::SetTexture`（方法）

```cpp
void SetTexture(ShaderStage stage, UInt32 slot, ITexture* texture) override
```

绑定纹理。

- 参数 `stage`：阶段。
- 参数 `slot`：槽位。
- 参数 `texture`：纹理。
#### `D3D9CommandList::SetSampler`（方法）

```cpp
void SetSampler(ShaderStage stage, UInt32 slot, const SamplerDesc& sampler) override
```

设置采样器状态。

- 参数 `stage`：阶段。
- 参数 `slot`：槽位。
- 参数 `sampler`：描述。
#### `D3D9CommandList::Draw`（方法）

```cpp
void Draw(UInt32 vertexCount, UInt32 firstVertex = 0) override
```

绘制。

- 参数 `vertexCount`：顶点数。
- 参数 `firstVertex`：起始顶点。
#### `D3D9CommandList::DrawIndexed`（方法）

```cpp
void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0, Int32 baseVertex = 0) override
```

索引绘制。

- 参数 `indexCount`：索引数。
- 参数 `firstIndex`：起始索引。
- 参数 `baseVertex`：基顶点。
#### `D3D9CommandList::CopyTexture`（方法）

```cpp
void CopyTexture(ITexture* destination, ITexture* source) override
```

StretchRect 复制（仅限 DEFAULT 池的 surface）。

- 参数 `destination`：目标纹理。
- 参数 `source`：源纹理。
#### `D3D9CommandList::Flush`（方法）

```cpp
void Flush() override
```

提交（D3D9 是立即模式，这里只结束场景）。

#### `D3D9SwapChain`（类型）

```cpp
class D3D9SwapChain final : public ISwapChain {
```

D3D9 交换链（附加交换链，绑定窗口）。

#### `D3D9SwapChain::D3D9SwapChain`（方法）

```cpp
D3D9SwapChain(Detail::ComPtr<IDirect3DDevice9> device, Detail::ComPtr<IDirect3DSwapChain9> swapChain, const D3DPRESENT_PARAMETERS& parameters, UInt32 width, UInt32 height) : device(std::move(device)) , swapChain(std::move(swapChain)) , parameters(parameters)
```

构造。

- 参数 `device`：原生设备（持有引用）。
- 参数 `swapChain`：交换链。
- 参数 `width`：宽。
- 参数 `height`：高。
#### `D3D9SwapChain::Present`（方法）

```cpp
void Present(bool vsync = true) override
```

呈现。

- 参数 `vsync`：是否垂直同步。
#### `D3D9SwapChain::Resize`（方法）

```cpp
void Resize(UInt32 width, UInt32 height) override
```

调整尺寸。

- 参数 `width`：宽。
- 参数 `height`：高。
#### `D3D9SwapChain::BackBuffer`（方法）

```cpp
ITexture* BackBuffer() override
```

后台缓冲。

- 返回：纹理。
#### `D3D9SwapChain::Width`（方法）

```cpp
UInt32 Width() const noexcept override
```

宽。

- 返回：像素。
#### `D3D9SwapChain::Height`（方法）

```cpp
UInt32 Height() const noexcept override
```

高。

- 返回：像素。
#### `D3D9SwapChain::Raw`（方法）

```cpp
IDirect3DSwapChain9* Raw() const noexcept
```

原生交换链。

- 返回：指针。
#### `D3D9Device`（类型）

```cpp
class D3D9Device final : public IGraphicsDevice {
```

D3D9 图形设备。

#### `D3D9Device::D3D9Device`（方法）

```cpp
D3D9Device(const DeviceCreateOptions& options, String* errorText)
```

构造并创建原生设备。

- 参数 `options`：创建选项。
- 参数 `errorText`：失败时的错误文本。
#### `D3D9Device::~D3D9Device`（方法）

```cpp
~D3D9Device() override
```

析构：按依赖顺序释放。

#### `D3D9Device::Info`（方法）

```cpp
const AdapterInfo& Info() const noexcept override
```

适配器信息。

- 返回：信息。
#### `D3D9Device::BackendName`（方法）

```cpp
const char* BackendName() const noexcept override
```

后端名称。

- 返回：静态字符串。
#### `D3D9Device::Language`（方法）

```cpp
ShaderLanguage Language() const noexcept override
```

着色器语言（D3D9 是 HLSL SM3）。

- 返回：语言。
#### `D3D9Device::CreateBuffer`（方法）

```cpp
Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) override
```

创建缓冲。

- 参数 `desc`：描述。
- 参数 `initialData`：初始数据。
- 返回：缓冲。
#### `D3D9Device::CreateTexture`（方法）

```cpp
Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData = nullptr) override
```

创建纹理。

- 参数 `desc`：描述。
- 参数 `initialData`：初始像素。
- 返回：纹理。
#### `D3D9Device::CreateShader`（方法）

```cpp
Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode, SizeType size) override
```

用字节码创建着色器。

- 参数 `stage`：阶段。
- 参数 `bytecode`：字节码。
- 参数 `size`：字节数。
- 返回：着色器。
#### `D3D9Device::CompileShader`（方法）

```cpp
Ref<IShader> CompileShader(ShaderStage stage, const char* source, const char* entryPoint, const char* profile, String* errorText = nullptr) override
```

从源码编译着色器。

- 参数 `stage`：阶段。
- 参数 `source`：HLSL 源码。
- 参数 `entryPoint`：入口。
- 参数 `profile`：配置（vs_3_0 / ps_3_0）。
- 参数 `errorText`：失败日志。
- 返回：着色器。
#### `D3D9Device::CreatePipeline`（方法）

```cpp
Ref<IPipeline> CreatePipeline(const PipelineDesc& desc) override
```

创建管线。

- 参数 `desc`：描述。
- 返回：管线。
#### `D3D9Device::CreateCommandList`（方法）

```cpp
Ref<ICommandList> CreateCommandList() override
```

创建命令列表。

- 返回：命令列表。
#### `D3D9Device::CreateSwapChain`（方法）

```cpp
Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height) override
```

创建交换链。

- 参数 `nativeWindow`：HWND。
- 参数 `width`：宽。
- 参数 `height`：高。
- 返回：交换链。
#### `D3D9Device::ReadTexture`（方法）

```cpp
bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override
```

把纹理读回 CPU（RGBA8 紧密排列）。

- 参数 `texture`：纹理。
- 参数 `pixels`：输出。
- 返回：成功返回 true。
#### `D3D9Device::SupportsFeature`（方法）

```cpp
bool SupportsFeature(Feature feature) const noexcept override
```

查询后端能力。

- 参数 `feature`：能力项。
- 返回：D3D9 已实现的能力。
#### `D3D9Device::ResolveTexture`（方法）

```cpp
bool ResolveTexture(ITexture* destination, ITexture* source) override
```

把多重采样源解析到单采样目标（StretchRect 顺带完成 resolve）。

- 参数 `destination`：目标（单采样）。
- 参数 `source`：源（多重采样）。
- 返回：成功返回 true。
#### `D3D9Device::WaitForIdle`（方法）

```cpp
void WaitForIdle() override
```

等待 GPU 完成（D3D9 的 event query 是最可靠的等待方式）。

#### `D3D9Device::Raw`（方法）

```cpp
IDirect3DDevice9* Raw() const noexcept
```

原生设备。

- 返回：指针。
#### `D3D9Device::RawDirect3D`（方法）

```cpp
IDirect3D9* RawDirect3D() const noexcept
```

原生 D3D9 接口。

- 返回：指针。
#### `CreateD3D9Device`（方法）

```cpp
inline Ref<IGraphicsDevice> CreateD3D9Device(const DeviceCreateOptions& options, String* errorText)
```

创建 D3D9 设备。

- 参数 `options`：选项。
- 参数 `errorText`：失败文本。
- 返回：设备；失败返回空。
## ASL/Graphics/OpenGL/Gl46.h

#### `GlEnum`（别名）

```cpp
using GlEnum = unsigned int
```

别名 `GlEnum`：等价于声明中的目标类型。

#### `GlUint`（别名）

```cpp
using GlUint = unsigned int
```

别名 `GlUint`：等价于声明中的目标类型。

#### `GlInt`（别名）

```cpp
using GlInt = int
```

别名 `GlInt`：等价于声明中的目标类型。

#### `GlSizei`（别名）

```cpp
using GlSizei = int
```

别名 `GlSizei`：等价于声明中的目标类型。

#### `GlBoolean`（别名）

```cpp
using GlBoolean = unsigned char
```

别名 `GlBoolean`：等价于声明中的目标类型。

#### `GlFloat`（别名）

```cpp
using GlFloat = float
```

别名 `GlFloat`：等价于声明中的目标类型。

#### `GlBitfield`（别名）

```cpp
using GlBitfield = unsigned int
```

别名 `GlBitfield`：等价于声明中的目标类型。

#### `GlSizeiptr`（别名）

```cpp
using GlSizeiptr = std::ptrdiff_t
```

别名 `GlSizeiptr`：等价于声明中的目标类型。

#### `GlIntptr`（别名）

```cpp
using GlIntptr = std::ptrdiff_t
```

别名 `GlIntptr`：等价于声明中的目标类型。

#### `GlChar`（别名）

```cpp
using GlChar = char
```

别名 `GlChar`：等价于声明中的目标类型。

#### `GlUint64`（别名）

```cpp
using GlUint64 = unsigned long long
```

别名 `GlUint64`：等价于声明中的目标类型。

#### `GlSync`（别名）

```cpp
using GlSync = void*
```

GLsync 在 ABI 上是不透明指针；只用于 glFenceSync / glClientWaitSync 往返传递。

#### `Vendor`（字段）

```cpp
constexpr GlEnum Vendor = 0x1F00u
```

字段 `Vendor`：保存所属类型的状态。

#### `Renderer`（字段）

```cpp
constexpr GlEnum Renderer = 0x1F01u
```

字段 `Renderer`：保存所属类型的状态。

#### `Version`（字段）

```cpp
constexpr GlEnum Version = 0x1F02u
```

字段 `Version`：保存所属类型的状态。

#### `Extensions`（字段）

```cpp
constexpr GlEnum Extensions = 0x1F03u
```

字段 `Extensions`：保存所属类型的状态。

#### `ShadingLanguageVersion`（字段）

```cpp
constexpr GlEnum ShadingLanguageVersion = 0x8B8Cu
```

字段 `ShadingLanguageVersion`：保存所属类型的状态。

#### `MajorVersion`（字段）

```cpp
constexpr GlEnum MajorVersion = 0x821Bu
```

字段 `MajorVersion`：保存所属类型的状态。

#### `MinorVersion`（字段）

```cpp
constexpr GlEnum MinorVersion = 0x821Cu
```

字段 `MinorVersion`：保存所属类型的状态。

#### `NumExtensions`（字段）

```cpp
constexpr GlEnum NumExtensions = 0x821Du
```

字段 `NumExtensions`：保存所属类型的状态。

#### `MaxShaderStorageBlockSize`（字段）

```cpp
constexpr GlEnum MaxShaderStorageBlockSize = 0x90DEu
```

字段 `MaxShaderStorageBlockSize`：保存所属类型的状态。

#### `MaxComputeWorkGroupInvocations`（字段）

```cpp
constexpr GlEnum MaxComputeWorkGroupInvocations = 0x90EBu
```

字段 `MaxComputeWorkGroupInvocations`：保存所属类型的状态。

#### `MaxComputeWorkGroupCount`（字段）

```cpp
constexpr GlEnum MaxComputeWorkGroupCount = 0x91BEu
```

字段 `MaxComputeWorkGroupCount`：保存所属类型的状态。

#### `MaxComputeWorkGroupSize`（字段）

```cpp
constexpr GlEnum MaxComputeWorkGroupSize = 0x91BFu
```

字段 `MaxComputeWorkGroupSize`：保存所属类型的状态。

#### `MaxTextureSize`（字段）

```cpp
constexpr GlEnum MaxTextureSize = 0x0D33u
```

字段 `MaxTextureSize`：保存所属类型的状态。

#### `MaxSamples`（字段）

```cpp
constexpr GlEnum MaxSamples = 0x8D57u
```

字段 `MaxSamples`：保存所属类型的状态。

#### `MaxTextureMaxAnisotropy`（字段）

```cpp
constexpr GlEnum MaxTextureMaxAnisotropy = 0x84FFu
```

4.6 核心化后的各向异性上限查询名（与 GL_TEXTURE_MAX_ANISOTROPY 同值）。

#### `NoError`（字段）

```cpp
constexpr GlEnum NoError = 0x0000u
```

字段 `NoError`：保存所属类型的状态。

#### `InvalidEnum`（字段）

```cpp
constexpr GlEnum InvalidEnum = 0x0500u
```

字段 `InvalidEnum`：保存所属类型的状态。

#### `InvalidValue`（字段）

```cpp
constexpr GlEnum InvalidValue = 0x0501u
```

字段 `InvalidValue`：保存所属类型的状态。

#### `InvalidOperation`（字段）

```cpp
constexpr GlEnum InvalidOperation = 0x0502u
```

字段 `InvalidOperation`：保存所属类型的状态。

#### `OutOfMemory`（字段）

```cpp
constexpr GlEnum OutOfMemory = 0x0505u
```

字段 `OutOfMemory`：保存所属类型的状态。

#### `Triangles`（字段）

```cpp
constexpr GlEnum Triangles = 0x0004u
```

字段 `Triangles`：保存所属类型的状态。

#### `Float`（字段）

```cpp
constexpr GlEnum Float = 0x1406u
```

字段 `Float`：保存所属类型的状态。

#### `UnsignedByte`（字段）

```cpp
constexpr GlEnum UnsignedByte = 0x1401u
```

字段 `UnsignedByte`：保存所属类型的状态。

#### `Rgba`（字段）

```cpp
constexpr GlEnum Rgba = 0x1908u
```

字段 `Rgba`：保存所属类型的状态。

#### `Rgba8`（字段）

```cpp
constexpr GlEnum Rgba8 = 0x8058u
```

字段 `Rgba8`：保存所属类型的状态。

#### `Texture2d`（字段）

```cpp
constexpr GlEnum Texture2d = 0x0DE1u
```

字段 `Texture2d`：保存所属类型的状态。

#### `Texture0`（字段）

```cpp
constexpr GlEnum Texture0 = 0x84C0u
```

字段 `Texture0`：保存所属类型的状态。

#### `TextureMinFilter`（字段）

```cpp
constexpr GlEnum TextureMinFilter = 0x2801u
```

字段 `TextureMinFilter`：保存所属类型的状态。

#### `TextureMagFilter`（字段）

```cpp
constexpr GlEnum TextureMagFilter = 0x2800u
```

字段 `TextureMagFilter`：保存所属类型的状态。

#### `TextureWrapS`（字段）

```cpp
constexpr GlEnum TextureWrapS = 0x2802u
```

字段 `TextureWrapS`：保存所属类型的状态。

#### `TextureWrapT`（字段）

```cpp
constexpr GlEnum TextureWrapT = 0x2803u
```

字段 `TextureWrapT`：保存所属类型的状态。

#### `Nearest`（字段）

```cpp
constexpr GlEnum Nearest = 0x2600u
```

字段 `Nearest`：保存所属类型的状态。

#### `Linear`（字段）

```cpp
constexpr GlEnum Linear = 0x2601u
```

字段 `Linear`：保存所属类型的状态。

#### `ClampToEdge`（字段）

```cpp
constexpr GlEnum ClampToEdge = 0x812Fu
```

字段 `ClampToEdge`：保存所属类型的状态。

#### `Repeat`（字段）

```cpp
constexpr GlEnum Repeat = 0x2901u
```

字段 `Repeat`：保存所属类型的状态。

#### `ArrayBuffer`（字段）

```cpp
constexpr GlEnum ArrayBuffer = 0x8892u
```

字段 `ArrayBuffer`：保存所属类型的状态。

#### `ElementArrayBuffer`（字段）

```cpp
constexpr GlEnum ElementArrayBuffer = 0x8893u
```

字段 `ElementArrayBuffer`：保存所属类型的状态。

#### `UniformBuffer`（字段）

```cpp
constexpr GlEnum UniformBuffer = 0x8A11u
```

字段 `UniformBuffer`：保存所属类型的状态。

#### `ShaderStorageBuffer`（字段）

```cpp
constexpr GlEnum ShaderStorageBuffer = 0x90D2u
```

字段 `ShaderStorageBuffer`：保存所属类型的状态。

#### `DispatchIndirectBuffer`（字段）

```cpp
constexpr GlEnum DispatchIndirectBuffer = 0x90EEu
```

字段 `DispatchIndirectBuffer`：保存所属类型的状态。

#### `StaticDraw`（字段）

```cpp
constexpr GlEnum StaticDraw = 0x88E4u
```

字段 `StaticDraw`：保存所属类型的状态。

#### `Framebuffer`（字段）

```cpp
constexpr GlEnum Framebuffer = 0x8D40u
```

字段 `Framebuffer`：保存所属类型的状态。

#### `FramebufferComplete`（字段）

```cpp
constexpr GlEnum FramebufferComplete = 0x8CD5u
```

字段 `FramebufferComplete`：保存所属类型的状态。

#### `ColorAttachment0`（字段）

```cpp
constexpr GlEnum ColorAttachment0 = 0x8CE0u
```

字段 `ColorAttachment0`：保存所属类型的状态。

#### `DepthAttachment`（字段）

```cpp
constexpr GlEnum DepthAttachment = 0x8D00u
```

字段 `DepthAttachment`：保存所属类型的状态。

#### `VertexShader`（字段）

```cpp
constexpr GlEnum VertexShader = 0x8B31u
```

字段 `VertexShader`：保存所属类型的状态。

#### `FragmentShader`（字段）

```cpp
constexpr GlEnum FragmentShader = 0x8B30u
```

字段 `FragmentShader`：保存所属类型的状态。

#### `CompileStatus`（字段）

```cpp
constexpr GlEnum CompileStatus = 0x8B81u
```

字段 `CompileStatus`：保存所属类型的状态。

#### `LinkStatus`（字段）

```cpp
constexpr GlEnum LinkStatus = 0x8B82u
```

字段 `LinkStatus`：保存所属类型的状态。

#### `InfoLogLength`（字段）

```cpp
constexpr GlEnum InfoLogLength = 0x8B84u
```

字段 `InfoLogLength`：保存所属类型的状态。

#### `ShaderStorageBlock`（字段）

```cpp
constexpr GlEnum ShaderStorageBlock = 0x92DDu
```

字段 `ShaderStorageBlock`：保存所属类型的状态。

#### `MapReadBit`（字段）

```cpp
constexpr GlBitfield MapReadBit = 0x0001u
```

字段 `MapReadBit`：保存所属类型的状态。

#### `MapWriteBit`（字段）

```cpp
constexpr GlBitfield MapWriteBit = 0x0002u
```

字段 `MapWriteBit`：保存所属类型的状态。

#### `MapPersistentBit`（字段）

```cpp
constexpr GlBitfield MapPersistentBit = 0x0040u
```

字段 `MapPersistentBit`：保存所属类型的状态。

#### `MapCoherentBit`（字段）

```cpp
constexpr GlBitfield MapCoherentBit = 0x0080u
```

字段 `MapCoherentBit`：保存所属类型的状态。

#### `DynamicStorageBit`（字段）

```cpp
constexpr GlBitfield DynamicStorageBit = 0x0100u
```

字段 `DynamicStorageBit`：保存所属类型的状态。

#### `TextureFetchBarrierBit`（字段）

```cpp
constexpr GlBitfield TextureFetchBarrierBit = 0x00000008u
```

字段 `TextureFetchBarrierBit`：保存所属类型的状态。

#### `ShaderStorageBarrierBit`（字段）

```cpp
constexpr GlBitfield ShaderStorageBarrierBit = 0x00002000u
```

字段 `ShaderStorageBarrierBit`：保存所属类型的状态。

#### `AllBarrierBits`（字段）

```cpp
constexpr GlBitfield AllBarrierBits = 0xFFFFFFFFu
```

字段 `AllBarrierBits`：保存所属类型的状态。

#### `SyncGpuCommandsComplete`（字段）

```cpp
constexpr GlEnum SyncGpuCommandsComplete = 0x9117u
```

字段 `SyncGpuCommandsComplete`：保存所属类型的状态。

#### `SyncFlushCommandsBit`（字段）

```cpp
constexpr GlBitfield SyncFlushCommandsBit = 0x00000001u
```

字段 `SyncFlushCommandsBit`：保存所属类型的状态。

#### `AlreadySignaled`（字段）

```cpp
constexpr GlEnum AlreadySignaled = 0x911Au
```

字段 `AlreadySignaled`：保存所属类型的状态。

#### `TimeoutExpired`（字段）

```cpp
constexpr GlEnum TimeoutExpired = 0x911Bu
```

字段 `TimeoutExpired`：保存所属类型的状态。

#### `ConditionSatisfied`（字段）

```cpp
constexpr GlEnum ConditionSatisfied = 0x911Cu
```

字段 `ConditionSatisfied`：保存所属类型的状态。

#### `WaitFailed`（字段）

```cpp
constexpr GlEnum WaitFailed = 0x911Du
```

字段 `WaitFailed`：保存所属类型的状态。

#### `TimeElapsed`（字段）

```cpp
constexpr GlEnum TimeElapsed = 0x88BFu
```

字段 `TimeElapsed`：保存所属类型的状态。

#### `SamplesPassed`（字段）

```cpp
constexpr GlEnum SamplesPassed = 0x8914u
```

字段 `SamplesPassed`：保存所属类型的状态。

#### `PrimitivesGenerated`（字段）

```cpp
constexpr GlEnum PrimitivesGenerated = 0x8D59u
```

字段 `PrimitivesGenerated`：保存所属类型的状态。

#### `QueryResult`（字段）

```cpp
constexpr GlEnum QueryResult = 0x8866u
```

字段 `QueryResult`：保存所属类型的状态。

#### `QueryResultAvailable`（字段）

```cpp
constexpr GlEnum QueryResultAvailable = 0x8867u
```

字段 `QueryResultAvailable`：保存所属类型的状态。

#### `DebugOutput`（字段）

```cpp
constexpr GlEnum DebugOutput = 0x92E0u
```

字段 `DebugOutput`：保存所属类型的状态。

#### `DebugOutputSynchronous`（字段）

```cpp
constexpr GlEnum DebugOutputSynchronous = 0x8242u
```

字段 `DebugOutputSynchronous`：保存所属类型的状态。

#### `DontCare`（字段）

```cpp
constexpr GlEnum DontCare = 0x1100u
```

字段 `DontCare`：保存所属类型的状态。

#### `DebugSourceApplication`（字段）

```cpp
constexpr GlEnum DebugSourceApplication = 0x824Au
```

字段 `DebugSourceApplication`：保存所属类型的状态。

#### `ClipOrigin`（字段）

```cpp
constexpr GlEnum ClipOrigin = 0x935Cu
```

字段 `ClipOrigin`：保存所属类型的状态。

#### `LowerLeft`（字段）

```cpp
constexpr GlEnum LowerLeft = 0x8CA1u
```

字段 `LowerLeft`：保存所属类型的状态。

#### `UpperLeft`（字段）

```cpp
constexpr GlEnum UpperLeft = 0x8CA2u
```

字段 `UpperLeft`：保存所属类型的状态。

#### `WglContextMajorVersion`（字段）

```cpp
constexpr int WglContextMajorVersion = 0x2091
```

字段 `WglContextMajorVersion`：保存所属类型的状态。

#### `WglContextMinorVersion`（字段）

```cpp
constexpr int WglContextMinorVersion = 0x2092
```

字段 `WglContextMinorVersion`：保存所属类型的状态。

#### `WglContextFlags`（字段）

```cpp
constexpr int WglContextFlags = 0x2094
```

字段 `WglContextFlags`：保存所属类型的状态。

#### `WglContextProfileMask`（字段）

```cpp
constexpr int WglContextProfileMask = 0x9126
```

字段 `WglContextProfileMask`：保存所属类型的状态。

#### `WglContextDebugBit`（字段）

```cpp
constexpr int WglContextDebugBit = 0x00000001
```

字段 `WglContextDebugBit`：保存所属类型的状态。

#### `WglContextForwardCompatibleBit`（字段）

```cpp
constexpr int WglContextForwardCompatibleBit = 0x00000002
```

字段 `WglContextForwardCompatibleBit`：保存所属类型的状态。

#### `WglContextCoreProfileBit`（字段）

```cpp
constexpr int WglContextCoreProfileBit = 0x00000001
```

字段 `WglContextCoreProfileBit`：保存所属类型的状态。

#### `WglContextCompatibilityProfileBit`（字段）

```cpp
constexpr int WglContextCompatibilityProfileBit = 0x00000002
```

字段 `WglContextCompatibilityProfileBit`：保存所属类型的状态。

#### `WglDrawToWindow`（字段）

```cpp
constexpr int WglDrawToWindow = 0x2001
```

字段 `WglDrawToWindow`：保存所属类型的状态。

#### `WglSupportOpenGL`（字段）

```cpp
constexpr int WglSupportOpenGL = 0x2010
```

字段 `WglSupportOpenGL`：保存所属类型的状态。

#### `WglDoubleBuffer`（字段）

```cpp
constexpr int WglDoubleBuffer = 0x2011
```

字段 `WglDoubleBuffer`：保存所属类型的状态。

#### `WglPixelType`（字段）

```cpp
constexpr int WglPixelType = 0x2013
```

字段 `WglPixelType`：保存所属类型的状态。

#### `WglColorBits`（字段）

```cpp
constexpr int WglColorBits = 0x2014
```

字段 `WglColorBits`：保存所属类型的状态。

#### `WglDepthBits`（字段）

```cpp
constexpr int WglDepthBits = 0x2022
```

字段 `WglDepthBits`：保存所属类型的状态。

#### `WglStencilBits`（字段）

```cpp
constexpr int WglStencilBits = 0x2023
```

字段 `WglStencilBits`：保存所属类型的状态。

#### `WglTypeRgba`（字段）

```cpp
constexpr int WglTypeRgba = 0x202B
```

字段 `WglTypeRgba`：保存所属类型的状态。

#### `WglAcceleration`（字段）

```cpp
constexpr int WglAcceleration = 0x2003
```

字段 `WglAcceleration`：保存所属类型的状态。

#### `WglFullAcceleration`（字段）

```cpp
constexpr int WglFullAcceleration = 0x2027
```

字段 `WglFullAcceleration`：保存所属类型的状态。

#### `WglSampleBuffers`（字段）

```cpp
constexpr int WglSampleBuffers = 0x2041
```

字段 `WglSampleBuffers`：保存所属类型的状态。

#### `WglSamples`（字段）

```cpp
constexpr int WglSamples = 0x2042
```

字段 `WglSamples`：保存所属类型的状态。

#### `Loader`（别名）

```cpp
using Loader = void* (*)(const char* name)
```

按名字取入口地址；失败返回 nullptr。与 GlContext::Loader 签名不同，这里返回 void*。

#### `ToVoidPointer`（方法）

```cpp
inline void* ToVoidPointer(PROC proc) noexcept
```

把 PROC 转成 void*：走 memcpy 而不是 reinterpret_cast，避开函数指针与数据指针互转的方言差异。

- 参数 `proc`：WGL 返回的函数指针。
- 返回：宽度相同的数据指针；proc 为空时返回 nullptr。
#### `RawLoad`（方法）

```cpp
inline void* RawLoad(const char* name) noexcept
```

从当前线程的上下文里取入口。

- 参数 `name`：入口名（NUL 结尾）。
- 返回：可用地址；未装载 / 驱动返回 1/2/3/-1 哨兵值时返回 nullptr。
- 说明：驱动对"本上下文不支持的入口"有时返回 1、2、3 或 -1 而不是空指针（老 NVIDIA 的遗留行为）。这些小整数一旦被当成函数指针调用就是跳转到地址 1，因此这里 统一过滤；调用前必须已有当前上下文，否则 wglGetProcAddress 一律返回空。
#### `LoadOne`（方法）

```cpp
inline void LoadOne(Loader loader, ProcType& slot, const char* name) noexcept
```

把已装载的原始地址写进函数指针槽；空地址保持 nullptr。

- 参数 `loader`：装载器。
- 参数 `slot`：函数指针槽。
- 参数 `name`：入口名。
#### `PFN_glGetString`（别名）

```cpp
using PFN_glGetString = const unsigned char* (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glGetString`：等价于声明中的目标类型。

#### `PFN_glGetIntegerv`（别名）

```cpp
using PFN_glGetIntegerv = void (ASL_GL46_CALL*)(GlEnum, GlInt*)
```

别名 `PFN_glGetIntegerv`：等价于声明中的目标类型。

#### `PFN_glGetFloatv`（别名）

```cpp
using PFN_glGetFloatv = void (ASL_GL46_CALL*)(GlEnum, GlFloat*)
```

别名 `PFN_glGetFloatv`：等价于声明中的目标类型。

#### `PFN_glGetError`（别名）

```cpp
using PFN_glGetError = GlEnum (ASL_GL46_CALL*)()
```

别名 `PFN_glGetError`：等价于声明中的目标类型。

#### `PFN_glViewport`（别名）

```cpp
using PFN_glViewport = void (ASL_GL46_CALL*)(GlInt, GlInt, GlSizei, GlSizei)
```

别名 `PFN_glViewport`：等价于声明中的目标类型。

#### `PFN_glScissor`（别名）

```cpp
using PFN_glScissor = void (ASL_GL46_CALL*)(GlInt, GlInt, GlSizei, GlSizei)
```

别名 `PFN_glScissor`：等价于声明中的目标类型。

#### `PFN_glClear`（别名）

```cpp
using PFN_glClear = void (ASL_GL46_CALL*)(GlBitfield)
```

别名 `PFN_glClear`：等价于声明中的目标类型。

#### `PFN_glClearColor`（别名）

```cpp
using PFN_glClearColor = void (ASL_GL46_CALL*)(GlFloat, GlFloat, GlFloat, GlFloat)
```

别名 `PFN_glClearColor`：等价于声明中的目标类型。

#### `PFN_glClearDepth`（别名）

```cpp
using PFN_glClearDepth = void (ASL_GL46_CALL*)(double)
```

别名 `PFN_glClearDepth`：等价于声明中的目标类型。

#### `PFN_glEnable`（别名）

```cpp
using PFN_glEnable = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glEnable`：等价于声明中的目标类型。

#### `PFN_glDisable`（别名）

```cpp
using PFN_glDisable = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glDisable`：等价于声明中的目标类型。

#### `PFN_glFinish`（别名）

```cpp
using PFN_glFinish = void (ASL_GL46_CALL*)()
```

别名 `PFN_glFinish`：等价于声明中的目标类型。

#### `PFN_glFlush`（别名）

```cpp
using PFN_glFlush = void (ASL_GL46_CALL*)()
```

别名 `PFN_glFlush`：等价于声明中的目标类型。

#### `PFN_glBlendFunc`（别名）

```cpp
using PFN_glBlendFunc = void (ASL_GL46_CALL*)(GlEnum, GlEnum)
```

别名 `PFN_glBlendFunc`：等价于声明中的目标类型。

#### `PFN_glDepthFunc`（别名）

```cpp
using PFN_glDepthFunc = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glDepthFunc`：等价于声明中的目标类型。

#### `PFN_glDepthMask`（别名）

```cpp
using PFN_glDepthMask = void (ASL_GL46_CALL*)(GlBoolean)
```

别名 `PFN_glDepthMask`：等价于声明中的目标类型。

#### `PFN_glCullFace`（别名）

```cpp
using PFN_glCullFace = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glCullFace`：等价于声明中的目标类型。

#### `PFN_glFrontFace`（别名）

```cpp
using PFN_glFrontFace = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glFrontFace`：等价于声明中的目标类型。

#### `PFN_glPolygonMode`（别名）

```cpp
using PFN_glPolygonMode = void (ASL_GL46_CALL*)(GlEnum, GlEnum)
```

别名 `PFN_glPolygonMode`：等价于声明中的目标类型。

#### `PFN_glPixelStorei`（别名）

```cpp
using PFN_glPixelStorei = void (ASL_GL46_CALL*)(GlEnum, GlInt)
```

别名 `PFN_glPixelStorei`：等价于声明中的目标类型。

#### `PFN_glReadPixels`（别名）

```cpp
using PFN_glReadPixels = void (ASL_GL46_CALL*)(GlInt, GlInt, GlSizei, GlSizei, GlEnum, GlEnum, void*)
```

别名 `PFN_glReadPixels`：等价于声明中的目标类型。

#### `PFN_glReadBuffer`（别名）

```cpp
using PFN_glReadBuffer = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glReadBuffer`：等价于声明中的目标类型。

#### `PFN_glDrawBuffer`（别名）

```cpp
using PFN_glDrawBuffer = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glDrawBuffer`：等价于声明中的目标类型。

#### `PFN_glDrawArrays`（别名）

```cpp
using PFN_glDrawArrays = void (ASL_GL46_CALL*)(GlEnum, GlInt, GlSizei)
```

别名 `PFN_glDrawArrays`：等价于声明中的目标类型。

#### `PFN_glDrawElements`（别名）

```cpp
using PFN_glDrawElements = void (ASL_GL46_CALL*)(GlEnum, GlSizei, GlEnum, const void*)
```

别名 `PFN_glDrawElements`：等价于声明中的目标类型。

#### `PFN_glGenTextures`（别名）

```cpp
using PFN_glGenTextures = void (ASL_GL46_CALL*)(GlSizei, GlUint*)
```

别名 `PFN_glGenTextures`：等价于声明中的目标类型。

#### `PFN_glBindTexture`（别名）

```cpp
using PFN_glBindTexture = void (ASL_GL46_CALL*)(GlEnum, GlUint)
```

别名 `PFN_glBindTexture`：等价于声明中的目标类型。

#### `PFN_glDeleteTextures`（别名）

```cpp
using PFN_glDeleteTextures = void (ASL_GL46_CALL*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteTextures`：等价于声明中的目标类型。

#### `PFN_glTexImage2D`（别名）

```cpp
using PFN_glTexImage2D = void (ASL_GL46_CALL*)(GlEnum, GlInt, GlInt, GlSizei, GlSizei, GlInt, GlEnum, GlEnum, const void*)
```

别名 `PFN_glTexImage2D`：等价于声明中的目标类型。

#### `PFN_glTexSubImage2D`（别名）

```cpp
using PFN_glTexSubImage2D = void (ASL_GL46_CALL*)(GlEnum, GlInt, GlInt, GlInt, GlSizei, GlSizei, GlEnum, GlEnum, const void*)
```

别名 `PFN_glTexSubImage2D`：等价于声明中的目标类型。

#### `PFN_glTexParameteri`（别名）

```cpp
using PFN_glTexParameteri = void (ASL_GL46_CALL*)(GlEnum, GlEnum, GlInt)
```

别名 `PFN_glTexParameteri`：等价于声明中的目标类型。

#### `PFN_glCreateShader`（别名）

```cpp
using PFN_glCreateShader = GlUint (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glCreateShader`：等价于声明中的目标类型。

#### `PFN_glShaderSource`（别名）

```cpp
using PFN_glShaderSource = void (ASL_GL46_CALL*)(GlUint, GlSizei, const GlChar* const*, const GlInt*)
```

别名 `PFN_glShaderSource`：等价于声明中的目标类型。

#### `PFN_glCompileShader`（别名）

```cpp
using PFN_glCompileShader = void (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glCompileShader`：等价于声明中的目标类型。

#### `PFN_glGetShaderiv`（别名）

```cpp
using PFN_glGetShaderiv = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt*)
```

别名 `PFN_glGetShaderiv`：等价于声明中的目标类型。

#### `PFN_glGetShaderInfoLog`（别名）

```cpp
using PFN_glGetShaderInfoLog = void (ASL_GL46_CALL*)(GlUint, GlSizei, GlSizei*, GlChar*)
```

别名 `PFN_glGetShaderInfoLog`：等价于声明中的目标类型。

#### `PFN_glDeleteShader`（别名）

```cpp
using PFN_glDeleteShader = void (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glDeleteShader`：等价于声明中的目标类型。

#### `PFN_glCreateProgram`（别名）

```cpp
using PFN_glCreateProgram = GlUint (ASL_GL46_CALL*)()
```

别名 `PFN_glCreateProgram`：等价于声明中的目标类型。

#### `PFN_glAttachShader`（别名）

```cpp
using PFN_glAttachShader = void (ASL_GL46_CALL*)(GlUint, GlUint)
```

别名 `PFN_glAttachShader`：等价于声明中的目标类型。

#### `PFN_glLinkProgram`（别名）

```cpp
using PFN_glLinkProgram = void (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glLinkProgram`：等价于声明中的目标类型。

#### `PFN_glGetProgramiv`（别名）

```cpp
using PFN_glGetProgramiv = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt*)
```

别名 `PFN_glGetProgramiv`：等价于声明中的目标类型。

#### `PFN_glGetProgramInfoLog`（别名）

```cpp
using PFN_glGetProgramInfoLog = void (ASL_GL46_CALL*)(GlUint, GlSizei, GlSizei*, GlChar*)
```

别名 `PFN_glGetProgramInfoLog`：等价于声明中的目标类型。

#### `PFN_glUseProgram`（别名）

```cpp
using PFN_glUseProgram = void (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glUseProgram`：等价于声明中的目标类型。

#### `PFN_glDeleteProgram`（别名）

```cpp
using PFN_glDeleteProgram = void (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glDeleteProgram`：等价于声明中的目标类型。

#### `PFN_glGetUniformLocation`（别名）

```cpp
using PFN_glGetUniformLocation = GlInt (ASL_GL46_CALL*)(GlUint, const GlChar*)
```

别名 `PFN_glGetUniformLocation`：等价于声明中的目标类型。

#### `PFN_glUniform1i`（别名）

```cpp
using PFN_glUniform1i = void (ASL_GL46_CALL*)(GlInt, GlInt)
```

别名 `PFN_glUniform1i`：等价于声明中的目标类型。

#### `PFN_glUniform1f`（别名）

```cpp
using PFN_glUniform1f = void (ASL_GL46_CALL*)(GlInt, GlFloat)
```

别名 `PFN_glUniform1f`：等价于声明中的目标类型。

#### `PFN_glUniform2f`（别名）

```cpp
using PFN_glUniform2f = void (ASL_GL46_CALL*)(GlInt, GlFloat, GlFloat)
```

别名 `PFN_glUniform2f`：等价于声明中的目标类型。

#### `PFN_glUniform3f`（别名）

```cpp
using PFN_glUniform3f = void (ASL_GL46_CALL*)(GlInt, GlFloat, GlFloat, GlFloat)
```

别名 `PFN_glUniform3f`：等价于声明中的目标类型。

#### `PFN_glUniform4f`（别名）

```cpp
using PFN_glUniform4f = void (ASL_GL46_CALL*)(GlInt, GlFloat, GlFloat, GlFloat, GlFloat)
```

别名 `PFN_glUniform4f`：等价于声明中的目标类型。

#### `PFN_glUniformMatrix4fv`（别名）

```cpp
using PFN_glUniformMatrix4fv = void (ASL_GL46_CALL*)(GlInt, GlSizei, GlBoolean, const GlFloat*)
```

别名 `PFN_glUniformMatrix4fv`：等价于声明中的目标类型。

#### `PFN_glGetUniformBlockIndex`（别名）

```cpp
using PFN_glGetUniformBlockIndex = GlUint (ASL_GL46_CALL*)(GlUint, const GlChar*)
```

别名 `PFN_glGetUniformBlockIndex`：等价于声明中的目标类型。

#### `PFN_glUniformBlockBinding`（别名）

```cpp
using PFN_glUniformBlockBinding = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint)
```

别名 `PFN_glUniformBlockBinding`：等价于声明中的目标类型。

#### `PFN_glGetProgramResourceIndex`（别名）

```cpp
using PFN_glGetProgramResourceIndex = GlUint (ASL_GL46_CALL*)(GlUint, GlEnum, const GlChar*)
```

别名 `PFN_glGetProgramResourceIndex`：等价于声明中的目标类型。

#### `PFN_glGenBuffers`（别名）

```cpp
using PFN_glGenBuffers = void (ASL_GL46_CALL*)(GlSizei, GlUint*)
```

别名 `PFN_glGenBuffers`：等价于声明中的目标类型。

#### `PFN_glDeleteBuffers`（别名）

```cpp
using PFN_glDeleteBuffers = void (ASL_GL46_CALL*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteBuffers`：等价于声明中的目标类型。

#### `PFN_glBindBuffer`（别名）

```cpp
using PFN_glBindBuffer = void (ASL_GL46_CALL*)(GlEnum, GlUint)
```

别名 `PFN_glBindBuffer`：等价于声明中的目标类型。

#### `PFN_glBufferData`（别名）

```cpp
using PFN_glBufferData = void (ASL_GL46_CALL*)(GlEnum, GlSizeiptr, const void*, GlEnum)
```

别名 `PFN_glBufferData`：等价于声明中的目标类型。

#### `PFN_glBufferSubData`（别名）

```cpp
using PFN_glBufferSubData = void (ASL_GL46_CALL*)(GlEnum, GlIntptr, GlSizeiptr, const void*)
```

别名 `PFN_glBufferSubData`：等价于声明中的目标类型。

#### `PFN_glBindBufferBase`（别名）

```cpp
using PFN_glBindBufferBase = void (ASL_GL46_CALL*)(GlEnum, GlUint, GlUint)
```

别名 `PFN_glBindBufferBase`：等价于声明中的目标类型。

#### `PFN_glGenVertexArrays`（别名）

```cpp
using PFN_glGenVertexArrays = void (ASL_GL46_CALL*)(GlSizei, GlUint*)
```

别名 `PFN_glGenVertexArrays`：等价于声明中的目标类型。

#### `PFN_glBindVertexArray`（别名）

```cpp
using PFN_glBindVertexArray = void (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glBindVertexArray`：等价于声明中的目标类型。

#### `PFN_glDeleteVertexArrays`（别名）

```cpp
using PFN_glDeleteVertexArrays = void (ASL_GL46_CALL*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteVertexArrays`：等价于声明中的目标类型。

#### `PFN_glVertexAttribPointer`（别名）

```cpp
using PFN_glVertexAttribPointer = void (ASL_GL46_CALL*)(GlUint, GlInt, GlEnum, GlBoolean, GlSizei, const void*)
```

别名 `PFN_glVertexAttribPointer`：等价于声明中的目标类型。

#### `PFN_glEnableVertexAttribArray`（别名）

```cpp
using PFN_glEnableVertexAttribArray = void (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glEnableVertexAttribArray`：等价于声明中的目标类型。

#### `PFN_glDisableVertexAttribArray`（别名）

```cpp
using PFN_glDisableVertexAttribArray = void (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glDisableVertexAttribArray`：等价于声明中的目标类型。

#### `PFN_glVertexAttribDivisor`（别名）

```cpp
using PFN_glVertexAttribDivisor = void (ASL_GL46_CALL*)(GlUint, GlUint)
```

别名 `PFN_glVertexAttribDivisor`：等价于声明中的目标类型。

#### `PFN_glDrawArraysInstanced`（别名）

```cpp
using PFN_glDrawArraysInstanced = void (ASL_GL46_CALL*)(GlEnum, GlInt, GlSizei, GlSizei)
```

别名 `PFN_glDrawArraysInstanced`：等价于声明中的目标类型。

#### `PFN_glDrawElementsInstanced`（别名）

```cpp
using PFN_glDrawElementsInstanced = void (ASL_GL46_CALL*)(GlEnum, GlSizei, GlEnum, const void*, GlSizei)
```

别名 `PFN_glDrawElementsInstanced`：等价于声明中的目标类型。

#### `PFN_glBlendFuncSeparate`（别名）

```cpp
using PFN_glBlendFuncSeparate = void (ASL_GL46_CALL*)(GlEnum, GlEnum, GlEnum, GlEnum)
```

别名 `PFN_glBlendFuncSeparate`：等价于声明中的目标类型。

#### `PFN_glBlendEquation`（别名）

```cpp
using PFN_glBlendEquation = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glBlendEquation`：等价于声明中的目标类型。

#### `PFN_glActiveTexture`（别名）

```cpp
using PFN_glActiveTexture = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glActiveTexture`：等价于声明中的目标类型。

#### `PFN_glCreateBuffers`（别名）

```cpp
using PFN_glCreateBuffers = void (ASL_GL46_CALL*)(GlSizei, GlUint*)
```

别名 `PFN_glCreateBuffers`：等价于声明中的目标类型。

#### `PFN_glNamedBufferStorage`（别名）

```cpp
using PFN_glNamedBufferStorage = void (ASL_GL46_CALL*)(GlUint, GlSizeiptr, const void*, GlBitfield)
```

别名 `PFN_glNamedBufferStorage`：等价于声明中的目标类型。

#### `PFN_glNamedBufferSubData`（别名）

```cpp
using PFN_glNamedBufferSubData = void (ASL_GL46_CALL*)(GlUint, GlIntptr, GlSizeiptr, const void*)
```

别名 `PFN_glNamedBufferSubData`：等价于声明中的目标类型。

#### `PFN_glGetNamedBufferSubData`（别名）

```cpp
using PFN_glGetNamedBufferSubData = void (ASL_GL46_CALL*)(GlUint, GlIntptr, GlSizeiptr, void*)
```

别名 `PFN_glGetNamedBufferSubData`：等价于声明中的目标类型。

#### `PFN_glMapNamedBufferRange`（别名）

```cpp
using PFN_glMapNamedBufferRange = void* (ASL_GL46_CALL*)(GlUint, GlIntptr, GlSizeiptr, GlBitfield)
```

别名 `PFN_glMapNamedBufferRange`：等价于声明中的目标类型。

#### `PFN_glUnmapNamedBuffer`（别名）

```cpp
using PFN_glUnmapNamedBuffer = GlBoolean (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glUnmapNamedBuffer`：等价于声明中的目标类型。

#### `PFN_glCreateVertexArrays`（别名）

```cpp
using PFN_glCreateVertexArrays = void (ASL_GL46_CALL*)(GlSizei, GlUint*)
```

别名 `PFN_glCreateVertexArrays`：等价于声明中的目标类型。

#### `PFN_glEnableVertexArrayAttrib`（别名）

```cpp
using PFN_glEnableVertexArrayAttrib = void (ASL_GL46_CALL*)(GlUint, GlUint)
```

别名 `PFN_glEnableVertexArrayAttrib`：等价于声明中的目标类型。

#### `PFN_glDisableVertexArrayAttrib`（别名）

```cpp
using PFN_glDisableVertexArrayAttrib = void (ASL_GL46_CALL*)(GlUint, GlUint)
```

别名 `PFN_glDisableVertexArrayAttrib`：等价于声明中的目标类型。

#### `PFN_glVertexArrayAttribFormat`（别名）

```cpp
using PFN_glVertexArrayAttribFormat = void (ASL_GL46_CALL*)(GlUint, GlUint, GlInt, GlEnum, GlBoolean, GlUint)
```

别名 `PFN_glVertexArrayAttribFormat`：等价于声明中的目标类型。

#### `PFN_glVertexArrayAttribBinding`（别名）

```cpp
using PFN_glVertexArrayAttribBinding = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint)
```

别名 `PFN_glVertexArrayAttribBinding`：等价于声明中的目标类型。

#### `PFN_glVertexArrayVertexBuffer`（别名）

```cpp
using PFN_glVertexArrayVertexBuffer = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint, GlIntptr, GlSizei)
```

别名 `PFN_glVertexArrayVertexBuffer`：等价于声明中的目标类型。

#### `PFN_glVertexArrayElementBuffer`（别名）

```cpp
using PFN_glVertexArrayElementBuffer = void (ASL_GL46_CALL*)(GlUint, GlUint)
```

别名 `PFN_glVertexArrayElementBuffer`：等价于声明中的目标类型。

#### `PFN_glCreateTextures`（别名）

```cpp
using PFN_glCreateTextures = void (ASL_GL46_CALL*)(GlEnum, GlSizei, GlUint*)
```

别名 `PFN_glCreateTextures`：等价于声明中的目标类型。

#### `PFN_glTextureStorage2D`（别名）

```cpp
using PFN_glTextureStorage2D = void (ASL_GL46_CALL*)(GlUint, GlSizei, GlEnum, GlSizei, GlSizei)
```

别名 `PFN_glTextureStorage2D`：等价于声明中的目标类型。

#### `PFN_glTextureSubImage2D`（别名）

```cpp
using PFN_glTextureSubImage2D = void (ASL_GL46_CALL*)(GlUint, GlInt, GlInt, GlInt, GlSizei, GlSizei, GlEnum, GlEnum, const void*)
```

别名 `PFN_glTextureSubImage2D`：等价于声明中的目标类型。

#### `PFN_glTextureParameteri`（别名）

```cpp
using PFN_glTextureParameteri = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt)
```

别名 `PFN_glTextureParameteri`：等价于声明中的目标类型。

#### `PFN_glGenerateTextureMipmap`（别名）

```cpp
using PFN_glGenerateTextureMipmap = void (ASL_GL46_CALL*)(GlUint)
```

别名 `PFN_glGenerateTextureMipmap`：等价于声明中的目标类型。

#### `PFN_glBindTextureUnit`（别名）

```cpp
using PFN_glBindTextureUnit = void (ASL_GL46_CALL*)(GlUint, GlUint)
```

别名 `PFN_glBindTextureUnit`：等价于声明中的目标类型。

#### `PFN_glCreateFramebuffers`（别名）

```cpp
using PFN_glCreateFramebuffers = void (ASL_GL46_CALL*)(GlSizei, GlUint*)
```

别名 `PFN_glCreateFramebuffers`：等价于声明中的目标类型。

#### `PFN_glDeleteFramebuffers`（别名）

```cpp
using PFN_glDeleteFramebuffers = void (ASL_GL46_CALL*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteFramebuffers`：等价于声明中的目标类型。

#### `PFN_glNamedFramebufferTexture`（别名）

```cpp
using PFN_glNamedFramebufferTexture = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlUint, GlInt)
```

别名 `PFN_glNamedFramebufferTexture`：等价于声明中的目标类型。

#### `PFN_glNamedFramebufferRenderbuffer`（别名）

```cpp
using PFN_glNamedFramebufferRenderbuffer = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlEnum, GlUint)
```

别名 `PFN_glNamedFramebufferRenderbuffer`：等价于声明中的目标类型。

#### `PFN_glCreateRenderbuffers`（别名）

```cpp
using PFN_glCreateRenderbuffers = void (ASL_GL46_CALL*)(GlSizei, GlUint*)
```

别名 `PFN_glCreateRenderbuffers`：等价于声明中的目标类型。

#### `PFN_glDeleteRenderbuffers`（别名）

```cpp
using PFN_glDeleteRenderbuffers = void (ASL_GL46_CALL*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteRenderbuffers`：等价于声明中的目标类型。

#### `PFN_glNamedRenderbufferStorageMultisample`（别名）

```cpp
using PFN_glNamedRenderbufferStorageMultisample = void (ASL_GL46_CALL*)(GlUint, GlSizei, GlEnum, GlSizei, GlSizei)
```

别名 `PFN_glNamedRenderbufferStorageMultisample`：等价于声明中的目标类型。

#### `PFN_glBlitNamedFramebuffer`（别名）

```cpp
using PFN_glBlitNamedFramebuffer = void (ASL_GL46_CALL*)(GlUint, GlUint, GlInt, GlInt, GlInt, GlInt, GlInt, GlInt, GlInt, GlInt, GlBitfield, GlEnum)
```

别名 `PFN_glBlitNamedFramebuffer`：等价于声明中的目标类型。

#### `PFN_glCheckNamedFramebufferStatus`（别名）

```cpp
using PFN_glCheckNamedFramebufferStatus = GlEnum (ASL_GL46_CALL*)(GlUint, GlEnum)
```

别名 `PFN_glCheckNamedFramebufferStatus`：等价于声明中的目标类型。

#### `PFN_glClearNamedFramebufferfv`（别名）

```cpp
using PFN_glClearNamedFramebufferfv = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt, const GlFloat*)
```

别名 `PFN_glClearNamedFramebufferfv`：等价于声明中的目标类型。

#### `PFN_glDispatchCompute`（别名）

```cpp
using PFN_glDispatchCompute = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint)
```

别名 `PFN_glDispatchCompute`：等价于声明中的目标类型。

#### `PFN_glDispatchComputeIndirect`（别名）

```cpp
using PFN_glDispatchComputeIndirect = void (ASL_GL46_CALL*)(GlIntptr)
```

别名 `PFN_glDispatchComputeIndirect`：等价于声明中的目标类型。

#### `PFN_glMemoryBarrier`（别名）

```cpp
using PFN_glMemoryBarrier = void (ASL_GL46_CALL*)(GlBitfield)
```

别名 `PFN_glMemoryBarrier`：等价于声明中的目标类型。

#### `PFN_glBindImageTexture`（别名）

```cpp
using PFN_glBindImageTexture = void (ASL_GL46_CALL*)(GlUint, GlUint, GlInt, GlBoolean, GlInt, GlEnum, GlEnum)
```

别名 `PFN_glBindImageTexture`：等价于声明中的目标类型。

#### `PFN_glShaderStorageBlockBinding`（别名）

```cpp
using PFN_glShaderStorageBlockBinding = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint)
```

别名 `PFN_glShaderStorageBlockBinding`：等价于声明中的目标类型。

#### `PFN_glDrawArraysIndirect`（别名）

```cpp
using PFN_glDrawArraysIndirect = void (ASL_GL46_CALL*)(GlEnum, const void*)
```

别名 `PFN_glDrawArraysIndirect`：等价于声明中的目标类型。

#### `PFN_glDrawElementsIndirect`（别名）

```cpp
using PFN_glDrawElementsIndirect = void (ASL_GL46_CALL*)(GlEnum, GlEnum, const void*)
```

别名 `PFN_glDrawElementsIndirect`：等价于声明中的目标类型。

#### `PFN_glMultiDrawArraysIndirect`（别名）

```cpp
using PFN_glMultiDrawArraysIndirect = void (ASL_GL46_CALL*)(GlEnum, const void*, GlSizei, GlSizei)
```

别名 `PFN_glMultiDrawArraysIndirect`：等价于声明中的目标类型。

#### `PFN_glFenceSync`（别名）

```cpp
using PFN_glFenceSync = GlSync (ASL_GL46_CALL*)(GlEnum, GlBitfield)
```

别名 `PFN_glFenceSync`：等价于声明中的目标类型。

#### `PFN_glClientWaitSync`（别名）

```cpp
using PFN_glClientWaitSync = GlEnum (ASL_GL46_CALL*)(GlSync, GlBitfield, GlUint64)
```

别名 `PFN_glClientWaitSync`：等价于声明中的目标类型。

#### `PFN_glDeleteSync`（别名）

```cpp
using PFN_glDeleteSync = void (ASL_GL46_CALL*)(GlSync)
```

别名 `PFN_glDeleteSync`：等价于声明中的目标类型。

#### `PFN_glGenQueries`（别名）

```cpp
using PFN_glGenQueries = void (ASL_GL46_CALL*)(GlSizei, GlUint*)
```

别名 `PFN_glGenQueries`：等价于声明中的目标类型。

#### `PFN_glDeleteQueries`（别名）

```cpp
using PFN_glDeleteQueries = void (ASL_GL46_CALL*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteQueries`：等价于声明中的目标类型。

#### `PFN_glBeginQuery`（别名）

```cpp
using PFN_glBeginQuery = void (ASL_GL46_CALL*)(GlEnum, GlUint)
```

别名 `PFN_glBeginQuery`：等价于声明中的目标类型。

#### `PFN_glEndQuery`（别名）

```cpp
using PFN_glEndQuery = void (ASL_GL46_CALL*)(GlEnum)
```

别名 `PFN_glEndQuery`：等价于声明中的目标类型。

#### `PFN_glGetQueryObjectiv`（别名）

```cpp
using PFN_glGetQueryObjectiv = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt*)
```

别名 `PFN_glGetQueryObjectiv`：等价于声明中的目标类型。

#### `PFN_glGetQueryObjectui64v`（别名）

```cpp
using PFN_glGetQueryObjectui64v = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlUint64*)
```

别名 `PFN_glGetQueryObjectui64v`：等价于声明中的目标类型。

#### `DebugProc`（别名）

```cpp
using DebugProc = void (ASL_GL46_CALL*)(GlEnum, GlEnum, GlUint, GlEnum, GlSizei, const GlChar*, const void*)
```

别名 `DebugProc`：等价于声明中的目标类型。

#### `PFN_glDebugMessageCallback`（别名）

```cpp
using PFN_glDebugMessageCallback = void (ASL_GL46_CALL*)(DebugProc, const void*)
```

别名 `PFN_glDebugMessageCallback`：等价于声明中的目标类型。

#### `PFN_glDebugMessageControl`（别名）

```cpp
using PFN_glDebugMessageControl = void (ASL_GL46_CALL*)(GlEnum, GlEnum, GlEnum, GlSizei, const GlUint*, GlBoolean)
```

别名 `PFN_glDebugMessageControl`：等价于声明中的目标类型。

#### `PFN_glPushDebugGroup`（别名）

```cpp
using PFN_glPushDebugGroup = void (ASL_GL46_CALL*)(GlEnum, GlUint, GlSizei, const GlChar*)
```

别名 `PFN_glPushDebugGroup`：等价于声明中的目标类型。

#### `PFN_glPopDebugGroup`（别名）

```cpp
using PFN_glPopDebugGroup = void (ASL_GL46_CALL*)()
```

别名 `PFN_glPopDebugGroup`：等价于声明中的目标类型。

#### `PFN_glObjectLabel`（别名）

```cpp
using PFN_glObjectLabel = void (ASL_GL46_CALL*)(GlEnum, GlUint, GlSizei, const GlChar*)
```

别名 `PFN_glObjectLabel`：等价于声明中的目标类型。

#### `PFN_glCreateSamplers`（别名）

```cpp
using PFN_glCreateSamplers = void (ASL_GL46_CALL*)(GlSizei, GlUint*)
```

别名 `PFN_glCreateSamplers`：等价于声明中的目标类型。

#### `PFN_glDeleteSamplers`（别名）

```cpp
using PFN_glDeleteSamplers = void (ASL_GL46_CALL*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteSamplers`：等价于声明中的目标类型。

#### `PFN_glBindSampler`（别名）

```cpp
using PFN_glBindSampler = void (ASL_GL46_CALL*)(GlUint, GlUint)
```

别名 `PFN_glBindSampler`：等价于声明中的目标类型。

#### `PFN_glSamplerParameteri`（别名）

```cpp
using PFN_glSamplerParameteri = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt)
```

别名 `PFN_glSamplerParameteri`：等价于声明中的目标类型。

#### `PFN_glSamplerParameterf`（别名）

```cpp
using PFN_glSamplerParameterf = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlFloat)
```

别名 `PFN_glSamplerParameterf`：等价于声明中的目标类型。

#### `PFN_glGetStringi`（别名）

```cpp
using PFN_glGetStringi = const unsigned char* (ASL_GL46_CALL*)(GlEnum, GlUint)
```

别名 `PFN_glGetStringi`：等价于声明中的目标类型。

#### `PFN_glGetIntegeri_v`（别名）

```cpp
using PFN_glGetIntegeri_v = void (ASL_GL46_CALL*)(GlEnum, GlUint, GlInt*)
```

别名 `PFN_glGetIntegeri_v`：等价于声明中的目标类型。

#### `PFN_glClipControl`（别名）

```cpp
using PFN_glClipControl = void (ASL_GL46_CALL*)(GlEnum, GlEnum)
```

别名 `PFN_glClipControl`：等价于声明中的目标类型。

#### `PFN_glPolygonOffsetClamp`（别名）

```cpp
using PFN_glPolygonOffsetClamp = void (ASL_GL46_CALL*)(GlFloat, GlFloat, GlFloat)
```

别名 `PFN_glPolygonOffsetClamp`：等价于声明中的目标类型。

#### `PFN_glClearBufferfv`（别名）

```cpp
using PFN_glClearBufferfv = void (ASL_GL46_CALL*)(GlEnum, GlInt, const GlFloat*)
```

别名 `PFN_glClearBufferfv`：等价于声明中的目标类型。

#### `PFN_glCopyImageSubData`（别名）

```cpp
using PFN_glCopyImageSubData = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt, GlInt, GlInt, GlInt, GlUint, GlEnum, GlInt, GlInt, GlInt, GlInt, GlSizei, GlSizei, GlSizei)
```

别名 `PFN_glCopyImageSubData`：等价于声明中的目标类型。

#### `PFN_glTextureView`（别名）

```cpp
using PFN_glTextureView = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlUint, GlEnum, GlUint, GlUint, GlUint, GlUint)
```

别名 `PFN_glTextureView`：等价于声明中的目标类型。

#### `PFN_wglChoosePixelFormatARB`（别名）

```cpp
using PFN_wglChoosePixelFormatARB = BOOL (ASL_GL46_CALL*)(HDC, const int*, const FLOAT*, UINT, int*, UINT*)
```

别名 `PFN_wglChoosePixelFormatARB`：等价于声明中的目标类型。

#### `PFN_wglCreateContextAttribsARB`（别名）

```cpp
using PFN_wglCreateContextAttribsARB = HGLRC (ASL_GL46_CALL*)(HDC, HGLRC, const int*)
```

别名 `PFN_wglCreateContextAttribsARB`：等价于声明中的目标类型。

#### `PFN_wglGetPixelFormatAttribivARB`（别名）

```cpp
using PFN_wglGetPixelFormatAttribivARB = BOOL (ASL_GL46_CALL*)(HDC, int, int, UINT, const int*, int*)
```

别名 `PFN_wglGetPixelFormatAttribivARB`：等价于声明中的目标类型。

#### `Gl46Core`（类型）

```cpp
struct Gl46Core {
```

GL 1.1 的链接/装载表。

- 说明：链接模式下这一整张表在 Load() 里指向 opengl32.lib 的导入符号（取地址会 在 IAT 里留槽，链接器因此会校验符号存在）；ASL_GL_LINK_OPENGL32=0 时改为 wglGetProcAddress 逐个装载。两条路径对上层完全同构，调用点不必分支。
#### `Gl46Core::glGetString`（字段）

```cpp
PFN_glGetString glGetString = nullptr
```

字段 `glGetString`：保存所属类型的状态。

#### `Gl46Core::glGetIntegerv`（字段）

```cpp
PFN_glGetIntegerv glGetIntegerv = nullptr
```

字段 `glGetIntegerv`：保存所属类型的状态。

#### `Gl46Core::glGetFloatv`（字段）

```cpp
PFN_glGetFloatv glGetFloatv = nullptr
```

字段 `glGetFloatv`：保存所属类型的状态。

#### `Gl46Core::glGetError`（字段）

```cpp
PFN_glGetError glGetError = nullptr
```

字段 `glGetError`：保存所属类型的状态。

#### `Gl46Core::glViewport`（字段）

```cpp
PFN_glViewport glViewport = nullptr
```

字段 `glViewport`：保存所属类型的状态。

#### `Gl46Core::glScissor`（字段）

```cpp
PFN_glScissor glScissor = nullptr
```

字段 `glScissor`：保存所属类型的状态。

#### `Gl46Core::glClear`（字段）

```cpp
PFN_glClear glClear = nullptr
```

字段 `glClear`：保存所属类型的状态。

#### `Gl46Core::glClearColor`（字段）

```cpp
PFN_glClearColor glClearColor = nullptr
```

字段 `glClearColor`：保存所属类型的状态。

#### `Gl46Core::glClearDepth`（字段）

```cpp
PFN_glClearDepth glClearDepth = nullptr
```

字段 `glClearDepth`：保存所属类型的状态。

#### `Gl46Core::glFinish`（字段）

```cpp
PFN_glFinish glFinish = nullptr
```

字段 `glFinish`：保存所属类型的状态。

#### `Gl46Core::glFlush`（字段）

```cpp
PFN_glFlush glFlush = nullptr
```

字段 `glFlush`：保存所属类型的状态。

#### `Gl46Core::glEnable`（字段）

```cpp
PFN_glEnable glEnable = nullptr
```

字段 `glEnable`：保存所属类型的状态。

#### `Gl46Core::glDisable`（字段）

```cpp
PFN_glDisable glDisable = nullptr
```

字段 `glDisable`：保存所属类型的状态。

#### `Gl46Core::glBlendFunc`（字段）

```cpp
PFN_glBlendFunc glBlendFunc = nullptr
```

字段 `glBlendFunc`：保存所属类型的状态。

#### `Gl46Core::glDepthFunc`（字段）

```cpp
PFN_glDepthFunc glDepthFunc = nullptr
```

字段 `glDepthFunc`：保存所属类型的状态。

#### `Gl46Core::glDepthMask`（字段）

```cpp
PFN_glDepthMask glDepthMask = nullptr
```

字段 `glDepthMask`：保存所属类型的状态。

#### `Gl46Core::glCullFace`（字段）

```cpp
PFN_glCullFace glCullFace = nullptr
```

字段 `glCullFace`：保存所属类型的状态。

#### `Gl46Core::glFrontFace`（字段）

```cpp
PFN_glFrontFace glFrontFace = nullptr
```

字段 `glFrontFace`：保存所属类型的状态。

#### `Gl46Core::glPolygonMode`（字段）

```cpp
PFN_glPolygonMode glPolygonMode = nullptr
```

字段 `glPolygonMode`：保存所属类型的状态。

#### `Gl46Core::glPixelStorei`（字段）

```cpp
PFN_glPixelStorei glPixelStorei = nullptr
```

字段 `glPixelStorei`：保存所属类型的状态。

#### `Gl46Core::glReadPixels`（字段）

```cpp
PFN_glReadPixels glReadPixels = nullptr
```

字段 `glReadPixels`：保存所属类型的状态。

#### `Gl46Core::glReadBuffer`（字段）

```cpp
PFN_glReadBuffer glReadBuffer = nullptr
```

字段 `glReadBuffer`：保存所属类型的状态。

#### `Gl46Core::glDrawBuffer`（字段）

```cpp
PFN_glDrawBuffer glDrawBuffer = nullptr
```

字段 `glDrawBuffer`：保存所属类型的状态。

#### `Gl46Core::glDrawArrays`（字段）

```cpp
PFN_glDrawArrays glDrawArrays = nullptr
```

字段 `glDrawArrays`：保存所属类型的状态。

#### `Gl46Core::glDrawElements`（字段）

```cpp
PFN_glDrawElements glDrawElements = nullptr
```

字段 `glDrawElements`：保存所属类型的状态。

#### `Gl46Core::glGenTextures`（字段）

```cpp
PFN_glGenTextures glGenTextures = nullptr
```

字段 `glGenTextures`：保存所属类型的状态。

#### `Gl46Core::glBindTexture`（字段）

```cpp
PFN_glBindTexture glBindTexture = nullptr
```

字段 `glBindTexture`：保存所属类型的状态。

#### `Gl46Core::glDeleteTextures`（字段）

```cpp
PFN_glDeleteTextures glDeleteTextures = nullptr
```

字段 `glDeleteTextures`：保存所属类型的状态。

#### `Gl46Core::glTexImage2D`（字段）

```cpp
PFN_glTexImage2D glTexImage2D = nullptr
```

字段 `glTexImage2D`：保存所属类型的状态。

#### `Gl46Core::glTexSubImage2D`（字段）

```cpp
PFN_glTexSubImage2D glTexSubImage2D = nullptr
```

字段 `glTexSubImage2D`：保存所属类型的状态。

#### `Gl46Core::glTexParameteri`（字段）

```cpp
PFN_glTexParameteri glTexParameteri = nullptr
```

字段 `glTexParameteri`：保存所属类型的状态。

#### `Core`（方法）

```cpp
inline Gl46Core& Core() noexcept
```

1.1 表的唯一实例（inline 静态局部变量，跨 TU 唯一）。

- 返回：可写的表。
#### `LoadCore`（方法）

```cpp
inline void LoadCore(Loader loader) noexcept
```

装填 1.1 表。链接模式直接取导入符号地址，否则按名字问 WGL。

- 参数 `loader`：非链接模式使用的装载器。
#### `ParseLeadingInt`（方法）

```cpp
inline int ParseLeadingInt(const char* text) noexcept
```

前导十进制整数解析（用于从 GL_VERSION 字符串兜出版本号）。

- 参数 `text`：形如 `"4.6.0 NVIDIA 537.58"` 的文本。
- 返回：首个整数；文本不以数字开头时返回 0。
#### `AsText`（方法）

```cpp
inline const char* AsText(const unsigned char* raw) noexcept
```

把原始字符串指针转成 `const char*`；空指针得到空串。

- 参数 `raw`：glGetString 的返回值。
- 返回：只读文本，生命周期由驱动保证。
#### `AppendInt`（方法）

```cpp
inline void AppendInt(String& text, long long value)
```

把整数按十进制追加到字符串；摘要文本不需要 `String::Format` 的异常路径。

- 参数 `text`：目标字符串。
- 参数 `value`：要追加的整数。
#### `AppendFloat`（方法）

```cpp
inline void AppendFloat(String& text, float value)
```

把浮点数按 `%g` 追加到字符串。

- 参数 `text`：目标字符串。
- 参数 `value`：要追加的浮点数。
#### `Gl46Procs`（类型）

```cpp
struct Gl46Procs {
```

类型 `Gl46Procs`：职责与用法见下列公开成员。

#### `Gl46Procs::glCreateShader`（字段）

```cpp
Detail46::PFN_glCreateShader glCreateShader = nullptr
```

字段 `glCreateShader`：保存所属类型的状态。

#### `Gl46Procs::glShaderSource`（字段）

```cpp
Detail46::PFN_glShaderSource glShaderSource = nullptr
```

字段 `glShaderSource`：保存所属类型的状态。

#### `Gl46Procs::glCompileShader`（字段）

```cpp
Detail46::PFN_glCompileShader glCompileShader = nullptr
```

字段 `glCompileShader`：保存所属类型的状态。

#### `Gl46Procs::glGetShaderiv`（字段）

```cpp
Detail46::PFN_glGetShaderiv glGetShaderiv = nullptr
```

字段 `glGetShaderiv`：保存所属类型的状态。

#### `Gl46Procs::glGetShaderInfoLog`（字段）

```cpp
Detail46::PFN_glGetShaderInfoLog glGetShaderInfoLog = nullptr
```

字段 `glGetShaderInfoLog`：保存所属类型的状态。

#### `Gl46Procs::glDeleteShader`（字段）

```cpp
Detail46::PFN_glDeleteShader glDeleteShader = nullptr
```

字段 `glDeleteShader`：保存所属类型的状态。

#### `Gl46Procs::glCreateProgram`（字段）

```cpp
Detail46::PFN_glCreateProgram glCreateProgram = nullptr
```

字段 `glCreateProgram`：保存所属类型的状态。

#### `Gl46Procs::glAttachShader`（字段）

```cpp
Detail46::PFN_glAttachShader glAttachShader = nullptr
```

字段 `glAttachShader`：保存所属类型的状态。

#### `Gl46Procs::glLinkProgram`（字段）

```cpp
Detail46::PFN_glLinkProgram glLinkProgram = nullptr
```

字段 `glLinkProgram`：保存所属类型的状态。

#### `Gl46Procs::glGetProgramiv`（字段）

```cpp
Detail46::PFN_glGetProgramiv glGetProgramiv = nullptr
```

字段 `glGetProgramiv`：保存所属类型的状态。

#### `Gl46Procs::glGetProgramInfoLog`（字段）

```cpp
Detail46::PFN_glGetProgramInfoLog glGetProgramInfoLog = nullptr
```

字段 `glGetProgramInfoLog`：保存所属类型的状态。

#### `Gl46Procs::glUseProgram`（字段）

```cpp
Detail46::PFN_glUseProgram glUseProgram = nullptr
```

字段 `glUseProgram`：保存所属类型的状态。

#### `Gl46Procs::glDeleteProgram`（字段）

```cpp
Detail46::PFN_glDeleteProgram glDeleteProgram = nullptr
```

字段 `glDeleteProgram`：保存所属类型的状态。

#### `Gl46Procs::glGetUniformLocation`（字段）

```cpp
Detail46::PFN_glGetUniformLocation glGetUniformLocation = nullptr
```

字段 `glGetUniformLocation`：保存所属类型的状态。

#### `Gl46Procs::glUniform1i`（字段）

```cpp
Detail46::PFN_glUniform1i glUniform1i = nullptr
```

字段 `glUniform1i`：保存所属类型的状态。

#### `Gl46Procs::glUniform1f`（字段）

```cpp
Detail46::PFN_glUniform1f glUniform1f = nullptr
```

字段 `glUniform1f`：保存所属类型的状态。

#### `Gl46Procs::glUniform2f`（字段）

```cpp
Detail46::PFN_glUniform2f glUniform2f = nullptr
```

字段 `glUniform2f`：保存所属类型的状态。

#### `Gl46Procs::glUniform3f`（字段）

```cpp
Detail46::PFN_glUniform3f glUniform3f = nullptr
```

字段 `glUniform3f`：保存所属类型的状态。

#### `Gl46Procs::glUniform4f`（字段）

```cpp
Detail46::PFN_glUniform4f glUniform4f = nullptr
```

字段 `glUniform4f`：保存所属类型的状态。

#### `Gl46Procs::glUniformMatrix4fv`（字段）

```cpp
Detail46::PFN_glUniformMatrix4fv glUniformMatrix4fv = nullptr
```

字段 `glUniformMatrix4fv`：保存所属类型的状态。

#### `Gl46Procs::glGetUniformBlockIndex`（字段）

```cpp
Detail46::PFN_glGetUniformBlockIndex glGetUniformBlockIndex = nullptr
```

字段 `glGetUniformBlockIndex`：保存所属类型的状态。

#### `Gl46Procs::glUniformBlockBinding`（字段）

```cpp
Detail46::PFN_glUniformBlockBinding glUniformBlockBinding = nullptr
```

字段 `glUniformBlockBinding`：保存所属类型的状态。

#### `Gl46Procs::glGetProgramResourceIndex`（字段）

```cpp
Detail46::PFN_glGetProgramResourceIndex glGetProgramResourceIndex = nullptr
```

字段 `glGetProgramResourceIndex`：保存所属类型的状态。

#### `Gl46Procs::glGenBuffers`（字段）

```cpp
Detail46::PFN_glGenBuffers glGenBuffers = nullptr
```

字段 `glGenBuffers`：保存所属类型的状态。

#### `Gl46Procs::glDeleteBuffers`（字段）

```cpp
Detail46::PFN_glDeleteBuffers glDeleteBuffers = nullptr
```

字段 `glDeleteBuffers`：保存所属类型的状态。

#### `Gl46Procs::glBindBuffer`（字段）

```cpp
Detail46::PFN_glBindBuffer glBindBuffer = nullptr
```

字段 `glBindBuffer`：保存所属类型的状态。

#### `Gl46Procs::glBufferData`（字段）

```cpp
Detail46::PFN_glBufferData glBufferData = nullptr
```

字段 `glBufferData`：保存所属类型的状态。

#### `Gl46Procs::glBufferSubData`（字段）

```cpp
Detail46::PFN_glBufferSubData glBufferSubData = nullptr
```

字段 `glBufferSubData`：保存所属类型的状态。

#### `Gl46Procs::glBindBufferBase`（字段）

```cpp
Detail46::PFN_glBindBufferBase glBindBufferBase = nullptr
```

字段 `glBindBufferBase`：保存所属类型的状态。

#### `Gl46Procs::glGenVertexArrays`（字段）

```cpp
Detail46::PFN_glGenVertexArrays glGenVertexArrays = nullptr
```

字段 `glGenVertexArrays`：保存所属类型的状态。

#### `Gl46Procs::glBindVertexArray`（字段）

```cpp
Detail46::PFN_glBindVertexArray glBindVertexArray = nullptr
```

字段 `glBindVertexArray`：保存所属类型的状态。

#### `Gl46Procs::glDeleteVertexArrays`（字段）

```cpp
Detail46::PFN_glDeleteVertexArrays glDeleteVertexArrays = nullptr
```

字段 `glDeleteVertexArrays`：保存所属类型的状态。

#### `Gl46Procs::glVertexAttribPointer`（字段）

```cpp
Detail46::PFN_glVertexAttribPointer glVertexAttribPointer = nullptr
```

字段 `glVertexAttribPointer`：保存所属类型的状态。

#### `Gl46Procs::glEnableVertexAttribArray`（字段）

```cpp
Detail46::PFN_glEnableVertexAttribArray glEnableVertexAttribArray = nullptr
```

字段 `glEnableVertexAttribArray`：保存所属类型的状态。

#### `Gl46Procs::glDisableVertexAttribArray`（字段）

```cpp
Detail46::PFN_glDisableVertexAttribArray glDisableVertexAttribArray = nullptr
```

字段 `glDisableVertexAttribArray`：保存所属类型的状态。

#### `Gl46Procs::glVertexAttribDivisor`（字段）

```cpp
Detail46::PFN_glVertexAttribDivisor glVertexAttribDivisor = nullptr
```

字段 `glVertexAttribDivisor`：保存所属类型的状态。

#### `Gl46Procs::glDrawArraysInstanced`（字段）

```cpp
Detail46::PFN_glDrawArraysInstanced glDrawArraysInstanced = nullptr
```

字段 `glDrawArraysInstanced`：保存所属类型的状态。

#### `Gl46Procs::glDrawElementsInstanced`（字段）

```cpp
Detail46::PFN_glDrawElementsInstanced glDrawElementsInstanced = nullptr
```

字段 `glDrawElementsInstanced`：保存所属类型的状态。

#### `Gl46Procs::glBlendFuncSeparate`（字段）

```cpp
Detail46::PFN_glBlendFuncSeparate glBlendFuncSeparate = nullptr
```

字段 `glBlendFuncSeparate`：保存所属类型的状态。

#### `Gl46Procs::glBlendEquation`（字段）

```cpp
Detail46::PFN_glBlendEquation glBlendEquation = nullptr
```

字段 `glBlendEquation`：保存所属类型的状态。

#### `Gl46Procs::glActiveTexture`（字段）

```cpp
Detail46::PFN_glActiveTexture glActiveTexture = nullptr
```

字段 `glActiveTexture`：保存所属类型的状态。

#### `Gl46Procs::glCreateBuffers`（字段）

```cpp
Detail46::PFN_glCreateBuffers glCreateBuffers = nullptr
```

字段 `glCreateBuffers`：保存所属类型的状态。

#### `Gl46Procs::glNamedBufferStorage`（字段）

```cpp
Detail46::PFN_glNamedBufferStorage glNamedBufferStorage = nullptr
```

字段 `glNamedBufferStorage`：保存所属类型的状态。

#### `Gl46Procs::glNamedBufferSubData`（字段）

```cpp
Detail46::PFN_glNamedBufferSubData glNamedBufferSubData = nullptr
```

字段 `glNamedBufferSubData`：保存所属类型的状态。

#### `Gl46Procs::glGetNamedBufferSubData`（字段）

```cpp
Detail46::PFN_glGetNamedBufferSubData glGetNamedBufferSubData = nullptr
```

字段 `glGetNamedBufferSubData`：保存所属类型的状态。

#### `Gl46Procs::glMapNamedBufferRange`（字段）

```cpp
Detail46::PFN_glMapNamedBufferRange glMapNamedBufferRange = nullptr
```

字段 `glMapNamedBufferRange`：保存所属类型的状态。

#### `Gl46Procs::glUnmapNamedBuffer`（字段）

```cpp
Detail46::PFN_glUnmapNamedBuffer glUnmapNamedBuffer = nullptr
```

字段 `glUnmapNamedBuffer`：保存所属类型的状态。

#### `Gl46Procs::glCreateVertexArrays`（字段）

```cpp
Detail46::PFN_glCreateVertexArrays glCreateVertexArrays = nullptr
```

字段 `glCreateVertexArrays`：保存所属类型的状态。

#### `Gl46Procs::glEnableVertexArrayAttrib`（字段）

```cpp
Detail46::PFN_glEnableVertexArrayAttrib glEnableVertexArrayAttrib = nullptr
```

字段 `glEnableVertexArrayAttrib`：保存所属类型的状态。

#### `Gl46Procs::glDisableVertexArrayAttrib`（字段）

```cpp
Detail46::PFN_glDisableVertexArrayAttrib glDisableVertexArrayAttrib = nullptr
```

字段 `glDisableVertexArrayAttrib`：保存所属类型的状态。

#### `Gl46Procs::glVertexArrayAttribFormat`（字段）

```cpp
Detail46::PFN_glVertexArrayAttribFormat glVertexArrayAttribFormat = nullptr
```

字段 `glVertexArrayAttribFormat`：保存所属类型的状态。

#### `Gl46Procs::glVertexArrayAttribBinding`（字段）

```cpp
Detail46::PFN_glVertexArrayAttribBinding glVertexArrayAttribBinding = nullptr
```

字段 `glVertexArrayAttribBinding`：保存所属类型的状态。

#### `Gl46Procs::glVertexArrayVertexBuffer`（字段）

```cpp
Detail46::PFN_glVertexArrayVertexBuffer glVertexArrayVertexBuffer = nullptr
```

字段 `glVertexArrayVertexBuffer`：保存所属类型的状态。

#### `Gl46Procs::glVertexArrayElementBuffer`（字段）

```cpp
Detail46::PFN_glVertexArrayElementBuffer glVertexArrayElementBuffer = nullptr
```

字段 `glVertexArrayElementBuffer`：保存所属类型的状态。

#### `Gl46Procs::glCreateTextures`（字段）

```cpp
Detail46::PFN_glCreateTextures glCreateTextures = nullptr
```

字段 `glCreateTextures`：保存所属类型的状态。

#### `Gl46Procs::glTextureStorage2D`（字段）

```cpp
Detail46::PFN_glTextureStorage2D glTextureStorage2D = nullptr
```

字段 `glTextureStorage2D`：保存所属类型的状态。

#### `Gl46Procs::glTextureSubImage2D`（字段）

```cpp
Detail46::PFN_glTextureSubImage2D glTextureSubImage2D = nullptr
```

字段 `glTextureSubImage2D`：保存所属类型的状态。

#### `Gl46Procs::glTextureParameteri`（字段）

```cpp
Detail46::PFN_glTextureParameteri glTextureParameteri = nullptr
```

字段 `glTextureParameteri`：保存所属类型的状态。

#### `Gl46Procs::glGenerateTextureMipmap`（字段）

```cpp
Detail46::PFN_glGenerateTextureMipmap glGenerateTextureMipmap = nullptr
```

字段 `glGenerateTextureMipmap`：保存所属类型的状态。

#### `Gl46Procs::glBindTextureUnit`（字段）

```cpp
Detail46::PFN_glBindTextureUnit glBindTextureUnit = nullptr
```

字段 `glBindTextureUnit`：保存所属类型的状态。

#### `Gl46Procs::glCreateFramebuffers`（字段）

```cpp
Detail46::PFN_glCreateFramebuffers glCreateFramebuffers = nullptr
```

字段 `glCreateFramebuffers`：保存所属类型的状态。

#### `Gl46Procs::glDeleteFramebuffers`（字段）

```cpp
Detail46::PFN_glDeleteFramebuffers glDeleteFramebuffers = nullptr
```

字段 `glDeleteFramebuffers`：保存所属类型的状态。

#### `Gl46Procs::glNamedFramebufferTexture`（字段）

```cpp
Detail46::PFN_glNamedFramebufferTexture glNamedFramebufferTexture = nullptr
```

字段 `glNamedFramebufferTexture`：保存所属类型的状态。

#### `Gl46Procs::glNamedFramebufferRenderbuffer`（字段）

```cpp
Detail46::PFN_glNamedFramebufferRenderbuffer glNamedFramebufferRenderbuffer = nullptr
```

字段 `glNamedFramebufferRenderbuffer`：保存所属类型的状态。

#### `Gl46Procs::glCreateRenderbuffers`（字段）

```cpp
Detail46::PFN_glCreateRenderbuffers glCreateRenderbuffers = nullptr
```

字段 `glCreateRenderbuffers`：保存所属类型的状态。

#### `Gl46Procs::glDeleteRenderbuffers`（字段）

```cpp
Detail46::PFN_glDeleteRenderbuffers glDeleteRenderbuffers = nullptr
```

字段 `glDeleteRenderbuffers`：保存所属类型的状态。

#### `Gl46Procs::glNamedRenderbufferStorageMultisample`（字段）

```cpp
Detail46::PFN_glNamedRenderbufferStorageMultisample glNamedRenderbufferStorageMultisample = nullptr
```

字段 `glNamedRenderbufferStorageMultisample`：保存所属类型的状态。

#### `Gl46Procs::glBlitNamedFramebuffer`（字段）

```cpp
Detail46::PFN_glBlitNamedFramebuffer glBlitNamedFramebuffer = nullptr
```

字段 `glBlitNamedFramebuffer`：保存所属类型的状态。

#### `Gl46Procs::glCheckNamedFramebufferStatus`（字段）

```cpp
Detail46::PFN_glCheckNamedFramebufferStatus glCheckNamedFramebufferStatus = nullptr
```

字段 `glCheckNamedFramebufferStatus`：保存所属类型的状态。

#### `Gl46Procs::glClearNamedFramebufferfv`（字段）

```cpp
Detail46::PFN_glClearNamedFramebufferfv glClearNamedFramebufferfv = nullptr
```

字段 `glClearNamedFramebufferfv`：保存所属类型的状态。

#### `Gl46Procs::glDispatchCompute`（字段）

```cpp
Detail46::PFN_glDispatchCompute glDispatchCompute = nullptr
```

字段 `glDispatchCompute`：保存所属类型的状态。

#### `Gl46Procs::glDispatchComputeIndirect`（字段）

```cpp
Detail46::PFN_glDispatchComputeIndirect glDispatchComputeIndirect = nullptr
```

字段 `glDispatchComputeIndirect`：保存所属类型的状态。

#### `Gl46Procs::glMemoryBarrier`（字段）

```cpp
Detail46::PFN_glMemoryBarrier glMemoryBarrier = nullptr
```

字段 `glMemoryBarrier`：保存所属类型的状态。

#### `Gl46Procs::glBindImageTexture`（字段）

```cpp
Detail46::PFN_glBindImageTexture glBindImageTexture = nullptr
```

字段 `glBindImageTexture`：保存所属类型的状态。

#### `Gl46Procs::glShaderStorageBlockBinding`（字段）

```cpp
Detail46::PFN_glShaderStorageBlockBinding glShaderStorageBlockBinding = nullptr
```

字段 `glShaderStorageBlockBinding`：保存所属类型的状态。

#### `Gl46Procs::glDrawArraysIndirect`（字段）

```cpp
Detail46::PFN_glDrawArraysIndirect glDrawArraysIndirect = nullptr
```

字段 `glDrawArraysIndirect`：保存所属类型的状态。

#### `Gl46Procs::glDrawElementsIndirect`（字段）

```cpp
Detail46::PFN_glDrawElementsIndirect glDrawElementsIndirect = nullptr
```

字段 `glDrawElementsIndirect`：保存所属类型的状态。

#### `Gl46Procs::glMultiDrawArraysIndirect`（字段）

```cpp
Detail46::PFN_glMultiDrawArraysIndirect glMultiDrawArraysIndirect = nullptr
```

字段 `glMultiDrawArraysIndirect`：保存所属类型的状态。

#### `Gl46Procs::glFenceSync`（字段）

```cpp
Detail46::PFN_glFenceSync glFenceSync = nullptr
```

字段 `glFenceSync`：保存所属类型的状态。

#### `Gl46Procs::glClientWaitSync`（字段）

```cpp
Detail46::PFN_glClientWaitSync glClientWaitSync = nullptr
```

字段 `glClientWaitSync`：保存所属类型的状态。

#### `Gl46Procs::glDeleteSync`（字段）

```cpp
Detail46::PFN_glDeleteSync glDeleteSync = nullptr
```

字段 `glDeleteSync`：保存所属类型的状态。

#### `Gl46Procs::glGenQueries`（字段）

```cpp
Detail46::PFN_glGenQueries glGenQueries = nullptr
```

字段 `glGenQueries`：保存所属类型的状态。

#### `Gl46Procs::glDeleteQueries`（字段）

```cpp
Detail46::PFN_glDeleteQueries glDeleteQueries = nullptr
```

字段 `glDeleteQueries`：保存所属类型的状态。

#### `Gl46Procs::glBeginQuery`（字段）

```cpp
Detail46::PFN_glBeginQuery glBeginQuery = nullptr
```

字段 `glBeginQuery`：保存所属类型的状态。

#### `Gl46Procs::glEndQuery`（字段）

```cpp
Detail46::PFN_glEndQuery glEndQuery = nullptr
```

字段 `glEndQuery`：保存所属类型的状态。

#### `Gl46Procs::glGetQueryObjectiv`（字段）

```cpp
Detail46::PFN_glGetQueryObjectiv glGetQueryObjectiv = nullptr
```

字段 `glGetQueryObjectiv`：保存所属类型的状态。

#### `Gl46Procs::glGetQueryObjectui64v`（字段）

```cpp
Detail46::PFN_glGetQueryObjectui64v glGetQueryObjectui64v = nullptr
```

字段 `glGetQueryObjectui64v`：保存所属类型的状态。

#### `Gl46Procs::glDebugMessageCallback`（字段）

```cpp
Detail46::PFN_glDebugMessageCallback glDebugMessageCallback = nullptr
```

字段 `glDebugMessageCallback`：保存所属类型的状态。

#### `Gl46Procs::glDebugMessageControl`（字段）

```cpp
Detail46::PFN_glDebugMessageControl glDebugMessageControl = nullptr
```

字段 `glDebugMessageControl`：保存所属类型的状态。

#### `Gl46Procs::glPushDebugGroup`（字段）

```cpp
Detail46::PFN_glPushDebugGroup glPushDebugGroup = nullptr
```

字段 `glPushDebugGroup`：保存所属类型的状态。

#### `Gl46Procs::glPopDebugGroup`（字段）

```cpp
Detail46::PFN_glPopDebugGroup glPopDebugGroup = nullptr
```

字段 `glPopDebugGroup`：保存所属类型的状态。

#### `Gl46Procs::glObjectLabel`（字段）

```cpp
Detail46::PFN_glObjectLabel glObjectLabel = nullptr
```

字段 `glObjectLabel`：保存所属类型的状态。

#### `Gl46Procs::glCreateSamplers`（字段）

```cpp
Detail46::PFN_glCreateSamplers glCreateSamplers = nullptr
```

字段 `glCreateSamplers`：保存所属类型的状态。

#### `Gl46Procs::glDeleteSamplers`（字段）

```cpp
Detail46::PFN_glDeleteSamplers glDeleteSamplers = nullptr
```

字段 `glDeleteSamplers`：保存所属类型的状态。

#### `Gl46Procs::glBindSampler`（字段）

```cpp
Detail46::PFN_glBindSampler glBindSampler = nullptr
```

字段 `glBindSampler`：保存所属类型的状态。

#### `Gl46Procs::glSamplerParameteri`（字段）

```cpp
Detail46::PFN_glSamplerParameteri glSamplerParameteri = nullptr
```

字段 `glSamplerParameteri`：保存所属类型的状态。

#### `Gl46Procs::glSamplerParameterf`（字段）

```cpp
Detail46::PFN_glSamplerParameterf glSamplerParameterf = nullptr
```

字段 `glSamplerParameterf`：保存所属类型的状态。

#### `Gl46Procs::glGetStringi`（字段）

```cpp
Detail46::PFN_glGetStringi glGetStringi = nullptr
```

字段 `glGetStringi`：保存所属类型的状态。

#### `Gl46Procs::glGetIntegeri_v`（字段）

```cpp
Detail46::PFN_glGetIntegeri_v glGetIntegeri_v = nullptr
```

字段 `glGetIntegeri_v`：保存所属类型的状态。

#### `Gl46Procs::glClipControl`（字段）

```cpp
Detail46::PFN_glClipControl glClipControl = nullptr
```

字段 `glClipControl`：保存所属类型的状态。

#### `Gl46Procs::glPolygonOffsetClamp`（字段）

```cpp
Detail46::PFN_glPolygonOffsetClamp glPolygonOffsetClamp = nullptr
```

字段 `glPolygonOffsetClamp`：保存所属类型的状态。

#### `Gl46Procs::glClearBufferfv`（字段）

```cpp
Detail46::PFN_glClearBufferfv glClearBufferfv = nullptr
```

字段 `glClearBufferfv`：保存所属类型的状态。

#### `Gl46Procs::glCopyImageSubData`（字段）

```cpp
Detail46::PFN_glCopyImageSubData glCopyImageSubData = nullptr
```

字段 `glCopyImageSubData`：保存所属类型的状态。

#### `Gl46Procs::glTextureView`（字段）

```cpp
Detail46::PFN_glTextureView glTextureView = nullptr
```

字段 `glTextureView`：保存所属类型的状态。

#### `Gl46Procs::Instance`（方法）

```cpp
static Gl46Procs& Instance() noexcept
```

全局唯一实例；所有 RAII 包装都从这里取入口。

- 返回：可写的表。
#### `Gl46Procs::Generation`（方法）

```cpp
static UInt64 Generation() noexcept
```

当前函数表所属世代；Unload() 会递增。

- 返回：世代号。
- 说明：RAII 对象在创建时记录世代，析构时只在同一世代才删除 GL 名字。 否则"旧上下文对象 A → Unload → 新上下文 Load（GL 名字复用）→ A 析构" 会用新表删掉新对象的名字。
#### `Gl46Procs::generationCounter`（字段）

```cpp
static inline UInt64 generationCounter
```

字段 `generationCounter`：保存所属类型的状态。

#### `Gl46Procs::Unload`（方法）

```cpp
static void Unload() noexcept
```

清空全部函数指针（含 1.1 表）。

- 说明：上下文销毁后必须调用，否则表里留着上一个上下文的地址：驱动卸载或 上下文丢失后再调就是野指针。清空后世代递增；存活的 RAII 对象析构时会跳过删除， 而不是拿新表的入口去删一个可能已被复用的同名 GL 对象（泄漏优于误删）。
#### `Gl46Procs::Load`（方法）

```cpp
bool Load(Detail46::Loader loader = nullptr) noexcept
```

装填全部入口。

- 参数 `loader`：自定义装载器；为空时用 wglGetProcAddress。
- 返回：核心 4.6 能力（计算 + DSA + 同步）齐全时 true。
- 说明：调用前必须已有当前上下文，否则 wglGetProcAddress 全部返回空。 缺失的入口只是保持 nullptr，不抛异常也不阻断装载：4.6 的某些扩展 入口在合规驱动上也可能有名无实，调用方应先用 IsComplete() 判定。
#### `Gl46Procs::IsComplete`（方法）

```cpp
bool IsComplete() const noexcept
```

核心入口是否齐全（计算 + DSA + 同步）。

- 返回：FirstMissing() 为空时 true。
#### `Gl46Procs::FirstMissing`（方法）

```cpp
const char* FirstMissing() const noexcept
```

第一个缺失的核心入口名，供诊断直接打进日志。

- 返回：入口名；全部齐全时返回 nullptr。
#### `DefaultDebugCallback`（方法）

```cpp
inline void ASL_GL46_CALL DefaultDebugCallback(GlEnum, GlEnum type, GlUint id, GlEnum severity, GlSizei, const GlChar* message, const void*) noexcept
```

默认调试回调：把驱动消息送到调试器（OutputDebugStringA），不弹窗、不记录日志文件。

- 参数 `type`：消息类型（错误 / 性能 / 警告 / 提示）。
- 参数 `id`：驱动侧消息号。
- 参数 `severity`：严重级别。
- 参数 `message`：驱动生成的文本。
#### `InstallDefaultDebugCallback`（方法）

```cpp
inline void InstallDefaultDebugCallback(bool synchronous) noexcept
```

安装默认回调并打开 GL_DEBUG_OUTPUT。

- 参数 `synchronous`：true 时同步回调（出错点即可断点），代价是每次调用都要等驱动。
#### `GlContextRequest`（类型）

```cpp
struct GlContextRequest {
```

上下文请求参数；默认即"4.6 Core，前向兼容，单采样"。

#### `GlContextRequest::Major`（字段）

```cpp
int Major = 4
```

字段 `Major`：保存所属类型的状态。

#### `GlContextRequest::Minor`（字段）

```cpp
int Minor = 6
```

字段 `Minor`：保存所属类型的状态。

#### `GlContextRequest::CoreProfile`（字段）

```cpp
bool CoreProfile = true
```

字段 `CoreProfile`：保存所属类型的状态。

#### `GlContextRequest::ForwardCompatible`（字段）

```cpp
bool ForwardCompatible = true
```

字段 `ForwardCompatible`：保存所属类型的状态。

#### `GlContextRequest::Debug`（字段）

```cpp
bool Debug = false
```

请求调试上下文（KHR_debug 消息 + 驱动侧校验层更积极）。

#### `GlContextRequest::Samples`（字段）

```cpp
int Samples
```

MSAA 采样数；0 表示单采样，>0 时优先走 wglChoosePixelFormatARB。

#### `GlContextRequest::ColorBits`（字段）

```cpp
int ColorBits = 32
```

字段 `ColorBits`：保存所属类型的状态。

#### `GlContextRequest::DepthBits`（字段）

```cpp
int DepthBits = 24
```

字段 `DepthBits`：保存所属类型的状态。

#### `GlContextRequest::StencilBits`（字段）

```cpp
int StencilBits = 8
```

字段 `StencilBits`：保存所属类型的状态。

#### `Gl46WglArb`（类型）

```cpp
struct Gl46WglArb {
```

WGL 扩展入口缓存：来自一次性的 dummy 上下文。

#### `Gl46WglArb::ChoosePixelFormat`（字段）

```cpp
PFN_wglChoosePixelFormatARB ChoosePixelFormat = nullptr
```

字段 `ChoosePixelFormat`：保存所属类型的状态。

#### `Gl46WglArb::CreateContextAttribs`（字段）

```cpp
PFN_wglCreateContextAttribsARB CreateContextAttribs = nullptr
```

字段 `CreateContextAttribs`：保存所属类型的状态。

#### `Gl46WglArb::GetPixelFormatAttribiv`（字段）

```cpp
PFN_wglGetPixelFormatAttribivARB GetPixelFormatAttribiv = nullptr
```

字段 `GetPixelFormatAttribiv`：保存所属类型的状态。

#### `Gl46WglArb::Attempted`（字段）

```cpp
bool Attempted = false
```

是否已经尝试过初始化；失败也置位，避免每次都建 dummy 窗口。

#### `Arb`（方法）

```cpp
inline Gl46WglArb& Arb() noexcept
```

WGL 扩展缓存的唯一实例。

- 返回：可写缓存。
#### `CreateHiddenWindow`（方法）

```cpp
inline bool CreateHiddenWindow(const wchar_t* className, int width, int height, HWND& outWindow, HDC& outDc) noexcept
```

建一个不显示的窗口并取它的 DC。

- 参数 `className`：已注册或待注册的窗口类名。
- 参数 `width`：窗口宽（像素）。
- 参数 `height`：窗口高（像素）。
- 参数 `outWindow`：输出窗口句柄。
- 参数 `outDc`：输出设备上下文（CS_OWNDC，随窗口销毁）。
- 返回：成功时 true。
- 说明：类样式用 CS_OWNDC：GL 要求像素格式与 DC 一一对应，共享 DC 会让 SetPixelFormat 的"只能设一次"约束在窗口之间互相污染。
#### `InitializeArb`（方法）

```cpp
inline bool InitializeArb() noexcept
```

用一次性的 legacy 上下文取 wglChoosePixelFormatARB / wglCreateContextAttribsARB。

- 返回：CreateContextAttribs 可用时 true。
- 说明：ARB 入口只在"已有当前上下文"时才被 wglGetProcAddress 认识，所以必须 先建一个 1.1 上下文。这个 dummy 窗口/上下文用完立刻销毁，不留给调用方； 结果缓存在 Arb() 里，第二次调用直接返回。失败也缓存，避免每个 Create 都白建一次窗口。
#### `ApplyPixelFormat`（方法）

```cpp
inline bool ApplyPixelFormat(HDC dc, const GlContextRequest& request) noexcept
```

按请求挑像素格式并设到 DC 上。

- 参数 `dc`：目标 DC；同一 DC 只应调用一次 SetPixelFormat。
- 参数 `request`：请求参数（用到颜色/深度/模板位与采样数）。
- 返回：DC 上有可用像素格式时 true。
- 说明：有 MSAA 请求且 ARB 入口可用时走 wglChoosePixelFormatARB，否则退回 ChoosePixelFormat（无 MSAA）。SetPixelFormat 返回失败时仍返回 true： 调用方可能传进来一个已经设过格式的 DC，这时"失败"其实是幂等冲突， 真正的判据是随后的上下文创建是否成功。
#### `CreateContextWithFallback`（方法）

```cpp
inline HGLRC CreateContextWithFallback(HDC dc, const GlContextRequest& request, int& majorOut, int& minorOut) noexcept
```

按 4.6 → 4.5 → 4.3 → 3.3 逐级回退创建上下文。

- 参数 `dc`：已设像素格式的 DC。
- 参数 `request`：请求参数（Major/Minor 作为上限）。
- 参数 `majorOut`：实际创建的版本主号；退回 legacy 时为 0。
- 参数 `minorOut`：实际创建的版本次号；退回 legacy 时为 0。
- 返回：上下文句柄；全部失败时 nullptr（此时不产生任何泄漏）。
- 说明：逐级回退而不是"一次 4.6 失败就放弃"：远程桌面、旧驱动、虚拟机的 ICD 常常只到 4.5 或 3.3，能跑起来比严格 4.6 更有价值。最后一级 wglCreateContext 拿到的是兼容档上下文（可能是 1.1 软件实现）， 只保证 glGetString 一类 1.1 调用可用。
#### `GlContext46`（类型）

```cpp
class GlContext46 final {
```

拥有一个 HGLRC 的 4.6 上下文；move-only，析构释放。

#### `GlContext46::GlContext46`（方法）

```cpp
GlContext46()
```

构造 `GlContext46`：按参数初始化实例。

#### `GlContext46::GlContext46`（方法）

```cpp
GlContext46(const GlContext46&)
```

构造 `GlContext46`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const GlContext46&`。
#### `GlContext46::operator`（方法）

```cpp
GlContext46& operator=(const GlContext46&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const GlContext46&`。
- 返回：操作结果。
#### `GlContext46::GlContext46`（方法）

```cpp
GlContext46(GlContext46&& other) noexcept : context(other.context), dc(other.dc), window(other.window), ownsWindow(other.ownsWindow)
```

接管另一个上下文的句柄与窗口所有权。

- 参数 `other`：源对象，移出后为空。
#### `GlContext46::operator`（方法）

```cpp
GlContext46& operator=(GlContext46&& other) noexcept
```

释放自身后接管源对象。

- 参数 `other`：源对象，移出后为空。
- 返回：自身引用。
#### `GlContext46::~GlContext46`（方法）

```cpp
~GlContext46()
```

释放上下文；若它是当前线程的当前上下文，先解绑。

#### `GlContext46::Create`（方法）

```cpp
static bool Create(HDC dc, const GlContextRequest& request, GlContext46& out)
```

在已有 DC 上创建上下文。

- 参数 `dc`：窗口或内存 DC；本函数会设置像素格式。
- 参数 `request`：版本 / Profile / MSAA / 位深请求。
- 参数 `out`：输出上下文；失败时保持原状。
- 返回：拿到可用上下文时 true（含回退到 4.5/4.3/3.3/legacy）。
- 说明：成功后上下文**已经**在调用线程上 current，并已自动装填 Gl46Procs； 装填是否完整取决于实际版本（回退到 3.3 时 DSA/计算入口自然缺失， 用 Gl46Procs::IsComplete() 判定）。同一 DC 上重复调用会因 SetPixelFormat 只能设一次而表现不确定，需要多个上下文请各自准备 DC。
#### `GlContext46::CreateOnHiddenWindow`（方法）

```cpp
static bool CreateOnHiddenWindow(const GlContextRequest& request, GlContext46& out)
```

自建隐藏窗口并创建上下文，调用方不需要准备任何窗口资源。

- 参数 `request`：版本 / Profile / MSAA / 位深请求。
- 参数 `out`：输出上下文；失败时保持原状。
- 返回：成功时 true；窗口与 DC 由 out 析构时一并销毁。
- 说明：适合后台渲染、计算、离线烘焙等没有窗口系统的场景。创建过程会先建 一个 8×8 的 dummy 窗口取 ARB 入口（见 InitializeArb），成功后再建 64×64 的真实窗口；dummy 用完立即销毁。
#### `GlContext46::MakeCurrent`（方法）

```cpp
void MakeCurrent()
```

把上下文绑到调用线程。

- 说明：没有上下文时等价于解绑；跨线程调用前必须确保 HGLRC 未被其他线程占用。
#### `GlContext46::ReleaseCurrent`（方法）

```cpp
void ReleaseCurrent()
```

从当前线程解绑（上下文本身保留，可再次 MakeCurrent）。

#### `GlContext46::IsCurrent`（方法）

```cpp
bool IsCurrent() const noexcept
```

判断本上下文是否就是调用线程的当前上下文。

- 返回：是当前上下文时 true。
#### `GlContext46::MajorVersion`（方法）

```cpp
int MajorVersion() const noexcept
```

主版本号。

- 返回：版本主号；无上下文或 legacy 上下文解析失败时为 0。
- 说明：优先查 GL_MAJOR_VERSION（3.0+ 才有），拿不到时解析 GL_VERSION 字符串 的前导数字，这样 1.1 兼容档也能报出真实版本。
#### `GlContext46::MinorVersion`（方法）

```cpp
int MinorVersion() const noexcept
```

次版本号。

- 返回：版本次号；无上下文或解析失败时为 0。
#### `GlContext46::IsAtLeast`（方法）

```cpp
bool IsAtLeast(int major, int minor) const noexcept
```

版本是否不低于给定值。

- 参数 `major`：要求的主版本。
- 参数 `minor`：要求的次版本。
- 返回：满足 (major, minor) 或更高时 true。
#### `GlContext46::Handle`（方法）

```cpp
HGLRC Handle() const noexcept
```

底层 HGLRC 句柄（交给外部 API 时用）。

- 返回：上下文句柄；空对象为 nullptr。
#### `GlContext46::DeviceContext`（方法）

```cpp
HDC DeviceContext() const noexcept
```

创建时使用的 DC。

- 返回：设备上下文；空对象为 nullptr。
#### `GlContext46::Window`（方法）

```cpp
HWND Window() const noexcept
```

自建隐藏窗口的句柄（CreateOnHiddenWindow 才有）。

- 返回：窗口句柄；由外部提供 DC 时为 nullptr。
#### `Gl46Info`（类型）

```cpp
struct Gl46Info {
```

设备与能力摘要；字段在 Query() 里一次性填好，之后只读。

#### `Gl46Info::Vendor`（字段）

```cpp
String Vendor
```

字段 `Vendor`：保存所属类型的状态。

#### `Gl46Info::Renderer`（字段）

```cpp
String Renderer
```

字段 `Renderer`：保存所属类型的状态。

#### `Gl46Info::Version`（字段）

```cpp
String Version
```

字段 `Version`：保存所属类型的状态。

#### `Gl46Info::ShadingLanguageVersion`（字段）

```cpp
String ShadingLanguageVersion
```

字段 `ShadingLanguageVersion`：保存所属类型的状态。

#### `Gl46Info::Major`（字段）

```cpp
int Major
```

字段 `Major`：保存所属类型的状态。

#### `Gl46Info::Minor`（字段）

```cpp
int Minor
```

字段 `Minor`：保存所属类型的状态。

#### `Gl46Info::MaxShaderStorageBlockSize`（字段）

```cpp
Int64 MaxShaderStorageBlockSize
```

字段 `MaxShaderStorageBlockSize`：保存所属类型的状态。

#### `Gl46Info::MaxComputeWorkGroupInvocations`（字段）

```cpp
int MaxComputeWorkGroupInvocations
```

字段 `MaxComputeWorkGroupInvocations`：保存所属类型的状态。

#### `Gl46Info::MaxComputeWorkGroupCount`（字段）

```cpp
int MaxComputeWorkGroupCount[3] = {0, 0, 0}
```

字段 `MaxComputeWorkGroupCount`：保存所属类型的状态。

#### `Gl46Info::MaxComputeWorkGroupSize`（字段）

```cpp
int MaxComputeWorkGroupSize[3] = {0, 0, 0}
```

字段 `MaxComputeWorkGroupSize`：保存所属类型的状态。

#### `Gl46Info::MaxTextureSize`（字段）

```cpp
int MaxTextureSize
```

字段 `MaxTextureSize`：保存所属类型的状态。

#### `Gl46Info::MaxSamples`（字段）

```cpp
int MaxSamples
```

字段 `MaxSamples`：保存所属类型的状态。

#### `Gl46Info::MaxAnisotropy`（字段）

```cpp
float MaxAnisotropy = 0.0f
```

字段 `MaxAnisotropy`：保存所属类型的状态。

#### `Gl46Info::Extensions`（字段）

```cpp
Collections::List<String> Extensions
```

扩展名清单；Query() 返回前已按字典序排好，HasExtension 依赖这一点。

#### `Gl46Info::Query`（方法）

```cpp
static Gl46Info Query()
```

读取当前上下文的全部摘要字段。

- 返回：填好的摘要；没有当前上下文时返回全零对象。
- 说明：必须在有当前上下文的线程上调用。扩展清单优先用 glGetStringi 逐条取（3.0+），拿不到再退回 glGetString(GL_EXTENSIONS) 的空格分隔 整串 —— 后者在 4.6 core 里已被移除，只在兼容档上下文出现。
#### `Gl46Info::HasExtension`（方法）

```cpp
bool HasExtension(const StringView& name) const noexcept
```

扩展是否受支持（对已排序清单做二分）。

- 参数 `name`：扩展名，例如 `"GL_ARB_bindless_texture"`；大小写敏感。
- 返回：存在时 true。
#### `Gl46Info::ToText`（方法）

```cpp
String ToText() const
```

多行人读摘要，直接丢进日志或异常信息即可。

- 返回：形如 `"Vendor : ...\nContext: 4.6\n..."` 的文本。
#### `Gl46Buffer`（类型）

```cpp
class Gl46Buffer final {
```

不可变存储缓冲（DSA，glNamedBufferStorage）。

- 说明：用不可变存储而不是 glNamedBufferData：4.6 里 glMapNamedBufferRange 的 persistent/coherent 映射只对不可变存储有效，且驱动能据此做更好的放置。 需要重新分配时只能新建对象 —— 这是 GL 的语义，不是本包装的限制。
#### `Gl46Buffer::Gl46Buffer`（方法）

```cpp
Gl46Buffer()
```

构造 `Gl46Buffer`：按参数初始化实例。

#### `Gl46Buffer::Gl46Buffer`（方法）

```cpp
Gl46Buffer(const Gl46Buffer&)
```

构造 `Gl46Buffer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Gl46Buffer&`。
#### `Gl46Buffer::operator`（方法）

```cpp
Gl46Buffer& operator=(const Gl46Buffer&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Gl46Buffer&`。
- 返回：操作结果。
#### `Gl46Buffer::Gl46Buffer`（方法）

```cpp
Gl46Buffer(Gl46Buffer&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration), byteSize(other.byteSize)
```

转移句柄与大小记录。

- 参数 `other`：源对象，移出后句柄清零。
#### `Gl46Buffer::operator`（方法）

```cpp
Gl46Buffer& operator=(Gl46Buffer&& other) noexcept
```

释放自身后接管源对象。

- 参数 `other`：源对象，移出后句柄清零。
- 返回：自身引用。
#### `Gl46Buffer::~Gl46Buffer`（方法）

```cpp
~Gl46Buffer()
```

删除 GL 缓冲；表为空或句柄为 0 时无操作。

#### `Gl46Buffer::Storage`（方法）

```cpp
bool Storage(GlSizeiptr size, const void* data, GlBitfield flags)
```

分配不可变存储并（可选）上传初始数据。

- 参数 `size`：字节数。
- 参数 `data`：初始数据；为空表示只分配不初始化。
- 参数 `flags`：用途位，例如 `DynamicStorageBit` / `MapPersistentBit`。
- 返回：成功时 true；入口缺失或 size 为负时 false。
- 说明：只能对同一个对象调用一次：不可变存储不允许二次 glNamedBufferStorage。
#### `Gl46Buffer::SubData`（方法）

```cpp
bool SubData(GlIntptr offset, GlSizeiptr size, const void* data)
```

写入子区间。

- 参数 `offset`：字节偏移，须落在 [0, Size() - size]。
- 参数 `size`：字节数。
- 参数 `data`：源数据，不得为空。
- 返回：成功时 true；入口缺失或对象为空时 false。
#### `Gl46Buffer::MapRange`（方法）

```cpp
void* MapRange(GlIntptr offset, GlSizeiptr size, GlBitfield access)
```

映射一段区间。

- 参数 `offset`：字节偏移。
- 参数 `size`：映射长度。
- 参数 `access`：访问位，例如 `MapReadBit | MapWriteBit`。
- 返回：映射到的 CPU 地址；失败或入口缺失时 nullptr。
- 说明：映射期间不得删除/重建该缓冲；用完必须 Unmap()，否则驱动无法回收。
#### `Gl46Buffer::Unmap`（方法）

```cpp
bool Unmap()
```

解除映射。

- 返回：成功时 true（驱动返回 GL_TRUE）；未映射或入口缺失时 false。
#### `Gl46Buffer::BindBase`（方法）

```cpp
bool BindBase(GlEnum target, GlUint index) const
```

把缓冲绑到某个索引化目标（UBO/SSBO/图像）。

- 参数 `target`：目标，例如 `ShaderStorageBuffer`。
- 参数 `index`：绑定索引，须小于该目标的上限。
- 返回：成功时 true；入口缺失或对象为空时 false。
#### `Gl46Buffer::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

GL 对象名。

- 返回：句柄；空对象为 0。
#### `Gl46Buffer::Size`（方法）

```cpp
GlSizeiptr Size() const noexcept
```

分配时记录的字节数。

- 返回：大小；未分配为 0。
#### `Gl46VertexArray`（类型）

```cpp
class Gl46VertexArray final {
```

顶点数组对象（DSA：全部设置都带 vaobj 参数，不 bind）。

#### `Gl46VertexArray::Gl46VertexArray`（方法）

```cpp
Gl46VertexArray()
```

立即创建一个 VAO；入口缺失时保持 0 号句柄。

#### `Gl46VertexArray::Gl46VertexArray`（方法）

```cpp
Gl46VertexArray(const Gl46VertexArray&)
```

构造 `Gl46VertexArray`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Gl46VertexArray&`。
#### `Gl46VertexArray::operator`（方法）

```cpp
Gl46VertexArray& operator=(const Gl46VertexArray&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Gl46VertexArray&`。
- 返回：操作结果。
#### `Gl46VertexArray::Gl46VertexArray`（方法）

```cpp
Gl46VertexArray(Gl46VertexArray&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration)
```

转移句柄。

- 参数 `other`：源对象，移出后句柄清零。
#### `Gl46VertexArray::operator`（方法）

```cpp
Gl46VertexArray& operator=(Gl46VertexArray&& other) noexcept
```

释放自身后接管源对象。

- 参数 `other`：源对象，移出后句柄清零。
- 返回：自身引用。
#### `Gl46VertexArray::~Gl46VertexArray`（方法）

```cpp
~Gl46VertexArray()
```

删除 VAO；表为空或句柄为 0 时无操作。

#### `Gl46VertexArray::BindVertexBuffer`（方法）

```cpp
void BindVertexBuffer(GlUint bindingIndex, const Gl46Buffer& buffer, GlIntptr offset, GlSizei stride)
```

把缓冲绑到一个顶点缓冲绑定槽。

- 参数 `bindingIndex`：绑定槽号（与 attrib 的 binding 对应）。
- 参数 `buffer`：顶点缓冲。
- 参数 `offset`：首个顶点的字节偏移。
- 参数 `stride`：顶点步长（字节）。
#### `Gl46VertexArray::AttribFormat`（方法）

```cpp
void AttribFormat(GlUint attribIndex, GlInt size, GlEnum type, bool normalized, GlUint relativeOffset)
```

声明一个属性的格式（分量数 / 类型 / 归一化 / 槽内偏移）。

- 参数 `attribIndex`：属性位置，对应着色器里的 `layout(location=...)`。
- 参数 `size`：分量数 1~4，或 `GL_BGRA`。
- 参数 `type`：分量类型，例如 `Float`。
- 参数 `normalized`：整型分量是否归一化到 [0,1]。
- 参数 `relativeOffset`：相对绑定槽起点的字节偏移。
#### `Gl46VertexArray::AttribBinding`（方法）

```cpp
void AttribBinding(GlUint attribIndex, GlUint bindingIndex)
```

把属性接到某个绑定槽。

- 参数 `attribIndex`：属性位置。
- 参数 `bindingIndex`：绑定槽号。
#### `Gl46VertexArray::EnableAttrib`（方法）

```cpp
void EnableAttrib(GlUint attribIndex)
```

启用属性数组。

- 参数 `attribIndex`：属性位置。
#### `Gl46VertexArray::DisableAttrib`（方法）

```cpp
void DisableAttrib(GlUint attribIndex)
```

关闭属性数组（改为常量属性）。

- 参数 `attribIndex`：属性位置。
#### `Gl46VertexArray::SetElementBuffer`（方法）

```cpp
void SetElementBuffer(const Gl46Buffer& buffer)
```

指定索引缓冲（可为 0 解除）。

- 参数 `buffer`：索引缓冲。
#### `Gl46VertexArray::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

GL 对象名。

- 返回：句柄；空对象为 0。
#### `Gl46Texture2D`（类型）

```cpp
class Gl46Texture2D final {
```

2D 纹理（DSA 不可变存储 + 直接按单元绑定）。

#### `Gl46Texture2D::Gl46Texture2D`（方法）

```cpp
Gl46Texture2D()
```

立即创建纹理对象；入口缺失时保持 0 号句柄。

#### `Gl46Texture2D::Gl46Texture2D`（方法）

```cpp
Gl46Texture2D(const Gl46Texture2D&)
```

构造 `Gl46Texture2D`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Gl46Texture2D&`。
#### `Gl46Texture2D::operator`（方法）

```cpp
Gl46Texture2D& operator=(const Gl46Texture2D&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Gl46Texture2D&`。
- 返回：操作结果。
#### `Gl46Texture2D::Gl46Texture2D`（方法）

```cpp
Gl46Texture2D(Gl46Texture2D&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration)
```

转移句柄。

- 参数 `other`：源对象，移出后句柄清零。
#### `Gl46Texture2D::operator`（方法）

```cpp
Gl46Texture2D& operator=(Gl46Texture2D&& other) noexcept
```

释放自身后接管源对象。

- 参数 `other`：源对象，移出后句柄清零。
- 返回：自身引用。
#### `Gl46Texture2D::~Gl46Texture2D`（方法）

```cpp
~Gl46Texture2D()
```

删除纹理；表为空或句柄为 0 时无操作。

#### `Gl46Texture2D::Storage`（方法）

```cpp
bool Storage(GlSizei width, GlSizei height, GlEnum internalFormat, GlSizei levels)
```

分配不可变存储。

- 参数 `width`：宽（像素），须大于 0。
- 参数 `height`：高（像素），须大于 0。
- 参数 `internalFormat`：内部格式，例如 `Rgba8`。
- 参数 `levels`：mip 级数；1 表示只要 base level。
- 返回：成功时 true；入口缺失或尺寸非法时 false。
#### `Gl46Texture2D::SubImage`（方法）

```cpp
bool SubImage(GlInt level, GlInt x, GlInt y, GlSizei width, GlSizei height, GlEnum format, GlEnum type, const void* pixels)
```

上传一块像素子区域。

- 参数 `level`：mip 级。
- 参数 `x`：左上角 x（texel）。
- 参数 `y`：左上角 y（texel）。
- 参数 `width`：宽（texel）。
- 参数 `height`：高（texel）。
- 参数 `format`：源格式，例如 `Rgba`。
- 参数 `type`：源类型，例如 `UnsignedByte`。
- 参数 `pixels`：源像素，不得为空。
- 返回：成功时 true；入口缺失或对象为空时 false。
#### `Gl46Texture2D::GenerateMipmap`（方法）

```cpp
bool GenerateMipmap()
```

按现有内容生成完整 mip 链（仅对 >1 级的存储有效）。

- 返回：成功时 true；入口缺失或对象为空时 false。
#### `Gl46Texture2D::BindUnit`（方法）

```cpp
void BindUnit(GlUint unit)
```

绑定到纹理单元（等价 glActiveTexture + glBindTexture，但只花一次调用）。

- 参数 `unit`：单元号，从 0 起。
#### `Gl46Texture2D::Parameteri`（方法）

```cpp
void Parameteri(GlEnum pname, GlInt param)
```

设置纹理参数。

- 参数 `pname`：参数名，例如 `TextureMinFilter`。
- 参数 `param`：参数值。
#### `Gl46Texture2D::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

GL 对象名。

- 返回：句柄；空对象为 0。
#### `Gl46Sampler`（类型）

```cpp
class Gl46Sampler final {
```

采样器对象（采样状态与纹理内容解耦，4.6 里推荐的做法）。

#### `Gl46Sampler::Gl46Sampler`（方法）

```cpp
Gl46Sampler()
```

立即创建采样器；入口缺失时保持 0 号句柄。

#### `Gl46Sampler::Gl46Sampler`（方法）

```cpp
Gl46Sampler(const Gl46Sampler&)
```

构造 `Gl46Sampler`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Gl46Sampler&`。
#### `Gl46Sampler::operator`（方法）

```cpp
Gl46Sampler& operator=(const Gl46Sampler&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Gl46Sampler&`。
- 返回：操作结果。
#### `Gl46Sampler::Gl46Sampler`（方法）

```cpp
Gl46Sampler(Gl46Sampler&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration)
```

转移句柄。

- 参数 `other`：源对象，移出后句柄清零。
#### `Gl46Sampler::operator`（方法）

```cpp
Gl46Sampler& operator=(Gl46Sampler&& other) noexcept
```

释放自身后接管源对象。

- 参数 `other`：源对象，移出后句柄清零。
- 返回：自身引用。
#### `Gl46Sampler::~Gl46Sampler`（方法）

```cpp
~Gl46Sampler()
```

删除采样器；表为空或句柄为 0 时无操作。

#### `Gl46Sampler::Parameteri`（方法）

```cpp
void Parameteri(GlEnum pname, GlInt param)
```

设置整数型采样参数（过滤 / 环绕 / 比较模式）。

- 参数 `pname`：参数名，例如 `TextureMinFilter`。
- 参数 `param`：参数值。
#### `Gl46Sampler::Parameterf`（方法）

```cpp
void Parameterf(GlEnum pname, GlFloat param)
```

设置浮点型采样参数（各向异性上限等）。

- 参数 `pname`：参数名。
- 参数 `param`：参数值。
#### `Gl46Sampler::Bind`（方法）

```cpp
void Bind(GlUint unit)
```

绑定到纹理单元；采样该单元时用这份状态。

- 参数 `unit`：单元号。
#### `Gl46Sampler::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

GL 对象名。

- 返回：句柄；空对象为 0。
#### `Gl46Program`（类型）

```cpp
class Gl46Program final {
```

着色器程序（顶点 + 片段）；编译细节全部封装在 Build 里。

#### `Gl46Program::Gl46Program`（方法）

```cpp
Gl46Program()
```

构造 `Gl46Program`：按参数初始化实例。

#### `Gl46Program::Gl46Program`（方法）

```cpp
Gl46Program(const Gl46Program&)
```

构造 `Gl46Program`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Gl46Program&`。
#### `Gl46Program::operator`（方法）

```cpp
Gl46Program& operator=(const Gl46Program&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Gl46Program&`。
- 返回：操作结果。
#### `Gl46Program::Gl46Program`（方法）

```cpp
Gl46Program(Gl46Program&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration)
```

转移句柄。

- 参数 `other`：源对象，移出后句柄清零。
#### `Gl46Program::operator`（方法）

```cpp
Gl46Program& operator=(Gl46Program&& other) noexcept
```

释放自身后接管源对象。

- 参数 `other`：源对象，移出后句柄清零。
- 返回：自身引用。
#### `Gl46Program::~Gl46Program`（方法）

```cpp
~Gl46Program()
```

删除程序；表为空或句柄为 0 时无操作。

#### `Gl46Program::Build`（方法）

```cpp
static bool Build(const StringView& vertexSource, const StringView& fragmentSource, Gl46Program& out, String& error)
```

从两段源码构建程序。

- 参数 `vertexSource`：顶点着色器源码（可省略 #version，本函数补 460 core）。
- 参数 `fragmentSource`：片段着色器源码（同上）。
- 参数 `out`：输出程序；失败时保持原状。
- 参数 `error`：输出诊断：包含编译失败的 stage 日志与链接日志。
- 返回：链接成功时 true。
- 说明：源串已经自带 `#version` 时原样使用（允许调用方自己写 450/460 或 加 `#extension`）。失败路径不会留下半成品对象：着色器与程序在 返回前都已删除。调用前必须有当前上下文。
#### `Gl46Program::Use`（方法）

```cpp
void Use()
```

设为当前程序（后续 uniform 设置都作用于它）。

#### `Gl46Program::UniformLocation`（方法）

```cpp
GlInt UniformLocation(const char* name) const
```

取 uniform 位置。

- 参数 `name`：uniform 名（NUL 结尾）。
- 返回：位置；不存在或未装载时 -1（可直接传给 SetXxx，会被忽略）。
#### `Gl46Program::SetFloat`（方法）

```cpp
void SetFloat(const char* name, GlFloat value) const
```

设置 float uniform；须先 Use()。

- 参数 `name`：uniform 名。
- 参数 `value`：值。
#### `Gl46Program::SetInt`（方法）

```cpp
void SetInt(const char* name, GlInt value) const
```

设置 int/sampler uniform（采样器绑定单元号就是这条路径）；须先 Use()。

- 参数 `name`：uniform 名。
- 参数 `value`：值。
#### `Gl46Program::SetVec2`（方法）

```cpp
void SetVec2(const char* name, GlFloat x, GlFloat y) const
```

设置 vec2 uniform；须先 Use()。

- 参数 `name`：uniform 名。
- 参数 `x`：x 分量。
- 参数 `y`：y 分量。
#### `Gl46Program::SetVec4`（方法）

```cpp
void SetVec4(const char* name, GlFloat x, GlFloat y, GlFloat z, GlFloat w) const
```

设置 vec4 uniform；须先 Use()。

- 参数 `name`：uniform 名。
- 参数 `x`：x 分量。
- 参数 `y`：y 分量。
- 参数 `z`：z 分量。
- 参数 `w`：w 分量。
#### `Gl46Program::SetMat4`（方法）

```cpp
void SetMat4(const char* name, const GlFloat* matrix) const
```

设置 4×4 矩阵 uniform（列主序，不转置）；须先 Use()。

- 参数 `name`：uniform 名。
- 参数 `matrix`：16 个 float，按列主序排列。
#### `Gl46Program::BindUniformBlock`（方法）

```cpp
bool BindUniformBlock(const char* name, GlUint binding)
```

把着色器里的 uniform block 绑到指定 binding 点。

- 参数 `name`：block 名（不是实例名）。
- 参数 `binding`：绑定点，须与 UBO 的 BindBase 索引一致。
- 返回：找到并绑定成功时 true。
- 说明：绑定是程序状态，改一次即可，不必每帧调用；程序须已链接。
#### `Gl46Program::BindStorageBlock`（方法）

```cpp
bool BindStorageBlock(const char* name, GlUint binding)
```

把着色器里的 shader storage block 绑到指定 binding 点。

- 参数 `name`：block 名。
- 参数 `binding`：绑定点，须与 SSBO 的 BindBase 索引一致。
- 返回：找到并绑定成功时 true。
- 说明：4.6 的 SSBO 布局默认是 std430；不显式写 layout 时按 std430 计算偏移。
#### `Gl46Program::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

GL 对象名。

- 返回：句柄；空对象为 0。
#### `Gl46Fence`（类型）

```cpp
class Gl46Fence final {
```

同步围栏（glFenceSync）；用于"提交后等 GPU 追上 CPU"。

#### `Gl46Fence::Gl46Fence`（方法）

```cpp
Gl46Fence()
```

构造 `Gl46Fence`：按参数初始化实例。

#### `Gl46Fence::Gl46Fence`（方法）

```cpp
Gl46Fence(const Gl46Fence&)
```

构造 `Gl46Fence`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Gl46Fence&`。
#### `Gl46Fence::operator`（方法）

```cpp
Gl46Fence& operator=(const Gl46Fence&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Gl46Fence&`。
- 返回：操作结果。
#### `Gl46Fence::Gl46Fence`（方法）

```cpp
Gl46Fence(Gl46Fence&& other) noexcept : sync(other.sync), ownerGeneration(other.ownerGeneration)
```

转移围栏。

- 参数 `other`：源对象，移出后清空。
#### `Gl46Fence::operator`（方法）

```cpp
Gl46Fence& operator=(Gl46Fence&& other) noexcept
```

释放自身后接管源对象。

- 参数 `other`：源对象，移出后清空。
- 返回：自身引用。
#### `Gl46Fence::~Gl46Fence`（方法）

```cpp
~Gl46Fence()
```

删除围栏；未创建或入口缺失时无操作。

#### `Gl46Fence::Create`（方法）

```cpp
static Gl46Fence Create()
```

在当前上下文里插入一个围栏。

- 返回：围栏对象；入口缺失时对象为空（IsValid() 为 false）。
- 说明：创建本身不阻塞；等不等由 Wait() 决定。
#### `Gl46Fence::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

围栏是否真的创建出来了。

- 返回：句柄非空时 true。
#### `Gl46Fence::Wait`（方法）

```cpp
bool Wait(GlUint64 timeoutNs) const
```

等待围栏信号。

- 参数 `timeoutNs`：超时（纳秒）；0 表示只查询不等待。
- 返回：已信号（含超时前完成）时 true；超时 / 失败 / 空对象为 false。
- 说明：内部带 GL_SYNC_FLUSH_COMMANDS_BIT：否则命令可能还躺在客户端缓冲里， 等待会一直拖到超时。跨线程等待时不要在主线程长时间阻塞。
#### `Gl46Fence::Handle`（方法）

```cpp
GlSync Handle() const noexcept
```

底层 GLsync 句柄。

- 返回：句柄；空对象为 nullptr。
#### `Gl46TimestampQuery`（类型）

```cpp
struct Gl46TimestampQuery {
```

时间戳查询标签（`GL_TIME_ELAPSED`，结果为纳秒）。

#### `Gl46TimestampQuery::Target`（字段）

```cpp
static constexpr GlEnum Target = Gl46Const::TimeElapsed
```

字段 `Target`：保存所属类型的状态。

#### `Gl46OcclusionQuery`（类型）

```cpp
struct Gl46OcclusionQuery {
```

遮挡查询标签（`GL_SAMPLES_PASSED`，结果为通过深度测试的样本数）。

#### `Gl46OcclusionQuery::Target`（字段）

```cpp
static constexpr GlEnum Target = Gl46Const::SamplesPassed
```

字段 `Target`：保存所属类型的状态。

#### `Gl46PrimitivesQuery`（类型）

```cpp
struct Gl46PrimitivesQuery {
```

图元查询标签（`GL_PRIMITIVES_GENERATED`）。

#### `Gl46PrimitivesQuery::Target`（字段）

```cpp
static constexpr GlEnum Target = Gl46Const::PrimitivesGenerated
```

字段 `Target`：保存所属类型的状态。

#### `Gl46Query`（类型）

```cpp
class Gl46Query final {
```

64 位查询对象；标签决定目标，Begin/End 之间计入统计。

- 类型参数 `TTag`：查询标签（Gl46TimestampQuery 等），提供 `Target`。
#### `Gl46Query::Gl46Query`（方法）

```cpp
Gl46Query()
```

构造 `Gl46Query`：按参数初始化实例。

#### `Gl46Query::Gl46Query`（方法）

```cpp
Gl46Query(const Gl46Query&)
```

构造 `Gl46Query`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Gl46Query&`。
#### `Gl46Query::operator`（方法）

```cpp
Gl46Query& operator=(const Gl46Query&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Gl46Query&`。
- 返回：操作结果。
#### `Gl46Query::Gl46Query`（方法）

```cpp
Gl46Query(Gl46Query&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration)
```

转移句柄。

- 参数 `other`：源对象，移出后句柄清零。
#### `Gl46Query::operator`（方法）

```cpp
Gl46Query& operator=(Gl46Query&& other) noexcept
```

释放自身后接管源对象。

- 参数 `other`：源对象，移出后句柄清零。
- 返回：自身引用。
#### `Gl46Query::~Gl46Query`（方法）

```cpp
~Gl46Query()
```

删除查询对象；未创建时无操作。

#### `Gl46Query::Begin`（方法）

```cpp
bool Begin()
```

开始统计。

- 返回：成功时 true；入口缺失或已在统计中时 false。
- 说明：同一目标在同一时刻只能有一个活动查询，嵌套会让 GL 报 INVALID_OPERATION。
#### `Gl46Query::End`（方法）

```cpp
bool End()
```

结束统计。

- 返回：成功时 true；没有活动查询或入口缺失时 false。
#### `Gl46Query::Result`（方法）

```cpp
bool Result(GlUint64& value) const
```

读取结果（会阻塞到结果可用）。

- 参数 `value`：输出 64 位结果：时间戳查询是纳秒，其余是计数。
- 返回：成功时 true；未 End / 入口缺失时 false。
- 说明：时间戳单位为纳秒。若想完全不阻塞，先用 glGetQueryObjectiv 查 `QueryResultAvailable` 再取（本包装没有暴露这条路径，因为它 需要调用方自己轮询，语义上不属于"取结果"）。
#### `Gl46Query::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

GL 对象名。

- 返回：句柄；未创建为 0。
#### `Gl46DebugScope`（类型）

```cpp
class Gl46DebugScope final {
```

调试分组（KHR_debug）：构造压栈，析构弹栈，作用域即分组。

#### `Gl46DebugScope::Gl46DebugScope`（方法）

```cpp
explicit Gl46DebugScope(const char* label, GlUint id = 0u)
```

压入一个调试分组。

- 参数 `label`：分组名，显示在 RenderDoc / Nsight 的调用树里。
- 参数 `id`：用户自定义 id（0 表示不用）。
- 说明：入口未装载（或上下文没开调试）时构造为无操作，析构同样无操作。
#### `Gl46DebugScope::Gl46DebugScope`（方法）

```cpp
Gl46DebugScope(const Gl46DebugScope&)
```

构造 `Gl46DebugScope`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Gl46DebugScope&`。
#### `Gl46DebugScope::operator`（方法）

```cpp
Gl46DebugScope& operator=(const Gl46DebugScope&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Gl46DebugScope&`。
- 返回：操作结果。
#### `Gl46DebugScope::Gl46DebugScope`（方法）

```cpp
Gl46DebugScope(Gl46DebugScope&&)
```

构造 `Gl46DebugScope`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Gl46DebugScope&&`。
#### `Gl46DebugScope::operator`（方法）

```cpp
Gl46DebugScope& operator=(Gl46DebugScope&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Gl46DebugScope&&`。
- 返回：操作结果。
#### `Gl46DebugScope::~Gl46DebugScope`（方法）

```cpp
~Gl46DebugScope()
```

弹出分组；只有压栈成功过才弹，避免 pop 不匹配。

#### `Gl46DebugScope::EnableDebugOutput`（方法）

```cpp
static void EnableDebugOutput(bool synchronous)
```

打开 GL 调试输出并装上默认回调（输出到 OutputDebugStringA）。

- 参数 `synchronous`：true 时同步回调，错误点即可断点；false 时由驱动批量送出。
- 说明：需要在调试上下文上调用（GlContextRequest::Debug = true 创建的那些）， 且必须已有当前上下文。重复调用是幂等的。
#### `Gl46Compute`（类型）

```cpp
class Gl46Compute final {
```

计算着色器的常用序列：用程序 → 派发 → 插屏障。

#### `Gl46Compute::Gl46Compute`（方法）

```cpp
Gl46Compute()
```

构造 `Gl46Compute`：按参数初始化实例。

#### `Gl46Compute::Dispatch`（方法）

```cpp
static void Dispatch(const Gl46Program& program, int gx, int gy, int gz, GlBitfield barrierBits = 0u)
```

按工作组数派发计算，随后插入内存屏障。

- 参数 `program`：计算程序（须已链接且未在别处 Use 成别的程序）。
- 参数 `gx`：X 方向工作组数。
- 参数 `gy`：Y 方向工作组数。
- 参数 `gz`：Z 方向工作组数。
- 参数 `barrierBits`：额外的屏障位，会与 SHADER_STORAGE / TEXTURE_FETCH 合并。
- 说明：SSBO 与纹理写入对后续绘制/派发不是自动可见的，必须插屏障；本函数 直接把 `ShaderStorageBarrierBit | TextureFetchBarrierBit` 并进去， 因此最常见的"写完就给下一次派发读"不需要调用方再想。 入口缺失时静默返回（不抛异常，也不留下半套状态）。
#### `Gl46Compute::DispatchIndirect`（方法）

```cpp
static void DispatchIndirect(const Gl46Buffer& indirectBuffer, GlBitfield barrierBits = 0u)
```

用间接缓冲里的参数派发（参数由 GPU 侧写入，适合 GPU 驱动的工作量）。

- 参数 `indirectBuffer`：含 3 个 uint 的缓冲（x, y, z）。
- 参数 `barrierBits`：额外的屏障位。
- 说明：glDispatchComputeIndirect 只接受"当前绑到 GL_DISPATCH_INDIRECT_BUFFER 的缓冲 + 偏移"，没有 DSA 版本，所以这里必须先 bind。绑定属于上下文状态， 调用后不解绑（解绑反而会让后续调用意外失败）。
#### `Gl46Compute::Barrier`（方法）

```cpp
static void Barrier(GlBitfield bits)
```

只插屏障，用于手写多阶段流水线。

- 参数 `bits`：屏障位组合；`AllBarrierBits` 表示全量（最慢但最省心）。
## ASL/Graphics/OpenGL/GlContext.h

#### `GlUint`（别名）

```cpp
using GlUint = UInt32
```

别名 `GlUint`：等价于声明中的目标类型。

#### `GlEnum`（别名）

```cpp
using GlEnum = UInt32
```

别名 `GlEnum`：等价于声明中的目标类型。

#### `GlBool`（别名）

```cpp
using GlBool = UInt8
```

别名 `GlBool`：等价于声明中的目标类型。

#### `GlSizei`（别名）

```cpp
using GlSizei = Int32
```

别名 `GlSizei`：等价于声明中的目标类型。

#### `GlInt`（别名）

```cpp
using GlInt = Int32
```

别名 `GlInt`：等价于声明中的目标类型。

#### `GlIntPtr`（别名）

```cpp
using GlIntPtr = NativeInteger
```

GLintptr 是地址宽度有符号整数；IntPtr 已改为 void*，故用 NativeInteger 保持整数语义。

#### `GlSizeiptr`（别名）

```cpp
using GlSizeiptr = std::ptrdiff_t
```

别名 `GlSizeiptr`：等价于声明中的目标类型。

#### `GlIntptr`（别名）

```cpp
using GlIntptr = std::ptrdiff_t
```

别名 `GlIntptr`：等价于声明中的目标类型。

#### `GlFloat`（别名）

```cpp
using GlFloat = float
```

别名 `GlFloat`：等价于声明中的目标类型。

#### `GlDouble`（别名）

```cpp
using GlDouble = double
```

别名 `GlDouble`：等价于声明中的目标类型。

#### `True`（字段）

```cpp
constexpr GlEnum True = 1u
```

字段 `True`：保存所属类型的状态。

#### `False`（字段）

```cpp
constexpr GlEnum False = 0u
```

字段 `False`：保存所属类型的状态。

#### `TriangleStrip`（字段）

```cpp
constexpr GlEnum TriangleStrip = 0x0005u
```

字段 `TriangleStrip`：保存所属类型的状态。

#### `Triangles`（字段）

```cpp
constexpr GlEnum Triangles = 0x0004u
```

字段 `Triangles`：保存所属类型的状态。

#### `Lines`（字段）

```cpp
constexpr GlEnum Lines = 0x0001u
```

字段 `Lines`：保存所属类型的状态。

#### `Points`（字段）

```cpp
constexpr GlEnum Points = 0x0000u
```

字段 `Points`：保存所属类型的状态。

#### `ArrayBuffer`（字段）

```cpp
constexpr GlEnum ArrayBuffer = 0x8892u
```

字段 `ArrayBuffer`：保存所属类型的状态。

#### `ElementArrayBuffer`（字段）

```cpp
constexpr GlEnum ElementArrayBuffer = 0x8893u
```

字段 `ElementArrayBuffer`：保存所属类型的状态。

#### `UniformBuffer`（字段）

```cpp
constexpr GlEnum UniformBuffer = 0x8A11u
```

字段 `UniformBuffer`：保存所属类型的状态。

#### `StaticDraw`（字段）

```cpp
constexpr GlEnum StaticDraw = 0x88E4u
```

字段 `StaticDraw`：保存所属类型的状态。

#### `DynamicDraw`（字段）

```cpp
constexpr GlEnum DynamicDraw = 0x88E8u
```

字段 `DynamicDraw`：保存所属类型的状态。

#### `StreamDraw`（字段）

```cpp
constexpr GlEnum StreamDraw = 0x88E0u
```

字段 `StreamDraw`：保存所属类型的状态。

#### `ReadOnly`（字段）

```cpp
constexpr GlEnum ReadOnly = 0x88B8u
```

字段 `ReadOnly`：保存所属类型的状态。

#### `WriteOnly`（字段）

```cpp
constexpr GlEnum WriteOnly = 0x88B9u
```

字段 `WriteOnly`：保存所属类型的状态。

#### `ReadWrite`（字段）

```cpp
constexpr GlEnum ReadWrite = 0x88BAu
```

字段 `ReadWrite`：保存所属类型的状态。

#### `Float`（字段）

```cpp
constexpr GlEnum Float = 0x1406u
```

字段 `Float`：保存所属类型的状态。

#### `UnsignedByte`（字段）

```cpp
constexpr GlEnum UnsignedByte = 0x1401u
```

字段 `UnsignedByte`：保存所属类型的状态。

#### `UnsignedInt`（字段）

```cpp
constexpr GlEnum UnsignedInt = 0x1405u
```

字段 `UnsignedInt`：保存所属类型的状态。

#### `Int`（字段）

```cpp
constexpr GlEnum Int = 0x1404u
```

字段 `Int`：保存所属类型的状态。

#### `Rgba8`（字段）

```cpp
constexpr GlEnum Rgba8 = 0x8058u
```

字段 `Rgba8`：保存所属类型的状态。

#### `Rgb8`（字段）

```cpp
constexpr GlEnum Rgb8 = 0x8051u
```

字段 `Rgb8`：保存所属类型的状态。

#### `R32f`（字段）

```cpp
constexpr GlEnum R32f = 0x822Eu
```

字段 `R32f`：保存所属类型的状态。

#### `Rgba`（字段）

```cpp
constexpr GlEnum Rgba = 0x1908u
```

字段 `Rgba`：保存所属类型的状态。

#### `Bgra`（字段）

```cpp
constexpr GlEnum Bgra = 0x80E1u
```

字段 `Bgra`：保存所属类型的状态。

#### `Texture2d`（字段）

```cpp
constexpr GlEnum Texture2d = 0x0DE1u
```

字段 `Texture2d`：保存所属类型的状态。

#### `TextureMinFilter`（字段）

```cpp
constexpr GlEnum TextureMinFilter = 0x2801u
```

字段 `TextureMinFilter`：保存所属类型的状态。

#### `TextureMagFilter`（字段）

```cpp
constexpr GlEnum TextureMagFilter = 0x2800u
```

字段 `TextureMagFilter`：保存所属类型的状态。

#### `Linear`（字段）

```cpp
constexpr GlEnum Linear = 0x2601u
```

字段 `Linear`：保存所属类型的状态。

#### `Nearest`（字段）

```cpp
constexpr GlEnum Nearest = 0x2600u
```

字段 `Nearest`：保存所属类型的状态。

#### `TextureMaxAnisotropy`（字段）

```cpp
constexpr GlEnum TextureMaxAnisotropy = 0x84FFu; // 4.6 核心化
```

字段 `TextureMaxAnisotropy`：保存所属类型的状态。

#### `MaxTextureMaxAnisotropy`（字段）

```cpp
constexpr GlEnum MaxTextureMaxAnisotropy = 0x84FFu + 1u
```

字段 `MaxTextureMaxAnisotropy`：保存所属类型的状态。

#### `FragmentShader`（字段）

```cpp
constexpr GlEnum FragmentShader = 0x8B30u
```

字段 `FragmentShader`：保存所属类型的状态。

#### `VertexShader`（字段）

```cpp
constexpr GlEnum VertexShader = 0x8B31u
```

字段 `VertexShader`：保存所属类型的状态。

#### `CompileStatus`（字段）

```cpp
constexpr GlEnum CompileStatus = 0x8B81u
```

字段 `CompileStatus`：保存所属类型的状态。

#### `LinkStatus`（字段）

```cpp
constexpr GlEnum LinkStatus = 0x8B82u
```

字段 `LinkStatus`：保存所属类型的状态。

#### `Framebuffer`（字段）

```cpp
constexpr GlEnum Framebuffer = 0x8D40u
```

字段 `Framebuffer`：保存所属类型的状态。

#### `ColorAttachment0`（字段）

```cpp
constexpr GlEnum ColorAttachment0 = 0x8CE0u
```

字段 `ColorAttachment0`：保存所属类型的状态。

#### `DepthComponent24`（字段）

```cpp
constexpr GlEnum DepthComponent24 = 0x81A6u
```

字段 `DepthComponent24`：保存所属类型的状态。

#### `FramebufferComplete`（字段）

```cpp
constexpr GlEnum FramebufferComplete = 0x8CD5u
```

字段 `FramebufferComplete`：保存所属类型的状态。

#### `PolygonOffsetClamp`（字段）

```cpp
constexpr GlEnum PolygonOffsetClamp = 0x8E59u; // 4.6 新增入口
```

字段 `PolygonOffsetClamp`：保存所属类型的状态。

#### `MapReadBit`（字段）

```cpp
constexpr GlEnum MapReadBit = 0x0001u
```

字段 `MapReadBit`：保存所属类型的状态。

#### `MapWriteBit`（字段）

```cpp
constexpr GlEnum MapWriteBit = 0x0002u
```

字段 `MapWriteBit`：保存所属类型的状态。

#### `PFN_glGenVertexArraysProc`（别名）

```cpp
using PFN_glGenVertexArraysProc = void (*)(GlSizei, GlUint*)
```

别名 `PFN_glGenVertexArraysProc`：等价于声明中的目标类型。

#### `PFN_glDeleteVertexArraysProc`（别名）

```cpp
using PFN_glDeleteVertexArraysProc = void (*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteVertexArraysProc`：等价于声明中的目标类型。

#### `PFN_glBindVertexArrayProc`（别名）

```cpp
using PFN_glBindVertexArrayProc = void (*)(GlUint)
```

别名 `PFN_glBindVertexArrayProc`：等价于声明中的目标类型。

#### `PFN_glGenBuffersProc`（别名）

```cpp
using PFN_glGenBuffersProc = void (*)(GlSizei, GlUint*)
```

别名 `PFN_glGenBuffersProc`：等价于声明中的目标类型。

#### `PFN_glDeleteBuffersProc`（别名）

```cpp
using PFN_glDeleteBuffersProc = void (*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteBuffersProc`：等价于声明中的目标类型。

#### `PFN_glBindBufferProc`（别名）

```cpp
using PFN_glBindBufferProc = void (*)(GlEnum, GlUint)
```

别名 `PFN_glBindBufferProc`：等价于声明中的目标类型。

#### `PFN_glNamedBufferDataProc`（别名）

```cpp
using PFN_glNamedBufferDataProc = void (*)(GlUint, GlSizeiptr, const void*, GlEnum)
```

别名 `PFN_glNamedBufferDataProc`：等价于声明中的目标类型。

#### `PFN_glNamedBufferSubDataProc`（别名）

```cpp
using PFN_glNamedBufferSubDataProc = void (*)(GlUint, GlIntPtr, GlSizeiptr, const void*)
```

别名 `PFN_glNamedBufferSubDataProc`：等价于声明中的目标类型。

#### `PFN_glGetNamedBufferSubDataProc`（别名）

```cpp
using PFN_glGetNamedBufferSubDataProc = void (*)(GlUint, GlIntPtr, GlSizeiptr, void*)
```

别名 `PFN_glGetNamedBufferSubDataProc`：等价于声明中的目标类型。

#### `PFN_glMapNamedBufferRangeProc`（别名）

```cpp
using PFN_glMapNamedBufferRangeProc = void* (*)(GlUint, GlIntPtr, GlSizeiptr, GlEnum)
```

别名 `PFN_glMapNamedBufferRangeProc`：等价于声明中的目标类型。

#### `PFN_glUnmapNamedBufferProc`（别名）

```cpp
using PFN_glUnmapNamedBufferProc = GlBool (*)(GlUint)
```

别名 `PFN_glUnmapNamedBufferProc`：等价于声明中的目标类型。

#### `PFN_glCreateShaderProc`（别名）

```cpp
using PFN_glCreateShaderProc = GlUint (*)(GlEnum)
```

别名 `PFN_glCreateShaderProc`：等价于声明中的目标类型。

#### `PFN_glDeleteShaderProc`（别名）

```cpp
using PFN_glDeleteShaderProc = void (*)(GlUint)
```

别名 `PFN_glDeleteShaderProc`：等价于声明中的目标类型。

#### `PFN_glShaderSourceProc`（别名）

```cpp
using PFN_glShaderSourceProc = void (*)(GlUint, GlSizei, const char* const*, const GlInt*)
```

别名 `PFN_glShaderSourceProc`：等价于声明中的目标类型。

#### `PFN_glCompileShaderProc`（别名）

```cpp
using PFN_glCompileShaderProc = void (*)(GlUint)
```

别名 `PFN_glCompileShaderProc`：等价于声明中的目标类型。

#### `PFN_glGetShaderivProc`（别名）

```cpp
using PFN_glGetShaderivProc = void (*)(GlUint, GlEnum, GlInt*)
```

别名 `PFN_glGetShaderivProc`：等价于声明中的目标类型。

#### `PFN_glGetShaderInfoLogProc`（别名）

```cpp
using PFN_glGetShaderInfoLogProc = void (*)(GlUint, GlSizei, GlSizei*, char*)
```

别名 `PFN_glGetShaderInfoLogProc`：等价于声明中的目标类型。

#### `PFN_glCreateProgramProc`（别名）

```cpp
using PFN_glCreateProgramProc = GlUint (*)()
```

别名 `PFN_glCreateProgramProc`：等价于声明中的目标类型。

#### `PFN_glDeleteProgramProc`（别名）

```cpp
using PFN_glDeleteProgramProc = void (*)(GlUint)
```

别名 `PFN_glDeleteProgramProc`：等价于声明中的目标类型。

#### `PFN_glAttachShaderProc`（别名）

```cpp
using PFN_glAttachShaderProc = void (*)(GlUint, GlUint)
```

别名 `PFN_glAttachShaderProc`：等价于声明中的目标类型。

#### `PFN_glLinkProgramProc`（别名）

```cpp
using PFN_glLinkProgramProc = void (*)(GlUint)
```

别名 `PFN_glLinkProgramProc`：等价于声明中的目标类型。

#### `PFN_glGetProgramivProc`（别名）

```cpp
using PFN_glGetProgramivProc = void (*)(GlUint, GlEnum, GlInt*)
```

别名 `PFN_glGetProgramivProc`：等价于声明中的目标类型。

#### `PFN_glGetProgramInfoLogProc`（别名）

```cpp
using PFN_glGetProgramInfoLogProc = void (*)(GlUint, GlSizei, GlSizei*, char*)
```

别名 `PFN_glGetProgramInfoLogProc`：等价于声明中的目标类型。

#### `PFN_glUseProgramProc`（别名）

```cpp
using PFN_glUseProgramProc = void (*)(GlUint)
```

别名 `PFN_glUseProgramProc`：等价于声明中的目标类型。

#### `PFN_glGetUniformLocationProc`（别名）

```cpp
using PFN_glGetUniformLocationProc = GlInt (*)(GlUint, const char*)
```

别名 `PFN_glGetUniformLocationProc`：等价于声明中的目标类型。

#### `PFN_glUniformMatrix4fvProc`（别名）

```cpp
using PFN_glUniformMatrix4fvProc = void (*)(GlInt, GlSizei, GlBool, const GlFloat*)
```

别名 `PFN_glUniformMatrix4fvProc`：等价于声明中的目标类型。

#### `PFN_glUniform1fProc`（别名）

```cpp
using PFN_glUniform1fProc = void (*)(GlInt, GlFloat)
```

别名 `PFN_glUniform1fProc`：等价于声明中的目标类型。

#### `PFN_glUniform1iProc`（别名）

```cpp
using PFN_glUniform1iProc = void (*)(GlInt, GlInt)
```

别名 `PFN_glUniform1iProc`：等价于声明中的目标类型。

#### `PFN_glUniform2fProc`（别名）

```cpp
using PFN_glUniform2fProc = void (*)(GlInt, GlFloat, GlFloat)
```

别名 `PFN_glUniform2fProc`：等价于声明中的目标类型。

#### `PFN_glUniform4fProc`（别名）

```cpp
using PFN_glUniform4fProc = void (*)(GlInt, GlFloat, GlFloat, GlFloat, GlFloat)
```

别名 `PFN_glUniform4fProc`：等价于声明中的目标类型。

#### `PFN_glCreateTexturesProc`（别名）

```cpp
using PFN_glCreateTexturesProc = void (*)(GlEnum, GlSizei, GlUint*)
```

别名 `PFN_glCreateTexturesProc`：等价于声明中的目标类型。

#### `PFN_glDeleteTexturesProc`（别名）

```cpp
using PFN_glDeleteTexturesProc = void (*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteTexturesProc`：等价于声明中的目标类型。

#### `PFN_glBindTextureUnitProc`（别名）

```cpp
using PFN_glBindTextureUnitProc = void (*)(GlUint, GlUint)
```

别名 `PFN_glBindTextureUnitProc`：等价于声明中的目标类型。

#### `PFN_glTextureParameteriProc`（别名）

```cpp
using PFN_glTextureParameteriProc = void (*)(GlUint, GlEnum, GlInt)
```

别名 `PFN_glTextureParameteriProc`：等价于声明中的目标类型。

#### `PFN_glTextureParameterfProc`（别名）

```cpp
using PFN_glTextureParameterfProc = void (*)(GlUint, GlEnum, GlFloat)
```

别名 `PFN_glTextureParameterfProc`：等价于声明中的目标类型。

#### `PFN_glTextureStorage2DProc`（别名）

```cpp
using PFN_glTextureStorage2DProc = void (*)(GlUint, GlSizei, GlEnum, GlSizei, GlSizei)
```

别名 `PFN_glTextureStorage2DProc`：等价于声明中的目标类型。

#### `PFN_glTextureSubImage2DProc`（别名）

```cpp
using PFN_glTextureSubImage2DProc = void (*)(GlUint, GlInt, GlInt, GlInt, GlSizei, GlSizei, GlEnum, GlEnum, const void*)
```

别名 `PFN_glTextureSubImage2DProc`：等价于声明中的目标类型。

#### `PFN_glCreateFramebuffersProc`（别名）

```cpp
using PFN_glCreateFramebuffersProc = void (*)(GlSizei, GlUint*)
```

别名 `PFN_glCreateFramebuffersProc`：等价于声明中的目标类型。

#### `PFN_glCreateBuffersProc`（别名）

```cpp
using PFN_glCreateBuffersProc = void (*)(GlSizei, GlUint*)
```

glCreateBuffers 函数指针（DSA 创建缓冲，无 target）。

#### `PFN_glDeleteFramebuffersProc`（别名）

```cpp
using PFN_glDeleteFramebuffersProc = void (*)(GlSizei, const GlUint*)
```

别名 `PFN_glDeleteFramebuffersProc`：等价于声明中的目标类型。

#### `PFN_glNamedFramebufferTextureProc`（别名）

```cpp
using PFN_glNamedFramebufferTextureProc = void (*)(GlUint, GlEnum, GlUint, GlInt)
```

别名 `PFN_glNamedFramebufferTextureProc`：等价于声明中的目标类型。

#### `PFN_glCheckNamedFramebufferStatusProc`（别名）

```cpp
using PFN_glCheckNamedFramebufferStatusProc = GlEnum (*)(GlUint, GlEnum)
```

别名 `PFN_glCheckNamedFramebufferStatusProc`：等价于声明中的目标类型。

#### `PFN_glViewportProc`（别名）

```cpp
using PFN_glViewportProc = void (*)(GlInt, GlInt, GlSizei, GlSizei)
```

别名 `PFN_glViewportProc`：等价于声明中的目标类型。

#### `PFN_glClearColorProc`（别名）

```cpp
using PFN_glClearColorProc = void (*)(GlFloat, GlFloat, GlFloat, GlFloat)
```

别名 `PFN_glClearColorProc`：等价于声明中的目标类型。

#### `PFN_glClearProc`（别名）

```cpp
using PFN_glClearProc = void (*)(GlEnum)
```

别名 `PFN_glClearProc`：等价于声明中的目标类型。

#### `PFN_glDrawArraysProc`（别名）

```cpp
using PFN_glDrawArraysProc = void (*)(GlEnum, GlInt, GlSizei)
```

别名 `PFN_glDrawArraysProc`：等价于声明中的目标类型。

#### `PFN_glDrawElementsProc`（别名）

```cpp
using PFN_glDrawElementsProc = void (*)(GlEnum, GlSizei, GlEnum, const void*)
```

别名 `PFN_glDrawElementsProc`：等价于声明中的目标类型。

#### `PFN_glEnableProc`（别名）

```cpp
using PFN_glEnableProc = void (*)(GlEnum)
```

别名 `PFN_glEnableProc`：等价于声明中的目标类型。

#### `PFN_glDisableProc`（别名）

```cpp
using PFN_glDisableProc = void (*)(GlEnum)
```

别名 `PFN_glDisableProc`：等价于声明中的目标类型。

#### `PFN_glFinishProc`（别名）

```cpp
using PFN_glFinishProc = void (*)()
```

别名 `PFN_glFinishProc`：等价于声明中的目标类型。

#### `PFN_glPolygonOffsetClampProc`（别名）

```cpp
using PFN_glPolygonOffsetClampProc = void (*)(GlFloat, GlFloat, GlFloat); // 4.6 struct GlProcs
```

别名 `PFN_glPolygonOffsetClampProc`：等价于声明中的目标类型。

#### `glGenVertexArrays`（字段）

```cpp
PFN_glGenVertexArraysProc glGenVertexArrays = nullptr
```

字段 `glGenVertexArrays`：保存所属类型的状态。

#### `glDeleteVertexArrays`（字段）

```cpp
PFN_glDeleteVertexArraysProc glDeleteVertexArrays = nullptr
```

字段 `glDeleteVertexArrays`：保存所属类型的状态。

#### `glBindVertexArray`（字段）

```cpp
PFN_glBindVertexArrayProc glBindVertexArray = nullptr
```

字段 `glBindVertexArray`：保存所属类型的状态。

#### `glGenBuffers`（字段）

```cpp
PFN_glGenBuffersProc glGenBuffers = nullptr
```

字段 `glGenBuffers`：保存所属类型的状态。

#### `glDeleteBuffers`（字段）

```cpp
PFN_glDeleteBuffersProc glDeleteBuffers = nullptr
```

字段 `glDeleteBuffers`：保存所属类型的状态。

#### `glBindBuffer`（字段）

```cpp
PFN_glBindBufferProc glBindBuffer = nullptr
```

字段 `glBindBuffer`：保存所属类型的状态。

#### `glNamedBufferData`（字段）

```cpp
PFN_glNamedBufferDataProc glNamedBufferData = nullptr
```

字段 `glNamedBufferData`：保存所属类型的状态。

#### `glNamedBufferSubData`（字段）

```cpp
PFN_glNamedBufferSubDataProc glNamedBufferSubData = nullptr
```

字段 `glNamedBufferSubData`：保存所属类型的状态。

#### `glGetNamedBufferSubData`（字段）

```cpp
PFN_glGetNamedBufferSubDataProc glGetNamedBufferSubData = nullptr
```

字段 `glGetNamedBufferSubData`：保存所属类型的状态。

#### `glMapNamedBufferRange`（字段）

```cpp
PFN_glMapNamedBufferRangeProc glMapNamedBufferRange = nullptr
```

字段 `glMapNamedBufferRange`：保存所属类型的状态。

#### `glUnmapNamedBuffer`（字段）

```cpp
PFN_glUnmapNamedBufferProc glUnmapNamedBuffer = nullptr
```

字段 `glUnmapNamedBuffer`：保存所属类型的状态。

#### `glCreateShader`（字段）

```cpp
PFN_glCreateShaderProc glCreateShader = nullptr
```

字段 `glCreateShader`：保存所属类型的状态。

#### `glDeleteShader`（字段）

```cpp
PFN_glDeleteShaderProc glDeleteShader = nullptr
```

字段 `glDeleteShader`：保存所属类型的状态。

#### `glShaderSource`（字段）

```cpp
PFN_glShaderSourceProc glShaderSource = nullptr
```

字段 `glShaderSource`：保存所属类型的状态。

#### `glCompileShader`（字段）

```cpp
PFN_glCompileShaderProc glCompileShader = nullptr
```

字段 `glCompileShader`：保存所属类型的状态。

#### `glGetShaderiv`（字段）

```cpp
PFN_glGetShaderivProc glGetShaderiv = nullptr
```

字段 `glGetShaderiv`：保存所属类型的状态。

#### `glGetShaderInfoLog`（字段）

```cpp
PFN_glGetShaderInfoLogProc glGetShaderInfoLog = nullptr
```

字段 `glGetShaderInfoLog`：保存所属类型的状态。

#### `glCreateProgram`（字段）

```cpp
PFN_glCreateProgramProc glCreateProgram = nullptr
```

字段 `glCreateProgram`：保存所属类型的状态。

#### `glDeleteProgram`（字段）

```cpp
PFN_glDeleteProgramProc glDeleteProgram = nullptr
```

字段 `glDeleteProgram`：保存所属类型的状态。

#### `glAttachShader`（字段）

```cpp
PFN_glAttachShaderProc glAttachShader = nullptr
```

字段 `glAttachShader`：保存所属类型的状态。

#### `glLinkProgram`（字段）

```cpp
PFN_glLinkProgramProc glLinkProgram = nullptr
```

字段 `glLinkProgram`：保存所属类型的状态。

#### `glGetProgramiv`（字段）

```cpp
PFN_glGetProgramivProc glGetProgramiv = nullptr
```

字段 `glGetProgramiv`：保存所属类型的状态。

#### `glGetProgramInfoLog`（字段）

```cpp
PFN_glGetProgramInfoLogProc glGetProgramInfoLog = nullptr
```

字段 `glGetProgramInfoLog`：保存所属类型的状态。

#### `glUseProgram`（字段）

```cpp
PFN_glUseProgramProc glUseProgram = nullptr
```

字段 `glUseProgram`：保存所属类型的状态。

#### `glGetUniformLocation`（字段）

```cpp
PFN_glGetUniformLocationProc glGetUniformLocation = nullptr
```

字段 `glGetUniformLocation`：保存所属类型的状态。

#### `glUniformMatrix4fv`（字段）

```cpp
PFN_glUniformMatrix4fvProc glUniformMatrix4fv = nullptr
```

字段 `glUniformMatrix4fv`：保存所属类型的状态。

#### `glUniform1f`（字段）

```cpp
PFN_glUniform1fProc glUniform1f = nullptr
```

字段 `glUniform1f`：保存所属类型的状态。

#### `glUniform1i`（字段）

```cpp
PFN_glUniform1iProc glUniform1i = nullptr
```

字段 `glUniform1i`：保存所属类型的状态。

#### `glUniform2f`（字段）

```cpp
PFN_glUniform2fProc glUniform2f = nullptr
```

字段 `glUniform2f`：保存所属类型的状态。

#### `glUniform4f`（字段）

```cpp
PFN_glUniform4fProc glUniform4f = nullptr
```

字段 `glUniform4f`：保存所属类型的状态。

#### `glCreateBuffers`（字段）

```cpp
PFN_glCreateBuffersProc glCreateBuffers = nullptr
```

字段 `glCreateBuffers`：保存所属类型的状态。

#### `glCreateTextures`（字段）

```cpp
PFN_glCreateTexturesProc glCreateTextures = nullptr
```

字段 `glCreateTextures`：保存所属类型的状态。

#### `glDeleteTextures`（字段）

```cpp
PFN_glDeleteTexturesProc glDeleteTextures = nullptr
```

字段 `glDeleteTextures`：保存所属类型的状态。

#### `glBindTextureUnit`（字段）

```cpp
PFN_glBindTextureUnitProc glBindTextureUnit = nullptr
```

字段 `glBindTextureUnit`：保存所属类型的状态。

#### `glTextureParameteri`（字段）

```cpp
PFN_glTextureParameteriProc glTextureParameteri = nullptr
```

字段 `glTextureParameteri`：保存所属类型的状态。

#### `glTextureParameterf`（字段）

```cpp
PFN_glTextureParameterfProc glTextureParameterf = nullptr
```

字段 `glTextureParameterf`：保存所属类型的状态。

#### `glTextureStorage2D`（字段）

```cpp
PFN_glTextureStorage2DProc glTextureStorage2D = nullptr
```

字段 `glTextureStorage2D`：保存所属类型的状态。

#### `glTextureSubImage2D`（字段）

```cpp
PFN_glTextureSubImage2DProc glTextureSubImage2D = nullptr
```

字段 `glTextureSubImage2D`：保存所属类型的状态。

#### `glCreateFramebuffers`（字段）

```cpp
PFN_glCreateFramebuffersProc glCreateFramebuffers = nullptr
```

字段 `glCreateFramebuffers`：保存所属类型的状态。

#### `glDeleteFramebuffers`（字段）

```cpp
PFN_glDeleteFramebuffersProc glDeleteFramebuffers = nullptr
```

字段 `glDeleteFramebuffers`：保存所属类型的状态。

#### `glNamedFramebufferTexture`（字段）

```cpp
PFN_glNamedFramebufferTextureProc glNamedFramebufferTexture = nullptr
```

字段 `glNamedFramebufferTexture`：保存所属类型的状态。

#### `glCheckNamedFramebufferStatus`（字段）

```cpp
PFN_glCheckNamedFramebufferStatusProc glCheckNamedFramebufferStatus = nullptr
```

字段 `glCheckNamedFramebufferStatus`：保存所属类型的状态。

#### `glViewport`（字段）

```cpp
PFN_glViewportProc glViewport = nullptr
```

字段 `glViewport`：保存所属类型的状态。

#### `glClearColor`（字段）

```cpp
PFN_glClearColorProc glClearColor = nullptr
```

字段 `glClearColor`：保存所属类型的状态。

#### `glClear`（字段）

```cpp
PFN_glClearProc glClear = nullptr
```

字段 `glClear`：保存所属类型的状态。

#### `glDrawArrays`（字段）

```cpp
PFN_glDrawArraysProc glDrawArrays = nullptr
```

字段 `glDrawArrays`：保存所属类型的状态。

#### `glDrawElements`（字段）

```cpp
PFN_glDrawElementsProc glDrawElements = nullptr
```

字段 `glDrawElements`：保存所属类型的状态。

#### `glEnable`（字段）

```cpp
PFN_glEnableProc glEnable = nullptr
```

字段 `glEnable`：保存所属类型的状态。

#### `glDisable`（字段）

```cpp
PFN_glDisableProc glDisable = nullptr
```

字段 `glDisable`：保存所属类型的状态。

#### `glFinish`（字段）

```cpp
PFN_glFinishProc glFinish = nullptr
```

字段 `glFinish`：保存所属类型的状态。

#### `glPolygonOffsetClamp`（字段）

```cpp
PFN_glPolygonOffsetClampProc glPolygonOffsetClamp = nullptr
```

字段 `glPolygonOffsetClamp`：保存所属类型的状态。

#### `GlContext`（类型）

```cpp
class GlContext final {
```

全局装载态（单点注入；窗口系统初始化后调用一次）。

#### `GlContext::Loader`（别名）

```cpp
using Loader = void* (*)(const char* name)
```

加载器回调：按名字返回函数指针（失败返回 nullptr）。

#### `GlContext::GlContext`（方法）

```cpp
GlContext()
```

构造 `GlContext`：按参数初始化实例。

#### `GlContext::Load`（方法）

```cpp
static bool Load(Loader loader)
```

装载全部函数指针（幂等；后一次覆盖前一次）。

- 参数 `loader`：窗口系统提供的加载器。
- 返回：核心入口全部非空时 true。
#### `GlContext::IsLoaded`（方法）

```cpp
static bool IsLoaded() noexcept
```

是否已装载。

- 返回：已装载时 true。
#### `GlContext::Unload`（方法）

```cpp
static void Unload() noexcept
```

卸载（测试 / 上下文销毁）。

#### `GlDsaBuffer`（类型）

```cpp
class GlDsaBuffer final {
```

GPU 缓冲（DSA）。

#### `GlDsaBuffer::GlDsaBuffer`（方法）

```cpp
GlDsaBuffer()
```

成员 `GlDsaBuffer`（创建空缓冲）。

#### `GlDsaBuffer::GlDsaBuffer`（方法）

```cpp
GlDsaBuffer(const GlDsaBuffer&)
```

禁止拷贝。

#### `GlDsaBuffer::operator`（方法）

```cpp
GlDsaBuffer& operator=(const GlDsaBuffer&)
```

禁止拷贝赋值。

#### `GlDsaBuffer::GlDsaBuffer`（方法）

```cpp
GlDsaBuffer(GlDsaBuffer&& other) noexcept : handle(other.handle)
```

移动构造。

- 参数 `other`：源。
#### `GlDsaBuffer::operator`（方法）

```cpp
GlDsaBuffer& operator=(GlDsaBuffer&& other) noexcept
```

移动赋值。

- 参数 `other`：源。
- 返回：自身。
#### `GlDsaBuffer::~GlDsaBuffer`（方法）

```cpp
~GlDsaBuffer()
```

析构（删除缓冲）。

#### `GlDsaBuffer::BufferData`（方法）

```cpp
void BufferData(const void* data, GlSizeiptr byteCount, GlEnum usage)
```

上传数据（整体替换）。

- 参数 `data`：数据。
- 参数 `byteCount`：字节数。
- 参数 `usage`：使用模式。
#### `GlDsaBuffer::SubData`（方法）

```cpp
void SubData(GlIntPtr offset, const void* data, GlSizeiptr byteCount)
```

上传子区间数据。

- 参数 `offset`：字节偏移。
- 参数 `data`：数据。
- 参数 `byteCount`：字节数。
#### `GlDsaBuffer::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

句柄。

- 返回：GL 对象名。
#### `GlDsaShader`（类型）

```cpp
class GlDsaShader final {
```

着色器（编译 + 信息日志）。

#### `GlDsaShader::GlDsaShader`（方法）

```cpp
GlDsaShader()
```

默认构造（空着色器）。

#### `GlDsaShader::GlDsaShader`（方法）

```cpp
GlDsaShader(const GlDsaShader&)
```

禁止拷贝。

#### `GlDsaShader::operator`（方法）

```cpp
GlDsaShader& operator=(const GlDsaShader&)
```

禁止拷贝赋值。

#### `GlDsaShader::GlDsaShader`（方法）

```cpp
GlDsaShader(GlDsaShader&& other) noexcept : handle(other.handle)
```

移动构造。

- 参数 `other`：源。
#### `GlDsaShader::operator`（方法）

```cpp
GlDsaShader& operator=(GlDsaShader&& other) noexcept
```

移动赋值。

- 参数 `other`：源。
- 返回：自身。
#### `GlDsaShader::~GlDsaShader`（方法）

```cpp
~GlDsaShader()
```

析构。

#### `GlDsaShader::Compile`（方法）

```cpp
bool Compile(GlEnum shaderType, const char* source, String& log)
```

从源码编译。

- 参数 `shaderType`：着色器类型。
- 参数 `source`：源码（NUL 结尾）。
- 参数 `log`：输出编译日志（失败时非空）。
- 返回：编译成功时 true。
#### `GlDsaShader::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

句柄。

- 返回：GL 对象名。
#### `GlDsaProgram`（类型）

```cpp
class GlDsaProgram final {
```

程序（链接着色器）。

#### `GlDsaProgram::GlDsaProgram`（方法）

```cpp
GlDsaProgram()
```

默认构造（空程序）。

#### `GlDsaProgram::GlDsaProgram`（方法）

```cpp
GlDsaProgram(const GlDsaProgram&)
```

禁止拷贝。

#### `GlDsaProgram::operator`（方法）

```cpp
GlDsaProgram& operator=(const GlDsaProgram&)
```

禁止拷贝赋值。

#### `GlDsaProgram::GlDsaProgram`（方法）

```cpp
GlDsaProgram(GlDsaProgram&& other) noexcept : handle(other.handle)
```

移动构造。

- 参数 `other`：源。
#### `GlDsaProgram::operator`（方法）

```cpp
GlDsaProgram& operator=(GlDsaProgram&& other) noexcept
```

移动赋值。

- 参数 `other`：源。
- 返回：自身。
#### `GlDsaProgram::~GlDsaProgram`（方法）

```cpp
~GlDsaProgram()
```

析构。

#### `GlDsaProgram::Link`（方法）

```cpp
bool Link(const GlDsaShader& vertex, const GlDsaShader& fragment, String& log)
```

链接顶点 + 片段着色器。

- 参数 `vertex`：顶点着色器。
- 参数 `fragment`：片段着色器。
- 参数 `log`：输出链接日志。
- 返回：链接成功时 true。
#### `GlDsaProgram::Use`（方法）

```cpp
void Use()
```

使用该程序。

#### `GlDsaProgram::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

句柄。

- 返回：GL 对象名。
#### `GlDsaTexture`（类型）

```cpp
class GlDsaTexture final {
```

纹理（DSA 不可变存储）。

#### `GlDsaTexture::GlDsaTexture`（方法）

```cpp
GlDsaTexture()
```

提供 `GlTexture` 相关的功能；具体语义见实现。

#### `GlDsaTexture::GlDsaTexture`（方法）

```cpp
GlDsaTexture(const GlDsaTexture&)
```

禁止拷贝。

#### `GlDsaTexture::operator`（方法）

```cpp
GlDsaTexture& operator=(const GlDsaTexture&)
```

禁止拷贝赋值。

#### `GlDsaTexture::GlDsaTexture`（方法）

```cpp
GlDsaTexture(GlDsaTexture&& other) noexcept : handle(other.handle)
```

移动构造。

- 参数 `other`：源。
#### `GlDsaTexture::operator`（方法）

```cpp
GlDsaTexture& operator=(GlDsaTexture&& other) noexcept
```

移动赋值。

- 参数 `other`：源。
- 返回：自身。
#### `GlDsaTexture::~GlDsaTexture`（方法）

```cpp
~GlDsaTexture()
```

析构。

#### `GlDsaTexture::Storage2D`（方法）

```cpp
void Storage2D(GlSizei width, GlSizei height, const void* pixels, GlFloat anisotropy = 0.0f)
```

分配不可变存储并上传 RGBA8 数据。

- 参数 `width`：宽。
- 参数 `height`：高。
- 参数 `pixels`：RGBA8 像素（可空 = 不上传）。
- 参数 `anisotropy`：各向异性采样上限（0 = 不设）。
#### `GlDsaTexture::BindToUnit`（方法）

```cpp
void BindToUnit(GlUint unit)
```

绑定到纹理单元。

- 参数 `unit`：单元号。
#### `GlDsaTexture::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

句柄。

- 返回：GL 对象名。
#### `GlDsaFramebuffer`（类型）

```cpp
class GlDsaFramebuffer final {
```

帧缓冲（DSA + 完整性检查）。

#### `GlDsaFramebuffer::GlDsaFramebuffer`（方法）

```cpp
GlDsaFramebuffer()
```

提供 `GlFramebuffer` 相关的功能；具体语义见实现。

#### `GlDsaFramebuffer::GlDsaFramebuffer`（方法）

```cpp
GlDsaFramebuffer(const GlDsaFramebuffer&)
```

禁止拷贝。

#### `GlDsaFramebuffer::operator`（方法）

```cpp
GlDsaFramebuffer& operator=(const GlDsaFramebuffer&)
```

禁止拷贝赋值。

#### `GlDsaFramebuffer::GlDsaFramebuffer`（方法）

```cpp
GlDsaFramebuffer(GlDsaFramebuffer&& other) noexcept : handle(other.handle)
```

移动构造。

- 参数 `other`：源。
#### `GlDsaFramebuffer::operator`（方法）

```cpp
GlDsaFramebuffer& operator=(GlDsaFramebuffer&& other) noexcept
```

移动赋值。

- 参数 `other`：源。
- 返回：自身。
#### `GlDsaFramebuffer::~GlDsaFramebuffer`（方法）

```cpp
~GlDsaFramebuffer()
```

析构。

#### `GlDsaFramebuffer::AttachColor`（方法）

```cpp
void AttachColor(const GlDsaTexture& texture)
```

挂接颜色附件。

- 参数 `texture`：颜色纹理。
#### `GlDsaFramebuffer::IsComplete`（方法）

```cpp
bool IsComplete()
```

检查完整性。

- 返回：FramebufferComplete 时 true。
#### `GlDsaFramebuffer::Handle`（方法）

```cpp
GlUint Handle() const noexcept
```

句柄。

- 返回：GL 对象名。
## ASL/Graphics/OpenGL/OpenGLBackend.h

#### `GLenum`（别名）

```cpp
using GLenum = unsigned int
```

别名 `GLenum`：等价于声明中的目标类型。

#### `GLuint`（别名）

```cpp
using GLuint = unsigned int
```

别名 `GLuint`：等价于声明中的目标类型。

#### `GLuint64`（别名）

```cpp
using GLuint64 = unsigned long long
```

64 位无符号（查询结果 / 时间戳）。

#### `GLint`（别名）

```cpp
using GLint = int
```

别名 `GLint`：等价于声明中的目标类型。

#### `GLsizei`（别名）

```cpp
using GLsizei = int
```

别名 `GLsizei`：等价于声明中的目标类型。

#### `GLboolean`（别名）

```cpp
using GLboolean = unsigned char
```

别名 `GLboolean`：等价于声明中的目标类型。

#### `GLfloat`（别名）

```cpp
using GLfloat = float
```

别名 `GLfloat`：等价于声明中的目标类型。

#### `GLchar`（别名）

```cpp
using GLchar = char
```

别名 `GLchar`：等价于声明中的目标类型。

#### `GLbitfield`（别名）

```cpp
using GLbitfield = unsigned int
```

别名 `GLbitfield`：等价于声明中的目标类型。

#### `GLsizeiptr`（别名）

```cpp
using GLsizeiptr = std::ptrdiff_t
```

别名 `GLsizeiptr`：等价于声明中的目标类型。

#### `GL_TRIANGLES`（字段）

```cpp
constexpr GLenum GL_TRIANGLES = 0x0004
```

字段 `GL_TRIANGLES`：保存所属类型的状态。

#### `GL_TRIANGLE_STRIP`（字段）

```cpp
constexpr GLenum GL_TRIANGLE_STRIP = 0x0005
```

字段 `GL_TRIANGLE_STRIP`：保存所属类型的状态。

#### `GL_LINES`（字段）

```cpp
constexpr GLenum GL_LINES = 0x0001
```

字段 `GL_LINES`：保存所属类型的状态。

#### `GL_LINE_STRIP`（字段）

```cpp
constexpr GLenum GL_LINE_STRIP = 0x0003
```

字段 `GL_LINE_STRIP`：保存所属类型的状态。

#### `GL_POINTS`（字段）

```cpp
constexpr GLenum GL_POINTS = 0x0000
```

字段 `GL_POINTS`：保存所属类型的状态。

#### `GL_COLOR_BUFFER_BIT`（字段）

```cpp
constexpr GLenum GL_COLOR_BUFFER_BIT = 0x4000
```

字段 `GL_COLOR_BUFFER_BIT`：保存所属类型的状态。

#### `GL_DEPTH_BUFFER_BIT`（字段）

```cpp
constexpr GLenum GL_DEPTH_BUFFER_BIT = 0x0100
```

字段 `GL_DEPTH_BUFFER_BIT`：保存所属类型的状态。

#### `GL_STENCIL_BUFFER_BIT`（字段）

```cpp
constexpr GLenum GL_STENCIL_BUFFER_BIT = 0x0400
```

字段 `GL_STENCIL_BUFFER_BIT`：保存所属类型的状态。

#### `GL_ARRAY_BUFFER`（字段）

```cpp
constexpr GLenum GL_ARRAY_BUFFER = 0x8892
```

字段 `GL_ARRAY_BUFFER`：保存所属类型的状态。

#### `GL_ELEMENT_ARRAY_BUFFER`（字段）

```cpp
constexpr GLenum GL_ELEMENT_ARRAY_BUFFER = 0x8893
```

字段 `GL_ELEMENT_ARRAY_BUFFER`：保存所属类型的状态。

#### `GL_UNIFORM_BUFFER`（字段）

```cpp
constexpr GLenum GL_UNIFORM_BUFFER = 0x8A11
```

字段 `GL_UNIFORM_BUFFER`：保存所属类型的状态。

#### `GL_STATIC_DRAW`（字段）

```cpp
constexpr GLenum GL_STATIC_DRAW = 0x88E4
```

字段 `GL_STATIC_DRAW`：保存所属类型的状态。

#### `GL_DYNAMIC_DRAW`（字段）

```cpp
constexpr GLenum GL_DYNAMIC_DRAW = 0x88E8
```

字段 `GL_DYNAMIC_DRAW`：保存所属类型的状态。

#### `GL_FLOAT`（字段）

```cpp
constexpr GLenum GL_FLOAT = 0x1406
```

字段 `GL_FLOAT`：保存所属类型的状态。

#### `GL_UNSIGNED_BYTE`（字段）

```cpp
constexpr GLenum GL_UNSIGNED_BYTE = 0x1401
```

字段 `GL_UNSIGNED_BYTE`：保存所属类型的状态。

#### `GL_UNSIGNED_SHORT`（字段）

```cpp
constexpr GLenum GL_UNSIGNED_SHORT = 0x1403
```

字段 `GL_UNSIGNED_SHORT`：保存所属类型的状态。

#### `GL_UNSIGNED_INT`（字段）

```cpp
constexpr GLenum GL_UNSIGNED_INT = 0x1405
```

字段 `GL_UNSIGNED_INT`：保存所属类型的状态。

#### `GL_RGBA`（字段）

```cpp
constexpr GLenum GL_RGBA = 0x1908
```

字段 `GL_RGBA`：保存所属类型的状态。

#### `GL_BGRA`（字段）

```cpp
constexpr GLenum GL_BGRA = 0x80E1
```

字段 `GL_BGRA`：保存所属类型的状态。

#### `GL_RED`（字段）

```cpp
constexpr GLenum GL_RED = 0x1903
```

字段 `GL_RED`：保存所属类型的状态。

#### `GL_RG`（字段）

```cpp
constexpr GLenum GL_RG = 0x8227
```

字段 `GL_RG`：保存所属类型的状态。

#### `GL_RGB`（字段）

```cpp
constexpr GLenum GL_RGB = 0x1907
```

字段 `GL_RGB`：保存所属类型的状态。

#### `GL_RGBA8`（字段）

```cpp
constexpr GLenum GL_RGBA8 = 0x8058
```

字段 `GL_RGBA8`：保存所属类型的状态。

#### `GL_SRGB8_ALPHA8`（字段）

```cpp
constexpr GLenum GL_SRGB8_ALPHA8 = 0x8C43
```

字段 `GL_SRGB8_ALPHA8`：保存所属类型的状态。

#### `GL_R8`（字段）

```cpp
constexpr GLenum GL_R8 = 0x8229
```

字段 `GL_R8`：保存所属类型的状态。

#### `GL_RG8`（字段）

```cpp
constexpr GLenum GL_RG8 = 0x822B
```

字段 `GL_RG8`：保存所属类型的状态。

#### `GL_R32F`（字段）

```cpp
constexpr GLenum GL_R32F = 0x822E
```

字段 `GL_R32F`：保存所属类型的状态。

#### `GL_RG32F`（字段）

```cpp
constexpr GLenum GL_RG32F = 0x8230
```

字段 `GL_RG32F`：保存所属类型的状态。

#### `GL_RGB32F`（字段）

```cpp
constexpr GLenum GL_RGB32F = 0x8815
```

字段 `GL_RGB32F`：保存所属类型的状态。

#### `GL_RGBA32F`（字段）

```cpp
constexpr GLenum GL_RGBA32F = 0x8814
```

字段 `GL_RGBA32F`：保存所属类型的状态。

#### `GL_RGBA16F`（字段）

```cpp
constexpr GLenum GL_RGBA16F = 0x881A
```

字段 `GL_RGBA16F`：保存所属类型的状态。

#### `GL_DEPTH_COMPONENT24`（字段）

```cpp
constexpr GLenum GL_DEPTH_COMPONENT24 = 0x81A6
```

字段 `GL_DEPTH_COMPONENT24`：保存所属类型的状态。

#### `GL_DEPTH24_STENCIL8`（字段）

```cpp
constexpr GLenum GL_DEPTH24_STENCIL8 = 0x88F0
```

字段 `GL_DEPTH24_STENCIL8`：保存所属类型的状态。

#### `GL_DEPTH_COMPONENT32F`（字段）

```cpp
constexpr GLenum GL_DEPTH_COMPONENT32F = 0x8CAC
```

字段 `GL_DEPTH_COMPONENT32F`：保存所属类型的状态。

#### `GL_DEPTH_ATTACHMENT`（字段）

```cpp
constexpr GLenum GL_DEPTH_ATTACHMENT = 0x8D00
```

字段 `GL_DEPTH_ATTACHMENT`：保存所属类型的状态。

#### `GL_DEPTH_STENCIL_ATTACHMENT`（字段）

```cpp
constexpr GLenum GL_DEPTH_STENCIL_ATTACHMENT = 0x821A
```

字段 `GL_DEPTH_STENCIL_ATTACHMENT`：保存所属类型的状态。

#### `GL_FRAMEBUFFER`（字段）

```cpp
constexpr GLenum GL_FRAMEBUFFER = 0x8D40
```

字段 `GL_FRAMEBUFFER`：保存所属类型的状态。

#### `GL_READ_FRAMEBUFFER`（字段）

```cpp
constexpr GLenum GL_READ_FRAMEBUFFER = 0x8CA8
```

字段 `GL_READ_FRAMEBUFFER`：保存所属类型的状态。

#### `GL_TIME_ELAPSED`（字段）

```cpp
constexpr GLenum GL_TIME_ELAPSED = 0x88BF
```

字段 `GL_TIME_ELAPSED`：保存所属类型的状态。

#### `GL_RENDERBUFFER`（字段）

```cpp
constexpr GLenum GL_RENDERBUFFER = 0x8D41
```

字段 `GL_RENDERBUFFER`：保存所属类型的状态。

#### `GL_QUERY_RESULT`（字段）

```cpp
constexpr GLenum GL_QUERY_RESULT = 0x8866
```

字段 `GL_QUERY_RESULT`：保存所属类型的状态。

#### `GL_DRAW_FRAMEBUFFER`（字段）

```cpp
constexpr GLenum GL_DRAW_FRAMEBUFFER = 0x8CA9
```

字段 `GL_DRAW_FRAMEBUFFER`：保存所属类型的状态。

#### `GL_FRAMEBUFFER_COMPLETE`（字段）

```cpp
constexpr GLenum GL_FRAMEBUFFER_COMPLETE = 0x8CD5
```

字段 `GL_FRAMEBUFFER_COMPLETE`：保存所属类型的状态。

#### `GL_TEXTURE_2D`（字段）

```cpp
constexpr GLenum GL_TEXTURE_2D = 0x0DE1
```

字段 `GL_TEXTURE_2D`：保存所属类型的状态。

#### `GL_TEXTURE0`（字段）

```cpp
constexpr GLenum GL_TEXTURE0 = 0x84C0
```

字段 `GL_TEXTURE0`：保存所属类型的状态。

#### `GL_COLOR_ATTACHMENT0`（字段）

```cpp
constexpr GLenum GL_COLOR_ATTACHMENT0 = 0x8CE0
```

字段 `GL_COLOR_ATTACHMENT0`：保存所属类型的状态。

#### `GL_TEXTURE_MIN_FILTER`（字段）

```cpp
constexpr GLenum GL_TEXTURE_MIN_FILTER = 0x2801
```

字段 `GL_TEXTURE_MIN_FILTER`：保存所属类型的状态。

#### `GL_TEXTURE_MAG_FILTER`（字段）

```cpp
constexpr GLenum GL_TEXTURE_MAG_FILTER = 0x2800
```

字段 `GL_TEXTURE_MAG_FILTER`：保存所属类型的状态。

#### `GL_TEXTURE_WRAP_S`（字段）

```cpp
constexpr GLenum GL_TEXTURE_WRAP_S = 0x2802
```

字段 `GL_TEXTURE_WRAP_S`：保存所属类型的状态。

#### `GL_TEXTURE_WRAP_T`（字段）

```cpp
constexpr GLenum GL_TEXTURE_WRAP_T = 0x2803
```

字段 `GL_TEXTURE_WRAP_T`：保存所属类型的状态。

#### `GL_LINEAR`（字段）

```cpp
constexpr GLenum GL_LINEAR = 0x2601
```

字段 `GL_LINEAR`：保存所属类型的状态。

#### `GL_NEAREST`（字段）

```cpp
constexpr GLenum GL_NEAREST = 0x2600
```

字段 `GL_NEAREST`：保存所属类型的状态。

#### `GL_CLAMP_TO_EDGE`（字段）

```cpp
constexpr GLenum GL_CLAMP_TO_EDGE = 0x812F
```

字段 `GL_CLAMP_TO_EDGE`：保存所属类型的状态。

#### `GL_REPEAT`（字段）

```cpp
constexpr GLenum GL_REPEAT = 0x2901
```

字段 `GL_REPEAT`：保存所属类型的状态。

#### `GL_BLEND`（字段）

```cpp
constexpr GLenum GL_BLEND = 0x0BE2
```

字段 `GL_BLEND`：保存所属类型的状态。

#### `GL_DEPTH_TEST`（字段）

```cpp
constexpr GLenum GL_DEPTH_TEST = 0x0B71
```

字段 `GL_DEPTH_TEST`：保存所属类型的状态。

#### `GL_CULL_FACE`（字段）

```cpp
constexpr GLenum GL_CULL_FACE = 0x0B44
```

字段 `GL_CULL_FACE`：保存所属类型的状态。

#### `GL_SCISSOR_TEST`（字段）

```cpp
constexpr GLenum GL_SCISSOR_TEST = 0x0C11
```

字段 `GL_SCISSOR_TEST`：保存所属类型的状态。

#### `GL_SRC_ALPHA`（字段）

```cpp
constexpr GLenum GL_SRC_ALPHA = 0x0302
```

字段 `GL_SRC_ALPHA`：保存所属类型的状态。

#### `GL_ONE_MINUS_SRC_ALPHA`（字段）

```cpp
constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303
```

字段 `GL_ONE_MINUS_SRC_ALPHA`：保存所属类型的状态。

#### `GL_ONE`（字段）

```cpp
constexpr GLenum GL_ONE = 0x0001
```

字段 `GL_ONE`：保存所属类型的状态。

#### `GL_VERTEX_SHADER`（字段）

```cpp
constexpr GLenum GL_VERTEX_SHADER = 0x8B31
```

字段 `GL_VERTEX_SHADER`：保存所属类型的状态。

#### `GL_FRAGMENT_SHADER`（字段）

```cpp
constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30
```

字段 `GL_FRAGMENT_SHADER`：保存所属类型的状态。

#### `GL_COMPILE_STATUS`（字段）

```cpp
constexpr GLenum GL_COMPILE_STATUS = 0x8B81
```

字段 `GL_COMPILE_STATUS`：保存所属类型的状态。

#### `GL_LINK_STATUS`（字段）

```cpp
constexpr GLenum GL_LINK_STATUS = 0x8B82
```

字段 `GL_LINK_STATUS`：保存所属类型的状态。

#### `GL_INFO_LOG_LENGTH`（字段）

```cpp
constexpr GLenum GL_INFO_LOG_LENGTH = 0x8B84
```

字段 `GL_INFO_LOG_LENGTH`：保存所属类型的状态。

#### `GL_ACTIVE_UNIFORM_BLOCKS`（字段）

```cpp
constexpr GLenum GL_ACTIVE_UNIFORM_BLOCKS = 0x8A36
```

字段 `GL_ACTIVE_UNIFORM_BLOCKS`：保存所属类型的状态。

#### `GL_VERSION`（字段）

```cpp
constexpr GLenum GL_VERSION = 0x1F02
```

字段 `GL_VERSION`：保存所属类型的状态。

#### `GL_RENDERER`（字段）

```cpp
constexpr GLenum GL_RENDERER = 0x1F01
```

字段 `GL_RENDERER`：保存所属类型的状态。

#### `GL_VENDOR`（字段）

```cpp
constexpr GLenum GL_VENDOR = 0x1F00
```

字段 `GL_VENDOR`：保存所属类型的状态。

#### `GL_LEQUAL`（字段）

```cpp
constexpr GLenum GL_LEQUAL = 0x0203
```

字段 `GL_LEQUAL`：保存所属类型的状态。

#### `GL_LESS`（字段）

```cpp
constexpr GLenum GL_LESS = 0x0201
```

字段 `GL_LESS`：保存所属类型的状态。

#### `GL_ALWAYS`（字段）

```cpp
constexpr GLenum GL_ALWAYS = 0x0207
```

字段 `GL_ALWAYS`：保存所属类型的状态。

#### `GL_EQUAL`（字段）

```cpp
constexpr GLenum GL_EQUAL = 0x0202
```

字段 `GL_EQUAL`：保存所属类型的状态。

#### `GL_GREATER`（字段）

```cpp
constexpr GLenum GL_GREATER = 0x0204
```

字段 `GL_GREATER`：保存所属类型的状态。

#### `GL_GEQUAL`（字段）

```cpp
constexpr GLenum GL_GEQUAL = 0x0206
```

字段 `GL_GEQUAL`：保存所属类型的状态。

#### `GL_NOTEQUAL`（字段）

```cpp
constexpr GLenum GL_NOTEQUAL = 0x0205
```

字段 `GL_NOTEQUAL`：保存所属类型的状态。

#### `GL_NEVER`（字段）

```cpp
constexpr GLenum GL_NEVER = 0x0200
```

字段 `GL_NEVER`：保存所属类型的状态。

#### `GL_UNPACK_ALIGNMENT`（字段）

```cpp
constexpr GLenum GL_UNPACK_ALIGNMENT = 0x0CF5
```

字段 `GL_UNPACK_ALIGNMENT`：保存所属类型的状态。

#### `GL_PACK_ALIGNMENT`（字段）

```cpp
constexpr GLenum GL_PACK_ALIGNMENT = 0x0D05
```

字段 `GL_PACK_ALIGNMENT`：保存所属类型的状态。

#### `GL_FALSE`（字段）

```cpp
constexpr GLenum GL_FALSE
```

字段 `GL_FALSE`：保存所属类型的状态。

#### `GL_TRUE`（字段）

```cpp
constexpr GLenum GL_TRUE = 1
```

字段 `GL_TRUE`：保存所属类型的状态。

#### `GL_BACK`（字段）

```cpp
constexpr GLenum GL_BACK = 0x0405
```

字段 `GL_BACK`：保存所属类型的状态。

#### `GL_FRONT`（字段）

```cpp
constexpr GLenum GL_FRONT = 0x0404
```

字段 `GL_FRONT`：保存所属类型的状态。

#### `GL_CW`（字段）

```cpp
constexpr GLenum GL_CW = 0x0900
```

字段 `GL_CW`：保存所属类型的状态。

#### `GL_CCW`（字段）

```cpp
constexpr GLenum GL_CCW = 0x0901
```

字段 `GL_CCW`：保存所属类型的状态。

#### `GlApi`（类型）

```cpp
struct GlApi {
```

类型 `GlApi`：职责与用法见下列公开成员。

#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(const unsigned char*, glGetString, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const unsigned char*`。
- 参数 `glGetString`：输入参数 `glGetString`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGetIntegerv, GLenum, GLint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGetIntegerv`：输入参数 `glGetIntegerv`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `arg4`：输入参数 `GLint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(GLenum, glGetError, void)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `glGetError`：输入参数 `glGetError`。
- 参数 `void`：输入参数 `void`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glViewport, GLint, GLint, GLsizei, GLsizei)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glViewport`：输入参数 `glViewport`。
- 参数 `GLint`：输入参数 `GLint`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glClearColor, GLfloat, GLfloat, GLfloat, GLfloat)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glClearColor`：输入参数 `glClearColor`。
- 参数 `GLfloat`：输入参数 `GLfloat`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glClear, GLbitfield)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glClear`：输入参数 `glClear`。
- 参数 `GLbitfield`：输入参数 `GLbitfield`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glEnable, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glEnable`：输入参数 `glEnable`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDisable, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDisable`：输入参数 `glDisable`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glFrontFace, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glFrontFace`：输入参数 `glFrontFace`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glCullFace, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glCullFace`：输入参数 `glCullFace`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDepthFunc, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDepthFunc`：输入参数 `glDepthFunc`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDepthMask, GLboolean)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDepthMask`：输入参数 `glDepthMask`。
- 参数 `GLboolean`：输入参数 `GLboolean`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBlendFunc, GLenum, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBlendFunc`：输入参数 `glBlendFunc`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBlendFuncSeparate, GLenum, GLenum, GLenum, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBlendFuncSeparate`：输入参数 `glBlendFuncSeparate`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glScissor, GLint, GLint, GLsizei, GLsizei)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glScissor`：输入参数 `glScissor`。
- 参数 `GLint`：输入参数 `GLint`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glPixelStorei, GLenum, GLint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glPixelStorei`：输入参数 `glPixelStorei`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLint`：输入参数 `GLint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glReadPixels, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glReadPixels`：输入参数 `glReadPixels`。
- 参数 `GLint`：输入参数 `GLint`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `arg9`：输入参数 `void*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glFinish, void)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glFinish`：输入参数 `glFinish`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDrawArrays, GLenum, GLint, GLsizei)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDrawArrays`：输入参数 `glDrawArrays`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLint`：输入参数 `GLint`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDrawElements, GLenum, GLsizei, GLenum, const void*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDrawElements`：输入参数 `glDrawElements`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg6`：输入参数 `const void*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGenTextures, GLsizei, GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGenTextures`：输入参数 `glGenTextures`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBindTexture, GLenum, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBindTexture`：输入参数 `glBindTexture`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDeleteTextures, GLsizei, const GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDeleteTextures`：输入参数 `glDeleteTextures`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `const GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glTexImage2D, GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glTexImage2D`：输入参数 `glTexImage2D`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLint`：输入参数 `GLint`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg11`：输入参数 `const void*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glTexParameteri, GLenum, GLenum, GLint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glTexParameteri`：输入参数 `glTexParameteri`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLint`：输入参数 `GLint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glActiveTexture, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glActiveTexture`：输入参数 `glActiveTexture`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGenBuffers, GLsizei, GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGenBuffers`：输入参数 `glGenBuffers`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBindBuffer, GLenum, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBindBuffer`：输入参数 `glBindBuffer`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDeleteBuffers, GLsizei, const GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDeleteBuffers`：输入参数 `glDeleteBuffers`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `const GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBufferData, GLenum, GLsizeiptr, const void*, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBufferData`：输入参数 `glBufferData`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLsizeiptr`：输入参数 `GLsizeiptr`。
- 参数 `arg5`：输入参数 `const void*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBufferSubData, GLenum, std::ptrdiff_t, GLsizeiptr, const void*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBufferSubData`：输入参数 `glBufferSubData`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `ptrdiff_t`：输入参数 `ptrdiff_t`。
- 参数 `GLsizeiptr`：输入参数 `GLsizeiptr`。
- 参数 `arg6`：输入参数 `const void*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGenVertexArrays, GLsizei, GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGenVertexArrays`：输入参数 `glGenVertexArrays`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBindVertexArray, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBindVertexArray`：输入参数 `glBindVertexArray`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDeleteVertexArrays, GLsizei, const GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDeleteVertexArrays`：输入参数 `glDeleteVertexArrays`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `const GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glVertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glVertexAttribPointer`：输入参数 `glVertexAttribPointer`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `GLint`：输入参数 `GLint`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLboolean`：输入参数 `GLboolean`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg8`：输入参数 `const void*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glEnableVertexAttribArray, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glEnableVertexAttribArray`：输入参数 `glEnableVertexAttribArray`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(GLuint, glCreateShader, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `glCreateShader`：输入参数 `glCreateShader`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glShaderSource, GLuint, GLsizei, const GLchar* const*, const GLint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glShaderSource`：输入参数 `glShaderSource`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg5`：输入参数 `const GLchar* const*`。
- 参数 `arg6`：输入参数 `const GLint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glCompileShader, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glCompileShader`：输入参数 `glCompileShader`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGetShaderiv, GLuint, GLenum, GLint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGetShaderiv`：输入参数 `glGetShaderiv`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `arg5`：输入参数 `GLint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGetShaderInfoLog, GLuint, GLsizei, GLsizei*, GLchar*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGetShaderInfoLog`：输入参数 `glGetShaderInfoLog`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg5`：输入参数 `GLsizei*`。
- 参数 `arg6`：输入参数 `GLchar*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDeleteShader, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDeleteShader`：输入参数 `glDeleteShader`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(GLuint, glCreateProgram, void)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `glCreateProgram`：输入参数 `glCreateProgram`。
- 参数 `void`：输入参数 `void`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glAttachShader, GLuint, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glAttachShader`：输入参数 `glAttachShader`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glLinkProgram, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glLinkProgram`：输入参数 `glLinkProgram`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGetProgramiv, GLuint, GLenum, GLint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGetProgramiv`：输入参数 `glGetProgramiv`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `arg5`：输入参数 `GLint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGetProgramInfoLog, GLuint, GLsizei, GLsizei*, GLchar*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGetProgramInfoLog`：输入参数 `glGetProgramInfoLog`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg5`：输入参数 `GLsizei*`。
- 参数 `arg6`：输入参数 `GLchar*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glUseProgram, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glUseProgram`：输入参数 `glUseProgram`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDeleteProgram, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDeleteProgram`：输入参数 `glDeleteProgram`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(GLuint, glGetUniformBlockIndex, GLuint, const GLchar*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `glGetUniformBlockIndex`：输入参数 `glGetUniformBlockIndex`。
- 参数 `arg4`：输入参数 `const GLchar*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glUniformBlockBinding, GLuint, GLuint, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glUniformBlockBinding`：输入参数 `glUniformBlockBinding`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBindBufferBase, GLenum, GLuint, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBindBufferBase`：输入参数 `glBindBufferBase`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGenFramebuffers, GLsizei, GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGenFramebuffers`：输入参数 `glGenFramebuffers`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBindFramebuffer, GLenum, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBindFramebuffer`：输入参数 `glBindFramebuffer`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGenRenderbuffers, GLsizei, GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGenRenderbuffers`：输入参数 `glGenRenderbuffers`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDeleteRenderbuffers, GLsizei, const GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDeleteRenderbuffers`：输入参数 `glDeleteRenderbuffers`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `const GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBindRenderbuffer, GLenum, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBindRenderbuffer`：输入参数 `glBindRenderbuffer`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glRenderbufferStorageMultisample, GLenum, GLsizei, GLenum, GLsizei, GLsizei)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glRenderbufferStorageMultisample`：输入参数 `glRenderbufferStorageMultisample`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glFramebufferRenderbuffer, GLenum, GLenum, GLenum, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glFramebufferRenderbuffer`：输入参数 `glFramebufferRenderbuffer`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGenQueries, GLsizei, GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGenQueries`：输入参数 `glGenQueries`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDeleteQueries, GLsizei, const GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDeleteQueries`：输入参数 `glDeleteQueries`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `const GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBeginQuery, GLenum, GLuint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBeginQuery`：输入参数 `glBeginQuery`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glEndQuery, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glEndQuery`：输入参数 `glEndQuery`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glGetQueryObjectui64v, GLuint, GLenum, GLuint64*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glGetQueryObjectui64v`：输入参数 `glGetQueryObjectui64v`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `arg5`：输入参数 `GLuint64*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glBlitFramebuffer, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glBlitFramebuffer`：输入参数 `glBlitFramebuffer`。
- 参数 `GLint`：输入参数 `GLint`。
- 参数 `GLbitfield`：输入参数 `GLbitfield`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glDeleteFramebuffers, GLsizei, const GLuint*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glDeleteFramebuffers`：输入参数 `glDeleteFramebuffers`。
- 参数 `GLsizei`：输入参数 `GLsizei`。
- 参数 `arg4`：输入参数 `const GLuint*`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(void, glFramebufferTexture2D, GLenum, GLenum, GLenum, GLuint, GLint)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `glFramebufferTexture2D`：输入参数 `glFramebufferTexture2D`。
- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `GLuint`：输入参数 `GLuint`。
- 参数 `GLint`：输入参数 `GLint`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(GLenum, glCheckFramebufferStatus, GLenum)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `GLenum`：输入参数 `GLenum`。
- 参数 `glCheckFramebufferStatus`：输入参数 `glCheckFramebufferStatus`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(HGLRC, wglCreateContext, HDC)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `HGLRC`：输入参数 `HGLRC`。
- 参数 `wglCreateContext`：输入参数 `wglCreateContext`。
- 参数 `HDC`：输入参数 `HDC`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(BOOL, wglDeleteContext, HGLRC)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `BOOL`：输入参数 `BOOL`。
- 参数 `wglDeleteContext`：输入参数 `wglDeleteContext`。
- 参数 `HGLRC`：输入参数 `HGLRC`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(BOOL, wglMakeCurrent, HDC, HGLRC)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `BOOL`：输入参数 `BOOL`。
- 参数 `wglMakeCurrent`：输入参数 `wglMakeCurrent`。
- 参数 `HDC`：输入参数 `HDC`。
- 参数 `HGLRC`：输入参数 `HGLRC`。
- 返回：操作结果。
#### `GlApi::ASL_GL_FN`（方法）

```cpp
ASL_GL_FN(PROC, wglGetProcAddress, const char*)
```

函数 `ASL_GL_FN`：按参数完成对应操作。

- 参数 `PROC`：输入参数 `PROC`。
- 参数 `wglGetProcAddress`：输入参数 `wglGetProcAddress`。
- 参数 `arg3`：输入参数 `const char*`。
- 返回：操作结果。
#### `GlApi::module`（字段）

```cpp
HMODULE module = nullptr
```

字段 `module`：保存所属类型的状态。

#### `GlApi::missing`（字段）

```cpp
const char* missing = nullptr
```

装载失败时记录第一个缺失的符号名（诊断用）。

#### `GlApi::Resolve`（方法）

```cpp
void* Resolve(const char* name) const
```

解析一个符号：1.1 走导出表，1.2+ 走 wglGetProcAddress。

- 参数 `name`：函数名。
- 返回：地址；失败返回 nullptr。
#### `GlApi::LoadWgl`（方法）

```cpp
bool LoadWgl()
```

第一阶段：装载 opengl32.dll 与 WGL 入口（无需当前上下文）。

- 返回：成功返回 true。
- 说明：顺序很关键：wglGetProcAddress 本身就在 opengl32.dll 里， 必须先拿到它，后面才能解析 1.2+ 的 GL 函数。
#### `GlApi::LoadFunctions`（方法）

```cpp
bool LoadFunctions()
```

第二阶段：解析 GL 函数指针（必须在上下文 current 之后）。

- 返回：全部可用返回 true。
- 说明：这是 WGL 最容易踩的坑：1.2+ 的函数只有在某个上下文成为 current 时 才可解析，过早调用 wglGetProcAddress 会一律返回 NULL。
#### `GlApi::Unload`（方法）

```cpp
void Unload()
```

卸载（释放 opengl32.dll 引用）。

#### `GlFormat`（类型）

```cpp
struct GlFormat {
```

格式映射结果。

#### `GlFormat::Internal`（字段）

```cpp
GLint Internal = 0; ///< 内部格式（GL_RGBA8 …）
```

字段 `Internal`：保存所属类型的状态。

#### `GlFormat::External`（字段）

```cpp
GLenum External = 0; ///< 上传/回读的通道布局（GL_RGBA …）
```

字段 `External`：保存所属类型的状态。

#### `GlFormat::Type`（字段）

```cpp
GLenum Type = 0; ///< 通道类型（GL_UNSIGNED_BYTE …）
```

字段 `Type`：保存所属类型的状态。

#### `GlFormat::Valid`（字段）

```cpp
bool Valid = false
```

字段 `Valid`：保存所属类型的状态。

#### `ToGl`（方法）

```cpp
inline GlFormat ToGl(Format format) noexcept
```

把中立格式映射到 OpenGL 三元组。

- 参数 `format`：中立格式。
- 返回：映射结果。
#### `ToAttribute`（方法）

```cpp
inline bool ToAttribute(Format format, GLint& components, GLenum& type, GLboolean& normalized) noexcept
```

顶点属性格式映射。

- 参数 `format`：中立格式。
- 参数 `components`：输出：分量数。
- 参数 `type`：输出：GL 类型。
- 参数 `normalized`：输出：是否归一化。
- 返回：支持返回 true。
#### `ToDepthFunction`（方法）

```cpp
inline GLenum ToDepthFunction(CompareFunction function) noexcept
```

深度比较映射。

#### `ToTopology`（方法）

```cpp
inline GLenum ToTopology(Topology topology) noexcept
```

拓扑映射。

#### `GlBuffer`（类型）

```cpp
class GlBuffer final : public IBuffer {
```

OpenGL 缓冲区。

#### `GlBuffer::GlBuffer`（方法）

```cpp
GlBuffer(Detail::GlApi* api, BufferDesc desc) noexcept : api(api) , desc(desc)
```

构造 `GlBuffer`：按参数初始化实例。

- 参数 `api`：输入参数 `api`。
- 参数 `desc`：输入参数 `desc`。
#### `GlBuffer::~GlBuffer`（方法）

```cpp
~GlBuffer() override
```

函数 `~GlBuffer`：按参数完成对应操作。

- 返回：操作结果。
#### `GlBuffer::Desc`（方法）

```cpp
const BufferDesc& Desc() const noexcept override
```

函数 `Desc`：按参数完成对应操作。

- 返回：操作结果。
#### `GlBuffer::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `GlBuffer::Update`（方法）

```cpp
bool Update(const void* data, SizeType size, SizeType offset = 0) override
```

函数 `Update`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `size`：输入参数 `size`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `GlBuffer::Name`（方法）

```cpp
Detail::GLuint Name() const noexcept
```

GL 名称。

- 返回：缓冲区名。
#### `GlBuffer::Target`（方法）

```cpp
Detail::GLenum Target() const noexcept
```

GL 绑定点。

- 返回：GL_ARRAY_BUFFER / GL_ELEMENT_ARRAY_BUFFER / GL_UNIFORM_BUFFER。
#### `GlBuffer::Create`（方法）

```cpp
void Create(const void* data)
```

创建后写入初始数据。

#### `GlTexture`（类型）

```cpp
class GlTexture final : public ITexture {
```

OpenGL 纹理（渲染目标自带 FBO）。

#### `GlTexture::GlTexture`（方法）

```cpp
GlTexture(Detail::GlApi* api, TextureDesc desc) noexcept : api(api) , desc(desc)
```

构造 `GlTexture`：按参数初始化实例。

- 参数 `api`：输入参数 `api`。
- 参数 `desc`：输入参数 `desc`。
#### `GlTexture::~GlTexture`（方法）

```cpp
~GlTexture() override
```

函数 `~GlTexture`：按参数完成对应操作。

- 返回：操作结果。
#### `GlTexture::Desc`（方法）

```cpp
const TextureDesc& Desc() const noexcept override
```

函数 `Desc`：按参数完成对应操作。

- 返回：操作结果。
#### `GlTexture::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `GlTexture::Name`（方法）

```cpp
Detail::GLuint Name() const noexcept
```

GL 纹理名。

- 返回：名称。
#### `GlTexture::IsMultisampled`（方法）

```cpp
bool IsMultisampled() const noexcept
```

是否多重采样（此时只有 renderbuffer，没有可采样的纹理）。

- 返回：多重采样返回 true。
#### `GlTexture::Framebuffer`（方法）

```cpp
Detail::GLuint Framebuffer() const noexcept
```

渲染用 FBO（非渲染目标返回 0）。

- 返回：帧缓冲名。
#### `GlTexture::IsDepth`（方法）

```cpp
bool IsDepth() const noexcept
```

是否为深度格式。

- 返回：深度返回 true。
#### `GlTexture::Create`（方法）

```cpp
void Create(const void* initialData)
```

创建纹理对象并按用途建立 FBO。

- 参数 `initialData`：初始像素。
#### `GlShader`（类型）

```cpp
class GlShader final : public IShader {
```

OpenGL 着色器对象（编译后的单个阶段）。

#### `GlShader::GlShader`（方法）

```cpp
GlShader(Detail::GlApi* api, ShaderStage stage, Detail::GLuint name) noexcept : api(api) , stage(stage) , name(name)
```

构造 `GlShader`：按参数初始化实例。

- 参数 `api`：输入参数 `api`。
- 参数 `stage`：输入参数 `stage`。
- 参数 `name`：输入参数 `name`。
#### `GlShader::~GlShader`（方法）

```cpp
~GlShader() override
```

函数 `~GlShader`：按参数完成对应操作。

- 返回：操作结果。
#### `GlShader::Stage`（方法）

```cpp
ShaderStage Stage() const noexcept override
```

函数 `Stage`：按参数完成对应操作。

- 返回：操作结果。
#### `GlShader::Name`（方法）

```cpp
Detail::GLuint Name() const noexcept
```

函数 `Name`：按参数完成对应操作。

- 返回：操作结果。
#### `GlPipeline`（类型）

```cpp
class GlPipeline final : public IPipeline {
```

OpenGL 管线（链接后的 program + 固定状态）。

#### `GlPipeline::GlPipeline`（方法）

```cpp
GlPipeline(Detail::GlApi* api, PipelineDesc desc, Detail::GLuint program) noexcept : api(api) , desc(std::move(desc)) , program(program)
```

构造 `GlPipeline`：按参数初始化实例。

- 参数 `api`：输入参数 `api`。
- 参数 `desc`：输入参数 `desc`。
- 参数 `program`：输入参数 `program`。
#### `GlPipeline::~GlPipeline`（方法）

```cpp
~GlPipeline() override
```

函数 `~GlPipeline`：按参数完成对应操作。

- 返回：操作结果。
#### `GlPipeline::Desc`（方法）

```cpp
const PipelineDesc& Desc() const noexcept override
```

函数 `Desc`：按参数完成对应操作。

- 返回：操作结果。
#### `GlPipeline::Program`（方法）

```cpp
Detail::GLuint Program() const noexcept
```

函数 `Program`：按参数完成对应操作。

- 返回：操作结果。
#### `GlCommandList`（方法）

```cpp
explicit GlCommandList(Detail::GlApi* api) noexcept : api(api)
```

函数 `GlCommandList`：按参数完成对应操作。

- 参数 `api`：输入参数 `api`。
- 返回：操作结果。
#### `NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `BeginRenderPass`（方法）

```cpp
void BeginRenderPass(const RenderPassDesc& desc) override
```

函数 `BeginRenderPass`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 返回：操作结果。
#### `EndRenderPass`（方法）

```cpp
void EndRenderPass() override
```

函数 `EndRenderPass`：按参数完成对应操作。

- 返回：操作结果。
#### `SetPipeline`（方法）

```cpp
void SetPipeline(IPipeline* pipeline) override
```

函数 `SetPipeline`：按参数完成对应操作。

- 参数 `pipeline`：输入参数 `pipeline`。
- 返回：操作结果。
#### `SetViewport`（方法）

```cpp
void SetViewport(const Viewport& viewport) override
```

函数 `SetViewport`：按参数完成对应操作。

- 参数 `viewport`：输入参数 `viewport`。
- 返回：操作结果。
#### `SetScissor`（方法）

```cpp
void SetScissor(const RectI& rect) override
```

函数 `SetScissor`：按参数完成对应操作。

- 参数 `rect`：输入参数 `rect`。
- 返回：操作结果。
#### `SetVertexBuffer`（方法）

```cpp
void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0) override
```

函数 `SetVertexBuffer`：按参数完成对应操作。

- 参数 `buffer`：输入参数 `buffer`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `SetIndexBuffer`（方法）

```cpp
void SetIndexBuffer(IBuffer* buffer, IndexFormat format) override
```

函数 `SetIndexBuffer`：按参数完成对应操作。

- 参数 `buffer`：输入参数 `buffer`。
- 参数 `format`：输入参数 `format`。
- 返回：操作结果。
#### `SetConstantBuffer`（方法）

```cpp
void SetConstantBuffer(ShaderStage, UInt32 slot, IBuffer* buffer) override
```

函数 `SetConstantBuffer`：按参数完成对应操作。

- 参数 `ShaderStage`：输入参数 `ShaderStage`。
- 参数 `slot`：输入参数 `slot`。
- 参数 `buffer`：输入参数 `buffer`。
- 返回：操作结果。
#### `SetTexture`（方法）

```cpp
void SetTexture(ShaderStage, UInt32 slot, ITexture* texture) override
```

函数 `SetTexture`：按参数完成对应操作。

- 参数 `ShaderStage`：输入参数 `ShaderStage`。
- 参数 `slot`：输入参数 `slot`。
- 参数 `texture`：输入参数 `texture`。
- 返回：操作结果。
#### `SetSampler`（方法）

```cpp
void SetSampler(ShaderStage, UInt32 slot, const SamplerDesc& sampler) override
```

函数 `SetSampler`：按参数完成对应操作。

- 参数 `ShaderStage`：输入参数 `ShaderStage`。
- 参数 `slot`：输入参数 `slot`。
- 参数 `sampler`：输入参数 `sampler`。
- 返回：操作结果。
#### `Draw`（方法）

```cpp
void Draw(UInt32 vertexCount, UInt32 firstVertex = 0) override
```

函数 `Draw`：按参数完成对应操作。

- 参数 `vertexCount`：输入参数 `vertexCount`。
- 参数 `firstVertex`：输入参数 `firstVertex`。
- 返回：操作结果。
#### `DrawIndexed`（方法）

```cpp
void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0, Int32 baseVertex = 0) override
```

函数 `DrawIndexed`：按参数完成对应操作。

- 参数 `indexCount`：输入参数 `indexCount`。
- 参数 `firstIndex`：输入参数 `firstIndex`。
- 参数 `baseVertex`：输入参数 `baseVertex`。
- 返回：操作结果。
#### `CopyTexture`（方法）

```cpp
void CopyTexture(ITexture* destination, ITexture* source) override
```

函数 `CopyTexture`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `source`：输入参数 `source`。
- 返回：操作结果。
#### `Flush`（方法）

```cpp
void Flush() override
```

函数 `Flush`：按参数完成对应操作。

- 返回：操作结果。
#### `BindVertexArray`（方法）

```cpp
void BindVertexArray(Detail::GLuint vao) noexcept
```

注入 VAO（设备创建时绑定）。

#### `ApplyVertexLayout`（方法）

```cpp
void ApplyVertexLayout()
```

按当前管线布局设置顶点属性指针。

#### `ApplySampler`（方法）

```cpp
void ApplySampler(UInt32 slot, const SamplerDesc& sampler)
```

把采样器状态贴到当前绑定的纹理上（GL 没有独立采样器对象）。

- 参数 `slot`：纹理槽。
- 参数 `sampler`：状态。
#### `kMaxSamplerSlots`（字段）

```cpp
static constexpr UInt32 kMaxSamplerSlots = 8
```

采样本槽上限（UI 只用 0 号槽）。

#### `api`（字段）

```cpp
Detail::GlApi* api = nullptr
```

字段 `api`：保存所属类型的状态。

#### `currentPipeline`（字段）

```cpp
GlPipeline* currentPipeline = nullptr
```

字段 `currentPipeline`：保存所属类型的状态。

#### `vertexArray`（字段）

```cpp
Detail::GLuint vertexArray
```

字段 `vertexArray`：保存所属类型的状态。

#### `vertexStride`（字段）

```cpp
UInt32 vertexStride
```

字段 `vertexStride`：保存所属类型的状态。

#### `vertexOffset`（字段）

```cpp
UInt32 vertexOffset
```

字段 `vertexOffset`：保存所属类型的状态。

#### `width`（字段）

```cpp
UInt32 width
```

字段 `width`：保存所属类型的状态。

#### `height`（字段）

```cpp
UInt32 height
```

字段 `height`：保存所属类型的状态。

#### `indexIsWide`（字段）

```cpp
bool indexIsWide = false
```

字段 `indexIsWide`：保存所属类型的状态。

#### `inPass`（字段）

```cpp
bool inPass = false
```

字段 `inPass`：保存所属类型的状态。

#### `GlGpuTimer`（类型）

```cpp
class GlGpuTimer final : public IGpuTimer {
```

OpenGL 设备：隐藏窗口 + 核心上下文 + 资源工厂。

- 说明：与 D3D11 的 timestamp 不同，GL 直接以纳秒为单位返回区间耗时， 不需要维护频率。代价是它只能测"查询区间"，拿不到绝对时间。
#### `GlGpuTimer::GlGpuTimer`（方法）

```cpp
explicit GlGpuTimer(Detail::GlApi* api) : api(api)
```

构造并创建查询对象。

- 参数 `api`：函数表。
#### `GlGpuTimer::~GlGpuTimer`（方法）

```cpp
~GlGpuTimer() override
```

析构：删除查询对象。

#### `GlGpuTimer::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否创建成功。

- 返回：查询对象非零返回 true。
#### `GlGpuTimer::Begin`（方法）

```cpp
void Begin() override
```

开始计时。

#### `GlGpuTimer::End`（方法）

```cpp
void End() override
```

结束计时。

#### `GlGpuTimer::TryGetElapsedNanoseconds`（方法）

```cpp
bool TryGetElapsedNanoseconds(UInt64& nanoseconds) override
```

取区间耗时（纳秒）。

- 参数 `nanoseconds`：输出。
- 返回：成功返回 true。
#### `GlDevice`（类型）

```cpp
class GlDevice final : public IGraphicsDevice {
```

类型 `GlDevice`：职责与用法见下列公开成员。

#### `GlDevice::GlDevice`（方法）

```cpp
GlDevice(Detail::GlApi api, AdapterInfo info, HWND window, HDC deviceContext, HGLRC context) noexcept : api(std::move(api)) , info(std::move(info)) , window(window) , deviceContext(deviceContext) , context(context)
```

构造 `GlDevice`：按参数初始化实例。

- 参数 `api`：输入参数 `api`。
- 参数 `info`：输入参数 `info`。
- 参数 `window`：输入参数 `window`。
- 参数 `deviceContext`：输入参数 `deviceContext`。
- 参数 `context`：输入参数 `context`。
#### `GlDevice::~GlDevice`（方法）

```cpp
~GlDevice() override
```

函数 `~GlDevice`：按参数完成对应操作。

- 返回：操作结果。
#### `GlDevice::Info`（方法）

```cpp
const AdapterInfo& Info() const noexcept override
```

函数 `Info`：按参数完成对应操作。

- 返回：操作结果。
#### `GlDevice::BackendName`（方法）

```cpp
const char* BackendName() const noexcept override
```

函数 `BackendName`：按参数完成对应操作。

- 返回：操作结果。
#### `GlDevice::Language`（方法）

```cpp
ShaderLanguage Language() const noexcept override
```

函数 `Language`：按参数完成对应操作。

- 返回：操作结果。
#### `GlDevice::CreateBuffer`（方法）

```cpp
Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) override
```

函数 `CreateBuffer`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 参数 `initialData`：输入参数 `initialData`。
- 返回：操作结果。
#### `GlDevice::CreateTexture`（方法）

```cpp
Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData = nullptr) override
```

函数 `CreateTexture`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 参数 `initialData`：输入参数 `initialData`。
- 返回：操作结果。
#### `GlDevice::CreateShader`（方法）

```cpp
Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode, SizeType size) override
```

函数 `CreateShader`：按参数完成对应操作。

- 参数 `stage`：输入参数 `stage`。
- 参数 `bytecode`：输入参数 `bytecode`。
- 参数 `size`：输入参数 `size`。
- 返回：操作结果。
#### `GlDevice::CompileShader`（方法）

```cpp
Ref<IShader> CompileShader(ShaderStage stage, const char* source, const char*, const char*, String* errorText = nullptr) override
```

函数 `CompileShader`：按参数完成对应操作。

- 参数 `stage`：输入参数 `stage`。
- 参数 `source`：输入参数 `source`。
- 参数 `arg3`：输入参数 `const char*`。
- 参数 `arg4`：输入参数 `const char*`。
- 参数 `errorText`：输入参数 `errorText`。
- 返回：操作结果。
#### `GlDevice::CreatePipeline`（方法）

```cpp
Ref<IPipeline> CreatePipeline(const PipelineDesc& desc) override
```

函数 `CreatePipeline`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 返回：操作结果。
#### `GlDevice::CreateCommandList`（方法）

```cpp
Ref<ICommandList> CreateCommandList() override
```

函数 `CreateCommandList`：按参数完成对应操作。

- 返回：操作结果。
#### `GlDevice::CreateSwapChain`（方法）

```cpp
Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height) override
```

函数 `CreateSwapChain`：按参数完成对应操作。

- 参数 `nativeWindow`：输入参数 `nativeWindow`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 返回：操作结果。
#### `GlDevice::ReadTexture`（方法）

```cpp
bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override
```

函数 `ReadTexture`：按参数完成对应操作。

- 参数 `texture`：输入参数 `texture`。
- 参数 `pixels`：输入参数 `pixels`。
- 返回：操作结果。
#### `GlDevice::SupportsFeature`（方法）

```cpp
bool SupportsFeature(Feature feature) const noexcept override
```

查询后端能力。

- 参数 `feature`：能力项。
- 返回：GL 已实现的能力。
#### `GlDevice::ResolveTexture`（方法）

```cpp
bool ResolveTexture(ITexture* destination, ITexture* source) override
```

把多重采样目标解析到单采样纹理（blit）。

- 参数 `destination`：目标（单采样纹理）。
- 参数 `source`：源（多重采样 renderbuffer）。
- 返回：成功返回 true。
#### `GlDevice::CreateGpuTimer`（方法）

```cpp
Ref<IGpuTimer> CreateGpuTimer() override
```

创建 GPU 计时器。

- 返回：计时器；不支持时间查询时为空。
#### `GlDevice::WaitForIdle`（方法）

```cpp
void WaitForIdle() override
```

函数 `WaitForIdle`：按参数完成对应操作。

- 返回：操作结果。
#### `GlDevice::BindDefaultVertexArray`（方法）

```cpp
void BindDefaultVertexArray(Detail::GLuint& vao)
```

创建并绑定默认 VAO（核心配置下绘制前必须有 VAO）。

- 参数 `vao`：输出：创建的 VAO 名。
#### `GlDevice::VersionText`（方法）

```cpp
String VersionText() const
```

GL 版本与渲染器文本（调试）。

- 返回：文本。
#### `CreateHiddenWindow`（方法）

```cpp
inline bool CreateHiddenWindow(HWND& window, HDC& deviceContext)
```

创建隐藏窗口，返回窗口与 DC。

- 参数 `window`：输出窗口。
- 参数 `deviceContext`：输出 DC。
- 返回：成功返回 true。
#### `ChooseFormat`（方法）

```cpp
inline bool ChooseFormat(HDC deviceContext)
```

选择像素格式。

- 参数 `deviceContext`：DC。
- 返回：成功返回 true。
#### `PFN_wglCreateContextAttribsARB`（别名）

```cpp
using PFN_wglCreateContextAttribsARB = HGLRC(WINAPI*)(HDC, HGLRC, const int*)
```

别名 `PFN_wglCreateContextAttribsARB`：等价于声明中的目标类型。

#### `PFN_wglSwapIntervalEXT`（别名）

```cpp
using PFN_wglSwapIntervalEXT = BOOL(WINAPI*)(int)
```

别名 `PFN_wglSwapIntervalEXT`：等价于声明中的目标类型。

#### `WGL_CONTEXT_MAJOR_VERSION_ARB`（字段）

```cpp
constexpr int WGL_CONTEXT_MAJOR_VERSION_ARB = 0x2091
```

WGL 上下文属性常量。

#### `WGL_CONTEXT_MINOR_VERSION_ARB`（字段）

```cpp
constexpr int WGL_CONTEXT_MINOR_VERSION_ARB = 0x2092
```

字段 `WGL_CONTEXT_MINOR_VERSION_ARB`：保存所属类型的状态。

#### `WGL_CONTEXT_PROFILE_MASK_ARB`（字段）

```cpp
constexpr int WGL_CONTEXT_PROFILE_MASK_ARB = 0x9126
```

字段 `WGL_CONTEXT_PROFILE_MASK_ARB`：保存所属类型的状态。

#### `WGL_CONTEXT_CORE_PROFILE_BIT_ARB`（字段）

```cpp
constexpr int WGL_CONTEXT_CORE_PROFILE_BIT_ARB = 0x00000001
```

字段 `WGL_CONTEXT_CORE_PROFILE_BIT_ARB`：保存所属类型的状态。

#### `CreateOpenGLDevice`（方法）

```cpp
inline Ref<IGraphicsDevice> CreateOpenGLDevice(const DeviceCreateOptions& options, String* errorText = nullptr)
```

创建 OpenGL 设备（隐藏窗口 + 3.3 核心上下文）。

- 参数 `options`：创建参数。
- 参数 `errorText`：失败原因。
- 返回：设备；失败返回空。
## ASL/Graphics/Ui/UiControls.h

#### `UiRoot`（类型）

```cpp
class UiRoot final : public UiElement {
```

根元素：持有主题，驱动整棵树的布局。

#### `UiRoot::UiRoot`（方法）

```cpp
explicit UiRoot(const UiTheme& theme = UiTheme()) : theme(theme)
```

构造。

- 参数 `theme`：主题（拷贝一份，生命周期与根一致）。
#### `UiRoot::Theme`（方法）

```cpp
const UiTheme& Theme() const override
```

主题。

- 返回：主题。
#### `UiRoot::MutableTheme`（方法）

```cpp
UiTheme& MutableTheme() noexcept
```

可修改主题（例如切换浅色/深色）。

- 返回：主题引用。
#### `UiRoot::Layout`（方法）

```cpp
void Layout(Float32 width, Float32 height)
```

用给定尺寸重新布局整棵树。

- 参数 `width`：宽。
- 参数 `height`：高。
#### `UiRoot::RenderAll`（方法）

```cpp
void RenderAll(UiDrawContext& context)
```

绘制整棵树。

- 参数 `context`：上下文。
#### `StackPanel`（类型）

```cpp
class StackPanel final : public UiElement {
```

堆叠面板。

#### `StackPanel::StackPanel`（方法）

```cpp
explicit StackPanel(Orientation orientation = Orientation::Vertical) : orientation(orientation)
```

构造。

- 参数 `orientation`：方向。
#### `StackPanel::SetSpacing`（方法）

```cpp
void SetSpacing(Float32 value)
```

设置间距。

- 参数 `value`：像素。
#### `StackPanel::SetPadding`（方法）

```cpp
void SetPadding(const Thickness& value)
```

设置内边距。

- 参数 `value`：厚度。
#### `StackPanel::Direction`（方法）

```cpp
Orientation Direction() const noexcept
```

方向。

- 返回：方向。
#### `GridUnit`（类型）

```cpp
enum class GridUnit : UInt8 {
```

网格尺寸类型。

#### `Pixel`（枚举值）

```cpp
Pixel = 0
```

固定像素。

#### `Auto`（枚举值）

```cpp
Auto
```

自动（取内容）。

#### `Star`（枚举值）

```cpp
Star
```

按权重分配剩余空间。

#### `GridLength`（类型）

```cpp
struct GridLength {
```

网格的行/列定义。

#### `GridLength::Unit`（字段）

```cpp
GridUnit Unit = GridUnit::Star
```

字段 `Unit`：保存所属类型的状态。

#### `GridLength::Value`（字段）

```cpp
Float32 Value = 1.0f
```

字段 `Value`：保存所属类型的状态。

#### `GridLength::Pixels`（方法）

```cpp
static GridLength Pixels(Float32 value)
```

像素长度。

- 参数 `value`：像素。
- 返回：定义。
#### `GridLength::Auto`（方法）

```cpp
static GridLength Auto()
```

自动长度。

- 返回：定义。
#### `GridLength::Star`（方法）

```cpp
static GridLength Star(Float32 weight = 1.0f)
```

星号长度。

- 参数 `weight`：权重。
- 返回：定义。
#### `Grid`（类型）

```cpp
class Grid final : public UiElement {
```

网格面板。

#### `Grid::SetColumns`（方法）

```cpp
void SetColumns(std::vector<GridLength> lengths)
```

设置列定义。

- 参数 `lengths`：列。
#### `Grid::SetRows`（方法）

```cpp
void SetRows(std::vector<GridLength> lengths)
```

设置行定义。

- 参数 `lengths`：行。
#### `Grid::AddChildAt`（方法）

```cpp
UiElement* AddChildAt(std::unique_ptr<UiElement> child, int row, int column)
```

按行列添加子元素。

- 参数 `child`：子元素。
- 参数 `row`：行号。
- 参数 `column`：列号。
- 返回：子元素裸指针。
#### `Border`（类型）

```cpp
class Border final : public UiElement {
```

带边框与圆角的单子元素容器。

#### `Border::SetPadding`（方法）

```cpp
void SetPadding(const Thickness& value)
```

设置内边距。

- 参数 `value`：厚度。
#### `Border::SetBorderThickness`（方法）

```cpp
void SetBorderThickness(Float32 value)
```

设置边框宽度。

- 参数 `value`：像素。
#### `Border::SetBorderBrush`（方法）

```cpp
void SetBorderBrush(const Color& value)
```

设置边框颜色。

- 参数 `value`：颜色。
#### `TextBlock`（类型）

```cpp
class TextBlock final : public UiElement {
```

文本块。

#### `TextBlock::TextBlock`（方法）

```cpp
explicit TextBlock(String text = String()) : text(std::move(text))
```

构造。

- 参数 `text`：文本。
#### `TextBlock::SetText`（方法）

```cpp
void SetText(String value)
```

设置文本。

- 参数 `value`：新文本。
#### `TextBlock::Text`（方法）

```cpp
const String& Text() const noexcept
```

文本。

- 返回：文本。
#### `TextBlock::SetForeground`（方法）

```cpp
void SetForeground(const Color& value)
```

设置前景色。

- 参数 `value`：颜色。
#### `TextBlock::SetFontScale`（方法）

```cpp
void SetFontScale(Int32 value)
```

设置字号倍数。

- 参数 `value`：倍数。
#### `TextBlock::SetWrap`（方法）

```cpp
void SetWrap(bool value)
```

是否自动换行。

- 参数 `value`：true 表示换行。
#### `TextBlock::SetTextAlignment`（方法）

```cpp
void SetTextAlignment(TextAlignment value)
```

设置文本对齐。

- 参数 `value`：对齐。
#### `Button`（类型）

```cpp
class Button final : public UiElement {
```

按钮。

#### `Button::Click`（字段）

```cpp
Event<> Click
```

点击事件。

#### `Button::Button`（方法）

```cpp
explicit Button(String text = String()) : label(std::move(text))
```

构造。

- 参数 `text`：按钮文字。
#### `Button::SetText`（方法）

```cpp
void SetText(String value)
```

设置文字。

- 参数 `value`：文本。
#### `Button::Text`（方法）

```cpp
const String& Text() const noexcept
```

文字。

- 返回：文本。
#### `Button::SetEnabled`（方法）

```cpp
void SetEnabled(bool value)
```

设置启用状态。

- 参数 `value`：false 表示禁用。
#### `Button::IsEnabled`（方法）

```cpp
bool IsEnabled() const noexcept
```

是否启用。

- 返回：启用返回 true。
#### `Button::IsHovered`（方法）

```cpp
bool IsHovered() const noexcept
```

是否处于悬停。

- 返回：悬停返回 true。
#### `Button::OnPointerEnter`（方法）

```cpp
void OnPointerEnter() override
```

函数 `OnPointerEnter`：按参数完成对应操作。

- 返回：操作结果。
#### `Button::OnPointerLeave`（方法）

```cpp
void OnPointerLeave() override
```

函数 `OnPointerLeave`：按参数完成对应操作。

- 返回：操作结果。
#### `Button::OnPointerDown`（方法）

```cpp
void OnPointerDown(const PointerInfo&) override
```

函数 `OnPointerDown`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const PointerInfo&`。
- 返回：操作结果。
#### `Button::OnPointerUp`（方法）

```cpp
void OnPointerUp(const PointerInfo& info) override
```

函数 `OnPointerUp`：按参数完成对应操作。

- 参数 `info`：输入参数 `info`。
- 返回：操作结果。
#### `CheckBox`（类型）

```cpp
class CheckBox final : public UiElement {
```

复选框。

#### `CheckBox::Changed`（字段）

```cpp
Event<bool> Changed
```

选中状态变化（参数为新的 IsChecked）。

#### `CheckBox::CheckBox`（方法）

```cpp
explicit CheckBox(String text = String(), bool isChecked = false) : label(std::move(text)) , isChecked(isChecked)
```

构造。

- 参数 `text`：文字。
- 参数 `isChecked`：初始选中。
#### `CheckBox::IsChecked`（方法）

```cpp
bool IsChecked() const noexcept
```

选中状态。

- 返回：选中返回 true。
#### `CheckBox::SetIsChecked`（方法）

```cpp
void SetIsChecked(bool value)
```

设置选中状态（会触发 Changed）。

- 参数 `value`：状态。
#### `CheckBox::Text`（方法）

```cpp
const String& Text() const noexcept
```

文字。

- 返回：文本。
#### `CheckBox::OnPointerEnter`（方法）

```cpp
void OnPointerEnter() override
```

函数 `OnPointerEnter`：按参数完成对应操作。

- 返回：操作结果。
#### `CheckBox::OnPointerLeave`（方法）

```cpp
void OnPointerLeave() override
```

函数 `OnPointerLeave`：按参数完成对应操作。

- 返回：操作结果。
#### `CheckBox::OnPointerUp`（方法）

```cpp
void OnPointerUp(const PointerInfo& info) override
```

函数 `OnPointerUp`：按参数完成对应操作。

- 参数 `info`：输入参数 `info`。
- 返回：操作结果。
#### `TextBox`（类型）

```cpp
class TextBox final : public UiElement {
```

单行文本框。

#### `TextBox::TextChanged`（字段）

```cpp
Event<const String&> TextChanged
```

文本变化。

#### `TextBox::TextBox`（方法）

```cpp
explicit TextBox(String text = String()) : text(std::move(text))
```

构造。

- 参数 `text`：初始文本。
#### `TextBox::Text`（方法）

```cpp
const String& Text() const noexcept
```

文本。

- 返回：文本。
#### `TextBox::SetText`（方法）

```cpp
void SetText(String value)
```

设置文本。

- 参数 `value`：新文本。
#### `TextBox::SetPlaceholder`（方法）

```cpp
void SetPlaceholder(String value)
```

占位提示。

- 参数 `value`：提示文本。
#### `TextBox::SetFocused`（方法）

```cpp
void SetFocused(bool value)
```

获得/失去焦点。

- 参数 `value`：是否聚焦。
#### `TextBox::IsFocused`（方法）

```cpp
bool IsFocused() const noexcept
```

是否聚焦。

- 返回：聚焦返回 true。
#### `TextBox::Focusable`（方法）

```cpp
bool Focusable() const noexcept override
```

文本框总是可聚焦。

- 返回：true。
#### `TextBox::OnPointerEnter`（方法）

```cpp
void OnPointerEnter() override
```

函数 `OnPointerEnter`：按参数完成对应操作。

- 返回：操作结果。
#### `TextBox::OnPointerLeave`（方法）

```cpp
void OnPointerLeave() override
```

函数 `OnPointerLeave`：按参数完成对应操作。

- 返回：操作结果。
#### `TextBox::OnTextInput`（方法）

```cpp
void OnTextInput(char character) override
```

函数 `OnTextInput`：按参数完成对应操作。

- 参数 `character`：输入参数 `character`。
- 返回：操作结果。
#### `TextBox::OnKeyDown`（方法）

```cpp
void OnKeyDown(Int32 virtualKey, bool shift) override
```

函数 `OnKeyDown`：按参数完成对应操作。

- 参数 `virtualKey`：输入参数 `virtualKey`。
- 参数 `shift`：输入参数 `shift`。
- 返回：操作结果。
#### `Slider`（类型）

```cpp
class Slider final : public UiElement {
```

数值滑块。

#### `Slider::ValueChanged`（字段）

```cpp
Event<Float32> ValueChanged
```

值变化。

#### `Slider::Slider`（方法）

```cpp
Slider(Float32 minimum = 0.0f, Float32 maximum = 1.0f, Float32 value = 0.0f) : minimum(minimum) , maximum(maximum) , value(value)
```

构造。

- 参数 `minimum`：最小值。
- 参数 `maximum`：最大值。
- 参数 `value`：初始值。
#### `Slider::Value`（方法）

```cpp
Float32 Value() const noexcept
```

当前值。

- 返回：值。
#### `Slider::SetValue`（方法）

```cpp
void SetValue(Float32 next)
```

设置值（会触发 ValueChanged）。

- 参数 `next`：新值。
#### `Slider::OnPointerDown`（方法）

```cpp
void OnPointerDown(const PointerInfo& info) override
```

函数 `OnPointerDown`：按参数完成对应操作。

- 参数 `info`：输入参数 `info`。
- 返回：操作结果。
#### `Slider::OnPointerMove`（方法）

```cpp
void OnPointerMove(const PointerInfo& info) override
```

函数 `OnPointerMove`：按参数完成对应操作。

- 参数 `info`：输入参数 `info`。
- 返回：操作结果。
#### `Slider::OnPointerUp`（方法）

```cpp
void OnPointerUp(const PointerInfo&) override
```

函数 `OnPointerUp`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const PointerInfo&`。
- 返回：操作结果。
#### `Slider::OnPointerEnter`（方法）

```cpp
void OnPointerEnter() override
```

函数 `OnPointerEnter`：按参数完成对应操作。

- 返回：操作结果。
#### `Slider::OnPointerLeave`（方法）

```cpp
void OnPointerLeave() override
```

函数 `OnPointerLeave`：按参数完成对应操作。

- 返回：操作结果。
#### `ProgressBar`（类型）

```cpp
class ProgressBar final : public UiElement {
```

进度条。

#### `ProgressBar::ProgressBar`（方法）

```cpp
explicit ProgressBar(Float32 value = 0.0f) : value(value)
```

构造。

- 参数 `value`：进度 0..1。
#### `ProgressBar::SetValue`（方法）

```cpp
void SetValue(Float32 next)
```

设置进度。

- 参数 `next`：0..1。
#### `ProgressBar::Value`（方法）

```cpp
Float32 Value() const noexcept
```

当前进度。

- 返回：0..1。
#### `ScrollViewer`（类型）

```cpp
class ScrollViewer final : public UiElement {
```

滚动容器（裁剪 + 滚轮）。

#### `ScrollViewer::SetContent`（方法）

```cpp
void SetContent(std::unique_ptr<UiElement> child)
```

设置内容。

- 参数 `child`：单子元素。
#### `ScrollViewer::VerticalOffset`（方法）

```cpp
Float32 VerticalOffset() const noexcept
```

滚动偏移。

- 返回：Y 偏移。
#### `ScrollViewer::OnPointerWheel`（方法）

```cpp
void OnPointerWheel(Float32 delta) override
```

函数 `OnPointerWheel`：按参数完成对应操作。

- 参数 `delta`：输入参数 `delta`。
- 返回：操作结果。
#### `TabControl`（类型）

```cpp
class TabControl final : public UiElement {
```

分页容器：顶部标签条 + 内容区，同一时刻只显示一页。

- 说明：非当前页的内容被置为 `Visibility::Collapsed`：既不参与绘制， 也不参与命中测试——否则点击会穿透到看不见的页面上，这是自研 UI 里 最常见的一类"幽灵点击"。布局上只测量当前页，符合 WPF TabControl 的行为。
#### `TabControl::AddTab`（方法）

```cpp
UiElement* AddTab(const String& header, std::unique_ptr<UiElement> content)
```

新增一页。

- 参数 `header`：标签文字。
- 参数 `content`：内容（所有权转移）。
- 返回：内容元素指针（借用）。
#### `TabControl::TabCount`（方法）

```cpp
SizeType TabCount() const noexcept
```

页数。

- 返回：页数。
#### `TabControl::Header`（方法）

```cpp
const String& Header(SizeType index) const noexcept
```

标签文字。

- 参数 `index`：序号。
- 返回：文字；越界返回空。
#### `TabControl::SelectedIndex`（方法）

```cpp
SizeType SelectedIndex() const noexcept
```

当前页序号。

- 返回：序号（无页时返回 InvalidIndex）。
#### `TabControl::Select`（方法）

```cpp
void Select(SizeType index)
```

切换当前页。

- 参数 `index`：序号（越界忽略）。
#### `TabControl::HeaderHeight`（方法）

```cpp
Float32 HeaderHeight() const noexcept
```

标签条高度（像素）。

- 返回：高度。
#### `StretchMode`（类型）

```cpp
enum class StretchMode : UInt8 {
```

图片缩放模式。

#### `None`（枚举值）

```cpp
None = 0
```

按纹理原始像素尺寸绘制（左上对齐，超出部分裁掉）。

#### `Fill`（枚举值）

```cpp
Fill
```

铺满整个矩形（不保持宽高比）。

#### `Uniform`（枚举值）

```cpp
Uniform
```

等比缩放到矩形内（留空白）。

#### `UniformToFill`（枚举值）

```cpp
UniformToFill
```

等比缩放到覆盖矩形（超出部分裁掉）。

#### `Image`（类型）

```cpp
class Image final : public UiElement {
```

图片控件。

- 说明：纹理是**借用**指针（不持有引用）：典型用法是宿主持有 `Ref<ITexture>`，控件只引用它。这样同一张纹理可以同时被多个 Image 使用，也不会出现"控件与纹理互相引用"的所有权歧义。 纹理可以通过 `Graphics/TextureLoader.h` 从 PNG 上传。
#### `Image::Image`（方法）

```cpp
explicit Image(ITexture* source = nullptr) noexcept : source(source)
```

构造。

- 参数 `source`：纹理（可为空，稍后 SetSource）。
#### `Image::SetSource`（方法）

```cpp
void SetSource(ITexture* value) noexcept
```

设置纹理。

- 参数 `value`：纹理（借用）。
#### `Image::Source`（方法）

```cpp
ITexture* Source() const noexcept
```

当前纹理。

- 返回：纹理（可能为空）。
#### `Image::SetStretch`（方法）

```cpp
void SetStretch(StretchMode value) noexcept
```

设置缩放模式。

- 参数 `value`：模式。
#### `Image::Stretch`（方法）

```cpp
StretchMode Stretch() const noexcept
```

当前缩放模式。

- 返回：模式。
#### `Image::SetTint`（方法）

```cpp
void SetTint(const Color& value) noexcept
```

设置着色（与纹理相乘）。

- 参数 `value`：颜色。
#### `Image::Tint`（方法）

```cpp
const Color& Tint() const noexcept
```

当前着色。

- 返回：颜色。
## ASL/Graphics/Ui/UiElement.h

#### `SizeF`（类型）

```cpp
struct SizeF {
```

二维尺寸。

#### `SizeF::Width`（字段）

```cpp
Float32 Width = 0.0f
```

字段 `Width`：保存所属类型的状态。

#### `SizeF::Height`（字段）

```cpp
Float32 Height = 0.0f
```

字段 `Height`：保存所属类型的状态。

#### `SizeF::SizeF`（方法）

```cpp
constexpr SizeF() noexcept
```

构造 `SizeF`：按参数初始化实例。

#### `SizeF::SizeF`（方法）

```cpp
constexpr SizeF(Float32 width, Float32 height) noexcept : Width(width) , Height(height)
```

构造 `SizeF`：按参数初始化实例。

- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
#### `Thickness`（类型）

```cpp
struct Thickness {
```

四边厚度（外边距 / 内边距 / 边框宽度）。

#### `Thickness::Left`（字段）

```cpp
Float32 Left = 0.0f
```

字段 `Left`：保存所属类型的状态。

#### `Thickness::Top`（字段）

```cpp
Float32 Top = 0.0f
```

字段 `Top`：保存所属类型的状态。

#### `Thickness::Right`（字段）

```cpp
Float32 Right = 0.0f
```

字段 `Right`：保存所属类型的状态。

#### `Thickness::Bottom`（字段）

```cpp
Float32 Bottom = 0.0f
```

字段 `Bottom`：保存所属类型的状态。

#### `Thickness::Thickness`（方法）

```cpp
constexpr Thickness() noexcept
```

构造 `Thickness`：按参数初始化实例。

#### `Thickness::Thickness`（方法）

```cpp
constexpr explicit Thickness(Float32 uniform) noexcept : Left(uniform), Top(uniform), Right(uniform), Bottom(uniform)
```

构造 `Thickness`：按参数初始化实例。

- 参数 `uniform`：输入参数 `uniform`。
#### `Thickness::Thickness`（方法）

```cpp
constexpr Thickness(Float32 horizontal, Float32 vertical) noexcept : Left(horizontal), Top(vertical), Right(horizontal), Bottom(vertical)
```

构造 `Thickness`：按参数初始化实例。

- 参数 `horizontal`：输入参数 `horizontal`。
- 参数 `vertical`：输入参数 `vertical`。
#### `Thickness::Thickness`（方法）

```cpp
constexpr Thickness(Float32 left, Float32 top, Float32 right, Float32 bottom) noexcept : Left(left), Top(top), Right(right), Bottom(bottom)
```

构造 `Thickness`：按参数初始化实例。

- 参数 `left`：输入参数 `left`。
- 参数 `top`：输入参数 `top`。
- 参数 `right`：输入参数 `right`。
- 参数 `bottom`：输入参数 `bottom`。
#### `Thickness::Horizontal`（方法）

```cpp
constexpr Float32 Horizontal() const noexcept
```

水平总量。

- 返回：左右之和。
#### `Thickness::Vertical`（方法）

```cpp
constexpr Float32 Vertical() const noexcept
```

垂直总量。

- 返回：上下之和。
#### `HorizontalAlignment`（类型）

```cpp
enum class HorizontalAlignment : UInt8 {
```

水平对齐。

#### `Left`（枚举值）

```cpp
Left = 0
```

枚举值 `Left`。

#### `Center`（枚举值）

```cpp
Center
```

枚举值 `Center`。

#### `Right`（枚举值）

```cpp
Right
```

枚举值 `Right`。

#### `Stretch`（枚举值）

```cpp
Stretch
```

枚举值 `Stretch`。

#### `VerticalAlignment`（类型）

```cpp
enum class VerticalAlignment : UInt8 {
```

垂直对齐。

#### `Top`（枚举值）

```cpp
Top = 0
```

枚举值 `Top`。

#### `Center`（枚举值）

```cpp
Center
```

枚举值 `Center`。

#### `Bottom`（枚举值）

```cpp
Bottom
```

枚举值 `Bottom`。

#### `Stretch`（枚举值）

```cpp
Stretch
```

枚举值 `Stretch`。

#### `Visibility`（类型）

```cpp
enum class Visibility : UInt8 {
```

可见性。

#### `Visible`（枚举值）

```cpp
Visible = 0
```

参与布局并绘制。

#### `Hidden`（枚举值）

```cpp
Hidden
```

参与布局但不绘制、不响应输入。

#### `Collapsed`（枚举值）

```cpp
Collapsed
```

不参与布局（宽高视为 0）。

#### `TextAlignment`（类型）

```cpp
enum class TextAlignment : UInt8 {
```

文本对齐（水平）。

#### `Left`（枚举值）

```cpp
Left = 0
```

枚举值 `Left`。

#### `Center`（枚举值）

```cpp
Center
```

枚举值 `Center`。

#### `Right`（枚举值）

```cpp
Right
```

枚举值 `Right`。

#### `Orientation`（类型）

```cpp
enum class Orientation : UInt8 {
```

方向。

#### `Horizontal`（枚举值）

```cpp
Horizontal = 0
```

枚举值 `Horizontal`。

#### `Vertical`（枚举值）

```cpp
Vertical
```

枚举值 `Vertical`。

#### `Event`（类型）

```cpp
class Event {
```

轻量多播事件。与 `ASL::Core::Delegate` 的分工： Delegate 用于库与宿主之间的强类型回调契约（可取返回值、可判空）； 这里只是 UI 元素自己的通知列表，语义就是"订阅 + 触发"，不需要返回值和反射。

- 类型参数 `Args`：参数类型。
#### `Event::Handler`（别名）

```cpp
using Handler = std::function<void(Args...)>
```

处理函数类型。

#### `Event::Add`（方法）

```cpp
void Add(Handler handler)
```

订阅。

- 参数 `handler`：处理函数。
#### `Event::operator`（方法）

```cpp
void operator+=(Handler handler)
```

订阅（运算符形式，便于 `button.Click += ...`）。

- 参数 `handler`：处理函数。
#### `Event::Raise`（方法）

```cpp
void Raise(Args... args) const
```

触发。

- 参数 `args`：参数。
#### `Event::HasHandlers`（方法）

```cpp
bool HasHandlers() const noexcept
```

是否有订阅者。

- 返回：有返回 true。
#### `Event::Clear`（方法）

```cpp
void Clear()
```

清空订阅。

#### `UiTheme`（类型）

```cpp
struct UiTheme {
```

默认主题（深色，接近 Fluent / WPF 的深色资源字典）。

#### `UiTheme::FromArgb`（方法）

```cpp
Color WindowBackground = Color::FromArgb(0xFF1E1E22)
```

窗口背景。

#### `UiTheme::FromArgb`（方法）

```cpp
Color PanelBackground = Color::FromArgb(0xFF26262C)
```

面板背景。

#### `UiTheme::FromArgb`（方法）

```cpp
Color ControlBackground = Color::FromArgb(0xFF32323A)
```

控件背景。

#### `UiTheme::FromArgb`（方法）

```cpp
Color ControlHover = Color::FromArgb(0xFF3E3E48)
```

控件悬停背景。

#### `UiTheme::FromArgb`（方法）

```cpp
Color ControlPressed = Color::FromArgb(0xFF4A4A56)
```

控件按下背景。

#### `UiTheme::FromArgb`（方法）

```cpp
Color ControlDisabled = Color::FromArgb(0xFF2A2A30)
```

控件禁用背景。

#### `UiTheme::FromArgb`（方法）

```cpp
Color Accent = Color::FromArgb(0xFF4C8DFF)
```

主色（强调/选中）。

#### `UiTheme::FromArgb`（方法）

```cpp
Color AccentHover = Color::FromArgb(0xFF6BA1FF)
```

主色（悬停）。

#### `UiTheme::FromArgb`（方法）

```cpp
Color Foreground = Color::FromArgb(0xFFE8E8EE)
```

正文颜色。

#### `UiTheme::FromArgb`（方法）

```cpp
Color ForegroundMuted = Color::FromArgb(0xFF9A9AA6)
```

次要文本。

#### `UiTheme::FromArgb`（方法）

```cpp
Color Border = Color::FromArgb(0xFF3C3C46)
```

边框颜色。

#### `UiTheme::FromArgb`（方法）

```cpp
Color FocusBorder = Color::FromArgb(0xFF4C8DFF)
```

焦点边框颜色。

#### `UiTheme::CornerRadius`（字段）

```cpp
Float32 CornerRadius = 4.0f
```

控件圆角半径（像素）。

#### `UiTheme::PanelCornerRadius`（字段）

```cpp
Float32 PanelCornerRadius = 6.0f
```

面板圆角半径。

#### `UiTheme::FontScale`（字段）

```cpp
Int32 FontScale = 2
```

默认字号（点阵缩放倍数，1 = 5x7 原始大小）。

#### `UiTheme::ControlHeight`（字段）

```cpp
Float32 ControlHeight = 28.0f
```

控件最小高度。

#### `UiTheme::FromArgb`（方法）

```cpp
Color Caret = Color::FromArgb(0xFFE8E8EE)
```

默认字体颜色使用 Foreground。

#### `UiTheme::FromArgb`（方法）

```cpp
Color Selection = Color::FromArgb(0x804C8DFF)
```

选中高亮。

#### `UiFont`（类型）

```cpp
class UiFont {
```

内嵌点阵字体的度量与字形图集。

- 说明：图集布局：16 列 × 6 行，每格 8×8 像素，总尺寸 128×48。 字形画在格内 (1,1) 起的 5×7 区域，四周留 1 像素透明边， 这样线性过滤时不会把相邻字形渗进来。 最后一个格子的右下角有一个 4×4 纯白块，供"纯色矩形"复用同一张纹理。
#### `UiFont::AtlasColumns`（字段）

```cpp
static constexpr int AtlasColumns = 16
```

图集列数。

#### `UiFont::AtlasRows`（字段）

```cpp
static constexpr int AtlasRows = 6
```

图集行数。

#### `UiFont::CellSize`（字段）

```cpp
static constexpr int CellSize = 8
```

格尺寸。

#### `UiFont::AtlasWidth`（字段）

```cpp
static constexpr int AtlasWidth = AtlasColumns * CellSize; // 128
```

图集宽。

#### `UiFont::AtlasHeight`（字段）

```cpp
static constexpr int AtlasHeight = AtlasRows * CellSize; // 48
```

图集高。

#### `UiFont::GlyphWidth`（字段）

```cpp
static constexpr int GlyphWidth = Detail::FontGlyphWidth
```

字形宽度。

#### `UiFont::GlyphHeight`（字段）

```cpp
static constexpr int GlyphHeight = Detail::FontGlyphHeight
```

字形高度。

#### `UiFont::Advance`（字段）

```cpp
static constexpr int Advance = Detail::FontAdvance
```

字符步进。

#### `UiFont::LineHeight`（字段）

```cpp
static constexpr int LineHeight = Detail::FontLineHeight
```

行高。

#### `UiFont::MeasureWidth`（方法）

```cpp
static Float32 MeasureWidth(const StringView& text, Int32 scale = 1) noexcept
```

测量单行文本宽度。

- 参数 `text`：UTF-8 文本（只处理 ASCII 可见字符）。
- 参数 `scale`：缩放倍数（≥1）。
- 返回：像素宽度。
#### `UiFont::MeasureHeight`（方法）

```cpp
static Float32 MeasureHeight(Int32 scale = 1) noexcept
```

测量行高。

- 参数 `scale`：缩放倍数。
- 返回：像素高度。
#### `UiFont::GlyphUv`（方法）

```cpp
static void GlyphUv(char character, Float32& u0, Float32& v0, Float32& u1, Float32& v1) noexcept
```

取字形的 UV 范围（左上/右下）。

- 参数 `character`：字符。
- 参数 `u0`：输出：左 UV。
- 参数 `v0`：输出：上 UV。
- 参数 `u1`：输出：右 UV。
- 参数 `v1`：输出：下 UV。
#### `UiFont::WhiteUv`（方法）

```cpp
static void WhiteUv(Float32& u, Float32& v) noexcept
```

纯白块中心的 UV（供实心矩形采样）。

- 参数 `u`：输出：U。
- 参数 `v`：输出：V。
#### `UiFont::BuildAtlas`（方法）

```cpp
static std::vector<UInt8> BuildAtlas()
```

生成 RGBA8 图集像素（白色前景 + alpha 覆盖）。

- 返回：AtlasWidth*AtlasHeight*4 字节。
#### `UiVertex`（类型）

```cpp
struct UiVertex {
```

UI 顶点。与 UiRenderer 的输入布局严格对应（56 字节）。

#### `UiVertex::X`（字段）

```cpp
Float32 X = 0.0f
```

字段 `X`：保存所属类型的状态。

#### `UiVertex::Y`（字段）

```cpp
Float32 Y = 0.0f
```

字段 `Y`：保存所属类型的状态。

#### `UiVertex::U`（字段）

```cpp
Float32 U = 0.0f
```

字段 `U`：保存所属类型的状态。

#### `UiVertex::V`（字段）

```cpp
Float32 V = 0.0f
```

字段 `V`：保存所属类型的状态。

#### `UiVertex::R`（字段）

```cpp
Float32 R = 1.0f
```

字段 `R`：保存所属类型的状态。

#### `UiVertex::G`（字段）

```cpp
Float32 G = 1.0f
```

字段 `G`：保存所属类型的状态。

#### `UiVertex::B`（字段）

```cpp
Float32 B = 1.0f
```

字段 `B`：保存所属类型的状态。

#### `UiVertex::A`（字段）

```cpp
Float32 A = 1.0f
```

字段 `A`：保存所属类型的状态。

#### `UiVertex::LocalX`（字段）

```cpp
Float32 LocalX = 0.0f
```

相对元素中心的局部坐标（半径场计算用）。

#### `UiVertex::LocalY`（字段）

```cpp
Float32 LocalY = 0.0f
```

字段 `LocalY`：保存所属类型的状态。

#### `UiVertex::HalfWidth`（字段）

```cpp
Float32 HalfWidth = 0.0f
```

半宽/半高。

#### `UiVertex::HalfHeight`（字段）

```cpp
Float32 HalfHeight = 0.0f
```

字段 `HalfHeight`：保存所属类型的状态。

#### `UiVertex::Radius`（字段）

```cpp
Float32 Radius = 0.0f
```

圆角半径。

#### `UiVertex::Mode`（字段）

```cpp
Float32 Mode = 0.0f
```

0 = 纹理字形；1 = 圆角矩形 SDF。

#### `UiDrawCommand`（类型）

```cpp
struct UiDrawCommand {
```

一次绘制批次（同一裁剪矩形内的一段顶点）。

#### `UiDrawCommand::Clip`（字段）

```cpp
RectI Clip
```

字段 `Clip`：保存所属类型的状态。

#### `UiDrawCommand::First`（字段）

```cpp
UInt32 First
```

字段 `First`：保存所属类型的状态。

#### `UiDrawCommand::Count`（字段）

```cpp
UInt32 Count
```

字段 `Count`：保存所属类型的状态。

#### `UiDrawCommand::Texture`（字段）

```cpp
const void* Texture = nullptr
```

本批次采样的纹理（`ITexture*`，不持有引用）。

- 说明：为空表示用字形图集（默认）。纹理与裁剪一样是批次切分条件： 同一批次内只能绑定一张纹理，所以换图必须断批。
#### `UiDrawContext`（类型）

```cpp
class UiDrawContext {
```

绘制上下文：把元素树展开成顶点序列。 裁剪变化会切断批次，因为每个批次只能有一个 scissor。

#### `UiDrawContext::UiDrawContext`（方法）

```cpp
UiDrawContext(Float32 width, Float32 height, const UiTheme& theme) : theme(theme) , currentClip(0.0f, 0.0f, width, height)
```

用目标尺寸构造（提供默认裁剪）。

- 参数 `width`：目标宽。
- 参数 `height`：目标高。
- 参数 `theme`：主题（决定字形图集与默认色）。
#### `UiDrawContext::Theme`（方法）

```cpp
const UiTheme& Theme() const noexcept
```

当前主题。

- 返回：主题。
#### `UiDrawContext::PushClip`（方法）

```cpp
void PushClip(const RectF& rect)
```

压入裁剪矩形（与当前取交集）。

- 参数 `rect`：新裁剪矩形。
#### `UiDrawContext::PopClip`（方法）

```cpp
void PopClip()
```

弹出裁剪矩形。

#### `UiDrawContext::Clip`（方法）

```cpp
const RectF& Clip() const noexcept
```

当前裁剪矩形。

- 返回：矩形。
#### `UiDrawContext::FillRoundedRect`（方法）

```cpp
void FillRoundedRect(const RectF& rect, const Color& color, Float32 radius = 0.0f)
```

填充圆角矩形（圆角由像素着色器用 SDF 计算，带 1 像素抗锯齿）。

- 参数 `rect`：目标矩形。
- 参数 `color`：颜色。
- 参数 `radius`：圆角半径（0 = 直角）。
#### `UiDrawContext::FillRect`（方法）

```cpp
void FillRect(const RectF& rect, const Color& color)
```

填充直角矩形。

- 参数 `rect`：矩形。
- 参数 `color`：颜色。
#### `UiDrawContext::DrawQuad`（方法）

```cpp
void DrawQuad(const Float32* x, const Float32* y, const Float32* u, const Float32* v, const Color& color)
```

绘制一个任意四边形（采样当前纹理的指定 UV 区间）。

- 参数 `x`：四点的 X 坐标（4 个）。
- 参数 `y`：四点的 Y 坐标（4 个）。
- 参数 `u`：四点的 U 坐标（4 个）。
- 参数 `v`：四点的 V 坐标（4 个）。
- 参数 `color`：顶点色。
- 说明：供 GUI 兼容层使用：旋转线段、椭圆扇形、外部字体字形都需要自定义 顶点位置和 UV，而现成的 DrawImage 只能画轴对齐的整张纹理。 四个点按左上 / 右上 / 右下 / 左下顺序给出（可以旋转）。
#### `UiDrawContext::SetTexture`（方法）

```cpp
void SetTexture(const void* texture) noexcept
```

切换当前批次采样的纹理（空表示回到字形图集）。

- 参数 `texture`：ITexture 指针（不增引用）；nullptr 回到图集。
- 说明：纹理是批次切分条件之一：与当前不同就立即断批，保证每个批次内部 只依赖一张纹理。多次绘制同一张图时只有第一次会断批。
#### `UiDrawContext::DrawImage`（方法）

```cpp
void DrawImage(const RectF& rect, const void* texture, const Color& tint = Colors::White)
```

绘制一张纹理（图片）。

- 参数 `rect`：目标矩形（铺满，不保持宽高比）。
- 参数 `texture`：纹理（ITexture 指针，不增引用）。
- 参数 `tint`：着色（与纹理颜色相乘；白色表示原样）。
#### `UiDrawContext::DrawText`（方法）

```cpp
void DrawText(const StringView& text, Float32 x, Float32 y, Int32 scale, const Color& color)
```

绘制文本（左上角对齐）。位置会吸附到整数像素，保证点阵字形清晰。

- 参数 `text`：文本。
- 参数 `x`：左上角 X。
- 参数 `y`：左上角 Y。
- 参数 `scale`：缩放倍数。
- 参数 `color`：颜色。
#### `UiDrawContext::DrawTextInRect`（方法）

```cpp
void DrawTextInRect(const StringView& text, const RectF& rect, Int32 scale, const Color& color, TextAlignment alignment = TextAlignment::Left)
```

绘制文本（垂直/水平居中的便捷重载）。

- 参数 `text`：文本。
- 参数 `rect`：可用矩形。
- 参数 `scale`：缩放倍数。
- 参数 `color`：颜色。
- 参数 `alignment`：水平对齐。
#### `UiDrawContext::Vertices`（方法）

```cpp
const std::vector<UiVertex>& Vertices() const noexcept
```

顶点缓冲。

- 返回：顶点。
#### `UiDrawContext::Indices`（方法）

```cpp
const std::vector<UInt32>& Indices() const noexcept
```

索引缓冲。

- 返回：索引。
#### `UiDrawContext::Commands`（方法）

```cpp
const std::vector<UiDrawCommand>& Commands() const noexcept
```

绘制批次。

- 返回：批次。
#### `UiDrawContext::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有任何内容。

- 返回：空返回 true。
#### `UiDrawContext::Finish`（方法）

```cpp
void Finish()
```

结束录制（把最后一个批次收口）。

#### `X`（字段）

```cpp
Float32 X = 0.0f
```

字段 `X`：保存所属类型的状态。

#### `Y`（字段）

```cpp
Float32 Y = 0.0f
```

字段 `Y`：保存所属类型的状态。

#### `Button`（字段）

```cpp
UInt8 Button
```

0 = 左键，1 = 右键，2 = 中键。

#### `UiElement`（类型）

```cpp
class UiElement {
```

元素基类：布局属性、两趟布局、绘制与输入入口。

#### `UiElement::UiElement`（方法）

```cpp
UiElement()
```

构造 `UiElement`：按参数初始化实例。

#### `UiElement::~UiElement`（方法）

```cpp
virtual ~UiElement()
```

函数 `~UiElement`：按参数完成对应操作。

- 返回：操作结果。
#### `UiElement::UiElement`（方法）

```cpp
UiElement(const UiElement&)
```

构造 `UiElement`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const UiElement&`。
#### `UiElement::operator`（方法）

```cpp
UiElement& operator=(const UiElement&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const UiElement&`。
- 返回：操作结果。
#### `UiElement::SetWidth`（方法）

```cpp
void SetWidth(Float32 value)
```

设置固定宽度（NaN 表示自动）。

- 参数 `value`：像素。
#### `UiElement::SetHeight`（方法）

```cpp
void SetHeight(Float32 value)
```

设置固定高度（NaN 表示自动）。

- 参数 `value`：像素。
#### `UiElement::SetMinWidth`（方法）

```cpp
void SetMinWidth(Float32 value)
```

最小宽度。

- 参数 `value`：像素。
#### `UiElement::SetMinHeight`（方法）

```cpp
void SetMinHeight(Float32 value)
```

最小高度。

- 参数 `value`：像素。
#### `UiElement::SetMaxWidth`（方法）

```cpp
void SetMaxWidth(Float32 value)
```

最大宽度。

- 参数 `value`：像素。
#### `UiElement::SetMaxHeight`（方法）

```cpp
void SetMaxHeight(Float32 value)
```

最大高度。

- 参数 `value`：像素。
#### `UiElement::SetMargin`（方法）

```cpp
void SetMargin(const Thickness& value)
```

外边距。

- 参数 `value`：厚度。
#### `UiElement::SetHorizontalAlignment`（方法）

```cpp
void SetHorizontalAlignment(HorizontalAlignment value)
```

水平对齐。

- 参数 `value`：对齐方式。
#### `UiElement::SetVerticalAlignment`（方法）

```cpp
void SetVerticalAlignment(VerticalAlignment value)
```

垂直对齐。

- 参数 `value`：对齐方式。
#### `UiElement::GetVisibility`（方法）

```cpp
Visibility GetVisibility() const noexcept
```

可见性。

- 参数 `value`：可见性。
- 返回：可见性。
#### `UiElement::SetVisibility`（方法）

```cpp
void SetVisibility(Visibility value)
```

函数 `SetVisibility`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `UiElement::SetOpacity`（方法）

```cpp
void SetOpacity(Float32 value)
```

整体不透明度。

- 参数 `value`：0..1。
#### `UiElement::SetBackground`（方法）

```cpp
void SetBackground(const Color& value)
```

背景色。

- 参数 `value`：颜色。
#### `UiElement::SetCornerRadius`（方法）

```cpp
void SetCornerRadius(Float32 value)
```

背景圆角。

- 参数 `value`：半径。
#### `UiElement::SetIsHitTestVisible`（方法）

```cpp
void SetIsHitTestVisible(bool value) noexcept
```

是否参与命中测试（顶层容器可关掉以避免拦截）。

- 参数 `value`：true 表示可交互。
#### `UiElement::Width`（方法）

```cpp
Float32 Width() const noexcept
```

固定宽度（NaN = 自动）。

#### `UiElement::Height`（方法）

```cpp
Float32 Height() const noexcept
```

固定高度（NaN = 自动）。

#### `UiElement::Margin`（方法）

```cpp
const Thickness& Margin() const noexcept
```

外边距。

#### `UiElement::Background`（方法）

```cpp
const Color& Background() const noexcept
```

背景色。

#### `UiElement::Visible`（方法）

```cpp
Visibility Visible() const noexcept
```

可见性。

#### `UiElement::Opacity`（方法）

```cpp
Float32 Opacity() const noexcept
```

不透明度。

#### `UiElement::Theme`（方法）

```cpp
virtual const UiTheme& Theme() const
```

主题（由宿主注入，未注入时用默认实例）。

#### `UiElement::SetThemeOverride`（方法）

```cpp
void SetThemeOverride(const UiTheme* value) noexcept
```

设置主题覆盖（只有根元素需要调用，子元素沿父链查找）。

- 参数 `value`：主题指针；生命周期由调用方保证。
#### `UiElement::Parent`（方法）

```cpp
UiElement* Parent() const noexcept
```

父元素。

- 返回：父指针，根为 nullptr。
#### `UiElement::Children`（方法）

```cpp
const std::vector<std::unique_ptr<UiElement>>& Children() const noexcept
```

子元素列表。

- 返回：只读子元素。
#### `UiElement::AddChild`（方法）

```cpp
UiElement* AddChild(std::unique_ptr<UiElement> child)
```

添加子元素（转移所有权）。

- 参数 `child`：子元素。
- 返回：子元素的裸指针（所有权仍在树内）。
#### `UiElement::TakeChildren`（方法）

```cpp
std::vector<std::unique_ptr<UiElement>> TakeChildren()
```

交出全部子元素（所有权转移，常用于把脚本构建的树挂到窗口）。

- 返回：子元素列表。
#### `UiElement::ClearChildren`（方法）

```cpp
void ClearChildren()
```

移除全部子元素。

#### `UiElement::DesiredSize`（方法）

```cpp
SizeF DesiredSize() const noexcept
```

期望尺寸（含外边距）。

- 返回：尺寸。
#### `UiElement::Bounds`（方法）

```cpp
const RectF& Bounds() const noexcept
```

最终布局矩形（绝对坐标，不含外边距）。

- 返回：矩形。
#### `UiElement::Measure`（方法）

```cpp
void Measure(const SizeF& available)
```

第一趟：测量。

- 参数 `available`：可用尺寸（不含本元素的 margin）。
#### `UiElement::Arrange`（方法）

```cpp
void Arrange(const RectF& finalRect)
```

第二趟：排布（绝对坐标）。

- 参数 `finalRect`：父给出的绝对矩形（含外边距）。
#### `UiElement::Render`（方法）

```cpp
void Render(UiDrawContext& context)
```

绘制自身与子树。

- 参数 `context`：绘制上下文。
#### `UiElement::HitTest`（方法）

```cpp
virtual bool HitTest(Float32 x, Float32 y) const
```

该点是否落在元素内（考虑可见性）。

- 参数 `x`：X。
- 参数 `y`：Y。
- 返回：命中返回 true。
#### `UiElement::HitTestTree`（方法）

```cpp
virtual UiElement* HitTestTree(Float32 x, Float32 y)
```

在子树里找最深命中元素（后加的子元素优先，符合视觉叠放顺序）。

- 参数 `x`：X。
- 参数 `y`：Y。
- 返回：命中的元素；无命中返回 nullptr。
#### `UiElement::OnPointerEnter`（方法）

```cpp
virtual void OnPointerEnter()
```

鼠标进入。

#### `UiElement::OnPointerLeave`（方法）

```cpp
virtual void OnPointerLeave()
```

鼠标离开。

#### `UiElement::OnPointerDown`（方法）

```cpp
virtual void OnPointerDown(const PointerInfo&)
```

鼠标按下。

- 参数 `info`：位置。
#### `UiElement::OnPointerUp`（方法）

```cpp
virtual void OnPointerUp(const PointerInfo&)
```

鼠标抬起。

- 参数 `info`：位置。
#### `UiElement::OnPointerMove`（方法）

```cpp
virtual void OnPointerMove(const PointerInfo&)
```

鼠标移动（仅在按下并捕获时有意义）。

- 参数 `info`：位置。
#### `UiElement::OnPointerWheel`（方法）

```cpp
virtual void OnPointerWheel(Float32)
```

滚轮。

- 参数 `delta`：滚动量（向上为正）。
#### `UiElement::OnTextInput`（方法）

```cpp
virtual void OnTextInput(char)
```

字符输入。

- 参数 `character`：ASCII 字符。
#### `UiElement::OnKeyDown`（方法）

```cpp
virtual void OnKeyDown(Int32, bool)
```

按键（虚拟键码，见 Win32 VK_*）。

- 参数 `virtualKey`：键码。
- 参数 `shift`：是否按下 Shift。
#### `UiElement::Focusable`（方法）

```cpp
virtual bool Focusable() const noexcept
```

是否希望获得键盘焦点（TextBox 等返回 true）。

- 返回：需要焦点返回 true。
#### `UiElement::InvalidateMeasure`（方法）

```cpp
void InvalidateMeasure()
```

布局失效（尺寸可能变化）。

#### `UiElement::InvalidateArrange`（方法）

```cpp
void InvalidateArrange()
```

排布失效（尺寸不变，只重排）。

#### `UiElement::InvalidateVisual`（方法）

```cpp
void InvalidateVisual()
```

绘制失效（仅重绘）。

#### `UiElement::IsMeasureDirty`（方法）

```cpp
bool IsMeasureDirty() const noexcept
```

布局是否需要重算。

- 返回：需要返回 true。
#### `UiElement::InvalidateSubtreeVisual`（方法）

```cpp
void InvalidateSubtreeVisual()
```

标记整个子树需要重绘（宿主每帧调用前使用）。

## ASL/Graphics/Ui/UiFontData.h

#### `FontFirstChar`（字段）

```cpp
inline constexpr char FontFirstChar = 0x20
```

可打印 ASCII 区间起点（空格）。

#### `FontLastChar`（字段）

```cpp
inline constexpr char FontLastChar = 0x7E
```

可打印 ASCII 区间终点（~）。

#### `FontGlyphWidth`（字段）

```cpp
inline constexpr int FontGlyphWidth = 5
```

字形宽度（像素，不含字间距）。

#### `FontGlyphHeight`（字段）

```cpp
inline constexpr int FontGlyphHeight = 7
```

字形高度（像素）。

#### `FontAdvance`（字段）

```cpp
inline constexpr int FontAdvance = 6
```

字符步进（含 1 像素间距）。

#### `FontLineHeight`（字段）

```cpp
inline constexpr int FontLineHeight = 10
```

行高（1 倍缩放）。

## ASL/Graphics/Ui/UiRenderer.h

#### `UiRenderer`（类型）

```cpp
class UiRenderer {
```

UI 渲染器。

#### `UiRenderer::UiRenderer`（方法）

```cpp
explicit UiRenderer(IGraphicsDevice* device) : device(device)
```

构造并创建管线与图集。

- 参数 `device`：设备（生命周期必须长于本渲染器）。
#### `UiRenderer::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否可用。

- 返回：资源创建成功返回 true。
#### `UiRenderer::SetAtlas`（方法）

```cpp
void SetAtlas(const Ref<ITexture>& value) noexcept
```

替换字形图集纹理（如系统字体栅格化得到的 RGBA8 图集）。

- 参数 `value`：新图集；空引用被忽略。
- 说明：渲染器构造时默认使用内嵌 5x7 图集。外部字体源只需在启动期替换一次， 之后 UiDrawContext 的默认纹理槽就指向新图集，现有控件代码不用改。
#### `UiRenderer::Error`（方法）

```cpp
const String& Error() const noexcept
```

着色器编译/管线创建的错误信息。

- 返回：错误文本。
#### `UiRenderer::Render`（方法）

```cpp
bool Render(UiDrawContext& context, ITexture* target, const Color& clearColor)
```

把绘制上下文渲染到目标纹理。

- 参数 `context`：已 Finish 的上下文。
- 参数 `target`：渲染目标。
- 参数 `clearColor`：清屏色。
- 返回：成功返回 true。
## ASL/Graphics/Ui/UiWindow.h

#### `UiWindow`（类型）

```cpp
class UiWindow {
```

UI 窗口。构造即创建窗口与设备；`Run` 进入阻塞消息循环。

#### `UiWindow::UiWindow`（方法）

```cpp
UiWindow(UInt32 width, UInt32 height, const String& title, const UiTheme& theme = UiTheme(), GraphicsApi api = GraphicsApi::Direct3D11) : root(theme)
```

创建窗口。

- 参数 `width`：客户区宽。
- 参数 `height`：客户区高。
- 参数 `title`：标题（UTF-8）。
- 参数 `theme`：主题。
- 参数 `api`：后端（默认 D3D11；D3D12 / D3D9 需先包含对应后端头）。
#### `UiWindow::~UiWindow`（方法）

```cpp
~UiWindow()
```

销毁窗口与设备。

#### `UiWindow::UiWindow`（方法）

```cpp
UiWindow(const UiWindow&)
```

构造 `UiWindow`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const UiWindow&`。
#### `UiWindow::operator`（方法）

```cpp
UiWindow& operator=(const UiWindow&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const UiWindow&`。
- 返回：操作结果。
#### `UiWindow::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

是否成功创建。

- 返回：可用返回 true。
#### `UiWindow::Error`（方法）

```cpp
const String& Error() const noexcept
```

失败原因。

- 返回：错误文本。
#### `UiWindow::Root`（方法）

```cpp
UiRoot& Root() noexcept
```

根元素（可直接往里加子元素）。

- 返回：根。
#### `UiWindow::Device`（方法）

```cpp
IGraphicsDevice* Device() const noexcept
```

设备。

- 返回：设备指针，可能为空。
#### `UiWindow::SetContent`（方法）

```cpp
void SetContent(std::unique_ptr<UiElement> content)
```

设置内容（替换根的全部子元素）。

- 参数 `content`：新内容。
#### `UiWindow::Run`（方法）

```cpp
int Run()
```

进入消息循环（阻塞直到窗口关闭）。

- 返回：退出码。
#### `UiWindow::PumpOnce`（方法）

```cpp
bool PumpOnce()
```

处理一轮消息并渲染一帧（供已有主循环集成）。

- 返回：窗口仍然打开返回 true。
#### `UiWindow::RenderFrame`（方法）

```cpp
void RenderFrame()
```

立即渲染一帧。

## ASL/Graphics/Vulkan/VulkanBackend.h

#### `VkInstance`（别名）

```cpp
using VkInstance = void*
```

别名 `VkInstance`：等价于声明中的目标类型。

#### `VkPhysicalDevice`（别名）

```cpp
using VkPhysicalDevice = void*
```

别名 `VkPhysicalDevice`：等价于声明中的目标类型。

#### `VkDevice`（别名）

```cpp
using VkDevice = void*
```

别名 `VkDevice`：等价于声明中的目标类型。

#### `VkQueue`（别名）

```cpp
using VkQueue = void*
```

别名 `VkQueue`：等价于声明中的目标类型。

#### `VkCommandPool`（别名）

```cpp
using VkCommandPool = void*
```

别名 `VkCommandPool`：等价于声明中的目标类型。

#### `VkCommandBuffer`（别名）

```cpp
using VkCommandBuffer = void*
```

别名 `VkCommandBuffer`：等价于声明中的目标类型。

#### `VkFence`（别名）

```cpp
using VkFence = void*
```

别名 `VkFence`：等价于声明中的目标类型。

#### `VkSemaphore`（别名）

```cpp
using VkSemaphore = void*
```

别名 `VkSemaphore`：等价于声明中的目标类型。

#### `VkBuffer`（别名）

```cpp
using VkBuffer = void*
```

别名 `VkBuffer`：等价于声明中的目标类型。

#### `VkDeviceMemory`（别名）

```cpp
using VkDeviceMemory = void*
```

别名 `VkDeviceMemory`：等价于声明中的目标类型。

#### `VkImage`（别名）

```cpp
using VkImage = void*
```

别名 `VkImage`：等价于声明中的目标类型。

#### `VkResult`（别名）

```cpp
using VkResult = Int32
```

别名 `VkResult`：等价于声明中的目标类型。

#### `VkFlags`（别名）

```cpp
using VkFlags = UInt32
```

别名 `VkFlags`：等价于声明中的目标类型。

#### `VkDeviceSize`（别名）

```cpp
using VkDeviceSize = UInt64
```

别名 `VkDeviceSize`：等价于声明中的目标类型。

#### `VkBool32`（别名）

```cpp
using VkBool32 = UInt32
```

别名 `VkBool32`：等价于声明中的目标类型。

#### `VkApplicationInfo`（类型）

```cpp
struct VkApplicationInfo {
```

类型 `VkApplicationInfo`：职责与用法见下列公开成员。

#### `VkApplicationInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkApplicationInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkApplicationInfo::pApplicationName`（字段）

```cpp
const char* pApplicationName
```

字段 `pApplicationName`：保存所属类型的状态。

#### `VkApplicationInfo::applicationVersion`（字段）

```cpp
UInt32 applicationVersion
```

字段 `applicationVersion`：保存所属类型的状态。

#### `VkApplicationInfo::pEngineName`（字段）

```cpp
const char* pEngineName
```

字段 `pEngineName`：保存所属类型的状态。

#### `VkApplicationInfo::engineVersion`（字段）

```cpp
UInt32 engineVersion
```

字段 `engineVersion`：保存所属类型的状态。

#### `VkApplicationInfo::apiVersion`（字段）

```cpp
UInt32 apiVersion
```

字段 `apiVersion`：保存所属类型的状态。

#### `VkInstanceCreateInfo`（类型）

```cpp
struct VkInstanceCreateInfo {
```

类型 `VkInstanceCreateInfo`：职责与用法见下列公开成员。

#### `VkInstanceCreateInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkInstanceCreateInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkInstanceCreateInfo::flags`（字段）

```cpp
VkFlags flags
```

字段 `flags`：保存所属类型的状态。

#### `VkInstanceCreateInfo::pApplicationInfo`（字段）

```cpp
const VkApplicationInfo* pApplicationInfo
```

字段 `pApplicationInfo`：保存所属类型的状态。

#### `VkInstanceCreateInfo::enabledLayerCount`（字段）

```cpp
UInt32 enabledLayerCount
```

字段 `enabledLayerCount`：保存所属类型的状态。

#### `VkInstanceCreateInfo::ppEnabledLayerNames`（字段）

```cpp
const char* const* ppEnabledLayerNames
```

字段 `ppEnabledLayerNames`：保存所属类型的状态。

#### `VkInstanceCreateInfo::enabledExtensionCount`（字段）

```cpp
UInt32 enabledExtensionCount
```

字段 `enabledExtensionCount`：保存所属类型的状态。

#### `VkInstanceCreateInfo::ppEnabledExtensionNames`（字段）

```cpp
const char* const* ppEnabledExtensionNames
```

字段 `ppEnabledExtensionNames`：保存所属类型的状态。

#### `VkExtent3D`（类型）

```cpp
struct VkExtent3D {
```

类型 `VkExtent3D`：职责与用法见下列公开成员。

#### `VkExtent3D::width`（字段）

```cpp
UInt32 width
```

字段 `width`：保存所属类型的状态。

#### `VkExtent3D::height`（字段）

```cpp
UInt32 height
```

字段 `height`：保存所属类型的状态。

#### `VkExtent3D::depth`（字段）

```cpp
UInt32 depth
```

字段 `depth`：保存所属类型的状态。

#### `VkPhysicalDeviceProperties`（类型）

```cpp
struct VkPhysicalDeviceProperties {
```

物理设备属性。前 5 个标量 + deviceName + uuid 的布局由规范固定； 后面的 limits 很大，这里用弹性缓冲占位，保证驱动写入不越界。

#### `VkPhysicalDeviceProperties::apiVersion`（字段）

```cpp
UInt32 apiVersion
```

字段 `apiVersion`：保存所属类型的状态。

#### `VkPhysicalDeviceProperties::driverVersion`（字段）

```cpp
UInt32 driverVersion
```

字段 `driverVersion`：保存所属类型的状态。

#### `VkPhysicalDeviceProperties::vendorID`（字段）

```cpp
UInt32 vendorID
```

字段 `vendorID`：保存所属类型的状态。

#### `VkPhysicalDeviceProperties::deviceID`（字段）

```cpp
UInt32 deviceID
```

字段 `deviceID`：保存所属类型的状态。

#### `VkPhysicalDeviceProperties::deviceType`（字段）

```cpp
UInt32 deviceType
```

字段 `deviceType`：保存所属类型的状态。

#### `VkPhysicalDeviceProperties::deviceName`（字段）

```cpp
char deviceName[256]
```

字段 `deviceName`：保存所属类型的状态。

#### `VkPhysicalDeviceProperties::pipelineCacheUUID`（字段）

```cpp
UInt8 pipelineCacheUUID[16]
```

字段 `pipelineCacheUUID`：保存所属类型的状态。

#### `VkPhysicalDeviceProperties::remainder`（字段）

```cpp
UInt8 remainder[8192]
```

字段 `remainder`：保存所属类型的状态。

#### `VkQueueFamilyProperties`（类型）

```cpp
struct VkQueueFamilyProperties {
```

类型 `VkQueueFamilyProperties`：职责与用法见下列公开成员。

#### `VkQueueFamilyProperties::queueFlags`（字段）

```cpp
VkFlags queueFlags
```

字段 `queueFlags`：保存所属类型的状态。

#### `VkQueueFamilyProperties::queueCount`（字段）

```cpp
UInt32 queueCount
```

字段 `queueCount`：保存所属类型的状态。

#### `VkQueueFamilyProperties::timestampValidBits`（字段）

```cpp
UInt32 timestampValidBits
```

字段 `timestampValidBits`：保存所属类型的状态。

#### `VkQueueFamilyProperties::minImageTransferGranularity`（字段）

```cpp
VkExtent3D minImageTransferGranularity
```

字段 `minImageTransferGranularity`：保存所属类型的状态。

#### `VkDeviceQueueCreateInfo`（类型）

```cpp
struct VkDeviceQueueCreateInfo {
```

类型 `VkDeviceQueueCreateInfo`：职责与用法见下列公开成员。

#### `VkDeviceQueueCreateInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkDeviceQueueCreateInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkDeviceQueueCreateInfo::flags`（字段）

```cpp
VkFlags flags
```

字段 `flags`：保存所属类型的状态。

#### `VkDeviceQueueCreateInfo::queueFamilyIndex`（字段）

```cpp
UInt32 queueFamilyIndex
```

字段 `queueFamilyIndex`：保存所属类型的状态。

#### `VkDeviceQueueCreateInfo::queueCount`（字段）

```cpp
UInt32 queueCount
```

字段 `queueCount`：保存所属类型的状态。

#### `VkDeviceQueueCreateInfo::pQueuePriorities`（字段）

```cpp
const float* pQueuePriorities
```

字段 `pQueuePriorities`：保存所属类型的状态。

#### `VkDeviceCreateInfo`（类型）

```cpp
struct VkDeviceCreateInfo {
```

类型 `VkDeviceCreateInfo`：职责与用法见下列公开成员。

#### `VkDeviceCreateInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkDeviceCreateInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkDeviceCreateInfo::flags`（字段）

```cpp
VkFlags flags
```

字段 `flags`：保存所属类型的状态。

#### `VkDeviceCreateInfo::queueCreateInfoCount`（字段）

```cpp
UInt32 queueCreateInfoCount
```

字段 `queueCreateInfoCount`：保存所属类型的状态。

#### `VkDeviceCreateInfo::pQueueCreateInfos`（字段）

```cpp
const VkDeviceQueueCreateInfo* pQueueCreateInfos
```

字段 `pQueueCreateInfos`：保存所属类型的状态。

#### `VkDeviceCreateInfo::enabledLayerCount`（字段）

```cpp
UInt32 enabledLayerCount
```

字段 `enabledLayerCount`：保存所属类型的状态。

#### `VkDeviceCreateInfo::ppEnabledLayerNames`（字段）

```cpp
const char* const* ppEnabledLayerNames
```

字段 `ppEnabledLayerNames`：保存所属类型的状态。

#### `VkDeviceCreateInfo::enabledExtensionCount`（字段）

```cpp
UInt32 enabledExtensionCount
```

字段 `enabledExtensionCount`：保存所属类型的状态。

#### `VkDeviceCreateInfo::ppEnabledExtensionNames`（字段）

```cpp
const char* const* ppEnabledExtensionNames
```

字段 `ppEnabledExtensionNames`：保存所属类型的状态。

#### `VkDeviceCreateInfo::pEnabledFeatures`（字段）

```cpp
const void* pEnabledFeatures
```

字段 `pEnabledFeatures`：保存所属类型的状态。

#### `VkMemoryType`（类型）

```cpp
struct VkMemoryType {
```

类型 `VkMemoryType`：职责与用法见下列公开成员。

#### `VkMemoryType::propertyFlags`（字段）

```cpp
VkFlags propertyFlags
```

字段 `propertyFlags`：保存所属类型的状态。

#### `VkMemoryType::heapIndex`（字段）

```cpp
UInt32 heapIndex
```

字段 `heapIndex`：保存所属类型的状态。

#### `VkMemoryHeap`（类型）

```cpp
struct VkMemoryHeap {
```

类型 `VkMemoryHeap`：职责与用法见下列公开成员。

#### `VkMemoryHeap::size`（字段）

```cpp
VkDeviceSize size
```

字段 `size`：保存所属类型的状态。

#### `VkMemoryHeap::flags`（字段）

```cpp
VkFlags flags
```

字段 `flags`：保存所属类型的状态。

#### `VkPhysicalDeviceMemoryProperties`（类型）

```cpp
struct VkPhysicalDeviceMemoryProperties {
```

类型 `VkPhysicalDeviceMemoryProperties`：职责与用法见下列公开成员。

#### `VkPhysicalDeviceMemoryProperties::memoryTypeCount`（字段）

```cpp
UInt32 memoryTypeCount
```

字段 `memoryTypeCount`：保存所属类型的状态。

#### `VkPhysicalDeviceMemoryProperties::memoryTypes`（字段）

```cpp
VkMemoryType memoryTypes[32]
```

字段 `memoryTypes`：保存所属类型的状态。

#### `VkPhysicalDeviceMemoryProperties::memoryHeapCount`（字段）

```cpp
UInt32 memoryHeapCount
```

字段 `memoryHeapCount`：保存所属类型的状态。

#### `VkPhysicalDeviceMemoryProperties::memoryHeaps`（字段）

```cpp
VkMemoryHeap memoryHeaps[16]
```

字段 `memoryHeaps`：保存所属类型的状态。

#### `VkMemoryRequirements`（类型）

```cpp
struct VkMemoryRequirements {
```

类型 `VkMemoryRequirements`：职责与用法见下列公开成员。

#### `VkMemoryRequirements::size`（字段）

```cpp
VkDeviceSize size
```

字段 `size`：保存所属类型的状态。

#### `VkMemoryRequirements::alignment`（字段）

```cpp
VkDeviceSize alignment
```

字段 `alignment`：保存所属类型的状态。

#### `VkMemoryRequirements::memoryTypeBits`（字段）

```cpp
UInt32 memoryTypeBits
```

字段 `memoryTypeBits`：保存所属类型的状态。

#### `VkMemoryAllocateInfo`（类型）

```cpp
struct VkMemoryAllocateInfo {
```

类型 `VkMemoryAllocateInfo`：职责与用法见下列公开成员。

#### `VkMemoryAllocateInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkMemoryAllocateInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkMemoryAllocateInfo::allocationSize`（字段）

```cpp
VkDeviceSize allocationSize
```

字段 `allocationSize`：保存所属类型的状态。

#### `VkMemoryAllocateInfo::memoryTypeIndex`（字段）

```cpp
UInt32 memoryTypeIndex
```

字段 `memoryTypeIndex`：保存所属类型的状态。

#### `VkBufferCreateInfo`（类型）

```cpp
struct VkBufferCreateInfo {
```

类型 `VkBufferCreateInfo`：职责与用法见下列公开成员。

#### `VkBufferCreateInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkBufferCreateInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkBufferCreateInfo::flags`（字段）

```cpp
VkFlags flags
```

字段 `flags`：保存所属类型的状态。

#### `VkBufferCreateInfo::size`（字段）

```cpp
VkDeviceSize size
```

字段 `size`：保存所属类型的状态。

#### `VkBufferCreateInfo::usage`（字段）

```cpp
VkFlags usage
```

字段 `usage`：保存所属类型的状态。

#### `VkBufferCreateInfo::sharingMode`（字段）

```cpp
UInt32 sharingMode
```

字段 `sharingMode`：保存所属类型的状态。

#### `VkBufferCreateInfo::queueFamilyIndexCount`（字段）

```cpp
UInt32 queueFamilyIndexCount
```

字段 `queueFamilyIndexCount`：保存所属类型的状态。

#### `VkBufferCreateInfo::pQueueFamilyIndices`（字段）

```cpp
const UInt32* pQueueFamilyIndices
```

字段 `pQueueFamilyIndices`：保存所属类型的状态。

#### `VkImageCreateInfo`（类型）

```cpp
struct VkImageCreateInfo {
```

类型 `VkImageCreateInfo`：职责与用法见下列公开成员。

#### `VkImageCreateInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkImageCreateInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkImageCreateInfo::flags`（字段）

```cpp
VkFlags flags
```

字段 `flags`：保存所属类型的状态。

#### `VkImageCreateInfo::imageType`（字段）

```cpp
UInt32 imageType
```

字段 `imageType`：保存所属类型的状态。

#### `VkImageCreateInfo::format`（字段）

```cpp
Int32 format
```

字段 `format`：保存所属类型的状态。

#### `VkImageCreateInfo::extent`（字段）

```cpp
VkExtent3D extent
```

字段 `extent`：保存所属类型的状态。

#### `VkImageCreateInfo::mipLevels`（字段）

```cpp
UInt32 mipLevels
```

字段 `mipLevels`：保存所属类型的状态。

#### `VkImageCreateInfo::arrayLayers`（字段）

```cpp
UInt32 arrayLayers
```

字段 `arrayLayers`：保存所属类型的状态。

#### `VkImageCreateInfo::samples`（字段）

```cpp
UInt32 samples
```

字段 `samples`：保存所属类型的状态。

#### `VkImageCreateInfo::tiling`（字段）

```cpp
UInt32 tiling
```

字段 `tiling`：保存所属类型的状态。

#### `VkImageCreateInfo::usage`（字段）

```cpp
VkFlags usage
```

字段 `usage`：保存所属类型的状态。

#### `VkImageCreateInfo::sharingMode`（字段）

```cpp
UInt32 sharingMode
```

字段 `sharingMode`：保存所属类型的状态。

#### `VkImageCreateInfo::queueFamilyIndexCount`（字段）

```cpp
UInt32 queueFamilyIndexCount
```

字段 `queueFamilyIndexCount`：保存所属类型的状态。

#### `VkImageCreateInfo::pQueueFamilyIndices`（字段）

```cpp
const UInt32* pQueueFamilyIndices
```

字段 `pQueueFamilyIndices`：保存所属类型的状态。

#### `VkImageCreateInfo::initialLayout`（字段）

```cpp
UInt32 initialLayout
```

字段 `initialLayout`：保存所属类型的状态。

#### `VkCommandPoolCreateInfo`（类型）

```cpp
struct VkCommandPoolCreateInfo {
```

类型 `VkCommandPoolCreateInfo`：职责与用法见下列公开成员。

#### `VkCommandPoolCreateInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkCommandPoolCreateInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkCommandPoolCreateInfo::flags`（字段）

```cpp
VkFlags flags
```

字段 `flags`：保存所属类型的状态。

#### `VkCommandPoolCreateInfo::queueFamilyIndex`（字段）

```cpp
UInt32 queueFamilyIndex
```

字段 `queueFamilyIndex`：保存所属类型的状态。

#### `VkCommandBufferAllocateInfo`（类型）

```cpp
struct VkCommandBufferAllocateInfo {
```

类型 `VkCommandBufferAllocateInfo`：职责与用法见下列公开成员。

#### `VkCommandBufferAllocateInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkCommandBufferAllocateInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkCommandBufferAllocateInfo::commandPool`（字段）

```cpp
VkCommandPool commandPool
```

字段 `commandPool`：保存所属类型的状态。

#### `VkCommandBufferAllocateInfo::level`（字段）

```cpp
UInt32 level
```

字段 `level`：保存所属类型的状态。

#### `VkCommandBufferAllocateInfo::commandBufferCount`（字段）

```cpp
UInt32 commandBufferCount
```

字段 `commandBufferCount`：保存所属类型的状态。

#### `VkCommandBufferBeginInfo`（类型）

```cpp
struct VkCommandBufferBeginInfo {
```

类型 `VkCommandBufferBeginInfo`：职责与用法见下列公开成员。

#### `VkCommandBufferBeginInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkCommandBufferBeginInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkCommandBufferBeginInfo::flags`（字段）

```cpp
VkFlags flags
```

字段 `flags`：保存所属类型的状态。

#### `VkCommandBufferBeginInfo::pInheritanceInfo`（字段）

```cpp
const void* pInheritanceInfo
```

字段 `pInheritanceInfo`：保存所属类型的状态。

#### `VkImageSubresourceRange`（类型）

```cpp
struct VkImageSubresourceRange {
```

类型 `VkImageSubresourceRange`：职责与用法见下列公开成员。

#### `VkImageSubresourceRange::aspectMask`（字段）

```cpp
VkFlags aspectMask
```

字段 `aspectMask`：保存所属类型的状态。

#### `VkImageSubresourceRange::baseMipLevel`（字段）

```cpp
UInt32 baseMipLevel
```

字段 `baseMipLevel`：保存所属类型的状态。

#### `VkImageSubresourceRange::levelCount`（字段）

```cpp
UInt32 levelCount
```

字段 `levelCount`：保存所属类型的状态。

#### `VkImageSubresourceRange::baseArrayLayer`（字段）

```cpp
UInt32 baseArrayLayer
```

字段 `baseArrayLayer`：保存所属类型的状态。

#### `VkImageSubresourceRange::layerCount`（字段）

```cpp
UInt32 layerCount
```

字段 `layerCount`：保存所属类型的状态。

#### `VkClearColorValue`（类型）

```cpp
struct VkClearColorValue {
```

类型 `VkClearColorValue`：职责与用法见下列公开成员。

#### `VkClearColorValue::float32`（字段）

```cpp
float float32[4]
```

字段 `float32`：保存所属类型的状态。

#### `VkImageSubresourceLayers`（类型）

```cpp
struct VkImageSubresourceLayers {
```

类型 `VkImageSubresourceLayers`：职责与用法见下列公开成员。

#### `VkImageSubresourceLayers::aspectMask`（字段）

```cpp
VkFlags aspectMask
```

字段 `aspectMask`：保存所属类型的状态。

#### `VkImageSubresourceLayers::mipLevel`（字段）

```cpp
UInt32 mipLevel
```

字段 `mipLevel`：保存所属类型的状态。

#### `VkImageSubresourceLayers::baseArrayLayer`（字段）

```cpp
UInt32 baseArrayLayer
```

字段 `baseArrayLayer`：保存所属类型的状态。

#### `VkImageSubresourceLayers::layerCount`（字段）

```cpp
UInt32 layerCount
```

字段 `layerCount`：保存所属类型的状态。

#### `VkOffset3D`（类型）

```cpp
struct VkOffset3D {
```

类型 `VkOffset3D`：职责与用法见下列公开成员。

#### `VkOffset3D::x`（字段）

```cpp
Int32 x
```

字段 `x`：保存所属类型的状态。

#### `VkOffset3D::y`（字段）

```cpp
Int32 y
```

字段 `y`：保存所属类型的状态。

#### `VkOffset3D::z`（字段）

```cpp
Int32 z
```

字段 `z`：保存所属类型的状态。

#### `VkImageMemoryBarrier`（类型）

```cpp
struct VkImageMemoryBarrier {
```

类型 `VkImageMemoryBarrier`：职责与用法见下列公开成员。

#### `VkImageMemoryBarrier::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkImageMemoryBarrier::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkImageMemoryBarrier::srcAccessMask`（字段）

```cpp
VkFlags srcAccessMask
```

字段 `srcAccessMask`：保存所属类型的状态。

#### `VkImageMemoryBarrier::dstAccessMask`（字段）

```cpp
VkFlags dstAccessMask
```

字段 `dstAccessMask`：保存所属类型的状态。

#### `VkImageMemoryBarrier::oldLayout`（字段）

```cpp
UInt32 oldLayout
```

字段 `oldLayout`：保存所属类型的状态。

#### `VkImageMemoryBarrier::newLayout`（字段）

```cpp
UInt32 newLayout
```

字段 `newLayout`：保存所属类型的状态。

#### `VkImageMemoryBarrier::srcQueueFamilyIndex`（字段）

```cpp
UInt32 srcQueueFamilyIndex
```

字段 `srcQueueFamilyIndex`：保存所属类型的状态。

#### `VkImageMemoryBarrier::dstQueueFamilyIndex`（字段）

```cpp
UInt32 dstQueueFamilyIndex
```

字段 `dstQueueFamilyIndex`：保存所属类型的状态。

#### `VkImageMemoryBarrier::image`（字段）

```cpp
VkImage image
```

字段 `image`：保存所属类型的状态。

#### `VkImageMemoryBarrier::subresourceRange`（字段）

```cpp
VkImageSubresourceRange subresourceRange
```

字段 `subresourceRange`：保存所属类型的状态。

#### `VkBufferImageCopy`（类型）

```cpp
struct VkBufferImageCopy {
```

类型 `VkBufferImageCopy`：职责与用法见下列公开成员。

#### `VkBufferImageCopy::bufferOffset`（字段）

```cpp
VkDeviceSize bufferOffset
```

字段 `bufferOffset`：保存所属类型的状态。

#### `VkBufferImageCopy::bufferRowLength`（字段）

```cpp
UInt32 bufferRowLength
```

字段 `bufferRowLength`：保存所属类型的状态。

#### `VkBufferImageCopy::bufferImageHeight`（字段）

```cpp
UInt32 bufferImageHeight
```

字段 `bufferImageHeight`：保存所属类型的状态。

#### `VkBufferImageCopy::imageSubresource`（字段）

```cpp
VkImageSubresourceLayers imageSubresource
```

字段 `imageSubresource`：保存所属类型的状态。

#### `VkBufferImageCopy::imageOffset`（字段）

```cpp
VkOffset3D imageOffset
```

字段 `imageOffset`：保存所属类型的状态。

#### `VkBufferImageCopy::imageExtent`（字段）

```cpp
VkExtent3D imageExtent
```

字段 `imageExtent`：保存所属类型的状态。

#### `VkFenceCreateInfo`（类型）

```cpp
struct VkFenceCreateInfo {
```

类型 `VkFenceCreateInfo`：职责与用法见下列公开成员。

#### `VkFenceCreateInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkFenceCreateInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkFenceCreateInfo::flags`（字段）

```cpp
VkFlags flags
```

字段 `flags`：保存所属类型的状态。

#### `VkSubmitInfo`（类型）

```cpp
struct VkSubmitInfo {
```

类型 `VkSubmitInfo`：职责与用法见下列公开成员。

#### `VkSubmitInfo::sType`（字段）

```cpp
UInt32 sType
```

字段 `sType`：保存所属类型的状态。

#### `VkSubmitInfo::pNext`（字段）

```cpp
const void* pNext
```

字段 `pNext`：保存所属类型的状态。

#### `VkSubmitInfo::waitSemaphoreCount`（字段）

```cpp
UInt32 waitSemaphoreCount
```

字段 `waitSemaphoreCount`：保存所属类型的状态。

#### `VkSubmitInfo::pWaitSemaphores`（字段）

```cpp
const VkSemaphore* pWaitSemaphores
```

字段 `pWaitSemaphores`：保存所属类型的状态。

#### `VkSubmitInfo::pWaitDstStageMask`（字段）

```cpp
const VkFlags* pWaitDstStageMask
```

字段 `pWaitDstStageMask`：保存所属类型的状态。

#### `VkSubmitInfo::commandBufferCount`（字段）

```cpp
UInt32 commandBufferCount
```

字段 `commandBufferCount`：保存所属类型的状态。

#### `VkSubmitInfo::pCommandBuffers`（字段）

```cpp
const VkCommandBuffer* pCommandBuffers
```

字段 `pCommandBuffers`：保存所属类型的状态。

#### `VkSubmitInfo::signalSemaphoreCount`（字段）

```cpp
UInt32 signalSemaphoreCount
```

字段 `signalSemaphoreCount`：保存所属类型的状态。

#### `VkSubmitInfo::pSignalSemaphores`（字段）

```cpp
const VkSemaphore* pSignalSemaphores
```

字段 `pSignalSemaphores`：保存所属类型的状态。

#### `VK_SUCCESS`（字段）

```cpp
constexpr VkResult VK_SUCCESS
```

字段 `VK_SUCCESS`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_APPLICATION_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_APPLICATION_INFO
```

字段 `VK_STRUCTURE_TYPE_APPLICATION_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO = 1
```

字段 `VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO = 2
```

字段 `VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO = 3
```

字段 `VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_SUBMIT_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_SUBMIT_INFO = 4
```

字段 `VK_STRUCTURE_TYPE_SUBMIT_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO = 5
```

字段 `VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_FENCE_CREATE_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_FENCE_CREATE_INFO = 8
```

字段 `VK_STRUCTURE_TYPE_FENCE_CREATE_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO = 12
```

字段 `VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO = 14
```

字段 `VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO = 39
```

字段 `VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO = 40
```

字段 `VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO = 42
```

字段 `VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO`：保存所属类型的状态。

#### `VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER`（字段）

```cpp
constexpr UInt32 VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER = 45
```

字段 `VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER`：保存所属类型的状态。

#### `VK_QUEUE_GRAPHICS_BIT`（字段）

```cpp
constexpr VkFlags VK_QUEUE_GRAPHICS_BIT = 0x0001
```

字段 `VK_QUEUE_GRAPHICS_BIT`：保存所属类型的状态。

#### `VK_QUEUE_TRANSFER_BIT`（字段）

```cpp
constexpr VkFlags VK_QUEUE_TRANSFER_BIT = 0x0004
```

字段 `VK_QUEUE_TRANSFER_BIT`：保存所属类型的状态。

#### `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`（字段）

```cpp
constexpr VkFlags VK_BUFFER_USAGE_TRANSFER_SRC_BIT = 0x0001
```

字段 `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`：保存所属类型的状态。

#### `VK_BUFFER_USAGE_TRANSFER_DST_BIT`（字段）

```cpp
constexpr VkFlags VK_BUFFER_USAGE_TRANSFER_DST_BIT = 0x0002
```

字段 `VK_BUFFER_USAGE_TRANSFER_DST_BIT`：保存所属类型的状态。

#### `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`（字段）

```cpp
constexpr VkFlags VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT = 0x0010
```

字段 `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`：保存所属类型的状态。

#### `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`（字段）

```cpp
constexpr VkFlags VK_BUFFER_USAGE_VERTEX_BUFFER_BIT = 0x0040
```

字段 `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`：保存所属类型的状态。

#### `VK_BUFFER_USAGE_INDEX_BUFFER_BIT`（字段）

```cpp
constexpr VkFlags VK_BUFFER_USAGE_INDEX_BUFFER_BIT = 0x0080
```

字段 `VK_BUFFER_USAGE_INDEX_BUFFER_BIT`：保存所属类型的状态。

#### `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`（字段）

```cpp
constexpr VkFlags VK_IMAGE_USAGE_TRANSFER_SRC_BIT = 0x0001
```

字段 `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`：保存所属类型的状态。

#### `VK_IMAGE_USAGE_TRANSFER_DST_BIT`（字段）

```cpp
constexpr VkFlags VK_IMAGE_USAGE_TRANSFER_DST_BIT = 0x0002
```

字段 `VK_IMAGE_USAGE_TRANSFER_DST_BIT`：保存所属类型的状态。

#### `VK_IMAGE_USAGE_SAMPLED_BIT`（字段）

```cpp
constexpr VkFlags VK_IMAGE_USAGE_SAMPLED_BIT = 0x0004
```

字段 `VK_IMAGE_USAGE_SAMPLED_BIT`：保存所属类型的状态。

#### `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`（字段）

```cpp
constexpr VkFlags VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT = 0x0010
```

字段 `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`：保存所属类型的状态。

#### `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`（字段）

```cpp
constexpr VkFlags VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT = 0x0020
```

字段 `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`：保存所属类型的状态。

#### `VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT`（字段）

```cpp
constexpr VkFlags VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT = 0x0001
```

字段 `VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT`：保存所属类型的状态。

#### `VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT`（字段）

```cpp
constexpr VkFlags VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT = 0x0002
```

字段 `VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT`：保存所属类型的状态。

#### `VK_MEMORY_PROPERTY_HOST_COHERENT_BIT`（字段）

```cpp
constexpr VkFlags VK_MEMORY_PROPERTY_HOST_COHERENT_BIT = 0x0004
```

字段 `VK_MEMORY_PROPERTY_HOST_COHERENT_BIT`：保存所属类型的状态。

#### `VK_ACCESS_TRANSFER_READ_BIT`（字段）

```cpp
constexpr VkFlags VK_ACCESS_TRANSFER_READ_BIT = 0x00000800
```

字段 `VK_ACCESS_TRANSFER_READ_BIT`：保存所属类型的状态。

#### `VK_ACCESS_TRANSFER_WRITE_BIT`（字段）

```cpp
constexpr VkFlags VK_ACCESS_TRANSFER_WRITE_BIT = 0x00001000
```

字段 `VK_ACCESS_TRANSFER_WRITE_BIT`：保存所属类型的状态。

#### `VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT`（字段）

```cpp
constexpr VkFlags VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT = 0x00000100
```

字段 `VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT`：保存所属类型的状态。

#### `VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT`（字段）

```cpp
constexpr VkFlags VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT = 0x00000001
```

字段 `VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT`：保存所属类型的状态。

#### `VK_PIPELINE_STAGE_TRANSFER_BIT`（字段）

```cpp
constexpr VkFlags VK_PIPELINE_STAGE_TRANSFER_BIT = 0x00001000
```

字段 `VK_PIPELINE_STAGE_TRANSFER_BIT`：保存所属类型的状态。

#### `VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT`（字段）

```cpp
constexpr VkFlags VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT = 0x00002000
```

字段 `VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT`：保存所属类型的状态。

#### `VK_IMAGE_LAYOUT_UNDEFINED`（字段）

```cpp
constexpr UInt32 VK_IMAGE_LAYOUT_UNDEFINED
```

字段 `VK_IMAGE_LAYOUT_UNDEFINED`：保存所属类型的状态。

#### `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`（字段）

```cpp
constexpr UInt32 VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL = 7
```

字段 `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`：保存所属类型的状态。

#### `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`（字段）

```cpp
constexpr UInt32 VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL = 6
```

字段 `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`：保存所属类型的状态。

#### `VK_IMAGE_LAYOUT_GENERAL`（字段）

```cpp
constexpr UInt32 VK_IMAGE_LAYOUT_GENERAL = 1
```

字段 `VK_IMAGE_LAYOUT_GENERAL`：保存所属类型的状态。

#### `VK_IMAGE_TYPE_2D`（字段）

```cpp
constexpr UInt32 VK_IMAGE_TYPE_2D = 1
```

字段 `VK_IMAGE_TYPE_2D`：保存所属类型的状态。

#### `VK_IMAGE_TILING_OPTIMAL`（字段）

```cpp
constexpr UInt32 VK_IMAGE_TILING_OPTIMAL
```

字段 `VK_IMAGE_TILING_OPTIMAL`：保存所属类型的状态。

#### `VK_IMAGE_TILING_LINEAR`（字段）

```cpp
constexpr UInt32 VK_IMAGE_TILING_LINEAR = 1
```

字段 `VK_IMAGE_TILING_LINEAR`：保存所属类型的状态。

#### `VK_SHARING_MODE_EXCLUSIVE`（字段）

```cpp
constexpr UInt32 VK_SHARING_MODE_EXCLUSIVE
```

字段 `VK_SHARING_MODE_EXCLUSIVE`：保存所属类型的状态。

#### `VK_SAMPLE_COUNT_1_BIT`（字段）

```cpp
constexpr UInt32 VK_SAMPLE_COUNT_1_BIT = 1
```

字段 `VK_SAMPLE_COUNT_1_BIT`：保存所属类型的状态。

#### `VK_IMAGE_ASPECT_COLOR_BIT`（字段）

```cpp
constexpr UInt32 VK_IMAGE_ASPECT_COLOR_BIT = 0x0001
```

字段 `VK_IMAGE_ASPECT_COLOR_BIT`：保存所属类型的状态。

#### `VK_COMMAND_BUFFER_LEVEL_PRIMARY`（字段）

```cpp
constexpr UInt32 VK_COMMAND_BUFFER_LEVEL_PRIMARY
```

字段 `VK_COMMAND_BUFFER_LEVEL_PRIMARY`：保存所属类型的状态。

#### `VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT`（字段）

```cpp
constexpr VkFlags VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT = 0x0002
```

字段 `VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT`：保存所属类型的状态。

#### `VK_FENCE_CREATE_SIGNALED_BIT`（字段）

```cpp
constexpr VkFlags VK_FENCE_CREATE_SIGNALED_BIT = 0x0001
```

字段 `VK_FENCE_CREATE_SIGNALED_BIT`：保存所属类型的状态。

#### `VK_QUEUE_FAMILY_IGNORED`（字段）

```cpp
constexpr UInt32 VK_QUEUE_FAMILY_IGNORED = 0xFFFFFFFFu
```

字段 `VK_QUEUE_FAMILY_IGNORED`：保存所属类型的状态。

#### `VK_FORMAT_R8G8B8A8_UNORM`（字段）

```cpp
constexpr Int32 VK_FORMAT_R8G8B8A8_UNORM = 37
```

字段 `VK_FORMAT_R8G8B8A8_UNORM`：保存所属类型的状态。

#### `VK_FORMAT_B8G8R8A8_UNORM`（字段）

```cpp
constexpr Int32 VK_FORMAT_B8G8R8A8_UNORM = 44
```

字段 `VK_FORMAT_B8G8R8A8_UNORM`：保存所属类型的状态。

#### `VK_FORMAT_R32G32B32A32_SFLOAT`（字段）

```cpp
constexpr Int32 VK_FORMAT_R32G32B32A32_SFLOAT = 109
```

字段 `VK_FORMAT_R32G32B32A32_SFLOAT`：保存所属类型的状态。

#### `VK_FORMAT_R32G32_SFLOAT`（字段）

```cpp
constexpr Int32 VK_FORMAT_R32G32_SFLOAT = 103
```

字段 `VK_FORMAT_R32G32_SFLOAT`：保存所属类型的状态。

#### `VK_FORMAT_R32_SFLOAT`（字段）

```cpp
constexpr Int32 VK_FORMAT_R32_SFLOAT = 100
```

字段 `VK_FORMAT_R32_SFLOAT`：保存所属类型的状态。

#### `VK_FORMAT_R8_UNORM`（字段）

```cpp
constexpr Int32 VK_FORMAT_R8_UNORM = 9
```

字段 `VK_FORMAT_R8_UNORM`：保存所属类型的状态。

#### `VK_FORMAT_D32_SFLOAT`（字段）

```cpp
constexpr Int32 VK_FORMAT_D32_SFLOAT = 126
```

字段 `VK_FORMAT_D32_SFLOAT`：保存所属类型的状态。

#### `VkApi`（类型）

```cpp
struct VkApi {
```

类型 `VkApi`：职责与用法见下列公开成员。

#### `VkApi::module`（字段）

```cpp
HMODULE module = nullptr
```

字段 `module`：保存所属类型的状态。

#### `VkApi::missing`（字段）

```cpp
const char* missing = nullptr
```

字段 `missing`：保存所属类型的状态。

#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkCreateInstance, const VkInstanceCreateInfo*, const void*, VkInstance*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkCreateInstance`：输入参数 `vkCreateInstance`。
- 参数 `arg3`：输入参数 `const VkInstanceCreateInfo*`。
- 参数 `arg4`：输入参数 `const void*`。
- 参数 `arg5`：输入参数 `VkInstance*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkDestroyInstance, VkInstance, const void*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkDestroyInstance`：输入参数 `vkDestroyInstance`。
- 参数 `VkInstance`：输入参数 `VkInstance`。
- 参数 `arg4`：输入参数 `const void*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkEnumeratePhysicalDevices, VkInstance, UInt32*, VkPhysicalDevice*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkEnumeratePhysicalDevices`：输入参数 `vkEnumeratePhysicalDevices`。
- 参数 `VkInstance`：输入参数 `VkInstance`。
- 参数 `arg4`：输入参数 `UInt32*`。
- 参数 `arg5`：输入参数 `VkPhysicalDevice*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkGetPhysicalDeviceProperties, VkPhysicalDevice, VkPhysicalDeviceProperties*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkGetPhysicalDeviceProperties`：输入参数 `vkGetPhysicalDeviceProperties`。
- 参数 `VkPhysicalDevice`：输入参数 `VkPhysicalDevice`。
- 参数 `arg4`：输入参数 `VkPhysicalDeviceProperties*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkGetPhysicalDeviceQueueFamilyProperties, VkPhysicalDevice, UInt32*, VkQueueFamilyProperties*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkGetPhysicalDeviceQueueFamilyProperties`：输入参数 `vkGetPhysicalDeviceQueueFamilyProperties`。
- 参数 `VkPhysicalDevice`：输入参数 `VkPhysicalDevice`。
- 参数 `arg4`：输入参数 `UInt32*`。
- 参数 `arg5`：输入参数 `VkQueueFamilyProperties*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkGetPhysicalDeviceMemoryProperties, VkPhysicalDevice, VkPhysicalDeviceMemoryProperties*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkGetPhysicalDeviceMemoryProperties`：输入参数 `vkGetPhysicalDeviceMemoryProperties`。
- 参数 `VkPhysicalDevice`：输入参数 `VkPhysicalDevice`。
- 参数 `arg4`：输入参数 `VkPhysicalDeviceMemoryProperties*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkCreateDevice, VkPhysicalDevice, const VkDeviceCreateInfo*, const void*, VkDevice*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkCreateDevice`：输入参数 `vkCreateDevice`。
- 参数 `VkPhysicalDevice`：输入参数 `VkPhysicalDevice`。
- 参数 `arg4`：输入参数 `const VkDeviceCreateInfo*`。
- 参数 `arg5`：输入参数 `const void*`。
- 参数 `arg6`：输入参数 `VkDevice*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkDestroyDevice, VkDevice, const void*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkDestroyDevice`：输入参数 `vkDestroyDevice`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `arg4`：输入参数 `const void*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkGetDeviceQueue, VkDevice, UInt32, UInt32, VkQueue*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkGetDeviceQueue`：输入参数 `vkGetDeviceQueue`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `arg6`：输入参数 `VkQueue*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkDeviceWaitIdle, VkDevice)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkDeviceWaitIdle`：输入参数 `vkDeviceWaitIdle`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkCreateBuffer, VkDevice, const VkBufferCreateInfo*, const void*, VkBuffer*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkCreateBuffer`：输入参数 `vkCreateBuffer`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `arg4`：输入参数 `const VkBufferCreateInfo*`。
- 参数 `arg5`：输入参数 `const void*`。
- 参数 `arg6`：输入参数 `VkBuffer*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkDestroyBuffer, VkDevice, VkBuffer, const void*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkDestroyBuffer`：输入参数 `vkDestroyBuffer`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkBuffer`：输入参数 `VkBuffer`。
- 参数 `arg5`：输入参数 `const void*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkGetBufferMemoryRequirements, VkDevice, VkBuffer, VkMemoryRequirements*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkGetBufferMemoryRequirements`：输入参数 `vkGetBufferMemoryRequirements`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkBuffer`：输入参数 `VkBuffer`。
- 参数 `arg5`：输入参数 `VkMemoryRequirements*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkAllocateMemory, VkDevice, const VkMemoryAllocateInfo*, const void*, VkDeviceMemory*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkAllocateMemory`：输入参数 `vkAllocateMemory`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `arg4`：输入参数 `const VkMemoryAllocateInfo*`。
- 参数 `arg5`：输入参数 `const void*`。
- 参数 `arg6`：输入参数 `VkDeviceMemory*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkFreeMemory, VkDevice, VkDeviceMemory, const void*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkFreeMemory`：输入参数 `vkFreeMemory`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkDeviceMemory`：输入参数 `VkDeviceMemory`。
- 参数 `arg5`：输入参数 `const void*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkBindBufferMemory, VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkBindBufferMemory`：输入参数 `vkBindBufferMemory`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkBuffer`：输入参数 `VkBuffer`。
- 参数 `VkDeviceMemory`：输入参数 `VkDeviceMemory`。
- 参数 `VkDeviceSize`：输入参数 `VkDeviceSize`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkCreateImage, VkDevice, const VkImageCreateInfo*, const void*, VkImage*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkCreateImage`：输入参数 `vkCreateImage`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `arg4`：输入参数 `const VkImageCreateInfo*`。
- 参数 `arg5`：输入参数 `const void*`。
- 参数 `arg6`：输入参数 `VkImage*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkDestroyImage, VkDevice, VkImage, const void*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkDestroyImage`：输入参数 `vkDestroyImage`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkImage`：输入参数 `VkImage`。
- 参数 `arg5`：输入参数 `const void*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkGetImageMemoryRequirements, VkDevice, VkImage, VkMemoryRequirements*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkGetImageMemoryRequirements`：输入参数 `vkGetImageMemoryRequirements`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkImage`：输入参数 `VkImage`。
- 参数 `arg5`：输入参数 `VkMemoryRequirements*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkBindImageMemory, VkDevice, VkImage, VkDeviceMemory, VkDeviceSize)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkBindImageMemory`：输入参数 `vkBindImageMemory`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkImage`：输入参数 `VkImage`。
- 参数 `VkDeviceMemory`：输入参数 `VkDeviceMemory`。
- 参数 `VkDeviceSize`：输入参数 `VkDeviceSize`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkCreateCommandPool, VkDevice, const VkCommandPoolCreateInfo*, const void*, VkCommandPool*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkCreateCommandPool`：输入参数 `vkCreateCommandPool`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `arg4`：输入参数 `const VkCommandPoolCreateInfo*`。
- 参数 `arg5`：输入参数 `const void*`。
- 参数 `arg6`：输入参数 `VkCommandPool*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkDestroyCommandPool, VkDevice, VkCommandPool, const void*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkDestroyCommandPool`：输入参数 `vkDestroyCommandPool`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkCommandPool`：输入参数 `VkCommandPool`。
- 参数 `arg5`：输入参数 `const void*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkAllocateCommandBuffers, VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkAllocateCommandBuffers`：输入参数 `vkAllocateCommandBuffers`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `arg4`：输入参数 `const VkCommandBufferAllocateInfo*`。
- 参数 `arg5`：输入参数 `VkCommandBuffer*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkFreeCommandBuffers, VkDevice, VkCommandPool, UInt32, const VkCommandBuffer*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkFreeCommandBuffers`：输入参数 `vkFreeCommandBuffers`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkCommandPool`：输入参数 `VkCommandPool`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `arg6`：输入参数 `const VkCommandBuffer*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkBeginCommandBuffer, VkCommandBuffer, const VkCommandBufferBeginInfo*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkBeginCommandBuffer`：输入参数 `vkBeginCommandBuffer`。
- 参数 `VkCommandBuffer`：输入参数 `VkCommandBuffer`。
- 参数 `arg4`：输入参数 `const VkCommandBufferBeginInfo*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkEndCommandBuffer, VkCommandBuffer)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkEndCommandBuffer`：输入参数 `vkEndCommandBuffer`。
- 参数 `VkCommandBuffer`：输入参数 `VkCommandBuffer`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkCmdPipelineBarrier, VkCommandBuffer, VkFlags, VkFlags, VkBool32, UInt32, const void*, UInt32, const void*, UInt32, const VkImageMemoryBarrier*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkCmdPipelineBarrier`：输入参数 `vkCmdPipelineBarrier`。
- 参数 `VkCommandBuffer`：输入参数 `VkCommandBuffer`。
- 参数 `VkFlags`：输入参数 `VkFlags`。
- 参数 `VkBool32`：输入参数 `VkBool32`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `arg8`：输入参数 `const void*`。
- 参数 `arg10`：输入参数 `const void*`。
- 参数 `arg12`：输入参数 `const VkImageMemoryBarrier*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkCmdClearColorImage, VkCommandBuffer, VkImage, UInt32, const VkClearColorValue*, UInt32, const VkImageSubresourceRange*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkCmdClearColorImage`：输入参数 `vkCmdClearColorImage`。
- 参数 `VkCommandBuffer`：输入参数 `VkCommandBuffer`。
- 参数 `VkImage`：输入参数 `VkImage`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `arg6`：输入参数 `const VkClearColorValue*`。
- 参数 `arg8`：输入参数 `const VkImageSubresourceRange*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkCmdCopyImageToBuffer, VkCommandBuffer, VkImage, UInt32, VkBuffer, UInt32, const VkBufferImageCopy*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkCmdCopyImageToBuffer`：输入参数 `vkCmdCopyImageToBuffer`。
- 参数 `VkCommandBuffer`：输入参数 `VkCommandBuffer`。
- 参数 `VkImage`：输入参数 `VkImage`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `VkBuffer`：输入参数 `VkBuffer`。
- 参数 `arg8`：输入参数 `const VkBufferImageCopy*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkQueueSubmit, VkQueue, UInt32, const VkSubmitInfo*, VkFence)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkQueueSubmit`：输入参数 `vkQueueSubmit`。
- 参数 `VkQueue`：输入参数 `VkQueue`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `arg5`：输入参数 `const VkSubmitInfo*`。
- 参数 `VkFence`：输入参数 `VkFence`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkQueueWaitIdle, VkQueue)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkQueueWaitIdle`：输入参数 `vkQueueWaitIdle`。
- 参数 `VkQueue`：输入参数 `VkQueue`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkCreateFence, VkDevice, const VkFenceCreateInfo*, const void*, VkFence*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkCreateFence`：输入参数 `vkCreateFence`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `arg4`：输入参数 `const VkFenceCreateInfo*`。
- 参数 `arg5`：输入参数 `const void*`。
- 参数 `arg6`：输入参数 `VkFence*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkDestroyFence, VkDevice, VkFence, const void*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkDestroyFence`：输入参数 `vkDestroyFence`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkFence`：输入参数 `VkFence`。
- 参数 `arg5`：输入参数 `const void*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkWaitForFences, VkDevice, UInt32, const VkFence*, VkBool32, UInt64)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkWaitForFences`：输入参数 `vkWaitForFences`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `arg5`：输入参数 `const VkFence*`。
- 参数 `VkBool32`：输入参数 `VkBool32`。
- 参数 `UInt64`：输入参数 `UInt64`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkResetFences, VkDevice, UInt32, const VkFence*)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkResetFences`：输入参数 `vkResetFences`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `arg5`：输入参数 `const VkFence*`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(VkResult, vkMapMemory, VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkFlags, void**)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `VkResult`：输入参数 `VkResult`。
- 参数 `vkMapMemory`：输入参数 `vkMapMemory`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkDeviceMemory`：输入参数 `VkDeviceMemory`。
- 参数 `VkDeviceSize`：输入参数 `VkDeviceSize`。
- 参数 `VkFlags`：输入参数 `VkFlags`。
- 参数 `arg8`：输入参数 `void**`。
- 返回：操作结果。
#### `VkApi::ASL_VK_FN`（方法）

```cpp
ASL_VK_FN(void, vkUnmapMemory, VkDevice, VkDeviceMemory)
```

函数 `ASL_VK_FN`：按参数完成对应操作。

- 参数 `void`：输入参数 `void`。
- 参数 `vkUnmapMemory`：输入参数 `vkUnmapMemory`。
- 参数 `VkDevice`：输入参数 `VkDevice`。
- 参数 `VkDeviceMemory`：输入参数 `VkDeviceMemory`。
- 返回：操作结果。
#### `VkApi::LoadAll`（方法）

```cpp
bool LoadAll()
```

装载全部入口；失败时记录首个缺失符号。

- 返回：成功返回 true。
#### `VkApi::Unload`（方法）

```cpp
void Unload()
```

释放 DLL 引用。

#### `ToVkFormat`（方法）

```cpp
inline Int32 ToVkFormat(Format format) noexcept
```

格式映射。

- 参数 `format`：中立格式。
- 返回：VkFormat；不支持返回 -1。
#### `VkBufferResource`（方法）

```cpp
VkBufferResource(Detail::VkApi* api, Detail::VkDevice device, Detail::VkBuffer buffer, Detail::VkDeviceMemory memory, BufferDesc desc, bool mapped, void* mappedPointer) noexcept : api(api) , device(device) , buffer(buffer) , memory(memory) , desc(desc) , hostVisible(mapped) , mappedPointer(mapped...
```

函数 `VkBufferResource`：按参数完成对应操作。

- 参数 `api`：输入参数 `api`。
- 参数 `device`：输入参数 `device`。
- 参数 `buffer`：输入参数 `buffer`。
- 参数 `memory`：输入参数 `memory`。
- 参数 `desc`：输入参数 `desc`。
- 参数 `mapped`：输入参数 `mapped`。
- 参数 `mappedPointer`：输入参数 `mappedPointer`。
- 返回：操作结果。
#### `~VkBufferResource`（方法）

```cpp
~VkBufferResource() override
```

函数 `~VkBufferResource`：按参数完成对应操作。

- 返回：操作结果。
#### `Desc`（方法）

```cpp
const BufferDesc& Desc() const noexcept override
```

函数 `Desc`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `Update`（方法）

```cpp
bool Update(const void* data, SizeType size, SizeType offset = 0) override
```

函数 `Update`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `size`：输入参数 `size`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `Handle`（方法）

```cpp
Detail::VkBuffer Handle() const noexcept
```

函数 `Handle`：按参数完成对应操作。

- 返回：操作结果。
#### `HostVisible`（方法）

```cpp
bool HostVisible() const noexcept
```

函数 `HostVisible`：按参数完成对应操作。

- 返回：操作结果。
#### `MappedPointer`（方法）

```cpp
void* MappedPointer() const noexcept
```

函数 `MappedPointer`：按参数完成对应操作。

- 返回：操作结果。
#### `api`（字段）

```cpp
Detail::VkApi* api = nullptr
```

字段 `api`：保存所属类型的状态。

#### `device`（字段）

```cpp
Detail::VkDevice device = nullptr
```

字段 `device`：保存所属类型的状态。

#### `buffer`（字段）

```cpp
Detail::VkBuffer buffer = nullptr
```

字段 `buffer`：保存所属类型的状态。

#### `memory`（字段）

```cpp
Detail::VkDeviceMemory memory = nullptr
```

字段 `memory`：保存所属类型的状态。

#### `desc`（字段）

```cpp
BufferDesc desc
```

字段 `desc`：保存所属类型的状态。

#### `hostVisible`（字段）

```cpp
bool hostVisible = false
```

字段 `hostVisible`：保存所属类型的状态。

#### `mappedPointer`（字段）

```cpp
void* mappedPointer = nullptr
```

字段 `mappedPointer`：保存所属类型的状态。

#### `VkImageResource`（类型）

```cpp
class VkImageResource final : public ITexture {
```

Vulkan 图像。

#### `VkImageResource::VkImageResource`（方法）

```cpp
VkImageResource(Detail::VkApi* api, Detail::VkDevice device, Detail::VkImage image, Detail::VkDeviceMemory memory, TextureDesc desc) noexcept : api(api) , device(device) , image(image) , memory(memory) , desc(desc)
```

构造 `VkImageResource`：按参数初始化实例。

- 参数 `api`：输入参数 `api`。
- 参数 `device`：输入参数 `device`。
- 参数 `image`：输入参数 `image`。
- 参数 `memory`：输入参数 `memory`。
- 参数 `desc`：输入参数 `desc`。
#### `VkImageResource::~VkImageResource`（方法）

```cpp
~VkImageResource() override
```

函数 `~VkImageResource`：按参数完成对应操作。

- 返回：操作结果。
#### `VkImageResource::Desc`（方法）

```cpp
const TextureDesc& Desc() const noexcept override
```

函数 `Desc`：按参数完成对应操作。

- 返回：操作结果。
#### `VkImageResource::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `VkImageResource::Handle`（方法）

```cpp
Detail::VkImage Handle() const noexcept
```

函数 `Handle`：按参数完成对应操作。

- 返回：操作结果。
#### `VkImageResource::Layout`（字段）

```cpp
UInt32 Layout = Detail::VK_IMAGE_LAYOUT_UNDEFINED
```

当前布局（用于插入正确的管线屏障）。

#### `VkCommandList`（类型）

```cpp
class VkCommandList final : public ICommandList {
```

Vulkan 命令列表（支持清除 + 回读；不支持绘制）。

#### `VkCommandList::VkCommandList`（方法）

```cpp
VkCommandList(Detail::VkApi* api, Detail::VkDevice device, Detail::VkQueue queue, Detail::VkCommandPool pool, Detail::VkFence fence) noexcept : api(api) , device(device) , queue(queue) , pool(pool) , fence(fence)
```

构造 `VkCommandList`：按参数初始化实例。

- 参数 `api`：输入参数 `api`。
- 参数 `device`：输入参数 `device`。
- 参数 `queue`：输入参数 `queue`。
- 参数 `pool`：输入参数 `pool`。
- 参数 `fence`：输入参数 `fence`。
#### `VkCommandList::NativeHandle`（方法）

```cpp
void* NativeHandle() const noexcept override
```

函数 `NativeHandle`：按参数完成对应操作。

- 返回：操作结果。
#### `VkCommandList::BeginRenderPass`（方法）

```cpp
void BeginRenderPass(const RenderPassDesc& desc) override
```

函数 `BeginRenderPass`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 返回：操作结果。
#### `VkCommandList::EndRenderPass`（方法）

```cpp
void EndRenderPass() override
```

函数 `EndRenderPass`：按参数完成对应操作。

- 返回：操作结果。
#### `VkCommandList::SetPipeline`（方法）

```cpp
void SetPipeline(IPipeline*) override
```

函数 `SetPipeline`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `IPipeline*`。
- 返回：操作结果。
#### `VkCommandList::SetViewport`（方法）

```cpp
void SetViewport(const Viewport&) override
```

设置视口（本层无管线支持，空实现）。

- 参数 `arg1`：视口矩形。
#### `VkCommandList::SetScissor`（方法）

```cpp
void SetScissor(const RectI&) override
```

函数 `SetScissor`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const RectI&`。
- 返回：操作结果。
#### `VkCommandList::SetVertexBuffer`（方法）

```cpp
void SetVertexBuffer(IBuffer*, UInt32) override
```

绑定顶点缓冲区（本层无管线支持，空实现）。

- 参数 `arg1`：缓冲区。
- 参数 `arg2`：起始槽位。
#### `VkCommandList::SetIndexBuffer`（方法）

```cpp
void SetIndexBuffer(IBuffer*, IndexFormat) override
```

函数 `SetIndexBuffer`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `IBuffer*`。
- 参数 `IndexFormat`：输入参数 `IndexFormat`。
- 返回：操作结果。
#### `VkCommandList::SetConstantBuffer`（方法）

```cpp
void SetConstantBuffer(ShaderStage, UInt32, IBuffer*) override
```

绑定常量缓冲区（本层无管线支持，空实现）。

- 参数 `arg1`：着色阶段。
- 参数 `arg2`：绑定点。
- 参数 `arg3`：缓冲区。
#### `VkCommandList::SetTexture`（方法）

```cpp
void SetTexture(ShaderStage, UInt32, ITexture*) override
```

函数 `SetTexture`：按参数完成对应操作。

- 参数 `ShaderStage`：输入参数 `ShaderStage`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `arg3`：输入参数 `ITexture*`。
- 返回：操作结果。
#### `VkCommandList::SetSampler`（方法）

```cpp
void SetSampler(ShaderStage, UInt32, const SamplerDesc&) override
```

绑定采样器（本层无管线支持，空实现）。

- 参数 `arg1`：着色阶段。
- 参数 `arg2`：绑定点。
- 参数 `arg3`：采样器描述。
#### `VkCommandList::Draw`（方法）

```cpp
void Draw(UInt32, UInt32) override
```

函数 `Draw`：按参数完成对应操作。

- 参数 `UInt32`：输入参数 `UInt32`。
- 返回：操作结果。
#### `VkCommandList::DrawIndexed`（方法）

```cpp
void DrawIndexed(UInt32, UInt32, Int32) override
```

函数 `DrawIndexed`：按参数完成对应操作。

- 参数 `UInt32`：输入参数 `UInt32`。
- 参数 `Int32`：输入参数 `Int32`。
- 返回：操作结果。
#### `VkCommandList::CopyTexture`（方法）

```cpp
void CopyTexture(ITexture*, ITexture*) override
```

函数 `CopyTexture`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `ITexture*`。
- 参数 `arg2`：输入参数 `ITexture*`。
- 返回：操作结果。
#### `VkCommandList::Flush`（方法）

```cpp
void Flush() override
```

等待队列空闲，确保此前提交的命令全部完成。

#### `VkCommandList::CopyImageToHost`（方法）

```cpp
bool CopyImageToHost(VkImageResource* image, std::vector<UInt8>& pixels)
```

把图像内容拷回主机内存并翻正行序。

- 参数 `image`：源图像。
- 参数 `pixels`：输出。
- 返回：成功返回 true。
#### `VkCommandList::BindPhysicalDevice`（方法）

```cpp
void BindPhysicalDevice(Detail::VkPhysicalDevice value) noexcept
```

注入物理设备（用于查询内存类型）。

#### `VulkanDevice`（类型）

```cpp
class VulkanDevice final : public IGraphicsDevice {
```

Vulkan 设备。

#### `VulkanDevice::VulkanDevice`（方法）

```cpp
VulkanDevice(Detail::VkApi api, Detail::VkInstance instance, Detail::VkPhysicalDevice physical, Detail::VkDevice device, Detail::VkQueue queue, Detail::VkCommandPool pool, Detail::VkFence fence, UInt32 queueFamily, AdapterInfo info) noexcept : api(std::move(api)) , instance(instance) , physical(p...
```

构造 `VulkanDevice`：按参数初始化实例。

- 参数 `api`：输入参数 `api`。
- 参数 `instance`：输入参数 `instance`。
- 参数 `physical`：输入参数 `physical`。
- 参数 `device`：输入参数 `device`。
- 参数 `queue`：输入参数 `queue`。
- 参数 `pool`：输入参数 `pool`。
- 参数 `fence`：输入参数 `fence`。
- 参数 `queueFamily`：输入参数 `queueFamily`。
- 参数 `info`：输入参数 `info`。
#### `VulkanDevice::~VulkanDevice`（方法）

```cpp
~VulkanDevice() override
```

函数 `~VulkanDevice`：按参数完成对应操作。

- 返回：操作结果。
#### `VulkanDevice::Info`（方法）

```cpp
const AdapterInfo& Info() const noexcept override
```

函数 `Info`：按参数完成对应操作。

- 返回：操作结果。
#### `VulkanDevice::BackendName`（方法）

```cpp
const char* BackendName() const noexcept override
```

函数 `BackendName`：按参数完成对应操作。

- 返回：操作结果。
#### `VulkanDevice::Language`（方法）

```cpp
ShaderLanguage Language() const noexcept override
```

函数 `Language`：按参数完成对应操作。

- 返回：操作结果。
#### `VulkanDevice::CreateBuffer`（方法）

```cpp
Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) override
```

函数 `CreateBuffer`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 参数 `initialData`：输入参数 `initialData`。
- 返回：操作结果。
#### `VulkanDevice::CreateTexture`（方法）

```cpp
Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData = nullptr) override
```

函数 `CreateTexture`：按参数完成对应操作。

- 参数 `desc`：输入参数 `desc`。
- 参数 `initialData`：输入参数 `initialData`。
- 返回：操作结果。
#### `VulkanDevice::CreateShader`（方法）

```cpp
Ref<IShader> CreateShader(ShaderStage, const void*, SizeType) override
```

函数 `CreateShader`：按参数完成对应操作。

- 参数 `ShaderStage`：输入参数 `ShaderStage`。
- 参数 `arg2`：输入参数 `const void*`。
- 参数 `SizeType`：输入参数 `SizeType`。
- 返回：操作结果。
#### `VulkanDevice::CompileShader`（方法）

```cpp
Ref<IShader> CompileShader(ShaderStage, const char*, const char*, const char*, String*) override
```

函数 `CompileShader`：按参数完成对应操作。

- 参数 `ShaderStage`：输入参数 `ShaderStage`。
- 参数 `arg2`：输入参数 `const char*`。
- 参数 `arg3`：输入参数 `const char*`。
- 参数 `arg4`：输入参数 `const char*`。
- 参数 `arg5`：输入参数 `String*`。
- 返回：操作结果。
#### `VulkanDevice::CreatePipeline`（方法）

```cpp
Ref<IPipeline> CreatePipeline(const PipelineDesc&) override
```

函数 `CreatePipeline`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const PipelineDesc&`。
- 返回：操作结果。
#### `VulkanDevice::CreateCommandList`（方法）

```cpp
Ref<ICommandList> CreateCommandList() override
```

函数 `CreateCommandList`：按参数完成对应操作。

- 返回：操作结果。
#### `VulkanDevice::CreateSwapChain`（方法）

```cpp
Ref<ISwapChain> CreateSwapChain(void*, UInt32, UInt32) override
```

函数 `CreateSwapChain`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `void*`。
- 参数 `UInt32`：输入参数 `UInt32`。
- 返回：操作结果。
#### `VulkanDevice::ReadTexture`（方法）

```cpp
bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override
```

函数 `ReadTexture`：按参数完成对应操作。

- 参数 `texture`：输入参数 `texture`。
- 参数 `pixels`：输入参数 `pixels`。
- 返回：操作结果。
#### `VulkanDevice::WaitForIdle`（方法）

```cpp
void WaitForIdle() override
```

函数 `WaitForIdle`：按参数完成对应操作。

- 返回：操作结果。
#### `VulkanDevice::NativeHandleDevice`（方法）

```cpp
void* NativeHandleDevice() const noexcept
```

原生设备句柄。

- 返回：句柄。
#### `CreateVulkanDevice`（方法）

```cpp
inline Ref<IGraphicsDevice> CreateVulkanDevice(const DeviceCreateOptions& options, String* errorText = nullptr)
```

创建 Vulkan 设备。

- 参数 `options`：创建参数。
- 参数 `errorText`：失败原因。
- 返回：设备；失败返回空。