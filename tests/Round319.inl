// ============================================================================
//  第 319 批：rANS / LZ4 块 / 自适应算术编码
//  所有编解码都用随机、偏斜、长程重复与单符号数据做往返校验，并覆盖错误路径。
// ============================================================================
#include "../ASL/Compression/RansCoder.h"
#include "../ASL/Compression/Lz4Block.h"
#include "../ASL/Compression/RangeCoder.h"

#include <cstring>
#include <random>
#include <vector>

namespace
{
    std::vector<::ASL::UInt8> MakeText319(std::size_t size)
    {
        const char* words[] = {"the ", "quick ", "brown ", "fox ", "jumps ",
                               "over ", "lazy ", "dog ", "entropy ", "coding "};
        std::vector<::ASL::UInt8> data;
        data.reserve(size);
        unsigned state = 99;
        while (data.size() < size)
        {
            state = state * 1664525u + 1013904223u;
            const char* word = words[(state >> 16) % 10];
            const std::size_t length = std::strlen(word);
            for (std::size_t i = 0; i < length && data.size() < size; ++i)
            {
                data.push_back(static_cast<::ASL::UInt8>(word[i]));
            }
        }
        return data;
    }
}  // namespace

void TestRound319()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Compression;

    CHECK_SECTION("Compression319 / rANS");
    {
        const std::vector<UInt8> text = MakeText319(5000);
        RansModel model;
        CHECK(RansCoder::BuildModel(text.data(), text.size(), model));
        UInt32 total = 0;
        for (UInt32 symbol = 0; symbol < 256; ++symbol) { total += model.Frequency[symbol]; }
        CHECK(total == 4096u);

        const auto encoded = RansCoder::Encode(text.data(), text.size(), model);
        CHECK(!encoded.empty());
        std::vector<UInt8> decoded;
        CHECK(RansCoder::Decode(encoded.data(), encoded.size(), text.size(), model, decoded));
        CHECK(decoded == text);

        // 确定性：同输入同模型必须产生同码流。
        const auto encodedAgain = RansCoder::Encode(text.data(), text.size(), model);
        CHECK(encoded == encodedAgain);

        // 空输入。
        std::vector<UInt8> emptyDecoded;
        CHECK(RansCoder::Decode(nullptr, 0, 0, model, emptyDecoded));
        CHECK(RansCoder::Encode(nullptr, 0, model).empty());

        // 单符号。
        std::vector<UInt8> single(1000, 0x5A);
        RansModel singleModel;
        CHECK(RansCoder::BuildModel(single.data(), single.size(), singleModel));
        const auto singleEncoded = RansCoder::Encode(single.data(), single.size(),
                                                     singleModel);
        std::vector<UInt8> singleDecoded;
        CHECK(RansCoder::Decode(singleEncoded.data(), singleEncoded.size(),
                                single.size(), singleModel, singleDecoded));
        CHECK(singleDecoded == single);

        // 零频符号：输入里包含模型中频率为 0 的符号时拒绝编码。
        std::vector<UInt8> onlyA(10, 'A');
        RansModel onlyAModel;
        CHECK(RansCoder::BuildModel(onlyA.data(), onlyA.size(), onlyAModel));
        CHECK(RansCoder::Encode(text.data(), text.size(), onlyAModel).empty());

        // 截断码流必须失败。
        CHECK(!RansCoder::Decode(encoded.data(), encoded.size() - 1, text.size(),
                                 model, decoded));
    }

    CHECK_SECTION("Compression319 / LZ4 块");
    {
        const std::vector<UInt8> text = MakeText319(20000);
        const auto encoded = Lz4Block::Compress(text.data(), text.size());
        CHECK(!encoded.empty());
        CHECK(encoded.size() < text.size());
        std::vector<UInt8> decoded;
        CHECK(Lz4Block::Decompress(encoded.data(), encoded.size(), text.size(), decoded));
        CHECK(decoded == text);

        // 重叠匹配（offset 1）。
        std::vector<UInt8> repeated(4096, 'x');
        const auto repeatedEncoded = Lz4Block::Compress(repeated.data(), repeated.size());
        std::vector<UInt8> repeatedDecoded;
        CHECK(Lz4Block::Decompress(repeatedEncoded.data(), repeatedEncoded.size(),
                                   repeated.size(), repeatedDecoded));
        CHECK(repeatedDecoded == repeated);
        CHECK(repeatedEncoded.size() < 64u);

        // 随机数据（可能略微膨胀）。
        std::mt19937 rng(123);
        std::vector<UInt8> random(3000);
        for (UInt8& value : random) { value = static_cast<UInt8>(rng()); }
        const auto randomEncoded = Lz4Block::Compress(random.data(), random.size());
        std::vector<UInt8> randomDecoded;
        CHECK(Lz4Block::Decompress(randomEncoded.data(), randomEncoded.size(),
                                   random.size(), randomDecoded));
        CHECK(randomDecoded == random);

        // 空输入与纯 literal 序列。
        std::vector<UInt8> emptyDecoded;
        CHECK(Lz4Block::Decompress(nullptr, 0, 0, emptyDecoded));
        const UInt8 literals[] = {0x30, 'a', 'b', 'c'};
        CHECK(Lz4Block::Decompress(literals, sizeof(literals), 3, emptyDecoded));
        CHECK(emptyDecoded.size() == 3u && emptyDecoded[2] == 'c');

        // 非法 offset 与错误的原始长度。
        const UInt8 badOffset[] = {0x10, 'a', 0x09, 0x00, 0x00};
        CHECK(!Lz4Block::Decompress(badOffset, sizeof(badOffset), 4, emptyDecoded));
        CHECK(!Lz4Block::Decompress(encoded.data(), encoded.size(),
                                    text.size() - 1, emptyDecoded));
    }

    CHECK_SECTION("Compression319 / 自适应算术编码");
    {
        const std::vector<UInt8> text = MakeText319(20000);
        const auto encoded = RangeCoder::Encode(text.data(), text.size());
        CHECK(!encoded.empty());
        std::vector<UInt8> decoded;
        CHECK(RangeCoder::Decode(encoded.data(), encoded.size(), text.size(), decoded));
        CHECK(decoded == text);
        CHECK(encoded.size() < text.size());

        // 长输入触发频率减半。
        std::vector<UInt8> longRun(200000);
        unsigned state = 7;
        for (UInt8& value : longRun)
        {
            state = state * 1103515245u + 12345u;
            value = static_cast<UInt8>((state >> 24) % 7 + 'a');
        }
        const auto longEncoded = RangeCoder::Encode(longRun.data(), longRun.size());
        std::vector<UInt8> longDecoded;
        CHECK(RangeCoder::Decode(longEncoded.data(), longEncoded.size(),
                                 longRun.size(), longDecoded));
        CHECK(longDecoded == longRun);

        // 全 256 符号。
        std::vector<UInt8> allSymbols(1024);
        for (std::size_t i = 0; i < allSymbols.size(); ++i)
        {
            allSymbols[i] = static_cast<UInt8>(i & 0xFFu);
        }
        const auto allEncoded = RangeCoder::Encode(allSymbols.data(), allSymbols.size());
        std::vector<UInt8> allDecoded;
        CHECK(RangeCoder::Decode(allEncoded.data(), allEncoded.size(),
                                 allSymbols.size(), allDecoded));
        CHECK(allDecoded == allSymbols);

        // 空输入。
        std::vector<UInt8> emptyDecoded;
        CHECK(RangeCoder::Decode(nullptr, 0, 0, emptyDecoded));
        CHECK(RangeCoder::Encode(nullptr, 0).empty());
    }
}
