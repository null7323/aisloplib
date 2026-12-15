#pragma once

// ============================================================================
//  ASL/ComponentModel/CommandStack.h
//  撤销/重做命令栈：执行 / 撤销 / 重做 / 批量事务 / 深度上限 / 清空
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  编辑器、设计工具、配置台这类大型应用几乎都需要"操作可撤销"。命令栈把状态
//  修改与逆操作绑成对，集中管理历史，避免把 undo 逻辑散落在业务代码里。
//
//  设计要点
//  * 模板化在 TState 上，命令就是 std::function<void(TState&)>，不侵入状态类型；
//  * Execute 立即应用 do，并把 (do, undo) 压入撤销栈，同时清空重做栈；
//  * BeginBatch / EndBatch 把期间的多个命令合并成一条历史，EndBatch 时生成
//    顺序执行 do、逆序执行 undo 的组合命令；
//  * SetLimit 控制历史深度，超出时丢弃**最旧**的撤销记录；
//  * 所有操作都不抛异常（由命令本身负责），可通过计数查询当前状态。
//
//  边界
//  --------------------------------------------------------------------------
//  空栈撤销/重做返回 false；批量未结束时 EndBatch 之前的历史不含批量命令；
//  执行新命令会清空重做栈。容器不可拷贝/移动。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <functional>
#include <vector>

namespace ASL::ComponentModel
{
    /// <summary>状态 TState 上的撤销/重做历史。</summary>
    template <typename TState>
    class CommandStack final
    {
    public:
        /// <summary>对状态执行一次修改。</summary>
        using Command = std::function<void(TState&)>;

        /// <summary>一对正向与逆向命令。</summary>
        struct Record
        {
            /// <summary>正向操作。</summary>
            Command Do;
            /// <summary>逆向操作。</summary>
            Command Undo;
        };

    private:
        /// <summary>可撤销历史。</summary>
        std::vector<Record> undoStack_;
        /// <summary>可重做历史。</summary>
        std::vector<Record> redoStack_;
        /// <summary>批量事务缓冲。</summary>
        std::vector<Record> batch_;
        /// <summary>是否处于批量事务中。</summary>
        bool batching_ = false;
        /// <summary>撤销栈最大深度。</summary>
        SizeType limit_ = static_cast<SizeType>(-1);

        /// <summary>压入撤销栈并裁剪到上限。</summary>
        void Push(Record record)
        {
            undoStack_.push_back(std::move(record));
            while (undoStack_.size() > limit_)
            {
                undoStack_.erase(undoStack_.begin());
            }
        }

    public:
        /// <summary>构造 <c>CommandStack</c>：按参数初始化实例。</summary>
        CommandStack() = default;
        /// <summary>构造 <c>CommandStack</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const CommandStack&amp;</c>。</param>
        CommandStack(const CommandStack&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const CommandStack&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        CommandStack& operator=(const CommandStack&) = delete;
        /// <summary>构造 <c>CommandStack</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>CommandStack&amp;&amp;</c>。</param>
        CommandStack(CommandStack&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>CommandStack&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        CommandStack& operator=(CommandStack&&) = delete;

        /// <summary>执行一条命令并记录逆操作。</summary>
        void Execute(TState& state, Command doCommand, Command undoCommand)
        {
            doCommand(state);
            redoStack_.clear();
            Record record{std::move(doCommand), std::move(undoCommand)};
            if (batching_) { batch_.push_back(std::move(record)); }
            else { Push(std::move(record)); }
        }

        /// <summary>撤销一步；无历史时返回 false。</summary>
        [[nodiscard]] bool Undo(TState& state)
        {
            if (undoStack_.empty()) { return false; }
            Record record = std::move(undoStack_.back());
            undoStack_.pop_back();
            record.Undo(state);
            redoStack_.push_back(std::move(record));
            return true;
        }

        /// <summary>重做一步；无可重做记录时返回 false。</summary>
        [[nodiscard]] bool Redo(TState& state)
        {
            if (redoStack_.empty()) { return false; }
            Record record = std::move(redoStack_.back());
            redoStack_.pop_back();
            record.Do(state);
            Push(std::move(record));
            return true;
        }

        /// <summary>开始批量事务；其间 Execute 只进缓冲，不进历史。</summary>
        void BeginBatch()
        {
            batching_ = true;
            batch_.clear();
        }

        /// <summary>结束批量事务并合并为一条历史；空事务无副作用。</summary>
        void EndBatch()
        {
            if (!batching_) { return; }
            batching_ = false;
            if (batch_.empty()) { return; }
            std::vector<Command> forwards;
            std::vector<Command> backwards;
            forwards.reserve(batch_.size());
            backwards.reserve(batch_.size());
            for (Record& record : batch_)
            {
                forwards.push_back(std::move(record.Do));
                backwards.push_back(std::move(record.Undo));
            }
            std::reverse(backwards.begin(), backwards.end());
            Record combined
            {
                [forwards](TState& state)
                {
                    for (const Command& command : forwards) { command(state); }
                },
                [backwards](TState& state)
                {
                    for (const Command& command : backwards) { command(state); }
                }
            };
            Push(std::move(combined));
            batch_.clear();
        }

        /// <summary>设置撤销深度上限；立即裁掉多余的最旧记录。</summary>
        void SetLimit(SizeType limit) noexcept
        {
            limit_ = limit;
            while (undoStack_.size() > limit_)
            {
                undoStack_.erase(undoStack_.begin());
            }
        }

        /// <summary>清空全部历史与未结束的批量缓冲。</summary>
        void Clear() noexcept
        {
            undoStack_.clear();
            redoStack_.clear();
            batch_.clear();
            batching_ = false;
        }

        /// <summary>是否可撤销。</summary>
        [[nodiscard]] bool CanUndo() const noexcept { return !undoStack_.empty(); }

        /// <summary>是否可重做。</summary>
        [[nodiscard]] bool CanRedo() const noexcept { return !redoStack_.empty(); }

        /// <summary>撤销历史长度。</summary>
        [[nodiscard]] SizeType UndoCount() const noexcept { return undoStack_.size(); }

        /// <summary>重做历史长度。</summary>
        [[nodiscard]] SizeType RedoCount() const noexcept { return redoStack_.size(); }

        /// <summary>是否处于批量事务中。</summary>
        [[nodiscard]] bool IsBatching() const noexcept { return batching_; }
    };
}  // namespace ASL::ComponentModel
