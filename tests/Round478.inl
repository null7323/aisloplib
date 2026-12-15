// ============================================================================
//  第 478 批：双向绑定、文件加载便捷接口与帧统计
//  oracle：Mode=TwoWay 的 TextBox 编辑回写视图模型；单向绑定不回写；
//  ApplyFile 自动设置 BasePath；LastTextDraws 反映本帧文本绘制次数。
// ============================================================================
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Gui/GuiXaml.h"

static void TestRound478()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体478 / 双向绑定回写");
    {
        PropertyBag model;
        model.Set(String("Title"), String("初始"), String("Title"));
        XamlContext context;
        context.DataContext = &model;
        UiSurface surface(240, 80);
        CHECK(XamlLoader::Apply(String(
            "<TextBox Text=\"{Binding Title, Mode=TwoWay}\"/>"), surface, context));
        CHECK(!context.HasErrors());
        auto* box = dynamic_cast<TextBox*>(surface.GetRoot());
        CHECK(box != nullptr && box->Text == String("初始"));
        if (box == nullptr) { return; }

        // 控件编辑 → 视图模型
        box->SetText(String("用户输入"));
        String stored;
        CHECK(model.TryGetProperty(StringView("Title"), stored));
        CHECK(stored == String("用户输入"));
        CHECK(box->Text == String("用户输入"));   // 不应被 Refresh 打断

        // 视图模型 → 控件
        model.Set(String("Title"), String("模型更新"), String("Title"));
        CHECK(box->Text == String("模型更新"));
    }

    CHECK_SECTION("本体478 / 单向绑定不回写");
    {
        PropertyBag model;
        model.Set(String("Title"), String("A"), String("Title"));
        XamlContext context;
        context.DataContext = &model;
        UiSurface surface(240, 80);
        CHECK(XamlLoader::Apply(String(
            "<TextBox Text=\"{Binding Title}\"/>"), surface, context));
        auto* box = dynamic_cast<TextBox*>(surface.GetRoot());
        CHECK(box != nullptr);
        if (box == nullptr) { return; }
        box->SetText(String("B"));
        String stored;
        CHECK(model.TryGetProperty(StringView("Title"), stored));
        CHECK(stored == String("A"));
    }

    CHECK_SECTION("本体478 / 文件加载便捷接口");
    {
        const String path = String("build/round478_sample.xaml");
        {
            CHECK(IO::File::WriteAllText(path, String(
                "<StackPanel Spacing=\"4\">"
                "  <TextBlock Text=\"来自文件\"/>"
                "  <Button Text=\"OK\"/>"
                "</StackPanel>")));
        }
        XamlContext context;
        UiSurface surface(240, 120);
        CHECK(XamlLoader::ApplyFile(path, surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 2);
        CHECK(context.BasePath == String("build"));
    }

    CHECK_SECTION("本体478 / 帧统计与填充");
    {
        UiSurface surface(200, 80);
        surface.SetFontFace(FontService::DefaultFace());
        auto* text = new TextBlock();
        text->Text = String("frame stats");
        surface.SetRoot(text);
        surface.Render();
        CHECK(surface.LastTextDraws() >= 1);
        // 背景必须被填充（不是全透明）
        CHECK(surface.Frame().Row(0)[0] == 0xFF202020u);
    }
}
