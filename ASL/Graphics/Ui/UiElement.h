#pragma once

// ============================================================================
//  ASL/Graphics/Ui/UiElement.h
//  GPU 加速的保留式 UI 核心：元素树、布局、绘制上下文、字形图集、主题
//
//  与 WPF 的对应关系
//  --------------------------------------------------------------------------
//    UiElement          ≈ UIElement（布局属性 + Measure/Arrange 两趟 + 命中测试）
//    UiDrawContext      ≈ DrawingContext（本层收集顶点，由 UiRenderer 一次提交）
//    UiTheme            ≈ 资源字典里的画刷/圆角/字号
//    DependencyProperty ≈ 本层的属性 setter（改动即失效重排/重绘，见下）
//  差异（有意的简化）
//  --------------------------------------------------------------------------
//    * 没有依赖属性系统：属性就是普通字段 + setter，setter 内调用
//      InvalidateMeasure/InvalidateVisual。省掉整个属性元数据机械，
//      代价是不能写 XAML 绑定表达式（脚本层用函数式 API 代替）。
//    * 没有变换/动画/模板：布局直接在**绝对坐标**里算，渲染无需矩阵栈。
//    * 事件是普通回调（Event<>），不做隧道/冒泡双路由；命中测试由宿主驱动。
//
//  为什么布局用绝对坐标
//  --------------------------------------------------------------------------
//  UI 元素数量在千级以内，绝对坐标让 Render 与 HitTest 都是零变换的线性操作，
//  也避免"局部坐标 + 累积变换矩阵"带来的浮点漂移。代价是无法嵌套缩放/旋转——
//  本层的定位是工具面板与调试 HUD，不需要那个能力。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "../GraphicsTypes.h"
#include "UiFontData.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace ASL::Graphics::Ui
{
    // ========================================================================
    //  基础值类型
    // ========================================================================

    /// <summary>二维尺寸。</summary>
    struct SizeF
    {
        /// <summary>字段 <c>Width</c>：保存所属类型的状态。</summary>
        Float32 Width = 0.0f;
        /// <summary>字段 <c>Height</c>：保存所属类型的状态。</summary>
        Float32 Height = 0.0f;

        /// <summary>构造 <c>SizeF</c>：按参数初始化实例。</summary>
        constexpr SizeF() noexcept = default;
        /// <summary>构造 <c>SizeF</c>：按参数初始化实例。</summary>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        constexpr SizeF(Float32 width, Float32 height) noexcept
            : Width(width)
            , Height(height)
        {}
    };

    /// <summary>四边厚度（外边距 / 内边距 / 边框宽度）。</summary>
    struct Thickness
    {
        /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
        Float32 Left = 0.0f;
        /// <summary>字段 <c>Top</c>：保存所属类型的状态。</summary>
        Float32 Top = 0.0f;
        /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
        Float32 Right = 0.0f;
        /// <summary>字段 <c>Bottom</c>：保存所属类型的状态。</summary>
        Float32 Bottom = 0.0f;

        /// <summary>构造 <c>Thickness</c>：按参数初始化实例。</summary>
        constexpr Thickness() noexcept = default;
        /// <summary>构造 <c>Thickness</c>：按参数初始化实例。</summary>
        /// <param name="uniform">输入参数 <c>uniform</c>。</param>
        constexpr explicit Thickness(Float32 uniform) noexcept
            : Left(uniform), Top(uniform), Right(uniform), Bottom(uniform)
        {}
        /// <summary>构造 <c>Thickness</c>：按参数初始化实例。</summary>
        /// <param name="horizontal">输入参数 <c>horizontal</c>。</param>
        /// <param name="vertical">输入参数 <c>vertical</c>。</param>
        constexpr Thickness(Float32 horizontal, Float32 vertical) noexcept
            : Left(horizontal), Top(vertical), Right(horizontal), Bottom(vertical)
        {}
        /// <summary>构造 <c>Thickness</c>：按参数初始化实例。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="top">输入参数 <c>top</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <param name="bottom">输入参数 <c>bottom</c>。</param>
        constexpr Thickness(Float32 left, Float32 top, Float32 right, Float32 bottom) noexcept
            : Left(left), Top(top), Right(right), Bottom(bottom)
        {}

        /// <summary>水平总量。</summary>
        /// <returns>左右之和。</returns>
        [[nodiscard]] constexpr Float32 Horizontal() const noexcept { return Left + Right; }
        /// <summary>垂直总量。</summary>
        /// <returns>上下之和。</returns>
        [[nodiscard]] constexpr Float32 Vertical() const noexcept { return Top + Bottom; }
    };

    /// <summary>水平对齐。</summary>
    enum class HorizontalAlignment : UInt8
    {
        /// <summary>枚举值 <c>Left</c>。</summary>
        Left = 0,
        /// <summary>枚举值 <c>Center</c>。</summary>
        Center,
        /// <summary>枚举值 <c>Right</c>。</summary>
        Right,
        /// <summary>枚举值 <c>Stretch</c>。</summary>
        Stretch,
    };

    /// <summary>垂直对齐。</summary>
    enum class VerticalAlignment : UInt8
    {
        /// <summary>枚举值 <c>Top</c>。</summary>
        Top = 0,
        /// <summary>枚举值 <c>Center</c>。</summary>
        Center,
        /// <summary>枚举值 <c>Bottom</c>。</summary>
        Bottom,
        /// <summary>枚举值 <c>Stretch</c>。</summary>
        Stretch,
    };

    /// <summary>可见性。</summary>
    enum class Visibility : UInt8
    {
        /// <summary>参与布局并绘制。</summary>
        Visible = 0,
        /// <summary>参与布局但不绘制、不响应输入。</summary>
        Hidden,
        /// <summary>不参与布局（宽高视为 0）。</summary>
        Collapsed,
    };

    /// <summary>文本对齐（水平）。</summary>
    enum class TextAlignment : UInt8
    {
        /// <summary>枚举值 <c>Left</c>。</summary>
        Left = 0,
        /// <summary>枚举值 <c>Center</c>。</summary>
        Center,
        /// <summary>枚举值 <c>Right</c>。</summary>
        Right,
    };

    /// <summary>方向。</summary>
    enum class Orientation : UInt8
    {
        /// <summary>枚举值 <c>Horizontal</c>。</summary>
        Horizontal = 0,
        /// <summary>枚举值 <c>Vertical</c>。</summary>
        Vertical,
    };

    // ========================================================================
    //  事件
    // ========================================================================

    /// <summary>
    /// 轻量多播事件。与 <c>ASL::Core::Delegate</c> 的分工：
    /// Delegate 用于库与宿主之间的强类型回调契约（可取返回值、可判空）；
    /// 这里只是 UI 元素自己的通知列表，语义就是"订阅 + 触发"，不需要返回值和反射。
    /// </summary>
    /// <typeparam name="Args">参数类型。</typeparam>
    template <typename... Args>
    class Event
    {
    public:
        /// <summary>处理函数类型。</summary>
        using Handler = std::function<void(Args...)>;

        /// <summary>订阅。</summary>
        /// <param name="handler">处理函数。</param>
        void Add(Handler handler)
        {
            if (handler) { handlers.push_back(std::move(handler)); }
        }

        /// <summary>订阅（运算符形式，便于 <c>button.Click += ...</c>）。</summary>
        /// <param name="handler">处理函数。</param>
        void operator+=(Handler handler) { Add(std::move(handler)); }

        /// <summary>触发。</summary>
        /// <param name="args">参数。</param>
        void Raise(Args... args) const
        {
            // 复制一份再遍历：处理函数里可能会订阅/退订，直接遍历会被改坏。
            const auto snapshot = handlers;
            for (const auto& handler : snapshot)
            {
                if (handler) { handler(args...); }
            }
        }

        /// <summary>是否有订阅者。</summary>
        /// <returns>有返回 true。</returns>
        [[nodiscard]] bool HasHandlers() const noexcept { return !handlers.empty(); }

        /// <summary>清空订阅。</summary>
        void Clear() { handlers.clear(); }

    private:
        std::vector<Handler> handlers;
    };

    // ========================================================================
    //  主题
    // ========================================================================

    /// <summary>默认主题（深色，接近 Fluent / WPF 的深色资源字典）。</summary>
    struct UiTheme
    {
        /// <summary>窗口背景。</summary>
        Color WindowBackground = Color::FromArgb(0xFF1E1E22);
        /// <summary>面板背景。</summary>
        Color PanelBackground = Color::FromArgb(0xFF26262C);
        /// <summary>控件背景。</summary>
        Color ControlBackground = Color::FromArgb(0xFF32323A);
        /// <summary>控件悬停背景。</summary>
        Color ControlHover = Color::FromArgb(0xFF3E3E48);
        /// <summary>控件按下背景。</summary>
        Color ControlPressed = Color::FromArgb(0xFF4A4A56);
        /// <summary>控件禁用背景。</summary>
        Color ControlDisabled = Color::FromArgb(0xFF2A2A30);
        /// <summary>主色（强调/选中）。</summary>
        Color Accent = Color::FromArgb(0xFF4C8DFF);
        /// <summary>主色（悬停）。</summary>
        Color AccentHover = Color::FromArgb(0xFF6BA1FF);
        /// <summary>正文颜色。</summary>
        Color Foreground = Color::FromArgb(0xFFE8E8EE);
        /// <summary>次要文本。</summary>
        Color ForegroundMuted = Color::FromArgb(0xFF9A9AA6);
        /// <summary>边框颜色。</summary>
        Color Border = Color::FromArgb(0xFF3C3C46);
        /// <summary>焦点边框颜色。</summary>
        Color FocusBorder = Color::FromArgb(0xFF4C8DFF);
        /// <summary>控件圆角半径（像素）。</summary>
        Float32 CornerRadius = 4.0f;
        /// <summary>面板圆角半径。</summary>
        Float32 PanelCornerRadius = 6.0f;
        /// <summary>默认字号（点阵缩放倍数，1 = 5x7 原始大小）。</summary>
        Int32 FontScale = 2;
        /// <summary>控件内边距。</summary>
        Thickness ControlPadding{10.0f, 6.0f, 10.0f, 6.0f};
        /// <summary>控件最小高度。</summary>
        Float32 ControlHeight = 28.0f;
        /// <summary>默认字体颜色使用 Foreground。</summary>
        Color Caret = Color::FromArgb(0xFFE8E8EE);
        /// <summary>选中高亮。</summary>
        Color Selection = Color::FromArgb(0x804C8DFF);
    };

    // ========================================================================
    //  字体（点阵 + 图集）
    // ========================================================================

    /// <summary>内嵌点阵字体的度量与字形图集。</summary>
    /// <remarks>
    /// 图集布局：16 列 × 6 行，每格 8×8 像素，总尺寸 128×48。
    /// 字形画在格内 (1,1) 起的 5×7 区域，四周留 1 像素透明边，
    /// 这样线性过滤时不会把相邻字形渗进来。
    /// 最后一个格子的右下角有一个 4×4 纯白块，供"纯色矩形"复用同一张纹理。
    /// </remarks>
    class UiFont
    {
    public:
        /// <summary>图集列数。</summary>
        static constexpr int AtlasColumns = 16;
        /// <summary>图集行数。</summary>
        static constexpr int AtlasRows = 6;
        /// <summary>格尺寸。</summary>
        static constexpr int CellSize = 8;
        /// <summary>图集宽。</summary>
        static constexpr int AtlasWidth = AtlasColumns * CellSize;    // 128
        /// <summary>图集高。</summary>
        static constexpr int AtlasHeight = AtlasRows * CellSize;     // 48

        /// <summary>字形宽度。</summary>
        static constexpr int GlyphWidth = Detail::FontGlyphWidth;
        /// <summary>字形高度。</summary>
        static constexpr int GlyphHeight = Detail::FontGlyphHeight;
        /// <summary>字符步进。</summary>
        static constexpr int Advance = Detail::FontAdvance;
        /// <summary>行高。</summary>
        static constexpr int LineHeight = Detail::FontLineHeight;

        /// <summary>测量单行文本宽度。</summary>
        /// <param name="text">UTF-8 文本（只处理 ASCII 可见字符）。</param>
        /// <param name="scale">缩放倍数（≥1）。</param>
        /// <returns>像素宽度。</returns>
        [[nodiscard]] static Float32 MeasureWidth(const StringView& text, Int32 scale = 1) noexcept
        {
            const Int32 safeScale = scale < 1 ? 1 : scale;
            if (text.IsEmpty()) { return 0.0f; }
            const Float32 units = static_cast<Float32>(text.Length() * static_cast<SizeType>(Advance)) -
                                  static_cast<Float32>(safeScale);
            return units * static_cast<Float32>(safeScale);
        }

        /// <summary>测量行高。</summary>
        /// <param name="scale">缩放倍数。</param>
        /// <returns>像素高度。</returns>
        [[nodiscard]] static Float32 MeasureHeight(Int32 scale = 1) noexcept
        {
            const Int32 safeScale = scale < 1 ? 1 : scale;
            return static_cast<Float32>(GlyphHeight * safeScale);
        }

        /// <summary>取字形的 UV 范围（左上/右下）。</summary>
        /// <param name="character">字符。</param>
        /// <param name="u0">输出：左 UV。</param>
        /// <param name="v0">输出：上 UV。</param>
        /// <param name="u1">输出：右 UV。</param>
        /// <param name="v1">输出：下 UV。</param>
        static void GlyphUv(char character, Float32& u0, Float32& v0, Float32& u1, Float32& v1) noexcept
        {
            int index = static_cast<int>(static_cast<unsigned char>(character)) -
                        static_cast<int>(Detail::FontFirstChar);
            if (index < 0 || index >= 95)
            {
                // 非 ASCII 一律画成 '?'，保证宽度可预测、不会出现豆腐块。
                index = static_cast<int>('?') - static_cast<int>(Detail::FontFirstChar);
            }
            const int column = index % AtlasColumns;
            const int row = index / AtlasColumns;
            // 字形在格内偏移 1 像素
            const Float32 left = static_cast<Float32>(column * CellSize + 1);
            const Float32 top = static_cast<Float32>(row * CellSize + 1);
            u0 = left / static_cast<Float32>(AtlasWidth);
            v0 = top / static_cast<Float32>(AtlasHeight);
            u1 = (left + static_cast<Float32>(GlyphWidth)) / static_cast<Float32>(AtlasWidth);
            v1 = (top + static_cast<Float32>(GlyphHeight)) / static_cast<Float32>(AtlasHeight);
        }

        /// <summary>纯白块中心的 UV（供实心矩形采样）。</summary>
        /// <param name="u">输出：U。</param>
        /// <param name="v">输出：V。</param>
        static void WhiteUv(Float32& u, Float32& v) noexcept
        {
            // 最后一个格子 (15,5) 的右下 4x4 区域涂白
            u = (15.0f * CellSize + 6.5f) / static_cast<Float32>(AtlasWidth);
            v = (5.0f * CellSize + 6.5f) / static_cast<Float32>(AtlasHeight);
        }

        /// <summary>生成 RGBA8 图集像素（白色前景 + alpha 覆盖）。</summary>
        /// <returns>AtlasWidth*AtlasHeight*4 字节。</returns>
        [[nodiscard]] static std::vector<UInt8> BuildAtlas()
        {
            std::vector<UInt8> pixels(static_cast<SizeType>(AtlasWidth) * AtlasHeight * 4u, 0);
            const auto setPixel = [&pixels](int x, int y, UInt8 alpha)
            {
                if (x < 0 || y < 0 || x >= AtlasWidth || y >= AtlasHeight) { return; }
                const SizeType index = (static_cast<SizeType>(y) * AtlasWidth + x) * 4u;
                pixels[index + 0] = 255;
                pixels[index + 1] = 255;
                pixels[index + 2] = 255;
                pixels[index + 3] = alpha;
            };

            for (int glyph = 0; glyph < 95; ++glyph)
            {
                const int column = glyph % AtlasColumns;
                const int row = glyph / AtlasColumns;
                const int originX = column * CellSize + 1;
                const int originY = row * CellSize + 1;
                for (int line = 0; line < GlyphHeight; ++line)
                {
                    const UInt8 bits = Detail::FontTable[glyph][line];
                    for (int column2 = 0; column2 < GlyphWidth; ++column2)
                    {
                        // bit4 是最左像素
                        if ((bits & (1u << (GlyphWidth - 1 - column2))) != 0)
                        {
                            setPixel(originX + column2, originY + line, 255);
                        }
                    }
                }
            }

            // 纯白块：最后一个格子的右下 4x4
            for (int y = 0; y < 4; ++y)
            {
                for (int x = 0; x < 4; ++x)
                {
                    setPixel((AtlasColumns - 1) * CellSize + 4 + x, (AtlasRows - 1) * CellSize + 4 + y, 255);
                }
            }
            return pixels;
        }
    };

    // ========================================================================
    //  绘制上下文
    // ========================================================================

    /// <summary>
    /// UI 顶点。与 UiRenderer 的输入布局严格对应（56 字节）。
    /// </summary>
    struct UiVertex
    {
        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Float32 X = 0.0f;
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Float32 Y = 0.0f;
        /// <summary>字段 <c>U</c>：保存所属类型的状态。</summary>
        Float32 U = 0.0f;
        /// <summary>字段 <c>V</c>：保存所属类型的状态。</summary>
        Float32 V = 0.0f;
        /// <summary>字段 <c>R</c>：保存所属类型的状态。</summary>
        Float32 R = 1.0f;
        /// <summary>字段 <c>G</c>：保存所属类型的状态。</summary>
        Float32 G = 1.0f;
        /// <summary>字段 <c>B</c>：保存所属类型的状态。</summary>
        Float32 B = 1.0f;
        /// <summary>字段 <c>A</c>：保存所属类型的状态。</summary>
        Float32 A = 1.0f;
        /// <summary>相对元素中心的局部坐标（半径场计算用）。</summary>
        Float32 LocalX = 0.0f;
        /// <summary>字段 <c>LocalY</c>：保存所属类型的状态。</summary>
        Float32 LocalY = 0.0f;
        /// <summary>半宽/半高。</summary>
        Float32 HalfWidth = 0.0f;
        /// <summary>字段 <c>HalfHeight</c>：保存所属类型的状态。</summary>
        Float32 HalfHeight = 0.0f;
        /// <summary>圆角半径。</summary>
        Float32 Radius = 0.0f;
        /// <summary>0 = 纹理字形；1 = 圆角矩形 SDF。</summary>
        Float32 Mode = 0.0f;
    };

    /// <summary>一次绘制批次（同一裁剪矩形内的一段顶点）。</summary>
    struct UiDrawCommand
    {
        /// <summary>字段 <c>Clip</c>：保存所属类型的状态。</summary>
        RectI Clip;
        /// <summary>字段 <c>First</c>：保存所属类型的状态。</summary>
        UInt32 First = 0;
        /// <summary>字段 <c>Count</c>：保存所属类型的状态。</summary>
        UInt32 Count = 0;
        /// <summary>
        /// 本批次采样的纹理（<c>ITexture*</c>，不持有引用）。
        /// </summary>
        /// <remarks>
        /// 为空表示用字形图集（默认）。纹理与裁剪一样是批次切分条件：
        /// 同一批次内只能绑定一张纹理，所以换图必须断批。
        /// </remarks>
        const void* Texture = nullptr;
    };

    /// <summary>
    /// 绘制上下文：把元素树展开成顶点序列。
    /// 裁剪变化会切断批次，因为每个批次只能有一个 scissor。
    /// </summary>
    class UiDrawContext
    {
    public:
        /// <summary>用目标尺寸构造（提供默认裁剪）。</summary>
        /// <param name="width">目标宽。</param>
        /// <param name="height">目标高。</param>
        /// <param name="theme">主题（决定字形图集与默认色）。</param>
        UiDrawContext(Float32 width, Float32 height, const UiTheme& theme)
            : theme(theme)
            , currentClip(0.0f, 0.0f, width, height)
        {}

        /// <summary>当前主题。</summary>
        /// <returns>主题。</returns>
        [[nodiscard]] const UiTheme& Theme() const noexcept { return theme; }

        /// <summary>压入裁剪矩形（与当前取交集）。</summary>
        /// <param name="rect">新裁剪矩形。</param>
        void PushClip(const RectF& rect)
        {
            clipStack.push_back(currentClip);
            currentClip = currentClip.Intersect(rect);
            // 裁剪变化 ⇒ 必须换批次
            BreakBatch();
        }

        /// <summary>弹出裁剪矩形。</summary>
        void PopClip()
        {
            if (clipStack.empty()) { return; }
            currentClip = clipStack.back();
            clipStack.pop_back();
            BreakBatch();
        }

        /// <summary>当前裁剪矩形。</summary>
        /// <returns>矩形。</returns>
        [[nodiscard]] const RectF& Clip() const noexcept { return currentClip; }

        /// <summary>填充圆角矩形（圆角由像素着色器用 SDF 计算，带 1 像素抗锯齿）。</summary>
        /// <param name="rect">目标矩形。</param>
        /// <param name="color">颜色。</param>
        /// <param name="radius">圆角半径（0 = 直角）。</param>
        void FillRoundedRect(const RectF& rect, const Color& color, Float32 radius = 0.0f)
        {
            if (color.A <= 0.0f || rect.Width <= 0.0f || rect.Height <= 0.0f) { return; }
            const RectF clipped = rect.Intersect(currentClip);
            if (clipped.IsEmpty()) { return; }

            const Float32 halfWidth = rect.Width * 0.5f;
            const Float32 halfHeight = rect.Height * 0.5f;
            const Float32 centerX = rect.X + halfWidth;
            const Float32 centerY = rect.Y + halfHeight;
            const Float32 safeRadius = radius <= 0.0f
                                           ? 0.0f
                                           : std::min(radius, std::min(halfWidth, halfHeight));

            Float32 u = 0.0f;
            Float32 v = 0.0f;
            UiFont::WhiteUv(u, v);

            const Float32 left = rect.X;
            const Float32 top = rect.Y;
            const Float32 right = rect.Right();
            const Float32 bottom = rect.Bottom();

            const auto emit = [&](Float32 x, Float32 y)
            {
                UiVertex vertex;
                vertex.X = x;
                vertex.Y = y;
                vertex.U = u;
                vertex.V = v;
                vertex.R = color.R;
                vertex.G = color.G;
                vertex.B = color.B;
                vertex.A = color.A;
                vertex.LocalX = x - centerX;
                vertex.LocalY = y - centerY;
                vertex.HalfWidth = halfWidth;
                vertex.HalfHeight = halfHeight;
                vertex.Radius = safeRadius;
                vertex.Mode = 1.0f;
                vertices.push_back(vertex);
            };

            const UInt32 base = static_cast<UInt32>(vertices.size());
            emit(left, top);
            emit(right, top);
            emit(right, bottom);
            emit(left, bottom);
            // 两个三角形（顺时针）
            indices.push_back(base + 0);
            indices.push_back(base + 1);
            indices.push_back(base + 2);
            indices.push_back(base + 0);
            indices.push_back(base + 2);
            indices.push_back(base + 3);

            commandVertexCount += 4;
            commandIndexCount += 6;
        }

        /// <summary>填充直角矩形。</summary>
        /// <param name="rect">矩形。</param>
        /// <param name="color">颜色。</param>
        void FillRect(const RectF& rect, const Color& color)
        {
            FillRoundedRect(rect, color, 0.0f);
        }

        /// <summary>绘制一个任意四边形（采样当前纹理的指定 UV 区间）。</summary>
        /// <remarks>
        /// 供 GUI 兼容层使用：旋转线段、椭圆扇形、外部字体字形都需要自定义
        /// 顶点位置和 UV，而现成的 DrawImage 只能画轴对齐的整张纹理。
        /// 四个点按左上 / 右上 / 右下 / 左下顺序给出（可以旋转）。
        /// </remarks>
        /// <param name="x">四点的 X 坐标（4 个）。</param>
        /// <param name="y">四点的 Y 坐标（4 个）。</param>
        /// <param name="u">四点的 U 坐标（4 个）。</param>
        /// <param name="v">四点的 V 坐标（4 个）。</param>
        /// <param name="color">顶点色。</param>
        void DrawQuad(const Float32* x, const Float32* y,
                      const Float32* u, const Float32* v, const Color& color)
        {
            if (color.A <= 0.0f) { return; }
            const auto emit = [&](int i)
            {
                UiVertex vertex;
                vertex.X = x[i];
                vertex.Y = y[i];
                vertex.U = u[i];
                vertex.V = v[i];
                vertex.R = color.R;
                vertex.G = color.G;
                vertex.B = color.B;
                vertex.A = color.A;
                vertex.LocalX = 0.0f;
                vertex.LocalY = 0.0f;
                vertex.HalfWidth = 0.0f;
                vertex.HalfHeight = 0.0f;
                vertex.Radius = 0.0f;
                vertex.Mode = 0.0f;   // 采样图集（或当前 SetTexture 指定的纹理）
                vertices.push_back(vertex);
            };
            const UInt32 base = static_cast<UInt32>(vertices.size());
            for (int i = 0; i < 4; ++i) { emit(i); }
            indices.push_back(base + 0);
            indices.push_back(base + 1);
            indices.push_back(base + 2);
            indices.push_back(base + 0);
            indices.push_back(base + 2);
            indices.push_back(base + 3);
            commandVertexCount += 4;
            commandIndexCount += 6;
        }

        /// <summary>切换当前批次采样的纹理（空表示回到字形图集）。</summary>
        /// <remarks>
        /// 纹理是批次切分条件之一：与当前不同就立即断批，保证每个批次内部
        /// 只依赖一张纹理。多次绘制同一张图时只有第一次会断批。
        /// </remarks>
        /// <param name="texture">ITexture 指针（不增引用）；nullptr 回到图集。</param>
        void SetTexture(const void* texture) noexcept
        {
            if (currentTexture == texture) { return; }
            BreakBatch();
            currentTexture = texture;
        }

        /// <summary>绘制一张纹理（图片）。</summary>
        /// <param name="rect">目标矩形（铺满，不保持宽高比）。</param>
        /// <param name="texture">纹理（ITexture 指针，不增引用）。</param>
        /// <param name="tint">着色（与纹理颜色相乘；白色表示原样）。</param>
        void DrawImage(const RectF& rect, const void* texture, const Color& tint = Colors::White)
        {
            if (texture == nullptr || rect.Width <= 0.0f || rect.Height <= 0.0f) { return; }
            if (tint.A <= 0.0f) { return; }
            if (rect.Intersect(currentClip).IsEmpty()) { return; }

            SetTexture(texture);

            const Float32 left = rect.X;
            const Float32 top = rect.Y;
            const Float32 right = rect.Right();
            const Float32 bottom = rect.Bottom();

            const auto emit = [&](Float32 x, Float32 y, Float32 u, Float32 v)
            {
                UiVertex vertex;
                vertex.X = x;
                vertex.Y = y;
                vertex.U = u;
                vertex.V = v;
                vertex.R = tint.R;
                vertex.G = tint.G;
                vertex.B = tint.B;
                vertex.A = tint.A;
                // Mode 0 = 走"采样纹理并乘以顶点色"的分支（与字形同一路），
                // 因此图片与文本共用一条管线，不需要第二个着色器。
                vertex.Mode = 0.0f;
                vertices.push_back(vertex);
            };

            const UInt32 base = static_cast<UInt32>(vertices.size());
            emit(left, top, 0.0f, 0.0f);
            emit(right, top, 1.0f, 0.0f);
            emit(right, bottom, 1.0f, 1.0f);
            emit(left, bottom, 0.0f, 1.0f);
            indices.push_back(base + 0);
            indices.push_back(base + 1);
            indices.push_back(base + 2);
            indices.push_back(base + 0);
            indices.push_back(base + 2);
            indices.push_back(base + 3);

            commandVertexCount += 4;
            commandIndexCount += 6;

            // 下一批默认回到图集，避免图片纹理"泄漏"到后续文本。
            SetTexture(nullptr);
        }

        /// <summary>
        /// 绘制文本（左上角对齐）。位置会吸附到整数像素，保证点阵字形清晰。
        /// </summary>
        /// <param name="text">文本。</param>
        /// <param name="x">左上角 X。</param>
        /// <param name="y">左上角 Y。</param>
        /// <param name="scale">缩放倍数。</param>
        /// <param name="color">颜色。</param>
        void DrawText(const StringView& text, Float32 x, Float32 y, Int32 scale, const Color& color)
        {
            if (text.IsEmpty() || color.A <= 0.0f) { return; }
            const Int32 safeScale = scale < 1 ? 1 : scale;
            const Float32 glyphWidth = static_cast<Float32>(UiFont::GlyphWidth * safeScale);
            const Float32 glyphHeight = static_cast<Float32>(UiFont::GlyphHeight * safeScale);

            Float32 penX = std::round(x);
            const Float32 penY = std::round(y);
            const char* raw = text.Data();
            const SizeType length = text.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                const char character = raw[i];
                if (character == '\n')
                {
                    penX = std::round(x);
                    continue;
                }
                if (character != ' ')
                {
                    Float32 u0 = 0.0f;
                    Float32 v0 = 0.0f;
                    Float32 u1 = 0.0f;
                    Float32 v1 = 0.0f;
                    UiFont::GlyphUv(character, u0, v0, u1, v1);

                    const Float32 left = penX;
                    const Float32 top = penY;
                    const Float32 right = penX + glyphWidth;
                    const Float32 bottom = penY + glyphHeight;

                    const auto emit = [&](Float32 px, Float32 py, Float32 u, Float32 v)
                    {
                        UiVertex vertex;
                        vertex.X = px;
                        vertex.Y = py;
                        vertex.U = u;
                        vertex.V = v;
                        vertex.R = color.R;
                        vertex.G = color.G;
                        vertex.B = color.B;
                        vertex.A = color.A;
                        vertex.LocalX = 0.0f;
                        vertex.LocalY = 0.0f;
                        vertex.HalfWidth = glyphWidth * 0.5f;
                        vertex.HalfHeight = glyphHeight * 0.5f;
                        vertex.Radius = 0.0f;
                        vertex.Mode = 0.0f;
                        vertices.push_back(vertex);
                    };

                    const UInt32 base = static_cast<UInt32>(vertices.size());
                    emit(left, top, u0, v0);
                    emit(right, top, u1, v0);
                    emit(right, bottom, u1, v1);
                    emit(left, bottom, u0, v1);
                    indices.push_back(base + 0);
                    indices.push_back(base + 1);
                    indices.push_back(base + 2);
                    indices.push_back(base + 0);
                    indices.push_back(base + 2);
                    indices.push_back(base + 3);
                    commandVertexCount += 4;
                    commandIndexCount += 6;
                }
                penX += static_cast<Float32>(UiFont::Advance * safeScale);
            }
        }

        /// <summary>绘制文本（垂直/水平居中的便捷重载）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="rect">可用矩形。</param>
        /// <param name="scale">缩放倍数。</param>
        /// <param name="color">颜色。</param>
        /// <param name="alignment">水平对齐。</param>
        void DrawTextInRect(const StringView& text, const RectF& rect, Int32 scale,
                            const Color& color, TextAlignment alignment = TextAlignment::Left)
        {
            const Float32 width = UiFont::MeasureWidth(text, scale);
            const Float32 height = UiFont::MeasureHeight(scale);
            Float32 x = rect.X;
            if (alignment == TextAlignment::Center) { x = rect.X + (rect.Width - width) * 0.5f; }
            else if (alignment == TextAlignment::Right) { x = rect.Right() - width; }
            const Float32 y = rect.Y + (rect.Height - height) * 0.5f;
            DrawText(text, x, y, scale, color);
        }

        /// <summary>顶点缓冲。</summary>
        /// <returns>顶点。</returns>
        [[nodiscard]] const std::vector<UiVertex>& Vertices() const noexcept { return vertices; }

        /// <summary>索引缓冲。</summary>
        /// <returns>索引。</returns>
        [[nodiscard]] const std::vector<UInt32>& Indices() const noexcept { return indices; }

        /// <summary>绘制批次。</summary>
        /// <returns>批次。</returns>
        [[nodiscard]] const std::vector<UiDrawCommand>& Commands() const noexcept { return commands; }

        /// <summary>是否没有任何内容。</summary>
        /// <returns>空返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return vertices.empty(); }

        /// <summary>结束录制（把最后一个批次收口）。</summary>
        void Finish()
        {
            FlushBatch();
        }

    private:
        /// <summary>把当前累积的顶点收成一个批次。</summary>
        void FlushBatch()
        {
            if (commandIndexCount == 0) { return; }
            UiDrawCommand command;
            command.Clip = RectI::FromRectF(currentClip);
            command.First = commandIndexStart;
            command.Count = commandIndexCount;
            command.Texture = currentTexture;
            commands.push_back(command);

            commandIndexStart = static_cast<UInt32>(indices.size());
            commandIndexCount = 0;
            commandVertexCount = 0;
        }

        /// <summary>裁剪变化时切批次。</summary>
        void BreakBatch()
        {
            FlushBatch();
        }

        const UiTheme& theme;
        RectF currentClip;
        std::vector<RectF> clipStack;
        std::vector<UiVertex> vertices;
        std::vector<UInt32> indices;
        std::vector<UiDrawCommand> commands;
        UInt32 commandIndexStart = 0;
        UInt32 commandIndexCount = 0;
        UInt32 commandVertexCount = 0;
        /// <summary>当前批次采样的纹理（空 = 字形图集）。</summary>
        const void* currentTexture = nullptr;
    };

    // ========================================================================
    //  元素基类
    // ========================================================================

    class UiElement;

    /// <summary>鼠标位置（绝对坐标）。</summary>
    struct PointerInfo
    {
        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Float32 X = 0.0f;
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Float32 Y = 0.0f;
        /// <summary>0 = 左键，1 = 右键，2 = 中键。</summary>
        UInt8 Button = 0;
    };

    /// <summary>
    /// 元素基类：布局属性、两趟布局、绘制与输入入口。
    /// </summary>
    class UiElement
    {
    public:
        /// <summary>构造 <c>UiElement</c>：按参数初始化实例。</summary>
        UiElement() = default;
        /// <summary>函数 <c>~UiElement</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        virtual ~UiElement() = default;
        /// <summary>构造 <c>UiElement</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const UiElement&amp;</c>。</param>
        UiElement(const UiElement&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const UiElement&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        UiElement& operator=(const UiElement&) = delete;

        // ---- 布局属性 ----

        /// <summary>设置固定宽度（NaN 表示自动）。</summary>
        /// <param name="value">像素。</param>
        void SetWidth(Float32 value)
        {
            if (width == value) { return; }
            width = value;
            InvalidateMeasure();
        }

        /// <summary>设置固定高度（NaN 表示自动）。</summary>
        /// <param name="value">像素。</param>
        void SetHeight(Float32 value)
        {
            if (height == value) { return; }
            height = value;
            InvalidateMeasure();
        }

        /// <summary>最小宽度。</summary>
        /// <param name="value">像素。</param>
        void SetMinWidth(Float32 value) { minWidth = value; InvalidateMeasure(); }
        /// <summary>最小高度。</summary>
        /// <param name="value">像素。</param>
        void SetMinHeight(Float32 value) { minHeight = value; InvalidateMeasure(); }
        /// <summary>最大宽度。</summary>
        /// <param name="value">像素。</param>
        void SetMaxWidth(Float32 value) { maxWidth = value; InvalidateMeasure(); }
        /// <summary>最大高度。</summary>
        /// <param name="value">像素。</param>
        void SetMaxHeight(Float32 value) { maxHeight = value; InvalidateMeasure(); }

        /// <summary>外边距。</summary>
        /// <param name="value">厚度。</param>
        void SetMargin(const Thickness& value) { margin = value; InvalidateMeasure(); }

        /// <summary>水平对齐。</summary>
        /// <param name="value">对齐方式。</param>
        void SetHorizontalAlignment(HorizontalAlignment value) { horizontalAlignment = value; InvalidateArrange(); }

        /// <summary>垂直对齐。</summary>
        /// <param name="value">对齐方式。</param>
        void SetVerticalAlignment(VerticalAlignment value) { verticalAlignment = value; InvalidateArrange(); }

        /// <summary>可见性。</summary>
        /// <param name="value">可见性。</param>
        /// <summary>当前可见性。</summary>
        /// <returns>可见性。</returns>
        [[nodiscard]] Visibility GetVisibility() const noexcept { return visibility; }

        /// <summary>函数 <c>SetVisibility</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        void SetVisibility(Visibility value)
        {
            if (visibility == value) { return; }
            visibility = value;
            InvalidateMeasure();
        }

        /// <summary>整体不透明度。</summary>
        /// <param name="value">0..1。</param>
        void SetOpacity(Float32 value)
        {
            opacity = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
            InvalidateVisual();
        }

        /// <summary>背景色。</summary>
        /// <param name="value">颜色。</param>
        void SetBackground(const Color& value) { background = value; InvalidateVisual(); }

        /// <summary>背景圆角。</summary>
        /// <param name="value">半径。</param>
        void SetCornerRadius(Float32 value) { cornerRadius = value; InvalidateVisual(); }

        /// <summary>是否参与命中测试（顶层容器可关掉以避免拦截）。</summary>
        /// <param name="value">true 表示可交互。</param>
        void SetIsHitTestVisible(bool value) noexcept { hitTestVisible = value; }

        /// <summary>固定宽度（NaN = 自动）。</summary>
        [[nodiscard]] Float32 Width() const noexcept { return width; }
        /// <summary>固定高度（NaN = 自动）。</summary>
        [[nodiscard]] Float32 Height() const noexcept { return height; }
        /// <summary>外边距。</summary>
        [[nodiscard]] const Thickness& Margin() const noexcept { return margin; }
        /// <summary>背景色。</summary>
        [[nodiscard]] const Color& Background() const noexcept { return background; }
        /// <summary>可见性。</summary>
        [[nodiscard]] Visibility Visible() const noexcept { return visibility; }
        /// <summary>不透明度。</summary>
        [[nodiscard]] Float32 Opacity() const noexcept { return opacity; }
        /// <summary>主题（由宿主注入，未注入时用默认实例）。</summary>
        [[nodiscard]] virtual const UiTheme& Theme() const
        {
            static const UiTheme fallback;
            if (themeOverride != nullptr) { return *themeOverride; }
            return parent != nullptr ? parent->Theme() : fallback;
        }

        /// <summary>设置主题覆盖（只有根元素需要调用，子元素沿父链查找）。</summary>
        /// <param name="value">主题指针；生命周期由调用方保证。</param>
        void SetThemeOverride(const UiTheme* value) noexcept { themeOverride = value; }

        // ---- 树 ----

        /// <summary>父元素。</summary>
        /// <returns>父指针，根为 nullptr。</returns>
        [[nodiscard]] UiElement* Parent() const noexcept { return parent; }

        /// <summary>子元素列表。</summary>
        /// <returns>只读子元素。</returns>
        [[nodiscard]] const std::vector<std::unique_ptr<UiElement>>& Children() const noexcept
        {
            return children;
        }

        /// <summary>添加子元素（转移所有权）。</summary>
        /// <param name="child">子元素。</param>
        /// <returns>子元素的裸指针（所有权仍在树内）。</returns>
        UiElement* AddChild(std::unique_ptr<UiElement> child)
        {
            if (!child) { return nullptr; }
            child->parent = this;
            UiElement* raw = child.get();
            children.push_back(std::move(child));
            OnChildAdded(raw);
            InvalidateMeasure();
            return raw;
        }

        /// <summary>交出全部子元素（所有权转移，常用于把脚本构建的树挂到窗口）。</summary>
        /// <returns>子元素列表。</returns>
        std::vector<std::unique_ptr<UiElement>> TakeChildren()
        {
            for (auto& child : children) { child->parent = nullptr; }
            std::vector<std::unique_ptr<UiElement>> taken;
            taken.swap(children);
            InvalidateMeasure();
            return taken;
        }

        /// <summary>移除全部子元素。</summary>
        void ClearChildren()
        {
            for (auto& child : children) { child->parent = nullptr; }
            children.clear();
            InvalidateMeasure();
        }

        // ---- 布局结果 ----

        /// <summary>期望尺寸（含外边距）。</summary>
        /// <returns>尺寸。</returns>
        [[nodiscard]] SizeF DesiredSize() const noexcept { return desiredSize; }

        /// <summary>最终布局矩形（绝对坐标，不含外边距）。</summary>
        /// <returns>矩形。</returns>
        [[nodiscard]] const RectF& Bounds() const noexcept { return bounds; }

        // ---- 布局流程 ----

        /// <summary>第一趟：测量。</summary>
        /// <param name="available">可用尺寸（不含本元素的 margin）。</param>
        void Measure(const SizeF& available)
        {
            if (visibility == Visibility::Collapsed)
            {
                desiredSize = SizeF();
                measureDirty = false;
                return;
            }
            if (!measureDirty && available.Width == lastAvailable.Width &&
                available.Height == lastAvailable.Height)
            {
                return;
            }

            lastAvailable = available;
            const SizeF content = MeasureOverride(SizeF(
                available.Width - margin.Horizontal(), available.Height - margin.Vertical()));
            const SizeF clamped = ClampSize(content);
            desiredSize = SizeF(clamped.Width + margin.Horizontal(),
                                clamped.Height + margin.Vertical());
            measureDirty = false;
            arrangeDirty = true;
        }

        /// <summary>第二趟：排布（绝对坐标）。</summary>
        /// <param name="finalRect">父给出的绝对矩形（含外边距）。</param>
        void Arrange(const RectF& finalRect)
        {
            if (visibility == Visibility::Collapsed)
            {
                bounds = RectF(finalRect.X, finalRect.Y, 0.0f, 0.0f);
                arrangeDirty = false;
                return;
            }

            const RectF slot(finalRect.X + margin.Left, finalRect.Y + margin.Top,
                             finalRect.Width - margin.Horizontal(),
                             finalRect.Height - margin.Vertical());

            Float32 actualWidth = width;
            if (std::isnan(actualWidth))
            {
                actualWidth = horizontalAlignment == HorizontalAlignment::Stretch
                                  ? slot.Width
                                  : std::min(desiredSize.Width - margin.Horizontal(), slot.Width);
            }
            Float32 actualHeight = height;
            if (std::isnan(actualHeight))
            {
                actualHeight = verticalAlignment == VerticalAlignment::Stretch
                                   ? slot.Height
                                   : std::min(desiredSize.Height - margin.Vertical(), slot.Height);
            }

            Float32 x = slot.X;
            if (horizontalAlignment == HorizontalAlignment::Center) { x = slot.X + (slot.Width - actualWidth) * 0.5f; }
            else if (horizontalAlignment == HorizontalAlignment::Right) { x = slot.X + slot.Width - actualWidth; }

            Float32 y = slot.Y;
            if (verticalAlignment == VerticalAlignment::Center) { y = slot.Y + (slot.Height - actualHeight) * 0.5f; }
            else if (verticalAlignment == VerticalAlignment::Bottom) { y = slot.Y + slot.Height - actualHeight; }

            bounds = RectF(x, y, actualWidth, actualHeight);
            ArrangeOverride(bounds);
            arrangeDirty = false;
        }

        // ---- 绘制 ----

        /// <summary>绘制自身与子树。</summary>
        /// <param name="context">绘制上下文。</param>
        void Render(UiDrawContext& context)
        {
            if (visibility != Visibility::Visible || opacity <= 0.0f) { return; }
            OnRender(context);
            RenderContent(context);
        }

        // ---- 命中测试 ----

        /// <summary>该点是否落在元素内（考虑可见性）。</summary>
        /// <param name="x">X。</param>
        /// <param name="y">Y。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] virtual bool HitTest(Float32 x, Float32 y) const
        {
            if (visibility != Visibility::Visible || !hitTestVisible) { return false; }
            return bounds.Contains(x, y);
        }

        /// <summary>在子树里找最深命中元素（后加的子元素优先，符合视觉叠放顺序）。</summary>
        /// <param name="x">X。</param>
        /// <param name="y">Y。</param>
        /// <returns>命中的元素；无命中返回 nullptr。</returns>
        [[nodiscard]] virtual UiElement* HitTestTree(Float32 x, Float32 y)
        {
            if (!HitTest(x, y)) { return nullptr; }
            for (auto iterator = children.rbegin(); iterator != children.rend(); ++iterator)
            {
                if (UiElement* hit = (*iterator)->HitTestTree(x, y)) { return hit; }
            }
            return this;
        }

        // ---- 输入回调（默认空）----

        /// <summary>鼠标进入。</summary>
        virtual void OnPointerEnter() {}
        /// <summary>鼠标离开。</summary>
        virtual void OnPointerLeave() {}
        /// <summary>鼠标按下。</summary>
        /// <param name="info">位置。</param>
        virtual void OnPointerDown(const PointerInfo&) {}
        /// <summary>鼠标抬起。</summary>
        /// <param name="info">位置。</param>
        virtual void OnPointerUp(const PointerInfo&) {}
        /// <summary>鼠标移动（仅在按下并捕获时有意义）。</summary>
        /// <param name="info">位置。</param>
        virtual void OnPointerMove(const PointerInfo&) {}
        /// <summary>滚轮。</summary>
        /// <param name="delta">滚动量（向上为正）。</param>
        virtual void OnPointerWheel(Float32) {}
        /// <summary>字符输入。</summary>
        /// <param name="character">ASCII 字符。</param>
        virtual void OnTextInput(char) {}
        /// <summary>按键（虚拟键码，见 Win32 VK_*）。</summary>
        /// <param name="virtualKey">键码。</param>
        /// <param name="shift">是否按下 Shift。</param>
        virtual void OnKeyDown(Int32, bool) {}

        /// <summary>是否希望获得键盘焦点（TextBox 等返回 true）。</summary>
        /// <returns>需要焦点返回 true。</returns>
        [[nodiscard]] virtual bool Focusable() const noexcept { return false; }

        // ---- 失效通知 ----

        /// <summary>布局失效（尺寸可能变化）。</summary>
        void InvalidateMeasure()
        {
            measureDirty = true;
            arrangeDirty = true;
            if (parent != nullptr) { parent->InvalidateMeasure(); }
        }

        /// <summary>排布失效（尺寸不变，只重排）。</summary>
        void InvalidateArrange()
        {
            arrangeDirty = true;
            if (parent != nullptr) { parent->InvalidateArrange(); }
        }

        /// <summary>绘制失效（仅重绘）。</summary>
        void InvalidateVisual()
        {
            visualDirty = true;
            if (parent != nullptr) { parent->InvalidateVisual(); }
        }

        /// <summary>布局是否需要重算。</summary>
        /// <returns>需要返回 true。</returns>
        [[nodiscard]] bool IsMeasureDirty() const noexcept { return measureDirty; }

        /// <summary>标记整个子树需要重绘（宿主每帧调用前使用）。</summary>
        void InvalidateSubtreeVisual()
        {
            visualDirty = true;
            for (auto& child : children) { child->InvalidateSubtreeVisual(); }
        }

    protected:
        /// <summary>测量内容（不含 margin）。</summary>
        /// <param name="available">可用尺寸。</param>
        /// <returns>内容的期望尺寸。</returns>
        virtual SizeF MeasureOverride(const SizeF& available)
        {
            (void)available;
            return SizeF();
        }

        /// <summary>排布内容（绝对坐标）。</summary>
        /// <param name="finalRect">自身矩形。</param>
        virtual void ArrangeOverride(const RectF& finalRect) { (void)finalRect; }

        /// <summary>绘制自身背景。</summary>
        /// <param name="context">上下文。</param>
        virtual void OnRender(UiDrawContext& context)
        {
            if (background.A > 0.0f && bounds.Width > 0.0f && bounds.Height > 0.0f)
            {
                context.FillRoundedRect(bounds, background, cornerRadius);
            }
        }

        /// <summary>绘制子元素。</summary>
        /// <param name="context">上下文。</param>
        virtual void RenderContent(UiDrawContext& context)
        {
            for (auto& child : children) { child->Render(context); }
        }

        /// <summary>子元素加入后的钩子（例如把主题下发）。</summary>
        /// <param name="child">子元素。</param>
        virtual void OnChildAdded(UiElement* child) { (void)child; }

        /// <summary>按 min/max/width/height 约束尺寸。</summary>
        /// <param name="content">原始尺寸。</param>
        /// <returns>约束后的尺寸。</returns>
        [[nodiscard]] SizeF ClampSize(SizeF content) const noexcept
        {
            Float32 targetWidth = std::isnan(width) ? content.Width : width;
            Float32 targetHeight = std::isnan(height) ? content.Height : height;
            targetWidth = std::max(targetWidth, minWidth);
            targetHeight = std::max(targetHeight, minHeight);
            if (maxWidth > 0.0f) { targetWidth = std::min(targetWidth, maxWidth); }
            if (maxHeight > 0.0f) { targetHeight = std::min(targetHeight, maxHeight); }
            return SizeF(targetWidth, targetHeight);
        }

        /// <summary>把子元素限制在给定矩形内并排布（面板通用工具）。</summary>
        /// <param name="child">子元素。</param>
        /// <param name="rect">矩形。</param>
        static void ArrangeChild(UiElement* child, const RectF& rect)
        {
            child->Arrange(rect);
        }

        /// <summary>最终布局矩形（派生类绘制时需要）。</summary>
        RectF bounds;
        /// <summary>背景色（派生类绘制时需要）。</summary>
        Color background = Colors::Transparent;
        /// <summary>背景圆角（派生类绘制时需要）。</summary>
        Float32 cornerRadius = 0.0f;
        std::vector<std::unique_ptr<UiElement>> children;

    private:
        UiElement* parent = nullptr;
        Float32 width = std::numeric_limits<Float32>::quiet_NaN();
        Float32 height = std::numeric_limits<Float32>::quiet_NaN();
        Float32 minWidth = 0.0f;
        Float32 minHeight = 0.0f;
        Float32 maxWidth = 0.0f;
        Float32 maxHeight = 0.0f;
        Thickness margin;
        HorizontalAlignment horizontalAlignment = HorizontalAlignment::Stretch;
        VerticalAlignment verticalAlignment = VerticalAlignment::Stretch;
        Visibility visibility = Visibility::Visible;
        Float32 opacity = 1.0f;
        bool hitTestVisible = true;
        bool measureDirty = true;
        bool arrangeDirty = true;
        bool visualDirty = true;
        const UiTheme* themeOverride = nullptr;
        SizeF lastAvailable{-1.0f, -1.0f};
        SizeF desiredSize;
    };

}  // namespace ASL::Graphics::Ui
