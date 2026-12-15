// ============================================================================
//  第 261 轮：间接命令布局（1 文件 / 6 能力，本体 Graphics/Compute）
//  oracle：tools/round261_oracle.py
//  只写调用方字节区；容量不足返回 false 且不动缓冲。
// ============================================================================
#include "../ASL/Graphics/Compute/IndirectCommandLayout.h"

void TestRound261()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    static_assert(IndirectCommandLayout::CommandBytes(IndirectCommandKind::Dispatch) == 12);
    static_assert(IndirectCommandLayout::CommandBytes(IndirectCommandKind::Draw) == 16);
    static_assert(IndirectCommandLayout::CommandBytes(IndirectCommandKind::DrawIndexed) == 20);
    static_assert(IndirectCommandLayout::RequiredBytes(IndirectCommandKind::Draw, 4) == 64);

    CHECK_SECTION("本体261 / 间接命令对拍");
    for (const auto& c : Ic261Cases)
    {
        unsigned char buffer[256] = {};
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                got = IndirectCommandLayout::WriteDispatch(
                    buffer, sizeof(buffer), static_cast<UInt64>(op.a),
                    IndirectDispatch{static_cast<UInt32>(op.b), static_cast<UInt32>(op.c),
                                     static_cast<UInt32>(op.d)}) ? 1 : 0;
                break;
            case 1:
                got = static_cast<Int64>(IndirectCommandLayout::ReadDispatch(
                    buffer, sizeof(buffer), static_cast<UInt64>(op.a)).GroupsX);
                break;
            case 2:
                got = IndirectCommandLayout::WriteDraw(
                    buffer, sizeof(buffer), static_cast<UInt64>(op.a),
                    IndirectDraw{static_cast<UInt32>(op.b), static_cast<UInt32>(op.c), 0, 0})
                    ? 1 : 0;
                break;
            case 3:
                got = static_cast<Int64>(IndirectCommandLayout::ReadDraw(
                    buffer, sizeof(buffer), static_cast<UInt64>(op.a)).VertexCount);
                break;
            case 4:
                got = static_cast<Int64>(IndirectCommandLayout::RequiredBytes(
                    static_cast<IndirectCommandKind>(op.a), static_cast<UInt64>(op.b)));
                break;
            case 5:
                got = static_cast<Int64>(IndirectCommandLayout::AlignOffset(
                    static_cast<UInt64>(op.a), static_cast<UInt64>(op.b)));
                break;
            default:
            {
                Int64 sum = 0;
                for (int k = 0; k < op.a; ++k) { sum += buffer[k]; }
                got = sum;
                break;
            }
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体261 / 容量边界与读回");
    {
        unsigned char small[16] = {};
        const IndirectDispatch dispatch{10, 20, 30};
        CHECK(!IndirectCommandLayout::WriteDispatch(small, sizeof(small), 8, dispatch));
        CHECK(IndirectCommandLayout::WriteDispatch(small, sizeof(small), 0, dispatch));
        const IndirectDispatch read = IndirectCommandLayout::ReadDispatch(
            small, sizeof(small), 0);
        CHECK(read.GroupsX == 10 && read.GroupsY == 20 && read.GroupsZ == 30);

        // 越界读回全零
        const IndirectDispatch outside = IndirectCommandLayout::ReadDispatch(
            small, sizeof(small), 8);
        CHECK(outside.GroupsX == 0 && outside.GroupsZ == 0);
        CHECK(!IndirectCommandLayout::WriteDispatch(nullptr, 100, 0, dispatch));
        CHECK(IndirectCommandLayout::AlignOffset(17, 4) == 20);
    }
}
