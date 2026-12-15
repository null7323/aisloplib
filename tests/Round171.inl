// ============================================================================
//  第 171 批：格式化（Sprintf / Duration / PluralRules / Mustache）
//  oracle：tools/round171_oracle.py
// ============================================================================
void TestRound171()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    {
        CHECK_SECTION("文本171 / printf 子集格式化");
        for (const auto& c : SpfCases)
        {
            const auto got = Text::SprintfFormat::Format(
                StringView(c.format), c.i1, StringView(c.s1));
            CHECK(got == StringView(c.expected));
        }
        Int64 value = -42;
        const auto negative = Text::SprintfFormat::Format(StringView("%d"), value, StringView(""));
        CHECK(negative == StringView("-42"));
    }
    {
        CHECK_SECTION("时间171 / 时长格式化");
        for (const auto& c : DurCases)
        {
            const auto got = Time::DurationFormat::Format(c.millis);
            CHECK(got == StringView(c.expected));
        }
        CHECK(Time::DurationFormat::Format(90061001LL) == StringView("25h01m01.001s"));
    }
    {
        CHECK_SECTION("文本171 / 复数规则");
        for (const auto& c : PlrCases)
        {
            const auto name = Text::PluralRules::FormName(Text::PluralRules::English(c.count));
            CHECK(name == StringView(c.expected));
        }
        CHECK(Text::PluralRules::Russian(1) == Text::PluralForm::One);
        CHECK(Text::PluralRules::Russian(3) == Text::PluralForm::Few);
        CHECK(Text::PluralRules::Russian(11) == Text::PluralForm::Many);
        CHECK(Text::PluralRules::Russian(21) == Text::PluralForm::One);
        CHECK(Text::PluralRules::Chinese(5) == Text::PluralForm::Other);
        CHECK(Text::PluralRules::Select(StringView("ru"), 2) == Text::PluralForm::Few);
    }
    {
        CHECK_SECTION("文本171 / Mustache 模板");
        for (const auto& c : MstacheCases)
        {
            const auto got = Text::MustacheTemplate::Render(
                StringView(c.tmpl), StringView(c.key), StringView(c.value));
            CHECK(got == StringView(c.expected));
        }
        const auto partial = Text::MustacheTemplate::Render(
            StringView("a{{b"), StringView("b"), StringView("X"));
        CHECK(partial == StringView("a{{b"));
    }
}
