// ============================================================================
//  第 425 批：设计令牌与样式布局字段
//  oracle：间距/圆角刻度按边界钳制、紧凑/舒适预设值正确；
//  样式表可以设置 Margin/MinWidth/MinHeight/对齐并使布局失效。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiThemes.h"

static void TestRound425()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体425 / 设计令牌刻度");
    {
        const ThemeTokens tokens;
        CHECK(tokens.Spacing(0) == 2);
        CHECK(tokens.Spacing(2) == 8);
        CHECK(tokens.Spacing(4) == 24);
        CHECK(tokens.Spacing(-1) == 2);    // 下界钳制
        CHECK(tokens.Spacing(99) == 24);   // 上界钳制
        CHECK(tokens.Radius(0) == 4);
        CHECK(tokens.Radius(1) == 8);
        CHECK(tokens.Radius(2) == 14);
        CHECK(tokens.Radius(5) == 14);

        const ThemeTokens compact = ThemeTokens::Compact();
        CHECK(compact.Spacing(4) == 18);
        CHECK(compact.Radius(2) == 10);
        const ThemeTokens comfortable = ThemeTokens::Comfortable();
        CHECK(comfortable.Spacing(3) == 20);
        CHECK(comfortable.Radius(2) == 18);
    }

    CHECK_SECTION("本体425 / 样式布局字段");
    {
        UiSurface surface(200, 100);
        auto* panel = new StackPanel();
        auto* child = new Border();
        child->StyleKey = String("panel");
        panel->AddChild(child);

        StyleSheet sheet;
        StyleRule rule;
        rule.Selector.Key = String("panel");
        rule.Setters.HasMargin = true;
        rule.Setters.Margin = UiThickness(5, 6, 7, 8);
        rule.Setters.HasMinWidth = true;
        rule.Setters.MinWidth = 140;
        rule.Setters.HasMinHeight = true;
        rule.Setters.MinHeight = 30;
        rule.Setters.HasHorizontalAlignment = true;
        rule.Setters.HorizontalAlignment = UiHorizontalAlignment::Center;
        rule.Setters.HasVerticalAlignment = true;
        rule.Setters.VerticalAlignment = UiVerticalAlignment::Top;
        sheet.Add(rule);

        sheet.Apply(*child);
        CHECK(child->Margin.Left == 5);
        CHECK(child->Margin.Right == 7);
        CHECK(child->MinWidth == 140);
        CHECK(child->MinHeight == 30);
        CHECK(child->HorizontalAlignment == UiHorizontalAlignment::Center);
        CHECK(child->VerticalAlignment == UiVerticalAlignment::Top);
        CHECK(child->IsLayoutDirty());

        surface.SetRoot(panel);
        surface.Render();
        // 槽位宽 = MinWidth 140 + 水平边距 12 = 152（居中 → x=24），
        // finalRect 再扣掉外边距，所以内容宽 140、起点 24+5=29。
        CHECK(child->GetFinalRect().Width == 140);
        CHECK(child->GetFinalRect().X == 29);
    }
}
