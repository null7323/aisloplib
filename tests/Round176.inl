// ============================================================================
//  第 176 批：编码与古典密码（6 模块）
//  oracle：tools/round176_oracle.py（Base32 用 Python base64.b32encode 对拍）
// ============================================================================
#include "../ASL/Text/Base32Encoding.h"
#include "../ASL/Text/Base85Encoding.h"
#include "../ASL/Text/MorseCode.h"
#include "../ASL/Text/BraillePattern.h"
#include "../ASL/Text/CaesarCipher.h"
#include "../ASL/Collections/CuckooFilterLite.h"

#include <vector>

void TestRound176()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) Base32
    {
        CHECK_SECTION("文本176 / Base32 编码");
        for (const auto& c : B32VCases)
        {
            const std::vector<UInt8> data(c.bytes, c.bytes + c.byteCount);
            const auto encoded = Text::Base32Encoding::Encode(data);
            CHECK(encoded == StringView(c.encoded));
            std::vector<UInt8> decoded;
            CHECK(Text::Base32Encoding::Decode(encoded, decoded));
            CHECK(decoded == data);
        }
        std::vector<UInt8> output;
        CHECK(!Text::Base32Encoding::Decode(StringView("!!!!"), output));
    }

    // 2) Base85
    {
        CHECK_SECTION("文本176 / Base85 编码");
        for (const auto& c : B85VCases)
        {
            const std::vector<UInt8> data(c.bytes, c.bytes + c.byteCount);
            const auto encoded = Text::Base85Encoding::Encode(data);
            CHECK(encoded == StringView(c.encoded));
            std::vector<UInt8> decoded;
            CHECK(Text::Base85Encoding::Decode(encoded, decoded));
            for (SizeType i = 0; i < data.size(); ++i) { CHECK(decoded[i] == data[i]); }
        }
        std::vector<UInt8> output;
        CHECK(!Text::Base85Encoding::Decode(StringView("abc"), output));   // 长度非 5 倍数
    }

    // 3) 摩尔斯
    {
        CHECK_SECTION("文本176 / 摩尔斯电码");
        for (const auto& c : MorsVCases)
        {
            const auto encoded = Text::MorseCode::Encode(StringView(c.text));
            CHECK(encoded == StringView(c.encoded));
            CHECK(Text::MorseCode::Decode(encoded) == StringView(c.text));
        }
        CHECK(Text::MorseCode::Encode(StringView("sos")) == StringView("... --- ..."));
    }

    // 4) 盲文
    {
        CHECK_SECTION("文本176 / 盲文点阵");
        for (const auto& c : BrlVCases)
        {
            CHECK(Text::BraillePattern::Encode(c.letter) == c.dots);
            CHECK(Text::BraillePattern::Decode(c.dots) == c.letter);
        }
        CHECK(Text::BraillePattern::Encode('A') == -1);
        CHECK(Text::BraillePattern::IsEmpty(0));
    }

    // 5) 凯撒 / ROT13
    {
        CHECK_SECTION("文本176 / 凯撒与 ROT13");
        for (const auto& c : RotVCases)
        {
            CHECK(Text::CaesarCipher::Apply(StringView(c.input), c.shift) == StringView(c.expected));
        }
        const auto once = Text::CaesarCipher::Rot13(StringView("Hello, World!"));
        CHECK(Text::CaesarCipher::Rot13(once) == StringView("Hello, World!"));   // 自反
    }

    // 6) 布谷鸟过滤器
    {
        CHECK_SECTION("集合176 / 布谷鸟过滤器");
        for (const auto& c : CfNCases)
        {
            Collections::CuckooFilterLite filter(static_cast<SizeType>(c.bucketCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                const Int32 got = (op.kind == 0)
                    ? (filter.Insert(op.value) ? 1 : 0)
                    : (filter.Contains(op.value) ? 1 : 0);
                CHECK(got == op.expected);
            }
        }
    }
}
