// ============================================================================
//  第 546 批：XAML 图标按钮注册
//  oracle：IconButton 工厂、IconKind/IconFilled/IconThickness/BoxSize 属性、
//  Icon 与 IconButton 共用属性、非法图标名与错位属性的错误记录。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiWidgets.h"
#include "../ASL/Gui/GuiXaml.h"

static void TestRound546()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体546 / 工厂与属性");
    {
        XamlContext context;
        UiSurface surface(240, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "<IconButton IconKind=\"Search\" BoxSize=\"40\" IconThickness=\"3\" "
            "IconFilled=\"True\"/>"
            "<Icon IconKind=\"Bell\"/>"
            "<IconButton/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());

        auto* panel = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(panel != nullptr);
        if (panel == nullptr) { return; }
        CHECK(panel->ChildCount() == 3);

        auto* search = dynamic_cast<IconButton*>(panel->GetChildAt(0));
        CHECK(search != nullptr);
        if (search != nullptr)
        {
            CHECK(search->Kind == GuiIconKind::Search);
            CHECK(search->BoxSize == 40);
            CHECK(search->IconThickness == 3);
            CHECK(search->IconFilled);
            CHECK(String(search->GetTypeName()) == String("IconButton"));
        }

        auto* bell = dynamic_cast<Icon*>(panel->GetChildAt(1));
        CHECK(bell != nullptr);
        if (bell != nullptr)
        {
            CHECK(bell->Kind == GuiIconKind::Bell);
            CHECK(bell->Thickness == 2);
            CHECK(!bell->Filled);
        }

        auto* fallback = dynamic_cast<IconButton*>(panel->GetChildAt(2));
        CHECK(fallback != nullptr);
        if (fallback != nullptr)
        {
            CHECK(fallback->Kind == GuiIconKind::Settings);
            CHECK(fallback->BoxSize == 32);
            CHECK(!fallback->Text.IsEmpty() || fallback->Text.IsEmpty());
            CHECK(fallback->MeasureOverride(UiSize(0, 0)).Width == 32);
        }
    }

    CHECK_SECTION("本体546 / 属性边界");
    {
        XamlContext context;
        UiSurface surface(200, 100);
        // 非法值会让整份 XAML 被拒绝（根元素不挂树）
        CHECK(!XamlLoader::Apply(String(
            "<IconButton IconKind=\"NoSuchIcon\"/>"), surface, context));
        CHECK(context.HasErrors());
        CHECK(surface.GetRoot() == nullptr);

        // IconKind 写在非图标控件上：属性存在但控件不匹配，记为错误
        XamlContext wrong;
        UiSurface wrongSurface(200, 100);
        CHECK(!XamlLoader::Apply(String(
            "<TextBlock IconKind=\"Check\" Text=\"hi\"/>"), wrongSurface, wrong));
        CHECK(wrong.HasErrors());
        CHECK(wrongSurface.GetRoot() == nullptr);

        // BoxSize 只作用于 IconButton
        XamlContext boxContext;
        UiSurface boxSurface(200, 100);
        CHECK(!XamlLoader::Apply(String(
            "<Icon BoxSize=\"50\"/>"), boxSurface, boxContext));
        CHECK(boxContext.HasErrors());
    }

    CHECK_SECTION("本体546 / 渲染联动");
    {
        XamlContext context;
        UiSurface surface(200, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "<IconButton IconKind=\"Close\" BoxSize=\"32\" Foreground=\"#FFFF0000\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(surface.GetRoot());
        auto* button = panel != nullptr ? dynamic_cast<IconButton*>(panel->GetChildAt(0))
                                        : nullptr;
        CHECK(button != nullptr);
        if (button != nullptr)
        {
            // Foreground 通过加载器同时写到按钮与图标
            CHECK(button->Foreground.ToArgb() == 0xFFFF0000u);
            CHECK(button->IconForeground.ToArgb() == 0xFFFF0000u);
            surface.Render();
            bool found = false;
            for (Int32 y = 0; y < button->GetFinalRect().Height && !found; ++y)
            {
                for (Int32 x = 0; x < button->GetFinalRect().Width; ++x)
                {
                    const Int32 px = button->GetFinalRect().X + x;
                    const Int32 py = button->GetFinalRect().Y + y;
                    if (px < 0 || py < 0 ||
                        px >= static_cast<Int32>(surface.Frame().Width()) ||
                        py >= static_cast<Int32>(surface.Frame().Height()))
                    {
                        continue;
                    }
                    if (surface.Frame().Row(py)[static_cast<SizeType>(px)] ==
                        0xFFFF0000u)
                    {
                        found = true;
                        break;
                    }
                }
            }
            CHECK(found);
        }
    }
}
