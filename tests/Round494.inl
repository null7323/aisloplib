// ============================================================================
//  第 494 批：显示器枚举与电源状态
//  oracle：Monitors 至少一项、几何/工作区自洽、恰好一个主屏、设备名非空；
//  Screen().MonitorCount 与枚举数量一致；电源百分比与充电标志取值合法。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

static void TestRound494()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体494 / 显示器枚举");
    {
        const std::vector<MonitorInfo> monitors = SystemInformation::Monitors();
        CHECK(!monitors.empty());
        CHECK(monitors.size() ==
              static_cast<SizeType>(SystemInformation::Screen().MonitorCount));

        int primaryCount = 0;
        for (const MonitorInfo& monitor : monitors)
        {
            CHECK(monitor.Right > monitor.Left);
            CHECK(monitor.Bottom > monitor.Top);
            CHECK(monitor.WorkRight > monitor.WorkLeft);
            CHECK(monitor.WorkBottom > monitor.WorkTop);
            CHECK(monitor.WorkLeft >= monitor.Left);
            CHECK(monitor.WorkTop >= monitor.Top);
            CHECK(monitor.WorkRight <= monitor.Right);
            CHECK(monitor.WorkBottom <= monitor.Bottom);
            CHECK(!monitor.DeviceName.IsEmpty());
            if (monitor.IsPrimary) { ++primaryCount; }
        }
        CHECK(primaryCount == 1);
    }

    CHECK_SECTION("本体494 / 电源状态");
    {
        const PowerStatus power = SystemInformation::Power();
        CHECK(power.BatteryPercent <= 100 || power.BatteryPercent == 255);
        if (power.Charging)
        {
            CHECK(power.BatteryPresent);
            CHECK(power.BatteryPercent != 255);
        }
        if (power.BatteryPresent && power.BatteryPercent != 255)
        {
            CHECK(power.AcLineOnline || power.BatteryLifeSeconds != 0xFFFFFFFFu);
        }
    }
}
