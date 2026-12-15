#pragma once

// ============================================================================
//  ASL/Diagnostics/HeapSnapshot.h
//  进程内存快照与趋势判定（配合 Diagnostics::Process 使用）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  * HeapSnapshot：某一时刻的工作集 / 私有字节 / 峰值工作集 / 时间戳，
//    以及人读格式化（B / KiB / MiB / GiB）、相对差值、单行摘要；
//  * MemoryTrend：环形保留最近 N 个样本，给出相邻私有字节增量的中位数，
//    并据此做"疑似泄漏"的粗判（连续 3 个样本单调增长且总增幅超阈值）。
//
//  平台实现
//  --------------------------------------------------------------------------
//  本文件**不直接包含任何 Windows SDK 头**：所有平台查询都转交给
//  Process::GetCurrentProcess()，由 Process.h 负责 <windows.h> / <psapi.h>
//  的引入与宏卫生（WindowsAnsiMapping.h）。这样单头包含 HeapSnapshot.h
//  不会把 SDK 宏泄漏进用户的 TU。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Process.h"

#include <algorithm>
#include <chrono>

namespace ASL::Diagnostics
{
    namespace Implementation
    {
        /// <summary>
        /// 快照时间戳的时间原点。
        ///
        /// steady_clock 没有规定的纪元，直接取 time_since_epoch 在不同平台上
        /// 含义不同（可能是开机时刻，也可能是任意值）。这里以一个进程内
        /// 首次调用时的静态时刻为原点，于是 TimestampMs 的含义是
        /// "自本进程第一次采集快照以来的毫秒数"——单调、可比较、足以算差值。
        /// 静态局部变量在 C++11 起由实现保证线程安全的一次性初始化，
        /// 且内联函数中的静态局部变量在所有 TU 间共享同一实例。
        /// </summary>
        /// <returns>时间原点。</returns>
        inline std::chrono::steady_clock::time_point HeapSnapshotClockOrigin() noexcept
        {
            static const std::chrono::steady_clock::time_point origin =
                std::chrono::steady_clock::now();
            return origin;
        }
    }  // namespace Implementation

    // ========================================================================
    //  HeapSnapshot
    // ========================================================================
    /// <summary>单个时刻的进程内存快照（值语义，可自由拷贝）。</summary>
    struct HeapSnapshot final
    {
        /// <summary>工作集（物理驻留字节）。</summary>
        Int64 WorkingSetBytes = 0;
        /// <summary>私有提交字节（Windows: PrivateUsage；POSIX: 常驻字节）。</summary>
        Int64 PrivateBytes = 0;
        /// <summary>峰值工作集字节。</summary>
        Int64 PeakWorkingSetBytes = 0;
        /// <summary>采集时刻（steady_clock，自本进程首次采集起的毫秒数）。</summary>
        Int64 TimestampMs = 0;

        /// <summary>采集当前进程快照。</summary>
        /// <returns>快照；平台不支持时对应字段为 0。</returns>
        /// <remarks>
        /// 三个内存字段来自 Process::GetCurrentProcess()，任何一项为负数
        /// （表示"该平台无法提供此项"）都归 0，避免把哨兵值当成真实占用。
        /// POSIX 下 Process::PeakWorkingSet64() 直接回退为 WorkingSet64()，
        /// 所以峰值在工作集之上不会出现"峰值低于当前值"的异常。
        /// </remarks>
        [[nodiscard]] static HeapSnapshot Capture();

        /// <summary>人读格式：B / KiB / MiB / GiB，1024 进制，保留 1 位小数。</summary>
        /// <param name="bytes">字节数，可为负。</param>
        /// <returns>例如 <c>0 B</c> / <c>1.5 KiB</c> / <c>1.0 MiB</c> / <c>-2.0 KiB</c>。</returns>
        /// <remarks>
        /// 小于 1024 的绝对值按整数字节输出且不带小数；其余单位固定带 1 位小数。
        /// 全程整数运算（先放大 10 倍再四舍五入），既不经过浮点，也不依赖
        /// <c>std::to_string(double)</c> 的 6 位小数与当前 locale。
        /// </remarks>
        [[nodiscard]] static String FormatBytes(Int64 bytes);

        /// <summary>相对更早快照的差值（本 - earlier），时间戳同样作差。</summary>
        /// <param name="earlier">更早的快照。</param>
        /// <returns>逐字段相减的结果；字段可能为负（表示回退）。</returns>
        [[nodiscard]] HeapSnapshot Delta(const HeapSnapshot& earlier) const;

        /// <summary>单行摘要。</summary>
        /// <returns>形如 <c>ws=12.3 MiB private=8.1 MiB peak=14.0 MiB</c> 的文本。</returns>
        [[nodiscard]] String ToText() const;
    };

    // ========================================================================
    //  MemoryTrend
    // ========================================================================
    /// <summary>环形保存最近若干个快照，并据此给出内存增长趋势。</summary>
    class MemoryTrend final
    {
    public:
        /// <summary>构造并指定保留的样本数上限。</summary>
        /// <param name="capacity">保留的最近样本个数；&lt;= 0 钳到 1。</param>
        explicit MemoryTrend(SizeType capacity = 32)
            : capacity_((capacity < 1) ? 1 : capacity)
        {}

        /// <summary>追加一个样本；超出容量时移除最旧的样本。</summary>
        /// <param name="snapshot">样本。</param>
        void Sample(const HeapSnapshot& snapshot)
        {
            if (samples_.Count() >= capacity_)
            {
                samples_.RemoveAt(0);
            }
            samples_.Add(snapshot);
        }

        /// <summary>现场采集一次并追加为样本（等价 <c>Sample(HeapSnapshot::Capture())</c>）。</summary>
        void SampleNow()
        {
            Sample(HeapSnapshot::Capture());
        }

        /// <summary>当前保存的样本个数。</summary>
        /// <returns>样本个数，0 表示尚未采集。</returns>
        [[nodiscard]] SizeType SampleCount() const noexcept
        {
            return samples_.Count();
        }

        /// <summary>最新样本。</summary>
        /// <returns>
        /// 最近一次追加的样本；无样本时返回函数内静态全 0 快照的引用
        /// （静态局部变量的初始化是线程安全的，引用长期有效）。
        /// </returns>
        [[nodiscard]] const HeapSnapshot& Latest() const
        {
            if (samples_.Count() == 0)
            {
                static const HeapSnapshot empty{};
                return empty;
            }
            return samples_[samples_.Count() - 1];
        }

        /// <summary>相邻样本私有字节增量（后 - 前）的中位数。</summary>
        /// <returns>中位数；正数表示整体在增长。样本少于 2 个时返回 0。</returns>
        /// <remarks>
        /// 中位数比平均值更耐受偶发的峰值样本：一次 GC 或一次大分配不会
        /// 单独把结论带偏。增量个数为偶数时取中间两个的算术平均（整数截断）。
        /// </remarks>
        [[nodiscard]] Int64 MedianGrowthBytes() const
        {
            const SizeType count = samples_.Count();
            if (count < 2)
            {
                return 0;
            }

            Collections::List<Int64> growth;
            growth.Reserve(count - 1);
            for (SizeType i = 1; i < count; ++i)
            {
                growth.Add(samples_[i].PrivateBytes - samples_[i - 1].PrivateBytes);
            }

            Int64* values = growth.Data();
            const SizeType size = growth.Count();
            std::sort(values, values + size);

            const SizeType middle = size / 2;
            if ((size % 2) != 0)
            {
                return values[middle];
            }
            return (values[middle - 1] + values[middle]) / 2;
        }

        /// <summary>判定是否疑似内存泄漏。</summary>
        /// <param name="minGrowthBytes">最近 3 个样本私有字节总增幅的下限（默认 1 MiB）。</param>
        /// <returns>满足条件返回 true。</returns>
        /// <remarks>
        /// 条件：样本数 &gt;= 3，最近 3 个样本的私有字节严格单调递增，
        /// 且首尾总增幅 &gt;= minGrowthBytes。只是一条经验规则：能过滤掉
        /// "稳定"和"抖动"两类正常进程，但不能替代真正的分配器追踪。
        /// </remarks>
        [[nodiscard]] bool IsLikelyLeaking(Int64 minGrowthBytes = 1024 * 1024) const
        {
            const SizeType count = samples_.Count();
            if (count < 3)
            {
                return false;
            }

            const HeapSnapshot& first = samples_[count - 3];
            const HeapSnapshot& second = samples_[count - 2];
            const HeapSnapshot& third = samples_[count - 1];
            if (!(first.PrivateBytes < second.PrivateBytes &&
                  second.PrivateBytes < third.PrivateBytes))
            {
                return false;
            }
            return (third.PrivateBytes - first.PrivateBytes) >= minGrowthBytes;
        }

        /// <summary>清空全部样本。</summary>
        void Clear() noexcept
        {
            samples_.Clear();
        }

    private:
        /// <summary>样本容量（&gt;= 1）。</summary>
        SizeType capacity_;
        /// <summary>样本序列，按时间先后排列。</summary>
        Collections::List<HeapSnapshot> samples_;
    };

    // ========================================================================
    //  HeapSnapshot 实现
    // ========================================================================
    /// <summary>采集当前进程快照。</summary>
    /// <returns>快照；平台不支持时对应字段为 0。</returns>
    inline HeapSnapshot HeapSnapshot::Capture()
    {
        const Process process = Process::GetCurrentProcess();

        // 负数是"此平台不提供"的哨兵，统一归 0。
        const Int64 workingSet = process.WorkingSet64();
        const Int64 privateBytes = process.PrivateMemorySize64();
        const Int64 peakWorkingSet = process.PeakWorkingSet64();

        const auto elapsed = std::chrono::steady_clock::now() - Implementation::HeapSnapshotClockOrigin();

        HeapSnapshot snapshot;
        snapshot.WorkingSetBytes = (workingSet < 0) ? 0 : workingSet;
        snapshot.PrivateBytes = (privateBytes < 0) ? 0 : privateBytes;
        snapshot.PeakWorkingSetBytes = (peakWorkingSet < 0) ? 0 : peakWorkingSet;
        snapshot.TimestampMs =
            std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
        return snapshot;
    }

    /// <summary>人读格式：B / KiB / MiB / GiB，1024 进制，保留 1 位小数。</summary>
    /// <param name="bytes">字节数，可为负。</param>
    /// <returns>格式化文本。</returns>
    inline String HeapSnapshot::FormatBytes(Int64 bytes)
    {
        // 先取无符号幅值：不这样做的话，Int64 最小值取反会溢出。
        const bool negative = bytes < 0;
        const UInt64 magnitude = negative ? (0ULL - static_cast<UInt64>(bytes))
                                          : static_cast<UInt64>(bytes);

        StringBuilder builder;
        if (negative)
        {
            builder.Append('-');
        }

        // 不足 1 KiB：整数字节，不带小数位。
        if (magnitude < 1024)
        {
            builder.Append(magnitude);
            builder.Append(" B");
            return builder.ToStringMove();
        }

        // 单位表：下标 0 的 "B" 只用于上面的整数分支，这里从 KiB 起算。
        static constexpr const char* unitNames[] = {"B", "KiB", "MiB", "GiB"};
        constexpr SizeType unitCount = sizeof(unitNames) / sizeof(unitNames[0]);

        /// 把 magnitude 换算成"以 divisor 为单位、放大十倍并四舍五入"的整数。
        auto tenthsOf = [](UInt64 value, UInt64 divisor) -> UInt64
        {
            const UInt64 whole = value / divisor;
            const UInt64 remainder = value % divisor;
            // remainder * 10 < divisor * 10，divisor 最大 1024^3，不会溢出 64 位。
            return whole * 10 + (remainder * 10 + divisor / 2) / divisor;
        };

        UInt64 divisor = 1024;
        SizeType unitIndex = 1;
        while ((unitIndex + 1) < unitCount && (magnitude / divisor) >= 1024)
        {
            divisor *= 1024;
            ++unitIndex;
        }

        UInt64 tenths = tenthsOf(magnitude, divisor);
        // 四舍五入可能把 1023.96 KiB 推成 1024.0 KiB：进位到下一个单位。
        if (tenths >= 10240 && (unitIndex + 1) < unitCount)
        {
            divisor *= 1024;
            ++unitIndex;
            tenths = tenthsOf(magnitude, divisor);
        }

        builder.Append(tenths / 10);
        builder.Append('.');
        builder.Append(tenths % 10);
        builder.Append(' ');
        builder.Append(unitNames[unitIndex]);
        return builder.ToStringMove();
    }

    /// <summary>相对更早快照的差值（本 - earlier）。</summary>
    /// <param name="earlier">更早的快照。</param>
    /// <returns>逐字段相减的结果。</returns>
    inline HeapSnapshot HeapSnapshot::Delta(const HeapSnapshot& earlier) const
    {
        HeapSnapshot delta;
        delta.WorkingSetBytes = WorkingSetBytes - earlier.WorkingSetBytes;
        delta.PrivateBytes = PrivateBytes - earlier.PrivateBytes;
        delta.PeakWorkingSetBytes = PeakWorkingSetBytes - earlier.PeakWorkingSetBytes;
        delta.TimestampMs = TimestampMs - earlier.TimestampMs;
        return delta;
    }

    /// <summary>单行摘要。</summary>
    /// <returns>形如 <c>ws=12.3 MiB private=8.1 MiB peak=14.0 MiB</c> 的文本。</returns>
    inline String HeapSnapshot::ToText() const
    {
        StringBuilder builder;
        builder.Append("ws=");
        builder.Append(FormatBytes(WorkingSetBytes));
        builder.Append(" private=");
        builder.Append(FormatBytes(PrivateBytes));
        builder.Append(" peak=");
        builder.Append(FormatBytes(PeakWorkingSetBytes));
        return builder.ToStringMove();
    }
}  // namespace ASL::Diagnostics
