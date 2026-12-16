#pragma once

// ============================================================================
//  Extension/Agent/ToolResilience.h
//  Agent 工具的弹性包装：重试（Extension/Utility/RetryPolicy）+ LRU 缓存
//  （Extension/Utility/LruCache）。
//
//  * 包装后的工具保留源工具的参数 schema，可直接参加 ToolPrompt 生成；
//  * 成功结果按实参 JSON 文本缓存（相同调用不再执行源工具）；
//  * 失败按指数退避策略重试，最终失败返回可读错误文本；
//  * 包装器持有状态，生命周期须覆盖注册表（与 ScriptBridge 相同的约定）；
//  * 不使用共享所有权：内部状态由 std::unique_ptr 独占。
// ============================================================================

#include "../../ASL/Agent/ToolRegistry.h"
#include "../Utility/LruCache.h"
#include "../Utility/RetryPolicy.h"

#include <memory>
#include <utility>

namespace ASL::Agent
{
    /// <summary>为工具添加重试与缓存的包装器（不可拷贝）。</summary>
    class ToolResilience final
    {
    public:
        /// <summary>包装选项。</summary>
        struct Options final
        {
            /// <summary>重试策略；默认 3 次、不等待。</summary>
            Utility::RetryOptions Retry;

            /// <summary>缓存条目上限；0 表示不缓存。</summary>
            SizeType CacheCapacity = 0;

            /// <summary>是否缓存最终失败结果（默认只缓存成功）。</summary>
            bool CacheFailures = false;
        };

        /// <summary>默认构造：使用默认重试与缓存选项。</summary>
        ToolResilience() : ToolResilience(Options()) {}

        /// <summary>按给定选项构造包装器。</summary>
        /// <param name="options">重试与缓存选项。</param>
        explicit ToolResilience(Options options)
        {
            options.Retry.InitialDelayMs = 0;
            options.Retry.JitterRatio = 0.0;
            state_ = std::unique_ptr<State>(new State(options));
        }

        /// <summary>不可拷贝构造。</summary>
        ToolResilience(const ToolResilience&) = delete;

        /// <summary>不可拷贝赋值。</summary>
        ToolResilience& operator=(const ToolResilience&) = delete;

        /// <summary>把一个已注册工具包装成新的别名工具。</summary>
        /// <param name="registry">工具注册表。</param>
        /// <param name="source">源工具名。</param>
        /// <param name="alias">新工具名。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>注册成功返回 true。</returns>
        [[nodiscard]] bool Wrap(ToolRegistry& registry, const String& source,
                                const String& alias, String* error = nullptr)
        {
            if (!registry.Contains(StringView(source)))
            {
                if (error != nullptr) { *error = String("source tool not found: ") + source; }
                return false;
            }
            if (alias.IsEmpty() || registry.Contains(StringView(alias)))
            {
                if (error != nullptr) { *error = String("invalid or duplicate alias: ") + alias; }
                return false;
            }

            Serialization::JsonValue schema = Serialization::JsonValue::MakeObject();
            String description = String("Resilient wrapper of ") + source;
            const Serialization::JsonValue tools = registry.ToolsJson();
            for (SizeType index = 0; index < tools.Count(); ++index)
            {
                const Serialization::JsonValue function =
                    tools[static_cast<SizeType>(index)].Get("function");
                if (function.Get("name").AsString() != source) { continue; }
                const String original = function.Get("description").AsString();
                description = original.IsEmpty()
                                  ? description
                                  : original + String(" [retry/cached]");
                if (function.Get("parameters").IsObject())
                {
                    schema = function.Get("parameters");
                }
                break;
            }

            ToolRegistry* registryPtr = &registry;
            State* state = state_.get();
            const String sourceName = source;
            const bool cacheFailures = state->cacheFailures;
            return registry.Register(
                alias, description, schema,
                [registryPtr, state, sourceName, cacheFailures](
                    const Serialization::JsonValue& arguments) -> String
                {
                    const String key = arguments.ToText();
                    String cached;
                    if (state->cache.TryGet(key, cached)) { return cached; }

                    String result;
                    const Utility::RetryOutcome outcome = state->policy.Execute(
                        [registryPtr, &sourceName, &arguments, &result]() -> bool
                        {
                            return registryPtr->TryExecute(StringView(sourceName),
                                                           arguments, result);
                        });
                    state->lastAttempts = outcome.Attempts;
                    state->lastDelayMs = outcome.TotalDelayMs;
                    state->lastError = outcome.LastError;

                    if (outcome.Succeeded)
                    {
                        state->cache.Put(key, result);
                        return result;
                    }
                    String failure = String(sourceName) + String(" failed after ") +
                                     String(std::to_string(outcome.Attempts).c_str()) +
                                     String(" attempts: ") + outcome.LastError;
                    if (cacheFailures) { state->cache.Put(key, failure); }
                    return failure;
                });
        }

        /// <summary>缓存当前条目数。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] SizeType CacheCount() const noexcept { return state_->cache.Count(); }

        /// <summary>缓存命中次数。</summary>
        /// <returns>命中次数。</returns>
        [[nodiscard]] UInt64 CacheHits() const noexcept { return state_->cache.HitCount(); }

        /// <summary>缓存未命中次数。</summary>
        /// <returns>未命中次数。</returns>
        [[nodiscard]] UInt64 CacheMisses() const noexcept { return state_->cache.MissCount(); }

        /// <summary>最近一次包装调用的实际尝试次数。</summary>
        /// <returns>尝试次数。</returns>
        [[nodiscard]] UInt32 LastAttempts() const noexcept { return state_->lastAttempts; }

        /// <summary>最近一次包装调用的错误文本。</summary>
        /// <returns>错误文本；成功时为空。</returns>
        [[nodiscard]] String LastError() const noexcept { return state_->lastError; }

    private:
        struct State final
        {
            explicit State(const Options& options)
                : policy(options.Retry)
                , cache(options.CacheCapacity < 1 ? 1u : options.CacheCapacity)
                , cacheFailures(options.CacheFailures)
            {}

            Utility::RetryPolicy policy;
            Utility::LruCache<String, String> cache;
            bool cacheFailures = false;
            UInt32 lastAttempts = 0;
            UInt64 lastDelayMs = 0;
            String lastError;
        };

        std::unique_ptr<State> state_;
    };
}  // namespace ASL::Agent
