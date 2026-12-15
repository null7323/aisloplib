// ============================================================================
//  第 379 轮：List 前向迭代器区间构造与一次扩容
// ============================================================================
#include "../ASL/Collections/List.h"

#include <forward_list>

void TestRound379()
{
    using ASL::UInt32;
    using ASL::SizeType;
    using ASL::Collections::List;

    CHECK_SECTION("List379 / 连续区间一次构造");
    {
        const UInt32 source[] = {3, 5, 7, 11, 13};
        List<UInt32> values(source, source + 5);
        CHECK(values.Count() == 5);
        CHECK(values[0] == 3 && values[4] == 13);

        values.Assign(source + 1, source + 4);
        CHECK(values.Count() == 3);
        CHECK(values[0] == 5 && values[2] == 11);

        values.Assign(source, source);
        CHECK(values.Count() == 0);
        CHECK(values.Capacity() >= 5);
    }

    CHECK_SECTION("List379 / 非连续前向迭代器");
    {
        std::forward_list<UInt32> source = {17, 19, 23, 29};
        List<UInt32> values(source.begin(), source.end());
        CHECK(values.Count() == 4);
        CHECK(values[0] == 17 && values[3] == 29);

        values.Assign(source.begin(), source.end());
        CHECK(values.Count() == 4);
        CHECK(values[1] == 19 && values[2] == 23);
    }

    CHECK_SECTION("List379 / 容量与顺序");
    {
        List<UInt32> values;
        values.Reserve(32);
        const UInt32 source[] = {31, 37, 41};
        values.Assign(source, source + 3);
        CHECK(values.Count() == 3);
        CHECK(values.Capacity() >= 32);
        CHECK(values[0] == 31 && values[2] == 41);
        CHECK(static_cast<SizeType>(values.End() - values.Begin()) == values.Count());
    }
}
