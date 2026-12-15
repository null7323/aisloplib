#pragma once

// ============================================================================
//  ASL/Hardware/VirtualDevices.h
//  虚拟外围设备：VirtualUart / VirtualI2c / VirtualTimer / VirtualGpio
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  四种虚拟设备都模拟一个简单的硬件寄存器接口：串口、I2C 总线、定时器、GPIO。共享「状态机 + 显式时钟推进 + 无真实 IO」的模型。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <deque>
#include <vector>

namespace ASL::Hardware
{
    // ========================================================================
    //  //  ASL/Hardware/VirtualUart.h
    //  //  虚拟 UART：TX/RX FIFO、溢出/下溢检测、外部注入接收
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  串口协议栈（Modbus RTU、AT 命令、调试控制台）的测试需要一个可控的 UART：
    //  //  能写发送缓冲、能注入接收字节、能检测 FIFO 溢出。本文件提供纯软件模型，
    //  //  状态机完全确定，可用 Python 逐操作对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * TX/RX 各一个定长 FIFO（环形，深度构造时给定）；
    //  //  * Write：TX 满则 txOverflow++；否则入队；
    //  //  * Read：RX 空则 rxUnderflow++；否则出队；
    //  //  * Inject：模拟外部设备发来字节（RX 满则丢弃并计 overflow）；
    //  //  * 统计 txCount（成功写入数）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  深度至少 1；字节按 UInt8 环绕。
    // ========================================================================


    /// <summary>虚拟 UART（FIFO 模型）。</summary>
    class VirtualUart final
    {
    private:
        /// <summary>FIFO 深度。</summary>
        SizeType depth_ = 8;
        /// <summary>发送 FIFO。</summary>
        std::deque<UInt8> tx_;
        /// <summary>接收 FIFO。</summary>
        std::deque<UInt8> rx_;
        /// <summary>TX 溢出次数。</summary>
        UInt64 txOverflow_ = 0;
        /// <summary>RX 下溢次数。</summary>
        UInt64 rxUnderflow_ = 0;
        /// <summary>成功写入 TX 的字节数。</summary>
        UInt64 txCount_ = 0;

    public:
        /// <summary>构造 UART。</summary>
        /// <param name="depth">FIFO 深度。</param>
        explicit VirtualUart(SizeType depth = 8)
            : depth_(depth < 1 ? 1 : depth)
        {
        }

        /// <summary>发送一字节。</summary>
        /// <param name="value">字节。</param>
        /// <returns>入队成功返回 true；FIFO 满返回 false。</returns>
        bool Write(UInt8 value)
        {
            if (tx_.size() >= depth_)
            {
                ++txOverflow_;
                return false;
            }
            tx_.push_back(value);
            ++txCount_;
            return true;
        }

        /// <summary>接收一字节。</summary>
        /// <param name="value">输出字节。</param>
        /// <returns>成功返回 true；RX 空返回 false。</returns>
        bool Read(UInt8& value)
        {
            if (rx_.empty())
            {
                ++rxUnderflow_;
                return false;
            }
            value = rx_.front();
            rx_.pop_front();
            return true;
        }

        /// <summary>外部注入一个接收字节。</summary>
        /// <param name="value">字节。</param>
        /// <returns>入队成功返回 true；RX 满返回 false。</returns>
        bool Inject(UInt8 value)
        {
            if (rx_.size() >= depth_)
            {
                return false;
            }
            rx_.push_back(value);
            return true;
        }

        /// <summary>TX 溢出次数。</summary>
        [[nodiscard]] UInt64 TxOverflow() const noexcept { return txOverflow_; }
        /// <summary>RX 下溢次数。</summary>
        [[nodiscard]] UInt64 RxUnderflow() const noexcept { return rxUnderflow_; }
        /// <summary>成功写入 TX 的字节数。</summary>
        [[nodiscard]] UInt64 TxCount() const noexcept { return txCount_; }
        /// <summary>TX 当前深度。</summary>
        [[nodiscard]] SizeType TxSize() const noexcept { return tx_.size(); }
        /// <summary>RX 当前深度。</summary>
        [[nodiscard]] SizeType RxSize() const noexcept { return rx_.size(); }
    };

    // ========================================================================
    //  //  ASL/Hardware/VirtualI2c.h
    //  //  虚拟 I2C 总线：7 位地址从设备注册、寄存器指针读写、无设备 NAK
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  驱动/固件测试常需要在不接真实器件的情况下验证 I2C 事务流程（地址仲裁、
    //  //  寄存器指针自增、错误处理）。本文件提供一个纯软件的 I2C 总线模型：
    //  //  注册若干从设备，每个设备有 r 个字节寄存器和一个"当前指针"，写操作写当前
    //  //  指针处并自增，读操作读当前指针处；未注册地址返回 NAK。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 地址空间 0..127（7 位）；每个设备是 regCount 字节的寄存器堆 + 指针；
    //  //  * Write(addr, byte)：写入并让指针循环自增；无设备 -> NAK，计数 +1；
    //  //  * Read(addr, out)：读指针处；无设备 -> NAK；
    //  //  * 统计 write 成功数与 NAK 数，便于断言事务成败。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  地址 >=128 视为非法；regCount>=1；同一地址重复注册保留首个。
    // ========================================================================


    /// <summary>虚拟 I2C 总线。</summary>
    class VirtualI2cBus final
    {
    private:
        /// <summary>一个从设备的寄存器堆与指针。</summary>
        struct Device
        {
            /// <summary>寄存器内容。</summary>
            std::vector<UInt8> Registers;
            /// <summary>当前寄存器指针。</summary>
            SizeType Pointer = 0;
        };

        /// <summary>索引为地址的设备槽，nullptr 表示无设备。</summary>
        std::vector<Device*> slots_;
        /// <summary>成功写入次数。</summary>
        UInt64 writes_ = 0;
        /// <summary>NAK 次数。</summary>
        UInt64 naks_ = 0;
        /// <summary>寄存器数（所有设备相同）。</summary>
        SizeType regCount_ = 8;

    public:
        /// <summary>构造总线。</summary>
        /// <param name="regCount">每个从设备的寄存器数。</param>
        explicit VirtualI2cBus(SizeType regCount = 8)
            : slots_(128, nullptr)
            , regCount_(regCount < 1 ? 1 : regCount)
        {
        }

        /// <summary>析构：释放从设备。</summary>
        ~VirtualI2cBus()
        {
            for (Device* device : slots_)
            {
                delete device;
            }
        }

        /// <summary>禁止拷贝（持有裸指针）。</summary>
        VirtualI2cBus(const VirtualI2cBus&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        VirtualI2cBus& operator=(const VirtualI2cBus&) = delete;

        /// <summary>挂载一个从设备。</summary>
        /// <param name="address">7 位地址。</param>
        /// <returns>地址合法且未占用返回 true。</returns>
        bool Attach(UInt32 address)
        {
            if (address >= 128 || slots_[address] != nullptr)
            {
                return false;
            }
            Device* device = new Device();
            device->Registers.assign(regCount_, 0);
            slots_[address] = device;
            return true;
        }

        /// <summary>向设备写一字节。</summary>
        /// <param name="address">7 位地址。</param>
        /// <param name="value">字节。</param>
        /// <returns>成功返回 true；无设备返回 false（NAK）。</returns>
        bool Write(UInt32 address, UInt8 value)
        {
            if (address >= 128 || slots_[address] == nullptr)
            {
                ++naks_;
                return false;
            }
            Device& device = *slots_[address];
            device.Registers[device.Pointer] = value;
            device.Pointer = (device.Pointer + 1) % regCount_;
            ++writes_;
            return true;
        }

        /// <summary>从设备读一字节（当前指针处）。</summary>
        /// <param name="address">7 位地址。</param>
        /// <param name="value">输出字节。</param>
        /// <returns>成功返回 true；无设备返回 false（NAK）。</returns>
        bool Read(UInt32 address, UInt8& value)
        {
            if (address >= 128 || slots_[address] == nullptr)
            {
                ++naks_;
                return false;
            }
            value = (*slots_[address]).Registers[(*slots_[address]).Pointer];
            return true;
        }

        /// <summary>设置寄存器指针。</summary>
        /// <param name="address">7 位地址。</param>
        /// <param name="pointer">寄存器下标（取模）。</param>
        /// <returns>成功返回 true。</returns>
        bool Seek(UInt32 address, SizeType pointer)
        {
            if (address >= 128 || slots_[address] == nullptr)
            {
                ++naks_;
                return false;
            }
            (*slots_[address]).Pointer = pointer % regCount_;
            return true;
        }

        /// <summary>成功写入次数。</summary>
        [[nodiscard]] UInt64 WriteCount() const noexcept { return writes_; }
        /// <summary>NAK 次数。</summary>
        [[nodiscard]] UInt64 NakCount() const noexcept { return naks_; }
        /// <summary>是否挂载了某地址的设备。</summary>
        [[nodiscard]] bool HasDevice(UInt32 address) const
        {
            return address < 128 && slots_[address] != nullptr;
        }
    };

    // ========================================================================
    //  //  ASL/Hardware/VirtualTimer.h
    //  //  虚拟可编程定时器：预分频、递减计数、自动重载、中断计数
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  嵌入式/固件的定时器语义（预分频器把总线时钟分频后再驱动递减计数器，
    //  //  计数到 0 触发中断并按自动重载位决定是否重装）在真实硬件上难以复现边界
    //  //  （重载值=0、单次模式停止）。本文件提供确定性软件模型，可精确对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 每次 Tick(n) 推进 n 个总线周期；预分频累加器每达到 prescaler 才让
    //  //    计数器动作一次；
    //  //  * 计数器动作：若当前为 0 则触发中断并按 autoReload 决定重装/停止，
    //  //    否则减 1；
    //  //  * 停止后（单次模式）后续 Tick 不再动作。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  prescaler>=1、reload>=0；autoReload=false 时中断后停止。
    // ========================================================================


    /// <summary>虚拟可编程定时器。</summary>
    class VirtualTimer final
    {
    private:
        /// <summary>预分频系数。</summary>
        UInt32 prescaler_ = 1;
        /// <summary>重载值。</summary>
        UInt32 reload_ = 0;
        /// <summary>是否自动重载。</summary>
        bool autoReload_ = true;
        /// <summary>当前计数值。</summary>
        UInt32 counter_ = 0;
        /// <summary>预分频累加器。</summary>
        UInt32 prescalerAcc_ = 0;
        /// <summary>中断次数。</summary>
        UInt64 interrupts_ = 0;
        /// <summary>是否已停止（单次模式中断后）。</summary>
        bool stopped_ = false;

    public:
        /// <summary>构造定时器。</summary>
        /// <param name="prescaler">预分频系数（>=1）。</param>
        /// <param name="reload">重载值。</param>
        /// <param name="autoReload">是否自动重载。</param>
        VirtualTimer(UInt32 prescaler, UInt32 reload, bool autoReload)
            : prescaler_(prescaler < 1 ? 1 : prescaler)
            , reload_(reload)
            , autoReload_(autoReload)
            , counter_(reload)
        {
        }

        /// <summary>推进 n 个总线周期。</summary>
        /// <param name="cycles">周期数。</param>
        void Tick(UInt32 cycles)
        {
            if (stopped_)
            {
                return;
            }
            for (UInt32 i = 0; i < cycles; ++i)
            {
                ++prescalerAcc_;
                if (prescalerAcc_ < prescaler_)
                {
                    continue;
                }
                prescalerAcc_ = 0;
                if (counter_ == 0)
                {
                    ++interrupts_;
                    if (autoReload_)
                    {
                        counter_ = reload_;
                    }
                    else
                    {
                        stopped_ = true;
                        return;
                    }
                }
                else
                {
                    --counter_;
                }
            }
        }

        /// <summary>中断次数。</summary>
        [[nodiscard]] UInt64 Interrupts() const noexcept { return interrupts_; }
        /// <summary>当前计数值。</summary>
        [[nodiscard]] UInt32 Counter() const noexcept { return counter_; }
        /// <summary>是否已停止。</summary>
        [[nodiscard]] bool Stopped() const noexcept { return stopped_; }

        /// <summary>重新装载计数值并清除停止标志。</summary>
        void Reload()
        {
            counter_ = reload_;
            prescalerAcc_ = 0;
            stopped_ = false;
        }
    };

    // ========================================================================
    //  //  ASL/Hardware/VirtualGpio.h
    //  //  虚拟 GPIO：引脚方向/电平/上下拉、边沿检测计数
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  按键消抖、中断触发、外设握手都依赖 GPIO 的方向与边沿语义。真实板卡上
    //  //  难以复现"输入引脚写被拒绝""上拉默认高"这类规则。本文件提供确定性模型，
    //  //  支持方向切换、输出写、输入读、上升/下降沿计数，可逐操作对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 每引脚有 direction（0=输入、1=输出）、level、pull（无/上拉/下拉）；
    //  //  * 输入引脚允许 Write 吗？不允许——写输入引脚返回 false（真实硬件行为）；
    //  //  * 边沿计数：输出写导致的电平变化会被记录为上升/下降沿；
    //  //  * 输入引脚的默认电平由上下拉决定（上拉=1、下拉/无=0）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  引脚数至少 1；越界引脚操作返回 false。
    // ========================================================================


    /// <summary>引脚上下拉配置。</summary>
    enum class GpioPull : Int32
    {
        /// <summary>无上下拉。</summary>
        None = 0,
        /// <summary>上拉（默认高）。</summary>
        Up = 1,
        /// <summary>下拉（默认低）。</summary>
        Down = 2
    };

    /// <summary>虚拟 GPIO 控制器。</summary>
    class VirtualGpio final
    {
    private:
        /// <summary>引脚数。</summary>
        SizeType pinCount_ = 0;
        /// <summary>方向：0 输入、1 输出。</summary>
        std::vector<UInt8> direction_;
        /// <summary>电平。</summary>
        std::vector<UInt8> level_;
        /// <summary>上下拉。</summary>
        std::vector<GpioPull> pull_;
        /// <summary>各引脚上升沿计数。</summary>
        std::vector<UInt32> risingEdges_;
        /// <summary>各引脚下降沿计数。</summary>
        std::vector<UInt32> fallingEdges_;

    public:
        /// <summary>构造控制器。</summary>
        /// <param name="pinCount">引脚数。</param>
        explicit VirtualGpio(SizeType pinCount)
            : pinCount_(pinCount < 1 ? 1 : pinCount)
            , direction_(pinCount_ < 1 ? 1 : pinCount_, 0)
            , level_(pinCount_ < 1 ? 1 : pinCount_, 0)
            , pull_(pinCount_ < 1 ? 1 : pinCount_, GpioPull::None)
            , risingEdges_(pinCount_ < 1 ? 1 : pinCount_, 0)
            , fallingEdges_(pinCount_ < 1 ? 1 : pinCount_, 0)
        {
        }

        /// <summary>设置引脚方向。</summary>
        /// <param name="pin">引脚号。</param>
        /// <param name="output">true 为输出。</param>
        /// <returns>合法返回 true。</returns>
        bool SetDirection(SizeType pin, bool output)
        {
            if (pin >= pinCount_)
            {
                return false;
            }
            direction_[pin] = output ? 1 : 0;
            return true;
        }

        /// <summary>设置上拉/下拉。</summary>
        /// <param name="pin">引脚号。</param>
        /// <param name="pull">上下拉配置。</param>
        /// <returns>合法返回 true。</returns>
        bool SetPull(SizeType pin, GpioPull pull)
        {
            if (pin >= pinCount_)
            {
                return false;
            }
            pull_[pin] = pull;
            if (direction_[pin] == 0)
            {
                // 输入引脚电平跟随上下拉
                level_[pin] = (pull == GpioPull::Up) ? 1 : 0;
            }
            return true;
        }

        /// <summary>写输出电平（仅输出引脚）。</summary>
        /// <param name="pin">引脚号。</param>
        /// <param name="high">是否高电平。</param>
        /// <returns>合法且为输出引脚返回 true。</returns>
        bool Write(SizeType pin, bool high)
        {
            if (pin >= pinCount_ || direction_[pin] == 0)
            {
                return false;   // 写输入引脚被拒绝
            }
            const UInt8 next = high ? 1 : 0;
            if (level_[pin] == 0 && next == 1)
            {
                ++risingEdges_[pin];
            }
            else if (level_[pin] == 1 && next == 0)
            {
                ++fallingEdges_[pin];
            }
            level_[pin] = next;
            return true;
        }

        /// <summary>读引脚电平。</summary>
        /// <param name="pin">引脚号。</param>
        /// <returns>高电平返回 true；越界返回 false。</returns>
        [[nodiscard]] bool Read(SizeType pin) const
        {
            return pin < pinCount_ && level_[pin] != 0;
        }

        /// <summary>上升沿计数。</summary>
        [[nodiscard]] UInt32 RisingEdges(SizeType pin) const
        {
            return pin < pinCount_ ? risingEdges_[pin] : 0;
        }

        /// <summary>下降沿计数。</summary>
        [[nodiscard]] UInt32 FallingEdges(SizeType pin) const
        {
            return pin < pinCount_ ? fallingEdges_[pin] : 0;
        }

        /// <summary>引脚数。</summary>
        [[nodiscard]] SizeType PinCount() const noexcept { return pinCount_; }
    };

}  // namespace ASL::Hardware
