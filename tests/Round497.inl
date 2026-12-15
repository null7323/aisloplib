// ============================================================================
//  第 497 批：环境变量展开、命令行与工作目录
//  oracle：%TEMP% 展开、未知变量原样保留、命令行非空且含测试程序名、
//  当前目录非空且为绝对路径。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

static void TestRound497()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体497 / 环境变量展开");
    {
        const String expanded =
            SystemInformation::ExpandEnvironment(String("%TEMP%\\xcl_round497"));
        CHECK(!expanded.IsEmpty());
        CHECK(expanded.IndexOf(StringView("xcl_round497")) != InvalidIndex);
        CHECK(expanded.IndexOf(StringView("%")) == InvalidIndex);

        const String unknown =
            SystemInformation::ExpandEnvironment(String("%ASL_NOT_SET_497%"));
        CHECK(unknown.IndexOf(StringView("ASL_NOT_SET_497")) != InvalidIndex);
        CHECK(unknown.IndexOf(StringView("%")) != InvalidIndex);

        const String plain = SystemInformation::ExpandEnvironment(String("abc"));
        CHECK(plain == String("abc"));
    }

    CHECK_SECTION("本体497 / 命令行与工作目录");
    {
        const String commandLine = SystemInformation::CommandLine();
        CHECK(!commandLine.IsEmpty());
        CHECK(commandLine.IndexOf(StringView("ASL_Tests")) != InvalidIndex);

        const String directory = SystemInformation::CurrentDirectory();
        CHECK(!directory.IsEmpty());
        CHECK(directory.IndexOf(StringView(":")) != InvalidIndex);
    }
}
