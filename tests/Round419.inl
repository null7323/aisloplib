// ============================================================================
//  第 419 批：无障碍树增强（自动名称 / 禁用·焦点·离屏 / namedOnly / 反查）
//  oracle：可见元素前序生成节点；Hidden/Collapsed 子树跳过；名称优先
//  AutomationName，其次控件文本；IsEnabled 沿祖先链传播；焦点与离屏标记正确。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiBinding.h"

namespace
{
    ASL::Gui::AccessibilityNode* FindNode(
        ASL::Collections::List<ASL::Gui::AccessibilityNode>& nodes,
        ASL::Gui::UiElement* element)
    {
        for (ASL::SizeType index = 0; index < nodes.Count(); ++index)
        {
            if (nodes[index].Element == element) { return &nodes[index]; }
        }
        return nullptr;
    }
}  // namespace

static void TestRound419()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体419 / 节点名称、角色与状态");
    {
        UiSurface surface(240, 160);
        auto* panel = new StackPanel();
        auto* button = new Button();
        button->Text = String("Save");
        button->AutomationName = String("Save document");
        button->AutomationHelpText = String("Ctrl+S");
        auto* textBox = new TextBox();
        textBox->Name = String("email");
        auto* label = new TextBlock();
        label->Text = String("Hello");
        auto* hidden = new Border();
        hidden->SetVisibility(UiVisibility::Hidden);
        auto* hiddenButton = new Button();
        hiddenButton->Text = String("Secret");
        hidden->AddChild(hiddenButton);
        panel->AddChild(button);
        panel->AddChild(textBox);
        panel->AddChild(label);
        panel->AddChild(hidden);
        surface.SetRoot(panel);
        surface.Render();
        surface.SetFocusedElement(textBox);

        Collections::List<AccessibilityNode> nodes =
            AccessibilityTree::Build(*panel, surface.GetFocusedElement());
        CHECK(!nodes.IsEmpty());

        AccessibilityNode* buttonNode = FindNode(nodes, button);
        CHECK(buttonNode != nullptr);
        if (buttonNode != nullptr)
        {
            CHECK(buttonNode->Role == UiRole::Button);
            CHECK(buttonNode->Name == String("Save document"));
            CHECK(buttonNode->Description == String("Ctrl+S"));
            CHECK(buttonNode->Bounds.Width > 0);
            CHECK(buttonNode->IsEnabled);
            CHECK(!buttonNode->IsFocused);
            CHECK(!buttonNode->IsOffscreen);
        }

        AccessibilityNode* editNode = FindNode(nodes, textBox);
        CHECK(editNode != nullptr);
        if (editNode != nullptr)
        {
            CHECK(editNode->Role == UiRole::Edit);
            CHECK(editNode->Name == String("email"));   // 未设置 AutomationName 回退到 Name
            CHECK(editNode->IsFocused);
        }

        AccessibilityNode* labelNode = FindNode(nodes, label);
        CHECK(labelNode != nullptr);
        if (labelNode != nullptr)
        {
            CHECK(labelNode->Role == UiRole::Text);
            CHECK(labelNode->Name == String("Hello"));  // 文本回退
        }

        CHECK(FindNode(nodes, hiddenButton) == nullptr);
        CHECK(FindNode(nodes, hidden) == nullptr);
    }

    CHECK_SECTION("本体419 / namedOnly 与按名反查");
    {
        UiSurface surface(200, 120);
        auto* panel = new StackPanel();
        auto* button = new Button();
        button->Text = String("Run");
        auto* label = new TextBlock();
        label->Text = String("Status");
        panel->AddChild(button);
        panel->AddChild(label);
        surface.SetRoot(panel);
        surface.Render();

        const Collections::List<AccessibilityNode> named =
            AccessibilityTree::Build(*panel, nullptr, true);
        CHECK(named.Count() == 2);
        for (SizeType index = 0; index < named.Count(); ++index)
        {
            CHECK(!named[index].Name.IsEmpty());
        }

        CHECK(AccessibilityTree::FindByName(*panel, StringView("Run")) == button);
        CHECK(AccessibilityTree::FindByName(*panel, StringView("Status")) == label);
        CHECK(AccessibilityTree::FindByName(*panel, StringView("Missing")) == nullptr);
    }

    CHECK_SECTION("本体419 / 禁用沿祖先链传播");
    {
        UiSurface surface(200, 120);
        auto* panel = new StackPanel();
        auto* button = new Button();
        button->Text = String("Apply");
        panel->AddChild(button);
        surface.SetRoot(panel);
        surface.Render();

        panel->SetIsEnabled(false);
        Collections::List<AccessibilityNode> nodes = AccessibilityTree::Build(*panel);
        AccessibilityNode* buttonNode = FindNode(nodes, button);
        CHECK(buttonNode != nullptr);
        if (buttonNode != nullptr)
        {
            CHECK(!buttonNode->IsEnabled);
        }
    }
}
