// ============================================================================
//  第 338 批：Porter 词干 / Avro 二进制 / 异或线性基（3 文件 / 12 能力）
//  oracle：Porter 用论文经典词表逐词对拍；Avro 用规范字节向量；
//  线性基用 2^n 子集异或穷举集合对拍。
// ============================================================================
#include "../ASL/Text/PorterStemmer.h"
#include "../ASL/Formats/AvroBinary.h"
#include "../ASL/Algorithms/LinearBasis.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg338 final
    {
        UInt32 State = 0x33813381u;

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

    /// <summary>比较字节向量。</summary>
    std::vector<UInt8> Bytes338(std::initializer_list<int> values)
    {
        std::vector<UInt8> bytes;
        bytes.reserve(values.size());
        for (const int value : values)
        {
            bytes.push_back(static_cast<UInt8>(value));
        }
        return bytes;
    }
}  // namespace

void TestRound338()
{
    using namespace ::ASL;
    using namespace ::ASL::Text;
    using namespace ::ASL::Formats;
    using namespace ::ASL::Algorithms;

    CHECK_SECTION("本体338 / Porter 经典词表");
    {
        struct Pair final
        {
            const char* Word;
            const char* Stem;
        };
        const Pair pairs[] = {
            {"caresses", "caress"}, {"ponies", "poni"}, {"ties", "ti"},
            {"caress", "caress"},   {"cats", "cat"},     {"feed", "feed"},
            {"agreed", "agre"},     {"plastered", "plaster"},
            {"bled", "bled"},       {"motoring", "motor"}, {"sing", "sing"},
            {"conflated", "conflat"}, {"troubled", "troubl"},
            {"sized", "size"},      {"hopping", "hop"},  {"tanned", "tan"},
            {"falling", "fall"},    {"hissing", "hiss"}, {"fizzed", "fizz"},
            {"failing", "fail"},    {"filing", "file"},  {"happy", "happi"},
            {"sky", "sky"},         {"relational", "relat"},
            {"conditional", "condit"}, {"rational", "ration"},
            {"valenci", "valenc"},  {"hesitanci", "hesit"},
            {"digitizer", "digit"}, {"conformabli", "conform"},
            {"radicalli", "radic"}, {"differentli", "differ"},
            {"vileli", "vile"},     {"analogousli", "analog"},
            {"vietnamization", "vietnam"}, {"predication", "predic"},
            {"operator", "oper"},   {"feudalism", "feudal"},
            {"decisiveness", "decis"}, {"hopefulness", "hope"},
            {"callousness", "callous"}, {"formaliti", "formal"},
            {"sensitiviti", "sensit"}, {"sensibiliti", "sensibl"},
            {"triplicate", "triplic"}, {"formative", "form"},
            {"formalize", "formal"}, {"electriciti", "electr"},
            {"electrical", "electr"}, {"hopeful", "hope"},
            {"goodness", "good"},   {"revival", "reviv"},
            {"allowance", "allow"}, {"inference", "infer"},
            {"airliner", "airlin"}, {"gyroscopic", "gyroscop"},
            {"adjustable", "adjust"}, {"defensible", "defens"},
            {"irritant", "irrit"},  {"replacement", "replac"},
            {"adjustment", "adjust"}, {"dependent", "depend"},
            {"adoption", "adopt"},  {"homologou", "homolog"},
            {"communism", "commun"}, {"activate", "activ"},
            {"angulariti", "angular"}, {"homologous", "homolog"},
            {"effective", "effect"}, {"bowdlerize", "bowdler"},
            {"probate", "probat"},  {"rate", "rate"},    {"cease", "ceas"},
            {"controll", "control"}, {"roll", "roll"}};
        for (const Pair& pair : pairs)
        {
            CHECK(PorterStemmer::Stem(pair.Word) == pair.Stem);
        }
        CHECK(PorterStemmer::Stem("go") == "go");
        CHECK(PorterStemmer::Stem("") == "");
        CHECK(PorterStemmer::Stem("a") == "a");
    }

    CHECK_SECTION("本体338 / Avro zigzag 与基本类型");
    {
        CHECK(AvroBinary::ZigZagEncode(0) == 0);
        CHECK(AvroBinary::ZigZagEncode(-1) == 1);
        CHECK(AvroBinary::ZigZagEncode(1) == 2);
        CHECK(AvroBinary::ZigZagEncode(-2) == 3);
        CHECK(AvroBinary::ZigZagEncode(2) == 4);
        CHECK(AvroBinary::ZigZagEncode(-64) == 127);
        CHECK(AvroBinary::ZigZagEncode(64) == 128);
        CHECK(AvroBinary::ZigZagDecode(1) == -1);
        CHECK(AvroBinary::ZigZagDecode(2) == 1);
        CHECK(AvroBinary::ZigZagDecode(127) == -64);
        CHECK(AvroBinary::ZigZagDecode(128) == 64);

        std::vector<UInt8> bytes;
        AvroBinary::WriteLong(64, bytes);
        const std::vector<UInt8> sixtyFour = Bytes338({0x80, 0x01});
        CHECK(bytes == sixtyFour);
        bytes.clear();
        AvroBinary::WriteLong(-1, bytes);
        CHECK(bytes == Bytes338({0x01}));

        Lcg338 random;
        for (int round = 0; round < 200; ++round)
        {
            const Int64 value = static_cast<Int64>(
                (static_cast<UInt64>(random.Next()) << 32)
                | random.Next());
            bytes.clear();
            AvroBinary::WriteLong(value, bytes);
            Int64 decoded = 0;
            SizeType consumed = 0;
            CHECK(AvroBinary::ReadLong(bytes.data(), bytes.size(), decoded,
                                       consumed));
            CHECK(decoded == value);
            CHECK(consumed == bytes.size());
        }
        bytes.assign(10, 0x80);
        Int64 decoded = 0;
        SizeType consumed = 0;
        CHECK(!AvroBinary::ReadLong(bytes.data(), bytes.size(), decoded,
                                    consumed));

        bytes.clear();
        AvroBinary::WriteInt(-123456, bytes);
        Int32 intValue = 0;
        CHECK(AvroBinary::ReadInt(bytes.data(), bytes.size(), intValue, consumed));
        CHECK(intValue == -123456);
        bytes.clear();
        AvroBinary::WriteLong(1ll << 40, bytes);
        CHECK(!AvroBinary::ReadInt(bytes.data(), bytes.size(), intValue,
                                   consumed));

        bool flag = false;
        bytes = Bytes338({1});
        CHECK(AvroBinary::ReadBoolean(bytes.data(), bytes.size(), flag, consumed));
        CHECK(flag);
        bytes = Bytes338({2});
        CHECK(!AvroBinary::ReadBoolean(bytes.data(), bytes.size(), flag,
                                       consumed));

        Float32 floatValue = 1.0f;
        bytes.clear();
        AvroBinary::WriteFloat(floatValue, bytes);
        CHECK(bytes == Bytes338({0x00, 0x00, 0x80, 0x3F}));
        Float32 floatOut = 0.0f;
        CHECK(AvroBinary::ReadFloat(bytes.data(), bytes.size(), floatOut,
                                    consumed));
        CHECK(floatOut == 1.0f);

        Float64 doubleValue = -2.5;
        bytes.clear();
        AvroBinary::WriteDouble(doubleValue, bytes);
        Float64 doubleOut = 0.0;
        CHECK(AvroBinary::ReadDouble(bytes.data(), bytes.size(), doubleOut,
                                     consumed));
        CHECK(doubleOut == doubleValue);
        CHECK(std::memcmp(&doubleValue, &doubleOut, sizeof(doubleOut)) == 0);
    }

    CHECK_SECTION("本体338 / Avro bytes、string、数组与映射");
    {
        std::vector<UInt8> bytes;
        AvroBinary::WriteString("foo", bytes);
        const std::vector<UInt8> foo = Bytes338({0x06, 'f', 'o', 'o'});
        CHECK(bytes == foo);
        std::string text;
        SizeType consumed = 0;
        CHECK(AvroBinary::ReadString(bytes.data(), bytes.size(), text, consumed));
        CHECK(text == "foo");
        CHECK(consumed == bytes.size());

        std::vector<UInt8> raw;
        AvroBinary::WriteBytes(Bytes338({0xDE, 0xAD}), raw);
        CHECK(raw == Bytes338({0x04, 0xDE, 0xAD}));
        std::vector<UInt8> rawOut;
        CHECK(AvroBinary::ReadBytes(raw.data(), raw.size(), rawOut, consumed));
        CHECK(rawOut == Bytes338({0xDE, 0xAD}));
        // 负长度。
        const std::vector<UInt8> negativeLength = Bytes338({0x01});
        CHECK(!AvroBinary::ReadBytes(negativeLength.data(),
                                     negativeLength.size(), rawOut, consumed));
        // 长度超过剩余字节。
        const std::vector<UInt8> overrun = Bytes338({0x08, 0x01});
        CHECK(!AvroBinary::ReadBytes(overrun.data(), overrun.size(), rawOut,
                                     consumed));

        const std::vector<Int64> numbers = {1, 2, 3};
        raw.clear();
        AvroBinary::WriteLongArray(numbers, raw);
        CHECK(raw == Bytes338({0x06, 0x02, 0x04, 0x06, 0x00}));
        std::vector<Int64> numbersOut;
        CHECK(AvroBinary::ReadLongArray(raw.data(), raw.size(), numbersOut,
                                        consumed));
        CHECK(numbersOut == numbers);
        CHECK(consumed == raw.size());

        // 负块计数 + 块字节数（3 个 long 占 3 字节）。
        std::vector<UInt8> blocked;
        AvroBinary::WriteLong(-3, blocked);
        AvroBinary::WriteLong(3, blocked);
        AvroBinary::WriteLong(1, blocked);
        AvroBinary::WriteLong(2, blocked);
        AvroBinary::WriteLong(3, blocked);
        AvroBinary::WriteLong(0, blocked);
        CHECK(AvroBinary::ReadLongArray(blocked.data(), blocked.size(),
                                        numbersOut, consumed));
        CHECK(numbersOut == numbers);
        // 声明的块字节数错误必须拒绝。
        std::vector<UInt8> wrongBlock = blocked;
        wrongBlock[1] = 0x08;  // 4 而非 3
        CHECK(!AvroBinary::ReadLongArray(wrongBlock.data(), wrongBlock.size(),
                                         numbersOut, consumed));

        const std::vector<std::string> strings = {"a", "bb"};
        raw.clear();
        AvroBinary::WriteStringArray(strings, raw);
        const std::vector<UInt8> stringBytes = Bytes338({
            0x04, 0x02, 'a', 0x04, 'b', 'b', 0x00});
        CHECK(raw == stringBytes);
        std::vector<std::string> stringsOut;
        CHECK(AvroBinary::ReadStringArray(raw.data(), raw.size(), stringsOut,
                                          consumed));
        CHECK(stringsOut == strings);

        const std::vector<std::pair<std::string, Int64>> map = {{"a", 1}};
        raw.clear();
        AvroBinary::WriteStringLongMap(map, raw);
        const std::vector<UInt8> mapBytes = Bytes338({
            0x02, 0x02, 'a', 0x02, 0x00});
        CHECK(raw == mapBytes);
        std::vector<std::pair<std::string, Int64>> mapOut;
        CHECK(AvroBinary::ReadStringLongMap(raw.data(), raw.size(), mapOut,
                                            consumed));
        CHECK(mapOut.size() == 1);
        CHECK(mapOut[0].first == "a" && mapOut[0].second == 1);

        raw.clear();
        AvroBinary::WriteLongArray({}, raw);
        CHECK(raw == Bytes338({0x00}));
        CHECK(AvroBinary::ReadLongArray(raw.data(), raw.size(), numbersOut,
                                        consumed));
        CHECK(numbersOut.empty());

        Lcg338 random;
        for (int round = 0; round < 50; ++round)
        {
            std::vector<std::string> randomStrings;
            const int count = random.NextInt(6);
            for (int index = 0; index < count; ++index)
            {
                std::string value;
                const int length = random.NextInt(8);
                for (int character = 0; character < length; ++character)
                {
                    value.push_back(static_cast<char>('a' + random.NextInt(26)));
                }
                randomStrings.push_back(value);
            }
            std::vector<UInt8> encoded;
            AvroBinary::WriteStringArray(randomStrings, encoded);
            std::vector<std::string> decoded;
            CHECK(AvroBinary::ReadStringArray(encoded.data(), encoded.size(),
                                              decoded, consumed));
            CHECK(decoded == randomStrings);
            CHECK(consumed == encoded.size());
        }
    }

    CHECK_SECTION("本体338 / 异或线性基基础");
    {
        LinearBasis basis;
        CHECK(basis.Rank() == 0);
        basis.Insert(1);
        basis.Insert(2);
        basis.Insert(4);
        CHECK(basis.Rank() == 3);
        CHECK(basis.MaximumXor() == 7);
        CHECK(basis.Represents(3));
        CHECK(basis.Represents(5));
        CHECK(basis.Represents(6));
        CHECK(basis.Represents(7));
        CHECK(!basis.Represents(8));
        for (UInt64 index = 0; index < 8; ++index)
        {
            UInt64 value = 0;
            CHECK(basis.KthSmallest(index, value));
            CHECK(value == index);
        }
        UInt64 value = 0;
        CHECK(!basis.KthSmallest(8, value));

        basis.Insert(0);
        basis.Insert(5);
        CHECK(basis.Rank() == 3);
        basis.Clear();
        CHECK(basis.Rank() == 0);
        CHECK(basis.MaximumXor() == 0);
        CHECK(basis.KthSmallest(0, value));
        CHECK(value == 0);
        CHECK(!basis.KthSmallest(1, value));
        CHECK(basis.Represents(0));
        CHECK(!basis.Represents(1));

        LinearBasis seeded;
        seeded.Insert(0x0F);
        seeded.Insert(0xF0);
        CHECK(seeded.MaximumXor(0x33) == (0x33 ^ 0x0F ^ 0xF0));
    }

    CHECK_SECTION("本体338 / 线性基与子集异或穷举对拍");
    {
        Lcg338 random;
        for (int round = 0; round < 10; ++round)
        {
            const SizeType count = 12;
            std::vector<UInt64> values;
            for (SizeType index = 0; index < count; ++index)
            {
                values.push_back(static_cast<UInt64>(random.Next())
                                 & 0xFFFFull);
            }
            std::set<UInt64> span;
            for (UInt32 mask = 0; mask < (1u << count); ++mask)
            {
                UInt64 value = 0;
                for (SizeType index = 0; index < count; ++index)
                {
                    if (((mask >> index) & 1u) != 0)
                    {
                        value ^= values[index];
                    }
                }
                span.insert(value);
            }
            LinearBasis basis;
            for (const UInt64 value : values)
            {
                basis.Insert(value);
            }
            SizeType expectedRank = 0;
            while ((1ull << expectedRank) < span.size())
            {
                ++expectedRank;
            }
            CHECK(basis.Rank() == expectedRank);
            CHECK(span.count(basis.MaximumXor()) == 1);
            CHECK(basis.MaximumXor() == *span.rbegin());
            UInt64 bestCoset = 0;
            for (const UInt64 member : span)
            {
                bestCoset = std::max(bestCoset, member ^ 0xA5A5ull);
            }
            CHECK(basis.MaximumXor(0xA5A5ull) == bestCoset);
            for (UInt64 value = 0; value < 64; ++value)
            {
                CHECK(basis.Represents(value) == (span.count(value) != 0));
            }
            UInt64 index = 0;
            for (const UInt64 expected : span)
            {
                UInt64 actual = 0;
                CHECK(basis.KthSmallest(index, actual));
                CHECK(actual == expected);
                ++index;
            }
            UInt64 dummy = 0;
            CHECK(!basis.KthSmallest(index, dummy));
        }

        // 满秩 64 位：任意下标都有效。
        LinearBasis full;
        for (SizeType bit = 0; bit < 64; ++bit)
        {
            full.Insert(1ull << bit);
        }
        CHECK(full.Rank() == 64);
        CHECK(full.MaximumXor() == ~0ull);
        UInt64 value = 0;
        CHECK(full.KthSmallest(~0ull, value));
        CHECK(value == ~0ull);
        CHECK(full.KthSmallest(0, value));
        CHECK(value == 0);
        CHECK(full.Represents(0x0123456789ABCDEFull));
    }
}
