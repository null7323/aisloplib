// 由 tools/round132_oracle.py 生成，请勿手改。
// 真值来源：PowerShell CIM（Win32_Processor / Win32_ComputerSystem），
// 与 C++ 的 CPUID / Win32 API 路径完全独立。
// 重新生成：python tools/round132_oracle.py
#pragma once

namespace ASL::Test
{
    // 本机硬件快照（CIM 独立采集）
    inline constexpr const char* HostCpuName = "Intel(R) Core(TM) i9-14900HX";
    inline constexpr UInt64 HostL3CacheBytes = 37748736ull;
    inline constexpr UInt64 HostPhysicalMemoryBytes = 33959714816ull;
    inline constexpr UInt32 HostPhysicalCores = 24u;
    inline constexpr UInt32 HostLogicalProcessors = 32u;
}  // namespace ASL::Test
