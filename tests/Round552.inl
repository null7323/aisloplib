// ============================================================================
//  第 552 批：slug 详细结果与校验
//  oracle：Create 行为不变、CreateDetailed 的完整长度/截断标记、
//  IsSlug 的分隔符/大小写/长度/非法字符规则、转写与非拉丁丢弃。
// ============================================================================
#include "../ASL/Text/Slugify.h"

static void TestRound552()
{
    using namespace ASL;
    using namespace ASL::Text;

    CHECK_SECTION("本体552 / Create 行为不变");
    {
        CHECK(Slugify::Create(StringView("Hello, World!")) == String("hello-world"));
        CHECK(Slugify::Create(StringView("  multiple   spaces  ")) == String("multiple-spaces"));
        CHECK(Slugify::Create(StringView("")) == String(""));
        CHECK(Slugify::Create(StringView("A1_B2")) == String("a1-b2"));
        CHECK(Slugify::Create(StringView("中文")) == String(""));

        SlugifyOptions mixed;
        mixed.Lowercase = false;
        CHECK(Slugify::Create(StringView("Hello World"), mixed) == String("Hello-World"));

        SlugifyOptions underscore;
        underscore.Separator = '_';
        CHECK(Slugify::Create(StringView("a b/c"), underscore) == String("a_b_c"));

        CHECK(Slugify::Create(StringView("Crème Brûlée")) == String("creme-brulee"));
        CHECK(Slugify::Create(StringView("Straße")) == String("strasse"));
    }

    CHECK_SECTION("本体552 / CreateDetailed");
    {
        SlugifyOptions limited;
        limited.MaxLength = 4;
        const Slugify::SlugResult short1 = Slugify::CreateDetailed(
            StringView("abcdefghij"), limited);
        CHECK(short1.Slug == String("abcd"));
        CHECK(short1.FullLength == 10);
        CHECK(short1.Truncated);

        // 截断落在空格上：结果去掉尾部分隔符
        const Slugify::SlugResult short2 = Slugify::CreateDetailed(
            StringView("abc def"), limited);
        CHECK(short2.Slug == String("abc"));
        CHECK(short2.FullLength == 7);
        CHECK(short2.Truncated);

        SlugifyOptions roomy;
        roomy.MaxLength = 10;
        const Slugify::SlugResult full = Slugify::CreateDetailed(
            StringView("abc"), roomy);
        CHECK(full.Slug == String("abc"));
        CHECK(full.FullLength == 3);
        CHECK(!full.Truncated);

        const Slugify::SlugResult exact = Slugify::CreateDetailed(
            StringView("abcdef"), roomy);
        // roomy 上限 10：不截断
        CHECK(!exact.Truncated);

        SlugifyOptions edge;
        edge.MaxLength = 6;
        const Slugify::SlugResult atLimit = Slugify::CreateDetailed(
            StringView("abcdef"), edge);
        CHECK(atLimit.FullLength == 6);
        CHECK(!atLimit.Truncated);
        edge.MaxLength = 5;
        const Slugify::SlugResult overLimit = Slugify::CreateDetailed(
            StringView("abcdef"), edge);
        CHECK(overLimit.Slug == String("abcde"));
        CHECK(overLimit.Truncated);

        const Slugify::SlugResult cjk = Slugify::CreateDetailed(StringView("中文"));
        CHECK(cjk.Slug == String(""));
        CHECK(cjk.FullLength == 0);
        CHECK(!cjk.Truncated);
    }

    CHECK_SECTION("本体552 / IsSlug");
    {
        CHECK(Slugify::IsSlug(StringView("hello-world")));
        CHECK(Slugify::IsSlug(StringView("")));
        CHECK(Slugify::IsSlug(StringView("abc123")));
        CHECK(!Slugify::IsSlug(StringView("hello--world")));
        CHECK(!Slugify::IsSlug(StringView("-hello")));
        CHECK(!Slugify::IsSlug(StringView("hello-")));
        CHECK(!Slugify::IsSlug(StringView("hello world")));
        CHECK(!Slugify::IsSlug(StringView("hello.world")));
        CHECK(!Slugify::IsSlug(StringView("Hello")));
        CHECK(!Slugify::IsSlug(StringView("hello_world")));
        CHECK(!Slugify::IsSlug(StringView("héllo")));

        SlugifyOptions loose;
        loose.Lowercase = false;
        CHECK(Slugify::IsSlug(StringView("Hello-World"), loose));
        CHECK(!Slugify::IsSlug(StringView("Hello--World"), loose));

        SlugifyOptions underscore;
        underscore.Separator = '_';
        CHECK(Slugify::IsSlug(StringView("a_b_c"), underscore));
        CHECK(!Slugify::IsSlug(StringView("a-b-c"), underscore));

        SlugifyOptions limited;
        limited.MaxLength = 3;
        CHECK(Slugify::IsSlug(StringView("abc"), limited));
        CHECK(!Slugify::IsSlug(StringView("abcd"), limited));
    }

    CHECK_SECTION("本体552 / 生成与校验一致");
    {
        const char* sources[] = {"Hello, World!", "Crème Brûlée",
                                 "  spaces  and--dashes  ", "A1_B2", "中文 mix 42"};
        for (const char* source : sources)
        {
            const String slug = Slugify::Create(StringView(source));
            CHECK(Slugify::IsSlug(slug.View()));
        }
        SlugifyOptions underscore;
        underscore.Separator = '_';
        underscore.Lowercase = false;
        const String custom = Slugify::Create(StringView("Mixed Case/Text"), underscore);
        CHECK(custom == String("Mixed_Case_Text"));
        CHECK(Slugify::IsSlug(custom.View(), underscore));
        CHECK(!Slugify::IsSlug(custom.View()));
    }
}
