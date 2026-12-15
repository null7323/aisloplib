// ============================================================================
//  第 523 批：系统证书存储只读枚举
//  oracle：本机 ROOT 存储非空、每张证书主题/颁发者/序列号非空、
//  SHA-1 指纹为 40 位大写十六进制、有效期有序且已换算为 Unix 秒、
//  Count 与 Enumerate 一致、按指纹查找（含小写）命中、缺失存储安全返回空。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

static void TestRound523()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体523 / 证书快照");
    auto certificates = Certificates::Enumerate(String("ROOT"), true);
    CHECK(!certificates.IsEmpty());
    for (const CertificateInfo& info : certificates)
    {
        CHECK(info.IsValid());
        CHECK(!info.Subject.IsEmpty());
        CHECK(!info.Issuer.IsEmpty());
        CHECK(!info.SerialNumber.IsEmpty());
        CHECK(info.Thumbprint.Length() == 40);
        bool hexOk = info.Thumbprint.Length() == 40;
        for (SizeType index = 0; hexOk && index < info.Thumbprint.Length(); ++index)
        {
            const char digit = info.Thumbprint[index];
            hexOk = (digit >= '0' && digit <= '9') || (digit >= 'A' && digit <= 'F');
        }
        CHECK(hexOk);
        CHECK(info.NotAfterUnix > info.NotBeforeUnix);
        CHECK(info.NotAfterUnix > 0);
    }

    CHECK_SECTION("本体523 / 计数与查找");
    {
        CHECK(Certificates::Count(String("ROOT"), true) == certificates.Count());
        if (certificates.IsEmpty())
        {
            return;
        }
        const CertificateInfo& first = certificates[0];
        CertificateInfo hit;
        CHECK(Certificates::TryFindByThumbprint(first.Thumbprint, hit));
        CHECK(hit.Subject == first.Subject);
        CHECK(hit.Thumbprint == first.Thumbprint);

        // 小写指纹同样命中
        String lower;
        for (SizeType index = 0; index < first.Thumbprint.Length(); ++index)
        {
            char digit = first.Thumbprint[index];
            if (digit >= 'A' && digit <= 'F') { digit = static_cast<char>(digit - 'A' + 'a'); }
            const char cell[2] = {digit, '\0'};
            lower.Append(String(cell));
        }
        CertificateInfo lowerHit;
        CHECK(Certificates::TryFindByThumbprint(lower, lowerHit));
        CHECK(lowerHit.Subject == first.Subject);

        CertificateInfo missing;
        CHECK(!Certificates::TryFindByThumbprint(String("0000000000000000000000000000000000000000"), missing));
        CHECK(!Certificates::TryFindByThumbprint(String(), missing));
    }

    CHECK_SECTION("本体523 / 其他存储");
    {
        CHECK(Certificates::Enumerate(String("__xcl_missing_store__"), true).IsEmpty());
        auto personal = Certificates::Enumerate(String("MY"), true);
        CHECK(Certificates::Count(String("MY"), true) == personal.Count());
        auto userRoot = Certificates::Enumerate(String("ROOT"), false);
        CHECK(Certificates::Count(String("ROOT"), false) == userRoot.Count());
    }
}
