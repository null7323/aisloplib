#pragma once

// ============================================================================
//  ASL/Drawing/Drawing2D/Matrix.h
//  3x2 仿射矩阵 —— 对应 System.Drawing.Drawing2D.Matrix
//
//  支持
//  --------------------------------------------------------------------------
//  * 单位 / 平移 / 缩放 / 旋转（含绕指定中心旋转）的构造
//  * 矩阵级联（Multiply）、就地累加变换（Translate / Scale / Rotate / RotateAt）
//  * 求逆（Try 与就地两种形式，奇异时安全退化）
//  * 点变换、向量变换（忽略平移）、批量点变换
//  * 容差比较与文本化，便于断言与日志
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 元素访问器额外提供 <c>TryInvert</c>；.NET 只有 <c>Invert</c>，奇异时抛异常，
//    这里改为返回 false / 静默不修改。
//  * <c>Translate</c> / <c>Scale</c> / <c>Rotate</c> / <c>RotateAt</c> 采用与
//    <c>Multiply</c> 一致的"追加"语义（<c>this = this * 该变换</c>）；.NET 这些
//    方法是"前置"语义。需要 .NET 的先后次序时，自行用静态工厂配合 <c>Multiply</c>
//    组合即可。
//  * 不含透视（齐次 w）分量，只有 2D 仿射六元组。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "../../String.h"
#include "../Primitives.h"

#include <cmath>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Drawing2D
{
    /// <summary>3x2 仿射矩阵，把 2D 点映射为 2D 点。</summary>
    /// <remarks>
    /// <para><b>行向量约定</b>：点按行向量放在左侧参与乘法，矩阵补成 3x3 齐次形式，
    /// 第三列恒为 (0, 0, 1)：</para>
    /// <code>
    ///                 | M11  M12  0 |
    /// [x' y' 1] = [x y 1] * | M21  M22  0 |
    ///                 | dx   dy   1 |
    /// </code>
    /// <para>展开即：<c>x' = x * M11 + y * M21 + dx</c>，<c>y' = x * M12 + y * M22 + dy</c>。
    /// 这与 .NET 的 <c>System.Drawing.Drawing2D.Matrix</c> 完全一致，因此
    /// <c>Multiply(other)</c> 表示"先应用 this、再应用 other"（<c>this = this * other</c>），
    /// 与数学上的右乘链保持一致，阅读级联代码时按从左到右的应用顺序理解即可。</para>
    /// <para><b>角度</b>：一律以度为单位，且顺时针为正。屏幕坐标系 y 轴向下，
    /// 所以顺时针旋转把 (1, 0) 送到 (0, 1)，即 <c>M11 = cos</c>、<c>M12 = sin</c>、
    /// <c>M21 = -sin</c>、<c>M22 = cos</c>。</para>
    /// <para><b>范围</b>：只建模 2D 仿射（旋转、缩放、切变、平移），不含透视投影。
    /// 可逆性由线性部分的行列式 <c>M11 * M22 - M12 * M21</c> 判定，
    /// 绝对值大于 1e-12 视为可逆；奇异时 <c>Invert</c> 静默保持原值、不抛异常，
    /// <c>TryInvert</c> 返回 false。</para>
    /// <para><b>成员布局</b>：六个 <c>Float32</c> 依次为 m11、m12、m21、m22、dx、dy，
    /// 与 .NET 的字段顺序相同，可安全地按值拷贝、放入容器或按地址传给图形后端。</para>
    /// </remarks>
    class Matrix final
    {
    public:
        /// <summary>构造单位矩阵（不变换任何点）。</summary>
        /// <remarks>等价于 <c>Identity()</c>；元素为 m11 = m22 = 1，其余为 0。</remarks>
        Matrix() noexcept
            : m11(1.0f), m12(0.0f), m21(0.0f), m22(1.0f), dx(0.0f), dy(0.0f)
        {
        }

        /// <summary>用六个元素直接构造矩阵。</summary>
        /// <param name="m11">第一行第一列，x 对 x' 的贡献系数。</param>
        /// <param name="m12">第一行第二列，x 对 y' 的贡献系数（y 向下时即顺时针切变/旋转项）。</param>
        /// <param name="m21">第二行第一列，y 对 x' 的贡献系数。</param>
        /// <param name="m22">第二行第二列，y 对 y' 的贡献系数。</param>
        /// <param name="dx">水平平移量（第三行第一列）。</param>
        /// <param name="dy">垂直平移量（第三行第二列）。</param>
        /// <remarks>不做任何校验：允许奇异矩阵，可逆性由调用方通过 <c>IsInvertible</c> 判断。</remarks>
        Matrix(Float32 m11, Float32 m12, Float32 m21, Float32 m22, Float32 dx, Float32 dy) noexcept
            : m11(m11), m12(m12), m21(m21), m22(m22), dx(dx), dy(dy)
        {
        }

        // ---- 静态工厂 ------------------------------------------------------
        /// <summary>返回单位矩阵。</summary>
        /// <returns>m11 = m22 = 1、其余元素为 0 的矩阵。</returns>
        [[nodiscard]] static Matrix Identity() noexcept { return Matrix(); }

        /// <summary>构造纯平移矩阵，把点整体右移 dx、下移 dy。</summary>
        /// <param name="dx">水平平移量，正数向右。</param>
        /// <param name="dy">垂直平移量，正数向下（屏幕坐标）。</param>
        /// <returns>线性部分为单位阵、偏移为 (dx, dy) 的矩阵。</returns>
        [[nodiscard]] static Matrix Translation(Float32 dx, Float32 dy) noexcept
        {
            Matrix result;
            result.dx = dx;
            result.dy = dy;
            return result;
        }

        /// <summary>构造以原点为中心的缩放矩阵。</summary>
        /// <param name="sx">x 方向缩放系数，1 表示不变，负数表示镜像。</param>
        /// <param name="sy">y 方向缩放系数，1 表示不变，负数表示镜像。</param>
        /// <returns>对角为 (sx, sy)、无平移的矩阵；任一分量为 0 时矩阵奇异。</returns>
        [[nodiscard]] static Matrix Scaling(Float32 sx, Float32 sy) noexcept
        {
            Matrix result;
            result.m11 = sx;
            result.m22 = sy;
            return result;
        }

        /// <summary>构造绕原点顺时针旋转的矩阵。</summary>
        /// <param name="degrees">旋转角度，单位为度；正数表示顺时针（配合 y 向下的屏幕坐标）。</param>
        /// <returns>线性部分为 (cos, sin; -sin, cos)、无平移的矩阵。</returns>
        /// <remarks>内部先换算成弧度再取 sin / cos；大角度与负角度同样有效。</remarks>
        [[nodiscard]] static Matrix Rotation(Float32 degrees) noexcept
        {
            const Float32 radians = degrees * (3.14159265358979323846f / 180.0f);
            const Float32 cosine = std::cos(radians);
            const Float32 sine = std::sin(radians);

            Matrix result;
            result.m11 = cosine;
            result.m12 = sine;
            result.m21 = -sine;
            result.m22 = cosine;
            return result;
        }

        /// <summary>构造绕任意中心点顺时针旋转的矩阵。</summary>
        /// <param name="degrees">旋转角度，单位为度，正数表示顺时针。</param>
        /// <param name="centerX">旋转中心的 x 坐标，该点在变换后保持不动。</param>
        /// <param name="centerY">旋转中心的 y 坐标，该点在变换后保持不动。</param>
        /// <returns>与 <c>Translation(center).Multiply(Rotation).Multiply(Translation(-center))</c>
        /// 等价的合并矩阵，但一次算完偏移，不产生中间矩阵。</returns>
        /// <remarks>实现上是先把中心平移到原点、旋转、再平移回去；这里直接写偏移量，
        /// 省掉两次矩阵乘法。<c>RotationAt(0, ...)</c> 得到单位矩阵（误差为浮点舍入级别）。</remarks>
        [[nodiscard]] static Matrix RotationAt(Float32 degrees, Float32 centerX, Float32 centerY) noexcept
        {
            const Float32 radians = degrees * (3.14159265358979323846f / 180.0f);
            const Float32 cosine = std::cos(radians);
            const Float32 sine = std::sin(radians);

            // 偏移 = 中心 - 旋转后的中心，展开后即 (cx - cx*cos + cy*sin, cy - cx*sin - cy*cos)。
            Matrix result;
            result.m11 = cosine;
            result.m12 = sine;
            result.m21 = -sine;
            result.m22 = cosine;
            result.dx = centerX - centerX * cosine + centerY * sine;
            result.dy = centerY - centerX * sine - centerY * cosine;
            return result;
        }

        // ---- 元素访问 ------------------------------------------------------
        /// <summary>取第一行第一列元素（x 到 x' 的系数）。</summary>
        /// <returns>当前矩阵的 M11。</returns>
        [[nodiscard]] Float32 M11() const noexcept { return m11; }

        /// <summary>取第一行第二列元素（x 到 y' 的系数）。</summary>
        /// <returns>当前矩阵的 M12。</returns>
        [[nodiscard]] Float32 M12() const noexcept { return m12; }

        /// <summary>取第二行第一列元素（y 到 x' 的系数）。</summary>
        /// <returns>当前矩阵的 M21。</returns>
        [[nodiscard]] Float32 M21() const noexcept { return m21; }

        /// <summary>取第二行第二列元素（y 到 y' 的系数）。</summary>
        /// <returns>当前矩阵的 M22。</returns>
        [[nodiscard]] Float32 M22() const noexcept { return m22; }

        /// <summary>取水平平移量（第三行第一列，对应 .NET 的 OffsetX）。</summary>
        /// <returns>变换后附加到 x' 的偏移。</returns>
        [[nodiscard]] Float32 OffsetX() const noexcept { return dx; }

        /// <summary>取垂直平移量（第三行第二列，对应 .NET 的 OffsetY）。</summary>
        /// <returns>变换后附加到 y' 的偏移。</returns>
        [[nodiscard]] Float32 OffsetY() const noexcept { return dy; }

        /// <summary>一次性改写全部六个元素。</summary>
        /// <param name="m11">第一行第一列。</param>
        /// <param name="m12">第一行第二列。</param>
        /// <param name="m21">第二行第一列。</param>
        /// <param name="m22">第二行第二列。</param>
        /// <param name="dx">水平平移量。</param>
        /// <param name="dy">垂直平移量。</param>
        /// <remarks>不做校验，可直接写入奇异矩阵；不改变对象的其他状态（本类无其他状态）。</remarks>
        void SetElements(Float32 m11, Float32 m12, Float32 m21, Float32 m22, Float32 dx, Float32 dy) noexcept
        {
            this->m11 = m11;
            this->m12 = m12;
            this->m21 = m21;
            this->m22 = m22;
            this->dx = dx;
            this->dy = dy;
        }

        // ---- 状态查询 ------------------------------------------------------
        /// <summary>判断矩阵是否严格等于单位矩阵。</summary>
        /// <returns>六个元素逐个精确相等时为 <c>true</c>。</returns>
        /// <remarks>这里是精确比较（与 .NET 的 <c>IsIdentity</c> 相同）：经过旋转/求逆等
        /// 浮点运算后，即使结果"看起来"是单位阵也可能返回 false。需要容差判断时用
        /// <c>Equals(Identity())</c>。</remarks>
        [[nodiscard]] bool IsIdentity() const noexcept
        {
            return m11 == 1.0f && m12 == 0.0f && m21 == 0.0f && m22 == 1.0f && dx == 0.0f &&
                   dy == 0.0f;
        }

        /// <summary>判断矩阵是否可逆（线性部分行列式绝对值大于 1e-12）。</summary>
        /// <returns>可逆时为 <c>true</c>；退化（如某方向缩放为 0）或含 NaN 时为 <c>false</c>。</returns>
        /// <remarks>阈值 1e-12 针对 <c>Float32</c> 单精度设计：既能挡掉真正奇异的矩阵，
        /// 又不会因为旋转累积误差把正常的近似正交矩阵判成奇异。</remarks>
        [[nodiscard]] bool IsInvertible() const noexcept
        {
            const Float32 determinant = m11 * m22 - m12 * m21;
            return std::fabs(determinant) > DeterminantEpsilon;
        }

        /// <summary>尝试求逆矩阵，结果写入 <paramref name="out"/>。</summary>
        /// <param name="out">输出参数；仅在返回 <c>true</c> 时被写入，失败时保持原值。</param>
        /// <returns>矩阵可逆时返回 <c>true</c>，奇异时返回 <c>false</c> 且不改动 <paramref name="out"/>。</returns>
        /// <remarks>不抛异常，适合在渲染循环等无异常路径中调用。逆矩阵满足
        /// <c>this.Multiply(out)</c> 为单位矩阵（在浮点误差内成立）。</remarks>
        [[nodiscard]] bool TryInvert(Matrix& out) const noexcept
        {
            const Float32 determinant = m11 * m22 - m12 * m21;
            if (std::fabs(determinant) <= DeterminantEpsilon)
            {
                return false;
            }

            // 线性部分取逆：1/det * | m22 -m12; -m21 m11 |；
            // 偏移取逆：o' = -o * L^-1，即 (-dx*m22 + dy*m21, dx*m12 - dy*m11) / det。
            const Float32 inverseDeterminant = 1.0f / determinant;
            out.m11 = m22 * inverseDeterminant;
            out.m12 = -m12 * inverseDeterminant;
            out.m21 = -m21 * inverseDeterminant;
            out.m22 = m11 * inverseDeterminant;
            out.dx = (-dx * m22 + dy * m21) * inverseDeterminant;
            out.dy = (dx * m12 - dy * m11) * inverseDeterminant;
            return true;
        }

        /// <summary>就地求逆。</summary>
        /// <remarks>矩阵奇异时静默保持原值、不抛异常（与 .NET 抛
        /// <c>InvalidOperationException</c> 不同，便于在绘制路径中无条件调用）。
        /// 需要区分"是否真的求逆成功"时改用 <c>TryInvert</c>。</remarks>
        void Invert() noexcept
        {
            Matrix inverse;
            if (TryInvert(inverse))
            {
                *this = inverse;
            }
        }

        // ---- 就地累加变换 --------------------------------------------------
        /// <summary>在当前变换之后再追加一次平移。</summary>
        /// <param name="dx">水平平移量，正数向右。</param>
        /// <param name="dy">垂直平移量，正数向下。</param>
        /// <remarks>语义等价于 <c>Multiply(Translation(dx, dy))</c>：线性部分不变，偏移量直接
        /// 加上 (dx, dy)。"追加"意味着平移作用在已有变换的<b>输出</b>坐标系里，
        /// 所以它不会被当前矩阵的缩放或旋转再放大一次；.NET 的同名方法相反，
        /// 会先把平移量过一遍线性部分。</remarks>
        void Translate(Float32 dx, Float32 dy) noexcept
        {
            Multiply(Translation(dx, dy));
        }

        /// <summary>在当前变换之后再追加一次以原点为中心的缩放。</summary>
        /// <param name="sx">x 方向缩放系数。</param>
        /// <param name="sy">y 方向缩放系数。</param>
        /// <remarks>语义等价于 <c>Multiply(Scaling(sx, sy))</c>：两列线性系数各乘一份缩放，
        /// 偏移量也按 (sx, sy) 缩放——先平移后缩放时，已经产生的位移同样被放大或缩小。
        /// 想保持某个点不动，请围绕该点缩放（先 <c>Translation(-p)</c> 再 <c>Scale</c>
        /// 再 <c>Translation(p)</c>，或直接用静态工厂组合）。</remarks>
        void Scale(Float32 sx, Float32 sy) noexcept
        {
            Multiply(Scaling(sx, sy));
        }

        /// <summary>在当前变换之后再追加一次绕原点的顺时针旋转。</summary>
        /// <param name="degrees">旋转角度，单位为度，正数表示顺时针。</param>
        /// <remarks>语义等价于 <c>Multiply(Rotation(degrees))</c>：旋转作用在输出坐标系里，
        /// 因此偏移量也会绕原点被转过去（先平移再旋转 ≠ 绕平移后的点旋转）。
        /// 需要绕某个固定点旋转时用 <c>RotateAt</c>。</remarks>
        void Rotate(Float32 degrees) noexcept
        {
            Multiply(Rotation(degrees));
        }

        /// <summary>在当前变换之后再追加一次绕指定中心的顺时针旋转。</summary>
        /// <param name="degrees">旋转角度，单位为度，正数表示顺时针。</param>
        /// <param name="centerX">旋转中心的 x 坐标。</param>
        /// <param name="centerY">旋转中心的 y 坐标。</param>
        /// <remarks>等价于 <c>Multiply(RotationAt(degrees, centerX, centerY))</c>。
        /// 中心点在<b>当前变换的输出坐标系</b>中保持不动。</remarks>
        void RotateAt(Float32 degrees, Float32 centerX, Float32 centerY) noexcept
        {
            Multiply(RotationAt(degrees, centerX, centerY));
        }

        /// <summary>级联另一个矩阵：<c>this = this * other</c>。</summary>
        /// <param name="other">要追加的矩阵，允许传入 <c>*this</c> 自身。</param>
        /// <remarks>按行向量约定，结果是"先应用 this、再应用 other"，与
        /// <c>MatrixOrder.Append</c> 的含义相同（.NET 的 <c>Multiply</c> 默认是前置）。
        /// 展开后六个元素为：
        /// <code>
        /// m11' = m11*M11 + m12*M21        m12' = m11*M12 + m12*M22
        /// m21' = m21*M11 + m22*M21        m22' = m21*M12 + m22*M22
        /// dx'  = dx*M11  + dy*M21  + Dx   dy'  = dx*M12 + dy*M22 + Dy
        /// </code>
        /// 全部元素先读入局部变量再写回，因此 <c>m.Multiply(m)</c> 不会读到半新半旧的值。</remarks>
        void Multiply(const Matrix& other) noexcept
        {
            const Float32 a11 = m11;
            const Float32 a12 = m12;
            const Float32 a21 = m21;
            const Float32 a22 = m22;
            const Float32 adx = dx;
            const Float32 ady = dy;

            m11 = a11 * other.m11 + a12 * other.m21;
            m12 = a11 * other.m12 + a12 * other.m22;
            m21 = a21 * other.m11 + a22 * other.m21;
            m22 = a21 * other.m12 + a22 * other.m22;
            dx = adx * other.m11 + ady * other.m21 + other.dx;
            dy = adx * other.m12 + ady * other.m22 + other.dy;
        }

        /// <summary>恢复成单位矩阵。</summary>
        /// <remarks>等价于 <c>*this = Matrix()</c>；对象依旧可用，不释放任何资源。</remarks>
        void Reset() noexcept
        {
            m11 = 1.0f;
            m12 = 0.0f;
            m21 = 0.0f;
            m22 = 1.0f;
            dx = 0.0f;
            dy = 0.0f;
        }

        // ---- 点 / 向量变换 -------------------------------------------------
        /// <summary>把点按当前矩阵变换（含平移）。</summary>
        /// <param name="point">待变换的点。</param>
        /// <returns>变换后的点：<c>(x*M11 + y*M21 + dx, x*M12 + y*M22 + dy)</c>。</returns>
        /// <remarks>纯算术，不分配内存，因此是 <c>noexcept</c>。</remarks>
        [[nodiscard]] PointF TransformPoint(const PointF& point) const noexcept
        {
            return PointF(point.X * m11 + point.Y * m21 + dx, point.X * m12 + point.Y * m22 + dy);
        }

        /// <summary>把向量按当前矩阵的线性部分变换（忽略平移）。</summary>
        /// <param name="vector">待变换的向量，语义上不是位置而是方向/长度。</param>
        /// <returns>只经线性部分变换的向量：<c>(x*M11 + y*M21, x*M12 + y*M22)</c>。</returns>
        /// <remarks>用于变换法线、方向、速度等量：平移不改变它们，若走
        /// <c>TransformPoint</c> 会把偏移错误地累加进去。</remarks>
        [[nodiscard]] PointF TransformVector(const PointF& vector) const noexcept
        {
            return PointF(vector.X * m11 + vector.Y * m21, vector.X * m12 + vector.Y * m22);
        }

        /// <summary>批量变换点序列，返回新列表，不修改入参。</summary>
        /// <param name="points">待变换的点序列，允许为空。</param>
        /// <returns>与入参等长、顺序一致的变换结果；入参为空时返回空列表。</returns>
        /// <remarks>会分配内存，所以不是 <c>noexcept</c>。内部先 <c>Reserve</c> 再逐个
        /// <c>PushBack</c>，避免扩容搬移。</remarks>
        [[nodiscard]] Collections::List<PointF> TransformPoints(const Collections::List<PointF>& points) const
        {
            Collections::List<PointF> result;
            result.Reserve(points.Count());
            for (ASL::SizeType i = 0; i < points.Count(); ++i)
            {
                result.PushBack(TransformPoint(points[i]));
            }
            return result;
        }

        // ---- 比较与诊断 ----------------------------------------------------
        /// <summary>按容差逐元素比较两个矩阵。</summary>
        /// <param name="other">参与比较的另一个矩阵。</param>
        /// <param name="tolerance">允许的最大绝对误差（应取非负值）；用绝对值比较，不区分正负偏差。</param>
        /// <returns>六个元素的绝对差都不超过 <paramref name="tolerance"/> 时返回 <c>true</c>。</returns>
        /// <remarks>用于断言与测试：浮点运算（旋转、求逆）之后用精确比较几乎必然失败，
        /// 单精度下 1e-5f 左右的容差即可稳定判断"是否为同一变换"。</remarks>
        [[nodiscard]] bool Equals(const Matrix& other, Float32 tolerance = 1e-5f) const noexcept
        {
            return std::fabs(m11 - other.m11) <= tolerance && std::fabs(m12 - other.m12) <= tolerance &&
                   std::fabs(m21 - other.m21) <= tolerance && std::fabs(m22 - other.m22) <= tolerance &&
                   std::fabs(dx - other.dx) <= tolerance && std::fabs(dy - other.dy) <= tolerance;
        }

        /// <summary>导出便于阅读与断言的文本表示。</summary>
        /// <returns>形如 <c>"M11=1,M12=0,M21=0,M22=1,OffsetX=10,OffsetY=20"</c> 的字符串。</returns>
        /// <remarks>字段顺序与元素访问器的声明顺序一致，数值按最短往返格式输出
        /// （整数值不带小数点）。仅用于日志与测试，格式不保证跨版本稳定。</remarks>
        [[nodiscard]] String ToText() const
        {
            StringBuilder builder;
            builder.Append("M11=");
            builder.Append(m11);
            builder.Append(",M12=");
            builder.Append(m12);
            builder.Append(",M21=");
            builder.Append(m21);
            builder.Append(",M22=");
            builder.Append(m22);
            builder.Append(",OffsetX=");
            builder.Append(dx);
            builder.Append(",OffsetY=");
            builder.Append(dy);
            return builder.ToStringMove();
        }

    private:
        /// <summary>判定可逆性的行列式阈值；低于等于它视为奇异。</summary>
        static constexpr Float32 DeterminantEpsilon = 1e-12f;

        /// <summary>第一行第一列：x 对 x' 的系数。</summary>
        Float32 m11;
        /// <summary>第一行第二列：x 对 y' 的系数。</summary>
        Float32 m12;
        /// <summary>第二行第一列：y 对 x' 的系数。</summary>
        Float32 m21;
        /// <summary>第二行第二列：y 对 y' 的系数。</summary>
        Float32 m22;
        /// <summary>水平平移量（第三行第一列）。</summary>
        Float32 dx;
        /// <summary>垂直平移量（第三行第二列）。</summary>
        Float32 dy;
    };

}  // namespace ASL::Drawing::Drawing2D

#endif  // ASL_ENABLE_DRAWING
