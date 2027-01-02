#pragma once

// ============================================================================
//  ASL/Scripting/CronBridge.h
//  ScriptCronBridge —— 把 Cron 调度接到脚本回调（可选扩展，不进汇总头）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  注册 N 条 Cron 规则（复用 ASL::Time::CronExpression 的 5/6 段 Vixie 语义），
//  宿主按自己的节拍调用 PumpUntil(now) 推进时间；每条规则在 (上次触发, now]
//  内的**每个**到期时刻都会把脚本回调入队为事件循环微任务，回调实参为
//  （触发时刻文本 "YYYY-MM-DD HH:MM:SS"，时刻 ticks）。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  1. **组合而非继承**：桥接器只负责「算出到期时刻 → 入队微任务」，
//    派发/错误统计/重入保护全部复用 ScriptEventLoop——回调失败不会
//    阻断后续触发，行为与事件循环的其他任务源一致。
//  2. **游标式补跑**：每条规则记录 LastFired 游标，宿主跨越很长的时间
//    也不会丢触发（逐个补发），但单条规则单次 PumpUntil 有 1024 次
//    上限防爆量（每分钟规则跨两年 ≈ 105 万次，必须由调用方分批推进）。
//  3. **不建线程、不做睡眠等待**：与 ScriptEventLoop 同哲学——宿主传时间
//    （可以是真实时钟，也可以是虚拟时钟），桥接器只做纯计算 + 入队。
//  4. 触发派发顺序：按 (触发时刻, 规则编号) 升序——同一时刻多条规则的
//    回调按注册顺序执行，确定性可测。
//  5. 依赖 Time 门类（CronExpression），因此与 GraphicsBinding 一样是
//    **可选扩展头**，不进 Scripting.h 汇总头，由用户显式包含。
//
//  与其他模块的边界
//  --------------------------------------------------------------------------
//  * 依赖 ScriptEngine / ScriptEventLoop / Time::CronExpression；
//  * 不做持久化（重启后游标归零，由调用方传入 startFrom 衔接上次进度）；
//  * 不做时区换算——now 与 startFrom 的语义就是那个时刻。
// ============================================================================

#include "EventLoop.h"
#include "../Time/CronExpression.h"

#include <algorithm>
#include <cstdio>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>Cron → 脚本回调桥接器。</summary>
    class ScriptCronBridge final
    {
    private:
        /// <summary>一条已注册的定时规则。</summary>
        struct CronJob final
        {
            /// <summary>已解析的 Cron 表达式。</summary>
            Time::CronExpression Expression;
            /// <summary>到期时调用的脚本回调。</summary>
            ScriptValue Callback;
            /// <summary>上次触发时刻（游标；下次从严格大于它的时刻找起）。</summary>
            Time::DateTime LastFired;
            /// <summary>规则名（调用方自定义，可为空）。</summary>
            String Name;
            /// <summary>已取消（PumpUntil 跳过）。</summary>
            bool Cancelled = false;
        };

        /// <summary>收集阶段的重排序记录。</summary>
        struct PendingFire final
        {
            /// <summary>触发时刻。</summary>
            Time::DateTime Fire;
            /// <summary>规则编号。</summary>
            SizeType Job;
        };

    public:
        /// <summary>构造桥接器。</summary>
        /// <param name="loop">微任务入队目标（派发/错误统计复用它；回调经
        /// loop 绑定的引擎派发）。</param>
        explicit ScriptCronBridge(ScriptEventLoop& loop)
            : loop_(loop)
        {
        }

        /// <summary>构造 <c>ScriptCronBridge</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ScriptCronBridge&amp;</c>。</param>
        ScriptCronBridge(const ScriptCronBridge&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ScriptCronBridge&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ScriptCronBridge& operator=(const ScriptCronBridge&) = delete;

        /// <summary>注册定时规则。</summary>
        /// <param name="cronText">5 或 6 段 Cron 表达式（非法抛异常）。</param>
        /// <param name="callback">到期时调用的脚本回调（必须可调用）。</param>
        /// <param name="startFrom">游标起点：只触发**严格晚于**它的时刻。</param>
        /// <param name="name">规则名（可为空）。</param>
        /// <returns>规则编号（CancelJob / LastFiredAt 用）。</returns>
        SizeType AddJob(StringView cronText, ScriptValue callback,
                        const Time::DateTime& startFrom, StringView name = StringView())
        {
            if (!callback.IsCallable())
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Cron job requires a callable callback.", "callback");
            }
            CronJob job;
            if (!Time::CronExpression::TryParse(cronText, job.Expression))
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Cron 表达式非法：段数须为 5 或 6，字段取值/范围/步长必须在允许区间内",
                    "cronText");
            }
            job.Callback = callback;
            job.LastFired = startFrom;
            job.Name = String(name.Data(), name.Length());
            jobs_.push_back(std::move(job));
            return jobs_.size() - 1;
        }

        /// <summary>取消规则（不再产生新触发；编号保持不变）。</summary>
        /// <param name="index">AddJob 返回的编号。</param>
        /// <returns>是否取消了活跃规则。</returns>
        bool CancelJob(SizeType index)
        {
            if (index >= jobs_.size() || jobs_[index].Cancelled)
            {
                return false;
            }
            jobs_[index].Cancelled = true;
            return true;
        }

        /// <summary>活跃规则数。</summary>
        [[nodiscard]] SizeType JobCount() const noexcept
        {
            return static_cast<SizeType>(jobs_.size());
        }

        /// <summary>规则名。</summary>
        [[nodiscard]] const String& NameAt(SizeType index) const noexcept
        {
            static const String empty;
            return index < jobs_.size() ? jobs_[index].Name : empty;
        }

        /// <summary>规则的游标时刻（最后实际触发；未触发过 = startFrom）。</summary>
        [[nodiscard]] const Time::DateTime& LastFiredAt(SizeType index) const noexcept
        {
            static const Time::DateTime epoch;
            return index < jobs_.size() ? jobs_[index].LastFired : epoch;
        }

        /// <summary>推进到 now：把每条规则 (LastFired, now] 内的全部到期时刻入队。</summary>
        /// <param name="now">当前时刻（含）。</param>
        /// <returns>入队的微任务数量（即触发次数）。</returns>
        /// <remarks>
        /// 入队顺序 = 按 (触发时刻, 规则编号) 升序；入队后调用方用
        /// ScriptEventLoop::Pump 实际派发（本方法只入队不派发，便于与其他
        /// 任务源合并推进）。单条规则单次调用最多补跑 1024 个时刻。
        /// </remarks>
        SizeType PumpUntil(const Time::DateTime& now)
        {
            std::vector<PendingFire> fires;
            constexpr SizeType kMaxFiresPerJobPerPump = 1024;
            for (SizeType i = 0; i < jobs_.size(); ++i)
            {
                CronJob& job = jobs_[i];
                if (job.Cancelled)
                {
                    continue;
                }
                Time::DateTime cursor = job.LastFired;
                SizeType expanded = 0;
                Time::DateTime lastFire;
                bool firedAny = false;
                while (expanded < kMaxFiresPerJobPerPump)
                {
                    Time::DateTime fire;
                    if (!job.Expression.TryGetNextAfter(cursor, fire) || fire > now)
                    {
                        break;
                    }
                    fires.push_back(PendingFire{ fire, i });
                    cursor = fire;
                    lastFire = fire;
                    firedAny = true;
                    ++expanded;
                }
                if (firedAny)
                {
                    job.LastFired = lastFire;
                }
            }
            std::sort(fires.begin(), fires.end(),
                      [](const PendingFire& left, const PendingFire& right)
                      {
                          if (left.Fire.Ticks() != right.Fire.Ticks())
                          {
                              return left.Fire.Ticks() < right.Fire.Ticks();
                          }
                          return left.Job < right.Job;
                      });
            for (const PendingFire& fire : fires)
            {
                const CronJob& job = jobs_[fire.Job];
                std::vector<ScriptValue> arguments;
                arguments.push_back(ScriptValue::Text(FormatFireText(fire.Fire)));
                arguments.push_back(ScriptValue::Number(
                    static_cast<Float64>(fire.Fire.Ticks())));
                loop_.QueueMicrotask(job.Callback, std::move(arguments));
            }
            return static_cast<SizeType>(fires.size());
        }

    private:
        /// <summary>触发时刻 → "YYYY-MM-DD HH:MM:SS" 文本。</summary>
        /// <param name="fire">触发时刻。</param>
        /// <returns>格式化文本。</returns>
        [[nodiscard]] static String FormatFireText(const Time::DateTime& fire)
        {
            char buffer[40];
            std::snprintf(buffer, sizeof(buffer), "%04d-%02u-%02u %02u:%02u:%02u",
                          static_cast<int>(fire.Year()),
                          static_cast<unsigned>(fire.Month()),
                          static_cast<unsigned>(fire.Day()),
                          static_cast<unsigned>(fire.Hour()),
                          static_cast<unsigned>(fire.Minute()),
                          static_cast<unsigned>(fire.Second()));
            return String(buffer);
        }

        /// <summary>微任务入队目标。</summary>
        ScriptEventLoop& loop_;
        /// <summary>全部规则（编号 = 下标；CancelJob 不移动元素）。</summary>
        std::vector<CronJob> jobs_;
    };
}  // namespace ASL::Scripting
