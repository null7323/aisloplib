// ============================================================================
//  第 250 轮：纹理布局（1 文件 / 6 能力，本体 Graphics/Compute）
//  oracle：tools/round250_oracle.py
//  行间距按 256 字节对齐；BC 格式按 4x4 块折算。
// ============================================================================
#include "../ASL/Graphics/Compute/TextureLayout.h"

void TestRound250()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    static_assert(MipLevelCount(1024, 1024) == 11);
    static_assert(MipLevelCount(1, 1) == 1);
    static_assert(MipDimension(1024, 10) == 1);
    static_assert(RowPitch(1920, 4, 1) == 7680);          // 7680 已是 256 的倍数
    static_assert(RowPitch(100, 4, 1) == 512);            // 400 → 512
    static_assert(RowPitch(1920, 16, 4) == 7680);         // BC 格式：480 块 × 16
    static_assert(SubresourceIndex(3, 2, 11) == 3 + 22);

    CHECK_SECTION("本体250 / 布局语义对拍");
    for (const auto& c : TxCases)
    {
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: got = static_cast<Int64>(MipLevelCount(
                        static_cast<UInt32>(op.a), static_cast<UInt32>(op.b))); break;
            case 1: got = static_cast<Int64>(MipDimension(
                        static_cast<UInt32>(op.a), static_cast<UInt32>(op.b))); break;
            case 2: got = static_cast<Int64>(RowPitch(
                        static_cast<UInt32>(op.a), static_cast<UInt32>(op.b),
                        static_cast<UInt32>(op.c), static_cast<UInt32>(op.d))); break;
            case 3: got = static_cast<Int64>(SliceSize(
                        static_cast<UInt32>(op.a), static_cast<UInt32>(op.b),
                        static_cast<UInt32>(op.c), static_cast<UInt32>(op.d),
                        static_cast<UInt32>(op.e), static_cast<UInt32>(op.f))); break;
            case 4: got = static_cast<Int64>(TotalSize(
                        static_cast<UInt32>(op.b), static_cast<UInt32>(op.c),
                        static_cast<UInt32>(op.d), static_cast<UInt32>(op.e),
                        static_cast<UInt32>(op.f),
                        MipLevelCount(static_cast<UInt32>(op.b),
                                      static_cast<UInt32>(op.c)),
                        static_cast<UInt32>(op.a))); break;
            default: got = static_cast<Int64>(SubresourceIndex(
                        static_cast<UInt32>(op.a), static_cast<UInt32>(op.b),
                        static_cast<UInt32>(op.c))); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体250 / mip 累加与零尺寸");
    {
        // 256x256 RGBA8 完整链：每级都按 256 对齐行距
        const UInt64 slice = SliceSize(256, 256, 4, 1, 1, 9);
        // 每级大小 = 行间距(对齐 256) * 该级高
        CHECK(slice == 1024 * 256 + 512 * 128 + 256 * 64 + 256 * 32 + 256 * 16
              + 256 * 8 + 256 * 4 + 256 * 2 + 256 * 1);
        // 三层数组 → 三倍
        CHECK(TotalSize(256, 256, 4, 1, 1, 9, 3) == slice * 3);
        // 数组层数 0 按 1 层算
        CHECK(TotalSize(256, 256, 4, 1, 1, 9, 0) == slice);
        // 尺寸 0 与块 0 不 UB
        CHECK(MipLevelCount(0, 0) == 1);
        CHECK(RowPitch(0, 4, 0) == 256);
        CHECK(SliceSize(0, 0, 4, 0, 0, 0) == 256);
    }
}
