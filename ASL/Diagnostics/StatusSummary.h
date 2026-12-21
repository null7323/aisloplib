// ASL/Diagnostics/StatusSummary.h
// 状态计数聚合：Ok / Warning / Error 与最差状态
#ifndef ASL_DIAGNOSTICS_STATUSSUMMARY_H
#define ASL_DIAGNOSTICS_STATUSSUMMARY_H

#include "../Core/Types.h"

namespace ASL::Diagnostics
{
    /// <summary>聚合状态级别。</summary>
    enum class AggregateStatus : UInt8
    {
        /// <summary>全部正常。</summary>
        Ok = 0,
        /// <summary>存在警告。</summary>
        Warning = 1,
        /// <summary>存在错误。</summary>
        Error = 2
    };

    /// <summary>状态计数器。</summary>
    class StatusSummary final
    {
    public:
        /// <summary>构造空汇总。</summary>
        StatusSummary() = default;

        /// <summary>记录一个状态。</summary>
        /// <param name="status">状态。</param>
        void Add(AggregateStatus status) noexcept
        {
            switch (status)
            {
            case AggregateStatus::Ok: ++ok_; break;
            case AggregateStatus::Warning: ++warning_; break;
            default: ++error_; break;
            }
        }

        /// <summary>合并另一个汇总。</summary>
        /// <param name="other">被合并对象。</param>
        void Merge(const StatusSummary& other) noexcept
        {
            ok_ += other.ok_;
            warning_ += other.warning_;
            error_ += other.error_;
        }

        /// <summary>清空计数。</summary>
        void Reset() noexcept { ok_ = 0; warning_ = 0; error_ = 0; }

        /// <summary>Ok 数量。</summary>
        /// <returns>计数。</returns>
        [[nodiscard]] SizeType OkCount() const noexcept { return ok_; }
        /// <summary>Warning 数量。</summary>
        /// <returns>计数。</returns>
        [[nodiscard]] SizeType WarningCount() const noexcept { return warning_; }
        /// <summary>Error 数量。</summary>
        /// <returns>计数。</returns>
        [[nodiscard]] SizeType ErrorCount() const noexcept { return error_; }
        /// <summary>总数量。</summary>
        /// <returns>三者之和。</returns>
        [[nodiscard]] SizeType Total() const noexcept { return ok_ + warning_ + error_; }

        /// <summary>最差状态。</summary>
        /// <returns>存在错误返回 Error，否则存在警告返回 Warning，否则 Ok。</returns>
        [[nodiscard]] AggregateStatus Worst() const noexcept
        {
            if (error_ != 0) { return AggregateStatus::Error; }
            if (warning_ != 0) { return AggregateStatus::Warning; }
            return AggregateStatus::Ok;
        }

    private:
        SizeType ok_ = 0;
        SizeType warning_ = 0;
        SizeType error_ = 0;
    };
}  // namespace ASL::Diagnostics

#endif  // ASL_DIAGNOSTICS_STATUSSUMMARY_H
