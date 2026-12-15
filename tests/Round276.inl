// ============================================================================
//  第 276 轮：量化内核（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round276_oracle.py
//  SSE2 一次打包 16 个 int8；两段 packs 自带饱和夹取。
// ============================================================================
#include "../ASL/Numerics/QuantizeKernels.h"

#include <cmath>

void TestRound276()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体276 / 量化语义对拍");
    for (const auto& c : Qk276Cases)
    {
        Float32 scale = 1.0f;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Float32 got = 0.0f;
            switch (op.kind)
            {
            case 0:
                scale = QuantizeKernels::ComputeScale(op.a, op.b);
                got = scale;
                break;
            case 1: got = static_cast<Float32>(QuantizeKernels::Quantize(op.a, scale)); break;
            case 2: got = QuantizeKernels::Dequantize(static_cast<Int8>(op.a), scale); break;
            case 3:
            {
                Int8 output[32] = {};
                QuantizeKernels::QuantizeBatch(c.values, output, 32, scale);
                Int32 sum = 0;
                for (int k = 0; k < 32; ++k) { sum += output[k]; }
                got = static_cast<Float32>(sum);
                break;
            }
            case 4:
            {
                Int8 quantized[32] = {};
                Float32 restored[32] = {};
                QuantizeKernels::QuantizeBatch(c.values, quantized, 32, scale);
                QuantizeKernels::DequantizeBatch(quantized, restored, 32, scale);
                Float32 sum = 0.0f;
                for (int k = 0; k < 32; ++k) { sum += restored[k]; }
                got = sum;
                break;
            }
            default: got = static_cast<Float32>(QuantizeKernels::Quantize(op.a, scale)); break;
            }
            CHECK(std::fabs(got - op.expected) < 0.0002f);
        }
    }

    CHECK_SECTION("本体276 / 夹取、非法 scale 与空输入");
    {
        const Float32 scale = QuantizeKernels::ComputeScale(-1.0f, 1.0f);
        CHECK(std::fabs(scale - 2.0f / 255.0f) < 0.00001f);
        CHECK(QuantizeKernels::ComputeScale(5.0f, 5.0f) == 1.0f);
        CHECK(QuantizeKernels::ComputeScale(9.0f, -9.0f) > 0.0f);

        CHECK(QuantizeKernels::Quantize(1e9f, scale) == 127);
        CHECK(QuantizeKernels::Quantize(-1e9f, scale) == -128);
        CHECK(QuantizeKernels::Quantize(0.5f, 0.0f) == QuantizeKernels::Quantize(0.5f, 1.0f));
        CHECK(std::fabs(QuantizeKernels::Dequantize(100, scale) - 100 * scale) < 0.0001f);

        Float32 output[4] = {9, 9, 9, 9};
        Int8 bytes[4] = {9, 9, 9, 9};
        QuantizeKernels::QuantizeBatch(nullptr, bytes, 4, scale);
        QuantizeKernels::QuantizeBatch(output, nullptr, 4, scale);
        QuantizeKernels::DequantizeBatch(nullptr, output, 4, scale);
        QuantizeKernels::DequantizeBatch(bytes, nullptr, 4, scale);
        for (int i = 0; i < 4; ++i) { CHECK(bytes[i] == 9 && output[i] == 9.0f); }
    }
}
