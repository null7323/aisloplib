// ============================================================================
//  第 416 批：元素级 Opacity、ClipToBounds 与 Hidden 子树
//  oracle：不透明度按祖先链累乘后与背景混合；ClipToBounds=false 允许子元素
//  画到父矩形之外；Hidden/Collapsed 都不绘制子树（Hidden 仍保留布局空间）。
// ============================================================================
#include "../ASL/Gui/Gui.h"

namespace
{
    /// <summary>测试探针：在自身矩形右下方画一块超出边界的绿色矩形。</summary>
    class OverflowProbe final : public ASL::Gui::UiElement
    {
    public:
        [[nodiscard]] const char* GetTypeName() const noexcept override
        {
            return "OverflowProbe";
        }

        [[nodiscard]] ASL::Gui::UiSize MeasureOverride(
            const ASL::Gui::UiSize& available) override
        {
            (void)available;
            return ASL::Gui::UiSize(20, 20);
        }

        void OnRender(ASL::Gui::RenderContext& context) override
        {
            ASL::Gui::UiElement::OnRender(context);
            const ASL::Gui::UiRect rect = GetFinalRect();
            context.FillRectangle(ASL::Gui::UiRect(rect.X + 10, rect.Y + 10, 30, 10),
                                  ASL::Drawing::Color::FromArgb(0xFF00FF00u));
        }
    };
}  // namespace

static void TestRound416()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体416 / 元素不透明度");
    {
        const UInt32 red = 0xFFFF0000u;
        UiSurface surface(40, 40);
        auto* border = new Border();
        border->Background = Drawing::Color::FromArgb(red);
        border->Opacity = 0.0f;
        surface.SetRoot(border);
        surface.Render();
        CHECK(surface.Frame().Row(20)[20] == 0xFF202020u);

        border->SetOpacity(0.5f);
        surface.Render();
        const UInt32 blended = surface.Frame().Row(20)[20];
        const UInt32 redChannel = (blended >> 16) & 0xFFu;
        CHECK(redChannel > 110 && redChannel < 180);
        CHECK(blended != red && blended != 0xFF202020u);

        border->SetOpacity(1.0f);
        surface.Render();
        CHECK(surface.Frame().Row(20)[20] == red);
    }

    CHECK_SECTION("本体416 / 不透明度沿祖先链累乘");
    {
        UiSurface surface(40, 40);
        auto* parent = new Border();
        parent->Background = Drawing::Color::FromArgb(0xFF0000FFu);
        parent->Opacity = 0.5f;
        auto* child = new Border();
        child->Background = Drawing::Color::FromArgb(0xFFFF0000u);
        child->Opacity = 0.5f;
        parent->AddChild(child);
        surface.SetRoot(parent);
        surface.Render();
        const UInt32 pixel = surface.Frame().Row(20)[20];
        // 红 25% + 蓝 50% + 背景 25%：三个通道都应远离纯色。
        CHECK(pixel != 0xFFFF0000u);
        CHECK(pixel != 0xFF0000FFu);
        CHECK(((pixel >> 16) & 0xFFu) > 0x30u);
        CHECK((pixel & 0xFFu) > 0x30u);
    }

    CHECK_SECTION("本体416 / ClipToBounds");
    {
        UiSurface surface(60, 40);
        auto* root = new Border();
        root->Background = Drawing::Color::FromArgb(0xFF202020u);
        auto* canvas = new Canvas();
        canvas->DesiredWidth = 40;
        canvas->DesiredHeight = 30;
        canvas->HorizontalAlignment = UiHorizontalAlignment::Left;
        canvas->VerticalAlignment = UiVerticalAlignment::Top;
        root->AddChild(canvas);
        auto* probe = new OverflowProbe();
        probe->ClipToBounds = false;   // 只测试父容器的裁剪
        canvas->AddChild(probe);
        canvas->SetChildRect(probe, UiRect(5, 5, 20, 20));
        surface.SetRoot(root);
        surface.Render();
        // 探针画到 x=15..44；Canvas 默认裁剪到 40。
        CHECK(surface.Frame().Row(18)[42] == 0xFF202020u);

        canvas->ClipToBounds = false;
        surface.Render();
        CHECK(surface.Frame().Row(18)[42] == 0xFF00FF00u);
    }

    CHECK_SECTION("本体416 / Hidden 与 Collapsed 子树");
    {
        UiSurface surface(40, 40);
        auto* parent = new Border();
        parent->Background = Drawing::Color::FromArgb(0xFF202020u);
        auto* child = new Border();
        child->Background = Drawing::Color::FromArgb(0xFFFF0000u);
        parent->AddChild(child);
        surface.SetRoot(parent);
        surface.Render();
        CHECK(surface.Frame().Row(20)[20] == 0xFFFF0000u);

        child->SetVisibility(UiVisibility::Hidden);
        surface.Render();
        CHECK(surface.Frame().Row(20)[20] == 0xFF202020u);
        CHECK(child->GetFinalRect().Width == 38);   // 40 - 两侧 1 像素边框，Hidden 保留布局

        child->SetVisibility(UiVisibility::Collapsed);
        surface.Render();
        CHECK(surface.Frame().Row(20)[20] == 0xFF202020u);
        CHECK(child->GetFinalRect().Width == 0);    // Collapsed 不占布局
    }
}
