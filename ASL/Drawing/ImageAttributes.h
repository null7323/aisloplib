#pragma once

// ============================================================================
//  ASL/Drawing/ImageAttributes.h
//  ImageAttributes —— 对应 System.Drawing.Imaging.ImageAttributes 的颜色矩阵子集
//
//  为什么需要
//  --------------------------------------------------------------------------
//  调色板替换、灰度化、反色、亮度/对比度/饱和度调节这些需求，本质都是对每个
//  像素做一次固定的 4x4 仿射变换。与其为每种效果写一条独立循环，不如把效果
//  统一表达成一个 5x5 颜色矩阵，再由同一个 Apply 逐像素求值：
//    * 效果可以叠加 —— 两次变换就是两个矩阵相乘；
//    * 需要新增效果时只写矩阵构造函数，不需要动像素循环；
//    * 对单个颜色与对整张位图走同一条数学路径，结果不会因为入口不同而漂移。
//
//  矩阵布局（行向量约定 out = in * matrix）
//  --------------------------------------------------------------------------
//  颜色向量 V = [R G B A 1]，即 V 左乘矩阵得到结果（不是 matrix * V）：
//
//        [0]     [1]     [2]     [3]     [4]
//   [0]  m00     m01     m02     m03      0     <- 输入 R 对各输出通道的贡献
//   [1]  m10     m11     m12     m13      0     <- 输入 G
//   [2]  m20     m21     m22     m23      0     <- 输入 B
//   [3]  m30     m31     m32     m33      0     <- 输入 A
//   [4]  trR     trG     trB     trA      1     <- 平移量（0..255 尺度）
//
//  R' = R*m00 + G*m10 + B*m20 + A*m30 + trR，其余通道同理。
//  因为约定是"行向量在左"，同一个效果写成矩阵时与教科书的 column-vector 写法
//  互为转置；本头文件里的所有内置矩阵都按上面的行向量布局填写。
//
//  平移量为什么在第 5 行而不是第 5 列
//  --------------------------------------------------------------------------
//  行向量乘法 v' = v * M 中，第 j 个输出分量是 sum_i v[i] * M[i][j]。只有
//  v 的第 5 个分量恒为 1，所以"常量项"只能来自 M[4][j] —— 也就是最后一行。
//  第 5 列 M[i][4] 乘以的是 v[i]，它贡献给 v' 的第 5 个分量，而这个分量在
//  仿射变换里被丢弃，因此第 5 列必须是 [0 0 0 0 1]。这也正是 .NET 的
//  Matrix40 / Matrix41 / Matrix42 所在的位置（GDI+ 同样用行向量约定）。
//  把平移写进第 5 列的效果是"静默失效"，所以这里明确记录。
//
//  尺度约定（重要）
//  --------------------------------------------------------------------------
//  * 颜色分量对外按 0..255 的浮点理解（与 Color 的 UInt8 通道一致）；
//  * 平移量 trR/trG/trB/trA 同样以 0..255 为单位 —— 写成 25.5f 就是把通道
//    抬高约 25.5，而不是 0..1 尺度下的 25.5（那会直接变成纯白）；
//  * Apply 内部先把输入分量与平移量一起除以 255 归一到 0..1 参与乘法，
//    结果再乘回 255，因此"归一化"只是实现细节，调用方看到的永远是 0..255；
//  * 归一化后加法与乘法都落在 0..1，便于在求值末尾做一次统一的 clamp。

//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * .NET 的 ImageAttributes 还带调色板/颜色键/阈值/gamma 等能力，这里只保留
//    颜色矩阵这一条主干（其余能力在 ASL 里用独立工具函数表达更直接）；
//  * 全部接口不抛业务异常：非法输入按 clamp / 无操作处理，而不是抛
//    ArgumentException —— 图像处理管线里因为一个 NaN 因子中断整帧并不合适。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../Collections/Span.h"

#include "Color.h"
#include "Bitmap.h"

#include <cmath>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    /// <summary>
    /// 5x5 颜色矩阵：把 [R G B A 1] 经一次仿射变换映射到新的 RGBA。
    /// </summary>
    /// <remarks>
    /// 行向量约定 out = in * matrix（见文件头布局图）。Values 默认是单位矩阵，
    /// 因此 <c>ColorMatrix m;</c> 表示"不做任何变换"。类型保持聚合体（aggregate），
    /// 允许 <c>ColorMatrix{{...}, ...}</c> 直接列出 25 个系数。
    /// 平移量位于第 5 行 Values[4][0..3]（0..255 尺度）；第 5 列必须保持
    /// [0 0 0 0 1]，否则常量项会被乘到被丢弃的齐次分量上。详见文件头说明。
    /// </remarks>
    struct ColorMatrix final
    {
        /// <summary>
        /// 25 个系数，行优先：Values[输入通道][输出通道]，前 4 行依次对应
        /// R / G / B / A 输入，第 5 行是 [trR trG trB trA 1]（平移量 + 齐次 1）。
        /// 默认值即单位矩阵。
        /// </summary>
        Float32 Values[5][5] = {
            { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
            { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
            { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f },
        };

        /// <summary>返回单位矩阵（颜色原样通过）。</summary>
        /// <returns>对角线为 1、其余为 0 的矩阵。</returns>
        [[nodiscard]] static ColorMatrix Identity() noexcept
        {
            return ColorMatrix{};
        }

        /// <summary>
        /// 灰度：在"原色"与"亮度灰"之间按 amount 线性插值。
        /// </summary>
        /// <param name="amount">
        /// 插值权重，会被 clamp 到 0..1：0 保持原色，1 完全变为亮度灰，
        /// 0.5 是两者的中点（而不是直接乘 0.5 的亮度）。
        /// </param>
        /// <returns>三个输出通道都取 (1-amount)*自身 + amount*亮度 的矩阵。</returns>
        /// <remarks>
        /// 亮度用 Rec.601 系数 0.299/0.587/0.114，因此纯红 (255,0,0) 在
        /// amount=1 时得到约 76 的灰。插值写法而不是"直接乘系数矩阵"，是为了让
        /// 中间值连续可调，且 amount=0 时矩阵严格等于单位矩阵。
        /// </remarks>
        [[nodiscard]] static ColorMatrix Grayscale(Float32 amount = 1.0f) noexcept
        {
            // Rec.601 亮度系数；与 Saturation 中的取值必须一致，
            // 这样 Saturation(0) 与 Grayscale(1) 的输出才逐位相同。
            constexpr Float32 lumaR = 0.299f;
            constexpr Float32 lumaG = 0.587f;
            constexpr Float32 lumaB = 0.114f;

            Float32 weight = amount;
            if (!(weight > 0.0f))
            {
                weight = 0.0f;  // 同时把 NaN 归到 0，避免污染整张图
            }
            else if (weight > 1.0f)
            {
                weight = 1.0f;
            }

            const Float32 original = 1.0f - weight;
            ColorMatrix result{};
            // 每一行是"某个输入通道对 R/G/B 三个输出的贡献"：对角保留 (1-weight)
            // 的自身分量，整行再加上 weight*luma_i，于是三个输出都等于
            // (1-weight)*自身 + weight*亮度。
            result.Values[0][0] = original + weight * lumaR;
            result.Values[0][1] = weight * lumaR;
            result.Values[0][2] = weight * lumaR;
            result.Values[1][0] = weight * lumaG;
            result.Values[1][1] = original + weight * lumaG;
            result.Values[1][2] = weight * lumaG;
            result.Values[2][0] = weight * lumaB;
            result.Values[2][1] = weight * lumaB;
            result.Values[2][2] = original + weight * lumaB;
            return result;
        }

        /// <summary>反色：每个 RGB 通道变为 255 - v；alpha 不变。</summary>
        /// <returns>对角 -1、RGB 平移 +255 的矩阵。</returns>
        [[nodiscard]] static ColorMatrix Invert() noexcept
        {
            ColorMatrix result{};
            result.Values[0][0] = -1.0f;
            result.Values[1][1] = -1.0f;
            result.Values[2][2] = -1.0f;
            result.Values[4][0] = 255.0f;
            result.Values[4][1] = 255.0f;
            result.Values[4][2] = 255.0f;
            return result;
        }

        /// <summary>亮度：RGB 各乘 factor（线性缩放，1 为原值）；alpha 不变。</summary>
        /// <param name="factor">
        /// 缩放系数。0 得到黑色，1 保持原值，大于 1 提亮；超过 255 的部分由
        /// Apply 的 clamp 截断。负值会被 clamp 到 0（不产生负通道）。
        /// </param>
        /// <returns>RGB 对角线为 max(factor, 0) 的矩阵。</returns>
        [[nodiscard]] static ColorMatrix Brightness(Float32 factor) noexcept
        {
            Float32 scale = factor;
            if (!(scale > 0.0f))
            {
                scale = 0.0f;  // 负值与 NaN 一律当作 0，避免通道变负
            }

            ColorMatrix result{};
            result.Values[0][0] = scale;
            result.Values[1][1] = scale;
            result.Values[2][2] = scale;
            return result;
        }

        /// <summary>对比度：以 0.5（即 127.5）为中心对 RGB 做线性拉伸；alpha 不变。</summary>
        /// <param name="factor">
        /// 拉伸系数。1 为原值，0 把所有 RGB 压到中灰 127.5（Apply 后约 128），
        /// 大于 1 拉开明暗差；负值按 0 处理（保留"压平"语义，避免翻转）。
        /// </param>
        /// <returns>对角为 factor、平移为 127.5*(1-factor) 的矩阵。</returns>
        /// <remarks>
        /// 推导：out = (in - 0.5)*factor + 0.5 = in*factor + 0.5*(1-factor)，
        /// 平移量按 0..255 尺度写出来就是 127.5*(1-factor)。
        /// </remarks>
        [[nodiscard]] static ColorMatrix Contrast(Float32 factor) noexcept
        {
            Float32 scale = factor;
            if (!(scale > 0.0f))
            {
                scale = 0.0f;
            }

            const Float32 offset = (0.5f - 0.5f * scale) * 255.0f;
            ColorMatrix result{};
            result.Values[0][0] = scale;
            result.Values[1][1] = scale;
            result.Values[2][2] = scale;
            result.Values[4][0] = offset;
            result.Values[4][1] = offset;
            result.Values[4][2] = offset;
            return result;
        }

        /// <summary>饱和度：0 等于灰度，1 保持原色，大于 1 增强色彩；alpha 不变。</summary>
        /// <param name="factor">
        /// 饱和度系数。0 退化为 Rec.601 亮度灰（与 Grayscale(1) 结果一致），
        /// 1 为单位变换，2 把偏离灰的分量放大一倍。负值按 0 处理。
        /// </param>
        /// <returns>按亮度系数与 factor 构造的矩阵。</returns>
        /// <remarks>
        /// 行向量布局下每一行是"某个输入通道对 R/G/B 的贡献"：
        /// 对角是 factor 加回的原分量，非对角是把该通道亮度信息注入其它通道的
        /// (1-factor)*luma 项，因此 factor=0 时三行都退化为同一组亮度系数。
        /// </remarks>
        [[nodiscard]] static ColorMatrix Saturation(Float32 factor) noexcept
        {
            // 与 Grayscale 共用同一组 Rec.601 系数，保证 Saturation(0) == Grayscale(1)。
            constexpr Float32 lumaR = 0.299f;
            constexpr Float32 lumaG = 0.587f;
            constexpr Float32 lumaB = 0.114f;

            Float32 scale = factor;
            if (!(scale > 0.0f))
            {
                scale = 0.0f;
            }

            const Float32 gray = 1.0f - scale;  // 越接近 0 饱和度，亮度串扰越强
            ColorMatrix result{};
            result.Values[0][0] = lumaR * gray + scale;
            result.Values[0][1] = lumaR * gray;
            result.Values[0][2] = lumaR * gray;
            result.Values[1][0] = lumaG * gray;
            result.Values[1][1] = lumaG * gray + scale;
            result.Values[1][2] = lumaG * gray;
            result.Values[2][0] = lumaB * gray;
            result.Values[2][1] = lumaB * gray;
            result.Values[2][2] = lumaB * gray + scale;
            return result;
        }

        /// <summary>着色：把 RGB 分别乘上给定通道乘子；alpha 不变。</summary>
        /// <param name="r">R 通道乘子（1 为不变，0 为去掉红色成分）。</param>
        /// <param name="g">G 通道乘子。</param>
        /// <param name="b">B 通道乘子。</param>
        /// <returns>对角线为 (r, g, b) 的矩阵。</returns>
        /// <remarks>乘子不做 clamp 也不取绝对值：负值会把通道翻到负半轴，
        /// 最终仍由 Apply 的 clamp 截断，需要"染色"以外的行为请直接用矩阵。</remarks>
        [[nodiscard]] static ColorMatrix Tint(Float32 r, Float32 g, Float32 b) noexcept
        {
            ColorMatrix result{};
            result.Values[0][0] = r;
            result.Values[1][1] = g;
            result.Values[2][2] = b;
            return result;
        }

        /// <summary>
        /// 矩阵相乘，语义是"先应用自身，再应用 other"。
        /// </summary>
        /// <param name="other">后应用的变换。</param>
        /// <returns>乘积矩阵 this * other。</returns>
        /// <remarks>
        /// 因为约定 out = in * M，链式变换的顺序与书写顺序一致：
        /// V * (A * B) = (V * A) * B，所以 A.Multiply(B) 表示先 A 后 B。
        /// 在"平移位于第 5 行、第 5 列为 [0 0 0 0 1]"的前提下，普通 5x5 乘积
        /// 就是仿射复合，平移量无需做额外的尺度换算（两边的平移都是 0..255）。
        /// </remarks>
        [[nodiscard]] ColorMatrix Multiply(const ColorMatrix& other) const noexcept
        {
            ColorMatrix result{};
            for (int row = 0; row < 5; ++row)
            {
                for (int column = 0; column < 5; ++column)
                {
                    Float32 sum = 0.0f;
                    for (int k = 0; k < 5; ++k)
                    {
                        sum += Values[row][k] * other.Values[k][column];
                    }
                    result.Values[row][column] = sum;
                }
            }
            return result;
        }
    };

    /// <summary>
    /// 颜色调整属性：持有一个可选的 ColorMatrix，并提供按矩阵处理单个颜色 /
    /// 整张位图的能力。
    /// </summary>
    /// <remarks>
    /// 未设置矩阵时视为"单位变换"：Apply 直接返回原值，且不分配新位图。
    /// 设置矩阵后，GetColorMatrix 返回的总是当前有效的矩阵（清除后回到单位矩阵），
    /// 因此调用方不需要区分"没有矩阵"与"单位矩阵"两种取值。
    /// 全部接口不抛业务异常。
    /// </remarks>
    class ImageAttributes final
    {
    private:
        /// <summary>当前矩阵；HasColorMatrix 为 false 时保持单位矩阵。</summary>
        ColorMatrix colorMatrix{};
        /// <summary>是否已经设置过矩阵（决定 Apply 是否真的做变换）。</summary>
        bool hasColorMatrix = false;

        /// <summary>
        /// 把归一化后的通道值还原为 0..255 的字节：先 clamp 再四舍五入。
        /// </summary>
        /// <param name="value">0..1 归一化空间之外也可能出现的值（超界/NaN）。</param>
        /// <returns>落在 0..255 的字节。</returns>
        /// <remarks>
        /// 用 "!(value > 0)" 而不是 "value &lt;= 0" 是为了让 NaN 也落到 0：
        /// NaN 参与任何比较都为 false，取反后正好命中这个分支，避免
        /// static_cast&lt;UInt8&gt;(NaN) 这种未定义行为。
        /// </remarks>
        [[nodiscard]] static UInt8 QuantizeChannel(Float32 value) noexcept
        {
            if (!(value > 0.0f))
            {
                return 0;
            }
            if (value >= 255.0f)
            {
                return 255;
            }
            return static_cast<UInt8>(std::lround(value));
        }

    public:
        /// <summary>设置颜色矩阵；之后 Apply 会按它变换，直到 ClearColorMatrix / Reset。</summary>
        /// <param name="matrix">要安装的矩阵，按值拷贝，调用方后续修改不影响本对象。</param>
        void SetColorMatrix(const ColorMatrix& matrix) noexcept
        {
            colorMatrix = matrix;
            hasColorMatrix = true;
        }

        /// <summary>清除颜色矩阵，等价于恢复单位变换。</summary>
        void ClearColorMatrix() noexcept
        {
            colorMatrix = ColorMatrix::Identity();
            hasColorMatrix = false;
        }

        /// <summary>是否设置了矩阵（单位矩阵被显式设置时也返回 true）。</summary>
        /// <returns>设置过矩阵返回 true。</returns>
        [[nodiscard]] bool HasColorMatrix() const noexcept
        {
            return hasColorMatrix;
        }

        /// <summary>读取当前矩阵；未设置时返回单位矩阵。</summary>
        /// <returns>矩阵的常量引用，生命周期与本对象相同。</returns>
        [[nodiscard]] const ColorMatrix& GetColorMatrix() const noexcept
        {
            return colorMatrix;
        }

        // --------------------------------------------------------------------
        //  快捷设置：每一个都会覆盖已有矩阵（不是叠加，需要叠加请用 Multiply
        //  自行组合后调用 SetColorMatrix）
        // --------------------------------------------------------------------
        /// <summary>设为灰度矩阵，语义同 ColorMatrix::Grayscale。</summary>
        /// <param name="amount">0 原色，1 全灰，中间值线性插值。</param>
        void SetGrayscale(Float32 amount = 1.0f) noexcept
        {
            SetColorMatrix(ColorMatrix::Grayscale(amount));
        }

        /// <summary>设为反色矩阵。</summary>
        void SetInvert() noexcept
        {
            SetColorMatrix(ColorMatrix::Invert());
        }

        /// <summary>设为亮度缩放矩阵。</summary>
        /// <param name="factor">线性乘子，1 为原值。</param>
        void SetBrightness(Float32 factor) noexcept
        {
            SetColorMatrix(ColorMatrix::Brightness(factor));
        }

        /// <summary>设为对比度矩阵（以 0.5 为中心拉伸）。</summary>
        /// <param name="factor">拉伸系数，1 为原值。</param>
        void SetContrast(Float32 factor) noexcept
        {
            SetColorMatrix(ColorMatrix::Contrast(factor));
        }

        /// <summary>设为饱和度矩阵。</summary>
        /// <param name="factor">0 灰度、1 原色、大于 1 增强。</param>
        void SetSaturation(Float32 factor) noexcept
        {
            SetColorMatrix(ColorMatrix::Saturation(factor));
        }

        /// <summary>设为通道着色矩阵。</summary>
        /// <param name="r">R 通道乘子。</param>
        /// <param name="g">G 通道乘子。</param>
        /// <param name="b">B 通道乘子。</param>
        void SetTint(Float32 r, Float32 g, Float32 b) noexcept
        {
            SetColorMatrix(ColorMatrix::Tint(r, g, b));
        }

        /// <summary>回到初始状态：矩阵复位为单位矩阵并清除"已设置"标志。</summary>
        void Reset() noexcept
        {
            ClearColorMatrix();
        }

        // --------------------------------------------------------------------
        //  应用
        // --------------------------------------------------------------------
        /// <summary>
        /// 对单个颜色应用矩阵，包含 alpha 与平移量，结果 clamp 到 0..255。
        /// </summary>
        /// <param name="color">输入颜色，各通道按 0..255 理解。</param>
        /// <returns>变换后的颜色；未设置矩阵时原样返回输入。</returns>
        /// <remarks>
        /// 先在 0..1 空间求值（输入分量与平移量都除以 255），再乘回 255 并 clamp，
        /// 这样加法不会在 0..255 空间里提前溢出。四舍五入而非截断，避免连续
        /// 变换时逐次向下丢精度。alpha 是否变化取决于矩阵：内置快捷矩阵都保持
        /// alpha 不变，自定义矩阵可以改写它。
        /// </remarks>
        [[nodiscard]] Color Apply(Color color) const noexcept
        {
            if (!hasColorMatrix)
            {
                return color;
            }

            const Float32 inR = static_cast<Float32>(color.R) / 255.0f;
            const Float32 inG = static_cast<Float32>(color.G) / 255.0f;
            const Float32 inB = static_cast<Float32>(color.B) / 255.0f;
            const Float32 inA = static_cast<Float32>(color.A) / 255.0f;

            // out[通道] = sum(输入通道 * 对应系数) + 第 5 行平移量；平移量按 255
            // 尺度存储，这里除以 255 与归一化的输入保持同一量纲。
            const Float32 outR = inR * colorMatrix.Values[0][0] + inG * colorMatrix.Values[1][0] +
                                 inB * colorMatrix.Values[2][0] + inA * colorMatrix.Values[3][0] +
                                 colorMatrix.Values[4][0] / 255.0f;
            const Float32 outG = inR * colorMatrix.Values[0][1] + inG * colorMatrix.Values[1][1] +
                                 inB * colorMatrix.Values[2][1] + inA * colorMatrix.Values[3][1] +
                                 colorMatrix.Values[4][1] / 255.0f;
            const Float32 outB = inR * colorMatrix.Values[0][2] + inG * colorMatrix.Values[1][2] +
                                 inB * colorMatrix.Values[2][2] + inA * colorMatrix.Values[3][2] +
                                 colorMatrix.Values[4][2] / 255.0f;
            const Float32 outA = inR * colorMatrix.Values[0][3] + inG * colorMatrix.Values[1][3] +
                                 inB * colorMatrix.Values[2][3] + inA * colorMatrix.Values[3][3] +
                                 colorMatrix.Values[4][3] / 255.0f;

            return Color(QuantizeChannel(outA * 255.0f), QuantizeChannel(outR * 255.0f),
                         QuantizeChannel(outG * 255.0f), QuantizeChannel(outB * 255.0f));
        }

        /// <summary>
        /// 对整张位图的副本应用矩阵；原图不变，尺寸与像素格式保持一致。
        /// </summary>
        /// <param name="source">源位图，不会被修改。</param>
        /// <returns>变换后的新位图；未设置矩阵时返回源位图的深拷贝。</returns>
        /// <remarks>
        /// 通过 Bitmap 的深拷贝构造 + 可写 PixelData() 视图逐像素改写，
        /// 因此调用方拿到的结果与原图完全脱钩（改结果不会影响源图）。
        /// 本函数自身不抛异常；只有深拷贝分配失败时会向上传播 bad_alloc。
        /// 空位图（宽或高为 0）直接返回空拷贝，不进入循环。
        /// </remarks>
        [[nodiscard]] Bitmap Apply(const Bitmap& source) const
        {
            Bitmap result(source);
            if (!hasColorMatrix || result.IsEmpty())
            {
                return result;
            }

            Collections::Span<UInt32> pixels = result.PixelData();
            const ASL::SizeType count = pixels.Count();
            for (ASL::SizeType i = 0; i < count; ++i)
            {
                pixels[i] = Apply(Color::FromArgb(pixels[i])).ToArgb();
            }
            return result;
        }
    };
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
