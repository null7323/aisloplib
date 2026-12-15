// ============================================================================
//  第 224 轮：通用词法分析（1 文件 / 3 能力，本体 CodeDom）
//  oracle：tools/round224_oracle.py
//  词法规则与 Python oracle 逐 token 对拍：种类、原文、行列三元组。
// ============================================================================
#include "../ASL/CodeDom/Lexer.h"

void TestRound224()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::TokenKind;

    CHECK_SECTION("本体224 / 词法分析");
    for (const auto& c : LexCases)
    {
        CodeDom::Lexer lexer(StringView(c.source));
        for (int i = 0; i < c.count; ++i)
        {
            const auto token = lexer.Next();
            const auto& expected = c.tokens[i];
            CHECK(static_cast<int>(token.Kind) == expected.kind);
            CHECK(token.Text == StringView(expected.text));
            CHECK(token.Line == expected.line);
            CHECK(token.Column == expected.column);
        }
        CHECK(lexer.Next().Kind == TokenKind::End);   // 结束态幂等
    }

    CHECK_SECTION("本体224 / TokenStream 前瞻与匹配");
    {
        CodeDom::TokenStream stream(StringView("name = 12;"));
        CHECK(stream.Is(TokenKind::Identifier));
        CHECK(stream.IsText(StringView("name")));
        CHECK(stream.Peek(1).Kind == TokenKind::Punctuator);
        CHECK(stream.Peek(1).Text == StringView("="));
        CHECK(stream.Peek(2).Kind == TokenKind::Number);

        CodeDom::Token matched;
        CHECK(stream.Expect(TokenKind::Identifier, matched));
        CHECK(matched.Text == StringView("name"));
        CHECK(stream.Position() == 1);
        CHECK(!stream.Expect(TokenKind::Number, matched));   // 不匹配不消费
        CHECK(stream.Position() == 1);
        CHECK(stream.Consume().Text == StringView("="));
        CHECK(stream.Consume().Text == StringView("12"));
        CHECK(stream.Consume().Text == StringView(";"));
        CHECK(stream.Is(TokenKind::End));
        CHECK(stream.Consume().Kind == TokenKind::End);
        CHECK(stream.Peek(99).Kind == TokenKind::End);       // 越界前瞻安全
    }

    CHECK_SECTION("本体224 / 注释与错误字符");
    {
        CodeDom::TokenStream stream(StringView("// c\n@ \"unclosed"));
        CHECK(stream.Consume().Kind == TokenKind::Comment);
        CHECK(stream.Consume().Kind == TokenKind::Invalid);  // @
        CHECK(stream.Peek().Text == StringView("\"unclosed"));
        CHECK(stream.Consume().Kind == TokenKind::Invalid);  // 未闭合字符串
        CHECK(stream.Is(TokenKind::End));
    }
}
