// ============================================================================
//  第 159 轮：数学/网络四件套（Lagrange 插值 / 切比雪夫 / URI 解析 / WS 帧）
//  独立 oracle：tools/round159_oracle.py（Python Fraction / urllib.parse /
//  手写 RFC 6455 帧）。
//  编写期修：URI 的 IPv6 主机去掉 []，与 urllib.parse.hostname 语义一致。
// ============================================================================
#include "../ASL/Algorithms/PolynomialInterpolation.h"
#include "../ASL/Algorithms/ChebyshevPolynomial.h"
#include "../ASL/Text/UriParser.h"
#include "../ASL/Net/WebSocketFrame.h"

void TestRound159()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) Lagrange 插值
    {
        CHECK_SECTION("算法159 / Lagrange 精确插值");
        for (const auto& c : PiCases)
        {
            Algorithms::PolynomialInterpolation poly;
            for (int i = 0; i < c.count; ++i)
            {
                CHECK(poly.AddPoint(c.points[i].x, c.points[i].y));
            }
            for (int i = 0; i < c.queryCount; ++i)
            {
                const auto r = poly.Evaluate(c.xs[i]);
                CHECK(r.Numerator == c.nums[i]);
                CHECK(r.Denominator == c.dens[i]);
            }
        }
        Algorithms::PolynomialInterpolation poly;
        CHECK(poly.AddPoint(0, 0) && poly.AddPoint(1, 1) && poly.AddPoint(2, 4));
        CHECK(!poly.AddPoint(1, 99));          // 重复 x 被拒
        const auto r = poly.Evaluate(3);
        CHECK(r.Numerator == 9 && r.Denominator == 1);   // x^2
    }

    // 2) 切比雪夫
    {
        CHECK_SECTION("算法159 / 切比雪夫多项式系数");
        for (const auto& c : ChebCases)
        {
            const auto coeffs = Algorithms::ChebyshevPolynomial::Coefficients(c.degree);
            CHECK(static_cast<int>(coeffs.size()) == c.degree + 1);
            for (int i = 0; i < c.termCount && i < static_cast<int>(coeffs.size()); ++i)
            {
                CHECK(coeffs[i] == c.nums[i]);
            }
        }
        // T_2(x) = 2x^2 - 1，T_3(1) = 1
        CHECK(Algorithms::ChebyshevPolynomial::Evaluate(2, 3.0) == 17.0);
        CHECK(Algorithms::ChebyshevPolynomial::Evaluate(3, 1.0) == 1.0);
        CHECK(Algorithms::ChebyshevPolynomial::Roots(4).size() == 4);
        CHECK(Algorithms::ChebyshevPolynomial::Roots(0).empty());
    }

    // 3) URI
    {
        CHECK_SECTION("文本159 / RFC 3986 URI 拆分");
        for (const auto& c : UriCases)
        {
            const auto parts = Text::UriParser::Split(StringView(c.text));
            CHECK(parts.Valid);
            CHECK(parts.Scheme == StringView(c.scheme));
            CHECK(parts.Host == StringView(c.host));
            CHECK(parts.Port == c.port);
            CHECK(parts.Path == StringView(c.path));
            CHECK(parts.Query == StringView(c.query));
            CHECK(parts.Fragment == StringView(c.fragment));
        }
        const auto userinfo = Text::UriParser::Split(StringView("http://user:pass@host.test:8080/p"));
        CHECK(userinfo.Valid && userinfo.UserInfo == StringView("user:pass"));
        CHECK(userinfo.Host == StringView("host.test") && userinfo.Port == 8080);
    }

    // 4) WebSocket 帧
    {
        CHECK_SECTION("网络159 / WebSocket 掩码帧编解码");
        for (const auto& c : WsCases)
        {
            std::vector<UInt8> payload(c.payload, c.payload + c.length);
            const auto encoded = Net::WebSocketFrameCodec::Encode(c.fin != 0,
                                                                   static_cast<UInt8>(c.opcode), payload);
            for (int i = 0; i < static_cast<int>(encoded.size()); ++i)
            {
                CHECK(encoded[i] == c.masked[i]);
            }
            Net::WebSocketFrame decoded;
            CHECK(Net::WebSocketFrameCodec::Decode(encoded, decoded));
            CHECK((decoded.Fin ? 1 : 0) == c.fin);
            CHECK(decoded.Opcode == static_cast<UInt8>(c.opcode));
            CHECK(decoded.Payload == payload);
        }
        // 错误帧：无掩码、截断
        const std::vector<UInt8> unmasked = {0x81, 0x01, 0x41};
        Net::WebSocketFrame frame;
        CHECK(!Net::WebSocketFrameCodec::Decode(unmasked, frame));
        CHECK(!Net::WebSocketFrameCodec::Decode(std::vector<UInt8>{0x81}, frame));
    }
}
