// ============================================================================
//  第 514 批：PE 文件版本资源
//  oracle：系统 DLL 的固定版本信息/文本字段、版本号分段、格式拼接、
//  缺失文件安全失败、非法路径不崩溃。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

static void TestRound514()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体514 / 系统 DLL");
    const String path = SystemInformation::ExpandEnvironment(
        String("%SystemRoot%\\System32\\kernel32.dll"));
    FileVersionInfo info;
    CHECK(FileVersion::Query(path, info));
    CHECK(info.HasFixedInfo);
    CHECK(info.FileMajor > 0 || info.FileMinor > 0);
    CHECK(!info.FileVersion.IsEmpty());
    CHECK(info.FileVersion.Contains(String(".")));
    CHECK(!info.ProductVersion.IsEmpty());
    CHECK(!info.CompanyName.IsEmpty());
    CHECK(!info.ProductName.IsEmpty());
    CHECK(info.CompanyName.Contains(String("Microsoft")));

    CHECK_SECTION("本体514 / 版本格式化");
    {
        CHECK(FileVersion::Format(0x000A0002u, 0x00030004u) == String("10.2.3.4"));
        CHECK(FileVersion::Format(0, 0) == String("0.0.0.0"));
        CHECK(FileVersion::Format(0xFFFF0001u, 0xFFFF0002u) == String("65535.1.65535.2"));
    }

    CHECK_SECTION("本体514 / 失败路径");
    {
        FileVersionInfo missing;
        CHECK(!FileVersion::Query(String("C:\\__xcl_missing_file__.dll"), missing));
        CHECK(!missing.HasFixedInfo);

        FileVersionInfo empty;
        CHECK(!FileVersion::Query(String(), empty));
        CHECK(!empty.HasFixedInfo);
    }
}
