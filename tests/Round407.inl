// ============================================================================
//  第 407 批：拖放
//  检查点：开始条件、阈值、目标查找（含祖先 AllowDrop）、Enter/Over/Leave 次数、
//  Drop 效果与数据、非目标与 Esc 取消、拖拽提示的像素输出、效果名与求交。
// ============================================================================
#include "../ASL/Gui/GuiDragDrop.h"

namespace
{
    /// <summary>记录拖放事件的放置区。</summary>
    class TestDropZone final : public ASL::Gui::Panel
    {
    public:
        TestDropZone()
        {
            AllowDrop = true;
            Background = ASL::Drawing::Color::FromArgb(0xFF225522u);
            DesiredWidth = 100;
            DesiredHeight = 60;
            HorizontalAlignment = ASL::Gui::UiHorizontalAlignment::Left;
            VerticalAlignment = ASL::Gui::UiVerticalAlignment::Top;
        }

        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TestDropZone"; }

        int Enters = 0;
        int Overs = 0;
        int Leaves = 0;
        ASL::String Dropped;
        ASL::Gui::DragDropEffects AcceptedEffect = ASL::Gui::DragDropEffects::Copy;

        bool OnDragEnter(const ASL::Gui::GuiDragEventArgs& args) override
        {
            (void)args;
            ++Enters;
            return true;
        }

        void OnDragOver(const ASL::Gui::GuiDragEventArgs& args) override
        {
            (void)args;
            ++Overs;
        }

        void OnDragLeave() override { ++Leaves; }

        ASL::Gui::DragDropEffects OnDrop(const ASL::Gui::GuiDragEventArgs& args) override
        {
            Dropped = args.Data != nullptr ? args.Data->Text : ASL::String();
            return AcceptedEffect;
        }
    };
}  // namespace

static void TestRound407()
{
    using namespace ASL;
    using namespace ASL::Gui;
    using namespace ASL::Gui::DragDrop;

    CHECK_SECTION("本体407 / 效果工具");
    {
        CHECK(IsNone(DragDropEffects::None));
        CHECK(!IsNone(DragDropEffects::Copy));
        CHECK(Common(DragDropEffects::Copy | DragDropEffects::Move,
                     DragDropEffects::Move | DragDropEffects::Link) == DragDropEffects::Move);
        CHECK(Name(DragDropEffects::None) == String("None"));
        CHECK(Name(DragDropEffects::Copy) == String("Copy"));
        CHECK(Name(DragDropEffects::Copy | DragDropEffects::Move) == String("Copy|Move"));
        CHECK(HasDragEffect(DragDropEffects::Copy | DragDropEffects::Link, DragDropEffects::Link));
        CHECK(!HasDragEffect(DragDropEffects::Copy, DragDropEffects::Link));
    }

    CHECK_SECTION("本体407 / 开始条件与阈值");
    {
        UiSurface surface(200, 120);
        surface.SetRoot(new StackPanel());
        CHECK(!surface.StartDrag(GuiDragData(), DragDropEffects::Copy));
        CHECK(!surface.StartDrag(MakeText(String("x")), DragDropEffects::None));
        CHECK(!surface.IsDragPending());

        int started = 0;
        surface.DragStarted = [&](const GuiDragEventArgs&) { ++started; };
        surface.HandleMousePressed(10, 10, UiMouseButton::Left);
        CHECK(surface.StartDrag(MakeText(String("hello")), DragDropEffects::Copy));
        CHECK(surface.IsDragPending());
        CHECK(!surface.IsDragging());

        // 低于阈值：仍是待定
        surface.HandleMouseMove(12, 12);
        CHECK(!surface.IsDragging());
        CHECK(started == 0);

        // 越过阈值：进入拖拽态且只通知一次
        surface.HandleMouseMove(40, 40);
        CHECK(surface.IsDragging());
        CHECK(started == 1);
        surface.HandleMouseMove(60, 60);
        CHECK(started == 1);
        surface.CancelDrag();
        CHECK(!surface.IsDragPending());
    }

    CHECK_SECTION("本体407 / 放置目标与事件次序");
    {
        UiSurface surface(200, 140);
        auto* root = new StackPanel();
        auto* zone = new TestDropZone();
        root->AddChild(zone);
        surface.SetRoot(root);
        surface.Render();

        DragDropEffects finalEffect = DragDropEffects::None;
        int completed = 0;
        surface.DragCompleted = [&](const GuiDragEventArgs& args) {
            ++completed;
            finalEffect = args.Effect;
        };

        surface.HandleMousePressed(10, 10, UiMouseButton::Left);
        CHECK(surface.StartDrag(MakeText(String("row 3")), DragDropEffects::Copy));
        surface.HandleMouseMove(30, 20);
        CHECK(zone->Enters == 1);
        CHECK(zone->Overs == 1);
        surface.HandleMouseMove(40, 25);
        CHECK(zone->Overs == 2);

        // 拖拽提示应画出内容：光标右下角有非背景像素
        surface.Render();
        CHECK(surface.Frame().Row(32)[52] != 0xFF202020u);

        surface.HandleMouseReleased(40, 25, UiMouseButton::Left);
        CHECK(zone->Dropped == String("row 3"));
        CHECK(zone->Leaves == 1);
        CHECK(completed == 1);
        CHECK(finalEffect == DragDropEffects::Copy);
        CHECK(!surface.IsDragPending());
    }

    CHECK_SECTION("本体407 / 非目标与取消");
    {
        UiSurface surface(200, 140);
        auto* root = new StackPanel();
        auto* plain = new Border();
        plain->Background = Drawing::Color::FromArgb(0xFF333333u);
        plain->DesiredWidth = 100;
        plain->DesiredHeight = 60;
        plain->HorizontalAlignment = UiHorizontalAlignment::Left;
        plain->VerticalAlignment = UiVerticalAlignment::Top;
        root->AddChild(plain);
        surface.SetRoot(root);
        surface.Render();

        DragDropEffects finalEffect = DragDropEffects::Move;
        int completed = 0;
        surface.DragCompleted = [&](const GuiDragEventArgs& args) {
            ++completed;
            finalEffect = args.Effect;
        };

        // 拖到没有 AllowDrop 的元素上：不放
        surface.HandleMousePressed(10, 10, UiMouseButton::Left);
        CHECK(surface.StartDrag(MakeText(String("data")), DragDropEffects::Move));
        surface.HandleMouseMove(50, 30);
        surface.HandleMouseReleased(50, 30, UiMouseButton::Left);
        CHECK(completed == 1);
        CHECK(finalEffect == DragDropEffects::None);

        // Esc 取消
        surface.HandleMousePressed(10, 10, UiMouseButton::Left);
        CHECK(surface.StartDrag(MakeText(String("data")), DragDropEffects::Move));
        surface.HandleMouseMove(50, 30);
        CHECK(surface.IsDragging());
        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(!surface.IsDragPending());
        CHECK(completed == 2);
        CHECK(finalEffect == DragDropEffects::None);
    }

    CHECK_SECTION("本体407 / 祖先 AllowDrop 与效果协商");
    {
        UiSurface surface(220, 160);
        // 外层允许放置、内层不允许：应命中祖先
        auto* outer = new TestDropZone();
        outer->DesiredWidth = 200;
        outer->DesiredHeight = 140;
        auto* inner = new Border();
        inner->Background = Drawing::Color::FromArgb(0xFF444444u);
        inner->DesiredWidth = 80;
        inner->DesiredHeight = 40;
        outer->AddChild(inner);
        surface.SetRoot(outer);
        surface.Render();

        DragDropEffects finalEffect = DragDropEffects::None;
        surface.DragCompleted = [&](const GuiDragEventArgs& args) { finalEffect = args.Effect; };
        outer->AcceptedEffect = DragDropEffects::Link;

        surface.HandleMousePressed(5, 5, UiMouseButton::Left);
        CHECK(surface.StartDrag(MakeText(String("x")), DragDropEffects::Copy | DragDropEffects::Link));
        surface.HandleMouseMove(20, 20);   // 落点在内层 Border 上
        CHECK(outer->Enters == 1);
        surface.HandleMouseReleased(20, 20, UiMouseButton::Left);
        CHECK(outer->Dropped == String("x"));
        CHECK(finalEffect == DragDropEffects::Link);
    }
}
