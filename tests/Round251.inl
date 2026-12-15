// ============================================================================
//  第 251 轮：着色器变体表（1 文件 / 8 能力，本体 Graphics/Compute）
//  oracle：tools/round251_oracle.py
//  变体键由"排序后的关键字文本"得出，与开关注册顺序无关。
// ============================================================================
#include "../ASL/Graphics/Compute/ShaderPermutation.h"

void TestRound251()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体251 / 变体表语义对拍");
    for (const auto& c : Sp251Cases)
    {
        PermutationTable table;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: got = table.DefineFlag(static_cast<UInt32>(op.a)) ? 1 : 0; break;
            case 1: got = static_cast<Int64>(table.FlagCount()); break;
            case 2: got = static_cast<Int64>(table.KeywordText(
                        static_cast<UInt32>(op.a)).Length()); break;
            case 3:
            {
                const String text = table.KeywordText(static_cast<UInt32>(op.a));
                UInt64 hash = 14695981039346656037ull;
                for (SizeType k = 0; k < text.Length(); ++k)
                {
                    hash ^= static_cast<unsigned char>(text[k]);
                    hash *= 1099511628211ull;
                }
                got = static_cast<Int64>(static_cast<UInt32>(hash & 0xFFFFFFFFull));
                break;
            }
            case 4: got = static_cast<Int64>(table.VariantKey(
                        static_cast<UInt32>(op.a))); break;
            case 5: got = static_cast<Int64>(table.CombinationCount()); break;
            case 6: got = table.IsValidMask(static_cast<UInt32>(op.a)) ? 1 : 0; break;
            default: got = static_cast<Int64>(table.SetFlagCount(
                        static_cast<UInt32>(op.a))); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体251 / 关键字文本与键的稳定性");
    {
        PermutationTable table;
        CHECK(table.DefineFlag(3));
        CHECK(table.DefineFlag(0));
        CHECK(table.DefineFlag(7));
        CHECK(!table.DefineFlag(3));       // 重复注册
        CHECK(!table.DefineFlag(32));      // 位号越界
        CHECK(table.FlagCount() == 3);
        CHECK(table.CombinationCount() == 8);

        // 文本按位号升序，与注册顺序无关
        CHECK(table.KeywordText(0x8B) == StringView("FLAG_0 FLAG_3 FLAG_7"));
        CHECK(table.KeywordText(0) == StringView(""));
        CHECK(table.SetFlagCount(0x8B) == 3);
        CHECK(table.SetFlagCount(0x80) == 1);

        // 未注册位 → 非法掩码（0x8B 的 bit1 未注册）
        CHECK(table.IsValidMask(0x89));
        CHECK(table.IsValidMask(0));
        CHECK(!table.IsValidMask(0x8B));
        CHECK(!table.IsValidMask(0x100));

        // 同样的掩码必得同样的键；不同掩码不同键
        CHECK(table.VariantKey(0x8B) == table.VariantKey(0x8B));
        CHECK(table.VariantKey(0x8B) != table.VariantKey(0x8A));

        // 等价表（注册顺序不同）也要给出相同键
        PermutationTable other;
        CHECK(other.DefineFlag(7));
        CHECK(other.DefineFlag(3));
        CHECK(other.DefineFlag(0));
        CHECK(other.VariantKey(0x8B) == table.VariantKey(0x8B));
    }
}
