#pragma once

// ============================================================================
//  ASL/CodeDom/IncrementalGenerator.h
//  增量代码生成：FNV-1a 指纹缓存 + 生成任务流水线
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  大型代码生成（从 schema 生成上百个文件）里，绝大多数输入在单次运行中并
//  未改变。逐条重新生成既慢又会触发下游无意义重编译。本模块用输入指纹缓存
//  输出：未变更的任务直接跳过，只生成真正变化的部分。
//  生成器用 `Core/Delegate` 的 SBO 承载，小 lambda 零堆分配；缓存命中路径
//  不调用生成器、不构造大字符串。
//
//  设计要点
//  * FingerprintOf 是 FNV-1a 64，确定性、跨进程一致，无需 RTTI/哈希种子；
//  * ShouldGenerate 会统计命中/未命中；Run 内部走无统计的快速判定；
//  * 缓存以路径为主键，记录上次输入指纹与输出文本；
//  * Run 逐任务判定：需生成则调用生成器并回写缓存，否则跳过。
//
//  边界
//  --------------------------------------------------------------------------
//  未知路径查询返回 false / 空视图；生成器返回空串时 Run 返回 false；
//  Clear 会同时清空任务列表与统计。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../String.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace ASL::CodeDom
{
    /// <summary>代码生成结果缓存。</summary>
    class GenerationCache final
    {
        friend class GenerationPipeline;

    public:
        /// <summary>输入指纹（FNV-1a 64）。</summary>
        using Fingerprint = UInt64;

    private:
        /// <summary>缓存条目。</summary>
        struct Entry
        {
            /// <summary>生成时的输入指纹。</summary>
            Fingerprint Input = 0;
            /// <summary>生成结果。</summary>
            String Output;
        };

        /// <summary>路径到条目。</summary>
        std::map<std::string, Entry> entries_;
        /// <summary>ShouldGenerate 命中次数。</summary>
        SizeType hits_ = 0;
        /// <summary>ShouldGenerate 未命中次数。</summary>
        SizeType misses_ = 0;

        /// <summary>无统计的变更判定。</summary>
        [[nodiscard]] bool NeedsGeneration(StringView path, Fingerprint input) const noexcept
        {
            const std::string key(path.Data(), path.Length());
            const auto found = entries_.find(key);
            return (found == entries_.end()) || (found->second.Input != input);
        }

    public:
        /// <summary>构造 <c>GenerationCache</c>：按参数初始化实例。</summary>
        GenerationCache() = default;

        /// <summary>计算文本指纹（FNV-1a 64，offset basis 与质数固定）。</summary>
        [[nodiscard]] static Fingerprint FingerprintOf(StringView text) noexcept
        {
            Fingerprint hash = 14695981039346656037ull;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ull;
            }
            return hash;
        }

        /// <summary>是否需要生成；同时累计命中/未命中统计。</summary>
        [[nodiscard]] bool ShouldGenerate(StringView path, Fingerprint input) noexcept
        {
            const bool needed = NeedsGeneration(path, input);
            if (needed) { ++misses_; }
            else { ++hits_; }
            return needed;
        }

        /// <summary>记录一次生成结果。</summary>
        void Record(StringView path, Fingerprint input, StringView output)
        {
            const std::string key(path.Data(), path.Length());
            Entry entry;
            entry.Input = input;
            entry.Output = String(output.Data(), output.Length());
            entries_[key] = std::move(entry);
        }

        /// <summary>读取上次生成结果；未缓存返回空视图。</summary>
        [[nodiscard]] StringView Get(StringView path) const noexcept
        {
            const std::string key(path.Data(), path.Length());
            const auto found = entries_.find(key);
            return (found == entries_.end()) ? StringView() : StringView(found->second.Output);
        }

        /// <summary>使某个路径失效。</summary>
        [[nodiscard]] bool Invalidate(StringView path)
        {
            const std::string key(path.Data(), path.Length());
            return entries_.erase(key) != 0;
        }

        /// <summary>缓存条目数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>ShouldGenerate 命中次数。</summary>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>ShouldGenerate 未命中次数。</summary>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>清空缓存、任务统计（任务列表由流水线管理）。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            hits_ = 0;
            misses_ = 0;
        }
    };

    /// <summary>一个待生成任务。</summary>
    struct GenerationTask final
    {
        /// <summary>输出路径（缓存键）。</summary>
        String Path;
        /// <summary>输入指纹。</summary>
        GenerationCache::Fingerprint Input = 0;
    };

    /// <summary>增量生成流水线。</summary>
    class GenerationPipeline final
    {
    public:
        /// <summary>生成器：输入指纹，返回输出文本。</summary>
        using Generator = Delegate<String(GenerationCache::Fingerprint)>;

    private:
        /// <summary>任务列表。</summary>
        std::vector<GenerationTask> tasks_;

    public:
        /// <summary>构造 <c>GenerationPipeline</c>：按参数初始化实例。</summary>
        GenerationPipeline() = default;

        /// <summary>添加任务。</summary>
        void AddTask(StringView path, GenerationCache::Fingerprint input)
        {
            tasks_.push_back(GenerationTask{String(path.Data(), path.Length()), input});
        }

        /// <summary>任务数。</summary>
        [[nodiscard]] SizeType TaskCount() const noexcept { return tasks_.size(); }

        /// <summary>清空任务。</summary>
        void ClearTasks() noexcept { tasks_.clear(); }

        /// <summary>执行：仅生成输入变化的任务。</summary>
        /// <param name="cache">结果缓存。</param>
        /// <param name="generator">生成器（小闭包内联存储）。</param>
        /// <param name="generated">实际生成数（输出）</param>
        /// <param name="skipped">跳过数（输出）</param>
        /// <returns>没有生成器返回空串时返回 true。</returns>
        [[nodiscard]] bool Run(GenerationCache& cache, const Generator& generator,
                               SizeType& generated, SizeType& skipped)
        {
            generated = 0;
            skipped = 0;
            bool ok = true;
            for (const GenerationTask& task : tasks_)
            {
                const std::string key(task.Path.Data(), task.Path.Length());
                const auto found = cache.entries_.find(key);
                if (found != cache.entries_.end() && found->second.Input == task.Input)
                {
                    ++skipped;
                    continue;
                }
                const String output = generator(task.Input);
                if (output.IsEmpty()) { ok = false; }
                cache.Record(StringView(task.Path), task.Input, StringView(output));
                ++generated;
            }
            return ok;
        }
    };
}  // namespace ASL::CodeDom
