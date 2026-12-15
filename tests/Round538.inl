// ============================================================================
//  第 538 批：环境变量枚举
//  oracle：Enumerate 非空且按名字升序、每项名非空且无隐藏 "=C:" 条目、
//  TryGet/Contains 大小写不敏感、缺失/空名失败、Get 回退值、
//  Expand 展开已知变量并保留未知引用。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

static void TestRound538()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体538 / 枚举");
    {
        auto variables = Environment::Enumerate();
        CHECK(!variables.IsEmpty());
        bool sorted = true;
        for (SizeType index = 0; index < variables.Count(); ++index)
        {
            const EnvironmentVariable& variable = variables[index];
            CHECK(!variable.Name.IsEmpty());
            CHECK(variable.Name[0] != '=');
            if (index > 0 && variables[index - 1].Name > variable.Name)
            {
                sorted = false;
            }
        }
        CHECK(sorted);
        CHECK(Environment::Contains(String("PATH")) ||
              Environment::Contains(String("Path")));
        CHECK(Environment::Contains(String("USERNAME")));
    }

    CHECK_SECTION("本体538 / 查询");
    {
        String pathUpper;
        String pathLower;
        CHECK(Environment::TryGet(String("PATH"), pathUpper));
        CHECK(Environment::TryGet(String("path"), pathLower));
        CHECK(pathUpper == pathLower);
        CHECK(!pathUpper.IsEmpty());

        String userName;
        CHECK(Environment::TryGet(String("username"), userName));
        CHECK(!userName.IsEmpty());

        String missing;
        CHECK(!Environment::TryGet(String("__ASL_MISSING_VARIABLE__"), missing));
        CHECK(!Environment::TryGet(String(), missing));
        CHECK(Environment::Get(String("__ASL_MISSING_VARIABLE__"), String("fallback")) ==
              String("fallback"));
        CHECK(!Environment::Contains(String("__ASL_MISSING_VARIABLE__")));
    }

    CHECK_SECTION("本体538 / 展开");
    {
        String windir;
        if (Environment::TryGet(String("windir"), windir))
        {
            CHECK(Environment::Expand(String("%windir%")) == windir);
            CHECK(Environment::Expand(String("[%windir%]")) ==
                  String("[") + windir + String("]"));
        }
        const String unknown = String("%__ASL_MISSING_VARIABLE__%");
        CHECK(Environment::Expand(unknown) == unknown);
        CHECK(Environment::Expand(String()).IsEmpty());
    }
}
