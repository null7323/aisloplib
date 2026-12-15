#pragma once

// ============================================================================
//  ASL/Runtime/SnowflakeId.h
//  Twitter Snowflake 布局的 64 位分布式 ID 生成器
//
//  位布局（共 64 位，最高位恒为 0）
//  --------------------------------------------------------------------------
//    1 位   符号位          恒 0
//   41 位   毫秒时间戳      相对 Options::EpochMs，约 69.7 年
//   10 位   机器号          0 .. 1023
//   12 位   序列号          0 .. 4095（同一毫秒内）
//
//  单调性
//  --------------------------------------------------------------------------
//  同一实例产出的 ID 严格递增：时间戳位永不后退；同毫秒内序列号递增；
//  序列号用尽时把内部时间戳推进 1ms（下称「逻辑时间推进」），
//  从而即使真实时钟停在原地也不会死循环。
//
//  时钟回拨
//  --------------------------------------------------------------------------
//  回拨量 <= 2000ms：Next() 睡到 lastMs_ 再生成，NextAt() 直接沿用 lastMs_
//  作为当前时间（不阻塞，便于测试与回放）；回拨量 > 2000ms：返回 0，
//  并把内部 backwardRejected_ 计数加一（调用方据此降级或报错）。
//
//  线程模型
//  --------------------------------------------------------------------------
//  本类不做同步，所有成员都是普通整型。约定「一个实例只被一个线程使用」
//  （多线程场景各持一实例、由调用方分片或加锁）。这样热路径上没有任何
//  原子操作与伪共享。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <chrono>
#include <thread>

namespace ASL::Runtime
{
    /// <summary>
    /// 基于 Twitter Snowflake 位布局的 64 位 ID 生成器（header-only，非线程安全）。
    /// </summary>
    /// <remarks>
    /// ID 是纯数值，不含校验位；需要跨语言传输时用 <c>ToText</c> 转十进制文本，
    /// 不要依赖 JSON 的 double 表示（53 位有效位会截断）。
    /// </remarks>
    class SnowflakeId final
    {
    public:
        /// <summary>构造参数。</summary>
        struct Options final
        {
            /// <summary>时间戳起点（UNIX 毫秒）。默认是 Twitter 的 2010-11-04T01:42:54.657Z。</summary>
            /// <remarks>
            /// 41 位时间戳可覆盖 <c>2^41</c> 毫秒（约 69.7 年），因此 epoch 应尽量
            /// 靠近上线时间，否则可用年限会被历史时间白白吃掉。测试/回放时可直接
            /// 传 0，让 <c>NextAt(1000)</c> 这类小数值的时间戳位可见。
            /// </remarks>
            UInt64 EpochMs = 1288834974657ULL;

            /// <summary>机器号，有效范围 0..1023；超出范围一律钳制到 1023。</summary>
            /// <remarks>
            /// 这里选择「钳制到 1023」而不是「取低 10 位」：取低 10 位会让
            /// WorkerId=1024 静默变成 0，与真实存在的 0 号机器撞号，故障极难定位；
            /// 钳制则把所有非法配置汇聚到同一个显式哨兵值上，配置错误一眼可辨。
            /// </remarks>
            UInt32 WorkerId = 0;
        };

    private:
        /// <summary>序列号占用位数。</summary>
        static constexpr UInt32 SequenceBits = 12;
        /// <summary>机器号占用位数。</summary>
        static constexpr UInt32 WorkerBits = 10;
        /// <summary>时间戳占用位数。</summary>
        static constexpr UInt32 TimestampBits = 41;
        /// <summary>机器号左移位数（= 序列号位数）。</summary>
        static constexpr UInt32 WorkerShift = SequenceBits;
        /// <summary>时间戳左移位数（= 序列号位数 + 机器号位数）。</summary>
        static constexpr UInt32 TimestampShift = SequenceBits + WorkerBits;
        /// <summary>机器号上限（1023），同时是机器号字段的掩码。</summary>
        static constexpr UInt64 MaxWorkerId = (1ULL << WorkerBits) - 1ULL;
        /// <summary>序列号上限（4095），同时是序列号字段的掩码。</summary>
        static constexpr UInt64 MaxSequence = (1ULL << SequenceBits) - 1ULL;
        /// <summary>时间戳字段掩码（41 位）。</summary>
        static constexpr UInt64 TimestampMask = (1ULL << TimestampBits) - 1ULL;
        /// <summary>可容忍的最大时钟回拨量（毫秒）；超出即拒绝生成。</summary>
        static constexpr Int64 MaxBackwardMs = 2000;

        /// <summary>时间戳起点（UNIX 毫秒）。</summary>
        UInt64 epochMs_ = 0;
        /// <summary>已钳制的机器号（0..1023）。</summary>
        UInt32 workerId_ = 0;
        /// <summary>内部逻辑时间（UNIX 毫秒）；-1 表示尚未生成过任何 ID。</summary>
        Int64 lastMs_ = -1;
        /// <summary>当前毫秒内已用到的序列号；每次成功生成后为「本毫秒最后一个已用序号」。</summary>
        UInt32 sequence_ = 0;
        /// <summary>因回拨超限而被拒绝的次数，仅用于诊断，不参与生成逻辑。</summary>
        UInt64 backwardRejected_ = 0;

        /// <summary>读取系统时钟的 UNIX 毫秒数。</summary>
        /// <returns>当前 UNIX 毫秒时间戳。</returns>
        [[nodiscard]] static Int64 CurrentTimeMs() noexcept
        {
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch());
            return static_cast<Int64>(elapsed.count());
        }

        /// <summary>把内部逻辑时间与序列号拼成最终 ID。</summary>
        /// <returns>64 位雪花 ID。</returns>
        /// <remarks>
        /// <c>lastMs_</c> 早于 <c>epochMs_</c> 时差值无符号化没有意义（41 位是偏移量
        /// 而非有符号数），此处按 0 计时；因此调用方应保证 epoch 不晚于真实时间。
        /// 差值超过 41 位则被掩码截断（约 69.7 年后回绕）。
        /// </remarks>
        [[nodiscard]] UInt64 Compose() const noexcept
        {
            const UInt64 delta = (lastMs_ > static_cast<Int64>(epochMs_))
                ? static_cast<UInt64>(lastMs_) - epochMs_
                : 0ULL;
            const UInt64 timestampPart = (delta & TimestampMask) << TimestampShift;
            const UInt64 workerPart = (static_cast<UInt64>(workerId_) & MaxWorkerId) << WorkerShift;
            const UInt64 sequencePart = static_cast<UInt64>(sequence_) & MaxSequence;
            return timestampPart | workerPart | sequencePart;
        }

        /// <summary>在已确定当前毫秒（且不早于 lastMs_）后推进状态并产出 ID。</summary>
        /// <param name="nowMs">当前毫秒，必须 >= <c>lastMs_</c>。</param>
        /// <returns>64 位雪花 ID。</returns>
        /// <remarks>
        /// 三条分支刚好对应三种情况：进入新毫秒（序列号归零）、同毫秒但序列号已用尽
        /// （逻辑时间推进 1ms 并归零）、同毫秒且序列号未用尽（序列号加一）。
        /// </remarks>
        [[nodiscard]] UInt64 Emit(Int64 nowMs) noexcept
        {
            // epoch 晚于当前时间（配置写错，或用默认 epoch 回放很小的
            // NextAt 值）时，Compose 的差值会被钳成 0，于是"时间戳位恒 0 +
            // 序列号在新毫秒归零"会让不同毫秒产出完全相同的 ID。这里统一
            // 走失败哨兵，与"回拨超限返回 0"的语义一致，避免静默重复主键。
            if (nowMs < static_cast<Int64>(epochMs_))
            {
                ++backwardRejected_;
                return 0;
            }

            if (lastMs_ < 0 || nowMs > lastMs_)
            {
                lastMs_ = nowMs;
                sequence_ = 0;
            }
            else if (static_cast<UInt64>(sequence_) >= MaxSequence)
            {
                // 逻辑时间推进：真实时间还停在本毫秒，但序号已用尽，只能借用下一毫秒。
                ++lastMs_;
                sequence_ = 0;
            }
            else
            {
                ++sequence_;
            }
            return Compose();
        }

    public:
        /// <summary>用缺省参数构造生成器（Twitter epoch + 0 号机器）。</summary>
        /// <remarks>
        /// 本应与下面那个构造函数合并成 <c>SnowflakeId(const Options&amp; = {})</c>，但 clang
        /// 会拒绝在类体内使用嵌套类型的默认成员初始化器（"default member initializer
        /// needed within definition of enclosing class"）。拆成两个构造函数后，
        /// <c>SnowflakeId id;</c> / <c>SnowflakeId id(opts);</c> 两种写法都不受影响。
        /// </remarks>
        SnowflakeId()
            : SnowflakeId(Options{})
        {
        }

        /// <summary>用给定参数构造生成器（只做参数校验，不读时钟、不分配内存）。</summary>
        /// <param name="options">时间戳起点与机器号。</param>
        /// <remarks>这是本类唯一可能抛出异常的位置（参数对象自身的拷贝），生成路径全程 noexcept。</remarks>
        explicit SnowflakeId(const Options& options)
            : epochMs_(options.EpochMs)
            , workerId_(options.WorkerId > static_cast<UInt32>(MaxWorkerId)
                            ? static_cast<UInt32>(MaxWorkerId)
                            : options.WorkerId)
            , lastMs_(-1)
            , sequence_(0)
        {
        }

        /// <summary>读取系统时钟并生成下一个 ID。</summary>
        /// <returns>新的 64 位 ID；时钟回拨超过 2000ms 时返回 0（不写出任何状态）。</returns>
        /// <remarks>
        /// 回拨在容忍范围内时用 <c>std::this_thread::sleep_for</c> 睡到 <c>lastMs_</c>，
        /// 因为对真实时钟来说「等到时间追上」才是唯一能继续保证单调的手段。
        /// 同毫秒内序列号用尽时自旋等到真实时钟走进下一毫秒。
        /// </remarks>
        [[nodiscard]] UInt64 Next()
        {
            Int64 nowMs = CurrentTimeMs();

            if (lastMs_ >= 0 && nowMs < lastMs_)
            {
                const Int64 backwardMs = lastMs_ - nowMs;
                if (backwardMs > MaxBackwardMs)
                {
                    ++backwardRejected_;
                    return 0;
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(backwardMs));
                nowMs = CurrentTimeMs();
                if (nowMs < lastMs_)
                {
                    // 睡醒后仍落后（系统时钟被再次调慢）：直接以逻辑时间继续，避免长时间挂住。
                    nowMs = lastMs_;
                }
            }

            if (nowMs == lastMs_ && static_cast<UInt64>(sequence_) >= MaxSequence)
            {
                // 序列号用尽：自旋等真实时钟跨入下一毫秒。不 sleep，毫秒级等待用 yield 更省。
                do
                {
                    std::this_thread::yield();
                    nowMs = CurrentTimeMs();
                }
                while (nowMs == lastMs_);

                if (nowMs < lastMs_)
                {
                    // 自旋期间时钟被回拨：交回 Emit 走逻辑时间推进，绝不后退。
                    nowMs = lastMs_;
                }
            }

            return Emit(nowMs);
        }

        /// <summary>用显式时间戳生成下一个 ID（测试与回放专用）。</summary>
        /// <param name="nowMs">UNIX 毫秒时间戳。</param>
        /// <returns>新的 64 位 ID；回拨超过 2000ms 时返回 0（不写出任何状态）。</returns>
        /// <remarks>
        /// 与 <c>Next</c> 的两点差异，都是为了让回放可重复：
        /// ① 回拨在容忍范围内时把 <c>lastMs_</c> 当作 nowMs 使用，不阻塞、不睡，
        ///    这样一次回放里连打几百个时间戳也不会真的等上几秒；
        /// ② 序列号用尽时把内部时间戳「逻辑推进」到 nowMs 的有效值 + 1 并返回，
        ///    而不是忙等——显式时间戳不会自己增长，忙等就是死循环。
        /// </remarks>
        [[nodiscard]] UInt64 NextAt(Int64 nowMs)
        {
            if (lastMs_ >= 0 && nowMs < lastMs_)
            {
                const Int64 backwardMs = lastMs_ - nowMs;
                if (backwardMs > MaxBackwardMs)
                {
                    ++backwardRejected_;
                    return 0;
                }

                // 逻辑时间冻结在 lastMs_：不阻塞，且保证 ID 仍严格递增。
                nowMs = lastMs_;
            }

            return Emit(nowMs);
        }

        /// <summary>本实例实际使用的机器号（已钳制到 0..1023）。</summary>
        /// <returns>机器号。</returns>
        [[nodiscard]] UInt64 WorkerId() const noexcept
        {
            return static_cast<UInt64>(workerId_);
        }

        /// <summary>从 ID 中解出绝对时间戳。</summary>
        /// <param name="id">雪花 ID。</param>
        /// <param name="epochMs">生成时使用的 epoch，必须与生成端一致。</param>
        /// <returns>UNIX 毫秒时间戳。</returns>
        [[nodiscard]] static Int64 TimestampOf(UInt64 id, UInt64 epochMs) noexcept
        {
            return static_cast<Int64>(id >> TimestampShift) + static_cast<Int64>(epochMs);
        }

        /// <summary>从 ID 中解出机器号。</summary>
        /// <param name="id">雪花 ID。</param>
        /// <returns>机器号（0..1023）。</returns>
        [[nodiscard]] static UInt32 WorkerOf(UInt64 id) noexcept
        {
            return static_cast<UInt32>((id >> WorkerShift) & MaxWorkerId);
        }

        /// <summary>从 ID 中解出序列号。</summary>
        /// <param name="id">雪花 ID。</param>
        /// <returns>序列号（0..4095）。</returns>
        [[nodiscard]] static UInt32 SequenceOf(UInt64 id) noexcept
        {
            return static_cast<UInt32>(id & MaxSequence);
        }

        /// <summary>把 ID 转成十进制文本（日志与断言用）。</summary>
        /// <param name="id">雪花 ID。</param>
        /// <returns>十进制字符串，可直接被 <c>std::stoull</c> 还原。</returns>
        /// <remarks>
        /// 复用 <c>StringBuilder::Append(UInt64)</c> 的两位查表转换，
        /// 不在本文件里另造一套整数格式化。
        /// </remarks>
        [[nodiscard]] static String ToText(UInt64 id)
        {
            StringBuilder builder;
            builder.Append(id);
            return builder.ToStringMove();
        }
    };
}  // namespace ASL::Runtime
