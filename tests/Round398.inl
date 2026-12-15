// ============================================================================
//  第 398 批：系统字体 + GUI 硬件渲染
//  检查点：系统字体发现/加载（含 TTC 容器）、Unicode 字形覆盖度、
//  软件控件树使用系统字体、GPU 后端录制、D3D11 离屏渲染回读。
// ============================================================================
#include "../ASL/Gui/GuiSystemFont.h"
#include "../ASL/Gui/GuiHardware.h"
#include "../ASL/Graphics/Direct3D11/D3D11Backend.h"

#include <cstddef>

static void TestRound398()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体398 / UTF-8 码点解码");
    {
        SizeType consumed = 0;
        CHECK(DecodeUtf8CodePoint(StringView("A"), consumed) == 0x41u);
        CHECK(consumed == 1);
        CHECK(DecodeUtf8CodePoint(StringView("中"), consumed) == 0x4E2Du);
        CHECK(consumed == 3);
        CHECK(DecodeUtf8CodePoint(StringView("\xF0\x9F\x98\x80"), consumed) == 0x1F600u);
        CHECK(consumed == 4);
        CHECK(DecodeUtf8CodePoint(StringView("\xE4\xB8"), consumed) == 0xFFFDu);
        CHECK(consumed == 1);
    }

    CHECK_SECTION("本体398 / 系统字体发现");
    {
        const auto directories = SystemFontCatalog::FontDirectories();
        CHECK(!directories.IsEmpty());
        const auto fonts = SystemFontCatalog::Installed();
#if ASL_PLATFORM_WINDOWS
        CHECK(fonts.Count() > 0);
        bool hasArial = false;
        for (const SystemFontEntry& entry : fonts)
        {
            if (entry.Family == String("arial")) { hasArial = true; }
        }
        CHECK(hasArial);
        CHECK(!SystemFontCatalog::Resolve(String("Arial")).IsEmpty());
#endif
    }

    CHECK_SECTION("本体398 / TrueType 与 TTC 容器");
    {
        auto arial = SystemFontFace::Load(String("Arial"), 12.0f);
#if ASL_PLATFORM_WINDOWS
        CHECK(arial.Get() != nullptr);
#endif
        if (arial.Get() != nullptr)
        {
            CHECK(arial->Ascent() > 0);
            CHECK(arial->LineHeight() >= static_cast<Int32>(arial->PixelSize()));
            IGuiFontFace::Glyph glyph;
            CHECK(arial->GetGlyph(0x41u, glyph));
            CHECK(glyph.Width > 0);
            CHECK(glyph.Height > 0);
            CHECK(glyph.Advance > 0);
            CHECK(glyph.Coverage != nullptr);
        }

        // 微软雅黑是 TTC 容器；TrueTypeFont 需按首个字体目录的基址解析表偏移
        auto yahei = SystemFontFace::Load(String("Microsoft YaHei"), 14.0f);
        if (yahei.Get() != nullptr)
        {
            IGuiFontFace::Glyph glyph;
            CHECK(yahei->GetGlyph(0x4E2Du, glyph));   // 中
            CHECK(glyph.Width > 0);
            CHECK(glyph.Advance > 0);
        }
    }

    CHECK_SECTION("本体398 / 软件渲染使用系统字体");
    {
        auto face = SystemFontFace::Load(String("Arial"), 12.0f);
        if (face.Get() != nullptr)
        {
            UiSurface system(320, 60);
            RenderContext systemContext(system.Frame(), face.Get());
            systemContext.DrawText(StringView("SystemFont ABC"), 4, 4,
                                   Drawing::Color::FromArgb(0xFFFFFFFFu));

            UiSurface builtin(320, 60);
            RenderContext builtinContext(builtin.Frame());
            builtinContext.DrawText(StringView("SystemFont ABC"), 4, 4,
                                    Drawing::Color::FromArgb(0xFFFFFFFFu));

            int systemPixels = 0;
            int builtinPixels = 0;
            for (SizeType y = 0; y < system.Frame().Height(); ++y)
            {
                for (SizeType x = 0; x < system.Frame().Width(); ++x)
                {
                    if (system.Frame().Row(y)[x] != 0xFF202020u) { ++systemPixels; }
                    if (builtin.Frame().Row(y)[x] != 0xFF202020u) { ++builtinPixels; }
                }
            }
            // 系统字体 12pt 的字号远大于内嵌 5x7 点阵，覆盖面积应明显更多
            CHECK(systemPixels > builtinPixels);
        }
    }

    CHECK_SECTION("本体398 / 字形图集与 GPU 录制");
    {
        auto face = SystemFontFace::Load(String("Arial"), 12.0f);
        if (face.Get() != nullptr)
        {
            GuiGlyphAtlas atlas(face.Get(), 48, 8, 8);
            GuiGlyphAtlas::Glyph glyph;
            CHECK(atlas.Get(0x41u, glyph));
            CHECK(glyph.U1 > glyph.U0);
            CHECK(glyph.V1 > glyph.V0);
            CHECK(glyph.U0 >= 0.0f && glyph.U1 <= 1.0f);
            CHECK(glyph.V0 >= 0.0f && glyph.V1 <= 1.0f);

            UiSurface surface(320, 200);
            auto* panel = new StackPanel();
            auto* text = new TextBlock();
            text->Text = String("Hello GPU");
            text->DesiredWidth = 200;
            text->DesiredHeight = 30;
            panel->AddChild(text);
            auto* button = new Button();
            button->Text = String("OK");
            button->DesiredWidth = 100;
            button->DesiredHeight = 30;
            panel->AddChild(button);
            surface.SetRoot(panel);

            Graphics::Ui::UiDrawContext context(320.0f, 200.0f, Graphics::Ui::UiTheme());
            GuiHardwareBackend backend(context, &atlas);
            surface.SetBackend(&backend);
            surface.Render();
            surface.SetBackend(nullptr);
            context.Finish();
            CHECK(!context.Vertices().empty());
            CHECK(context.Indices().size() >= 6);
            CHECK(!context.Commands().empty());
        }
    }

    CHECK_SECTION("本体398 / D3D11 离屏硬件渲染");
    {
        Graphics::DeviceCreateOptions options;
        options.PreferHardware = false;    // WARP：无独显环境也能跑
        auto device = Graphics::Direct3D11::CreateD3D11Device(options);
        if (device.Get() != nullptr)
        {
            // 显式作用域：先释放渲染目标/宿主，再释放设备，避免后端资源悬垂
            bool rendered = false;
            bool hasContent = false;
            {
                UiSurface surface(160, 120);
                auto* panel = new StackPanel();
                auto* button = new Button();
                button->Text = String("OK");
                button->DesiredWidth = 80;
                button->DesiredHeight = 30;
                panel->AddChild(button);
                surface.SetRoot(panel);

                GuiHardwareSurface host(device.Get(), 160, 120);
                CHECK(host.IsValid());
                auto target = device->CreateTexture(Graphics::TextureDesc::Texture2D(
                    160, 120, Graphics::Format::Rgba8Unorm, Graphics::TextureKind::RenderTarget));
                CHECK(target.Get() != nullptr);
                if (target.Get() != nullptr)
                {
                    rendered = host.Render(surface, target.Get());
                    std::vector<UInt8> pixels;
                    if (device->ReadTexture(target.Get(), pixels))
                    {
                        for (std::size_t i = 0; i < pixels.size(); i += 4)
                        {
                            if (pixels[i] != 32 || pixels[i + 1] != 32 || pixels[i + 2] != 32)
                            {
                                hasContent = true;
                                break;
                            }
                        }
                    }
                }
            }
            CHECK(rendered);
            CHECK(hasContent);
        }
    }
}
