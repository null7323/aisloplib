// ============================================================================
//  第 254 轮：逐帧上传环（1 文件 / 8 能力，本体 Graphics/Compute）
//  oracle：tools/round254_oracle.py
//  回绕时强制回收全部残留——调用方需保证已过 fence。
// ============================================================================
#include "../ASL/Graphics/Compute/UploadRing.h"

void TestRound254()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体254 / 上传环对拍");
    for (const auto& c : Ur254Cases)
    {
        UploadRing ring(static_cast<UInt64>(c.capacity), static_cast<UInt32>(c.retention));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: ring.BeginFrame(static_cast<UInt32>(op.a)); break;
            case 1:
            {
                const UInt64 offset = ring.Allocate(static_cast<UInt64>(op.a),
                                                    static_cast<UInt64>(op.b));
                got = (offset == UploadRing::InvalidOffset) ? -1 : static_cast<Int64>(offset);
                break;
            }
            case 2: got = static_cast<Int64>(ring.LiveBytes()); break;
            case 3: got = static_cast<Int64>(ring.RetiredBytes()); break;
            case 4: got = static_cast<Int64>(ring.AllocationCount()); break;
            case 5: got = static_cast<Int64>(ring.WrapCount()); break;
            case 6: got = static_cast<Int64>(ring.Cursor()); break;
            default: got = ring.CanAllocate(static_cast<UInt64>(op.a)) ? 1 : 0; break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体254 / 回收、回绕与失败");
    {
        UploadRing ring(256, 2);
        ring.BeginFrame(10);
        CHECK(ring.Allocate(64, 64) == 0);
        CHECK(ring.Allocate(64, 64) == 64);
        CHECK(ring.LiveBytes() == 128);
        CHECK(ring.AllocationCount() == 2);

        // retention=2：帧 11 不回收，帧 12 回收帧 10 的分配
        ring.BeginFrame(11);
        CHECK(ring.LiveBytes() == 128);
        ring.BeginFrame(12);
        CHECK(ring.LiveBytes() == 0);
        CHECK(ring.RetiredBytes() == 128);
        CHECK(ring.AllocationCount() == 0);

        // 单次请求超容量 → 回绕后仍失败
        CHECK(ring.Allocate(300, 1) == UploadRing::InvalidOffset);
        CHECK(ring.Cursor() == 0);
        CHECK(ring.WrapCount() == 1);

        ring.Reset();
        CHECK(ring.RetiredBytes() == 0);
        CHECK(ring.WrapCount() == 0);
        CHECK(ring.Cursor() == 0);

        UploadRing empty(0, 1);
        CHECK(empty.Allocate(1, 1) == UploadRing::InvalidOffset);
        CHECK(!empty.CanAllocate(1));
    }
}
