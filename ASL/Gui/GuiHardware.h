#pragma once

// ============================================================================
//  ASL/Gui/GuiHardware.h
//  把 ASL::Gui 的软件控件树接到已有 DirectX 封装上做硬件渲染
//
//  做法
//  --------------------------------------------------------------------------
//  * RenderContext 在设置 IGuiRenderBackend 后不再写像素，而是把同一组原语
//    转发给后端；GuiHardwareBackend 把它们录进 Graphics::Ui::UiDrawContext；
//  * UiRenderer 用一条管线把批次提交给任意 IGraphicsDevice（D3D11/12/9/GL），
//    因此几十个 Gui 控件不需要任何改动就能走 GPU；
//  * 文本用 GuiGlyphAtlas（系统字体栅格化结果），上传成图集纹理后替换
//    UiRenderer 默认的内嵌 5x7 图集。
//
//  用法
//  --------------------------------------------------------------------------
//      Graphics::D3D11::D3D11Device device(...);      // 或任意 IGraphicsDevice
//      Gui::GuiHardwareSurface host(&device, 900, 600);
//      auto face = Gui::SystemFontFace::Load(String("Segoe UI"), 14.0f);
//      Gui::GuiGlyphAtlas atlas(face.Get());
//      host.SetGlyphAtlas(atlas);
//      host.Render(surface, swapChain->BackBuffer());
//      swapChain->Present();
//
//  边界
//  --------------------------------------------------------------------------
//  * 未设置字体图集时仍可用：文本走内置 5x7 图集，保持旧有观感；
//  * 圆角/渐变/阴影/椭圆用的是 GPU 图元近似（与软件版逐像素不完全一致），
//    矩形、线段、文本是精确对应；
//  * 只依赖后端中立的 IGraphicsDevice，不在本头里 #include <windows.h>。
// ============================================================================

#include "Gui.h"
#include "GuiGeometry.h"
#include "GuiSystemFont.h"

#include "../Collections/Dictionary.h"
#include "../Graphics/Ui/UiElement.h"
#include "../Graphics/Ui/UiRenderer.h"

#include <cmath>
#include <functional>
#include <vector>

namespace ASL::Gui
{
    /// <summary>把 Gui 绘制原语录进 GPU UI 绘制上下文的后端。</summary>
    class GuiHardwareBackend final : public IGuiRenderBackend
    {
    public:
        /// <summary>构造后端。</summary>
        /// <param name="context">绘制上下文（生命周期必须长于本次 Render）。</param>
        /// <param name="atlas">系统字体图集；为空时使用 UiRenderer 的默认图集。</param>
        /// <summary>把 CPU 图像解析成 GPU 纹理的回调（可为空）。</summary>
        using TextureResolver = std::function<Graphics::ITexture*(const UInt32*, Int32, Int32)>;

        /// <summary>构造 <c>GuiHardwareBackend</c>：按参数初始化实例。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <param name="atlas">输入参数 <c>atlas</c>。</param>
        GuiHardwareBackend(Graphics::Ui::UiDrawContext& context, GuiGlyphAtlas* atlas = nullptr)
            : target(context)
            , glyphAtlas(atlas)
        {}

        /// <summary>一条「图集 + 已上传纹理」记录。</summary>
        struct AtlasBinding
        {
            /// <summary>字段 <c>Atlas</c>：保存所属类型的状态。</summary>
            GuiGlyphAtlas* Atlas = nullptr;
            /// <summary>字段 <c>Texture</c>：保存所属类型的状态。</summary>
            Graphics::ITexture* Texture = nullptr;
        };

        /// <summary>登记按倍率区分的多张图集。</summary>
        /// <param name="bindings">图集绑定列表（生命周期由宿主保证）。</param>
        /// <remarks>
        /// GPU 路径此前只有一张 1x 图集，FontScale &gt; 1 时只能把字形四边形放大，
        /// 等于纹理拉伸。这里允许按倍率切换图集：绘制前选一张不小于目标倍率的图集，
        /// 通过 UiDrawContext::SetTexture 分批，渲染器会按命令切换纹理。
        /// </remarks>
        void SetAtlasBindings(std::vector<AtlasBinding> bindings)
        {
            atlasBindings = std::move(bindings);
        }

        /// <summary>按目标倍率挑选图集（优先精确匹配，其次最小的更大倍率）。</summary>
        /// <param name="scale">目标倍率（≥1）。</param>
        /// <returns>选中的图集；没有可用图集时返回默认图集。</returns>
        [[nodiscard]] GuiGlyphAtlas* SelectAtlas(Int32 scale) const
        {
            if (atlasBindings.empty()) { return glyphAtlas; }
            GuiGlyphAtlas* best = nullptr;
            GuiGlyphAtlas* fallback = nullptr;
            Int32 bestScale = 1 << 30;
            for (const AtlasBinding& binding : atlasBindings)
            {
                if (binding.Atlas == nullptr) { continue; }
                const Int32 each = binding.Atlas->Scale();
                if (each == scale) { best = binding.Atlas; bestScale = each; break; }
                if (each > scale && each < bestScale) { bestScale = each; best = binding.Atlas; }
                if (fallback == nullptr || each > fallback->Scale()) { fallback = binding.Atlas; }
            }
            return best != nullptr ? best : (fallback != nullptr ? fallback : glyphAtlas);
        }

        /// <summary>取某张图集对应的 GPU 纹理（未登记时返回空）。</summary>
        /// <param name="atlas">图集。</param>
        /// <returns>纹理指针。</returns>
        [[nodiscard]] Graphics::ITexture* TextureOf(const GuiGlyphAtlas* atlas) const
        {
            for (const AtlasBinding& binding : atlasBindings)
            {
                if (binding.Atlas == atlas) { return binding.Texture; }
            }
            return nullptr;
        }

        /// <summary>设置图像纹理解析器；不设置时图像退化为纯色矩形。</summary>
        /// <param name="resolver">解析回调。</param>
        void SetTextureResolver(TextureResolver resolver) { textureResolver = std::move(resolver); }

        /// <summary>函数 <c>PushClip</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <returns>操作结果。</returns>
        void PushClip(const UiRect& rect) override
        {
            target.PushClip(Rect(rect));
        }

        /// <summary>函数 <c>PopClip</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void PopClip() override
        {
            target.PopClip();
        }

        /// <summary>函数 <c>FillRectangle</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void FillRectangle(const UiRect& rect, const Drawing::Color& color) override
        {
            target.FillRoundedRect(Rect(rect), Convert(color), 0.0f);
        }

        /// <summary>函数 <c>DrawRectangleOutline</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void DrawRectangleOutline(const UiRect& rect, const Drawing::Color& color) override
        {
            const Graphics::Color converted = Convert(color);
            target.FillRect(Rect(UiRect(rect.X, rect.Y, rect.Width, 1)), converted);
            target.FillRect(Rect(UiRect(rect.X, rect.Y + rect.Height - 1, rect.Width, 1)), converted);
            target.FillRect(Rect(UiRect(rect.X, rect.Y, 1, rect.Height)), converted);
            target.FillRect(Rect(UiRect(rect.X + rect.Width - 1, rect.Y, 1, rect.Height)), converted);
        }

        /// <summary>函数 <c>FillHorizontalLine</c>：按参数完成对应操作。</summary>
        /// <param name="x">输入参数 <c>x</c>。</param>
        /// <param name="y">输入参数 <c>y</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void FillHorizontalLine(Int32 x, Int32 y, Int32 width,
                                const Drawing::Color& color) override
        {
            target.FillRect(Rect(UiRect(x, y, width, 1)), Convert(color));
        }

        /// <summary>函数 <c>DrawText</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="x">输入参数 <c>x</c>。</param>
        /// <param name="y">输入参数 <c>y</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <param name="scale">输入参数 <c>scale</c>。</param>
        /// <returns>操作结果。</returns>
        Int32 DrawText(const StringView& text, Int32 x, Int32 y,
                       const Drawing::Color& color, Int32 scale) override
        {
            const Int32 safeScale = scale < 1 ? 1 : scale;
            const Graphics::Color converted = Convert(color);
            // 选一张不小于目标倍率的图集：能精确匹配就不放大几何，
            // 这是 GPU 路径不再把 12px 字形拉伸到 24/36px 的关键。
            GuiGlyphAtlas* atlas = SelectAtlas(safeScale);
            if (atlas != nullptr && atlas != glyphAtlas)
            {
                glyphAtlas = atlas;
                if (Graphics::ITexture* texture = TextureOf(atlas))
                {
                    target.SetTexture(texture);
                }
            }
            const Int32 atlasScale = glyphAtlas != nullptr ? glyphAtlas->Scale() : 1;
            const Float32 geometryScale =
                static_cast<Float32>(safeScale) / static_cast<Float32>(atlasScale < 1 ? 1 : atlasScale);
            const Int32 baselineY =
                y + static_cast<Int32>(static_cast<Float32>(glyphAtlas != nullptr
                                                                ? glyphAtlas->Ascent() : 0) *
                                       geometryScale + 0.5f);
            Int32 penX = x;
            SizeType index = 0;
            while (index < text.Length())
            {
                SizeType consumed = 0;
                UInt32 codePoint =
                    DecodeUtf8CodePoint(StringView(text.Data() + index, text.Length() - index), consumed);
                index += (consumed == 0 ? 1 : consumed);

                GuiGlyphAtlas::Glyph glyph;
                if (glyphAtlas == nullptr || !glyphAtlas->Get(codePoint, glyph))
                {
                    // 缺字时先试 '?'；再失败就只步进，不画占位方块（方块比缺字更干扰阅读）
                    GuiGlyphAtlas::Glyph replacement;
                    if (glyphAtlas == nullptr || !glyphAtlas->Get(0x3Fu, replacement))
                    {
                        penX += static_cast<Int32>(static_cast<Float32>(safeScale) * 6.0f);
                        continue;
                    }
                    glyph = replacement;
                }

                const Float32 left =
                    static_cast<Float32>(penX) + glyph.OffsetX * geometryScale;
                // 覆盖度第 0 行就是字形顶；纵向位置用字形自己的 OffsetY（相对基线、向上为负），
                // 这样下伸部与破折号/引号才和软件路径一致。
                const Float32 top = static_cast<Float32>(baselineY) + glyph.OffsetY * geometryScale;
                const Float32 right = left + glyph.Width * geometryScale;
                const Float32 bottom = top + glyph.Height * geometryScale;
                const Float32 cornersX[4] = { left, right, right, left };
                const Float32 cornersY[4] = { top, top, bottom, bottom };
                const Float32 uv[4] = { glyph.U0, glyph.U1, glyph.U1, glyph.U0 };
                const Float32 vv[4] = { glyph.V0, glyph.V0, glyph.V1, glyph.V1 };
                target.DrawQuad(cornersX, cornersY, uv, vv, converted);
                penX += static_cast<Int32>(glyph.Advance * geometryScale + 0.5f);
            }
            return penX;
        }

        /// <summary>函数 <c>FillRoundedRectangle</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <param name="radius">输入参数 <c>radius</c>。</param>
        /// <returns>操作结果。</returns>
        void FillRoundedRectangle(const UiRect& rect, const Drawing::Color& color,
                                  Int32 radius) override
        {
            target.FillRoundedRect(Rect(rect), Convert(color), static_cast<Float32>(radius));
        }

        /// <summary>函数 <c>FillRoundedVerticalGradient</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="top">输入参数 <c>top</c>。</param>
        /// <param name="bottom">输入参数 <c>bottom</c>。</param>
        /// <param name="radius">输入参数 <c>radius</c>。</param>
        /// <returns>操作结果。</returns>
        void FillRoundedVerticalGradient(const UiRect& rect, const Drawing::Color& top,
                                         const Drawing::Color& bottom, Int32 radius) override
        {
            const Int32 strips = rect.Height < 24 ? rect.Height : 24;
            for (Int32 i = 0; i < strips; ++i)
            {
                const Float32 weight = strips == 1 ? 0.0f : static_cast<Float32>(i) / (strips - 1);
                const Graphics::Color color = Lerp(top, bottom, weight);
                // 上下两端做圆角内缩，中间保持满宽：与软件版观感接近，且只用矩形图元
                const Int32 inset = (radius > 0 && (i == 0 || i == strips - 1)) ? radius : 0;
                const Int32 stripHeight = (rect.Height + strips - 1) / strips;
                target.FillRect(Rect(UiRect(rect.X + inset, rect.Y + i * stripHeight,
                                            rect.Width - 2 * inset, stripHeight + 1)), color);
            }
        }

        /// <summary>函数 <c>DrawRoundedRectangleOutline</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <param name="radius">输入参数 <c>radius</c>。</param>
        /// <param name="thickness">输入参数 <c>thickness</c>。</param>
        /// <returns>操作结果。</returns>
        void DrawRoundedRectangleOutline(const UiRect& rect, const Drawing::Color& color,
                                         Int32 radius, Int32 thickness) override
        {
            const Graphics::Color converted = Convert(color);
            const Float32 r = static_cast<Float32>(radius < 0 ? 0 : radius);
            const Float32 left = static_cast<Float32>(rect.X);
            const Float32 top = static_cast<Float32>(rect.Y);
            const Float32 right = static_cast<Float32>(rect.X + rect.Width);
            const Float32 bottom = static_cast<Float32>(rect.Y + rect.Height);
            for (Int32 corner = 0; corner < 4; ++corner)
            {
                const Float32 centerX = (corner == 0 || corner == 3) ? left + r : right - r;
                const Float32 centerY = (corner < 2) ? top + r : bottom - r;
                const Float32 start = static_cast<Float32>(corner) * 3.14159265f / 2.0f;
                Float32 previousX = centerX + std::cos(start) * r;
                Float32 previousY = centerY + std::sin(start) * r;
                for (Int32 step = 1; step <= 6; ++step)
                {
                    const Float32 angle = start + static_cast<Float32>(step) * 3.14159265f / 12.0f;
                    const Float32 nextX = centerX + std::cos(angle) * r;
                    const Float32 nextY = centerY + std::sin(angle) * r;
                    Stroke(previousX, previousY, nextX, nextY, converted,
                           static_cast<Float32>(thickness));
                    previousX = nextX;
                    previousY = nextY;
                }
            }
            Stroke(left + r, top, right - r, top, converted, static_cast<Float32>(thickness));
            Stroke(left + r, bottom, right - r, bottom, converted, static_cast<Float32>(thickness));
            Stroke(left, top + r, left, bottom - r, converted, static_cast<Float32>(thickness));
            Stroke(right, top + r, right, bottom - r, converted, static_cast<Float32>(thickness));
        }

        /// <summary>函数 <c>FillSoftShadow</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <param name="radius">输入参数 <c>radius</c>。</param>
        /// <param name="offsetX">输入参数 <c>offsetX</c>。</param>
        /// <param name="offsetY">输入参数 <c>offsetY</c>。</param>
        /// <param name="layers">输入参数 <c>layers</c>。</param>
        /// <returns>操作结果。</returns>
        void FillSoftShadow(const UiRect& rect, const Drawing::Color& color,
                            Int32 radius, Int32 offsetX, Int32 offsetY, Int32 layers) override
        {
            for (Int32 layer = layers; layer >= 1; --layer)
            {
                const Float32 weight = static_cast<Float32>(layer) / static_cast<Float32>(layers);
                Graphics::Color converted = Convert(color);
                converted.A *= (1.0f - weight) * 0.5f + 0.05f;
                const UiRect shifted(rect.X + offsetX * layer / layers,
                                     rect.Y + offsetY * layer / layers,
                                     rect.Width, rect.Height);
                target.FillRoundedRect(Rect(shifted), converted, static_cast<Float32>(radius));
            }
        }

        /// <summary>函数 <c>DrawLine</c>：按参数完成对应操作。</summary>
        /// <param name="x0">输入参数 <c>x0</c>。</param>
        /// <param name="y0">输入参数 <c>y0</c>。</param>
        /// <param name="x1">输入参数 <c>x1</c>。</param>
        /// <param name="y1">输入参数 <c>y1</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void DrawLine(Int32 x0, Int32 y0, Int32 x1, Int32 y1,
                      const Drawing::Color& color) override
        {
            Stroke(static_cast<Float32>(x0), static_cast<Float32>(y0),
                   static_cast<Float32>(x1), static_cast<Float32>(y1), Convert(color), 1.0f);
        }

        /// <summary>函数 <c>FillEllipse</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void FillEllipse(const UiRect& rect, const Drawing::Color& color) override
        {
            const Graphics::Color converted = Convert(color);
            const Float32 centerX = static_cast<Float32>(rect.X + rect.Width) * 0.5f;
            const Float32 centerY = static_cast<Float32>(rect.Y + rect.Height) * 0.5f;
            const Float32 radiusX = static_cast<Float32>(rect.Width) * 0.5f;
            const Float32 radiusY = static_cast<Float32>(rect.Height) * 0.5f;
            const Int32 segments = 24;
            Float32 previousX = centerX + radiusX;
            Float32 previousY = centerY;
            for (Int32 segment = 1; segment <= segments; ++segment)
            {
                const Float32 angle = static_cast<Float32>(segment) * 6.2831853f / segments;
                const Float32 nextX = centerX + std::cos(angle) * radiusX;
                const Float32 nextY = centerY + std::sin(angle) * radiusY;
                const Float32 x[4] = { centerX, previousX, nextX, centerX };
                const Float32 y[4] = { centerY, previousY, nextY, centerY };
                EmitSolidQuad(x, y, converted);
                previousX = nextX;
                previousY = nextY;
            }
        }

        /// <summary>函数 <c>FillVerticalGradient</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="top">输入参数 <c>top</c>。</param>
        /// <param name="bottom">输入参数 <c>bottom</c>。</param>
        /// <returns>操作结果。</returns>
        void FillVerticalGradient(const UiRect& rect, const Drawing::Color& top,
                                  const Drawing::Color& bottom) override
        {
            FillRoundedVerticalGradient(rect, top, bottom, 0);
        }

        /// <summary>函数 <c>FillPolygon</c>：按参数完成对应操作。</summary>
        /// <param name="points">输入参数 <c>points</c>。</param>
        /// <param name="count">输入参数 <c>count</c>。</param>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void FillPolygon(const UiPoint* points, SizeType count,
                         const Drawing::Color& color) override
        {
            if (points == nullptr || count < 3) { return; }
            Collections::List<GuiPointF> vertices;
            vertices.Resize(count, GuiPointF{});
            for (SizeType i = 0; i < count; ++i)
            {
                vertices[i].X = static_cast<Float32>(points[i].X);
                vertices[i].Y = static_cast<Float32>(points[i].Y);
            }
            Collections::List<GuiPointF> triangles;
            GuiGeometry::Triangulate(vertices.Data(), count, triangles);
            const Graphics::Color converted = Convert(color);
            for (SizeType i = 0; i + 2 < triangles.Count(); i += 3)
            {
                const Float32 x[4] = {triangles[i].X, triangles[i + 1].X, triangles[i + 2].X,
                                      triangles[i + 2].X};
                const Float32 y[4] = {triangles[i].Y, triangles[i + 1].Y, triangles[i + 2].Y,
                                      triangles[i + 2].Y};
                EmitSolidQuad(x, y, converted);
            }
        }

        /// <summary>函数 <c>DrawImage</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <param name="tint">输入参数 <c>tint</c>。</param>
        /// <returns>操作结果。</returns>
        void DrawImage(const UiRect& rect, const UInt32* pixels, Int32 width, Int32 height,
                       const Drawing::Color& tint) override
        {
            if (pixels == nullptr || width <= 0 || height <= 0) { return; }
            Graphics::ITexture* texture = nullptr;
            if (textureResolver) { texture = textureResolver(pixels, width, height); }
            if (texture == nullptr)
            {
                // 没有纹理解析器时退化成半透明纯色块：至少保持布局与命中区域正确
                Graphics::Color placeholder = Convert(tint);
                placeholder.A *= 0.35f;
                target.FillRoundedRect(Rect(rect), placeholder, 0.0f);
                return;
            }
            target.DrawImage(Rect(rect), texture, Convert(tint));
        }

    private:
        /// <summary>Gui::Color -> Graphics::Color（两者都是 0xAARRGGBB）。</summary>
        [[nodiscard]] static Graphics::Color Convert(const Drawing::Color& color) noexcept
        {
            return Graphics::Color::FromArgb(color.ToArgb());
        }

        /// <summary>按权重插值两种颜色（分量线性插值）。</summary>
        [[nodiscard]] static Graphics::Color Lerp(const Drawing::Color& from,
                                                  const Drawing::Color& to, Float32 weight) noexcept
        {
            const Graphics::Color first = Convert(from);
            const Graphics::Color second = Convert(to);
            Graphics::Color result;
            result.R = first.R + (second.R - first.R) * weight;
            result.G = first.G + (second.G - first.G) * weight;
            result.B = first.B + (second.B - first.B) * weight;
            result.A = first.A + (second.A - first.A) * weight;
            return result;
        }

        /// <summary>UiRect -> RectF。</summary>
        [[nodiscard]] static Graphics::RectF Rect(const UiRect& rect) noexcept
        {
            return Graphics::RectF(static_cast<Float32>(rect.X), static_cast<Float32>(rect.Y),
                                       static_cast<Float32>(rect.Width), static_cast<Float32>(rect.Height));
        }

        /// <summary>发一个采样图集纯白像素的四边形（实心图元）。</summary>
        void EmitSolidQuad(const Float32* x, const Float32* y, const Graphics::Color& color)
        {
            Float32 whiteU = 0.0f;
            Float32 whiteV = 0.0f;
            if (glyphAtlas != nullptr)
            {
                const GuiGlyphAtlas::Glyph white = glyphAtlas->White();
                whiteU = white.U0;
                whiteV = white.V0;
            }
            else
            {
                Graphics::Ui::UiFont::WhiteUv(whiteU, whiteV);
            }
            const Float32 u[4] = { whiteU, whiteU, whiteU, whiteU };
            const Float32 v[4] = { whiteV, whiteV, whiteV, whiteV };
            target.DrawQuad(x, y, u, v, color);
        }

        /// <summary>画一段有厚度的线段（旋转矩形）。</summary>
        void Stroke(Float32 x0, Float32 y0, Float32 x1, Float32 y1,
                    const Graphics::Color& color, Float32 thickness)
        {
            const Float32 dx = x1 - x0;
            const Float32 dy = y1 - y0;
            const Float32 length = std::sqrt(dx * dx + dy * dy);
            if (length < 0.0001f) { return; }
            const Float32 offset = thickness * 0.5f / length;
            const Float32 nx = -dy * offset;
            const Float32 ny = dx * offset;
            const Float32 x[4] = { x0 + nx, x1 + nx, x1 - nx, x0 - nx };
            const Float32 y[4] = { y0 + ny, y1 + ny, y1 - ny, y0 - ny };
            EmitSolidQuad(x, y, color);
        }

        Graphics::Ui::UiDrawContext& target;
        GuiGlyphAtlas* glyphAtlas = nullptr;
        std::vector<AtlasBinding> atlasBindings;
        TextureResolver textureResolver;
    };

    /// <summary>
    /// GUI 硬件宿主：用一个 IGraphicsDevice 把软件控件树画到给定渲染目标。
    /// </summary>
    /// <remarks>
    /// 设备与渲染目标由调用方持有（可以是 D3D11/D3D12/9 后端，也可离屏），
    /// 本类只负责建立 GPU 后端、上传字体图集并提交 UiDrawContext。
    /// </remarks>
    class GuiHardwareSurface
    {
    public:
        /// <summary>构造宿主。</summary>
        /// <param name="device">图形设备（生命周期必须长于本对象）。</param>
        /// <param name="width">绘制宽度。</param>
        /// <param name="height">绘制高度。</param>
        GuiHardwareSurface(Graphics::IGraphicsDevice* device, Int32 width, Int32 height)
            : gpuDevice(device)
            , renderer(device)
            , viewWidth(width > 0 ? static_cast<Float32>(width) : 1.0f)
            , viewHeight(height > 0 ? static_cast<Float32>(height) : 1.0f)
        {}

        /// <summary>更新绘制区域尺寸（窗口大小变化时调用）。</summary>
        /// <param name="width">新宽。</param>
        /// <param name="height">新高。</param>
        void SetViewSize(Int32 width, Int32 height) noexcept
        {
            viewWidth = width > 0 ? static_cast<Float32>(width) : 1.0f;
            viewHeight = height > 0 ? static_cast<Float32>(height) : 1.0f;
        }

        /// <summary>渲染器是否可用。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return renderer.IsValid(); }
        /// <summary>错误信息。</summary>
        [[nodiscard]] const String& Error() const noexcept { return renderer.Error(); }

        /// <summary>上传系统字体图集并替换默认字形纹理。</summary>
        /// <param name="atlas">字形图集（生命周期必须长于本对象）。</param>
        /// <returns>成功返回 true。</returns>
        bool SetGlyphAtlas(GuiGlyphAtlas& atlas)
        {
            if (gpuDevice == nullptr) { return false; }
            const Graphics::TextureDesc desc = Graphics::TextureDesc::Texture2D(
                static_cast<UInt32>(atlas.Width()), static_cast<UInt32>(atlas.Height()),
                Graphics::Format::Rgba8Unorm);
            Graphics::Ref<Graphics::ITexture> texture =
                gpuDevice->CreateTexture(desc, atlas.Pixels().Data());
            if (!texture.Get()) { return false; }
            renderer.SetAtlas(texture);
            glyphAtlas = &atlas;
            return true;
        }

        /// <summary>按 1..maxScale 预先构建多张字形图集并上传。</summary>
        /// <param name="face">逻辑字体（图集会按倍率派生放大变体）。</param>
        /// <param name="maxScale">最大倍率（≥1；建议 2–3）。</param>
        /// <returns>至少一张图集上传成功返回 true。</returns>
        /// <remarks>
        /// 每张图集 16×16 格 × 80px，约 6.5 MB 显存；倍率越多显存与上传时间越高。
        /// 日常界面 1x/2x 足够，标题用 3x 已能覆盖 FontScale=3。
        /// </remarks>
        bool SetSystemFont(const IGuiFontFace* face, Int32 maxScale = 2)
        {
            if (gpuDevice == nullptr || face == nullptr) { return false; }
            const Int32 limit = maxScale < 1 ? 1 : (maxScale > 4 ? 4 : maxScale);
            std::vector<GuiGlyphAtlas::Ptr> built;
            std::vector<Graphics::Ref<Graphics::ITexture>> textures;
            for (Int32 scale = 1; scale <= limit; ++scale)
            {
                auto atlas = Memory::MakeShared<GuiGlyphAtlas>(face, 80, 16, 16, scale);
                const Graphics::TextureDesc desc = Graphics::TextureDesc::Texture2D(
                    static_cast<UInt32>(atlas->Width()), static_cast<UInt32>(atlas->Height()),
                    Graphics::Format::Rgba8Unorm);
                Graphics::Ref<Graphics::ITexture> texture =
                    gpuDevice->CreateTexture(desc, atlas->Pixels().Data());
                if (!texture.Get()) { continue; }
                built.push_back(atlas);
                textures.push_back(texture);
            }
            if (built.empty()) { return false; }
            atlasPool = std::move(built);
            atlasTextures = std::move(textures);
            glyphAtlas = atlasPool.front().Get();
            renderer.SetAtlas(atlasTextures.front());
            return true;
        }

        /// <summary>取指定倍率的图集（优先精确，其次更大的倍率）。</summary>
        /// <param name="scale">倍率（≥1）。</param>
        /// <returns>图集指针；未构建时返回默认图集。</returns>
        [[nodiscard]] GuiGlyphAtlas* AtlasForScale(Int32 scale) const noexcept
        {
            GuiGlyphAtlas* best = nullptr;
            Int32 bestScale = 1 << 30;
            for (const auto& atlas : atlasPool)
            {
                const Int32 each = atlas->Scale();
                if (each == scale) { return atlas.Get(); }
                if (each > scale && each < bestScale) { bestScale = each; best = atlas.Get(); }
            }
            return best != nullptr ? best : glyphAtlas;
        }

        /// <summary>已构建的图集数量。</summary>
        [[nodiscard]] SizeType AtlasCount() const noexcept { return atlasPool.size(); }

        /// <summary>把控件树渲染到渲染目标。</summary>
        /// <param name="surface">软件控件树所在的表面。</param>
        /// <param name="target">GPU 渲染目标；空指针时直接返回 false。</param>
        /// <param name="clearColor">清屏色。</param>
        /// <returns>成功返回 true。</returns>
        bool Render(UiSurface& surface, Graphics::ITexture* target,
                    const Graphics::Color& clearColor = Graphics::Color::FromArgb(0xFF202020u))
        {
            if (!IsValid() || target == nullptr) { return false; }
            Graphics::Ui::UiDrawContext context(viewWidth, viewHeight, theme);
            GuiHardwareBackend backend(context, glyphAtlas);
            {
                std::vector<GuiHardwareBackend::AtlasBinding> bindings;
                bindings.reserve(atlasPool.size());
                for (SizeType i = 0; i < atlasPool.size() && i < atlasTextures.size(); ++i)
                {
                    bindings.push_back(GuiHardwareBackend::AtlasBinding{
                        atlasPool[i].Get(), atlasTextures[i].Get()});
                }
                backend.SetAtlasBindings(std::move(bindings));
            }
            backend.SetTextureResolver(
                [this](const UInt32* pixels, Int32 width, Int32 height)
                { return ResolveImage(pixels, width, height); });
            surface.SetBackend(&backend);
            surface.Render();
            surface.SetBackend(nullptr);
            context.Finish();
            return renderer.Render(context, target, clearColor);
        }

        /// <summary>渲染到交换链后台缓冲并呈现。</summary>
        /// <param name="surface">表面。</param>
        /// <param name="swapChain">交换链。</param>
        /// <param name="vsync">是否垂直同步。</param>
        /// <returns>成功返回 true。</returns>
        bool RenderToSwapChain(UiSurface& surface, Graphics::ISwapChain* swapChain,
                               bool vsync = true)
        {
            if (swapChain == nullptr) { return false; }
            if (!Render(surface, swapChain->BackBuffer())) { return false; }
            swapChain->Present(vsync);
            return true;
        }

        /// <summary>清空图像纹理缓存（源像素内容变化后调用）。</summary>
        void ClearImageCache() noexcept { imageCache.Clear(); }

        /// <summary>当前缓存的图像纹理数量。</summary>
        [[nodiscard]] SizeType ImageTextureCount() const noexcept { return imageCache.Count(); }

    private:
        /// <summary>缓存的图像纹理条目。</summary>
        struct CachedImage
        {
            /// <summary>字段 <c>Texture</c>：保存所属类型的状态。</summary>
            Graphics::Ref<Graphics::ITexture> Texture;
            /// <summary>字段 <c>Width</c>：保存所属类型的状态。</summary>
            Int32 Width = 0;
            /// <summary>字段 <c>Height</c>：保存所属类型的状态。</summary>
            Int32 Height = 0;
        };

        /// <summary>按源指针把 CPU 图像上传成纹理并缓存（内容变化需 ClearImageCache）。</summary>
        Graphics::ITexture* ResolveImage(const UInt32* pixels, Int32 width, Int32 height)
        {
            if (gpuDevice == nullptr || pixels == nullptr || width <= 0 || height <= 0)
            {
                return nullptr;
            }
            CachedImage* existing = imageCache.TryGetValue(pixels);
            if (existing != nullptr)
            {
                if (existing->Width == width && existing->Height == height)
                {
                    return existing->Texture.Get();
                }
                imageCache.Remove(pixels);
            }

            const SizeType pixelCount = static_cast<SizeType>(width) * static_cast<SizeType>(height);
            std::vector<UInt8> rgba(pixelCount * 4u, 0);
            for (SizeType i = 0; i < pixelCount; ++i)
            {
                const UInt32 source = pixels[i];
                rgba[i * 4 + 0] = static_cast<UInt8>((source >> 16) & 0xFFu);
                rgba[i * 4 + 1] = static_cast<UInt8>((source >> 8) & 0xFFu);
                rgba[i * 4 + 2] = static_cast<UInt8>(source & 0xFFu);
                rgba[i * 4 + 3] = static_cast<UInt8>((source >> 24) & 0xFFu);
            }
            const Graphics::TextureDesc desc = Graphics::TextureDesc::Texture2D(
                static_cast<UInt32>(width), static_cast<UInt32>(height),
                Graphics::Format::Rgba8Unorm);
            Graphics::Ref<Graphics::ITexture> texture = gpuDevice->CreateTexture(desc, rgba.data());
            if (!texture.Get()) { return nullptr; }

            CachedImage entry;
            entry.Texture = texture;
            entry.Width = width;
            entry.Height = height;
            imageCache.Insert(pixels, entry);
            return texture.Get();
        }

        Graphics::IGraphicsDevice* gpuDevice = nullptr;
        Graphics::Ui::UiRenderer renderer;
        Graphics::Ui::UiTheme theme;
        GuiGlyphAtlas* glyphAtlas = nullptr;
        /// <summary>按倍率预构建的图集（本对象拥有）与已上传纹理。</summary>
        std::vector<GuiGlyphAtlas::Ptr> atlasPool;
        std::vector<Graphics::Ref<Graphics::ITexture>> atlasTextures;
        Float32 viewWidth = 1.0f;
        Float32 viewHeight = 1.0f;
        Collections::Dictionary<const void*, CachedImage> imageCache;
    };
}  // namespace ASL::Gui
