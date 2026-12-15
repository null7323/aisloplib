// ============================================================================
//  tests/BoostContainersStressTest.cpp
//  Boost 风格容器的随机压力测试：与 std::vector / std::deque 对照，
//  并在 ASAN/UBSAN 下运行以捕捉越界、重复释放、野指针、对象生命周期错误。
//
//  编译（clang + MSVC 头文件）：
//      clang -std=c++20 -O1 -g -fsanitize=address,undefined \
//            -I. -I<msvc include> --rtlib=compiler-rt \
//            -o build/BoostContainersStressTest.exe tests/BoostContainersStressTest.cpp
// ============================================================================

#include "../ASL/ASL.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace ASL;
using namespace ASL::Collections;

static int g_failures = 0;

static void Expect(bool condition, const char* what, int step)
{
    if (!condition)
    {
        ++g_failures;
        std::printf("FAIL step=%d %s\n", step, what);
    }
}

int main()
{
    std::mt19937 rng(20261106);

    // ------------------------------------------------------------------
    // CircularBuffer：与有界 std::deque 对照（含 String 这种非平凡类型）
    // ------------------------------------------------------------------
    {
        constexpr SizeType Capacity = 7;
        CircularBuffer<String> ring(Capacity);
        std::deque<std::string> reference;

        for (int step = 0; step < 20000; ++step)
        {
            const int action = static_cast<int>(rng() % 6);
            const std::string value = std::to_string(rng() % 1000);
            switch (action)
            {
            case 0:
                ring.PushBack(String(value.c_str()));
                reference.push_back(value);
                while (reference.size() > Capacity) { reference.pop_front(); }
                break;
            case 1:
                ring.PushFront(String(value.c_str()));
                reference.push_front(value);
                while (reference.size() > Capacity) { reference.pop_back(); }
                break;
            case 2:
                if (!reference.empty()) { ring.PopFront(); reference.pop_front(); }
                break;
            case 3:
                if (!reference.empty()) { ring.PopBack(); reference.pop_back(); }
                break;
            case 4:
            {
                const SizeType rotateBy = rng() % 8;
                ring.Rotate(rotateBy);
                if (!reference.empty())
                {
                    const SizeType shift = rotateBy % reference.size();
                    for (SizeType i = 0; i < shift; ++i)
                    {
                        reference.push_back(reference.front());
                        reference.pop_front();
                    }
                }
                break;
            }
            default:
                break;
            }

            Expect(ring.Count() == reference.size(), "CircularBuffer count", step);
            bool equal = true;
            for (SizeType i = 0; i < ring.Count(); ++i)
            {
                equal = equal && std::string(ring[i].CStr()) == reference[i];
            }
            Expect(equal, "CircularBuffer content", step);
            Expect(ring.Count() <= Capacity, "CircularBuffer capacity", step);
        }

        CircularBuffer<String> copy(ring);
        Expect(copy.Count() == ring.Count(), "CircularBuffer copy count", 0);
        (void)copy.Linearize();
        Expect(copy.IsLinearized(), "CircularBuffer linearize", 0);
        CircularBuffer<String> moved(std::move(copy));
        Expect(moved.Count() == ring.Count(), "CircularBuffer move count", 0);
        copy = moved;
        Expect(copy.Count() == moved.Count(), "CircularBuffer assign", 0);
        moved.SetCapacity(3);
        Expect(moved.Capacity() == 3 && moved.Count() <= 3, "CircularBuffer set_capacity", 0);
    }

    // ------------------------------------------------------------------
    // SmallVector：内联 → 堆 → 拷贝/移动，与 std::vector<String> 对照
    // ------------------------------------------------------------------
    {
        SmallVector<String, 4> subject;
        std::vector<std::string> reference;
        for (int step = 0; step < 12000; ++step)
        {
            const int action = static_cast<int>(rng() % 4);
            const std::string value = std::to_string(rng() % 100000);
            if (action == 0 || reference.empty())
            {
                subject.PushBack(String(value.c_str()));
                reference.push_back(value);
            }
            else if (action == 1)
            {
                subject.PopBack();
                reference.pop_back();
            }
            else if (action == 2)
            {
                SmallVector<String, 4> copy(subject);
                Expect(copy.Count() == reference.size(), "SmallVector copy count", step);
                bool equal = true;
                for (SizeType i = 0; i < copy.Count(); ++i)
                {
                    equal = equal && std::string(copy[i].CStr()) == reference[i];
                }
                Expect(equal, "SmallVector copy content", step);
            }
            else
            {
                subject.Reserve(reference.size() + static_cast<SizeType>(rng() % 16));
            }
            Expect(subject.Count() == reference.size(), "SmallVector count", step);
            if (step % 97 == 0)
            {
                bool equal = true;
                for (SizeType i = 0; i < subject.Count(); ++i)
                {
                    equal = equal && std::string(subject[i].CStr()) == reference[i];
                }
                Expect(equal, "SmallVector content", step);
            }
        }
        SmallVector<String, 4> assigned;
        assigned = subject;
        Expect(assigned.Count() == subject.Count(), "SmallVector assign count", 0);
        SmallVector<String, 4> moved(std::move(assigned));
        Expect(moved.Count() == subject.Count(), "SmallVector move count", 0);
    }

    // ------------------------------------------------------------------
    // StaticVector：固定容量、Resize、PopBack
    // ------------------------------------------------------------------
    {
        StaticVector<Int32, 16> subject;
        std::vector<Int32> reference;
        for (int step = 0; step < 8000; ++step)
        {
            const int action = static_cast<int>(rng() % 3);
            if (action == 0 && subject.Count() < 16)
            {
                const Int32 value = static_cast<Int32>(rng() % 1000);
                subject.PushBack(value);
                reference.push_back(value);
            }
            else if (action == 1 && !subject.IsEmpty())
            {
                subject.PopBack();
                reference.pop_back();
            }
            else
            {
                const SizeType newCount = rng() % 17;
                subject.Resize(newCount);
                reference.resize(newCount, 0);
            }
            Expect(subject.Count() == reference.size(), "StaticVector count", step);
            bool equal = true;
            for (SizeType i = 0; i < subject.Count(); ++i)
            {
                equal = equal && subject[i] == reference[i];
            }
            Expect(equal, "StaticVector content", step);
        }
    }

    // ------------------------------------------------------------------
    // Rational / StringAlgorithms / Guid：随机往返
    // ------------------------------------------------------------------
    {
        for (int step = 0; step < 6000; ++step)
        {
            const Int64 numerator = static_cast<Int64>(rng() % 2001) - 1000;
            const Int64 denominator = static_cast<Int64>(rng() % 99) + 1;
            Mathematics::Rational<Int64> value(numerator, denominator);
            const double expected = static_cast<double>(numerator) /
                                    static_cast<double>(denominator);
            Expect(value.ToDouble() == expected, "Rational ToDouble", step);
            if (!value.IsZero())
            {
                const double reciprocalExpected = 1.0 / expected;
                const double reciprocalActual = value.Reciprocal().ToDouble();
                Expect(std::fabs(reciprocalActual - reciprocalExpected)
                       <= 1e-12 * std::fabs(reciprocalExpected),
                       "Rational Reciprocal", step);
            }
            Expect(value.Abs().Numerator() >= 0, "Rational Abs", step);

            const String text = value.ToString();
            Expect(text.Length() != 0, "Rational ToString", step);

            // Guid 五种格式往返
            const Runtime::Guid guid = Runtime::Guid::NewGuid();
            for (char format : { 'D', 'N', 'B', 'P', 'X' })
            {
                const String formatted = guid.ToString(format);
                Runtime::Guid restored;
                const bool ok = Runtime::Guid::TryParseExact(
                    StringView(formatted), StringView(&format, 1), restored);
                Expect(ok && restored == guid, "Guid format round-trip", step);
            }
            const Collections::List<Byte> bytes = guid.ToByteArray();
            Expect(Runtime::Guid(Span<const Byte>(bytes.Data(), bytes.Count())) == guid,
                   "Guid bytes round-trip", step);
        }
    }

    // ------------------------------------------------------------------
    // StringAlgorithms：随机替换/切分，与 std::string 对照
    // ------------------------------------------------------------------
    {
        for (int step = 0; step < 6000; ++step)
        {
            std::string source;
            const SizeType length = rng() % 40;
            for (SizeType i = 0; i < length; ++i)
            {
                source.push_back(static_cast<char>('a' + rng() % 6));
            }
            std::string expected = source;
            const std::string from = "ab";
            const std::string to = "XYZ";
            SizeType position = 0;
            while ((position = expected.find(from, position)) != std::string::npos)
            {
                expected.replace(position, from.size(), to);
                position += to.size();
            }
            const String actual = Text::StringAlgorithms::ReplaceAllCopy(
                StringView(source.data(), source.size()), "ab", "XYZ");
            Expect(std::string(actual.CStr()) == expected, "ReplaceAllCopy", step);

            const auto parts = Text::StringAlgorithms::Split(
                StringView(source.data(), source.size()), 'a');
            Expect(parts.Count() >= 1, "Split", step);
            const String joined = Text::StringAlgorithms::Join("a", parts);
            Expect(std::string(joined.CStr()) == source, "Split/Join round-trip", step);
        }
    }

    // ------------------------------------------------------------------
    // 第二批 Boost 风格模块：与 std::set / std::map / std::vector<bool> 对照
    // ------------------------------------------------------------------
    {
        // DynamicBitset
        constexpr SizeType BitCount = 37;
        DynamicBitset bits(BitCount, false);
        std::vector<bool> reference(BitCount, false);
        for (int step = 0; step < 12000; ++step)
        {
            const SizeType index = rng() % BitCount;
            switch (rng() % 4)
            {
            case 0: bits.Set(index, true);  reference[index] = true;  break;
            case 1: bits.Reset(index);     reference[index] = false; break;
            case 2: bits.Flip(index);      reference[index] = !reference[index]; break;
            default:
            {
                const SizeType shift = 1 + rng() % (BitCount + 2);
                if (rng() % 2 == 0)
                {
                    bits <<= shift;
                    for (SizeType i = BitCount; i-- > 0;)
                    {
                        reference[i] = (i >= shift) && reference[i - shift];
                    }
                }
                else
                {
                    bits >>= shift;
                    for (SizeType i = 0; i < BitCount; ++i)
                    {
                        reference[i] = (i + shift < BitCount) && reference[i + shift];
                    }
                }
                break;
            }
            }
            bool same = true;
            SizeType ones = 0;
            for (SizeType i = 0; i < BitCount; ++i)
            {
                if (bits.Test(i) != reference[i]) { same = false; }
                if (reference[i]) { ++ones; }
            }
            Expect(same, "DynamicBitset bits", step);
            Expect(bits.CountOnes() == ones, "DynamicBitset popcount", step);
            Expect(bits.ToString().Length() == BitCount, "DynamicBitset ToString", step);
        }

        // FlatSet
        FlatSet<Int32> flat;
        std::set<int> referenceSet;
        for (int step = 0; step < 12000; ++step)
        {
            const Int32 value = static_cast<Int32>(rng() % 200);
            if (rng() % 3 == 0)
            {
                Expect(flat.Remove(value) == (referenceSet.erase(value) != 0),
                       "FlatSet Remove", step);
            }
            else
            {
                Expect(flat.Add(value) == referenceSet.insert(value).second,
                       "FlatSet Add", step);
            }
            Expect(flat.Count() == referenceSet.size(), "FlatSet Count", step);
            SizeType index = 0;
            bool same = true;
            for (int item : referenceSet)
            {
                if (index >= flat.Count() || flat[index] != item) { same = false; break; }
                ++index;
            }
            Expect(same, "FlatSet sorted order", step);
            Expect(flat.Contains(value) == (referenceSet.count(value) != 0),
                   "FlatSet Contains", step);
        }

        // FlatMap（非平凡 Value 类型，检查生命周期）
        FlatMap<Int32, String> flatMap;
        std::map<int, std::string> referenceMap;
        for (int step = 0; step < 12000; ++step)
        {
            const Int32 key = static_cast<Int32>(rng() % 150);
            const std::string value = std::to_string(rng() % 10000);
            if (rng() % 4 == 0)
            {
                Expect(flatMap.Remove(key) == (referenceMap.erase(key) != 0),
                       "FlatMap Remove", step);
            }
            else
            {
                flatMap.InsertOrAssign(key, String(value.c_str()));
                referenceMap[key] = value;
            }
            Expect(flatMap.Count() == referenceMap.size(), "FlatMap Count", step);
            bool same = true;
            SizeType index = 0;
            for (const auto& entry : referenceMap)
            {
                if (index >= flatMap.Count() ||
                    flatMap[index].key != entry.first ||
                    std::string(flatMap[index].value.CStr()) != entry.second)
                {
                    same = false;
                    break;
                }
                ++index;
            }
            Expect(same, "FlatMap sorted entries", step);
            String found;
            const auto referenceIt = referenceMap.find(key);
            Expect(flatMap.TryGetValue(key, found) == (referenceIt != referenceMap.end()),
                   "FlatMap TryGetValue", step);
            if (referenceIt != referenceMap.end())
            {
                Expect(std::string(found.CStr()) == referenceIt->second,
                       "FlatMap value", step);
            }
        }

        // LexicalCast：随机整数/浮点往返
        for (int step = 0; step < 12000; ++step)
        {
            const Int64 value = static_cast<Int64>(rng()) - static_cast<Int64>(rng() / 2);
            const String text = Text::LexicalCast<String>(value);
            Expect(Text::LexicalCast<Int64>(StringView(text.Data(), text.Length())) == value,
                   "LexicalCast Int64 round-trip", step);
            const double real = static_cast<double>(static_cast<Int32>(rng() % 100000)) / 128.0;
            Expect(Text::LexicalCast<double>(Text::LexicalCast<String>(real)) == real,
                   "LexicalCast double round-trip", step);
        }

        // Interval：随机区间与朴素布尔模型对照
        for (int step = 0; step < 12000; ++step)
        {
            Int32 low = static_cast<Int32>(rng() % 40);
            Int32 high = low + static_cast<Int32>(rng() % 20);
            const auto interval = Mathematics::Interval<Int32>::Closed(low, high);
            for (Int32 probe = 0; probe < 64; ++probe)
            {
                Expect(interval.Contains(probe) == (probe >= low && probe <= high),
                       "Interval Contains", step);
            }
            Int32 otherLow = static_cast<Int32>(rng() % 40);
            Int32 otherHigh = otherLow + static_cast<Int32>(rng() % 20);
            const auto other = Mathematics::Interval<Int32>::Closed(otherLow, otherHigh);
            const Int32 maxLow = low > otherLow ? low : otherLow;
            const Int32 minHigh = high < otherHigh ? high : otherHigh;
            Expect(interval.Intersects(other) == (maxLow <= minHigh),
                   "Interval Intersects", step);
            const auto hull = interval.Hull(other);
            const Int32 hullLow = low < otherLow ? low : otherLow;
            const Int32 hullHigh = high > otherHigh ? high : otherHigh;
            Expect(hull.Lower() == hullLow && hull.Upper() == hullHigh,
                   "Interval Hull", step);
        }

        // DateOnly / TimeOnly 格式串：固定格式下输出稳定且可解析
        for (int step = 0; step < 4000; ++step)
        {
            const Int32 year = 1 + static_cast<Int32>(rng() % 9999);
            const Int32 month = 1 + static_cast<Int32>(rng() % 12);
            const Int32 day = 1 + static_cast<Int32>(rng() % 28);
            const Time::DateOnly date(year, month, day);
            const String iso = date.ToString(StringView("O"));
            Expect(Time::DateOnly::Parse(StringView(iso.Data(), iso.Length())) == date,
                   "DateOnly O round-trip", step);
            const Int32 hour = static_cast<Int32>(rng() % 24);
            const Int32 minute = static_cast<Int32>(rng() % 60);
            const Int32 second = static_cast<Int32>(rng() % 60);
            const Time::TimeOnly time(hour, minute, second);
            const String formatted = time.ToString(StringView("HH:mm:ss"));
            Expect(Time::TimeOnly::Parse(StringView(formatted.Data(), formatted.Length())) == time,
                   "TimeOnly HH:mm:ss round-trip", step);
        }
    }

    std::printf(g_failures == 0 ? "BoostContainersStressTest: ALL PASSED\n"
                                : "BoostContainersStressTest: %d FAILURES\n",
                g_failures);
    return g_failures == 0 ? 0 : 1;
}
