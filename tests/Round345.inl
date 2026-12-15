// ============================================================================
//  第 345 批：最大独立集 / Netpbm / POP3 解析（3 文件 / 10 能力）
//  oracle：MIS 与 2^n 子集暴力对拍；Netpbm 用手写 P1–P6 向量与往返；
//  POP3 用单行/多行/dot-stuffing 字符流。
// ============================================================================
#include "../ASL/Algorithms/MaximumIndependentSet.h"
#include "../ASL/Imaging/Netpbm.h"
#include "../ASL/Net/Pop3Parser.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg345 final
    {
        UInt32 State = 0x34513451u;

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

    /// <summary>2^n 暴力最大独立集。</summary>
    ASL::SizeType BruteMis345(
        const std::vector<std::vector<ASL::SizeType>>& adjacency)
    {
        const ASL::SizeType count = adjacency.size();
        ASL::SizeType best = 0;
        const ASL::UInt32 limit = 1u << count;
        for (ASL::UInt32 mask = 0; mask < limit; ++mask)
        {
            bool valid = true;
            for (ASL::SizeType node = 0; node < count && valid; ++node)
            {
                if (((mask >> node) & 1u) == 0)
                {
                    continue;
                }
                for (const ASL::SizeType neighbor : adjacency[node])
                {
                    if (neighbor < count && neighbor != node
                        && ((mask >> neighbor) & 1u) != 0)
                    {
                        valid = false;
                        break;
                    }
                }
            }
            if (valid)
            {
                ASL::SizeType size = 0;
                for (ASL::SizeType node = 0; node < count; ++node)
                {
                    if (((mask >> node) & 1u) != 0)
                    {
                        ++size;
                    }
                }
                best = std::max(best, size);
            }
        }
        return best;
    }

    /// <summary>字节向量转字符串。</summary>
    std::string Text345(const std::vector<ASL::UInt8>& bytes)
    {
        return std::string(reinterpret_cast<const char*>(bytes.data()),
                           bytes.size());
    }
}  // namespace

void TestRound345()
{
    using namespace ::ASL;
    using namespace ::ASL::Algorithms;
    using namespace ::ASL::Imaging;
    using namespace ::ASL::Net;

    CHECK_SECTION("本体345 / 最大独立集已知图");
    {
        MaximumIndependentSetResult result =
            MaximumIndependentSet::Solve({});
        CHECK(result.Size == 0);

        std::vector<std::vector<SizeType>> empty(5);
        result = MaximumIndependentSet::Solve(empty);
        CHECK(result.Size == 5);
        CHECK(result.Vertices.size() == 5);

        std::vector<std::vector<SizeType>> complete(5);
        for (SizeType a = 0; a < 5; ++a)
        {
            for (SizeType b = 0; b < 5; ++b)
            {
                if (a != b)
                {
                    complete[a].push_back(b);
                }
            }
        }
        result = MaximumIndependentSet::Solve(complete);
        CHECK(result.Size == 1);

        std::vector<std::vector<SizeType>> cycle(5);
        for (SizeType index = 0; index < 5; ++index)
        {
            cycle[index].push_back((index + 1) % 5);
            cycle[index].push_back((index + 4) % 5);
        }
        result = MaximumIndependentSet::Solve(cycle);
        CHECK(result.Size == 2);

        std::vector<std::vector<SizeType>> path(5);
        for (SizeType index = 0; index + 1 < 5; ++index)
        {
            path[index].push_back(index + 1);
            path[index + 1].push_back(index);
        }
        result = MaximumIndependentSet::Solve(path);
        CHECK(result.Size == 3);

        std::vector<std::vector<SizeType>> star(5);
        for (SizeType leaf = 1; leaf < 5; ++leaf)
        {
            star[0].push_back(leaf);
            star[leaf].push_back(0);
        }
        result = MaximumIndependentSet::Solve(star);
        CHECK(result.Size == 4);

        std::vector<std::vector<SizeType>> bipartite(6);
        for (SizeType left = 0; left < 3; ++left)
        {
            for (SizeType right = 3; right < 6; ++right)
            {
                bipartite[left].push_back(right);
                bipartite[right].push_back(left);
            }
        }
        result = MaximumIndependentSet::Solve(bipartite);
        CHECK(result.Size == 3);

        std::vector<std::vector<SizeType>> tooLarge(65);
        result = MaximumIndependentSet::Solve(tooLarge);
        CHECK(result.Size == 0);
    }

    CHECK_SECTION("本体345 / 最大独立集随机暴力对拍");
    {
        Lcg345 random;
        for (int round = 0; round < 10; ++round)
        {
            const SizeType count = 10 + static_cast<SizeType>(random.NextInt(9));
            std::vector<std::vector<SizeType>> adjacency(count);
            const int edges = 8 + random.NextInt(20);
            for (int edge = 0; edge < edges; ++edge)
            {
                const SizeType a = static_cast<SizeType>(
                    random.NextInt(static_cast<int>(count)));
                const SizeType b = static_cast<SizeType>(
                    random.NextInt(static_cast<int>(count)));
                if (a == b)
                {
                    continue;
                }
                adjacency[a].push_back(b);
                adjacency[b].push_back(a);
            }
            const SizeType expected = BruteMis345(adjacency);
            const auto result = MaximumIndependentSet::Solve(adjacency);
            CHECK(result.Size == expected);
            CHECK(result.Vertices.size() == result.Size);
            CHECK(std::is_sorted(result.Vertices.begin(), result.Vertices.end()));
            for (SizeType i = 0; i < result.Vertices.size(); ++i)
            {
                CHECK(result.Vertices[i] < count);
                for (const SizeType neighbor : adjacency[result.Vertices[i]])
                {
                    if (neighbor < count)
                    {
                        CHECK(std::find(result.Vertices.begin(),
                                        result.Vertices.end(), neighbor)
                              == result.Vertices.end());
                    }
                }
                if (i > 0)
                {
                    CHECK(result.Vertices[i] != result.Vertices[i - 1]);
                }
            }
        }
    }

    CHECK_SECTION("本体345 / Netpbm ASCII 解析");
    {
        PnmImage image;
        SizeType consumed = 0;
        const std::string p1 = "P1\n2 2\n0 1\n1 0\n";
        const std::vector<UInt8> p1Bytes(p1.begin(), p1.end());
        CHECK(Netpbm::Parse(p1Bytes, image, consumed));
        CHECK(image.Width == 2 && image.Height == 2);
        CHECK(image.MaxValue == 1);
        CHECK((image.Pixels == std::vector<UInt8>({0, 1, 1, 0})));

        const std::string p2 = "P2\n# comment\n3 2\n255\n1 2 3\n4 5 6\n";
        const std::vector<UInt8> p2Bytes(p2.begin(), p2.end());
        CHECK(Netpbm::Parse(p2Bytes, image, consumed));
        CHECK(image.Width == 3 && image.Height == 2);
        CHECK(image.Pixels.size() == 6);
        CHECK(image.Pixels[0] == 1 && image.Pixels[5] == 6);

        const std::string p3 = "P3 1 1 255 255 0 0";
        const std::vector<UInt8> p3Bytes(p3.begin(), p3.end());
        CHECK(Netpbm::Parse(p3Bytes, image, consumed));
        CHECK((image.Pixels == std::vector<UInt8>({255, 0, 0})));

        std::vector<UInt8> written = Netpbm::Write(image);
        CHECK(!written.empty());
        CHECK(written[0] == 'P' && written[1] == '6');
        PnmImage round;
        CHECK(Netpbm::Parse(written, round, consumed));
        CHECK(round.Pixels == image.Pixels);
    }

    CHECK_SECTION("本体345 / Netpbm 二进制与非法输入");
    {
        PnmImage image;
        SizeType consumed = 0;
        std::vector<UInt8> p5 = {'P', '5', '\n', '2', ' ', '1', '\n',
                                 '2', '5', '5', '\n', 10, 20};
        CHECK(Netpbm::Parse(p5, image, consumed));
        CHECK(image.Format == PnmFormat::PgmBinary);
        CHECK((image.Pixels == std::vector<UInt8>({10, 20})));

        std::vector<UInt8> p6 = {'P', '6', '\n', '1', ' ', '1', '\n',
                                 '2', '5', '5', '\n', 1, 2, 3};
        CHECK(Netpbm::Parse(p6, image, consumed));
        CHECK((image.Pixels == std::vector<UInt8>({1, 2, 3})));

        std::vector<UInt8> p4 = {'P', '4', '\n', '1', '0', ' ', '1', '\n',
                                 0xAA, 0x80};
        CHECK(Netpbm::Parse(p4, image, consumed));
        CHECK(image.Width == 10 && image.Height == 1);
        CHECK(image.Pixels.size() == 10);
        CHECK(image.Pixels[0] == 1 && image.Pixels[1] == 0);
        CHECK(image.Pixels[8] == 1 && image.Pixels[9] == 0);

        PnmImage blank;
        blank.Width = 2;
        blank.Height = 2;
        blank.Format = PnmFormat::PbmBinary;
        blank.MaxValue = 1;
        blank.Pixels = {1, 0, 0, 1};
        const std::vector<UInt8> encoded = Netpbm::Write(blank);
        PnmImage decoded;
        CHECK(Netpbm::Parse(encoded, decoded, consumed));
        CHECK(decoded.Pixels == blank.Pixels);

        const char* invalid[] = {
            "P7 1 1 255 0",
            "P2 0 1 255 0",
            "P2 1 1 0 0",
            "P2 1 1 300 0",
            "P2 2 1 255 1",
            "P5 2 1 255\n1"};
        for (const char* text : invalid)
        {
            const std::vector<UInt8> bytes(text, text + std::strlen(text));
            CHECK(!Netpbm::Parse(bytes, image, consumed));
        }
        std::vector<UInt8> badMax = {'P', '2', '\n', '1', ' ', '1', '\n',
                                     '2', '5', '6', '\n', '0'};
        CHECK(!Netpbm::Parse(badMax, image, consumed));
    }

    CHECK_SECTION("本体345 / POP3 单行与多行");
    {
        Pop3Response response;
        SizeType consumed = 0;
        const std::string ok = "+OK 2 messages\r\n";
        const std::vector<UInt8> okBytes(ok.begin(), ok.end());
        CHECK(Pop3Parser::ParseLine(okBytes, response, consumed));
        CHECK(response.Ok);
        CHECK(response.Status == "2 messages");
        CHECK(consumed == ok.size());

        const std::string error = "-ERR no such message\r\n";
        const std::vector<UInt8> errorBytes(error.begin(), error.end());
        CHECK(Pop3Parser::ParseLine(errorBytes, response, consumed));
        CHECK(!response.Ok);
        CHECK(response.Status == "no such message");

        const std::string multi =
            "+OK\r\nline one\r\n..dotted\r\n\r\n.\r\n";
        const std::vector<UInt8> multiBytes(multi.begin(), multi.end());
        CHECK(Pop3Parser::ParseMultiLine(multiBytes, response, consumed));
        CHECK(response.Ok);
        CHECK(response.Lines.size() == 3);
        CHECK(response.Lines[0] == "line one");
        CHECK(response.Lines[1] == ".dotted");
        CHECK(response.Lines[2] == "");
        CHECK(consumed == multi.size());

        const std::string empty = "+OK\r\n.\r\n";
        const std::vector<UInt8> emptyBytes(empty.begin(), empty.end());
        CHECK(Pop3Parser::ParseMultiLine(emptyBytes, response, consumed));
        CHECK(response.Lines.empty());

        const std::string pipelined = ok + multi;
        const std::vector<UInt8> pipelineBytes(pipelined.begin(),
                                               pipelined.end());
        CHECK(Pop3Parser::ParseLine(pipelineBytes, response, consumed));
        CHECK(consumed == ok.size());
        CHECK(Pop3Parser::ParseMultiLine(
            std::vector<UInt8>(pipelineBytes.begin() + consumed,
                               pipelineBytes.end()),
            response, consumed));
        CHECK(response.Lines.size() == 3);
    }

    CHECK_SECTION("本体345 / POP3 非法响应");
    {
        Pop3Response response;
        SizeType consumed = 0;
        const char* invalid[] = {
            "",
            "+OK\r\n",       // 单行之外没有正文
            "-ERR bad\r\n.\r\n",
            "+OK\r\n.no terminator\r\n",
            "+OK\nline\r\n.\r\n",
            "OK no plus\r\n",
            "-ER\r\n"};
        for (const char* text : invalid)
        {
            const std::vector<UInt8> bytes(text, text + std::strlen(text));
            CHECK(!Pop3Parser::ParseMultiLine(bytes, response, consumed));
        }
        const std::vector<UInt8> badStatus = {'-', 'E', 'R'};
        CHECK(!Pop3Parser::ParseLine(badStatus, response, consumed));
        const std::vector<UInt8> plus = {'+', 'O', 'K'};
        CHECK(!Pop3Parser::ParseLine(plus, response, consumed));
    }
}
