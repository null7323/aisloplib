// ============================================================================
//  第 132 轮附加扩展：格雷码 / 凸包优化 / 持久化栈
//  独立 oracle：tools/round132_algo_oracle.py
//  凸包 trick 初版冗余判定的不等号方向写反，导致 18 项查询错误；
//  探针阶段抓出并修正为 left >= right。
// ============================================================================
void TestRound132Algo()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 格雷码
    {
        CHECK_SECTION("算法132 / 格雷码双向转换");
        for (const auto& c : GcCases)
        {
            for (int i = 0; i < c.count; ++i)
            {
                CHECK(Algorithms::GrayCode::Encode(c.values[i]) == c.gray[i]);
                CHECK(Algorithms::GrayCode::Decode(c.gray[i]) == c.values[i]);
            }
        }
        for (UInt32 k = 0; k < 256; ++k)
        {
            CHECK(Algorithms::GrayCode::HammingDistance(Algorithms::GrayCode::Encode(k),
                                                        Algorithms::GrayCode::Encode(k + 1)) == 1);
        }
        CHECK(Algorithms::GrayCode::Encode(0) == 0);
        CHECK(Algorithms::GrayCode::Decode(0) == 0);
    }

    // 2) 凸包优化
    {
        CHECK_SECTION("算法132 / 凸包 trick 最大值查询");
        for (const auto& c : ChCases)
        {
            Algorithms::ConvexHullTrick cht;
            for (int i = 0; i < c.lineCount; ++i)
            {
                CHECK(cht.AddLine(c.lines[i].m, c.lines[i].b));
            }
            CHECK(!cht.AddLine(c.lines[c.lineCount - 1].m, 0));   // 斜率重复被拒
            Int64 out = 0;
            CHECK(!cht.Query(0, out) == (c.lineCount == 0));
            for (int i = 0; i < c.queryCount; ++i)
            {
                CHECK(cht.Query(c.xs[i], out));
                CHECK(out == c.expected[i]);
            }
        }

        Algorithms::ConvexHullTrick empty;
        Int64 out = 0;
        CHECK(!empty.Query(0, out));
        CHECK(empty.AddLine(1, 0));
        CHECK(empty.Count() == 1);
        CHECK(empty.Query(5, out) && out == 5);
    }

    // 3) 持久化栈
    {
        CHECK_SECTION("集合132 / 持久化栈");
        for (const auto& c : PsCases)
        {
            Collections::PersistentStack<Int32> stack;
            CHECK(stack.VersionCount() == 1);
            CHECK(stack.Count(0) == 0);
            Int32 value = 0;
            CHECK(!stack.Top(0, value));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                int got = 0;
                if (op.kind == 0)
                {
                    got = static_cast<int>(stack.Push(static_cast<SizeType>(op.version), op.value));
                }
                else if (op.kind == 1)
                {
                    value = 0;   // Top 失败时 oracle 期望 0，避免读到未初始化值
                    stack.Top(static_cast<SizeType>(op.version), value);
                    got = value;
                }
                else
                {
                    got = static_cast<int>(stack.Count(static_cast<SizeType>(op.version)));
                }
                CHECK(got == op.expected);
            }
        }

        Collections::PersistentStack<Int32> stack;
        const SizeType v1 = stack.Push(0, 10);
        const SizeType v2 = stack.Push(v1, 20);
        const SizeType branch = stack.Push(v1, 99);   // 从 v1 分叉
        Int32 value = 0;
        CHECK(stack.Top(v2, value) && value == 20);
        CHECK(stack.Top(branch, value) && value == 99);
        CHECK(stack.Top(v1, value) && value == 10);
        CHECK(stack.Count(v2) == 2 && stack.Count(branch) == 2 && stack.Count(v1) == 1);
        CHECK(stack.Push(999, 1) == static_cast<SizeType>(-1));   // 非法版本
        CHECK(stack.Count(999) == 0 && !stack.Top(999, value));
    }
}
