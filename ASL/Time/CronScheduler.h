#pragma once

// ============================================================================
//  ASL/Time/CronScheduler.h
//  CronScheduler —— 复合调度器：多个 Cron 表达式合并取最近触发
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  把多条 Cron 规则注册进一个调度器，统一回答三个问题：
//    1. TryNextFire    —— 全部规则里下一次触发是什么时候、哪条规则；
//    2. TryPreviousFire—— 全部规则里上一次触发是什么时候、哪条规则；
//    3. TryFireWithin  —— (from, to] 区间内各自下一次触发的规则清单
//       （轮询循环的典型问法："这一秒该跑哪些任务"）。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  1. 不做守护线程/系统定时器：时间推进完全由调用方传入，与
//     ScriptEventLoop 同样的"宿主驱动"哲学；也便于用虚构时间做确定性测试。
//  2. 合并语义是"逐条求下一次，再取最小"——对相同触发时刻的多条规则，
//     TryNextFire 取编号最小的一条（确定性），TryFireWithin 则全部列出，
//     调用方自行决定并行还是串行。
//  3. 每次查询都是 O(条数 × 单条求解) 的纯计算，条数在几十条以内时
//     无需维护堆或增量游标；游标式推进（NextFireAfter + 已触发游标）
//     留给调用方组合，不内置状态，避免"跳过/补跑"语义分叉。
//  4. 表达式解析复用 CronExpression（5/6 段 Vixie 语义），失败处理与
//     仓库规范一致：TryAdd 返回 false + 错误出参，Add 直接抛异常。
//
//  与其他模块的边界
//  --------------------------------------------------------------------------
//  * 只依赖 CronExpression 与 DateTime；不含时区转换（调用方传本地或
//    指定时刻的 DateTime，语义即那个时刻）；
//  * BusinessCalendar/HolidayRules 的"节假日不跑"可在调用方过滤
//    TryFireWithin 的结果，不在此耦合。
// ============================================================================

#include "CronExpression.h"

#include <algorithm>
#include <vector>

namespace ASL::Time
{
    /// <summary>复合调度器：多条 Cron 规则合并查询最近触发时刻。</summary>
    class CronScheduler final
    {
    private:
        /// <summary>一条调度规则。</summary>
        struct ScheduleEntry final
        {
            /// <summary>已解析的 Cron 表达式。</summary>
            CronExpression Expression;
            /// <summary>规则名（调用方自定义，可为空）。</summary>
            String Name;
        };

    public:
        /// <summary>命中记录（规则编号 + 触发时刻）。</summary>
        struct FireHit final
        {
            /// <summary>规则编号。</summary>
            SizeType Index;
            /// <summary>触发时刻。</summary>
            DateTime Fire;
        };

    public:
        /// <summary>构造空调度器。</summary>
        CronScheduler() = default;

        /// <summary>构造 <c>CronScheduler</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const CronScheduler&amp;</c>。</param>
        CronScheduler(const CronScheduler&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const CronScheduler&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        CronScheduler& operator=(const CronScheduler&) = delete;
        /// <summary>构造 <c>CronScheduler</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>CronScheduler&amp;&amp;</c>。</param>
        CronScheduler(CronScheduler&&) = default;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>CronScheduler&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        CronScheduler& operator=(CronScheduler&&) = default;

        /// <summary>添加规则；表达式非法直接抛异常。</summary>
        /// <param name="cronText">5 或 6 段 Cron 表达式。</param>
        /// <param name="name">规则名（可为空）。</param>
        /// <returns>规则编号（后续查询的标识）。</returns>
        SizeType Add(StringView cronText, StringView name = StringView())
        {
            ScheduleEntry entry;
            if (!CronExpression::TryParse(cronText, entry.Expression))
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Cron 表达式非法：段数须为 5 或 6，字段取值/范围/步长必须在允许区间内",
                    "cronText");
            }
            entry.Name = String(name.Data(), name.Length());
            entries_.push_back(std::move(entry));
            return entries_.size() - 1;
        }

        /// <summary>尝试添加规则（不抛异常版本）。</summary>
        /// <param name="cronText">Cron 表达式。</param>
        /// <param name="index">输出规则编号。</param>
        /// <param name="errorText">解析失败的诊断文本（可空）。</param>
        /// <returns>成功时为 true。</returns>
        bool TryAdd(StringView cronText, SizeType& index, String* errorText = nullptr)
        {
            ScheduleEntry entry;
            if (!CronExpression::TryParse(cronText, entry.Expression))
            {
                if (errorText != nullptr)
                {
                    *errorText = String("Cron 表达式非法：段数须为 5 或 6，"
                                        "字段取值/范围/步长必须在允许区间内");
                }
                return false;
            }
            entries_.push_back(std::move(entry));
            index = entries_.size() - 1;
            return true;
        }

        /// <summary>按编号移除规则；编号越界返回 false。</summary>
        /// <param name="index">Add/TryAdd 返回的编号。</param>
        /// <returns>是否移除。移除后其余编号不变（交换式删除，尾部编号前移）。</returns>
        /// <remarks>交换式删除：被删项与末项对调后弹出——保持其余编号稳定，
        /// 但删除后"末项编号"不再有效；需要稳定编号的场景不要 Remove。</remarks>
        bool Remove(SizeType index)
        {
            if (index >= entries_.size())
            {
                return false;
            }
            if (index + 1 != entries_.size())
            {
                entries_[index] = std::move(entries_.back());
            }
            entries_.pop_back();
            return true;
        }

        /// <summary>清空全部规则。</summary>
        void Clear() noexcept
        {
            entries_.clear();
        }

        /// <summary>规则条数。</summary>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return static_cast<SizeType>(entries_.size());
        }

        /// <summary>规则名。</summary>
        /// <param name="index">规则编号。</param>
        /// <returns>规则名（越界返回空串）。</returns>
        [[nodiscard]] const String& NameAt(SizeType index) const noexcept
        {
            static const String empty;
            return index < entries_.size() ? entries_[index].Name : empty;
        }

        /// <summary>规则表达式。</summary>
        /// <param name="index">规则编号。</param>
        /// <returns>表达式（越界返回未解析的空表达式）。</returns>
        [[nodiscard]] const CronExpression& ExpressionAt(SizeType index) const noexcept
        {
            static const CronExpression empty;
            return index < entries_.size() ? entries_[index].Expression : empty;
        }

        /// <summary>全部规则的下一次触发里最早的那个。</summary>
        /// <param name="after">起点（不含）。</param>
        /// <param name="fire">输出触发时刻。</param>
        /// <param name="index">输出触发规则的编号（同时刻多条取编号最小）。</param>
        /// <returns>任一规则有解时为 true。</returns>
        bool TryNextFire(const DateTime& after, DateTime& fire, SizeType& index) const
        {
            bool found = false;
            const SizeType entries_Size = entries_.size();
            for (SizeType i = 0; i < entries_Size; ++i)
            {
                DateTime candidate;
                if (!entries_[i].Expression.TryGetNextAfter(after, candidate))
                {
                    continue;
                }
                if (!found || candidate < fire)
                {
                    fire = candidate;
                    index = i;
                    found = true;
                }
            }
            return found;
        }

        /// <summary>全部规则的上一次触发里最晚的那个。</summary>
        /// <param name="before">终点（不含）。</param>
        /// <param name="fire">输出触发时刻。</param>
        /// <param name="index">输出触发规则的编号（同时刻多条取编号最小）。</param>
        /// <returns>任一规则有解时为 true。</returns>
        bool TryPreviousFire(const DateTime& before, DateTime& fire, SizeType& index) const
        {
            bool found = false;
            const SizeType entries_Size = entries_.size();
            for (SizeType i = 0; i < entries_Size; ++i)
            {
                DateTime candidate;
                if (!entries_[i].Expression.TryGetPreviousBefore(before, candidate))
                {
                    continue;
                }
                if (!found || candidate > fire)
                {
                    fire = candidate;
                    index = i;
                    found = true;
                }
            }
            return found;
        }

        /// <summary>列出 (from, to] 区间内每条规则的下一次触发。</summary>
        /// <param name="from">区间起点（不含）。</param>
        /// <param name="to">区间终点（含）。</param>
        /// <param name="hits">输出：按规则编号升序的 (编号, 触发时刻) 列表。</param>
        /// <returns>命中条数。</returns>
        /// <remarks>每条规则最多列一次（它的"下一次"），规则在区间内多次
        /// 触发不会展开——需要展开请用 TryNextFire 逐个推进或用 ExpandFires。</remarks>
        SizeType TryFireWithin(const DateTime& from, const DateTime& to,
                               Collections::List<FireHit>& hits) const
        {
            hits.Clear();
            const SizeType entries_Size = entries_.size();
            for (SizeType i = 0; i < entries_Size; ++i)
            {
                DateTime candidate;
                if (entries_[i].Expression.TryGetNextAfter(from, candidate) && candidate <= to)
                {
                    hits.Add(FireHit{ i, candidate });
                }
            }
            return hits.Count();
        }

        /// <summary>展开 (from, to] 区间内全部规则的**所有**触发时刻。</summary>
        /// <param name="from">区间起点（不含）。</param>
        /// <param name="to">区间终点（含）。小于 from 时返回 0。</param>
        /// <param name="fires">输出：按 (触发时刻, 规则编号) 升序的命中列表。</param>
        /// <param name="maxPerEntry">
        /// 单条规则最多展开的次数（0 = 无上限）。长区间 + 高频规则
        /// （如 <c>* * * * *</c>）会产生海量命中，调用方应设上限自保。
        /// </param>
        /// <returns>命中总数。</returns>
        /// <remarks>
        /// 与 <see cref="TryFireWithin"/> 的区别：本方法把每条规则在区间内
        /// 逐次推进展开（游标 = 上一次触发时刻），同一规则可命中多次；
        /// 两条规则同时刻触发会各自产出一条记录。展开上限只约束"单条规则
        /// 的次数"，不影响排序结果。
        /// </remarks>
        SizeType ExpandFires(const DateTime& from, const DateTime& to,
                             Collections::List<FireHit>& fires, SizeType maxPerEntry = 0) const
        {
            fires.Clear();
            if (to < from)
            {
                return 0;
            }
            std::vector<FireHit> collected;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                DateTime cursor = from;
                SizeType expanded = 0;
                while (maxPerEntry == 0 || expanded < maxPerEntry)
                {
                    DateTime next;
                    if (!entries_[i].Expression.TryGetNextAfter(cursor, next) || next > to)
                    {
                        break;
                    }
                    collected.push_back(FireHit{ i, next });
                    ++expanded;
                    cursor = next;
                }
            }
            std::sort(collected.begin(), collected.end(),
                      [](const FireHit& left, const FireHit& right)
                      {
                          if (left.Fire.Ticks() != right.Fire.Ticks())
                          {
                              return left.Fire.Ticks() < right.Fire.Ticks();
                          }
                          return left.Index < right.Index;
                      });
            for (const FireHit& hit : collected)
            {
                fires.Add(hit);
            }
            return fires.Count();
        }

    private:
        /// <summary>全部规则。</summary>
        std::vector<ScheduleEntry> entries_;

        public:
        /// <summary>无分支最小值（算术选择，适合不可预测数据）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较小者。</returns>
        [[nodiscard]] static Int32 BlMin(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return right + (d & (d >> 31));
        }

        /// <summary>无分支最大值（算术选择）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较大者。</returns>
        [[nodiscard]] static Int32 BlMax(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return left - (d & (d >> 31));
        }

        /// <summary>无分支区间钳位（lower 不大于 upper）。</summary>
        /// <param name="value">待钳位值。</param>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>钳位结果。</returns>
        [[nodiscard]] static Int32 BlClamp(Int32 value, Int32 lower, Int32 upper) noexcept
        {
            return BlMin(BlMax(value, lower), upper);
        }

        /// <summary>无分支绝对值（INT32_MIN 按位返回其本身）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Int32 BlAbs(Int32 value) noexcept
        {
            const Int32 mask = value >> 31; return (value ^ mask) - mask;
        }

        /// <summary>无分支符号函数：负数 -1，零 0，正数 1。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>符号值。</returns>
        [[nodiscard]] static Int32 BlSign(Int32 value) noexcept
        {
            return (value > 0) - (value < 0);
        }

    };
}  // namespace ASL::Time
