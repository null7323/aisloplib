// ============================================================================
//  第 132 轮：真实硬件信息接口 HardwareInfo
//  真值由 tools/round132_oracle.py 通过 PowerShell CIM 独立采集
//  （Win32_Processor / Win32_ComputerSystem），与 C++ 的 CPUID / Win32 API
//  路径完全独立。
//
//  对拍策略（考虑混合架构与"安装内存 vs 可用内存"的语义差异）：
//  * L3 缓存大小：CIM 与 CPUID 都报缓存容量，逐值对拍；
//  * 物理内存：GetPhysicallyInstalledSystemMemory 报安装总量，CIM 的
//    TotalPhysicalMemory 报 OS 可用量，断言安装 >= 可用；
//  * 物理核心数：混合架构下 CPUID Core 层实例数与 OS 报告可能不同，
//    只断言在 [1, 逻辑处理器数] 范围内。
// ============================================================================
void TestRound132()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("硬件132 / 真实硬件信息查询");

    // 架构与字节序：x86/x64/ARM64 均为小端；未知架构不做绝对断言
    const Hardware::CpuArchitecture arch = Hardware::HardwareInfo::Architecture();
    const Hardware::ByteOrder order = Hardware::HardwareInfo::Endianness();
    if (arch != Hardware::CpuArchitecture::Unknown)
    {
        CHECK(order == Hardware::ByteOrder::Little || order == Hardware::ByteOrder::Big);
    }

    // 缓存行大小：2 的幂且落在常见范围
    const UInt32 lineSize = Hardware::HardwareInfo::CacheLineSize();
    CHECK(lineSize > 0);
    CHECK((lineSize & (lineSize - 1)) == 0);   // 2 的幂
    CHECK(lineSize >= 16 && lineSize <= 256);

    // 缓存层次：L1/L2/L3 逐级非递减（取每级最大缓存）
    const auto& caches = Hardware::HardwareInfo::Caches();
    CHECK(!caches.empty());
    UInt64 largestL1 = 0, largestL2 = 0, largestL3 = 0;
    for (const auto& entry : caches)
    {
        CHECK(entry.Level >= 1 && entry.Level <= 3);
        CHECK(entry.LineSize == 0 || (entry.LineSize & (entry.LineSize - 1)) == 0);
        CHECK(entry.Associativity > 0);
        CHECK(entry.Size > 0 && (entry.Size % entry.LineSize) == 0);
        if (entry.Level == 1) { largestL1 = (std::max)(largestL1, entry.Size); }
        if (entry.Level == 2) { largestL2 = (std::max)(largestL2, entry.Size); }
        if (entry.Level == 3) { largestL3 = (std::max)(largestL3, entry.Size); }
    }
    if (largestL1 > 0 && largestL2 > 0) { CHECK(largestL2 >= largestL1); }
    if (largestL2 > 0 && largestL3 > 0) { CHECK(largestL3 >= largestL2); }

    // L3 缓存与 CIM 真值逐值对拍
    const Hardware::CacheEntry* l3 = Hardware::HardwareInfo::FindCache(3);
    CHECK(l3 != nullptr);
    if (l3 != nullptr)
    {
        CHECK(l3->Size == HostL3CacheBytes);
    }
    CHECK(Hardware::HardwareInfo::FindCache(99) == nullptr);

    // 物理内存：安装总量 >= OS 可用量，且都 > 1 GB
    const UInt64 ram = Hardware::HardwareInfo::TotalPhysicalMemory();
    CHECK(ram > 1024ull * 1024ull * 1024ull);
    CHECK(ram >= HostPhysicalMemoryBytes);
    CHECK(ram < (1ull << 50));   // 1 PB 上限，防止单位换算错误

    // 物理核心数：混合架构下只做合理范围断言
    const UInt32 physicalCores = Hardware::HardwareInfo::PhysicalCoreCount();
    CHECK(physicalCores > 0);
    CHECK(physicalCores <= HostLogicalProcessors);
    CHECK(HostPhysicalCores > 0 && HostPhysicalCores <= HostLogicalProcessors);

    // 结果缓存：重复调用应一致（静态缓存路径）
    CHECK(Hardware::HardwareInfo::CacheLineSize() == lineSize);
    CHECK(Hardware::HardwareInfo::TotalPhysicalMemory() == ram);
    CHECK(Hardware::HardwareInfo::PhysicalCoreCount() == physicalCores);
}
