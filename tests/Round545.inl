// ============================================================================
//  第 545 批：字符串视图的起点查找与反向查找
//  oracle：IndexOf(char/子串, start) 的起点语义与越界、LastIndexOf 字符/子串、
//  空模式的 .NET 约定、空视图、与 String 视图配合。
// ============================================================================
#include "../ASL/String.h"

static void TestRound545()
{
    using namespace ASL;

    constexpr SizeType NPos = StringView::NPos;

    CHECK_SECTION("本体545 / IndexOf 起点");
    {
        String text("hello world hello");
        const StringView view = text.View();
        CHECK(view.Length() == 17);
        CHECK(view.IndexOf('o') == 4);
        CHECK(view.IndexOf('o', 5) == 7);
        CHECK(view.IndexOf('o', 8) == 16);
        CHECK(view.IndexOf('o', 17) == NPos);
        CHECK(view.IndexOf('o', 100) == NPos);
        CHECK(view.IndexOf('h', 1) == 12);

        CHECK(view.IndexOf(StringView("hello")) == 0);
        CHECK(view.IndexOf(StringView("hello"), 1) == 12);
        CHECK(view.IndexOf(StringView("hello"), 13) == NPos);
        CHECK(view.IndexOf(StringView("world"), 7) == NPos);
        CHECK(view.IndexOf(StringView(""), 5) == 5);
        CHECK(view.IndexOf(StringView(""), 100) == 17);
        CHECK(view.IndexOf(StringView("hello!"), 0) == NPos);
    }

    CHECK_SECTION("本体545 / LastIndexOf");
    {
        String text("hello world hello");
        const StringView view = text.View();
        CHECK(view.LastIndexOf('o') == 16);
        CHECK(view.LastIndexOf('o', 7) == 7);
        CHECK(view.LastIndexOf('o', 3) == NPos);
        CHECK(view.LastIndexOf('h') == 12);
        CHECK(view.LastIndexOf('h', 11) == 0);
        CHECK(view.LastIndexOf('h', 0) == 0);
        // 起点越界按末尾处理
        CHECK(view.LastIndexOf('h', 100) == 12);

        CHECK(view.LastIndexOf(StringView("hello")) == 12);
        CHECK(view.LastIndexOf(StringView("o")) == 16);
        CHECK(view.LastIndexOf(StringView("absent")) == NPos);
        CHECK(view.LastIndexOf(StringView("")) == 17);
        CHECK(view.LastIndexOf(StringView("hello world hello")) == 0);
    }

    CHECK_SECTION("本体545 / Contains 与空视图");
    {
        String text("abcabc");
        const StringView view = text.View();
        CHECK(view.Contains(StringView("bc")));
        CHECK(view.Contains(StringView("abcabc")));
        CHECK(!view.Contains(StringView("abcd")));
        // 空模式总被包含
        CHECK(view.Contains(StringView("")));

        const StringView empty;
        CHECK(empty.IndexOf('a') == NPos);
        CHECK(empty.IndexOf('a', 0) == NPos);
        CHECK(empty.IndexOf(StringView("")) == 0);
        CHECK(empty.IndexOf(StringView("a")) == NPos);
        CHECK(empty.LastIndexOf('a') == NPos);
        CHECK(empty.LastIndexOf(StringView("")) == 0);
        CHECK(!empty.Contains(StringView("a")));
        CHECK(empty.Contains(StringView("")));
    }

    CHECK_SECTION("本体545 / 与子视图配合");
    {
        String text("x--key=value--y");
        const StringView view = text.View();
        const SizeType open = view.IndexOf(StringView("--"), 0);
        CHECK(open == 1);
        const SizeType close = view.IndexOf(StringView("--"), open + 2);
        CHECK(close == 12);
        const SizeType last = view.LastIndexOf(StringView("--"));
        CHECK(last == 12);
        CHECK(view.SubView(open + 2, close - open - 2) == StringView("key=value"));
        const SizeType equals = view.IndexOf('=', 0);
        CHECK(equals == 6);
        CHECK(view.SubView(0, equals) == StringView("x--key"));
        CHECK(view.SubView(open + 2).LastIndexOf('e') == 8);
    }
}
