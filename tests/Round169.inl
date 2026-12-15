// ============================================================================
//  第 169 批：编码/压缩（RLE / LZW / Base58 / UTF-16）
//  oracle：tools/round169_oracle.py
// ============================================================================
void TestRound169()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    {
        CHECK_SECTION("压缩169 / 游程编码");
        for (const auto& c : RlCases)
        {
            const std::vector<UInt8> data(c.data, c.data + c.length);
            const auto pairs = Compression::RleEncoding::Encode(data);
            CHECK(static_cast<int>(pairs.size()) == c.pairCount * 2);
            for (int i = 0; i < c.pairCount * 2 && i < static_cast<int>(pairs.size()); ++i)
            {
                CHECK(pairs[i] == c.pairs[i]);
            }
            CHECK(Compression::RleEncoding::Decode(pairs) == data);
        }
        CHECK(Compression::RleEncoding::Encode({}).empty());
    }
    {
        CHECK_SECTION("压缩169 / LZW 字典压缩");
        for (const auto& c : LzwVCases)
        {
            const std::vector<UInt8> data(c.data, c.data + c.length);
            const auto codes = Compression::LzwCompression::Encode(data);
            CHECK(static_cast<int>(codes.size()) == c.codeCount);
            for (int i = 0; i < c.codeCount && i < static_cast<int>(codes.size()); ++i)
            {
                CHECK(codes[i] == c.codes[i]);
            }
            CHECK(Compression::LzwCompression::Decode(codes) == data);
        }
    }
    {
        CHECK_SECTION("文本169 / Base58 编解码");
        for (const auto& c : Bs58Cases)
        {
            const std::vector<UInt8> data(c.bytes, c.bytes + c.byteCount);
            const auto encoded = Text::Base58::Encode(data);
            CHECK(encoded == StringView(c.encoded));
            std::vector<UInt8> decoded;
            CHECK(Text::Base58::Decode(encoded, decoded));
            CHECK(decoded == data);
        }
        std::vector<UInt8> output;
        CHECK(!Text::Base58::Decode(StringView("0OIl"), output));   // 非字母表字符
    }
    {
        CHECK_SECTION("文本169 / UTF-16 代理对");
        for (const auto& c : Utf16VCases)
        {
            UInt16 words[2] = {0, 0};
            const SizeType count = Text::Utf16Codec::Encode(c.codepoint, words);
            CHECK(static_cast<int>(count) == c.wordCount);
            CHECK(words[0] == c.words[0]);
            if (count == 2) { CHECK(words[1] == c.words[1]); }
            SizeType consumed = 0;
            UInt32 codePoint = 0;
            CHECK(Text::Utf16Codec::Decode(words, count, consumed, codePoint));
            CHECK(codePoint == c.codepoint && consumed == count);
        }
        const UInt16 loneSurrogate[1] = {0xDC00};
        SizeType consumed = 0;
        UInt32 codePoint = 0;
        CHECK(!Text::Utf16Codec::Decode(loneSurrogate, 1, consumed, codePoint));
        CHECK(Text::Utf16Codec::Encode(0x110000, nullptr) == 0);
    }
}
