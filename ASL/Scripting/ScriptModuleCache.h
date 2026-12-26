#pragma once

// ============================================================================
//  ASL/Scripting/ScriptModuleCache.h
//  脚本模块编译缓存 —— 以源码与语言为键的 LRU 缓存
//
//  动机
//  --------------------------------------------------------------------------
//  编译脚本（尤其 TypeScript 类型检查）比执行一次热路径函数昂贵得多。
//  宿主反复执行同一段脚本时，可通过本缓存复用 ScriptModule 字节码。
//
//  键与正确性
//  --------------------------------------------------------------------------
//  键由语言枚举 + 源码长度 + FNV-1a 64 位哈希组成，命中时还会比较完整源码，
//  因此哈希碰撞不会导致错误复用。失败编译结果同样进入缓存（避免重复解析
//  坏脚本），并在 GetOrCompile 的 error 参数给出首条诊断摘要。
//
//  生命周期
//  --------------------------------------------------------------------------
//  GetOrCompile / Find 返回的指针指向缓存内部条目，在发生淘汰、扩容或 Clear
//  后可能失效；需要跨调用保存时应自行复制模块。
// ============================================================================

#include "ScriptEngine.h"

#include <memory>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>脚本模块 LRU 编译缓存。</summary>
    class ScriptModuleCache final
    {
    public:
        /// <summary>缓存统计计数。</summary>
        struct Stats final
        {
            /// <summary>命中次数。</summary>
            UInt64 Hits = 0;
            /// <summary>未命中次数（含新编译与失败编译）。</summary>
            UInt64 Misses = 0;
            /// <summary>因容量限制被淘汰的条目数。</summary>
            UInt64 Evictions = 0;
            /// <summary>实际调用编译器的次数。</summary>
            UInt64 Compiles = 0;
        };

        /// <summary>构造缓存。</summary>
        /// <param name="capacity">最大条目数；小于 1 时按 1 处理。</param>
        explicit ScriptModuleCache(SizeType capacity = 32)
            : capacity_(capacity < 1 ? 1 : capacity)
        {
        }

        /// <summary>取当前容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>调整容量上限，超出的条目按最近最少使用顺序淘汰。</summary>
        /// <param name="capacity">新容量；小于 1 时按 1 处理。</param>
        void SetCapacity(SizeType capacity)
        {
            capacity_ = capacity < 1 ? 1 : capacity;
            while (entries_.size() > capacity_) { EvictOldest(); }
        }

        /// <summary>取当前缓存条目数。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

        /// <summary>取累计统计快照。</summary>
        /// <returns>统计副本。</returns>
        [[nodiscard]] Stats Snapshot() const noexcept { return stats_; }

        /// <summary>清零统计计数（不影响缓存内容）。</summary>
        void ResetStats() noexcept { stats_ = Stats(); }

        /// <summary>清空全部缓存条目（保留统计与容量）。</summary>
        void Clear() noexcept { entries_.clear(); }

        /// <summary>查找已缓存模块（不更新 LRU 时间与统计）。</summary>
        /// <param name="language">语言前端。</param>
        /// <param name="source">源码文本。</param>
        /// <returns>命中返回模块指针；否则返回 nullptr。</returns>
        [[nodiscard]] const ScriptModule* Find(ScriptLanguage language,
                                               StringView source) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.Language == language && entry.Source == source)
                {
                    return entry.Module.get();
                }
            }
            return nullptr;
        }

        /// <summary>取出或编译模块，命中时刷新 LRU 顺序。</summary>
        /// <param name="engine">用于编译的脚本引擎（只调用其 Compile）。</param>
        /// <param name="language">语言前端。</param>
        /// <param name="source">源码文本。</param>
        /// <param name="error">可选输出：编译失败时的首条诊断摘要；成功时清空。</param>
        /// <returns>模块指针（可能为编译失败模块，Success=false），永不为 null。</returns>
        [[nodiscard]] const ScriptModule* GetOrCompile(const ScriptEngine& engine,
                                                       ScriptLanguage language,
                                                       StringView source,
                                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const UInt64 clock = ++clock_;
            for (Entry& entry : entries_)
            {
                if (entry.Language == language && entry.Source == source)
                {
                    entry.LastUse = clock;
                    ++stats_.Hits;
                    if (error != nullptr && !entry.Module->Success)
                    {
                        *error = FirstDiagnostic(*entry.Module);
                    }
                    return entry.Module.get();
                }
            }
            ++stats_.Misses;
            ++stats_.Compiles;
            Entry fresh;
            fresh.Language = language;
            fresh.Source = String(source);
            fresh.LastUse = clock;
            fresh.Module = std::make_unique<ScriptModule>(engine.Compile(language, source));
            const ScriptModule* pointer = fresh.Module.get();
            entries_.push_back(std::move(fresh));
            while (entries_.size() > capacity_) { EvictOldest(); }
            if (error != nullptr && !pointer->Success)
            {
                *error = FirstDiagnostic(*pointer);
            }
            return pointer;
        }

        /// <summary>源码 FNV-1a 64 位哈希。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 HashSource(StringView source) noexcept
        {
            UInt64 hash = 1469598103934665603ULL;
            const SizeType sourceLength = source.Length();
            for (SizeType i = 0; i < sourceLength; ++i)
            {
                hash ^= static_cast<UInt8>(source[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>生成稳定的缓存键文本（语言 + 长度 + 哈希）。</summary>
        /// <param name="language">语言前端。</param>
        /// <param name="source">源码文本。</param>
        /// <returns>形如 "js:12:0123456789abcdef" 的键。</returns>
        [[nodiscard]] static String MakeKey(ScriptLanguage language, StringView source)
        {
            const char* prefix = "js";
            switch (language)
            {
            case ScriptLanguage::TypeScript: prefix = "ts"; break;
            case ScriptLanguage::Lua: prefix = "lua"; break;
            case ScriptLanguage::Brainfuck: prefix = "bf"; break;
            case ScriptLanguage::Python: prefix = "py"; break;
            default: break;
            }
            String key(prefix);
            key.PushBack(':');
            AppendNumber(key, static_cast<UInt64>(source.Length()));
            key.PushBack(':');
            const UInt64 hash = HashSource(source);
            for (int shift = 60; shift >= 0; shift -= 4)
            {
                const UInt8 digit = static_cast<UInt8>((hash >> shift) & 0xFu);
                key.PushBack(static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10));
            }
            return key;
        }

    private:
        /// <summary>缓存条目。</summary>
        struct Entry final
        {
            /// <summary>语言前端。</summary>
            ScriptLanguage Language = ScriptLanguage::JavaScript;
            /// <summary>完整源码副本（用于精确比较）。</summary>
            String Source;
            /// <summary>编译产物。</summary>
            std::unique_ptr<ScriptModule> Module;
            /// <summary>最近访问时钟序号。</summary>
            UInt64 LastUse = 0;
        };

        /// <summary>缓存条目列表。</summary>
        std::vector<Entry> entries_;
        /// <summary>容量上限。</summary>
        SizeType capacity_ = 32;
        /// <summary>单调递增访问时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>累计统计。</summary>
        Stats stats_;

        /// <summary>淘汰最近最少使用的条目。</summary>
        void EvictOldest()
        {
            if (entries_.empty()) { return; }
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].LastUse < entries_[victim].LastUse) { victim = i; }
            }
            entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(victim));
            ++stats_.Evictions;
        }

        /// <summary>提取模块首条诊断摘要。</summary>
        /// <param name="module">编译产物。</param>
        /// <returns>错误文本；无诊断时返回 "compile failed"。</returns>
        [[nodiscard]] static String FirstDiagnostic(const ScriptModule& module)
        {
            if (module.Diagnostics.IsEmpty()) { return String("compile failed"); }
            const ScriptDiagnostic& first = module.Diagnostics.Front();
            String text("compile error at ");
            AppendNumber(text, static_cast<UInt64>(first.Line));
            text.PushBack(':');
            AppendNumber(text, static_cast<UInt64>(first.Column));
            text.Append(String(": "));
            text.Append(first.Message);
            return text;
        }

        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">整数。</param>
        static void AppendNumber(String& output, UInt64 value)
        {
            char buffer[24];
            int count = 0;
            do
            {
                buffer[count++] = static_cast<char>('0' + value % 10);
                value /= 10;
            } while (value > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }
    };
}  // namespace ASL::Scripting
