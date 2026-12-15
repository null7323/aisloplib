// ============================================================================
//  第 450 批：九宫格图片
//  oracle：四角保持源切片颜色、中心像素拉伸到目标中心、右下角独立切片；
//  源尺寸测量；过大边框内缩自动钳制且不崩溃。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiShapes.h"

static void TestRound450()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体450 / 九宫格切片");
    {
        Imaging::Image<UInt32> source(12, 12, 0xFF808080u);
        for (Int32 y = 0; y < 4; ++y)
        {
            for (Int32 x = 0; x < 4; ++x)
            {
                source.Row(static_cast<SizeType>(y))[x] = 0xFFFF0000u;
            }
        }
        for (Int32 y = 8; y < 12; ++y)
        {
            for (Int32 x = 8; x < 12; ++x)
            {
                source.Row(static_cast<SizeType>(y))[x] = 0xFF0000FFu;
            }
        }
        source.Row(6)[6] = 0xFF00FF00u;

        UiSurface surface(60, 60);
        auto* patch = new NinePatchImage();
        patch->Source = &source;
        patch->Left = 4;
        patch->Top = 4;
        patch->Right = 4;
        patch->Bottom = 4;
        surface.SetRoot(patch);
        surface.Render();

        CHECK(patch->MeasureOverride(UiSize(0, 0)).Width == 12);
        CHECK(surface.Frame().Row(1)[1] == 0xFFFF0000u);   // 左上角
        CHECK(surface.Frame().Row(30)[30] == 0xFF00FF00u); // 中心拉伸
        CHECK(surface.Frame().Row(58)[58] == 0xFF0000FFu); // 右下角

        // 边框大于源图：自动钳制
        patch->Left = 20;
        patch->Top = 20;
        patch->Right = 20;
        patch->Bottom = 20;
        surface.Render();
        CHECK(patch->GetFinalRect().Width == 60);
    }
}
