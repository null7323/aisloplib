// Extension/Tests/Batches/Batch_171_180.cpp
// 独立测试：由 Bridge/Tools/gen_expansion.py 生成。

#include "../../Batches/B0171_B0180.h"

#include "../ExTestsCommon.h"

static void TestExtensionB0171()
{
    using namespace ASL::Extension::B0171;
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
        index.Put(ASL::String("a"), 293);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 293,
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

EX_REGISTER(TestExtensionB0171);

static void TestExtensionB0172()
{
    using namespace ASL::Extension::B0172;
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
        index.Put(ASL::String("a"), 310);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 310,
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

EX_REGISTER(TestExtensionB0172);

static void TestExtensionB0173()
{
    using namespace ASL::Extension::B0173;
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
        index.Put(ASL::String("a"), 306);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 306,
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

EX_REGISTER(TestExtensionB0173);

static void TestExtensionB0174()
{
    using namespace ASL::Extension::B0174;
    {
        FlagWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "FlagWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "FlagWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        FlagKeyIndex index(2);
        index.Put(ASL::String("a"), 330);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 330,
                "FlagKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "FlagKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        FlagRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "FlagRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "FlagRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "FlagRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        FlagTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "FlagTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "FlagTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "FlagTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        FlagScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "FlagScheduleQueue push", __FILE__, __LINE__);
        typename FlagScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "FlagScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "FlagScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = FlagGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "FlagGridScan prefix", __FILE__, __LINE__);
        const auto sliding = FlagGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "FlagGridScan sliding", __FILE__, __LINE__);
        CHECK(FlagGridScan::PositiveRuns(data) == 2, "FlagGridScan runs", __FILE__, __LINE__);
    }
    {
        FlagStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "FlagStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "FlagStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "FlagStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0174);

static void TestExtensionB0175()
{
    using namespace ASL::Extension::B0175;
    {
        CliWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "CliWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "CliWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        CliKeyIndex index(2);
        index.Put(ASL::String("a"), 340);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 340,
                "CliKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "CliKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        CliRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "CliRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "CliRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "CliRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        CliTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "CliTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "CliTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "CliTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        CliScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "CliScheduleQueue push", __FILE__, __LINE__);
        typename CliScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "CliScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "CliScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = CliGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "CliGridScan prefix", __FILE__, __LINE__);
        const auto sliding = CliGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "CliGridScan sliding", __FILE__, __LINE__);
        CHECK(CliGridScan::PositiveRuns(data) == 2, "CliGridScan runs", __FILE__, __LINE__);
    }
    {
        CliStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "CliStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "CliStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "CliStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0175);

static void TestExtensionB0176()
{
    using namespace ASL::Extension::B0176;
    {
        RouteWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "RouteWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "RouteWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        RouteKeyIndex index(2);
        index.Put(ASL::String("a"), 371);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 371,
                "RouteKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "RouteKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        RouteRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "RouteRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "RouteRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "RouteRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        RouteTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "RouteTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "RouteTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "RouteTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        RouteScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "RouteScheduleQueue push", __FILE__, __LINE__);
        typename RouteScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "RouteScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "RouteScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = RouteGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "RouteGridScan prefix", __FILE__, __LINE__);
        const auto sliding = RouteGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "RouteGridScan sliding", __FILE__, __LINE__);
        CHECK(RouteGridScan::PositiveRuns(data) == 2, "RouteGridScan runs", __FILE__, __LINE__);
    }
    {
        RouteStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "RouteStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "RouteStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "RouteStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0176);

static void TestExtensionB0177()
{
    using namespace ASL::Extension::B0177;
    {
        QueryWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "QueryWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "QueryWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        QueryKeyIndex index(2);
        index.Put(ASL::String("a"), 388);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 388,
                "QueryKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "QueryKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        QueryRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "QueryRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "QueryRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "QueryRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        QueryTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "QueryTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "QueryTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "QueryTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        QueryScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "QueryScheduleQueue push", __FILE__, __LINE__);
        typename QueryScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "QueryScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "QueryScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = QueryGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "QueryGridScan prefix", __FILE__, __LINE__);
        const auto sliding = QueryGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "QueryGridScan sliding", __FILE__, __LINE__);
        CHECK(QueryGridScan::PositiveRuns(data) == 2, "QueryGridScan runs", __FILE__, __LINE__);
    }
    {
        QueryStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "QueryStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "QueryStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "QueryStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0177);

static void TestExtensionB0178()
{
    using namespace ASL::Extension::B0178;
    {
        HeaderWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "HeaderWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "HeaderWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        HeaderKeyIndex index(2);
        index.Put(ASL::String("a"), 412);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 412,
                "HeaderKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "HeaderKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        HeaderRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "HeaderRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "HeaderRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "HeaderRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        HeaderTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "HeaderTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "HeaderTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "HeaderTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        HeaderScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "HeaderScheduleQueue push", __FILE__, __LINE__);
        typename HeaderScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "HeaderScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "HeaderScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = HeaderGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "HeaderGridScan prefix", __FILE__, __LINE__);
        const auto sliding = HeaderGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "HeaderGridScan sliding", __FILE__, __LINE__);
        CHECK(HeaderGridScan::PositiveRuns(data) == 2, "HeaderGridScan runs", __FILE__, __LINE__);
    }
    {
        HeaderStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "HeaderStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "HeaderStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "HeaderStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0178);

static void TestExtensionB0179()
{
    using namespace ASL::Extension::B0179;
    {
        CookieWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "CookieWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "CookieWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        CookieKeyIndex index(2);
        index.Put(ASL::String("a"), 429);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 429,
                "CookieKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "CookieKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        CookieRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "CookieRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "CookieRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "CookieRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        CookieTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "CookieTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "CookieTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "CookieTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        CookieScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "CookieScheduleQueue push", __FILE__, __LINE__);
        typename CookieScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "CookieScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "CookieScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = CookieGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "CookieGridScan prefix", __FILE__, __LINE__);
        const auto sliding = CookieGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "CookieGridScan sliding", __FILE__, __LINE__);
        CHECK(CookieGridScan::PositiveRuns(data) == 2, "CookieGridScan runs", __FILE__, __LINE__);
    }
    {
        CookieStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "CookieStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "CookieStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "CookieStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0179);

static void TestExtensionB0180()
{
    using namespace ASL::Extension::B0180;
    {
        UriWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "UriWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "UriWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        UriKeyIndex index(2);
        index.Put(ASL::String("a"), 425);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 425,
                "UriKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "UriKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        UriRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "UriRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "UriRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "UriRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        UriTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "UriTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "UriTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "UriTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        UriScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "UriScheduleQueue push", __FILE__, __LINE__);
        typename UriScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "UriScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "UriScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = UriGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "UriGridScan prefix", __FILE__, __LINE__);
        const auto sliding = UriGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "UriGridScan sliding", __FILE__, __LINE__);
        CHECK(UriGridScan::PositiveRuns(data) == 2, "UriGridScan runs", __FILE__, __LINE__);
    }
    {
        UriStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "UriStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "UriStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "UriStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0180);

