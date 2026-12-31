// Extension/Tests/Batches/Batch_161_170.cpp
// 独立测试：由 Bridge/Tools/gen_expansion.py 生成。

#include "../../Batches/B0161_B0170.h"

#include "../ExTestsCommon.h"

static void TestExtensionB0161()
{
    using namespace ASL::Extension::B0161;
    {
        MetricWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "MetricWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "MetricWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        MetricKeyIndex index(2);
        index.Put(ASL::String("a"), 123);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 123,
                "MetricKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "MetricKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        MetricRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "MetricRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "MetricRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "MetricRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        MetricTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "MetricTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "MetricTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "MetricTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        MetricScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "MetricScheduleQueue push", __FILE__, __LINE__);
        typename MetricScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "MetricScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "MetricScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = MetricGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "MetricGridScan prefix", __FILE__, __LINE__);
        const auto sliding = MetricGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "MetricGridScan sliding", __FILE__, __LINE__);
        CHECK(MetricGridScan::PositiveRuns(data) == 2, "MetricGridScan runs", __FILE__, __LINE__);
    }
    {
        MetricStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "MetricStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "MetricStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "MetricStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0161);

static void TestExtensionB0162()
{
    using namespace ASL::Extension::B0162;
    {
        TraceWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "TraceWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "TraceWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        TraceKeyIndex index(2);
        index.Put(ASL::String("a"), 133);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 133,
                "TraceKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "TraceKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        TraceRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "TraceRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "TraceRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "TraceRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        TraceTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "TraceTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "TraceTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "TraceTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        TraceScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "TraceScheduleQueue push", __FILE__, __LINE__);
        typename TraceScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "TraceScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "TraceScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = TraceGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "TraceGridScan prefix", __FILE__, __LINE__);
        const auto sliding = TraceGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "TraceGridScan sliding", __FILE__, __LINE__);
        CHECK(TraceGridScan::PositiveRuns(data) == 2, "TraceGridScan runs", __FILE__, __LINE__);
    }
    {
        TraceStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "TraceStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "TraceStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "TraceStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0162);

static void TestExtensionB0163()
{
    using namespace ASL::Extension::B0163;
    {
        EventWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "EventWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "EventWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        EventKeyIndex index(2);
        index.Put(ASL::String("a"), 150);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 150,
                "EventKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "EventKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        EventRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "EventRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "EventRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "EventRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        EventTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "EventTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "EventTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "EventTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        EventScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "EventScheduleQueue push", __FILE__, __LINE__);
        typename EventScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "EventScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "EventScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = EventGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "EventGridScan prefix", __FILE__, __LINE__);
        const auto sliding = EventGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "EventGridScan sliding", __FILE__, __LINE__);
        CHECK(EventGridScan::PositiveRuns(data) == 2, "EventGridScan runs", __FILE__, __LINE__);
    }
    {
        EventStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "EventStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "EventStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "EventStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0163);

static void TestExtensionB0164()
{
    using namespace ASL::Extension::B0164;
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
        index.Put(ASL::String("a"), 188);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 188,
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

EX_REGISTER(TestExtensionB0164);

static void TestExtensionB0165()
{
    using namespace ASL::Extension::B0165;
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
        index.Put(ASL::String("a"), 184);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 184,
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

EX_REGISTER(TestExtensionB0165);

static void TestExtensionB0166()
{
    using namespace ASL::Extension::B0166;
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
        index.Put(ASL::String("a"), 201);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 201,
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

EX_REGISTER(TestExtensionB0166);

static void TestExtensionB0167()
{
    using namespace ASL::Extension::B0167;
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
        index.Put(ASL::String("a"), 218);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 218,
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

EX_REGISTER(TestExtensionB0167);

static void TestExtensionB0168()
{
    using namespace ASL::Extension::B0168;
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
        index.Put(ASL::String("a"), 242);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 242,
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

EX_REGISTER(TestExtensionB0168);

static void TestExtensionB0169()
{
    using namespace ASL::Extension::B0169;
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
        index.Put(ASL::String("a"), 245);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 245,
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

EX_REGISTER(TestExtensionB0169);

static void TestExtensionB0170()
{
    using namespace ASL::Extension::B0170;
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
        index.Put(ASL::String("a"), 269);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 269,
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

EX_REGISTER(TestExtensionB0170);

