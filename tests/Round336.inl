// ============================================================================
//  第 336 批：多臂老虎机 / QUIC 报文骨架 / 系统树（3 文件 / 12 能力）
//  oracle：老虎机与固定种子行为收敛；QUIC 用 RFC 9000 的变长/报文布局
//  手工向量；建树用已知加性矩阵与「输出共表型矩阵 == 输入」对拍。
// ============================================================================
#include "../ASL/MachineLearning/Bandits.h"
#include "../ASL/Net/QuicPacket.h"
#include "../ASL/Bioinformatics/Phylogenetics.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg336 final
    {
        UInt32 State = 0x33613361u;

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
    std::vector<UInt8> Bytes336(std::initializer_list<int> values)
    {
        std::vector<UInt8> bytes;
        bytes.reserve(values.size());
        for (const int value : values)
        {
            bytes.push_back(static_cast<UInt8>(value));
        }
        return bytes;
    }

    /// <summary>老虎机收敛实验。</summary>
    ASL::MachineLearning::MultiArmedBandit RunBandit336(
        ASL::MachineLearning::BanditPolicy policy, int rounds, UInt32 seed)
    {
        using namespace ASL::MachineLearning;
        const double probabilities[3] = {0.2, 0.8, 0.5};
        MultiArmedBandit agent(3, policy, BanditOptions{}, seed);
        Lcg336 rewardRandom;
        rewardRandom.State = seed ^ 0xA5A5A5A5u;
        for (int round = 0; round < rounds; ++round)
        {
            const SizeType arm = agent.SelectArm();
            const bool success =
                rewardRandom.NextInt(100)
                < static_cast<int>(probabilities[arm] * 100.0);
            agent.Update(arm, success ? 1.0 : 0.0);
        }
        return agent;
    }

    /// <summary>生成一棵随机加性树，返回 (labels, 距离矩阵)。</summary>
    void RandomAdditiveTree336(UInt32 seed, std::vector<std::string>& labels,
                               std::vector<double>& distances)
    {
        using namespace ASL::Bioinformatics;
        const SizeType leafCount = 8;
        PhyloTree tree;
        tree.Nodes.resize(leafCount);
        labels.clear();
        for (SizeType index = 0; index < leafCount; ++index)
        {
            labels.push_back(std::string(1, static_cast<char>('A' + index)));
        }
        std::vector<SizeType> roots(leafCount);
        for (SizeType index = 0; index < leafCount; ++index)
        {
            roots[index] = index;
        }
        Lcg336 random;
        random.State = seed;
        while (roots.size() > 1)
        {
            SizeType first = static_cast<SizeType>(
                random.NextInt(static_cast<int>(roots.size())));
            SizeType second = static_cast<SizeType>(
                random.NextInt(static_cast<int>(roots.size())));
            while (second == first)
            {
                second = static_cast<SizeType>(
                    random.NextInt(static_cast<int>(roots.size())));
            }
            const SizeType parent = tree.Nodes.size();
            tree.Nodes.emplace_back();
            const SizeType left = roots[first];
            const SizeType right = roots[second];
            tree.Nodes[parent].Children = {left, right};
            tree.Nodes[left].Parent = parent;
            tree.Nodes[right].Parent = parent;
            tree.Nodes[left].BranchLength = 0.5 + random.NextInt(250) / 100.0;
            tree.Nodes[right].BranchLength = 0.5 + random.NextInt(250) / 100.0;
            if (first > second)
            {
                std::swap(first, second);
            }
            roots.erase(roots.begin() + static_cast<std::ptrdiff_t>(second));
            roots[first] = parent;
        }
        tree.Root = roots.front();
        tree.Nodes[tree.Root].BranchLength = 0.0;
        const auto matrix = tree.CopheneticMatrix();
        distances.assign(leafCount * leafCount, 0.0);
        for (SizeType row = 0; row < leafCount; ++row)
        {
            for (SizeType column = 0; column < leafCount; ++column)
            {
                distances[row * leafCount + column] = matrix[row][column];
            }
        }
    }
}  // namespace

void TestRound336()
{
    using namespace ::ASL;
    using namespace ::ASL::MachineLearning;
    using namespace ::ASL::Net;
    using namespace ::ASL::Bioinformatics;

    CHECK_SECTION("本体336 / 老虎机 UCB1 与 ε-greedy");
    {
        MultiArmedBandit empty(0, BanditPolicy::Ucb1);
        CHECK(empty.ArmCount() == 0);
        CHECK(empty.SelectArm() == 0);
        empty.Update(0, 1.0);
        CHECK(empty.TotalPulls() == 0);

        BanditOptions greedyOptions;
        greedyOptions.Epsilon = 0.0;
        MultiArmedBandit greedy(3, BanditPolicy::EpsilonGreedy, greedyOptions);
        for (int index = 0; index < 4; ++index)
        {
            greedy.Update(0, 0.5);
        }
        CHECK(greedy.SelectArm() == 0);
        for (int index = 0; index < 3; ++index)
        {
            greedy.Update(1, 1.0);
        }
        CHECK(greedy.SelectArm() == 1);
        greedy.Update(0, 2.0);
        greedy.Update(0, -1.0);
        greedy.Update(0, std::numeric_limits<Float64>::quiet_NaN());
        CHECK(greedy.Statistics(0).Pulls == 4);
        CHECK(greedy.Statistics(0).TotalReward == 2.0);
        CHECK(greedy.Statistics(0).Mean() == 0.5);
        CHECK(greedy.Statistics(1).Mean() == 1.0);
        CHECK(greedy.TotalPulls() == 7);

        MultiArmedBandit explorer(4, BanditPolicy::Ucb1);
        for (SizeType arm = 0; arm < 4; ++arm)
        {
            CHECK(explorer.SelectArm() == arm);
            explorer.Update(arm, 0.5);
        }
        CHECK(explorer.TotalPulls() == 4);
        const SizeType next = explorer.SelectArm();
        CHECK(next < 4);

        BanditOptions excite;
        excite.Epsilon = 1.0;
        MultiArmedBandit random(5, BanditPolicy::EpsilonGreedy, excite);
        SizeType hits[5] = {0, 0, 0, 0, 0};
        for (int round = 0; round < 200; ++round)
        {
            const SizeType arm = random.SelectArm();
            CHECK(arm < 5);
            ++hits[arm];
            random.Update(arm, 0.0);
        }
        for (const SizeType hit : hits)
        {
            CHECK(hit > 0);
        }
    }

    CHECK_SECTION("本体336 / 老虎机收敛（UCB1 / Thompson）");
    {
        const MultiArmedBandit ucb = RunBandit336(
            BanditPolicy::Ucb1, 2000, 0x12345678u);
        CHECK(ucb.TotalPulls() == 2000);
        const auto& ucbArms = ucb.Statistics();
        CHECK(ucbArms[1].Pulls > ucbArms[0].Pulls);
        CHECK(ucbArms[1].Pulls > ucbArms[2].Pulls);
        const Float64 ucbAverage =
            (ucbArms[0].TotalReward + ucbArms[1].TotalReward
             + ucbArms[2].TotalReward)
            / 2000.0;
        CHECK(ucbAverage > 0.6);

        const MultiArmedBandit thompson = RunBandit336(
            BanditPolicy::ThompsonSampling, 2000, 0x87654321u);
        CHECK(thompson.TotalPulls() == 2000);
        const auto& thompsonArms = thompson.Statistics();
        CHECK(thompsonArms[1].Pulls > thompsonArms[0].Pulls);
        CHECK(thompsonArms[1].Pulls > thompsonArms[2].Pulls);
        const Float64 thompsonAverage =
            (thompsonArms[0].TotalReward + thompsonArms[1].TotalReward
             + thompsonArms[2].TotalReward)
            / 2000.0;
        CHECK(thompsonAverage > 0.6);

        // 相同种子的两条轨迹必须完全一致。
        MultiArmedBandit first(3, BanditPolicy::ThompsonSampling,
                               BanditOptions{}, 0xDEADBEEFu);
        MultiArmedBandit second(3, BanditPolicy::ThompsonSampling,
                                BanditOptions{}, 0xDEADBEEFu);
        Lcg336 reward;
        reward.State = 0x11112222u;
        for (int round = 0; round < 60; ++round)
        {
            const SizeType a = first.SelectArm();
            const SizeType b = second.SelectArm();
            CHECK(a == b);
            const Float64 value = (reward.NextInt(2) == 0) ? 0.0 : 1.0;
            first.Update(a, value);
            second.Update(b, value);
        }
        for (SizeType arm = 0; arm < 3; ++arm)
        {
            CHECK(first.Statistics(arm).Pulls == second.Statistics(arm).Pulls);
            CHECK(first.Statistics(arm).TotalReward
                  == second.Statistics(arm).TotalReward);
        }
    }

    CHECK_SECTION("本体336 / QUIC 变长整数");
    {
        struct VarintCase final
        {
            UInt64 Value;
            std::vector<UInt8> Bytes;
        };
        const VarintCase cases[] = {
            {0, Bytes336({0x00})},
            {37, Bytes336({0x25})},
            {63, Bytes336({0x3F})},
            {64, Bytes336({0x40, 0x40})},
            {16383, Bytes336({0x7F, 0xFF})},
            {16384, Bytes336({0x80, 0x00, 0x40, 0x00})},
            {1073741823ull, Bytes336({0xBF, 0xFF, 0xFF, 0xFF})},
            {1073741824ull,
             Bytes336({0xC0, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00})},
            {QuicVarint::Maximum,
             Bytes336({0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF})}};
        for (const VarintCase& item : cases)
        {
            std::vector<UInt8> encoded;
            CHECK(QuicVarint::Encode(item.Value, encoded));
            CHECK(encoded == item.Bytes);
            CHECK(QuicVarint::EncodedLength(item.Value) == item.Bytes.size());
            UInt64 decoded = 0;
            SizeType consumed = 0;
            CHECK(QuicVarint::Decode(encoded, decoded, consumed));
            CHECK(decoded == item.Value);
            CHECK(consumed == item.Bytes.size());
            if (item.Bytes.size() > 1)
            {
                CHECK(!QuicVarint::Decode(item.Bytes.data(),
                                          item.Bytes.size() - 1, decoded,
                                          consumed));
            }
        }
        std::vector<UInt8> unused;
        CHECK(!QuicVarint::Encode(QuicVarint::Maximum + 1, unused));
        CHECK(!QuicVarint::Encode(~0ull, unused));
        CHECK(unused.empty());
        UInt64 decoded = 0;
        SizeType consumed = 0;
        CHECK(!QuicVarint::Decode(nullptr, 0, decoded, consumed));
        const std::vector<UInt8> empty;
        CHECK(!QuicVarint::Decode(empty, decoded, consumed));
    }

    CHECK_SECTION("本体336 / QUIC 长头与 Initial 包");
    {
        QuicLongHeader header;
        header.Type = QuicPacketType::Initial;
        header.Version = 0x00000001;
        header.DestinationId = Bytes336({1, 2, 3, 4, 5, 6, 7, 8});
        header.SourceId = Bytes336({});
        header.PacketNumberLength = 1;
        std::vector<UInt8> bytes = QuicPacketCodec::BuildLongHeader(header);
        const std::vector<UInt8> expected = Bytes336({
            0xC0, 0x00, 0x00, 0x00, 0x01, 0x08,
            1, 2, 3, 4, 5, 6, 7, 8, 0x00});
        CHECK(bytes == expected);

        QuicLongHeader parsed;
        SizeType consumed = 0;
        CHECK(QuicPacketCodec::ParseLongHeader(bytes.data(), bytes.size(),
                                               parsed, consumed));
        CHECK(consumed == bytes.size());
        CHECK(parsed.Type == QuicPacketType::Initial);
        CHECK(parsed.Version == 1);
        CHECK(parsed.DestinationId == header.DestinationId);
        CHECK(parsed.SourceId.empty());

        const UInt8 firstBytes[4] = {0xC0, 0xD0, 0xE0, 0xF0};
        for (SizeType type = 0; type < 4; ++type)
        {
            header.Type = static_cast<QuicPacketType>(type);
            const std::vector<UInt8> built = QuicPacketCodec::BuildLongHeader(header);
            CHECK(!built.empty());
            CHECK(built[0] == firstBytes[type]);
        }
        std::vector<UInt8> badFirst = expected;
        badFirst[0] = 0x80;
        CHECK(!QuicPacketCodec::ParseLongHeader(badFirst.data(), badFirst.size(),
                                                parsed, consumed));
        std::vector<UInt8> badDcid = expected;
        badDcid[5] = 21;
        CHECK(!QuicPacketCodec::ParseLongHeader(badDcid.data(), badDcid.size(),
                                                parsed, consumed));
        std::vector<UInt8> truncated(expected.begin(), expected.end() - 1);
        CHECK(!QuicPacketCodec::ParseLongHeader(truncated.data(),
                                                truncated.size(), parsed,
                                                consumed));

        QuicInitialPacket initial;
        initial.Header = header;
        initial.Header.Type = QuicPacketType::Initial;
        initial.Header.DestinationId = Bytes336({0xAA, 0xBB, 0xCC, 0xDD});
        initial.Header.SourceId = Bytes336({0x11});
        initial.Token = Bytes336({0x01, 0x02});
        initial.PacketNumber = 0x0102;
        initial.PacketNumberLength = 2;
        initial.Payload = Bytes336({0x10, 0x20, 0x30, 0x40});
        const std::vector<UInt8> initialBytes =
            QuicPacketCodec::BuildInitial(initial);
        CHECK(!initialBytes.empty());
        CHECK(initialBytes[0] == 0xC1);
        QuicInitialPacket initialOut;
        CHECK(QuicPacketCodec::ParseInitial(initialBytes.data(),
                                            initialBytes.size(), initialOut,
                                            consumed));
        CHECK(consumed == initialBytes.size());
        CHECK(initialOut.Header.PacketNumberLength == 2);
        CHECK(initialOut.Token == initial.Token);
        CHECK(initialOut.PacketNumber == 0x0102);
        CHECK(initialOut.PacketNumberLength == 2);
        CHECK(initialOut.Payload == initial.Payload);
        CHECK(initialOut.Header.DestinationId == initial.Header.DestinationId);
        CHECK(initialOut.Header.SourceId == initial.Header.SourceId);

        std::vector<UInt8> wrongType = initialBytes;
        wrongType[0] = 0xE1;  // Handshake
        CHECK(!QuicPacketCodec::ParseInitial(wrongType.data(), wrongType.size(),
                                             initialOut, consumed));
        std::vector<UInt8> initialTruncated(initialBytes.begin(),
                                            initialBytes.end() - 1);
        CHECK(!QuicPacketCodec::ParseInitial(initialTruncated.data(),
                                             initialTruncated.size(), initialOut,
                                             consumed));
    }

    CHECK_SECTION("本体336 / QUIC Retry、短头与包号");
    {
        QuicRetryPacket retry;
        retry.Header.Type = QuicPacketType::Retry;
        retry.Header.DestinationId = Bytes336({1, 2});
        retry.Header.SourceId = Bytes336({3});
        retry.Token = Bytes336({0xAA, 0xBB, 0xCC});
        for (SizeType index = 0; index < 16; ++index)
        {
            retry.IntegrityTag[index] = static_cast<UInt8>(index);
        }
        const std::vector<UInt8> retryBytes = QuicPacketCodec::BuildRetry(retry);
        CHECK(!retryBytes.empty());
        CHECK(retryBytes[0] == 0xF0);
        QuicRetryPacket retryOut;
        SizeType consumed = 0;
        CHECK(QuicPacketCodec::ParseRetry(retryBytes.data(), retryBytes.size(),
                                          retryOut, consumed));
        CHECK(consumed == retryBytes.size());
        CHECK(retryOut.Token == retry.Token);
        CHECK(retryOut.IntegrityTag == retry.IntegrityTag);
        std::vector<UInt8> shortRetry(retryBytes.begin(), retryBytes.end() - 4);
        CHECK(!QuicPacketCodec::ParseRetry(shortRetry.data(), shortRetry.size(),
                                           retryOut, consumed));

        QuicShortHeader shortHeader;
        shortHeader.Spin = true;
        shortHeader.Reserved = 0;
        shortHeader.KeyPhase = true;
        shortHeader.PacketNumberLength = 2;
        shortHeader.DestinationId = Bytes336({0xDE, 0xAD, 0xBE, 0xEF});
        const std::vector<UInt8> shortBytes =
            QuicPacketCodec::BuildShortHeader(shortHeader);
        const std::vector<UInt8> shortExpected =
            Bytes336({0x65, 0xDE, 0xAD, 0xBE, 0xEF});
        CHECK(shortBytes == shortExpected);
        QuicShortHeader shortOut;
        CHECK(QuicPacketCodec::ParseShortHeader(shortBytes.data(),
                                                shortBytes.size(), 4, shortOut,
                                                consumed));
        CHECK(consumed == shortBytes.size());
        CHECK(shortOut.Spin);
        CHECK(shortOut.KeyPhase);
        CHECK(!shortOut.Reserved);
        CHECK(shortOut.PacketNumberLength == 2);
        CHECK(shortOut.DestinationId == shortHeader.DestinationId);
        CHECK(!QuicPacketCodec::ParseShortHeader(shortBytes.data(),
                                                 shortBytes.size(), 21, shortOut,
                                                 consumed));
        CHECK(!QuicPacketCodec::ParseShortHeader(shortBytes.data(), 3, 4,
                                                 shortOut, consumed));

        const std::vector<UInt8> number4 =
            QuicPacketCodec::EncodePacketNumber(0x12345678u, 4);
        const std::vector<UInt8> number4Expected =
            Bytes336({0x12, 0x34, 0x56, 0x78});
        CHECK(number4 == number4Expected);
        const std::vector<UInt8> number2 =
            QuicPacketCodec::EncodePacketNumber(0x12345678u, 2);
        CHECK(number2.empty());
        const std::vector<UInt8> number1 =
            QuicPacketCodec::EncodePacketNumber(0x7Fu, 1);
        const std::vector<UInt8> number1Expected = Bytes336({0x7F});
        CHECK(number1 == number1Expected);
        UInt32 decodedNumber = 0;
        CHECK(QuicPacketCodec::DecodePacketNumber(number1.data(), number1.size(),
                                                  1, decodedNumber));
        CHECK(decodedNumber == 0x7Fu);
        CHECK(!QuicPacketCodec::DecodePacketNumber(number1.data(),
                                                   number1.size(), 0,
                                                   decodedNumber));
        CHECK(!QuicPacketCodec::DecodePacketNumber(number1.data(),
                                                   number1.size(), 5,
                                                   decodedNumber));
    }

    CHECK_SECTION("本体336 / UPGMA 手工树");
    {
        const std::vector<std::string> labels = {"A", "B", "C", "D"};
        const std::vector<Float64> distances = {
            0, 2, 6, 6,
            2, 0, 6, 6,
            6, 6, 0, 4,
            6, 6, 4, 0};
        const PhyloTree tree = Phylogenetics::UPGMA(labels, distances);
        CHECK(!tree.IsEmpty());
        CHECK(tree.LeafCount() == 4);
        CHECK(tree.ToNewick() == "((A:1,B:1):2,(C:2,D:2):1);");
        CHECK(std::fabs(tree.TotalBranchLength() - 9.0) < 1e-9);
        const auto cophenetic = tree.CopheneticMatrix();
        CHECK(cophenetic.size() == 4);
        CHECK(std::fabs(cophenetic[0][1] - 2.0) < 1e-9);
        CHECK(std::fabs(cophenetic[0][2] - 6.0) < 1e-9);
        CHECK(std::fabs(cophenetic[0][3] - 6.0) < 1e-9);
        CHECK(std::fabs(cophenetic[1][2] - 6.0) < 1e-9);
        CHECK(std::fabs(cophenetic[1][3] - 6.0) < 1e-9);
        CHECK(std::fabs(cophenetic[2][3] - 4.0) < 1e-9);

        const std::vector<std::string> pairLabels = {"X", "Y"};
        const std::vector<Float64> pairDistances = {0, 4, 4, 0};
        const PhyloTree pair = Phylogenetics::UPGMA(pairLabels, pairDistances);
        CHECK(pair.ToNewick() == "(X:2,Y:2);");
        CHECK(std::fabs(pair.CopheneticMatrix()[0][1] - 4.0) < 1e-9);
    }

    CHECK_SECTION("本体336 / Neighbor-Joining 加性矩阵");
    {
        const std::vector<std::string> labels = {"A", "B", "C", "D"};
        const std::vector<Float64> distances = {
            0, 3, 8, 9,
            3, 0, 9, 10,
            8, 9, 0, 9,
            9, 10, 9, 0};
        const PhyloTree tree = Phylogenetics::NeighborJoining(labels, distances);
        CHECK(!tree.IsEmpty());
        CHECK(tree.ToNewick() == "(((A:1,B:2):3,C:4):2.5,D:2.5);");
        CHECK(std::fabs(tree.TotalBranchLength() - 15.0) < 1e-9);
        const auto cophenetic = tree.CopheneticMatrix();
        for (SizeType row = 0; row < 4; ++row)
        {
            for (SizeType column = 0; column < 4; ++column)
            {
                CHECK(std::fabs(cophenetic[row][column]
                                - distances[row * 4 + column])
                      < 1e-9);
            }
        }

        const std::vector<std::string> threeLabels = {"A", "B", "C"};
        const std::vector<Float64> threeDistances = {
            0, 3, 8,
            3, 0, 9,
            8, 9, 0};
        const PhyloTree three = Phylogenetics::NeighborJoining(
            threeLabels, threeDistances);
        CHECK(three.ToNewick() == "((A:1,B:2):3.5,C:3.5);");
        const auto threeMatrix = three.CopheneticMatrix();
        CHECK(std::fabs(threeMatrix[0][1] - 3.0) < 1e-9);
        CHECK(std::fabs(threeMatrix[0][2] - 8.0) < 1e-9);
        CHECK(std::fabs(threeMatrix[1][2] - 9.0) < 1e-9);
    }

    CHECK_SECTION("本体336 / 随机加性树恢复与 UPGMA 超度量");
    {
        for (UInt32 seed = 1; seed <= 5; ++seed)
        {
            std::vector<std::string> labels;
            std::vector<Float64> distances;
            RandomAdditiveTree336(seed * 7919u, labels, distances);
            const PhyloTree recovered = Phylogenetics::NeighborJoining(
                labels, distances);
            CHECK(!recovered.IsEmpty());
            const auto matrix = recovered.CopheneticMatrix();
            for (SizeType row = 0; row < 8; ++row)
            {
                for (SizeType column = 0; column < 8; ++column)
                {
                    CHECK(std::fabs(matrix[row][column]
                                    - distances[row * 8 + column])
                          < 1e-9);
                }
            }
        }

        Lcg336 random;
        const std::vector<std::string> labels = {
            "A", "B", "C", "D", "E", "F"};
        std::vector<Float64> distances(36, 0.0);
        for (SizeType row = 0; row < 6; ++row)
        {
            for (SizeType column = row + 1; column < 6; ++column)
            {
                const Float64 value = 1.0 + random.NextInt(100);
                distances[row * 6 + column] = value;
                distances[column * 6 + row] = value;
            }
        }
        const PhyloTree tree = Phylogenetics::UPGMA(labels, distances);
        CHECK(!tree.IsEmpty());
        const auto matrix = tree.CopheneticMatrix();
        for (SizeType a = 0; a < 6; ++a)
        {
            for (SizeType b = a + 1; b < 6; ++b)
            {
                for (SizeType c = b + 1; c < 6; ++c)
                {
                    const Float64 ab = matrix[a][b];
                    const Float64 ac = matrix[a][c];
                    const Float64 bc = matrix[b][c];
                    const Float64 largest = std::max({ab, ac, bc});
                    const Float64 middle = ab + ac + bc - largest
                                           - std::min({ab, ac, bc});
                    CHECK(std::fabs(largest - middle) < 1e-9);
                }
            }
        }
    }

    CHECK_SECTION("本体336 / 距离矩阵校验与空树");
    {
        CHECK(!Phylogenetics::ValidateMatrix(1, {0}));
        CHECK(!Phylogenetics::ValidateMatrix(2, {0, 1}));
        CHECK(!Phylogenetics::ValidateMatrix(2, {1, 1, 1, 0}));
        CHECK(!Phylogenetics::ValidateMatrix(2, {0, -1, -1, 0}));
        CHECK(!Phylogenetics::ValidateMatrix(2, {0, 1, 2, 0}));
        CHECK(!Phylogenetics::ValidateMatrix(
            2, {0, std::numeric_limits<Float64>::quiet_NaN(), 0, 0}));
        CHECK(Phylogenetics::ValidateMatrix(2, {0, 1, 1, 0}));

        const PhyloTree empty = Phylogenetics::UPGMA({"only"}, {0});
        CHECK(empty.IsEmpty());
        CHECK(empty.ToNewick().empty());
        CHECK(empty.CopheneticMatrix().empty());
        CHECK(empty.LeafCount() == 0);
        CHECK(empty.TotalBranchLength() == 0.0);
    }
}
