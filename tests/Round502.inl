// ============================================================================
//  第 502 批：注册表值类型与枚举
//  oracle：字符串/DWORD/QWORD/二进制/多字符串写入后原样读回、值类型判定、
//  ValueCount/ValueNameAt 枚举、SubKeyCount/SubKeyNameAt 枚举，删除后键失效。
//  受限账户下 HKCU 创建可能被拒绝（既有注册表用例同样跳过写入），
//  此时退化为根键/系统键的只读枚举与缺失值安全路径。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

#include <cstdio>
#include <string>
#include <vector>

static void TestRound502()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    const std::string suffix = std::to_string(::GetTickCount64());
    const String path = String("Software\\ASLTests\\Reg502_") + String(suffix.c_str());
    RegistryKey key = RegistryKey::TryCreate(RegistryHive::CurrentUser, path);
    if (!key.IsValid())
    {
        std::printf("[  SKIP   ] registry write access unavailable, read-only fallback\n");
    }

    if (key.IsValid())
    {
        CHECK_SECTION("本体502 / 值读写");
        {
            key.SetString("s", String("hello"));
            String text;
            CHECK(key.TryGetString("s", text));
            CHECK(text == String("hello"));

            key.SetUInt32("d", 12345u);
            UInt32 number = 0;
            CHECK(key.TryGetUInt32("d", number));
            CHECK(number == 12345u);

            key.SetQWord("q", 0x1122334455667788ull);
            UInt64 big = 0;
            CHECK(key.TryGetQWord("q", big));
            CHECK(big == 0x1122334455667788ull);

            const UInt8 bytes[3] = {1, 2, 3};
            key.SetBinary("b", bytes, 3);
            std::vector<UInt8> readBack;
            CHECK(key.TryGetBinary("b", readBack));
            CHECK(readBack.size() == 3);
            CHECK(readBack.size() == 3 && readBack[0] == 1 && readBack[2] == 3);

            std::vector<String> values;
            values.push_back(String("alpha"));
            values.push_back(String("beta"));
            key.SetMultiString("m", values);
            std::vector<String> multi;
            CHECK(key.TryGetMultiString("m", multi));
            CHECK(multi.size() == 2);
            CHECK(multi.size() == 2 && multi[1] == String("beta"));
        }

        CHECK_SECTION("本体502 / 类型与枚举");
        {
            RegistryValueType type = RegistryValueType::Unknown;
            CHECK(key.TryGetType("d", type));
            CHECK(type == RegistryValueType::DWord);
            CHECK(key.TryGetType("s", type));
            CHECK(type == RegistryValueType::String);
            CHECK(key.TryGetType("m", type));
            CHECK(type == RegistryValueType::MultiString);

            CHECK(key.ValueCount() == 5);
            bool sawString = false;
            for (UInt32 i = 0; i < key.ValueCount(); ++i)
            {
                String name;
                if (key.ValueNameAt(i, name) && name == String("s")) { sawString = true; }
            }
            CHECK(sawString);
            String missing;
            CHECK(!key.ValueNameAt(key.ValueCount(), missing));
        }

        CHECK_SECTION("本体502 / 子键枚举与清理");
        {
            RegistryKey sub = RegistryKey::TryCreate(RegistryHive::CurrentUser,
                                                     path + String("\\sub"));
            CHECK(sub.IsValid());
            CHECK(key.SubKeyCount() == 1);
            String subName;
            CHECK(key.SubKeyNameAt(0, subName));
            CHECK(subName == String("sub"));
            CHECK(key.DeleteSubKey("sub"));

            CHECK(key.DeleteValue("s"));
            CHECK(key.DeleteValue("d"));
            CHECK(key.DeleteValue("q"));
            CHECK(key.DeleteValue("b"));
            CHECK(key.DeleteValue("m"));
            CHECK(key.ValueCount() == 0);

            key = RegistryKey();
            CHECK(RegistryKey::Delete(RegistryHive::CurrentUser, path));
            CHECK(!RegistryKey::TryOpen(RegistryHive::CurrentUser, path).IsValid());
        }
    }
    else
    {
        CHECK_SECTION("本体502 / 只读枚举");
        {
            RegistryKey root = RegistryKey::TryOpen(RegistryHive::CurrentUser, String());
            CHECK(root.IsValid());
            CHECK(root.SubKeyCount() > 0);
            String subName;
            CHECK(root.SubKeyNameAt(0, subName));
            CHECK(!subName.IsEmpty());
            String overflow;
            CHECK(!root.SubKeyNameAt(root.SubKeyCount(), overflow));
        }

        CHECK_SECTION("本体502 / 系统键值读取");
        {
            RegistryKey environment = RegistryKey::TryOpen(
                RegistryHive::CurrentUser, String("Volatile Environment"));
            CHECK(environment.IsValid());
            if (environment.IsValid())
            {
                CHECK(environment.ValueCount() > 0);
                String name;
                CHECK(environment.ValueNameAt(0, name));
                CHECK(!name.IsEmpty());
                RegistryValueType type = RegistryValueType::Unknown;
                if (environment.TryGetType(name, type))
                {
                    CHECK(type == RegistryValueType::String ||
                          type == RegistryValueType::ExpandString);
                    String text;
                    CHECK(environment.TryGetString(name, text));
                }
            }
        }

        CHECK_SECTION("本体502 / 缺失值安全路径");
        {
            RegistryKey root = RegistryKey::TryOpen(RegistryHive::CurrentUser, String());
            RegistryValueType type = RegistryValueType::Unknown;
            CHECK(!root.TryGetType(String("__xcl_missing__"), type));
            UInt64 qword = 0;
            CHECK(!root.TryGetQWord(String("__xcl_missing__"), qword));
            std::vector<UInt8> binary;
            CHECK(!root.TryGetBinary(String("__xcl_missing__"), binary));
            std::vector<String> multi;
            CHECK(!root.TryGetMultiString(String("__xcl_missing__"), multi));
        }
    }
}
