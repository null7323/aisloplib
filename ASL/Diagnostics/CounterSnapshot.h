// ASL/Diagnostics/CounterSnapshot.h
// 单调计数器与增量快照（TakeDelta 返回自上次快照后的增量）
#ifndef ASL_DIAGNOSTICS_COUNTERSNAPSHOT_H
#define ASL_DIAGNOSTICS_COUNTERSNAPSHOT_H
#include "../Core/Types.h"
namespace ASL::Diagnostics
{
    /// <summary>计数器快照工具。</summary>
    class CounterSnapshot final
    {
    public:
        /// <summary>构造零计数。</summary>
        CounterSnapshot() = default;
        /// <summary>累加计数。</summary>
        /// <param name="amount">增量。</param>
        void Add(UInt64 amount) noexcept { total_ += amount; }
        /// <summary>读取累计值。</summary>
        /// <returns>累计值。</returns>
        [[nodiscard]] UInt64 Total() const noexcept { return total_; }
        /// <summary>取自上快照后的增量并更新快照。</summary>
        /// <returns>增量值。</returns>
        [[nodiscard]] UInt64 TakeDelta() noexcept
        {
            const UInt64 delta = total_ - last_;
            last_ = total_;
            return delta;
        }
        /// <summary>清零累计与快照。</summary>
        void Reset() noexcept { total_ = 0; last_ = 0; }
    private:
        UInt64 total_ = 0;
        UInt64 last_ = 0;
    };
}
#endif  // ASL_DIAGNOSTICS_COUNTERSNAPSHOT_H
