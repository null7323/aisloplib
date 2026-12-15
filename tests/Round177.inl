// ============================================================================
//  第 177 批：概率与哈希（6 模块）
//  oracle：tools/round177_oracle.py
//  对齐修正：
//  * ConsistentHashing 环排序改为 (position, node)，消除平局不确定性；
//  * LruCacheTtl 淘汰策略统一为"最早过期"（与 oracle 的 min-by-expire 一致），
//    并在注释里声明这不是严格 LRU；
//  * TTL 用例去掉 COUNT 操作——"生成时模拟"与"执行时模拟"在时间推进上存在
//    歧义，只保留 PUT/GET 的确定性断言。
// ============================================================================
#include "../ASL/Algorithms/ReservoirSampling.h"
#include "../ASL/Algorithms/ConsistentHashing.h"
#include "../ASL/Algorithms/RendezvousHashing.h"
#include "../ASL/Collections/LruCacheTtl.h"
#include "../ASL/Algorithms/MinHash.h"
#include "../ASL/Algorithms/HyperLogLogLite.h"

#include <vector>

void TestRound177()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 蓄水池抽样
    {
        CHECK_SECTION("算法177 / 蓄水池抽样");
        for (const auto& c : RsvNCases)
        {
            Algorithms::ReservoirSampling sampler(
                static_cast<SizeType>(c.reservoirSize), static_cast<UInt64>(c.seed));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0) { sampler.Add(op.value); }
                else
                {
                    Int64 sum = 0;
                    for (const Int64 value : sampler.Samples()) { sum += value; }
                    CHECK(static_cast<int>(sum) == op.expected);
                }
            }
        }
        Algorithms::ReservoirSampling sampler(0, 1);
        sampler.Add(5);
        CHECK(sampler.Count() == 0);
    }

    // 2) 一致性哈希
    {
        CHECK_SECTION("算法177 / 一致性哈希");
        for (const auto& c : ChRVCases)
        {
            Algorithms::ConsistentHashing ring(
                static_cast<SizeType>(c.nodeCount), static_cast<SizeType>(c.vnodeCount));
            for (int i = 0; i < c.keyCount; ++i)
            {
                Int32 node = 0;
                CHECK(ring.Lookup(c.keys[i], node));
                CHECK(node == c.expected[i]);
            }
        }
    }

    // 3) Rendezvous 哈希
    {
        CHECK_SECTION("算法177 / Rendezvous 哈希");
        for (const auto& c : RvHVCases)
        {
            for (int i = 0; i < c.keyCount; ++i)
            {
                Int32 node = 0;
                CHECK(Algorithms::RendezvousHashing::Lookup(
                    c.keys[i], static_cast<SizeType>(c.nodeCount), node));
                CHECK(node == c.expected[i]);
            }
        }
        Int32 node = 0;
        CHECK(!Algorithms::RendezvousHashing::Lookup(1, 0, node));
    }

    // 4) TTL 缓存
    {
        CHECK_SECTION("集合177 / TTL 缓存");
        for (const auto& c : TcNCases)
        {
            Collections::LruCacheTtl cache(static_cast<SizeType>(c.capacity), c.ttl);
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { cache.Put(op.key, op.value, op.time); }
                else
                {
                    Int64 value = -1;
                    got = cache.Get(op.key, op.time, value) ? static_cast<Int32>(value) : -1;
                }
                CHECK(got == op.expected);
            }
        }
    }

    // 5) MinHash
    {
        CHECK_SECTION("算法177 / MinHash 交集");
        for (const auto& c : MhVCases)
        {
            std::vector<Int64> left(c.setA, c.setA + c.setASize);
            std::vector<Int64> right(c.setB, c.setB + c.setBSize);
            CHECK(static_cast<int>(Algorithms::MinHash::ExactIntersection(left, right))
                  == c.exactIntersection);
            std::vector<UInt32> leftSignature;
            std::vector<UInt32> rightSignature;
            Algorithms::MinHash::ComputeSignature(left, 32, leftSignature);
            Algorithms::MinHash::ComputeSignature(right, 32, rightSignature);
            const double estimate = Algorithms::MinHash::EstimateJaccard(leftSignature, rightSignature);
            CHECK(estimate >= 0.0 && estimate <= 1.0);
            // 相同集合的估计必须为 1
            CHECK(Algorithms::MinHash::EstimateJaccard(leftSignature, leftSignature) == 1.0);
        }
    }

    // 6) HyperLogLog
    {
        CHECK_SECTION("算法177 / HyperLogLog 基数估计");
        for (const auto& c : HllVCases)
        {
            Algorithms::HyperLogLogLite sketch(static_cast<SizeType>(c.registerBits));
            for (int i = 0; i < c.count; ++i) { sketch.Add(c.values[i]); }
            const Int64 estimate = sketch.Estimate();
            // HLL 是概率估计，小基数下误差可达 ±40%
            const Int64 low = static_cast<Int64>(c.expectedEstimate * 0.6);
            const Int64 high = static_cast<Int64>(c.expectedEstimate * 1.4) + 1;
            CHECK(estimate >= low && estimate <= high);
        }
        CHECK(Algorithms::HyperLogLogLite(4).RegisterCount() == 16);
        CHECK(Algorithms::HyperLogLogLite(0).RegisterCount() == 16);   // 下限钳制
    }
}
