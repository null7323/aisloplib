// ============================================================================
//  第 259 轮：GPU 缓冲视图（1 文件 / 7 能力，本体 Graphics/Compute）
//  oracle：tools/round259_oracle.py
//  纯描述符；乘法用 UInt64 承接，先除后乘避免溢出误判。
// ============================================================================
#include "../ASL/Graphics/Compute/BufferView.h"

void TestRound259()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    constexpr BufferView full{1024, 64, 16, 8};
    static_assert(full.IsValid());
    static_assert(full.ByteLength() == 128);
    static_assert(full.OffsetOf(3) == 112);
    static_assert(full.Contains(7) && !full.Contains(8));
    static_assert(full.RemainingBytes() == 832);
    static_assert(!(BufferView{100, 90, 16, 8}.IsValid()));

    CHECK_SECTION("本体259 / 缓冲视图对拍");
    for (const auto& c : Bv259Cases)
    {
        BufferView view;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                view = BufferView{static_cast<UInt64>(op.a), static_cast<UInt64>(op.b),
                                  static_cast<UInt64>(op.c), static_cast<UInt64>(op.d)};
                got = view.IsValid() ? 1 : 0;
                break;
            case 1: got = static_cast<Int64>(view.ByteLength()); break;
            case 2: got = static_cast<Int64>(view.OffsetOf(static_cast<UInt64>(op.a))); break;
            case 3: got = view.Contains(static_cast<UInt64>(op.a)) ? 1 : 0; break;
            case 4:
            {
                const BufferView sub = view.Subview(static_cast<UInt64>(op.a),
                                                    static_cast<UInt64>(op.b));
                got = sub.IsValid() ? static_cast<Int64>(sub.Offset) : -1;
                break;
            }
            case 5:
            {
                const BufferView sub = view.Subview(static_cast<UInt64>(op.a),
                                                    static_cast<UInt64>(op.b));
                got = sub.IsValid() ? static_cast<Int64>(sub.ByteLength()) : -1;
                break;
            }
            case 6: got = static_cast<Int64>(view.AlignedOffset()); break;
            default: got = static_cast<Int64>(view.RemainingBytes()); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体259 / 子视图与溢出防护");
    {
        const BufferView invalid = BufferView{100, 90, 16, 8}.Subview(0, 1);
        CHECK(!invalid.IsValid());
        CHECK(invalid.ByteLength() == 0);
        CHECK(invalid.AlignedOffset() == 0);
        CHECK(invalid.RemainingBytes() == 0);

        // 用极大步长构造：不能因 UInt64 溢出而被误判为合法
        const BufferView overflow{0xFFFFFFFFFFFFFFFFull, 0,
                                  0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull};
        CHECK(!overflow.IsValid());

        const BufferView sub = full.Subview(2, 4);
        CHECK(sub.IsValid());
        CHECK(sub.Offset == 96);
        CHECK(sub.Count == 4);
        CHECK(sub.ByteLength() == 64);
        CHECK(!full.Subview(8, 1).IsValid());   // 起点越界
        CHECK(!full.Subview(0, 9).IsValid());   // 数量越界
        CHECK(!full.Subview(2, 0).IsValid());   // 数量为零
    }
}
