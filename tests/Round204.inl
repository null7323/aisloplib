// ============================================================================
//  第 204 轮：单调栈与括号（1 文件 / 5 能力）
//  oracle：tools/round204_oracle.py
//  审计角度：栈下溢 —— 所有弹栈前判空，非法输入容错返回。
// ============================================================================
#include "../Extension/Algorithms/MonotonicStackClassics.h"

void TestRound204()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using M = Algorithms::MonotonicStackClassics;

    CHECK_SECTION("算法204 / 每日温度");
    for (const auto& c : DtNCases)
    {
        Int32 output[10] = {0};
        M::DailyTemperatures(c.temps, static_cast<SizeType>(c.count), output);
        for (int i = 0; i < c.count; ++i) { CHECK(output[i] == c.expected[i]); }
    }

    CHECK_SECTION("算法204 / 下一个更大元素");
    for (const auto& c : NgNCases)
    {
        Int32 output[10] = {0};
        M::NextGreaterCircular(c.values, static_cast<SizeType>(c.count), output);
        for (int i = 0; i < c.count; ++i) { CHECK(output[i] == c.expected[i]); }
    }

    CHECK_SECTION("算法204 / 最小栈");
    for (const auto& c : MsNCases)
    {
        Algorithms::MinStackLite stack;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { stack.Push(op.value); }
            else if (op.kind == 1) { stack.Pop(); }
            else if (op.kind == 2) { got = stack.Top(); }
            else { got = stack.Minimum(); }
            CHECK(got == op.expected);
        }
    }
    {
        Algorithms::MinStackLite stack;
        CHECK(stack.Top() == -1 && stack.Minimum() == -1);
        stack.Pop();   // 空栈弹栈不应崩溃
        CHECK(stack.Empty());
    }

    CHECK_SECTION("算法204 / 字符串解码");
    for (const auto& c : DsNCases)
    {
        const String decoded = M::DecodeString(StringView(c.text));
        CHECK(static_cast<int>(decoded.Length()) == c.outLength);
        Int32 checksum = 0;
        for (SizeType i = 0; i < decoded.Length(); ++i)
        {
            checksum += static_cast<unsigned char>(decoded[i]);
        }
        CHECK(checksum == c.checksum);
    }

    CHECK_SECTION("算法204 / 括号分数");
    for (const auto& c : SpNCases)
    {
        CHECK(M::ScoreOfParentheses(StringView(c.text)) == c.expected);
    }
}
