#pragma once

// ============================================================================
//  ASL/Runtime/AtomicSnowflakeId.h
//  SnowflakeId 的互斥同步包装
//
//  覆盖范围：在共享实例上串行化 Next 与 NextAt，保留底层完整的时钟回拨、
//  序列号递增及逻辑时间推进语义。
//  设计取舍：锁住完整生成调用而非原子化底层字段；Next 可能等待时钟，锁也
//  会保持占用，避免 Next / NextAt 交错破坏单实例状态机的顺序。
//  边界：只保证同一包装实例的并发安全；跨进程/生成器仍须配置不同 WorkerId。
// ============================================================================

#include "SnowflakeId.h"

#include <mutex>

namespace ASL::Runtime
{
    /// <summary>为一个共享 SnowflakeId 实例提供互斥同步的 64 位 ID 生成器。</summary>
    /// <remarks>
    /// 每次 <c>Next</c> 或 <c>NextAt</c> 调用都在同一把锁内完整执行，因此它们仍遵循
    /// SnowflakeId 单实例的序列化状态机。Next 在等待系统时钟期间也持锁；不同实例
    /// 不共享锁，分布式部署仍需为各实例分配不冲突的机器号。
    /// </remarks>
    class AtomicSnowflakeId final
    {
    public:
        /// <summary>底层生成器的配置类型。</summary>
        using Options = SnowflakeId::Options;

        /// <summary>用缺省参数构造线程安全生成器。</summary>
        AtomicSnowflakeId()
            : generator_()
        {
        }

        /// <summary>用给定参数构造线程安全生成器。</summary>
        /// <param name="options">时间戳起点与机器号，语义与 SnowflakeId 相同。</param>
        explicit AtomicSnowflakeId(const Options& options)
            : generator_(options)
        {
        }

        /// <summary>禁止复制，以免把同一机器号的生成状态复制成两个独立序列。</summary>
        AtomicSnowflakeId(const AtomicSnowflakeId&) = delete;

        /// <summary>禁止复制赋值，以免替换正在共享的生成状态。</summary>
        AtomicSnowflakeId& operator=(const AtomicSnowflakeId&) = delete;

        /// <summary>禁止移动，避免在并发共享期间转移生成器的同步身份。</summary>
        AtomicSnowflakeId(AtomicSnowflakeId&&) = delete;

        /// <summary>禁止移动赋值，避免在并发共享期间转移生成器的同步身份。</summary>
        AtomicSnowflakeId& operator=(AtomicSnowflakeId&&) = delete;

        /// <summary>读取系统时钟并在锁内生成下一个 ID。</summary>
        /// <returns>新的 64 位 ID；时钟回拨超出容忍范围时仍返回 0。</returns>
        /// <remarks>时钟等待也在锁内完成，以免其他调用插入底层状态转换。</remarks>
        [[nodiscard]] UInt64 Next()
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            return generator_.Next();
        }

        /// <summary>用显式时间戳在锁内生成下一个 ID。</summary>
        /// <param name="nowMs">UNIX 毫秒时间戳。</param>
        /// <returns>新的 64 位 ID；回拨超过底层容忍范围时仍返回 0。</returns>
        [[nodiscard]] UInt64 NextAt(Int64 nowMs)
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            return generator_.NextAt(nowMs);
        }

        /// <summary>读取构造时确定的机器号。</summary>
        /// <returns>实际使用的机器号（0..1023）。</returns>
        /// <remarks>机器号构造后不再变化，因此该只读访问无需与生成调用竞争锁。</remarks>
        [[nodiscard]] UInt64 WorkerId() const noexcept
        {
            return generator_.WorkerId();
        }

        /// <summary>从 ID 中解出绝对时间戳。</summary>
        /// <param name="id">雪花 ID。</param>
        /// <param name="epochMs">生成时使用的 epoch。</param>
        /// <returns>UNIX 毫秒时间戳。</returns>
        [[nodiscard]] static Int64 TimestampOf(UInt64 id, UInt64 epochMs) noexcept
        {
            return SnowflakeId::TimestampOf(id, epochMs);
        }

        /// <summary>从 ID 中解出机器号。</summary>
        /// <param name="id">雪花 ID。</param>
        /// <returns>机器号（0..1023）。</returns>
        [[nodiscard]] static UInt32 WorkerOf(UInt64 id) noexcept
        {
            return SnowflakeId::WorkerOf(id);
        }

        /// <summary>从 ID 中解出序列号。</summary>
        /// <param name="id">雪花 ID。</param>
        /// <returns>序列号（0..4095）。</returns>
        [[nodiscard]] static UInt32 SequenceOf(UInt64 id) noexcept
        {
            return SnowflakeId::SequenceOf(id);
        }

        /// <summary>把 ID 转成十进制文本。</summary>
        /// <param name="id">雪花 ID。</param>
        /// <returns>可还原为 64 位无符号整数的十进制字符串。</returns>
        [[nodiscard]] static String ToText(UInt64 id)
        {
            return SnowflakeId::ToText(id);
        }

    private:
        /// <summary>保护完整的底层生成调用，避免字段级原子化破坏状态机。</summary>
        std::mutex mutex_;
        /// <summary>保留原生成器的时间、序列与回拨处理逻辑。</summary>
        SnowflakeId generator_;
    };
}  // namespace ASL::Runtime
