// ============================================================================
//  第 247 轮：显存堆子分配（1 文件 / 7 能力，本体 Graphics/Compute）
//  oracle：tools/round247_oracle.py
//  首次适配 + 对齐 + 相邻空闲块合并；同输入必须同结果。
// ============================================================================
#include "../ASL/Graphics/Compute/HeapSuballocator.h"

void TestRound247()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体247 / 分配语义对拍");
    for (const auto& c : HpCases)
    {
        HeapSuballocator heap(static_cast<UInt64>(c.total));
        heap.Reset();
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
            {
                const UInt64 offset = heap.Allocate(static_cast<UInt64>(op.a),
                                                    static_cast<UInt64>(op.b));
                got = (offset == HeapSuballocator::InvalidOffset)
                    ? -1 : static_cast<Int64>(offset);
                break;
            }
            case 1: got = heap.Free(static_cast<UInt64>(op.a)) ? 1 : 0; break;
            case 2: got = static_cast<Int64>(heap.Used()); break;
            case 3: got = static_cast<Int64>(heap.PeakUsed()); break;
            case 4: got = static_cast<Int64>(heap.LargestFreeBlock()); break;
            case 5: got = static_cast<Int64>(heap.FreeBlockCount()); break;
            default: got = static_cast<Int64>(heap.FragmentationBasisPoints()); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体247 / 切分后合并回整块");
    {
        HeapSuballocator heap(1024, 64);
        const UInt64 first = heap.Allocate(256, 64);
        CHECK(first == 0);
        CHECK(heap.FreeBlockCount() == 1);
        CHECK(heap.LargestFreeBlock() == 768);

        const UInt64 second = heap.Allocate(100, 128);
        CHECK(second == 256);                 // 256 已满足 128 对齐
        CHECK(heap.Used() == 356);
        CHECK(heap.LargestFreeBlock() == 668);
        CHECK(heap.PeakUsed() == 356);

        CHECK(heap.Free(first));
        CHECK(heap.Free(second));
        CHECK(heap.Used() == 0);
        CHECK(heap.FreeBlockCount() == 1);    // 全部释放后必须合并回一整块
        CHECK(heap.LargestFreeBlock() == 1024);
        CHECK(heap.FragmentationBasisPoints() == 0);

        // 放不下时失败且不改状态
        CHECK(heap.Allocate(2048, 64) == HeapSuballocator::InvalidOffset);
        CHECK(heap.Used() == 0);
        CHECK(heap.Allocate(0, 64) == HeapSuballocator::InvalidOffset);

        // 对齐参数为 0 时用构造时的默认对齐
        CHECK(heap.Allocate(64, 0) == 0);
        CHECK(heap.Allocate(64, 0) == 64);
    }

    CHECK_SECTION("本体247 / 前后同时留空（leading + trailing）");
    {
        HeapSuballocator heap(1024, 16);
        const UInt64 first = heap.Allocate(11, 16);   // 0..10，空闲从 11 开始
        CHECK(first == 0);
        const UInt64 second = heap.Allocate(16, 64);  // 对齐到 64，前后都要留
        CHECK(second == 64);
        CHECK(heap.Used() == 27);
        CHECK(heap.FreeBlockCount() == 2);            // [11,53) 与 [80,1024)
        CHECK(heap.LargestFreeBlock() == 944);

        CHECK(heap.Free(first));                      // [0,11) 与 [11,53) 合并成 [0,64)
        CHECK(heap.Free(second));                     // [64,80) 回填后整块合拢
        CHECK(heap.Used() == 0);
        CHECK(heap.FreeBlockCount() == 1);
        CHECK(heap.LargestFreeBlock() == 1024);
        CHECK(heap.FragmentationBasisPoints() == 0);
    }
}
