// ============================================================================
//  第 344 批：QOI 编解码 / 一维 GMM / IMAP 解析（3 文件 / 10 能力）
//  oracle：QOI 手工字节与随机往返；GMM 与样本矩/合成簇对拍；
//  IMAP 用手写响应字符串验证 token 树。
// ============================================================================
#include "../ASL/Imaging/Qoi.h"
#include "../ASL/MachineLearning/GaussianMixture.h"
#include "../ASL/Net/ImapParser.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg344 final
    {
        UInt32 State = 0x34413441u;

        UInt32 Next() noexcept
        {
            State = State * 1664525u + 1013904223u;
            return State;
        }

        int NextInt(int limit) noexcept
        {
            return static_cast<int>(Next() % static_cast<UInt32>(limit));
        }
    };

    /// <summary>构造 RGBA 图像。</summary>
    ASL::Imaging::QoiImage MakeImage344(ASL::UInt32 width, ASL::UInt32 height,
                                        ASL::UInt8 channels = 4)
    {
        ASL::Imaging::QoiImage image;
        image.Width = width;
        image.Height = height;
        image.Channels = channels;
        image.ColorSpace = 0;
        const ASL::SizeType count = static_cast<ASL::SizeType>(width) * height;
        image.Pixels.resize(count * 4);
        Lcg344 random;
        for (ASL::SizeType pixel = 0; pixel < count; ++pixel)
        {
            image.Pixels[pixel * 4 + 0] = static_cast<ASL::UInt8>(random.Next());
            image.Pixels[pixel * 4 + 1] = static_cast<ASL::UInt8>(random.Next());
            image.Pixels[pixel * 4 + 2] = static_cast<ASL::UInt8>(random.Next());
            image.Pixels[pixel * 4 + 3] =
                (channels == 3) ? 255 : static_cast<ASL::UInt8>(random.Next());
        }
        return image;
    }

    /// <summary>比较图像。</summary>
    bool SameImage344(const ASL::Imaging::QoiImage& left,
                      const ASL::Imaging::QoiImage& right)
    {
        return left.Width == right.Width && left.Height == right.Height
               && left.Channels == right.Channels
               && left.ColorSpace == right.ColorSpace
               && left.Pixels == right.Pixels;
    }
}  // namespace

void TestRound344()
{
    using namespace ::ASL;
    using namespace ::ASL::Imaging;
    using namespace ::ASL::MachineLearning;
    using namespace ::ASL::Net;

    CHECK_SECTION("本体344 / QOI 手工字节");
    {
        QoiImage image = MakeImage344(1, 1);
        image.Pixels = {255, 0, 0, 255};
        std::vector<UInt8> bytes;
        CHECK(QoiCodec::Encode(image, bytes));
        CHECK(bytes.size() == 14 + 4 + 8);
        CHECK(bytes[0] == 'q' && bytes[1] == 'o' && bytes[2] == 'i'
              && bytes[3] == 'f');
        CHECK(bytes[4] == 0 && bytes[5] == 0 && bytes[6] == 0 && bytes[7] == 1);
        CHECK(bytes[12] == 4 && bytes[13] == 0);
        CHECK(bytes[14] == 0xFE);
        CHECK(bytes[15] == 255 && bytes[16] == 0 && bytes[17] == 0);
        CHECK(bytes[22] == 0 && bytes[25] == 1);

        QoiImage decoded;
        CHECK(QoiCodec::Decode(bytes, decoded));
        CHECK(SameImage344(image, decoded));

        // DIFF：第二个像素 (11,9,11)。
        std::vector<UInt8> diff = {
            'q', 'o', 'i', 'f', 0, 0, 0, 2, 0, 0, 0, 1, 4, 0,
            0xFE, 10, 10, 10,
            0x77,
            0, 0, 0, 0, 0, 0, 0, 1};
        CHECK(QoiCodec::Decode(diff, decoded));
        CHECK(decoded.Width == 2 && decoded.Height == 1);
        CHECK(decoded.Pixels[4] == 11 && decoded.Pixels[5] == 9
              && decoded.Pixels[6] == 11 && decoded.Pixels[7] == 255);

        // LUMA：dg=5、dr-dg=2、db-dg=-3。
        std::vector<UInt8> luma = {
            'q', 'o', 'i', 'f', 0, 0, 0, 2, 0, 0, 0, 1, 4, 0,
            0xFE, 10, 10, 10,
            0xA5, 0xA5,
            0, 0, 0, 0, 0, 0, 0, 1};
        CHECK(QoiCodec::Decode(luma, decoded));
        CHECK(decoded.Pixels[4] == 17 && decoded.Pixels[5] == 15
              && decoded.Pixels[6] == 12 && decoded.Pixels[7] == 255);
    }

    CHECK_SECTION("本体344 / QOI 往返与非法输入");
    {
        for (const UInt8 channels : {UInt8(3), UInt8(4)})
        {
            const QoiImage image = MakeImage344(16, 10, channels);
            std::vector<UInt8> bytes;
            CHECK(QoiCodec::Encode(image, bytes));
            QoiImage decoded;
            CHECK(QoiCodec::Decode(bytes, decoded));
            CHECK(SameImage344(image, decoded));
        }
        QoiImage runImage = MakeImage344(10, 1);
        for (int pixel = 0; pixel < 10; ++pixel)
        {
            runImage.Pixels[static_cast<SizeType>(pixel) * 4 + 0] = 1;
            runImage.Pixels[static_cast<SizeType>(pixel) * 4 + 1] = 2;
            runImage.Pixels[static_cast<SizeType>(pixel) * 4 + 2] = 3;
            runImage.Pixels[static_cast<SizeType>(pixel) * 4 + 3] = 255;
        }
        std::vector<UInt8> bytes;
        CHECK(QoiCodec::Encode(runImage, bytes));
        QoiImage decoded;
        CHECK(QoiCodec::Decode(bytes, decoded));
        CHECK(SameImage344(runImage, decoded));

        std::vector<UInt8> badMagic = bytes;
        badMagic[0] = 'x';
        CHECK(!QoiCodec::Decode(badMagic, decoded));
        std::vector<UInt8> truncated(bytes.begin(), bytes.end() - 1);
        CHECK(!QoiCodec::Decode(truncated, decoded));
        std::vector<UInt8> extra = bytes;
        extra.push_back(0);
        CHECK(!QoiCodec::Decode(extra, decoded));
        QoiImage zero;
        CHECK(!QoiCodec::Encode(zero, bytes));
        QoiImage mismatch = MakeImage344(2, 2);
        mismatch.Pixels.pop_back();
        CHECK(!QoiCodec::Encode(mismatch, bytes));
    }

    CHECK_SECTION("本体344 / 一维 GMM 合成数据");
    {
        std::vector<Float64> data;
        Lcg344 random;
        const Float64 centers[3] = {-5.0, 0.0, 5.0};
        for (const Float64 center : centers)
        {
            for (int sample = 0; sample < 100; ++sample)
            {
                const Float64 noise =
                    static_cast<Float64>(random.NextInt(200) - 100) / 100.0;
                data.push_back(center + noise);
            }
        }
        GaussianMixture mixture(3);
        CHECK(mixture.Fit(data));
        CHECK(mixture.Fitted());
        CHECK(mixture.Components().size() == 3);
        std::vector<Float64> means;
        Float64 weightSum = 0.0;
        for (const GaussianComponent& component : mixture.Components())
        {
            means.push_back(component.Mean);
            weightSum += component.Weight;
            CHECK(component.Variance > 0.0);
        }
        std::sort(means.begin(), means.end());
        CHECK(std::fabs(means[0] + 5.0) < 0.5);
        CHECK(std::fabs(means[1]) < 0.5);
        CHECK(std::fabs(means[2] - 5.0) < 0.5);
        CHECK(std::fabs(weightSum - 1.0) < 1e-9);
        for (const GaussianComponent& component : mixture.Components())
        {
            CHECK(component.Weight > 0.2 && component.Weight < 0.45);
        }
        CHECK(std::isfinite(mixture.LogLikelihood(data)));
        CHECK(mixture.Predict(-5.0) != mixture.Predict(5.0));
        const SizeType negative = mixture.Predict(-5.0);
        CHECK(std::fabs(mixture.Components()[negative].Mean + 5.0) < 0.6);

        GaussianMixture first(3);
        GaussianMixture second(3);
        CHECK(first.Fit(data));
        CHECK(second.Fit(data));
        for (SizeType index = 0; index < 3; ++index)
        {
            CHECK(first.Components()[index].Mean
                  == second.Components()[index].Mean);
            CHECK(first.Components()[index].Variance
                  == second.Components()[index].Variance);
        }
    }

    CHECK_SECTION("本体344 / GMM 单组件与非法输入");
    {
        const std::vector<Float64> data = {1.0, 2.0, 3.0, 4.0, 5.0};
        GaussianMixture single(1);
        CHECK(single.Fit(data));
        const auto& component = single.Components()[0];
        CHECK(std::fabs(component.Weight - 1.0) < 1e-9);
        CHECK(std::fabs(component.Mean - 3.0) < 1e-9);
        CHECK(std::fabs(component.Variance - 2.0) < 1e-6);

        GaussianMixture empty(2);
        CHECK(!empty.Fit({}));
        GaussianMixture zero(0);
        CHECK(!zero.Fit(data));
        GaussianMixture tooMany(10);
        CHECK(!tooMany.Fit(data));
        std::vector<Float64> nonfinite = data;
        nonfinite[2] = std::numeric_limits<Float64>::quiet_NaN();
        GaussianMixture invalid(1);
        CHECK(!invalid.Fit(nonfinite));
    }

    CHECK_SECTION("本体344 / IMAP 基本响应");
    {
        ImapResponse response;
        SizeType consumed = 0;
        CHECK(ImapParser::ParseResponse(
            "* OK [CAPABILITY IMAP4rev1] Server ready\r\n", response, consumed));
        CHECK(response.Tag == "*");
        CHECK(response.Tokens.size() == 4);
        CHECK(response.Tokens[0].Type == ImapTokenType::Atom);
        CHECK(response.Tokens[0].Text == "OK");
        CHECK(response.Tokens[1].Type == ImapTokenType::BracketGroup);
        CHECK(response.Tokens[1].Children.size() == 2);
        CHECK(response.Tokens[1].Children[0].Text == "CAPABILITY");
        CHECK(response.Tokens[1].Children[1].Text == "IMAP4rev1");
        CHECK(response.Tokens[2].Text == "Server");
        CHECK(response.Tokens[3].Text == "ready");
        CHECK(consumed == 42);

        CHECK(ImapParser::ParseResponse(
            "A1 FETCH 1 (FLAGS (\\Seen) UID 42)\r\n", response, consumed));
        CHECK(response.Tag == "A1");
        CHECK(response.Tokens.size() == 3);
        CHECK(response.Tokens[0].Text == "FETCH");
        CHECK(response.Tokens[1].Type == ImapTokenType::Number);
        CHECK(response.Tokens[2].Type == ImapTokenType::List);
        CHECK(response.Tokens[2].Children.size() == 4);
        CHECK(response.Tokens[2].Children[0].Text == "FLAGS");
        CHECK(response.Tokens[2].Children[1].Children.size() == 1);
        CHECK(response.Tokens[2].Children[1].Children[0].Text == "\\Seen");
        CHECK(response.Tokens[2].Children[2].Text == "UID");
        CHECK(response.Tokens[2].Children[3].Type == ImapTokenType::Number);
        CHECK(response.Tokens[2].Children[3].Text == "42");

        CHECK(ImapParser::ParseResponse(
            "+ Ready for literal\r\n", response, consumed));
        CHECK(response.Tag == "+");
        CHECK(response.Tokens.size() == 3);
    }

    CHECK_SECTION("本体344 / IMAP 字面量、引号与 NIL");
    {
        ImapResponse response;
        SizeType consumed = 0;
        const std::string literal =
            "* 1 FETCH (BODY[] {5}\r\nHELLO)\r\n";
        CHECK(ImapParser::ParseResponse(literal, response, consumed));
        CHECK(consumed == literal.size());
        CHECK(response.Tokens[0].Text == "1");
        CHECK(response.Tokens[1].Text == "FETCH");
        CHECK(response.Tokens[2].Type == ImapTokenType::List);
        CHECK(response.Tokens[2].Children.size() == 2);
        CHECK(response.Tokens[2].Children[0].Text == "BODY[]");
        CHECK(response.Tokens[2].Children[1].Type == ImapTokenType::LiteralString);
        CHECK(response.Tokens[2].Children[1].Text == "HELLO");

        const std::string quoted =
            "A2 LOGIN \"user name\" \"p\\\"w\"\r\n";
        CHECK(ImapParser::ParseResponse(quoted, response, consumed));
        CHECK(response.Tokens[1].Type == ImapTokenType::QuotedString);
        CHECK(response.Tokens[1].Text == "user name");
        CHECK(response.Tokens[2].Text == "p\"w");

        CHECK(ImapParser::ParseResponse(
            "* 2 FETCH (FLAGS NIL)\r\n", response, consumed));
        CHECK(response.Tokens[2].Children[1].Type == ImapTokenType::Nil);
    }

    CHECK_SECTION("本体344 / IMAP 非法响应");
    {
        ImapResponse response;
        SizeType consumed = 0;
        const char* invalid[] = {
            "",
            "* OK (\r\n",                   // 未闭合列表
            "* OK {5}\r\nAB\r\n",           // 字面量不足
            "* OK {5}\nHELLO\r\n",          // 字面量头缺 CRLF
            "* OK {x}\r\n",                 // 长度非数字
            "* OK \"unterminated\r\n",      // 引号未闭合
            "A1\n"};                        // 缺少 CRLF
        for (const char* text : invalid)
        {
            CHECK(!ImapParser::ParseResponse(text, response, consumed));
        }
        const std::string pipelined =
            "* OK one\r\n* OK two\r\n";
        CHECK(ImapParser::ParseResponse(pipelined, response, consumed));
        CHECK(consumed == 10);
        CHECK(ImapParser::ParseResponse(pipelined.substr(consumed), response,
                                        consumed));
        CHECK(response.Tokens[0].Text == "OK");
    }
}
