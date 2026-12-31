// Extension/Tests/Batches/Batch_181_190.cpp
// 独立测试：由 Bridge/Tools/gen_expansion.py 生成。

#include "../../Batches/B0181_B0190.h"

#include "../ExTestsCommon.h"

static void TestExtensionB0181()
{
    using namespace ASL::Extension::B0181;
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
        index.Put(ASL::String("a"), 449);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 449,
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

EX_REGISTER(TestExtensionB0181);

static void TestExtensionB0182()
{
    using namespace ASL::Extension::B0182;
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
        index.Put(ASL::String("a"), 466);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 466,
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

EX_REGISTER(TestExtensionB0182);

static void TestExtensionB0183()
{
    using namespace ASL::Extension::B0183;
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
        index.Put(ASL::String("a"), 35);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 35,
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

EX_REGISTER(TestExtensionB0183);

static void TestExtensionB0184()
{
    using namespace ASL::Extension::B0184;
    {
        LineWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "LineWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "LineWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        LineKeyIndex index(2);
        index.Put(ASL::String("a"), 52);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 52,
                "LineKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "LineKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        LineRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "LineRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "LineRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "LineRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        LineTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "LineTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "LineTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "LineTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        LineScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "LineScheduleQueue push", __FILE__, __LINE__);
        typename LineScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "LineScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "LineScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = LineGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "LineGridScan prefix", __FILE__, __LINE__);
        const auto sliding = LineGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "LineGridScan sliding", __FILE__, __LINE__);
        CHECK(LineGridScan::PositiveRuns(data) == 2, "LineGridScan runs", __FILE__, __LINE__);
    }
    {
        LineStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "LineStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "LineStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "LineStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0184);

static void TestExtensionB0185()
{
    using namespace ASL::Extension::B0185;
    {
        DiffWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "DiffWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "DiffWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        DiffKeyIndex index(2);
        index.Put(ASL::String("a"), 69);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 69,
                "DiffKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "DiffKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        DiffRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "DiffRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "DiffRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "DiffRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        DiffTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "DiffTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "DiffTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "DiffTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        DiffScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "DiffScheduleQueue push", __FILE__, __LINE__);
        typename DiffScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "DiffScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "DiffScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = DiffGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "DiffGridScan prefix", __FILE__, __LINE__);
        const auto sliding = DiffGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "DiffGridScan sliding", __FILE__, __LINE__);
        CHECK(DiffGridScan::PositiveRuns(data) == 2, "DiffGridScan runs", __FILE__, __LINE__);
    }
    {
        DiffStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "DiffStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "DiffStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "DiffStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0185);

static void TestExtensionB0186()
{
    using namespace ASL::Extension::B0186;
    {
        PatchWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "PatchWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "PatchWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        PatchKeyIndex index(2);
        index.Put(ASL::String("a"), 93);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 93,
                "PatchKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "PatchKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        PatchRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "PatchRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "PatchRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "PatchRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        PatchTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "PatchTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "PatchTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "PatchTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        PatchScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "PatchScheduleQueue push", __FILE__, __LINE__);
        typename PatchScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "PatchScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "PatchScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = PatchGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "PatchGridScan prefix", __FILE__, __LINE__);
        const auto sliding = PatchGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "PatchGridScan sliding", __FILE__, __LINE__);
        CHECK(PatchGridScan::PositiveRuns(data) == 2, "PatchGridScan runs", __FILE__, __LINE__);
    }
    {
        PatchStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "PatchStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "PatchStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "PatchStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0186);

static void TestExtensionB0187()
{
    using namespace ASL::Extension::B0187;
    {
        TemplateWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "TemplateWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "TemplateWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        TemplateKeyIndex index(2);
        index.Put(ASL::String("a"), 131);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 131,
                "TemplateKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "TemplateKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        TemplateRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "TemplateRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "TemplateRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "TemplateRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        TemplateTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "TemplateTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "TemplateTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "TemplateTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        TemplateScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "TemplateScheduleQueue push", __FILE__, __LINE__);
        typename TemplateScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "TemplateScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "TemplateScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = TemplateGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "TemplateGridScan prefix", __FILE__, __LINE__);
        const auto sliding = TemplateGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "TemplateGridScan sliding", __FILE__, __LINE__);
        CHECK(TemplateGridScan::PositiveRuns(data) == 2, "TemplateGridScan runs", __FILE__, __LINE__);
    }
    {
        TemplateStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "TemplateStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "TemplateStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "TemplateStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0187);

static void TestExtensionB0188()
{
    using namespace ASL::Extension::B0188;
    {
        MarkdownWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "MarkdownWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "MarkdownWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        MarkdownKeyIndex index(2);
        index.Put(ASL::String("a"), 148);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 148,
                "MarkdownKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "MarkdownKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        MarkdownRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "MarkdownRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "MarkdownRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "MarkdownRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        MarkdownTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "MarkdownTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "MarkdownTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "MarkdownTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        MarkdownScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "MarkdownScheduleQueue push", __FILE__, __LINE__);
        typename MarkdownScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "MarkdownScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "MarkdownScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = MarkdownGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "MarkdownGridScan prefix", __FILE__, __LINE__);
        const auto sliding = MarkdownGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "MarkdownGridScan sliding", __FILE__, __LINE__);
        CHECK(MarkdownGridScan::PositiveRuns(data) == 2, "MarkdownGridScan runs", __FILE__, __LINE__);
    }
    {
        MarkdownStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "MarkdownStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "MarkdownStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "MarkdownStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0188);

static void TestExtensionB0189()
{
    using namespace ASL::Extension::B0189;
    {
        TokenWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "TokenWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "TokenWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        TokenKeyIndex index(2);
        index.Put(ASL::String("a"), 144);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 144,
                "TokenKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "TokenKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        TokenRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "TokenRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "TokenRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "TokenRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        TokenTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "TokenTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "TokenTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "TokenTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        TokenScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "TokenScheduleQueue push", __FILE__, __LINE__);
        typename TokenScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "TokenScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "TokenScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = TokenGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "TokenGridScan prefix", __FILE__, __LINE__);
        const auto sliding = TokenGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "TokenGridScan sliding", __FILE__, __LINE__);
        CHECK(TokenGridScan::PositiveRuns(data) == 2, "TokenGridScan runs", __FILE__, __LINE__);
    }
    {
        TokenStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "TokenStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "TokenStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "TokenStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0189);

static void TestExtensionB0190()
{
    using namespace ASL::Extension::B0190;
    {
        SearchWindowMetric metric(4);
        metric.Push(1.0);
        metric.Push(3.0);
        metric.Push(5.0);
        CHECK(metric.Count() == 3 && metric.Sum() == 9.0 &&
                metric.Min() == 1.0 && metric.Max() == 5.0,
                "SearchWindowMetric window", __FILE__, __LINE__);
        metric.Push(7.0);
        metric.Push(9.0);
        CHECK(metric.Count() == 4 && metric.Average() == 6.0,
                "SearchWindowMetric rollover", __FILE__, __LINE__);
    }
    {
        SearchKeyIndex index(2);
        index.Put(ASL::String("a"), 168);
        index.Put(ASL::String("b"), 3);
        ASL::Int64 value = 0;
        CHECK(index.Get(ASL::String("a"), value) && value == 168,
                "SearchKeyIndex get", __FILE__, __LINE__);
        index.Put(ASL::String("c"), 8);
        CHECK(index.Count() == 2, "SearchKeyIndex bounded", __FILE__, __LINE__);
    }
    {
        SearchRuleValidator validator;
        CHECK(validator.Validate(ASL::String("alpha_1")),
                "SearchRuleValidator accept", __FILE__, __LINE__);
        CHECK(!validator.Validate(ASL::String("1bad!")),
                "SearchRuleValidator reject", __FILE__, __LINE__);
        CHECK(validator.Normalize(ASL::String("A__B.C")) == ASL::String("a-b-c"),
                "SearchRuleValidator normalize", __FILE__, __LINE__);
    }
    {
        SearchTokenLexer lexer;
        ASL::String k, v;
        CHECK(lexer.ParsePair(ASL::String("  alpha = 42 "), k, v) &&
                k == ASL::String("alpha") && v == ASL::String("42"),
                "SearchTokenLexer pair", __FILE__, __LINE__);
        CHECK(!lexer.ParsePair(ASL::String("# comment"), k, v),
                "SearchTokenLexer comment", __FILE__, __LINE__);
        CHECK(lexer.Tokenize(ASL::String("a  b c")).size() == 3,
                "SearchTokenLexer tokens", __FILE__, __LINE__);
    }
    {
        SearchScheduleQueue queue;
        CHECK(queue.Push(10, 1) && queue.Push(2, 2) && queue.Push(5, 3),
                "SearchScheduleQueue push", __FILE__, __LINE__);
        typename SearchScheduleQueue::Task task;
        CHECK(queue.Pop(task) && task.Deadline == 2 && task.Payload == 2,
                "SearchScheduleQueue pop order", __FILE__, __LINE__);
        CHECK(queue.Due(6).size() == 1, "SearchScheduleQueue due", __FILE__, __LINE__);
    }
    {
        const std::vector<ASL::Int64> data = {3, -1, 4, 2, -5};
        const auto prefix = SearchGridScan::PrefixSum(data);
        CHECK(prefix.size() == 6 && prefix[4] == 8 && prefix[5] == 3,
                "SearchGridScan prefix", __FILE__, __LINE__);
        const auto sliding = SearchGridScan::SlidingMax(data, 3);
        CHECK(sliding.size() == 3 && sliding[0] == 4 && sliding[2] == 4,
                "SearchGridScan sliding", __FILE__, __LINE__);
        CHECK(SearchGridScan::PositiveRuns(data) == 2, "SearchGridScan runs", __FILE__, __LINE__);
    }
    {
        SearchStateTracker tracker(0);
        CHECK(tracker.AddTransition(0, 1, 2) && tracker.AddTransition(2, 2, 3),
                "SearchStateTracker add", __FILE__, __LINE__);
        CHECK(tracker.Trigger(1) && tracker.State() == 2 && tracker.Trigger(2) &&
                tracker.State() == 3 && tracker.HistoryCount() == 2,
                "SearchStateTracker transitions", __FILE__, __LINE__);
        tracker.Reset();
        CHECK(tracker.State() == 0, "SearchStateTracker reset", __FILE__, __LINE__);
    }
}

EX_REGISTER(TestExtensionB0190);

