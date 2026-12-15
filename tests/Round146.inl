// ============================================================================
//  第 146 轮：硬件本机接口补充（TSC / 拓扑）+ 虚拟硬件设备（I2C / UART / Timer / GPIO）
//  独立 oracle：tools/round146_oracle.py 生成虚拟设备期望值（Python 状态机）。
//  本机接口用"两条独立路径互验"：TSC 频率同时用 CPUID leaf 0x15 与 rdtsc 标定，
//  两者误差 < 10% 才通过——这比单一来源更可信。
// ============================================================================
void TestRound146()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 虚拟 I2C
    {
        CHECK_SECTION("硬件146 / 虚拟 I2C 总线");
        for (const auto& c : VbusCases)
        {
            Hardware::VirtualI2cBus bus(static_cast<SizeType>(c.regCount));
            for (int i = 0; i < c.deviceCount; ++i)
            {
                CHECK(bus.Attach(static_cast<UInt32>(c.deviceAddrs[i])));
            }
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { got = bus.Write(static_cast<UInt32>(op.address), static_cast<UInt8>(op.value)) ? 0 : -1; }
                else if (op.kind == 1) { UInt8 v = 0; got = bus.Read(static_cast<UInt32>(op.address), v) ? static_cast<Int32>(v) : -1; }
                else if (op.kind == 2) { got = static_cast<Int32>(bus.WriteCount()); }
                else { got = static_cast<Int32>(bus.NakCount()); }
                CHECK(got == op.expected);
            }
        }
        Hardware::VirtualI2cBus bus(4);
        CHECK(bus.Attach(0x50));
        CHECK(!bus.Attach(0x50));       // 重复挂载被拒
        CHECK(!bus.Attach(200));        // 地址越界
        CHECK(bus.HasDevice(0x50) && !bus.HasDevice(0x51));
        CHECK(!bus.Write(0x51, 1));     // 无设备 NAK
        CHECK(bus.NakCount() == 1);
        CHECK(bus.Write(0x50, 0xAB));
        UInt8 readBack = 0;
        CHECK(bus.Seek(0x50, 0));
        CHECK(bus.Read(0x50, readBack) && readBack == 0xAB);
    }

    // 2) 虚拟 UART
    {
        CHECK_SECTION("硬件146 / 虚拟 UART FIFO");
        for (const auto& c : VuartCases)
        {
            Hardware::VirtualUart uart(static_cast<SizeType>(c.fifoDepth));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { got = uart.Write(static_cast<UInt8>(op.value)) ? 0 : -1; }
                else if (op.kind == 1) { UInt8 v = 0; got = uart.Read(v) ? static_cast<Int32>(v) : -1; }
                else if (op.kind == 2) { got = uart.Inject(static_cast<UInt8>(op.value)) ? 0 : -1; }
                else if (op.kind == 3) { got = static_cast<Int32>(uart.TxOverflow()); }
                else if (op.kind == 4) { got = static_cast<Int32>(uart.RxUnderflow()); }
                else { got = static_cast<Int32>(uart.TxCount()); }
                CHECK(got == op.expected);
            }
        }
        Hardware::VirtualUart uart(2);
        CHECK(uart.Write(1) && uart.Write(2));
        CHECK(!uart.Write(3));          // 满
        CHECK(uart.TxOverflow() == 1 && uart.TxCount() == 2);
        UInt8 v = 0;
        CHECK(!uart.Read(v));           // 空
        CHECK(uart.RxUnderflow() == 1);
        CHECK(uart.Inject(9) && uart.Inject(8));
        CHECK(!uart.Inject(7));         // RX 满
        CHECK(uart.Read(v) && v == 9);
    }

    // 3) 虚拟定时器
    {
        CHECK_SECTION("硬件146 / 虚拟可编程定时器");
        for (const auto& c : VtmCases)
        {
            Hardware::VirtualTimer timer(static_cast<UInt32>(c.prescaler),
                                         static_cast<UInt32>(c.reload),
                                         c.autoReload != 0);
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { timer.Tick(static_cast<UInt32>(op.value)); got = 0; }
                else if (op.kind == 1) { got = static_cast<Int32>(timer.Interrupts()); }
                else { got = static_cast<Int32>(timer.Counter()); }
                CHECK(got == op.expected);
            }
        }
        // 单次模式：中断后停止
        Hardware::VirtualTimer oneShot(1, 3, false);
        oneShot.Tick(10);
        CHECK(oneShot.Interrupts() == 1);
        CHECK(oneShot.Stopped());
        oneShot.Tick(100);
        CHECK(oneShot.Interrupts() == 1);   // 已停止不再计
        oneShot.Reload();
        CHECK(!oneShot.Stopped() && oneShot.Counter() == 3);
    }

    // 4) 虚拟 GPIO
    {
        CHECK_SECTION("硬件146 / 虚拟 GPIO");
        for (const auto& c : VgpioCases)
        {
            Hardware::VirtualGpio gpio(static_cast<SizeType>(c.pinCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                const SizeType pin = static_cast<SizeType>(op.pin);
                Int32 got = 0;
                if (op.kind == 0) { gpio.SetDirection(pin, op.value != 0); got = 0; }
                else if (op.kind == 1) { got = gpio.Write(pin, op.value != 0) ? 0 : -1; }
                else if (op.kind == 2) { got = gpio.Read(pin) ? 1 : 0; }
                else if (op.kind == 3) { got = static_cast<Int32>(gpio.RisingEdges(pin)); }
                else { got = static_cast<Int32>(gpio.FallingEdges(pin)); }
                if (op.kind >= 1) { CHECK(got == op.expected); }
            }
        }
        Hardware::VirtualGpio gpio(2);
        CHECK(!gpio.Write(0, true));        // 输入引脚写被拒
        CHECK(gpio.SetDirection(0, true));
        CHECK(gpio.Write(0, true));
        CHECK(gpio.Read(0));
        CHECK(gpio.Write(0, false));
        CHECK(gpio.RisingEdges(0) == 1 && gpio.FallingEdges(0) == 1);
        CHECK(gpio.SetPull(1, Hardware::GpioPull::Up));
        CHECK(gpio.Read(1));                // 上拉默认高
        CHECK(gpio.SetPull(1, Hardware::GpioPull::Down));
        CHECK(!gpio.Read(1));
        CHECK(!gpio.SetDirection(9, true)); // 越界
    }

    // 5) TSC 时钟（两条独立路径互验）
    {
        CHECK_SECTION("硬件146 / TSC 频率与读数");
        const UInt64 cpuidFreq = Hardware::TscClock::FrequencyFromCpuidExposed();
        const UInt64 calibrated = Hardware::TscClock::Frequency();
        if (calibrated == 0)
        {
            // 非 x86：跳过（但项目目标平台是 x86-64，正常会进入下面分支）
            CHECK(cpuidFreq == 0);
        }
        else
        {
            CHECK(calibrated > 500000000ull);     // > 0.5 GHz
            CHECK(calibrated < 10000000000ull);   // < 10 GHz
            if (cpuidFreq != 0)
            {
                // 两条路径误差 < 10%
                const UInt64 diff = (cpuidFreq > calibrated)
                    ? (cpuidFreq - calibrated) : (calibrated - cpuidFreq);
                CHECK(diff * 10 < calibrated);
            }
            const UInt64 a = Hardware::TscClock::Now();
            volatile UInt64 spin = 0;
            for (UInt32 i = 0; i < 100000; ++i) { spin += i; }
            const UInt64 b = Hardware::TscClock::Now();
            CHECK(b > a);                                // 单调递增
            CHECK(Hardware::TscClock::TicksToNanoseconds(b - a) > 0);
        }
    }

    // 6) CPU 拓扑
    {
        CHECK_SECTION("硬件146 / CPU 拓扑与 NUMA");
        const UInt32 smt = Hardware::CpuTopology::ThreadsPerCore();
        const UInt32 cores = Hardware::CpuTopology::CoresPerPackage();
        const UInt32 numa = Hardware::CpuTopology::NumaNodeCount();
        CHECK(numa >= 1);
        if (Hardware::CpuTopology::HasTopology())
        {
            CHECK(smt >= 1);
            CHECK(cores >= 1);
            CHECK(smt <= 8);          // 超线程一般 1-4，留余量
            CHECK(cores <= 512);
        }
        // 结果缓存：重复调用一致
        CHECK(Hardware::CpuTopology::ThreadsPerCore() == smt);
        CHECK(Hardware::CpuTopology::CoresPerPackage() == cores);
        CHECK(Hardware::CpuTopology::NumaNodeCount() == numa);
    }
}
