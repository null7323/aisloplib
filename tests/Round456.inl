// ============================================================================
//  第 456 批：AutoCompleteTextBox 自动补全
//  oracle：前缀过滤（默认忽略 ASCII 大小写）、上下键移动高亮、Enter 采用、
//  Esc 关闭、无匹配自动收起、可点击建议行、MaxSuggestions 限制与浮层渲染。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInputControls.h"

static void TestRound456()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体456 / 前缀过滤与键盘采用");
    {
        UiSurface surface(240, 120);
        auto* box = new AutoCompleteTextBox();
        box->Suggestions.push_back(String("Apple"));
        box->Suggestions.push_back(String("Apricot"));
        box->Suggestions.push_back(String("Banana"));
        box->Suggestions.push_back(String("Blueberry"));
        box->Suggestions.push_back(String("Cherry"));
        surface.SetRoot(box);
        surface.SetFocusedElement(box);
        box->SetText(String());   // 空文本显示全部候选
        CHECK(box->VisibleCount() == 5);
        CHECK(box->IsDropDownOpen);

        int textChanges = 0;
        String chosen;
        box->TextChanged = [&](AutoCompleteTextBox&) { ++textChanges; };
        box->SuggestionChosen = [&](AutoCompleteTextBox&, const String& value) {
            chosen = value;
        };

        CHECK(surface.HandleKey(UiKey::None, 'a'));
        CHECK(box->Text == String("a"));
        CHECK(box->VisibleCount() == 2);       // Apple / Apricot
        CHECK(box->IsDropDownOpen);
        CHECK(textChanges == 1);

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(box->SelectedSuggestion == 1);
        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(box->Text == String("Apricot"));
        CHECK(!box->IsDropDownOpen);
        CHECK(chosen == String("Apricot"));
        CHECK(textChanges == 2);
    }

    CHECK_SECTION("本体456 / 大小写与无匹配收起");
    {
        UiSurface surface(240, 120);
        auto* box = new AutoCompleteTextBox();
        box->Suggestions.push_back(String("Apple"));
        box->Suggestions.push_back(String("Apricot"));
        box->Suggestions.push_back(String("Banana"));
        box->Suggestions.push_back(String("Blueberry"));
        surface.SetRoot(box);
        surface.SetFocusedElement(box);
        box->SetText(String());

        CHECK(surface.HandleKey(UiKey::None, 'B'));
        CHECK(box->VisibleCount() == 2);       // Banana / Blueberry
        CHECK(box->VisibleSuggestion(0) == String("Banana"));
        CHECK(box->VisibleSuggestion(1) == String("Blueberry"));

        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(box->VisibleCount() == 0);
        CHECK(!box->IsDropDownOpen);

        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(box->Text == String("B"));
        CHECK(box->VisibleCount() == 2);
        CHECK(box->IsDropDownOpen);

        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(!box->IsDropDownOpen);
        CHECK(box->Text == String("B"));
    }

    CHECK_SECTION("本体456 / 鼠标点击建议行");
    {
        UiSurface surface(240, 120);
        auto* box = new AutoCompleteTextBox();
        box->Suggestions.push_back(String("Apple"));
        box->Suggestions.push_back(String("Apricot"));
        box->Suggestions.push_back(String("Banana"));
        surface.SetRoot(box);
        surface.SetFocusedElement(box);
        box->SetText(String());
        surface.Render();

        const UiRect row = box->GetRowRect(1);
        CHECK(row.Width > 0 && row.Height > 0);
        CHECK(surface.HandleMousePressed(row.X + 4, row.Y + 4, UiMouseButton::Left));
        CHECK(box->Text == String("Apricot"));
        CHECK(!box->IsDropDownOpen);
        CHECK(box->GetRowRect(0).Width == 0);   // 收起后行矩形为空

        // 浮层行数受 MaxSuggestions 限制
        box->MaxSuggestions = 2;
        box->SetText(String());
        CHECK(box->VisibleCount() == 2);
        CHECK(box->GetDropDownRect().Height == 2 * GuiFont::LineHeight);
        CHECK(box->GetRowRect(2).Width == 0);
    }

    CHECK_SECTION("本体456 / 渲染与焦点");
    {
        UiSurface surface(240, 120);
        auto* panel = new StackPanel();
        auto* box = new AutoCompleteTextBox();
        box->Suggestions.push_back(String("Apple"));
        box->Suggestions.push_back(String("Apricot"));
        panel->AddChild(box);
        surface.SetRoot(panel);
        surface.SetFocusedElement(box);
        // 第 432 批引入的键盘焦点虚线框 inset=2 恰好盖住 (2,2)；
        // 这里只验证输入区底色与浮层，关掉焦点视觉避免依赖虚线框几何。
        box->ShowFocusVisual = false;
        box->SetText(String());
        surface.Render();

        CHECK(box->HasFocus);
        CHECK(box->BorderBrush == box->FocusBorder);

        const UiRect drop = box->GetDropDownRect();
        CHECK(surface.Frame().Row(2)[2] == 0xFFFFFFFFu);   // 输入区白底
        CHECK(drop.Width > 0 && drop.Height > 0);
        CHECK(surface.Frame().Row(drop.Y + 2)[2] == 0xFFEDEDEDu);  // 高亮行
        CHECK(surface.Frame().Row(drop.Y + GuiFont::LineHeight + 2)[2] ==
              0xFFFFFFFFu);                                        // 非高亮行

        surface.SetFocusedElement(nullptr);
        CHECK(!box->HasFocus);
        CHECK(box->BorderBrush != box->FocusBorder);
    }

    CHECK_SECTION("本体456 / 区分大小写");
    {
        UiSurface surface(240, 120);
        auto* box = new AutoCompleteTextBox();
        box->Suggestions.push_back(String("Apple"));
        box->Suggestions.push_back(String("apricot"));
        box->CaseSensitive = true;
        surface.SetRoot(box);
        box->SetText(String("a"));
        CHECK(box->VisibleCount() == 1);       // 只有小写 apricot
        CHECK(box->VisibleSuggestion(0) == String("apricot"));

        box->CaseSensitive = false;
        box->SetText(String("A"));
        CHECK(box->VisibleCount() == 2);
    }
}
