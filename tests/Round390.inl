// ============================================================================
//  第 390 批：ILGenerator 去重旁路索引
//  oracle：重复字符串/成员引用的 token 低位一致，首次出现顺序保持不变，
//  空串可复用，大规模循环后表大小与 token 全部正确。
// ============================================================================
#include "../ASL/Reflection/Emit/ILGenerator.h"

#include <cstddef>
#include <string>
#include <vector>

static void TestRound390()
{
    using namespace ASL::Reflection::Emit;
    using ASL::Int32;
    using ASL::SizeType;

    CHECK_SECTION("本体390 / 字符串去重");
    {
        ILGenerator generator;
        generator.Emit(OpCodes::Ldstr, ASL::String("alpha"));
        generator.Emit(OpCodes::Ldstr, ASL::String("beta"));
        generator.Emit(OpCodes::Ldstr, ASL::String("alpha"));
        generator.Emit(OpCodes::Ldstr, ASL::String());
        generator.Emit(OpCodes::Ldstr, ASL::String("beta"));
        CHECK(generator.Strings().Count() == 3);
        CHECK(generator.Strings()[0] == ASL::String("alpha"));
        CHECK(generator.Strings()[1] == ASL::String("beta"));
        CHECK(generator.Strings()[2].IsEmpty());

        const auto bytes = generator.ToBytes();
        CHECK(bytes.Count() == 25);
        CHECK(bytes[0] == 0x72 && bytes[1] == 1);
        CHECK(bytes[5] == 0x72 && bytes[6] == 2);
        CHECK(bytes[10] == 0x72 && bytes[11] == 1);
        CHECK(bytes[15] == 0x72 && bytes[16] == 3);
        CHECK(bytes[20] == 0x72 && bytes[21] == 2);
    }

    CHECK_SECTION("本体390 / 成员引用去重");
    {
        ILGenerator generator;
        generator.EmitToken(OpCodes::Call, ASL::String("Demo::A()"));
        generator.EmitToken(OpCodes::Call, ASL::String("Demo::B(int32)"));
        generator.EmitToken(OpCodes::Call, ASL::String("Demo::A()"));
        CHECK(generator.MemberReferences().Count() == 2);
        CHECK(generator.MemberReferences()[0] == ASL::String("Demo::A()"));
        CHECK(generator.MemberReferences()[1]
              == ASL::String("Demo::B(int32)"));
        const auto bytes = generator.ToBytes();
        CHECK(bytes.Count() == 15);
        CHECK(bytes[0] == 0x28 && bytes[1] == 1);
        CHECK(bytes[5] == 0x28 && bytes[6] == 2);
        CHECK(bytes[10] == 0x28 && bytes[11] == 1);
    }

    CHECK_SECTION("本体390 / 大规模循环与顺序");
    {
        ILGenerator generator;
        std::vector<ASL::String> order;
        for (Int32 index = 0; index < 50; ++index)
        {
            order.push_back(ASL::String(("value-" + std::to_string(index)).c_str()));
        }
        std::vector<Int32> expected;
        expected.reserve(5000);
        for (Int32 step = 0; step < 5000; ++step)
        {
            const Int32 index = step % 50;
            expected.push_back(index);
            generator.Emit(OpCodes::Ldstr, order[static_cast<SizeType>(index)]);
        }
        CHECK(generator.Strings().Count() == 50);
        bool orderOk = true;
        for (SizeType index = 0; index < order.size(); ++index)
        {
            if (!(generator.Strings()[index] == order[index]))
            {
                orderOk = false;
                break;
            }
        }
        CHECK(orderOk);

        const auto bytes = generator.ToBytes();
        CHECK(bytes.Count() == static_cast<SizeType>(5000 * 5));
        bool tokensOk = true;
        for (Int32 step = 0; step < 5000; ++step)
        {
            const SizeType offset = static_cast<SizeType>(step * 5);
            const UInt8 token = bytes[offset + 1];
            if (token != static_cast<UInt8>(expected[static_cast<SizeType>(step)] + 1))
            {
                tokensOk = false;
                break;
            }
        }
        CHECK(tokensOk);

        ILGenerator members;
        for (Int32 step = 0; step < 1200; ++step)
        {
            const Int32 index = step % 25;
            members.EmitToken(
                OpCodes::Call,
                ASL::String(("Demo::M" + std::to_string(index) + "()").c_str()));
        }
        CHECK(members.MemberReferences().Count() == 25);
        CHECK(members.MemberReferences()[0] == ASL::String("Demo::M0()"));
        CHECK(members.MemberReferences()[24] == ASL::String("Demo::M24()"));
        const auto memberBytes = members.ToBytes();
        CHECK(memberBytes.Count() == static_cast<SizeType>(1200 * 5));
        CHECK(memberBytes[1] == 1);
        CHECK(memberBytes[6] == 2);
        CHECK(memberBytes[static_cast<SizeType>(25 * 5 + 1)] == 1);
    }
}
