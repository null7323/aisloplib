// ============================================================================
//  第 402 批：字体服务、DPI 与文本宽度缓存
//  检查点：磅→像素换算、实例缓存身份与失效、样式变体加载、
//  文本宽度 LRU 的命中/淘汰、默认字体。
// ============================================================================
#include "../ASL/Gui/GuiFontService.h"

static void TestRound402()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体402 / DPI 换算");
    {
        FontService::SetDpi(96.0f);
        CHECK(FontService::Dpi() == 96.0f);
        CHECK(FontService::PointsToPixels(12.0f) == 16);     // 12*96/72
        CHECK(FontService::PointsToPixels(9.0f) == 12);
        CHECK(FontService::PointsToPixels(12.0f, 120.0f) == 20);   // 125%
        CHECK(FontService::PointsToPixels(12.0f, 144.0f) == 24);   // 150%
        CHECK(FontService::PointsToPixels(0.0f) == 0);
        CHECK(FontService::PointsToPixels(-5.0f) == 0);

        FontService::SetDpi(0.0f);       // 非法值回落到 96
        CHECK(FontService::Dpi() == 96.0f);
        FontService::SetDpi(120.0f);
        CHECK(FontService::PointsToPixels(12.0f) == 20);
        FontService::SetDpi(96.0f);
    }

    CHECK_SECTION("本体402 / 字体实例缓存");
    {
        FontService::ClearCache();
        auto first = FontService::Load(String("Arial"), 12.0f);
        auto second = FontService::Load(String("Arial"), 12.0f);
        auto larger = FontService::Load(String("Arial"), 20.0f);
        CHECK(first.Get() != nullptr);
        CHECK(first.Get() == second.Get());
        CHECK(larger.Get() != nullptr);
        CHECK(larger.Get() != first.Get());
        CHECK(FontService::CachedCount() == 2);

        // 重复加载不同字号不应再增加条目
        (void)FontService::Load(String("Arial"), 12.0f);
        CHECK(FontService::CachedCount() == 2);

        FontService::ClearCache();
        CHECK(FontService::CachedCount() == 0);
    }

    CHECK_SECTION("本体402 / 样式变体加载");
    {
        FontService::ClearCache();
        auto regular = FontService::Load(String("Arial"), 12.0f, Drawing::FontStyle::Regular);
        auto bold = FontService::Load(String("Arial"), 12.0f, Drawing::FontStyle::Bold);
        CHECK(regular.Get() != nullptr);
        CHECK(bold.Get() != nullptr);
        CHECK(regular.Get() != bold.Get());
        if (bold.Get() != nullptr && bold->Font() != nullptr)
        {
            CHECK(bold->Font()->IsBoldStyle());
        }
        // 粗体与常规体是不同的缓存键
        CHECK(FontService::CachedCount() == 2);

        FontFamily missing = FontFamily::Load(String("No Such Family 98765"));
        CHECK(!missing.IsValid());
        CHECK(FontService::Load(String("No Such Family 98765"), 12.0f).Get() == nullptr);
    }

    CHECK_SECTION("本体402 / 文本宽度 LRU");
    {
        TextWidthCache::Clear();
        TextWidthCache::SetCapacity(2);
        auto face = FontService::Load(String("Arial"), 12.0f);

        const Int32 firstWidth = TextWidthCache::Width(face.Get(), StringView("Hello"));
        CHECK(firstWidth > 0);
        CHECK(TextWidthCache::MissCount() == 1);
        CHECK(TextWidthCache::HitCount() == 0);

        const Int32 secondWidth = TextWidthCache::Width(face.Get(), StringView("Hello"));
        CHECK(secondWidth == firstWidth);
        CHECK(TextWidthCache::HitCount() == 1);
        CHECK(TextWidthCache::MissCount() == 1);
        CHECK(TextWidthCache::Count() == 1);

        // 不同缩放是不同的键
        const Int32 scaled = TextWidthCache::Width(face.Get(), StringView("Hello"), 2);
        // 大字号现在按目标像素尺寸重新栅格化，宽度是 2 倍附近的取整值，
        // 不再等于逐字步进 × 2 的精确积。
        CHECK(scaled > firstWidth);
        const Int32 doubled = firstWidth * 2;
        CHECK(scaled >= doubled - 4 && scaled <= doubled + 4);
        CHECK(TextWidthCache::Count() == 2);

        // 超过容量淘汰最久未使用的一条
        (void)TextWidthCache::Width(face.Get(), StringView("Third"));
        CHECK(TextWidthCache::Count() == 2);

        // 容量 0 表示禁用缓存
        TextWidthCache::SetCapacity(0);
        CHECK(TextWidthCache::Count() == 0);
        const UInt64 missesBefore = TextWidthCache::MissCount();
        (void)TextWidthCache::Width(face.Get(), StringView("Hello"));
        CHECK(TextWidthCache::MissCount() == missesBefore + 1);
        CHECK(TextWidthCache::Count() == 0);

        TextWidthCache::SetCapacity(TextWidthCache::DefaultCapacity);
        TextWidthCache::Clear();
        CHECK(TextWidthCache::HitCount() == 0);
        CHECK(TextWidthCache::MissCount() == 0);
    }

    CHECK_SECTION("本体402 / 默认字体");
    {
        // 显式设置优先
        auto face = FontService::Load(String("Arial"), 12.0f);
        FontService::SetDefaultFace(face.Get());
        CHECK(FontService::DefaultFace() == face.Get());

        // 清掉显式设置后回落到自动探测的界面字体（第 409 批起不再是空指针）
        FontService::SetDefaultFace(nullptr);
        const IGuiFontFace* detected = FontService::DefaultFace();
        if (!FontService::DefaultFamily().IsEmpty())
        {
            CHECK(detected != nullptr);
            if (detected != nullptr)
            {
                IGuiFontFace::Glyph glyph;
                CHECK(detected->GetGlyph('A', glyph));
            }
        }

        // 强调：多窗口场景下不要靠全局默认字体做布局，SetDefaultFace 只是「未指定时的兜底」
        FontService::SetDefaultFace(face.Get());
        FontService::SetDefaultFace(nullptr);
    }
}
