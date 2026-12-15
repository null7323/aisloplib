// ============================================================================
//  第 513 批：命名共享内存
//  oracle：创建/打开发映射、跨句柄共享写入、只读打开、按页查询大小、
//  匿名映射、零长度拒绝、移动语义、全部释放后名字失效。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

#include <string>

static void TestRound513()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    const String name = String("Local\\ASLSharedMem_") +
                        String(std::to_string(::GetTickCount64()).c_str());

    CHECK_SECTION("本体513 / 创建与跨句柄共享");
    SharedMemory first = SharedMemory::TryCreate(name, 4096);
    CHECK(first.IsValid());
    CHECK(first.Size() == 4096);
    CHECK(first.IsWritable());
    if (first.IsValid())
    {
        first.Data()[0] = 1;
        first.Data()[3] = 9;
    }

    SharedMemory second = SharedMemory::TryOpen(name, 4096);
    CHECK(second.IsValid());
    CHECK(second.Size() == 4096);
    if (second.IsValid() && first.IsValid())
    {
        CHECK(second.Data() != first.Data());
        CHECK(second.Data()[0] == 1u);
        second.Data()[1] = 7;
        CHECK(first.Data()[1] == 7u);
    }

    CHECK_SECTION("本体513 / 只读与大小查询");
    {
        SharedMemory readOnly = SharedMemory::TryOpen(name, 4096, false);
        CHECK(readOnly.IsValid());
        CHECK(!readOnly.IsWritable());
        if (readOnly.IsValid()) { CHECK(readOnly.Data()[3] == 9u); }

        SharedMemory sized = SharedMemory::TryOpen(name);
        CHECK(sized.IsValid());
        CHECK(sized.Size() >= 4096);
    }

    CHECK_SECTION("本体513 / 边界与移动");
    {
        CHECK(!SharedMemory::TryOpen(String("Local\\ASLMissingSharedMem__")).IsValid());
        CHECK(!SharedMemory::TryCreate(name + String("_zero"), 0).IsValid());

        SharedMemory moved(std::move(first));
        CHECK(moved.IsValid());
        CHECK(!first.IsValid());
        first = SharedMemory();
        moved = SharedMemory();
    }

    CHECK_SECTION("本体513 / 匿名映射与释放");
    {
        SharedMemory anonymous = SharedMemory::TryCreate(String(), 1024);
        CHECK(anonymous.IsValid());
        CHECK(anonymous.Size() == 1024);

        second = SharedMemory();
        SharedMemory readOnly = SharedMemory::TryOpen(name, 4096, false);
        CHECK(!readOnly.IsValid());   // 最后一个句柄已关闭
        CHECK(!SharedMemory::TryOpen(name).IsValid());
    }
}
