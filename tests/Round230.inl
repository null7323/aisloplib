// ============================================================================
//  第 230 轮：后端无关 GPU 计算描述符（1 文件 / 7 能力，本体 Graphics/Compute）
//  oracle：tools/round230_oracle.py
//  零开销验证：全部 constexpr / POD 风格，不调用任何图形 API、不分配内存。
// ============================================================================
#include "../ASL/Graphics/Compute/ComputeAbstractions.h"

void TestRound230()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    // 编译期即可完成 dispatch 计算与对齐校验
    constexpr ComputeDispatch compileTimeDispatch = MakeDispatch(1000, 1, 1, 64, 1, 1);
    static_assert(compileTimeDispatch.GroupsX == 16);
    static_assert(compileTimeDispatch.TotalThreads() == 16 * 64);
    static_assert(compileTimeDispatch.IsValid());
    static_assert(AlignTo(17, 8) == 24);
    static_assert(!KernelSignature::IsValidBinding(BufferBinding{8, 16, 4, true}));

    CHECK_SECTION("本体230 / 描述符语义对拍");
    for (const auto& c : CpCases)
    {
        ComputeDispatch current;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                current = MakeDispatch(static_cast<UInt32>(op.a), static_cast<UInt32>(op.b),
                                       static_cast<UInt32>(op.c), static_cast<UInt32>(op.d),
                                       static_cast<UInt32>(op.e), static_cast<UInt32>(op.f));
                got = static_cast<Int64>(current.GroupsX) * 10000
                    + current.GroupsY * 100 + current.GroupsZ;
                break;
            case 1: got = static_cast<Int64>(current.TotalThreads()); break;
            case 2: got = current.IsValid() ? 1 : 0; break;
            case 3: got = static_cast<Int64>(AlignTo(static_cast<UInt64>(op.a),
                                                    static_cast<UInt64>(op.b))); break;
            case 4:
                got = KernelSignature::IsValidBinding(BufferBinding{
                    static_cast<UInt32>(op.a), 16, static_cast<UInt64>(op.b), true}) ? 1 : 0;
                break;
            default:
            {
                ComputeLimits limits;
                limits.MaxThreadsPerGroup = static_cast<UInt32>(op.a);
                got = FitsLimits(current, limits) ? 1 : 0;
                break;
            }
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体230 / 签名校验与边界");
    {
        KernelSignature signature;
        CHECK(signature.IsValid());
        CHECK(signature.Bindings[0].Stride == 1);
        signature.Bindings[0] = BufferBinding{0, 128, 4, true};
        signature.Bindings[1] = BufferBinding{1, 128, 4, false};
        signature.BindingCount = 2;
        CHECK(signature.IsValid());
        signature.Bindings[1].Slot = 0;   // 槽位重复
        CHECK(!signature.IsValid());
        signature.Bindings[1].Slot = 1;
        signature.Bindings[1].Stride = 0;
        CHECK(!signature.IsValid());

        // 零局部尺寸：组数为 0，dispatch 判非法但不 UB
        const ComputeDispatch zero = MakeDispatch(100, 1, 1, 0, 1, 1);
        CHECK(zero.GroupsX == 0);
        CHECK(!zero.IsValid());
        CHECK(AlignTo(100, 0) == 100);    // 非法对齐原样返回
        CHECK(CeilDivide(7, 0) == 0);
    }
}
