#pragma once

// ============================================================================
//  ASL/Numerics/Geometry.h
//  二维 / 三维几何类型（对应 System.Numerics 的 Vector2/3/4、Quaternion、
//  Matrix3x2、Matrix4x4、Plane）
//
//  约定
//  --------------------------------------------------------------------------
//  * 向量按"行向量"约定参与矩阵变换（与 .NET 相同）：
//        v' = v * M，平移在 M41/M42/M43 上；
//  * 角度单位为弧度；坐标系默认右手系（与 .NET 的 CreateLookAt 等一致），
//    带 LeftHanded 后缀的工厂方法用于左手系；
//  * 矩阵 / 四元数的字段名与 .NET 完全一致（M11..M44、X/Y/Z/W），
//    方便把文档里的公式直接搬过来；
//  * 所有类型都是平凡可拷贝的 POD，可以放进向量、memcpy 到 GPU 缓冲。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>

namespace ASL::Numerics
{
    struct Vector2;
    struct Vector3;
    struct Vector4;
    struct Quaternion;
    struct Matrix3x2;
    struct Matrix4x4;

    // ========================================================================
    //  Vector2
    // ========================================================================
    /// <summary>类型 <c>Vector2</c>：职责与用法见下列公开成员。</summary>
    struct Vector2
    {
        /// <summary>向量在 X 轴（水平方向）上的分量，单精度浮点；坐标系为库的默认二维笛卡尔系。</summary>
        float X;
        /// <summary>向量在 Y 轴（垂直方向）上的分量，单精度浮点。</summary>
        float Y;

        /// <summary>构造零向量 (0, 0)。各分量确定为零，可作为累加初值或空位置使用；constexpr，可在编译期构造。</summary>
        constexpr Vector2() noexcept : X(0.0f), Y(0.0f) {}
        /// <summary>用给定的 X、Y 分量构造二维向量，分量即笛卡尔坐标，无单位约束（由调用方约定是位置、方向还是纹理坐标）。</summary>
        /// <param name="x">X 轴分量，可为任意有限或无穷浮点值。</param>
        /// <param name="y">Y 轴分量，可为任意有限或无穷浮点值。</param>
        constexpr Vector2(float x, float y) noexcept : X(x), Y(y) {}

        /// <summary>返回零向量 (0, 0)，各分量皆为零；常作为归一化失败时的退化返回值。</summary>
        /// <returns>分量为 (0, 0) 的常量向量。</returns>
        [[nodiscard]] static constexpr Vector2 Zero() noexcept { return Vector2(0.0f, 0.0f); }
        /// <summary>返回各分量均为 1 的向量 (1, 1)，常用于按分量缩放的乘数。</summary>
        /// <returns>分量为 (1, 1) 的常量向量。</returns>
        [[nodiscard]] static constexpr Vector2 One() noexcept { return Vector2(1.0f, 1.0f); }
        /// <summary>返回 X 轴单位向量 (1, 0)，长度为 1，可作为水平基向量。</summary>
        /// <returns>分量为 (1, 0) 的常量单位向量。</returns>
        [[nodiscard]] static constexpr Vector2 UnitX() noexcept { return Vector2(1.0f, 0.0f); }
        /// <summary>返回 Y 轴单位向量 (0, 1)，长度为 1，可作为垂直基向量。</summary>
        /// <returns>分量为 (0, 1) 的常量单位向量。</returns>
        [[nodiscard]] static constexpr Vector2 UnitY() noexcept { return Vector2(0.0f, 1.0f); }

        /// <summary>返回向量长度的平方（X²+Y²），避免开方，常用于距离比较与规范化前的判定。退化情形：零向量返回 0。</summary>
        /// <returns>非负的长度平方；零向量为 0，溢出时为无穷大。</returns>
        [[nodiscard]] float LengthSquared() const noexcept { return X * X + Y * Y; }
        /// <summary>返回欧几里得长度 √(X²+Y²)，采用标准 sqrt。退化情形：零向量长度为 0。</summary>
        /// <returns>非负长度；零向量返回 0。</returns>
        [[nodiscard]] float Length() const noexcept { return std::sqrt(LengthSquared()); }

        /// <summary>计算两个二维向量的点积（内积），结果等于两者长度乘积再乘夹角余弦。几何上可用于判断垂直（点积为 0）与同向/反向。</summary>
        /// <param name="left">第一个向量，可为任意方向。</param>
        /// <param name="right">第二个向量，可为任意方向。</param>
        /// <returns>点积标量：大于 0 表示夹角小于 90°，等于 0 表示垂直，小于 0 表示夹角大于 90°。</returns>
        [[nodiscard]] static float Dot(const Vector2& left, const Vector2& right) noexcept
        {
            return left.X * right.X + left.Y * right.Y;
        }

        /// <summary>计算两点之间的欧几里得距离，等价于 (left-right) 的长度。适合需要真实距离（含开方）的场合。</summary>
        /// <param name="left">第一个点的坐标。</param>
        /// <param name="right">第二个点的坐标。</param>
        /// <returns>非负距离；两点重合时为 0。若只想比较远近应使用 DistanceSquared 避免开方。</returns>
        [[nodiscard]] static float Distance(const Vector2& left, const Vector2& right) noexcept
        {
            return (left - right).Length();
        }

        /// <summary>返回两点间距离的平方，避免开方运算。用于距离排序、半径比较等只需相对大小的场景。</summary>
        /// <param name="left">第一个点的坐标。</param>
        /// <param name="right">第二个点的坐标。</param>
        /// <returns>非负的距离平方；两点重合时为 0。</returns>
        [[nodiscard]] static float DistanceSquared(const Vector2& left, const Vector2& right) noexcept
        {
            return (left - right).LengthSquared();
        }

        /// <summary>把向量归一化为长度 1 的单位向量，保持方向不变。退化情形：零向量无法定义方向，返回 Zero() 而非除零。</summary>
        /// <returns>单位向量；若原向量长度为 0 则返回零向量 (0, 0)。</returns>
        [[nodiscard]] Vector2 Normalize() const noexcept
        {
            float length = Length();
            return length > 0.0f ? Vector2(X / length, Y / length) : Vector2::Zero();
        }

        /// <summary>按分量在两向量之间做线性插值（a + (b-a)*amount）。amount 为 0 精确返回 a，为 1 精确返回 b，中间值按比例混合；不做夹取，超出范围会外插。</summary>
        /// <param name="a">插值起点，对应 amount=0。</param>
        /// <param name="b">插值终点，对应 amount=1。</param>
        /// <param name="amount">插值权重，通常在 [0, 1] 内；可超出以实现外插。</param>
        /// <returns>各分量分别插值得到的向量。</returns>
        [[nodiscard]] static Vector2 Lerp(const Vector2& a, const Vector2& b, float amount) noexcept
        {
            return Vector2(a.X + (b.X - a.X) * amount, a.Y + (b.Y - a.Y) * amount);
        }

        /// <summary>对两个向量逐分量取较小值，用于把点限制在矩形区域的左下边界。</summary>
        /// <param name="a">第一个向量。</param>
        /// <param name="b">第二个向量。</param>
        /// <returns>各分量均为两者对应分量较小者的向量。</returns>
        [[nodiscard]] static Vector2 Min(const Vector2& a, const Vector2& b) noexcept
        {
            return Vector2(a.X < b.X ? a.X : b.X, a.Y < b.Y ? a.Y : b.Y);
        }

        /// <summary>对两个向量逐分量取较大值，用于把点限制在矩形区域的右上边界。</summary>
        /// <param name="a">第一个向量。</param>
        /// <param name="b">第二个向量。</param>
        /// <returns>各分量均为两者对应分量较大者的向量。</returns>
        [[nodiscard]] static Vector2 Max(const Vector2& a, const Vector2& b) noexcept
        {
            return Vector2(a.X > b.X ? a.X : b.X, a.Y > b.Y ? a.Y : b.Y);
        }

        /// <summary>对向量各分量取绝对值，常用于求包围盒尺寸或忽略符号的差异度量。</summary>
        /// <param name="value">输入向量，分量可为负。</param>
        /// <returns>各分量均非负的向量。</returns>
        [[nodiscard]] static Vector2 Abs(const Vector2& value) noexcept
        {
            return Vector2(std::fabs(value.X), std::fabs(value.Y));
        }

        /// <summary>用 3×2 仿射矩阵变换二维点（行向量约定 v' = v·M，含平移）。矩阵第三行的 M31/M32 为平移量；注意与 TransformNormal 的区别在于本函数包含平移。</summary>
        /// <param name="position">待变换的点坐标。</param>
        /// <param name="matrix">2D 仿射变换矩阵，按行向量约定解释。</param>
        /// <returns>变换后的点坐标；若矩阵为单位矩阵则结果不变。</returns>
        [[nodiscard]] static Vector2 Transform(const Vector2& position, const Matrix3x2& matrix) noexcept;

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector2 operator+(const Vector2& other) const noexcept
        {
            return Vector2(X + other.X, Y + other.Y);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector2 operator-(const Vector2& other) const noexcept
        {
            return Vector2(X - other.X, Y - other.Y);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="scalar">输入参数 <c>scalar</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector2 operator*(float scalar) const noexcept
        {
            return Vector2(X * scalar, Y * scalar);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="scalar">输入参数 <c>scalar</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector2 operator/(float scalar) const noexcept
        {
            return Vector2(X / scalar, Y / scalar);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector2 operator-() const noexcept { return Vector2(-X, -Y); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Vector2& other) const noexcept
        {
            return X == other.X && Y == other.Y;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Vector2& other) const noexcept { return !(*this == other); }

        /// <summary>把向量格式化为 "&lt;X, Y&gt;" 的可读字符串，分量以双精度输出以保留精度。用于调试与日志，非本地化。</summary>
        /// <returns>形如 "&lt;1, 2&gt;" 的字符串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("<");
            builder.Append(static_cast<double>(X));
            builder.Append(", ");
            builder.Append(static_cast<double>(Y));
            builder.Append(">");
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  Vector3
    // ========================================================================
    /// <summary>类型 <c>Vector3</c>：职责与用法见下列公开成员。</summary>
    struct Vector3
    {
        /// <summary>向量的 X 分量，对应默认右手系中的水平轴，单精度浮点。</summary>
        float X;
        /// <summary>向量的 Y 分量，对应默认右手系中的垂直轴，单精度浮点。</summary>
        float Y;
        /// <summary>向量的 Z 分量，对应默认右手系中的深度轴；在右手系中相机默认看向 -Z。</summary>
        float Z;

        /// <summary>构造零向量 (0, 0, 0)。constexpr，可在编译期使用；常作为累加初值或退化返回值。</summary>
        constexpr Vector3() noexcept : X(0.0f), Y(0.0f), Z(0.0f) {}
        /// <summary>用给定的 X、Y、Z 分量构造三维向量，分量即笛卡尔坐标，无单位约束（由调用方约定为位置、方向或法线等）。</summary>
        /// <param name="x">X 轴分量，可为任意浮点值。</param>
        /// <param name="y">Y 轴分量，可为任意浮点值。</param>
        /// <param name="z">Z 轴分量，可为任意浮点值。</param>
        constexpr Vector3(float x, float y, float z) noexcept : X(x), Y(y), Z(z) {}

        /// <summary>返回零向量 (0, 0, 0)，各分量皆为零；常用于归一化退化情形的返回值。</summary>
        /// <returns>分量为 (0, 0, 0) 的常量向量。</returns>
        [[nodiscard]] static constexpr Vector3 Zero() noexcept { return Vector3(0.0f, 0.0f, 0.0f); }
        /// <summary>返回各分量均为 1 的向量 (1, 1, 1)，常用作按分量缩放的统一乘数。</summary>
        /// <returns>分量为 (1, 1, 1) 的常量向量。</returns>
        [[nodiscard]] static constexpr Vector3 One() noexcept { return Vector3(1.0f, 1.0f, 1.0f); }
        /// <summary>返回 X 轴单位向量 (1, 0, 0)，长度为 1，右手系中的水平基向量。</summary>
        /// <returns>分量为 (1, 0, 0) 的常量单位向量。</returns>
        [[nodiscard]] static constexpr Vector3 UnitX() noexcept { return Vector3(1.0f, 0.0f, 0.0f); }
        /// <summary>返回 Y 轴单位向量 (0, 1, 0)，长度为 1，右手系中的垂直基向量。</summary>
        /// <returns>分量为 (0, 1, 0) 的常量单位向量。</returns>
        [[nodiscard]] static constexpr Vector3 UnitY() noexcept { return Vector3(0.0f, 1.0f, 0.0f); }
        /// <summary>返回 Z 轴单位向量 (0, 0, 1)，长度为 1，右手系中的深度基向量。</summary>
        /// <returns>分量为 (0, 0, 1) 的常量单位向量。</returns>
        [[nodiscard]] static constexpr Vector3 UnitZ() noexcept { return Vector3(0.0f, 0.0f, 1.0f); }

        /// <summary>返回向量长度的平方（X²+Y²+Z²），避免开方，用于长度比较与归一化判定。退化情形：零向量返回 0。</summary>
        /// <returns>非负的长度平方；零向量为 0。</returns>
        [[nodiscard]] float LengthSquared() const noexcept { return X * X + Y * Y + Z * Z; }
        /// <summary>返回欧几里得长度 √(X²+Y²+Z²)。退化情形：零向量长度为 0。</summary>
        /// <returns>非负长度；零向量返回 0。</returns>
        [[nodiscard]] float Length() const noexcept { return std::sqrt(LengthSquared()); }

        /// <summary>计算两个三维向量的点积，等于长度乘积乘夹角余弦；可用于判定垂直、同向或反向，也是平面方程与投影运算的基础。</summary>
        /// <param name="left">第一个向量。</param>
        /// <param name="right">第二个向量。</param>
        /// <returns>点积标量：大于 0 夹角小于 90°，为 0 垂直，小于 0 夹角大于 90°。</returns>
        [[nodiscard]] static float Dot(const Vector3& left, const Vector3& right) noexcept
        {
            return left.X * right.X + left.Y * right.Y + left.Z * right.Z;
        }

        /// <summary>计算两个向量的叉积，结果同时垂直于两者，方向遵循右手定则（右手系）。退化情形：两向量平行（含共线的零向量）时结果必为零向量，因为 sin(0)=0。</summary>
        /// <param name="left">第一个向量。</param>
        /// <param name="right">第二个向量。</param>
        /// <returns>垂直向量，其长度等于两向量长度与夹角正弦的乘积；平行或任一为零时返回零向量。</returns>
        [[nodiscard]] static Vector3 Cross(const Vector3& left, const Vector3& right) noexcept
        {
            return Vector3(left.Y * right.Z - left.Z * right.Y,
                           left.Z * right.X - left.X * right.Z,
                           left.X * right.Y - left.Y * right.X);
        }

        /// <summary>计算三维空间中两点间的欧几里得距离，等价于 (left-right) 的长度。需要真实距离（含开方）时使用。</summary>
        /// <param name="left">第一个点的坐标。</param>
        /// <param name="right">第二个点的坐标。</param>
        /// <returns>非负距离；两点重合时为 0。仅比较远近时优先用 DistanceSquared。</returns>
        [[nodiscard]] static float Distance(const Vector3& left, const Vector3& right) noexcept
        {
            return (left - right).Length();
        }

        /// <summary>返回两点间距离的平方，避免开方；适合距离排序、剔除半径比较等场景。</summary>
        /// <param name="left">第一个点的坐标。</param>
        /// <param name="right">第二个点的坐标。</param>
        /// <returns>非负的距离平方；两点重合时为 0。</returns>
        [[nodiscard]] static float DistanceSquared(const Vector3& left, const Vector3& right) noexcept
        {
            return (left - right).LengthSquared();
        }

        /// <summary>把向量归一化为长度 1 的单位向量，保持方向。退化情形：零向量方向未定义，返回 Zero() 而非除零。</summary>
        /// <returns>单位向量；原向量长度为 0 时返回零向量。</returns>
        [[nodiscard]] Vector3 Normalize() const noexcept
        {
            float length = Length();
            return length > 0.0f ? Vector3(X / length, Y / length, Z / length) : Vector3::Zero();
        }

        /// <summary>Normalize 的静态重载，对给定向量求单位向量，语义与实例版本一致。</summary>
        /// <param name="value">待归一化的向量；零向量返回 Zero()。</param>
        /// <returns>单位向量，或零向量（输入为零时）。</returns>
        [[nodiscard]] static Vector3 Normalize(const Vector3& value) noexcept
        {
            return value.Normalize();
        }

        /// <summary>按分量在两向量间做线性插值（a + (b-a)*amount）。amount=0 返回 a，=1 返回 b；不夹取，超出区间可外插。</summary>
        /// <param name="a">插值起点，对应 amount=0。</param>
        /// <param name="b">插值终点，对应 amount=1。</param>
        /// <param name="amount">插值权重，通常位于 [0, 1]。</param>
        /// <returns>各分量分别插值得到的向量。</returns>
        [[nodiscard]] static Vector3 Lerp(const Vector3& a, const Vector3& b, float amount) noexcept
        {
            return Vector3(a.X + (b.X - a.X) * amount,
                           a.Y + (b.Y - a.Y) * amount,
                           a.Z + (b.Z - a.Z) * amount);
        }

        /// <summary>对两个向量逐分量取较小值，用于构造包围盒的最小角点。</summary>
        /// <param name="a">第一个向量。</param>
        /// <param name="b">第二个向量。</param>
        /// <returns>各分量为对应分量较小者的向量。</returns>
        [[nodiscard]] static Vector3 Min(const Vector3& a, const Vector3& b) noexcept
        {
            return Vector3(a.X < b.X ? a.X : b.X, a.Y < b.Y ? a.Y : b.Y, a.Z < b.Z ? a.Z : b.Z);
        }

        /// <summary>对两个向量逐分量取较大值，用于构造包围盒的最大角点。</summary>
        /// <param name="a">第一个向量。</param>
        /// <param name="b">第二个向量。</param>
        /// <returns>各分量为对应分量较大者的向量。</returns>
        [[nodiscard]] static Vector3 Max(const Vector3& a, const Vector3& b) noexcept
        {
            return Vector3(a.X > b.X ? a.X : b.X, a.Y > b.Y ? a.Y : b.Y, a.Z > b.Z ? a.Z : b.Z);
        }

        /// <summary>对向量各分量取绝对值，常用于求包围盒尺寸或忽略符号的差异度量。</summary>
        /// <param name="value">输入向量，分量可为负。</param>
        /// <returns>各分量均非负的向量。</returns>
        [[nodiscard]] static Vector3 Abs(const Vector3& value) noexcept
        {
            return Vector3(std::fabs(value.X), std::fabs(value.Y), std::fabs(value.Z));
        }

        /// <summary>把向量逐分量限制在 [min, max] 区间内，用于约束点到轴对齐包围盒中。约定 min 的各分量不大于 max，否则结果未定义。</summary>
        /// <param name="value">待夹取的值。</param>
        /// <param name="min">各轴下界。</param>
        /// <param name="max">各轴上界，应逐分量不小于 min。</param>
        /// <returns>各分量均在对应上下界内的向量。</returns>
        [[nodiscard]] static Vector3 Clamp(const Vector3& value, const Vector3& min, const Vector3& max) noexcept
        {
            return Vector3(value.X < min.X ? min.X : (value.X > max.X ? max.X : value.X),
                           value.Y < min.Y ? min.Y : (value.Y > max.Y ? max.Y : value.Y),
                           value.Z < min.Z ? min.Z : (value.Z > max.Z ? max.Z : value.Z));
        }

        /// <summary>用 4×4 矩阵变换三维点（行向量约定 v'=v·M），包含平移。实现中按 w 分量做透视除法：当 w 非 0 且非 1 时把结果除以 w。</summary>
        /// <param name="position">待变换的点坐标（w 隐含为 1）。</param>
        /// <param name="matrix">变换矩阵，其 M41/M42/M43 为平移项。</param>
        /// <returns>变换后的点；w=1 时即为仿射变换结果。</returns>
        [[nodiscard]] static Vector3 Transform(const Vector3& position, const Matrix4x4& matrix) noexcept;

        /// <summary>用矩阵的左上 3×3 部分变换法线，忽略平移项（法线是方向而非位置）。注意非等比缩放下直接用此函数会产生偏差，严格做法应使用逆转置矩阵。</summary>
        /// <param name="normal">待变换的法线方向，无需为单位向量。</param>
        /// <param name="matrix">变换矩阵，仅其旋转/缩放部分参与。</param>
        /// <returns>变换后的法线方向，通常需再归一化。</returns>
        [[nodiscard]] static Vector3 TransformNormal(const Vector3& normal, const Matrix4x4& matrix) noexcept;

        /// <summary>用四元数表示的旋转变换点，等价于先把四元数转成旋转矩阵再做点变换，无平移。</summary>
        /// <param name="position">待旋转的点坐标。</param>
        /// <param name="rotation">表示旋转的四元数，理想情况为单位四元数；非单位时结果包含缩放。</param>
        /// <returns>绕原点旋转后的点坐标。</returns>
        [[nodiscard]] static Vector3 Transform(const Vector3& position, const Quaternion& rotation) noexcept;

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector3 operator+(const Vector3& other) const noexcept
        {
            return Vector3(X + other.X, Y + other.Y, Z + other.Z);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector3 operator-(const Vector3& other) const noexcept
        {
            return Vector3(X - other.X, Y - other.Y, Z - other.Z);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="scalar">输入参数 <c>scalar</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector3 operator*(float scalar) const noexcept
        {
            return Vector3(X * scalar, Y * scalar, Z * scalar);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="scalar">输入参数 <c>scalar</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector3 operator/(float scalar) const noexcept
        {
            return Vector3(X / scalar, Y / scalar, Z / scalar);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector3 operator-() const noexcept { return Vector3(-X, -Y, -Z); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Vector3& operator+=(const Vector3& other) noexcept
        {
            X += other.X;
            Y += other.Y;
            Z += other.Z;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Vector3& operator-=(const Vector3& other) noexcept
        {
            X -= other.X;
            Y -= other.Y;
            Z -= other.Z;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="scalar">输入参数 <c>scalar</c>。</param>
        /// <returns>操作结果。</returns>
        Vector3& operator*=(float scalar) noexcept
        {
            X *= scalar;
            Y *= scalar;
            Z *= scalar;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Vector3& other) const noexcept
        {
            return X == other.X && Y == other.Y && Z == other.Z;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Vector3& other) const noexcept { return !(*this == other); }

        /// <summary>把向量格式化为 "&lt;X, Y, Z&gt;" 的可读字符串，分量以双精度输出。用于调试与日志。</summary>
        /// <returns>形如 "&lt;1, 2, 3&gt;" 的字符串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("<");
            builder.Append(static_cast<double>(X));
            builder.Append(", ");
            builder.Append(static_cast<double>(Y));
            builder.Append(", ");
            builder.Append(static_cast<double>(Z));
            builder.Append(">");
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  Vector4
    // ========================================================================
    /// <summary>类型 <c>Vector4</c>：职责与用法见下列公开成员。</summary>
    struct Vector4
    {
        /// <summary>向量的 X 分量；作为齐次坐标时对应 x/w，作为颜色时对应红通道。</summary>
        float X;
        /// <summary>向量的 Y 分量；作为齐次坐标时对应 y/w，作为颜色时对应绿通道。</summary>
        float Y;
        /// <summary>向量的 Z 分量；作为齐次坐标时对应 z/w，作为颜色时对应蓝通道。</summary>
        float Z;
        /// <summary>向量的 W 分量；语义取决于用途：齐次坐标为缩放因子（点通常取 1、方向取 0），颜色为 alpha，也可作通用第四分量。</summary>
        float W;

        /// <summary>构造四分量全为 0 的向量 (0, 0, 0, 0)。constexpr，可作为累加初值。</summary>
        constexpr Vector4() noexcept : X(0.0f), Y(0.0f), Z(0.0f), W(0.0f) {}
        /// <summary>用四个分量直接构造四维向量，各分量含义由调用方约定（位置/方向齐次坐标或 RGBA）。</summary>
        /// <param name="x">X 分量。</param>
        /// <param name="y">Y 分量。</param>
        /// <param name="z">Z 分量。</param>
        /// <param name="w">W 分量，齐次坐标中 1 表示点、0 表示方向。</param>
        constexpr Vector4(float x, float y, float z, float w) noexcept : X(x), Y(y), Z(z), W(w) {}
        /// <summary>用三维向量加一个 W 分量构造四维向量，常用于把三维位置 (x,y,z,1) 或方向 (x,y,z,0) 提升为齐次坐标。</summary>
        /// <param name="value">提供 X/Y/Z 的三维向量。</param>
        /// <param name="w">W 分量，1 表示点、0 表示方向。</param>
        constexpr Vector4(const Vector3& value, float w) noexcept : X(value.X), Y(value.Y), Z(value.Z), W(w) {}

        /// <summary>返回零向量 (0, 0, 0, 0)，各分量皆为零。</summary>
        /// <returns>分量为 (0, 0, 0, 0) 的常量向量。</returns>
        [[nodiscard]] static constexpr Vector4 Zero() noexcept { return Vector4(0.0f, 0.0f, 0.0f, 0.0f); }
        /// <summary>返回各分量均为 1 的向量 (1, 1, 1, 1)。</summary>
        /// <returns>分量为 (1, 1, 1, 1) 的常量向量。</returns>
        [[nodiscard]] static constexpr Vector4 One() noexcept { return Vector4(1.0f, 1.0f, 1.0f, 1.0f); }
        /// <summary>返回 X 轴单位向量 (1, 0, 0, 0)。</summary>
        /// <returns>分量为 (1, 0, 0, 0) 的常量单位向量。</returns>
        [[nodiscard]] static constexpr Vector4 UnitX() noexcept { return Vector4(1.0f, 0.0f, 0.0f, 0.0f); }
        /// <summary>返回 Y 轴单位向量 (0, 1, 0, 0)。</summary>
        /// <returns>分量为 (0, 1, 0, 0) 的常量单位向量。</returns>
        [[nodiscard]] static constexpr Vector4 UnitY() noexcept { return Vector4(0.0f, 1.0f, 0.0f, 0.0f); }
        /// <summary>返回 Z 轴单位向量 (0, 0, 1, 0)。</summary>
        /// <returns>分量为 (0, 0, 1, 0) 的常量单位向量。</returns>
        [[nodiscard]] static constexpr Vector4 UnitZ() noexcept { return Vector4(0.0f, 0.0f, 1.0f, 0.0f); }
        /// <summary>返回 W 轴单位向量 (0, 0, 0, 1)，齐次坐标中表示缩放因子为 1。</summary>
        /// <returns>分量为 (0, 0, 0, 1) 的常量单位向量。</returns>
        [[nodiscard]] static constexpr Vector4 UnitW() noexcept { return Vector4(0.0f, 0.0f, 0.0f, 1.0f); }

        /// <summary>返回四分量长度的平方（X²+Y²+Z²+W²），避免开方。退化情形：零向量为 0。</summary>
        /// <returns>非负的长度平方。</returns>
        [[nodiscard]] float LengthSquared() const noexcept { return X * X + Y * Y + Z * Z + W * W; }
        /// <summary>返回四分量的欧几里得长度 √(X²+Y²+Z²+W²)。退化情形：零向量长度为 0。</summary>
        /// <returns>非负长度；零向量返回 0。</returns>
        [[nodiscard]] float Length() const noexcept { return std::sqrt(LengthSquared()); }

        /// <summary>计算两个四维向量的点积，含 W 分量；几何上可判定四维夹角，图形中常用于齐次坐标的点积运算。</summary>
        /// <param name="left">第一个向量。</param>
        /// <param name="right">第二个向量。</param>
        /// <returns>点积标量：为 0 表示四维正交。</returns>
        [[nodiscard]] static float Dot(const Vector4& left, const Vector4& right) noexcept
        {
            return left.X * right.X + left.Y * right.Y + left.Z * right.Z + left.W * right.W;
        }

        /// <summary>把四分向量归一化为长度 1，保持方向。退化情形：零向量返回 Zero() 而非除零。</summary>
        /// <returns>单位向量；原向量长度为 0 时返回零向量。</returns>
        [[nodiscard]] Vector4 Normalize() const noexcept
        {
            float length = Length();
            return length > 0.0f ? Vector4(X / length, Y / length, Z / length, W / length)
                                 : Vector4::Zero();
        }

        /// <summary>按分量在两向量间做线性插值（a + (b-a)*amount），含 W 分量。amount=0 返回 a，=1 返回 b；不夹取。</summary>
        /// <param name="a">插值起点，对应 amount=0。</param>
        /// <param name="b">插值终点，对应 amount=1。</param>
        /// <param name="amount">插值权重，通常位于 [0, 1]。</param>
        /// <returns>四个分量分别插值得到的向量。</returns>
        [[nodiscard]] static Vector4 Lerp(const Vector4& a, const Vector4& b, float amount) noexcept
        {
            return Vector4(a.X + (b.X - a.X) * amount, a.Y + (b.Y - a.Y) * amount,
                           a.Z + (b.Z - a.Z) * amount, a.W + (b.W - a.W) * amount);
        }

        /// <summary>用 4×4 矩阵变换四维向量（行向量约定 v'=v·M），四个分量都参与运算，不做透视除法（与 Vector3::Transform 不同）。适合齐次坐标与法线的完整变换。</summary>
        /// <param name="vector">待变换的四维向量，各分量含义由调用方约定。</param>
        /// <param name="matrix">4×4 变换矩阵。</param>
        /// <returns>变换后的四维向量。</returns>
        [[nodiscard]] static Vector4 Transform(const Vector4& vector, const Matrix4x4& matrix) noexcept;

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector4 operator+(const Vector4& other) const noexcept
        {
            return Vector4(X + other.X, Y + other.Y, Z + other.Z, W + other.W);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector4 operator-(const Vector4& other) const noexcept
        {
            return Vector4(X - other.X, Y - other.Y, Z - other.Z, W - other.W);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="scalar">输入参数 <c>scalar</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector4 operator*(float scalar) const noexcept
        {
            return Vector4(X * scalar, Y * scalar, Z * scalar, W * scalar);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="scalar">输入参数 <c>scalar</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Vector4 operator/(float scalar) const noexcept
        {
            return Vector4(X / scalar, Y / scalar, Z / scalar, W / scalar);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Vector4& other) const noexcept
        {
            return X == other.X && Y == other.Y && Z == other.Z && W == other.W;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Vector4& other) const noexcept { return !(*this == other); }
    };

    // ========================================================================
    //  Quaternion
    // ========================================================================
    /// <summary>类型 <c>Quaternion</c>：职责与用法见下列公开成员。</summary>
    struct Quaternion
    {
        /// <summary>四元数的虚部 X 分量，与 Y/Z 一起编码旋转轴方向（轴乘以半角正弦）。</summary>
        float X;
        /// <summary>四元数的虚部 Y 分量。</summary>
        float Y;
        /// <summary>四元数的虚部 Z 分量。</summary>
        float Z;
        /// <summary>四元数的实部 W 分量，等于旋转半角的余弦；单位四元数要求 X²+Y²+Z²+W²=1。</summary>
        float W;

        /// <summary>构造 (0, 0, 0, 0) 四元数。注意这既不是单位四元数也不代表任何旋转，常作为待赋值的占位；需要单位旋转请用 Identity()。</summary>
        constexpr Quaternion() noexcept : X(0.0f), Y(0.0f), Z(0.0f), W(0.0f) {}
        /// <summary>用四个分量直接构造四元数。调用方应保证表示旋转时满足单位长度约束，否则先调用 Normalize()。</summary>
        /// <param name="x">虚部 X 分量。</param>
        /// <param name="y">虚部 Y 分量。</param>
        /// <param name="z">虚部 Z 分量。</param>
        /// <param name="w">实部 W 分量。</param>
        constexpr Quaternion(float x, float y, float z, float w) noexcept : X(x), Y(y), Z(z), W(w) {}
        /// <summary>用三维虚部向量与实部标量构造四元数，常见于从轴角或矩阵提取的结果。</summary>
        /// <param name="vector">虚部 (X, Y, Z)，编码旋转轴与半角正弦。</param>
        /// <param name="w">实部，旋转半角的余弦。</param>
        constexpr Quaternion(const Vector3& vector, float w) noexcept
            : X(vector.X), Y(vector.Y), Z(vector.Z), W(w)
        {}

        /// <summary>返回单位四元数 (0, 0, 0, 1)，表示恒等旋转（无任何旋转）。可作为旋转累加的初值。</summary>
        /// <returns>代表恒等旋转的单位四元数。</returns>
        [[nodiscard]] static constexpr Quaternion Identity() noexcept
        {
            return Quaternion(0.0f, 0.0f, 0.0f, 1.0f);
        }

        /// <summary>返回四个分量平方和，即四元数模长的平方。单位四元数该值为 1；用于避免开方的长度判定。</summary>
        /// <returns>非负的模长平方。</returns>
        [[nodiscard]] float LengthSquared() const noexcept { return X * X + Y * Y + Z * Z + W * W; }
        /// <summary>返回四元数的模长 √(X²+Y²+Z²+W²)。表示旋转时应为 1，否则需归一化。</summary>
        /// <returns>非负模长；零四元数为 0。</returns>
        [[nodiscard]] float Length() const noexcept { return std::sqrt(LengthSquared()); }

        /// <summary>把四元数归一化为单位长度，保持所表示的旋转不变。退化情形：零四元数无法定义旋转，返回 Identity() 而非除零。</summary>
        /// <returns>单位四元数；若原模长为 0 则返回恒等四元数。</returns>
        [[nodiscard]] Quaternion Normalize() const noexcept
        {
            float length = Length();
            if (length == 0.0f)
            {
                return Identity();
            }
            return Quaternion(X / length, Y / length, Z / length, W / length);
        }

        /// <summary>返回四元数的共轭 (-X, -Y, -Z, W)，即虚部取反。对单位四元数，共轭等于逆，可表示反向旋转。</summary>
        /// <returns>共轭四元数；对单位四元数即为逆旋转。</returns>
        [[nodiscard]] Quaternion Conjugate() const noexcept
        {
            return Quaternion(-X, -Y, -Z, W);
        }

        /// <summary>返回四元数的逆（共轭除以模长平方），满足 q·q⁻¹=Identity。退化情形：零四元数无逆，返回 Identity() 而非除零。单位四元数的逆等于其共轭。</summary>
        /// <returns>逆四元数；零四元数返回恒等四元数。</returns>
        [[nodiscard]] Quaternion Inverse() const noexcept
        {
            float lengthSquared = LengthSquared();
            if (lengthSquared == 0.0f)
            {
                return Identity();
            }
            float inverse = 1.0f / lengthSquared;
            return Quaternion(-X * inverse, -Y * inverse, -Z * inverse, W * inverse);
        }

        /// <summary>计算两个四元数的点积。对单位四元数，其绝对值等于两者夹角半角的余弦，常用于 Slerp 中判定是否需翻转符号以走最短路径。</summary>
        /// <param name="left">第一个四元数。</param>
        /// <param name="right">第二个四元数。</param>
        /// <returns>点积标量；单位四元数下越接近 1 表示旋转越接近。</returns>
        [[nodiscard]] static float Dot(const Quaternion& left, const Quaternion& right) noexcept
        {
            return left.X * right.X + left.Y * right.Y + left.Z * right.Z + left.W * right.W;
        }

        /// <summary>由旋转轴与绕轴角度（弧度）构造单位四元数。轴内部会被归一化，退化情形：零向量轴归一化后为零，所得四元数不代表有效旋转。</summary>
        /// <param name="axis">旋转轴方向，无需为单位向量，但不能为零向量。</param>
        /// <param name="radians">绕轴旋转角度，单位为弧度，正值遵循右手定则。</param>
        /// <returns>表示指定旋转的单位四元数。</returns>
        [[nodiscard]] static Quaternion CreateFromAxisAngle(const Vector3& axis, float radians) noexcept
        {
            float half = radians * 0.5f;
            float scale = std::sin(half);
            Vector3 normalized = axis.Normalize();
            return Quaternion(normalized.X * scale, normalized.Y * scale, normalized.Z * scale,
                              std::cos(half));
        }

        /// <summary>偏航（绕 Y）- 俯仰（绕 X）- 翻滚（绕 Z）组合旋转，参数顺序与 .NET 一致。应用顺序为先 roll 再 pitch 最后 yaw（内旋）。</summary>
        /// <param name="yaw">偏航角（绕 Y 轴），单位为弧度。</param>
        /// <param name="pitch">俯仰角（绕 X 轴），单位为弧度。</param>
        /// <param name="roll">翻滚角（绕 Z 轴），单位为弧度。</param>
        /// <returns>表示三者组合旋转的单位四元数。</returns>
        [[nodiscard]] static Quaternion CreateFromYawPitchRoll(float yaw, float pitch, float roll) noexcept
        {
            float halfRoll = roll * 0.5f;
            float halfPitch = pitch * 0.5f;
            float halfYaw = yaw * 0.5f;

            float sinRoll = std::sin(halfRoll);
            float cosRoll = std::cos(halfRoll);
            float sinPitch = std::sin(halfPitch);
            float cosPitch = std::cos(halfPitch);
            float sinYaw = std::sin(halfYaw);
            float cosYaw = std::cos(halfYaw);

            return Quaternion(cosYaw * sinPitch * cosRoll + sinYaw * cosPitch * sinRoll,
                              sinYaw * cosPitch * cosRoll - cosYaw * sinPitch * sinRoll,
                              cosYaw * cosPitch * sinRoll - sinYaw * sinPitch * cosRoll,
                              cosYaw * cosPitch * cosRoll + sinYaw * sinPitch * sinRoll);
        }

        /// <summary>从纯旋转矩阵提取等价四元数，内部按矩阵迹（trace）分情况选取最稳定的分支以避免开方放大误差。输入应为正交旋转矩阵；含缩放的矩阵结果不代表纯旋转。</summary>
        /// <param name="matrix">4×4 变换矩阵，其左上 3×3 应为旋转部分。</param>
        /// <returns>表示相同旋转的单位四元数。</returns>
        [[nodiscard]] static Quaternion CreateFromRotationMatrix(const Matrix4x4& matrix) noexcept;

        /// <summary>四元数乘法：结果表示先施加 left 再施加 right 的复合旋转（与 .NET 的 Multiply 语义一致）。对单位四元数结果仍为单位四元数。</summary>
        /// <param name="left">先作用的旋转四元数。</param>
        /// <param name="right">后作用的旋转四元数。</param>
        /// <returns>复合旋转四元数；顺序不可交换。</returns>
        [[nodiscard]] static Quaternion Multiply(const Quaternion& left, const Quaternion& right) noexcept
        {
            return Quaternion(
                left.X * right.W + left.W * right.X + left.Y * right.Z - left.Z * right.Y,
                left.Y * right.W + left.W * right.Y + left.Z * right.X - left.X * right.Z,
                left.Z * right.W + left.W * right.Z + left.X * right.Y - left.Y * right.X,
                left.W * right.W - left.X * right.X - left.Y * right.Y - left.Z * right.Z);
        }

        /// <summary>连接两个旋转，使结果等价于先应用 left 旋转再应用 right 旋转；内部通过 Multiply(right, left) 实现，与矩阵乘法的连接顺序对应。</summary>
        /// <param name="left">先应用的旋转。</param>
        /// <param name="right">后应用的旋转。</param>
        /// <returns>连接后的复合旋转四元数。</returns>
        [[nodiscard]] static Quaternion Concatenate(const Quaternion& left, const Quaternion& right) noexcept
        {
            return Multiply(right, left);
        }

        /// <summary>对两个四元数逐分量线性插值后再归一化（nlerp）。比 Slerp 更快，但中间角度变化非匀速；适用于对精度要求不高或需要高频调用的场景。</summary>
        /// <param name="a">插值起点旋转。</param>
        /// <param name="b">插值终点旋转。</param>
        /// <param name="amount">插值权重，通常在 [0, 1] 内。</param>
        /// <returns>插值并归一化后的单位四元数。</returns>
        [[nodiscard]] static Quaternion Lerp(const Quaternion& a, const Quaternion& b, float amount) noexcept
        {
            return Quaternion(a.X + (b.X - a.X) * amount, a.Y + (b.Y - a.Y) * amount,
                              a.Z + (b.Z - a.Z) * amount, a.W + (b.W - a.W) * amount).Normalize();
        }

        /// <summary>球面线性插值，在四元数超球面上匀速插值，得到恒定角速度的旋转过渡，适合相机与刚体动画。内部会翻转 b 的符号以走最短弧；当两者极为接近时退化为 Lerp 以避免除以接近零的正弦。</summary>
        /// <param name="a">起点单位四元数。</param>
        /// <param name="b">终点单位四元数，按值传入以便内部翻转符号。</param>
        /// <param name="amount">插值参数，通常在 [0, 1] 内；0 返回 a，1 返回 b。</param>
        /// <returns>球面插值后的单位四元数。</returns>
        [[nodiscard]] static Quaternion Slerp(const Quaternion& a, Quaternion b, float amount) noexcept
        {
            float dot = Dot(a, b);
            if (dot < 0.0f)
            {
                b = Quaternion(-b.X, -b.Y, -b.Z, -b.W);
                dot = -dot;
            }
            if (dot > 0.9995f)
            {
                return Lerp(a, b, amount);   // 足够接近：线性插值再归一化
            }
            float theta = std::acos(dot);
            float sinTheta = std::sin(theta);
            float weightA = std::sin((1.0f - amount) * theta) / sinTheta;
            float weightB = std::sin(amount * theta) / sinTheta;
            return Quaternion(a.X * weightA + b.X * weightB, a.Y * weightA + b.Y * weightB,
                              a.Z * weightA + b.Z * weightB, a.W * weightA + b.W * weightB);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Quaternion operator+(const Quaternion& other) const noexcept
        {
            return Quaternion(X + other.X, Y + other.Y, Z + other.Z, W + other.W);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Quaternion operator-(const Quaternion& other) const noexcept
        {
            return Quaternion(X - other.X, Y - other.Y, Z - other.Z, W - other.W);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="scalar">输入参数 <c>scalar</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Quaternion operator*(float scalar) const noexcept
        {
            return Quaternion(X * scalar, Y * scalar, Z * scalar, W * scalar);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Quaternion operator*(const Quaternion& other) const noexcept
        {
            return Multiply(*this, other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Quaternion& other) const noexcept
        {
            return X == other.X && Y == other.Y && Z == other.Z && W == other.W;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Quaternion& other) const noexcept { return !(*this == other); }

        /// <summary>把四元数格式化为 "{X:x Y:y Z:z W:w}" 的可读字符串，分量以双精度输出。用于调试与日志。</summary>
        /// <returns>形如 "{X:0 Y:0 Z:0 W:1}" 的字符串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("{X:");
            builder.Append(static_cast<double>(X));
            builder.Append(" Y:");
            builder.Append(static_cast<double>(Y));
            builder.Append(" Z:");
            builder.Append(static_cast<double>(Z));
            builder.Append(" W:");
            builder.Append(static_cast<double>(W));
            builder.Append("}");
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  Matrix3x2
    // ========================================================================
    /// <summary>类型 <c>Matrix3x2</c>：职责与用法见下列公开成员。</summary>
    struct Matrix3x2
    {
        /// <summary>矩阵第一行元素 M11、M12：按行向量约定参与 v'=v·M 变换，分别把输入 X 贡献到结果 X、Y。</summary>
        float M11, M12;
        /// <summary>矩阵第二行元素 M21、M22：分别把输入 Y 贡献到结果 X、Y。</summary>
        float M21, M22;
        /// <summary>矩阵第三行元素 M31、M32：二维仿射变换的平移分量，分别加到结果 X、Y 上。</summary>
        float M31, M32;

        /// <summary>构造全零矩阵。注意零矩阵不是单位矩阵，用作变换会塌缩所有点；需要恒等变换请用 Identity()。</summary>
        constexpr Matrix3x2() noexcept
            : M11(0.0f), M12(0.0f), M21(0.0f), M22(0.0f), M31(0.0f), M32(0.0f)
        {}

        /// <summary>按行主序用六个分量构造 3×2 仿射矩阵，参数与字段 M11..M32 一一对应。</summary>
        /// <param name="m11">第一行第一列，输入 X 到输出 X 的系数。</param>
        /// <param name="m12">第一行第二列，输入 X 到输出 Y 的系数。</param>
        /// <param name="m21">第二行第一列，输入 Y 到输出 X 的系数。</param>
        /// <param name="m22">第二行第二列，输入 Y 到输出 Y 的系数。</param>
        /// <param name="m31">第三行第一列，X 方向平移量。</param>
        /// <param name="m32">第三行第二列，Y 方向平移量。</param>
        constexpr Matrix3x2(float m11, float m12, float m21, float m22, float m31, float m32) noexcept
            : M11(m11), M12(m12), M21(m21), M22(m22), M31(m31), M32(m32)
        {}

        /// <summary>返回 3×2 单位矩阵：左上 2×2 为单位阵、平移为 0。对任何点或向量施加该变换结果不变。</summary>
        /// <returns>表示恒等变换的矩阵。</returns>
        [[nodiscard]] static constexpr Matrix3x2 Identity() noexcept
        {
            return Matrix3x2(1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
        }

        /// <summary>构造把点平移指定偏移的仿射矩阵，平移量写入 M31/M32。对方向向量无影响（方向不含平移）。</summary>
        /// <param name="position">平移向量，其 X/Y 分别作为 X/Y 方向平移量，单位为坐标单位。</param>
        /// <returns>纯平移矩阵。</returns>
        [[nodiscard]] static Matrix3x2 CreateTranslation(const Vector2& position) noexcept
        {
            return Matrix3x2(1.0f, 0.0f, 0.0f, 1.0f, position.X, position.Y);
        }

        /// <summary>构造按 X、Y 分别缩放的非均匀缩放矩阵，平移为 0。任一缩放为 0 会塌缩对应维度，行列式为 0（不可逆）。</summary>
        /// <param name="x">X 轴缩放因子，1 表示不变，负值会镜像。</param>
        /// <param name="y">Y 轴缩放因子。</param>
        /// <returns>缩放矩阵。</returns>
        [[nodiscard]] static Matrix3x2 CreateScale(float x, float y) noexcept
        {
            return Matrix3x2(x, 0.0f, 0.0f, y, 0.0f, 0.0f);
        }

        /// <summary>构造绕原点旋转指定角度的矩阵（二维无轴向歧义）。按行向量约定，正角度为逆时针方向。</summary>
        /// <param name="radians">旋转角度，单位为弧度。</param>
        /// <returns>纯旋转矩阵，行列式恒为 1。</returns>
        [[nodiscard]] static Matrix3x2 CreateRotation(float radians) noexcept
        {
            float cosine = std::cos(radians);
            float sine = std::sin(radians);
            return Matrix3x2(cosine, sine, -sine, cosine, 0.0f, 0.0f);
        }

        /// <summary>返回左上 2×2 线性部分的行列式（M11·M22 − M12·M21），反映面积缩放比例与方向。行列式为 0 表示矩阵奇异、不可逆（例如某维缩放为 0）。平移分量不影响结果。</summary>
        /// <returns>行列式值：正值保向、负值翻向、0 表示奇异。</returns>
        [[nodiscard]] float Determinant() const noexcept { return M11 * M22 - M12 * M21; }

        /// <summary>计算两个 3×2 仿射矩阵的乘积，等价于先施加 left 再施加 right 的复合变换；平移部分按行向量约定正确累积。矩阵乘法不满足交换律。</summary>
        /// <param name="left">先施加的变换矩阵。</param>
        /// <param name="right">后施加的变换矩阵。</param>
        /// <returns>复合变换矩阵。</returns>
        [[nodiscard]] static Matrix3x2 Multiply(const Matrix3x2& left, const Matrix3x2& right) noexcept
        {
            return Matrix3x2(
                left.M11 * right.M11 + left.M12 * right.M21,
                left.M11 * right.M12 + left.M12 * right.M22,
                left.M21 * right.M11 + left.M22 * right.M21,
                left.M21 * right.M12 + left.M22 * right.M22,
                left.M31 * right.M11 + left.M32 * right.M21 + right.M31,
                left.M31 * right.M12 + left.M32 * right.M22 + right.M32);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Matrix3x2 operator*(const Matrix3x2& other) const noexcept
        {
            return Multiply(*this, other);
        }

        /// <summary>求仿射矩阵的逆变换，可抵消原矩阵的平移、旋转与缩放效果。退化情形：行列式为 0（奇异矩阵，如零缩放）时返回 Identity() 而非报错，与 .NET 的容错行为一致。</summary>
        /// <returns>逆矩阵；奇异时返回单位矩阵。对可逆矩阵，满足 M·M⁻¹=Identity。</returns>
        [[nodiscard]] Matrix3x2 Invert() const noexcept
        {
            float determinant = Determinant();
            if (determinant == 0.0f)
            {
                return Identity();
            }
            float inverse = 1.0f / determinant;
            Matrix3x2 result;
            result.M11 = M22 * inverse;
            result.M12 = -M12 * inverse;
            result.M21 = -M21 * inverse;
            result.M22 = M11 * inverse;
            result.M31 = (M21 * M32 - M22 * M31) * inverse;
            result.M32 = (M12 * M31 - M11 * M32) * inverse;
            return result;
        }
    };

    // ========================================================================
    //  Matrix4x4
    // ========================================================================
    /// <summary>类型 <c>Matrix4x4</c>：职责与用法见下列公开成员。</summary>
    struct Matrix4x4
    {
        /// <summary>矩阵第一行的四个元素 M11..M14：按行向量约定 v'=v·M，M14 参与透视投影的 w 分量计算。</summary>
        float M11, M12, M13, M14;
        /// <summary>矩阵第二行的四个元素 M21..M24。</summary>
        float M21, M22, M23, M24;
        /// <summary>矩阵第三行的四个元素 M31..M34，其中 M34 通常置 -1 用于透视除法。</summary>
        float M31, M32, M33, M34;
        /// <summary>矩阵第四行的四个元素 M41..M44：M41/M42/M43 为平移分量（行向量约定），M44 为齐次缩放。</summary>
        float M41, M42, M43, M44;

        /// <summary>构造全零矩阵。零矩阵不是单位矩阵，作为变换会塌缩所有点；需要恒等变换请用 Identity()。</summary>
        constexpr Matrix4x4() noexcept
            : M11(0.0f), M12(0.0f), M13(0.0f), M14(0.0f)
            , M21(0.0f), M22(0.0f), M23(0.0f), M24(0.0f)
            , M31(0.0f), M32(0.0f), M33(0.0f), M34(0.0f)
            , M41(0.0f), M42(0.0f), M43(0.0f), M44(0.0f)
        {}

        /// <summary>返回指向 M11 的可写浮点指针，把矩阵视为行主序的 16 元素连续数组，便于填充 GPU 常量缓冲或调用原生 API。static_assert 保证 16 个 float 紧密排列无填充。</summary>
        /// <returns>指向第一个元素 M11 的可写指针，索引顺序为 row*4+column。</returns>
        [[nodiscard]] float* Data() noexcept
        {
            static_assert(sizeof(Matrix4x4) == 16 * sizeof(float), "Matrix4x4 must be tightly packed");
            return &M11;
        }

        /// <summary>Data 的常量重载，返回只读的行主序 16 元素数组视图。</summary>
        /// <returns>指向 M11 的只读指针。</returns>
        [[nodiscard]] const float* Data() const noexcept
        {
            static_assert(sizeof(Matrix4x4) == 16 * sizeof(float), "Matrix4x4 must be tightly packed");
            return &M11;
        }

        /// <summary>按行、列索引读取矩阵元素（0 基）。内部按 row*4+column 线性寻址，与行主序布局一致。</summary>
        /// <param name="row">行索引，有效范围 [0, 3]；越界会导致越界访问。</param>
        /// <param name="column">列索引，有效范围 [0, 3]；越界会导致越界访问。</param>
        /// <returns>位于指定行列的浮点元素。</returns>
        [[nodiscard]] float At(SizeType row, SizeType column) const noexcept
        {
            return Data()[row * 4 + column];
        }

        /// <summary>按行、列索引写入矩阵元素（0 基）。</summary>
        /// <param name="row">行索引，有效范围 [0, 3]。</param>
        /// <param name="column">列索引，有效范围 [0, 3]。</param>
        /// <param name="value">要写入的浮点值。</param>
        void SetAt(SizeType row, SizeType column, float value) noexcept
        {
            Data()[row * 4 + column] = value;
        }

        /// <summary>返回 4×4 单位矩阵：对角线为 1、其余为 0。对点、向量或矩阵施加该变换结果不变，是所有工厂方法的累积起点。</summary>
        /// <returns>表示恒等变换的矩阵。</returns>
        [[nodiscard]] static Matrix4x4 Identity() noexcept
        {
            Matrix4x4 result;
            result.M11 = 1.0f;
            result.M22 = 1.0f;
            result.M33 = 1.0f;
            result.M44 = 1.0f;
            return result;
        }

        // --------------------------------------------------------------------
        // 工厂
        // --------------------------------------------------------------------
        /// <summary>构造三维平移矩阵，把平移量写入 M41/M42/M43（行向量约定的第四行）。对方向向量无影响。</summary>
        /// <param name="position">平移向量，各分量为对应轴的平移距离，单位为坐标单位。</param>
        /// <returns>纯平移矩阵。</returns>
        [[nodiscard]] static Matrix4x4 CreateTranslation(const Vector3& position) noexcept
        {
            Matrix4x4 result = Identity();
            result.M41 = position.X;
            result.M42 = position.Y;
            result.M43 = position.Z;
            return result;
        }

        /// <summary>构造三轴等比缩放矩阵（M11/M22/M33 均为 scale）。scale 为 0 时矩阵奇异、不可逆。</summary>
        /// <param name="scale">统一的缩放因子；1 表示不变，负值会翻转所有轴。</param>
        /// <returns>等比缩放矩阵。</returns>
        [[nodiscard]] static Matrix4x4 CreateScale(float scale) noexcept
        {
            Matrix4x4 result = Identity();
            result.M11 = scale;
            result.M22 = scale;
            result.M33 = scale;
            return result;
        }

        /// <summary>构造三轴非等比缩放矩阵，各分量分别作为 X/Y/Z 的缩放因子。</summary>
        /// <param name="scale">分别对应 X、Y、Z 轴缩放因子的向量；任一为 0 会使矩阵奇异。</param>
        /// <returns>非等比缩放矩阵。</returns>
        [[nodiscard]] static Matrix4x4 CreateScale(const Vector3& scale) noexcept
        {
            Matrix4x4 result = Identity();
            result.M11 = scale.X;
            result.M22 = scale.Y;
            result.M33 = scale.Z;
            return result;
        }

        /// <summary>构造绕 X 轴旋转的矩阵，仅影响 Y/Z 平面内的坐标，X 分量保持不变。正角度方向遵循右手定则。</summary>
        /// <param name="radians">绕 X 轴的旋转角度，单位为弧度。</param>
        /// <returns>绕 X 轴的纯旋转矩阵。</returns>
        [[nodiscard]] static Matrix4x4 CreateRotationX(float radians) noexcept
        {
            float cosine = std::cos(radians);
            float sine = std::sin(radians);
            Matrix4x4 result = Identity();
            result.M22 = cosine;
            result.M23 = sine;
            result.M32 = -sine;
            result.M33 = cosine;
            return result;
        }

        /// <summary>构造绕 Y 轴旋转的矩阵，仅影响 X/Z 平面内的坐标，Y 分量保持不变。正角度方向遵循右手定则。</summary>
        /// <param name="radians">绕 Y 轴的旋转角度，单位为弧度。</param>
        /// <returns>绕 Y 轴的纯旋转矩阵。</returns>
        [[nodiscard]] static Matrix4x4 CreateRotationY(float radians) noexcept
        {
            float cosine = std::cos(radians);
            float sine = std::sin(radians);
            Matrix4x4 result = Identity();
            result.M11 = cosine;
            result.M13 = -sine;
            result.M31 = sine;
            result.M33 = cosine;
            return result;
        }

        /// <summary>构造绕 Z 轴旋转的矩阵，仅影响 X/Y 平面内的坐标，Z 分量保持不变。正角度方向遵循右手定则。</summary>
        /// <param name="radians">绕 Z 轴的旋转角度，单位为弧度。</param>
        /// <returns>绕 Z 轴的纯旋转矩阵。</returns>
        [[nodiscard]] static Matrix4x4 CreateRotationZ(float radians) noexcept
        {
            float cosine = std::cos(radians);
            float sine = std::sin(radians);
            Matrix4x4 result = Identity();
            result.M11 = cosine;
            result.M12 = sine;
            result.M21 = -sine;
            result.M22 = cosine;
            return result;
        }

        /// <summary>构造绕任意轴旋转的矩阵（罗德里格斯公式）。轴会被归一化；退化情形：零向量轴归一化后为零，所得矩阵不代表有效旋转。</summary>
        /// <param name="axis">旋转轴方向，无需单位长度，但不能为零向量。</param>
        /// <param name="radians">绕轴旋转角度，单位为弧度，正方向遵循右手定则。</param>
        /// <returns>绕指定轴的旋转矩阵。</returns>
        [[nodiscard]] static Matrix4x4 CreateFromAxisAngle(const Vector3& axis, float radians) noexcept
        {
            Vector3 normalized = axis.Normalize();
            float x = normalized.X;
            float y = normalized.Y;
            float z = normalized.Z;
            float cosine = std::cos(radians);
            float sine = std::sin(radians);
            float oneMinusCosine = 1.0f - cosine;

            Matrix4x4 result = Identity();
            result.M11 = 1.0f + oneMinusCosine * (x * x - 1.0f);
            result.M12 = oneMinusCosine * x * y + sine * z;
            result.M13 = oneMinusCosine * x * z - sine * y;
            result.M21 = oneMinusCosine * x * y - sine * z;
            result.M22 = 1.0f + oneMinusCosine * (y * y - 1.0f);
            result.M23 = oneMinusCosine * y * z + sine * x;
            result.M31 = oneMinusCosine * x * z + sine * y;
            result.M32 = oneMinusCosine * y * z - sine * x;
            result.M33 = 1.0f + oneMinusCosine * (z * z - 1.0f);
            return result;
        }

        /// <summary>把表示旋转的四元数转换为等价的 4×4 旋转矩阵。要求输入为单位四元数；若非单位长度，所得矩阵的旋转部分会被额外缩放。</summary>
        /// <param name="rotation">单位旋转四元数。</param>
        /// <returns>对应的纯旋转矩阵。</returns>
        [[nodiscard]] static Matrix4x4 CreateFromQuaternion(const Quaternion& rotation) noexcept
        {
            float xx = rotation.X * rotation.X;
            float yy = rotation.Y * rotation.Y;
            float zz = rotation.Z * rotation.Z;
            float xy = rotation.X * rotation.Y;
            float zw = rotation.Z * rotation.W;
            float zx = rotation.Z * rotation.X;
            float yw = rotation.Y * rotation.W;
            float yz = rotation.Y * rotation.Z;
            float xw = rotation.X * rotation.W;

            Matrix4x4 result = Identity();
            result.M11 = 1.0f - 2.0f * (yy + zz);
            result.M12 = 2.0f * (xy + zw);
            result.M13 = 2.0f * (zx - yw);
            result.M21 = 2.0f * (xy - zw);
            result.M22 = 1.0f - 2.0f * (zz + xx);
            result.M23 = 2.0f * (yz + xw);
            result.M31 = 2.0f * (zx + yw);
            result.M32 = 2.0f * (yz - xw);
            result.M33 = 1.0f - 2.0f * (yy + xx);
            return result;
        }

        /// <summary>右手系视图矩阵（相机看向 -Z）</summary>
        [[nodiscard]] static Matrix4x4 CreateLookAt(const Vector3& cameraPosition,
                                                    const Vector3& cameraTarget,
                                                    const Vector3& cameraUpVector) noexcept
        {
            Vector3 axisZ = (cameraPosition - cameraTarget).Normalize();
            Vector3 axisX = Vector3::Cross(cameraUpVector, axisZ).Normalize();
            Vector3 axisY = Vector3::Cross(axisZ, axisX);

            Matrix4x4 result = Identity();
            result.M11 = axisX.X;
            result.M12 = axisY.X;
            result.M13 = axisZ.X;
            result.M21 = axisX.Y;
            result.M22 = axisY.Y;
            result.M23 = axisZ.Y;
            result.M31 = axisX.Z;
            result.M32 = axisY.Z;
            result.M33 = axisZ.Z;
            result.M41 = -Vector3::Dot(axisX, cameraPosition);
            result.M42 = -Vector3::Dot(axisY, cameraPosition);
            result.M43 = -Vector3::Dot(axisZ, cameraPosition);
            return result;
        }

        /// <summary>函数 <c>CreatePerspectiveFieldOfView</c>：按参数完成对应操作。</summary>
        /// <param name="fieldOfView">输入参数 <c>fieldOfView</c>。</param>
        /// <param name="aspectRatio">输入参数 <c>aspectRatio</c>。</param>
        /// <param name="nearPlaneDistance">输入参数 <c>nearPlaneDistance</c>。</param>
        /// <param name="farPlaneDistance">输入参数 <c>farPlaneDistance</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Matrix4x4 CreatePerspectiveFieldOfView(float fieldOfView,
                                                                    float aspectRatio,
                                                                    float nearPlaneDistance,
                                                                    float farPlaneDistance) noexcept
        {
            Matrix4x4 result;
            float yScale = 1.0f / std::tan(fieldOfView * 0.5f);
            float xScale = yScale / aspectRatio;
            result.M11 = xScale;
            result.M22 = yScale;
            result.M33 = farPlaneDistance / (nearPlaneDistance - farPlaneDistance);
            result.M34 = -1.0f;
            result.M43 = nearPlaneDistance * farPlaneDistance /
                         (nearPlaneDistance - farPlaneDistance);
            return result;
        }

        /// <summary>函数 <c>CreateOrthographic</c>：按参数完成对应操作。</summary>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <param name="nearPlaneDistance">输入参数 <c>nearPlaneDistance</c>。</param>
        /// <param name="farPlaneDistance">输入参数 <c>farPlaneDistance</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Matrix4x4 CreateOrthographic(float width, float height,
                                                          float nearPlaneDistance,
                                                          float farPlaneDistance) noexcept
        {
            Matrix4x4 result = Identity();
            result.M11 = 2.0f / width;
            result.M22 = 2.0f / height;
            result.M33 = 1.0f / (nearPlaneDistance - farPlaneDistance);
            result.M43 = nearPlaneDistance / (nearPlaneDistance - farPlaneDistance);
            return result;
        }

        /// <summary>公告板：让物体始终正对相机（.NET 的右手系版本）</summary>
        [[nodiscard]] static Matrix4x4 CreateBillboard(const Vector3& objectPosition,
                                                       const Vector3& cameraPosition,
                                                       const Vector3& cameraUpVector,
                                                       const Vector3& cameraForwardVector) noexcept
        {
            Vector3 axisZ = cameraPosition - objectPosition;

            // 相机方向与物体重合时无法确定朝向，退化为给定前向量
            if (axisZ.LengthSquared() < 1e-12f)
            {
                axisZ = cameraForwardVector * -1.0f;
            }
            axisZ = axisZ.Normalize();

            Vector3 axisY = cameraUpVector - axisZ * Vector3::Dot(cameraUpVector, axisZ);
            if (axisY.LengthSquared() < 1e-12f)
            {
                // 上方向与视线平行：任取一个与 z 正交的向量
                axisY = Vector3::Cross(axisZ, Vector3::UnitX());
                if (axisY.LengthSquared() < 1e-12f)
                {
                    axisY = Vector3::Cross(axisZ, Vector3::UnitY());
                }
            }
            axisY = axisY.Normalize();

            Vector3 axisX = Vector3::Cross(axisY, axisZ);

            Matrix4x4 result = Identity();
            result.M11 = axisX.X;
            result.M12 = axisY.X;
            result.M13 = axisZ.X;
            result.M21 = axisX.Y;
            result.M22 = axisY.Y;
            result.M23 = axisZ.Y;
            result.M31 = axisX.Z;
            result.M32 = axisY.Z;
            result.M33 = axisZ.Z;
            result.M41 = objectPosition.X;
            result.M42 = objectPosition.Y;
            result.M43 = objectPosition.Z;
            return result;
        }

        /// <summary>公告板（左手系）：.NET 10 新增的对应版本</summary>
        [[nodiscard]] static Matrix4x4 CreateBillboardLeftHanded(const Vector3& objectPosition,
                                                                 const Vector3& cameraPosition,
                                                                 const Vector3& cameraUpVector,
                                                                 const Vector3& cameraForwardVector) noexcept
        {
            Vector3 axisZ = objectPosition - cameraPosition;
            if (axisZ.LengthSquared() < 1e-12f)
            {
                axisZ = cameraForwardVector;
            }
            axisZ = axisZ.Normalize();

            Vector3 axisY = cameraUpVector - axisZ * Vector3::Dot(cameraUpVector, axisZ);
            if (axisY.LengthSquared() < 1e-12f)
            {
                axisY = Vector3::Cross(axisZ, Vector3::UnitX());
                if (axisY.LengthSquared() < 1e-12f)
                {
                    axisY = Vector3::Cross(axisZ, Vector3::UnitY());
                }
            }
            axisY = axisY.Normalize();

            Vector3 axisX = Vector3::Cross(axisY, axisZ);

            Matrix4x4 result = Identity();
            result.M11 = axisX.X;
            result.M12 = axisY.X;
            result.M13 = axisZ.X;
            result.M21 = axisX.Y;
            result.M22 = axisY.Y;
            result.M23 = axisZ.Y;
            result.M31 = axisX.Z;
            result.M32 = axisY.Z;
            result.M33 = axisZ.Z;
            result.M41 = objectPosition.X;
            result.M42 = objectPosition.Y;
            result.M43 = objectPosition.Z;
            return result;
        }

        /// <summary>受约束公告板：只绕上方向轴旋转</summary>
        [[nodiscard]] static Matrix4x4 CreateConstrainedBillboard(const Vector3& objectPosition,
                                                                  const Vector3& cameraPosition,
                                                                  const Vector3& rotateAxis,
                                                                  const Vector3& cameraForwardVector,
                                                                  const Vector3& objectForwardVector) noexcept
        {
            Vector3 axisZ = cameraPosition - objectPosition;
            if (axisZ.LengthSquared() < 1e-12f)
            {
                axisZ = cameraForwardVector * -1.0f;
            }
            axisZ = axisZ.Normalize();

            Vector3 axisY = rotateAxis;
            if (std::fabs(Vector3::Dot(axisY, axisZ)) > 0.998f)
            {
                axisZ = objectForwardVector;
                if (std::fabs(Vector3::Dot(axisY, axisZ)) > 0.998f)
                {
                    axisZ = (std::fabs(axisY.X) > std::fabs(axisY.Z))
                                ? Vector3(axisY.Y, -axisY.X, 0.0f)
                                : Vector3(0.0f, -axisY.Z, axisY.Y);
                }
                axisZ = axisZ.Normalize();
            }

            Vector3 axisX = Vector3::Cross(axisY, axisZ).Normalize();
            axisZ = Vector3::Cross(axisX, axisY).Normalize();

            Matrix4x4 result = Identity();
            result.M11 = axisX.X;
            result.M12 = axisY.X;
            result.M13 = axisZ.X;
            result.M21 = axisX.Y;
            result.M22 = axisY.Y;
            result.M23 = axisZ.Y;
            result.M31 = axisX.Z;
            result.M32 = axisY.Z;
            result.M33 = axisZ.Z;
            result.M41 = objectPosition.X;
            result.M42 = objectPosition.Y;
            result.M43 = objectPosition.Z;
            return result;
        }

        /// <summary>受约束公告板（左手系）</summary>
        [[nodiscard]] static Matrix4x4 CreateConstrainedBillboardLeftHanded(const Vector3& objectPosition,
                                                                            const Vector3& cameraPosition,
                                                                            const Vector3& rotateAxis,
                                                                            const Vector3& cameraForwardVector,
                                                                            const Vector3& objectForwardVector) noexcept
        {
            // 左手系只需把视线方向取反，其余构造与右手系一致
            return CreateConstrainedBillboard(objectPosition, cameraPosition, rotateAxis,
                                              cameraForwardVector * -1.0f,
                                              objectForwardVector * -1.0f);
        }

        // --------------------------------------------------------------------
        // 运算
        // --------------------------------------------------------------------
        /// <summary>计算两个 4×4 矩阵的乘积，等价于先施加 left 再施加 right 的复合变换（行向量约定 v' = v·left·right）。采用三重循环的点积实现；矩阵乘法不满足交换律。</summary>
        /// <param name="left">先施加的变换矩阵。</param>
        /// <param name="right">后施加的变换矩阵。</param>
        /// <returns>复合变换矩阵，元素 r[i][j] = Σk left[i][k]·right[k][j]。</returns>
        [[nodiscard]] static Matrix4x4 Multiply(const Matrix4x4& left, const Matrix4x4& right) noexcept
        {
            Matrix4x4 result;
            const float* a = left.Data();
            const float* b = right.Data();
            float* r = result.Data();
            for (SizeType row = 0; row < 4; ++row)
            {
                for (SizeType column = 0; column < 4; ++column)
                {
                    float sum = 0.0f;
                    for (SizeType k = 0; k < 4; ++k)
                    {
                        sum += a[row * 4 + k] * b[k * 4 + column];
                    }
                    r[row * 4 + column] = sum;
                }
            }
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Matrix4x4 operator*(const Matrix4x4& other) const noexcept
        {
            return Multiply(*this, other);
        }

        /// <summary>返回矩阵的转置，交换行与列（结果[j][i] = 原[i][j]）。对旋转矩阵，转置等于逆；也用于把行主序布局转换为其他 API 期望的列主序。</summary>
        /// <returns>转置矩阵。</returns>
        [[nodiscard]] Matrix4x4 Transpose() const noexcept
        {
            Matrix4x4 result;
            for (SizeType row = 0; row < 4; ++row)
            {
                for (SizeType column = 0; column < 4; ++column)
                {
                    result.SetAt(row, column, At(column, row));
                }
            }
            return result;
        }

        /// <summary>行列式：带部分主元的高斯消元（O(n³)，n = 4 时开销可忽略）。结果反映体积缩放比例与是否翻向。</summary>
        /// <returns>行列式值；绝对值接近 0 表示矩阵接近奇异（不可逆），负值表示变换翻转手性。</returns>
        [[nodiscard]] float Determinant() const noexcept
        {
            double matrix[4][4];
            for (SizeType row = 0; row < 4; ++row)
            {
                for (SizeType column = 0; column < 4; ++column)
                {
                    matrix[row][column] = static_cast<double>(At(row, column));
                }
            }

            double determinant = 1.0;
            for (SizeType column = 0; column < 4; ++column)
            {
                SizeType pivot = column;
                for (SizeType row = column + 1; row < 4; ++row)
                {
                    if (std::fabs(matrix[row][column]) > std::fabs(matrix[pivot][column]))
                    {
                        pivot = row;
                    }
                }
                if (std::fabs(matrix[pivot][column]) < 1e-15)
                {
                    return 0.0f;
                }
                if (pivot != column)
                {
                    for (SizeType k = 0; k < 4; ++k)
                    {
                        double swap = matrix[column][k];
                        matrix[column][k] = matrix[pivot][k];
                        matrix[pivot][k] = swap;
                    }
                    determinant = -determinant;
                }
                determinant *= matrix[column][column];
                for (SizeType row = column + 1; row < 4; ++row)
                {
                    double factor = matrix[row][column] / matrix[column][column];
                    for (SizeType k = column; k < 4; ++k)
                    {
                        matrix[row][k] -= factor * matrix[column][k];
                    }
                }
            }
            return static_cast<float>(determinant);
        }

        /// <summary>求逆：高斯-约当消元；奇异矩阵返回单位矩阵（与 .NET 的容错行为一致），不抛异常。对可逆矩阵满足 M·M⁻¹=Identity。</summary>
        /// <returns>逆矩阵；当主元绝对值小于 1e-15（视为奇异）时返回 Identity()。</returns>
        [[nodiscard]] Matrix4x4 Invert() const noexcept
        {
            double augmented[4][8];
            for (SizeType row = 0; row < 4; ++row)
            {
                for (SizeType column = 0; column < 4; ++column)
                {
                    augmented[row][column] = static_cast<double>(At(row, column));
                    augmented[row][column + 4] = (row == column) ? 1.0 : 0.0;
                }
            }

            for (SizeType column = 0; column < 4; ++column)
            {
                SizeType pivot = column;
                for (SizeType row = column + 1; row < 4; ++row)
                {
                    if (std::fabs(augmented[row][column]) > std::fabs(augmented[pivot][column]))
                    {
                        pivot = row;
                    }
                }
                if (std::fabs(augmented[pivot][column]) < 1e-15)
                {
                    return Identity();
                }
                if (pivot != column)
                {
                    for (SizeType k = 0; k < 8; ++k)
                    {
                        double swap = augmented[column][k];
                        augmented[column][k] = augmented[pivot][k];
                        augmented[pivot][k] = swap;
                    }
                }

                double divisor = augmented[column][column];
                for (SizeType k = 0; k < 8; ++k)
                {
                    augmented[column][k] /= divisor;
                }

                for (SizeType row = 0; row < 4; ++row)
                {
                    if (row == column)
                    {
                        continue;
                    }
                    double factor = augmented[row][column];
                    if (factor == 0.0)
                    {
                        continue;
                    }
                    for (SizeType k = 0; k < 8; ++k)
                    {
                        augmented[row][k] -= factor * augmented[column][k];
                    }
                }
            }

            Matrix4x4 result;
            for (SizeType row = 0; row < 4; ++row)
            {
                for (SizeType column = 0; column < 4; ++column)
                {
                    result.SetAt(row, column, static_cast<float>(augmented[row][column + 4]));
                }
            }
            return result;
        }
    };

    // ========================================================================
    //  Plane
    // ========================================================================
    /// <summary>类型 <c>Plane</c>：职责与用法见下列公开成员。</summary>
    struct Plane
    {
        /// <summary>平面的法向量，决定平面朝向；与 D 共同定义方程 Dot(Normal, point) + D = 0。调用方应保证其为单位向量以便距离计算有意义。</summary>
        Vector3 Normal;
        /// <summary>函数 <c>Dot</c>：按参数完成对应操作。</summary>
        /// <param name="Normal">输入参数 <c>Normal</c>。</param>
        /// <param name="point">输入参数 <c>point</c>。</param>
        /// <returns>操作结果。</returns>
        float D;    ///< 平面方程：Dot(Normal, point) + D = 0

        /// <summary>构造默认平面：法线为 Y 轴单位向量、D=0，即 y=0 的水平面。</summary>
        constexpr Plane() noexcept : Normal(Vector3::UnitY()), D(0.0f) {}
        /// <summary>用给定的法向量与常数 D 构造平面，满足 Dot(normal, point) + d = 0 的点在平面上。约定 normal 为单位向量，否则距离计算需先归一化。</summary>
        /// <param name="normal">平面法向量，理想为单位向量；零向量定义无效平面。</param>
        /// <param name="d">平面方程常数项，等于法线方向上原点到平面的有符号距离的负值。</param>
        Plane(const Vector3& normal, float d) noexcept : Normal(normal), D(d) {}

        /// <summary>由三点构造平面（逆时针顺序决定法线方向）。退化情形：三点共线时叉积为零，归一化得到零法线，平面无效。</summary>
        [[nodiscard]] static Plane CreateFromVertices(const Vector3& point1,
                                                      const Vector3& point2,
                                                      const Vector3& point3) noexcept
        {
            Vector3 normal = Vector3::Cross(point2 - point1, point3 - point1).Normalize();
            return Plane(normal, -Vector3::Dot(normal, point1));
        }

        /// <summary>把平面的法向量归一化为单位长度，并按相同比例缩放 D，使平面方程不变但距离计算直接有效。退化情形：法线为零时原样返回，避免除零。</summary>
        /// <param name="plane">待归一化的平面，其法线可为任意非零长度。</param>
        /// <returns>法线为单位长度的等价平面；原法线为零时返回原平面。</returns>
        [[nodiscard]] static Plane Normalize(const Plane& plane) noexcept
        {
            float magnitude = plane.Normal.Length();
            if (magnitude == 0.0f)
            {
                return plane;
            }
            float inverse = 1.0f / magnitude;
            return Plane(plane.Normal * inverse, plane.D * inverse);
        }

        /// <summary>Normalize 的实例重载，返回法线已归一化的等价平面。</summary>
        /// <returns>法线为单位长度的平面；原法线为零时返回自身。</returns>
        [[nodiscard]] Plane Normalize() const noexcept
        {
            return Normalize(*this);
        }

        /// <summary>点到平面的有符号距离：Dot(Normal, point) + D。法线为单位向量时结果即真实距离，符号表示点位于法线正向还是负向一侧。</summary>
        /// <param name="point">待求距离的点坐标。</param>
        /// <returns>有符号距离；0 表示点恰在平面上，正值在法线正向一侧，负值在另一侧。</returns>
        [[nodiscard]] float DotCoordinate(const Vector3& point) const noexcept
        {
            return Vector3::Dot(Normal, point) + D;
        }

        /// <summary>计算平面法向量与给定向量的点积，用于判断某方向与平面法线的夹角关系（平行、垂直或同向）。</summary>
        /// <param name="normal">参与点积的方向向量，无需为单位向量。</param>
        /// <returns>点积标量：为 0 表示该方向平行于平面。</returns>
        [[nodiscard]] float DotNormal(const Vector3& normal) const noexcept
        {
            return Vector3::Dot(Normal, normal);
        }
    };

    // ========================================================================
    //  延迟定义的变换
    // ========================================================================
    /// <summary>函数 <c>Transform</c>：按参数完成对应操作。</summary>
    /// <param name="position">输入参数 <c>position</c>。</param>
    /// <param name="matrix">输入参数 <c>matrix</c>。</param>
    /// <returns>操作结果。</returns>
    inline Vector2 Vector2::Transform(const Vector2& position, const Matrix3x2& matrix) noexcept
    {
        return Vector2(position.X * matrix.M11 + position.Y * matrix.M21 + matrix.M31,
                       position.X * matrix.M12 + position.Y * matrix.M22 + matrix.M32);
    }

    /// <summary>函数 <c>Transform</c>：按参数完成对应操作。</summary>
    /// <param name="position">输入参数 <c>position</c>。</param>
    /// <param name="matrix">输入参数 <c>matrix</c>。</param>
    /// <returns>操作结果。</returns>
    inline Vector3 Vector3::Transform(const Vector3& position, const Matrix4x4& matrix) noexcept
    {
        float x = position.X * matrix.M11 + position.Y * matrix.M21 + position.Z * matrix.M31 + matrix.M41;
        float y = position.X * matrix.M12 + position.Y * matrix.M22 + position.Z * matrix.M32 + matrix.M42;
        float z = position.X * matrix.M13 + position.Y * matrix.M23 + position.Z * matrix.M33 + matrix.M43;
        float w = position.X * matrix.M14 + position.Y * matrix.M24 + position.Z * matrix.M34 + matrix.M44;
        if (w != 0.0f && w != 1.0f)
        {
            float inverse = 1.0f / w;
            return Vector3(x * inverse, y * inverse, z * inverse);
        }
        return Vector3(x, y, z);
    }

    /// <summary>函数 <c>TransformNormal</c>：按参数完成对应操作。</summary>
    /// <param name="normal">输入参数 <c>normal</c>。</param>
    /// <param name="matrix">输入参数 <c>matrix</c>。</param>
    /// <returns>操作结果。</returns>
    inline Vector3 Vector3::TransformNormal(const Vector3& normal, const Matrix4x4& matrix) noexcept
    {
        return Vector3(
            normal.X * matrix.M11 + normal.Y * matrix.M21 + normal.Z * matrix.M31,
            normal.X * matrix.M12 + normal.Y * matrix.M22 + normal.Z * matrix.M32,
            normal.X * matrix.M13 + normal.Y * matrix.M23 + normal.Z * matrix.M33);
    }

    /// <summary>函数 <c>Transform</c>：按参数完成对应操作。</summary>
    /// <param name="position">输入参数 <c>position</c>。</param>
    /// <param name="rotation">输入参数 <c>rotation</c>。</param>
    /// <returns>操作结果。</returns>
    inline Vector3 Vector3::Transform(const Vector3& position, const Quaternion& rotation) noexcept
    {
        return Transform(position, Matrix4x4::CreateFromQuaternion(rotation));
    }

    /// <summary>函数 <c>Transform</c>：按参数完成对应操作。</summary>
    /// <param name="vector">输入参数 <c>vector</c>。</param>
    /// <param name="matrix">输入参数 <c>matrix</c>。</param>
    /// <returns>操作结果。</returns>
    inline Vector4 Vector4::Transform(const Vector4& vector, const Matrix4x4& matrix) noexcept
    {
        return Vector4(
            vector.X * matrix.M11 + vector.Y * matrix.M21 + vector.Z * matrix.M31 + vector.W * matrix.M41,
            vector.X * matrix.M12 + vector.Y * matrix.M22 + vector.Z * matrix.M32 + vector.W * matrix.M42,
            vector.X * matrix.M13 + vector.Y * matrix.M23 + vector.Z * matrix.M33 + vector.W * matrix.M43,
            vector.X * matrix.M14 + vector.Y * matrix.M24 + vector.Z * matrix.M34 + vector.W * matrix.M44);
    }

    /// <summary>函数 <c>CreateFromRotationMatrix</c>：按参数完成对应操作。</summary>
    /// <param name="matrix">输入参数 <c>matrix</c>。</param>
    /// <returns>操作结果。</returns>
    inline Quaternion Quaternion::CreateFromRotationMatrix(const Matrix4x4& matrix) noexcept
    {
        float trace = matrix.M11 + matrix.M22 + matrix.M33;
        if (trace > 0.0f)
        {
            float scale = std::sqrt(trace + 1.0f) * 2.0f;
            return Quaternion((matrix.M23 - matrix.M32) / scale,
                              (matrix.M31 - matrix.M13) / scale,
                              (matrix.M12 - matrix.M21) / scale,
                              0.25f * scale);
        }
        if (matrix.M11 > matrix.M22 && matrix.M11 > matrix.M33)
        {
            float scale = std::sqrt(1.0f + matrix.M11 - matrix.M22 - matrix.M33) * 2.0f;
            return Quaternion(0.25f * scale,
                              (matrix.M21 + matrix.M12) / scale,
                              (matrix.M31 + matrix.M13) / scale,
                              (matrix.M23 - matrix.M32) / scale);
        }
        if (matrix.M22 > matrix.M33)
        {
            float scale = std::sqrt(1.0f + matrix.M22 - matrix.M11 - matrix.M33) * 2.0f;
            return Quaternion((matrix.M21 + matrix.M12) / scale,
                              0.25f * scale,
                              (matrix.M32 + matrix.M23) / scale,
                              (matrix.M31 - matrix.M13) / scale);
        }
        {
            float scale = std::sqrt(1.0f + matrix.M33 - matrix.M11 - matrix.M22) * 2.0f;
            return Quaternion((matrix.M31 + matrix.M13) / scale,
                              (matrix.M32 + matrix.M23) / scale,
                              0.25f * scale,
                              (matrix.M12 - matrix.M21) / scale);
        }
    }
}  // namespace ASL::Numerics
