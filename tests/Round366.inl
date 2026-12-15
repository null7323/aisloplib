// ============================================================================
//  第 366 批：Algorithms / Text 按族合并（23 → 5）
//  空间填充曲线 4、排序 6、哈希与基数估计 5、流式草图 3、字符转写 5。
//  另含一处真实修复：RadixSortLsd 传负数会越界，改为回退比较排序。
// ============================================================================
#include "../ASL/Algorithms/SpaceFilling.h"
#include "../ASL/Algorithms/Sorting.h"
#include "../ASL/Algorithms/Hashing.h"
#include "../ASL/Algorithms/StreamingSketches.h"
#include "../ASL/Text/Transliteration.h"

// 转发头必须仍可用
#include "../ASL/Algorithms/GrayCode.h"
#include "../ASL/Algorithms/ZOrderMorton.h"
#include "../ASL/Algorithms/MortonCode.h"
#include "../ASL/Algorithms/HilbertCurve.h"
#include "../ASL/Algorithms/RadixSortLsd.h"
#include "../ASL/Algorithms/RadixSort.h"
#include "../ASL/Algorithms/AdaptiveHeapSort.h"
#include "../ASL/Algorithms/TimSortLite.h"
#include "../ASL/Algorithms/IntroSortLite.h"
#include "../ASL/Algorithms/LinearSorts.h"
#include "../ASL/Algorithms/RendezvousHashing.h"
#include "../ASL/Algorithms/ConsistentHashing.h"
#include "../ASL/Algorithms/ZobristHash.h"
#include "../ASL/Algorithms/MinHash.h"
#include "../ASL/Algorithms/HyperLogLogLite.h"
#include "../ASL/Algorithms/ReservoirSampling.h"
#include "../ASL/Algorithms/MisraGries.h"
#include "../ASL/Algorithms/MedianStream.h"
#include "../ASL/Text/BraillePattern.h"
#include "../ASL/Text/CaesarCipher.h"
#include "../ASL/Text/MorseCode.h"
#include "../ASL/Text/RomanNumeral.h"
#include "../ASL/Text/Utf16Codec.h"

#include <algorithm>
#include <cstring>
#include <vector>

void TestRound366()
{
    using namespace ::ASL;

    CHECK_SECTION("本体366 / 空间填充曲线与位编码");
    {
        using namespace Algorithms;
        // 格雷码：已知前几项与往返
        CHECK(GrayCode::Encode(0) == 0u);
        CHECK(GrayCode::Encode(1) == 1u);
        CHECK(GrayCode::Encode(2) == 3u);
        CHECK(GrayCode::Encode(3) == 2u);
        for (UInt32 v = 0; v < 256; ++v)
        {
            CHECK(GrayCode::Decode(GrayCode::Encode(v)) == v);
        }
        CHECK(GrayCode::HammingDistance(0u, 7u) == 3);

        // Z-order 往返
        const UInt64 z = ZOrderMorton::Encode(3u, 5u);
        UInt32 zx = 0, zy = 0;
        ZOrderMorton::Decode(z, zx, zy);
        CHECK(zx == 3u && zy == 5u);

        // Morton 2D
        const UInt64 m = MortonCode::Encode2(7u, 9u);
        CHECK(MortonCode::Decode2X(m) == 7u);
        CHECK(MortonCode::Decode2Y(m) == 9u);

        // Hilbert：8×8 全部格点往返
        for (UInt32 hx = 0; hx < 8; ++hx)
        {
            for (UInt32 hy = 0; hy < 8; ++hy)
            {
                const UInt64 d = HilbertCurve::Encode(hx, hy, 3);
                UInt32 bx = 0, by = 0;
                HilbertCurve::Decode(d, 3, bx, by);
                CHECK(bx == hx && by == hy);
            }
        }
    }

    CHECK_SECTION("本体366 / 六种排序结果一致");
    {
        using namespace Algorithms;
        Int64 data[64];
        for (int i = 0; i < 64; ++i) { data[i] = (i * 37) % 61; }   // 非负
        Int64 expected[64];
        std::memcpy(expected, data, sizeof data);
        std::sort(expected, expected + 64);

        Int64 lsd[64], adaptive[64], tim[64], intro[64], radix[64];
        std::memcpy(lsd, data, sizeof data);
        RadixSortLsd::Sort(lsd, 64);
        std::memcpy(adaptive, data, sizeof data);
        AdaptiveHeapSort::Sort(adaptive, 64);
        std::memcpy(tim, data, sizeof data);
        TimSortLite::Sort(tim, 64);
        std::memcpy(intro, data, sizeof data);
        IntroSortLite::Sort(intro, 64);
        std::memcpy(radix, data, sizeof data);
        RadixSorting::Sort(radix, radix + 64);
        for (int i = 0; i < 64; ++i)
        {
            CHECK(lsd[i] == expected[i]);
            CHECK(adaptive[i] == expected[i]);
            CHECK(tim[i] == expected[i]);
            CHECK(intro[i] == expected[i]);
            CHECK(radix[i] == expected[i]);
        }

        // 线性排序
        const Int32 small[8] = {5, 3, 5, 1, 9, 0, 3, 7};
        Int32 counted[8] = {};
        CHECK(LinearSorts::CountingSort(small, 8, counted, 0, 9));
        const Int32 expectedSmall[8] = {0, 1, 3, 3, 5, 5, 7, 9};
        for (int i = 0; i < 8; ++i) { CHECK(counted[i] == expectedSmall[i]); }

        // 负数：文档约定非负，但必须不崩（内部回退比较排序）
        Int64 negatives[5] = {3, -1, 2, -5, 0};
        RadixSortLsd::Sort(negatives, 5);
        const Int64 expectedNegatives[5] = {-5, -1, 0, 2, 3};
        for (int i = 0; i < 5; ++i) { CHECK(negatives[i] == expectedNegatives[i]); }
    }

    CHECK_SECTION("本体366 / 哈希与基数估计");
    {
        using namespace Algorithms;
        // Rendezvous：同 key 稳定落在同一节点
        Int32 first = -1;
        CHECK(RendezvousHashing::Lookup(1234, 5, first));
        CHECK(first >= 0 && first < 5);
        Int32 again = -1;
        CHECK(RendezvousHashing::Lookup(1234, 5, again));
        CHECK(again == first);

        // Zobrist：合并后可移除回原值
        const UInt64 key = ZobristHash::Key(1, 2, 0x1234u);
        const UInt64 state = ZobristHash::Combine(0, key);
        CHECK(ZobristHash::Remove(state, key) == 0u);
        CHECK(ZobristHash::Mix(1) != ZobristHash::Mix(2));

        // MinHash：估计值应接近精确 Jaccard（64 个哈希，容差放宽）
        const std::vector<Int64> left{1, 2, 3, 4, 5};
        const std::vector<Int64> right{4, 5, 6, 7};
        std::vector<UInt32> leftSignature(64), rightSignature(64);
        // 全限定：ASL::Mathematics 也有一个 MinHash，两者都在作用域内
        Algorithms::MinHash::ComputeSignature(left, 64, leftSignature);
        Algorithms::MinHash::ComputeSignature(right, 64, rightSignature);
        const double estimate =
            Algorithms::MinHash::EstimateJaccard(leftSignature, rightSignature);
        const SizeType intersection = Algorithms::MinHash::ExactIntersection(left, right);
        const double exact = static_cast<double>(intersection)
            / static_cast<double>(left.size() + right.size() - intersection);
        CHECK(estimate > exact - 0.3 && estimate < exact + 0.3);

        // HyperLogLog：量级正确即可（8 位索引对 2000 元素偏差较大）
        HyperLogLogLite hll(8);
        for (Int64 i = 0; i < 2000; ++i) { hll.Add(i); }
        const SizeType estimated = hll.Estimate();
        CHECK(estimated > 1000 && estimated < 4000);
    }

    CHECK_SECTION("本体366 / 流式草图");
    {
        using namespace Algorithms;
        // 蓄水池：容量与计数
        ReservoirSampling reservoir(10, 12345u);
        for (Int64 i = 0; i < 1000; ++i) { reservoir.Add(i); }
        CHECK(reservoir.Count() == 10);
        CHECK(reservoir.Seen() == 1000);
        for (const Int64 sample : reservoir.Samples())
        {
            CHECK(sample >= 0 && sample < 1000);
        }

        // Misra-Gries：重元素被保留
        MisraGries<int> heavyHitters(4);
        for (int i = 0; i < 100; ++i) { heavyHitters.Add(7); }
        for (int i = 0; i < 50; ++i) { heavyHitters.Add(9); }
        for (int i = 0; i < 10; ++i) { heavyHitters.Add(11); }
        CHECK(heavyHitters.Estimate(7) > 0);
        CHECK(heavyHitters.Capacity() == 4);
        CHECK(heavyHitters.Seen() == 160);

        // 中位数：奇偶两种
        MedianStream median;
        median.Add(5);
        median.Add(1);
        median.Add(3);
        Float64 value = 0;
        CHECK(median.Median(value));
        CHECK(value == 3.0);
        median.Add(7);
        CHECK(median.Median(value));
        CHECK(value == 4.0);
        CHECK(median.Size() == 4);
    }

    CHECK_SECTION("本体366 / 字符转写与编码");
    {
        using namespace Text;
        // 盲文
        const Int32 dots = BraillePattern::Encode('a');
        CHECK(BraillePattern::Decode(dots) == 'a');
        CHECK(BraillePattern::IsEmpty(0));

        // 凯撒
        CHECK(CaesarCipher::Apply(StringView("abc"), 1) == String("bcd"));
        CHECK(CaesarCipher::Apply(StringView("abc"), -1) == String("zab"));
        CHECK(CaesarCipher::Rot13(StringView("Hello")) == String("Uryyb"));
        CHECK(CaesarCipher::Rot13(CaesarCipher::Rot13(StringView("Hello")))
              == String("Hello"));

        // 摩尔斯
        CHECK(MorseCode::Encode(StringView("SOS")) == String("... --- ..."));
        CHECK(MorseCode::Decode(StringView("... --- ...")) == String("SOS"));

        // 罗马数字：宽松解析 vs 规范校验
        CHECK(RomanNumeral::ToRoman(1994) == String("MCMXCIV"));
        CHECK(RomanNumeral::ToRoman(1) == String("I"));
        CHECK(RomanNumeral::ToRoman(3999) == String("MMMCMXCIX"));
        Int32 parsed = 0;
        CHECK(RomanNumeral::TryParse(StringView("MCMXCIV"), parsed));
        CHECK(parsed == 1994);
        CHECK(RomanNumeral::TryParse(StringView("IIII"), parsed) && parsed == 4);
        CHECK(!RomanNumeral::TryParseCanonical(StringView("IIII"), parsed));
        CHECK(RomanNumeral::TryParseCanonical(StringView("MCMXCIV"), parsed));
        CHECK(parsed == 1994);

        // UTF-16：补充平面需要代理对
        UInt16 words[2] = {};
        const SizeType written = Utf16Codec::Encode(0x1F600u, words);
        CHECK(written == 2);
        UInt32 codePoint = 0;
        SizeType consumed = 0;
        CHECK(Utf16Codec::Decode(words, 2, consumed, codePoint));
        CHECK(codePoint == 0x1F600u);
        CHECK(consumed == 2);
        // BMP 字符只占一个单元
        CHECK(Utf16Codec::Encode(0x4E2Du, words) == 1);
        CHECK(words[0] == 0x4E2Du);
    }

    CHECK_SECTION("本体366 / 合并后的边界");
    {
        // 空输入不崩
        Algorithms::RadixSortLsd::Sort(nullptr, 0);
        Int64 single[1] = {5};
        Algorithms::RadixSortLsd::Sort(single, 1);
        CHECK(single[0] == 5);

        Algorithms::MedianStream empty;
        Float64 value = 9.0;
        CHECK(!empty.Median(value));
        CHECK(value == 9.0);
        CHECK(empty.Empty());

        Int32 node = -1;
        CHECK(!Algorithms::RendezvousHashing::Lookup(1, 0, node));

        UInt16 words[1] = {0};
        UInt32 codePoint = 0;
        SizeType consumed = 0;
        CHECK(!Text::Utf16Codec::Decode(words, 0, consumed, codePoint));
    }
}
