// ============================================================================
//  第 518 批：多对象等待
//  oracle：WaitAny 返回触发下标并消费自动复位事件、超时/空数组/超上限返回 -1、
//  WaitAll 仅在全触发时为 true、ManualReset 保持触发、WaitOne 单对象语义。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

#include <string>
#include <vector>

static void TestRound518()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    const String base = String("Local\\ASLWait_") +
                        String(std::to_string(::GetTickCount64()).c_str());
    NamedEvent first = NamedEvent::Create(base + String("_a"), EventResetMode::AutoReset);
    NamedEvent second = NamedEvent::Create(base + String("_b"), EventResetMode::AutoReset);
    CHECK(first.IsValid());
    CHECK(second.IsValid());

    ASL::OSLibrary::Windows::NativeHandle handles[2] = {first.Get(), second.Get()};

    CHECK_SECTION("本体518 / WaitAny");
    {
        CHECK(Wait::WaitAny(handles, 2, 50) == -1);
        CHECK(second.Set());
        CHECK(Wait::WaitAny(handles, 2, 1000) == 1);
        CHECK(Wait::WaitAny(handles, 2, 0) == -1);   // 自动复位已消费
        CHECK(Wait::WaitAny(nullptr, 0, 0) == -1);

        std::vector<ASL::OSLibrary::Windows::NativeHandle> tooMany(
            Wait::MaximumObjects + 1, nullptr);
        CHECK(Wait::WaitAny(tooMany.data(), tooMany.size(), 0) == -1);
    }

    CHECK_SECTION("本体518 / WaitAll 与 WaitOne");
    {
        CHECK(first.Set());
        CHECK(!Wait::WaitAll(handles, 2, 0));   // second 仍未触发
        CHECK(second.Set());
        CHECK(Wait::WaitAll(handles, 2, 1000));
        CHECK(!Wait::WaitOne(first.Get(), 0));  // 两个自动复位事件都已被消费
        CHECK(!Wait::WaitAll(nullptr, 0, 0));

        NamedEvent manual = NamedEvent::Create(base + String("_m"),
                                               EventResetMode::ManualReset);
        CHECK(manual.IsValid());
        CHECK(!Wait::WaitOne(manual.Get(), 0));
        CHECK(manual.Set());
        CHECK(Wait::WaitOne(manual.Get(), 0));
        CHECK(Wait::WaitOne(manual.Get(), 0));   // 手动复位保持触发
        CHECK(manual.Reset());
        CHECK(!Wait::WaitOne(manual.Get(), 0));
    }
}
