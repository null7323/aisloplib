// Extension/Tests/Batches/Batch_011_020.cpp
// 独立测试：由 Bridge/Tools/gen_expansion.py 生成。

#include "../../Batches/B0011_B0020.h"

#include "../ExTestsCommon.h"

static void TestExtensionB0011()
{
    using namespace ASL::Extension::B0011;
    {
        ScheduleWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "ScheduleWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "ScheduleWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        ScheduleKeyIndex index(2);
        index.Put(ASL::String("a"), 275);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 275,
                "ScheduleKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "ScheduleKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        ScheduleRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "ScheduleRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "ScheduleRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "ScheduleRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        ScheduleTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "ScheduleTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "ScheduleTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "ScheduleTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        ScheduleScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "ScheduleScheduleQueue push", __FILE__, __LINE__);
        typename ScheduleScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "ScheduleScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "ScheduleScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = ScheduleGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "ScheduleGridScan prefix", __FILE__, __LINE__);
        const auto sliding = ScheduleGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "ScheduleGridScan sliding", __FILE__, __LINE__);
        CHECK(ScheduleGridScan::PositiveRuns(data) == 2, "ScheduleGridScan runs", __FILE__, __LINE__);
    }
    {
        ScheduleStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "ScheduleStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "ScheduleStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "ScheduleStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0011);

static void TestExtensionB0012()
{
    using namespace ASL::Extension::B0012;
    {
        TimerWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "TimerWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "TimerWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        TimerKeyIndex index(2);
        index.Put(ASL::String("a"), 271);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 271,
                "TimerKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "TimerKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        TimerRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "TimerRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "TimerRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "TimerRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        TimerTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "TimerTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "TimerTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "TimerTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        TimerScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "TimerScheduleQueue push", __FILE__, __LINE__);
        typename TimerScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "TimerScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "TimerScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = TimerGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "TimerGridScan prefix", __FILE__, __LINE__);
        const auto sliding = TimerGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "TimerGridScan sliding", __FILE__, __LINE__);
        CHECK(TimerGridScan::PositiveRuns(data) == 2, "TimerGridScan runs", __FILE__, __LINE__);
    }
    {
        TimerStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "TimerStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "TimerStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "TimerStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0012);

static void TestExtensionB0013()
{
    using namespace ASL::Extension::B0013;
    {
        CacheWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "CacheWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "CacheWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        CacheKeyIndex index(2);
        index.Put(ASL::String("a"), 288);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 288,
                "CacheKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "CacheKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        CacheRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "CacheRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "CacheRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "CacheRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        CacheTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "CacheTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "CacheTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "CacheTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        CacheScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "CacheScheduleQueue push", __FILE__, __LINE__);
        typename CacheScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "CacheScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "CacheScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = CacheGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "CacheGridScan prefix", __FILE__, __LINE__);
        const auto sliding = CacheGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "CacheGridScan sliding", __FILE__, __LINE__);
        CHECK(CacheGridScan::PositiveRuns(data) == 2, "CacheGridScan runs", __FILE__, __LINE__);
    }
    {
        CacheStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "CacheStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "CacheStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "CacheStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0013);

static void TestExtensionB0014()
{
    using namespace ASL::Extension::B0014;
    {
        IndexWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "IndexWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "IndexWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        IndexKeyIndex index(2);
        index.Put(ASL::String("a"), 305);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 305,
                "IndexKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "IndexKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        IndexRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "IndexRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "IndexRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "IndexRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        IndexTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "IndexTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "IndexTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "IndexTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        IndexScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "IndexScheduleQueue push", __FILE__, __LINE__);
        typename IndexScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "IndexScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "IndexScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = IndexGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "IndexGridScan prefix", __FILE__, __LINE__);
        const auto sliding = IndexGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "IndexGridScan sliding", __FILE__, __LINE__);
        CHECK(IndexGridScan::PositiveRuns(data) == 2, "IndexGridScan runs", __FILE__, __LINE__);
    }
    {
        IndexStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "IndexStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "IndexStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "IndexStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0014);

static void TestExtensionB0015()
{
    using namespace ASL::Extension::B0015;
    {
        FilterWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "FilterWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "FilterWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        FilterKeyIndex index(2);
        index.Put(ASL::String("a"), 329);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 329,
                "FilterKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "FilterKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        FilterRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "FilterRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "FilterRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "FilterRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        FilterTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "FilterTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "FilterTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "FilterTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        FilterScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "FilterScheduleQueue push", __FILE__, __LINE__);
        typename FilterScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "FilterScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "FilterScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = FilterGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "FilterGridScan prefix", __FILE__, __LINE__);
        const auto sliding = FilterGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "FilterGridScan sliding", __FILE__, __LINE__);
        CHECK(FilterGridScan::PositiveRuns(data) == 2, "FilterGridScan runs", __FILE__, __LINE__);
    }
    {
        FilterStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "FilterStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "FilterStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "FilterStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0015);

static void TestExtensionB0016()
{
    using namespace ASL::Extension::B0016;
    {
        RateWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "RateWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "RateWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        RateKeyIndex index(2);
        index.Put(ASL::String("a"), 332);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 332,
                "RateKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "RateKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        RateRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "RateRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "RateRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "RateRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        RateTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "RateTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "RateTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "RateTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        RateScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "RateScheduleQueue push", __FILE__, __LINE__);
        typename RateScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "RateScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "RateScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = RateGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "RateGridScan prefix", __FILE__, __LINE__);
        const auto sliding = RateGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "RateGridScan sliding", __FILE__, __LINE__);
        CHECK(RateGridScan::PositiveRuns(data) == 2, "RateGridScan runs", __FILE__, __LINE__);
    }
    {
        RateStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "RateStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "RateStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "RateStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0016);

static void TestExtensionB0017()
{
    using namespace ASL::Extension::B0017;
    {
        RetryWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "RetryWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "RetryWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        RetryKeyIndex index(2);
        index.Put(ASL::String("a"), 356);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 356,
                "RetryKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "RetryKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        RetryRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "RetryRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "RetryRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "RetryRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        RetryTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "RetryTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "RetryTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "RetryTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        RetryScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "RetryScheduleQueue push", __FILE__, __LINE__);
        typename RetryScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "RetryScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "RetryScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = RetryGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "RetryGridScan prefix", __FILE__, __LINE__);
        const auto sliding = RetryGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "RetryGridScan sliding", __FILE__, __LINE__);
        CHECK(RetryGridScan::PositiveRuns(data) == 2, "RetryGridScan runs", __FILE__, __LINE__);
    }
    {
        RetryStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "RetryStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "RetryStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "RetryStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0017);

static void TestExtensionB0018()
{
    using namespace ASL::Extension::B0018;
    {
        HealthWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "HealthWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "HealthWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        HealthKeyIndex index(2);
        index.Put(ASL::String("a"), 380);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 380,
                "HealthKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "HealthKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        HealthRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "HealthRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "HealthRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "HealthRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        HealthTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "HealthTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "HealthTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "HealthTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        HealthScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "HealthScheduleQueue push", __FILE__, __LINE__);
        typename HealthScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "HealthScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "HealthScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = HealthGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "HealthGridScan prefix", __FILE__, __LINE__);
        const auto sliding = HealthGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "HealthGridScan sliding", __FILE__, __LINE__);
        CHECK(HealthGridScan::PositiveRuns(data) == 2, "HealthGridScan runs", __FILE__, __LINE__);
    }
    {
        HealthStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "HealthStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "HealthStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "HealthStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0018);

static void TestExtensionB0019()
{
    using namespace ASL::Extension::B0019;
    {
        ConfigWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "ConfigWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "ConfigWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        ConfigKeyIndex index(2);
        index.Put(ASL::String("a"), 397);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 397,
                "ConfigKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "ConfigKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        ConfigRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "ConfigRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "ConfigRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "ConfigRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        ConfigTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "ConfigTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "ConfigTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "ConfigTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        ConfigScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "ConfigScheduleQueue push", __FILE__, __LINE__);
        typename ConfigScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "ConfigScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "ConfigScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = ConfigGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "ConfigGridScan prefix", __FILE__, __LINE__);
        const auto sliding = ConfigGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "ConfigGridScan sliding", __FILE__, __LINE__);
        CHECK(ConfigGridScan::PositiveRuns(data) == 2, "ConfigGridScan runs", __FILE__, __LINE__);
    }
    {
        ConfigStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "ConfigStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "ConfigStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "ConfigStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0019);

static void TestExtensionB0020()
{
    using namespace ASL::Extension::B0020;
    {
        EnvWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "EnvWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "EnvWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        EnvKeyIndex index(2);
        index.Put(ASL::String("a"), 393);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 393,
                "EnvKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "EnvKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        EnvRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "EnvRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "EnvRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "EnvRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        EnvTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "EnvTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "EnvTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "EnvTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        EnvScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "EnvScheduleQueue push", __FILE__, __LINE__);
        typename EnvScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "EnvScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "EnvScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = EnvGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "EnvGridScan prefix", __FILE__, __LINE__);
        const auto sliding = EnvGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "EnvGridScan sliding", __FILE__, __LINE__);
        CHECK(EnvGridScan::PositiveRuns(data) == 2, "EnvGridScan runs", __FILE__, __LINE__);
    }
    {
        EnvStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "EnvStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "EnvStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "EnvStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0020);

