// ============================================================================
//  第 469 批：GPU 多尺寸字形图集
//  oracle：按倍率挑选图集（精确优先、其次更大）、绘制时不再拉伸几何、
//  图集切换会分批（SetTexture）。
// ============================================================================
#include "../ASL/Gui/GuiHardware.h"

static void TestRound469()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体469 / 图集按倍率选择");
    {
        auto face = SystemFontFace::Load(String("Segoe UI"), 12.0f);
        CHECK(face.Get() != nullptr);
        if (face.Get() == nullptr) { return; }

        GuiGlyphAtlas one(face.Get(), 80, 16, 16, 1);
        GuiGlyphAtlas two(face.Get(), 80, 16, 16, 2);
        GuiGlyphAtlas three(face.Get(), 80, 16, 16, 3);
        CHECK(one.Scale() == 1);
        CHECK(two.Scale() == 2);
        CHECK(three.Scale() == 3);

        Graphics::Ui::UiDrawContext context(64, 64, Graphics::Ui::UiTheme{});
        GuiHardwareBackend backend(context);
        backend.SetAtlasBindings({
            {&one, nullptr}, {&two, nullptr}, {&three, nullptr}});

        CHECK(backend.SelectAtlas(1) == &one);
        CHECK(backend.SelectAtlas(2) == &two);
        CHECK(backend.SelectAtlas(3) == &three);
        CHECK(backend.SelectAtlas(4) == &three);   // 没有 4x，退回最大的 3x
        CHECK(backend.SelectAtlas(0) == &one);     // 非法倍率按 1x 处理
    }

    CHECK_SECTION("本体469 / 2x 图集不再拉伸几何");
    {
        auto face = SystemFontFace::Load(String("Segoe UI"), 12.0f);
        if (face.Get() == nullptr) { return; }
        GuiGlyphAtlas one(face.Get(), 80, 16, 16, 1);
        GuiGlyphAtlas two(face.Get(), 80, 16, 16, 2);

        // 1x 图集 + scale=1
        Graphics::Ui::UiDrawContext small(128, 64, Graphics::Ui::UiTheme{});
        GuiHardwareBackend smallBackend(small, &one);
        const Int32 penSmall = smallBackend.DrawText(
            StringView("Hello"), 0, 0, Drawing::Color::White, 1);

        // 2x 图集 + scale=2：字形本身就是 24px，四边形宽度应等于字形像素
        Graphics::Ui::UiDrawContext large(128, 64, Graphics::Ui::UiTheme{});
        GuiHardwareBackend largeBackend(large);
        largeBackend.SetAtlasBindings({{&one, nullptr}, {&two, nullptr}});
        const Int32 penLarge = largeBackend.DrawText(
            StringView("Hello"), 0, 0, Drawing::Color::White, 2);

        CHECK(penSmall > 0);
        CHECK(penLarge >= penSmall * 2 - 4);
        CHECK(penLarge <= penSmall * 2 + 4);

        // 顶点中的四边形宽度：2x 图集下不应是 1x 字形 × 2 的拉伸结果
        IGuiFontFace::Glyph glyphOne;
        IGuiFontFace::Glyph glyphTwo;
        CHECK(one.FaceForScale(2)->GetGlyph('H', glyphTwo));
        CHECK(face->GetGlyph('H', glyphOne));
        large.Finish();
        const auto& vertices = large.Vertices();
        CHECK(!vertices.empty());
        if (!vertices.empty() && vertices.size() >= 4)
        {
            const Float32 quadWidth = vertices[1].X - vertices[0].X;
            CHECK(quadWidth > 0.0f);
            // 四边形宽度应接近 2x 字形宽度（而不是 1x 宽度）
            CHECK(quadWidth >= static_cast<Float32>(glyphTwo.Width) - 1.0f);
            CHECK(quadWidth <= static_cast<Float32>(glyphTwo.Width) + 1.0f);
            CHECK(quadWidth > static_cast<Float32>(glyphOne.Width));
        }
    }

    CHECK_SECTION("本体469 / 无多图集时保持旧行为");
    {
        auto face = SystemFontFace::Load(String("Segoe UI"), 12.0f);
        if (face.Get() == nullptr) { return; }
        GuiGlyphAtlas one(face.Get(), 80, 16, 16, 1);
        Graphics::Ui::UiDrawContext context(64, 64, Graphics::Ui::UiTheme{});
        GuiHardwareBackend backend(context, &one);

        // 只有一张 1x 图集：scale=2 仍按几何放大（兼容旧调用方）
        CHECK(backend.SelectAtlas(2) == &one);
        IGuiFontFace::Glyph glyph;
        CHECK(face->GetGlyph('A', glyph));
        const Int32 pen = backend.DrawText(StringView("A"), 0, 0,
                                           Drawing::Color::White, 2);
        CHECK(pen > glyph.Advance);
    }
}
