// ============================================================================
//  第 213 轮：树状数组（复用核心 Collections，仅补区间加 + 区间和）
//  oracle：tools/round213_oracle.py
//  审计角度：核心已有 Collections/FenwickTree（单点加 / 前缀和 / 二分定位）
//  与 Collections/Fenwick2D（二维点加 + 子矩阵和），本轮不再重复实现，
//  只补缺失的 FenwickRangeAdd，并把测试改为直接对核心结构对拍。
//  树状数组只在循环里做加法与 lowbit 递增，天然没有索引回退下溢。
// ============================================================================
#include "../ASL/Collections/FenwickTree.h"
#include "../ASL/Collections/Fenwick2D.h"

void TestRound213()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("本体213 / Fenwick 单点加");
    for (const auto& c : FenwickAddCases)
    {
        Collections::FenwickTree tree(static_cast<SizeType>(c.size));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            if (op.kind == 0)
            {
                tree.Add(op.a, static_cast<Int64>(op.b));
            }
            else if (op.kind == 1)
            {
                // 向量里的前缀是闭区间 [0, a]，核心 API 的 end 是排他上界。
                CHECK(tree.PrefixSum(op.a + 1) == op.expected);
            }
            else if (op.kind == 2)
            {
                CHECK(tree.RangeSum(op.a, op.b + 1) == op.expected);
            }
            else
            {
                CHECK(static_cast<int>(tree.LowerBound(static_cast<Int64>(op.a))) == op.expected);
            }
        }
    }
    // 边界：空树、target<=0、越界下标
    {
        Collections::FenwickTree empty(0);
        CHECK(empty.Size() == 0);
        CHECK(empty.PrefixSum(0) == 0);
        CHECK(empty.RangeSum(0, 3) == 0);
        CHECK(empty.LowerBound(5) == 0);
        empty.Add(0, 7);   // 越界忽略，不应崩
        CHECK(empty.PrefixSum(0) == 0);
    }
    {
        Collections::FenwickTree tree(4);
        tree.Add(0, 3);
        tree.Add(3, 4);
        CHECK(tree.PrefixSum(4) == 7);
        CHECK(tree.LowerBound(0) == 0);    // target<=0 固定返回 0
        CHECK(tree.LowerBound(1) == 0);
        CHECK(tree.LowerBound(4) == 3);    // 前 3 个元素只有 3，第 4 个才凑到 4
        CHECK(tree.LowerBound(100) == 4);  // 全数组和不足 → Size()
        CHECK(tree.RangeSum(2, 1) == 0);   // 逆序区间
    }

    CHECK_SECTION("本体213 / 区间加区间和");
    for (const auto& c : FenwickRangeCases)
    {
        Collections::FenwickRangeAdd tree(static_cast<SizeType>(c.size));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            if (op.kind == 0)
            {
                tree.AddRange(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b),
                              static_cast<Int64>(op.value));
            }
            else if (op.kind == 1)
            {
                CHECK(tree.PrefixSum(static_cast<SizeType>(op.a)) == op.expected);
            }
            else
            {
                CHECK(tree.RangeSum(static_cast<SizeType>(op.a),
                                    static_cast<SizeType>(op.b)) == op.expected);
            }
        }
    }

    CHECK_SECTION("本体213 / 二维 BIT");
    for (const auto& c : Fenwick2dCases)
    {
        Collections::Fenwick2D<Int64> tree;
        tree.Build(static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            if (op.kind == 0)
            {
                tree.Add(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b),
                         static_cast<Int64>(op.c));
            }
            else if (op.kind == 1)
            {
                CHECK(tree.SubmatrixSum(0, 0, static_cast<SizeType>(op.a),
                                        static_cast<SizeType>(op.b)) == op.expected);
            }
            else
            {
                CHECK(tree.SubmatrixSum(static_cast<SizeType>(op.a),
                                        static_cast<SizeType>(op.b),
                                        static_cast<SizeType>(op.c),
                                        static_cast<SizeType>(op.d)) == op.expected);
            }
        }
    }

    CHECK_SECTION("本体213 / 二维 BIT 边界（非方阵 / 空维）");
    {
        Collections::Fenwick2D<Int64> emptyRows;
        emptyRows.Build(0, 5);
        CHECK(emptyRows.Rows() == 0 && emptyRows.Cols() == 5);
        CHECK(emptyRows.SubmatrixSum(0, 0, 0, 0) == 0);
        emptyRows.Add(0, 0, 3);   // 空矩阵点加是 no-op
        CHECK(emptyRows.Point(0, 0) == 0);

        Collections::Fenwick2D<Int64> emptyCols;
        emptyCols.Build(3, 0);
        CHECK(emptyCols.SubmatrixSum(0, 0, 2, 0) == 0);

        Collections::Fenwick2D<Int64> wide;
        wide.Build(2, 5);
        wide.Add(1, 4, 7);
        CHECK(wide.Point(1, 4) == 7);
        CHECK(wide.SubmatrixSum(0, 0, 1, 4) == 7);
        CHECK(wide.SubmatrixSum(2, 0, 2, 4) == 0);   // 越界行返回 0
        CHECK(wide.SubmatrixSum(1, 4, 1, 4) == 7);   // 单点区间
    }
}
