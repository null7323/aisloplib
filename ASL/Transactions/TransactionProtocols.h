#pragma once

// ============================================================================
//  ASL/Transactions/TransactionProtocols.h
//  分布式事务协议层的构件（纯逻辑，不连数据库、不建线程）
//
//  这一层补的是 Transactions.h / Saga.h 没有覆盖的部分：
//  --------------------------------------------------------------------------
//  * CompensationStack        ：把"做过的步骤"压栈，失败时按 LIFO 撤销。
//                                Saga 负责"正向执行 + 失败触发"，本类只负责
//                                "已登记动作的补偿顺序与失败计数"，两者互补。
//  * TwoPhaseCommitCoordinator：跨参与者的 2PC 协调者（投票 → 统一决策 →
//                                提交 / 回滚），与单进程内的 Environment
//                                Transaction 不是一回事。
//  * IdempotencyStore         ：幂等键表，把"至少一次投递"收敛成"恰好一次"。
//  * Outbox                   ：事务性发件箱，业务提交与消息投递解耦。
//  * TransactionLog           ：协议过程的可读日志容器（只追加、可拼串）。
//
//  共同约定
//  --------------------------------------------------------------------------
//  * header-only、PascalCase、除容器分配外不抛异常：失败一律用返回值 +
//    <c>String&amp; error</c> 报告，回调里抛出的异常在此被就地吞掉并折算为
//    "这一步失败"，不会穿出本层的接口。
//  * 时间一律由调用方以毫秒时间戳（<c>Int64</c>）传入，本层不读系统时钟，
//    便于测试与重放。
//  * 所有容器只在调用线程内使用，不做同步；需要并发时由调用方加锁。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../String.h"

#include <string>
#include <utility>

namespace ASL::Transactions
{
    // ========================================================================
    //  内部小工具
    // ========================================================================
    namespace ProtocolDetail
    {
        /// <summary>把整数转成 <c>String</c>，仅用于拼接诊断日志。</summary>
        /// <param name="value">要格式化的整数，含负数。</param>
        /// <returns>十进制文本，不带前导零与正号。</returns>
        [[nodiscard]] inline String Number(Int64 value)
        {
            return String::FromStd(std::to_string(value));
        }

        /// <summary>参与者名字的可读形式：空名字替换成占位符，避免日志出现空字段。</summary>
        /// <param name="name">调用方登记的参与者名字，允许为空。</param>
        /// <returns>非空文本：原名字，或 <c>&lt;unnamed&gt;</c>。</returns>
        [[nodiscard]] inline String Label(const String& name)
        {
            return name.IsEmpty() ? String("<unnamed>") : name;
        }
    }  // namespace ProtocolDetail

    // ========================================================================
    //  CompensationStack —— 补偿栈
    //
    //  语义
    //  ------------------------------------------------------------------------
    //  * 业务每完成一个不可回滚的副作用（扣款、发邮件、调第三方接口），就把
    //    与之对应的"反动作"压栈；事务失败时从栈顶开始按 LIFO 执行，因为后做
    //    的事通常依赖先做的事（先建的订单才能被取消，先扣的款才能被退）。
    //  * 补偿动作返回 true 表示撤销成功，返回 false 表示这次撤销没有生效。
    //    **失败不会中断后续补偿**：已经发生的副作用本来就已经无法自动回滚，
    //    再让剩余步骤留在半路，只会让不一致的范围更大；继续把能撤的都撤掉，
    //    再把失败次数交给上层做人工/重试干预，是唯一安全的方向。
    //  * 失败次数是累计值（跨多次 CompensateAll / CompensateTo 累加），只有
    //    Clear 才归零；这样上层可以在多轮补偿后一次性判断"是否需要人工介入"。
    //  * 被补偿过的项会从栈中弹出；补偿失败的项也弹出（已经尝试过，重复执行
    //    同一个补偿动作通常不安全），失败的事实由 FailedCount 记录。
    // ========================================================================
    /// <summary>类型 <c>CompensationStack</c>：职责与用法见下列公开成员。</summary>
    class CompensationStack final
    {
    private:
        /// <summary>栈中的一项：描述文本 + 补偿动作。</summary>
        struct Entry final
        {
            /// <summary>给日志与排障用的步骤描述，不参与任何判定。</summary>
            String Description;
            /// <summary>撤销该步骤副作用的动作；为空表示"无需补偿"。</summary>
            Delegate<bool()> Compensate;
        };

        /// <summary>从底到顶保存的补偿项，栈顶是最后压入的那一项。</summary>
        Collections::List<Entry> entries;
        /// <summary>补偿动作返回 false 或抛异常的累计次数。</summary>
        SizeType failedCount = 0;

        /// <summary>补偿下标不小于 <paramref name="lowerBound"/> 的所有项，从栈顶往下执行。</summary>
        /// <param name="lowerBound">保留区间的上界：小于它的项不参与本次补偿。</param>
        /// <returns>本次撤销成功的项数，不含被跳过的空动作。</returns>
        /// <remarks>
        /// 循环开始时先记录当时的深度，因此补偿动作里再 Push 的新项不会进入本轮，
        /// 否则一个"补偿失败就重新登记"的实现会变成死循环。每次调用前把动作
        /// 拷贝出来再移出容器，避免回调里 Push 触发缓冲区搬迁后引用悬垂。
        /// </remarks>
        SizeType CompensateRange(SizeType lowerBound)
        {
            SizeType successes = 0;
            SizeType index = entries.Count();
            while (index > lowerBound)
            {
                // 先取出动作：随后 RemoveAt 会析构这一项，而动作本身可能还会被调用
                Delegate<bool()> action = std::move(entries[index - 1].Compensate);
                entries.RemoveAt(static_cast<Int32>(index - 1));
                --index;

                if (!action)
                {
                    // 没有登记补偿动作：等同于"这一步无需撤销"，既不算成功也不算失败
                    continue;
                }

                bool undone = false;
                try
                {
                    undone = action();
                }
                catch (...)
                {
                    // 补偿动作抛异常与返回 false 同义：撤销没有生效
                    undone = false;
                }

                if (undone)
                {
                    ++successes;
                }
                else
                {
                    // 关键：这里只计数，不 return、不 break。已完成的正向副作用无法
                    // 自动回滚，中断补偿只会让更多步骤停在半路，状态更不可控。
                    ++failedCount;
                }
            }
            return successes;
        }

    public:
        /// <summary>压入一个补偿动作，它将在栈顶等待执行。</summary>
        /// <param name="description">步骤描述，只用于日志与人工排障，允许为空。</param>
        /// <param name="compensate">撤销动作；返回 true 表示撤销成功，允许为空（表示无需撤销）。</param>
        /// <remarks>压栈顺序即正向执行顺序，补偿时的执行顺序与之相反。</remarks>
        void Push(const String& description, Delegate<bool()> compensate)
        {
            Entry entry;
            entry.Description = description;
            entry.Compensate = std::move(compensate);
            entries.PushBack(std::move(entry));
        }

        /// <summary>从栈顶向下依次执行全部补偿动作，直到栈被清空。</summary>
        /// <returns>撤销成功的项数；失败的项只计入 FailedCount，不计入返回值。</returns>
        /// <remarks>
        /// 某一项失败后仍继续补偿其余项，这是本类的核心约定：正向副作用已经落下，
        /// 停下来只会扩大不一致的范围。调用方应结合 FailedCount 判断是否需要人工介入。
        /// </remarks>
        SizeType CompensateAll()
        {
            return CompensateRange(0);
        }

        /// <summary>只补偿栈中较新的部分，保留栈底 <paramref name="depth"/> 项不撤销。</summary>
        /// <param name="depth">保留的深度：下标小于它的项留在栈里，深度大于等于当前深度时不做任何事。</param>
        /// <returns>撤销成功的项数。</returns>
        /// <remarks>
        /// 用于"部分回退"（例如只撤销本次请求新增的步骤，而保留事务开始前就存在的
        /// 步骤），失败处理与 CompensateAll 完全一致：继续、计数、不中断。
        /// </remarks>
        SizeType CompensateTo(SizeType depth)
        {
            if (depth >= entries.Count())
            {
                return 0;
            }
            return CompensateRange(depth);
        }

        /// <summary>当前栈深度，即尚未补偿的项数。</summary>
        /// <returns>区间 [0, 已压入项数] 内的计数。</returns>
        [[nodiscard]] SizeType Depth() const noexcept
        {
            return entries.Count();
        }

        /// <summary>累计补偿失败次数，跨多次补偿调用累加。</summary>
        /// <returns>返回 false 或抛异常的补偿动作总数；只由 Clear 归零。</returns>
        [[nodiscard]] SizeType FailedCount() const noexcept
        {
            return failedCount;
        }

        /// <summary>按压栈顺序（从底到顶）导出描述文本，供日志或断言使用。</summary>
        /// <returns>与当前栈深度等长的新列表；没有描述时对应位置是空串。</returns>
        [[nodiscard]] Collections::List<String> Descriptions() const
        {
            Collections::List<String> result;
            result.Reserve(entries.Count());
            const SizeType entriesCount = entries.Count();
            for (SizeType index = 0; index < entriesCount; ++index)
            {
                result.PushBack(entries[index].Description);
            }
            return result;
        }

        /// <summary>丢弃全部补偿项并把失败计数归零，回到刚构造的状态。</summary>
        /// <remarks>不执行任何补偿动作；已登记的撤销机会就此放弃，请确认确实不再需要。</remarks>
        void Clear() noexcept
        {
            entries.Clear();
            failedCount = 0;
        }
    };

    // ========================================================================
    //  TwoPhaseCommitCoordinator —— 两阶段提交协调者
    //
    //  真实语义（照做，不做简化）
    //  ------------------------------------------------------------------------
    //  第一阶段（投票）：逐个询问参与者"能否提交"，收集 Commit / Abort /
    //    ReadOnly 三种票。**必须等所有票到齐才做决策**：边投票边提交会导致
    //    后面的否决票无处生效，事务再也不可能原子。
    //  决策：只要有一票 Abort，整体方向就是回滚；否则整体提交。
    //  第二阶段（执行）：
    //    * 提交方向：向所有投 Commit 的参与者发 Commit 指令；ReadOnly 参与者
    //      本来就没有要落盘的东西，收不到 Commit，但仍算这次提交成功的一部分
    //      （它已经用投票承诺过自己不阻塞事务）。
    //    * 回滚方向：向**全部**参与者（包括投 ReadOnly 的）发 Rollback，因为
    //      每个参与者都可能持有锁或预写日志，必须显式释放。
    //
    //  提交阶段失败为什么是 InDoubt 而不是 Aborted
    //  ------------------------------------------------------------------------
    //  一旦某个参与者已经提交，它的修改就永久生效了，任何后续 Rollback 都
    //  撤不回来（提交不是可逆操作）。此时事务既不能算成功（有参与者没提交），
    //  也不能回滚（有参与者已经提交），唯一诚实的结论是"结果未知"，交由人工
    //  或对账程序按日志补偿。因此这时**不调用任何 Rollback**，只把失败参与者
    //  记进日志与 error。
    // ========================================================================
    /// <summary>类型 <c>ParticipantVote</c>：职责与用法见下列公开成员。</summary>
    enum class ParticipantVote : UInt8
    {
        /// <summary>参与者确认已把修改写入持久化日志，随时可以提交。</summary>
        Commit = 0,
        /// <summary>参与者无法提交（约束冲突、资源不足等），协调者必须整体回滚。</summary>
        Abort = 1,
        /// <summary>参与者确认自己没有产生任何需要提交的修改，可跳过第二阶段。</summary>
        ReadOnly = 2
    };

    /// <summary>类型 <c>CoordinatorState</c>：职责与用法见下列公开成员。</summary>
    enum class CoordinatorState : UInt8
    {
        /// <summary>尚未开始，或已被 Reset 恢复到可执行状态。</summary>
        Init = 0,
        /// <summary>第一阶段进行中：正在收集投票，尚未做出任何决策。</summary>
        Preparing = 1,
        /// <summary>投票已收齐且方向为提交，即将下发 Commit 指令。</summary>
        Prepared = 2,
        /// <summary>第二阶段进行中：正在向各参与者下发 Commit。</summary>
        Committing = 3,
        /// <summary>所有需要提交的参与者都确认成功，事务原子生效。</summary>
        Committed = 4,
        /// <summary>第二阶段进行中：正在向各参与者下发 Rollback。</summary>
        Aborting = 5,
        /// <summary>回滚指令已下发完毕，事务未生效。</summary>
        Aborted = 6,
        /// <summary>提交阶段出现失败：部分参与者已提交、部分没有，结果未知且不可回滚。</summary>
        InDoubt = 7
    };

    /// <summary>一个 2PC 参与者：三个回调分别对应两个阶段的三条指令。</summary>
    struct Participant final
    {
        /// <summary>参与者名字，用于日志、决策表与错误信息；允许为空（日志显示为占位符）。</summary>
        String Name;
        /// <summary>第一阶段回调：返回本参与者的投票，不允许有副作用地提前提交。</summary>
        Delegate<ParticipantVote()> Prepare;
        /// <summary>第二阶段提交回调：返回 true 表示修改已生效；仅在投票为 Commit 时被调用。</summary>
        Delegate<bool()> Commit;
        /// <summary>第二阶段回滚回调：返回 true 表示撤销干净；投票为 Abort 时对全体调用。</summary>
        Delegate<bool()> Rollback;
    };

    /// <summary>协调多个参与者完成两阶段提交，并如实记录每一步决策。</summary>
    class TwoPhaseCommitCoordinator final
    {
    private:
        /// <summary>按登记顺序保存的参与者，决策表与它一一对应。</summary>
        Collections::List<Participant> participants;
        /// <summary>每个参与者的投票结果，形如 <c>name=Commit</c>。</summary>
        Collections::List<String> decisions;
        /// <summary>当前所处阶段；Execute 只在 Init 状态可进入。</summary>
        CoordinatorState state = CoordinatorState::Init;

        /// <summary>投票枚举的可读名，用于日志与决策表。</summary>
        /// <param name="vote">参与者的投票。</param>
        /// <returns>固定为 Commit、Abort、ReadOnly 三者之一。</returns>
        [[nodiscard]] static String VoteText(ParticipantVote vote)
        {
            switch (vote)
            {
            case ParticipantVote::Commit:
                return String("Commit");
            case ParticipantVote::ReadOnly:
                return String("ReadOnly");
            case ParticipantVote::Abort:
            default:
                return String("Abort");
            }
        }

        /// <summary>拼一段"名字 + 等号 + 取值"的日志文本，避免在调用点重复拼接。</summary>
        /// <param name="name">参与者名字（调用方已做过占位处理）。</param>
        /// <param name="value">取值文本。</param>
        /// <returns>形如 <c>db-primary=Commit</c> 的新字符串。</returns>
        [[nodiscard]] static String Pair(const String& name, const String& value)
        {
            String text = name;
            text += String("=");
            text += value;
            return text;
        }

        /// <summary>调用回滚回调并把结果折算成布尔，异常视作失败。</summary>
        /// <param name="participant">目标参与者。</param>
        /// <returns>回调返回 true 时为 true；回调为空或抛异常时为 false。</returns>
        [[nodiscard]] static bool InvokeRollback(const Participant& participant)
        {
            if (!participant.Rollback)
            {
                return false;
            }
            try
            {
                return participant.Rollback();
            }
            catch (...)
            {
                return false;
            }
        }

        /// <summary>调用提交回调并把结果折算成布尔，异常视作失败。</summary>
        /// <param name="participant">目标参与者。</param>
        /// <returns>回调返回 true 时为 true；回调为空或抛异常时为 false。</returns>
        [[nodiscard]] static bool InvokeCommit(const Participant& participant)
        {
            if (!participant.Commit)
            {
                return false;
            }
            try
            {
                return participant.Commit();
            }
            catch (...)
            {
                return false;
            }
        }

    public:
        /// <summary>登记一个参与者，登记顺序决定投票与下发的顺序。</summary>
        /// <param name="participant">参与者定义（三个回调按值拷贝进来）。</param>
        /// <remarks>
        /// 重复登记同名参与者不会被去重：名字只用于诊断，不承担唯一标识的职责。
        /// </remarks>
        void AddParticipant(const Participant& participant)
        {
            participants.PushBack(participant);
        }

        /// <summary>执行完整的两阶段提交，并把过程逐条写入日志。</summary>
        /// <param name="log">调用方提供的日志容器，本方法只在尾部追加，不清空已有内容。</param>
        /// <param name="error">失败原因；成功时被清空。提交阶段失败时其中包含失败的参与者名字。</param>
        /// <returns>事务整体提交成功时为 true；任何回滚或结果未知的情况都返回 false。</returns>
        /// <remarks>
        /// 状态迁移：Init → Preparing → Prepared → Committing → Committed，
        /// 或 Init → Preparing → Aborting → Aborted，
        /// 或 Init → Preparing → Prepared → Committing → InDoubt。
        /// 已执行过的协调者再次调用会直接失败，必须先 Reset 才能复用。
        /// 没有任何参与者时视作空事务直接提交成功，日志会记一条说明。
        /// </remarks>
        bool Execute(Collections::List<String>& log, String& error)
        {
            error = String();

            if (state != CoordinatorState::Init)
            {
                error = String(
                    "TwoPhaseCommitCoordinator::Execute requires the Init state; "
                    "call Reset() before running it again.");
                return false;
            }

            log.PushBack(String("2pc: begin"));

            if (participants.Count() == 0)
            {
                // 空事务：没有参与者需要协调，提交是平凡成立的
                state = CoordinatorState::Committed;
                log.PushBack(String("2pc: no participants, commit trivially"));
                return true;
            }

            decisions.Clear();
            state = CoordinatorState::Preparing;

            String begin = String("2pc: participants=");
            begin += ProtocolDetail::Number(static_cast<Int64>(participants.Count()));
            log.PushBack(std::move(begin));

            // ---- 第一阶段：只投票，不提交 ----------------------------------
            Collections::List<ParticipantVote> votes;
            votes.Reserve(participants.Count());

            bool abortRequested = false;
            String abortSource;

            for (SizeType index = 0; index < participants.Count(); ++index)
            {
                const Participant& participant = participants[index];
                const String label = ProtocolDetail::Label(participant.Name);

                ParticipantVote vote = ParticipantVote::Abort;
                if (!participant.Prepare)
                {
                    // 没有 Prepare 回调就无法确认它是否写好日志，按否决处理最安全
                    vote = ParticipantVote::Abort;
                }
                else
                {
                    try
                    {
                        vote = participant.Prepare();
                    }
                    catch (...)
                    {
                        // 准备阶段抛异常等价于投否决票，异常不外泄
                        vote = ParticipantVote::Abort;
                    }
                }

                votes.PushBack(vote);
                decisions.PushBack(Pair(label, VoteText(vote)));

                String line = String("2pc: prepare ");
                line += label;
                line += String(" -> ");
                line += VoteText(vote);
                log.PushBack(std::move(line));

                if (vote == ParticipantVote::Abort && !abortRequested)
                {
                    // 只记录第一个否决者作为 error 的主语，后续票仍然收完
                    abortRequested = true;
                    abortSource = label;
                }
            }

            // ---- 统一决策：所有票到齐后才知道方向 --------------------------
            if (abortRequested)
            {
                state = CoordinatorState::Aborting;
                log.PushBack(String("2pc: decision abort"));

                String rollbackFailures;
                for (SizeType index = 0; index < participants.Count(); ++index)
                {
                    const String label = ProtocolDetail::Label(participants[index].Name);
                    const bool undone = InvokeRollback(participants[index]);

                    String line = String("2pc: rollback ");
                    line += label;
                    line += undone ? String(" -> ok") : String(" -> FAILED");
                    log.PushBack(std::move(line));

                    if (!undone)
                    {
                        // 回滚失败也要继续通知其余参与者，先把它们手里的锁放掉
                        if (!rollbackFailures.IsEmpty())
                        {
                            rollbackFailures += String(", ");
                        }
                        rollbackFailures += label;
                    }
                }

                state = CoordinatorState::Aborted;

                String reason = String("transaction aborted: participant ");
                reason += abortSource;
                reason += String(" voted Abort");
                if (!rollbackFailures.IsEmpty())
                {
                    reason += String("; rollback failed for ");
                    reason += rollbackFailures;
                    reason += String(" (manual cleanup required)");
                }
                error = std::move(reason);
                return false;
            }

            // ---- 第二阶段：提交 --------------------------------------------
            state = CoordinatorState::Prepared;
            log.PushBack(String("2pc: decision commit"));
            state = CoordinatorState::Committing;

            String commitFailures;
            for (SizeType index = 0; index < participants.Count(); ++index)
            {
                if (votes[index] == ParticipantVote::ReadOnly)
                {
                    // 只读参与者没有需要落盘的修改：跳过提交，但仍属于成功的整体
                    String line = String("2pc: commit ");
                    line += ProtocolDetail::Label(participants[index].Name);
                    line += String(" skipped (read only)");
                    log.PushBack(std::move(line));
                    continue;
                }

                const bool committed = InvokeCommit(participants[index]);
                const String label = ProtocolDetail::Label(participants[index].Name);

                String line = String("2pc: commit ");
                line += label;
                line += committed ? String(" -> ok") : String(" -> FAILED");
                log.PushBack(std::move(line));

                if (!committed)
                {
                    if (!commitFailures.IsEmpty())
                    {
                        commitFailures += String(", ");
                    }
                    commitFailures += label;
                }
            }

            if (!commitFailures.IsEmpty())
            {
                // 这里绝不回滚：已提交的参与者无法撤销，回滚只会制造更多错误状态。
                // 剩余参与者仍然收到 Commit，否则它们会一直持锁等待协调者。
                state = CoordinatorState::InDoubt;
                log.PushBack(String("2pc: in doubt, no rollback is possible"));

                String reason = String("two-phase commit is in doubt: ");
                reason += commitFailures;
                reason += String(
                    " failed in the commit phase; already committed participants "
                    "cannot be rolled back, manual reconciliation is required");
                error = std::move(reason);
                return false;
            }

            state = CoordinatorState::Committed;
            log.PushBack(String("2pc: committed"));
            return true;
        }

        /// <summary>当前所处的协议阶段。</summary>
        /// <returns>提交成功后为 Committed；回滚后为 Aborted；提交阶段失败后为 InDoubt。</returns>
        [[nodiscard]] CoordinatorState State() const noexcept
        {
            return state;
        }

        /// <summary>导出本次执行中各参与者的投票，形如 <c>name=Commit</c>。</summary>
        /// <returns>与参与者登记顺序一致的字符串列表；未执行过时为空。</returns>
        /// <remarks>
        /// 记录的是第一阶段收到的票，也就是这次事务的"决策依据"，不会因为第二阶段
        /// 的执行结果而改写；第二阶段是否成功要看 State 与日志。
        /// </remarks>
        [[nodiscard]] Collections::List<String> Decisions() const
        {
            return decisions;
        }

        /// <summary>已登记的参与者数量。</summary>
        /// <returns>参与者列表的长度。</returns>
        [[nodiscard]] SizeType ParticipantCount() const noexcept
        {
            return participants.Count();
        }

        /// <summary>把协调者恢复到可以再次执行的 Init 状态。</summary>
        /// <remarks>
        /// 只清空状态与决策记录，**保留参与者登记**，便于对同一组参与者重跑；
        /// 若确实想换人，请另建一个协调者对象。日志是调用方持有的，不在此清空。
        /// </remarks>
        void Reset() noexcept
        {
            decisions.Clear();
            state = CoordinatorState::Init;
        }
    };

    // ========================================================================
    //  IdempotencyStore —— 幂等键表
    //
    //  解决的问题
    //  ------------------------------------------------------------------------
    //  消息队列是"至少一次"投递，网络超时会让调用方重发同一个请求。要把它收敛
    //  成"恰好一次"，就得给每次请求一个幂等键，把首次执行的**结果**记下来：重复
    //  请求不再执行业务逻辑，直接回放上次的结果，连返回值都保持一致。
    //
    //  语义
    //  ------------------------------------------------------------------------
    //  * 记录可以带 TTL（生存期），过期即视为未执行过；过期项在读取时顺手清除，
    //    不需要后台清理线程；TTL 为 0 表示永不过期。
    //  * 只有执行成功的结果才写入记录：执行失败必须允许客户端重试，否则一个临时
    //    故障会被永久固化成"该键的最终答案"。
    //  * 命中计数（HitCount）是累计值，用于观察幂等拦截的比例。
    // ========================================================================
    /// <summary>一条幂等记录：键、首次结果与有效期。</summary>
    struct IdempotencyRecord
    {
        /// <summary>幂等键，由调用方保证业务上唯一（如订单号 + 操作名）。</summary>
        String Key;
        /// <summary>首次执行成功时序列化下来的结果，重放时原样返回。</summary>
        String Result;
        /// <summary>写入该记录的时刻（毫秒时间戳），由调用方传入。</summary>
        Int64 CreatedAtMs = 0;
        /// <summary>失效时刻（毫秒时间戳）；0 表示永不过期。</summary>
        Int64 ExpiresAtMs = 0;
    };

    /// <summary>带 TTL 的幂等键表，支持"执行一次"语义。</summary>
    class IdempotencyStore final
    {
    private:
        /// <summary>按写入顺序保存的记录；查找为线性扫描（键的数量通常在千级以内）。</summary>
        Collections::List<IdempotencyRecord> records;
        /// <summary>累计命中次数，包含 TryGet 命中与 ExecuteOnce 回放。</summary>
        UInt64 hitCount = 0;

        /// <summary>按幂等键查找下标。</summary>
        /// <param name="key">要查找的键，不为空。</param>
        /// <returns>记录下标；不存在时返回 -1。</returns>
        [[nodiscard]] Int32 IndexOfKey(const String& key) const
        {
            const SizeType recordsCount = records.Count();
            for (SizeType index = 0; index < recordsCount; ++index)
            {
                if (records[index].Key == key)
                {
                    return static_cast<Int32>(index);
                }
            }
            return -1;
        }

        /// <summary>判断一条记录在给定时刻是否已失效。</summary>
        /// <param name="record">待判断的记录。</param>
        /// <param name="nowMs">当前时刻的毫秒时间戳。</param>
        /// <returns>配置了 TTL 且已经到点时为 true；永不过期的记录恒为 false。</returns>
        [[nodiscard]] static bool IsExpired(const IdempotencyRecord& record, Int64 nowMs) noexcept
        {
            return record.ExpiresAtMs != 0 && nowMs >= record.ExpiresAtMs;
        }

    public:
        /// <summary>写入或覆盖一条幂等记录。</summary>
        /// <param name="key">幂等键；为空时拒绝写入。</param>
        /// <param name="result">首次执行成功的结果，重放时原样返回。</param>
        /// <param name="nowMs">当前时刻的毫秒时间戳，作为记录的生效时刻。</param>
        /// <param name="ttlMs">生存期（毫秒）；0 或不大于 0 表示永不过期。</param>
        /// <returns>写入成功返回 true；键为空返回 false 且不做任何修改。</returns>
        /// <remarks>
        /// 键已存在时按"后写覆盖"处理：结果与有效期都更新，生效时刻取本次 nowMs。
        /// 覆盖不会让旧记录先过期，因此可以用于主动刷新缓存结果。
        /// </remarks>
        bool Remember(const String& key, const String& result, Int64 nowMs, Int64 ttlMs = 0)
        {
            if (key.IsEmpty())
            {
                return false;
            }

            const Int64 expiresAt = ttlMs > 0 ? nowMs + ttlMs : 0;
            const Int32 existing = IndexOfKey(key);
            if (existing >= 0)
            {
                IdempotencyRecord& record = records[static_cast<SizeType>(existing)];
                record.Result = result;
                record.CreatedAtMs = nowMs;
                record.ExpiresAtMs = expiresAt;
                return true;
            }

            IdempotencyRecord record;
            record.Key = key;
            record.Result = result;
            record.CreatedAtMs = nowMs;
            record.ExpiresAtMs = expiresAt;
            records.PushBack(std::move(record));
            return true;
        }

        /// <summary>查询幂等键对应的历史结果。</summary>
        /// <param name="key">幂等键；为空时直接判定未命中。</param>
        /// <param name="nowMs">当前时刻的毫秒时间戳，用于判定是否过期。</param>
        /// <param name="result">命中时写入历史结果；未命中时保持不变。</param>
        /// <returns>命中且未过期返回 true；未命中或已过期返回 false。</returns>
        /// <remarks>
        /// 过期项在本次查询中就地删除，这样表不会随着时间推移无限增长；删除之后
        /// 该键再次出现时会被当作首次执行。
        /// </remarks>
        bool TryGet(const String& key, Int64 nowMs, String& result)
        {
            if (key.IsEmpty())
            {
                return false;
            }

            const Int32 index = IndexOfKey(key);
            if (index < 0)
            {
                return false;
            }

            const IdempotencyRecord& record = records[static_cast<SizeType>(index)];
            if (IsExpired(record, nowMs))
            {
                records.RemoveAt(index);
                return false;
            }

            result = record.Result;
            ++hitCount;
            return true;
        }

        /// <summary>执行一次：命中缓存直接回放结果，未命中才调用业务动作并记住结果。</summary>
        /// <param name="key">幂等键；为空时直接失败，不调用业务动作。</param>
        /// <param name="nowMs">当前时刻的毫秒时间戳。</param>
        /// <param name="ttlMs">写入记录的生存期；0 表示永不过期。</param>
        /// <param name="execute">业务动作，返回 true 表示执行成功并把结果写进参数。</param>
        /// <param name="result">输出：缓存回放的结果，或本次执行产生的结果。</param>
        /// <param name="wasCached">输出：本次是否走了缓存回放（true 表示业务动作未被调用）。</param>
        /// <returns>最终拿到可用结果时为 true；业务动作失败或键无效时为 false。</returns>
        /// <remarks>
        /// 业务动作返回 false 或抛异常时**不写记录**，因此同样的键可以立即重试，
        /// 不会把一次临时故障变成永久结论。此时 result 保持调用前的内容不变。
        /// </remarks>
        bool ExecuteOnce(const String& key, Int64 nowMs, Int64 ttlMs,
                         Delegate<bool(String&)> execute, String& result, bool& wasCached)
        {
            wasCached = false;
            if (key.IsEmpty())
            {
                return false;
            }

            if (TryGet(key, nowMs, result))
            {
                wasCached = true;
                return true;
            }

            if (!execute)
            {
                return false;
            }

            // 先写局部变量：执行失败时不能污染调用方的 result
            String produced;
            bool succeeded = false;
            try
            {
                succeeded = execute(produced);
            }
            catch (...)
            {
                // 业务动作抛异常按失败处理，异常不外泄，键保持"未执行"
                succeeded = false;
            }

            if (!succeeded)
            {
                return false;
            }

            // 记录失败（只可能是键为空，上面已排除）不影响本次结果的可用性
            Remember(key, produced, nowMs, ttlMs);
            result = std::move(produced);
            return true;
        }

        /// <summary>删除一个幂等键，让它下次被当作首次执行。</summary>
        /// <param name="key">要删除的键。</param>
        /// <returns>确实删除了一条记录时为 true；键为空或不存在时为 false。</returns>
        bool Remove(const String& key)
        {
            if (key.IsEmpty())
            {
                return false;
            }
            const Int32 index = IndexOfKey(key);
            if (index < 0)
            {
                return false;
            }
            records.RemoveAt(index);
            return true;
        }

        /// <summary>当前保存的记录条数，含尚未被清理的过期项。</summary>
        /// <returns>记录数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return records.Count();
        }

        /// <summary>累计命中次数，用于观察重复请求的比例。</summary>
        /// <returns>命中总次数；只由 Clear 归零。</returns>
        [[nodiscard]] UInt64 HitCount() const noexcept
        {
            return hitCount;
        }

        /// <summary>批量清除已过期的记录。</summary>
        /// <param name="nowMs">当前时刻的毫秒时间戳。</param>
        /// <returns>本次删除的记录条数。</returns>
        /// <remarks>命中计数不受影响；永不过期的记录永远不会被这里删除。</remarks>
        SizeType PurgeExpired(Int64 nowMs)
        {
            SizeType removed = 0;
            SizeType index = 0;
            while (index < records.Count())
            {
                if (IsExpired(records[index], nowMs))
                {
                    records.RemoveAt(static_cast<Int32>(index));
                    ++removed;
                    continue;
                }
                ++index;
            }
            return removed;
        }

        /// <summary>清空全部记录并把命中计数归零。</summary>
        /// <remarks>清空后所有键都会被当作首次执行，请确认确实不再需要幂等保护。</remarks>
        void Clear() noexcept
        {
            records.Clear();
            hitCount = 0;
        }
    };

    // ========================================================================
    //  Outbox —— 事务性发件箱
    //
    //  为什么需要它
    //  ------------------------------------------------------------------------
    //  业务数据与消息不可能在同一个本地事务里原子提交：先写库再发消息，发消息
    //  失败就丢消息；先发消息再写库，写库失败就发出去了不存在的事件。Outbox 的
    //  做法是把"要发的消息"当成一张普通表，和业务数据在同一个事务里插入，然后
    //  由独立的后台任务把这张表扫出来投递——插入与业务提交同生共死，投递则
    //  可以失败重试。
    //
    //  因此 Enqueue 必须足够轻：它只做内存入队，不做任何 IO，也不检查下游是否
    //  可达，好让调用方把它放进"业务提交"的同一临界区。
    // ========================================================================
    /// <summary>类型 <c>OutboxStatus</c>：职责与用法见下列公开成员。</summary>
    enum class OutboxStatus : UInt8
    {
        /// <summary>已入队、等待投递；DispatchPending 只会处理这一状态。</summary>
        Pending = 0,
        /// <summary>投递方确认下游已接收；终态，不会被重试。</summary>
        Dispatched = 1,
        /// <summary>投递失败；保留错误与尝试次数，等待 Retry 重新排队或人工处理。</summary>
        Failed = 2
    };

    /// <summary>一条待投递消息，同时承担"投递状态"的持久化形态。</summary>
    struct OutboxMessage
    {
        /// <summary>出站编号，由 Enqueue 单调递增分配，从 1 开始；0 表示未分配。</summary>
        UInt64 Id = 0;
        /// <summary>消息主题（下游路由键），允许为空但通常应当有意义。</summary>
        String Topic;
        /// <summary>消息体，序列化后的文本；本层不解释其内容。</summary>
        String Payload;
        /// <summary>当前投递状态。</summary>
        OutboxStatus Status = OutboxStatus::Pending;
        /// <summary>入队时刻的毫秒时间戳，供超时判定与排查乱序。</summary>
        Int64 CreatedAtMs = 0;
        /// <summary>已经失败的投递尝试次数；成功投递不会清零，便于观察重试过程。</summary>
        UInt32 Attempts = 0;
        /// <summary>最后一次失败的原因文本，成功投递后清空。</summary>
        String LastError;
    };

    /// <summary>事务性发件箱：入队零 IO，投递与重试分离。</summary>
    class Outbox final
    {
    private:
        /// <summary>按入队顺序保存的消息，编号与下标无关。</summary>
        Collections::List<OutboxMessage> messages;
        /// <summary>下一个可用的出站编号；Clear 后从 1 重新开始。</summary>
        UInt64 nextId = 0;

    public:
        /// <summary>把一条消息追加到发件箱。</summary>
        /// <param name="topic">消息主题，供下游路由；为空时拒绝入队。</param>
        /// <param name="payload">消息体，按值拷贝保存。</param>
        /// <param name="nowMs">入队时刻的毫秒时间戳，写入 CreatedAtMs。</param>
        /// <returns>新消息的出站编号（从 1 开始递增）；主题为空时返回 0 且不入队。</returns>
        /// <remarks>
        /// 本方法不做任何 IO，也不检查下游是否可达，因此可以安全地放在业务事务
        /// 提交的同一临界区里：只要业务提交了，消息就必然已在箱中。
        /// </remarks>
        UInt64 Enqueue(const String& topic, const String& payload, Int64 nowMs)
        {
            if (topic.IsEmpty())
            {
                return 0;
            }

            ++nextId;
            OutboxMessage message;
            message.Id = nextId;
            message.Topic = topic;
            message.Payload = payload;
            message.Status = OutboxStatus::Pending;
            message.CreatedAtMs = nowMs;
            messages.PushBack(std::move(message));
            return nextId;
        }

        /// <summary>把处于 Pending 的消息依次交给投递回调。</summary>
        /// <param name="dispatch">投递回调；第一个参数是消息只读副本，第二个参数用于写回失败原因。</param>
        /// <param name="maxMessages">本次最多尝试的消息条数；0 表示不限制（处理全部 Pending）。</param>
        /// <param name="error">回调抛异常时写入的说明；业务性失败走消息自身的 LastError。</param>
        /// <returns>本次投递成功的条数；失败条数等于尝试数减去返回值。</returns>
        /// <remarks>
        /// 回调返回 true 记为 Dispatched 并清空 LastError；返回 false 记为 Failed、
        /// Attempts 加一并保存原因，交由 Retry 重新排队。投递回调**不应**调用
        /// Enqueue：本方法按快照遍历，新增消息不会进入本轮。
        /// </remarks>
        SizeType DispatchPending(Delegate<bool(const OutboxMessage&, String&)> dispatch,
                                 SizeType maxMessages, String& error)
        {
            error = String();
            if (!dispatch)
            {
                error = String("Outbox::DispatchPending requires a dispatch callback.");
                return 0;
            }

            const SizeType snapshot = messages.Count();
            const SizeType limit = maxMessages == 0 ? snapshot : maxMessages;

            SizeType dispatched = 0;
            SizeType attempts = 0;
            for (SizeType index = 0; index < snapshot && attempts < limit; ++index)
            {
                if (messages[index].Status != OutboxStatus::Pending)
                {
                    continue;
                }

                ++attempts;
                // 传副本：回调里若再次操作本容器，引用不会悬垂
                const OutboxMessage current = messages[index];

                String detail;
                bool delivered = false;
                try
                {
                    delivered = dispatch(current, detail);
                }
                catch (...)
                {
                    delivered = false;
                    detail = String("dispatch callback threw an exception");
                    error = String("Outbox::DispatchPending: dispatch callback threw for message ");
                    error += ProtocolDetail::Number(static_cast<Int64>(current.Id));
                }

                if (delivered)
                {
                    messages[index].Status = OutboxStatus::Dispatched;
                    messages[index].LastError = String();
                    ++dispatched;
                }
                else
                {
                    // 失败不是终止条件：其余消息照常投递，成功的照样落成终态
                    messages[index].Status = OutboxStatus::Failed;
                    ++messages[index].Attempts;
                    messages[index].LastError = detail;
                }
            }
            return dispatched;
        }

        /// <summary>把还可以重试的失败消息重新排回 Pending。</summary>
        /// <param name="maxMessages">本次最多重置的条数；0 表示不限制。</param>
        /// <param name="maxAttempts">允许的总尝试次数上界：Attempts 已经达到它的消息不再重置。</param>
        /// <returns>实际被重置回 Pending 的条数。</returns>
        /// <remarks>
        /// 保留 LastError 作为上次失败的诊断线索，下一次投递失败会覆盖它；
        /// 达到 maxAttempts 的消息停在 Failed，需要人工或死信流程处理。
        /// </remarks>
        SizeType Retry(SizeType maxMessages, UInt32 maxAttempts)
        {
            const SizeType snapshot = messages.Count();
            const SizeType limit = maxMessages == 0 ? snapshot : maxMessages;

            SizeType reset = 0;
            for (SizeType index = 0; index < snapshot && reset < limit; ++index)
            {
                if (messages[index].Status != OutboxStatus::Failed)
                {
                    continue;
                }
                if (messages[index].Attempts >= maxAttempts)
                {
                    continue;
                }
                messages[index].Status = OutboxStatus::Pending;
                ++reset;
            }
            return reset;
        }

        /// <summary>按状态导出消息副本，供监控或重放使用。</summary>
        /// <param name="status">要筛选的状态。</param>
        /// <returns>保持入队顺序的消息副本；没有匹配项时返回空列表。</returns>
        [[nodiscard]] Collections::List<OutboxMessage> Messages(OutboxStatus status) const
        {
            Collections::List<OutboxMessage> result;
            const SizeType messagesCount = messages.Count();
            for (SizeType index = 0; index < messagesCount; ++index)
            {
                if (messages[index].Status == status)
                {
                    result.PushBack(messages[index]);
                }
            }
            return result;
        }

        /// <summary>统计某个状态下的消息条数。</summary>
        /// <param name="status">要统计的状态。</param>
        /// <returns>匹配的消息数量。</returns>
        [[nodiscard]] SizeType Count(OutboxStatus status) const
        {
            SizeType total = 0;
            const SizeType messagesCount = messages.Count();
            for (SizeType index = 0; index < messagesCount; ++index)
            {
                if (messages[index].Status == status)
                {
                    ++total;
                }
            }
            return total;
        }

        /// <summary>丢弃全部消息并把出站编号归零。</summary>
        /// <remarks>
        /// 这是内存实现的"清空表"，只应在测试或明确放弃这些消息时调用；编号重新
        /// 从 1 开始，外部若已按编号做过记录，需要自行处理编号复用。
        /// </remarks>
        void Clear() noexcept
        {
            messages.Clear();
            nextId = 0;
        }
    };

    // ========================================================================
    //  TransactionLog —— 协议日志
    //
    //  只做"追加 + 读取 + 拼串"，不做格式化、不做落盘：协调者在关键决策点写入
    //  一行文本，出问题时按行回放就能还原"谁在什么时候因为什么做了什么决定"。
    // ========================================================================
    /// <summary>按追加顺序保存协议日志行，供回放与断言。</summary>
    class TransactionLog final
    {
    private:
        /// <summary>日志行，索引即写入顺序。</summary>
        Collections::List<String> entries;

    public:
        /// <summary>追加一行日志，不做去重也不做换行处理。</summary>
        /// <param name="entry">日志内容；允许为空行，允许自带换行。</param>
        void Append(const String& entry)
        {
            entries.PushBack(entry);
        }

        /// <summary>只读访问全部日志行，索引顺序即写入顺序。</summary>
        /// <returns>内部容器的常量引用，生命周期与本对象相同；后续 Append 可能使其失效。</returns>
        [[nodiscard]] const Collections::List<String>& Entries() const noexcept
        {
            return entries;
        }

        /// <summary>日志行数。</summary>
        /// <returns>已经追加的行数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }

        /// <summary>把全部日志行用分隔符连接成一段文本。</summary>
        /// <param name="separator">行间分隔符，默认换行；允许为空串。</param>
        /// <returns>连接后的新字符串；没有日志时返回空串。</returns>
        [[nodiscard]] String Join(const String& separator = String("\n")) const
        {
            String joined;
            const SizeType entriesCount = entries.Count();
            for (SizeType index = 0; index < entriesCount; ++index)
            {
                if (index > 0)
                {
                    joined += separator;
                }
                joined += entries[index];
            }
            return joined;
        }

        /// <summary>清空日志，回到零行状态。</summary>
        void Clear() noexcept
        {
            entries.Clear();
        }
    };

}  // namespace ASL::Transactions
