// ============================================================================
//  第 417 批：关键帧轨道、AutoReverse 与有限循环
//  oracle：关键帧按时间排序、段内按各自缓动插值、端点钳制；
//  AnimationClock 的 AutoReverse 在单次时长内往返，LoopCount 到次数后结束。
// ============================================================================
#include "../ASL/Gui/GuiAnimation.h"

#include <cmath>

static void TestRound417()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体417 / 浮点关键帧轨道");
    {
        FloatKeyFrameTrack track;
        track.AddFrame(1.0f, 100.0f);
        track.AddFrame(0.0f, 0.0f);
        track.AddFrame(0.5f, 40.0f);
        CHECK(track.FrameCount() == 3);
        CHECK(track.Frames[0].Time == 0.0f);
        CHECK(track.Frames[1].Time == 0.5f);
        CHECK(track.Frames[2].Time == 1.0f);

        CHECK(track.Sample(-0.5f) == 0.0f);
        CHECK(track.Sample(0.0f) == 0.0f);
        CHECK(track.Sample(0.25f) == 20.0f);
        CHECK(track.Sample(0.5f) == 40.0f);
        CHECK(track.Sample(0.75f) == 70.0f);
        CHECK(track.Sample(2.0f) == 100.0f);
    }

    CHECK_SECTION("本体417 / 关键帧段缓动");
    {
        FloatKeyFrameTrack track;
        track.AddFrame(0.0f, 0.0f);
        track.AddFrame(1.0f, 10.0f, EaseInCubic);
        const float value = track.Sample(0.5f);
        CHECK(std::fabs(value - 1.25f) < 0.001f);

        // 乱序插入也应保持时间升序。
        FloatKeyFrameTrack duplicate;
        duplicate.AddFrame(0.6f, 20.0f);
        duplicate.AddFrame(0.4f, 10.0f);
        CHECK(duplicate.FrameCount() == 2);
        CHECK(duplicate.Frames[0].Time == 0.4f);
        CHECK(duplicate.Frames[1].Time == 0.6f);
        CHECK(duplicate.Sample(0.5f) == 15.0f);
    }

    CHECK_SECTION("本体417 / 颜色关键帧轨道");
    {
        ColorKeyFrameTrack track;
        track.AddFrame(0.0f, Drawing::Color::FromArgb(0xFFFF0000u));
        track.AddFrame(1.0f, Drawing::Color::FromArgb(0xFF0000FFu));
        const Drawing::Color mid = track.Sample(0.5f);
        CHECK(mid.A == 0xFFu);
        CHECK(mid.R >= 126 && mid.R <= 129);
        CHECK(mid.G == 0);
        CHECK(mid.B >= 126 && mid.B <= 129);
        CHECK(track.Sample(0.0f).ToArgb() == 0xFFFF0000u);
        CHECK(track.Sample(1.0f).ToArgb() == 0xFF0000FFu);

        ColorKeyFrameTrack empty;
        CHECK(empty.Sample(0.5f).A == 0);
    }

    CHECK_SECTION("本体417 / AutoReverse");
    {
        AnimationClock clock(1.0, true);
        clock.AutoReverse = true;
        CHECK(clock.Progress() == 0.0f);
        clock.Advance(0.25);
        CHECK(std::fabs(clock.Progress() - 0.5f) < 0.001f);
        clock.Advance(0.25);
        CHECK(std::fabs(clock.Progress() - 1.0f) < 0.001f);
        clock.Advance(0.25);
        CHECK(std::fabs(clock.Progress() - 0.5f) < 0.001f);
        clock.Advance(0.25);
        CHECK(std::fabs(clock.Progress() - 0.0f) < 0.001f);
        CHECK(!clock.Finished());   // Loop 且未限制次数
    }

    CHECK_SECTION("本体417 / 有限循环与结束");
    {
        AnimationClock limited(1.0, true);
        limited.LoopCount = 2;
        limited.Advance(1.0);
        CHECK(!limited.Finished());
        CHECK(std::fabs(limited.Progress() - 0.0f) < 0.001f);
        limited.Advance(1.0);
        CHECK(limited.Finished());
        CHECK(std::fabs(limited.Progress() - 1.0f) < 0.001f);

        limited.Reset();
        CHECK(!limited.Finished());
        CHECK(limited.Progress() == 0.0f);

        AnimationClock once(1.0);
        once.Advance(2.0);
        CHECK(once.Finished());
        CHECK(std::fabs(once.Progress() - 1.0f) < 0.001f);
    }
}
