// ============================================================================
//  第 238 轮：GPU 参数布局（1 文件 / 7 能力，本体 Graphics/Compute）
//  oracle：tools/round238_oracle.py
//  全部 constexpr；std140 与 std430 的差异集中在数组步长与结构体对齐。
// ============================================================================
#include "../ASL/Graphics/Compute/ParameterLayout.h"

void TestRound238()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    constexpr TypeLayout vec3Layout = LayoutOf(ParameterType::Vec3, ShaderLayout::Std140);
    static_assert(vec3Layout.Size == 12 && vec3Layout.Alignment == 16);
    // std140 的 float 数组步长强制 16；std430 按自然对齐为 4
    static_assert(ArrayStride(ParameterType::Float, ShaderLayout::Std140) == 16);
    static_assert(ArrayStride(ParameterType::Float, ShaderLayout::Std430) == 4);
    static_assert(StructAlignment(8, ShaderLayout::Std140) == 16);
    static_assert(StructAlignment(8, ShaderLayout::Std430) == 8);

    CHECK_SECTION("本体238 / 布局对拍");
    for (const auto& c : PlCases)
    {
        LayoutBuilder builder;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
            {
                const TypeLayout info = LayoutOf(static_cast<ParameterType>(op.a),
                                                 static_cast<ShaderLayout>(op.b));
                got = static_cast<Int64>(info.Size) * 1000 + info.Alignment;
                break;
            }
            case 1:
                got = static_cast<Int64>(ArrayStride(static_cast<ParameterType>(op.a),
                                                      static_cast<ShaderLayout>(op.c)));
                break;
            case 2: builder.Reset(static_cast<ShaderLayout>(op.a)); got = 0; break;
            case 3: got = static_cast<Int64>(builder.Add(static_cast<ParameterType>(op.a))); break;
            case 4:
                got = static_cast<Int64>(builder.AddArray(static_cast<ParameterType>(op.a),
                                                           static_cast<UInt32>(op.b)));
                break;
            case 5:
                got = static_cast<Int64>(builder.AddStruct(static_cast<UInt64>(op.a),
                                                            static_cast<UInt64>(op.b)));
                break;
            case 6: got = static_cast<Int64>(builder.Size()); break;
            default: got = static_cast<Int64>(builder.Alignment()); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体238 / 嵌套与边界");
    {
        // std140：float + vec3 后接 vec4，vec3 占 12 字节但下一个成员必须 16 对齐
        LayoutBuilder builder(ShaderLayout::Std140);
        CHECK(builder.Add(ParameterType::Float) == 0);
        CHECK(builder.Add(ParameterType::Vec3) == 16);
        CHECK(builder.Add(ParameterType::Vec4) == 32);
        CHECK(builder.Size() == 48);

        // std430 下同样组合更紧凑
        LayoutBuilder packed(ShaderLayout::Std430);
        CHECK(packed.Add(ParameterType::Float) == 0);
        CHECK(packed.Add(ParameterType::Vec3) == 16);
        CHECK(packed.Add(ParameterType::Vec4) == 32);

        LayoutBuilder empty(ShaderLayout::Std140);
        CHECK(empty.Size() == 0);
        CHECK(empty.Alignment() == 16);          // std140 下限
        CHECK(RoundUp(0, 16) == 0);
        CHECK(RoundUp(17, 0) == 17);             // 零对齐原样返回
        CHECK(ArrayStride(ParameterType::Mat4, ShaderLayout::Std430) == 64);
    }
}
