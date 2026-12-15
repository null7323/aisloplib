// ============================================================================
//  第 474 批：补齐 WPF 基础控件（Label / Separator / StatusBar）
//  oracle：Content/Text 属性、Measure/OnRender、主题钩子、XAML 工厂与挂载。
// ============================================================================
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Gui/GuiWpfEssentials.h"
#include "../ASL/Gui/GuiXaml.h"

static void TestRound474()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体474 / Label");
    {
        auto* label = new Label();
        label->Content = String("Hello Label");
        label->FontScale = 2;
        Border root;
        root.AddChild(label);
        const GuiTheme theme = GuiTheme::FluentLight();
        theme.Apply(root);

        CHECK(label->GetTypeName() != nullptr);
        CHECK(String(label->GetTypeName()) == String("Label"));
        CHECK(label->GetAutomationName() == label->Content);
        CHECK(label->Foreground == theme.Palette.TextPrimary);
        label->Measure(UiSize(400, 100));
        CHECK(label->GetDesiredSize().Width > 0);
        CHECK(label->GetDesiredSize().Height > 0);

        UiSurface surface(300, 80);
        surface.SetFontFace(FontService::DefaultFace());
        // 不能把 root 已接管的 label 再交给 surface（双重释放）
        auto* renderLabel = new Label();
        renderLabel->Content = String("Hello Label");
        renderLabel->FontScale = 2;
        renderLabel->Foreground = Drawing::Color::White;
        surface.SetRoot(renderLabel);
        surface.Render();
        const auto& frame = surface.Frame();
        bool hasInk = false;
        for (SizeType y = 0; y < frame.Height(); ++y)
        {
            const UInt32* row = frame.Row(y);
            for (SizeType x = 0; x < frame.Width(); ++x)
            {
                if ((row[x] & 0xFFu) > 200u) { hasInk = true; }
            }
        }
        CHECK(hasInk);
    }

    CHECK_SECTION("本体474 / Separator");
    {
        auto* horizontal = new Separator();
        horizontal->Brush = Drawing::Color::FromArgb(0xFFFF0000u);
        horizontal->Measure(UiSize(100, 50));
        CHECK(horizontal->GetDesiredSize().Height >= 1);

        UiSurface surface(100, 20);
        surface.SetRoot(horizontal);
        surface.Render();
        const auto& frame = surface.Frame();
        bool hasRed = false;
        for (SizeType y = 0; y < frame.Height() && !hasRed; ++y)
        {
            const UInt32* row = frame.Row(y);
            for (SizeType x = 0; x < frame.Width(); ++x)
            {
                if (row[x] == 0xFFFF0000u) { hasRed = true; break; }
            }
        }
        CHECK(hasRed);

        Separator vertical;
        vertical.Orientation = UiOrientation::Vertical;
        vertical.Measure(UiSize(100, 50));
        CHECK(vertical.GetDesiredSize().Width >= 1);
    }

    CHECK_SECTION("本体474 / XAML 工厂与挂载");
    {
        XamlContext context;
        UiSurface surface(320, 160);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Label Content=\"姓名\"/>"
            "  <Separator/>"
            "  <StatusBar>"
            "    <StatusBarItem Text=\"就绪\"/>"
            "    <StatusBarItem Text=\"100%\"/>"
            "  </StatusBar>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 3);
        if (root == nullptr) { return; }
        auto* label = dynamic_cast<Label*>(root->GetChildAt(0));
        auto* separator = dynamic_cast<Separator*>(root->GetChildAt(1));
        auto* status = dynamic_cast<StatusBar*>(root->GetChildAt(2));
        CHECK(label != nullptr && label->Content == String("姓名"));
        CHECK(separator != nullptr);
        CHECK(status != nullptr && status->ChildCount() == 2);
        if (status == nullptr) { return; }
        auto* first = dynamic_cast<StatusBarItem*>(status->GetChildAt(0));
        CHECK(first != nullptr && first->Text == String("就绪"));
    }

    CHECK_SECTION("本体474 / 状态栏主题");
    {
        const GuiTheme theme = GuiTheme::FluentDark();
        auto* status = new StatusBar();
        auto* item = new StatusBarItem();
        item->Text = String("OK");
        status->AddItem(item);
        Border root;
        root.AddChild(status);
        theme.Apply(root);
        // 主题把 SurfaceAlt 作为控件的通用次级表面传入
        CHECK(status->Background == theme.Palette.SurfaceAlt);
        CHECK(status->BorderBrush == theme.Palette.Border);
        CHECK(item->Foreground == theme.Palette.TextPrimary);
    }
}
