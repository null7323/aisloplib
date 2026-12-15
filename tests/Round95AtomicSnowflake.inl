#pragma once

#include "../ASL/Runtime/AtomicSnowflakeId.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <thread>
#include <vector>

/// <summary>验证 AtomicSnowflakeId 的并发唯一性、单线程顺序与确定性回放。</summary>
void TestRound95AtomicSnowflake()
{
    CHECK_SECTION("Runtime / AtomicSnowflakeId 并发序列化");

    using Generator = ::ASL::Runtime::AtomicSnowflakeId;
    using Options = Generator::Options;

    Generator::Options concurrentOptions;
    concurrentOptions.EpochMs = 0;
    concurrentOptions.WorkerId = 37;
    Generator shared(concurrentOptions);

    constexpr std::size_t threadCount = 8;
    constexpr std::size_t idsPerThread = 1024;
    std::array<std::vector<::ASL::UInt64>, threadCount> perThread;
    std::array<std::thread, threadCount> threads;

    for (std::size_t threadIndex = 0; threadIndex < threadCount; ++threadIndex)
    {
        perThread[threadIndex].reserve(idsPerThread);
        threads[threadIndex] = std::thread([&shared, &perThread, threadIndex]()
        {
            for (std::size_t index = 0; index < idsPerThread; ++index)
            {
                perThread[threadIndex].push_back(shared.NextAt(123456));
            }
        });
    }
    for (std::thread& thread : threads)
    {
        thread.join();
    }

    std::vector<::ASL::UInt64> allIds;
    allIds.reserve(threadCount * idsPerThread);
    for (const auto& subsequence : perThread)
    {
        CHECK(subsequence.size() == idsPerThread);
        for (std::size_t index = 0; index < subsequence.size(); ++index)
        {
            CHECK(subsequence[index] != 0);
            if (index != 0)
            {
                CHECK(subsequence[index] > subsequence[index - 1]);
            }
            allIds.push_back(subsequence[index]);
        }
    }

    std::sort(allIds.begin(), allIds.end());
    CHECK(allIds.size() == threadCount * idsPerThread);
    for (std::size_t index = 1; index < allIds.size(); ++index)
    {
        CHECK(allIds[index] > allIds[index - 1]);
    }
    for (std::size_t index = 0; index < allIds.size(); ++index)
    {
        const std::uint64_t expectedTimestamp = 123456 + index / 4096;
        const std::uint32_t expectedSequence = static_cast<std::uint32_t>(index % 4096);
        CHECK(Generator::TimestampOf(allIds[index], 0) == static_cast<::ASL::Int64>(expectedTimestamp));
        CHECK(Generator::WorkerOf(allIds[index]) == 37);
        CHECK(Generator::SequenceOf(allIds[index]) == expectedSequence);
    }

    Options replayOptions;
    replayOptions.EpochMs = 1000;
    replayOptions.WorkerId = 9;
    Generator replay(replayOptions);
    CHECK(replay.WorkerId() == 9);

    ::ASL::UInt64 previous = replay.NextAt(1000);
    CHECK(previous != 0);
    CHECK(Generator::TimestampOf(previous, replayOptions.EpochMs) == 1000);
    CHECK(Generator::WorkerOf(previous) == 9);
    CHECK(Generator::SequenceOf(previous) == 0);
    for (std::uint32_t sequence = 1; sequence < 4096; ++sequence)
    {
        const ::ASL::UInt64 current = replay.NextAt(1000);
        CHECK(current > previous);
        CHECK(Generator::TimestampOf(current, replayOptions.EpochMs) == 1000);
        CHECK(Generator::SequenceOf(current) == sequence);
        previous = current;
    }
    const ::ASL::UInt64 rolled = replay.NextAt(1000);
    CHECK(rolled > previous);
    CHECK(Generator::TimestampOf(rolled, replayOptions.EpochMs) == 1001);
    CHECK(Generator::SequenceOf(rolled) == 0);
    CHECK(Generator::ToText(rolled).Length() > 0);

    END_SECTION();
}
