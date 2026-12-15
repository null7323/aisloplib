#pragma once

// ============================================================================
//  ASL/Drawing/Graphics.h
//  Graphics / Pen / Brush / SolidBrush / SmoothingMode
//  —— 对应 System.Drawing 的同名类型
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 纯软件光栅化：只往 Bitmap 的像素缓冲里写，不依赖 GDI+ / Cairo / X11，
//     因此同一份代码在任何平台画出完全一样的像素。
//  2. 两种光栅化档位（对应 .NET 的 SmoothingMode）：
//       None       —— 硬边：Bresenham 直线 + 扫描线填充，像素完全确定；
//       AntiAlias  —— 直线用 Wu 算法（每列两个像素按覆盖率混合），
//                     填充按 4×4 子采样统计覆盖率，边缘平滑。
//  3. 支持的图元：Clear / DrawLine / DrawRectangle / FillRectangle /
//     DrawEllipse / FillEllipse / DrawArc / FillPie / FillPolygon /
//     DrawPolygon / DrawImage / DrawString / MeasureString。
//  4. 半透明颜色按 source-over 混合；AA 覆盖率直接乘到源 alpha 上。
//  5. Graphics 只持有 Bitmap 的**非拥有**指针，Bitmap 必须比它活得久。
//  6. 变换 / 裁剪 / 状态栈：SetTransform 等维护一张 Drawing2D::Matrix；单位矩阵时
//     所有绘制仍走原有整数光栅化（逐像素不变），非单位矩阵时先变换几何再光栅化。
//     SetClip 的 Region 在像素落点生效，Clear 按 .NET 语义忽略裁剪。
//  7. 线型：Pen 除颜色与线宽外还带虚线样式 / 自定义模式 / 相位偏移 / 端点样式 /
//     连接样式 / 斜接上限。虚线在设备空间按线段长度切分（周期还乘上变换缩放倍数），
//     端点与连接形状由设备空间的小图元补齐，只影响描边、不影响填充。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../Runtime/Exceptions.h"
#include "Bitmap.h"
#include "Color.h"
#include "Font.h"
#include "ImageAttributes.h"
#include "TrueType.h"
#include "Drawing2D/GraphicsPath.h"
#include "Drawing2D/Matrix.h"
#include "Drawing2D/Region.h"
#include "Primitives.h"

#include <cmath>
#include <utility>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    /// <summary>与 System.Drawing.Drawing2D.SmoothingMode 对应（只区分硬边 / 抗锯齿）</summary>
    enum class SmoothingMode : UInt8
    {
        /// <summary>枚举值 <c>Default</c>。</summary>
        Default = 0,
        /// <summary>枚举值 <c>HighSpeed</c>。</summary>
        HighSpeed = 1,
        /// <summary>枚举值 <c>HighQuality</c>。</summary>
        HighQuality = 2,
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 3,
        /// <summary>枚举值 <c>AntiAlias</c>。</summary>
        AntiAlias = 4,
    };

    /// <summary>图像重采样方式；只影响 DrawImage 系列接口，不改变任何形状图元的绘制结果。</summary>
    /// <remarks>
    /// 采样都在<b>源图像素空间</b>做逆映射：对目标矩形内每个像素先算出它在源图中的连续坐标
    /// （x 方向为例 <c>sx = (x - destination.X) * 源宽 / 目标宽 + 源矩形.X</c>），再按模式取值。
    /// 因此放大时像素会被重复取用，缩小时会有源像素被跳过；三种方式的区别只在同一坐标上如何取值。
    /// </remarks>
    enum class InterpolationMode : UInt8
    {
        /// <summary>最近邻：取 floor(sx)、floor(sy) 的源像素，速度快，放大后有明显锯齿和块状边缘。</summary>
        NearestNeighbor,
        /// <summary>双线性：取 (sx, sy) 周围四个源像素按小数部分加权，权重和为 1，边缘平滑但放大后略糊。</summary>
        Bilinear,
        /// <summary>高质量双线性：两个方向都缩到不足一半时，先把源矩形按 2x2 盒式平均降采样一遍再走双线性，
        /// 以少量模糊换取明显更少的走样；其余缩放比例下与 Bilinear 完全等价。</summary>
        HighQualityBilinear,
    };

    /// <summary>虚线样式；Custom 使用 SetDashPattern 设定的自定义模式，其余取值为内置的固定模式。</summary>
    /// <remarks>内置模式以线宽为单位（即实际像素长度 = 模式值 x 线宽）：Dash 为 3 实 1 空，Dot 为 1 实 1 空，
    /// DashDot 为 3 实 1 空 1 实 1 空，DashDotDot 为 3 实 1 空 1 实 1 空 1 实 1 空。</remarks>
    enum class DashStyle : UInt8
    {
        /// <summary>枚举值 <c>Solid</c>。</summary>
        Solid,
        /// <summary>枚举值 <c>Dash</c>。</summary>
        Dash,
        /// <summary>枚举值 <c>Dot</c>。</summary>
        Dot,
        /// <summary>枚举值 <c>DashDot</c>。</summary>
        DashDot,
        /// <summary>枚举值 <c>DashDotDot</c>。</summary>
        DashDotDot,
        /// <summary>枚举值 <c>Custom</c>。</summary>
        Custom,
    };

    /// <summary>线段端点样式，决定线条两端在线宽范围内额外绘制的形状。</summary>
    enum class LineCap : UInt8
    {
        /// <summary>枚举值 <c>Flat</c>。</summary>
        Flat,
        /// <summary>枚举值 <c>Round</c>。</summary>
        Round,
        /// <summary>枚举值 <c>Square</c>。</summary>
        Square,
        /// <summary>枚举值 <c>Triangle</c>。</summary>
        Triangle,
    };

    /// <summary>折线拐角连接样式，决定相邻两段在拐角处如何衔接。</summary>
    enum class LineJoin : UInt8
    {
        /// <summary>枚举值 <c>Miter</c>。</summary>
        Miter,
        /// <summary>枚举值 <c>Bevel</c>。</summary>
        Bevel,
        /// <summary>枚举值 <c>Round</c>。</summary>
        Round,
        /// <summary>枚举值 <c>MiterClipped</c>。</summary>
        MiterClipped,
    };

    // ========================================================================
    //  Brush / SolidBrush
    // ========================================================================
    /// <summary>类型 <c>Brush</c>：职责与用法见下列公开成员。</summary>
    class Brush
    {
    protected:
        /// <summary>画刷基色。纯色画刷把它作为各像素的采样常数；渐变等派生画刷可在重写 SampleColor 时忽略该值。</summary>
        Color brushColor;

        /// <summary>构造画刷并保存基色，供派生类设定绘图用的颜色。</summary>
        /// <param name="color">画刷基色，含 alpha 通道；绘图时其 alpha 会先乘覆盖率再做 source-over 混合。</param>
        explicit Brush(Color color) noexcept
            : brushColor(color)
        {}

    public:
        /// <summary>虚析构，保证通过 Brush 引用释放派生画刷（如渐变画刷）时调用正确的析构链。</summary>
        virtual ~Brush() = default;

        /// <summary>读取画刷基色，供只需要单一颜色的调用点使用。</summary>
        /// <returns>构造时传入的颜色，含 alpha 通道；不代表渐变画刷在某像素处的实际采样值。</returns>
        [[nodiscard]] Color GetColor() const noexcept { return brushColor; }

        /// <summary>标识画刷是否为纯色，便于调用方判断能否用 GetColor 代替逐像素采样。</summary>
        /// <returns>基类恒为 true；颜色随位置变化的派生画刷应重写为 false。</returns>
        [[nodiscard]] virtual bool IsSolid() const noexcept { return true; }

        /// <summary>取某个像素处的颜色。纯色画刷返回固定值，渐变画刷重写它。</summary>
        /// <param name="x">采样点的水平像素坐标，可为任意实数；纯色实现忽略该值。</param>
        /// <param name="y">采样点的垂直像素坐标，可为任意实数；纯色实现忽略该值。</param>
        /// <returns>该点处的颜色；基类返回固定的 brushColor，且不检查坐标是否落在目标位图内。</returns>
        [[nodiscard]] virtual Color SampleColor(Float32 x, Float32 y) const noexcept
        {
            (void)x;
            (void)y;
            return brushColor;
        }
    };

    /// <summary>类型 <c>SolidBrush</c>：职责与用法见下列公开成员。</summary>
    class SolidBrush final : public Brush
    {
    public:
        /// <summary>构造固定颜色的纯色画刷；填充时每个像素得到同一颜色，IsSolid 为 true。</summary>
        /// <param name="color">纯色，含 alpha 通道；半透明时与目标像素做 source-over 混合。</param>
        explicit SolidBrush(Color color) noexcept
            : Brush(color)
        {}
    };

    // ========================================================================
    //  Pen
    // ========================================================================
    /// <summary>描述一条描边线段的颜色、线宽与全部线型属性，供 Graphics 的描边类接口使用。</summary>
    /// <remarks>
    /// <para><b>线型只作用于描边</b>：虚线样式、端点样式、连接样式都在 Graphics 画线时生效，只改变线条覆盖的像素；
    /// 填充类接口（FillRectangle / FillEllipse / FillPolygon / FillPath 等）只接受 Brush，完全不受 Pen 的线型影响，
    /// 因此同一个 Pen 既可以描出虚线边框，也不会让任何填充结果"变虚"。</para>
    /// <para><b>虚线在设备空间切分</b>：画线时先把端点变换到设备空间，再按设备像素长度把整条线切成实线段与空白段，
    /// 每段实线仍交给原有的画线内核算。因此 ScaleTransform(2, 2) 后虚线间隔随之翻倍，与"线宽不随缩放变粗"的既有约定一致；
    /// 模式元素的单位是线宽倍数，改线宽同样会改变虚线的疏密。</para>
    /// <para><b>端点与连接</b>：StartCap / EndCap 只在每条线段自身的起止点补形状，虚线内部的断口保持平头；
    /// LineJoin 只在 DrawPolygon / DrawPath 这类多段折线的内部拐角起作用，线宽舍入后不超过 1 像素时三种样式像素完全相同。
    /// 粗线（线宽舍入后不小于 2）补角时，每段会在内部拐角收缩半个线宽再绘制，否则方形笔刷的端点会糊住接缝，
    /// Miter / Round / Bevel 三种形状看不出差别；收缩后由连接形状填满，Bevel 则留下平口。</para>
    /// <para><b>斜接上限</b>：MiterLimit 以半线宽为单位，斜接比等于 1 / sin(内角的一半)；比值超过上限时 MiterClipped 退化为
    /// Bevel（不补任何形状），普通 Miter 不受上限约束，锐角处会补出较长尖刺。默认上限 10 覆盖绝大多数拐角。</para>
    /// <para><b>像素一致性</b>：Solid 样式 + 两端 Flat 时，每段描边仍走引入线型之前的整数画线内核，因此直线、矩形、椭圆、
    /// 圆弧以及线宽不超过 1 的折线结果与旧实现逐像素相同。唯一的例外是多段折线且线宽不小于 2：此时拐角会按 LineJoin
    /// 收缩并补出连接形状（新增能力），接缝像素与旧版不同，其余位置保持不变。</para>
    /// </remarks>
    class Pen
    {
    private:
        /// <summary>画笔当前颜色，由 SetColor 修改、GetColor 读取；含 alpha 通道。</summary>
        Color penColor;
        /// <summary>画笔线宽，单位为像素；构造与 SetWidth 都把小于 1 的值钳制为 1。</summary>
        Float32 penWidth;
        /// <summary>虚线样式；Solid 表现为连续实线，其余取值决定描边如何被切成实线段与空白段。</summary>
        DashStyle penDashStyle;
        /// <summary>自定义虚线模式，元素单位是线宽倍数；只在该样式为 Custom 时参与描边。</summary>
        Collections::List<Float32> penDashPattern;
        /// <summary>虚线相位偏移，已按模式总长归一化到 [0, 模式总长)，单位同样是线宽倍数。</summary>
        Float32 penDashOffset;
        /// <summary>线段起点端点样式，默认 Flat（不额外绘制）。</summary>
        LineCap penStartCap;
        /// <summary>线段终点端点样式，默认 Flat。</summary>
        LineCap penEndCap;
        /// <summary>折线拐角的连接样式，默认 Miter（补外侧尖角）。</summary>
        LineJoin penLineJoin;
        /// <summary>斜接长度上限，以半线宽为单位，默认 10；只被 MiterClipped 用来判断是否退化为 Bevel。</summary>
        Float32 penMiterLimit;

        /// <summary>内置 Dash 模式（单位：线宽倍数），3 实 1 空。</summary>
        static constexpr Float32 BuiltinDash[2] = {3.0f, 1.0f};
        /// <summary>内置 Dot 模式，1 实 1 空。</summary>
        static constexpr Float32 BuiltinDot[2] = {1.0f, 1.0f};
        /// <summary>内置 DashDot 模式，3 实 1 空 1 实 1 空。</summary>
        static constexpr Float32 BuiltinDashDot[4] = {3.0f, 1.0f, 1.0f, 1.0f};
        /// <summary>内置 DashDotDot 模式，3 实 1 空 1 实 1 空 1 实 1 空。</summary>
        static constexpr Float32 BuiltinDashDotDot[6] = {3.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};

        /// <summary>查询固定虚线样式对应的内置模式表，是内置模式的唯一数据来源。</summary>
        /// <param name="style">虚线样式；Solid 与 Custom 没有内置模式。</param>
        /// <param name="data">输出：指向内置数组首元素，无内置模式时为 nullptr。</param>
        /// <param name="count">输出：模式元素个数，无内置模式时为 0。</param>
        static void ResolveBuiltinPattern(DashStyle style, const Float32*& data,
                                          ASL::SizeType& count) noexcept
        {
            switch (style)
            {
                case DashStyle::Dash:
                    data = BuiltinDash;
                    count = 2;
                    return;
                case DashStyle::Dot:
                    data = BuiltinDot;
                    count = 2;
                    return;
                case DashStyle::DashDot:
                    data = BuiltinDashDot;
                    count = 4;
                    return;
                case DashStyle::DashDotDot:
                    data = BuiltinDashDotDot;
                    count = 6;
                    return;
                default:
                    data = nullptr;
                    count = 0;
                    return;
            }
        }

        /// <summary>取当前生效的虚线模式：Custom 用自定义列表，固定样式用内置表，Solid 返回空视图。</summary>
        /// <param name="data">输出：生效模式的元素指针。</param>
        /// <param name="count">输出：生效模式的元素个数；为 0 表示按实线绘制。</param>
        void EffectivePattern(const Float32*& data, ASL::SizeType& count) const noexcept
        {
            if (penDashStyle == DashStyle::Custom)
            {
                data = penDashPattern.Data();
                count = penDashPattern.Count();
                return;
            }
            ResolveBuiltinPattern(penDashStyle, data, count);
        }

        /// <summary>允许 Graphics 读取私有的生效模式，避免为查内置表再暴露一套公开接口。</summary>
        friend class Graphics;

    public:
        /// <summary>构造画笔并设定颜色与线宽，线宽小于 1 时按 1 像素处理。</summary>
        /// <param name="color">画笔颜色，含 alpha 通道；描边时与覆盖率相乘后混合。</param>
        /// <param name="width">线宽（像素）；小于 1 被钳制为 1，默认 1.0f。</param>
        /// <remarks>线型相关状态取默认值：实线、无自定义模式、相位偏移 0、两端 Flat、Miter 连接、斜接上限 10。</remarks>
        explicit Pen(Color color, Float32 width = 1.0f) noexcept
            : penColor(color)
            , penWidth(width < 1.0f ? 1.0f : width)
            , penDashStyle(DashStyle::Solid)
            , penDashOffset(0.0f)
            , penStartCap(LineCap::Flat)
            , penEndCap(LineCap::Flat)
            , penLineJoin(LineJoin::Miter)
            , penMiterLimit(10.0f)
        {}

        /// <summary>读取画笔颜色。</summary>
        /// <returns>当前颜色，初值为构造参数，之后为 SetColor 最后一次设定的值。</returns>
        [[nodiscard]] Color GetColor() const noexcept { return penColor; }
        /// <summary>读取画笔线宽。</summary>
        /// <returns>当前线宽（像素），取值范围不小于 1；小于 1 的输入已在构造或 SetWidth 中被钳制。</returns>
        [[nodiscard]] Float32 Width() const noexcept { return penWidth; }

        /// <summary>修改画笔颜色，影响此后所有以该画笔绘制的线条。</summary>
        /// <param name="color">新颜色，含 alpha 通道；不做合法性检查。</param>
        void SetColor(Color color) noexcept { penColor = color; }
        /// <summary>修改画笔线宽，小于 1 的值被钳制为 1。</summary>
        /// <param name="width">新线宽（像素）；传 0 或负数按 1 处理，不设上限。</param>
        /// <remarks>虚线模式以线宽为单位，改线宽会同时改变实线段与空白段的像素长度。</remarks>
        void SetWidth(Float32 width) noexcept { penWidth = width < 1.0f ? 1.0f : width; }

        /// <summary>读取当前虚线样式。</summary>
        /// <returns>当前 DashStyle；新建画笔为 Solid。</returns>
        [[nodiscard]] DashStyle GetDashStyle() const noexcept { return penDashStyle; }

        /// <summary>设置虚线样式，固定样式改用对应的内置模式，Custom 沿用已保存的自定义模式。</summary>
        /// <param name="style">目标样式；选择 Custom 但此前没有成功设置过自定义模式时退化为 Solid。</param>
        /// <remarks>切换样式后相位偏移会按新模式总长重新取模，避免旧偏移超出新周期而失去意义；
        /// 已有的自定义模式会保留，但它只在样式为 Custom 时参与绘制。</remarks>
        void SetDashStyle(DashStyle style) noexcept
        {
            if (style == DashStyle::Custom && penDashPattern.IsEmpty())
            {
                penDashStyle = DashStyle::Solid;
                return;
            }
            penDashStyle = style;
            SetDashOffset(penDashOffset);
        }

        /// <summary>读取自定义虚线模式。</summary>
        /// <returns>实线段与空白段交替的长度列表，单位是线宽倍数；非 Custom 样式下该列表不参与绘制。</returns>
        [[nodiscard]] const Collections::List<Float32>& DashPattern() const noexcept
        {
            return penDashPattern;
        }

        /// <summary>设置自定义虚线模式并切换到 Custom 样式。</summary>
        /// <param name="pattern">交替的实/空长度（单位：线宽倍数），至少一个元素且每个元素都必须大于 0。</param>
        /// <returns>接受模式返回 true；空列表或含非正值（含 NaN）返回 false，此时模式与样式均保持不变。</returns>
        /// <remarks>元素按"实、空、实、空……"交替解释；列表长度为奇数时最后一个实线段之后仍按空段处理。
        /// 只接受严格正值，因此不会出现零长度段导致切分循环无法推进。</remarks>
        bool SetDashPattern(const Collections::List<Float32>& pattern)
        {
            if (pattern.IsEmpty())
            {
                return false;
            }
            for (ASL::SizeType i = 0; i < pattern.Count(); ++i)
            {
                // 用 !(v > 0) 同时挡住 0、负数与 NaN
                if (!(pattern[i] > 0.0f))
                {
                    return false;
                }
            }
            penDashPattern = pattern;
            penDashStyle = DashStyle::Custom;
            SetDashOffset(penDashOffset);
            return true;
        }

        /// <summary>读取虚线相位偏移。</summary>
        /// <returns>当前偏移量（单位：线宽倍数），取值范围是 [0, 模式总长)，0 表示从实线段起点开始画。</returns>
        [[nodiscard]] Float32 DashOffset() const noexcept { return penDashOffset; }

        /// <summary>设置虚线相位偏移，让虚线图案沿线方向整体平移。</summary>
        /// <param name="offset">偏移量（单位：线宽倍数），可为负值；内部按当前模式总长取模归一。</param>
        /// <remarks>归一化后的值保证图案周期不变，只是起点相位不同；Solid 或模式为空时归一结果恒为 0。</remarks>
        void SetDashOffset(Float32 offset) noexcept
        {
            const Float32* data = nullptr;
            ASL::SizeType count = 0;
            EffectivePattern(data, count);
            Float32 period = 0.0f;
            for (ASL::SizeType i = 0; i < count; ++i)
            {
                period += data[i];
            }
            if (!(period > 0.0f) || offset != offset)
            {
                penDashOffset = 0.0f;
                return;
            }
            Float32 normalized = std::fmod(offset, period);
            if (normalized < 0.0f)
            {
                normalized += period;
            }
            penDashOffset = normalized;
        }

        /// <summary>读取线段起点端点样式。</summary>
        /// <returns>当前起点样式；默认 Flat，即线条精确止于起点像素。</returns>
        [[nodiscard]] LineCap GetStartCap() const noexcept { return penStartCap; }
        /// <summary>读取线段终点端点样式。</summary>
        /// <returns>当前终点样式；默认 Flat，即线条精确止于终点像素。</returns>
        [[nodiscard]] LineCap GetEndCap() const noexcept { return penEndCap; }

        /// <summary>设置线段起点端点样式，决定线条起点在线宽范围内额外绘制什么形状。</summary>
        /// <param name="cap">起点样式；Flat 不额外绘制，Round/Square/Triangle 按线宽扩展。</param>
        /// <remarks>端点形状只在每条线段自己的起止点绘制，不影响虚线内部各实线段的断口。</remarks>
        void SetStartCap(LineCap cap) noexcept { penStartCap = cap; }
        /// <summary>设置线段终点端点样式，与 SetStartCap 对称。</summary>
        /// <param name="cap">终点样式；Flat 不额外绘制。</param>
        void SetEndCap(LineCap cap) noexcept { penEndCap = cap; }

        /// <summary>读取折线拐角连接样式。</summary>
        /// <returns>当前连接样式；默认 Miter。</returns>
        [[nodiscard]] LineJoin GetLineJoin() const noexcept { return penLineJoin; }

        /// <summary>设置折线拐角连接样式，只影响 DrawPolygon / DrawPath 这类多段折线的内部拐角。</summary>
        /// <param name="join">连接样式；Bevel 不补形状，Round 补圆点，Miter 系列补外侧尖角。</param>
        /// <remarks>线宽舍入后不超过 1 像素时三种样式的结果完全相同，绘制时会直接走快速路径。</remarks>
        void SetLineJoin(LineJoin join) noexcept { penLineJoin = join; }

        /// <summary>读取斜接长度上限。</summary>
        /// <returns>上限倍数（相对半线宽），默认 10，最小 1。</returns>
        [[nodiscard]] Float32 MiterLimit() const noexcept { return penMiterLimit; }

        /// <summary>设置斜接长度上限，小于 1 的值被钳制为 1。</summary>
        /// <param name="limit">上限倍数（相对半线宽）：斜接长度超过 半线宽 x limit 时，MiterClipped 退化为 Bevel。</param>
        /// <remarks>只有 MiterClipped 使用该上限；Miter 始终补出完整尖角，因此极锐的拐角可能产生很长的尖刺。
        /// 上限 1 等价于总在超过半个线宽时截断，视觉上接近 Bevel。</remarks>
        void SetMiterLimit(Float32 limit) noexcept { penMiterLimit = limit < 1.0f ? 1.0f : limit; }
    };

    // ========================================================================
    //  Graphics
    // ========================================================================
    /// <summary>纯软件 2D 绘图上下文，把图元光栅化到所绑定 Bitmap 的像素缓冲。</summary>
    /// <remarks>
    /// 坐标以整数像素为单位，原点在左上角，x 向右、y 向下；浮点入口在写入前四舍五入到整数像素。
    /// 仅以非拥有方式持有目标位图，调用方须保证位图比 Graphics 活得更久；Pen 与 Brush 同样按 const 引用传入，不接管所有权。
    /// 抗锯齿由 SmoothingMode 决定：None 走 Bresenham 直线与扫描线硬边填充，AntiAlias 走 Wu 直线与 4x4 子采样填充；其余枚举值一律退化为硬边。
    /// <para><b>变换</b>：SetTransform / TranslateTransform / RotateTransform / ScaleTransform / MultiplyTransform 维护一张
    /// Drawing2D::Matrix（行向量约定，角度为度、顺时针为正），作用于此后所有图元的用户空间坐标。矩阵为单位阵时全部绘制路径
    /// 走原有的整数光栅化，逐像素结果与无变换实现完全一致；非单位阵时先把几何量变换到设备空间再交给同一套光栅化。
    /// 变换覆盖直线、矩形、多边形、路径、椭圆/圆弧/扇形与位图。限制：位图只精确支持轴对齐的缩放与平移，矩阵含旋转或斜切时
    /// 退化为变换后目标矩形四角的包围盒（近似）；文字只变换基线原点，不旋转也不斜切字形。</para>
    /// <para><b>裁剪</b>：SetClip 用 Drawing2D::Region 记录裁剪区，ResetClip 取消。裁剪统一在像素落点生效——所有写入最终都经过
    /// InBounds 与 blend 检查，因此任何图元都自动受裁剪约束，无需逐个图元适配；裁剪区坐标是设备像素，不随 transform 变换。
    /// 与 .NET 一致，Clear 忽略裁剪（清整张图）。</para>
    /// <para><b>线型</b>：描边类接口读取画笔的虚线样式、相位偏移、端点样式与拐角连接样式。虚线先变换端点、再按设备像素长度切分，
    /// 所以缩放会同步放大虚线间隔；端点形状只画在线段自身的起止点，连接形状只补在多段折线的内部拐角。纯实线 + 平端点时
    /// （尤其单位矩阵）仍走原有的整数光栅化路径，除线宽不小于 2 的折线拐角外逐像素不变。填充类接口只接受 Brush，不受任何线型影响。</para>
    /// <para><b>状态栈</b>：Save 把平滑模式、文字提示、变换与裁剪一起压栈并返回从 1 开始的栈深度；Restore() 弹出一层，
    /// Restore(id) 回到该层快照并丢弃该层及其之后的记录，非法 id 被忽略。栈为空时 Restore 不做任何事。</para>
    /// </remarks>
    class Graphics
    {
    private:
        /// <summary>目标位图的非拥有指针；Graphics 不负责其生命周期，调用方必须保证位图比 Graphics 活得更久。</summary>
        Bitmap* target;
        /// <summary>当前抗锯齿档位，默认 None（硬边）；只影响形状与直线的光栅化方式。</summary>
        SmoothingMode smoothing;
        /// <summary>当前文字渲染提示，默认 AntiAlias；内置点阵字体路径不使用该值。</summary>
        TextRenderingHint textHint;

        /// <summary>用户空间到设备空间的仿射变换；默认单位矩阵，表示绘制坐标就是设备像素。</summary>
        Drawing2D::Matrix transform;
        /// <summary>当前裁剪区域（设备像素坐标）；仅在 hasClip 为真时参与像素落点判定。</summary>
        Drawing2D::Region clip;
        /// <summary>裁剪开关；为假时忽略 clip，像素只受位图边界约束。</summary>
        bool hasClip = false;

        /// <summary>Save 压栈的一份完整绘制状态，供 Restore 精确还原。</summary>
        struct GraphicsState
        {
            /// <summary>保存时的抗锯齿档位。</summary>
            SmoothingMode smoothing;
            /// <summary>保存时的文字渲染提示。</summary>
            TextRenderingHint textHint;
            /// <summary>保存时的用户空间到设备空间变换。</summary>
            Drawing2D::Matrix transform;
            /// <summary>保存时的裁剪区域，即使 hasClip 为假也一并保存，便于成套还原。</summary>
            Drawing2D::Region clip;
            /// <summary>保存时的裁剪开关。</summary>
            bool hasClip;
        };

        /// <summary>状态栈：栈底是最早 Save 的快照，Restore 从栈顶弹出。</summary>
        Collections::List<GraphicsState> stateStack;

        /// <summary>把浮点坐标四舍五入到最近的整数像素（-0.5 以下向负无穷取整）。</summary>
        /// <param name="value">任意浮点坐标。</param>
        /// <returns>四舍五入后的整数像素坐标；与既有绘制路径的 <c>floor(v + 0.5)</c> 约定一致。</returns>
        [[nodiscard]] static Int32 PixelRound(Float32 value) noexcept
        {
            return static_cast<Int32>(std::floor(value + 0.5f));
        }

        /// <summary>把用户空间坐标点经当前变换映射成整数设备像素。</summary>
        /// <param name="point">用户空间中的点，可为小数。</param>
        /// <returns>设备空间像素坐标，已按 PixelRound 四舍五入。</returns>
        [[nodiscard]] Point TransformToDevice(const PointF& point) const noexcept
        {
            const PointF device = transform.TransformPoint(point);
            return Point(PixelRound(device.X), PixelRound(device.Y));
        }

        /// <summary>把一份状态快照整体写回当前对象，供 Restore 复用。</summary>
        /// <param name="state">要应用的状态快照；按值读取，不修改入参。</param>
        void ApplyState(const GraphicsState& state)
        {
            smoothing = state.smoothing;
            textHint = state.textHint;
            transform = state.transform;
            clip = state.clip;
            hasClip = state.hasClip;
        }

        /// <summary>检查整数像素坐标是否可写入：既要在目标位图内，又要落在当前裁剪区域内。</summary>
        /// <param name="x">水平像素坐标，0 为最左列。</param>
        /// <param name="y">垂直像素坐标，0 为最上行。</param>
        /// <returns>位图内且（未启用裁剪或裁剪区域在该像素可见）时为 true；负值或越界均为 false。</returns>
        /// <remarks>BlendPixel 与 StampBrush 都经过这里，因此所有图元（含文字与位图）自动受裁剪约束。
        /// 裁剪判定使用设备像素坐标，调用方无需关心当前 transform。</remarks>
        [[nodiscard]] bool InBounds(Int32 x, Int32 y) const noexcept
        {
            if (x < 0 || y < 0 || x >= target->Width() || y >= target->Height())
            {
                return false;
            }
            return !hasClip || clip.IsVisible(x, y);
        }

        /// <summary>source-over 混合；coverage 是抗锯齿的额外覆盖率</summary>
        /// <param name="x">目标像素的横坐标；越界时静默忽略本次写入。</param>
        /// <param name="y">目标像素的纵坐标；越界时静默忽略本次写入。</param>
        /// <param name="color">源颜色，其 alpha 会先乘以 coverage 再参与混合。</param>
        /// <param name="coverage">额外覆盖率（0 到 1），用于抗锯齿边缘；默认 1 为完全覆盖，小于等于 0 则不写入。</param>
        void BlendPixel(Int32 x, Int32 y, Color color, Float32 coverage = 1.0f) noexcept
        {
            if (!InBounds(x, y))
            {
                return;
            }
            const Int32 alpha = static_cast<Int32>(static_cast<Float32>(color.A) * coverage + 0.5f);
            if (alpha <= 0)
            {
                return;
            }
            if (alpha >= 255)
            {
                target->SetPixel(x, y, Color(static_cast<UInt8>(255), color.R, color.G, color.B));
                return;
            }

            const Color destination = target->GetPixel(x, y);
            const Int32 inverse = 255 - alpha;
            const UInt8 red = static_cast<UInt8>((color.R * alpha + destination.R * inverse) / 255);
            const UInt8 green = static_cast<UInt8>((color.G * alpha + destination.G * inverse) / 255);
            const UInt8 blue = static_cast<UInt8>((color.B * alpha + destination.B * inverse) / 255);
            const Int32 outAlpha = alpha + destination.A * inverse / 255;
            target->SetPixel(x, y, Color(static_cast<UInt8>(outAlpha), red, green, blue));
        }

        /// <summary>线宽 &gt; 1 时的方形笔刷</summary>
        /// <param name="cx">方形笔刷中心的横坐标（像素）。</param>
        /// <param name="cy">方形笔刷中心的纵坐标（像素）。</param>
        /// <param name="width">笔刷边长（像素）；偶数时中心略偏左上，越界像素由 BlendPixel 裁剪。</param>
        /// <param name="color">笔刷颜色。</param>
        void StampBrush(Int32 cx, Int32 cy, Int32 width, Color color) noexcept
        {
            const Int32 half = width / 2;
            for (Int32 dy = -half; dy < width - half; ++dy)
            {
                for (Int32 dx = -half; dx < width - half; ++dx)
                {
                    BlendPixel(cx + dx, cy + dy, color);
                }
            }
        }

        /// <summary>Wu 抗锯齿直线（每列两个像素按覆盖率混合）</summary>
        /// <param name="x0">起点横坐标（整数像素）。</param>
        /// <param name="y0">起点纵坐标。</param>
        /// <param name="x1">终点横坐标；与起点重合时按垂直线处理，不会除零。</param>
        /// <param name="y1">终点纵坐标。</param>
        /// <param name="color">线条颜色；每列拆成上下两个像素按覆盖率混合。</param>
        void DrawLineWu(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Color color) noexcept
        {
            const bool steep = (y1 - y0 > 0 ? y1 - y0 : y0 - y1) > (x1 - x0 > 0 ? x1 - x0 : x0 - x1);
            if (steep)
            {
                std::swap(x0, y0);
                std::swap(x1, y1);
            }
            if (x0 > x1)
            {
                std::swap(x0, x1);
                std::swap(y0, y1);
            }

            const Int32 deltaX = x1 - x0;
            const Int32 deltaY = y1 - y0;
            const Float32 gradient = (deltaX == 0) ? 1.0f
                                                   : static_cast<Float32>(deltaY) / static_cast<Float32>(deltaX);

            Float32 intersection = static_cast<Float32>(y0);
            for (Int32 x = x0; x <= x1; ++x)
            {
                const Int32 base = static_cast<Int32>(std::floor(intersection));
                const Float32 fraction = intersection - static_cast<Float32>(base);
                if (steep)
                {
                    BlendPixel(base, x, color, 1.0f - fraction);
                    BlendPixel(base + 1, x, color, fraction);
                }
                else
                {
                    BlendPixel(x, base, color, 1.0f - fraction);
                    BlendPixel(x, base + 1, color, fraction);
                }
                intersection += gradient;
            }
        }

        /// <summary>直线：硬边（Bresenham）或抗锯齿（Wu）</summary>
        /// <param name="x1">起点横坐标。</param>
        /// <param name="y1">起点纵坐标。</param>
        /// <param name="x2">终点横坐标，可与起点相同。</param>
        /// <param name="y2">终点纵坐标。</param>
        /// <param name="color">线条颜色。</param>
        /// <param name="thickness">线宽（像素）；小于等于 1 走 Wu/Bresenham 单像素路径，大于 1 用 StampBrush 逐点盖章。</param>
        void DrawLineInternal(Int32 x1, Int32 y1, Int32 x2, Int32 y2, Color color, Int32 thickness) noexcept
        {
            if (thickness <= 1 && smoothing == SmoothingMode::AntiAlias)
            {
                DrawLineWu(x1, y1, x2, y2, color);
                return;
            }

            Int32 dx = x2 - x1;
            Int32 dy = y2 - y1;
            const Int32 stepX = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
            const Int32 stepY = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
            dx = dx < 0 ? -dx : dx;
            dy = dy < 0 ? -dy : dy;

            Int32 x = x1;
            Int32 y = y1;
            Int32 error = dx - dy;

            while (true)
            {
                if (thickness <= 1)
                {
                    BlendPixel(x, y, color);
                }
                else
                {
                    StampBrush(x, y, thickness, color);
                }
                if (x == x2 && y == y2)
                {
                    break;
                }
                const Int32 doubled = error * 2;
                if (doubled > -dy)
                {
                    error -= dy;
                    x += stepX;
                }
                if (doubled < dx)
                {
                    error += dx;
                    y += stepY;
                }
            }
        }

        /// <summary>通用形状填充内核：颜色由 sampler(x, y) 决定，判定由 inside 决定</summary>
        template <typename Predicate, typename Sampler>
        void FillShapeCore(Int32 left, Int32 top, Int32 right, Int32 bottom, Sampler sampler,
                           Predicate inside) noexcept
        {
            if (left < 0)
            {
                left = 0;
            }
            if (top < 0)
            {
                top = 0;
            }
            if (right > target->Width())
            {
                right = target->Width();
            }
            if (bottom > target->Height())
            {
                bottom = target->Height();
            }
            if (left >= right || top >= bottom)
            {
                return;
            }

            const bool antiAlias = smoothing == SmoothingMode::AntiAlias;
            constexpr Int32 Samples = 4;
            constexpr Float32 Weight = 1.0f / static_cast<Float32>(Samples * Samples);

            for (Int32 y = top; y < bottom; ++y)
            {
                for (Int32 x = left; x < right; ++x)
                {
                    if (!antiAlias)
                    {
                        if (inside(static_cast<Float32>(x) + 0.5f, static_cast<Float32>(y) + 0.5f))
                        {
                            BlendPixel(x, y, sampler(x, y));
                        }
                        continue;
                    }

                    Int32 covered = 0;
                    for (Int32 sy = 0; sy < Samples; ++sy)
                    {
                        const Float32 sampleY = static_cast<Float32>(y) +
                                                (static_cast<Float32>(sy) + 0.5f) /
                                                    static_cast<Float32>(Samples);
                        for (Int32 sx = 0; sx < Samples; ++sx)
                        {
                            const Float32 sampleX = static_cast<Float32>(x) +
                                                    (static_cast<Float32>(sx) + 0.5f) /
                                                        static_cast<Float32>(Samples);
                            if (inside(sampleX, sampleY))
                            {
                                ++covered;
                            }
                        }
                    }
                    if (covered > 0)
                    {
                        BlendPixel(x, y, sampler(x, y), static_cast<Float32>(covered) * Weight);
                    }
                }
            }
        }

        /// <summary>纯色版本（保持既有调用点不变）</summary>
        template <typename Predicate>
        void FillShape(Int32 left, Int32 top, Int32 right, Int32 bottom, Color color,
                       Predicate inside) noexcept
        {
            FillShapeCore(left, top, right, bottom,
                          [color](Int32, Int32) { return color; }, inside);
        }

        /// <summary>画刷版本：逐像素取画刷颜色（渐变画刷靠它生效）</summary>
        template <typename Predicate>
        void FillShapeWithBrush(Int32 left, Int32 top, Int32 right, Int32 bottom,
                                const Brush& brush, Predicate inside) noexcept
        {
            FillShapeCore(left, top, right, bottom,
                          [&brush](Int32 x, Int32 y)
                          {
                              return brush.SampleColor(static_cast<Float32>(x) + 0.5f,
                                                       static_cast<Float32>(y) + 0.5f);
                          },
                          inside);
        }

        /// <summary>扫描线填充椭圆的内部实现，供纯色版本复用；按当前抗锯齿档位决定边缘是否做覆盖率混合。</summary>
        /// <param name="x">外接矩形左上角横坐标（像素）。</param>
        /// <param name="y">外接矩形左上角纵坐标。</param>
        /// <param name="width">外接矩形宽度（像素）；小于等于 0 时直接返回。</param>
        /// <param name="height">外接矩形高度（像素）；小于等于 0 时直接返回。</param>
        /// <param name="color">填充色，半透明时与目标像素做 source-over 混合。</param>
        void FillEllipseInternal(Int32 x, Int32 y, Int32 width, Int32 height, Color color) noexcept
        {
            if (width <= 0 || height <= 0)
            {
                return;
            }
            const Float32 radiusX = static_cast<Float32>(width) / 2.0f;
            const Float32 radiusY = static_cast<Float32>(height) / 2.0f;
            const Float32 centerX = static_cast<Float32>(x) + radiusX;
            const Float32 centerY = static_cast<Float32>(y) + radiusY;

            FillShape(x, y, x + width, y + height, color,
                      [radiusX, radiusY, centerX, centerY](Float32 px, Float32 py)
                      {
                          const Float32 nx = (px - centerX) / radiusX;
                          const Float32 ny = (py - centerY) / radiusY;
                          return nx * nx + ny * ny <= 1.0f;
                      });
        }

        // ---- 设备空间绘制内核（不读取 transform，供变换路径复用） ----------
        /// <summary>按设备像素坐标绘制线段；不做变换，抗锯齿与线宽规则与公开版本一致。</summary>
        /// <param name="pen">提供颜色与线宽的画笔。</param>
        /// <param name="x1">起点横坐标（设备像素）。</param>
        /// <param name="y1">起点纵坐标（设备像素）。</param>
        /// <param name="x2">终点横坐标（设备像素）。</param>
        /// <param name="y2">终点纵坐标（设备像素）。</param>
        void DrawLineDevice(const Pen& pen, Int32 x1, Int32 y1, Int32 x2, Int32 y2) noexcept
        {
            Int32 thickness = static_cast<Int32>(pen.Width() + 0.5f);
            if (thickness < 1)
            {
                thickness = 1;
            }
            DrawLineInternal(x1, y1, x2, y2, pen.GetColor(), thickness);
        }

        /// <summary>判断描边是否必须走线型化流程。</summary>
        /// <param name="pen">待检查的画笔。</param>
        /// <returns>虚线样式非 Solid、或任一端点样式非 Flat 时为 true；否则为 false，表示可以继续用原有画线内核。</returns>
        /// <remarks>这个判据是"零回归"的开关：纯实线 + 平端点时像素结果必须与引入线型之前完全一致，
        /// 因此椭圆、弧这类自带专用光栅化算法的图元也只在返回 true 时改用折线近似描边。</remarks>
        [[nodiscard]] static bool NeedsStyledStroke(const Pen& pen) noexcept
        {
            return pen.GetDashStyle() != DashStyle::Solid || pen.GetStartCap() != LineCap::Flat ||
                   pen.GetEndCap() != LineCap::Flat;
        }

        /// <summary>取当前变换的等效缩放倍数，供虚线周期换算使用。</summary>
        /// <returns>线性部分行列式绝对值的平方根；单位矩阵与纯旋转 / 平移恒为 1，非等比缩放时取两个轴向缩放的比例中项。</returns>
        /// <remarks>线宽按既有约定不随缩放变化，虚线周期却要跟随几何一起放大，所以这里单独取一个标量倍数：
        /// ScaleTransform(2, 2) 得到 2，ScaleTransform(3, 1) 得到约 1.732。奇异矩阵退化为 1，避免周期为 0。</remarks>
        [[nodiscard]] Float32 StrokeScale() const noexcept
        {
            const Float32 determinant =
                transform.M11() * transform.M22() - transform.M12() * transform.M21();
            const Float32 scale = std::sqrt(std::fabs(determinant));
            return scale > 0.0f ? scale : 1.0f;
        }

        /// <summary>在端点处按 LineCap 补出额外形状。</summary>
        /// <param name="x">端点横坐标（设备像素）。</param>
        /// <param name="y">端点纵坐标（设备像素）。</param>
        /// <param name="dirX">端点向外的单位方向横分量，起点的方向应背离线段。</param>
        /// <param name="dirY">端点向外的单位方向纵分量。</param>
        /// <param name="cap">端点样式；Flat 直接返回。</param>
        /// <param name="width">线宽（像素），决定圆半径、方块边长与三角形尺寸。</param>
        /// <param name="color">端点颜色，通常取画笔颜色。</param>
        /// <remarks>三种样式的形状各不相同，但都只占用端点之外、沿 dir 方向长为一个线宽的那条带：
        /// Round 是直径 = 线宽的实心圆（圆心在线宽/2 之外），Square 是边长为线宽的轴对齐方块（中心在线宽/2 之外），
        /// Triangle 是底边压在线宽/2 处、顶点落在线宽处的箭头三角。之所以整体向外平移，是因为本库的粗线本身就用
        /// 方形笔刷盖章，端点已经覆盖了"半线宽"的范围，端点形状必须再往外延才会产生可见差异。</remarks>
        void DrawCapDevice(Int32 x, Int32 y, Float32 dirX, Float32 dirY, LineCap cap, Float32 width,
                           Color color) noexcept
        {
            if (cap == LineCap::Flat)
            {
                return;
            }
            Int32 size = static_cast<Int32>(width + 0.5f);
            if (size < 1)
            {
                size = 1;
            }
            const Float32 centerX = static_cast<Float32>(x) + 0.5f;
            const Float32 centerY = static_cast<Float32>(y) + 0.5f;
            const Float32 radius = static_cast<Float32>(size) / 2.0f;
            if (cap == LineCap::Round)
            {
                // 圆心推到端点之外半个线宽处，使圆的外缘落在端点之外一个线宽处
                const Float32 circleX = centerX + dirX * radius;
                const Float32 circleY = centerY + dirY * radius;
                FillEllipseInternal(PixelRound(circleX - radius), PixelRound(circleY - radius), size,
                                    size, color);
                return;
            }
            if (cap == LineCap::Square)
            {
                StampBrush(PixelRound(centerX + dirX * radius - 0.5f),
                           PixelRound(centerY + dirY * radius - 0.5f), size, color);
                return;
            }
            // Triangle：箭头形，顶点沿 dir 外延一个线宽，底边压在线宽/2 处
            const Float32 half = static_cast<Float32>(size) / 2.0f;
            const Float32 baseX = centerX + dirX * half;
            const Float32 baseY = centerY + dirY * half;
            const Float32 normalX = -dirY * half;
            const Float32 normalY = dirX * half;
            Point triangle[3] = {
                Point(PixelRound(centerX + dirX * static_cast<Float32>(size)),
                      PixelRound(centerY + dirY * static_cast<Float32>(size))),
                Point(PixelRound(baseX + normalX), PixelRound(baseY + normalY)),
                Point(PixelRound(baseX - normalX), PixelRound(baseY - normalY)),
            };
            SolidBrush brush(color);
            FillPolygonDevice(brush, triangle, 3);
        }

        /// <summary>按起点/终点样式为一条设备空间线段补出两端的端点形状。</summary>
        /// <param name="x0">线段起点横坐标（设备像素）。</param>
        /// <param name="y0">线段起点纵坐标。</param>
        /// <param name="x1">线段终点横坐标。</param>
        /// <param name="y1">线段终点纵坐标。</param>
        /// <param name="color">端点颜色。</param>
        /// <param name="pen">提供端点样式与线宽的画笔。</param>
        /// <remarks>两端都是 Flat 时立即返回；零长线段的方向退化为 (0, 0)，此时 Round 仍画出圆点，其余样式退化为方块。</remarks>
        void DrawEndCapsDevice(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Color color,
                               const Pen& pen) noexcept
        {
            if (pen.GetStartCap() == LineCap::Flat && pen.GetEndCap() == LineCap::Flat)
            {
                return;
            }
            Float32 dirX = static_cast<Float32>(x1 - x0);
            Float32 dirY = static_cast<Float32>(y1 - y0);
            const Float32 length = std::sqrt(dirX * dirX + dirY * dirY);
            if (length > 0.0f)
            {
                dirX /= length;
                dirY /= length;
            }
            else
            {
                dirX = 0.0f;
                dirY = 0.0f;
            }
            DrawCapDevice(x0, y0, -dirX, -dirY, pen.GetStartCap(), pen.Width(), color);
            DrawCapDevice(x1, y1, dirX, dirY, pen.GetEndCap(), pen.Width(), color);
        }

        /// <summary>在折线拐角按 LineJoin 补出连接形状。</summary>
        /// <param name="ax">前一个顶点的横坐标（设备像素）。</param>
        /// <param name="ay">前一个顶点的纵坐标。</param>
        /// <param name="px">拐角顶点的横坐标。</param>
        /// <param name="py">拐角顶点的纵坐标。</param>
        /// <param name="bx">后一个顶点的横坐标。</param>
        /// <param name="by">后一个顶点的纵坐标。</param>
        /// <param name="color">连接形状的颜色。</param>
        /// <param name="pen">提供线宽、连接样式与斜接上限的画笔。</param>
        /// <remarks>线宽舍入后不超过 1 像素时三种样式视觉相同，直接返回；Bevel 不补形状，两段自然相接；
        /// Round 在拐角补半径 = 线宽/2 的圆点；Miter 与 MiterClipped 补外侧尖角三角，后者在斜接比超过 MiterLimit 时放弃补角。
        /// 共线直行（无缺口）与 180 度折返（尖角长度发散）两种情况都不补角。</remarks>
        void DrawJoinDevice(Int32 ax, Int32 ay, Int32 px, Int32 py, Int32 bx, Int32 by, Color color,
                            const Pen& pen) noexcept
        {
            const Int32 thickness = static_cast<Int32>(pen.Width() + 0.5f);
            if (thickness <= 1)
            {
                return;
            }
            const LineJoin join = pen.GetLineJoin();
            if (join == LineJoin::Bevel)
            {
                return;
            }
            if (join == LineJoin::Round)
            {
                const Int32 half = thickness / 2;
                FillEllipseInternal(px - half, py - half, thickness, thickness, color);
                return;
            }

            Float32 d0x = static_cast<Float32>(px - ax);
            Float32 d0y = static_cast<Float32>(py - ay);
            Float32 d1x = static_cast<Float32>(bx - px);
            Float32 d1y = static_cast<Float32>(by - py);
            const Float32 length0 = std::sqrt(d0x * d0x + d0y * d0y);
            const Float32 length1 = std::sqrt(d1x * d1x + d1y * d1y);
            if (length0 <= 0.0f || length1 <= 0.0f)
            {
                return;
            }
            d0x /= length0;
            d0y /= length0;
            d1x /= length1;
            d1y /= length1;
            const Float32 dot = d0x * d1x + d0y * d1y;
            if (dot > 0.9999f || dot < -0.9999f)
            {
                return;
            }
            // 斜接比 = 1 / sin(内角/2) = sqrt(2 / (1 + cos(内角)))；内角是两段方向的夹角
            const Float32 ratio = std::sqrt(2.0f / (1.0f + dot));
            if (join == LineJoin::MiterClipped && ratio > pen.MiterLimit())
            {
                return;
            }

            // 外侧法线：两段方向的叉积决定拐角朝哪一侧凸出
            const Float32 sign = (d0x * d1y - d0y * d1x) > 0.0f ? 1.0f : -1.0f;
            const Float32 n0x = sign * d0y;
            const Float32 n0y = -sign * d0x;
            const Float32 n1x = sign * d1y;
            const Float32 n1y = -sign * d1x;
            Float32 bisectorX = n0x + n1x;
            Float32 bisectorY = n0y + n1y;
            const Float32 bisectorLength = std::sqrt(bisectorX * bisectorX + bisectorY * bisectorY);
            if (bisectorLength <= 1e-4f)
            {
                return;
            }
            bisectorX /= bisectorLength;
            bisectorY /= bisectorLength;

            const Float32 half = pen.Width() / 2.0f;
            const Float32 centerX = static_cast<Float32>(px);
            const Float32 centerY = static_cast<Float32>(py);
            Point wedge[3] = {
                Point(PixelRound(centerX + n0x * half), PixelRound(centerY + n0y * half)),
                Point(PixelRound(centerX + bisectorX * half * ratio),
                      PixelRound(centerY + bisectorY * half * ratio)),
                Point(PixelRound(centerX + n1x * half), PixelRound(centerY + n1y * half)),
            };
            SolidBrush brush(color);
            FillPolygonDevice(brush, wedge, 3);
        }

        /// <summary>按画笔的线型描一条设备空间线段：实线直接画，虚线按线段长度切分后逐段画。</summary>
        /// <param name="x0">起点横坐标（设备像素）。</param>
        /// <param name="y0">起点纵坐标。</param>
        /// <param name="x1">终点横坐标。</param>
        /// <param name="y1">终点纵坐标。</param>
        /// <param name="color">线条颜色。</param>
        /// <param name="pen">提供线宽、虚线模式、相位偏移与端点样式的画笔。</param>
        /// <remarks>切分完全在设备空间按几何长度进行：先取变换后的端点，再按"模式值 x 线宽 x 变换缩放倍数"换算成像素长度，
        /// 因此虚线间隔随缩放一起变化（线宽本身仍不随缩放变粗）。每段实线在末端收缩 1 像素再交给原画线内核，
        /// 避免 Bresenham 同时点亮两端像素而吃掉长度为 1 的空白段。端点形状按线条自身的起止点绘制。</remarks>
        void DrawStyledLineDevice(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Color color,
                                  const Pen& pen) noexcept
        {
            const Float32* pattern = nullptr;
            ASL::SizeType count = 0;
            pen.EffectivePattern(pattern, count);

            const Float32 deltaX = static_cast<Float32>(x1 - x0);
            const Float32 deltaY = static_cast<Float32>(y1 - y0);
            const Float32 length = std::sqrt(deltaX * deltaX + deltaY * deltaY);

            Float32 period = 0.0f;
            for (ASL::SizeType i = 0; i < count; ++i)
            {
                period += pattern[i];
            }
            if (count == 0 || !(period > 0.0f) || length <= 0.0f)
            {
                // 实线、模式退化或零长线段：整段交给原内核，端点形状照常补
                DrawLineDevice(pen, x0, y0, x1, y1);
                DrawEndCapsDevice(x0, y0, x1, y1, color, pen);
                return;
            }

            // 虚线周期换算成设备像素：线宽不随缩放变粗，但间隔要跟随几何一起放大
            const Float32 unit = pen.Width() * StrokeScale();
            ASL::SizeType index = 0;
            Float32 segmentLength = pattern[0] * unit;
            Float32 cursor = pen.DashOffset() * unit;
            Int32 guard = 0;
            while (cursor >= segmentLength && guard < 4096)
            {
                cursor -= segmentLength;
                index = (index + 1) % count;
                segmentLength = pattern[index] * unit;
                ++guard;
            }
            if (!(segmentLength > 0.0f))
            {
                DrawLineDevice(pen, x0, y0, x1, y1);
                DrawEndCapsDevice(x0, y0, x1, y1, color, pen);
                return;
            }

            bool visible = (index % 2) == 0;
            Float32 remaining = segmentLength - cursor;
            Float32 travelled = 0.0f;
            while (travelled < length)
            {
                const Float32 available = length - travelled;
                const Float32 step = remaining < available ? remaining : available;
                if (step <= 0.0f)
                {
                    break;
                }
                if (visible)
                {
                    const Float32 startT = travelled / length;
                    // 被空白段截断的实线末端收缩 1 像素（Bresenham 会同时点亮两端），
                    // 被线段终点截断的实线则要一直画到最后
                    const bool cutByGap = step >= remaining;
                    const Float32 drawEnd = cutByGap
                                                ? (step > 1.0f ? travelled + step - 1.0f : travelled)
                                                : travelled + step;
                    DrawLineDevice(pen, PixelRound(static_cast<Float32>(x0) + deltaX * startT),
                                   PixelRound(static_cast<Float32>(y0) + deltaY * startT),
                                   PixelRound(static_cast<Float32>(x0) + deltaX * (drawEnd / length)),
                                   PixelRound(static_cast<Float32>(y0) + deltaY * (drawEnd / length)));
                }
                travelled += step;
                remaining -= step;
                if (remaining <= 1e-4f)
                {
                    index = (index + 1) % count;
                    segmentLength = pattern[index] * unit;
                    remaining = segmentLength;
                    visible = !visible;
                    if (!(segmentLength > 0.0f))
                    {
                        break;
                    }
                }
            }
            DrawEndCapsDevice(x0, y0, x1, y1, color, pen);
        }

        /// <summary>用线型化画笔逐段描出设备空间折线，并可选地在内部拐角补连接形状。</summary>
        /// <param name="pen">提供颜色与全部线型属性的画笔。</param>
        /// <param name="points">设备空间顶点数组；为空或少于 2 个顶点时不绘制。</param>
        /// <param name="count">顶点数。</param>
        /// <param name="closed">为真时再连接末点与首点，把折线闭合成多边形。</param>
        /// <param name="joinDecorations">为真时按 LineJoin 在内部拐角补形状；由曲线采样得到的折线应传 false。</param>
        /// <remarks>粗线（线宽舍入后不小于 2）且启用补角时，每段会在内部拐角处收缩半个线宽再绘制，
        /// 否则方形笔刷会把两个方向的端点糊成一整块，Miter / Round / Bevel 三种形状根本没有可见差异。
        /// 收缩后由连接形状填满接缝：Round 补圆点、Miter 补尖角、Bevel 留着平口。
        /// 椭圆、弧等 64 段采样折线关闭补角，于是也不收缩，保持曲线原本的平滑轮廓。</remarks>
        void StrokePolylineDevice(const Pen& pen, const Point* points, ASL::SizeType count, bool closed,
                                  bool joinDecorations) noexcept
        {
            if (points == nullptr || count < 2)
            {
                return;
            }
            const Color color = pen.GetColor();
            const Int32 thickness = static_cast<Int32>(pen.Width() + 0.5f);
            const Int32 trim = (joinDecorations && thickness >= 2) ? thickness / 2 : 0;
            const ASL::SizeType segments = closed ? count : count - 1;
            for (ASL::SizeType i = 0; i < segments; ++i)
            {
                const Point& a = points[i];
                const Point& b = points[(i + 1) % count];
                Float32 startX = static_cast<Float32>(a.X);
                Float32 startY = static_cast<Float32>(a.Y);
                Float32 endX = static_cast<Float32>(b.X);
                Float32 endY = static_cast<Float32>(b.Y);
                const Float32 spanX = endX - startX;
                const Float32 spanY = endY - startY;
                const Float32 span = std::sqrt(spanX * spanX + spanY * spanY);
                const bool startIsJoint = closed || i > 0;
                const bool endIsJoint = closed || (i + 1) < segments;
                if (trim > 0 && span > static_cast<Float32>(2 * trim))
                {
                    const Float32 unitX = spanX / span;
                    const Float32 unitY = spanY / span;
                    const Float32 shrink = static_cast<Float32>(trim);
                    if (startIsJoint)
                    {
                        startX += unitX * shrink;
                        startY += unitY * shrink;
                    }
                    if (endIsJoint)
                    {
                        endX -= unitX * shrink;
                        endY -= unitY * shrink;
                    }
                }
                DrawStyledLineDevice(PixelRound(startX), PixelRound(startY), PixelRound(endX),
                                     PixelRound(endY), color, pen);
            }
            if (!joinDecorations)
            {
                return;
            }
            const ASL::SizeType first = closed ? 0 : 1;
            const ASL::SizeType last = closed ? count : count - 1;
            for (ASL::SizeType i = first; i < last; ++i)
            {
                const Point& previous = points[(i + count - 1) % count];
                const Point& current = points[i];
                const Point& next = points[(i + 1) % count];
                DrawJoinDevice(previous.X, previous.Y, current.X, current.Y, next.X, next.Y, color, pen);
            }
        }

        /// <summary>按奇偶规则填充设备空间多边形；面积来自顶点包围盒，越界像素由填充内核裁剪。</summary>
        /// <param name="brush">提供颜色的画刷，按设备像素位置采样。</param>
        /// <param name="points">设备空间顶点数组；为空或少于 3 个顶点时不绘制。</param>
        /// <param name="count">顶点数。</param>
        void FillPolygonDevice(const Brush& brush, const Point* points, ASL::SizeType count) noexcept
        {
            if (points == nullptr || count < 3)
            {
                return;
            }
            Int32 minX = points[0].X;
            Int32 maxX = points[0].X;
            Int32 minY = points[0].Y;
            Int32 maxY = points[0].Y;
            for (ASL::SizeType i = 1; i < count; ++i)
            {
                if (points[i].X < minX) { minX = points[i].X; }
                if (points[i].X > maxX) { maxX = points[i].X; }
                if (points[i].Y < minY) { minY = points[i].Y; }
                if (points[i].Y > maxY) { maxY = points[i].Y; }
            }

            FillShapeWithBrush(minX, minY, maxX + 1, maxY + 1, brush,
                               [points, count](Float32 px, Float32 py)
                               {
                                   return PointInPolygon(points, count, px, py);
                               });
        }

        /// <summary>描出设备空间多边形的闭合轮廓（含末点到首点的一段）。</summary>
        /// <param name="pen">提供颜色、线宽与全部线型属性的画笔。</param>
        /// <param name="points">设备空间顶点数组；少于 2 个顶点时不绘制。</param>
        /// <param name="count">顶点数。</param>
        /// <remarks>逐段调用线型化描边，并在每个拐角按 LineJoin 补连接形状，因此虚线、端点与连接样式对多边形轮廓同时生效。</remarks>
        void DrawPolygonDevice(const Pen& pen, const Point* points, ASL::SizeType count) noexcept
        {
            StrokePolylineDevice(pen, points, count, true, true);
        }

        /// <summary>描出设备空间的开放折线：只连接相邻顶点，不闭合。</summary>
        /// <param name="pen">提供颜色、线宽与全部线型属性的画笔。</param>
        /// <param name="points">设备空间顶点数组；少于 2 个顶点时不绘制。</param>
        /// <param name="count">顶点数。</param>
        /// <remarks>只在内部顶点补连接形状：首尾两端没有相邻段，仅由端点样式决定形状。</remarks>
        void DrawPolylineDevice(const Pen& pen, const Point* points, ASL::SizeType count) noexcept
        {
            StrokePolylineDevice(pen, points, count, false, true);
        }

        /// <summary>非单位矩阵下椭圆轮廓的采样段数；64 段在常见尺寸下逼近误差小于半像素。</summary>
        static constexpr Int32 EllipseSampleCount = 64;

        /// <summary>按参数方程把椭圆轮廓采样成 EllipseSampleCount 个用户空间点（不闭合，首尾不重复）。</summary>
        /// <param name="x">外接矩形左上角横坐标。</param>
        /// <param name="y">外接矩形左上角纵坐标。</param>
        /// <param name="width">外接矩形宽度（像素），调用方保证为正。</param>
        /// <param name="height">外接矩形高度（像素），调用方保证为正。</param>
        /// <param name="out">输出数组，至少容纳 EllipseSampleCount 个点。</param>
        static void SampleEllipse(Int32 x, Int32 y, Int32 width, Int32 height, PointF* out) noexcept
        {
            const Float32 radiusX = static_cast<Float32>(width) / 2.0f;
            const Float32 radiusY = static_cast<Float32>(height) / 2.0f;
            const Float32 centerX = static_cast<Float32>(x) + radiusX;
            const Float32 centerY = static_cast<Float32>(y) + radiusY;
            const Float32 twoPi = 6.28318530717958647692f;
            for (Int32 i = 0; i < EllipseSampleCount; ++i)
            {
                const Float32 angle = twoPi * static_cast<Float32>(i) /
                                      static_cast<Float32>(EllipseSampleCount);
                out[i] = PointF(centerX + radiusX * std::cos(angle),
                                centerY + radiusY * std::sin(angle));
            }
        }

        /// <summary>按起始角 / 扫角把椭圆弧采样成 EllipseSampleCount + 1 个点，首尾都包含。</summary>
        /// <param name="x">外接矩形左上角横坐标。</param>
        /// <param name="y">外接矩形左上角纵坐标。</param>
        /// <param name="width">外接矩形宽度（像素），调用方保证为正。</param>
        /// <param name="height">外接矩形高度（像素），调用方保证为正。</param>
        /// <param name="startAngle">起始角（度），0 度指向 +X，顺时针为正。</param>
        /// <param name="sweepAngle">扫过角（度），负值表示逆时针。</param>
        /// <param name="out">输出数组，至少容纳 EllipseSampleCount + 1 个点。</param>
        static void SampleArc(Int32 x, Int32 y, Int32 width, Int32 height, Float32 startAngle,
                              Float32 sweepAngle, PointF* out) noexcept
        {
            const Float32 radiusX = static_cast<Float32>(width) / 2.0f;
            const Float32 radiusY = static_cast<Float32>(height) / 2.0f;
            const Float32 centerX = static_cast<Float32>(x) + radiusX;
            const Float32 centerY = static_cast<Float32>(y) + radiusY;
            const Float32 pi = 3.14159265358979323846f;
            for (Int32 i = 0; i <= EllipseSampleCount; ++i)
            {
                const Float32 degrees = startAngle + sweepAngle * static_cast<Float32>(i) /
                                                         static_cast<Float32>(EllipseSampleCount);
                const Float32 angle = degrees * pi / 180.0f;
                out[i] = PointF(centerX + radiusX * std::cos(angle),
                                centerY + radiusY * std::sin(angle));
            }
        }

        /// <summary>对单个采样点累计路径全部图元的交点 / 环绕数。</summary>
        /// <param name="figures">展平后的图元集合，每个图元按隐式闭合处理（末点连回首点）。</param>
        /// <param name="px">采样点横坐标。</param>
        /// <param name="py">采样点纵坐标。</param>
        /// <param name="winding">为真时按有向边累计环绕数，为假时只累计跨越射线次数（奇偶规则）。</param>
        /// <returns>奇偶模式下为射线交点总数，环绕模式下为带符号的环绕数。</returns>
        /// <remarks>两种模式共用同一条半开区间判据 <c>(a.Y &gt; py) != (b.Y &gt; py)</c>，
        /// 保证射线正好穿过顶点时每条边只计一次。包围盒外的像素不会被采样，因此这里不做提前剔除。</remarks>
        [[nodiscard]] static Int32 PathCoverageAt(
            const Collections::List<Collections::List<PointF>>& figures, Float32 px, Float32 py,
            bool winding) noexcept
        {
            Int32 total = 0;
            for (ASL::SizeType f = 0; f < figures.Count(); ++f)
            {
                const Collections::List<PointF>& figure = figures[f];
                const ASL::SizeType count = figure.Count();
                if (count < 3)
                {
                    continue;
                }
                for (ASL::SizeType i = 0; i < count; ++i)
                {
                    const PointF& a = figure[i];
                    const PointF& b = figure[(i + 1) % count];
                    // isLeft(a, b, p)：点在有向边左侧时为正，用于环绕方向累计。
                    const Float32 side = (b.X - a.X) * (py - a.Y) - (px - a.X) * (b.Y - a.Y);
                    if (winding)
                    {
                        if (a.Y <= py)
                        {
                            if (b.Y > py && side > 0.0f)
                            {
                                ++total;
                            }
                        }
                        else if (b.Y <= py && side < 0.0f)
                        {
                            --total;
                        }
                    }
                    else if ((a.Y > py) != (b.Y > py))
                    {
                        const Float32 t = (py - a.Y) / (b.Y - a.Y);
                        if (px < a.X + t * (b.X - a.X))
                        {
                            ++total;
                        }
                    }
                }
            }
            return total;
        }

        /// <summary>设备空间的路径填充内核：展平后跨全部图元统一判定（奇偶或非零环绕）。</summary>
        /// <param name="path">已处于设备空间的路径。</param>
        /// <param name="brush">提供颜色的画刷，按设备像素位置采样。</param>
        /// <remarks>与 <c>FillPolygonDevice</c> 的单轮廓填充不同，这里把所有图元放在一起累计：
        /// 同一路径内的反向 / 同向嵌套轮廓因此能正确形成洞或实心，语义与 <c>GraphicsPath::IsVisible</c>
        /// 和 <c>Region</c> 保持一致。判定在展平后的浮点坐标上做，抗锯齿采样与裁剪仍由
        /// <c>FillShapeWithBrush</c> 负责。</remarks>
        void FillPathDevice(const Drawing2D::GraphicsPath& path, const Brush& brush) noexcept
        {
            const Collections::List<Collections::List<PointF>> figures = path.Flatten();
            Float32 minX = 0.0f;
            Float32 minY = 0.0f;
            Float32 maxX = 0.0f;
            Float32 maxY = 0.0f;
            bool hasArea = false;
            for (ASL::SizeType f = 0; f < figures.Count(); ++f)
            {
                const Collections::List<PointF>& figure = figures[f];
                if (figure.Count() < 3)
                {
                    continue;
                }
                if (!hasArea)
                {
                    minX = figure[0].X;
                    minY = figure[0].Y;
                    maxX = figure[0].X;
                    maxY = figure[0].Y;
                    hasArea = true;
                }
                for (ASL::SizeType i = 0; i < figure.Count(); ++i)
                {
                    if (figure[i].X < minX) { minX = figure[i].X; }
                    if (figure[i].X > maxX) { maxX = figure[i].X; }
                    if (figure[i].Y < minY) { minY = figure[i].Y; }
                    if (figure[i].Y > maxY) { maxY = figure[i].Y; }
                }
            }
            if (!hasArea)
            {
                return;
            }

            const bool winding = path.Mode() == Drawing2D::FillMode::Winding;
            FillShapeWithBrush(static_cast<Int32>(std::floor(minX)), static_cast<Int32>(std::floor(minY)),
                               static_cast<Int32>(std::ceil(maxX)) + 1,
                               static_cast<Int32>(std::ceil(maxY)) + 1, brush,
                               [&figures, winding](Float32 px, Float32 py)
                               {
                                   const Int32 total = PathCoverageAt(figures, px, py, winding);
                                   return winding ? total != 0 : (total & 1) != 0;
                               });
        }

        /// <summary>设备空间的路径描边内核：展平后逐图形连接相邻点，不同图形之间不连线。</summary>
        /// <param name="path">已处于设备空间的路径。</param>
        /// <param name="pen">提供颜色、线宽与全部线型属性的画笔。</param>
        /// <remarks>每个图形转成设备像素顶点后交给折线描边内核，因此虚线、端点与拐角连接样式都会生效；
        /// 图形自身的闭合（末点与首点重合）由展平结果自带，不额外补一段。</remarks>
        void DrawPathDevice(const Drawing2D::GraphicsPath& path, const Pen& pen) noexcept
        {
            const Collections::List<Collections::List<PointF>> figures = path.Flatten();
            for (ASL::SizeType f = 0; f < figures.Count(); ++f)
            {
                const Collections::List<PointF>& figure = figures[f];
                if (figure.Count() < 2)
                {
                    continue;
                }
                Collections::List<Point> polyline;
                polyline.Reserve(figure.Count());
                for (ASL::SizeType i = 0; i < figure.Count(); ++i)
                {
                    polyline.PushBack(Point(PixelRound(figure[i].X), PixelRound(figure[i].Y)));
                }
                StrokePolylineDevice(pen, polyline.Data(), polyline.Count(), false, true);
            }
        }

        /// <summary>把展平后的全部图形逐点变换，装进一条保留 FillMode 的路径后交给设备空间内核。</summary>
        /// <param name="path">用户空间路径；展平后逐图形变换，不同图形不会互相连线。</param>
        /// <param name="brush">提供颜色的画刷；采样仍在设备像素上进行。</param>
        /// <remarks>所有图元先全部变换再一次性填充，因此嵌套轮廓在变换后仍按同一 FillMode 统一判定，
        /// 不会退化成逐图元独立填充（那会把洞填实）。</remarks>
        void FillPathTransformed(const Drawing2D::GraphicsPath& path, const Brush& brush) noexcept
        {
            const Collections::List<Collections::List<PointF>> figures = path.Flatten();
            Drawing2D::GraphicsPath devicePath(path.Mode());
            for (ASL::SizeType f = 0; f < figures.Count(); ++f)
            {
                const Collections::List<PointF>& figure = figures[f];
                if (figure.Count() < 3)
                {
                    continue;
                }
                Collections::List<PointF> transformed;
                transformed.Reserve(figure.Count());
                for (ASL::SizeType i = 0; i < figure.Count(); ++i)
                {
                    transformed.PushBack(transform.TransformPoint(figure[i]));
                }
                devicePath.AddPolygon(transformed);
            }
            FillPathDevice(devicePath, brush);
        }

        /// <summary>把展平后的每个图形逐点变换并描边；与填充版本共用同一套展平结果。</summary>
        /// <param name="path">用户空间路径。</param>
        /// <param name="pen">提供颜色与线宽的画笔。</param>
        void DrawPathTransformed(const Drawing2D::GraphicsPath& path, const Pen& pen) noexcept
        {
            const Collections::List<Collections::List<PointF>> figures = path.Flatten();
            for (ASL::SizeType f = 0; f < figures.Count(); ++f)
            {
                const Collections::List<PointF>& figure = figures[f];
                if (figure.Count() < 2)
                {
                    continue;
                }
                Drawing2D::GraphicsPath devicePath(path.Mode());
                Collections::List<PointF> transformed;
                transformed.Reserve(figure.Count());
                for (ASL::SizeType i = 0; i < figure.Count(); ++i)
                {
                    transformed.PushBack(transform.TransformPoint(figure[i]));
                }
                devicePath.AddLines(transformed);
                DrawPathDevice(devicePath, pen);
            }
        }

    public:
        /// <summary>绑定目标位图并初始化状态：抗锯齿为 None（硬边）、文字提示为 AntiAlias。</summary>
        /// <param name="bitmap">要绘制的目标位图；Graphics 只保存非拥有指针，位图必须先于 Graphics 销毁。</param>
        explicit Graphics(Bitmap& bitmap) noexcept
            : target(&bitmap)
            , smoothing(SmoothingMode::None)
            , textHint(TextRenderingHint::AntiAlias)
        {}

        /// <summary>构造 <c>Graphics</c>：按参数初始化实例。</summary>
        /// <param name="bitmap">输入参数 <c>bitmap</c>。</param>
        /// <param name="arg2">输入参数 <c>Int32  width</c>。</param>
        /// <param name="arg3">输入参数 <c>Int32  height</c>。</param>
        Graphics(Bitmap& bitmap, Int32 /*width*/, Int32 /*height*/) noexcept
            : target(&bitmap)
            , smoothing(SmoothingMode::None)
            , textHint(TextRenderingHint::AntiAlias)
        {}

        // --------------------------------------------------------------------
        // 状态
        // --------------------------------------------------------------------
        /// <summary>读取当前抗锯齿档位。</summary>
        /// <returns>当前 SmoothingMode；新建 Graphics 默认为 None（硬边）。</returns>
        [[nodiscard]] SmoothingMode GetSmoothingMode() const noexcept { return smoothing; }
        /// <summary>设置后续形状与直线使用的抗锯齿档位；本库只区分 None 与 AntiAlias。</summary>
        /// <param name="mode">目标档位；Default/HighSpeed/HighQuality 在本库都退化为硬边。</param>
        void SetSmoothingMode(SmoothingMode mode) noexcept { smoothing = mode; }

        /// <summary>读取当前文字渲染提示。</summary>
        /// <returns>当前 TextRenderingHint；默认为 AntiAlias，仅 TrueType 字体路径使用。</returns>
        [[nodiscard]] TextRenderingHint GetTextRenderingHint() const noexcept { return textHint; }
        /// <summary>设置文字渲染提示，仅影响 TrueType 字形光栅化；内置点阵字体忽略该值。</summary>
        /// <param name="hint">目标提示枚举值。</param>
        void SetTextRenderingHint(TextRenderingHint hint) noexcept { textHint = hint; }

        /// <summary>取回构造时绑定的目标位图引用，便于直接读写其像素。</summary>
        /// <returns>非拥有引用；生命周期仍由调用方管理，不可在 Graphics 销毁后继续使用。</returns>
        [[nodiscard]] Bitmap& Target() noexcept { return *target; }

        // --------------------------------------------------------------------
        // 变换
        // --------------------------------------------------------------------
        /// <summary>读取当前用户空间到设备空间的仿射变换。</summary>
        /// <returns>当前矩阵的常引用；新建 Graphics 时为单位矩阵，可直接传给 Matrix::Equals 做比较。</returns>
        [[nodiscard]] const Drawing2D::Matrix& Transform() const noexcept { return transform; }

        /// <summary>整体替换当前变换，此后所有图元按新矩阵把用户坐标映射到设备像素。</summary>
        /// <param name="matrix">新的变换矩阵；单位矩阵表示取消变换，奇异矩阵会让图元退化（面积为零，通常不可见）。</param>
        void SetTransform(const Drawing2D::Matrix& matrix) noexcept { transform = matrix; }

        /// <summary>把变换恢复成单位矩阵，等价于 SetTransform(Matrix::Identity())。</summary>
        void ResetTransform() noexcept { transform.Reset(); }

        /// <summary>在当前变换之后再追加一次平移（作用于已有变换的输出坐标系）。</summary>
        /// <param name="dx">水平平移量（设备像素），正数向右。</param>
        /// <param name="dy">垂直平移量（设备像素），正数向下。</param>
        void TranslateTransform(Float32 dx, Float32 dy) noexcept { transform.Translate(dx, dy); }

        /// <summary>在当前变换之后再追加一次绕原点的旋转。</summary>
        /// <param name="degrees">旋转角度，单位为度，顺时针为正（与 Drawing2D::Matrix 一致）。</param>
        void RotateTransform(Float32 degrees) noexcept { transform.Rotate(degrees); }

        /// <summary>在当前变换之后再追加一次以原点为中心的缩放。</summary>
        /// <param name="sx">x 方向缩放系数，1 为不变，负数表示镜像。</param>
        /// <param name="sy">y 方向缩放系数，1 为不变，负数表示镜像。</param>
        void ScaleTransform(Float32 sx, Float32 sy) noexcept { transform.Scale(sx, sy); }

        /// <summary>级联一个矩阵：先应用当前变换，再应用传入矩阵（this = this * matrix）。</summary>
        /// <param name="matrix">要追加的矩阵；传单位矩阵等价于不变。</param>
        void MultiplyTransform(const Drawing2D::Matrix& matrix) noexcept { transform.Multiply(matrix); }

        /// <summary>把单个用户空间点映射到设备空间，便于调用方自行对齐坐标。</summary>
        /// <param name="point">用户空间中的点，可为小数。</param>
        /// <returns>与 <c>Transform().TransformPoint(point)</c> 完全一致的结果，未做像素取整。</returns>
        [[nodiscard]] PointF TransformPoint(const PointF& point) const noexcept
        {
            return transform.TransformPoint(point);
        }

        // --------------------------------------------------------------------
        // 裁剪
        // --------------------------------------------------------------------
        /// <summary>把后续绘制的像素限制在指定矩形内；此前已有的裁剪会被替换而不是求交。</summary>
        /// <param name="rectangle">设备像素坐标下的矩形；宽或高非正时得到空裁剪区，后续绘制全部被裁掉。</param>
        /// <remarks>裁剪在像素落点生效，所有图元（含文字、位图）都自动受约束。需要叠加裁剪时先读取 Clip()、
        /// 手动 Intersect 后重新 SetClip。会分配区域位图，所以不是 noexcept。</remarks>
        void SetClip(const Rectangle& rectangle)
        {
            clip = Drawing2D::Region(rectangle);
            hasClip = true;
        }

        /// <summary>用任意形状的区域作为裁剪区，替换此前已有的裁剪。</summary>
        /// <param name="region">设备像素坐标下的区域；空区域意味着后续绘制全部被裁掉。</param>
        /// <remarks>区域按值拷贝保存，调用方之后修改传入的 region 不影响本对象。会分配内存，所以不是 noexcept。</remarks>
        void SetClip(const Drawing2D::Region& region)
        {
            clip = region;
            hasClip = true;
        }

        /// <summary>取消裁剪，恢复为只受位图边界约束；不释放区域占用的缓冲。</summary>
        void ResetClip() noexcept
        {
            clip.Clear();
            hasClip = false;
        }

        /// <summary>查询当前是否启用了裁剪。</summary>
        /// <returns>SetClip 之后、ResetClip 之前为 true；裁剪区为空也返回 true（此时什么都画不出来）。</returns>
        [[nodiscard]] bool HasClip() const noexcept { return hasClip; }

        /// <summary>读取当前裁剪区域，便于在其基础上做求交或判断可见性。</summary>
        /// <returns>裁剪区的常引用；hasClip 为假时内容无意义（通常为空区域）。</returns>
        [[nodiscard]] const Drawing2D::Region& Clip() const noexcept { return clip; }

        // --------------------------------------------------------------------
        // 状态栈
        // --------------------------------------------------------------------
        /// <summary>把平滑模式、文字提示、变换与裁剪压入状态栈。</summary>
        /// <returns>压栈后的栈深度，从 1 开始；可作为 Restore(stateId) 的参数。</returns>
        /// <remarks>每次 Save 都会拷贝一份裁剪区域，因此连续 Save 的开销与区域大小相关。</remarks>
        Int32 Save()
        {
            GraphicsState state;
            state.smoothing = smoothing;
            state.textHint = textHint;
            state.transform = transform;
            state.clip = clip;
            state.hasClip = hasClip;
            stateStack.PushBack(state);
            return static_cast<Int32>(stateStack.Count());
        }

        /// <summary>弹出最近一次 Save 的状态并完整还原；栈为空时什么也不做。</summary>
        void Restore()
        {
            if (stateStack.IsEmpty())
            {
                return;
            }
            ApplyState(stateStack[stateStack.Count() - 1]);
            stateStack.PopBack();
        }

        /// <summary>回到指定层 Save 的快照，并丢弃该层及其之后的全部记录（与 .NET Restore 一致）。</summary>
        /// <param name="stateId">Save 返回的栈深度，从 1 开始；小于 1 或大于当前深度时忽略本次调用。</param>
        void Restore(Int32 stateId)
        {
            if (stateId < 1 || static_cast<ASL::SizeType>(stateId) > stateStack.Count())
            {
                return;
            }
            const ASL::SizeType index = static_cast<ASL::SizeType>(stateId - 1);
            ApplyState(stateStack[index]);
            stateStack.RemoveRange(static_cast<Int32>(index),
                                   static_cast<Int32>(stateStack.Count()) - static_cast<Int32>(index));
        }

        // --------------------------------------------------------------------
        // 清屏
        // --------------------------------------------------------------------
        /// <summary>用指定颜色覆盖整张目标位图的全部像素，忽略抗锯齿档位、变换与裁剪。</summary>
        /// <param name="color">填充色，含 alpha；直接写入像素缓冲，不与其他颜色做 source-over 混合。</param>
        /// <remarks>与 .NET 语义一致：Clear 清整张图，不受 SetClip 限制，也不经过 transform。</remarks>
        void Clear(Color color) noexcept
        {
            target->Clear(color);
        }

        // --------------------------------------------------------------------
        // 线段
        // --------------------------------------------------------------------
        /// <summary>用画笔绘制线段；线宽四舍五入到整数像素，1 像素时按当前抗锯齿档位选择 Wu 或 Bresenham。</summary>
        /// <param name="pen">提供颜色、线宽与线型的画笔，非拥有引用；线宽小于 1 按 1 处理。</param>
        /// <param name="x1">起点横坐标（用户空间像素）。</param>
        /// <param name="y1">起点纵坐标。</param>
        /// <param name="x2">终点横坐标；可与起点相同。</param>
        /// <param name="y2">终点纵坐标。</param>
        /// <remarks>变换为单位矩阵时两端点直接按整数像素绘制；否则先变换两端点到设备空间再绘制，
        /// 因此旋转后的线仍是直线，线宽仍按设备像素计算（不随缩放变粗变细）。
        /// 画笔的虚线样式、相位偏移与端点样式在这里同样生效：虚线按变换后的线段长度切分，
        /// 所以缩放会同时放大虚线间隔。</remarks>
        void DrawLine(const Pen& pen, Int32 x1, Int32 y1, Int32 x2, Int32 y2) noexcept
        {
            const Color color = pen.GetColor();
            if (transform.IsIdentity())
            {
                DrawStyledLineDevice(x1, y1, x2, y2, color, pen);
                return;
            }
            const Point start = TransformToDevice(PointF(static_cast<Float32>(x1), static_cast<Float32>(y1)));
            const Point end = TransformToDevice(PointF(static_cast<Float32>(x2), static_cast<Float32>(y2)));
            DrawStyledLineDevice(start.X, start.Y, end.X, end.Y, color, pen);
        }

        /// <summary>用画笔连接两个 Point 的重载，等价于按分量调用整数坐标版本。</summary>
        /// <param name="pen">提供颜色与线宽的画笔，非拥有引用。</param>
        /// <param name="start">线段起点（整数像素坐标）。</param>
        /// <param name="end">线段终点（整数像素坐标）。</param>
        void DrawLine(const Pen& pen, Point start, Point end) noexcept
        {
            DrawLine(pen, start.X, start.Y, end.X, end.Y);
        }

        // --------------------------------------------------------------------
        // 矩形
        // --------------------------------------------------------------------
        /// <summary>用画刷填充矩形区域；宽或高非正时不绘制，每个像素的颜色由画刷逐点采样决定。</summary>
        /// <param name="brush">提供颜色的画刷，非拥有引用；渐变画刷按像素位置取色。</param>
        /// <param name="x">矩形左上角横坐标（用户空间像素）。</param>
        /// <param name="y">矩形左上角纵坐标。</param>
        /// <param name="width">矩形宽度（像素）；小于等于 0 直接返回。</param>
        /// <param name="height">矩形高度（像素）；小于等于 0 直接返回。</param>
        /// <remarks>单位矩阵时按整数扫描线填充；非单位矩阵时把四个角点变换到设备空间后按多边形填充，
        /// 因此旋转 / 缩放 / 斜切后的矩形会被正确填充（含抗锯齿边缘）。</remarks>
        void FillRectangle(const Brush& brush, Int32 x, Int32 y, Int32 width, Int32 height) noexcept
        {
            if (width <= 0 || height <= 0)
            {
                return;
            }
            if (!transform.IsIdentity())
            {
                const Float32 left = static_cast<Float32>(x);
                const Float32 top = static_cast<Float32>(y);
                const Float32 right = static_cast<Float32>(x + width);
                const Float32 bottom = static_cast<Float32>(y + height);
                Point corners[4] = {
                    TransformToDevice(PointF(left, top)),
                    TransformToDevice(PointF(right, top)),
                    TransformToDevice(PointF(right, bottom)),
                    TransformToDevice(PointF(left, bottom)),
                };
                FillPolygonDevice(brush, corners, 4);
                return;
            }
            FillShapeWithBrush(x, y, x + width, y + height, brush,
                               [x, y, width, height](Float32 px, Float32 py)
                               {
                                   return px >= static_cast<Float32>(x) &&
                                          px < static_cast<Float32>(x + width) &&
                                          py >= static_cast<Float32>(y) &&
                                          py < static_cast<Float32>(y + height);
                               });
        }

        /// <summary>用画刷填充 Rectangle 描述的区域，等价于按分量调用整数坐标版本。</summary>
        /// <param name="brush">提供颜色的画刷，非拥有引用。</param>
        /// <param name="rectangle">要填充的矩形；宽或高非正时无效果。</param>
        void FillRectangle(const Brush& brush, const Rectangle& rectangle) noexcept
        {
            FillRectangle(brush, rectangle.X, rectangle.Y, rectangle.Width, rectangle.Height);
        }

        /// <summary>用纯色填充矩形的便捷重载，内部构造临时 SolidBrush 后委托画刷版本。</summary>
        /// <param name="color">纯色填充色，含 alpha 通道。</param>
        /// <param name="rectangle">要填充的矩形；宽或高非正时无效果。</param>
        void FillRectangle(Color color, const Rectangle& rectangle) noexcept
        {
            SolidBrush brush(color);
            FillRectangle(brush, rectangle);
        }

        /// <summary>用画笔描出矩形的四条边，最右列与最下行分别为 x+width-1 和 y+height-1；宽或高非正时不绘制。</summary>
        /// <param name="pen">提供颜色、线宽与线型的画笔，非拥有引用。</param>
        /// <param name="x">矩形左上角横坐标（用户空间像素）。</param>
        /// <param name="y">矩形左上角纵坐标。</param>
        /// <param name="width">矩形宽度（像素）；小于等于 0 直接返回。</param>
        /// <param name="height">矩形高度（像素）；小于等于 0 直接返回。</param>
        /// <remarks>单位矩阵时按"上、下、左、右"的顺序逐边调用线型化描边，因此虚线沿每条边独立切分；
        /// 非单位矩阵时把四个角点变换到设备空间后用 DrawPolygon 闭合描边，
        /// 因此边框会随旋转 / 缩放变形。</remarks>
        void DrawRectangle(const Pen& pen, Int32 x, Int32 y, Int32 width, Int32 height) noexcept
        {
            if (width <= 0 || height <= 0)
            {
                return;
            }
            if (!transform.IsIdentity())
            {
                const Float32 left = static_cast<Float32>(x);
                const Float32 top = static_cast<Float32>(y);
                const Float32 right = static_cast<Float32>(x + width);
                const Float32 bottom = static_cast<Float32>(y + height);
                Point corners[4] = {
                    TransformToDevice(PointF(left, top)),
                    TransformToDevice(PointF(right, top)),
                    TransformToDevice(PointF(right, bottom)),
                    TransformToDevice(PointF(left, bottom)),
                };
                DrawPolygonDevice(pen, corners, 4);
                return;
            }
            const Color color = pen.GetColor();
            DrawStyledLineDevice(x, y, x + width - 1, y, color, pen);
            DrawStyledLineDevice(x, y + height - 1, x + width - 1, y + height - 1, color, pen);
            DrawStyledLineDevice(x, y, x, y + height - 1, color, pen);
            DrawStyledLineDevice(x + width - 1, y, x + width - 1, y + height - 1, color, pen);
        }

        /// <summary>用画笔描出 Rectangle 的边框，等价于按分量调用整数坐标版本。</summary>
        /// <param name="pen">提供颜色与线宽的画笔，非拥有引用。</param>
        /// <param name="rectangle">要描边的矩形；宽或高非正时无效果。</param>
        void DrawRectangle(const Pen& pen, const Rectangle& rectangle) noexcept
        {
            DrawRectangle(pen, rectangle.X, rectangle.Y, rectangle.Width, rectangle.Height);
        }

        // --------------------------------------------------------------------
        // 椭圆
        // --------------------------------------------------------------------
        /// <summary>用画刷填充椭圆内部，以外接矩形为准；超出位图的像素由填充内核裁剪，宽或高非正时不绘制。</summary>
        /// <param name="brush">提供颜色的画刷，非拥有引用；渐变画刷按像素位置取色。</param>
        /// <param name="x">外接矩形左上角横坐标（用户空间像素）。</param>
        /// <param name="y">外接矩形左上角纵坐标。</param>
        /// <param name="width">外接矩形宽度（像素）；非正时不绘制。</param>
        /// <param name="height">外接矩形高度（像素）；非正时不绘制。</param>
        /// <remarks>单位矩阵时用解析式逐像素判定（椭圆精确）；非单位矩阵时按 64 段参数采样轮廓、
        /// 变换后作为多边形填充，因此旋转后的椭圆仍是椭圆（近似）。</remarks>
        void FillEllipse(const Brush& brush, Int32 x, Int32 y, Int32 width, Int32 height) noexcept
        {
            if (width <= 0 || height <= 0)
            {
                return;
            }
            if (!transform.IsIdentity())
            {
                PointF samples[EllipseSampleCount];
                SampleEllipse(x, y, width, height, samples);
                Point polygon[EllipseSampleCount];
                for (Int32 i = 0; i < EllipseSampleCount; ++i)
                {
                    polygon[i] = TransformToDevice(samples[i]);
                }
                FillPolygonDevice(brush, polygon, EllipseSampleCount);
                return;
            }
            const Float32 radiusX = static_cast<Float32>(width) / 2.0f;
            const Float32 radiusY = static_cast<Float32>(height) / 2.0f;
            const Float32 centerX = static_cast<Float32>(x) + radiusX;
            const Float32 centerY = static_cast<Float32>(y) + radiusY;
            FillShapeWithBrush(x, y, x + width, y + height, brush,
                               [radiusX, radiusY, centerX, centerY](Float32 px, Float32 py)
                               {
                                   const Float32 nx = (px - centerX) / radiusX;
                                   const Float32 ny = (py - centerY) / radiusY;
                                   return nx * nx + ny * ny <= 1.0f;
                               });
        }

        /// <summary>用画刷填充 Rectangle 外接框内的椭圆，等价于按分量调用整数坐标版本。</summary>
        /// <param name="brush">提供颜色的画刷，非拥有引用。</param>
        /// <param name="rectangle">椭圆的外接矩形；宽或高非正时无效果。</param>
        void FillEllipse(const Brush& brush, const Rectangle& rectangle) noexcept
        {
            FillEllipse(brush, rectangle.X, rectangle.Y, rectangle.Width, rectangle.Height);
        }

        /// <summary>逐行求椭圆左右端点并连接相邻行以描出轮廓；纯实线时始终为硬边，且只用画笔颜色、忽略其线宽。</summary>
        /// <param name="pen">提供颜色与线型的画笔，非拥有引用；纯实线 + 平端点时 Width 不参与计算。</param>
        /// <param name="x">外接矩形左上角横坐标（用户空间像素）。</param>
        /// <param name="y">外接矩形左上角纵坐标。</param>
        /// <param name="width">外接矩形宽度（像素）；非正时不绘制。</param>
        /// <param name="height">外接矩形高度（像素）；非正时不绘制。</param>
        /// <remarks>纯实线 + 平端点 + 单位矩阵时沿用逐行端点算法，结果与引入线型体系之前逐像素一致；
        /// 设置了虚线或非平端点（甚至单位矩阵）时改为 64 段参数采样后逐段描边，此时线宽与虚线都生效。
        /// 非单位矩阵时同样走采样描边，轮廓随变换正确变形。</remarks>
        void DrawEllipse(const Pen& pen, Int32 x, Int32 y, Int32 width, Int32 height) noexcept
        {
            if (width <= 0 || height <= 0)
            {
                return;
            }
            if (!transform.IsIdentity())
            {
                PointF samples[EllipseSampleCount];
                SampleEllipse(x, y, width, height, samples);
                Point polygon[EllipseSampleCount];
                for (Int32 i = 0; i < EllipseSampleCount; ++i)
                {
                    polygon[i] = TransformToDevice(samples[i]);
                }
                StrokePolylineDevice(pen, polygon, EllipseSampleCount, true, false);
                return;
            }
            if (NeedsStyledStroke(pen))
            {
                PointF samples[EllipseSampleCount];
                SampleEllipse(x, y, width, height, samples);
                Point polygon[EllipseSampleCount];
                for (Int32 i = 0; i < EllipseSampleCount; ++i)
                {
                    polygon[i] = Point(PixelRound(samples[i].X), PixelRound(samples[i].Y));
                }
                StrokePolylineDevice(pen, polygon, EllipseSampleCount, true, false);
                return;
            }
            const Color color = pen.GetColor();
            const Float32 radiusX = static_cast<Float32>(width) / 2.0f;
            const Float32 radiusY = static_cast<Float32>(height) / 2.0f;
            const Float32 centerX = static_cast<Float32>(x) + radiusX;

            // 逐行求左右端点，再把相邻行的端点连起来（任意长宽比都稳定）
            Int32 previousLeftX = -1;
            Int32 previousRightX = -1;
            for (Int32 row = 0; row < height; ++row)
            {
                const Float32 normalizedY = (static_cast<Float32>(row) + 0.5f - radiusY) / radiusY;
                const Float32 remaining = 1.0f - normalizedY * normalizedY;
                if (remaining < 0.0f)
                {
                    continue;
                }
                const Float32 span = radiusX * std::sqrt(remaining);
                const Int32 left = static_cast<Int32>(centerX - span);
                const Int32 right = static_cast<Int32>(centerX + span);
                BlendPixel(left, y + row, color);
                BlendPixel(right, y + row, color);
                if (previousLeftX >= 0)
                {
                    Int32 from = previousLeftX < left ? previousLeftX : left;
                    Int32 to = previousLeftX < left ? left : previousLeftX;
                    for (Int32 column = from; column <= to; ++column)
                    {
                        BlendPixel(column, y + row, color);
                    }
                    from = previousRightX < right ? previousRightX : right;
                    to = previousRightX < right ? right : previousRightX;
                    for (Int32 column = from; column <= to; ++column)
                    {
                        BlendPixel(column, y + row, color);
                    }
                }
                previousLeftX = left;
                previousRightX = right;
            }
        }

        /// <summary>用画笔描出 Rectangle 外接框内的椭圆，等价于按分量调用整数坐标版本。</summary>
        /// <param name="pen">提供颜色与线型的画笔，非拥有引用；纯实线时只用颜色，忽略线宽。</param>
        /// <param name="rectangle">椭圆的外接矩形；宽或高非正时无效果。</param>
        void DrawEllipse(const Pen& pen, const Rectangle& rectangle) noexcept
        {
            DrawEllipse(pen, rectangle.X, rectangle.Y, rectangle.Width, rectangle.Height);
        }

        // --------------------------------------------------------------------
        // 圆弧 / 扇形
        // --------------------------------------------------------------------
        /// <summary>对应 Graphics.DrawArc：角度按度，0 度指向 +X，顺时针为正（与 .NET 一致）</summary>
        /// <param name="pen">提供颜色与线宽的画笔，非拥有引用。</param>
        /// <param name="x">外接矩形左上角横坐标（用户空间像素）。</param>
        /// <param name="y">外接矩形左上角纵坐标。</param>
        /// <param name="width">外接矩形宽度（像素）；非正时不绘制。</param>
        /// <param name="height">外接矩形高度（像素）；非正时不绘制。</param>
        /// <param name="startAngle">起始角（度）；0 度指向 +X，顺时针为正。</param>
        /// <param name="sweepAngle">扫过角（度）；负值表示逆时针。</param>
        /// <remarks>纯实线 + 平端点 + 单位矩阵时按椭圆参数式逐段连成折线，结果与引入线型体系之前逐像素一致；
        /// 设置了虚线或非平端点时改为 64 段采样后逐段线型化描边（此时虚线沿弧长切分）。
        /// 非单位矩阵时同样按 64 段采样后逐点变换再描边，因此旋转后的圆弧跟随变换。</remarks>
        void DrawArc(const Pen& pen, Int32 x, Int32 y, Int32 width, Int32 height,
                     Float32 startAngle, Float32 sweepAngle) noexcept
        {
            if (width <= 0 || height <= 0)
            {
                return;
            }
            if (!transform.IsIdentity())
            {
                PointF samples[EllipseSampleCount + 1];
                SampleArc(x, y, width, height, startAngle, sweepAngle, samples);
                Point polyline[EllipseSampleCount + 1];
                for (Int32 i = 0; i <= EllipseSampleCount; ++i)
                {
                    polyline[i] = TransformToDevice(samples[i]);
                }
                StrokePolylineDevice(pen, polyline, EllipseSampleCount + 1, false, false);
                return;
            }
            if (NeedsStyledStroke(pen))
            {
                PointF samples[EllipseSampleCount + 1];
                SampleArc(x, y, width, height, startAngle, sweepAngle, samples);
                Point polyline[EllipseSampleCount + 1];
                for (Int32 i = 0; i <= EllipseSampleCount; ++i)
                {
                    polyline[i] = Point(PixelRound(samples[i].X), PixelRound(samples[i].Y));
                }
                StrokePolylineDevice(pen, polyline, EllipseSampleCount + 1, false, false);
                return;
            }
            const Color color = pen.GetColor();
            const Float32 radiusX = static_cast<Float32>(width) / 2.0f;
            const Float32 radiusY = static_cast<Float32>(height) / 2.0f;
            const Float32 centerX = static_cast<Float32>(x) + radiusX;
            const Float32 centerY = static_cast<Float32>(y) + radiusY;
            const Float32 pi = 3.14159265358979323846f;

            Int32 previousX = -1;
            Int32 previousY = -1;
            const Int32 steps = static_cast<Int32>((radiusX + radiusY) * 2.0f);
            const Int32 totalSteps = steps < 8 ? 8 : steps;
            for (Int32 i = 0; i <= totalSteps; ++i)
            {
                const Float32 angle = (startAngle + sweepAngle * static_cast<Float32>(i) /
                                                    static_cast<Float32>(totalSteps)) * pi / 180.0f;
                const Int32 px = static_cast<Int32>(centerX + radiusX * std::cos(angle));
                const Int32 py = static_cast<Int32>(centerY + radiusY * std::sin(angle));
                if (previousX >= 0)
                {
                    DrawLineInternal(previousX, previousY, px, py, color,
                                     static_cast<Int32>(pen.Width() + 0.5f) < 1
                                         ? 1
                                         : static_cast<Int32>(pen.Width() + 0.5f));
                }
                else
                {
                    BlendPixel(px, py, color);
                }
                previousX = px;
                previousY = py;
            }
        }

        /// <summary>按 Rectangle 外接框绘制椭圆弧，等价于按分量调用角度版本。</summary>
        /// <param name="pen">提供颜色与线宽的画笔，非拥有引用。</param>
        /// <param name="rectangle">椭圆的外接矩形；宽或高非正时不绘制。</param>
        /// <param name="startAngle">起始角（度）；0 度指向 +X，顺时针为正，可为负值或超过 360。</param>
        /// <param name="sweepAngle">扫过角（度）；负值表示逆时针。</param>
        void DrawArc(const Pen& pen, const Rectangle& rectangle, Float32 startAngle, Float32 sweepAngle) noexcept
        {
            DrawArc(pen, rectangle.X, rectangle.Y, rectangle.Width, rectangle.Height, startAngle, sweepAngle);
        }

        /// <summary>对应 Graphics.FillPie；角度约定同 DrawArc，扫角绝对值不小于 360 度时填满整个椭圆。</summary>
        /// <param name="brush">提供颜色的画刷；本实现只取 brush.GetColor()，渐变画刷不生效。</param>
        /// <param name="x">外接矩形左上角横坐标（用户空间像素）。</param>
        /// <param name="y">外接矩形左上角纵坐标。</param>
        /// <param name="width">外接矩形宽度（像素）；非正时不绘制。</param>
        /// <param name="height">外接矩形高度（像素）；非正时不绘制。</param>
        /// <param name="startAngle">起始角（度），0 度指向 +X，顺时针为正。</param>
        /// <param name="sweepAngle">扫过角（度），负值表示逆时针。</param>
        /// <remarks>单位矩阵时按解析式逐像素判定；非单位矩阵时把"圆心 + 64 段弧点"变换后作为多边形填充。</remarks>
        void FillPie(const Brush& brush, Int32 x, Int32 y, Int32 width, Int32 height,
                     Float32 startAngle, Float32 sweepAngle) noexcept
        {
            if (width <= 0 || height <= 0)
            {
                return;
            }
            if (!transform.IsIdentity())
            {
                PointF samples[EllipseSampleCount + 1];
                SampleArc(x, y, width, height, startAngle, sweepAngle, samples);
                Point polygon[EllipseSampleCount + 2];
                polygon[0] = TransformToDevice(
                    PointF(static_cast<Float32>(x) + static_cast<Float32>(width) / 2.0f,
                           static_cast<Float32>(y) + static_cast<Float32>(height) / 2.0f));
                for (Int32 i = 0; i <= EllipseSampleCount; ++i)
                {
                    polygon[i + 1] = TransformToDevice(samples[i]);
                }
                SolidBrush solid(brush.GetColor());
                FillPolygonDevice(solid, polygon, EllipseSampleCount + 2);
                return;
            }
            const Float32 pi = 3.14159265358979323846f;
            const Float32 radiusX = static_cast<Float32>(width) / 2.0f;
            const Float32 radiusY = static_cast<Float32>(height) / 2.0f;
            const Float32 centerX = static_cast<Float32>(x) + radiusX;
            const Float32 centerY = static_cast<Float32>(y) + radiusY;
            const Float32 start = startAngle * pi / 180.0f;
            const Float32 sweep = sweepAngle * pi / 180.0f;

            FillShape(x, y, x + width, y + height, brush.GetColor(),
                      [radiusX, radiusY, centerX, centerY, start, sweep](Float32 px, Float32 py)
                      {
                          const Float32 nx = (px - centerX) / radiusX;
                          const Float32 ny = (py - centerY) / radiusY;
                          if (nx * nx + ny * ny > 1.0f)
                          {
                              return false;
                          }
                          const Float32 twoPi = 6.28318530717958647692f;
                          if (std::fabs(sweep) >= twoPi)
                          {
                              return true;
                          }
                          Float32 relative = std::atan2(ny, nx) - start;
                          while (relative < 0.0f)
                          {
                              relative += twoPi;
                          }
                          while (relative >= twoPi)
                          {
                              relative -= twoPi;
                          }
                          const Float32 normalizedSweep = sweep >= 0.0f ? sweep : sweep + twoPi;
                          return relative <= normalizedSweep;
                      });
        }

        /// <summary>按 Rectangle 外接框填充扇形，角度约定同 DrawArc；扫角绝对值不小于 360 度时退化为整个椭圆。</summary>
        /// <param name="brush">提供颜色的画刷；本实现只取 brush.GetColor()，渐变画刷不生效。</param>
        /// <param name="rectangle">椭圆的外接矩形；宽或高非正时不绘制。</param>
        /// <param name="startAngle">起始角（度），0 度指向 +X，顺时针为正。</param>
        /// <param name="sweepAngle">扫过角（度），负值表示逆时针；绝对值不小于 360 时填满整个椭圆。</param>
        void FillPie(const Brush& brush, const Rectangle& rectangle, Float32 startAngle, Float32 sweepAngle) noexcept
        {
            FillPie(brush, rectangle.X, rectangle.Y, rectangle.Width, rectangle.Height, startAngle, sweepAngle);
        }

        // --------------------------------------------------------------------
        // 多边形
        // --------------------------------------------------------------------
        /// <summary>奇偶规则点在多边形内判定</summary>
        [[nodiscard]] static bool PointInPolygon(const Point* points, ASL::SizeType count,
                                                 Float32 x, Float32 y) noexcept
        {
            bool inside = false;
            for (ASL::SizeType i = 0, j = count - 1; i < count; j = i++)
            {
                const Float32 yi = static_cast<Float32>(points[i].Y);
                const Float32 yj = static_cast<Float32>(points[j].Y);
                if ((yi > y) != (yj > y))
                {
                    const Float32 xi = static_cast<Float32>(points[i].X);
                    const Float32 xj = static_cast<Float32>(points[j].X);
                    const Float32 crossing = xi + (y - yi) * (xj - xi) / (yj - yi);
                    if (x < crossing)
                    {
                        inside = !inside;
                    }
                }
            }
            return inside;
        }

        /// <summary>用画刷按奇偶规则填充多边形；指针为空或顶点少于 3 个时不绘制。</summary>
        /// <param name="brush">提供颜色的画刷，非拥有引用；按像素位置逐点采样。</param>
        /// <param name="points">顶点数组，至少含 count 个元素；可为 nullptr，此时直接返回。</param>
        /// <param name="count">顶点数；小于 3 时不绘制。</param>
        /// <remarks>非单位矩阵时先把每个顶点变换到设备空间，再按变换后的多边形填充，
        /// 因此缩放、旋转、斜切都正确作用在形状上（抗锯齿采样在设备像素上进行）。</remarks>
        void FillPolygon(const Brush& brush, const Point* points, ASL::SizeType count) noexcept
        {
            if (points == nullptr || count < 3)
            {
                return;
            }
            if (transform.IsIdentity())
            {
                FillPolygonDevice(brush, points, count);
                return;
            }
            Collections::List<Point> devicePoints;
            devicePoints.Reserve(count);
            for (ASL::SizeType i = 0; i < count; ++i)
            {
                devicePoints.PushBack(TransformToDevice(
                    PointF(static_cast<Float32>(points[i].X), static_cast<Float32>(points[i].Y))));
            }
            FillPolygonDevice(brush, devicePoints.Data(), devicePoints.Count());
        }

        /// <summary>依次连接相邻顶点并闭合回首点，描出多边形轮廓；指针为空或顶点少于 2 个时不绘制。</summary>
        /// <param name="pen">提供颜色、线宽与线型的画笔，非拥有引用。</param>
        /// <param name="points">顶点数组，至少含 count 个元素；可为 nullptr，此时直接返回。</param>
        /// <param name="count">顶点数；小于 2 时不绘制。</param>
        /// <remarks>非单位矩阵时先把顶点变换到设备空间，再逐段绘制变换后的折线并闭合。
        /// 每条边各自调用线型化描边，因此虚线沿每条边重新切分；拐角处按 LineJoin 补连接形状（线宽大于 1 时）。</remarks>
        void DrawPolygon(const Pen& pen, const Point* points, ASL::SizeType count) noexcept
        {
            if (points == nullptr || count < 2)
            {
                return;
            }
            if (transform.IsIdentity())
            {
                DrawPolygonDevice(pen, points, count);
                return;
            }
            Collections::List<Point> devicePoints;
            devicePoints.Reserve(count);
            for (ASL::SizeType i = 0; i < count; ++i)
            {
                devicePoints.PushBack(TransformToDevice(
                    PointF(static_cast<Float32>(points[i].X), static_cast<Float32>(points[i].Y))));
            }
            DrawPolygonDevice(pen, devicePoints.Data(), devicePoints.Count());
        }

        // --------------------------------------------------------------------
        // 贴图
        // --------------------------------------------------------------------
    private:
        /// <summary>把用户空间的目标矩形经当前变换映射成设备空间的整数像素矩形。</summary>
        /// <param name="destination">用户空间中的目标矩形，调用方已保证宽高为正。</param>
        /// <returns>设备空间矩形：单位矩阵时原样返回，否则取四角变换后的轴对齐包围盒并四舍五入到像素。</returns>
        /// <remarks>
        /// <para>包围盒四边一律取四个角<b>变换后</b>坐标的最小 / 最大值，因此纯平移只位移、缩放按比例
        /// 缩放尺寸，单位矩阵则原样返回（由上面的提前返回保证，逐像素行为不变）。</para>
        /// <para>矩阵含旋转或斜切时包围盒同样只是近似：位图在这些矩阵下不会被逐像素逆向变换，
        /// 而是在包围盒内按轴对齐方向重新采样。</para>
        /// </remarks>
        [[nodiscard]] Rectangle TransformDestinationRect(const Rectangle& destination) const noexcept
        {
            if (transform.IsIdentity())
            {
                return destination;
            }
            const Float32 left = static_cast<Float32>(destination.X);
            const Float32 top = static_cast<Float32>(destination.Y);
            const Float32 right = static_cast<Float32>(destination.X + destination.Width);
            const Float32 bottom = static_cast<Float32>(destination.Y + destination.Height);
            const PointF corners[4] = {
                PointF(left, top),
                PointF(right, top),
                PointF(right, bottom),
                PointF(left, bottom),
            };

            // 边界初值必须取变换后的角点；用用户坐标做初值会让包围盒混入未变换坐标，
            // 在平移 / 缩放时把目标区域错误地撑大。
            const PointF first = transform.TransformPoint(corners[0]);
            Float32 minX = first.X;
            Float32 minY = first.Y;
            Float32 maxX = first.X;
            Float32 maxY = first.Y;
            for (Int32 i = 1; i < 4; ++i)
            {
                const PointF device = transform.TransformPoint(corners[i]);
                if (device.X < minX) { minX = device.X; }
                if (device.X > maxX) { maxX = device.X; }
                if (device.Y < minY) { minY = device.Y; }
                if (device.Y > maxY) { maxY = device.Y; }
            }
            return Rectangle::FromLTRB(PixelRound(minX), PixelRound(minY), PixelRound(maxX), PixelRound(maxY));
        }

        /// <summary>双线性插值的单通道求值：按四个权重加权后夹紧到 0..255 并四舍五入。</summary>
        /// <param name="c00">左上样本的通道值。</param>
        /// <param name="c10">右上样本的通道值；越界时与左上相同。</param>
        /// <param name="c01">左下样本的通道值；越界时与左上相同。</param>
        /// <param name="c11">右下样本的通道值；越界时与左上相同。</param>
        /// <param name="w00">左上权重。</param>
        /// <param name="w10">右上权重。</param>
        /// <param name="w01">左下权重。</param>
        /// <param name="w11">右下权重。</param>
        /// <returns>加权结果；调用方保证四个权重之和为 1。</returns>
        /// <remarks>夹紧是防御性的：权重和为 1 时结果本应落在 0..255，浮点误差可能让它略超边界。
        /// 用 <c>!(value &gt; 0)</c> 而不是 <c>value &lt;= 0</c>，保证 NaN 也落到 0 而不是做未定义的字节转换。</remarks>
        [[nodiscard]] static UInt8 MixChannel(UInt8 c00, UInt8 c10, UInt8 c01, UInt8 c11,
                                              Float32 w00, Float32 w10, Float32 w01, Float32 w11) noexcept
        {
            const Float32 value = static_cast<Float32>(c00) * w00 + static_cast<Float32>(c10) * w10 +
                                  static_cast<Float32>(c01) * w01 + static_cast<Float32>(c11) * w11;
            if (!(value > 0.0f))
            {
                return 0;
            }
            if (value >= 255.0f)
            {
                return 255;
            }
            return static_cast<UInt8>(value + 0.5f);
        }

        /// <summary>把四个相邻 ARGB 像素按小数部分 (fx, fy) 做双线性插值。</summary>
        /// <param name="topLeft">左上像素的 0xAARRGGBB 值。</param>
        /// <param name="topRight">右上像素的 0xAARRGGBB 值。</param>
        /// <param name="bottomLeft">左下像素的 0xAARRGGBB 值。</param>
        /// <param name="bottomRight">右下像素的 0xAARRGGBB 值。</param>
        /// <param name="fx">水平方向的小数部分，范围 0..1。</param>
        /// <param name="fy">垂直方向的小数部分，范围 0..1。</param>
        /// <returns>插值后的颜色；alpha 与三个颜色通道各自独立插值，四个权重之和恒为 1。</returns>
        /// <remarks>按非预乘方式逐通道插值，因此半透明像素与不透明像素混合时颜色与 alpha 都是线性平均；
        /// 该颜色随后交给 BlendPixel 做 source-over 混合，本函数不写目标像素。</remarks>
        [[nodiscard]] static Color MixBilinear(UInt32 topLeft, UInt32 topRight,
                                               UInt32 bottomLeft, UInt32 bottomRight,
                                               Float32 fx, Float32 fy) noexcept
        {
            const Float32 w00 = (1.0f - fx) * (1.0f - fy);
            const Float32 w10 = fx * (1.0f - fy);
            const Float32 w01 = (1.0f - fx) * fy;
            const Float32 w11 = fx * fy;
            const Color c00 = Color::FromArgb(topLeft);
            const Color c10 = Color::FromArgb(topRight);
            const Color c01 = Color::FromArgb(bottomLeft);
            const Color c11 = Color::FromArgb(bottomRight);
            return Color(MixChannel(c00.A, c10.A, c01.A, c11.A, w00, w10, w01, w11),
                         MixChannel(c00.R, c10.R, c01.R, c11.R, w00, w10, w01, w11),
                         MixChannel(c00.G, c10.G, c01.G, c11.G, w00, w10, w01, w11),
                         MixChannel(c00.B, c10.B, c01.B, c11.B, w00, w10, w01, w11));
        }

        /// <summary>双线性采样内核：从一块像素缓冲里按逆映射逐像素取值，经 BlendPixel 写入目标矩形。</summary>
        /// <param name="pixels">像素缓冲首地址，布局为 bufferWidth 个元素一行、0xAARRGGBB。</param>
        /// <param name="bufferWidth">缓冲一行的元素个数；缓冲可能大于采样区域。</param>
        /// <param name="originX">采样区域左上角在缓冲中的横坐标（元素）。</param>
        /// <param name="originY">采样区域左上角在缓冲中的纵坐标（行）。</param>
        /// <param name="regionWidth">采样区域宽度（元素），必须为正。</param>
        /// <param name="regionHeight">采样区域高度（行），必须为正。</param>
        /// <param name="target">设备空间的目标矩形，必须宽高为正。</param>
        /// <param name="attributes">可选的 ImageAttributes；非空时每个采样色先经它的颜色矩阵变换再混合。</param>
        /// <returns>无返回值，结果直接写入目标位图。</returns>
        /// <remarks>逆映射公式为 <c>sx = column * regionWidth / target.Width</c>（y 方向同理），
        /// 小数部分用于加权，整数部分钳到采样区域内，越界一侧重复边界像素，因此四个权重之和恒为 1。
        /// 每个样本最后经 <c>BlendPixel(x, y, color, 1.0f)</c> 写入，裁剪与 source-over 混合都由既有路径负责。</remarks>
        void DrawImageBilinear(const UInt32* pixels, Int32 bufferWidth, Int32 originX, Int32 originY,
                               Int32 regionWidth, Int32 regionHeight, const Rectangle& target,
                               const ImageAttributes* attributes) noexcept
        {
            if (pixels == nullptr || bufferWidth <= 0 || regionWidth <= 0 || regionHeight <= 0 ||
                target.Width <= 0 || target.Height <= 0)
            {
                return;
            }
            const Float32 stepX = static_cast<Float32>(regionWidth) / static_cast<Float32>(target.Width);
            const Float32 stepY = static_cast<Float32>(regionHeight) / static_cast<Float32>(target.Height);
            const Int32 maxX = regionWidth - 1;
            const Int32 maxY = regionHeight - 1;

            for (Int32 row = 0; row < target.Height; ++row)
            {
                const Float32 sy = static_cast<Float32>(row) * stepY;
                Int32 y0 = static_cast<Int32>(std::floor(sy));
                Float32 fy = sy - static_cast<Float32>(y0);
                if (y0 < 0)
                {
                    y0 = 0;
                    fy = 0.0f;
                }
                else if (y0 > maxY)
                {
                    y0 = maxY;
                    fy = 0.0f;
                }
                const Int32 y1 = (y0 < maxY) ? y0 + 1 : maxY;

                const ASL::SizeType line0 = static_cast<ASL::SizeType>(originY + y0) *
                                            static_cast<ASL::SizeType>(bufferWidth);
                const ASL::SizeType line1 = static_cast<ASL::SizeType>(originY + y1) *
                                            static_cast<ASL::SizeType>(bufferWidth);

                for (Int32 column = 0; column < target.Width; ++column)
                {
                    const Float32 sx = static_cast<Float32>(column) * stepX;
                    Int32 x0 = static_cast<Int32>(std::floor(sx));
                    Float32 fx = sx - static_cast<Float32>(x0);
                    if (x0 < 0)
                    {
                        x0 = 0;
                        fx = 0.0f;
                    }
                    else if (x0 > maxX)
                    {
                        x0 = maxX;
                        fx = 0.0f;
                    }
                    const Int32 x1 = (x0 < maxX) ? x0 + 1 : maxX;

                    const ASL::SizeType index0 = line0 + static_cast<ASL::SizeType>(originX + x0);
                    const ASL::SizeType index1 = line0 + static_cast<ASL::SizeType>(originX + x1);
                    const ASL::SizeType index2 = line1 + static_cast<ASL::SizeType>(originX + x0);
                    const ASL::SizeType index3 = line1 + static_cast<ASL::SizeType>(originX + x1);

                    Color color = MixBilinear(pixels[index0], pixels[index1],
                                              pixels[index2], pixels[index3], fx, fy);
                    if (attributes != nullptr)
                    {
                        color = attributes->Apply(color);
                    }
                    BlendPixel(target.X + column, target.Y + row, color, 1.0f);
                }
            }
        }

        /// <summary>把源矩形按指定模式重采样到目标矩形；所有 DrawImage 重载最终都汇聚到这里。</summary>
        /// <param name="source">源位图，非拥有引用，仅读取。</param>
        /// <param name="sourceRectangle">要取的源区域（像素），与源图求交后使用；无交集时不绘制。</param>
        /// <param name="destination">用户空间的目标矩形，宽或高非正时不绘制。</param>
        /// <param name="mode">重采样方式。</param>
        /// <param name="attributes">可选的 ImageAttributes，非空时每个采样色先变换再混合。</param>
        /// <returns>无返回值，结果经 BlendPixel 写入目标位图。</returns>
        /// <remarks>
        /// <para><b>变换</b>：先对 destination 四角施加当前变换并取包围盒（取法见 TransformDestinationRect），
        /// 再在包围盒内按用户空间的源矩形 / 目标矩形做逆映射采样。矩阵含旋转或斜切时包围盒只是近似，
        /// 像素不会随图像一起旋转。</para>
        /// <para><b>源矩形越界</b>：源矩形先与源图求交，完全在外则直接返回；部分在外时按同一缩放比收缩目标矩形，
        /// 让可见部分留在原来的位置，而不是把越界部分拉伸进可见区域。</para>
        /// <para><b>最近邻的取整</b>：用 <c>column * 源宽 / 目标宽</c> 的整数除法求源坐标，
        /// 它等价于 <c>floor((x - destination.X) * 源宽 / 目标宽 + 源矩形.X)</c>，但不受浮点舍入影响，
        /// 因此 1:1 绘制与旧的 DrawImage(source, x, y) 逐像素一致。</para>
        /// <para><b>HighQualityBilinear</b>：仅当两个方向的缩放比都小于 0.5 时先把源区域按 2x2 盒式平均
        /// 降采样到临时缓冲（尺寸为 <c>(源宽 + 1) / 2</c> 与 <c>(源高 + 1) / 2</c>）再走双线性；其余比例直接走双线性。</para>
        /// <para><b>异常</b>：本函数与所有重载都是 noexcept。临时缓冲用 <c>new[]</c> 分配，若分配失败，
        /// <c>std::bad_alloc</c> 会因 noexcept 而触发 std::terminate —— 这与本库其余绘制接口"绘制中不抛异常、
        /// 也不留半成品状态"的既有约定一致；调用方若担心内存不足，应在绘制前自行确认尺寸。</para>
        /// </remarks>
        void DrawImageCore(const Bitmap& source, const Rectangle& sourceRectangle,
                           const Rectangle& destination, InterpolationMode mode,
                           const ImageAttributes* attributes) noexcept
        {
            if (source.IsEmpty() || destination.Width <= 0 || destination.Height <= 0 ||
                sourceRectangle.Width <= 0 || sourceRectangle.Height <= 0)
            {
                return;
            }

            // 源矩形与源图求交。用 Int64 计算右/下边界，避免极端坐标相加溢出。
            const Int64 sourceLeft = sourceRectangle.X;
            const Int64 sourceTop = sourceRectangle.Y;
            const Int64 sourceRight = sourceLeft + sourceRectangle.Width;
            const Int64 sourceBottom = sourceTop + sourceRectangle.Height;
            const Int64 clipLeft = sourceLeft < 0 ? 0 : sourceLeft;
            const Int64 clipTop = sourceTop < 0 ? 0 : sourceTop;
            const Int64 clipRight = sourceRight > source.Width() ? source.Width() : sourceRight;
            const Int64 clipBottom = sourceBottom > source.Height() ? source.Height() : sourceBottom;
            if (clipLeft >= clipRight || clipTop >= clipBottom)
            {
                return;
            }

            Rectangle effectiveSource(static_cast<Int32>(clipLeft), static_cast<Int32>(clipTop),
                                      static_cast<Int32>(clipRight - clipLeft),
                                      static_cast<Int32>(clipBottom - clipTop));
            Rectangle effectiveDestination = destination;
            if (clipLeft != sourceLeft || clipTop != sourceTop ||
                clipRight != sourceRight || clipBottom != sourceBottom)
            {
                // 按缩放比把目标矩形收到可见部分上，保证裁剪后图像不会整体位移或拉伸。
                const Float32 scaleX = static_cast<Float32>(destination.Width) /
                                       static_cast<Float32>(sourceRectangle.Width);
                const Float32 scaleY = static_cast<Float32>(destination.Height) /
                                       static_cast<Float32>(sourceRectangle.Height);
                const Int32 left = destination.X +
                                   PixelRound(static_cast<Float32>(clipLeft - sourceLeft) * scaleX);
                const Int32 top = destination.Y +
                                  PixelRound(static_cast<Float32>(clipTop - sourceTop) * scaleY);
                const Int32 right = destination.X +
                                    PixelRound(static_cast<Float32>(clipRight - sourceLeft) * scaleX);
                const Int32 bottom = destination.Y +
                                     PixelRound(static_cast<Float32>(clipBottom - sourceTop) * scaleY);
                effectiveDestination = Rectangle(left, top, right - left, bottom - top);
                if (effectiveDestination.Width <= 0 || effectiveDestination.Height <= 0)
                {
                    return;
                }
            }

            const Rectangle target = TransformDestinationRect(effectiveDestination);
            if (target.Width <= 0 || target.Height <= 0)
            {
                return;
            }

            if (mode == InterpolationMode::Bilinear)
            {
                DrawImageBilinear(source.Scan0(), source.Width(), effectiveSource.X, effectiveSource.Y,
                                  effectiveSource.Width, effectiveSource.Height, target, attributes);
                return;
            }

            if (mode == InterpolationMode::HighQualityBilinear)
            {
                // 每个源像素落到不足半个目标像素时，2x2 盒式平均能先消掉大部分高频，
                // 剩下的双线性插值才不至于把细节折回成摩尔纹。
                const bool prescale = static_cast<Int64>(target.Width) * 2 < effectiveSource.Width &&
                                      static_cast<Int64>(target.Height) * 2 < effectiveSource.Height;
                if (!prescale)
                {
                    DrawImageBilinear(source.Scan0(), source.Width(), effectiveSource.X, effectiveSource.Y,
                                      effectiveSource.Width, effectiveSource.Height, target, attributes);
                    return;
                }

                const Int32 reducedWidth = (effectiveSource.Width + 1) / 2;
                const Int32 reducedHeight = (effectiveSource.Height + 1) / 2;
                const ASL::SizeType reducedCount = static_cast<ASL::SizeType>(reducedWidth) *
                                                   static_cast<ASL::SizeType>(reducedHeight);
                // 分配失败会抛 bad_alloc；本函数是 noexcept，按 remarks 的约定触发 terminate。
                UInt32* reduced = new UInt32[reducedCount];
                for (Int32 row = 0; row < reducedHeight; ++row)
                {
                    for (Int32 column = 0; column < reducedWidth; ++column)
                    {
                        UInt32 sumA = 0;
                        UInt32 sumR = 0;
                        UInt32 sumG = 0;
                        UInt32 sumB = 0;
                        UInt32 samples = 0;
                        for (Int32 dy = 0; dy < 2; ++dy)
                        {
                            const Int32 sourceY = row * 2 + dy;
                            if (sourceY >= effectiveSource.Height)
                            {
                                break;
                            }
                            for (Int32 dx = 0; dx < 2; ++dx)
                            {
                                const Int32 sourceX = column * 2 + dx;
                                if (sourceX >= effectiveSource.Width)
                                {
                                    continue;
                                }
                                const Color sample = source.GetPixel(effectiveSource.X + sourceX,
                                                                     effectiveSource.Y + sourceY);
                                sumA += sample.A;
                                sumR += sample.R;
                                sumG += sample.G;
                                sumB += sample.B;
                                ++samples;
                            }
                        }
                        // samples 恒大于 0：降采样尺寸由 (尺寸 + 1) / 2 向上取整得到，每块至少含一个像素。
                        const UInt32 half = samples / 2;
                        reduced[static_cast<ASL::SizeType>(row) * static_cast<ASL::SizeType>(reducedWidth) +
                                static_cast<ASL::SizeType>(column)] =
                            Color(static_cast<UInt8>((sumA + half) / samples),
                                  static_cast<UInt8>((sumR + half) / samples),
                                  static_cast<UInt8>((sumG + half) / samples),
                                  static_cast<UInt8>((sumB + half) / samples)).ToArgb();
                    }
                }
                DrawImageBilinear(reduced, reducedWidth, 0, 0, reducedWidth, reducedHeight, target, attributes);
                delete[] reduced;
                return;
            }

            // 最近邻：整数除法即 floor(sx)，且与旧实现的取整完全一致。
            for (Int32 row = 0; row < target.Height; ++row)
            {
                const Int32 sourceRow = effectiveSource.Y + static_cast<Int32>(
                    static_cast<Int64>(row) * effectiveSource.Height / target.Height);
                for (Int32 column = 0; column < target.Width; ++column)
                {
                    const Int32 sourceColumn = effectiveSource.X + static_cast<Int32>(
                        static_cast<Int64>(column) * effectiveSource.Width / target.Width);
                    Color color = source.GetPixel(sourceColumn, sourceRow);
                    if (attributes != nullptr)
                    {
                        color = attributes->Apply(color);
                    }
                    BlendPixel(target.X + column, target.Y + row, color, 1.0f);
                }
            }
        }

    public:
        /// <summary>把源位图逐像素混合到目标位图的 (x, y) 处；源像素经 source-over 混合，越界部分被裁剪。</summary>
        /// <param name="source">源位图，非拥有引用；不随 Graphics 销毁，绘制期间必须有效。</param>
        /// <param name="x">目标区域左上角的横坐标（用户空间像素），可为负值使左侧被裁剪。</param>
        /// <param name="y">目标区域左上角的纵坐标（用户空间像素），可为负值使上方被裁剪。</param>
        /// <remarks>单位矩阵时按 1:1 逐像素混合，结果与直接读源位图完全一致（内部等价于把整幅源图绘制到
        /// 同尺寸目标矩形的最近邻路径，每个目标像素只对应一个源像素）。非单位矩阵时按目标像素最近邻采样：
        /// 轴对齐的平移与缩放在变换后四角的包围盒内铺图（平移只位移、缩放按比例改变尺寸）；矩阵含旋转或斜切时
        /// 退化为同一包围盒内的轴对齐绘制，这是<b>近似</b>——像素不会随图像一起旋转。</remarks>
        void DrawImage(const Bitmap& source, Int32 x, Int32 y) noexcept
        {
            DrawImage(source, Rectangle(x, y, source.Width(), source.Height()));
        }

        /// <summary>把整幅源位图缩放绘制到目标矩形（最近邻，保持旧行为）。</summary>
        /// <param name="source">源位图，非拥有引用，仅读取；为空时不绘制。</param>
        /// <param name="destination">用户空间的目标矩形；宽或高非正时不绘制。</param>
        /// <remarks>等价于 <c>DrawImage(source, 整幅源图, destination, InterpolationMode::NearestNeighbor)</c>：
        /// 目标像素按逆映射取最近的源像素，因此放大呈块状、缩小会跳过部分源像素。变换处理与注释见四参数重载。</remarks>
        void DrawImage(const Bitmap& source, const Rectangle& destination) noexcept
        {
            DrawImage(source, Rectangle(0, 0, source.Width(), source.Height()), destination,
                      InterpolationMode::NearestNeighbor);
        }

        /// <summary>把整幅源位图按指定重采样方式缩放绘制到目标矩形。</summary>
        /// <param name="source">源位图，非拥有引用，仅读取；为空时不绘制。</param>
        /// <param name="destination">用户空间的目标矩形；宽或高非正时不绘制。</param>
        /// <param name="mode">重采样方式；NearestNeighbor 保持块状硬边，Bilinear 放大平滑，
        /// HighQualityBilinear 在大幅缩小时先做一次 2x2 盒式降采样。</param>
        /// <remarks>变换处理与越界防御同四参数重载；矩阵含旋转或斜切时仍是包围盒近似。</remarks>
        void DrawImage(const Bitmap& source, const Rectangle& destination, InterpolationMode mode) noexcept
        {
            DrawImage(source, Rectangle(0, 0, source.Width(), source.Height()), destination, mode);
        }

        /// <summary>取源位图的一块区域（可裁剪）缩放绘制到目标矩形。</summary>
        /// <param name="source">源位图，非拥有引用，仅读取；为空时不绘制。</param>
        /// <param name="sourceRectangle">要取的源区域（源图像素坐标）；宽或高非正时不绘制，
        /// 越界部分先与源图求交，完全无交集时不绘制。</param>
        /// <param name="destination">用户空间的目标矩形；宽或高非正时不绘制。</param>
        /// <param name="mode">重采样方式，默认最近邻。</param>
        /// <remarks>
        /// <para>逆映射在源图像素空间进行：<c>sx = (x - destination.X) * 源宽 / 目标宽 + sourceRectangle.X</c>，
        /// 也就是说 sourceRectangle 的整体内容被拉伸（或压缩）到 destination 的整个范围内。</para>
        /// <para><b>变换</b>：destination 的四角先经当前变换映射成设备空间包围盒（取法见 TransformDestinationRect），
        /// 再在包围盒内做上述逆映射。含旋转或斜切时只是包围盒近似，像素不会随图像一起旋转。</para>
        /// <para>所有写入都经过 BlendPixel，因此 SetClip 设置的裁剪区自动生效，半透明像素按 source-over 混合。</para>
        /// </remarks>
        void DrawImage(const Bitmap& source, const Rectangle& sourceRectangle, const Rectangle& destination,
                       InterpolationMode mode = InterpolationMode::NearestNeighbor) noexcept
        {
            DrawImageCore(source, sourceRectangle, destination, mode, nullptr);
        }

        /// <summary>先按 ImageAttributes 的颜色矩阵变换每个采样色，再把整幅源位图缩放绘制到目标矩形。</summary>
        /// <param name="source">源位图，非拥有引用，仅读取；为空时不绘制。</param>
        /// <param name="destination">用户空间的目标矩形；宽或高非正时不绘制。</param>
        /// <param name="attributes">颜色调整属性（反色 / 灰度 / 亮度 / 对比度 / 饱和度 / 着色或自定义矩阵）；
        /// 未设置矩阵时 Apply 原样返回，绘制结果与不带该参数的版本相同。</param>
        /// <param name="mode">重采样方式，默认 Bilinear：颜色变换后通常追求平滑过渡。</param>
        /// <remarks>
        /// <para>先采样、后变换颜色：插值发生在<b>原始</b>像素之间，因此反色叠加在插值结果上，
        /// 不会因为先反色再插值而在边缘出现不同的过渡色（线性矩阵下两者数学等价，但顺序固定便于预期）。</para>
        /// <para>变换、裁剪与越界处理同其余重载；矩阵含旋转或斜切时仍是包围盒近似。</para>
        /// </remarks>
        void DrawImage(const Bitmap& source, const Rectangle& destination, const ImageAttributes& attributes,
                       InterpolationMode mode = InterpolationMode::Bilinear) noexcept
        {
            DrawImageCore(source, Rectangle(0, 0, source.Width(), source.Height()), destination, mode, &attributes);
        }

        // --------------------------------------------------------------------
        // 文字
        // --------------------------------------------------------------------
        // ---- 路径绘制 ------------------------------------------------------
        /// <summary>填充路径：跨全部图元按 FillMode 统一判定（Alternate 奇偶、Winding 非零环绕）。</summary>
        /// <param name="path">要填充的路径；先展平为若干图形，少于 3 个顶点的图形被忽略。</param>
        /// <param name="brush">提供颜色的画刷，非拥有引用；填充时每个像素取画刷采样色。</param>
        /// <remarks>同一路径内的多个图元一起参与判定，因此嵌套轮廓能正确形成洞，语义与
        /// <c>GraphicsPath::IsVisible</c> / <c>Region</c> 一致。非单位矩阵时先展平、逐点变换，
        /// 再用保留原始 FillMode 的临时路径交给同一套填充逻辑，不保留逐图元分支。</remarks>
        void FillPath(const Drawing2D::GraphicsPath& path, const Brush& brush) noexcept
        {
            if (transform.IsIdentity())
            {
                FillPathDevice(path, brush);
                return;
            }
            FillPathTransformed(path, brush);
        }

        /// <summary>
        /// 描边路径
        /// 用区域作为填充形状（对应 Graphics.FillRegion）
        /// </summary>
        /// <param name="region">提供可见性判定的区域；按外接矩形逐像素测试 IsVisible。</param>
        /// <param name="brush">提供颜色的画刷，非拥有引用。</param>
        void FillRegion(const Drawing2D::Region& region, const Brush& brush) noexcept
        {
            const Rectangle bounds = region.GetBounds();
            if (bounds.Width <= 0 || bounds.Height <= 0)
            {
                return;
            }
            FillShapeWithBrush(bounds.X, bounds.Y, bounds.X + bounds.Width,
                               bounds.Y + bounds.Height, brush,
                               [&region](Float32 px, Float32 py)
                               { return region.IsVisible(px, py); });
        }

        /// <summary>用纯色填充区域的便捷重载，内部构造临时 SolidBrush 后委托画刷版本。</summary>
        /// <param name="region">要填充的区域；外接矩形宽或高非正时无效果。</param>
        /// <param name="color">纯色填充色，含 alpha 通道。</param>
        void FillRegion(const Drawing2D::Region& region, Color color) noexcept
        {
            SolidBrush solid(color);
            FillRegion(region, solid);
        }

        /// <summary>把路径展平后逐段描边；每个图形内相邻点相连，不同图形之间不连线。</summary>
        /// <param name="path">要描边的路径，先展平再绘制。</param>
        /// <param name="pen">提供颜色、线宽与线型的画笔，非拥有引用。</param>
        /// <remarks>非单位矩阵时先展平、逐点变换，再用临时路径描边，因此路径会随变换变形。
        /// 每段都走线型化描边，所以虚线、端点与拐角连接样式对路径同样生效；
        /// 展平后的贝塞尔细分点也参与斜接计算，斜接比接近 1 时补角三角形很短，不会产生尖刺。</remarks>
        void DrawPath(const Drawing2D::GraphicsPath& path, const Pen& pen) noexcept
        {
            if (transform.IsIdentity())
            {
                DrawPathDevice(path, pen);
                return;
            }
            DrawPathTransformed(path, pen);
        }

        /// <summary>用纯色填充路径的便捷重载，内部构造临时 SolidBrush 后委托画刷版本。</summary>
        /// <param name="path">要填充的路径。</param>
        /// <param name="color">纯色填充色，含 alpha 通道。</param>
        void FillPath(const Drawing2D::GraphicsPath& path, Color color) noexcept
        {
            SolidBrush solid(color);
            FillPath(path, solid);
        }

        /// <summary>TrueType 字体的度量（宽度按字形 advance 累加）</summary>
        /// <param name="text">要度量的文本；按 Unicode 码点累加字形 advance，换行不特殊处理。</param>
        /// <param name="font">TrueType 字体；度量值来自字体自身的 advance width 与行高。</param>
        /// <returns>宽为所有字形 advance 之和，高为字体行高；不含字距调整，也不做换行拆分。</returns>
        [[nodiscard]] SizeF MeasureString(const String& text, const TrueTypeFont& font) const
        {
            return SizeF(font.MeasureWidth(text), font.LineHeight());
        }

        /// <summary>对应 Graphics.MeasureString（按"单元格 × 字符数"估算）</summary>
        /// <param name="text">要度量的文本；换行符 '\n' 会重置当前行并增加行数。</param>
        /// <param name="font">内置点阵字体；缩放因子与行高取自 font。</param>
        /// <returns>宽为最长行的像素宽度（单元格宽 × 字符数），高为行数 × 行高；仅供布局估算，不是精确字形度量。</returns>
        [[nodiscard]] SizeF MeasureString(const String& text, const Font& font) const noexcept
        {
            const Int32 scale = font.ScaleFactor();
            const Int32 cellWidth = BuiltinFont::CellWidth * scale;
            const Int32 cellHeight = font.LineHeight();

            Int32 longest = 0;
            Int32 current = 0;
            Int32 lines = 1;
            for (ASL::SizeType i = 0; i < text.Length(); ++i)
            {
                const char character = text[i];
                if (character == '\n')
                {
                    if (current > longest)
                    {
                        longest = current;
                    }
                    current = 0;
                    ++lines;
                    continue;
                }
                current += cellWidth;
            }
            if (current > longest)
            {
                longest = current;
            }
            return SizeF(static_cast<Float32>(longest), static_cast<Float32>(cellHeight * lines));
        }

        /// <summary>函数 <c>DrawString</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="font">输入参数 <c>font</c>。</param>
        /// <param name="brush">输入参数 <c>brush</c>。</param>
        /// <param name="x">输入参数 <c>x</c>。</param>
        /// <param name="y">输入参数 <c>y</c>。</param>
        /// <returns>操作结果。</returns>
        void DrawString(const String& text, const Font& font, const Brush& brush,
                        Float32 x, Float32 y) noexcept
        {
            DrawString(text, font, brush.GetColor(), x, y);
        }

        /// <summary>函数 <c>DrawString</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="font">输入参数 <c>font</c>。</param>
        /// <param name="brush">输入参数 <c>brush</c>。</param>
        /// <param name="x">输入参数 <c>x</c>。</param>
        /// <param name="y">输入参数 <c>y</c>。</param>
        /// <returns>操作结果。</returns>
        void DrawString(const String& text, const Font& font, const Brush& brush,
                        Int32 x, Int32 y) noexcept
        {
            DrawString(text, font, brush.GetColor(), static_cast<Float32>(x), static_cast<Float32>(y));
        }

        /// <summary>TrueType 字体绘制：（x, y）是基线起点，支持换行与抗锯齿</summary>
        /// <param name="font">TrueType 字体；无效字体不绘制任何内容。</param>
        /// <param name="text">要绘制的文本，支持换行；按字形 advance 推进。</param>
        /// <param name="color">文字颜色，含 alpha 通道；按字形覆盖率混合。</param>
        /// <param name="x">基线起点的横坐标（用户空间像素）。</param>
        /// <param name="y">基线起点的纵坐标（用户空间像素）。</param>
        /// <remarks>非单位矩阵时只把基线起点变换到设备空间，字形本身仍按轴对齐位图绘制——
        /// 因此平移与整体缩放（通过变换起点位置体现）有效，但文字不会随矩阵旋转或斜切。</remarks>
        void DrawString(const TrueTypeFont& font, const String& text, Color color, Float32 x,
                        Float32 y)
        {
            if (!font.IsValid())
            {
                return;
            }
            Float32 startX = x;
            Float32 startY = y;
            if (!transform.IsIdentity())
            {
                const PointF device = transform.TransformPoint(PointF(x, y));
                startX = device.X;
                startY = device.Y;
            }
            Float32 penX = startX;
            const Float32 lineStart = startX;
            for (ASL::SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '\n')
                {
                    penX = lineStart;
                    startY += font.LineHeight();
                    continue;
                }
                const UInt32 codePoint = TrueTypeFont::DecodeCodePoint(text, i);
                const UInt32 glyphIndex = font.GlyphIndex(codePoint);
                const TrueTypeFont::GlyphBitmap bitmap = font.Rasterize(glyphIndex);
                const Int32 originX = static_cast<Int32>(std::floor(penX + 0.5f));
                const Int32 originY = static_cast<Int32>(std::floor(startY + 0.5f));
                for (Int32 gy = 0; gy < bitmap.Height; ++gy)
                {
                    for (Int32 gx = 0; gx < bitmap.Width; ++gx)
                    {
                        const Byte alpha =
                            bitmap.Coverage[static_cast<ASL::SizeType>(gy) *
                                                static_cast<ASL::SizeType>(bitmap.Width) +
                                            static_cast<ASL::SizeType>(gx)];
                        if (alpha == 0)
                        {
                            continue;
                        }
                        BlendPixel(originX + bitmap.OffsetX + gx, originY + bitmap.OffsetY + gy,
                                   color, static_cast<Float32>(alpha) / 255.0f);
                    }
                }
                penX += bitmap.Advance;
            }
        }

        /// <summary>TrueType 绘制的整数坐标重载，等价于把 x、y 转为浮点后调用浮点版本。</summary>
        /// <param name="font">TrueType 字体；无效字体不绘制任何内容。</param>
        /// <param name="text">要绘制的文本，支持换行；按字形 advance 推进。</param>
        /// <param name="color">文字颜色，含 alpha 通道；按字形覆盖率混合。</param>
        /// <param name="x">基线起点的横坐标（像素）。</param>
        /// <param name="y">基线起点的纵坐标（像素）。</param>
        void DrawString(const TrueTypeFont& font, const String& text, Color color, Int32 x, Int32 y)
        {
            DrawString(font, text, color, static_cast<Float32>(x), static_cast<Float32>(y));
        }

        /// <summary>对应 Graphics.DrawString：内置 5×7 点阵字体，支持缩放 / 加粗 / 倾斜 / 下划线</summary>
        /// <param name="text">要绘制的文本，支持换行；按单元格宽度推进。</param>
        /// <param name="font">内置点阵字体，提供缩放、加粗、倾斜与下划线样式。</param>
        /// <param name="color">文字颜色，含 alpha 通道。</param>
        /// <param name="x">文本起点的横坐标（用户空间像素）。</param>
        /// <param name="y">文本起点的纵坐标（用户空间像素），对应首行字形顶部。</param>
        /// <remarks>非单位矩阵时只变换文本起点，字形保持轴对齐——文字不会随矩阵旋转或斜切；
        /// 单位矩阵下行为与未引入变换时逐像素一致。</remarks>
        void DrawString(const String& text, const Font& font, Color color,
                        Float32 x, Float32 y) noexcept
        {
            Float32 startX = x;
            Float32 startY = y;
            if (!transform.IsIdentity())
            {
                const PointF device = transform.TransformPoint(PointF(x, y));
                startX = device.X;
                startY = device.Y;
            }
            const Int32 scale = font.ScaleFactor();
            const Int32 cellWidth = BuiltinFont::CellWidth * scale;
            const Int32 lineHeight = font.LineHeight();

            Int32 penX = static_cast<Int32>(startX < 0 ? startX - 0.5f : startX + 0.5f);
            Int32 penY = static_cast<Int32>(startY < 0 ? startY - 0.5f : startY + 0.5f);
            const Int32 lineStartX = penX;

            for (ASL::SizeType i = 0; i < text.Length(); ++i)
            {
                const char character = text[i];
                if (character == '\n')
                {
                    penX = lineStartX;
                    penY += lineHeight;
                    continue;
                }

                for (Int32 row = 0; row < BuiltinFont::GlyphHeight; ++row)
                {
                    const UInt8 mask = BuiltinFont::Row(character, row);
                    if (mask == 0)
                    {
                        continue;
                    }
                    // 倾斜：越靠上越往右偏（模拟斜体）
                    const Int32 rowOffsetX = font.IsItalic()
                                                 ? (BuiltinFont::GlyphHeight - 1 - row) * 2 / 3
                                                 : 0;
                    for (Int32 column = 0; column < BuiltinFont::GlyphWidth; ++column)
                    {
                        if ((mask & (1u << (BuiltinFont::GlyphWidth - 1 - column))) == 0)
                        {
                            continue;
                        }
                        const Int32 baseX = penX + column * scale + rowOffsetX;
                        const Int32 baseY = penY + row * scale;
                        for (Int32 dy = 0; dy < scale; ++dy)
                        {
                            for (Int32 dx = 0; dx < scale; ++dx)
                            {
                                BlendPixel(baseX + dx, baseY + dy, color);
                            }
                        }
                        if (font.IsBold())
                        {
                            // 加粗：右侧再补一列
                            for (Int32 dy = 0; dy < scale; ++dy)
                            {
                                BlendPixel(baseX + scale, baseY + dy, color);
                            }
                        }
                    }
                }

                if (font.IsUnderline() || font.IsStrikeout())
                {
                    const Int32 width = BuiltinFont::GlyphWidth * scale;
                    const Int32 underlineY = penY + (BuiltinFont::GlyphHeight + 1) * scale;
                    const Int32 strikeY = penY + (BuiltinFont::GlyphHeight / 2) * scale;
                    for (Int32 column = 0; column < width; ++column)
                    {
                        if (font.IsUnderline())
                        {
                            BlendPixel(penX + column, underlineY, color);
                        }
                        if (font.IsStrikeout())
                        {
                            BlendPixel(penX + column, strikeY, color);
                        }
                    }
                }

                penX += cellWidth;
            }
        }
    };
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
