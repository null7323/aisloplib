// ============================================================================
//  第 335 批：双数组 Trie / STUN / 进程调度模拟（3 文件 / 13 能力）
//  oracle：双数组与 std::set 全键/前缀枚举对拍；STUN 用 RFC 5769 样本请求
//  与 XOR 地址手工向量；调度器用手算时间轴 + 随机不变量检查。
// ============================================================================
#include "../ASL/Algorithms/DoubleArrayTrie.h"
#include "../ASL/Net/Stun.h"
#include "../ASL/Emulation/ProcessScheduler.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <set>
#include <string>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg335 final
    {
        UInt32 State = 0x33513571u;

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

    /// <summary>按无符号字节比较，与 DoubleArrayTrie 的排序一致。</summary>
    bool ByteLess335(const std::string& left, const std::string& right) noexcept
    {
        const SizeType common = std::min(left.size(), right.size());
        for (SizeType index = 0; index < common; ++index)
        {
            const UInt8 a = static_cast<UInt8>(left[index]);
            const UInt8 b = static_cast<UInt8>(right[index]);
            if (a != b)
            {
                return a < b;
            }
        }
        return left.size() < right.size();
    }

    /// <summary>字符串是否以 prefix 开头（字节）。</summary>
    bool StartsWith335(const std::string& text, const std::string& prefix) noexcept
    {
        if (prefix.size() > text.size())
        {
            return false;
        }
        return std::memcmp(text.data(), prefix.data(), prefix.size()) == 0;
    }

    /// <summary>生成随机字节键。</summary>
    std::string RandomKey335(Lcg335& random, int maximumLength)
    {
        static const UInt8 alphabet[] = {0x00, 0x01, 'a', 'b', 'c', 'z', 0x7F, 0xFF};
        const int length = random.NextInt(maximumLength + 1);
        std::string key;
        key.reserve(static_cast<SizeType>(length));
        for (int index = 0; index < length; ++index)
        {
            key.push_back(static_cast<char>(
                alphabet[random.NextInt(8)]));
        }
        return key;
    }

    /// <summary>STUN 事务 ID 0..11。</summary>
    std::array<UInt8, 12> Transaction335()
    {
        std::array<UInt8, 12> id{};
        for (SizeType index = 0; index < id.size(); ++index)
        {
            id[index] = static_cast<UInt8>(index);
        }
        return id;
    }

    /// <summary>断言时间轴与指标自洽。</summary>
    void CheckSchedule335(const std::vector<ASL::Emulation::ScheduledProcess>& jobs,
                          const ASL::Emulation::ScheduleMetrics& metrics)
    {
        using namespace ASL::Emulation;
        SizeType burstTotal = 0;
        SizeType firstArrival = jobs.empty() ? 0 : jobs.front().Arrival;
        SizeType lastEnd = 0;
        for (const ScheduledProcess& job : jobs)
        {
            burstTotal += (job.Burst == 0) ? 1 : job.Burst;
            firstArrival = std::min(firstArrival, job.Arrival);
        }
        CHECK(metrics.Completed == jobs.size());
        CHECK(metrics.Timeline.size() >= jobs.size());

        SizeType cursor = 0;
        bool first = true;
        for (const ScheduleSlice& slice : metrics.Timeline)
        {
            CHECK(slice.Start < slice.End);
            if (!first)
            {
                CHECK(slice.Start >= cursor);
            }
            first = false;
            cursor = slice.End;
            lastEnd = std::max(lastEnd, slice.End);
        }
        CHECK(metrics.TotalTime == lastEnd);
        if (metrics.TotalTime >= firstArrival)
        {
            CHECK(metrics.IdleTime == metrics.TotalTime - firstArrival - burstTotal);
        }

        Float64 waitingSum = 0.0;
        Float64 turnaroundSum = 0.0;
        Float64 responseSum = 0.0;
        for (const ScheduledProcess& job : jobs)
        {
            const SizeType burst = (job.Burst == 0) ? 1 : job.Burst;
            SizeType scheduled = 0;
            SizeType firstStart = static_cast<SizeType>(-1);
            SizeType completion = 0;
            for (const ScheduleSlice& slice : metrics.Timeline)
            {
                if (slice.Id != job.Id)
                {
                    continue;
                }
                scheduled += slice.End - slice.Start;
                if (firstStart == static_cast<SizeType>(-1))
                {
                    firstStart = slice.Start;
                }
                completion = std::max(completion, slice.End);
            }
            CHECK(scheduled == burst);
            CHECK(firstStart >= job.Arrival);
            CHECK(completion >= job.Arrival + burst);
            waitingSum += static_cast<Float64>(completion - job.Arrival - burst);
            turnaroundSum += static_cast<Float64>(completion - job.Arrival);
            responseSum += static_cast<Float64>(firstStart - job.Arrival);
        }
        const Float64 count = static_cast<Float64>(jobs.size());
        CHECK(std::fabs(metrics.AverageWaiting - waitingSum / count) < 1e-9);
        CHECK(std::fabs(metrics.AverageTurnaround - turnaroundSum / count) < 1e-9);
        CHECK(std::fabs(metrics.AverageResponse - responseSum / count) < 1e-9);
        CHECK(metrics.ContextSwitches
              == (metrics.Timeline.empty() ? 0 : metrics.Timeline.size() - 1));
    }

    /// <summary>构造一条时间轴并逐段比较。</summary>
    void ExpectTimeline335(
        const std::vector<ASL::Emulation::ScheduleSlice>& actual,
        const std::vector<ASL::Emulation::ScheduleSlice>& expected)
    {
        CHECK(actual.size() == expected.size());
        const SizeType count = std::min(actual.size(), expected.size());
        for (SizeType index = 0; index < count; ++index)
        {
            CHECK(actual[index].Id == expected[index].Id);
            CHECK(actual[index].Start == expected[index].Start);
            CHECK(actual[index].End == expected[index].End);
        }
    }
}  // namespace

void TestRound335()
{
    using namespace ::ASL;
    using namespace ::ASL::Algorithms;
    using namespace ::ASL::Net;
    using namespace ::ASL::Emulation;

    CHECK_SECTION("本体335 / 双数组 Trie 基础");
    {
        DoubleArrayTrie trie;
        CHECK(trie.Size() == 0);
        CHECK(!trie.Contains(""));
        CHECK(trie.CommonPrefixSearch("a").empty());
        CHECK(trie.Enumerate("").empty());
        CHECK(trie.All().empty());

        trie.Build({"a", "ab", "abc", "b", ""});
        CHECK(trie.Size() == 5);
        CHECK(trie.Contains(""));
        CHECK(trie.Contains("a"));
        CHECK(trie.Contains("ab"));
        CHECK(trie.Contains("abc"));
        CHECK(trie.Contains("b"));
        CHECK(!trie.Contains("abcd"));
        CHECK(!trie.Contains("A"));
        CHECK(!trie.Contains("bc"));

        const std::vector<SizeType> prefixes = trie.CommonPrefixSearch("abcd");
        const std::vector<SizeType> prefixExpected = {0, 1, 2, 3};
        CHECK(prefixes == prefixExpected);
        const std::vector<SizeType> none = trie.CommonPrefixSearch("z");
        const std::vector<SizeType> noneExpected = {0};
        CHECK(none == noneExpected);

        const std::vector<std::string> underAb = trie.Enumerate("ab");
        const std::vector<std::string> underAbExpected = {"ab", "abc"};
        CHECK(underAb == underAbExpected);
        const std::vector<std::string> all = trie.All();
        const std::vector<std::string> allExpected = {"", "a", "ab", "abc", "b"};
        CHECK(all == allExpected);
        const std::vector<std::string> limited = trie.Enumerate("", 2);
        CHECK(limited.size() == 2);
        CHECK(limited[0] == "");
        CHECK(limited[1] == "a");

        DoubleArrayTrie duplicate({"x", "x", "y", "x"});
        CHECK(duplicate.Size() == 2);
        CHECK(duplicate.Contains("x"));
        CHECK(duplicate.Contains("y"));
        CHECK(!duplicate.Contains("z"));

        const std::string withZero("a\0b", 3);
        DoubleArrayTrie binary({withZero, std::string("\0", 1), "\xFF"});
        CHECK(binary.Contains(withZero));
        CHECK(binary.Contains(std::string("\0", 1)));
        CHECK(binary.Contains("\xFF"));
        CHECK(!binary.Contains("a"));
    }

    CHECK_SECTION("本体335 / 双数组 Trie 随机对拍 std::set");
    {
        Lcg335 random;
        std::vector<std::string> keys;
        std::set<std::string, decltype(&ByteLess335)> reference(&ByteLess335);
        for (int index = 0; index < 300; ++index)
        {
            std::string key = RandomKey335(random, 10);
            keys.push_back(key);
            reference.insert(key);
        }
        // 故意加入重复键，验证内部去重。
        for (int index = 0; index < 30; ++index)
        {
            keys.push_back(keys[static_cast<SizeType>(random.NextInt(300))]);
        }
        DoubleArrayTrie trie(keys);
        CHECK(trie.Size() == reference.size());

        for (const std::string& key : reference)
        {
            CHECK(trie.Contains(key));
        }
        for (int probe = 0; probe < 500; ++probe)
        {
            const std::string key = RandomKey335(random, 12);
            CHECK(trie.Contains(key) == (reference.find(key) != reference.end()));
        }

        const std::vector<std::string> all = trie.All();
        std::vector<std::string> referenceOrder(reference.begin(), reference.end());
        CHECK(all == referenceOrder);

        for (int probe = 0; probe < 40; ++probe)
        {
            const std::string prefix = RandomKey335(random, 4);
            std::vector<std::string> expected;
            for (const std::string& key : reference)
            {
                if (StartsWith335(key, prefix))
                {
                    expected.push_back(key);
                }
            }
            const std::vector<std::string> actual = trie.Enumerate(prefix);
            CHECK(actual == expected);
            if (!expected.empty())
            {
                const SizeType limit = static_cast<SizeType>(
                    1 + random.NextInt(static_cast<int>(expected.size())));
                const std::vector<std::string> bounded = trie.Enumerate(prefix, limit);
                CHECK(bounded.size() == std::min(limit, expected.size()));
                for (SizeType index = 0; index < bounded.size(); ++index)
                {
                    CHECK(bounded[index] == expected[index]);
                }
            }

            // 公共前缀：与逐前缀查表结果一致。
            std::vector<SizeType> expectedPrefixes;
            for (SizeType length = 0; length <= prefix.size(); ++length)
            {
                if (reference.find(prefix.substr(0, length)) != reference.end())
                {
                    expectedPrefixes.push_back(length);
                }
            }
            CHECK(trie.CommonPrefixSearch(prefix) == expectedPrefixes);
        }
    }

    CHECK_SECTION("本体335 / STUN 类型字段与消息编解码");
    {
        struct TypeCase final
        {
            StunMethod Method;
            StunClass Class;
            UInt16 Type;
        };
        const TypeCase cases[] = {
            {StunMethod::Binding, StunClass::Request, 0x0001},
            {StunMethod::Binding, StunClass::Indication, 0x0011},
            {StunMethod::Binding, StunClass::SuccessResponse, 0x0101},
            {StunMethod::Binding, StunClass::ErrorResponse, 0x0111},
            {StunMethod::Allocate, StunClass::Request, 0x0003},
            {StunMethod::Allocate, StunClass::SuccessResponse, 0x0103},
            {StunMethod::Refresh, StunClass::Request, 0x0004},
            {StunMethod::Send, StunClass::Indication, 0x0016},
            {StunMethod::Data, StunClass::Indication, 0x0017},
            {StunMethod::CreatePermission, StunClass::Request, 0x0008},
            {StunMethod::ChannelBind, StunClass::Request, 0x0009}};
        for (const TypeCase& item : cases)
        {
            CHECK(StunCodec::EncodeType(item.Method, item.Class) == item.Type);
            StunMethod method = StunMethod::Binding;
            StunClass messageClass = StunClass::Request;
            CHECK(StunCodec::DecodeType(item.Type, method, messageClass));
            CHECK(method == item.Method);
            CHECK(messageClass == item.Class);
        }
        StunMethod method = StunMethod::Binding;
        StunClass messageClass = StunClass::Request;
        CHECK(!StunCodec::DecodeType(0xC001, method, messageClass));

        StunMessage message;
        message.Class = StunClass::Request;
        message.Method = StunMethod::Binding;
        message.TransactionId = Transaction335();
        StunAttribute username;
        username.Type = static_cast<UInt16>(StunAttributeType::Username);
        username.Value = {'t', 'e', 's', 't'};
        message.Attributes.push_back(username);
        StunAttribute priority;
        priority.Type = static_cast<UInt16>(StunAttributeType::Priority);
        priority.Value = {0x6E, 0x00, 0x01, 0xFF};
        message.Attributes.push_back(priority);
        StunAttribute software;
        software.Type = static_cast<UInt16>(StunAttributeType::Software);
        software.Value = {'a', 'b', 'c'};
        message.Attributes.push_back(software);

        const std::vector<UInt8> encoded = StunCodec::Encode(message);
        CHECK(encoded.size() == 20 + 24);
        CHECK(encoded[0] == 0x00);
        CHECK(encoded[1] == 0x01);
        CHECK(encoded[2] == 0x00);
        CHECK(encoded[3] == 0x18);
        CHECK(encoded[4] == 0x21);
        CHECK(encoded[5] == 0x12);
        CHECK(encoded[6] == 0xA4);
        CHECK(encoded[7] == 0x42);
        CHECK(encoded[8] == 0x00);
        CHECK(encoded[19] == 0x0B);

        StunMessage decoded;
        CHECK(StunCodec::Decode(encoded, decoded));
        CHECK(decoded.Class == StunClass::Request);
        CHECK(decoded.Method == StunMethod::Binding);
        CHECK(decoded.TransactionId == message.TransactionId);
        CHECK(decoded.Attributes.size() == 3);
        const StunAttribute* softwareOut = decoded.Find(
            static_cast<UInt16>(StunAttributeType::Software));
        CHECK(softwareOut != nullptr);
        CHECK(softwareOut->Value
              == std::vector<UInt8>({'a', 'b', 'c'}));
        const StunAttribute* missing = decoded.Find(0x1234);
        CHECK(missing == nullptr);

        StunMessage empty;
        empty.Method = StunMethod::Binding;
        empty.Class = StunClass::Indication;
        std::array<UInt8, 12> zeroId{};
        empty.TransactionId = zeroId;
        const std::vector<UInt8> emptyBytes = StunCodec::Encode(empty);
        CHECK(emptyBytes.size() == 20);
        CHECK(emptyBytes[2] == 0 && emptyBytes[3] == 0);
        CHECK(StunCodec::Decode(emptyBytes, decoded));
        CHECK(decoded.Attributes.empty());
        CHECK(decoded.Class == StunClass::Indication);
    }

    CHECK_SECTION("本体335 / STUN RFC 5769 样本请求");
    {
        const std::vector<UInt8> sample = {
            0x00, 0x01, 0x00, 0x58, 0x21, 0x12, 0xA4, 0x42,
            0xB7, 0xE7, 0xA7, 0x01, 0xBC, 0x34, 0xD6, 0x86,
            0xFA, 0x87, 0xDF, 0xAE,
            0x80, 0x22, 0x00, 0x10,
            'S', 'T', 'U', 'N', ' ', 't', 'e', 's', 't', ' ', 'c', 'l', 'i', 'e', 'n', 't',
            0x00, 0x24, 0x00, 0x04, 0x6E, 0x00, 0x01, 0xFF,
            0x80, 0x29, 0x00, 0x08, 0x93, 0x2F, 0xF9, 0xB1, 0x51, 0x26, 0x3B, 0x36,
            0x00, 0x06, 0x00, 0x09,
            'e', 'v', 't', 'j', ':', 'h', '6', 'v', 'Y', 0x20, 0x20, 0x20,
            0x00, 0x08, 0x00, 0x14,
            0x9A, 0xEA, 0xA7, 0x0C, 0xBF, 0xD8, 0xCB, 0x56,
            0x78, 0x1E, 0xF2, 0xB5, 0xB2, 0xD3, 0xF2, 0x49,
            0xC1, 0xB5, 0x71, 0xA2,
            0x80, 0x28, 0x00, 0x04, 0xE5, 0x7A, 0x3B, 0xCF};
        StunMessage decoded;
        CHECK(StunCodec::Decode(sample, decoded));
        CHECK(decoded.Method == StunMethod::Binding);
        CHECK(decoded.Class == StunClass::Request);
        CHECK(decoded.Attributes.size() == 6);
        const StunAttribute* software = decoded.Find(
            static_cast<UInt16>(StunAttributeType::Software));
        CHECK(software != nullptr);
        CHECK(std::string(software->Value.begin(), software->Value.end())
              == "STUN test client");
        const StunAttribute* username = decoded.Find(
            static_cast<UInt16>(StunAttributeType::Username));
        CHECK(username != nullptr);
        CHECK(std::string(username->Value.begin(), username->Value.end())
              == "evtj:h6vY");
        const StunAttribute* integrity = decoded.Find(
            static_cast<UInt16>(StunAttributeType::MessageIntegrity));
        CHECK(integrity != nullptr);
        CHECK(integrity->Value.size() == 20);
        const StunAttribute* fingerprint = decoded.Find(
            static_cast<UInt16>(StunAttributeType::Fingerprint));
        CHECK(fingerprint != nullptr);
        CHECK(fingerprint->Value.size() == 4);

        // 重新编码：属性值中的填充字节可能被规范化，但长度与属性集合不变。
        const std::vector<UInt8> reencoded = StunCodec::Encode(decoded);
        CHECK(reencoded.size() == sample.size());
        StunMessage again;
        CHECK(StunCodec::Decode(reencoded, again));
        CHECK(again.Attributes.size() == 6);
    }

    CHECK_SECTION("本体335 / STUN XOR-MAPPED-ADDRESS 与非法报文");
    {
        const std::array<UInt8, 12> transaction = Transaction335();
        const UInt8 ipv4[4] = {192, 0, 2, 1};
        const std::vector<UInt8> xor4 = StunCodec::EncodeXorMappedAddress(
            ipv4, false, 32853, transaction);
        const std::vector<UInt8> xor4Expected = {
            0x00, 0x01, 0xA1, 0x47, 0xE1, 0x12, 0xA6, 0x43};
        CHECK(xor4 == xor4Expected);

        bool ipv6 = true;
        std::array<UInt8, 16> address{};
        UInt16 port = 0;
        CHECK(StunCodec::DecodeXorMappedAddress(xor4, transaction, ipv6,
                                                address, port));
        CHECK(!ipv6);
        CHECK(port == 32853);
        CHECK(address[0] == 192 && address[1] == 0 && address[2] == 2
              && address[3] == 1);

        const UInt8 ipv6Address[16] = {0x20, 0x01, 0x0D, 0xB8, 0, 0, 0, 0,
                                       0, 0, 0, 0, 0, 0, 0, 1};
        const std::vector<UInt8> xor6 = StunCodec::EncodeXorMappedAddress(
            ipv6Address, true, 443, transaction);
        CHECK(xor6.size() == 20);
        CHECK(StunCodec::DecodeXorMappedAddress(xor6, transaction, ipv6,
                                                address, port));
        CHECK(ipv6);
        CHECK(port == 443);
        for (SizeType index = 0; index < 16; ++index)
        {
            CHECK(address[index] == ipv6Address[index]);
        }

        const std::vector<UInt8> mapped = StunCodec::EncodeMappedAddress(
            ipv6Address, true, 1234);
        CHECK(StunCodec::DecodeMappedAddress(mapped, ipv6, address, port));
        CHECK(ipv6);
        CHECK(port == 1234);
        CHECK(address[15] == 1);

        std::vector<UInt8> badValue = xor4;
        badValue[0] = 1;
        CHECK(!StunCodec::DecodeXorMappedAddress(badValue, transaction, ipv6,
                                                 address, port));
        std::vector<UInt8> badSize(12, 0);
        CHECK(!StunCodec::DecodeXorMappedAddress(badSize, transaction, ipv6,
                                                 address, port));
        std::vector<UInt8> badFamily = xor4;
        badFamily[1] = 0x02;
        CHECK(!StunCodec::DecodeXorMappedAddress(badFamily, transaction, ipv6,
                                                 address, port));

        StunMessage decoded;
        const std::vector<UInt8> good = StunCodec::Encode(
            StunMessage{StunClass::Request, StunMethod::Binding,
                        Transaction335(), {}});
        CHECK(!StunCodec::Decode(good.data(), 19, decoded));
        std::vector<UInt8> badCookie = good;
        badCookie[4] = 0;
        CHECK(!StunCodec::Decode(badCookie, decoded));
        std::vector<UInt8> badLength = good;
        badLength[3] = 3;  // 非 4 的倍数
        CHECK(!StunCodec::Decode(badLength, decoded));
        std::vector<UInt8> extraBytes = good;
        extraBytes.push_back(0);
        CHECK(!StunCodec::Decode(extraBytes, decoded));

        StunMessage attributeMessage;
        attributeMessage.TransactionId = Transaction335();
        StunAttribute attribute;
        attribute.Type = 0x1234;
        attribute.Value = {1, 2, 3, 4};
        attributeMessage.Attributes.push_back(attribute);
        const std::vector<UInt8> withAttribute = StunCodec::Encode(attributeMessage);
        std::vector<UInt8> truncated(withAttribute.begin(),
                                     withAttribute.end() - 2);
        CHECK(!StunCodec::Decode(truncated, decoded));
        // 声明长度超过剩余字节。
        std::vector<UInt8> overrun = withAttribute;
        overrun[23] = 16;
        CHECK(!StunCodec::Decode(overrun, decoded));
    }

    CHECK_SECTION("本体335 / 调度器手算时间轴");
    {
        const std::vector<ScheduledProcess> fcfsJobs = {
            {1, 0, 3}, {2, 1, 2}, {3, 2, 1}};
        const ScheduleMetrics fcfs = ProcessScheduler::Run(
            fcfsJobs, SchedulingPolicy::FirstComeFirstServed);
        const std::vector<ScheduleSlice> fcfsExpected = {
            {1, 0, 3}, {2, 3, 5}, {3, 5, 6}};
        ExpectTimeline335(fcfs.Timeline, fcfsExpected);
        CHECK(fcfs.TotalTime == 6);
        CHECK(fcfs.IdleTime == 0);
        CHECK(fcfs.ContextSwitches == 2);
        CHECK(std::fabs(fcfs.AverageWaiting - 5.0 / 3.0) < 1e-9);
        CHECK(std::fabs(fcfs.AverageTurnaround - 11.0 / 3.0) < 1e-9);
        CHECK(std::fabs(fcfs.AverageResponse - 5.0 / 3.0) < 1e-9);
        CheckSchedule335(fcfsJobs, fcfs);

        const std::vector<ScheduledProcess> sjfJobs = {
            {1, 0, 7}, {2, 1, 4}, {3, 2, 1}};
        const ScheduleMetrics sjf = ProcessScheduler::Run(
            sjfJobs, SchedulingPolicy::ShortestJobFirst);
        const std::vector<ScheduleSlice> sjfExpected = {
            {1, 0, 7}, {3, 7, 8}, {2, 8, 12}};
        ExpectTimeline335(sjf.Timeline, sjfExpected);
        CHECK(sjf.TotalTime == 12);
        CHECK(std::fabs(sjf.AverageWaiting - 4.0) < 1e-9);
        CheckSchedule335(sjfJobs, sjf);

        const std::vector<ScheduledProcess> rrJobs = {
            {1, 0, 5}, {2, 0, 3}};
        SchedulerOptions rrOptions;
        rrOptions.Quantum = 2;
        const ScheduleMetrics rr = ProcessScheduler::Run(
            rrJobs, SchedulingPolicy::RoundRobin, rrOptions);
        const std::vector<ScheduleSlice> rrExpected = {
            {1, 0, 2}, {2, 2, 4}, {1, 4, 6}, {2, 6, 7}, {1, 7, 8}};
        ExpectTimeline335(rr.Timeline, rrExpected);
        CHECK(rr.TotalTime == 8);
        CHECK(std::fabs(rr.AverageWaiting - 3.5) < 1e-9);
        CHECK(std::fabs(rr.AverageTurnaround - 7.5) < 1e-9);
        CHECK(std::fabs(rr.AverageResponse - 1.0) < 1e-9);
        CHECK(rr.ContextSwitches == 4);
        CheckSchedule335(rrJobs, rr);

        const std::vector<ScheduledProcess> mlfqJobs = {
            {1, 0, 4}, {2, 0, 2}};
        SchedulerOptions mlfqOptions;
        mlfqOptions.Quantum = 1;
        mlfqOptions.Levels = 3;
        const ScheduleMetrics mlfq = ProcessScheduler::Run(
            mlfqJobs, SchedulingPolicy::MultiLevelFeedbackQueue, mlfqOptions);
        const std::vector<ScheduleSlice> mlfqExpected = {
            {1, 0, 1}, {2, 1, 2}, {1, 2, 4}, {2, 4, 5}, {1, 5, 6}};
        ExpectTimeline335(mlfq.Timeline, mlfqExpected);
        CHECK(mlfq.TotalTime == 6);
        CHECK(std::fabs(mlfq.AverageWaiting - 2.5) < 1e-9);
        CHECK(std::fabs(mlfq.AverageTurnaround - 5.5) < 1e-9);
        CHECK(mlfq.ContextSwitches == 4);
        CheckSchedule335(mlfqJobs, mlfq);

        // 空闲区间：第二个进程晚到。
        const std::vector<ScheduledProcess> idleJobs = {
            {1, 0, 2}, {2, 5, 1}};
        const ScheduleMetrics idle = ProcessScheduler::Run(
            idleJobs, SchedulingPolicy::FirstComeFirstServed);
        const std::vector<ScheduleSlice> idleExpected = {
            {1, 0, 2}, {2, 5, 6}};
        ExpectTimeline335(idle.Timeline, idleExpected);
        CHECK(idle.IdleTime == 3);
        CHECK(std::fabs(idle.AverageWaiting) < 1e-9);
        CheckSchedule335(idleJobs, idle);

        const ScheduleMetrics empty = ProcessScheduler::Run(
            {}, SchedulingPolicy::RoundRobin);
        CHECK(empty.Timeline.empty());
        CHECK(empty.Completed == 0);
        CHECK(empty.TotalTime == 0);
        CHECK(empty.AverageWaiting == 0.0);
    }

    CHECK_SECTION("本体335 / 调度器随机不变量");
    {
        Lcg335 random;
        std::vector<ScheduledProcess> jobs;
        for (int index = 0; index < 40; ++index)
        {
            jobs.push_back(ScheduledProcess{
                static_cast<UInt32>(100 + index),
                static_cast<SizeType>(random.NextInt(31)),
                static_cast<SizeType>(1 + random.NextInt(8))});
        }

        const SchedulingPolicy policies[] = {
            SchedulingPolicy::FirstComeFirstServed,
            SchedulingPolicy::ShortestJobFirst,
            SchedulingPolicy::RoundRobin,
            SchedulingPolicy::MultiLevelFeedbackQueue};
        for (const SchedulingPolicy policy : policies)
        {
            for (int variant = 0; variant < 3; ++variant)
            {
                SchedulerOptions options;
                options.Quantum = 1 + static_cast<SizeType>(variant);
                options.Levels = 2 + static_cast<SizeType>(variant);
                options.BoostInterval = (variant == 2) ? 7 : 0;
                const ScheduleMetrics metrics = ProcessScheduler::Run(
                    jobs, policy, options);
                CheckSchedule335(jobs, metrics);

                const ScheduleMetrics second = ProcessScheduler::Run(
                    jobs, policy, options);
                CHECK(second.Timeline.size() == metrics.Timeline.size());
                for (SizeType index = 0; index < metrics.Timeline.size(); ++index)
                {
                    CHECK(second.Timeline[index].Id == metrics.Timeline[index].Id);
                    CHECK(second.Timeline[index].Start
                          == metrics.Timeline[index].Start);
                    CHECK(second.Timeline[index].End
                          == metrics.Timeline[index].End);
                }
            }
        }

        // 零时长按 1 处理、单进程与重复到达。
        const std::vector<ScheduledProcess> degenerate = {
            {1, 3, 0}, {2, 3, 1}, {3, 3, 1}};
        for (const SchedulingPolicy policy : policies)
        {
            const ScheduleMetrics metrics = ProcessScheduler::Run(
                degenerate, policy);
            CheckSchedule335(degenerate, metrics);
        }
    }
}
