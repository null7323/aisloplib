// ============================================================================
//  第 316 轮：基础设施优化回归
//  覆盖：TypedScript 名字驻留/函数索引/惰性作用域、UiMarkup 单次解析代码生成、
//        JSON 转义解码（密集/稀疏/Unicode/代理对/错误路径）、SplitAny 快路径。
// ============================================================================
#include "../ASL/Scripting/TypedScript.h"
#include "../ASL/CodeDom/UiMarkup.h"
#include "../ASL/Serialization/Utf8JsonReader.h"

#include <cmath>

namespace
{
    /// <summary>编译并运行，成功时取全局 x。</summary>
    bool RunTyped316(const char* source, ::ASL::Scripting::TsValue& x,
                     ::ASL::Scripting::TsDiagnostic& diagnostic)
    {
        using namespace ::ASL;
        using namespace ::ASL::Scripting;
        TypedScriptProgram program;
        if (!TypedScriptProgram::Compile(StringView(source), program, diagnostic))
        {
            return false;
        }
        if (!program.Run(diagnostic)) { return false; }
        return program.GetGlobal(StringView("x"), x);
    }

    /// <summary>解析一段 JSON，返回第一个 String token 的解码结果。</summary>
    ::ASL::String DecodeJson316(const ::ASL::String& json)
    {
        using namespace ::ASL;
        using namespace ::ASL::Serialization;
        Utf8JsonReader reader(json);
        while (reader.Read())
        {
            if (reader.TokenType() == JsonTokenType::String)
            {
                return reader.GetString();
            }
        }
        return String();
    }
}  // namespace

void TestRound316()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Scripting;
    using CodeDom::UiMarkup;
    using CodeDom::UiMarkupDiagnostic;

    CHECK_SECTION("Scripting316 / 作用域惰性化与变量遮蔽");
    {
        TsDiagnostic diagnostic;
        TsValue value;
        // 无 let 的循环体不建作用域（NeedsScope=false），行为必须不变。
        CHECK(RunTyped316(
            "let i: int = 0; let x: int = 0;"
            "while (i < 1000) { i = i + 1; } x = i;", value, diagnostic));
        CHECK(value.Int == 1000);

        // 循环体里的 let 每轮重新开始，不能泄漏到循环外。
        CHECK(RunTyped316(
            "let i: int = 0; let x: int = 0;"
            "while (i < 4) { let step: int = 1; i = i + step; } x = i;",
            value, diagnostic));
        CHECK(value.Int == 4);

        // 内层 let 遮蔽外层同名变量：块结束后外层值不变。
        CHECK(RunTyped316(
            "let x: int = 1; if (true) { let x: int = 9; }", value, diagnostic));
        CHECK(value.Int == 1);

        // else 分支里的 let 同样只在分支内有效。
        CHECK(RunTyped316(
            "let x: int = 2; if (false) { let y: int = 1; }"
            "else { let y: int = 3; x = x + y; }", value, diagnostic));
        CHECK(value.Int == 5);
    }

    CHECK_SECTION("Scripting316 / 函数索引与递归");
    {
        TsDiagnostic diagnostic;
        TsValue value;
        CHECK(RunTyped316(
            "fn one() -> int { return 1; }"
            "fn two() -> int { return 2; }"
            "let x: int = one() + two() + one();", value, diagnostic));
        CHECK(value.Int == 4);

        CHECK(RunTyped316(
            "fn fib(n: int) -> int { if (n < 2) { return n; }"
            " return fib(n - 1) + fib(n - 2); }"
            "let x: int = fib(10);", value, diagnostic));
        CHECK(value.Int == 55);

        // return 之后不再执行后续语句。
        CHECK(RunTyped316(
            "fn f(a: int) -> int { if (a > 0) { return 1; } return 2; }"
            "let x: int = f(1) + f(-1);", value, diagnostic));
        CHECK(value.Int == 3);

        // 全局变量在函数内读写。
        CHECK(RunTyped316(
            "let g: int = 5;"
            "fn addg(v: int) -> int { g = g + v; return g; }"
            "let x: int = addg(2);", value, diagnostic));
        CHECK(value.Int == 7);

        // int 实参提升为 float 形参。
        CHECK(RunTyped316(
            "fn mix(a: int, b: float) -> float { return a * b; }"
            "let x: float = mix(2, 0.5);", value, diagnostic));
        CHECK(std::fabs(value.Float - 1.0) <= 1.0e-9);
    }

    CHECK_SECTION("Scripting316 / 编译与运行时错误路径");
    {
        TypedScriptProgram program;
        TsDiagnostic diagnostic;
        CHECK(!TypedScriptProgram::Compile(
            StringView("let x: int = 1; let x: int = 2;"), program, diagnostic));
        CHECK(!TypedScriptProgram::Compile(
            StringView("let x: int = missing;"), program, diagnostic));
        CHECK(!TypedScriptProgram::Compile(
            StringView("fn f(a: int) -> int { return a; } let x: int = f(1, 2);"),
            program, diagnostic));
        CHECK(!TypedScriptProgram::Compile(
            StringView("fn f(a: int) -> int { return a; } let x: int = f(1.5);"),
            program, diagnostic));

        CHECK(TypedScriptProgram::Compile(
            StringView("let a: int = 0; let x: int = 3 / a;"), program, diagnostic));
        CHECK(!program.Run(diagnostic));
        CHECK(diagnostic.Message.Length() > 0);

        CHECK(TypedScriptProgram::Compile(
            StringView("let i: int = 0; while (i < 50) { i = i + 1; }"), program,
            diagnostic));
        CHECK(!program.Run(diagnostic, 5));
        CHECK(diagnostic.Message.Length() > 0);
    }

    CHECK_SECTION("Serialization316 / JSON 转义解码");
    {
        // 密集转义：所有常见短转义一起出现。
        const String decoded = DecodeJson316(
            String("\"a\\n\\\"b\\\"\\\\c\\/d\\te\""));
        CHECK(decoded == StringView("a\n\"b\"\\c/d\te"));

        // 长串 + 密集转义（走逐字节路径，输入超过 64 字节）。
        StringBuilder denseBuilder;
        denseBuilder.Append('"');
        for (int i = 0; i < 100; ++i) { denseBuilder.Append("\\n"); }
        denseBuilder.Append('"');
        const String dense = DecodeJson316(denseBuilder.ToString());
        CHECK(dense.Length() == 100u);
        bool allNewline = true;
        for (SizeType i = 0; i < dense.Length(); ++i)
        {
            if (dense[i] != '\n') { allNewline = false; break; }
        }
        CHECK(allNewline);

        // 稀疏转义：200 字节原文中间只有一个 \n（走 memchr 整段拷贝路径）。
        StringBuilder sparseBuilder;
        sparseBuilder.Append('"');
        for (int i = 0; i < 100; ++i) { sparseBuilder.Append('a'); }
        sparseBuilder.Append("\\n");
        for (int i = 0; i < 100; ++i) { sparseBuilder.Append('b'); }
        sparseBuilder.Append('"');
        const String sparse = DecodeJson316(sparseBuilder.ToString());
        CHECK(sparse.Length() == 201u);
        CHECK(sparse[0] == 'a');
        CHECK(sparse[100] == '\n');
        CHECK(sparse[200] == 'b');

        // 无转义字符串直接按原文构造。
        CHECK(DecodeJson316(String("\"plain text\"")) == StringView("plain text"));

        // \u0041 / \u00E9（BMP）与代理对 \uD83D\uDE00（U+1F600）。
        const String bmp = DecodeJson316(String("\"\\u0041\\u00E9\""));
        CHECK(bmp.Length() == 3u);
        CHECK(bmp[0] == 'A');
        CHECK(static_cast<unsigned char>(bmp[1]) == 0xC3u);
        CHECK(static_cast<unsigned char>(bmp[2]) == 0xA9u);

        const String emoji = DecodeJson316(String("\"\\uD83D\\uDE00\""));
        CHECK(emoji.Length() == 4u);
        CHECK(static_cast<unsigned char>(emoji[0]) == 0xF0u);
        CHECK(static_cast<unsigned char>(emoji[1]) == 0x9Fu);
        CHECK(static_cast<unsigned char>(emoji[2]) == 0x98u);
        CHECK(static_cast<unsigned char>(emoji[3]) == 0x80u);

        // 属性名同样解转义。
        {
            const String json("{\"a\\nb\":1}");
            Serialization::Utf8JsonReader reader(json);
            CHECK(reader.Read());
            CHECK(reader.TokenType() == Serialization::JsonTokenType::StartObject);
            CHECK(reader.Read());
            CHECK(reader.TokenType() == Serialization::JsonTokenType::PropertyName);
            CHECK(reader.GetString() == StringView("a\nb"));
        }

        // Number 的 GetString 返回原文。
        {
            const String json("[12.5]");
            Serialization::Utf8JsonReader reader(json);
            CHECK(reader.Read());
            CHECK(reader.Read());
            CHECK(reader.TokenType() == Serialization::JsonTokenType::Number);
            CHECK(reader.GetString() == StringView("12.5"));
        }

        // 非法转义与孤立代理项都必须报错。
        {
            Serialization::Utf8JsonReader reader(String("\"\\q\""));
            CHECK(!reader.Read());
            CHECK(reader.HasError());
        }
        {
            Serialization::Utf8JsonReader reader(String("\"\\uD83D\""));
            CHECK(!reader.Read());
            CHECK(reader.HasError());
        }
    }

    CHECK_SECTION("CodeDom316 / UiMarkup 单次解析代码生成");
    {
        const char* source =
            "StackPanel spacing=4 padding=6 {"
            "  TextBlock text=\"A\" name=a"
            "  ScrollViewer { Button text=\"B\" name=b }"
            "}";
        String code;
        UiMarkupDiagnostic diagnostic;
        CHECK(UiMarkup::GenerateCpp(StringView(source), code, diagnostic));
        const StringView view(code);
        CHECK(view.IndexOf(StringView("auto root = std::make_unique<ASL::Graphics::Ui::StackPanel>();"))
              != StringView::NPos);
        CHECK(view.IndexOf(StringView("auto a = std::make_unique<ASL::Graphics::Ui::TextBlock>(ASL::String(\"A\"));"))
              != StringView::NPos);
        CHECK(view.IndexOf(StringView("auto b = std::make_unique<ASL::Graphics::Ui::Button>(ASL::String(\"B\"));"))
              != StringView::NPos);
        CHECK(view.IndexOf(StringView("root->AddChild(std::move(a));")) != StringView::NPos);
        CHECK(view.IndexOf(StringView("SetContent(std::move(b))")) != StringView::NPos);
        CHECK(view.IndexOf(StringView("return root;")) != StringView::NPos);

        // 单次解析路径也必须独立发现重名（以前依赖 Build 才发现）。
        String duplicateCode;
        UiMarkupDiagnostic duplicateDiagnostic;
        CHECK(!UiMarkup::GenerateCpp(
            StringView("StackPanel { TextBlock name=a TextBlock name=a }"),
            duplicateCode, duplicateDiagnostic));
        CHECK(duplicateDiagnostic.Message.Length() > 0);
    }

    CHECK_SECTION("String316 / SplitAny 快路径语义");
    {
        const String line("alpha,beta;gamma,delta;");
        const auto comma = StringView(line).Split(',');
        const auto anySingle = StringView(line).SplitAny(StringView(","));
        CHECK(comma.Count() == anySingle.Count());
        for (SizeType i = 0; i < comma.Count() && i < anySingle.Count(); ++i)
        {
            CHECK(comma[i] == anySingle[i]);
        }

        const auto anyMulti = StringView(line).SplitAny(StringView(";,"));
        CHECK(anyMulti.Count() == 5u);
        CHECK(anyMulti[0] == StringView("alpha"));
        CHECK(anyMulti[1] == StringView("beta"));
        CHECK(anyMulti[2] == StringView("gamma"));
        CHECK(anyMulti[3] == StringView("delta"));
        CHECK(anyMulti[4].IsEmpty());

        const auto withoutEmpty = StringView(line).SplitAny(
            StringView(";,"), StringSplitOptions::RemoveEmptyEntries);
        CHECK(withoutEmpty.Count() == 4u);

        const String padded("  a , b ;c  ");
        const auto trimmed = StringView(padded).SplitAny(
            StringView(";,"), StringSplitOptions::TrimEntries);
        CHECK(trimmed.Count() == 3u);
        CHECK(trimmed[0] == StringView("a"));
        CHECK(trimmed[1] == StringView("b"));
        CHECK(trimmed[2] == StringView("c"));

        // 空分隔符集合：整段返回，与 String.Split(char[]) 的约定一致。
        const auto whole = StringView(line).SplitAny(StringView());
        CHECK(whole.Count() == 1u);
        CHECK(whole[0] == StringView(line));
    }
}
