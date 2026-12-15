// ============================================================================
//  第 253 轮：描述符池（1 文件 / 7 能力，本体 Graphics/Compute）
//  oracle：tools/round253_oracle.py
//  每类独立位图、连续槽分配，首次适配；失败前可用 CanAllocate 判定。
// ============================================================================
#include "../ASL/Graphics/Compute/DescriptorPool.h"

void TestRound253()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体253 / 描述符池对拍");
    for (const auto& c : Dp253Cases)
    {
        UInt32 capacities[DescriptorPool::KindCount] = {};
        for (UInt32 k = 0; k < DescriptorPool::KindCount; ++k)
        {
            capacities[k] = static_cast<UInt32>(c.caps[k]);
        }
        DescriptorPool pool(capacities);
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
            {
                const UInt32 slot = pool.Allocate(static_cast<UInt32>(op.a),
                                                  static_cast<UInt32>(op.b));
                got = (slot == DescriptorPool::InvalidSlot)
                    ? -1 : static_cast<Int64>(slot);
                break;
            }
            case 1: got = pool.Free(static_cast<UInt32>(op.a),
                                    static_cast<UInt32>(op.b)) ? 1 : 0; break;
            case 2: got = static_cast<Int64>(pool.Used(static_cast<UInt32>(op.a))); break;
            case 3: got = static_cast<Int64>(pool.FreeCount(static_cast<UInt32>(op.a))); break;
            case 4: got = static_cast<Int64>(pool.Peak(static_cast<UInt32>(op.a))); break;
            case 5:
            {
                const UInt32 slot = pool.FirstFree(static_cast<UInt32>(op.a));
                got = (slot == DescriptorPool::InvalidSlot)
                    ? -1 : static_cast<Int64>(slot);
                break;
            }
            default: got = pool.CanAllocate(static_cast<UInt32>(op.a),
                                             static_cast<UInt32>(op.b)) ? 1 : 0; break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体253 / 连续槽与非法输入");
    {
        UInt32 capacities[DescriptorPool::KindCount] = {4, 4, 4, 4, 4};
        DescriptorPool pool(capacities);
        CHECK(pool.CanAllocate(0, 4));
        CHECK(pool.Allocate(0, 4) == 0);
        CHECK(!pool.CanAllocate(0, 1));
        CHECK(pool.Allocate(0, 1) == DescriptorPool::InvalidSlot);
        CHECK(pool.FirstFree(0) == DescriptorPool::InvalidSlot);
        CHECK(pool.Used(0) == 4 && pool.Peak(0) == 4);

        // 非法只释放起始槽：slot 1 不是任何分配的起点
        CHECK(!pool.Free(0, 1));
        CHECK(pool.Free(0, 0));
        CHECK(pool.Used(0) == 0);
        CHECK(!pool.Free(0, 0));              // 重复释放

        // 非法类型、零数量、超容量都不改变池
        CHECK(pool.Allocate(5, 1) == DescriptorPool::InvalidSlot);
        CHECK(pool.Allocate(0, 0) == DescriptorPool::InvalidSlot);
        CHECK(pool.Allocate(0, 5) == DescriptorPool::InvalidSlot);
        CHECK(pool.Used(0) == 0);

        pool.Reset();
        CHECK(pool.Peak(0) == 0);
    }
}
