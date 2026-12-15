// ============================================================================
//  第 109 轮：Z-function / Manacher / 八叉树 / SQL 解析器
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md）：
//  Z/Manacher 对 305 组 Python 朴素算法，Octree 对 30 组随机点云暴力扫描，
//  SQL 对 23 组 sqlite3 语法与语义。
// ============================================================================
void TestRound109()
{
    using namespace ::ASL;

    // 1) Z-function
    {
        CHECK_SECTION("算法109 / Z-function 与线性模式查找");
        String error;
        Collections::List<SizeType> z;
        Algorithms::ZAlgorithm::Compute(String("aaaaaa"), z);
        CHECK(z.Count() == 6);
        CHECK(z[0] == 0 && z[1] == 5 && z[2] == 4 && z[5] == 1);

        Algorithms::ZAlgorithm::Compute(String("abacaba"), z);
        CHECK(z[0] == 0 && z[1] == 0 && z[2] == 1 && z[4] == 3);

        Collections::List<SizeType> hits;
        CHECK(Algorithms::ZAlgorithm::FindAll(String("ababa"), String("aba"), hits, error) == 2);
        CHECK(hits[0] == 0 && hits[1] == 2);
        CHECK(Algorithms::ZAlgorithm::FindAll(String("abc"), String("z"), hits, error) == 0);
        CHECK(!Algorithms::ZAlgorithm::FindAll(String("abc"), String(), hits, error));
        CHECK(!error.IsEmpty());
        CHECK(Algorithms::ZAlgorithm::FindAll(String("abcabc"), String("abc"), hits, error) == 2);

        Collections::List<SizeType> periods;
        Algorithms::ZAlgorithm::FindPeriods(String("ababab"), periods);
        CHECK(periods.Count() == 3);
        CHECK(periods[0] == 2 && periods[1] == 4 && periods[2] == 6);
        Algorithms::ZAlgorithm::FindPeriods(String("abcab"), periods);
        CHECK(periods.Count() == 2 && periods[0] == 3 && periods[1] == 5);  // 2 不是周期
        CHECK(Algorithms::ZAlgorithm::IsPeriodic(String("abcabcabc")));
        CHECK(!Algorithms::ZAlgorithm::IsPeriodic(String("abcab")));
        CHECK(Algorithms::ZAlgorithm::ShortestPeriod(String("abcabcabc")) == 3);
        CHECK(Algorithms::ZAlgorithm::LongestCommonPrefix(String("abcde"), String("abxyz")) == 2);
    }

    // 2) Manacher
    {
        CHECK_SECTION("算法109 / Manacher 回文");
        Collections::List<SizeType> odd, even;
        Algorithms::Manacher::OddRadii(String("aba"), odd);
        CHECK(odd.Count() == 3 && odd[1] == 2);
        Algorithms::Manacher::EvenRadii(String("abba"), even);
        CHECK(even[2] == 2);   // 缝隙在 b|b

        const Algorithms::PalindromeResult abba = Algorithms::Manacher::Longest(String("xabbaY"));
        CHECK(abba.Start == 1 && abba.Length == 4);
        const Algorithms::PalindromeResult aba = Algorithms::Manacher::Longest(String("xabay"));
        CHECK(aba.Start == 1 && aba.Length == 3);
        const Algorithms::PalindromeResult tie = Algorithms::Manacher::Longest(String("aaab"));
        CHECK(tie.Start == 0 && tie.Length == 3);   // 同长度取最早

        CHECK(Algorithms::Manacher::IsPalindrome(String("abba")));
        CHECK(Algorithms::Manacher::IsPalindrome(String("aba")));
        CHECK(!Algorithms::Manacher::IsPalindrome(String("abc")));
        CHECK(Algorithms::Manacher::IsPalindrome(String()));
        CHECK(Algorithms::Manacher::CountAll(String("aaa")) == 6);
        CHECK(Algorithms::Manacher::CountAll(String("abba")) == 6);

        // 与朴素中心扩展对拍若干固定串
        const char* samples[] = {"abcddcba", "aaaaaaaa", "abacabadabacaba", "", "xyz"};
        for (SizeType index = 0; index < sizeof(samples) / sizeof(samples[0]); ++index)
        {
            const String text = String(samples[index]);
            Algorithms::Manacher::OddRadii(text, odd);
            Algorithms::Manacher::EvenRadii(text, even);
            for (SizeType center = 0; center < text.Length(); ++center)
            {
                SizeType naiveOdd = 1;
                while (center >= naiveOdd && center + naiveOdd < text.Length() &&
                       text[center - naiveOdd] == text[center + naiveOdd])
                {
                    ++naiveOdd;
                }
                CHECK(odd[center] == naiveOdd);
                SizeType naiveEven = 0;
                while (center > naiveEven && center + naiveEven < text.Length() &&
                       text[center - naiveEven - 1] == text[center + naiveEven])
                {
                    ++naiveEven;
                }
                CHECK(even[center] == naiveEven);
            }
        }
    }

    // 3) 八叉树
    {
        CHECK_SECTION("算法109 / 八叉树空间索引");
        Algorithms::Octree tree(Numerics::Vector3(0, 0, 0), Numerics::Vector3(10, 10, 10), 4, 8);
        CHECK(tree.Insert(Numerics::Vector3(0, 0, 0), 0));
        CHECK(tree.Insert(Numerics::Vector3(1, 0, 0), 1));
        CHECK(tree.Insert(Numerics::Vector3(5, 5, 5), 2));
        CHECK(tree.Insert(Numerics::Vector3(-3, 2, 1), 3));
        CHECK(!tree.Insert(Numerics::Vector3(20, 0, 0), 4));   // 根盒外
        CHECK(!tree.Insert(Numerics::Vector3(NAN, 0, 0), 5));  // 非有限
        CHECK(tree.PointCount() == 4);

        Collections::List<SizeType> indices;
        CHECK(tree.RangeSphere(Numerics::Vector3(0, 0, 0), 1.5f, indices) == 2);
        CHECK(tree.RangeBox(Numerics::Vector3(-1, -1, -1), Numerics::Vector3(1, 1, 1), indices) == 2);
        CHECK(tree.RangeSphere(Numerics::Vector3(0, 0, 0), -1.0f, indices) == 0);
        CHECK(tree.RangeBox(Numerics::Vector3(1, 0, 0), Numerics::Vector3(-1, 0, 0), indices) == 0);

        Algorithms::OctreeHit nearest;
        CHECK(tree.Nearest(Numerics::Vector3(0.9f, 0, 0), nearest));
        CHECK(nearest.UserIndex == 1);
        Collections::List<Algorithms::OctreeHit> knn;
        CHECK(tree.KNearest(Numerics::Vector3(0, 0, 0), 3, knn));
        CHECK(knn.Count() == 3);
        CHECK(knn[0].UserIndex == 0 && knn[0].DistanceSquared == 0.0f);
        CHECK(knn[1].DistanceSquared <= knn[2].DistanceSquared);

        // 同一用户下标重复插入应更新坐标而非重复计数
        CHECK(tree.Insert(Numerics::Vector3(2, 2, 2), 0));
        CHECK(tree.PointCount() == 4);
        CHECK(tree.RangeSphere(Numerics::Vector3(0, 0, 0), 0.5f, indices) == 0);
    }

    // 4) SQL 解析器
    {
        CHECK_SECTION("数据109 / SQL 子集解析");
        String error;
        Data::SqlStatement statement;

        CHECK(Data::SqlParser(String("SELECT * FROM users")).Parse(statement, error));
        CHECK(statement.Kind == Data::SqlStatementKind::Select);
        CHECK(statement.Table == String("users"));
        CHECK(statement.Columns[0] == String("*"));
        CHECK(statement.ToSql() == String("SELECT * FROM users"));

        CHECK(Data::SqlParser(String("select id, name from t where id > 2 order by name desc limit 5 offset 1"))
                  .Parse(statement, error));
        CHECK(statement.Kind == Data::SqlStatementKind::Select);
        CHECK(statement.Columns.Count() == 2 && statement.Columns[1] == String("name"));
        CHECK(statement.Limit == 5 && statement.Offset == 1);
        CHECK(statement.OrderBy.Count() == 1 && statement.OrderBy[0].Descending);
        CHECK(statement.Where.Count() == 1);
        CHECK(statement.Where[0].Operator == String(">"));
        CHECK(statement.ToSql() == String("SELECT id, name FROM t WHERE id > 2 ORDER BY name DESC LIMIT 5 OFFSET 1"));

        CHECK(Data::SqlParser(String("SELECT DISTINCT name FROM t WHERE NOT (id = 2) OR name = 'x'"))
                  .Parse(statement, error));
        CHECK(statement.Distinct);
        CHECK(statement.Where[0].Kind == Data::SqlExpressionKind::Binary);
        CHECK(statement.Where[0].Operator == String("OR"));

        CHECK(Data::SqlParser(String("INSERT INTO t (id, name) VALUES (9, 'Bob''s')"))
                  .Parse(statement, error));
        CHECK(statement.Kind == Data::SqlStatementKind::Insert);
        CHECK(statement.Values[1].Text == String("Bob's"));
        CHECK(statement.ToSql() == String("INSERT INTO t (id, name) VALUES (9, 'Bob''s')"));

        CHECK(Data::SqlParser(String("UPDATE t SET name = 'Z', id = 3 WHERE id = 1"))
                  .Parse(statement, error));
        CHECK(statement.Kind == Data::SqlStatementKind::Update);
        CHECK(statement.AssignmentColumns.Count() == 2 && statement.Values.Count() == 2);
        CHECK(Data::SqlParser(String("DELETE FROM t WHERE id > 4")).Parse(statement, error));
        CHECK(statement.Kind == Data::SqlStatementKind::Delete);

        // 明确拒绝不支持的语法与错误输入
        const char* bad[] = {"SELECT FROM t", "SELECT * t", "DELETE t", "UPDATE t SET",
                             "SELECT * FROM t JOIN u", "SELECT * FROM t GROUP BY id",
                             "SELECT * FROM t WHERE", "", "garbage", "SELECT * FROM t WHERE id ="};
        for (SizeType index = 0; index < sizeof(bad) / sizeof(bad[0]); ++index)
        {
            CHECK(!Data::SqlParser(String(bad[index])).Parse(statement, error));
            CHECK(!error.IsEmpty());
        }
        CHECK(Data::SqlParser(String("SELECT * FROM t;")).Parse(statement, error));
    }
}
