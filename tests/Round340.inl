// ============================================================================
//  第 340 批：沃尔什变换 / QPACK 静态表 / TURN 报文（3 文件 / 12 能力）
//  oracle：FWT 三种卷积与 O(n²) 暴力逐项对拍；QPACK 用 RFC 9204 静态表
//  与场行手工向量；TURN 用 STUN 封装往返与属性字节向量。
// ============================================================================
#include "../ASL/Algorithms/FastWalshHadamard.h"
#include "../ASL/Net/QpackStatic.h"
#include "../ASL/Net/TurnMessage.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg340 final
    {
        UInt32 State = 0x34013401u;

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

    /// <summary>构造字节向量。</summary>
    std::vector<UInt8> Bytes340(std::initializer_list<int> values)
    {
        std::vector<UInt8> bytes;
        bytes.reserve(values.size());
        for (const int value : values)
        {
            bytes.push_back(static_cast<UInt8>(value));
        }
        return bytes;
    }

    /// <summary>暴力按位卷积。</summary>
    std::vector<Int64> BruteConvolution340(const std::vector<Int64>& left,
                                           const std::vector<Int64>& right,
                                           int operation)
    {
        SizeType size = 1;
        while (size < left.size() || size < right.size())
        {
            size <<= 1;
        }
        std::vector<Int64> result(size, 0);
        for (SizeType i = 0; i < left.size(); ++i)
        {
            for (SizeType j = 0; j < right.size(); ++j)
            {
                SizeType index = 0;
                if (operation == 0)
                {
                    index = i ^ j;
                }
                else if (operation == 1)
                {
                    index = i & j;
                }
                else
                {
                    index = i | j;
                }
                result[index] += left[i] * right[j];
            }
        }
        return result;
    }

    /// <summary>TURN 事务 ID。</summary>
    std::array<UInt8, 12> Transaction340()
    {
        std::array<UInt8, 12> id{};
        for (SizeType index = 0; index < id.size(); ++index)
        {
            id[index] = static_cast<UInt8>(0x10 + index);
        }
        return id;
    }
}  // namespace

void TestRound340()
{
    using namespace ::ASL;
    using namespace ::ASL::Algorithms;
    using namespace ::ASL::Net;

    CHECK_SECTION("本体340 / FWHT 变换与逆变换");
    {
        std::vector<Int64> values = {1, 2, 3, 4};
        FastWalshHadamard::Transform(values);
        const std::vector<Int64> expected = {10, -2, -4, 0};
        CHECK(values == expected);
        FastWalshHadamard::Transform(values, true);
        const std::vector<Int64> original = {1, 2, 3, 4};
        CHECK(values == original);

        std::vector<Int64> empty;
        FastWalshHadamard::Transform(empty);
        CHECK(empty.empty());
        std::vector<Int64> one = {7};
        FastWalshHadamard::Transform(one);
        CHECK(one[0] == 7);
        std::vector<Int64> three = {1, 2, 3};
        FastWalshHadamard::Transform(three);
        CHECK(three[0] == 1 && three[2] == 3);  // 非 2 的幂直接返回

        Lcg340 random;
        for (int round = 0; round < 20; ++round)
        {
            const SizeType count = static_cast<SizeType>(
                1ull << (1 + random.NextInt(5)));
            std::vector<Int64> source(count);
            for (Int64& value : source)
            {
                value = static_cast<Int64>(random.NextInt(21) - 10);
            }
            std::vector<Int64> transformed = source;
            FastWalshHadamard::Transform(transformed);
            FastWalshHadamard::Transform(transformed, true);
            CHECK(transformed == source);
        }
    }

    CHECK_SECTION("本体340 / XOR / AND / OR 卷积对拍");
    {
        const std::vector<Int64> one = {1, 0};
        const std::vector<Int64> other = {0, 1};
        const std::vector<Int64> xorOne = FastWalshHadamard::XorConvolution(one, one);
        const std::vector<Int64> xorExpected = {1, 0};
        CHECK(xorOne == xorExpected);
        const std::vector<Int64> xorCross =
            FastWalshHadamard::XorConvolution(one, other);
        const std::vector<Int64> crossExpected = {0, 1};
        CHECK(xorCross == crossExpected);

        Lcg340 random;
        for (const int operation : {0, 1, 2})
        {
            for (int round = 0; round < 20; ++round)
            {
                const SizeType leftSize =
                    static_cast<SizeType>(1 + random.NextInt(8));
                const SizeType rightSize =
                    static_cast<SizeType>(1 + random.NextInt(8));
                std::vector<Int64> left(leftSize);
                std::vector<Int64> right(rightSize);
                for (Int64& value : left)
                {
                    value = static_cast<Int64>(random.NextInt(7) - 3);
                }
                for (Int64& value : right)
                {
                    value = static_cast<Int64>(random.NextInt(7) - 3);
                }
                std::vector<Int64> actual;
                if (operation == 0)
                {
                    actual = FastWalshHadamard::XorConvolution(left, right);
                }
                else if (operation == 1)
                {
                    actual = FastWalshHadamard::AndConvolution(left, right);
                }
                else
                {
                    actual = FastWalshHadamard::OrConvolution(left, right);
                }
                const auto expected = BruteConvolution340(left, right, operation);
                CHECK(actual == expected);
            }
        }

        CHECK(FastWalshHadamard::XorConvolution({}, {}).empty());
        const std::vector<Int64> single = FastWalshHadamard::XorConvolution({3}, {5});
        CHECK(single.size() == 1 && single[0] == 15);
    }

    CHECK_SECTION("本体340 / QPACK 静态表与前缀整数");
    {
        const auto& table = QpackCodec::StaticTable();
        CHECK(table.size() == 99);
        QpackField field;
        CHECK(QpackCodec::Lookup(0, field));
        CHECK(field.Name == ":authority" && field.Value.empty());
        CHECK(QpackCodec::Lookup(17, field));
        CHECK(field.Name == ":method" && field.Value == "GET");
        CHECK(QpackCodec::Lookup(25, field));
        CHECK(field.Name == ":status" && field.Value == "200");
        CHECK(QpackCodec::Lookup(46, field));
        CHECK(field.Name == "content-type" && field.Value == "application/json");
        CHECK(QpackCodec::Lookup(95, field));
        CHECK(field.Name == "user-agent" && field.Value.empty());
        CHECK(!QpackCodec::Lookup(99, field));

        SizeType index = 0;
        CHECK(QpackCodec::Find("content-type", "application/json", index));
        CHECK(index == 46);
        CHECK(!QpackCodec::Find("content-type", "absent", index));
        CHECK(QpackCodec::FindName("content-type", index));
        CHECK(index < 99);

        std::vector<UInt8> bytes;
        QpackCodec::EncodeInteger(30, 5, 0x20, bytes);
        CHECK(bytes == Bytes340({0x3E}));
        UInt64 value = 0;
        SizeType consumed = 0;
        CHECK(QpackCodec::DecodeInteger(bytes.data(), bytes.size(), 5, value,
                                        consumed));
        CHECK(value == 30 && consumed == 1);

        bytes.clear();
        QpackCodec::EncodeInteger(31, 5, 0x20, bytes);
        CHECK(bytes == Bytes340({0x3F, 0x00}));
        bytes.clear();
        QpackCodec::EncodeInteger(1337, 5, 0x20, bytes);
        CHECK(bytes == Bytes340({0x3F, 0x9A, 0x0A}));
        CHECK(QpackCodec::DecodeInteger(bytes.data(), bytes.size(), 5, value,
                                        consumed));
        CHECK(value == 1337 && consumed == 3);
        const std::vector<UInt8> truncated = Bytes340({0x3F, 0x80});
        CHECK(!QpackCodec::DecodeInteger(truncated.data(), truncated.size(), 5,
                                         value, consumed));
    }

    CHECK_SECTION("本体340 / QPACK 字段行编解码");
    {
        QpackField field{"content-type", "application/json"};
        std::vector<UInt8> bytes;
        CHECK(QpackCodec::EncodeField(field, bytes));
        CHECK(bytes == Bytes340({0xEE}));
        QpackField decoded;
        SizeType consumed = 0;
        CHECK(QpackCodec::DecodeField(bytes.data(), bytes.size(), decoded,
                                      consumed));
        CHECK(consumed == 1);
        CHECK(decoded.Name == field.Name && decoded.Value == field.Value);

        field = QpackField{":method", "GET"};
        bytes.clear();
        CHECK(QpackCodec::EncodeField(field, bytes));
        CHECK(bytes == Bytes340({0xD1}));
        CHECK(QpackCodec::DecodeField(bytes.data(), bytes.size(), decoded,
                                      consumed));
        CHECK(decoded.Value == "GET");

        field = QpackField{"x-custom", "v"};
        bytes.clear();
        CHECK(QpackCodec::EncodeField(field, bytes));
        CHECK(bytes == Bytes340({0x27, 0x01, 'x', '-', 'c', 'u', 's', 't',
                                 'o', 'm', 0x01, 'v'}));
        CHECK(QpackCodec::DecodeField(bytes.data(), bytes.size(), decoded,
                                      consumed));
        CHECK(decoded.Name == "x-custom" && decoded.Value == "v");

        field = QpackField{"content-type", "application/ld+json"};
        bytes.clear();
        CHECK(QpackCodec::EncodeField(field, bytes));
        CHECK(bytes[0] == 0x5F);
        CHECK(QpackCodec::DecodeField(bytes.data(), bytes.size(), decoded,
                                      consumed));
        CHECK(decoded.Name == "content-type"
              && decoded.Value == "application/ld+json");

        // 静态表索引 ≥ 63 需要续接字节。
        field = QpackField{"user-agent", ""};
        bytes.clear();
        CHECK(QpackCodec::EncodeField(field, bytes));
        CHECK(bytes == Bytes340({0xFF, 0x20}));
        CHECK(QpackCodec::DecodeField(bytes.data(), bytes.size(), decoded,
                                      consumed));
        CHECK(decoded.Name == "user-agent" && decoded.Value.empty());

        const std::vector<QpackField> fields = {
            {"content-type", "application/json"}, {":method", "GET"},
            {"x-custom", "value"}};
        bytes.clear();
        CHECK(QpackCodec::EncodeFields(fields, bytes));
        std::vector<QpackField> decodedFields;
        CHECK(QpackCodec::DecodeFields(bytes.data(), bytes.size(),
                                       decodedFields));
        CHECK(decodedFields.size() == 3);
        CHECK(decodedFields[0].Name == "content-type");
        CHECK(decodedFields[2].Value == "value");

        // 动态表引用（T=0）、Huffman、截断都拒绝。
        const std::vector<UInt8> dynamic = Bytes340({0x80});
        CHECK(!QpackCodec::DecodeField(dynamic.data(), dynamic.size(), decoded,
                                       consumed));
        const std::vector<UInt8> huffmanValue = Bytes340({0x21, 'a', 0x81, 'x'});
        CHECK(!QpackCodec::DecodeField(huffmanValue.data(), huffmanValue.size(),
                                       decoded, consumed));
        const std::vector<UInt8> huffmanName = Bytes340({0x30});
        CHECK(!QpackCodec::DecodeField(huffmanName.data(), huffmanName.size(),
                                       decoded, consumed));
        const std::vector<UInt8> truncated = Bytes340({0x21});
        CHECK(!QpackCodec::DecodeField(truncated.data(), truncated.size(),
                                       decoded, consumed));
    }

    CHECK_SECTION("本体340 / TURN 属性与消息");
    {
        CHECK(TurnCodec::IsValidChannel(0x4000));
        CHECK(TurnCodec::IsValidChannel(0x7FFF));
        CHECK(!TurnCodec::IsValidChannel(0x3FFF));
        CHECK(!TurnCodec::IsValidChannel(0x8000));

        const auto transaction = Transaction340();
        const StunAttribute transport =
            TurnCodec::BuildRequestedTransport(TurnTransport::Udp);
        CHECK(transport.Type == TurnCodec::RequestedTransportType);
        CHECK((transport.Value == Bytes340({17, 0, 0, 0})));
        TurnTransport parsedTransport = TurnTransport::Tcp;
        CHECK(TurnCodec::ParseRequestedTransport(transport, parsedTransport));
        CHECK(parsedTransport == TurnTransport::Udp);

        const StunAttribute lifetime = TurnCodec::BuildLifetime(600);
        CHECK((lifetime.Value == Bytes340({0x00, 0x00, 0x02, 0x58})));
        UInt32 seconds = 0;
        CHECK(TurnCodec::ParseLifetime(lifetime, seconds));
        CHECK(seconds == 600);

        StunAttribute channel;
        CHECK(TurnCodec::BuildChannelNumber(0x4001, channel));
        CHECK((channel.Value == Bytes340({0x40, 0x01, 0x00, 0x00})));
        UInt16 channelValue = 0;
        CHECK(TurnCodec::ParseChannelNumber(channel, channelValue));
        CHECK(channelValue == 0x4001);
        CHECK(!TurnCodec::BuildChannelNumber(0x3FFF, channel));
        CHECK((TurnCodec::BuildEvenPort(true).Value == Bytes340({0x80})));
        CHECK((TurnCodec::BuildRequestedAddressFamily(true).Value
               == Bytes340({2, 0, 0, 0})));

        const StunMessage allocate =
            TurnCodec::BuildAllocateRequest(transaction, 3600);
        CHECK(allocate.Method == StunMethod::Allocate);
        CHECK(allocate.Class == StunClass::Request);
        CHECK(allocate.Attributes.size() == 2);
        const std::vector<UInt8> allocateBytes = StunCodec::Encode(allocate);
        StunMessage allocateOut;
        CHECK(StunCodec::Decode(allocateBytes, allocateOut));
        const StunAttribute* transportOut =
            allocateOut.Find(TurnCodec::RequestedTransportType);
        const StunAttribute* lifetimeOut =
            allocateOut.Find(TurnCodec::LifetimeType);
        CHECK(transportOut != nullptr && lifetimeOut != nullptr);
        CHECK(TurnCodec::ParseRequestedTransport(*transportOut, parsedTransport));
        CHECK(TurnCodec::ParseLifetime(*lifetimeOut, seconds));
        CHECK(seconds == 3600);

        const UInt8 peer[4] = {192, 0, 2, 1};
        const std::vector<UInt8> payload = Bytes340({0xAA, 0xBB});
        const StunMessage send = TurnCodec::BuildSendIndication(
            transaction, peer, false, 5000, payload);
        CHECK(send.Method == StunMethod::Send);
        CHECK(send.Class == StunClass::Indication);
        const std::vector<UInt8> sendBytes = StunCodec::Encode(send);
        StunMessage sendOut;
        CHECK(StunCodec::Decode(sendBytes, sendOut));
        const StunAttribute* peerOut =
            sendOut.Find(TurnCodec::XorPeerAddressType);
        const StunAttribute* dataOut = sendOut.Find(TurnCodec::DataType);
        CHECK(peerOut != nullptr && dataOut != nullptr);
        bool ipv6 = true;
        std::array<UInt8, 16> peerAddress{};
        UInt16 peerPort = 0;
        CHECK(TurnCodec::ParseXorPeerAddress(*peerOut, transaction, ipv6,
                                             peerAddress, peerPort));
        CHECK(!ipv6 && peerPort == 5000 && peerAddress[0] == 192);
        CHECK(dataOut->Value == payload);

        StunMessage channelBind;
        CHECK(TurnCodec::BuildChannelBindRequest(transaction, 0x4002, peer,
                                                 false, 5000, channelBind));
        CHECK(channelBind.Method == StunMethod::ChannelBind);
        CHECK(!TurnCodec::BuildChannelBindRequest(transaction, 0x1234, peer,
                                                  false, 5000, channelBind));
        CHECK(channelBind.Attributes.empty());
    }

    CHECK_SECTION("本体340 / TURN Data Indication 与 ChannelData");
    {
        const auto transaction = Transaction340();
        const UInt8 peer[4] = {198, 51, 100, 7};
        const std::vector<UInt8> payload = Bytes340({1, 2, 3, 4});
        StunMessage data;
        data.Class = StunClass::Indication;
        data.Method = StunMethod::Data;
        data.TransactionId = transaction;
        data.Attributes.push_back(TurnCodec::BuildXorPeerAddress(
            peer, false, 3478, transaction));
        data.Attributes.push_back(TurnCodec::BuildData(payload));
        bool ipv6 = true;
        std::array<UInt8, 16> peerAddress{};
        UInt16 peerPort = 0;
        std::vector<UInt8> received;
        CHECK(TurnCodec::ParseDataIndication(data, transaction, ipv6,
                                             peerAddress, peerPort, received));
        CHECK(!ipv6 && peerPort == 3478 && received == payload);
        CHECK(peerAddress[0] == 198 && peerAddress[3] == 7);

        StunMessage wrong = data;
        wrong.Method = StunMethod::Send;
        CHECK(!TurnCodec::ParseDataIndication(wrong, transaction, ipv6,
                                              peerAddress, peerPort, received));
        StunMessage missing = data;
        missing.Attributes.pop_back();
        CHECK(!TurnCodec::ParseDataIndication(missing, transaction, ipv6,
                                              peerAddress, peerPort, received));

        const std::vector<UInt8> channelBytes =
            TurnCodec::EncodeChannelData(0x4001, Bytes340({1, 2, 3}));
        const std::vector<UInt8> channelExpected = Bytes340({
            0x40, 0x01, 0x00, 0x03, 1, 2, 3, 0x00});
        CHECK(channelBytes == channelExpected);
        TurnChannelData channelOut;
        SizeType consumed = 0;
        CHECK(TurnCodec::DecodeChannelData(channelBytes.data(),
                                           channelBytes.size(), channelOut,
                                           consumed));
        CHECK(consumed == channelBytes.size());
        CHECK(channelOut.Channel == 0x4001);
        CHECK(channelOut.Payload == Bytes340({1, 2, 3}));

        const std::vector<UInt8> unpadded(channelBytes.begin(),
                                          channelBytes.end() - 1);
        CHECK(TurnCodec::DecodeChannelData(unpadded.data(), unpadded.size(),
                                           channelOut, consumed));
        CHECK(consumed == unpadded.size());
        CHECK(TurnCodec::EncodeChannelData(0x1234, {}).empty());
        const std::vector<UInt8> badChannel = Bytes340({0x12, 0x34, 0, 0});
        CHECK(!TurnCodec::DecodeChannelData(badChannel.data(),
                                            badChannel.size(), channelOut,
                                            consumed));
        const std::vector<UInt8> badLength = Bytes340({0x40, 0x01, 0x00, 0x09,
                                                       1});
        CHECK(!TurnCodec::DecodeChannelData(badLength.data(), badLength.size(),
                                            channelOut, consumed));
        const std::vector<UInt8> badTail = Bytes340({0x40, 0x01, 0x00, 0x00,
                                                     1, 2});
        CHECK(!TurnCodec::DecodeChannelData(badTail.data(), badTail.size(),
                                            channelOut, consumed));
    }
}
