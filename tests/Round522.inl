// ============================================================================
//  第 522 批：网络接口枚举
//  oracle：Enumerate 非空、回环接口存在且带 127.0.0.1、每项名称/类型有效、
//  MAC 文本格式、CountUp 与逐项统计一致、TryFind 按名称/描述命中且
//  排除了回环的枚举不含回环项。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

static void TestRound522()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体522 / 接口快照");
    {
        auto interfaces = NetworkInterfaces::Enumerate(true);
        CHECK(!interfaces.IsEmpty());

        SizeType loopbackCount = 0;
        SizeType upCount = 0;
        for (const NetworkInterfaceInfo& info : interfaces)
        {
            CHECK(!info.Name.IsEmpty());
            CHECK(info.IfType != 0);
            if (info.IsUp) { ++upCount; }
            if (info.IsLoopback) { ++loopbackCount; }

            // MAC 文本要么为空，要么是 XX-XX-...（长度 3n-1）
            if (!info.MacAddress.IsEmpty())
            {
                const SizeType length = info.MacAddress.Length();
                CHECK((length + 1) % 3 == 0);
                for (SizeType index = 2; index < length; index += 3)
                {
                    CHECK(info.MacAddress[index] == '-');
                }
            }
            // IPv4 文本为点分四段
            for (const String& address : info.IPv4Addresses)
            {
                Int32 dots = 0;
                for (SizeType index = 0; index < address.Length(); ++index)
                {
                    if (address[index] == '.') { ++dots; }
                }
                CHECK(dots == 3);
            }
            CHECK(info.HasIPv4() == !info.IPv4Addresses.IsEmpty());
        }
        CHECK(loopbackCount >= 1);
        CHECK(NetworkInterfaces::CountUp(true) == upCount);
        CHECK(NetworkInterfaces::CountUp(false) <= upCount);
    }

    CHECK_SECTION("本体522 / 回环接口");
    {
        auto interfaces = NetworkInterfaces::Enumerate(true);
        bool foundLoopback = false;
        bool foundLoopbackV4 = false;
        for (const NetworkInterfaceInfo& info : interfaces)
        {
            if (!info.IsLoopback) { continue; }
            foundLoopback = true;
            for (const String& address : info.IPv4Addresses)
            {
                if (address == String("127.0.0.1")) { foundLoopbackV4 = true; }
            }
        }
        CHECK(foundLoopback);
        CHECK(foundLoopbackV4);

        auto withoutLoopback = NetworkInterfaces::Enumerate(false);
        for (const NetworkInterfaceInfo& info : withoutLoopback)
        {
            CHECK(!info.IsLoopback);
        }
        CHECK(withoutLoopback.Count() <= interfaces.Count());
    }

    CHECK_SECTION("本体522 / 按名查找");
    {
        auto interfaces = NetworkInterfaces::Enumerate(true);
        CHECK(!interfaces.IsEmpty());
        if (interfaces.IsEmpty())
        {
            return;
        }
        const NetworkInterfaceInfo& first = interfaces[0];
        NetworkInterfaceInfo hit;
        CHECK(NetworkInterfaces::TryFind(first.Name, hit));
        CHECK(hit.Name == first.Name);
        CHECK(hit.Index == first.Index);
        CHECK(hit.IfType == first.IfType);

        NetworkInterfaceInfo missing;
        CHECK(!NetworkInterfaces::TryFind(String("__xcl_missing_adapter__"), missing));
        CHECK(!NetworkInterfaces::TryFind(String(), missing));
    }
}
