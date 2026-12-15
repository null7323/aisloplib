// ============================================================================
//  第 334 批：Reed-Solomon / SOCKS5 / Segment Tree Beats（3 文件 / 12 能力）
//  oracle：tools/round334_oracle.py（独立 GF 表 + 系统化编码向量）；
//  解码用「注入 ≤t 个错误后逐字节还原」；线段树用朴素数组逐操作对拍。
// ============================================================================
#include "../ASL/Compression/ReedSolomon.h"
#include "../ASL/Net/Socks5.h"
#include "../ASL/Algorithms/SegmentTreeBeats.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg334 final
    {
        UInt32 State = 0xC0FFEE34u;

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

    /// <summary>在码字上注入 count 个互不相同的字节错误。</summary>
    std::vector<UInt8> Corrupt334(std::vector<UInt8> codeword, Lcg334& random,
                                  SizeType count)
    {
        std::vector<SizeType> positions;
        while (positions.size() < count)
        {
            const SizeType position =
                static_cast<SizeType>(random.NextInt(
                    static_cast<int>(codeword.size())));
            if (std::find(positions.begin(), positions.end(), position)
                == positions.end())
            {
                positions.push_back(position);
            }
        }
        for (const SizeType position : positions)
        {
            const UInt8 mask =
                static_cast<UInt8>(1 + random.NextInt(255));
            codeword[position] = static_cast<UInt8>(codeword[position] ^ mask);
        }
        return codeword;
    }

    /// <summary>构造一个重复模式的数据块。</summary>
    std::vector<UInt8> Pattern334(SizeType size, UInt32 seed)
    {
        std::vector<UInt8> data(size);
        UInt32 state = seed;
        for (SizeType index = 0; index < size; ++index)
        {
            state = state * 1103515245u + 12345u;
            data[index] = static_cast<UInt8>((state >> 16) & 0xFF);
        }
        return data;
    }
}  // namespace

void TestRound334()
{
    using namespace ::ASL;
    using namespace ::ASL::Compression;
    using namespace ::ASL::Net;
    using namespace ::ASL::Algorithms;

    CHECK_SECTION("本体334 / GF(256) 运算与生成多项式");
    {
        using ReedSolomonDetail::Multiply;
        using ReedSolomonDetail::Inverse;
        using ReedSolomonDetail::Power;
        CHECK(Multiply(0, 123) == 0);
        CHECK(Multiply(1, 123) == 123);
        CHECK(Multiply(123, 1) == 123);
        for (UInt32 left = 0; left < 256; ++left)
        {
            for (UInt32 right = 0; right < 256; ++right)
            {
                CHECK(Multiply(static_cast<UInt8>(left),
                               static_cast<UInt8>(right))
                      == Multiply(static_cast<UInt8>(right),
                                  static_cast<UInt8>(left)));
            }
        }
        for (UInt32 value = 1; value < 256; ++value)
        {
            CHECK(Multiply(static_cast<UInt8>(value),
                           Inverse(static_cast<UInt8>(value))) == 1);
        }
        CHECK(Power(2, 0) == 1);
        CHECK(Power(2, 8) == 0x1D);
        CHECK(Power(2, 255) == 1);
        CHECK(Power(0, 0) == 1);
        CHECK(Power(0, 3) == 0);

        ReedSolomon codec(4);
        CHECK(codec.IsValid());
        CHECK(codec.ParityBytes() == 4);
        CHECK(codec.MaxCorrectableErrors() == 2);
        const std::vector<UInt8> generator4 = codec.Generator();
        const std::vector<UInt8> expected4 = {1, 15, 54, 120, 64};
        CHECK(generator4 == expected4);
        ReedSolomon codec8(8);
        const std::vector<UInt8> generator8 = codec8.Generator();
        const std::vector<UInt8> expected8 = {1, 255, 11, 81, 54, 239, 173, 200, 24};
        CHECK(generator8 == expected8);

        ReedSolomon invalidZero(0);
        CHECK(!invalidZero.IsValid());
        ReedSolomon invalidOdd(3);
        CHECK(!invalidOdd.IsValid());
        ReedSolomon invalidLarge(66);
        CHECK(!invalidLarge.IsValid());
        CHECK(!ReedSolomon().IsValid());
    }

    CHECK_SECTION("本体334 / 编码向量逐字节对拍");
    {
        ReedSolomon codec4(4);
        std::vector<UInt8> codeword;
        const std::vector<UInt8> hello = {'H', 'E', 'L', 'L', 'O', ' ', 'R', 'S'};
        CHECK(codec4.Encode(hello, codeword));
        const std::vector<UInt8> helloExpected = {
            0x48, 0x45, 0x4C, 0x4C, 0x4F, 0x20, 0x52, 0x53,
            0x63, 0xEF, 0xB1, 0x5E};
        CHECK(codeword == helloExpected);

        ReedSolomon codec8(8);
        const std::vector<UInt8> text = {'R', 'e', 'e', 'd', '-', 'S', 'o', 'l',
                                         'o', 'm', 'o', 'n'};
        CHECK(codec8.Encode(text, codeword));
        const std::vector<UInt8> textExpected = {
            0x52, 0x65, 0x65, 0x64, 0x2D, 0x53, 0x6F, 0x6C, 0x6F, 0x6D,
            0x6F, 0x6E, 0x3F, 0xD9, 0x1A, 0xEE, 0xAC, 0x04, 0x33, 0xC1};
        CHECK(codeword == textExpected);

        const std::vector<UInt8> counter = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
        CHECK(codec4.Encode(counter, codeword));
        const std::vector<UInt8> counterExpected = {
            0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
            0x09, 0x0A, 0x0B, 0x0C, 0x42, 0xE3, 0x34, 0x99};
        CHECK(codeword == counterExpected);

        ReedSolomon codec2(2);
        const std::vector<UInt8> marker = {'A', 'S', 'L'};
        CHECK(codec2.Encode(marker, codeword));
        const std::vector<UInt8> markerExpected = {0x41, 0x53, 0x4C, 0x98, 0xC6};
        CHECK(codeword == markerExpected);

        std::vector<UInt8> repeated;
        for (int index = 0; index < 5; ++index)
        {
            repeated.push_back(0x00);
            repeated.push_back(0xFF);
            repeated.push_back(0x55);
            repeated.push_back(0xAA);
        }
        CHECK(codec8.Encode(repeated, codeword));
        const std::vector<UInt8> repeatedExpected = {
            0x00, 0xFF, 0x55, 0xAA, 0x00, 0xFF, 0x55, 0xAA, 0x00, 0xFF,
            0x55, 0xAA, 0x00, 0xFF, 0x55, 0xAA, 0x00, 0xFF, 0x55, 0xAA,
            0x82, 0xF3, 0xF2, 0x0A, 0xC8, 0xAB, 0x1B, 0xF1};
        CHECK(codeword == repeatedExpected);

        // 合法码字在所有生成根处取值必须为 0。
        for (SizeType index = 0; index < codec8.ParityBytes(); ++index)
        {
            const UInt8 point = ReedSolomonDetail::Power(
                2, static_cast<UInt64>(index));
            CHECK(ReedSolomonDetail::Evaluate(repeatedExpected, point) == 0);
        }

        std::vector<UInt8> tooLong(250, 0x5A);
        CHECK(!codec8.Encode(tooLong, codeword));
        std::vector<UInt8> empty;
        CHECK(codec8.Encode(empty, codeword));
        CHECK(codeword.size() == 8);
        for (const UInt8 parity : codeword)
        {
            CHECK(parity == 0);
        }
    }

    CHECK_SECTION("本体334 / 无错与错误纠正（含奇偶边界）");
    {
        Lcg334 random;
        const SizeType parities[] = {2, 4, 8, 16, 32, 64};
        for (const SizeType parity : parities)
        {
            ReedSolomon codec(parity);
            CHECK(codec.IsValid());
            const SizeType dataSize = (parity >= 32) ? 20 : 40;
            const std::vector<UInt8> original = Pattern334(
                dataSize, static_cast<UInt32>(parity * 7919u));
            std::vector<UInt8> codeword;
            CHECK(codec.Encode(original, codeword));
            CHECK(codeword.size() == dataSize + parity);

            ReedSolomonResult result;
            std::vector<UInt8> decoded;
            CHECK(codec.Decode(codeword, decoded, result));
            CHECK(result.Success);
            CHECK(result.CorrectedErrors == 0);
            CHECK(decoded == original);

            const SizeType capacity = codec.MaxCorrectableErrors();
            for (SizeType errors = 1; errors <= capacity; ++errors)
            {
                const std::vector<UInt8> damaged =
                    Corrupt334(codeword, random, errors);
                CHECK(codec.Decode(damaged, decoded, result));
                CHECK(result.Success);
                CHECK(result.CorrectedErrors == errors);
                CHECK(decoded == original);
            }

            // 超过纠错能力：必须拒绝，而不是谎报成功。
            const std::vector<UInt8> broken =
                Corrupt334(codeword, random, capacity + 1);
            CHECK(codec.Decode(broken, decoded, result));
            CHECK(!result.Success);
            CHECK(result.Uncorrectable);
            CHECK(decoded.empty());
        }

        // 首尾字节被破坏也要能恢复（位置指数方向验证）。
        ReedSolomon codec(8);
        const std::vector<UInt8> original = Pattern334(30, 424242u);
        std::vector<UInt8> codeword;
        CHECK(codec.Encode(original, codeword));
        for (SizeType position : {SizeType(0), codeword.size() - 1,
                                  codeword.size() / 2})
        {
            std::vector<UInt8> damaged = codeword;
            damaged[position] = static_cast<UInt8>(damaged[position] ^ 0xA5);
            std::vector<UInt8> decoded;
            ReedSolomonResult result;
            CHECK(codec.Decode(damaged, decoded, result));
            CHECK(result.Success);
            CHECK(result.CorrectedErrors == 1);
            CHECK(decoded == original);
        }

        // 空数据、仅 parity。
        std::vector<UInt8> empty;
        CHECK(codec.Encode(empty, codeword));
        std::vector<UInt8> decoded;
        ReedSolomonResult result;
        CHECK(codec.Decode(codeword, decoded, result));
        CHECK(result.Success);
        CHECK(decoded.empty());

        // 非法输入：过短、超长、无效对象。
        std::vector<UInt8> shortInput(3, 0);
        CHECK(!codec.Decode(shortInput, decoded, result));
        std::vector<UInt8> tooLong(256, 0);
        CHECK(!codec.Decode(tooLong, decoded, result));
        CHECK(!ReedSolomon().Decode(shortInput, decoded, result));
    }

    CHECK_SECTION("本体334 / SOCKS5 问候与方法选择");
    {
        const std::vector<UInt8> greeting = Socks5Codec::BuildGreeting(
            {Socks5Method::NoAuthentication, Socks5Method::UserPassword});
        const std::vector<UInt8> greetingExpected = {0x05, 0x02, 0x00, 0x02};
        CHECK(greeting == greetingExpected);

        std::vector<Socks5Method> methods;
        CHECK(Socks5Codec::ParseGreeting(greeting.data(), greeting.size(), methods));
        CHECK(methods.size() == 2);
        CHECK(methods[0] == Socks5Method::NoAuthentication);
        CHECK(methods[1] == Socks5Method::UserPassword);

        CHECK(Socks5Codec::BuildGreeting({}).empty());
        const std::vector<UInt8> noMethod = {0x05, 0x00};
        CHECK(!Socks5Codec::ParseGreeting(noMethod.data(), noMethod.size(), methods));
        const std::vector<UInt8> wrongVersion = {0x04, 0x01, 0x00};
        CHECK(!Socks5Codec::ParseGreeting(wrongVersion.data(), wrongVersion.size(),
                                          methods));
        const std::vector<UInt8> trailing = {0x05, 0x01, 0x00, 0x00};
        CHECK(!Socks5Codec::ParseGreeting(trailing.data(), trailing.size(), methods));

        const std::vector<UInt8> selection =
            Socks5Codec::BuildMethodSelection(Socks5Method::UserPassword);
        const std::vector<UInt8> selectionExpected = {0x05, 0x02};
        CHECK(selection == selectionExpected);
        Socks5Method method = Socks5Method::NoAcceptable;
        CHECK(Socks5Codec::ParseMethodSelection(selection.data(), selection.size(),
                                                method));
        CHECK(method == Socks5Method::UserPassword);
        const std::vector<UInt8> refused = {0x05, 0xFF};
        CHECK(Socks5Codec::ParseMethodSelection(refused.data(), refused.size(),
                                                method));
        CHECK(method == Socks5Method::NoAcceptable);
        const std::vector<UInt8> badSelection = {0x05};
        CHECK(!Socks5Codec::ParseMethodSelection(badSelection.data(),
                                                 badSelection.size(), method));
    }

    CHECK_SECTION("本体334 / SOCKS5 用户名密码认证");
    {
        const std::vector<UInt8> message =
            Socks5Codec::BuildUserPassword("user", "pass");
        const std::vector<UInt8> expected = {
            0x01, 0x04, 'u', 's', 'e', 'r', 0x04, 'p', 'a', 's', 's'};
        CHECK(message == expected);

        std::string username;
        std::string password;
        CHECK(Socks5Codec::ParseUserPassword(message.data(), message.size(),
                                             username, password));
        CHECK(username == "user");
        CHECK(password == "pass");

        CHECK(Socks5Codec::BuildUserPassword("", "pass").empty());
        CHECK(Socks5Codec::BuildUserPassword("user", "").empty());
        CHECK(Socks5Codec::BuildUserPassword(std::string(256, 'u'), "p").empty());

        std::vector<UInt8> truncated(message.begin(), message.end() - 1);
        CHECK(!Socks5Codec::ParseUserPassword(truncated.data(), truncated.size(),
                                              username, password));
        const std::vector<UInt8> zeroUser = {0x01, 0x00, 0x00};
        CHECK(!Socks5Codec::ParseUserPassword(zeroUser.data(), zeroUser.size(),
                                              username, password));
        const std::vector<UInt8> badVersion = {0x02, 0x01, 'u', 0x01, 'p'};
        CHECK(!Socks5Codec::ParseUserPassword(badVersion.data(), badVersion.size(),
                                              username, password));
    }

    CHECK_SECTION("本体334 / SOCKS5 请求与应答逐字节对拍");
    {
        Socks5Request request;
        request.Command = Socks5Command::Connect;
        request.Address.Type = Socks5AddressType::IPv4;
        request.Address.Bytes[0] = 1;
        request.Address.Bytes[1] = 2;
        request.Address.Bytes[2] = 3;
        request.Address.Bytes[3] = 4;
        request.Port = 80;
        const std::vector<UInt8> ipv4 = Socks5Codec::BuildRequest(request);
        const std::vector<UInt8> ipv4Expected = {
            0x05, 0x01, 0x00, 0x01, 0x01, 0x02, 0x03, 0x04, 0x00, 0x50};
        CHECK(ipv4 == ipv4Expected);

        Socks5Request parsed;
        CHECK(Socks5Codec::ParseRequest(ipv4.data(), ipv4.size(), parsed));
        CHECK(parsed.Command == Socks5Command::Connect);
        CHECK(parsed.Address.Type == Socks5AddressType::IPv4);
        CHECK(parsed.Address.Bytes[0] == 1);
        CHECK(parsed.Address.Bytes[3] == 4);
        CHECK(parsed.Port == 80);

        request.Address = Socks5Address{};
        request.Address.Type = Socks5AddressType::Domain;
        request.Address.Domain = "example.com";
        request.Port = 80;
        const std::vector<UInt8> domain = Socks5Codec::BuildRequest(request);
        const std::vector<UInt8> domainExpected = {
            0x05, 0x01, 0x00, 0x03, 0x0B, 'e', 'x', 'a', 'm', 'p', 'l',
            'e', '.', 'c', 'o', 'm', 0x00, 0x50};
        CHECK(domain == domainExpected);
        CHECK(Socks5Codec::ParseRequest(domain.data(), domain.size(), parsed));
        CHECK(parsed.Address.Type == Socks5AddressType::Domain);
        CHECK(parsed.Address.Domain == "example.com");
        CHECK(parsed.Port == 80);

        request.Address = Socks5Address{};
        request.Address.Type = Socks5AddressType::IPv6;
        const UInt8 ipv6Bytes[16] = {0x20, 0x01, 0x0D, 0xB8, 0, 0, 0, 0,
                                     0, 0, 0, 0, 0, 0, 0, 1};
        std::copy(ipv6Bytes, ipv6Bytes + 16, request.Address.Bytes.begin());
        request.Port = 443;
        const std::vector<UInt8> ipv6 = Socks5Codec::BuildRequest(request);
        CHECK(ipv6.size() == 22);
        CHECK(ipv6[0] == 0x05);
        CHECK(ipv6[1] == 0x01);
        CHECK(ipv6[3] == 0x04);
        CHECK(ipv6[4] == 0x20);
        CHECK(ipv6[5] == 0x01);
        CHECK(ipv6[19] == 0x01);
        CHECK(ipv6[20] == 0x01);
        CHECK(ipv6[21] == 0xBB);
        CHECK(Socks5Codec::ParseRequest(ipv6.data(), ipv6.size(), parsed));
        CHECK(parsed.Address.Type == Socks5AddressType::IPv6);
        CHECK(parsed.Address.Bytes[2] == 0x0D);
        CHECK(parsed.Address.Bytes[15] == 0x01);
        CHECK(parsed.Port == 443);

        Socks5ReplyMessage reply;
        reply.Reply = Socks5Reply::Succeeded;
        reply.Address.Type = Socks5AddressType::IPv4;
        reply.Port = 0;
        const std::vector<UInt8> success = Socks5Codec::BuildReply(reply);
        const std::vector<UInt8> successExpected = {
            0x05, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        CHECK(success == successExpected);
        Socks5ReplyMessage parsedReply;
        CHECK(Socks5Codec::ParseReply(success.data(), success.size(), parsedReply));
        CHECK(parsedReply.Reply == Socks5Reply::Succeeded);
        CHECK(parsedReply.Port == 0);

        reply.Reply = Socks5Reply::HostUnreachable;
        reply.Address.Type = Socks5AddressType::Domain;
        reply.Address.Domain = "proxy";
        reply.Port = 1080;
        const std::vector<UInt8> failure = Socks5Codec::BuildReply(reply);
        CHECK(Socks5Codec::ParseReply(failure.data(), failure.size(), parsedReply));
        CHECK(parsedReply.Reply == Socks5Reply::HostUnreachable);
        CHECK(parsedReply.Address.Domain == "proxy");
        CHECK(parsedReply.Port == 1080);

        request.Address.Type = Socks5AddressType::Domain;
        request.Address.Domain.clear();
        CHECK(Socks5Codec::BuildRequest(request).empty());
        reply.Reply = static_cast<Socks5Reply>(9);
        CHECK(Socks5Codec::BuildReply(reply).empty());
    }

    CHECK_SECTION("本体334 / SOCKS5 非法报文");
    {
        Socks5Request request;
        const std::vector<UInt8> base = {
            0x05, 0x01, 0x00, 0x01, 0x7F, 0x00, 0x00, 0x01, 0x1F, 0x90};
        CHECK(Socks5Codec::ParseRequest(base.data(), base.size(), request));
        std::vector<UInt8> wrongVersion = base;
        wrongVersion[0] = 0x04;
        CHECK(!Socks5Codec::ParseRequest(wrongVersion.data(), wrongVersion.size(),
                                         request));
        std::vector<UInt8> wrongReserved = base;
        wrongReserved[2] = 1;
        CHECK(!Socks5Codec::ParseRequest(wrongReserved.data(),
                                         wrongReserved.size(), request));
        std::vector<UInt8> badCommand = base;
        badCommand[1] = 9;
        CHECK(!Socks5Codec::ParseRequest(badCommand.data(), badCommand.size(),
                                         request));
        std::vector<UInt8> badType = base;
        badType[3] = 2;
        CHECK(!Socks5Codec::ParseRequest(badType.data(), badType.size(), request));
        std::vector<UInt8> truncated(base.begin(), base.end() - 1);
        CHECK(!Socks5Codec::ParseRequest(truncated.data(), truncated.size(),
                                         request));
        std::vector<UInt8> trailing = base;
        trailing.push_back(0);
        CHECK(!Socks5Codec::ParseRequest(trailing.data(), trailing.size(),
                                         request));

        const std::vector<UInt8> zeroDomain = {
            0x05, 0x01, 0x00, 0x03, 0x00, 0x00, 0x50};
        CHECK(!Socks5Codec::ParseRequest(zeroDomain.data(), zeroDomain.size(),
                                         request));

        Socks5ReplyMessage reply;
        std::vector<UInt8> badReply = {0x05, 0x09, 0x00, 0x01, 0, 0, 0, 0, 0, 0};
        CHECK(!Socks5Codec::ParseReply(badReply.data(), badReply.size(), reply));
        std::vector<UInt8> badReplyType = {0x05, 0x00, 0x00, 0x02, 0, 0, 0, 0};
        CHECK(!Socks5Codec::ParseReply(badReplyType.data(), badReplyType.size(),
                                       reply));
    }

    CHECK_SECTION("本体334 / Segment Tree Beats 手工用例");
    {
        SegmentTreeBeats tree;
        tree.Build({5, 3, 7, 1});
        CHECK(tree.Size() == 4);
        CHECK(tree.RangeSum(0, 3) == 16);
        CHECK(tree.RangeMax(0, 3) == 7);
        CHECK(tree.RangeMin(0, 3) == 1);
        CHECK(tree.RangeSum(1, 2) == 10);

        tree.RangeChmin(0, 3, 4);
        std::vector<Int64> values = tree.Materialize();
        const std::vector<Int64> afterChmin = {4, 3, 4, 1};
        CHECK(values == afterChmin);
        CHECK(tree.RangeSum(0, 3) == 12);
        CHECK(tree.RangeMax(0, 3) == 4);

        tree.RangeChmax(1, 2, 5);
        values = tree.Materialize();
        const std::vector<Int64> afterChmax = {4, 5, 5, 1};
        CHECK(values == afterChmax);
        CHECK(tree.RangeSum(0, 3) == 15);
        CHECK(tree.RangeMin(0, 3) == 1);

        tree.Assign(0, 10);
        values = tree.Materialize();
        const std::vector<Int64> afterAssign = {10, 5, 5, 1};
        CHECK(values == afterAssign);
        CHECK(tree.RangeSum(0, 3) == 21);
        CHECK(tree.RangeMax(0, 3) == 10);
        CHECK(tree.RangeMin(0, 3) == 1);

        // 无效区间与空操作。
        tree.RangeChmin(3, 0, 0);
        tree.RangeChmin(0, 9, 0);
        tree.RangeChmax(0, 3, 0);
        values = tree.Materialize();
        CHECK(values == afterAssign);
        CHECK(tree.RangeSum(0, 0) == 10);

        SegmentTreeBeats empty;
        CHECK(empty.Size() == 0);
        CHECK(empty.RangeSum(0, 0) == 0);
        CHECK(empty.RangeMax(0, 0) == std::numeric_limits<Int64>::min());
        CHECK(empty.RangeMin(0, 0) == std::numeric_limits<Int64>::max());
        empty.RangeChmin(0, 0, 1);
        empty.RangeChmax(0, 0, 1);
        empty.Assign(0, 1);
        CHECK(empty.Materialize().empty());

        SegmentTreeBeats single(1);
        CHECK(single.RangeSum(0, 0) == 0);
        single.RangeChmin(0, 0, 5);
        CHECK(single.RangeMax(0, 0) == 0);
        single.RangeChmax(0, 0, 5);
        CHECK(single.RangeMin(0, 0) == 5);
        single.RangeChmin(0, 0, -3);
        CHECK(single.RangeMax(0, 0) == -3);
        single.Assign(0, -100);
        CHECK(single.RangeSum(0, 0) == -100);
    }

    CHECK_SECTION("本体334 / Segment Tree Beats 随机对拍");
    {
        Lcg334 random;
        const SizeType size = 64;
        std::vector<Int64> model(size);
        for (SizeType index = 0; index < size; ++index)
        {
            model[index] = static_cast<Int64>(random.NextInt(201) - 100);
        }
        SegmentTreeBeats tree;
        tree.Build(model);

        for (int operation = 0; operation < 2000; ++operation)
        {
            const SizeType left =
                static_cast<SizeType>(random.NextInt(static_cast<int>(size)));
            const SizeType right = left + static_cast<SizeType>(
                random.NextInt(static_cast<int>(size - left)));
            const Int64 value = static_cast<Int64>(random.NextInt(321) - 160);
            const int action = random.NextInt(10);
            if (action < 2)
            {
                tree.Assign(left, value);
                model[left] = value;
            }
            else if (action < 5)
            {
                tree.RangeChmin(left, right, value);
                for (SizeType index = left; index <= right; ++index)
                {
                    model[index] = std::min(model[index], value);
                }
            }
            else if (action < 8)
            {
                tree.RangeChmax(left, right, value);
                for (SizeType index = left; index <= right; ++index)
                {
                    model[index] = std::max(model[index], value);
                }
            }
            else
            {
                Int64 expectedSum = 0;
                Int64 expectedMax = std::numeric_limits<Int64>::min();
                Int64 expectedMin = std::numeric_limits<Int64>::max();
                for (SizeType index = left; index <= right; ++index)
                {
                    expectedSum += model[index];
                    expectedMax = std::max(expectedMax, model[index]);
                    expectedMin = std::min(expectedMin, model[index]);
                }
                CHECK(tree.RangeSum(left, right) == expectedSum);
                CHECK(tree.RangeMax(left, right) == expectedMax);
                CHECK(tree.RangeMin(left, right) == expectedMin);
            }
            if (operation % 100 == 0)
            {
                const std::vector<Int64> materialized = tree.Materialize();
                CHECK(materialized == model);
            }
        }
        const std::vector<Int64> materialized = tree.Materialize();
        CHECK(materialized == model);
        Int64 total = 0;
        for (const Int64 value : model)
        {
            total += value;
        }
        CHECK(tree.RangeSum(0, size - 1) == total);
    }
}
