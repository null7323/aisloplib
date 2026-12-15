// ============================================================================
//  第 405 批：命令、输入绑定与窗口外壳
//  检查点：手势匹配（修饰键必须完全一致）、命令集合增删查、CanExecute 门控、
//  快捷键在 UiSurface 上优先于控件按键、窗口外壳的标题栏/内容/关闭/最大化/拖动、
//  文件对话框过滤器串的格式。
// ============================================================================
#include "../ASL/Gui/GuiWindowFrame.h"
#include "../ASL/Gui/GuiFileDialog.h"

static void TestRound405()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体405 / 手势与命令");
    {
        const KeyGesture plain(UiKey::Space);
        const KeyGesture control(UiKey::Space, GuiModifierKeys::Control);
        CHECK(plain.IsValid());
        CHECK(!KeyGesture().IsValid());
        CHECK(plain.Matches(UiKey::Space, GuiModifierKeys::None));
        CHECK(!plain.Matches(UiKey::Space, GuiModifierKeys::Control));
        CHECK(control.Matches(UiKey::Space, GuiModifierKeys::Control));
        CHECK(!control.Matches(UiKey::Space, GuiModifierKeys::None));
        CHECK(HasModifier(GuiModifierKeys::Control | GuiModifierKeys::Shift,
                          GuiModifierKeys::Control));

        const MouseGesture rightClick{UiMouseButton::Right, GuiModifierKeys::Shift};
        CHECK(rightClick.Matches(UiMouseButton::Right, GuiModifierKeys::Shift));
        CHECK(!rightClick.Matches(UiMouseButton::Right, GuiModifierKeys::None));

        int executions = 0;
        bool allowed = true;
        GuiCommand command(String("save"), [&] { ++executions; }, [&] { return allowed; });
        CHECK(command.Name() == String("save"));
        CHECK(command.CanExecute());
        CHECK(command.Execute());
        CHECK(executions == 1);
        allowed = false;
        CHECK(!command.CanExecute());
        CHECK(!command.Execute());
        CHECK(executions == 1);

        int changed = 0;
        GuiCommand sink;
        const GuiCommand::ChangedToken token =
            sink.AddCanExecuteChangedHandler([&](GuiCommand&) { ++changed; });
        sink.RaiseCanExecuteChanged();
        CHECK(changed == 1);
        CHECK(sink.RemoveCanExecuteChangedHandler(token));
        sink.RaiseCanExecuteChanged();
        CHECK(changed == 1);

        // 无 execute 回调的命令也算可执行（与 ICommand 语义一致）
        GuiCommand empty;
        CHECK(empty.CanExecute());
        CHECK(empty.Execute());
    }

    CHECK_SECTION("本体405 / 绑定集合");
    {
        int saveCount = 0;
        int openCount = 0;
        GuiCommand save(String("save"), [&] { ++saveCount; });
        GuiCommand open(String("open"), [&] { ++openCount; });
        GuiInputBindingCollection bindings;
        bindings.Add(KeyGesture(UiKey::Space, GuiModifierKeys::Control), &save);
        bindings.Add(KeyGesture(UiKey::Space), &open);
        CHECK(bindings.Count() == 2);
        CHECK(bindings.Find(KeyGesture(UiKey::Space, GuiModifierKeys::Control)) == &save);
        CHECK(bindings.Find(KeyGesture(UiKey::Space)) == &open);
        CHECK(bindings.Find(KeyGesture(UiKey::Enter)) == nullptr);

        CHECK(bindings.TryInvoke(UiKey::Space, GuiModifierKeys::Control));
        CHECK(saveCount == 1);
        CHECK(openCount == 0);
        CHECK(bindings.TryInvoke(UiKey::Space, GuiModifierKeys::None));
        CHECK(openCount == 1);
        CHECK(!bindings.TryInvoke(UiKey::Enter, GuiModifierKeys::None));

        // 同一手势重复添加是「替换」而不是叠加
        bindings.Add(KeyGesture(UiKey::Space, GuiModifierKeys::Control), &open);
        CHECK(bindings.Count() == 2);
        CHECK(bindings.Find(KeyGesture(UiKey::Space, GuiModifierKeys::Control)) == &open);

        CHECK(bindings.Remove(KeyGesture(UiKey::Space, GuiModifierKeys::Control)));
        CHECK(!bindings.Remove(KeyGesture(UiKey::Space, GuiModifierKeys::Control)));
        CHECK(bindings.Count() == 1);
        bindings.Clear();
        CHECK(bindings.Count() == 0);
    }

    CHECK_SECTION("本体405 / 快捷键优先于控件");
    {
        int executions = 0;
        GuiCommand command(String("go"), [&] { ++executions; });
        UiSurface surface(200, 120);
        auto* box = new TextBox();
        box->DesiredWidth = 120;
        box->DesiredHeight = 24;
        surface.SetRoot(box);
        surface.AddInputBinding(KeyGesture(UiKey::End, GuiModifierKeys::Control), &command);
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(executions == 1);

        // 没有修饰键时不命中命令，按键继续走焦点路由
        surface.SetInputModifiers(GuiModifierKeys::None);
        (void)surface.HandleKey(UiKey::End, '\0');
        CHECK(executions == 1);

        // 命令不可执行时也不吃掉按键
        bool allowed = false;
        GuiCommand blocked(String("blocked"), [&] { ++executions; }, [&] { return allowed; });
        surface.AddInputBinding(KeyGesture(UiKey::Home, GuiModifierKeys::Control), &blocked);
        surface.SetInputModifiers(GuiModifierKeys::Control);
        (void)surface.HandleKey(UiKey::Home, '\0');
        CHECK(executions == 1);
    }

    CHECK_SECTION("本体405 / 窗口外壳布局");
    {
        UiSurface surface(320, 240);
        auto* panel = new StackPanel();
        auto* frame = new WindowFrame();
        frame->Title = String("Demo");
        frame->TitleBarHeight = 30;
        frame->DesiredWidth = 200;
        frame->DesiredHeight = 120;
        frame->HorizontalAlignment = UiHorizontalAlignment::Left;
        frame->VerticalAlignment = UiVerticalAlignment::Top;
        auto* body = new Border();
        body->Background = Drawing::Color::FromArgb(0xFF204060u);
        frame->SetContent(body);
        panel->AddChild(frame);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(frame->GetFinalRect().Width == 200);
        CHECK(frame->GetFinalRect().Height == 120);
        // 内容排在标题栏之下
        CHECK(body->GetFinalRect().Y == 30);
        CHECK(body->GetFinalRect().Height == 90);
        // 标题栏背景与内容区颜色都应出现
        CHECK(surface.Frame().Row(5)[5] == 0xFF2D2D30u);
        CHECK(surface.Frame().Row(60)[10] == 0xFF204060u);

        // 关闭按钮：点击后折叠并回调
        bool closed = false;
        frame->Closed = [&](WindowFrame&) { closed = true; };
        const Int32 closeX = frame->GetFinalRect().X + frame->GetFinalRect().Width - 16;
        surface.HandleMousePressed(closeX, 15, UiMouseButton::Left);
        surface.HandleMouseReleased(closeX, 15, UiMouseButton::Left);
        CHECK(closed);
        CHECK(frame->Visibility == UiVisibility::Collapsed);
    }

    CHECK_SECTION("本体405 / 最大化与拖动");
    {
        UiSurface surface(400, 300);
        auto* frame = new WindowFrame();
        frame->TitleBarHeight = 30;
        frame->DesiredWidth = 160;
        frame->DesiredHeight = 100;
        frame->HorizontalAlignment = UiHorizontalAlignment::Left;
        frame->VerticalAlignment = UiVerticalAlignment::Top;
        surface.SetRoot(frame);
        surface.Render();

        const UiRect before = frame->GetFinalRect();
        frame->ToggleMaximize();
        CHECK(frame->IsMaximized());
        CHECK(frame->GetFinalRect().Width == 400);
        CHECK(frame->GetFinalRect().Height == 300);
        frame->ToggleMaximize();
        CHECK(!frame->IsMaximized());
        CHECK(frame->GetFinalRect().Width == before.Width);
        CHECK(frame->GetFinalRect().Height == before.Height);

        // 拖动标题栏：按下 (40,10) 移到 (90,40)
        const Int32 originX = frame->GetFinalRect().X;
        const Int32 originY = frame->GetFinalRect().Y;
        surface.HandleMousePressed(40, 10, UiMouseButton::Left);
        surface.HandleMouseMove(90, 40);
        surface.HandleMouseReleased(90, 40, UiMouseButton::Left);
        CHECK(frame->GetFinalRect().X == originX + 50);
        CHECK(frame->GetFinalRect().Y == originY + 30);
    }

    CHECK_SECTION("本体405 / 文件对话框过滤器");
    {
        GuiFileDialog dialog;
        dialog.Title = String("打开文件");
        dialog.AddFilter(String("文本"), String("*.txt;*.md"));
        dialog.AddFilter(String("图片"), String("*.png;*.jpg"));
        const String filter = dialog.BuildFilterString();

        // 两段过滤器 + 结尾双 NUL：每段是 "描述\\0通配\\0"
        SizeType nulCount = 0;
        for (SizeType i = 0; i < filter.Length(); ++i)
        {
            if (filter[i] == '\0') { ++nulCount; }
        }
        CHECK(nulCount == 5);    // 2 段 × 2 + 结尾 1
        CHECK(filter[0] == '\xE6' || filter[0] != '\0');   // 首字节是描述，不是 NUL
        CHECK(filter.Length() > 20);

        GuiFileDialog empty;
        const String defaultFilter = empty.BuildFilterString();
        SizeType defaultNul = 0;
        for (SizeType i = 0; i < defaultFilter.Length(); ++i)
        {
            if (defaultFilter[i] == '\0') { ++defaultNul; }
        }
        CHECK(defaultNul == 3);   // "All files\\0*.*\\0" + 结尾 NUL
    }
}
