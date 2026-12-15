// ============================================================================
//  第 218 轮：一维线段树（1 文件 / 2 结构，放本体）
//  oracle：tools/round218_oracle.py
//  编写期抓出真 bug：查询没有下推懒标记，部分覆盖的区间会读到子节点的陈旧值
//  （区间加之后查单点就错）。修复：Query 改为可下推（非 const），进入子区间前 Push。
// ============================================================================
#include "../ASL/Algorithms/SegmentTree.h"

void TestRound218()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("本体218 / 线段树区间加");
    for (const auto& c : SegCases)
    {
        Int64 initial[10];
        for (int i = 0; i < 10; ++i) { initial[i] = c.initial[i]; }
        Algorithms::SegmentTree tree(initial, static_cast<SizeType>(c.size));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            const SizeType left = static_cast<SizeType>(op.a);
            const SizeType right = static_cast<SizeType>(op.b);
            if (op.kind == 0)
            {
                tree.AddRange(left, right, static_cast<Int64>(op.value));
            }
            else if (op.kind == 1)
            {
                CHECK(tree.RangeSum(left, right) == op.expected);
            }
            else if (op.kind == 2)
            {
                CHECK(tree.RangeMinimum(left, right) == op.expected);
            }
            else
            {
                CHECK(tree.RangeMaximum(left, right) == op.expected);
            }
        }
    }
    {
        // 回归：区间加后查单点（懒标记必须下推）
        const Int64 values[4] = {1, 2, 3, 4};
        Algorithms::SegmentTree tree(values, 4);
        tree.AddRange(0, 3, 5);
        CHECK(tree.RangeSum(1, 1) == 7);
        CHECK(tree.RangeMinimum(1, 1) == 7);
        tree.AddRange(1, 2, -10);
        // {6,7,8,9} 把 1..2 各减 10 → {6,-3,-2,9}，和为 10
        CHECK(tree.RangeSum(0, 3) == 10);
        CHECK(tree.RangeMinimum(0, 3) == -3);
        CHECK(tree.RangeMaximum(0, 3) == 9);
        // 边界：空树、逆序区间、越界
        Algorithms::SegmentTree empty(nullptr, 0);
        CHECK(empty.Size() == 0);
        CHECK(empty.RangeSum(0, 1) == 0);
        empty.AddRange(0, 1, 3);   // 空树加值应为无操作
        CHECK(empty.RangeMaximum(0, 0) == 0);
        CHECK(tree.RangeSum(3, 1) == 0);
        tree.AddRange(2, 99, 1);    // 右端越界应被钳制到 3
        CHECK(tree.RangeMaximum(3, 3) == 10);
    }

    CHECK_SECTION("本体218 / 线段树区间赋值");
    for (const auto& c : SegAsgCases)
    {
        Algorithms::SegmentTreeAssign tree(static_cast<SizeType>(c.size));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            const SizeType left = static_cast<SizeType>(op.a);
            const SizeType right = static_cast<SizeType>(op.b);
            if (op.kind == 0) { tree.AssignRange(left, right, static_cast<Int64>(op.value)); }
            else { CHECK(tree.RangeSum(left, right) == op.expected); }
        }
    }
    {
        // 回归：赋值后部分覆盖查询也要下推
        Algorithms::SegmentTreeAssign tree(5, 2);
        CHECK(tree.RangeSum(0, 4) == 10);
        tree.AssignRange(1, 3, 7);
        CHECK(tree.RangeSum(1, 1) == 7);
        CHECK(tree.RangeSum(0, 4) == 2 + 7 + 7 + 7 + 2);
        tree.AssignRange(0, 4, 0);
        CHECK(tree.RangeSum(0, 4) == 0);
        Algorithms::SegmentTreeAssign emptyTree(0);
        CHECK(emptyTree.RangeSum(0, 0) == 0);
        emptyTree.AssignRange(0, 0, 5);
        CHECK(emptyTree.RangeSum(0, 0) == 0);
    }
}
