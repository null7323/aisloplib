// ============================================================================
//  第 547 批：进程快照筛选与汇总
//  oracle：FindByName 的大小写不敏感与空名、GetChildren 的父子一致性、
//  Summarize 的线程/详情/内存累加、GetStatistics 不打开进程时内存为 0。
// ============================================================================
#include "../ASL/OSLibrary/Windows/Processes.h"

static void TestRound547()
{
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    const UInt32 selfPid = Processes::CurrentProcessId();
    CHECK(selfPid != 0);
    const Collections::List<ProcessInfo> processes = Processes::GetProcesses();
    CHECK(processes.Count() >= 1);

    String selfName;
    UInt32 parentPid = 0;
    for (const ProcessInfo& entry : processes)
    {
        if (entry.ProcessId == selfPid)
        {
            selfName = entry.ExecutableName;
            parentPid = entry.ParentProcessId;
            break;
        }
    }
    CHECK(!selfName.IsEmpty());

    CHECK_SECTION("本体547 / FindByName");
    {
        if (!selfName.IsEmpty())
        {
            const Collections::List<ProcessInfo> byName =
                Processes::FindByName(selfName.View());
            bool foundSelf = false;
            for (const ProcessInfo& entry : byName)
            {
                CHECK(entry.ExecutableName.ToLower() == selfName.ToLower());
                if (entry.ProcessId == selfPid) { foundSelf = true; }
            }
            CHECK(byName.Count() >= 1);
            CHECK(foundSelf);

            // 大小写不敏感
            const Collections::List<ProcessInfo> upper =
                Processes::FindByName(selfName.ToLower().View());
            CHECK(upper.Count() == byName.Count());
        }
        CHECK(Processes::FindByName(StringView("no-such-image-xyz.exe")).Count() == 0);
        CHECK(Processes::FindByName(StringView("")).Count() == 0);
    }

    CHECK_SECTION("本体547 / GetChildren");
    {
        const Collections::List<ProcessInfo> children =
            Processes::GetChildren(parentPid);
        bool foundSelf = false;
        for (const ProcessInfo& entry : children)
        {
            CHECK(entry.ParentProcessId == parentPid);
            if (entry.ProcessId == selfPid) { foundSelf = true; }
        }
        CHECK(foundSelf);
        // 不存在的父进程没有子进程
        CHECK(Processes::GetChildren(0xFFFFFFF0u).Count() == 0);
    }

    CHECK_SECTION("本体547 / Summarize");
    {
        Collections::List<ProcessInfo> sample;
        ProcessInfo first;
        first.ProcessId = 10;
        first.ThreadCount = 3;
        first.WorkingSetBytes = 100;
        first.PrivateBytes = 50;
        first.HasDetails = true;
        sample.Add(first);

        ProcessInfo second;
        second.ProcessId = 11;
        second.ThreadCount = 2;
        second.WorkingSetBytes = 999;
        second.PrivateBytes = 999;
        second.HasDetails = false;
        sample.Add(second);

        ProcessInfo third;
        third.ProcessId = 12;
        third.ThreadCount = 0;
        third.HasDetails = true;
        sample.Add(third);

        const ProcessStatistics summary = Processes::Summarize(sample);
        CHECK(summary.ProcessCount == 3);
        CHECK(summary.ThreadCount == 5);
        CHECK(summary.DetailedProcessCount == 2);
        CHECK(summary.WorkingSetBytes == 100);
        CHECK(summary.PrivateBytes == 50);

        Collections::List<ProcessInfo> empty;
        const ProcessStatistics zero = Processes::Summarize(empty);
        CHECK(zero.ProcessCount == 0);
        CHECK(zero.ThreadCount == 0);
        CHECK(zero.DetailedProcessCount == 0);
    }

    CHECK_SECTION("本体547 / GetStatistics");
    {
        const ProcessStatistics stats = Processes::GetStatistics();
        CHECK(stats.ProcessCount >= 1);
        CHECK(stats.ThreadCount >= stats.ProcessCount);
        CHECK(stats.DetailedProcessCount == 0);
        CHECK(stats.WorkingSetBytes == 0);
        CHECK(stats.PrivateBytes == 0);

        const ProcessStatistics reused = Processes::Summarize(processes);
        CHECK(reused.ProcessCount == processes.Count());
        CHECK(reused.ThreadCount > 0);
    }
#endif
}
