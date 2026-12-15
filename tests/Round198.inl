// ============================================================================
//  第 198 轮：栈与链表（1 文件 / 3 能力）
//  oracle：tools/round198_oracle.py
// ============================================================================
#include "../Extension/Algorithms/StackListClassics.h"

void TestRound198()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("算法198 / 逆波兰式求值");
    for (const auto& c : RpnNCases)
    {
        CHECK(Algorithms::StackListClassics::EvaluateRpn(
            c.tokens, static_cast<SizeType>(c.count)) == c.expected);
    }

    CHECK_SECTION("算法198 / 两数相加链表");
    for (const auto& c : AddNCases)
    {
        Int32 output[16] = {0};
        const SizeType count = Algorithms::StackListClassics::AddTwoNumbers(
            c.a, static_cast<SizeType>(c.na), c.b, static_cast<SizeType>(c.nb), output);
        for (SizeType i = 0; i < count && i < 9; ++i)
        {
            CHECK(output[i] == c.result[i]);
        }
    }

    CHECK_SECTION("算法198 / 合并 K 个有序链表");
    for (const auto& c : MklNCases)
    {
        SizeType lengths[4];
        for (int i = 0; i < 4; ++i) { lengths[i] = static_cast<SizeType>(c.lengths[i]); }
        Int32 output[16] = {0};
        const SizeType count = Algorithms::StackListClassics::MergeKSortedLists(
            lengths, static_cast<SizeType>(c.listCount), c.values, output);
        CHECK(static_cast<int>(count) == c.resultCount);
        for (int i = 0; i < c.resultCount; ++i) { CHECK(output[i] == c.result[i]); }
    }
}
