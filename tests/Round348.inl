// ============================================================================
//  第 348 批：Held-Karp TSP / vCard / Memcached 文本协议（3 文件 / 10 能力）
//  oracle：TSP 与排列暴力对拍；vCard 用 RFC 6350 风格样例与格式化往返；
//  Memcached 用逐字节响应流与截断边界。
// ============================================================================
#include "../ASL/Algorithms/TravelingSalesman.h"
#include "../ASL/Formats/VCard.h"
#include "../ASL/Net/MemcachedText.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

namespace
{
    /// <summary>排列暴力 TSP（固定起点 0）。</summary>
    double BruteTsp348(const std::vector<std::vector<double>>& distance)
    {
        const ASL::SizeType cities = distance.size();
        if (cities <= 1)
        {
            return 0.0;
        }
        std::vector<ASL::SizeType> order;
        for (ASL::SizeType city = 1; city < cities; ++city)
        {
            order.push_back(city);
        }
        std::sort(order.begin(), order.end());
        double best = std::numeric_limits<double>::infinity();
        do
        {
            double cost = distance[0][order[0]];
            for (ASL::SizeType index = 0; index + 1 < order.size(); ++index)
            {
                cost += distance[order[index]][order[index + 1]];
            }
            cost += distance[order.back()][0];
            if (cost < best)
            {
                best = cost;
            }
        } while (std::next_permutation(order.begin(), order.end()));
        return best;
    }

    /// <summary>校验 TSP 结果的结构与代价。</summary>
    bool ValidTour348(const std::vector<std::vector<double>>& distance,
                      const ASL::Algorithms::TravelingSalesmanResult& result)
    {
        const ASL::SizeType cities = distance.size();
        if (!result.Found || result.Tour.size() != cities + 1)
        {
            return false;
        }
        if (result.Tour.front() != 0 || result.Tour.back() != 0)
        {
            return false;
        }
        std::vector<ASL::SizeType> seen(cities, 0);
        double cost = 0.0;
        for (ASL::SizeType index = 0; index < result.Tour.size(); ++index)
        {
            const ASL::SizeType city = result.Tour[index];
            if (city >= cities)
            {
                return false;
            }
            if (index > 0)
            {
                if (index + 1 < result.Tour.size())
                {
                    ++seen[city];
                }
                cost += distance[result.Tour[index - 1]][city];
            }
        }
        for (ASL::SizeType city = 1; city < cities; ++city)
        {
            if (seen[city] != 1)
            {
                return false;
            }
        }
        return std::fabs(cost - result.Cost) <= 1e-9
               * (1.0 + std::fabs(cost));
    }
}

static void TestRound348()
{
    using ASL::SizeType;
    using ASL::Algorithms::TravelingSalesman;
    using ASL::Algorithms::TravelingSalesmanResult;
    using ASL::Formats::VCardCodec;
    using ASL::Formats::VCardDocument;
    using ASL::Net::MemcachedResponse;
    using ASL::Net::MemcachedStatus;
    using ASL::Net::MemcachedTextParser;

    CHECK_SECTION("本体348 / TSP 精确解");
    {
        const double diagonal = std::sqrt(2.0);
        const std::vector<std::vector<double>> square = {
            {0.0, 1.0, diagonal, 1.0},
            {1.0, 0.0, 1.0, diagonal},
            {diagonal, 1.0, 0.0, 1.0},
            {1.0, diagonal, 1.0, 0.0}};
        TravelingSalesmanResult result;
        CHECK(TravelingSalesman::Solve(square, result));
        CHECK(result.Found);
        CHECK(std::fabs(result.Cost - 4.0) < 1e-9);
        CHECK(ValidTour348(square, result));

        const std::vector<std::vector<double>> asymmetric = {
            {0.0, 1.0, 10.0},
            {10.0, 0.0, 1.0},
            {1.0, 10.0, 0.0}};
        CHECK(TravelingSalesman::Solve(asymmetric, result));
        CHECK(result.Found);
        CHECK(std::fabs(result.Cost - 3.0) < 1e-9);
        CHECK(ValidTour348(asymmetric, result));

        const std::vector<std::vector<double>> single = {{0.0}};
        CHECK(TravelingSalesman::Solve(single, result));
        CHECK(result.Found && result.Cost == 0.0);
        CHECK(result.Tour.size() == 2);

        const std::vector<std::vector<double>> empty;
        CHECK(!TravelingSalesman::Solve(empty, result));
        const std::vector<std::vector<double>> ragged = {{0.0, 1.0}};
        CHECK(!TravelingSalesman::Solve(ragged, result));
        const std::vector<std::vector<double>> negative = {
            {0.0, -1.0}, {-1.0, 0.0}};
        CHECK(!TravelingSalesman::Solve(negative, result));
        const std::vector<std::vector<double>> infinite = {
            {0.0, std::numeric_limits<double>::infinity()},
            {1.0, 0.0}};
        CHECK(!TravelingSalesman::Solve(infinite, result));
        std::vector<std::vector<double>> tooMany(
            TravelingSalesman::MaximumCities + 1,
            std::vector<double>(TravelingSalesman::MaximumCities + 1, 1.0));
        CHECK(!TravelingSalesman::Solve(tooMany, result));
    }

    CHECK_SECTION("本体348 / TSP 暴力对拍与最近邻");
    {
        UInt32 state = 0x34803480u;
        auto next = [&state]() {
            state = state * 1664525u + 1013904223u;
            return state;
        };
        for (int round = 0; round < 20; ++round)
        {
            const SizeType cities = 7;
            std::vector<std::vector<double>> distance(
                cities, std::vector<double>(cities, 0.0));
            for (SizeType row = 0; row < cities; ++row)
            {
                for (SizeType column = 0; column < cities; ++column)
                {
                    distance[row][column] = (row == column)
                        ? 0.0
                        : static_cast<double>(next() % 100u);
                }
            }
            TravelingSalesmanResult exact;
            CHECK(TravelingSalesman::Solve(distance, exact));
            CHECK(exact.Found);
            CHECK(ValidTour348(distance, exact));
            const double brute = BruteTsp348(distance);
            CHECK(std::fabs(exact.Cost - brute)
                  <= 1e-9 * (1.0 + std::fabs(brute)));

            TravelingSalesmanResult greedy;
            CHECK(TravelingSalesman::SolveNearestNeighbor(distance, greedy));
            CHECK(greedy.Found);
            CHECK(ValidTour348(distance, greedy));
            CHECK(greedy.Cost + 1e-9 >= exact.Cost);
        }

        // 最近邻在正方形上恰好最优
        const double diagonal = std::sqrt(2.0);
        const std::vector<std::vector<double>> square = {
            {0.0, 1.0, diagonal, 1.0},
            {1.0, 0.0, 1.0, diagonal},
            {diagonal, 1.0, 0.0, 1.0},
            {1.0, diagonal, 1.0, 0.0}};
        TravelingSalesmanResult greedy;
        CHECK(TravelingSalesman::SolveNearestNeighbor(square, greedy));
        CHECK(std::fabs(greedy.Cost - 4.0) < 1e-9);

        // 16 城市上限规模可完成
        std::vector<std::vector<double>> large(
            TravelingSalesman::MaximumCities,
            std::vector<double>(TravelingSalesman::MaximumCities, 1.0));
        for (SizeType row = 0; row < TravelingSalesman::MaximumCities; ++row)
        {
            for (SizeType column = 0; column < TravelingSalesman::MaximumCities;
                 ++column)
            {
                large[row][column] = (row == column)
                    ? 0.0
                    : static_cast<double>((row * 7 + column * 13) % 50 + 1);
            }
        }
        TravelingSalesmanResult bounded;
        CHECK(TravelingSalesman::Solve(large, bounded));
        CHECK(bounded.Found);
        CHECK(ValidTour348(large, bounded));
    }

    CHECK_SECTION("本体348 / vCard 解析与折行");
    {
        const std::string text =
            "BEGIN:VCARD\r\n"
            "VERSION:4.0\r\n"
            "FN:John Doe\r\n"
            "N:Doe;John;;;\r\n"
            "TEL;TYPE=work,voice:+1-555-555-5555\r\n"
            "EMAIL;TYPE=internet:john@example.com\r\n"
            "item1.URL:https://example.com\r\n"
            "NOTE:hello\r\n"
            " world\r\n"
            "END:VCARD\r\n";
        VCardDocument document;
        CHECK(VCardCodec::Parse(text, document));
        CHECK(document.Version == "4.0");
        CHECK(document.Properties.size() == 6);
        CHECK(document.Properties[0].Name == "FN");
        CHECK(document.Properties[0].Value == "John Doe");
        CHECK(document.Properties[1].Name == "N");
        CHECK(document.Properties[1].Value == "Doe;John;;;");
        CHECK(document.Properties[2].Name == "TEL");
        CHECK(document.Properties[2].Parameters.size() == 1);
        CHECK(document.Properties[2].Parameters[0].Name == "TYPE");
        CHECK(document.Properties[2].Parameters[0].Value == "work,voice");
        CHECK(document.Properties[2].Value == "+1-555-555-5555");
        CHECK(document.Properties[4].Group == "item1");
        CHECK(document.Properties[4].Name == "URL");
        CHECK(document.Properties[5].Value == "helloworld");

        // 转义与引号参数
        const std::string escaped =
            "begin:vcard\n"
            "version:3.0\n"
            "NOTE:a\\\\b\\,c\\;d\\ne\n"
            "TEL;TYPE=\"work,voice\":+123\n"
            "end:vcard\n";
        CHECK(VCardCodec::Parse(escaped, document));
        CHECK(document.Version == "3.0");
        CHECK(document.Properties.size() == 2);
        CHECK(document.Properties[0].Name == "NOTE");
        CHECK(document.Properties[0].Value == "a\\b,c;d\ne");
        CHECK(document.Properties[1].Parameters[0].Value == "work,voice");

        std::string formatted;
        CHECK(VCardCodec::Format(document, formatted));
        VCardDocument again;
        CHECK(VCardCodec::Parse(formatted, again));
        CHECK(again.Version == document.Version);
        CHECK(again.Properties.size() == document.Properties.size());
        for (SizeType index = 0; index < again.Properties.size(); ++index)
        {
            CHECK(again.Properties[index].Name
                  == document.Properties[index].Name);
            CHECK(again.Properties[index].Value
                  == document.Properties[index].Value);
            CHECK(again.Properties[index].Group
                  == document.Properties[index].Group);
            CHECK(again.Properties[index].Parameters.size()
                  == document.Properties[index].Parameters.size());
        }
    }

    CHECK_SECTION("本体348 / vCard 非法输入");
    {
        VCardDocument document;
        const char* invalid[] = {
            "",
            "BEGIN:VCARD\r\nEND:VCARD\r\n",
            "BEGIN:VCARD\r\nVERSION:2.1\r\nEND:VCARD\r\n",
            "VERSION:4.0\r\nEND:VCARD\r\n",
            "BEGIN:VCARD\r\nVERSION:4.0\r\nFN:John\r\n",
            "BEGIN:VCARD\r\nVERSION:4.0\r\nFN\r\nEND:VCARD\r\n",
            "BEGIN:VCARD\r\nVERSION:4.0\r\n:value\r\nEND:VCARD\r\n",
            "BEGIN:VCARD\r\nVERSION:4.0\r\nTEL;=work:x\r\nEND:VCARD\r\n",
            "BEGIN:VCARD\r\nVERSION:4.0\r\nTEL;TYPE=\"a:b\r\nEND:VCARD\r\n",
            " world\r\nBEGIN:VCARD\r\nVERSION:4.0\r\nEND:VCARD\r\n",
            "BEGIN:VCARD\r\nVERSION:4.0\r\nVERSION:4.0\r\nEND:VCARD\r\n",
            "BEGIN:VCARD\r\nVERSION:4.0\r\nFN:John\r\n",
            "BEGIN:VCARD\r\nVERSION:4.0\r\nitem1..URL:x\r\nEND:VCARD\r\n",
            "BEGIN:VCARD\r\nVERSION:4.0\r\nBEGIN:VCARD\r\nEND:VCARD\r\n"};
        for (const char* text : invalid)
        {
            CHECK(!VCardCodec::Parse(text, document));
        }

        VCardDocument output;
        output.Version = "2.0";
        std::string formatted;
        CHECK(!VCardCodec::Format(output, formatted));
        output.Version = "4.0";
        output.Properties.push_back({"", "FN", {}, "John"});
        CHECK(VCardCodec::Format(output, formatted));
        output.Properties[0].Name = "F N";
        CHECK(!VCardCodec::Format(output, formatted));
        output.Properties[0].Name = "FN";
        output.Properties[0].Parameters.push_back({"TYPE", "a\"b"});
        CHECK(!VCardCodec::Format(output, formatted));
    }

    CHECK_SECTION("本体348 / Memcached 状态响应");
    {
        struct StatusCase final
        {
            const char* Line;
            MemcachedStatus Status;
        };
        const StatusCase cases[] = {
            {"STORED", MemcachedStatus::Stored},
            {"NOT_STORED", MemcachedStatus::NotStored},
            {"EXISTS", MemcachedStatus::Exists},
            {"NOT_FOUND", MemcachedStatus::NotFound},
            {"DELETED", MemcachedStatus::Deleted},
            {"TOUCHED", MemcachedStatus::Touched},
            {"OK", MemcachedStatus::Ok},
            {"END", MemcachedStatus::End},
            {"ERROR", MemcachedStatus::Error}};
        for (const StatusCase& item : cases)
        {
            const std::string text = std::string(item.Line) + "\r\n";
            MemcachedResponse response;
            CHECK(MemcachedTextParser::Parse(text, response));
            CHECK(response.Status == item.Status);
            CHECK(response.Consumed == text.size());
        }

        MemcachedResponse response;
        CHECK(MemcachedTextParser::Parse(
            "CLIENT_ERROR bad command line\r\n", response));
        CHECK(response.Status == MemcachedStatus::ClientError);
        CHECK(response.Error == "bad command line");
        CHECK(MemcachedTextParser::Parse(
            "SERVER_ERROR out of memory\r\n", response));
        CHECK(response.Status == MemcachedStatus::ServerError);
        CHECK(response.Error == "out of memory");

        CHECK(MemcachedTextParser::Parse("VERSION 1.6.21\r\n", response));
        CHECK(response.Status == MemcachedStatus::Version);
        CHECK(response.Version == "1.6.21");

        CHECK(MemcachedTextParser::Parse("42\r\n", response));
        CHECK(response.Status == MemcachedStatus::Number);
        CHECK(response.Number == 42);
        CHECK(MemcachedTextParser::Parse(
            "18446744073709551615\r\n", response));
        CHECK(response.Number == 18446744073709551615ull);
        CHECK(!MemcachedTextParser::Parse(
            "18446744073709551616\r\n", response));
    }

    CHECK_SECTION("本体348 / Memcached VALUE 与 STAT");
    {
        MemcachedResponse response;
        const std::string single =
            "VALUE greeting 0 5\r\nhello\r\nEND\r\n";
        CHECK(MemcachedTextParser::Parse(single, response));
        CHECK(response.Status == MemcachedStatus::Value);
        CHECK(response.Values.size() == 1);
        CHECK(response.Values[0].Key == "greeting");
        CHECK(response.Values[0].Flags == 0);
        CHECK(!response.Values[0].HasCas);
        CHECK(response.Values[0].Data == "hello");
        CHECK(response.Consumed == single.size());

        const std::string multiple =
            "VALUE a 1 3 99\r\nabc\r\nVALUE b 2 0\r\n\r\nEND\r\n";
        CHECK(MemcachedTextParser::Parse(multiple, response));
        CHECK(response.Values.size() == 2);
        CHECK(response.Values[0].HasCas && response.Values[0].Cas == 99);
        CHECK(response.Values[0].Data == "abc");
        CHECK(response.Values[1].Flags == 2);
        CHECK(response.Values[1].Data.empty());

        const std::string stats =
            "STAT pid 123\r\nSTAT uptime 456\r\nEND\r\n";
        CHECK(MemcachedTextParser::Parse(stats, response));
        CHECK(response.Status == MemcachedStatus::Stat);
        CHECK(response.Stats.size() == 2);
        CHECK(response.Stats[0].first == "pid");
        CHECK(response.Stats[0].second == "123");
        CHECK(response.Stats[1].first == "uptime");
        CHECK(response.Stats[1].second == "456");

        const char* invalid[] = {
            "",
            "\r\n",
            "STORED\n",
            "CLIENT_ERROR \r\n",
            "VALUE k 0 5\r\nhell",
            "VALUE k 0 5\r\nhelloXX",
            "VALUE k 0 5\r\nhello\r\n",
            "VALUE  0 5\r\nhello\r\nEND\r\n",
            "VALUE k x 5\r\nhello\r\nEND\r\n",
            "VALUE k 0 5 bad\r\nhello\r\nEND\r\n",
            "VALUE k 0 1048577\r\nhello\r\nEND\r\n",
            "STAT \r\nEND\r\n",
            "UNKNOWN\r\n"};
        for (const char* text : invalid)
        {
            CHECK(!MemcachedTextParser::Parse(text, response));
        }
    }
}
