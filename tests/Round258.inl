// ============================================================================
//  第 258 轮：计算内核目录（1 文件 / 7 能力，本体 Graphics/Compute）
//  oracle：tools/round258_oracle.py
//  变体键 = FNV(名字 + 签名键小端 + 派发键小端)，与注册顺序无关。
// ============================================================================
#include "../ASL/Graphics/Compute/ComputeKernelCatalog.h"

namespace
{
    [[nodiscard]] ASL::StringView Round258Name(int index)
    {
        static const char* names[5] = {"clear", "reduce", "scan", "hist", "sort"};
        return ASL::StringView(names[index]);
    }
}

void TestRound258()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体258 / 目录语义对拍");
    for (const auto& c : Kc258Cases)
    {
        ComputeKernelCatalog catalog;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            const StringView name = Round258Name(op.a);
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: got = catalog.Register(name, static_cast<UInt64>(op.b),
                                            static_cast<UInt64>(op.c)) ? 1 : 0; break;
            case 1: got = catalog.Find(name) != nullptr ? 1 : 0; break;
            case 2: got = static_cast<Int64>(catalog.IndexOf(name)); break;
            case 3: got = static_cast<Int64>(catalog.Count()); break;
            case 4: got = static_cast<Int64>(catalog.VariantKey(name)); break;
            case 5: got = catalog.Remove(name) ? 1 : 0; break;
            default: got = static_cast<Int64>(catalog.Fingerprint()); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体258 / 重名、删除与键稳定性");
    {
        ComputeKernelCatalog catalog;
        CHECK(catalog.Register(StringView("clear"), 11, 22));
        CHECK(catalog.Register(StringView("reduce"), 12, 23));
        CHECK(!catalog.Register(StringView("clear"), 99, 99));   // 重名拒绝
        CHECK(!catalog.Register(StringView(""), 1, 1));          // 空名拒绝
        CHECK(catalog.Count() == 2);
        CHECK(catalog.IndexOf(StringView("clear")) == 0);
        CHECK(catalog.Find(StringView("reduce")) != nullptr);
        CHECK(catalog.Find(StringView("scan")) == nullptr);
        CHECK(catalog.VariantKey(StringView("scan")) == 0);

        const UInt32 clearKey = catalog.VariantKey(StringView("clear"));
        CHECK(clearKey == catalog.VariantKey(StringView("clear")));
        CHECK(clearKey != catalog.VariantKey(StringView("reduce")));

        // 变体键不含注册顺序：另一个目录里同内容必同键
        ComputeKernelCatalog other;
        CHECK(other.Register(StringView("reduce"), 12, 23));
        CHECK(other.Register(StringView("clear"), 11, 22));
        CHECK(other.VariantKey(StringView("clear")) == clearKey);

        CHECK(catalog.Remove(StringView("clear")));
        CHECK(!catalog.Remove(StringView("clear")));
        CHECK(catalog.Count() == 1);
        CHECK(catalog.IndexOf(StringView("reduce")) == 0);
        catalog.Clear();
        CHECK(catalog.Count() == 0);
    }
}
