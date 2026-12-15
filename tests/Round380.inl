// ============================================================================
//  第 380 轮：List initializer_list 批量追加与异常回滚
// ============================================================================
#include "../ASL/Collections/List.h"

#include <initializer_list>
#include <stdexcept>

struct List380CopyProbe
{
    inline static int Alive = 0;
    inline static int CopiesBeforeThrow = -1;

    int Value;

    explicit List380CopyProbe(int value) : Value(value) { ++Alive; }

    List380CopyProbe(const List380CopyProbe& other) : Value(other.Value)
    {
        if (CopiesBeforeThrow == 0) { throw std::runtime_error("copy probe"); }
        if (CopiesBeforeThrow > 0) { --CopiesBeforeThrow; }
        ++Alive;
    }

    ~List380CopyProbe() { --Alive; }
};

void TestRound380()
{
    using ASL::Collections::List;

    CHECK_SECTION("List380 / initializer_list 批量追加");
    {
        List<int> values;
        values.Reserve(32);
        values.PushBack(1);
        const auto capacity = values.Capacity();

        values.AddRange({2, 3, 5, 7, 11, 13, 17, 19});
        CHECK(values.Count() == 9);
        CHECK(values[0] == 1 && values[1] == 2 && values[8] == 19);
        CHECK(values.Capacity() == capacity);

        values.AddRange(std::initializer_list<int>{});
        CHECK(values.Count() == 9);
        CHECK(values.Capacity() == capacity);
    }

    CHECK_SECTION("List380 / 批量复制异常回滚");
    {
        List<List380CopyProbe> values;
        values.Reserve(8);
        values.EmplaceBack(99);
        const std::initializer_list<List380CopyProbe> incoming = {
            List380CopyProbe(1), List380CopyProbe(2), List380CopyProbe(3)};
        const int aliveBefore = List380CopyProbe::Alive;

        List380CopyProbe::CopiesBeforeThrow = 1;
        bool threw = false;
        try
        {
            values.AddRange(incoming);
        }
        catch (const std::runtime_error&)
        {
            threw = true;
        }
        List380CopyProbe::CopiesBeforeThrow = -1;

        CHECK(threw);
        CHECK(values.Count() == 1 && values[0].Value == 99);
        CHECK(List380CopyProbe::Alive == aliveBefore);
    }
    CHECK(List380CopyProbe::Alive == 0);
}
