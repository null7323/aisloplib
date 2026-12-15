#pragma once

// ============================================================================
//  ASL/Emulation/Chip8.h
//  CHIP-8 虚拟机：64×32 单色显示、16 寄存器、16 键、双定时器
//
//  背景
//  --------------------------------------------------------------------------
//  CHIP-8 是 1970 年代的字节码解释器规范，程序从 0x200 载入，指令固定 2 字节
//  大端，35 条操作码覆盖算术、跳转、精灵绘制、BCD 与键盘。它常被用作模拟器
//  入门与自制游戏的目标平台。本模块实现的是「纯解释器」，不含音频输出、窗口
//  或 ROM 加载策略，显示与按键由调用方轮询/写入。
//
//  语义选择
//  --------------------------------------------------------------------------
//  * 8XY6 / 8XYE 采用现代语义：移位对象是 VX 自身（原版为 VY）；
//  * FX55 / FX65 不修改 I；DXYN 坐标按 64/32 取模回绕；
//  * FX0A 进入等待状态，直到 SetKey 报告某键按下，随后写入 VX 并前进 PC；
//  * 0NNN（机器码调用）在本实现中忽略并前进，不模拟 RCA 1802；
//  * 非法操作码使 Step 返回 false，PC 与寄存器保持原状（可安全停止）。
//
//  边界
//  --------------------------------------------------------------------------
//  * 内存 4096 字节，0x50 起写入 16 个 4×5 字体字形；
//  * 栈深 16；程序加载越界、取指越过 4095、FX55/FX65 越过内存均报错；
//  * 随机源为自带 SplitMix64，SetRandomSeed 可复现，不依赖全局随机库。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <cstring>
#include <vector>

namespace ASL::Emulation
{
    /// <summary>CHIP-8 解释器。</summary>
    class Chip8 final
    {
    public:
        /// <summary>内存大小（字节）。</summary>
        static constexpr SizeType MemorySize = 4096;
        /// <summary>显示宽度（像素）。</summary>
        static constexpr UInt32 DisplayWidth = 64;
        /// <summary>显示高度（像素）。</summary>
        static constexpr UInt32 DisplayHeight = 32;
        /// <summary>寄存器数量。</summary>
        static constexpr UInt32 RegisterCount = 16;
        /// <summary>栈深度。</summary>
        static constexpr UInt32 StackDepth = 16;
        /// <summary>默认程序加载地址。</summary>
        static constexpr UInt16 ProgramStart = 0x200;
        /// <summary>字体集地址。</summary>
        static constexpr UInt16 FontAddress = 0x50;

        /// <summary>构造并复位机器。</summary>
        Chip8() noexcept
        {
            Reset();
        }

        /// <summary>复位：清内存、装字体、清寄存器与显示。</summary>
        void Reset() noexcept
        {
            std::memset(memory_, 0, sizeof(memory_));
            std::memcpy(memory_ + FontAddress, FontSet, sizeof(FontSet));
            std::memset(registers_, 0, sizeof(registers_));
            std::memset(stack_, 0, sizeof(stack_));
            std::memset(display_, 0, sizeof(display_));
            std::memset(keys_, 0, sizeof(keys_));
            index_ = 0;
            programCounter_ = ProgramStart;
            stackPointer_ = 0;
            delayTimer_ = 0;
            soundTimer_ = 0;
            waitingForKey_ = false;
            waitingRegister_ = 0;
            randomState_ = 0x9E3779B97F4A7C15ull;
        }

        /// <summary>加载程序。</summary>
        /// <param name="data">程序字节。</param>
        /// <param name="size">字节数，必须大于零。</param>
        /// <param name="address">加载地址，默认 0x200。</param>
        /// <returns>地址与长度均落在内存内时返回 true。</returns>
        [[nodiscard]] bool LoadProgram(const UInt8* data, SizeType size,
                                       UInt16 address = ProgramStart) noexcept
        {
            if (data == nullptr || size == 0)
            {
                return false;
            }
            if (static_cast<SizeType>(address) + size > MemorySize)
            {
                return false;
            }
            std::memcpy(memory_ + address, data, size);
            return true;
        }

        /// <summary>加载程序（vector 版本）。</summary>
        /// <param name="program">程序字节。</param>
        /// <param name="address">加载地址，默认 0x200。</param>
        /// <returns>地址与长度均落在内存内时返回 true。</returns>
        [[nodiscard]] bool LoadProgram(const std::vector<UInt8>& program,
                                       UInt16 address = ProgramStart) noexcept
        {
            return LoadProgram(program.data(), program.size(), address);
        }

        /// <summary>执行一条指令。</summary>
        /// <returns>指令合法（或正在等待按键）时返回 true。</returns>
        [[nodiscard]] bool Step() noexcept
        {
            if (waitingForKey_)
            {
                return true;
            }
            if ((programCounter_ & 1u) != 0u
                || static_cast<SizeType>(programCounter_) + 1 >= MemorySize)
            {
                return false;
            }
            const UInt16 opcode = static_cast<UInt16>(
                (static_cast<UInt16>(memory_[programCounter_]) << 8)
                | memory_[programCounter_ + 1]);
            const UInt16 nnn = static_cast<UInt16>(opcode & 0x0FFF);
            const UInt8 x = static_cast<UInt8>((opcode >> 8) & 0x0F);
            const UInt8 y = static_cast<UInt8>((opcode >> 4) & 0x0F);
            const UInt8 n = static_cast<UInt8>(opcode & 0x0F);
            const UInt8 nn = static_cast<UInt8>(opcode & 0x00FF);
            UInt16 next = static_cast<UInt16>(programCounter_ + 2);
            switch (opcode >> 12)
            {
            case 0x0:
                if (opcode == 0x00E0)
                {
                    std::memset(display_, 0, sizeof(display_));
                }
                else if (opcode == 0x00EE)
                {
                    if (stackPointer_ == 0)
                    {
                        return false;
                    }
                    --stackPointer_;
                    next = stack_[stackPointer_];
                }
                // 其余 0NNN 为机器码调用，本实现忽略。
                break;
            case 0x1:
                next = nnn;
                break;
            case 0x2:
                if (stackPointer_ >= StackDepth)
                {
                    return false;
                }
                stack_[stackPointer_] = next;
                ++stackPointer_;
                next = nnn;
                break;
            case 0x3:
                if (registers_[x] == nn)
                {
                    next = static_cast<UInt16>(next + 2);
                }
                break;
            case 0x4:
                if (registers_[x] != nn)
                {
                    next = static_cast<UInt16>(next + 2);
                }
                break;
            case 0x5:
                if (n != 0)
                {
                    return false;
                }
                if (registers_[x] == registers_[y])
                {
                    next = static_cast<UInt16>(next + 2);
                }
                break;
            case 0x6:
                registers_[x] = nn;
                break;
            case 0x7:
                registers_[x] = static_cast<UInt8>(registers_[x] + nn);
                break;
            case 0x8:
                if (!ExecuteArithmetic(x, y, n))
                {
                    return false;
                }
                break;
            case 0x9:
                if (n != 0)
                {
                    return false;
                }
                if (registers_[x] != registers_[y])
                {
                    next = static_cast<UInt16>(next + 2);
                }
                break;
            case 0xA:
                index_ = nnn;
                break;
            case 0xB:
                next = static_cast<UInt16>(nnn + registers_[0]);
                break;
            case 0xC:
                registers_[x] = static_cast<UInt8>(NextRandom() & nn);
                break;
            case 0xD:
                if (!DrawSprite(registers_[x], registers_[y], n))
                {
                    return false;
                }
                break;
            case 0xE:
                if (n == 0xE)
                {
                    if (keys_[registers_[x] & 0x0F] != 0)
                    {
                        next = static_cast<UInt16>(next + 2);
                    }
                }
                else if (n == 0x1)
                {
                    if (keys_[registers_[x] & 0x0F] == 0)
                    {
                        next = static_cast<UInt16>(next + 2);
                    }
                }
                else
                {
                    return false;
                }
                break;
            case 0xF:
                switch (nn)
                {
                case 0x07:
                    registers_[x] = delayTimer_;
                    break;
                case 0x0A:
                    waitingForKey_ = true;
                    waitingRegister_ = x;
                    next = programCounter_;
                    break;
                case 0x15:
                    delayTimer_ = registers_[x];
                    break;
                case 0x18:
                    soundTimer_ = registers_[x];
                    break;
                case 0x1E:
                    index_ = static_cast<UInt16>(index_ + registers_[x]);
                    break;
                case 0x29:
                    index_ = static_cast<UInt16>(FontAddress
                                                 + registers_[x] * 5u);
                    break;
                case 0x33:
                    if (static_cast<SizeType>(index_) + 2 >= MemorySize)
                    {
                        return false;
                    }
                    memory_[index_] = static_cast<UInt8>(registers_[x] / 100);
                    memory_[index_ + 1] = static_cast<UInt8>(
                        (registers_[x] / 10) % 10);
                    memory_[index_ + 2] = static_cast<UInt8>(registers_[x] % 10);
                    break;
                case 0x55:
                    if (static_cast<SizeType>(index_) + x >= MemorySize)
                    {
                        return false;
                    }
                    for (UInt8 slot = 0; slot <= x; ++slot)
                    {
                        memory_[index_ + slot] = registers_[slot];
                    }
                    break;
                case 0x65:
                    if (static_cast<SizeType>(index_) + x >= MemorySize)
                    {
                        return false;
                    }
                    for (UInt8 slot = 0; slot <= x; ++slot)
                    {
                        registers_[slot] = memory_[index_ + slot];
                    }
                    break;
                default:
                    return false;
                }
                break;
            default:
                return false;
            }
            programCounter_ = next;
            return true;
        }

        /// <summary>按 60 Hz 递减延迟与声音定时器。</summary>
        void TickTimers() noexcept
        {
            if (delayTimer_ > 0)
            {
                --delayTimer_;
            }
            if (soundTimer_ > 0)
            {
                --soundTimer_;
            }
        }

        /// <summary>设置按键状态；等待按键时同时解除 FX0A。</summary>
        /// <param name="key">0..15，越界忽略。</param>
        /// <param name="down">是否按下。</param>
        void SetKey(UInt8 key, bool down) noexcept
        {
            if (key >= RegisterCount)
            {
                return;
            }
            keys_[key] = down ? 1 : 0;
            if (down && waitingForKey_)
            {
                registers_[waitingRegister_] = key;
                waitingForKey_ = false;
                programCounter_ = static_cast<UInt16>(programCounter_ + 2);
            }
        }

        /// <summary>清屏。</summary>
        void ClearDisplay() noexcept
        {
            std::memset(display_, 0, sizeof(display_));
        }

        /// <summary>读取寄存器。</summary>
        /// <param name="index">0..15，越界返回 0。</param>
        /// <returns>寄存器值。</returns>
        [[nodiscard]] UInt8 Register(UInt8 index) const noexcept
        {
            return index < RegisterCount ? registers_[index] : 0;
        }

        /// <summary>读取内存字节。</summary>
        /// <param name="address">0..4095，越界返回 0。</param>
        /// <returns>内存值。</returns>
        [[nodiscard]] UInt8 ReadMemory(UInt16 address) const noexcept
        {
            return address < MemorySize ? memory_[address] : 0;
        }

        /// <summary>索引寄存器 I。</summary>
        /// <returns>当前 I（12 位范围内由指令写入）。</returns>
        [[nodiscard]] UInt16 Index() const noexcept
        {
            return index_;
        }

        /// <summary>程序计数器。</summary>
        /// <returns>当前 PC。</returns>
        [[nodiscard]] UInt16 ProgramCounter() const noexcept
        {
            return programCounter_;
        }

        /// <summary>栈指针（已压入项数）。</summary>
        /// <returns>0..16。</returns>
        [[nodiscard]] UInt8 StackPointer() const noexcept
        {
            return stackPointer_;
        }

        /// <summary>延迟定时器。</summary>
        /// <returns>剩余 tick 数。</returns>
        [[nodiscard]] UInt8 DelayTimer() const noexcept
        {
            return delayTimer_;
        }

        /// <summary>声音定时器。</summary>
        /// <returns>剩余 tick 数。</returns>
        [[nodiscard]] UInt8 SoundTimer() const noexcept
        {
            return soundTimer_;
        }

        /// <summary>是否应当发声。</summary>
        /// <returns>声音定时器非零时返回 true。</returns>
        [[nodiscard]] bool SoundActive() const noexcept
        {
            return soundTimer_ > 0;
        }

        /// <summary>是否处于 FX0A 等待按键状态。</summary>
        /// <returns>等待中返回 true。</returns>
        [[nodiscard]] bool IsWaitingForKey() const noexcept
        {
            return waitingForKey_;
        }

        /// <summary>查询显示像素。</summary>
        /// <param name="x">0..63，越界返回 false。</param>
        /// <param name="y">0..31，越界返回 false。</param>
        /// <returns>像素点亮时返回 true。</returns>
        [[nodiscard]] bool Pixel(UInt32 x, UInt32 y) const noexcept
        {
            if (x >= DisplayWidth || y >= DisplayHeight)
            {
                return false;
            }
            return display_[y * DisplayWidth + x] != 0;
        }

        /// <summary>查询按键状态。</summary>
        /// <param name="key">0..15，越界返回 false。</param>
        /// <returns>按下时返回 true。</returns>
        [[nodiscard]] bool Key(UInt8 key) const noexcept
        {
            return key < RegisterCount && keys_[key] != 0;
        }

        /// <summary>设置随机种子（影响 CXNN）。</summary>
        /// <param name="seed">任意 64 位种子。</param>
        void SetRandomSeed(UInt64 seed) noexcept
        {
            randomState_ = seed;
        }

    private:
        /// <summary>执行 8XYn 算术/逻辑指令。</summary>
        [[nodiscard]] bool ExecuteArithmetic(UInt8 x, UInt8 y, UInt8 n) noexcept
        {
            switch (n)
            {
            case 0x0:
                registers_[x] = registers_[y];
                return true;
            case 0x1:
                registers_[x] = static_cast<UInt8>(registers_[x] | registers_[y]);
                return true;
            case 0x2:
                registers_[x] = static_cast<UInt8>(registers_[x] & registers_[y]);
                return true;
            case 0x3:
                registers_[x] = static_cast<UInt8>(registers_[x] ^ registers_[y]);
                return true;
            case 0x4:
            {
                const UInt16 sum = static_cast<UInt16>(registers_[x])
                                   + static_cast<UInt16>(registers_[y]);
                registers_[x] = static_cast<UInt8>(sum & 0xFF);
                registers_[15] = sum > 0xFF ? 1 : 0;
                return true;
            }
            case 0x5:
            {
                const UInt8 left = registers_[x];
                const UInt8 right = registers_[y];
                registers_[x] = static_cast<UInt8>(left - right);
                registers_[15] = left >= right ? 1 : 0;
                return true;
            }
            case 0x6:
            {
                const UInt8 value = registers_[x];
                registers_[x] = static_cast<UInt8>(value >> 1);
                registers_[15] = static_cast<UInt8>(value & 0x01);
                return true;
            }
            case 0x7:
            {
                const UInt8 left = registers_[x];
                const UInt8 right = registers_[y];
                registers_[x] = static_cast<UInt8>(right - left);
                registers_[15] = right >= left ? 1 : 0;
                return true;
            }
            case 0xE:
            {
                const UInt8 value = registers_[x];
                registers_[x] = static_cast<UInt8>(value << 1);
                registers_[15] = static_cast<UInt8>((value >> 7) & 0x01);
                return true;
            }
            default:
                return false;
            }
        }

        /// <summary>绘制 DXYN 精灵并更新碰撞标志。</summary>
        [[nodiscard]] bool DrawSprite(UInt8 x, UInt8 y, UInt8 height) noexcept
        {
            if (static_cast<SizeType>(index_) + height > MemorySize)
            {
                return false;
            }
            const UInt32 originX = x % DisplayWidth;
            const UInt32 originY = y % DisplayHeight;
            registers_[15] = 0;
            for (UInt32 row = 0; row < height; ++row)
            {
                const UInt8 bits = memory_[index_ + row];
                const UInt32 py = (originY + row) % DisplayHeight;
                for (UInt32 bit = 0; bit < 8; ++bit)
                {
                    if ((bits & (0x80u >> bit)) == 0)
                    {
                        continue;
                    }
                    const UInt32 px = (originX + bit) % DisplayWidth;
                    UInt8& target = display_[py * DisplayWidth + px];
                    if (target != 0)
                    {
                        target = 0;
                        registers_[15] = 1;
                    }
                    else
                    {
                        target = 1;
                    }
                }
            }
            return true;
        }

        /// <summary>SplitMix64 取一个字节。</summary>
        [[nodiscard]] UInt8 NextRandom() noexcept
        {
            randomState_ += 0x9E3779B97F4A7C15ull;
            UInt64 value = randomState_;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            value ^= value >> 31;
            return static_cast<UInt8>(value & 0xFF);
        }

        /// <summary>标准 4×5 字体集（0–F）。</summary>
        inline static constexpr UInt8 FontSet[80] = {
            0xF0, 0x90, 0x90, 0x90, 0xF0,  // 0
            0x20, 0x60, 0x20, 0x20, 0x70,  // 1
            0xF0, 0x10, 0xF0, 0x80, 0xF0,  // 2
            0xF0, 0x10, 0xF0, 0x10, 0xF0,  // 3
            0x90, 0x90, 0xF0, 0x10, 0x10,  // 4
            0xF0, 0x80, 0xF0, 0x10, 0xF0,  // 5
            0xF0, 0x80, 0xF0, 0x90, 0xF0,  // 6
            0xF0, 0x10, 0x20, 0x40, 0x40,  // 7
            0xF0, 0x90, 0xF0, 0x90, 0xF0,  // 8
            0xF0, 0x90, 0xF0, 0x10, 0xF0,  // 9
            0xF0, 0x90, 0xF0, 0x90, 0x90,  // A
            0xE0, 0x90, 0xE0, 0x90, 0xE0,  // B
            0xF0, 0x80, 0x80, 0x80, 0xF0,  // C
            0xE0, 0x90, 0x90, 0x90, 0xE0,  // D
            0xF0, 0x80, 0xF0, 0x80, 0xF0,  // E
            0xF0, 0x80, 0xF0, 0x80, 0x80}; // F

        UInt8 memory_[MemorySize];
        UInt8 registers_[RegisterCount];
        UInt16 index_;
        UInt16 programCounter_;
        UInt16 stack_[StackDepth];
        UInt8 stackPointer_;
        UInt8 delayTimer_;
        UInt8 soundTimer_;
        UInt8 display_[DisplayWidth * DisplayHeight];
        UInt8 keys_[RegisterCount];
        bool waitingForKey_;
        UInt8 waitingRegister_;
        UInt64 randomState_;
    };
}  // namespace ASL::Emulation
