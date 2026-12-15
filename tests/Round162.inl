// ============================================================================
//  第 162 轮：BWT / Move-To-Front / 差分编码 / 函数式随机访问列表
//  独立 oracle：tools/round162_oracle.py
//  编写期抓出的真 bug：BWT 逆变换的 LF 映射在重复字符上顺序错位（正变换正确、
//  逆变换内容错）；改为定义式"反复前置 L 列 + 排序"重建矩阵（n<=16，足够快）。
// ============================================================================
void TestRound162()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) BWT
    {
        CHECK_SECTION("算法162 / Burrows-Wheeler 变换");
        for (const auto& c : BwCases)
        {
            std::vector<char> text(reinterpret_cast<const char*>(c.text),
                                   reinterpret_cast<const char*>(c.text) + c.length);
            const auto transformed = Algorithms::BurrowsWheeler::Transform(text);
            CHECK(static_cast<int>(transformed.size()) == c.length + 1);
            for (int i = 0; i < c.length + 1; ++i)
            {
                CHECK(static_cast<unsigned char>(transformed[i]) == c.transformed[i]);
            }
            const auto restored = Algorithms::BurrowsWheeler::Inverse(transformed);
            CHECK(restored == text);
        }
        CHECK(Algorithms::BurrowsWheeler::Transform({}).empty());
        CHECK(Algorithms::BurrowsWheeler::Inverse({}).empty());
    }

    // 2) Move-To-Front
    {
        CHECK_SECTION("算法162 / Move-To-Front 变换");
        for (const auto& c : MfCases)
        {
            std::vector<UInt8> data(c.data, c.data + c.length);
            const auto codes = Algorithms::MoveToFront::Encode(data);
            for (int i = 0; i < c.length; ++i) { CHECK(codes[i] == c.codes[i]); }
            CHECK(Algorithms::MoveToFront::Decode(codes) == data);
        }
        const std::vector<UInt8> sample = {'a','a','a','b'};
        const auto codes = Algorithms::MoveToFront::Encode(sample);
        CHECK(codes.size() == 4 && codes[0] == 97 && codes[1] == 0 && codes[2] == 0);
        CHECK(Algorithms::MoveToFront::Decode(codes) == sample);
    }

    // 3) 差分编码
    {
        CHECK_SECTION("压缩162 / 一阶差分编码");
        for (const auto& c : DlCases)
        {
            std::vector<Int64> values;
            for (int i = 0; i < c.count; ++i) { values.push_back(c.values[i]); }
            const auto deltas = Compression::DeltaEncoding::Encode(values);
            for (int i = 0; i < c.count; ++i) { CHECK(deltas[i] == c.deltas[i]); }
            CHECK(Compression::DeltaEncoding::Decode(deltas) == values);
        }
        CHECK(Compression::DeltaEncoding::Encode({}).empty());
        CHECK(Compression::DeltaEncoding::Decode({}).empty());
    }

    // 4) 随机访问列表
    {
        CHECK_SECTION("集合162 / 函数式随机访问列表");
        for (const auto& c : RaCases)
        {
            Collections::RandomAccessList list;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { got = static_cast<Int32>(list.Cons(static_cast<SizeType>(op.version), op.index)); }
                else if (op.kind == 1)
                {
                    Int64 value = -1;
                    (void)list.Lookup(static_cast<SizeType>(op.version), static_cast<SizeType>(op.index), value);
                    got = static_cast<Int32>(value);
                }
                else { got = static_cast<Int32>(list.Length(static_cast<SizeType>(op.version))); }
                CHECK(got == op.expected);
            }
        }
        Collections::RandomAccessList list;
        const SizeType v1 = list.Cons(0, 10);
        const SizeType v2 = list.Cons(v1, 20);
        const SizeType branch = list.Cons(v1, 30);   // 从 v1 分叉
        Int64 value = 0;
        CHECK(list.Lookup(v2, 0, value) && value == 20);
        CHECK(list.Lookup(v2, 1, value) && value == 10);
        CHECK(list.Lookup(branch, 0, value) && value == 30);
        CHECK(list.Lookup(branch, 1, value) && value == 10);
        CHECK(list.Length(v1) == 1 && list.Length(v2) == 2 && list.Length(branch) == 2);
        CHECK(list.Cons(999, 1) == static_cast<SizeType>(-1));
        CHECK(!list.Lookup(v2, 5, value) && !list.Lookup(999, 0, value));
    }
}
