// ============================================================================
//  第 597 批：ContentDialog 模态对话框
//  oracle：Show/Hide 结果、按钮点击/键盘触发、遮罩像素、XAML 文本与内容映射。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound597()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体597 / 显示与结果");
    {
        ContentDialog dialog;
        dialog.Title = String("确认");
        dialog.Arrange(UiRect(0, 0, 600, 400));
        CHECK(!dialog.IsOpen);
        CHECK(dialog.HitTest(UiPoint(300, 200)) == nullptr);
        dialog.Show();
        CHECK(dialog.IsOpen);
        CHECK(dialog.Result == ContentDialog::DialogResult::None);
        CHECK(dialog.HitTest(UiPoint(10, 10)) == &dialog);   // 模态吞事件
        CHECK(dialog.PanelRect().X == 100 &&
              dialog.PanelRect().Width == 400);
        const UiRect primary = dialog.ButtonRect(0);
        CHECK(primary.Width > 0 && primary.Height > 0);
    }

    CHECK_SECTION("本体597 / 按钮点击与关闭通知");
    {
        ContentDialog dialog;
        dialog.Arrange(UiRect(0, 0, 500, 300));
        dialog.Show();
        Int32 primaryCount = 0;
        ContentDialog::DialogResult closed = ContentDialog::DialogResult::None;
        (void)dialog.PrimaryButtonClick.Add([&primaryCount](ContentDialog&)
        { ++primaryCount; });
        (void)dialog.Closed.Add([&closed](ContentDialog&, ContentDialog::DialogResult r)
        { closed = r; });

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(dialog.ButtonRect(0).X + 2,
                                 dialog.ButtonRect(0).Y + 2);
        CHECK(dialog.OnMousePressed(press));
        CHECK(primaryCount == 1);
        CHECK(closed == ContentDialog::DialogResult::Primary);
        CHECK(!dialog.IsOpen);

        dialog.Show();
        KeyEventArgs escape;
        escape.Key = UiKey::Escape;
        CHECK(dialog.OnKeyPressed(escape));
        CHECK(closed == ContentDialog::DialogResult::Close);
        dialog.Show();
        KeyEventArgs enter;
        enter.Key = UiKey::Enter;
        CHECK(dialog.OnKeyPressed(enter));
        CHECK(closed == ContentDialog::DialogResult::Primary);
    }

    CHECK_SECTION("本体597 / 遮罩渲染");
    {
        auto* dialog = new ContentDialog();
        dialog->Title = String("标题");
        UiSurface surface(200, 120);
        surface.SetRoot(dialog);
        dialog->Show();
        dialog->Arrange(UiRect(0, 0, 200, 120));
        surface.Render();
        // 遮罩与底色混合后的像素偏暗（不依赖具体混合公式）
        CHECK((surface.Frame().Row(2)[2] & 0xFFu) < 0x80u);
    }

    CHECK_SECTION("本体597 / XAML 映射");
    {
        XamlContext context;
        UiSurface surface(500, 300);
        CHECK(XamlLoader::Apply(String(
            "<ContentDialog Title=\"提示\" IsOpen=\"True\""
            "  PrimaryButtonText=\"好的\" SecondaryButtonText=\"取消\""
            "  CloseButtonText=\"关闭\">"
            "  <TextBlock Text=\"正文\"/>"
            "</ContentDialog>"), surface, context));
        CHECK(!context.HasErrors());
        auto* dialog = dynamic_cast<ContentDialog*>(surface.GetRoot());
        CHECK(dialog != nullptr);
        if (dialog == nullptr) { return; }
        CHECK(dialog->Title == String("提示"));
        CHECK(dialog->PrimaryButtonText == String("好的"));
        CHECK(dialog->CloseButtonText == String("关闭"));
        CHECK(dialog->IsOpen);
        CHECK(dialog->Content() != nullptr);
    }
}
