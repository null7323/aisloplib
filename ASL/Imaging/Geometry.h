#pragma once

// ============================================================================
//  ASL/Imaging/Geometry.h
//  几何变换 —— 仿射 / 透视 / 任意重映射（对标 cv2.warpAffine / warpPerspective）
//
//  能力边界
//  --------------------------------------------------------------------------
//    * AffineMatrix：2×3 仿射矩阵，Translation / Scaling / Rotation 构造，
//      可级联（Multiply）、可求逆；
//    * WarpAffine / Rotate(任意角度, 可扩展画布) / Remap；
//    * HomographyMatrix + TryComputeHomography（由 4 组对应点解 8 元线性方程组）
//      + WarpPerspective。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 全部采用**逆向映射**（对目标像素反算源坐标），这样不会在放大时留下空洞；
//  2. 越界处理沿用 Processing.h 的三档 BorderMode；Zero 模式下取 fillValue
//     （而不是卷积里的 0），与 cv2 的 borderValue 语义一致；
//  3. 坐标系约定：原点在左上、y 向下，因此 Rotation(+90°) 在屏幕上看是顺时针，
//     与 Rotate90 的方向一致；
//  4. 矩阵不可逆（行列式过小）时返回空图而不是产出垃圾像素。
// ============================================================================

#include "Processing.h"

#include <cmath>
#include <vector>

#if ASL_ENABLE_DRAWING

namespace ASL::Imaging
{
    /// <summary>2×3 仿射变换矩阵。</summary>
    /// <remarks>
    /// 按行存两个方程：
    /// <c>x' = M00*x + M01*y + M02</c>、<c>y' = M10*x + M11*y + M12</c>。
    /// </remarks>
    struct AffineMatrix final
    {
        /// <summary>第 1 行第 1 列。</summary>
        Float64 M00 = 1.0;
        /// <summary>第 1 行第 2 列。</summary>
        Float64 M01 = 0.0;
        /// <summary>第 1 行第 3 列（平移 x）。</summary>
        Float64 M02 = 0.0;
        /// <summary>第 2 行第 1 列。</summary>
        Float64 M10 = 0.0;
        /// <summary>第 2 行第 2 列。</summary>
        Float64 M11 = 1.0;
        /// <summary>第 2 行第 3 列（平移 y）。</summary>
        Float64 M12 = 0.0;

        /// <summary>单位矩阵。</summary>
        /// <returns>不做任何变换的矩阵。</returns>
        [[nodiscard]] static AffineMatrix Identity() noexcept
        {
            return AffineMatrix();
        }

        /// <summary>平移矩阵。</summary>
        /// <param name="dx">x 方向位移。</param>
        /// <param name="dy">y 方向位移。</param>
        /// <returns>平移矩阵。</returns>
        [[nodiscard]] static AffineMatrix Translation(Float64 dx, Float64 dy) noexcept
        {
            AffineMatrix matrix;
            matrix.M02 = dx;
            matrix.M12 = dy;
            return matrix;
        }

        /// <summary>缩放矩阵（以原点为中心）。</summary>
        /// <param name="scaleX">x 方向缩放。</param>
        /// <param name="scaleY">y 方向缩放。</param>
        /// <returns>缩放矩阵。</returns>
        [[nodiscard]] static AffineMatrix Scaling(Float64 scaleX, Float64 scaleY) noexcept
        {
            AffineMatrix matrix;
            matrix.M00 = scaleX;
            matrix.M11 = scaleY;
            return matrix;
        }

        /// <summary>旋转矩阵（以原点为中心，y 向下时正角度为顺时针）。</summary>
        /// <param name="degrees">角度（度）。</param>
        /// <returns>旋转矩阵。</returns>
        [[nodiscard]] static AffineMatrix Rotation(Float64 degrees) noexcept
        {
            Float64 cosine = 0.0;
            Float64 sine = 0.0;
            // 90° 的整数倍用精确值：cos(90°) 在浮点里是 6.1e-17 而不是 0，
            // 反变换后会把边缘像素算成 -1e-16，被判成越界而填成背景色
            const Float64 quarter = std::floor(degrees / 90.0 + 0.5);
            if (std::fabs(degrees - quarter * 90.0) < 1e-9)
            {
                Int32 quadrant = static_cast<Int32>(quarter) % 4;
                if (quadrant < 0)
                {
                    quadrant += 4;
                }
                switch (quadrant)
                {
                    case 0: cosine = 1.0; sine = 0.0; break;
                    case 1: cosine = 0.0; sine = 1.0; break;
                    case 2: cosine = -1.0; sine = 0.0; break;
                    default: cosine = 0.0; sine = -1.0; break;
                }
            }
            else
            {
                const Float64 radians = degrees * 3.14159265358979323846 / 180.0;
                cosine = std::cos(radians);
                sine = std::sin(radians);
            }
            AffineMatrix matrix;
            matrix.M00 = cosine;
            matrix.M01 = -sine;
            matrix.M10 = sine;
            matrix.M11 = cosine;
            return matrix;
        }

        /// <summary>绕指定点旋转。</summary>
        /// <param name="degrees">角度（度）。</param>
        /// <param name="centerX">旋转中心 x。</param>
        /// <param name="centerY">旋转中心 y。</param>
        /// <returns>旋转矩阵。</returns>
        [[nodiscard]] static AffineMatrix Rotation(Float64 degrees, Float64 centerX,
                                                   Float64 centerY) noexcept
        {
            const AffineMatrix toOrigin = Translation(-centerX, -centerY);
            const AffineMatrix back = Translation(centerX, centerY);
            return back.Multiply(Rotation(degrees)).Multiply(toOrigin);
        }

        /// <summary>矩阵乘法：先应用 <paramref name="other"/>，再应用本单位矩阵。</summary>
        /// <param name="other">先应用的矩阵。</param>
        /// <returns>复合矩阵。</returns>
        [[nodiscard]] AffineMatrix Multiply(const AffineMatrix& other) const noexcept
        {
            AffineMatrix result;
            result.M00 = M00 * other.M00 + M01 * other.M10;
            result.M01 = M00 * other.M01 + M01 * other.M11;
            result.M02 = M00 * other.M02 + M01 * other.M12 + M02;
            result.M10 = M10 * other.M00 + M11 * other.M10;
            result.M11 = M10 * other.M01 + M11 * other.M11;
            result.M12 = M10 * other.M02 + M11 * other.M12 + M12;
            return result;
        }

        /// <summary>行列式（用于判断是否可逆）。</summary>
        /// <returns>2×2 部分的行列式。</returns>
        [[nodiscard]] Float64 Determinant() const noexcept
        {
            return M00 * M11 - M01 * M10;
        }

        /// <summary>求逆矩阵。</summary>
        /// <param name="result">输出。</param>
        /// <returns>行列式绝对值大于 1e-12 时 true。</returns>
        [[nodiscard]] bool TryInvert(AffineMatrix& result) const noexcept
        {
            const Float64 determinant = Determinant();
            if (std::fabs(determinant) <= 1e-12)
            {
                return false;
            }
            const Float64 inverse = 1.0 / determinant;
            result.M00 = M11 * inverse;
            result.M01 = -M01 * inverse;
            result.M10 = -M10 * inverse;
            result.M11 = M00 * inverse;
            result.M02 = -(result.M00 * M02 + result.M01 * M12);
            result.M12 = -(result.M10 * M02 + result.M11 * M12);
            return true;
        }

        /// <summary>把一个点变换到目标坐标。</summary>
        /// <param name="x">源 x。</param>
        /// <param name="y">源 y。</param>
        /// <param name="outX">目标 x 输出。</param>
        /// <param name="outY">目标 y 输出。</param>
        void Apply(Float64 x, Float64 y, Float64& outX, Float64& outY) const noexcept
        {
            outX = M00 * x + M01 * y + M02;
            outY = M10 * x + M11 * y + M12;
        }
    };

    namespace GeometryDetail
    {
        /// <summary>双线性（或最近邻）采样一个浮点坐标。</summary>
        /// <param name="source">源图。</param>
        /// <param name="x">源坐标 x（像素中心为整数）。</param>
        /// <param name="y">源坐标 y。</param>
        /// <param name="mode">插值方式。</param>
        /// <param name="border">越界策略。</param>
        /// <param name="fillValue">越界填充值（仅 Zero 策略生效）。</param>
        /// <returns>采样结果。</returns>
        [[nodiscard]] inline Float64 SampleAt(const GrayImage& source, Float64 x, Float64 y,
                                              InterpolationMode mode, BorderMode border,
                                              UInt8 fillValue)
        {
            const Float64 maxX = static_cast<Float64>(source.Width()) - 1.0;
            const Float64 maxY = static_cast<Float64>(source.Height()) - 1.0;
            // 容差：矩阵运算会带来 1e-16 量级的误差，0.9999999999999 被判成越界
            // 就会在图像最外一圈留下一条错误的填充边
            const Float64 tolerance = 1e-9;
            if (x < -tolerance || y < -tolerance || x > maxX + tolerance ||
                y > maxY + tolerance)
            {
                if (border == BorderMode::Zero)
                {
                    return static_cast<Float64>(fillValue);
                }
            }
            // 只把「容差之内的越界」夹回边界，真正的越界仍交给 BorderIndex，
            // 否则 Reflect 策略的镜像会被抹成边缘复制
            if (x < 0.0 && x > -tolerance) { x = 0.0; }
            if (y < 0.0 && y > -tolerance) { y = 0.0; }
            if (x > maxX && x < maxX + tolerance) { x = maxX; }
            if (y > maxY && y < maxY + tolerance) { y = maxY; }
            if (mode == InterpolationMode::Nearest)
            {
                const SizeType sx = Implementation::BorderIndex(
                    static_cast<Int64>(std::floor(x + 0.5)), source.Width(), border);
                const SizeType sy = Implementation::BorderIndex(
                    static_cast<Int64>(std::floor(y + 0.5)), source.Height(), border);
                return static_cast<Float64>(source.At(sx, sy));
            }
            const SizeType x0 = Implementation::BorderIndex(
                static_cast<Int64>(std::floor(x)), source.Width(), border);
            const SizeType y0 = Implementation::BorderIndex(
                static_cast<Int64>(std::floor(y)), source.Height(), border);
            const SizeType x1 = Implementation::BorderIndex(
                static_cast<Int64>(std::floor(x)) + 1, source.Width(), border);
            const SizeType y1 = Implementation::BorderIndex(
                static_cast<Int64>(std::floor(y)) + 1, source.Height(), border);
            Float64 fx = x - std::floor(x);
            Float64 fy = y - std::floor(y);
            if (fx < 0.0) { fx = 0.0; }
            if (fy < 0.0) { fy = 0.0; }
            const Float64 top = static_cast<Float64>(source.At(x0, y0)) * (1.0 - fx) +
                                static_cast<Float64>(source.At(x1, y0)) * fx;
            const Float64 bottom = static_cast<Float64>(source.At(x0, y1)) * (1.0 - fx) +
                                   static_cast<Float64>(source.At(x1, y1)) * fx;
            return top * (1.0 - fy) + bottom * fy;
        }
    }  // namespace GeometryDetail

    /// <summary>通用重映射：按坐标表逐像素采样。</summary>
    /// <param name="source">源图。</param>
    /// <param name="mapX">目标每个像素对应的源 x 坐标，尺寸与输出一致。</param>
    /// <param name="mapY">目标每个像素对应的源 y 坐标。</param>
    /// <param name="mode">插值方式。</param>
    /// <param name="border">越界策略。</param>
    /// <param name="fillValue">越界填充值。</param>
    /// <returns>重映射结果；坐标表尺寸不一致时返回空图。</returns>
    [[nodiscard]] inline GrayImage Remap(const GrayImage& source, const FloatImage& mapX,
                                         const FloatImage& mapY,
                                         InterpolationMode mode = InterpolationMode::Bilinear,
                                         BorderMode border = BorderMode::Replicate,
                                         UInt8 fillValue = 0)
    {
        GrayImage result;
        if (source.IsEmpty() || mapX.IsEmpty() || !mapX.SameSize(mapY))
        {
            return result;
        }
        result.Create(mapX.Width(), mapX.Height());
        for (SizeType y = 0; y < mapX.Height(); ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < mapX.Width(); ++x)
            {
                const Float64 value = GeometryDetail::SampleAt(
                    source, static_cast<Float64>(mapX.At(x, y)),
                    static_cast<Float64>(mapY.At(x, y)), mode, border, fillValue);
                row[x] = Implementation::Saturate(value);
            }
        }
        return result;
    }

    /// <summary>仿射变换（逆向映射）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="matrix">源坐标 → 目标坐标的仿射矩阵。</param>
    /// <param name="outputWidth">输出宽。</param>
    /// <param name="outputHeight">输出高。</param>
    /// <param name="mode">插值方式。</param>
    /// <param name="border">越界策略。</param>
    /// <param name="fillValue">越界填充值。</param>
    /// <returns>变换结果；矩阵不可逆或参数非法时返回空图。</returns>
    [[nodiscard]] inline GrayImage WarpAffine(const GrayImage& source, const AffineMatrix& matrix,
                                              SizeType outputWidth, SizeType outputHeight,
                                              InterpolationMode mode = InterpolationMode::Bilinear,
                                              BorderMode border = BorderMode::Replicate,
                                              UInt8 fillValue = 0)
    {
        GrayImage result;
        if (source.IsEmpty() || outputWidth == 0 || outputHeight == 0)
        {
            return result;
        }
        AffineMatrix inverse;
        if (!matrix.TryInvert(inverse))
        {
            return result;
        }
        result.Create(outputWidth, outputHeight);
        for (SizeType y = 0; y < outputHeight; ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < outputWidth; ++x)
            {
                Float64 sourceX = 0.0;
                Float64 sourceY = 0.0;
                inverse.Apply(static_cast<Float64>(x), static_cast<Float64>(y), sourceX, sourceY);
                row[x] = Implementation::Saturate(GeometryDetail::SampleAt(
                    source, sourceX, sourceY, mode, border, fillValue));
            }
        }
        return result;
    }

    /// <summary>绕图像中心旋转任意角度。</summary>
    /// <param name="source">源图。</param>
    /// <param name="degrees">角度（度），正值为顺时针（y 轴向下）。</param>
    /// <param name="expand">是否放大画布以容纳旋转后的整幅图。</param>
    /// <param name="mode">插值方式。</param>
    /// <param name="fillValue">画布扩展处的填充值。</param>
    /// <returns>旋转结果；角度为 0 且不扩展时返回原图。</returns>
    [[nodiscard]] inline GrayImage Rotate(const GrayImage& source, Float64 degrees, bool expand = true,
                                          InterpolationMode mode = InterpolationMode::Bilinear,
                                          UInt8 fillValue = 0)
    {
        if (source.IsEmpty())
        {
            return source;
        }
        const Float64 width = static_cast<Float64>(source.Width());
        const Float64 height = static_cast<Float64>(source.Height());
        // 像素中心在整数坐标上，因此图像中心是 (w-1)/2 而不是 w/2；
        // 用 w/2 会让整幅图偏移半格，90° 旋转时正好丢掉一整列
        const Float64 centerX = (width - 1.0) / 2.0;
        const Float64 centerY = (height - 1.0) / 2.0;

        SizeType outputWidth = source.Width();
        SizeType outputHeight = source.Height();
        Float64 translationX = centerX;
        Float64 translationY = centerY;
        if (expand)
        {
            // 把四个角绕中心转过去，取包围盒作为新画布
            const Float64 radians = degrees * 3.14159265358979323846 / 180.0;
            const Float64 cosine = std::cos(radians);
            const Float64 sine = std::sin(radians);
            const Float64 cornerX[4] = {0.0, width - 1.0, 0.0, width - 1.0};
            const Float64 cornerY[4] = {0.0, 0.0, height - 1.0, height - 1.0};
            Float64 minimumX = 1e18;
            Float64 minimumY = 1e18;
            Float64 maximumX = -1e18;
            Float64 maximumY = -1e18;
            for (SizeType index = 0; index < 4; ++index)
            {
                const Float64 dx = cornerX[index] - centerX;
                const Float64 dy = cornerY[index] - centerY;
                const Float64 rx = dx * cosine - dy * sine;
                const Float64 ry = dx * sine + dy * cosine;
                minimumX = std::min(minimumX, rx);
                maximumX = std::max(maximumX, rx);
                minimumY = std::min(minimumY, ry);
                maximumY = std::max(maximumY, ry);
            }
            const Float64 spanX = maximumX - minimumX;
            const Float64 spanY = maximumY - minimumY;
            outputWidth = static_cast<SizeType>(std::llround(spanX)) + 1;
            outputHeight = static_cast<SizeType>(std::llround(spanY)) + 1;
            // 取整会留下不足一格的余量，均分到两侧，保证旋转后的内容居中
            translationX = -minimumX +
                           (static_cast<Float64>(outputWidth - 1) - spanX) / 2.0;
            translationY = -minimumY +
                           (static_cast<Float64>(outputHeight - 1) - spanY) / 2.0;
        }

        const AffineMatrix forward =
            AffineMatrix::Translation(translationX, translationY)
                .Multiply(AffineMatrix::Rotation(degrees))
                .Multiply(AffineMatrix::Translation(-centerX, -centerY));
        return WarpAffine(source, forward, outputWidth, outputHeight, mode, BorderMode::Zero,
                          fillValue);
    }

    /// <summary>3×3 透视（单应）矩阵，<c>M22</c> 归一化为 1。</summary>
    struct HomographyMatrix final
    {
        /// <summary>按行优先排列的 9 个系数。</summary>
        Float64 M[9] = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};

        /// <summary>单位矩阵。</summary>
        /// <returns>不做任何变换的矩阵。</returns>
        [[nodiscard]] static HomographyMatrix Identity() noexcept
        {
            return HomographyMatrix();
        }

        /// <summary>把一个点映射到目标坐标（含齐次除法）。</summary>
        /// <param name="x">源 x。</param>
        /// <param name="y">源 y。</param>
        /// <param name="outX">目标 x 输出。</param>
        /// <param name="outY">目标 y 输出。</param>
        /// <returns>齐次分量接近 0（映射到无穷远）时 false。</returns>
        [[nodiscard]] bool Apply(Float64 x, Float64 y, Float64& outX, Float64& outY) const noexcept
        {
            const Float64 w = M[6] * x + M[7] * y + M[8];
            if (std::fabs(w) <= 1e-12)
            {
                return false;
            }
            outX = (M[0] * x + M[1] * y + M[2]) / w;
            outY = (M[3] * x + M[4] * y + M[5]) / w;
            return true;
        }

        /// <summary>求逆矩阵。</summary>
        /// <param name="result">输出。</param>
        /// <returns>行列式绝对值大于 1e-12 时 true。</returns>
        [[nodiscard]] bool TryInvert(HomographyMatrix& result) const noexcept
        {
            const Float64* m = M;
            const Float64 determinant = m[0] * (m[4] * m[8] - m[5] * m[7]) -
                                        m[1] * (m[3] * m[8] - m[5] * m[6]) +
                                        m[2] * (m[3] * m[7] - m[4] * m[6]);
            if (std::fabs(determinant) <= 1e-12)
            {
                return false;
            }
            const Float64 inverse = 1.0 / determinant;
            result.M[0] = (m[4] * m[8] - m[5] * m[7]) * inverse;
            result.M[1] = (m[2] * m[7] - m[1] * m[8]) * inverse;
            result.M[2] = (m[1] * m[5] - m[2] * m[4]) * inverse;
            result.M[3] = (m[5] * m[6] - m[3] * m[8]) * inverse;
            result.M[4] = (m[0] * m[8] - m[2] * m[6]) * inverse;
            result.M[5] = (m[2] * m[3] - m[0] * m[5]) * inverse;
            result.M[6] = (m[3] * m[7] - m[4] * m[6]) * inverse;
            result.M[7] = (m[1] * m[6] - m[0] * m[7]) * inverse;
            result.M[8] = (m[0] * m[4] - m[1] * m[3]) * inverse;
            return true;
        }
    };

    /// <summary>由 4 组对应点求透视变换矩阵。</summary>
    /// <param name="sourceX">源点 x，长度 4。</param>
    /// <param name="sourceY">源点 y，长度 4。</param>
    /// <param name="targetX">目标点 x，长度 4。</param>
    /// <param name="targetY">目标点 y，长度 4。</param>
    /// <param name="result">输出矩阵（<c>M22</c> 固定为 1）。</param>
    /// <returns>方程组不退化时 true。</returns>
    [[nodiscard]] inline bool TryComputeHomography(const Float64 sourceX[4],
                                                   const Float64 sourceY[4],
                                                   const Float64 targetX[4],
                                                   const Float64 targetY[4],
                                                   HomographyMatrix& result)
    {
        // 8 个未知数 h0..h7，h8 = 1；每对点贡献两个方程
        Float64 matrix[8][9] = {};
        for (SizeType index = 0; index < 4; ++index)
        {
            const Float64 u = sourceX[index];
            const Float64 v = sourceY[index];
            const Float64 x = targetX[index];
            const Float64 y = targetY[index];
            matrix[index * 2][0] = u;
            matrix[index * 2][1] = v;
            matrix[index * 2][2] = 1.0;
            matrix[index * 2][6] = -x * u;
            matrix[index * 2][7] = -x * v;
            matrix[index * 2][8] = x;
            matrix[index * 2 + 1][3] = u;
            matrix[index * 2 + 1][4] = v;
            matrix[index * 2 + 1][5] = 1.0;
            matrix[index * 2 + 1][6] = -y * u;
            matrix[index * 2 + 1][7] = -y * v;
            matrix[index * 2 + 1][8] = y;
        }
        // 高斯消元 + 部分主元
        for (SizeType column = 0; column < 8; ++column)
        {
            SizeType pivot = column;
            Float64 best = std::fabs(matrix[column][column]);
            for (SizeType row = column + 1; row < 8; ++row)
            {
                const Float64 candidate = std::fabs(matrix[row][column]);
                if (candidate > best)
                {
                    best = candidate;
                    pivot = row;
                }
            }
            if (best <= 1e-12)
            {
                return false;
            }
            if (pivot != column)
            {
                for (SizeType k = 0; k < 9; ++k)
                {
                    const Float64 temporary = matrix[column][k];
                    matrix[column][k] = matrix[pivot][k];
                    matrix[pivot][k] = temporary;
                }
            }
            const Float64 divisor = matrix[column][column];
            for (SizeType k = column; k < 9; ++k)
            {
                matrix[column][k] /= divisor;
            }
            for (SizeType row = 0; row < 8; ++row)
            {
                if (row == column)
                {
                    continue;
                }
                const Float64 factor = matrix[row][column];
                if (factor == 0.0)
                {
                    continue;
                }
                for (SizeType k = column; k < 9; ++k)
                {
                    matrix[row][k] -= factor * matrix[column][k];
                }
            }
        }
        for (SizeType index = 0; index < 8; ++index)
        {
            result.M[index] = matrix[index][8];
        }
        result.M[8] = 1.0;
        return true;
    }

    /// <summary>透视变换（逆向映射）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="matrix">源坐标 → 目标坐标的单应矩阵。</param>
    /// <param name="outputWidth">输出宽。</param>
    /// <param name="outputHeight">输出高。</param>
    /// <param name="mode">插值方式。</param>
    /// <param name="border">越界策略。</param>
    /// <param name="fillValue">越界填充值。</param>
    /// <returns>变换结果；矩阵不可逆或参数非法时返回空图。</returns>
    [[nodiscard]] inline GrayImage WarpPerspective(const GrayImage& source,
                                                   const HomographyMatrix& matrix,
                                                   SizeType outputWidth, SizeType outputHeight,
                                                   InterpolationMode mode = InterpolationMode::Bilinear,
                                                   BorderMode border = BorderMode::Replicate,
                                                   UInt8 fillValue = 0)
    {
        GrayImage result;
        if (source.IsEmpty() || outputWidth == 0 || outputHeight == 0)
        {
            return result;
        }
        HomographyMatrix inverse;
        if (!matrix.TryInvert(inverse))
        {
            return result;
        }
        result.Create(outputWidth, outputHeight);
        for (SizeType y = 0; y < outputHeight; ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < outputWidth; ++x)
            {
                Float64 sourceX = 0.0;
                Float64 sourceY = 0.0;
                if (!inverse.Apply(static_cast<Float64>(x), static_cast<Float64>(y), sourceX,
                                   sourceY))
                {
                    row[x] = fillValue;
                    continue;
                }
                row[x] = Implementation::Saturate(GeometryDetail::SampleAt(
                    source, sourceX, sourceY, mode, border, fillValue));
            }
        }
        return result;
    }
}  // namespace ASL::Imaging

#endif  // ASL_ENABLE_DRAWING
