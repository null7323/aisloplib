#pragma once

#include "../ASL/Collections/DoubleEndedPriorityQueue.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <random>
#include <set>
#include <utility>

/// <summary>带比较调用计数的普通升序比较器。</summary>
struct Round94CountingLess final
{
    static inline std::uint64_t ComparisonCount = 0;

    /// <summary>比较两个整数并记录比较调用数。</summary>
    /// <param name="left">左侧整数。</param>
    /// <param name="right">右侧整数。</param>
    /// <returns>左侧整数较小时返回 true。</returns>
    bool operator()(int left, int right) const noexcept
    {
        ++ComparisonCount;
        return left < right;
    }
};

/// <summary>记录元素复制与移动的测试值。</summary>
struct Round94MoveTracked final
{
    static inline std::uint64_t CopyCount = 0;
    static inline std::uint64_t MoveCount = 0;

    int Value = 0;

    /// <summary>用整数构造测试值。</summary>
    /// <param name="value">测试整数。</param>
    explicit Round94MoveTracked(int value = 0) noexcept
        : Value(value)
    {}

    /// <summary>复制测试值并记录复制次数。</summary>
    /// <param name="other">被复制值。</param>
    Round94MoveTracked(const Round94MoveTracked& other) noexcept
        : Value(other.Value)
    {
        ++CopyCount;
    }

    /// <summary>移动测试值并记录移动次数。</summary>
    /// <param name="other">被移动值。</param>
    Round94MoveTracked(Round94MoveTracked&& other) noexcept
        : Value(other.Value)
    {
        ++MoveCount;
    }

    /// <summary>复制赋值并记录复制次数。</summary>
    /// <param name="other">被复制值。</param>
    /// <returns>当前对象引用。</returns>
    Round94MoveTracked& operator=(const Round94MoveTracked& other) noexcept
    {
        Value = other.Value;
        ++CopyCount;
        return *this;
    }

    /// <summary>移动赋值并记录移动次数。</summary>
    /// <param name="other">被移动值。</param>
    /// <returns>当前对象引用。</returns>
    Round94MoveTracked& operator=(Round94MoveTracked&& other) noexcept
    {
        Value = other.Value;
        ++MoveCount;
        return *this;
    }

    /// <summary>比较测试值。</summary>
    /// <param name="other">待比较值。</param>
    /// <returns>当前值较小时返回 true。</returns>
    bool operator<(const Round94MoveTracked& other) const noexcept
    {
        return Value < other.Value;
    }
};

/// <summary>验证双端优先队列两端堆序、比较器策略与复杂度界限。</summary>
void TestRound94Priority()
{
    using Queue = ASL::Collections::DoubleEndedPriorityQueue<int>;

    CHECK_SECTION("Round94 / DoubleEndedPriorityQueue min-max heap");

    Queue empty;
    int output = 42;
    CHECK(empty.IsEmpty());
    CHECK(!empty.TryMin(output) && output == 0);
    output = 42;
    CHECK(!empty.TryMax(output) && output == 0);
    CHECK(empty.PopMin() == 0 && empty.PopMax() == 0);

    Queue boundary;
    CHECK(boundary.PopMin() == 0);
    boundary.Push(7);
    CHECK(boundary.TryMin(output) && output == 7);
    CHECK(boundary.TryMax(output) && output == 7);
    CHECK(boundary.PopMax() == 7 && boundary.IsEmpty());
    boundary.Push(4);
    boundary.Push(4);
    boundary.Push(4);
    CHECK(boundary.PopMin() == 4);
    CHECK(boundary.PopMax() == 4);
    CHECK(boundary.PopMin() == 4 && boundary.IsEmpty());

    std::mt19937 random(20261124u);
    std::uniform_int_distribution<int> valueDistribution(-1000, 1000);
    std::uniform_int_distribution<int> operationDistribution(0, 99);
    Queue queue;
    std::multiset<int> reference;
    for (int operation = 0; operation < 12000; ++operation)
    {
        const int choice = operationDistribution(random);
        if (reference.empty() || choice < 52)
        {
            const int value = valueDistribution(random);
            queue.Push(value);
            reference.insert(value);
        }
        else if (choice < 76)
        {
            CHECK(queue.PopMin() == *reference.begin());
            reference.erase(reference.begin());
        }
        else
        {
            auto maximum = std::prev(reference.end());
            CHECK(queue.PopMax() == *maximum);
            reference.erase(maximum);
        }

        CHECK(queue.Count() == reference.size());
        if (reference.empty())
        {
            output = 42;
            CHECK(!queue.TryMin(output) && output == 0);
            output = 42;
            CHECK(!queue.TryMax(output) && output == 0);
        }
        else
        {
            CHECK(queue.TryMin(output) && output == *reference.begin());
            CHECK(queue.TryMax(output) && output == *reference.rbegin());
        }
    }

    ASL::Collections::DoubleEndedPriorityQueue<int, std::greater<int>> reverseQueue;
    std::multiset<int, std::greater<int>> reverseReference;
    for (int value : { 8, -3, 5, 5, 1, 19, -7 })
    {
        reverseQueue.Push(value);
        reverseReference.insert(value);
    }
    CHECK(reverseQueue.TryMin(output) && output == *reverseReference.rbegin());
    CHECK(reverseQueue.TryMax(output) && output == *reverseReference.begin());
    while (!reverseReference.empty())
    {
        CHECK(reverseQueue.PopMin() == *reverseReference.rbegin());
        reverseReference.erase(std::prev(reverseReference.end()));
        if (!reverseReference.empty())
        {
            CHECK(reverseQueue.PopMax() == *reverseReference.begin());
            reverseReference.erase(reverseReference.begin());
        }
    }

    ASL::Collections::DoubleEndedPriorityQueue<int, Round94CountingLess> countedQueue;
    std::multiset<int> countedReference;
    Round94CountingLess::ComparisonCount = 0;
    for (int value = 0; value < 4096; ++value)
    {
        countedQueue.Push(value);
        countedReference.insert(value);
    }
    CHECK(Round94CountingLess::ComparisonCount < 4096u * 64u);

    Round94CountingLess::ComparisonCount = 0;
    CHECK(countedQueue.TryMin(output) && output == *countedReference.rbegin());
    CHECK(countedQueue.TryMax(output) && output == *countedReference.begin());
    CHECK(Round94CountingLess::ComparisonCount <= 1u);

    Round94CountingLess::ComparisonCount = 0;
    CHECK(countedQueue.PopMin() == *countedReference.rbegin());
    countedReference.erase(std::prev(countedReference.end()));
    CHECK(Round94CountingLess::ComparisonCount < 128u);
    Round94CountingLess::ComparisonCount = 0;
    CHECK(countedQueue.PopMax() == *countedReference.begin());
    countedReference.erase(countedReference.begin());
    CHECK(Round94CountingLess::ComparisonCount < 128u);

    ASL::Collections::DoubleEndedPriorityQueue<Round94MoveTracked> moveQueue;
    Round94MoveTracked::CopyCount = 0;
    Round94MoveTracked::MoveCount = 0;
    for (int value = 0; value < 128; ++value)
    {
        moveQueue.Push(Round94MoveTracked(value));
    }
    CHECK(Round94MoveTracked::CopyCount == 0);
    CHECK(moveQueue.PopMin().Value == 0);
    CHECK(moveQueue.PopMax().Value == 127);
    CHECK(Round94MoveTracked::CopyCount == 0);
    CHECK(Round94MoveTracked::MoveCount > 0);

    END_SECTION();
}
