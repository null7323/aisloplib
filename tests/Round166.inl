// ============================================================================
//  第 166 批：TOML 子集 / JSONPath / Brainfuck / Pratt 表达式
//  独立 oracle：tools/round166_oracle.py
//  编写期修正：oracle 变量名 out 与输出缓冲冲突、JSON 字符串未转义；
//  JsonPath 初版依赖完整 JsonNode 的深层 API，改为自带极简 DOM。
// ============================================================================
void TestRound166()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) TOML
    {
        CHECK_SECTION("文本166 / TOML 子集解析");
        for (const auto& c : TpCases)
        {
            Text::TomlLite toml;
            toml.Parse(c.lines, static_cast<SizeType>(c.lineCount));
            CHECK(toml.Count() == static_cast<SizeType>(c.lineCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int64 got = -1;
                if (op.kind == 1) { Int64 v = -1; if (toml.GetInt(StringView(op.key), v)) got = v; }
                else if (op.kind == 2) { bool v = false; if (toml.GetBool(StringView(op.key), v)) got = v ? 1 : 0; }
                else { got = toml.GetString(StringView(op.key)) == StringView("server") ? 1 : 0; }
                CHECK(got == op.expected);
            }
        }
        const char* lines[] = {"a = 1", "# comment", "", "b = true"};
        Text::TomlLite toml;
        toml.Parse(lines, 4);
        CHECK(toml.Count() == 2);
    }

    // 2) JSONPath
    {
        CHECK_SECTION("序列化166 / JSONPath 路径求值");
        for (const auto& c : JpCases)
        {
            Int64 got = -1;
            const bool ok = Serialization::JsonPathLite::TryGetInteger(
                StringView(c.json), StringView(c.path), got);
            if (c.expected < 0) { CHECK(!ok); }
            else { CHECK(ok); }
            CHECK(got == c.expected);
        }
        Int64 got = 0;
        CHECK(!Serialization::JsonPathLite::TryGetInteger(StringView("{}"), StringView("$.missing"), got));
        CHECK(!Serialization::JsonPathLite::TryGetInteger(StringView("{}"), StringView("bad"), got));
    }

    // 3) Brainfuck
    {
        CHECK_SECTION("脚本166 / Brainfuck 解释器");
        for (const auto& c : BfCases)
        {
            const auto r = Scripting::BrainfuckInterpreter::Run(
                StringView(c.program), StringView(c.input));
            CHECK(r.Success);
            CHECK(static_cast<Int64>(r.OutputChecksum) == c.expectedChecksum);
        }
        CHECK(!Scripting::BrainfuckInterpreter::Run(StringView("["), StringView("")).Success);
        CHECK(Scripting::BrainfuckInterpreter::Run(StringView(""), StringView("")).Success);
    }

    // 4) Pratt
    {
        CHECK_SECTION("文本166 / Pratt 表达式求值");
        for (const auto& c : PrCases)
        {
            Int64 got = 0;
            CHECK(Text::PrattParser::Evaluate(StringView(c.expr), got));
            CHECK(got == c.expected);
        }
        Int64 got = 0;
        CHECK(!Text::PrattParser::Evaluate(StringView("1+"), got));
        CHECK(!Text::PrattParser::Evaluate(StringView("1/0"), got));
        CHECK(!Text::PrattParser::Evaluate(StringView("(1+2"), got));
        CHECK(Text::PrattParser::Evaluate(StringView("-(3+4)"), got) && got == -7);
    }
}
