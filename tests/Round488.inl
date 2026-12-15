// ============================================================================
//  第 488 批：Win32 作业对象
//  oracle：匿名/命名作业创建、createdNew 语义、统计与限制查询、活动进程
//  与内存限制写回、空作业终止、关闭最后一个句柄后名字失效。
// ============================================================================
#include "../ASL/OSLibrary/OSLibrary.h"

#include <string>

static void TestRound488()
{
    using namespace ASL;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体488 / 匿名作业与统计");
    {
        JobObject job = JobObject::Create();
        CHECK(job.IsValid());
        CHECK(job.Name().IsEmpty());
        CHECK(job.Get() != nullptr);

        JobStatistics statistics;
        CHECK(job.QueryStatistics(statistics));
        CHECK(statistics.TotalProcesses == 0);
        CHECK(statistics.ActiveProcesses == 0);
        CHECK(statistics.TotalTerminatedProcesses == 0);

        JobLimits limits;
        CHECK(job.QueryLimits(limits));
        CHECK((limits.Flags & JobObject::LimitKillOnJobClose) == 0);
    }

    CHECK_SECTION("本体488 / 限制写回");
    {
        JobObject job = JobObject::Create();
        CHECK(job.IsValid());
        CHECK(job.SetLimitFlags(JobObject::LimitKillOnJobClose));

        JobLimits limits;
        CHECK(job.QueryLimits(limits));
        CHECK((limits.Flags & JobObject::LimitKillOnJobClose) != 0);

        CHECK(job.SetActiveProcessLimit(3));
        CHECK(job.QueryLimits(limits));
        CHECK((limits.Flags & JobObject::LimitActiveProcess) != 0);
        CHECK(limits.ActiveProcessLimit == 3);

        CHECK(job.SetProcessMemoryLimit(64ull * 1024 * 1024));
        CHECK(job.QueryLimits(limits));
        CHECK((limits.Flags & JobObject::LimitProcessMemory) != 0);
        CHECK(limits.ProcessMemoryLimit == 64ull * 1024 * 1024);

        CHECK(job.SetJobMemoryLimit(128ull * 1024 * 1024));
        CHECK(job.QueryLimits(limits));
        CHECK((limits.Flags & JobObject::LimitJobMemory) != 0);
        CHECK(limits.JobMemoryLimit == 128ull * 1024 * 1024);

        CHECK(!job.AssignProcess(nullptr));
        CHECK(job.Terminate(0));
    }

    CHECK_SECTION("本体488 / 命名作业共享");
    {
        const std::string raw =
            "ASL_JobTest_" + std::to_string(Processes::CurrentProcessId());
        const String name(raw.c_str());

        bool createdNew = false;
        JobObject first = JobObject::Create(name, &createdNew);
        CHECK(first.IsValid());
        CHECK(createdNew);
        CHECK(first.Name() == name);

        bool secondNew = true;
        JobObject second = JobObject::Create(name, &secondNew);
        CHECK(second.IsValid());
        CHECK(!secondNew);

        JobObject opened = JobObject::Open(name);
        CHECK(opened.IsValid());
        CHECK(opened.Name() == name);

        first.Close();
        CHECK(!first.IsValid());
        second.Close();
        opened.Close();

        // 最后一个句柄关闭后名字应失效
        JobObject reopened = JobObject::Open(name);
        CHECK(!reopened.IsValid());
    }

    CHECK_SECTION("本体488 / 空名字打开失败");
    {
        JobObject job = JobObject::Open(String());
        CHECK(!job.IsValid());
        JobStatistics statistics;
        CHECK(!job.QueryStatistics(statistics));
        CHECK(!job.Terminate(0));
    }
}
