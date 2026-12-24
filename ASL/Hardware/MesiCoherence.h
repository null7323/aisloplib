#pragma once

// ============================================================================
//  ASL/Hardware/MesiCoherence.h
//  多核 MESI 缓存一致性协议模拟器（纯软件模型，第 136 轮）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  N 个直接映射缓存（每核一个）共享一条总线，每个缓存行状态 ∈
//  {Invalid, Shared, Exclusive, Modified}。访存操作 Read/Write 按教科书
//  MESI 状态表驱动总线事务（BusRd / BusRdX / BusUpgr），统计命中/缺失、
//  总线流量、写回与失效。
//
//  与库内其它硬件模块的边界
//  --------------------------------------------------------------------------
//  * `CacheSimulator.h` 是单核命中率模型：不区分读写、没有行状态、没有
//    总线——做"访存模式分析"用它；本模块模拟的是**多核协议行为**（哪个核
//    在什么状态、每次访存触发了什么总线事务），做一致性协议教学/验证用它；
//  * `PageTableWalker.h` 是地址翻译，与本模块正交。
//
//  模型化简（刻意为之，均有据可依）
//  --------------------------------------------------------------------------
//  1. **每个地址即一个缓存行**：不建模行内偏移与块大小——MESI 的状态迁移
//     与行内偏移正交，建模偏移只会引入与协议无关的杂音；
//  2. 直接映射（行数 = 每核配置数，tag = 地址 / 行数）——相联度与 MESI
//     状态机正交，直接映射让"驱逐"可预测、测试可精确断言；
//  3. 无时序、无 MSHR/写缓冲——协议层行为模型，不是性能模型；
//  4. E→M 静默升级（写命中且独占时不发总线事务）是 MESI 的核心优化，
//     统计里必须体现（BusUpgrades 不增加）；
//  5. 驱逐 M 行 → 写回内存后该行直接丢弃（本模型不建模"驱逐侦听"——
//     简化 总线不支持 snoop-filter 的场景，见 Hennessy & Patterson 附录 B
//     的基本 MESI 描述；真实芯片的驱逐还会广播 BusUpgr 语义的侦听，
//     那是本模型的已知边界）。
//
//  状态表（读/写视角，Solihin "Foundations of Cache Coherence" 第 7 章）
//  --------------------------------------------------------------------------
//      当前状态 | 读            | 写
//      --------+---------------+--------------------------------
//      I       | BusRd → S/E   | BusRdX → M
//      S       | hit           | BusUpgr → M（先使其他 S 失效）
//      E       | hit           | 静默 → M（无总线事务）
//      M       | hit           | hit
//  总线侦听（BusRd）：其他核 M → 写回+S（SharedTransfers++）、E → S、S → S。
//  总线侦听（BusRdX/BusUpgr）：其他核 M → 写回、任意 → I（Invalidations++）。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Hardware
{
    /// <summary>MESI 缓存行状态。</summary>
    enum class MesiState : UInt8
    {
        /// <summary>无效：本核没有这行。</summary>
        Invalid = 0,
        /// <summary>共享：可能与其它核共有，数据干净。</summary>
        Shared = 1,
        /// <summary>独占：仅本核持有且数据干净（写可直接静默升级）。</summary>
        Exclusive = 2,
        /// <summary>已修改：本核持有且数据脏（写回后才能被他人共享）。</summary>
        Modified = 3,
    };

    /// <summary>MESI 协议运行统计。</summary>
    struct MesiStatistics final
    {
        /// <summary>读命中（S/E/M 状态下读）。</summary>
        UInt64 ReadHits = 0;
        /// <summary>读缺失（触发 BusRd）。</summary>
        UInt64 ReadMisses = 0;
        /// <summary>写命中：M 直接写、E 静默升级、S 经 BusUpgr 升级。</summary>
        UInt64 WriteHits = 0;
        /// <summary>写缺失（触发 BusRdX）。</summary>
        UInt64 WriteMisses = 0;
        /// <summary>BusRd 事务数（读缺失）。</summary>
        UInt64 BusReads = 0;
        /// <summary>BusRdX 事务数（写缺失）。</summary>
        UInt64 BusReadExclusive = 0;
        /// <summary>BusUpgr 事务数（S 态写命中升级）。</summary>
        UInt64 BusUpgrades = 0;
        /// <summary>写回次数（M 行被侦听降级或被驱逐）。</summary>
        UInt64 Writebacks = 0;
        /// <summary>远端失效次数（他人写时本核 S/E/M → I）。</summary>
        UInt64 Invalidations = 0;
        /// <summary>行驱逐次数（直接映射冲突替换）。</summary>
        UInt64 Evictions = 0;
        /// <summary>共享迁移次数（M/E → S，数据经总线交给请求方）。</summary>
        UInt64 SharedTransfers = 0;
    };

    /// <summary>
    /// 多核 MESI 缓存一致性模拟器：N 个直接映射缓存 + 共享总线。
    /// </summary>
    /// <remarks>
    /// 纯软件模型：不访问真实硬件、无时序；全部行为可由教科书状态表独立
    /// 复算（测试即按状态表手工推演每一步的统计值）。行映射：行号 =
    /// 地址 mod 行数，tag = 地址 / 行数；每个地址即一个完整缓存行。
    /// </remarks>
    class MesiCoherence final
    {
    public:
        /// <summary>构造一致性域。</summary>
        /// <param name="coreCount">核数（≥1，不足按 1 处理）。</param>
        /// <param name="linesPerCore">每核缓存行数（直接映射，≥1）。</param>
        MesiCoherence(UInt32 coreCount, UInt32 linesPerCore = 64)
        {
            Reset(coreCount, linesPerCore);
        }

        /// <summary>重建一致性域（核数/行数/统计/行状态全部清零）。</summary>
        /// <param name="coreCount">核数。</param>
        /// <param name="linesPerCore">每核行数。</param>
        void Reset(UInt32 coreCount, UInt32 linesPerCore)
        {
            const SizeType cores = coreCount < 1u ? 1u : static_cast<SizeType>(coreCount);
            const SizeType lines =
                linesPerCore < 1u ? 1u : static_cast<SizeType>(linesPerCore);
            caches_.assign(cores, std::vector<Line>(lines));
            statistics_ = MesiStatistics{};
        }

        /// <summary>核 <paramref name="core"/> 读取一个地址。</summary>
        /// <param name="core">核编号（越界按模运算折回，与缓存数组的槽位处理一致）。</param>
        /// <param name="address">地址（即缓存行标识）。</param>
        void Read(UInt32 core, UInt64 address)
        {
            Line& line = FindLine(core, address);
            if (line.State != MesiState::Invalid && line.Tag == TagOf(address))
            {
                // S/E/M 读命中：状态不变、无总线事务
                ++statistics_.ReadHits;
                return;
            }
            // 读缺失：驱逐旧行（M 要写回），再发 BusRd
            EvictIfNeeded(core, address);
            ++statistics_.ReadMisses;
            ++statistics_.BusReads;
            SnoopBusRead(address);
            // 侦听后是否还有人持有（含被降级的原 M/E 持有者）
            line.Tag = TagOf(address);
            line.State = OthersHold(core, address) ? MesiState::Shared
                                                   : MesiState::Exclusive;
        }

        /// <summary>核 <paramref name="core"/> 写一个地址。</summary>
        /// <param name="core">核编号。</param>
        /// <param name="address">地址。</param>
        void Write(UInt32 core, UInt64 address)
        {
            Line& line = FindLine(core, address);
            if (line.State != MesiState::Invalid && line.Tag == TagOf(address))
            {
                switch (line.State)
                {
                case MesiState::Modified:
                    // 写命中：无总线事务
                    ++statistics_.WriteHits;
                    return;
                case MesiState::Exclusive:
                    // 静默升级：独占且干净 → 直接改，不发总线
                    ++statistics_.WriteHits;
                    line.State = MesiState::Modified;
                    return;
                case MesiState::Shared:
                    // 升级写：先使其他 S 副本失效，再 BusUpgr
                    ++statistics_.WriteHits;
                    InvalidateOthers(core, address, false);
                    ++statistics_.BusUpgrades;
                    line.State = MesiState::Modified;
                    return;
                case MesiState::Invalid:
                default:
                    break;
                }
            }
            // 写缺失：驱逐旧行，再发 BusRdX（使所有远端副本失效）
            EvictIfNeeded(core, address);
            ++statistics_.WriteMisses;
            ++statistics_.BusReadExclusive;
            InvalidateOthers(core, address, true);
            line.Tag = TagOf(address);
            line.State = MesiState::Modified;
        }

        /// <summary>查询某核某地址的行状态（不产生访存副作用）。</summary>
        /// <param name="core">核编号。</param>
        /// <param name="address">地址。</param>
        /// <returns>当前 MESI 状态。</returns>
        [[nodiscard]] MesiState LineState(UInt32 core, UInt64 address) const
        {
            const Line& line = FindLineConst(core, address);
            if (line.Tag != TagOf(address))
            {
                return MesiState::Invalid;
            }
            return line.State;
        }

        /// <summary>核数。</summary>
        [[nodiscard]] SizeType CoreCount() const noexcept
        {
            return caches_.size();
        }

        /// <summary>每核行数。</summary>
        [[nodiscard]] SizeType LinesPerCore() const noexcept
        {
            return caches_.empty() ? 0 : caches_[0].size();
        }

        /// <summary>统计快照。</summary>
        [[nodiscard]] const MesiStatistics& Statistics() const noexcept
        {
            return statistics_;
        }

    private:
        /// <summary>单条缓存行：标签 + 状态。</summary>
        struct Line final
        {
            /// <summary>标签（地址 / 行数）。</summary>
            UInt64 Tag = 0;
            /// <summary>MESI 状态。</summary>
            MesiState State = MesiState::Invalid;
        };

        /// <summary>地址 → tag。</summary>
        [[nodiscard]] UInt64 TagOf(UInt64 address) const noexcept
        {
            const SizeType lines = LinesPerCore();
            return lines == 0 ? address : address / static_cast<UInt64>(lines);
        }

        /// <summary>取某核某地址对应的行（可能处于任意状态）。</summary>
        [[nodiscard]] Line& FindLine(UInt32 core, UInt64 address) noexcept
        {
            const SizeType coreIndex =
                caches_.empty() ? 0
                                : static_cast<SizeType>(core) % caches_.size();
            const SizeType lines = LinesPerCore();
            const SizeType slot =
                lines == 0 ? 0 : static_cast<SizeType>(address % lines);
            return caches_[coreIndex][slot];
        }

        /// <summary>const 版本。</summary>
        [[nodiscard]] const Line& FindLineConst(UInt32 core, UInt64 address) const noexcept
        {
            const SizeType coreIndex =
                caches_.empty() ? 0
                                : static_cast<SizeType>(core) % caches_.size();
            const SizeType lines = LinesPerCore();
            const SizeType slot =
                lines == 0 ? 0 : static_cast<SizeType>(address % lines);
            return caches_[coreIndex][slot];
        }

        /// <summary>驱逐某核该地址槽上的旧行（M 状态先写回，其余静默丢弃）。</summary>
        /// <param name="core">核编号。</param>
        /// <param name="address">即将装入的地址（决定槽位）。</param>
        void EvictIfNeeded(UInt32 core, UInt64 address)
        {
            Line& line = FindLine(core, address);
            if (line.State == MesiState::Invalid)
            {
                return;
            }
            if (line.State == MesiState::Modified)
            {
                // 脏数据必须先写回内存才能让位
                ++statistics_.Writebacks;
            }
            line.State = MesiState::Invalid;
            ++statistics_.Evictions;
        }

        /// <summary>BusRd 侦听：其他核按 M→S（写回）/E→S/S→S 响应。</summary>
        void SnoopBusRead(UInt64 address)
        {
            const UInt64 tag = TagOf(address);
            for (auto& cache : caches_)
            {
                Line& line = cache[static_cast<SizeType>(address % cache.size())];
                if (line.State == MesiState::Invalid || line.Tag != tag)
                {
                    continue;
                }
                if (line.State == MesiState::Modified)
                {
                    // M 持有者写回并降级为 S，数据经总线交给请求方
                    ++statistics_.Writebacks;
                    ++statistics_.SharedTransfers;
                    line.State = MesiState::Shared;
                }
                else if (line.State == MesiState::Exclusive)
                {
                    // E 持有者静默降级为 S（干净数据，无需写回）
                    ++statistics_.SharedTransfers;
                    line.State = MesiState::Shared;
                }
                // S 保持不变
            }
        }

        /// <summary>使其他核的副本失效（BusRdX / BusUpgr 侦听）。</summary>
        /// <param name="except">发起核（不侦听自己）。</param>
        /// <param name="address">地址。</param>
        /// <param name="writebackModified">true 时 M 副本先写回（BusRdX）。</param>
        void InvalidateOthers(UInt32 except, UInt64 address, bool writebackModified)
        {
            const UInt64 tag = TagOf(address);
            const SizeType coreIndex =
                caches_.empty() ? 0 : static_cast<SizeType>(except) % caches_.size();
            for (SizeType i = 0; i < caches_.size(); ++i)
            {
                if (i == coreIndex)
                {
                    continue;
                }
                Line& line = caches_[i][static_cast<SizeType>(address % caches_[i].size())];
                if (line.State == MesiState::Invalid || line.Tag != tag)
                {
                    continue;
                }
                if (line.State == MesiState::Modified && writebackModified)
                {
                    ++statistics_.Writebacks;
                }
                line.State = MesiState::Invalid;
                ++statistics_.Invalidations;
            }
        }

        /// <summary>除发起核外是否还有其他核持有该地址（任意非 I 状态）。</summary>
        [[nodiscard]] bool OthersHold(UInt32 except, UInt64 address) const
        {
            const UInt64 tag = TagOf(address);
            const SizeType coreIndex =
                caches_.empty() ? 0 : static_cast<SizeType>(except) % caches_.size();
            const SizeType caches_Size = caches_.size();
            for (SizeType i = 0; i < caches_Size; ++i)
            {
                if (i == coreIndex)
                {
                    continue;
                }
                const Line& line = caches_[i][static_cast<SizeType>(address % caches_[i].size())];
                if (line.State != MesiState::Invalid && line.Tag == tag)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>每核一个直接映射缓存。</summary>
        std::vector<std::vector<Line>> caches_;
        /// <summary>协议统计。</summary>
        MesiStatistics statistics_;
    };
}  // namespace ASL::Hardware
