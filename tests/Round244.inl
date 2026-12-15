// ============================================================================
//  第 244 轮：瞬态资源别名（1 文件 / 2 能力，本体 Graphics/Compute）
//  oracle：tools/round244_oracle.py
//  只有生命周期重叠才复用；峰值按 16 字节收尾。
// ============================================================================
#include "../ASL/Graphics/Compute/ResourceAliasing.h"

void TestRound244()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体244 / 别名偏移与峰值");
    for (const auto& c : AliasCases)
    {
        TransientResource resources[8];
        for (int i = 0; i < c.count; ++i)
        {
            resources[i].Size = static_cast<UInt64>(c.resources[i].size);
            resources[i].Alignment = static_cast<UInt64>(c.resources[i].align);
            resources[i].FirstUse = static_cast<UInt32>(c.resources[i].first);
            resources[i].LastUse = static_cast<UInt32>(c.resources[i].last);
        }
        UInt64 offsets[8] = {0};
        const UInt64 peak = TransientAllocator::Plan(resources,
                                                     static_cast<SizeType>(c.count), offsets);
        CHECK(static_cast<long long>(peak) == c.peak);
        for (int i = 0; i < c.count; ++i)
        {
            CHECK(static_cast<long long>(offsets[i]) == c.offsets[i]);
        }
    }

    CHECK_SECTION("本体244 / 空输入与重叠判定");
    {
        CHECK(TransientAllocator::Plan(nullptr, 0, nullptr) == 0);

        const TransientResource single[1] = {{100, 16, 0, 0}};
        UInt64 offset[1] = {42};
        CHECK(TransientAllocator::Plan(single, 1, offset) == 112);
        CHECK(offset[0] == 0);

        // 生命周期相接但不重叠：可复用同一偏移
        const TransientResource sequential[2] = {{32, 16, 0, 0}, {32, 16, 1, 1}};
        UInt64 sequentialOffsets[2] = {0, 0};
        CHECK(TransientAllocator::Plan(sequential, 2, sequentialOffsets) == 32);
        CHECK(sequentialOffsets[0] == 0 && sequentialOffsets[1] == 0);

        // 完全重叠：必须错开
        const TransientResource overlapping[2] = {{32, 16, 0, 2}, {32, 16, 1, 3}};
        UInt64 overlappingOffsets[2] = {0, 0};
        CHECK(TransientAllocator::Plan(overlapping, 2, overlappingOffsets) == 64);
        CHECK(overlappingOffsets[0] == 0 && overlappingOffsets[1] == 32);

        // 只算峰值、不写偏移
        CHECK(TransientAllocator::Plan(overlapping, 2, nullptr) == 64);
    }
}
