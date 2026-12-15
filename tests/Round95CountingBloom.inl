#pragma once

#include "../ASL/Collections/CountingBloomFilter.h"

#include <cmath>
#include <limits>
#include <type_traits>
#include <utility>

/// <summary>验证计数布隆过滤器的公式、泛型计数器与边界语义。</summary>
void TestRound95CountingBloom()
{
    using DefaultFilter = ASL::Collections::CountingBloomFilter<>;
    using WideFilter = ASL::Collections::CountingBloomFilter<ASL::UInt16>;
    using VeryWideFilter = ASL::Collections::CountingBloomFilter<ASL::UInt32>;

    static_assert(std::is_same_v<decltype(ASL::Collections::CountingBloomFilter(100, 0.01)), DefaultFilter>);
    static_assert(std::is_same_v<decltype(DefaultFilter::MaxCounterValue), const ASL::Byte>);
    static_assert(std::is_same_v<decltype(WideFilter::MaxCounterValue), const ASL::UInt16>);
    static_assert(std::is_same_v<decltype(VeryWideFilter::MaxCounterValue), const ASL::UInt32>);
    static_assert(DefaultFilter::MaxCounterValue == 255u);
    static_assert(WideFilter::MaxCounterValue == 65535u);
    static_assert(VeryWideFilter::MaxCounterValue == 4294967295u);
    static_assert(std::is_copy_constructible_v<WideFilter> && std::is_copy_assignable_v<WideFilter>);
    static_assert(std::is_move_constructible_v<WideFilter> && std::is_move_assignable_v<WideFilter>);

    CHECK_SECTION("Round95 / CountingBloomFilter typed counters");

    constexpr double targetRate = 0.01;
    constexpr ASL::SizeType expectedItems = 100;
    const double ln2 = std::log(2.0);
    const ASL::SizeType expectedCounterCount = static_cast<ASL::SizeType>(
        std::ceil(-static_cast<double>(expectedItems) * std::log(targetRate) / (ln2 * ln2)));
    const ASL::UInt32 expectedHashCount = static_cast<ASL::UInt32>(
        std::round(static_cast<double>(expectedCounterCount) / static_cast<double>(expectedItems) * ln2));

    DefaultFilter byteFilter(expectedItems, targetRate);
    WideFilter wordFilter(expectedItems, targetRate);
    VeryWideFilter dwordFilter(expectedItems, targetRate);
    CHECK(byteFilter.BitCount() == expectedCounterCount);
    CHECK(byteFilter.BitCount() == 959u);
    CHECK(byteFilter.HashCount() == expectedHashCount);
    CHECK(byteFilter.HashCount() == 7u);
    CHECK(wordFilter.BitCount() == byteFilter.BitCount());
    CHECK(dwordFilter.BitCount() == byteFilter.BitCount());
    CHECK(byteFilter.MemoryUsageBytes() == byteFilter.BitCount());
    CHECK(wordFilter.MemoryUsageBytes() == wordFilter.BitCount() * sizeof(ASL::UInt16));
    CHECK(dwordFilter.MemoryUsageBytes() == dwordFilter.BitCount() * sizeof(ASL::UInt32));
    CHECK(wordFilter.MemoryUsageBytes() == 2u * byteFilter.MemoryUsageBytes());
    CHECK(dwordFilter.MemoryUsageBytes() == 4u * byteFilter.MemoryUsageBytes());

    const ASL::StringView repeatedKey("round95/repeated-key");
    for (ASL::SizeType index = 0; index < 1024; ++index)
    {
        wordFilter.Add(repeatedKey);
    }
    CHECK(wordFilter.Contains(repeatedKey));
    CHECK(wordFilter.AddedCount() == 1024u);
    for (ASL::SizeType index = 0; index < 768; ++index)
    {
        wordFilter.Remove(repeatedKey);
    }
    CHECK(wordFilter.Contains(repeatedKey));
    CHECK(wordFilter.AddedCount() == 256u);

    WideFilter copiedFilter = wordFilter;
    wordFilter.Remove(repeatedKey);
    CHECK(wordFilter.Contains(repeatedKey));
    for (ASL::SizeType index = 0; index < 255; ++index)
    {
        wordFilter.Remove(repeatedKey);
    }
    CHECK(!wordFilter.Contains(repeatedKey));
    CHECK(wordFilter.AddedCount() == 0u);
    wordFilter.Remove(repeatedKey);
    CHECK(!wordFilter.Contains(repeatedKey));
    CHECK(wordFilter.AddedCount() == 0u);
    CHECK(copiedFilter.Contains(repeatedKey));
    wordFilter.Clear();
    CHECK(wordFilter.AddedCount() == 0u);
    CHECK(!wordFilter.Contains(repeatedKey));
    CHECK(copiedFilter.Contains(repeatedKey));
    WideFilter assignedFilter(1);
    assignedFilter = copiedFilter;
    CHECK(assignedFilter.Contains(repeatedKey));

    DefaultFilter absentGuard(expectedItems, targetRate);
    const ASL::StringView absentKey("round95/not-present");
    absentGuard.Add(repeatedKey);
    CHECK(!absentGuard.Contains(absentKey));
    absentGuard.Remove(absentKey);
    CHECK(absentGuard.AddedCount() == 1u);
    CHECK(absentGuard.Contains(repeatedKey));

    DefaultFilter emptyFilter(0);
    const ASL::StringView emptyKey;
    CHECK(emptyFilter.BitCount() >= 64u);
    CHECK(emptyFilter.HashCount() >= 1u && emptyFilter.HashCount() <= 16u);
    CHECK(!emptyFilter.Contains(emptyKey));
    emptyFilter.Remove(emptyKey);
    CHECK(emptyFilter.AddedCount() == 0u);
    emptyFilter.Add(emptyKey);
    CHECK(emptyFilter.Contains(emptyKey));
    CHECK(emptyFilter.AddedCount() == 1u);
    emptyFilter.Remove(emptyKey);
    CHECK(!emptyFilter.Contains(emptyKey));
    CHECK(emptyFilter.AddedCount() == 0u);
    emptyFilter.Remove(emptyKey);
    CHECK(emptyFilter.AddedCount() == 0u);

    DefaultFilter invalidLowRate(10, 0.0);
    DefaultFilter invalidHighRate(10, 1.0);
    DefaultFilter nanRate(10, std::numeric_limits<double>::quiet_NaN());
    CHECK(invalidLowRate.BitCount() >= 64u && invalidLowRate.HashCount() >= 1u);
    CHECK(invalidHighRate.BitCount() >= 64u && invalidHighRate.HashCount() >= 1u);
    CHECK(nanRate.BitCount() >= 64u && nanRate.HashCount() >= 1u);

    END_SECTION();
}
