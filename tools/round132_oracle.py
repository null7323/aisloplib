#!/usr/bin/env python3
"""第 132 轮独立 oracle：硬件信息的交叉验证向量。

数据源与 C++ 实现**完全独立**：
  - CPU 名称/缓存/内存：PowerShell CIM (Win32_Processor / Win32_ComputerSystem)
  - 采集时机：生成向量时本机快照
C++ 侧用 CPUID + GetPhysicallyInstalledSystemMemory 读取，两条路径独立。

注意：混合架构下 CPUID Core 层实例数可能与 OS 报告的物理核数不同，
因此物理核心数只做"合理范围"断言，不逐值对拍。
"""
import subprocess
import re

ps = r'''
$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
$cs = Get-CimInstance Win32_ComputerSystem
"NAME=$($cpu.Name)"
"CORES=$($cpu.NumberOfCores)"
"LOGICAL=$($cpu.NumberOfLogicalProcessors)"
"L2_KB=$($cpu.L2CacheSize)"
"L3_KB=$($cpu.L3CacheSize)"
"RAM=$($cs.TotalPhysicalMemory)"
'''
raw = subprocess.run(
    ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-Command", ps],
    capture_output=True, text=True, encoding="utf-8", errors="replace"
).stdout
info = {}
for line in raw.splitlines():
    if "=" in line:
        k, v = line.split("=", 1)
        info[k.strip()] = v.strip()

name = info.get("NAME", "")
l3_kb = int(info.get("L3_KB", "0") or "0")
ram = int(info.get("RAM", "0") or "0")
cores = int(info.get("CORES", "0") or "0")
logical = int(info.get("LOGICAL", "0") or "0")

out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round132_oracle.py 生成，请勿手改。")
emit("// 真值来源：PowerShell CIM（Win32_Processor / Win32_ComputerSystem），")
emit("// 与 C++ 的 CPUID / Win32 API 路径完全独立。")
emit("// 重新生成：python tools/round132_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // 本机硬件快照（CIM 独立采集）")
emit(f'    inline constexpr const char* HostCpuName = "{name}";')
emit(f"    inline constexpr UInt64 HostL3CacheBytes = {l3_kb * 1024}ull;")
emit(f"    inline constexpr UInt64 HostPhysicalMemoryBytes = {ram}ull;")
emit(f"    inline constexpr UInt32 HostPhysicalCores = {cores}u;")
emit(f"    inline constexpr UInt32 HostLogicalProcessors = {logical}u;")
emit("}  // namespace ASL::Test")

with open("tests/Round132Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print(f"Generated tests/Round132Vectors.h: name={name!r} L3={l3_kb}KB RAM={ram} cores={cores}/{logical}")
