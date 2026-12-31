// Extension/Tests/Batches/Batch_021_030.cpp
// 独立测试：由 Bridge/Tools/gen_expansion.py 生成。

#include "../../Batches/B0021_B0030.h"

#include "../ExTestsCommon.h"

static void TestExtensionB0021()
{
    using namespace ASL::Extension::B0021;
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
        index.Put(ASL::String("a"), 417);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 417,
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

EX_REGISTER(TestExtensionB0021);

static void TestExtensionB0022()
{
    using namespace ASL::Extension::B0022;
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
        index.Put(ASL::String("a"), 427);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 427,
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

EX_REGISTER(TestExtensionB0022);

static void TestExtensionB0023()
{
    using namespace ASL::Extension::B0023;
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
        index.Put(ASL::String("a"), 458);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 458,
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

EX_REGISTER(TestExtensionB0023);

static void TestExtensionB0024()
{
    using namespace ASL::Extension::B0024;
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
        index.Put(ASL::String("a"), 475);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 475,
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

EX_REGISTER(TestExtensionB0024);

static void TestExtensionB0025()
{
    using namespace ASL::Extension::B0025;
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
        index.Put(ASL::String("a"), 51);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 51,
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

EX_REGISTER(TestExtensionB0025);

static void TestExtensionB0026()
{
    using namespace ASL::Extension::B0026;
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
        index.Put(ASL::String("a"), 68);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 68,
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

EX_REGISTER(TestExtensionB0026);

static void TestExtensionB0027()
{
    using namespace ASL::Extension::B0027;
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
        index.Put(ASL::String("a"), 64);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 64,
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

EX_REGISTER(TestExtensionB0027);

static void TestExtensionB0028()
{
    using namespace ASL::Extension::B0028;
    {
        PathWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "PathWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "PathWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        PathKeyIndex index(2);
        index.Put(ASL::String("a"), 88);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 88,
                "PathKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "PathKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        PathRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "PathRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "PathRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "PathRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        PathTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "PathTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "PathTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "PathTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        PathScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "PathScheduleQueue push", __FILE__, __LINE__);
        typename PathScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "PathScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "PathScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = PathGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "PathGridScan prefix", __FILE__, __LINE__);
        const auto sliding = PathGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "PathGridScan sliding", __FILE__, __LINE__);
        CHECK(PathGridScan::PositiveRuns(data) == 2, "PathGridScan runs", __FILE__, __LINE__);
    }
    {
        PathStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "PathStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "PathStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "PathStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0028);

static void TestExtensionB0029()
{
    using namespace ASL::Extension::B0029;
    {
        GlobWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "GlobWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "GlobWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        GlobKeyIndex index(2);
        index.Put(ASL::String("a"), 105);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 105,
                "GlobKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "GlobKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        GlobRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "GlobRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "GlobRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "GlobRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        GlobTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "GlobTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "GlobTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "GlobTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        GlobScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "GlobScheduleQueue push", __FILE__, __LINE__);
        typename GlobScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "GlobScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "GlobScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = GlobGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "GlobGridScan prefix", __FILE__, __LINE__);
        const auto sliding = GlobGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "GlobGridScan sliding", __FILE__, __LINE__);
        CHECK(GlobGridScan::PositiveRuns(data) == 2, "GlobGridScan runs", __FILE__, __LINE__);
    }
    {
        GlobStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "GlobStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "GlobStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "GlobStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0029);

static void TestExtensionB0030()
{
    using namespace ASL::Extension::B0030;
    {
        FileWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "FileWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "FileWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        FileKeyIndex index(2);
        index.Put(ASL::String("a"), 122);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 122,
                "FileKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "FileKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        FileRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "FileRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "FileRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "FileRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        FileTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "FileTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "FileTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "FileTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        FileScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "FileScheduleQueue push", __FILE__, __LINE__);
        typename FileScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "FileScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "FileScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = FileGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "FileGridScan prefix", __FILE__, __LINE__);
        const auto sliding = FileGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "FileGridScan sliding", __FILE__, __LINE__);
        CHECK(FileGridScan::PositiveRuns(data) == 2, "FileGridScan runs", __FILE__, __LINE__);
    }
    {
        FileStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "FileStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "FileStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "FileStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0030);

