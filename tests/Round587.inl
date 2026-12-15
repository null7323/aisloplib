// ============================================================================
//  第 587 批：SemanticVersion 语义化版本
//  oracle：解析/序列化、合法性边界、优先级比较（含预发布规则）、递增、
//          范围匹配（^ ~ 比较符 通配 或）。
// ============================================================================
#include "../ASL/Formats/Semver.h"

#include <utility>

static void TestRound587()
{
    using namespace ASL;
    using namespace ASL::Formats;

    const auto parse = [](const char* text)
    {
        SemanticVersion version;
        const bool ok = SemanticVersion::TryParse(StringView(text), version);
        return std::pair<bool, SemanticVersion>(ok, version);
    };

    CHECK_SECTION("语义版本587 / 解析与序列化");
    {
        SemanticVersion version;
        CHECK(SemanticVersion::TryParse(StringView("1.2.3"), version));
        CHECK(version.Major == 1 && version.Minor == 2 && version.Patch == 3);
        CHECK(version.Prerelease.IsEmpty());
        CHECK(version.BuildMetadata.IsEmpty());
        CHECK(!version.IsPrerelease());
        CHECK(version.ToString() == String("1.2.3"));

        SemanticVersion full;
        CHECK(SemanticVersion::TryParse(StringView("1.2.3-alpha.1+build.5"), full));
        CHECK(full.Prerelease == String("alpha.1"));
        CHECK(full.BuildMetadata == String("build.5"));
        CHECK(full.IsPrerelease());
        CHECK(full.ToString() == String("1.2.3-alpha.1+build.5"));

        SemanticVersion prefixed;
        CHECK(SemanticVersion::TryParse(StringView("v1.0.0"), prefixed));
        CHECK(prefixed.Major == 1 && prefixed.ToString() == String("1.0.0"));

        CHECK(!parse("1.2").first);
        CHECK(!parse("1.2.3-").first);
        CHECK(!parse("1.2.3+").first);
        CHECK(!parse("01.2.3").first);
        CHECK(!parse("1.02.3").first);
        CHECK(!parse("1.2.03").first);
        CHECK(!parse("1.2.3-01").first);
        CHECK(!parse("1.2.3-a..b").first);
        CHECK(!parse("1.2.3+a..b").first);
        CHECK(!parse("1.2.3-a_b").first);
        CHECK(!parse("abc").first);
        CHECK(!parse("").first);
        CHECK(!parse("1.2.3.4").first);
    }

    CHECK_SECTION("语义版本587 / 优先级比较");
    {
        const auto compare = [&parse](const char* left, const char* right)
        {
            return parse(left).second.ComparePrecedence(parse(right).second);
        };
        CHECK(compare("1.0.0", "2.0.0") < 0);
        CHECK(compare("2.0.0", "2.1.0") < 0);
        CHECK(compare("2.1.0", "2.1.1") < 0);
        CHECK(compare("1.0.0", "1.0.0") == 0);
        // SemVer 规范示例序列
        CHECK(compare("1.0.0-alpha", "1.0.0-alpha.1") < 0);
        CHECK(compare("1.0.0-alpha.1", "1.0.0-alpha.beta") < 0);
        CHECK(compare("1.0.0-alpha.beta", "1.0.0-beta") < 0);
        CHECK(compare("1.0.0-beta", "1.0.0-beta.2") < 0);
        CHECK(compare("1.0.0-beta.2", "1.0.0-beta.11") < 0);
        CHECK(compare("1.0.0-beta.11", "1.0.0-rc.1") < 0);
        CHECK(compare("1.0.0-rc.1", "1.0.0") < 0);
        CHECK(compare("1.0.0-1", "1.0.0-alpha") < 0);
        CHECK(compare("1.0.0-alpha", "1.0.0") < 0);
        // 构建元数据不参与比较
        CHECK(parse("1.0.0+a").second == parse("1.0.0+b").second);
        CHECK(compare("1.0.0+a", "1.0.0+b") == 0);
        CHECK(parse("1.0.0").second < parse("1.0.1").second);
        CHECK(parse("1.0.1").second <= parse("1.0.1").second);
        CHECK(parse("1.0.2").second > parse("1.0.1").second);
        CHECK(parse("1.0.2").second >= parse("1.0.2").second);
        CHECK(parse("1.0.2").second != parse("1.0.1").second);
    }

    CHECK_SECTION("语义版本587 / 递增");
    {
        SemanticVersion version;
        CHECK(SemanticVersion::TryParse(StringView("1.2.3-rc.1+sha.abc"), version));
        const SemanticVersion nextMajor = version.NextMajor();
        CHECK(nextMajor.Major == 2 && nextMajor.Minor == 0 && nextMajor.Patch == 0);
        CHECK(nextMajor.Prerelease.IsEmpty() && nextMajor.BuildMetadata.IsEmpty());
        const SemanticVersion nextMinor = version.NextMinor();
        CHECK(nextMinor.Major == 1 && nextMinor.Minor == 3 && nextMinor.Patch == 0);
        const SemanticVersion nextPatch = version.NextPatch();
        CHECK(nextPatch.Major == 1 && nextPatch.Minor == 2 && nextPatch.Patch == 4);
        CHECK(nextPatch.ToString() == String("1.2.4"));
    }

    CHECK_SECTION("语义版本587 / 范围匹配");
    {
        SemanticVersion version;
        CHECK(SemanticVersion::TryParse(StringView("1.2.3"), version));
        CHECK(version.Satisfies(StringView("")));
        CHECK(version.Satisfies(StringView("1.2.3")));
        CHECK(version.Satisfies(StringView(">=1.0.0")));
        CHECK(version.Satisfies(StringView(">=1.0.0 <2.0.0")));
        CHECK(version.Satisfies(StringView("^1.2.3")));
        CHECK(version.Satisfies(StringView("~1.2.3")));
        CHECK(version.Satisfies(StringView("1.x")));
        CHECK(version.Satisfies(StringView("1.2.x")));
        CHECK(version.Satisfies(StringView("*")));
        CHECK(version.Satisfies(StringView("1.0.0 || 1.2.3")));
        CHECK(!version.Satisfies(StringView("^2.0.0")));
        CHECK(!version.Satisfies(StringView("~1.3.0")));
        CHECK(!version.Satisfies(StringView(">1.2.3")));
        CHECK(!version.Satisfies(StringView("<1.2.3")));
        CHECK(!version.Satisfies(StringView("2.x")));
        CHECK(!version.Satisfies(StringView("1.3.x")));
        CHECK(!version.Satisfies(StringView("1.0.0 || 2.0.0")));

        CHECK(parse("1.2.9").second.Satisfies(StringView("^1.2.3")));
        CHECK(!parse("2.0.0").second.Satisfies(StringView("^1.2.3")));
        CHECK(parse("0.2.9").second.Satisfies(StringView("^0.2.3")));
        CHECK(!parse("0.3.0").second.Satisfies(StringView("^0.2.3")));
        CHECK(parse("1.2.9").second.Satisfies(StringView("~1.2.3")));
        CHECK(!parse("1.3.0").second.Satisfies(StringView("~1.2.3")));
        CHECK(parse("1.9.9").second.Satisfies(StringView("~1")));
        CHECK(parse("1.2.7").second.Satisfies(StringView("1.2")));
        CHECK(!parse("1.3.0").second.Satisfies(StringView("1.2")));
        // 预发布：低于同号正式版
        CHECK(parse("1.2.3-alpha").second.Satisfies(StringView(">=1.2.3-alpha")));
        CHECK(!parse("1.2.3-alpha").second.Satisfies(StringView(">=1.2.3")));
        CHECK(parse("1.2.3-alpha").second.Satisfies(StringView("^1.2.3-alpha")));
    }
}
