// ============================================================================
//  第 185 批：颜色科学与光栅化（2 文件 8 能力）
//  oracle：tools/round185_oracle.py
//  说明：HSL 用万分比整数输出、伽马/亮度/对比度同样放大整数，避免浮点对拍误差。
// ============================================================================
#include "../ASL/Graphics/ColorScience.h"
#include "../ASL/Graphics/Rasterization.h"

void TestRound185()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("图形185 / RGB 转 HSL");
    for (const auto& c : HslVCases)
    {
        const auto hsl = Graphics::ColorScience::ToHsl(
            Graphics::RgbColor{static_cast<UInt8>(c.r), static_cast<UInt8>(c.g), static_cast<UInt8>(c.b)});
        CHECK(hsl.Hue == c.hueTimes100);
        CHECK(hsl.Saturation == c.satTimes100);
        CHECK(hsl.Lightness == c.lightTimes100);
    }
    // 往返：灰色色相为 0、饱和度为 0
    const auto gray = Graphics::ColorScience::ToHsl(Graphics::RgbColor{128, 128, 128});
    CHECK(gray.Hue == 0 && gray.Saturation == 0);
    const auto back = Graphics::ColorScience::FromHsl(
        Graphics::ColorScience::ToHsl(Graphics::RgbColor{30, 144, 255}));
    CHECK(std::abs(static_cast<Int32>(back.R) - 30) <= 1);
    CHECK(std::abs(static_cast<Int32>(back.G) - 144) <= 1);
    CHECK(std::abs(static_cast<Int32>(back.B) - 255) <= 1);

    CHECK_SECTION("图形185 / sRGB 伽马线性化");
    for (const auto& c : GamVCases)
    {
        CHECK(Graphics::ColorScience::SrgbToLinearTimes10000(
            static_cast<UInt8>(c.srgb)) == c.linearTimes10000);
    }

    CHECK_SECTION("图形185 / WCAG 相对亮度");
    for (const auto& c : LumVCases)
    {
        CHECK(Graphics::ColorScience::RelativeLuminanceTimes10000(
            Graphics::RgbColor{static_cast<UInt8>(c.r), static_cast<UInt8>(c.g),
                               static_cast<UInt8>(c.b)}) == c.luminanceTimes10000);
    }

    CHECK_SECTION("图形185 / WCAG 对比度");
    for (const auto& c : ConVCases)
    {
        CHECK(Graphics::ColorScience::ContrastRatioTimes100(
            Graphics::RgbColor{static_cast<UInt8>(c.r1), static_cast<UInt8>(c.g1), static_cast<UInt8>(c.b1)},
            Graphics::RgbColor{static_cast<UInt8>(c.r2), static_cast<UInt8>(c.g2), static_cast<UInt8>(c.b2)})
            == c.ratioTimes100);
    }
    // 黑白对比度应为 21:1
    CHECK(Graphics::ColorScience::ContrastRatioTimes100(
        Graphics::RgbColor{0, 0, 0}, Graphics::RgbColor{255, 255, 255}) == 2100);

    CHECK_SECTION("图形185 / 抖动");
    for (const auto& c : FsdVCases)
    {
        UInt8 input[8];
        UInt8 output[8] = {0};
        for (int i = 0; i < c.pixelCount; ++i) { input[i] = static_cast<UInt8>(c.input[i]); }
        Graphics::Rasterization::Dither1D(input, static_cast<SizeType>(c.pixelCount), output);
        for (int i = 0; i < c.pixelCount; ++i) { CHECK(output[i] == c.expected[i]); }
    }

    CHECK_SECTION("图形185 / 调色板量化");
    for (const auto& c : PalVCases)
    {
        UInt8 palette[15];
        for (int i = 0; i < 15; ++i) { palette[i] = static_cast<UInt8>(c.pal[i]); }
        CHECK(static_cast<int>(Graphics::Rasterization::NearestPaletteIndex(
            Graphics::RgbColor{static_cast<UInt8>(c.r), static_cast<UInt8>(c.g), static_cast<UInt8>(c.b)},
            palette, static_cast<SizeType>(c.paletteCount))) == c.nearest);
    }

    CHECK_SECTION("图形185 / Bresenham 直线");
    for (const auto& c : BrsVCases)
    {
        Int32 points[64];
        const SizeType count = Graphics::Rasterization::BresenhamLine(
            c.x0, c.y0, c.x1, c.y1, points, 64);
        CHECK(static_cast<int>(count) == c.pointCount);
        CHECK(points[(count - 1) * 2] == c.lastX);
        CHECK(points[(count - 1) * 2 + 1] == c.lastY);
    }

    CHECK_SECTION("图形185 / 中点圆");
    for (const auto& c : CirVCases)
    {
        Int32 points[512];
        const SizeType count = Graphics::Rasterization::MidpointCircle(
            c.cx, c.cy, c.radius, points, 512);
        CHECK(static_cast<int>(count) == c.uniquePointCount);
    }
}
