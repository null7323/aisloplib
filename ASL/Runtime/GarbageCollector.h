#pragma once

// ============================================================================
//  ASL/Runtime/GarbageCollector.h
//  内存信息与 GC 兼容层（对应 System.GC）
//
//  重要说明：C++ 没有托管堆，也没有 tracing GC。ASL 的对象由
//  SharedPointer（引用计数）与容器自身的 RAII 管理，生命周期是确定的。
//  这里提供 GC 的唯一目的是：
//    1. 让"监控内存占用"这类代码有统一的入口（GetTotalMemory 是真实数据）；
//    2. 让从 C# 迁移过来的代码能编译通过，并明确看到"没有回收动作"。
//
//  因此 Collect() 是空操作，GetGeneration() 恒为 0，SuppressFinalize 不做事——
//  这些函数都在注释里写清楚了，不会给调用方错误的期待。
// ============================================================================

#include "../Core/Types.h"

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
    #include <psapi.h>
#else
    #include <cstdio>
    #include <unistd.h>
#endif

namespace ASL::Runtime
{
    /// <summary>类型 <c>GC</c>：职责与用法见下列公开成员。</summary>
    class GC final
    {
    public:
        /// <summary>提供 <c>GC</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        GC() = delete;

        /// <summary>请求一次回收。C++ 下没有托管堆，此调用不做任何事。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Collect() noexcept
        {}

        /// <summary>等待终结器队列清空。C++ 析构是同步的，此调用不做任何事。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WaitForPendingFinalizers() noexcept
        {}

        /// <summary>阻止对某对象调用终结器。C++ 没有终结器，此调用不做任何事。</summary>
        static void SuppressFinalize(const void* /*object*/) noexcept
        {}

        /// <summary>对象的"代数"，恒为 0（没有分代堆）</summary>
        [[nodiscard]] static int GetGeneration(const void* /*object*/) noexcept
        {
            return 0;
        }

        /// <summary>保证对象在调用点之前一直存活（防止优化器提前回收局部对象）</summary>
        /// <param name="object">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void KeepAlive(const void* object) noexcept
        {
#if defined(_MSC_VER)
            if (object != nullptr)
            {
                // 空的内联汇编等价物：让编译器认为该指针被使用
                volatile const void* keep = object;
                (void)keep;
            }
#else
            __asm__ __volatile__("" : : "r"(object) : "memory");
#endif
        }

        /// <summary>当前进程占用（工作集，字节）</summary>
        [[nodiscard]] static Int64 GetTotalMemory(bool /*forceFullCollection*/ = true) noexcept
        {
#if defined(_WIN32)
            PROCESS_MEMORY_COUNTERS_EX counters = {};
            counters.cb = sizeof(counters);
            if (::GetProcessMemoryInfo(::GetCurrentProcess(),
                                       reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                                       sizeof(counters)) == 0)
            {
                return 0;
            }
            return static_cast<Int64>(counters.WorkingSetSize);
#else
            FILE* file = std::fopen("/proc/self/statm", "r");
            if (file == nullptr)
            {
                return 0;
            }
            long totalPages = 0;
            long residentPages = 0;
            if (std::fscanf(file, "%ld %ld", &totalPages, &residentPages) != 2)
            {
                std::fclose(file);
                return 0;
            }
            std::fclose(file);
            long pageSize = ::sysconf(_SC_PAGESIZE);
            return static_cast<Int64>(residentPages) * (pageSize > 0 ? pageSize : 4096);
#endif
        }

        /// <summary>进程峰值工作集（字节）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 GetPeakMemory() noexcept
        {
#if defined(_WIN32)
            PROCESS_MEMORY_COUNTERS_EX counters = {};
            counters.cb = sizeof(counters);
            if (::GetProcessMemoryInfo(::GetCurrentProcess(),
                                       reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                                       sizeof(counters)) == 0)
            {
                return 0;
            }
            return static_cast<Int64>(counters.PeakWorkingSetSize);
#else
            return GetTotalMemory(false);
#endif
        }
    };
}  // namespace ASL::Runtime
