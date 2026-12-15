// ============================================================================
//  第 444 批：扩展缓动函数
//  oracle：二次/正弦/指数/弹跳/弹性/回弹的标准采样值；端点钳制与过冲范围。
// ============================================================================
#include "../ASL/Gui/GuiAnimation.h"

static void TestRound444()
{
    using namespace ASL::Gui;

    CHECK_SECTION("本体444 / 二次与正弦");
    {
        CHECK(EaseInQuad(0.5f) == 0.25f);
        CHECK(EaseOutQuad(0.5f) == 0.75f);
        CHECK(EaseInOutQuad(0.25f) == 0.125f);
        CHECK(EaseInOutQuad(0.75f) == 0.875f);
        CHECK(EaseInQuad(-1.0f) == 0.0f);
        CHECK(EaseInQuad(2.0f) == 1.0f);

        CHECK(EaseInSine(0.5f) > 0.29f && EaseInSine(0.5f) < 0.30f);
        CHECK(EaseOutSine(0.5f) > 0.70f && EaseOutSine(0.5f) < 0.71f);
        CHECK(EaseInOutSine(0.0f) == 0.0f);
        CHECK(EaseInOutSine(1.0f) == 1.0f);
        CHECK(EaseInOutSine(0.5f) > 0.49f && EaseInOutSine(0.5f) < 0.51f);
    }

    CHECK_SECTION("本体444 / 指数与弹跳");
    {
        CHECK(EaseInExpo(0.5f) == 0.03125f);
        CHECK(EaseOutExpo(0.5f) == 0.96875f);
        CHECK(EaseInExpo(0.0f) == 0.0f);
        CHECK(EaseOutExpo(1.0f) == 1.0f);
        CHECK(EaseInOutExpo(0.5f) > 0.49f && EaseInOutExpo(0.5f) < 0.51f);

        CHECK(EaseOutBounce(0.0f) == 0.0f);
        CHECK(EaseOutBounce(1.0f) == 1.0f);
        CHECK(EaseOutBounce(0.5f) > 0.76f && EaseOutBounce(0.5f) < 0.77f);
        CHECK(EaseInBounce(0.0f) == 0.0f);
        CHECK(EaseInBounce(1.0f) == 1.0f);
    }

    CHECK_SECTION("本体444 / 弹性与回弹");
    {
        CHECK(EaseOutElastic(0.0f) == 0.0f);
        CHECK(EaseOutElastic(1.0f) == 1.0f);
        const float elastic = EaseOutElastic(0.5f);
        CHECK(elastic > -0.1f && elastic < 1.2f);
        CHECK(EaseInElastic(0.0f) == 0.0f);
        CHECK(EaseInElastic(1.0f) == 1.0f);

        CHECK(EaseInOutBack(0.0f) == 0.0f);
        CHECK(EaseInOutBack(1.0f) == 1.0f);
        CHECK(EaseInOutBack(0.5f) > 0.49f && EaseInOutBack(0.5f) < 0.51f);
        CHECK(EaseOutBack(0.5f) > 1.0f);   // 回弹过冲

        GuiEasing easing = EaseInOutSine;
        CHECK(easing(0.5f) > 0.49f && easing(0.5f) < 0.51f);
    }
}
