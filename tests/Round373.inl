// ============================================================================
//  第 373-374 批：Mathematics / Text / Net / Collections / Core 按族合并
//  Mathematics 追加 2 个已有文件 + 新建 2 个；Text 2；Net 2；Collections 3；Core 1。
// ============================================================================
#include "../ASL/Mathematics/NumberTheory.h"
#include "../ASL/Mathematics/Combinatorics.h"
#include "../ASL/Mathematics/NumericTypes.h"
#include "../ASL/Mathematics/SamplingAndSketches.h"
#include "../ASL/Text/TextFormatting.h"
#include "../ASL/Text/TextStructures.h"
#include "../ASL/Net/NetworkProtocols.h"
#include "../ASL/Net/NetworkAddressing.h"
#include "../ASL/Collections/AdvancedMaps.h"
#include "../ASL/Collections/RangeQueries.h"
#include "../ASL/Collections/SpecializedContainers.h"
#include "../ASL/Core/CoreTraits.h"

void TestRound373()
{
    using namespace ::ASL;

    CHECK_SECTION("本体373 / 数论与组合追加");
    {
        // 追加进 NumberTheory.h 的筛函数
        UInt32 phi[16] = {};
        Mathematics::NumberTheoryFunctions::PhiSieve(15, phi);
        CHECK(phi[1] == 1);
        CHECK(phi[7] == 6);
        CHECK(phi[12] == 4);
        CHECK(Mathematics::NumberTheoryFunctions::DivisorCount(12) == 6);

        // 追加进 Combinatorics.h 的组合类型
        const UInt32 permutation[3] = {0, 1, 2};
        UInt64 rank = 0;
        CHECK(Mathematics::PermutationRank::Rank(permutation, 3, rank));
        CHECK(rank == 0);
        UInt64 partitionCount = 0;
        CHECK(Mathematics::PartitionNumbers::PartitionCount(5, partitionCount));
        CHECK(partitionCount == 7);
        CHECK(Mathematics::Josephus::Survivor(5, 2) == 3);   // 1-based
        CHECK(Mathematics::Josephus::SurvivorZero(5, 2) == 2);
    }

    CHECK_SECTION("本体373 / 数值类型与采样草图");
    {
        CHECK(Mathematics::IntegerTraits<UInt32>::BitWidth == 32);
        CHECK(Mathematics::IntegerTraits<Int32>::IsSigned);

        Mathematics::UniformReservoirSampler<Int64> sampler(8, 42);
        for (Int64 i = 0; i < 100; ++i) { sampler.Add(i); }
        CHECK(sampler.SampleCount() == 8);

        Mathematics::MonteCarlo monteCarlo(12345);
        const double pi = monteCarlo.EstimatePi(10000);
        CHECK(pi > 2.5 && pi < 3.9);
    }

    CHECK_SECTION("本体373 / 文本格式化与结构");
    {
        const String formatted = Text::SprintfFormat::Format(StringView("%d-%s"), 42,
                                                              StringView("ok"));
        CHECK(formatted.IndexOf(StringView("42")) != static_cast<SizeType>(-1));

        Text::RopeText rope;
        rope.Append(StringView("abc"));
        CHECK(rope.Length() == 3);
        Text::RollingHash hash;
        hash.Build(String("abcdef"));
        CHECK(hash.Length() == 6);
    }

    CHECK_SECTION("本体373 / 网络协议与地址");
    {
        Net::RttEstimator estimator;
        estimator.AddSample(10);
        CHECK(estimator.HasSample());
        CHECK(estimator.Srtt() > 0.0);

        Net::MacAddressBits mac{};
        CHECK(mac.IsMulticast() == false);
        Net::CidrBlock block{};
        CHECK(block.Prefix() <= 32);
    }

    CHECK_SECTION("本体373 / 高级映射与范围结构");
    {
        Collections::BidirectionalMap<Int32, Int32> map;
        map.Add(1, 2);
        CHECK(map.TryGetByLeft(1) != nullptr);

        const Int64 values[4] = {1, 2, 3, 4};
        Collections::SegmentTree<Int64> tree;
        tree.Build(values, values + 4, 0);   // 默认 Combine 是求和，identity 取 0
        CHECK(tree.Count() == 4);
        CHECK(tree.Query(0, 4) == 10);
    }

    CHECK_SECTION("本体373 / 核心类型特征");
    {
        CHECK(HashCode::Combine(1, 2) != HashCode::Combine(2, 1));
        StringInterner interner;
        const auto first = interner.Intern(std::string_view("alpha"));
        const auto second = interner.Intern(std::string_view("alpha"));
        CHECK(first == second);
    }
}
