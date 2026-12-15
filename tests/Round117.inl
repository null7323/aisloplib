// ============================================================================
//  第 117 轮：FM 索引（BWT + 前缀计数 + 采样后缀数组）
//  独立 oracle 见 tools/round117_oracle.py（纯 Python 重建 T$ 后缀数组与暴力枚举）。
// ============================================================================
#include "../ASL/Algorithms/FmIndex.h"
#include "../ASL/Algorithms/SuffixArray.h"

namespace Round117Detail
{
    /// <summary>暴力枚举全部起点，作为库结果的独立参照。</summary>
    [[nodiscard]] inline Collections::List<SizeType> BruteAll(const std::string& text,
                                                              const std::string& pattern)
    {
        Collections::List<SizeType> positions;
        const SizeType n = text.size();
        const SizeType m = pattern.size();
        if (m == 0)
        {
            for (SizeType index = 0; index < n; ++index)
            {
                positions.Add(index);
            }
            return positions;
        }
        if (m > n)
        {
            return positions;
        }
        for (SizeType index = 0; index + m <= n; ++index)
        {
            bool same = true;
            for (SizeType offset = 0; offset < m; ++offset)
            {
                if (text[index + offset] != pattern[offset])
                {
                    same = false;
                    break;
                }
            }
            if (same)
            {
                positions.Add(index);
            }
        }
        return positions;
    }

    [[nodiscard]] inline bool SamePositions(const Collections::List<SizeType>& left,
                                            const Collections::List<SizeType>& right)
    {
        if (left.Count() != right.Count())
        {
            return false;
        }
        for (SizeType index = 0; index < left.Count(); ++index)
        {
            if (left[index] != right[index])
            {
                return false;
            }
        }
        return true;
    }
} // namespace Round117Detail

void TestRound117()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    Collections::List<SizeType> positions;
    Collections::List<UInt32> bwt;

    // ---------------------------------------------------------------- 基本文本
    {
        CHECK_SECTION("算法117 / FM 索引基本计数");
        const std::string text = "banana";
        Algorithms::FmIndex index(StringView(text.c_str(), text.size()));
        CHECK(index.Size() == 6);
        CHECK(!index.IsEmpty());

        CHECK(index.Count(StringView("a", 1)) == 3);
        positions = index.Locate(StringView("a", 1));
        CHECK(positions.Count() == 3);
        CHECK(positions.Count() == 3 && positions[0] == 1 && positions[1] == 3 &&
              positions[2] == 5);
        CHECK(index.Count(StringView("ana", 3)) == 2);
        CHECK(index.Count(StringView("banana", 6)) == 1);
        CHECK(index.Count(StringView("bananax", 7)) == 0);
        CHECK(index.Count(StringView("zzz", 3)) == 0);
        CHECK(!index.Contains(StringView("zzz", 3)));
        CHECK(index.Contains(StringView("nan", 3)));

        // 空模式：在全部 n 个位置出现，这是最容易写错的一处
        CHECK(index.Count(StringView("", 0)) == 6);
        positions = index.Locate(StringView("", 0));
        CHECK(Round117Detail::SamePositions(positions, Round117Detail::BruteAll(text, "")));
    }

    // ------------------------------------------ 与后缀数组逐位交叉验证
    {
        CHECK_SECTION("算法117 / 与 SuffixArrayIndex 交叉验证");
        const std::string text = "abracadabra";
        Algorithms::FmIndex index(StringView(text.c_str(), text.size()));
        Algorithms::SuffixArrayIndex suffix(StringView(text.c_str(), text.size()));

        const char* probes[] = { "",    "a",    "b",     "r",    "ab",   "br",
                                 "ra",  "abr",  "bra",   "abra", "dabr", "zz",
                                 "cad", "abrab", "cada", "abracadabra" };
        SizeType mismatches = 0;
        for (const char* probe : probes)
        {
            StringView view(probe);
            const SizeType counted = index.Count(view);
            Collections::List<SizeType> located = index.Locate(view);
            Collections::List<SizeType> expected = suffix.FindAll(view);
            expected.Sort();
            if (counted != expected.Count() ||
                !Round117Detail::SamePositions(located, expected))
            {
                ++mismatches;
            }
        }
        CHECK(mismatches == 0);
    }

    // ------------------------------------- BWT 符号表与哨兵的唯一性
    {
        CHECK_SECTION("算法117 / BWT 哨兵唯一性");
        const std::string text = "mississippi";
        Algorithms::FmIndex index(StringView(text.c_str(), text.size()));
        bwt = index.BwtSymbols();
        CHECK(bwt.Count() == text.size() + 1);
        // 哨兵属于后缀 "$"（起点 n），它在排序矩阵里的行号取决于字典序，
        // 不能假定是第 0 行；这里只校验长度、唯一性与符号范围。

        SizeType sentinels = 0;
        SizeType outOfRange = 0;
        for (SizeType slot = 0; slot < bwt.Count(); ++slot)
        {
            if (bwt[slot] == Algorithms::FmIndex::SentinelSymbol)
            {
                ++sentinels;
            }
            if (bwt[slot] > 256)
            {
                ++outOfRange;
            }
        }
        CHECK(sentinels == 1);
        CHECK(outOfRange == 0);
    }

    // ------------------------------------- 采样率不影响任何结果
    {
        CHECK_SECTION("算法117 / 采样率无关性");
        const std::string text = "the quick brown fox jumps over the lazy dog";
        const SizeType rates[] = { 1, 2, 7, 32, 4096 };
        const char* probes[] = { "", "the", "o", "x", "quick", "dog", " ", "zz" };
        Algorithms::FmIndex reference(StringView(text.c_str(), text.size()), 1);

        SizeType mismatches = 0;
        for (SizeType rateIndex = 0; rateIndex < 5; ++rateIndex)
        {
            Algorithms::FmIndex sampled(StringView(text.c_str(), text.size()),
                                        rates[rateIndex]);
            if (sampled.SampleRate() != rates[rateIndex])
            {
                ++mismatches;
            }
            for (const char* probe : probes)
            {
                StringView view(probe);
                if (sampled.Count(view) != reference.Count(view) ||
                    !Round117Detail::SamePositions(sampled.Locate(view),
                                                   reference.Locate(view)))
                {
                    ++mismatches;
                }
            }
        }
        CHECK(mismatches == 0);

        // 步长为 0 要退回默认值，而不是除零
        Algorithms::FmIndex zeroRate(StringView(text.c_str(), text.size()), 0);
        CHECK(zeroRate.SampleRate() == Algorithms::FmIndex::DefaultSampleRate);
        CHECK(zeroRate.Count(StringView("the", 3)) == 2);
    }

    // ------------------------------------- 跨 128 位前缀块边界的文本
    {
        CHECK_SECTION("算法117 / 跨前缀块边界");
        std::string blocky;
        for (SizeType index2 = 0; index2 < 400; ++index2)
        {
            blocky.push_back(static_cast<char>('a' + (index2 * 7) % 5));
        }
        Algorithms::FmIndex index(StringView(blocky.c_str(), blocky.size()));

        SizeType mismatches = 0;
        for (char symbol = 'a'; symbol <= 'e'; ++symbol)
        {
            const std::string probe(1, symbol);
            StringView view(probe.c_str(), probe.size());
            if (index.Count(view) != Round117Detail::BruteAll(blocky, probe).Count())
            {
                ++mismatches;
            }
            if (!Round117Detail::SamePositions(index.Locate(view),
                                               Round117Detail::BruteAll(blocky, probe)))
            {
                ++mismatches;
            }
        }
        CHECK(mismatches == 0);

        SizeType longMismatches = 0;
        for (SizeType length = 1; length <= 12; ++length)
        {
            const std::string probe = blocky.substr(0, length);
            StringView view(probe.c_str(), probe.size());
            if (index.Count(view) != Round117Detail::BruteAll(blocky, probe).Count())
            {
                ++longMismatches;
            }
        }
        CHECK(longMismatches == 0);
    }

    // ------------------------------------- 全 256 字节值字母表
    {
        CHECK_SECTION("算法117 / 全 256 字节字母表");
        std::string wide;
        for (int value = 0; value < 256; ++value)
        {
            wide.push_back(static_cast<char>(value));
        }
        Algorithms::FmIndex index(StringView(wide.c_str(), wide.size()));
        CHECK(index.Size() == 256);

        SizeType mismatches = 0;
        for (int value = 0; value < 256; ++value)
        {
            const char probe = static_cast<char>(value);
            StringView view(&probe, 1);
            if (index.Count(view) != 1 || index.Locate(view).Count() != 1)
            {
                ++mismatches;
            }
        }
        CHECK(mismatches == 0);

        SizeType pairMismatches = 0;
        for (SizeType index2 = 0; index2 + 2 <= wide.size(); ++index2)
        {
            StringView view(wide.c_str() + index2, 2);
            if (index.Count(view) != 1)
            {
                ++pairMismatches;
            }
        }
        CHECK(pairMismatches == 0);
    }

    // ------------------------------------- 退化输入
    {
        CHECK_SECTION("算法117 / 退化输入");
        Algorithms::FmIndex emptyIndex;
        CHECK(emptyIndex.IsEmpty());
        CHECK(emptyIndex.Size() == 0);
        CHECK(emptyIndex.Count(StringView("a", 1)) == 0);
        CHECK(emptyIndex.Locate(StringView("a", 1)).IsEmpty());
        CHECK(!emptyIndex.Contains(StringView("", 0)));
        CHECK(emptyIndex.BwtSymbols().IsEmpty());

        // 单字符文本：哨兵与真实字节最容易混淆的规模
        Algorithms::FmIndex single(StringView("x", 1));
        CHECK(single.Size() == 1);
        CHECK(single.Count(StringView("x", 1)) == 1);
        positions = single.Locate(StringView("x", 1));
        CHECK(positions.Count() == 1 && positions[0] == 0);
        CHECK(single.Count(StringView("", 0)) == 1);
        CHECK(single.Count(StringView("y", 1)) == 0);

        // 全同字符：重复度最高，区间不收缩
        Algorithms::FmIndex repeated(StringView("aaaa", 4));
        CHECK(repeated.Count(StringView("a", 1)) == 4);
        CHECK(repeated.Count(StringView("aa", 2)) == 3);
        CHECK(repeated.Count(StringView("aaa", 3)) == 2);
        CHECK(repeated.Count(StringView("aaaa", 4)) == 1);
        CHECK(repeated.Count(StringView("aaaaa", 5)) == 0);

        // Clear 后必须完全回到空索引状态
        Algorithms::FmIndex cleared(StringView("banana", 6));
        cleared.Clear();
        CHECK(cleared.IsEmpty() && cleared.Size() == 0);
        CHECK(cleared.Count(StringView("a", 1)) == 0);
        CHECK(cleared.BwtSymbols().IsEmpty());

        // 重建（Build 覆盖）不得残留上一份文本
        Algorithms::FmIndex rebuilt(StringView("banana", 6));
        CHECK(rebuilt.Build(StringView("kiwi", 4)));
        CHECK(rebuilt.Size() == 4);
        CHECK(rebuilt.Count(StringView("a", 1)) == 0);
        CHECK(rebuilt.Count(StringView("kiwi", 4)) == 1);
    }

    // ------------------------------------- 统计字段
    {
        CHECK_SECTION("算法117 / 统计与空间估算");
        const std::string text = "the quick brown fox jumps over the lazy dog";
        Algorithms::FmIndex index(StringView(text.c_str(), text.size()));
        Algorithms::FmIndexStats stats = index.Stats();
        CHECK(stats.Length == text.size());
        CHECK(stats.SampleRate == Algorithms::FmIndex::DefaultSampleRate);
        CHECK(stats.AlphabetSize > 1 && stats.AlphabetSize <= text.size() + 1);
        CHECK(stats.SpaceBytes > 0);
    }
}
