#include "../ASL/Algorithms/MetricIndex.h"
#include "../ASL/Text/StringSimilarity.h"
#include <cstdio>
#include <cmath>

namespace Round114Detail
{
    /// <summary>词表 + 编辑距离度量。放在命名空间作用域，lambda 无需捕获。</summary>
    struct Words final
    {
        Collections::List<String> Items;

        explicit Words(const char* const* seeds, SizeType count)
        {
            for (SizeType index = 0; index < count; ++index)
            {
                Items.Add(String(seeds[index]));
            }
        }

        [[nodiscard]] SizeType Distance(SizeType a, SizeType b) const
        {
            return Text::StringSimilarity::Levenshtein(
                StringView(Items[a].CStr(), Items[a].Length()),
                StringView(Items[b].CStr(), Items[b].Length()));
        }
    };

    /// <summary>30 个近形词，用编辑距离度量。</summary>
    inline Words& Table()
    {
        static Words table(nullptr, 0);
        static bool initialized = false;
        if (!initialized)
        {
            const char* seeds[] = {
                "kitten", "sitting", "bitten", "written", "kittenx", "mitten",
                "bitter", "better", "batter", "bottle", "cattle", "rattle",
                "apple", "apply", "ample", "amble", "ampler", "simpler",
                "flower", "flour", "floor", "flood", "blood", "brood",
                "night", "knight", "light", "slight", "flight", "fright"
            };
            table = Words(seeds, 30);
            initialized = true;
        }
        return table;
    }
} // namespace Round114Detail

// 第 114 轮测试区：度量空间索引（BK 树 / VP 树 / 覆盖树）
void TestRound114()
{
    using namespace ASL;
    using namespace ASL::Algorithms;

    // 词表绑成局部引用，lambda 捕获这个引用即可（静态存储期对象无法被捕获）。
    Round114Detail::Words& words = Round114Detail::Table();
    const SizeType wordCount = words.Items.Count();

    // 朴素穷举（oracle）
    struct Brute final
    {
        static void Range(const Round114Detail::Words& source, SizeType count, SizeType center,
                          SizeType radius, Collections::List<MetricHit>& hits)
        {
            hits.Clear();
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType distance = source.Distance(center, index);
                if (distance > radius) { continue; }
                MetricHit hit;
                hit.Index = index;
                hit.Distance = distance;
                hits.Add(hit);
            }
            // 选择排序（距离升序、下标升序）
            for (SizeType i = 0; i < hits.Count(); ++i)
            {
                SizeType best = i;
                for (SizeType j = i + 1; j < hits.Count(); ++j)
                {
                    const bool better =
                        (hits[j].Distance < hits[best].Distance) ||
                        (hits[j].Distance == hits[best].Distance &&
                         hits[j].Index < hits[best].Index);
                    if (better) { best = j; }
                }
                if (best != i)
                {
                    const MetricHit swap = hits[i];
                    hits[i] = hits[best];
                    hits[best] = swap;
                }
            }
        }

        static bool Same(const Collections::List<MetricHit>& lhs,
                         const Collections::List<MetricHit>& rhs)
        {
            if (lhs.Count() != rhs.Count()) { return false; }
            for (SizeType index = 0; index < lhs.Count(); ++index)
            {
                if (lhs[index].Index != rhs[index].Index) { return false; }
                if (lhs[index].Distance != rhs[index].Distance) { return false; }
            }
            return true;
        }
    };

    // ---------------------------------------------------------------- 三棵树
    {
        CHECK_SECTION("Algorithms114 / metric index: BK, VP and cover trees match brute force");

        BkTree bk([&words](SizeType a, SizeType b) { return words.Distance(a, b); });
        for (SizeType index = 0; index < wordCount; ++index)
        {
            CHECK(bk.Insert(index));
        }
        CHECK(bk.Count() == wordCount);
        CHECK(!bk.IsEmpty());

        VpTree vp([&words](SizeType a, SizeType b) { return words.Distance(a, b); });
        Collections::List<SizeType> all;
        for (SizeType index = 0; index < wordCount; ++index) { all.Add(index); }
        CHECK(vp.Build(all));
        CHECK(vp.Count() == wordCount);

        CoverTree cover([&words](SizeType a, SizeType b) { return words.Distance(a, b); });
        for (SizeType index = 0; index < wordCount; ++index)
        {
            CHECK(cover.Insert(index));
        }
        CHECK(cover.Count() == wordCount);

        // 三者的树高必须 > 1：等于 1 意味着所有元素都挂在根上、从未嵌套，
        // 查询会退化成「整棵树扫一遍」。
        // 这条是第 114 轮修掉的缺陷：旧覆盖树插入把 bestParent 停在根上，
        // 30 个元素里只有 1 个可达，height 恒为 1。
        CHECK(bk.Stats().Height > 1);
        CHECK(vp.Stats().Height > 1);
        CHECK(cover.Stats().Height > 1);
        CHECK(bk.Stats().NodeCount == wordCount);
        CHECK(vp.Stats().NodeCount == wordCount);
        CHECK(cover.Stats().NodeCount == wordCount);

        // 全部 (center, radius) 与全部 top-k 必须与穷举逐位一致
        SizeType rangeChecks = 0;
        SizeType neighbourChecks = 0;
        for (SizeType center = 0; center < wordCount; ++center)
        {
            for (SizeType radius = 0; radius <= 8; ++radius)
            {
                Collections::List<MetricHit> expected;
                Brute::Range(words, wordCount, center, radius, expected);

                CHECK(Brute::Same(bk.SearchRange(center, radius), expected));
                CHECK(Brute::Same(vp.SearchRange(center, radius), expected));
                CHECK(Brute::Same(cover.SearchRange(center, radius), expected));
                ++rangeChecks;
            }

            for (SizeType k = 1; k <= 6; ++k)
            {
                Collections::List<MetricHit> expected;
                Brute::Range(words, wordCount, center, 1000, expected);
                while (expected.Count() > k) { expected.RemoveAt(static_cast<Int32>(expected.Count() - 1)); }

                CHECK(Brute::Same(bk.Nearest(center, k), expected));
                CHECK(Brute::Same(vp.Nearest(center, k), expected));
                CHECK(Brute::Same(cover.Nearest(center, k), expected));
                ++neighbourChecks;
            }
        }
        CHECK(rangeChecks == wordCount * 9);
        CHECK(neighbourChecks == wordCount * 6);

        // 「kit*en」这一族的半径 2 查询必须至少命中几个词
        const Collections::List<MetricHit> nearKitten = bk.SearchRange(0, 2);
        CHECK(!nearKitten.IsEmpty());
        CHECK(nearKitten[0].Index == 0);
        CHECK(nearKitten[0].Distance == 0);
    }

    // ---------------------------------------------------------------- 剪枝
    {
        CHECK_SECTION("Algorithms114 / metric index: all three structures prune");

        // 距离调用次数必须严格少于穷举（穷举是 wordCount 次）
        struct Counter final
        {
            SizeType Calls = 0;
        };
        Counter counter;

        BkTree probe([&words, &counter](SizeType a, SizeType b)
        {
            ++counter.Calls;
            return words.Distance(a, b);
        });
        for (SizeType index = 0; index < wordCount; ++index) { probe.Insert(index); }

        const SizeType insertCalls = counter.Calls;
        CHECK(insertCalls > 0);

        counter.Calls = 0;
        (void)probe.SearchRange(0, 2);
        const SizeType bkQueryCalls = counter.Calls;
        CHECK(bkQueryCalls > 0);
        CHECK(bkQueryCalls < wordCount);

        Counter vpCounter;
        VpTree vpProbe([&words, &vpCounter](SizeType a, SizeType b)
        {
            ++vpCounter.Calls;
            return words.Distance(a, b);
        });
        Collections::List<SizeType> all;
        for (SizeType index = 0; index < wordCount; ++index) { all.Add(index); }
        CHECK(vpProbe.Build(all));
        vpCounter.Calls = 0;
        (void)vpProbe.SearchRange(0, 2);
        CHECK(vpCounter.Calls > 0);
        CHECK(vpCounter.Calls < wordCount);

        Counter coverCounter;
        CoverTree coverProbe([&words, &coverCounter](SizeType a, SizeType b)
        {
            ++coverCounter.Calls;
            return words.Distance(a, b);
        });
        for (SizeType index = 0; index < wordCount; ++index) { coverProbe.Insert(index); }
        coverCounter.Calls = 0;
        (void)coverProbe.SearchRange(0, 2);
        CHECK(coverCounter.Calls > 0);
        CHECK(coverCounter.Calls < wordCount);
    }

    // ---------------------------------------------------------------- 汉明距离
    {
        CHECK_SECTION("Algorithms114 / metric index: Hamming distance on binary codes");

        // 32 位随机码；汉明距离下大量「同距离」，考验排序的（距离，下标）定序
        Collections::List<Collections::List<UInt8>> codes;
        UInt64 state = 0x5EED1091ULL;
        const SizeType codeCount = 32, codeBits = 32;
        for (SizeType index = 0; index < codeCount; ++index)
        {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            Collections::List<UInt8> code;
            code.Resize(codeBits, 0);
            for (SizeType bit = 0; bit < codeBits; ++bit)
            {
                code[bit] = static_cast<UInt8>((state >> (bit % 64)) & 1ULL);
            }
            codes.Add(code);
        }

        struct Hamming final
        {
            static SizeType Between(const Collections::List<Collections::List<UInt8>>& source,
                                    SizeType a, SizeType b)
            {
                const auto& x = source[a];
                const auto& y = source[b];
                SizeType total = 0;
                const SizeType limit = x.Count() < y.Count() ? x.Count() : y.Count();
                for (SizeType index = 0; index < limit; ++index)
                {
                    if (x[index] != y[index]) { ++total; }
                }
                return total;
            }
        };

        BkTree bk([&codes](SizeType a, SizeType b)
        {
            return Hamming::Between(codes, a, b);
        });
        for (SizeType index = 0; index < codeCount; ++index) { CHECK(bk.Insert(index)); }

        VpTree vp([&codes](SizeType a, SizeType b)
        {
            return Hamming::Between(codes, a, b);
        });
        Collections::List<SizeType> all;
        for (SizeType index = 0; index < codeCount; ++index) { all.Add(index); }
        CHECK(vp.Build(all));

        CoverTree cover([&codes](SizeType a, SizeType b)
        {
            return Hamming::Between(codes, a, b);
        });
        for (SizeType index = 0; index < codeCount; ++index) { CHECK(cover.Insert(index)); }

        SizeType mismatches = 0;
        for (SizeType center = 0; center < codeCount; ++center)
        {
            for (SizeType radius = 0; radius <= 30; ++radius)
            {
                Collections::List<MetricHit> expected;
                expected.Clear();
                for (SizeType index = 0; index < codeCount; ++index)
                {
                    const SizeType distance = Hamming::Between(codes, center, index);
                    if (distance > radius) { continue; }
                    MetricHit hit;
                    hit.Index = index;
                    hit.Distance = distance;
                    expected.Add(hit);
                }
                for (SizeType i = 0; i < expected.Count(); ++i)
                {
                    SizeType best = i;
                    for (SizeType j = i + 1; j < expected.Count(); ++j)
                    {
                        const bool better =
                            (expected[j].Distance < expected[best].Distance) ||
                            (expected[j].Distance == expected[best].Distance &&
                             expected[j].Index < expected[best].Index);
                        if (better) { best = j; }
                    }
                    if (best != i)
                    {
                        const MetricHit swap = expected[i];
                        expected[i] = expected[best];
                        expected[best] = swap;
                    }
                }

                if (!Brute::Same(bk.SearchRange(center, radius), expected)) { ++mismatches; }
                if (!Brute::Same(vp.SearchRange(center, radius), expected)) { ++mismatches; }
                if (!Brute::Same(cover.SearchRange(center, radius), expected)) { ++mismatches; }
            }

            for (SizeType k = 1; k <= 8; ++k)
            {
                Collections::List<MetricHit> expected;
                expected.Clear();
                for (SizeType index = 0; index < codeCount; ++index)
                {
                    MetricHit hit;
                    hit.Index = index;
                    hit.Distance = Hamming::Between(codes, center, index);
                    expected.Add(hit);
                }
                for (SizeType i = 0; i < expected.Count(); ++i)
                {
                    SizeType best = i;
                    for (SizeType j = i + 1; j < expected.Count(); ++j)
                    {
                        const bool better =
                            (expected[j].Distance < expected[best].Distance) ||
                            (expected[j].Distance == expected[best].Distance &&
                             expected[j].Index < expected[best].Index);
                        if (better) { best = j; }
                    }
                    if (best != i)
                    {
                        const MetricHit swap = expected[i];
                        expected[i] = expected[best];
                        expected[best] = swap;
                    }
                }
                while (expected.Count() > k) { expected.RemoveAt(static_cast<Int32>(expected.Count() - 1)); }

                if (!Brute::Same(bk.Nearest(center, k), expected)) { ++mismatches; }
                if (!Brute::Same(vp.Nearest(center, k), expected)) { ++mismatches; }
                if (!Brute::Same(cover.Nearest(center, k), expected)) { ++mismatches; }
            }
        }
        // 1488 次半径查询 + 256 次 top-k，三棵树 → 一次都不能错
        CHECK(mismatches == 0);
    }

    // ---------------------------------------------------------------- 退化输入
    {
        CHECK_SECTION("Algorithms114 / metric index: degenerate inputs");

        auto distance = [&words](SizeType a, SizeType b) { return words.Distance(a, b); };

        BkTree emptyTree(distance);
        CHECK(emptyTree.IsEmpty());
        CHECK(emptyTree.SearchRange(0, 5).IsEmpty());
        CHECK(emptyTree.Nearest(0, 3).IsEmpty());
        CHECK(emptyTree.Stats().Height == 0);

        // 空距离函数：插入必须被拒，而不是崩在 std::bad_function_call
        // 花括号初始化：圆括号在这里会被解析成「函数声明」(most vexing parse)。
        BkTree nullTree{BkTree::DistanceFunction{}};
        CHECK(!nullTree.Insert(0));
        CHECK(nullTree.SearchRange(0, 1).IsEmpty());
        CHECK(nullTree.Nearest(0, 1).IsEmpty());

        // 同一下标重复插入必须被拒（命中排序依赖下标唯一）
        BkTree duplicate(distance);
        CHECK(duplicate.Insert(0));
        CHECK(!duplicate.Insert(0));
        CHECK(duplicate.Count() == 1);

        VpTree emptyVp(distance);
        Collections::List<SizeType> none;
        CHECK(!emptyVp.Build(none));
        CHECK(emptyVp.IsEmpty());
        CHECK(emptyVp.Nearest(0, 2).IsEmpty());

        CoverTree emptyCover(distance);
        CHECK(emptyCover.IsEmpty());
        CHECK(emptyCover.SearchRange(0, 3).IsEmpty());

        // k = 0 必须返回空（三种结构一致）
        BkTree probe(distance);
        for (SizeType index = 0; index < wordCount; ++index) { probe.Insert(index); }
        VpTree probeVp(distance);
        Collections::List<SizeType> all;
        for (SizeType index = 0; index < wordCount; ++index) { all.Add(index); }
        probeVp.Build(all);
        CoverTree probeCover(distance);
        for (SizeType index = 0; index < wordCount; ++index) { probeCover.Insert(index); }

        CHECK(probe.Nearest(0, 0).IsEmpty());
        CHECK(probeVp.Nearest(0, 0).IsEmpty());
        CHECK(probeCover.Nearest(0, 0).IsEmpty());

        // k 超过元素数：返回全部
        CHECK(probe.Nearest(0, 10000).Count() == wordCount);
        CHECK(probeVp.Nearest(0, 10000).Count() == wordCount);
        CHECK(probeCover.Nearest(0, 10000).Count() == wordCount);

        // 半径 0：只有自身（词表里没有重复词）
        const Collections::List<MetricHit> self = probe.SearchRange(0, 0);
        CHECK(self.Count() == 1);
        CHECK(self[0].Index == 0);
        CHECK(self[0].Distance == 0);

        // 半径足够大：全部元素
        CHECK(probe.SearchRange(0, 1000).Count() == wordCount);

        // Clear 之后必须回到空状态
        probe.Clear();
        CHECK(probe.IsEmpty());
        CHECK(probe.SearchRange(0, 10).IsEmpty());
        CHECK(probe.Stats().NodeCount == 0);
    }
}
