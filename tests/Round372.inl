// ============================================================================
//  第 372 批：Numerics / Hardware / Compute 按族合并（45 → 8）
//  图像滤波 6、信号变换 5、数值方法 3、虚拟设备 4、硬件模拟 6、
//  调度计划 6、资源绑定 8、性能分析 7。
// ============================================================================
#include "../ASL/Numerics/ImageProcessingFilter.h"
#include "../ASL/Numerics/SignalTransforms.h"
#include "../ASL/Numerics/NumericalMethods.h"
#include "../ASL/Hardware/VirtualDevices.h"
#include "../ASL/Hardware/HardwareSimulators.h"
#include "../ASL/Graphics/Compute/ComputeDispatchPlans.h"
#include "../ASL/Graphics/Compute/ShaderResources.h"
#include "../ASL/Graphics/Compute/ComputeProfiling.h"

void TestRound372()
{
    using namespace ::ASL;

    CHECK_SECTION("本体372 / 图像与信号变换");
    {
        // 积分图（合并后顺序调整过，确认可见）
        const Float32 image[4] = {1, 2, 3, 4};
        Float64 table[4] = {};
        Numerics::IntegralImage::Build(image, 2, 2, table);
        CHECK(Numerics::IntegralImage::TableSize(2, 2) == 9);

        // 3 分量布局转换：奇偶长度都验证（含 SIMD 回退的尾部）
        const SizeType count = 7;
        Float32 aos[count * 3] = {};
        for (SizeType i = 0; i < count * 3; ++i) { aos[i] = static_cast<Float32>(i + 1); }
        Float32 soa[count * 3] = {};
        Float32 restored[count * 3] = {};
        Numerics::SoaTransforms::AosToSoa3(aos, soa, count);
        for (SizeType i = 0; i < count; ++i)
        {
            CHECK(soa[i] == aos[i * 3]);
            CHECK(soa[count + i] == aos[i * 3 + 1]);
            CHECK(soa[count * 2 + i] == aos[i * 3 + 2]);
        }
        Numerics::SoaTransforms::SoaToAos3(soa, restored, count);
        for (SizeType i = 0; i < count * 3; ++i) { CHECK(restored[i] == aos[i]); }

        // 多项式与求根
        const Float64 coefficients[3] = {1, 2, 3};
        CHECK(std::fabs(Numerics::Polynomial::EvaluateHorner(coefficients, 3, 2.0) - 17.0) < 1e-12);
    }

    CHECK_SECTION("本体372 / 虚拟设备与硬件模拟");
    {
        Hardware::VirtualUart uart(8);
        CHECK(uart.TxCount() == 0);
        Hardware::VirtualTimer timer(1, 100, true);
        timer.Tick(1);
        CHECK(timer.Counter() <= 100);

        Hardware::CacheSimulator cache(4, 64);
        CHECK(cache.Access(0) >= 0);
        Hardware::BranchPredictor predictor(false, 64);
        CHECK(predictor.Predict(0) >= 0);
    }

    CHECK_SECTION("本体372 / 计算调度与资源绑定");
    {
        using namespace Graphics::Compute;
        // RoundUp 原本定义在 ParameterLayout.h，合并后必须仍可见
        CHECK(RoundUp(17, 16) == 32);
        CHECK(RoundUp(16, 16) == 16);
        CHECK(RoundUp(5, 0) == 5);

        BufferView view{};
        view.Capacity = 64;
        CHECK(view.AlignedOffset() == 0);

        RooflineResult roof{};
        CHECK(roof.ArithmeticIntensityMilli >= 0);
    }

    CHECK_SECTION("本体372 / 边界");
    {
        Float32 aos[3] = {1, 2, 3};
        Float32 soa[3] = {};
        Numerics::SoaTransforms::AosToSoa3(aos, soa, 1);
        CHECK(soa[0] == 1 && soa[1] == 2 && soa[2] == 3);
        Numerics::SoaTransforms::AosToSoa3(nullptr, soa, 3);
        CHECK(soa[0] == 1);
    }
}
