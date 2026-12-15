// ============================================================================
//  第 576 批：子数组经典问题（最大乘积 / 最长湍流 / 环形最大子段和）
// ============================================================================
#include "../Extension/Algorithms/SubarrayClassics.h"

static void TestRound576()
{
    using namespace ASL;
    using namespace ASL::Algorithms;

    CHECK_SECTION("本体576 / 最大乘积");
    {
        const Int32 values[] = {2, 3, -2, 4};
        CHECK(SubarrayClassics::MaximumProduct(values, 4) == 6);
        const Int32 mixed[] = {-2, 0, -1};
        CHECK(SubarrayClassics::MaximumProduct(mixed, 3) == 0);
        const Int32 negatives[] = {-2, -3, -4};
        CHECK(SubarrayClassics::MaximumProduct(negatives, 3) == 12);
        const Int32 single[] = {-7};
        CHECK(SubarrayClassics::MaximumProduct(single, 1) == -7);
        CHECK(SubarrayClassics::MaximumProduct(
                  static_cast<const Int32*>(nullptr), 0) == 0);
    }

    CHECK_SECTION("本体576 / 最长湍流");
    {
        const Int32 values[] = {9, 4, 2, 10, 7, 8, 8, 1, 9};
        CHECK(SubarrayClassics::LongestTurbulentLength(values, 9) == 5);
        const Int32 equal[] = {1, 1, 1};
        CHECK(SubarrayClassics::LongestTurbulentLength(equal, 3) == 1);
        const Int32 increasing[] = {1, 2, 3, 4};
        CHECK(SubarrayClassics::LongestTurbulentLength(increasing, 4) == 2);
        const Int32 decreasing[] = {4, 3, 2, 1};
        CHECK(SubarrayClassics::LongestTurbulentLength(decreasing, 4) == 2);
        const Int32 single[] = {5};
        CHECK(SubarrayClassics::LongestTurbulentLength(single, 1) == 1);
        CHECK(SubarrayClassics::LongestTurbulentLength(
                  static_cast<const Int32*>(nullptr), 0) == 0);
    }

    CHECK_SECTION("本体576 / 环形最大子段和");
    {
        const Int32 values[] = {5, -3, 5};
        CHECK(SubarrayClassics::MaximumSumCircular(values, 3) == 10);
        const Int32 mixed[] = {1, -2, 3, -2};
        CHECK(SubarrayClassics::MaximumSumCircular(mixed, 4) == 3);
        const Int32 wrapped[] = {3, -1, 2, -1};
        CHECK(SubarrayClassics::MaximumSumCircular(wrapped, 4) == 4);
        const Int32 negatives[] = {-3, -2, -3};
        CHECK(SubarrayClassics::MaximumSumCircular(negatives, 3) == -2);
        const Int32 single[] = {7};
        CHECK(SubarrayClassics::MaximumSumCircular(single, 1) == 7);
        CHECK(SubarrayClassics::MaximumSumCircular(
                  static_cast<const Int32*>(nullptr), 0) == 0);
    }
}
