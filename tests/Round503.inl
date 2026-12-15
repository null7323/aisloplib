// ============================================================================
//  第 503 批：Windows 服务枚举与查询
//  oracle：Enumerate 非空、每项服务名非空且状态/启动类型落在合法枚举、
//  TryQuery 与枚举结果一致、缺失服务安全失败、启停缺失服务返回 false。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

static void TestRound503()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体503 / 枚举");
    Collections::List<ServiceInfo> services = Services::Enumerate();
    CHECK(services.Count() > 0);

    bool sawWin32 = false;
    bool sawDriver = false;
    SizeType checkedCount = 0;
    for (SizeType i = 0; i < services.Count(); ++i)
    {
        const ServiceInfo& info = services[i];
        CHECK(!info.Name.IsEmpty());
        if (info.Name.IsEmpty())
        {
            continue;
        }
        ++checkedCount;
        CHECK(info.State >= ServiceState::Stopped && info.State <= ServiceState::Paused);
        // 枚举只带状态，启动类型由 TryQuery 单独查询；Unknown 是合法占位
        CHECK(info.StartType == ServiceStartType::Unknown ||
              (info.StartType >= ServiceStartType::Boot &&
               info.StartType <= ServiceStartType::Disabled));
        if ((info.Type & SERVICE_WIN32) != 0) { sawWin32 = true; }
        if ((info.Type & SERVICE_DRIVER) != 0) { sawDriver = true; }
        if (checkedCount >= 24) { break; }
    }
    CHECK(checkedCount > 0);
    CHECK(sawWin32);

    CHECK_SECTION("本体503 / 单服务查询");
    {
        String firstName;
        for (SizeType i = 0; i < services.Count(); ++i)
        {
            if (!services[i].Name.IsEmpty())
            {
                firstName = services[i].Name;
                break;
            }
        }
        CHECK(!firstName.IsEmpty());
        if (!firstName.IsEmpty())
        {
            ServiceInfo info;
            CHECK(Services::TryQuery(firstName, info));
            CHECK(info.Name == firstName);
            CHECK(!info.DisplayName.IsEmpty() || !info.BinaryPath.IsEmpty());
            CHECK(info.StartType == ServiceStartType::Unknown ||
                  (info.StartType >= ServiceStartType::Boot &&
                   info.StartType <= ServiceStartType::Disabled));
            CHECK(Services::Exists(firstName));
            CHECK(!Services::IsRunning(String("__xcl_missing_service__")));
        }
    }

    CHECK_SECTION("本体503 / 缺失服务");
    {
        CHECK(Services::MapState(SERVICE_RUNNING) == ServiceState::Running);
        CHECK(Services::MapState(SERVICE_STOPPED) == ServiceState::Stopped);
        CHECK(Services::MapState(0xDEADu) == ServiceState::Unknown);
        CHECK(Services::MapStartType(SERVICE_AUTO_START) == ServiceStartType::Automatic);
        CHECK(Services::MapStartType(SERVICE_DISABLED) == ServiceStartType::Disabled);
        CHECK(Services::MapStartType(0xDEADu) == ServiceStartType::Unknown);

        ServiceInfo info;
        CHECK(!Services::TryQuery(String("__xcl_missing_service__"), info));
        CHECK(!Services::Exists(String("__xcl_missing_service__")));
        CHECK(!Services::Start(String("__xcl_missing_service__")));
        CHECK(!Services::Stop(String("__xcl_missing_service__")));
    }

    (void)sawDriver;
}
