#pragma once

// ============================================================================
//  ASL/Graphics/Compute/ComputeProfiling.h
//  计算性能模型与分析：RooflineModel / MemoryCoalescingModel / FenceTracker / TimestampProfiler / UploadRing / BarrierPlanner / ComputeAbstractions
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  七种类型都回答「计算性能如何」：roofline 瓶颈、内存合并度、栅栏追踪、时间戳分析、上传环形缓冲、屏障规划、后端抽象。
//  共享「配置 + 统计」模式。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../../Core/Types.h"
#include "ParameterLayout.h"

#include <array>

namespace ASL::Graphics::Compute
{
    // ========================================================================
    //  //  ASL/Graphics/Compute/RooflineModel.h
    //  //  Roofline 性能模型：算术强度、瓶颈判定、时间下界、达成率
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  优化内核前先要知道"卡在算力还是带宽"。Roofline 给出的判据很直接：
    //  //  以 FLOP/Byte 为算术强度，算力上限与带宽上限各自换算成时间，取较大者为
    //  //  理论下界；谁大就是瓶颈。本模块用整数运算实现这套换算，避免浮点在边界上
    //  //  的抖动，也便于与 oracle 逐值对拍。
    //  //
    //  //  单位约定
    //  //  * 峰值算力：GFLOP/s；带宽：GB/s；时间：微秒；
    //  //  * 耗时 = 数量 / (速率 * 1000)（因为 GB/s = 1e9/秒，微秒 = 1e-6 秒）；
    //  //  * 算术强度以 ×1000 的整数表示（例如 250 表示 0.25 FLOP/Byte）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  速率为 0 时对应耗时记 0（表示"该侧不构成限制"由调用方判断）；
    //  //  两侧耗时相等判为 Balanced；实测时间 0 时达成率为 0。
    // ========================================================================


    /// <summary>瓶颈类型。</summary>
    enum class Bottleneck : UInt8
    {
        /// <summary>算力与带宽同时受限（拐点）。</summary>
        Balanced = 0,
        /// <summary>算力受限。</summary>
        Compute = 1,
        /// <summary>带宽受限。</summary>
        Memory = 2
    };

    /// <summary>Roofline 分析结果（全整数，单位为微秒）。</summary>
    struct RooflineResult final
    {
        /// <summary>按峰值算力换算的耗时（微秒）。</summary>
        UInt64 ComputeMicroseconds = 0;
        /// <summary>按峰值带宽换算的耗时（微秒）。</summary>
        UInt64 MemoryMicroseconds = 0;
        /// <summary>理论下界（两者较大值，微秒）。</summary>
        UInt64 MinimumMicroseconds = 0;
        /// <summary>瓶颈判定。</summary>
        Bottleneck Bound = Bottleneck::Balanced;
        /// <summary>算术强度 ×1000（FLOP/Byte）。</summary>
        UInt64 ArithmeticIntensityMilli = 0;
    };

    /// <summary>分析一次内核的理论下界与瓶颈。</summary>
    [[nodiscard]] constexpr RooflineResult AnalyzeRoofline(UInt64 flops, UInt64 bytes,
                                                            UInt32 peakGflops,
                                                            UInt32 bandwidthGBps) noexcept
    {
        RooflineResult result;
        result.ComputeMicroseconds = (peakGflops == 0)
            ? 0 : (flops / (static_cast<UInt64>(peakGflops) * 1000));
        result.MemoryMicroseconds = (bandwidthGBps == 0)
            ? 0 : (bytes / (static_cast<UInt64>(bandwidthGBps) * 1000));
        if (result.ComputeMicroseconds == result.MemoryMicroseconds)
        {
            result.Bound = Bottleneck::Balanced;
            result.MinimumMicroseconds = result.ComputeMicroseconds;
        }
        else if (result.ComputeMicroseconds > result.MemoryMicroseconds)
        {
            result.Bound = Bottleneck::Compute;
            result.MinimumMicroseconds = result.ComputeMicroseconds;
        }
        else
        {
            result.Bound = Bottleneck::Memory;
            result.MinimumMicroseconds = result.MemoryMicroseconds;
        }
        result.ArithmeticIntensityMilli = (bytes == 0) ? 0 : (flops * 1000 / bytes);
        return result;
    }

    /// <summary>达成率（基点）：理论下界 / 实测耗时。</summary>
    [[nodiscard]] constexpr UInt32 SpeedOfLightBasisPoints(UInt64 minimumMicroseconds,
                                                            UInt64 measuredMicroseconds) noexcept
    {
        if (measuredMicroseconds == 0) { return 0; }
        return static_cast<UInt32>(minimumMicroseconds * 10000 / measuredMicroseconds);
    }

    /// <summary>拐点算术强度 ×1000：超过它才可能转为算力受限。</summary>
    [[nodiscard]] constexpr UInt64 RidgePointMilli(UInt32 peakGflops,
                                                    UInt32 bandwidthGBps) noexcept
    {
        if (bandwidthGBps == 0) { return 0; }
        // GFLOP/s / (GB/s) = FLOP/Byte
        return static_cast<UInt64>(peakGflops) * 1000 / bandwidthGBps;
    }

    // ========================================================================
    //  //  ASL/Graphics/Compute/MemoryCoalescingModel.h
    //  //  访存合并模型：缓存行事务、带宽效率、共享内存 bank 冲突
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  同样的算术量，"每个 lane 连续读 4 字节"与"每个 lane 隔 128 字节读一次"在
    //  //  GPU 上能差几十倍。写内核前用整数模型估一下事务数与 bank 冲突，比事后拿
    //  //  profiler 猜要便宜得多。本模块把常见规则固化：
    //  //  * 全局访存：事务数 = 被 lane 触碰的不同缓存行数；
    //  //  * 效率 = 请求字节 / (事务数 * 缓存行)，基点表示；
    //  //  * 共享内存：32 个 bank，按地址/4 对 32 取模；冲突数 = 32 - 不同 bank 数。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  lane 数固定 32；元素尺寸或缓存行为 0 时按 4 / 128 处理；
    //  //  输入地址数组由调用方提供，本模块不分配、不拷贝。
    // ========================================================================


    /// <summary>一次访存合并分析的结果。</summary>
    struct CoalescingResult final
    {
        /// <summary>缓存行事务数。</summary>
        UInt32 Transactions = 0;
        /// <summary>带宽效率（基点，10000 = 100%）。</summary>
        UInt32 EfficiencyBasisPoints = 0;
        /// <summary>共享内存 bank 冲突数。</summary>
        UInt32 BankConflicts = 0;
        /// <summary>请求字节数。</summary>
        UInt64 RequestedBytes = 0;
        /// <summary>不同缓存行数。</summary>
        UInt32 DistinctLines = 0;
    };

    /// <summary>访存合并模型。</summary>
    class MemoryCoalescingModel final
    {
    public:
        /// <summary>固定 warp 宽度。</summary>
        static constexpr UInt32 LaneCount = 32;
        /// <summary>共享内存 bank 数。</summary>
        static constexpr UInt32 BankCount = 32;
        /// <summary>默认缓存行字节数。</summary>
        static constexpr UInt32 DefaultCacheLine = 128;

        /// <summary>构造 <c>MemoryCoalescingModel</c>：按参数初始化实例。</summary>
        MemoryCoalescingModel() = delete;

        /// <summary>分析 32 个 lane 的访问地址。</summary>
        [[nodiscard]] static constexpr CoalescingResult Analyze(
            const UInt32* addresses, UInt32 elementBytes = 4,
            UInt32 cacheLineBytes = DefaultCacheLine) noexcept
        {
            CoalescingResult result;
            if (addresses == nullptr) { return result; }
            const UInt32 element = (elementBytes == 0) ? 4 : elementBytes;
            const UInt32 line = (cacheLineBytes == 0) ? DefaultCacheLine : cacheLineBytes;

            UInt64 lines[BankCount]{};
            UInt32 lineCount = 0;
            UInt32 banks[BankCount]{};
            UInt32 bankCount = 0;
            for (UInt32 lane = 0; lane < LaneCount; ++lane)
            {
                const UInt64 byteAddress = static_cast<UInt64>(addresses[lane]) * element;
                const UInt64 cacheLine = byteAddress / line;
                bool found = false;
                for (UInt32 i = 0; i < lineCount; ++i)
                {
                    if (lines[i] == cacheLine) { found = true; break; }
                }
                if (!found && lineCount < BankCount) { lines[lineCount++] = cacheLine; }

                const UInt32 bank = static_cast<UInt32>(byteAddress / 4) % BankCount;
                found = false;
                for (UInt32 i = 0; i < bankCount; ++i)
                {
                    if (banks[i] == bank) { found = true; break; }
                }
                if (!found && bankCount < BankCount) { banks[bankCount++] = bank; }
            }
            result.Transactions = lineCount;
            result.DistinctLines = lineCount;
            result.RequestedBytes = static_cast<UInt64>(LaneCount) * element;
            if (lineCount != 0)
            {
                const UInt64 denominator = static_cast<UInt64>(lineCount) * line;
                UInt64 efficiency = (result.RequestedBytes * 10000) / denominator;
                if (efficiency > 10000) { efficiency = 10000; }
                result.EfficiencyBasisPoints = static_cast<UInt32>(efficiency);
            }
            result.BankConflicts = BankCount - bankCount;
            return result;
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/FenceTracker.h
    //  //  GPU 栅栏跟踪：提交/完成推进、就绪判定、滞后与停滞
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  一帧里会有多个队列提交，CPU 要知道"上一次用的缓冲 GPU 用完了没"。手写时
    //  //  常见问题是把 CPU 侧计时当成 GPU 完成、或者忘了提交值必须单调，导致判断
    //  //  永远为假。本模块只跟踪整数栅栏值：Submit 单调递增，Complete 推进已完成，
    //  //  由此得到待处理数、滞后值与是否超过阈值（可用于节流）。
    //  //
    //  //  规则
    //  //  * Submit(value) 只接受比上次提交更大的值（重复/回退直接忽略）；
    //  //  * Complete(value) 把已完成值推进到 max(当前, value)；
    //  //  * Ready(value) = value <= 已完成值；
    //  //  * Lag = 最后提交 - 已完成；IsStalled(threshold) = Lag > threshold。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  无提交时最后提交值与滞后都为 0；最多跟踪 32 个待处理提交，超出时忽略新提交。
    // ========================================================================


    /// <summary>栅栏跟踪器（纯整数，无 GPU 调用）。</summary>
    class FenceTracker final
    {
    public:
        /// <summary>最多跟踪的待处理提交。</summary>
        static constexpr SizeType MaximumPending = 32;

    private:
        /// <summary>提交值列表（单调递增）。</summary>
        UInt64 submitted_[MaximumPending]{};
        /// <summary>提交数。</summary>
        SizeType submittedCount_ = 0;
        /// <summary>GPU 已完成值。</summary>
        UInt64 completed_ = 0;

    public:
        /// <summary>构造 <c>FenceTracker</c>：按参数初始化实例。</summary>
        FenceTracker() = default;

        /// <summary>提交一个栅栏值；非单调或表满时忽略。</summary>
        void Submit(UInt64 value) noexcept
        {
            if (submittedCount_ == 0 || value > submitted_[submittedCount_ - 1])
            {
                if (submittedCount_ < MaximumPending)
                {
                    submitted_[submittedCount_++] = value;
                }
            }
        }

        /// <summary>推进 GPU 已完成值。</summary>
        void Complete(UInt64 value) noexcept
        {
            if (value > completed_) { completed_ = value; }
        }

        /// <summary>该值是否已被 GPU 完成。</summary>
        [[nodiscard]] bool IsReady(UInt64 value) const noexcept
        {
            return value <= completed_;
        }

        /// <summary>仍待 GPU 完成的提交数。</summary>
        [[nodiscard]] SizeType PendingCount() const noexcept
        {
            SizeType count = 0;
            for (SizeType i = 0; i < submittedCount_; ++i)
            {
                if (submitted_[i] > completed_) { ++count; }
            }
            return count;
        }

        /// <summary>最后提交值（无提交返回 0）。</summary>
        [[nodiscard]] UInt64 LastSubmitted() const noexcept
        {
            return (submittedCount_ == 0) ? 0 : submitted_[submittedCount_ - 1];
        }

        /// <summary>GPU 已完成值。</summary>
        [[nodiscard]] UInt64 LastCompleted() const noexcept { return completed_; }

        /// <summary>提交与完成之间的滞后值。</summary>
        [[nodiscard]] UInt64 Lag() const noexcept
        {
            const UInt64 last = LastSubmitted();
            return (last > completed_) ? (last - completed_) : 0;
        }

        /// <summary>滞后是否超过阈值（用于 CPU 侧节流）。</summary>
        [[nodiscard]] bool IsStalled(UInt64 threshold) const noexcept
        {
            return Lag() > threshold;
        }

        /// <summary>清空提交历史（不改动已完成值）。</summary>
        void ClearPending() noexcept { submittedCount_ = 0; }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/TimestampProfiler.h
    //  //  GPU 时间戳分析：环形样本、最值/中位数/均值、回绕计数
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  GPU 时间戳查询返回的是纳秒差值，直接看单次值会被抖动误导。常规做法是留
    //  //  一个短环形窗口，统计中位数与均值来判断优化是否有效。本模块用固定容量
    //  //  （8 个样本）的栈上数组做这件事：零堆分配、纯整数、可在任意线程调用。
    //  //
    //  //  规则
    //  //  * Begin(timestamp) / End(timestamp) 配对，End < Begin 时样本记 0；
    //  //  * 环形窗口满时丢弃最老样本，并累加回绕次数；
    //  //  * 统计值以微秒（整数除法）给出；中位数取排序后的 samples[count/2]，
    //  //    偶数样本时取偏大的那个中值。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  没有样本时所有统计值为 0；重复 Begin 会覆盖上一次起点（不记样本）。
    // ========================================================================


    /// <summary>GPU 时间戳环形分析器。</summary>
    class TimestampProfiler final
    {
    public:
        /// <summary>窗口容量。</summary>
        static constexpr SizeType Capacity = 8;

    private:
        /// <summary>纳秒样本（毫秒换算前）。</summary>
        UInt64 samples_[Capacity]{};
        /// <summary>实际样本数。</summary>
        SizeType count_ = 0;
        /// <summary>写入位置。</summary>
        SizeType cursor_ = 0;
        /// <summary>Begin 记录的时间戳。</summary>
        UInt64 begin_ = 0;
        /// <summary>Begin 是否处于活动状态。</summary>
        bool active_ = false;
        /// <summary>覆盖的样本数。</summary>
        UInt32 wrapCount_ = 0;

    public:
        /// <summary>构造 <c>TimestampProfiler</c>：按参数初始化实例。</summary>
        TimestampProfiler() = default;

        /// <summary>开始计时（纳秒时间戳）。</summary>
        void Begin(UInt64 timestamp) noexcept
        {
            begin_ = timestamp;
            active_ = true;
        }

        /// <summary>结束计时并纳入样本；未 Begin 时忽略。</summary>
        void End(UInt64 timestamp) noexcept
        {
            if (!active_) { return; }
            active_ = false;
            const UInt64 duration = (timestamp > begin_) ? (timestamp - begin_) : 0;
            if (count_ == Capacity)
            {
                ++wrapCount_;
            }
            else
            {
                ++count_;
            }
            samples_[cursor_] = duration;
            cursor_ = (cursor_ + 1) % Capacity;
        }

        /// <summary>当前样本数。</summary>
        [[nodiscard]] SizeType SampleCount() const noexcept { return count_; }

        /// <summary>样本总纳秒。</summary>
        [[nodiscard]] UInt64 TotalNanoseconds() const noexcept
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < count_; ++i) { total += samples_[i]; }
            return total;
        }

        /// <summary>最小样本（微秒）。</summary>
        [[nodiscard]] UInt64 MinMicroseconds() const noexcept
        {
            if (count_ == 0) { return 0; }
            UInt64 minimum = samples_[0];
            for (SizeType i = 1; i < count_; ++i)
            {
                if (samples_[i] < minimum) { minimum = samples_[i]; }
            }
            return minimum / 1000;
        }

        /// <summary>最大样本（微秒）。</summary>
        [[nodiscard]] UInt64 MaxMicroseconds() const noexcept
        {
            UInt64 maximum = 0;
            for (SizeType i = 0; i < count_; ++i)
            {
                if (samples_[i] > maximum) { maximum = samples_[i]; }
            }
            return maximum / 1000;
        }

        /// <summary>中位数（微秒，偶数时取偏大值）。</summary>
        [[nodiscard]] UInt64 MedianMicroseconds() const noexcept
        {
            if (count_ == 0) { return 0; }
            UInt64 sorted[Capacity]{};
            for (SizeType i = 0; i < count_; ++i) { sorted[i] = samples_[i]; }
            // 插入排序：容量只有 8，栈上完成，不分配
            for (SizeType i = 1; i < count_; ++i)
            {
                const UInt64 value = sorted[i];
                SizeType j = i;
                while (j > 0 && sorted[j - 1] > value)
                {
                    sorted[j] = sorted[j - 1];
                    --j;
                }
                sorted[j] = value;
            }
            return sorted[count_ / 2] / 1000;
        }

        /// <summary>平均值（微秒，整数除法）。</summary>
        [[nodiscard]] UInt64 AverageMicroseconds() const noexcept
        {
            if (count_ == 0) { return 0; }
            return (TotalNanoseconds() / count_) / 1000;
        }

        /// <summary>被覆盖的样本数。</summary>
        [[nodiscard]] UInt32 WrapCount() const noexcept { return wrapCount_; }

        /// <summary>清空统计。</summary>
        void Reset() noexcept
        {
            count_ = 0;
            cursor_ = 0;
            active_ = false;
            wrapCount_ = 0;
            for (SizeType i = 0; i < Capacity; ++i) { samples_[i] = 0; }
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/UploadRing.h
    //  //  逐帧上传环：对齐分配、帧回收、回绕与驻留统计
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  每帧要往 GPU 上传常量/顶点数据，最省事的做法是维护一块环状上传缓冲：
    //  //  本帧从游标往后写，等 GPU 用完（隔 retention 帧）再回收。手写时最容易犯的
    //  //  错是"回绕时还没过 fence 就覆盖"，以及每帧都重新申请导致显存暴涨。
    //  //  本模块把分配、回收、回绕收敛到一处，纯整数运算、无分配、无 API 调用。
    //  //
    //  //  规则
    //  //  * BeginFrame(frame) 回收满足 allocFrame + retention <= frame 的分配；
    //  //  * Allocate(size, alignment) 从对齐后的游标分配，容量不足则回绕（并强制回收
    //  //    全部残留——调用方必须保证这些分配已过 fence）；
    //  //  * 回绕后仍放不下（单次请求超过容量）返回 InvalidOffset。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  容量、尺寸为 0 时分配失败；对齐为 0 按 1 处理；活跃分配上限 32，
    //  //  超出时回绕前不报错（正常一帧内不会到这个数量）。
    // ========================================================================


    /// <summary>逐帧上传环。</summary>
    class UploadRing final
    {
    public:
        /// <summary>分配失败返回值。</summary>
        static constexpr UInt64 InvalidOffset = static_cast<UInt64>(-1);
        /// <summary>最多跟踪的活跃分配。</summary>
        static constexpr SizeType MaximumAllocations = 32;

    private:
        /// <summary>一次分配。</summary>
        struct Record final
        {
            /// <summary>起始偏移。</summary>
            UInt64 Offset = 0;
            /// <summary>字节数。</summary>
            UInt64 Size = 0;
            /// <summary>分配所在帧。</summary>
            UInt32 Frame = 0;
        };

        /// <summary>容量。</summary>
        UInt64 capacity_ = 0;
        /// <summary>回收延迟（帧）。</summary>
        UInt32 retention_ = 0;
        /// <summary>当前帧。</summary>
        UInt32 frame_ = 0;
        /// <summary>写游标。</summary>
        UInt64 cursor_ = 0;
        /// <summary>活跃分配。</summary>
        Record records_[MaximumAllocations]{};
        /// <summary>活跃分配数。</summary>
        SizeType recordCount_ = 0;
        /// <summary>累计回收字节。</summary>
        UInt64 retiredBytes_ = 0;
        /// <summary>回绕次数。</summary>
        UInt32 wrapCount_ = 0;

    public:
        /// <summary>构造容量为 capacity、回收延迟 retention 帧的上传环。</summary>
        constexpr UploadRing(UInt64 capacity, UInt32 retention) noexcept
            : capacity_(capacity)
            , retention_(retention)
        {
        }

        /// <summary>推进到 frame，回收到期分配。</summary>
        void BeginFrame(UInt32 frame) noexcept
        {
            frame_ = frame;
            SizeType write = 0;
            for (SizeType i = 0; i < recordCount_; ++i)
            {
                const Record& record = records_[i];
                const bool expired = (record.Frame + retention_ <= frame);
                if (expired)
                {
                    retiredBytes_ += record.Size;
                }
                else
                {
                    records_[write] = record;
                    ++write;
                }
            }
            recordCount_ = write;
        }

        /// <summary>对齐分配；失败返回 InvalidOffset。</summary>
        [[nodiscard]] UInt64 Allocate(UInt64 size, UInt64 alignment = 1) noexcept
        {
            if (capacity_ == 0 || size == 0 || recordCount_ >= MaximumAllocations)
            {
                return InvalidOffset;
            }
            UInt64 position = RoundUp(cursor_, (alignment == 0) ? 1 : alignment);
            if (position + size > capacity_)
            {
                // 回绕：强制回收全部残留（调用方保证已过 fence）
                for (SizeType i = 0; i < recordCount_; ++i)
                {
                    retiredBytes_ += records_[i].Size;
                }
                recordCount_ = 0;
                cursor_ = 0;
                ++wrapCount_;
                position = RoundUp(0, (alignment == 0) ? 1 : alignment);
            }
            if (position + size > capacity_) { return InvalidOffset; }
            records_[recordCount_] = Record{position, size, frame_};
            ++recordCount_;
            cursor_ = position + size;
            return position;
        }

        /// <summary>当前驻留字节。</summary>
        [[nodiscard]] UInt64 LiveBytes() const noexcept
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < recordCount_; ++i) { total += records_[i].Size; }
            return total;
        }

        /// <summary>累计回收字节。</summary>
        [[nodiscard]] UInt64 RetiredBytes() const noexcept { return retiredBytes_; }
        /// <summary>活跃分配数。</summary>
        [[nodiscard]] SizeType AllocationCount() const noexcept { return recordCount_; }
        /// <summary>回绕次数。</summary>
        [[nodiscard]] UInt32 WrapCount() const noexcept { return wrapCount_; }
        /// <summary>当前写游标。</summary>
        [[nodiscard]] UInt64 Cursor() const noexcept { return cursor_; }
        /// <summary>当前帧。</summary>
        [[nodiscard]] UInt32 Frame() const noexcept { return frame_; }
        /// <summary>容量。</summary>
        [[nodiscard]] UInt64 Capacity() const noexcept { return capacity_; }

        /// <summary>不分配，判断当前能否放下 size 字节。</summary>
        [[nodiscard]] bool CanAllocate(UInt64 size) const noexcept
        {
            return capacity_ != 0 && cursor_ + size <= capacity_;
        }

        /// <summary>清空统计与分配。</summary>
        void Reset() noexcept
        {
            frame_ = 0;
            cursor_ = 0;
            recordCount_ = 0;
            retiredBytes_ = 0;
            wrapCount_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/BarrierPlanner.h
    //  //  资源状态与屏障规划：最小状态迁移、冗余屏障计数、读写冒险检测
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  D3D12 的 ResourceBarrier、Vulkan 的 image/buffer barrier 都是一句话：
    //  //  "把资源从状态 A 迁到状态 B"。写多了是性能损耗（每次屏障都可能刷新缓存），
    //  //  写少了是数据竞争（读到旧内容或写冲突）。本模块维护每个资源的当前状态，
    //  //  回答三个问题：
    //  //  * 这个 pass 需要屏障吗（当前状态与所需状态是否相同）；
    //  //  * 这次提交是不是冗余（状态没变却提交了）；
    //  //  * 是否存在"只读→写入"却没屏障的冒险。
    //  //
    //  //  状态分类
    //  //  * 只读：Common / ShaderRead / CopySource；
    //  //  * 写入：UnorderedAccess / RenderTarget / DepthWrite / CopyDest；
    //  //  * 只读→写入必须有屏障，否则记为冒险（这是最容易漏的一类）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  资源下标 >= 8 时所有操作按"忽略"处理（不计数、不越界）；同一状态重复
    //  //  提交计为冗余而不是屏障。本模块只做规划，不产生真正的屏障指令。
    // ========================================================================


    /// <summary>资源状态（子集，覆盖常见用途）。</summary>
    enum class ResourceState : UInt8
    {
        /// <summary>通用/未定义。</summary>
        Common = 0,
        /// <summary>着色器只读（SRV）。</summary>
        ShaderRead = 1,
        /// <summary>无序访问（UAV）。</summary>
        UnorderedAccess = 2,
        /// <summary>渲染目标。</summary>
        RenderTarget = 3,
        /// <summary>深度写入。</summary>
        DepthWrite = 4,
        /// <summary>拷贝源。</summary>
        CopySource = 5,
        /// <summary>拷贝目标。</summary>
        CopyDest = 6
    };

    /// <summary>状态是否只读。</summary>
    [[nodiscard]] constexpr bool IsReadOnlyState(ResourceState state) noexcept
    {
        return state == ResourceState::Common
            || state == ResourceState::ShaderRead
            || state == ResourceState::CopySource;
    }

    /// <summary>屏障规划器。</summary>
    class BarrierPlanner final
    {
    public:
        /// <summary>最多跟踪的资源数。</summary>
        static constexpr UInt32 MaximumResources = 8;

    private:
        /// <summary>每资源当前状态。</summary>
        ResourceState states_[MaximumResources]{};
        /// <summary>已提交的屏障数。</summary>
        UInt32 barriers_ = 0;
        /// <summary>冗余提交数。</summary>
        UInt32 redundant_ = 0;
        /// <summary>冒险数（只读→写入未加屏障）。</summary>
        UInt32 hazards_ = 0;

    public:
        /// <summary>构造 <c>BarrierPlanner</c>：按参数初始化实例。</summary>
        BarrierPlanner() = default;

        /// <summary>直接设置状态（初始化用，不计屏障）。</summary>
        void SetState(UInt32 resource, ResourceState state) noexcept
        {
            if (resource >= MaximumResources) { return; }
            states_[resource] = state;
        }

        /// <summary>当前状态（越界返回 Common）。</summary>
        [[nodiscard]] ResourceState StateOf(UInt32 resource) const noexcept
        {
            return (resource < MaximumResources) ? states_[resource]
                                                 : ResourceState::Common;
        }

        /// <summary>判断是否需要屏障：返回 true 表示状态不同（需要迁移）。</summary>
        [[nodiscard]] bool RequiresBarrier(UInt32 resource, ResourceState required) noexcept
        {
            if (resource >= MaximumResources) { return false; }
            const ResourceState current = states_[resource];
            if (!IsReadOnlyState(required) && IsReadOnlyState(current))
            {
                // 只读→写入却没屏障：这是冒险，不只是"需要屏障"
                ++hazards_;
                return true;
            }
            return current != required;
        }

        /// <summary>提交一次状态迁移；状态未变计为冗余。</summary>
        void Apply(UInt32 resource, ResourceState target) noexcept
        {
            if (resource >= MaximumResources) { return; }
            if (states_[resource] == target)
            {
                ++redundant_;
                return;
            }
            states_[resource] = target;
            ++barriers_;
        }

        /// <summary>已提交屏障数。</summary>
        [[nodiscard]] UInt32 BarrierCount() const noexcept { return barriers_; }
        /// <summary>冗余提交数。</summary>
        [[nodiscard]] UInt32 RedundantCount() const noexcept { return redundant_; }
        /// <summary>冒险数。</summary>
        [[nodiscard]] UInt32 HazardCount() const noexcept { return hazards_; }

        /// <summary>重置全部计数与状态。</summary>
        void Reset() noexcept
        {
            for (UInt32 i = 0; i < MaximumResources; ++i)
            {
                states_[i] = ResourceState::Common;
            }
            barriers_ = 0;
            redundant_ = 0;
            hazards_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/ComputeAbstractions.h
    //  //  后端无关的 GPU 计算描述符：dispatch / 绑定 / 对齐 / 硬件限制
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  现有 D3D11Compute / D3D12Backend / VulkanBackend 都是具体后端封装，调用方
    //  //  在切换后端时要重复算线程组、对齐缓冲、校验绑定槽。本模块只提供**纯描述与
    //  //  纯函数**：不调用任何图形 API、不含虚表、不分配内存，全部 constexpr。
    //  //  因此既可用于运行时快速校验，也可在编译期/static_assert 中做约束检查。
    //  //
    //  //  内容
    //  //  * ComputeBackend：后端标签（仅作描述，不引入依赖）；
    //  //  * ComputeDispatch：线程组数 + 每组线程数，MakeDispatch 做向上取整；
    //  //  * BufferBinding / KernelSignature：资源绑定描述与合法性校验；
    //  //  * AlignTo / FitsLimits：对齐与硬件上限判定。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  MakeDispatch 的 local 维度为 0 时组数记 0，IsValid() 会判为非法；
    //  //  所有整数运算都用 UInt64 承接乘积，避免 32 位溢出。
    // ========================================================================


    /// <summary>计算后端标签（纯描述，不引入任何后端头文件）。</summary>
    enum class ComputeBackend : UInt8
    {
        /// <summary>未指定 / 通用。</summary>
        Generic = 0,
        /// <summary>Direct3D 11。</summary>
        D3D11 = 1,
        /// <summary>Direct3D 12。</summary>
        D3D12 = 2,
        /// <summary>Vulkan。</summary>
        Vulkan = 3,
        /// <summary>WebGPU。</summary>
        Wgsl = 4,
        /// <summary>OpenCL。</summary>
        OpenCL = 5
    };

    /// <summary>线程网格描述。</summary>
    struct ComputeDispatch final
    {
        /// <summary>X 方向线程组数。</summary>
        UInt32 GroupsX = 0;
        /// <summary>Y 方向线程组数。</summary>
        UInt32 GroupsY = 0;
        /// <summary>Z 方向线程组数。</summary>
        UInt32 GroupsZ = 0;
        /// <summary>每组 X 线程数。</summary>
        UInt32 ThreadsPerGroupX = 1;
        /// <summary>每组 Y 线程数。</summary>
        UInt32 ThreadsPerGroupY = 1;
        /// <summary>每组 Z 线程数。</summary>
        UInt32 ThreadsPerGroupZ = 1;

        /// <summary>每组线程数。</summary>
        [[nodiscard]] constexpr UInt64 ThreadsPerGroup() const noexcept
        {
            return static_cast<UInt64>(ThreadsPerGroupX)
                * ThreadsPerGroupY * ThreadsPerGroupZ;
        }

        /// <summary>总线程数（组数 * 每组线程数）。</summary>
        [[nodiscard]] constexpr UInt64 TotalThreads() const noexcept
        {
            return static_cast<UInt64>(GroupsX) * GroupsY * GroupsZ * ThreadsPerGroup();
        }

        /// <summary>每组线程数是否落在常见上限内，且组数非负。</summary>
        [[nodiscard]] constexpr bool IsValid() const noexcept
        {
            const UInt64 local = ThreadsPerGroup();
            return local >= 1 && local <= 1024
                && GroupsX <= 65535 && GroupsY <= 65535 && GroupsZ <= 65535;
        }
    };

    /// <summary>向上取整除法（divisor 为 0 时返回 0）。</summary>
    [[nodiscard]] constexpr UInt32 CeilDivide(UInt32 value, UInt32 divisor) noexcept
    {
        if (divisor == 0) { return 0; }
        return static_cast<UInt32>((static_cast<UInt64>(value) + divisor - 1) / divisor);
    }

    /// <summary>由全局线程数与每组线程数构造 dispatch。</summary>
    [[nodiscard]] constexpr ComputeDispatch MakeDispatch(UInt32 globalX, UInt32 globalY,
                                                         UInt32 globalZ, UInt32 localX,
                                                         UInt32 localY, UInt32 localZ) noexcept
    {
        ComputeDispatch result;
        result.GroupsX = CeilDivide(globalX, localX);
        result.GroupsY = CeilDivide(globalY, localY);
        result.GroupsZ = CeilDivide(globalZ, localZ);
        result.ThreadsPerGroupX = localX;
        result.ThreadsPerGroupY = localY;
        result.ThreadsPerGroupZ = localZ;
        return result;
    }

    /// <summary>一条缓冲绑定描述。</summary>
    struct BufferBinding final
    {
        /// <summary>寄存器 / 描述符槽位。</summary>
        UInt32 Slot = 0;
        /// <summary>字节宽度。</summary>
        UInt64 ByteWidth = 0;
        /// <summary>结构化缓冲的元素步长（非结构化可填 1）。</summary>
        UInt64 Stride = 1;
        /// <summary>是否只读。</summary>
        bool ReadOnly = true;
    };

    /// <summary>内核签名：最多 8 条绑定。</summary>
    struct KernelSignature final
    {
        /// <summary>最大绑定数。</summary>
        static constexpr SizeType MaximumBindings = 8;

        /// <summary>绑定数组。</summary>
        std::array<BufferBinding, MaximumBindings> Bindings{};
        /// <summary>实际使用条数。</summary>
        SizeType BindingCount = 0;

        /// <summary>槽位不重复且步长非零时合法。</summary>
        [[nodiscard]] constexpr bool IsValid() const noexcept
        {
            if (BindingCount > MaximumBindings) { return false; }
            for (SizeType i = 0; i < BindingCount; ++i)
            {
                if (!IsValidBinding(Bindings[i])) { return false; }
                for (SizeType j = 0; j < i; ++j)
                {
                    if (Bindings[i].Slot == Bindings[j].Slot) { return false; }
                }
            }
            return true;
        }

        /// <summary>单条绑定是否合法。</summary>
        [[nodiscard]] static constexpr bool IsValidBinding(const BufferBinding& binding) noexcept
        {
            return binding.Slot < MaximumBindings && binding.Stride != 0;
        }
    };

    /// <summary>常见硬件限制（可按设备实际能力覆盖）。</summary>
    struct ComputeLimits final
    {
        /// <summary>每组最大线程数。</summary>
        UInt32 MaxThreadsPerGroup = 1024;
        /// <summary>单维最大线程组数。</summary>
        UInt32 MaxGroupsPerDimension = 65535;
        /// <summary>最大绑定数。</summary>
        SizeType MaxBindings = KernelSignature::MaximumBindings;
    };

    /// <summary>dispatch 是否满足硬件上限。</summary>
    [[nodiscard]] constexpr bool FitsLimits(const ComputeDispatch& dispatch,
                                            const ComputeLimits& limits) noexcept
    {
        return dispatch.ThreadsPerGroup() <= limits.MaxThreadsPerGroup
            && dispatch.GroupsX <= limits.MaxGroupsPerDimension
            && dispatch.GroupsY <= limits.MaxGroupsPerDimension
            && dispatch.GroupsZ <= limits.MaxGroupsPerDimension;
    }

    /// <summary>向上对齐到 alignment（非 2 的幂同样适用）。</summary>
    [[nodiscard]] constexpr UInt64 AlignTo(UInt64 value, UInt64 alignment) noexcept
    {
        if (alignment == 0) { return value; }
        const UInt64 remainder = value % alignment;
        return (remainder == 0) ? value : value + (alignment - remainder);
    }

}  // namespace ASL::Graphics::Compute
