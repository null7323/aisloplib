#pragma once

// ============================================================================
//  ASL/Runtime/ModuleHost.h
//  模块宿主：依赖拓扑排序 + 初始化 / 启动 / 停止 生命周期 + 调用日志
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  大型软件由许多互相依赖的模块装配而成：插件、服务、子系统都要按依赖顺序
//  初始化、按逆序关闭，且依赖成环时必须尽早失败而不是运行时悬空引用。
//  本类把这套生命周期固化成可复用底座，并记录每次钩子调用，便于诊断。
//
//  设计要点
//  * 注册时给出最多两个依赖（模块注册序号），依赖必须已注册；
//  * Initialize 用 Kahn 拓扑排序，同层按注册顺序，保证确定性；
//  * Initialize 幂等：已经全部初始化/启动过就直接返回 true；
//  * 任一初始化钩子返回 false 即中断，标记模块 Failed，后续模块不再初始化；
//  * Stop 按拓扑序逆序调用；日志用整数编码，便于测试与跨语言对拍。
//
//  边界
//  --------------------------------------------------------------------------
//  依赖成环 / 依赖下标无效时 Initialize 返回 false 且不执行任何钩子；
//  未初始化就 Start/Stop 返回 false；清空后状态全部复位。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ASL::Runtime
{
    /// <summary>模块生命周期宿主。</summary>
    class ModuleHost final
    {
    public:
        /// <summary>生命周期钩子；返回 false 表示初始化失败。</summary>
        using Hook = std::function<bool()>;

        /// <summary>模块状态。</summary>
        enum class ModuleState : Int32
        {
            /// <summary>已注册未初始化。</summary>
            Registered = 0,
            /// <summary>已初始化。</summary>
            Initialized = 1,
            /// <summary>已启动。</summary>
            Started = 2,
            /// <summary>已停止。</summary>
            Stopped = 3,
            /// <summary>初始化失败。</summary>
            Failed = 4,
            /// <summary>模块不存在。</summary>
            Missing = 5
        };

        /// <summary>一条生命周期日志。</summary>
        struct LogEntry
        {
            /// <summary>1=初始化 2=启动 3=停止 4=失败。</summary>
            Int32 Kind = 0;
            /// <summary>模块注册序号。</summary>
            Int32 Module = -1;
        };

    private:
        /// <summary>模块记录。</summary>
        struct Module
        {
            /// <summary>依赖一（-1 表示无）。</summary>
            Int32 Dependency1 = -1;
            /// <summary>依赖二（-1 表示无）。</summary>
            Int32 Dependency2 = -1;
            /// <summary>初始化钩子。</summary>
            Hook Initialize;
            /// <summary>启动钩子。</summary>
            Hook Start;
            /// <summary>停止钩子。</summary>
            Hook Stop;
            /// <summary>当前状态。</summary>
            ModuleState State = ModuleState::Registered;
        };

        /// <summary>按注册顺序的模块表。</summary>
        std::vector<Module> modules_;
        /// <summary>名字到注册序号。</summary>
        std::map<std::string, SizeType> index_;
        /// <summary>调用日志。</summary>
        std::vector<LogEntry> log_;
        /// <summary>最近一次成功的拓扑序（模块序号）。</summary>
        std::vector<SizeType> order_;
        /// <summary>调试用：初始化该序号时注入失败（-1 表示不注入）。</summary>
        Int32 failIndex_ = -1;

        /// <summary>Kahn 拓扑排序；同层按注册序号。</summary>
        [[nodiscard]] bool BuildOrder()
        {
            const SizeType count = modules_.size();
            std::vector<SizeType> indegree(count, 0);
            std::vector<std::vector<SizeType>> adjacency(count);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 dependencies[2] = {modules_[i].Dependency1, modules_[i].Dependency2};
                for (const Int32 dependency : dependencies)
                {
                    if (dependency < 0) { continue; }
                    if (static_cast<SizeType>(dependency) >= count) { return false; }
                    adjacency[static_cast<SizeType>(dependency)].push_back(i);
                    ++indegree[i];
                }
            }
            std::vector<SizeType> queue;
            queue.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                if (indegree[i] == 0) { queue.push_back(i); }
            }
            std::vector<SizeType> built;
            built.reserve(count);
            for (SizeType head = 0; head < queue.size(); ++head)
            {
                const SizeType current = queue[head];
                built.push_back(current);
                for (const SizeType next : adjacency[current])
                {
                    --indegree[next];
                    if (indegree[next] == 0) { queue.push_back(next); }
                }
            }
            if (built.size() != count) { return false; }
            order_ = std::move(built);
            return true;
        }

        /// <summary>记录一条日志。</summary>
        void Record(Int32 kind, SizeType module) noexcept
        {
            log_.push_back(LogEntry{kind, static_cast<Int32>(module)});
        }

        /// <summary>是否已全部完成初始化及之后的阶段。</summary>
        [[nodiscard]] bool AllInitialized() const noexcept
        {
            for (const Module& module : modules_)
            {
                if (module.State == ModuleState::Registered) { return false; }
            }
            return true;
        }

    public:
        /// <summary>构造 <c>ModuleHost</c>：按参数初始化实例。</summary>
        ModuleHost() = default;
        /// <summary>构造 <c>ModuleHost</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ModuleHost&amp;</c>。</param>
        ModuleHost(const ModuleHost&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ModuleHost&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ModuleHost& operator=(const ModuleHost&) = delete;
        /// <summary>构造 <c>ModuleHost</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>ModuleHost&amp;&amp;</c>。</param>
        ModuleHost(ModuleHost&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>ModuleHost&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ModuleHost& operator=(ModuleHost&&) = delete;

        /// <summary>注册模块；名字重复或依赖下标无效返回 false。</summary>
        bool RegisterModule(StringView name, Int32 dependency1, Int32 dependency2,
                            Hook initialize, Hook start, Hook stop)
        {
            const SizeType index = modules_.size();
            if (name.Data() == nullptr || name.Length() == 0 || index > 2147483647ull)
            {
                return false;
            }
            const std::string key(name.Data(), name.Length());
            if (index_.find(key) != index_.end()) { return false; }
            const Int32 dependencies[2] = {dependency1, dependency2};
            for (const Int32 dependency : dependencies)
            {
                if (dependency < 0) { continue; }
                if (static_cast<SizeType>(dependency) >= index) { return false; }
            }
            Module module;
            module.Dependency1 = dependency1;
            module.Dependency2 = dependency2;
            module.Initialize = std::move(initialize);
            module.Start = std::move(start);
            module.Stop = std::move(stop);
            modules_.push_back(std::move(module));
            index_.emplace(key, index);
            return true;
        }

        /// <summary>按依赖顺序初始化；failIndex 仅用于测试注入失败。</summary>
        [[nodiscard]] bool Initialize(Int32 failIndex = -1)
        {
            failIndex_ = failIndex;
            if (modules_.empty()) { return true; }
            if (!order_.empty() && AllInitialized()) { return true; }
            if (!BuildOrder()) { return false; }
            for (const SizeType index : order_)
            {
                Record(1, index);
                if (failIndex_ == static_cast<Int32>(index))
                {
                    Record(4, index);
                    modules_[index].State = ModuleState::Failed;
                    return false;
                }
                if (modules_[index].Initialize)
                {
                    if (!modules_[index].Initialize())
                    {
                        Record(4, index);
                        modules_[index].State = ModuleState::Failed;
                        return false;
                    }
                }
                modules_[index].State = ModuleState::Initialized;
            }
            return true;
        }

        /// <summary>按依赖顺序启动；未成功初始化返回 false。</summary>
        [[nodiscard]] bool Start()
        {
            if (order_.empty() || !AllInitialized()) { return false; }
            for (const SizeType index : order_)
            {
                Record(2, index);
                if (modules_[index].Start) { modules_[index].Start(); }
                modules_[index].State = ModuleState::Started;
            }
            return true;
        }

        /// <summary>按拓扑序逆序停止。</summary>
        [[nodiscard]] bool Stop()
        {
            if (order_.empty() || !AllInitialized()) { return false; }
            for (SizeType i = order_.size(); i-- > 0; )
            {
                const SizeType index = order_[i];
                Record(3, index);
                if (modules_[index].Stop) { modules_[index].Stop(); }
                modules_[index].State = ModuleState::Stopped;
            }
            return true;
        }

        /// <summary>清空模块、日志与拓扑序。</summary>
        void Clear() noexcept
        {
            modules_.clear();
            index_.clear();
            log_.clear();
            order_.clear();
            failIndex_ = -1;
        }

        /// <summary>模块数。</summary>
        [[nodiscard]] SizeType ModuleCount() const noexcept { return modules_.size(); }

        /// <summary>日志条数。</summary>
        [[nodiscard]] SizeType LogCount() const noexcept { return log_.size(); }

        /// <summary>读取一条日志（越界返回 Kind=0, Module=-1）。</summary>
        [[nodiscard]] LogEntry LogAt(SizeType index) const noexcept
        {
            if (index >= log_.size()) { return LogEntry{0, -1}; }
            return log_[index];
        }

        /// <summary>查询模块状态。</summary>
        [[nodiscard]] ModuleState StateOf(StringView name) const
        {
            if (name.Data() == nullptr || name.Length() == 0) { return ModuleState::Missing; }
            const std::string key(name.Data(), name.Length());
            const auto found = index_.find(key);
            if (found == index_.end()) { return ModuleState::Missing; }
            return modules_[found->second].State;
        }
    };
}  // namespace ASL::Runtime
