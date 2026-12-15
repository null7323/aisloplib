// ============================================================================
//  第 342 批：RESP 编解码 / 最小树形图 / BCP47（3 文件 / 12 能力）
//  oracle：RESP 用协议手工向量与流水线消费；树形图与边子集暴力最优对拍；
//  BCP47 用规范大小写与非法标签表。
// ============================================================================
#include "../ASL/Net/RedisResp.h"
#include "../ASL/Algorithms/MinimumArborescence.h"
#include "../ASL/Globalization/Bcp47.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg342 final
    {
        UInt32 State = 0x34213421u;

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

    /// <summary>文本转字节。</summary>
    std::vector<UInt8> Bytes342(const std::string& text)
    {
        return std::vector<UInt8>(text.begin(), text.end());
    }

    /// <summary>字节转文本。</summary>
    std::string Text342(const std::vector<UInt8>& bytes)
    {
        return std::string(reinterpret_cast<const char*>(bytes.data()),
                           bytes.size());
    }

    /// <summary>可移植 popcount（测试只用小图）。</summary>
    int Popcount342(UInt64 value) noexcept
    {
        int count = 0;
        while (value != 0)
        {
            count += static_cast<int>(value & 1ull);
            value >>= 1;
        }
        return count;
    }

    /// <summary>暴力最小树形图（枚举 n-1 条边）。</summary>
    bool BruteArborescence342(SizeType nodeCount,
                              const std::vector<ASL::Algorithms::ArborescenceEdge>& edges,
                              SizeType root, ASL::Int64& best)
    {
        using namespace ASL::Algorithms;
        if (nodeCount <= 1)
        {
            best = 0;
            return nodeCount == 1;
        }
        best = std::numeric_limits<ASL::Int64>::max();
        bool found = false;
        const SizeType edgeCount = edges.size();
        if (edgeCount < nodeCount - 1)
        {
            return false;
        }
        const UInt64 limit = 1ull << edgeCount;
        for (UInt64 mask = 0; mask < limit; ++mask)
        {
            if (Popcount342(mask) != static_cast<int>(nodeCount - 1))
            {
                continue;
            }
            std::vector<int> parent(nodeCount, -1);
            std::vector<int> indegree(nodeCount, 0);
            ASL::Int64 total = 0;
            bool usable = true;
            for (SizeType index = 0; index < edgeCount; ++index)
            {
                if (((mask >> index) & 1ull) == 0)
                {
                    continue;
                }
                const auto& edge = edges[index];
                ++indegree[edge.To];
                if (parent[edge.To] != -1)
                {
                    usable = false;
                    break;
                }
                parent[edge.To] = static_cast<int>(edge.From);
                total += edge.Weight;
            }
            if (!usable || indegree[root] != 0)
            {
                continue;
            }
            for (SizeType node = 0; node < nodeCount && usable; ++node)
            {
                if (node == root)
                {
                    continue;
                }
                if (parent[node] == -1)
                {
                    usable = false;
                    break;
                }
                int cursor = static_cast<int>(node);
                SizeType steps = 0;
                while (cursor != static_cast<int>(root) && steps <= nodeCount)
                {
                    cursor = parent[static_cast<SizeType>(cursor)];
                    if (cursor < 0)
                    {
                        usable = false;
                        break;
                    }
                    ++steps;
                }
                if (!usable || steps > nodeCount)
                {
                    usable = false;
                }
            }
            if (usable && total < best)
            {
                best = total;
                found = true;
            }
        }
        return found;
    }
}  // namespace

void TestRound342()
{
    using namespace ::ASL;
    using namespace ::ASL::Net;
    using namespace ::ASL::Algorithms;
    using namespace ::ASL::Globalization;

    CHECK_SECTION("本体342 / RESP2 基础类型");
    {
        const std::vector<std::pair<std::string, RespType>> cases = {
            {"+OK\r\n", RespType::SimpleString},
            {"-ERR bad\r\n", RespType::Error},
            {":12345\r\n", RespType::Integer},
            {"$-1\r\n", RespType::Null},
            {"*2\r\n$3\r\nfoo\r\n:7\r\n", RespType::Array}};
        for (const auto& item : cases)
        {
            const std::vector<UInt8> bytes = Bytes342(item.first);
            RespValue value;
            SizeType consumed = 0;
            CHECK(RespCodec::Parse(bytes, value, consumed));
            CHECK(consumed == bytes.size());
            CHECK(value.Type == item.second);
        }

        const std::vector<UInt8> simple = Bytes342("+OK\r\n");
        RespValue value;
        SizeType consumed = 0;
        CHECK(RespCodec::Parse(simple, value, consumed));
        CHECK(value.Text == "OK");

        const std::vector<UInt8> bulk = Bytes342("$5\r\nhello\r\n");
        CHECK(RespCodec::Parse(bulk, value, consumed));
        CHECK(value.Type == RespType::BulkString);
        CHECK(value.Text == "hello");

        const std::vector<UInt8> array = Bytes342("*2\r\n$3\r\nfoo\r\n:7\r\n");
        CHECK(RespCodec::Parse(array, value, consumed));
        CHECK(value.Elements.size() == 2);
        CHECK(value.Elements[0].Text == "foo");
        CHECK(value.Elements[1].Integer == 7);
        std::vector<UInt8> serialized;
        CHECK(RespCodec::Serialize(value, serialized));
        CHECK(serialized == array);

        RespValue nullValue = RespValue::NullValue();
        CHECK(RespCodec::Serialize(nullValue, serialized));
        CHECK(Text342(serialized) == "_\r\n");

        RespValue integer = RespValue::IntegerValue(-42);
        CHECK(RespCodec::Serialize(integer, serialized));
        CHECK(Text342(serialized) == ":-42\r\n");
    }

    CHECK_SECTION("本体342 / RESP3 类型与流水线");
    {
        struct Case final
        {
            const char* Wire;
            RespType Type;
        };
        const Case cases[] = {
            {"_\r\n", RespType::Null},
            {"#t\r\n", RespType::Boolean},
            {"#f\r\n", RespType::Boolean},
            {"(123456789012345678901234567890\r\n", RespType::BigNumber},
            {"!5\r\nERR x\r\n", RespType::BlobError},
            {"=8\r\ntxt:abcd\r\n", RespType::VerbatimString},
            {"%2\r\n+a\r\n:1\r\n+b\r\n:2\r\n", RespType::Map},
            {"~2\r\n+a\r\n+b\r\n", RespType::Set},
            {">1\r\n+x\r\n", RespType::Push}};
        for (const Case& item : cases)
        {
            const std::vector<UInt8> bytes = Bytes342(item.Wire);
            RespValue value;
            SizeType consumed = 0;
            CHECK(RespCodec::Parse(bytes, value, consumed));
            CHECK(consumed == bytes.size());
            CHECK(value.Type == item.Type);
        }

        RespValue value;
        SizeType consumed = 0;
        const std::vector<UInt8> map = Bytes342("%2\r\n+a\r\n:1\r\n+b\r\n:2\r\n");
        CHECK(RespCodec::Parse(map, value, consumed));
        CHECK(value.Elements.size() == 4);
        CHECK(value.Elements[0].Text == "a");
        CHECK(value.Elements[3].Integer == 2);
        std::vector<UInt8> serialized;
        CHECK(RespCodec::Serialize(value, serialized));
        CHECK(serialized == map);

        const std::vector<UInt8> pipelined = Bytes342("+ONE\r\n+SECOND\r\n");
        CHECK(RespCodec::Parse(pipelined, value, consumed));
        CHECK(value.Text == "ONE");
        CHECK(consumed == 6);
        RespValue second;
        CHECK(RespCodec::Parse(pipelined.data() + consumed,
                               pipelined.size() - consumed, second, consumed));
        CHECK(second.Text == "SECOND");

        // 嵌套数组与深度上限。
        std::string deep;
        for (int level = 0; level < 70; ++level)
        {
            deep += "*1\r\n";
        }
        deep += "+x\r\n";
        const std::vector<UInt8> deepBytes = Bytes342(deep);
        RespValue deepValue;
        CHECK(!RespCodec::Parse(deepBytes, deepValue, consumed));
    }

    CHECK_SECTION("本体342 / RESP 非法输入");
    {
        const char* invalid[] = {
            "?\r\n",          // 未知类型
            "$3\r\nab\r\n",   // 长度不符
            "*2\r\n+a\r\n",   // 元素不足
            "#x\r\n",         // 非法布尔
            ",abc\r\n",       // 非法 double
            "$-2\r\n",        // 非法负长度
            "*1\r\n",         // 数组不完整
            "!2\r\nx\r\n",    // blob 长度不符
            "=3\r\nabc\r\n"}; // verbatim 长度不足
        for (const char* wire : invalid)
        {
            const std::vector<UInt8> bytes = Bytes342(wire);
            RespValue value;
            SizeType consumed = 0;
            CHECK(!RespCodec::Parse(bytes, value, consumed));
        }
        RespValue value;
        SizeType consumed = 0;
        const std::vector<UInt8> empty;
        CHECK(!RespCodec::Parse(empty, value, consumed));
        RespValue map;
        map.Type = RespType::Map;
        map.Elements.push_back(RespValue::Simple("odd"));
        std::vector<UInt8> serialized;
        CHECK(!RespCodec::Serialize(map, serialized));
    }

    CHECK_SECTION("本体342 / 最小树形图手工用例");
    {
        Int64 total = 0;
        CHECK(MinimumArborescence::Solve(
            1, {}, 0, total));
        CHECK(total == 0);
        CHECK(!MinimumArborescence::Solve(0, {}, 0, total));

        const std::vector<ArborescenceEdge> chain = {
            {0, 1, 2}, {1, 2, 3}};
        CHECK(MinimumArborescence::Solve(3, chain, 0, total));
        CHECK(total == 5);

        const std::vector<ArborescenceEdge> unreachable = {{0, 1, 1}};
        CHECK(!MinimumArborescence::Solve(3, unreachable, 0, total));

        const std::vector<ArborescenceEdge> cycle = {
            {0, 1, 10}, {0, 2, 10}, {1, 2, 1}, {2, 1, 1}};
        CHECK(MinimumArborescence::Solve(3, cycle, 0, total));
        CHECK(total == 11);

        const std::vector<ArborescenceEdge> negative = {
            {0, 1, -5}, {1, 2, -2}, {0, 2, 10}};
        CHECK(MinimumArborescence::Solve(3, negative, 0, total));
        CHECK(total == -7);

        CHECK(!MinimumArborescence::Solve(3, chain, 5, total));
    }

    CHECK_SECTION("本体342 / 最小树形图随机暴力对拍");
    {
        Lcg342 random;
        for (int round = 0; round < 12; ++round)
        {
            const SizeType nodeCount = 5;
            std::vector<ArborescenceEdge> edges;
            const int edgeCount = 8 + random.NextInt(5);
            for (int edge = 0; edge < edgeCount; ++edge)
            {
                UInt32 from = static_cast<UInt32>(
                    random.NextInt(static_cast<int>(nodeCount)));
                UInt32 to = static_cast<UInt32>(
                    random.NextInt(static_cast<int>(nodeCount)));
                if (from == to)
                {
                    to = (to + 1) % static_cast<UInt32>(nodeCount);
                }
                edges.push_back(ArborescenceEdge{
                    from, to, static_cast<Int64>(random.NextInt(13) - 3)});
            }
            Int64 expected = 0;
            const bool possible = BruteArborescence342(nodeCount, edges, 0,
                                                       expected);
            Int64 actual = 0;
            const bool solved = MinimumArborescence::Solve(nodeCount, edges, 0,
                                                           actual);
            CHECK(solved == possible);
            if (solved && possible)
            {
                CHECK(actual == expected);
            }
        }
    }

    CHECK_SECTION("本体342 / BCP47 解析与规范化");
    {
        struct Case final
        {
            const char* Input;
            const char* Canonical;
        };
        const Case cases[] = {
            {"en", "en"},
            {"EN-us", "en-US"},
            {"zh-hans-cn", "zh-Hans-CN"},
            {"de-CH-1901", "de-CH-1901"},
            {"sl-rozaj-biske", "sl-rozaj-biske"},
            {"zh-cmn-Hans-CN", "zh-cmn-Hans-CN"},
            {"es-419", "es-419"},
            {"en-US-x-twain", "en-US-x-twain"},
            {"en-a-bbb-b-ccc", "en-a-bbb-b-ccc"},
            {"en-a-bbb-x-ccc", "en-a-bbb-x-ccc"},
            {"x-private", "x-private"}};
        for (const Case& item : cases)
        {
            CHECK(Bcp47::Canonicalize(item.Input) == item.Canonical);
            CHECK(Bcp47::IsValid(item.Input));
            LanguageTag tag;
            CHECK(Bcp47::Parse(item.Input, tag));
            CHECK(Bcp47::Format(tag) == item.Canonical);
        }

        LanguageTag tag;
        CHECK(Bcp47::Parse("zh-cmn-Hans-CN", tag));
        CHECK(tag.Language == "zh");
        CHECK(tag.Extlang.size() == 1 && tag.Extlang[0] == "cmn");
        CHECK(tag.Script == "Hans");
        CHECK(tag.Region == "CN");

        CHECK(Bcp47::Parse("en-a-bbb-x-ccc", tag));
        CHECK(tag.Extensions.size() == 1);
        CHECK(tag.Extensions[0].first == 'a');
        CHECK(tag.PrivateUse.size() == 1 && tag.PrivateUse[0] == "ccc");

        CHECK(Bcp47::Parse("x-private", tag));
        CHECK(tag.Language.empty());
        CHECK(tag.PrivateUse.size() == 1 && tag.PrivateUse[0] == "private");
        CHECK(Bcp47::Canonicalize("x-ABC") == "x-abc");
    }

    CHECK_SECTION("本体342 / BCP47 非法标签");
    {
        const char* invalid[] = {
            "", "e", "en_US", "en--US", "-en", "en-", "en-a",
            "en-a-bbb-a-ccc",     // 重复扩展单例
            "en-Latn-US-Latn",    // script 重复/顺序错误
            "en-US-US",           // region 后 2 alpha
            "zh-cmn-hak-cdo-yue", // 4 个 extlang
            "en-x-123456789",     // 私有子标签 9 位
            "i-klingon",          // grandfathered
            "en-US-abc"};         // 3 alpha 残留
        for (const char* text : invalid)
        {
            CHECK(!Bcp47::IsValid(text));
            CHECK(Bcp47::Canonicalize(text).empty());
        }
        LanguageTag tag;
        CHECK(!Bcp47::Parse("en-a", tag));
    }
}
