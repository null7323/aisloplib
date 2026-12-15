// ============================================================================
//  第 260 轮：子资源范围（1 文件 / 7 能力，本体 Graphics/Compute）
//  oracle：tools/round260_oracle.py
//  重叠要求 mip 与 slice 同时相交；扁平索引按 mip 优先。
// ============================================================================
#include "../ASL/Graphics/Compute/SubresourceRange.h"

void TestRound260()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    // Normalize 会修改对象，不能在 constexpr 对象上调用；直接构造已归一化范围
    constexpr SubresourceRange all{0, 11, 0, 4};
    static_assert(all.Count() == 44);
    static_assert(all.MipAt(5) == 1);
    static_assert(all.SliceAt(5) == 1);

    CHECK_SECTION("本体260 / 范围语义对拍");
    for (const auto& c : Sr260Cases)
    {
        SubresourceRange ranges[2];
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
            {
                SubresourceRange candidate{static_cast<UInt32>(op.b), static_cast<UInt32>(op.c),
                                           static_cast<UInt32>(op.d), static_cast<UInt32>(op.e)};
                got = candidate.Normalize(static_cast<UInt32>(op.f),
                                          static_cast<UInt32>(op.g)) ? 1 : 0;
                ranges[op.a] = candidate;
                break;
            }
            case 1: got = static_cast<Int64>(ranges[op.a].Count()); break;
            case 2: got = SubresourceRange::Overlaps(ranges[op.a], ranges[op.b]) ? 1 : 0; break;
            case 3: got = SubresourceRange::Contains(ranges[op.a], ranges[op.b]) ? 1 : 0; break;
            case 4: got = static_cast<Int64>(SubresourceRange::IntersectionCount(
                        ranges[0], ranges[1])); break;
            case 5: got = static_cast<Int64>(ranges[op.b].MipAt(
                        static_cast<UInt64>(op.a))); break;
            default: got = static_cast<Int64>(ranges[op.b].SliceAt(
                        static_cast<UInt64>(op.a))); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体260 / 归一化边界与包含关系");
    {
        SubresourceRange clamped{3, 20, 2, 20};
        CHECK(clamped.Normalize(11, 4));
        CHECK(clamped.MipCount == 8 && clamped.SliceCount == 2);

        SubresourceRange bad{11, 1, 0, 1};
        CHECK(!bad.Normalize(11, 4));
        CHECK(!bad.IsValid() && bad.Count() == 0);

        const SubresourceRange mips{0, 11, 0, 1};
        const SubresourceRange slices{0, 1, 1, 1};   // mip 相交但 slice 不相交
        CHECK(!SubresourceRange::Overlaps(mips, slices));  // mip 相交但 slice 不相交
        CHECK(SubresourceRange::IntersectionCount(mips, slices) == 0);
        CHECK(SubresourceRange::Contains(all, mips));
        CHECK(!SubresourceRange::Contains(mips, all));
        CHECK(!SubresourceRange::Overlaps(bad, all));
    }
}
