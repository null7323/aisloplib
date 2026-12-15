// ============================================================================
//  第 477 批：High DPI 字体适配、Hyperlink、属性补齐与动画 tick
//  oracle：2x 表面上控件字体换成设备变体（墨迹近 2 倍）；Hyperlink 可点击/回车；
//  IsChecked/Placeholder/Header 等 XAML 属性；UiSurface::Tick 收敛水波纹。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Gui/GuiWpfEssentials.h"
#include "../ASL/Gui/GuiXaml.h"

namespace
{
    Int32 InkHeight(ASL::Gui::UiSurface& surface)
    {
        Int32 top = -1;
        Int32 bottom = -1;
        for (Int32 y = 0; y < static_cast<Int32>(surface.Frame().Height()); ++y)
        {
            const UInt32* row = surface.Frame().Row(static_cast<SizeType>(y));
            bool ink = false;
            for (Int32 x = 0; x < static_cast<Int32>(surface.Frame().Width()); ++x)
            {
                if ((row[static_cast<SizeType>(x)] & 0xFFu) > 160u) { ink = true; break; }
            }
            if (ink)
            {
                if (top < 0) { top = y; }
                bottom = y;
            }
        }
        return (top >= 0) ? bottom - top + 1 : 0;
    }
}

static void TestRound477()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体477 / High DPI 控件字体");
    {
        auto renderAt = [](Float32 scale)
        {
            UiSurface surface(200, 120, scale);
            surface.SetFontFace(FontService::DefaultFace());
            auto* text = new TextBlock();
            text->Text = String("Hxg");
            text->FontSize = 12.0f;
            text->Foreground = Drawing::Color::White;
            // 直接解析字体：与 XAML FontSize 走同一路径
            auto face = FontService::Load(String("Segoe UI"), 12.0f, Drawing::FontStyle::Regular);
            text->FontOverride = face.Get();
            surface.SetRoot(text);
            surface.Render();
            return InkHeight(surface);
        };
        const Int32 oneX = renderAt(1.0f);
        const Int32 twoX = renderAt(2.0f);
        CHECK(oneX > 0);
        CHECK(twoX >= oneX * 3 / 2);   // 2x 表面必须接近两倍，而不是原尺寸
        CHECK(twoX <= oneX * 2 + 6);
    }

    CHECK_SECTION("本体477 / Hyperlink");
    {
        auto* link = new Hyperlink();
        link->Text = String("打开文档");
        Int32 navigations = 0;
        link->Navigate.Add([&navigations](Hyperlink&) { ++navigations; });
        link->Measure(UiSize(200, 40));
        CHECK(link->GetDesiredSize().Width > 0);
        CHECK(link->IsFocusable());

        link->Arrange(UiRect(0, 0, 120, 24));
        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(10, 10);
        CHECK(link->OnMousePressed(press));
        CHECK(navigations == 1);

        KeyEventArgs enter;
        enter.Key = UiKey::Enter;
        CHECK(link->OnKeyPressed(enter));
        CHECK(navigations == 2);

        const GuiTheme theme = GuiTheme::FluentLight();
        Border root;
        root.AddChild(link);
        theme.Apply(root);
        CHECK(link->LinkColor == theme.Palette.Accent);
    }

    CHECK_SECTION("本体477 / 常用属性补齐");
    {
        XamlContext context;
        UiSurface surface(320, 200);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <TextBox Placeholder=\"请输入\" IsReadOnly=\"True\" MaxLength=\"12\" Tag=\"user\"/>"
            "  <CheckBox IsChecked=\"True\" Content=\"同意\"/>"
            "  <TabControl>"
            "    <TabItem Header=\"第一页\"/>"
            "  </TabControl>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 3);
        if (root == nullptr) { return; }
        auto* box = dynamic_cast<TextBox*>(root->GetChildAt(0));
        auto* check = dynamic_cast<CheckBox*>(root->GetChildAt(1));
        auto* tabs = dynamic_cast<TabControl*>(root->GetChildAt(2));
        CHECK(box != nullptr);
        if (box != nullptr)
        {
            CHECK(box->Placeholder == String("请输入"));
            CHECK(box->IsReadOnly);
            CHECK(box->MaxLength == 12u);
            CHECK(box->Tag == String("user"));
        }
        CHECK(check != nullptr && check->IsChecked);
        CHECK(tabs != nullptr && tabs->TabCount() == 1);
        if (tabs != nullptr && tabs->TabCount() == 1)
        {
            CHECK(tabs->GetTab(0)->Header == String("第一页"));
        }
    }

    CHECK_SECTION("本体477 / 动画 tick 收敛水波纹");
    {
        Button button;
        button.Text = String("R");
        button.RippleDurationMs = 300;
        const Int64 now = Button::RippleNowMs();
        button.StartRipple(UiPoint(4, 4), now);
        CHECK(button.IsRippleActive(now + 10));
        button.TickTree(now + 1000);
        CHECK(!button.IsRippleActive(now + 10));
    }
}
