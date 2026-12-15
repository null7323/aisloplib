// ============================================================================
//  第 347 批：Syslog / 欧拉路径 / Base91（3 文件 / 10 能力）
//  oracle：Syslog 用 RFC 5424 示例与转义往返；欧拉路径用边消耗校验与随机图
//  一致性；Base91 用单字节表、非法字符与随机往返。
// ============================================================================
#include "../ASL/Net/Syslog.h"
#include "../ASL/Algorithms/EulerianPath.h"
#include "../ASL/Text/Base91.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace
{
    /// <summary>校验无向路径恰好消耗给定的多重边集合。</summary>
    bool ValidUndirectedTrail347(
        const std::vector<std::vector<ASL::SizeType>>& adjacency,
        const std::vector<ASL::SizeType>& path)
    {
        std::vector<std::pair<ASL::SizeType, ASL::SizeType>> remaining;
        for (ASL::SizeType vertex = 0; vertex < adjacency.size(); ++vertex)
        {
            for (ASL::SizeType neighbour : adjacency[vertex])
            {
                if (vertex < neighbour)
                {
                    remaining.push_back({vertex, neighbour});
                }
            }
        }
        if (path.empty())
        {
            return remaining.empty();
        }
        if (path.size() != remaining.size() + 1)
        {
            return false;
        }
        for (ASL::SizeType step = 0; step + 1 < path.size(); ++step)
        {
            ASL::SizeType first = path[step];
            ASL::SizeType second = path[step + 1];
            if (first > second)
            {
                const ASL::SizeType swap = first;
                first = second;
                second = swap;
            }
            bool found = false;
            for (ASL::SizeType index = 0; index < remaining.size(); ++index)
            {
                if (remaining[index].first == first
                    && remaining[index].second == second)
                {
                    remaining.erase(remaining.begin()
                                    + static_cast<std::ptrdiff_t>(index));
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                return false;
            }
        }
        return remaining.empty();
    }

    /// <summary>校验有向路径恰好消耗全部出边。</summary>
    bool ValidDirectedTrail347(
        const std::vector<std::vector<ASL::SizeType>>& adjacency,
        const std::vector<ASL::SizeType>& path)
    {
        std::vector<std::pair<ASL::SizeType, ASL::SizeType>> remaining;
        for (ASL::SizeType vertex = 0; vertex < adjacency.size(); ++vertex)
        {
            for (ASL::SizeType neighbour : adjacency[vertex])
            {
                remaining.push_back({vertex, neighbour});
            }
        }
        if (path.empty())
        {
            return remaining.empty();
        }
        if (path.size() != remaining.size() + 1)
        {
            return false;
        }
        for (ASL::SizeType step = 0; step + 1 < path.size(); ++step)
        {
            bool found = false;
            for (ASL::SizeType index = 0; index < remaining.size(); ++index)
            {
                if (remaining[index].first == path[step]
                    && remaining[index].second == path[step + 1])
                {
                    remaining.erase(remaining.begin()
                                    + static_cast<std::ptrdiff_t>(index));
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                return false;
            }
        }
        return remaining.empty();
    }

    /// <summary>按顶点序号对无向边去重后统计边数。</summary>
    ASL::SizeType UniqueEdgeCount347(
        const std::vector<std::vector<ASL::SizeType>>& adjacency)
    {
        ASL::SizeType count = 0;
        for (ASL::SizeType vertex = 0; vertex < adjacency.size(); ++vertex)
        {
            for (ASL::SizeType neighbour : adjacency[vertex])
            {
                if (vertex < neighbour)
                {
                    ++count;
                }
            }
        }
        return count;
    }
}

static void TestRound347()
{
    using ASL::SizeType;
    using ASL::Net::SyslogCodec;
    using ASL::Net::SyslogMessage;
    using ASL::Algorithms::EulerianKind;
    using ASL::Algorithms::EulerianPath;
    using ASL::Text::Base91;

    CHECK_SECTION("本体347 / Syslog 头部与消息");
    {
        const std::string text =
            "<34>1 2003-10-11T22:14:15.003Z mymachine.example.com su - "
            "ID47 - 'su root' failed for lonvick on /dev/pts/8";
        SyslogMessage message;
        CHECK(SyslogCodec::Parse(text, message));
        CHECK(message.Priority == 34);
        CHECK(message.Facility() == 4 && message.Severity() == 2);
        CHECK(message.Version == 1);
        CHECK(message.Timestamp == "2003-10-11T22:14:15.003Z");
        CHECK(message.HostName == "mymachine.example.com");
        CHECK(message.AppName == "su");
        CHECK(message.ProcId == "-");
        CHECK(message.MsgId == "ID47");
        CHECK(message.Elements.empty());
        CHECK(message.Message
              == "'su root' failed for lonvick on /dev/pts/8");
        CHECK(!message.Utf8);

        const std::string offset =
            "<165>1 2003-08-24T05:14:15.000003-07:00 192.0.2.1 myproc 8710 - "
            "- %% It's time to make the do-nuts.";
        CHECK(SyslogCodec::Parse(offset, message));
        CHECK(message.Priority == 165);
        CHECK(message.Facility() == 20 && message.Severity() == 5);
        CHECK(message.Timestamp == "2003-08-24T05:14:15.000003-07:00");
        CHECK(message.HostName == "192.0.2.1");
        CHECK(message.AppName == "myproc");
        CHECK(message.ProcId == "8710");
        CHECK(message.MsgId == "-");
        CHECK(message.Message == "%% It's time to make the do-nuts.");
    }

    CHECK_SECTION("本体347 / Syslog 结构化数据与转义");
    {
        const std::string text =
            "<165>1 2003-10-11T22:14:15.003Z mymachine.example.com evntslog "
            "- ID47 [exampleSDID@32473 iut=\"3\" eventSource=\"Application\" "
            "eventID=\"1011\"] An application event log entry";
        SyslogMessage message;
        CHECK(SyslogCodec::Parse(text, message));
        CHECK(message.Elements.size() == 1);
        CHECK(message.Elements[0].Id == "exampleSDID@32473");
        CHECK(message.Elements[0].Parameters.size() == 3);
        CHECK(message.Elements[0].Parameters[0].Name == "iut");
        CHECK(message.Elements[0].Parameters[0].Value == "3");
        CHECK(message.Elements[0].Parameters[1].Name == "eventSource");
        CHECK(message.Elements[0].Parameters[2].Value == "1011");
        CHECK(message.Message == "An application event log entry");

        const std::string two =
            "<165>1 2003-10-11T22:14:15.003Z host app - - "
            "[meta@1 quote=\"a\\\"b\\\\c\\]d\"][second@2 class=\"high\"]";
        CHECK(SyslogCodec::Parse(two, message));
        CHECK(message.Elements.size() == 2);
        CHECK(message.Elements[0].Parameters.size() == 1);
        CHECK(message.Elements[0].Parameters[0].Value == "a\"b\\c]d");
        CHECK(message.Elements[1].Id == "second@2");
        CHECK(message.Elements[1].Parameters[0].Value == "high");
        CHECK(message.Message.empty());

        std::string formatted;
        CHECK(SyslogCodec::Format(message, formatted));
        SyslogMessage again;
        CHECK(SyslogCodec::Parse(formatted, again));
        CHECK(again.Elements.size() == 2);
        CHECK(again.Elements[0].Parameters[0].Value
              == message.Elements[0].Parameters[0].Value);

        // NILVALUE 全字段往返
        const std::string nil = "<13>1 - - - - - -";
        CHECK(SyslogCodec::Parse(nil, message));
        CHECK(message.Timestamp == "-" && message.HostName == "-");
        CHECK(message.AppName == "-" && message.ProcId == "-");
        CHECK(message.MsgId == "-" && message.Elements.empty());
        CHECK(message.Message.empty());
        CHECK(SyslogCodec::Format(message, formatted));
        CHECK(formatted == nil);

        // UTF-8 BOM 剥离与补回
        std::string utf8 = "<14>1 - - - - - - ";
        utf8 += '\xEF';
        utf8 += '\xBB';
        utf8 += '\xBF';
        utf8 += "你好";
        CHECK(SyslogCodec::Parse(utf8, message));
        CHECK(message.Utf8);
        CHECK(message.Message == "你好");
        CHECK(SyslogCodec::Format(message, formatted));
        CHECK(SyslogCodec::Parse(formatted, again));
        CHECK(again.Utf8 && again.Message == "你好");
    }

    CHECK_SECTION("本体347 / Syslog 非法报文");
    {
        SyslogMessage message;
        const char* invalid[] = {
            "",
            "<34>1 - - - - -",                       // 缺结构化数据
            "<192>1 - - - - - -",                    // PRI 越界
            "<34>0 - - - - - -",                     // 版本为 0
            "<34>1000 - - - - - -",                  // 版本 4 位
            "<34>1 2003-13-11T22:14:15Z - - - - -",  // 月份 13
            "<34>1 2003-10-11T22:14:15 - - - - -",   // 缺时区
            "<34>1 - host  app 1 mid -",             // 双空格空字段
            "<34>1 - host app 1 mid [x@1 a=\"b\"]trailing",
            "<34>1 - host app 1 mid [x@1 a=\"b\"",   // SD 未闭合
            "<34>1 - host app 1 mid [x@1 a=b]",      // 参数缺引号
            "<34>1 - host app 1 mid [x@1 a=\"b]\"",  // 值内裸 ]
            "<34>1 - host app 1 mid [x@1 a=\"b\\xc\"]",  // 非法转义
            "<34>1 - host app 1 mid [x=1 a=\"b\"]"}; // SD-ID 含 =
        for (const char* text : invalid)
        {
            CHECK(!SyslogCodec::Parse(text, message));
        }

        std::string longHost(256, 'a');
        const std::string hostTooLong = "<34>1 - " + longHost + " app 1 mid -";
        CHECK(!SyslogCodec::Parse(hostTooLong, message));
        std::string longApp(49, 'a');
        const std::string appTooLong = "<34>1 - host " + longApp + " 1 mid -";
        CHECK(!SyslogCodec::Parse(appTooLong, message));
        std::string longMsgId(33, 'a');
        const std::string msgIdTooLong = "<34>1 - host app 1 " + longMsgId + " -";
        CHECK(!SyslogCodec::Parse(msgIdTooLong, message));

        SyslogMessage output;
        output.Priority = 192;
        std::string formatted;
        CHECK(!SyslogCodec::Format(output, formatted));
        output.Priority = 13;
        output.Version = 0;
        CHECK(!SyslogCodec::Format(output, formatted));
        output.Version = 1;
        output.HostName = "bad host";
        CHECK(!SyslogCodec::Format(output, formatted));
        output.HostName = "-";
        output.Elements.push_back({"bad=id", {}});
        CHECK(!SyslogCodec::Format(output, formatted));
    }

    CHECK_SECTION("本体347 / 欧拉路径无向图");
    {
        const std::vector<std::vector<SizeType>> triangle = {
            {1, 2}, {0, 2}, {0, 1}};
        CHECK(EulerianPath::ClassifyUndirected(triangle)
              == EulerianKind::Circuit);
        std::vector<SizeType> path;
        CHECK(EulerianPath::FindUndirected(triangle, path));
        CHECK(ValidUndirectedTrail347(triangle, path));
        CHECK(path.front() == path.back());
        CHECK(UniqueEdgeCount347(triangle) == 3);

        const std::vector<std::vector<SizeType>> chain = {{1}, {0, 2}, {1}};
        CHECK(EulerianPath::ClassifyUndirected(chain) == EulerianKind::Trail);
        CHECK(EulerianPath::FindUndirected(chain, path));
        CHECK(ValidUndirectedTrail347(chain, path));
        CHECK(path.size() == 3);
        CHECK((path.front() == 0 && path.back() == 2)
              || (path.front() == 2 && path.back() == 0));

        const std::vector<std::vector<SizeType>> star = {
            {1, 2, 3}, {0}, {0}, {0}};
        CHECK(EulerianPath::ClassifyUndirected(star) == EulerianKind::None);
        CHECK(!EulerianPath::FindUndirected(star, path));

        const std::vector<std::vector<SizeType>> twoRings = {
            {1}, {0}, {3}, {2}};
        CHECK(EulerianPath::ClassifyUndirected(twoRings) == EulerianKind::None);
        CHECK(!EulerianPath::FindUndirected(twoRings, path));

        const std::vector<std::vector<SizeType>> parallel = {{1, 1}, {0, 0}};
        CHECK(EulerianPath::ClassifyUndirected(parallel)
              == EulerianKind::Circuit);
        CHECK(EulerianPath::FindUndirected(parallel, path));
        CHECK(ValidUndirectedTrail347(parallel, path));
        CHECK(path.size() == 3 && path.front() == 0 && path.back() == 0);

        const std::vector<std::vector<SizeType>> withIsolated = {
            {2}, {}, {0}};
        CHECK(EulerianPath::ClassifyUndirected(withIsolated)
              == EulerianKind::Trail);
        CHECK(EulerianPath::FindUndirected(withIsolated, path));
        CHECK(ValidUndirectedTrail347(withIsolated, path));

        const std::vector<std::vector<SizeType>> loop = {{0}};
        CHECK(EulerianPath::ClassifyUndirected(loop) == EulerianKind::None);
        CHECK(!EulerianPath::FindUndirected(loop, path));

        const std::vector<std::vector<SizeType>> asymmetric = {{1, 1}, {0}};
        CHECK(EulerianPath::ClassifyUndirected(asymmetric)
              == EulerianKind::None);
        CHECK(!EulerianPath::FindUndirected(asymmetric, path));

        const std::vector<std::vector<SizeType>> empty;
        CHECK(EulerianPath::ClassifyUndirected(empty) == EulerianKind::Circuit);
        CHECK(EulerianPath::FindUndirected(empty, path));
        CHECK(path.empty());
    }

    CHECK_SECTION("本体347 / 欧拉路径有向图");
    {
        const std::vector<std::vector<SizeType>> ring = {
            {1}, {2}, {0}};
        CHECK(EulerianPath::ClassifyDirected(ring) == EulerianKind::Circuit);
        std::vector<SizeType> path;
        CHECK(EulerianPath::FindDirected(ring, path));
        CHECK(ValidDirectedTrail347(ring, path));
        CHECK(path.size() == 4 && path.front() == path.back());

        const std::vector<std::vector<SizeType>> chain = {{1}, {2}, {}};
        CHECK(EulerianPath::ClassifyDirected(chain) == EulerianKind::Trail);
        CHECK(EulerianPath::FindDirected(chain, path));
        CHECK(ValidDirectedTrail347(chain, path));
        CHECK(path.front() == 0 && path.back() == 2);

        const std::vector<std::vector<SizeType>> fork = {{1, 2}, {}, {}};
        CHECK(EulerianPath::ClassifyDirected(fork) == EulerianKind::None);
        CHECK(!EulerianPath::FindDirected(fork, path));

        const std::vector<std::vector<SizeType>> twoRings = {
            {1}, {0}, {3}, {2}};
        CHECK(EulerianPath::ClassifyDirected(twoRings) == EulerianKind::None);
        CHECK(!EulerianPath::FindDirected(twoRings, path));

        const std::vector<std::vector<SizeType>> loop = {{0}};
        CHECK(EulerianPath::ClassifyDirected(loop) == EulerianKind::Circuit);
        CHECK(EulerianPath::FindDirected(loop, path));
        CHECK(path.size() == 2 && path[0] == 0 && path[1] == 0);

        const std::vector<std::vector<SizeType>> empty;
        CHECK(EulerianPath::ClassifyDirected(empty) == EulerianKind::Circuit);
        CHECK(EulerianPath::FindDirected(empty, path));
        CHECK(path.empty());
    }

    CHECK_SECTION("本体347 / 欧拉路径随机一致性");
    {
        UInt32 state = 0x34703470u;
        auto next = [&state]() {
            state = state * 1664525u + 1013904223u;
            return state;
        };
        for (int round = 0; round < 40; ++round)
        {
            const SizeType vertices = 3 + next() % 4u;
            std::vector<std::vector<SizeType>> adjacency(vertices);
            const SizeType edges = next() % 8u;
            for (SizeType edge = 0; edge < edges; ++edge)
            {
                const SizeType first = next() % vertices;
                const SizeType second = next() % vertices;
                if (first == second)
                {
                    continue;
                }
                adjacency[first].push_back(second);
                adjacency[second].push_back(first);
            }
            std::vector<SizeType> path;
            const EulerianKind kind =
                EulerianPath::ClassifyUndirected(adjacency);
            const bool found = EulerianPath::FindUndirected(adjacency, path);
            CHECK(found == (kind != EulerianKind::None));
            if (found)
            {
                CHECK(ValidUndirectedTrail347(adjacency, path));
                if (!path.empty())
                {
                    CHECK(kind == (path.front() == path.back()
                                       ? EulerianKind::Circuit
                                       : EulerianKind::Trail));
                }
            }
        }
        for (int round = 0; round < 40; ++round)
        {
            const SizeType vertices = 3 + next() % 4u;
            std::vector<std::vector<SizeType>> adjacency(vertices);
            const SizeType edges = next() % 8u;
            for (SizeType edge = 0; edge < edges; ++edge)
            {
                const SizeType first = next() % vertices;
                const SizeType second = next() % vertices;
                adjacency[first].push_back(second);
            }
            std::vector<SizeType> path;
            const EulerianKind kind =
                EulerianPath::ClassifyDirected(adjacency);
            const bool found = EulerianPath::FindDirected(adjacency, path);
            CHECK(found == (kind != EulerianKind::None));
            if (found)
            {
                CHECK(ValidDirectedTrail347(adjacency, path));
            }
        }
    }

    CHECK_SECTION("本体347 / Base91 编码");
    {
        std::vector<UInt8> data;
        std::string text;
        CHECK(Base91::Encode(data, text));
        CHECK(text.empty());

        data = {0};
        CHECK(Base91::Encode(data, text));
        CHECK(text == "AA");
        data = {0, 0};
        CHECK(Base91::Encode(data, text));
        CHECK(text == "AAA");
        data = {1};
        CHECK(Base91::Encode(data, text));
        CHECK(text == "BA");

        // 所有单字节值都编码为两个表内字符
        for (UInt32 value = 0; value < 256; ++value)
        {
            std::vector<UInt8> single = {static_cast<UInt8>(value)};
            CHECK(Base91::Encode(single, text));
            CHECK(text.size() == 2);
            std::vector<UInt8> back;
            CHECK(Base91::Decode(text, back));
            CHECK(back == single);
            for (char character : text)
            {
                CHECK(character != '-');
                CHECK(character != '\\');
                CHECK(character != '\'');
            }
        }
    }

    CHECK_SECTION("本体347 / Base91 往返与非法字符");
    {
        UInt32 state = 0x91B091B0u;
        auto next = [&state]() {
            state = state * 1664525u + 1013904223u;
            return state;
        };
        for (int round = 0; round < 120; ++round)
        {
            const SizeType length = next() % 300u;
            std::vector<UInt8> data(length);
            for (SizeType index = 0; index < length; ++index)
            {
                data[index] = static_cast<UInt8>(next() >> 24);
            }
            std::string text;
            CHECK(Base91::Encode(data, text));
            std::vector<UInt8> decoded;
            CHECK(Base91::Decode(text, decoded));
            CHECK(decoded == data);
        }

        std::vector<UInt8> output = {1, 2, 3};
        CHECK(!Base91::Decode("AB-C", output));
        CHECK(output.empty());
        output = {1};
        CHECK(!Base91::Decode("A B", output));
        CHECK(output.empty());
        output = {1};
        CHECK(!Base91::Decode("A\\B", output));
        CHECK(output.empty());
        output = {1};
        CHECK(!Base91::Decode(std::string("A\x80", 2), output));
        CHECK(output.empty());
        // 双引号是表内字符
        std::vector<UInt8> quoted;
        CHECK(Base91::Decode("\"\"", quoted));
        CHECK(!quoted.empty());
    }
}
