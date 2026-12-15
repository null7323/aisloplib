// ============================================================================
//  第 110 轮：B+树 / Lagrange 插值 / 侵入式引用计数
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md）：
//  B+树对 std::map 60 轮随机操作，Lagrange 对 Python 朴素公式 121 组，
//  IntrusivePtr 对 Python 引用计数状态机 60 组事件序列。
// ============================================================================
void TestRound110()
{
    using namespace ::ASL;

    // 1) B+树
    {
        CHECK_SECTION("集合110 / B+树有序索引");
        Collections::BPlusTree<Int32, Int32> tree(6);
        CHECK(tree.Count() == 0);
        CHECK(tree.Insert(5, 50));
        CHECK(tree.Insert(2, 20));
        CHECK(tree.Insert(9, 90));
        CHECK(!tree.Insert(5, 55));   // 覆盖
        CHECK(tree.Count() == 3);

        Int32 value = -1;
        CHECK(tree.Find(5, value) && value == 55);
        CHECK(tree.Find(2, value) && value == 20);
        CHECK(!tree.Find(7, value));
        CHECK(tree.Contains(9) && !tree.Contains(7));

        Collections::List<Int32> keys, values;
        CHECK(tree.ToList(keys, values) == 3);
        CHECK(keys[0] == 2 && keys[1] == 5 && keys[2] == 9);
        CHECK(values[0] == 20 && values[1] == 55 && values[2] == 90);

        CHECK(tree.RangeQuery(3, 8, keys, values) == 1);
        CHECK(keys[0] == 5 && values[0] == 55);
        CHECK(tree.RangeQuery(0, 100, keys, values) == 3);
        CHECK(tree.RangeQuery(8, 3, keys, values) == 0);   // 逆序区间

        CHECK(tree.Remove(5));
        CHECK(!tree.Remove(5));
        CHECK(tree.Count() == 2);
        CHECK(!tree.Find(5, value));
        CHECK(tree.Find(9, value) && value == 90);

        // 分裂 + 删除后仍有序
        Collections::BPlusTree<Int32, Int32> large(4);
        for (Int32 i = 0; i < 200; ++i)
        {
            tree.Insert(i, i * 2);
        }
        for (Int32 i = 0; i < 200; i += 3)
        {
            tree.Remove(i);
        }
        CHECK(tree.Count() == 200 - 67);
        CHECK(tree.ToList(keys, values) == tree.Count());
        bool sorted = true;
        for (SizeType i = 1; i < keys.Count(); ++i)
        {
            sorted = sorted && keys[i - 1] < keys[i];
        }
        CHECK(sorted);
        CHECK(tree.RangeQuery(50, 150, keys, values) > 0);

        tree.Clear();
        CHECK(tree.Count() == 0 && !tree.Contains(9));
    }

    // 2) Lagrange 插值
    {
        CHECK_SECTION("数学110 / Lagrange 重心插值");
        String error;
        Collections::List<Float64> nodes;
        nodes.Add(-2.0); nodes.Add(0.0); nodes.Add(2.0);
        Collections::List<Float64> values;
        values.Add(4.0); values.Add(0.0); values.Add(4.0);   // x²
        Mathematics::LagrangeInterpolator<Float64> interp;
        CHECK(interp.Fit(nodes, values, error));
        CHECK(error.IsEmpty());
        CHECK(interp.IsFitted() && interp.NodeCount() == 3);
        CHECK(interp.Evaluate(-2.0) == 4.0);   // 插值条件精确成立
        CHECK(interp.Evaluate(0.0) == 0.0);
        CHECK(interp.Evaluate(2.0) == 4.0);
        CHECK(std::abs(interp.Evaluate(1.0) - 1.0) < 1e-12);
        CHECK(std::abs(interp.Evaluate(-1.5) - 2.25) < 1e-12);

        // 输入顺序无关
        Collections::List<Float64> shuffledNodes;
        shuffledNodes.Add(2.0); shuffledNodes.Add(-2.0); shuffledNodes.Add(0.0);
        Collections::List<Float64> shuffledValues;
        shuffledValues.Add(4.0); shuffledValues.Add(4.0); shuffledValues.Add(0.0);
        Mathematics::LagrangeInterpolator<Float64> shuffled;
        CHECK(shuffled.Fit(shuffledNodes, shuffledValues, error));
        CHECK(std::abs(shuffled.Evaluate(1.0) - interp.Evaluate(1.0)) < 1e-12);

        // 线性函数 + 批量求值
        Collections::List<Float64> lineNodes;
        lineNodes.Add(0.0); lineNodes.Add(1.0);
        Collections::List<Float64> lineValues;
        lineValues.Add(1.0); lineValues.Add(3.0);
        Mathematics::LagrangeInterpolator<Float64> line;
        CHECK(line.Fit(lineNodes, lineValues, error));
        Collections::List<Float64> positions;
        positions.Add(0.5); positions.Add(2.0);
        Collections::List<Float64> outputs;
        CHECK(line.EvaluateBatch(positions, outputs) == 2);
        CHECK(std::abs(outputs[0] - 2.0) < 1e-12);
        CHECK(std::abs(outputs[1] - 5.0) < 1e-12);

        // 失败路径
        Mathematics::LagrangeInterpolator<Float64> bad;
        CHECK(!bad.Fit(Collections::List<Float64>(), Collections::List<Float64>(), error));
        CHECK(!error.IsEmpty());
        Collections::List<Float64> one;
        one.Add(1.0);
        CHECK(!bad.Fit(one, one, error));
        Collections::List<Float64> repeated;
        repeated.Add(0.0); repeated.Add(0.0);
        CHECK(!bad.Fit(repeated, repeated, error));
        CHECK(bad.Evaluate(1.0) == 0.0);   // 未拟合返回 0
    }

    // 3) 侵入式引用计数
    {
        CHECK_SECTION("内存110 / 侵入式引用计数");

        Int32 destructions = 0;
        struct Counted final : Memory::IntrusiveRefCounted
        {
            Int32* Counter;
            Int32 Id;
            Counted(Int32 id, Int32* counter) : Counter(counter), Id(id) {}
            ~Counted() override { ++(*Counter); }
        };

        CHECK(destructions == 0);
        Counted* raw = new Counted(1, &destructions);
        CHECK(raw->UseCount() == 1);
        {
            Memory::IntrusivePtr<Counted> first = Memory::IntrusivePtr<Counted>::Adopt(raw);
            CHECK(first.UseCount() == 1);
            {
                Memory::IntrusivePtr<Counted> second(first);
                CHECK(first.UseCount() == 2 && second.UseCount() == 2);
                Memory::IntrusivePtr<Counted> moved(std::move(second));
                CHECK(second.Get() == nullptr);
                CHECK(moved.UseCount() == 2 && moved->Id == 1);
            }
            CHECK(first.UseCount() == 1);
            CHECK(destructions == 0);
        }
        CHECK(destructions == 1);

        // 从裸指针构造会 AddRef；两份指针析构后仍销毁一次
        Counted* another = new Counted(2, &destructions);
        {
            Memory::IntrusivePtr<Counted> a(another);
            CHECK(a.UseCount() == 2);
            Memory::IntrusivePtr<Counted> b(another);
            CHECK(a.UseCount() == 3);
            a.Reset();
            CHECK(b.UseCount() == 2);
            CHECK(destructions == 1);
            another->Release();   // 归还构造者持有的那一份，否则对象永不析构
        }
        CHECK(destructions == 2);

        // 空指针与自赋值
        Memory::IntrusivePtr<Counted> empty;
        CHECK(!empty && empty.Get() == nullptr && empty.UseCount() == 0);
        empty.Reset();
        Counted* third = new Counted(3, &destructions);
        Memory::IntrusivePtr<Counted> owner = Memory::IntrusivePtr<Counted>::Adopt(third);
        owner = owner;
        CHECK(owner.UseCount() == 1 && owner->Id == 3);
        Memory::IntrusivePtr<Counted> assigned = Memory::IntrusivePtr<Counted>::Adopt(new Counted(4, &destructions));
        assigned = owner;    // 先加后减，原对象被销毁
        CHECK(destructions == 3);
        CHECK(assigned.UseCount() == 2);
    }
}
