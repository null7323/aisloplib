#pragma once

// ============================================================================
//  ASL/Caching/MemoryCache.h
//  进程内缓存（对应 System.Runtime.Caching.MemoryCache）
//
//  能力
//  --------------------------------------------------------------------------
//    * 绝对过期（到点失效）与滑动过期（一段时间没访问就失效）；
//    * 容量上限 + LRU 淘汰（超出时挤掉最久未使用的条目）；
//    * 变更令牌（ChangeToken）：外部数据变化时主动让缓存项失效；
//    * 失效回调：拿到 key、值与失效原因，便于写日志或做二次清理；
//    * 线程安全：所有读写都走同一把锁，读多写少的场景足够；真要极致并发
//      可以按 key 分片（本库不展开，避免过度设计）。
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * .NET 的 MemoryCache 存放 object，这里用 std::any：取值时用
//    TryGetValue<T> 显式指定类型，类型不符返回 false 而不是抛异常；
//  * 过期检查是"惰性 + 定时"两条路径：每次访问都会顺手清理过期项，
//    另有一个后台线程按秒级间隔扫描，保证即使没人访问也会触发回调；
//  * 容量按**条目数**而不是内存字节数计算（统计每个对象占多少字节在
//    C++ 里没有可靠办法）。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Time/DateTime.h"
#include "../Time/TimeSpan.h"

#include <any>
#include <chrono>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

namespace ASL::Caching
{
    // ========================================================================
    //  失效原因
    // ========================================================================
    /// <summary>类型 <c>EvictionReason</c>：职责与用法见下列公开成员。</summary>
    enum class EvictionReason : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Removed</c>。</summary>
        Removed = 1,      ///< 显式 Remove
        /// <summary>枚举值 <c>Replaced</c>。</summary>
        Replaced = 2,     ///< 同名 Set 覆盖
        /// <summary>枚举值 <c>Expired</c>。</summary>
        Expired = 3,      ///< 绝对过期
        /// <summary>枚举值 <c>TokenExpired</c>。</summary>
        TokenExpired = 4, ///< 变更令牌触发
        /// <summary>枚举值 <c>Capacity</c>。</summary>
        Capacity = 5      ///< 容量淘汰
    };

    // ---- EvictionReasonExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>EvictionReasonExtensions</c>：职责与用法见下列公开成员。</summary>
    class EvictionReasonExtensions
    {
    public:
    /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
    /// <param name="reason">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline const char* Name(EvictionReason reason) noexcept
    {
        switch (reason)
        {
        case EvictionReason::None: return "None";
        case EvictionReason::Removed: return "Removed";
        case EvictionReason::Replaced: return "Replaced";
        case EvictionReason::Expired: return "Expired";
        case EvictionReason::TokenExpired: return "TokenExpired";
        case EvictionReason::Capacity: return "Capacity";
        default: return "Unknown";
        }
    }
    };

    // ========================================================================
    //  ChangeToken
    // ========================================================================
    /// <summary>类型 <c>ChangeToken</c>：职责与用法见下列公开成员。</summary>
    class ChangeToken
    {
    public:
        /// <summary>提供 <c>~ChangeToken</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~ChangeToken() = default;

        /// <summary>判断当前对象是否具有 <c>HasChanged</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual bool HasChanged() const = 0;

        /// <summary>函数 <c>RegisterChangeCallback</c>：按参数完成对应操作。</summary>
        /// <param name="callback">输入参数 <c>callback</c>。</param>
        /// <returns>操作结果。</returns>
        virtual void RegisterChangeCallback(Delegate<void()> callback) = 0;

        /// <summary>永不变化的令牌（用于"只按时间过期"的条目）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static Memory::SharedPointer<ChangeToken> Never();
    };

    namespace Implementation
    {
        /// <summary>类型 <c>NeverChangeToken</c>：职责与用法见下列公开成员。</summary>
        class NeverChangeToken final : public ChangeToken
        {
        public:
            /// <summary>判断当前对象是否具有 <c>HasChanged</c> 描述的特征或成员。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool HasChanged() const override
            {
                return false;
            }

            /// <summary>函数 <c>RegisterChangeCallback</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>Delegate&lt;void()&gt;  callback</c>。</param>
            /// <returns>操作结果。</returns>
            void RegisterChangeCallback(Delegate<void()> /*callback*/) override
            {
            }
        };

        /// <summary>类型 <c>CancellationChangeToken</c>：职责与用法见下列公开成员。</summary>
        class CancellationChangeToken final : public ChangeToken
        {
        private:
            /// <summary>保存 <c>flag</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<std::atomic<bool>> flag;

        public:
            /// <summary>提供 <c>CancellationChangeToken</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="sharedFlag">其类型与用途由方法签名决定。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            explicit CancellationChangeToken(Memory::SharedPointer<std::atomic<bool>> sharedFlag)
                : flag(std::move(sharedFlag))
            {}

            /// <summary>判断当前对象是否具有 <c>HasChanged</c> 描述的特征或成员。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool HasChanged() const override
            {
                return flag->load(std::memory_order_acquire);
            }

            /// <summary>函数 <c>RegisterChangeCallback</c>：按参数完成对应操作。</summary>
            /// <param name="callback">输入参数 <c>callback</c>。</param>
            /// <returns>操作结果。</returns>
            void RegisterChangeCallback(Delegate<void()> callback) override
            {
                // 本实现不主动推送通知：调用方在取消后由缓存扫描发现。
                // 保留接口是为了让自定义令牌可以做得更精细。
                (void)callback;
            }
        };
    }  // namespace Implementation

    /// <summary>函数 <c>Never</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<ChangeToken> ChangeToken::Never()
    {
        static Memory::SharedPointer<ChangeToken> token = Memory::MakeShared<Implementation::NeverChangeToken>();
        return token;
    }

    /// <summary>由外部代码触发的取消令牌：调用 Cancel() 后所有挂载它的缓存项失效</summary>
    class CancellationChangeTokenSource
    {
    private:
        /// <summary>保存 <c>flag</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<std::atomic<bool>> flag;

    public:
        /// <summary>提供 <c>CancellationChangeTokenSource</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        CancellationChangeTokenSource()
            : flag(Memory::MakeShared<std::atomic<bool>>(false))
        {}

        /// <summary>提供 <c>Cancel</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Cancel() noexcept
        {
            flag->store(true, std::memory_order_release);
        }

        /// <summary>判断 <c>IsCancellationRequested</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCancellationRequested() const noexcept
        {
            return flag->load(std::memory_order_acquire);
        }

        /// <summary>提供 <c>Token</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Memory::SharedPointer<ChangeToken> Token() const
        {
            return Memory::MakeShared<Implementation::CancellationChangeToken>(flag);
        }
    };

    // ========================================================================
    //  CacheEntryRemovedArguments
    // ========================================================================
    /// <summary>类型 <c>CacheEntryRemovedArguments</c>：职责与用法见下列公开成员。</summary>
    struct CacheEntryRemovedArguments
    {
        /// <summary>保存 <c>Key</c> 的状态；类型与取值范围见声明。</summary>
        String Key;
        /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
        std::any Value;
        /// <summary>保存 <c>Reason</c> 的状态；类型与取值范围见声明。</summary>
        EvictionReason Reason;

        /// <summary>提供 <c>CacheEntryRemovedArguments</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CacheEntryRemovedArguments()
            : Reason(EvictionReason::None)
        {}

        /// <summary>提供 <c>CacheEntryRemovedArguments</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="reason">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CacheEntryRemovedArguments(const String& key, std::any value, EvictionReason reason)
            : Key(key)
            , Value(std::move(value))
            , Reason(reason)
        {}
    };

    // ========================================================================
    //  CacheItemPolicy
    // ========================================================================
    /// <summary>类型 <c>CacheItemPolicy</c>：职责与用法见下列公开成员。</summary>
    class CacheItemPolicy
    {
    public:
        /// <summary>保存 <c>HasAbsoluteExpiration</c> 的状态；类型与取值范围见声明。</summary>
        bool HasAbsoluteExpiration;
        /// <summary>保存 <c>AbsoluteExpiration</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime AbsoluteExpiration;
        Time::TimeSpan SlidingExpiration;   ///< 0 表示不用滑动过期
        /// <summary>保存 <c>ChangeMonitors</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Memory::SharedPointer<ChangeToken>> ChangeMonitors;
        /// <summary>函数 <c>void</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const CacheEntryRemovedArguments&amp;</c>。</param>
        Delegate<void(const CacheEntryRemovedArguments&)> RemovedCallback;

        /// <summary>提供 <c>CacheItemPolicy</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CacheItemPolicy()
            : HasAbsoluteExpiration(false)
            , SlidingExpiration(Time::TimeSpan::Zero())
        {}

        /// <summary>到某个绝对时间点失效</summary>
        /// <param name="moment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAbsoluteExpiration(const Time::DateTime& moment)
        {
            HasAbsoluteExpiration = true;
            AbsoluteExpiration = moment;
        }

        /// <summary>一段时间不访问就失效</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSlidingExpiration(Time::TimeSpan span)
        {
            SlidingExpiration = span;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="token">取消令牌；触发后操作应尽快结束。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddChangeMonitor(Memory::SharedPointer<ChangeToken> token)
        {
            if (token.Get() != nullptr)
            {
                ChangeMonitors.PushBack(std::move(token));
            }
        }
    };

    // ========================================================================
    //  CacheItem
    // ========================================================================
    /// <summary>类型 <c>CacheItem</c>：职责与用法见下列公开成员。</summary>
    class CacheItem
    {
    private:
        /// <summary>保存 <c>itemKey</c> 的状态；类型与取值范围见声明。</summary>
        String itemKey;
        /// <summary>保存 <c>itemValue</c> 的状态；类型与取值范围见声明。</summary>
        std::any itemValue;

    public:
        /// <summary>提供 <c>CacheItem</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CacheItem()
        {}

        /// <summary>提供 <c>CacheItem</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CacheItem(const String& key, std::any value)
            : itemKey(key)
            , itemValue(std::move(value))
        {}

        /// <summary>提供 <c>Key</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Key() const noexcept
        {
            return itemKey;
        }

        /// <summary>设置 <c>SetKey</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetKey(const String& key)
        {
            itemKey = key;
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const std::any& Value() const noexcept
        {
            return itemValue;
        }

        /// <summary>设置 <c>SetValue</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetValue(std::any value)
        {
            itemValue = std::move(value);
        }
    };

    // ========================================================================
    //  MemoryCache
    // ========================================================================
    /// <summary>类型 <c>MemoryCache</c>：职责与用法见下列公开成员。</summary>
    class MemoryCache
    {
    private:
        /// <summary>类型 <c>Entry</c>：职责与用法见下列公开成员。</summary>
        struct Entry
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            std::any Value;
            /// <summary>保存 <c>Policy</c> 的状态；类型与取值范围见声明。</summary>
            CacheItemPolicy Policy;
            /// <summary>保存 <c>Created</c> 的状态；类型与取值范围见声明。</summary>
            Time::DateTime Created;
            /// <summary>保存 <c>LastAccess</c> 的状态；类型与取值范围见声明。</summary>
            Time::DateTime LastAccess;
            UInt64 Sequence;   ///< 用于 LRU 比较（单调递增，避免依赖时钟精度）
        };

        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, Entry> entries;
        /// <summary>保存 <c>cacheName</c> 的状态；类型与取值范围见声明。</summary>
        String cacheName;
        /// <summary>保存 <c>capacity</c> 的状态；类型与取值范围见声明。</summary>
        SizeType capacity;
        /// <summary>保存 <c>sequenceCounter</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 sequenceCounter;
        /// <summary>保存 <c>disposed</c> 的状态；类型与取值范围见声明。</summary>
        bool disposed;
        /// <summary>保存 <c>sweeper</c> 的状态；类型与取值范围见声明。</summary>
        std::thread sweeper;
        /// <summary>保存 <c>sweeperSignal</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable sweeperSignal;
        /// <summary>保存 <c>stopSweeper</c> 的状态；类型与取值范围见声明。</summary>
        bool stopSweeper;

        /// <summary>判断条目是否应当失效（调用方必须已持有锁）</summary>
        /// <param name="entry">其类型与用途由方法签名决定。</param>
        /// <param name="now">当前时间（毫秒）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsExpiredLocked(const Entry& entry, const Time::DateTime& now) const
        {
            if (entry.Policy.HasAbsoluteExpiration && now >= entry.Policy.AbsoluteExpiration)
            {
                return true;
            }
            if (entry.Policy.SlidingExpiration.Ticks() > 0 &&
                now - entry.LastAccess >= entry.Policy.SlidingExpiration)
            {
                return true;
            }
            for (const Memory::SharedPointer<ChangeToken>& token : entry.Policy.ChangeMonitors)
            {
                if (token.Get() != nullptr && token->HasChanged())
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>清理所有过期条目；返回被移除的 (key, entry) 列表供锁外回调</summary>
        /// <param name="now">当前时间（毫秒）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Collections::List<std::pair<String, Entry>> CollectExpiredLocked(const Time::DateTime& now)
        {
            Collections::List<std::pair<String, Entry>> removed;
            Collections::List<String> keys;
            for (const auto& pair : entries)
            {
                if (IsExpiredLocked(pair.Second, now))
                {
                    keys.PushBack(pair.First);
                }
            }
            for (const String& key : keys)
            {
                Entry* entry = entries.TryGetValue(key);
                if (entry == nullptr)
                {
                    continue;
                }
                // 具体原因（Expired / TokenExpired）由调用方按同一套判定重新得出，
                // 这里只负责把条目搬出字典
                removed.PushBack(std::make_pair(key, *entry));
                entries.Erase(key);
            }
            return removed;
        }

        /// <summary>容量淘汰：挤掉最久未访问的条目</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Collections::List<std::pair<String, Entry>> CollectOverCapacityLocked()
        {
            Collections::List<std::pair<String, Entry>> removed;
            while (capacity > 0 && entries.Count() > capacity)
            {
                String victim;
                UInt64 oldest = 0xFFFFFFFFFFFFFFFFull;
                for (const auto& pair : entries)
                {
                    if (pair.Second.Sequence < oldest)
                    {
                        oldest = pair.Second.Sequence;
                        victim = pair.First;
                    }
                }
                if (victim.IsEmpty())
                {
                    break;
                }
                Entry* entry = entries.TryGetValue(victim);
                if (entry == nullptr)
                {
                    break;
                }
                removed.PushBack(std::make_pair(victim, *entry));
                entries.Erase(victim);
            }
            return removed;
        }

        void InvokeRemovedCallbacks(const Collections::List<std::pair<String, Entry>>& removed,
                                    EvictionReason reason) noexcept
        {
            for (const auto& pair : removed)
            {
                if (pair.second.Policy.RemovedCallback)
                {
                    try
                    {
                        pair.second.Policy.RemovedCallback(
                            CacheEntryRemovedArguments(pair.first, pair.second.Value, reason));
                    }
                    catch (...)
                    {
                        // 回调里的异常不能影响缓存本身
                    }
                }
            }
        }

        /// <summary>提供 <c>SweepLoop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SweepLoop()
        {
            while (true)
            {
                {
                    std::unique_lock<std::mutex> lock(mutex);
                    sweeperSignal.wait_for(lock, std::chrono::seconds(1),
                                           [this]() { return stopSweeper; });
                    if (stopSweeper)
                    {
                        return;
                    }
                }
                TrimExpired();
            }
        }

        /// <summary>定时扫描：即便没有访问也能触发过期回调</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TrimExpired()
        {
            Collections::List<std::pair<String, Entry>> removed;
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (disposed)
                {
                    return;
                }
                removed = CollectExpiredLocked(Time::DateTime::Now());
            }
            InvokeRemovedCallbacks(removed, EvictionReason::Expired);
        }

    public:
        /// <summary>提供 <c>MemoryCache</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="capacityLimit">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit MemoryCache(const String& name = String("Default"), SizeType capacityLimit = 1024)
            : cacheName(name)
            , capacity(capacityLimit)
            , sequenceCounter(0)
            , disposed(false)
            , stopSweeper(false)
        {
            sweeper = std::thread([this]() { SweepLoop(); });
        }

        /// <summary>提供 <c>~MemoryCache</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~MemoryCache()
        {
            Dispose();
        }

        /// <summary>构造 <c>MemoryCache</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const MemoryCache&amp;</c>。</param>
        MemoryCache(const MemoryCache&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        MemoryCache& operator=(const MemoryCache&) = delete;

        /// <summary>进程级共享实例（对应 MemoryCache.Default）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static MemoryCache& Default()
        {
            static MemoryCache cache(String("Default"), 1024);
            return cache;
        }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return cacheName;
        }

        /// <summary>
        /// 当前条目数（含尚未被后台线程清理的过期项；需要用"干净"的计数
        /// 时先调用 TrimExpired 的效果由后台扫描保证）
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Count() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return entries.Count();
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity;
        }

        /// <summary>设置 <c>SetCapacity</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCapacity(SizeType value)
        {
            Collections::List<std::pair<String, Entry>> evicted;
            {
                std::lock_guard<std::mutex> lock(mutex);
                capacity = value;
                evicted = CollectOverCapacityLocked();
            }
            InvokeRemovedCallbacks(evicted, EvictionReason::Capacity);
        }

        // --------------------------------------------------------------------
        // 写入
        // --------------------------------------------------------------------
        /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="policy">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Set(const String& key, std::any value, const CacheItemPolicy& policy = CacheItemPolicy())
        {
            Collections::List<std::pair<String, Entry>> replaced;
            Collections::List<std::pair<String, Entry>> evicted;
            {
                std::lock_guard<std::mutex> lock(mutex);
                ThrowIfDisposed();
                Entry* existing = entries.TryGetValue(key);
                if (existing != nullptr)
                {
                    replaced.PushBack(std::make_pair(key, *existing));
                    entries.Erase(key);
                }
                Entry entry;
                entry.Value = std::move(value);
                entry.Policy = policy;
                entry.Created = Time::DateTime::Now();
                entry.LastAccess = entry.Created;
                entry.Sequence = ++sequenceCounter;
                entries.Insert(key, std::move(entry));
                evicted = CollectOverCapacityLocked();
            }
            InvokeRemovedCallbacks(replaced, EvictionReason::Replaced);
            InvokeRemovedCallbacks(evicted, EvictionReason::Capacity);
        }

        template <typename T>
        /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="policy">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Set(const String& key, const T& value, const CacheItemPolicy& policy = CacheItemPolicy())
        {
            Set(key, std::any(value), policy);
        }

        /// <summary>仅当 key 不存在时写入；返回是否写入</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="policy">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Add(const String& key, std::any value, const CacheItemPolicy& policy = CacheItemPolicy())
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                ThrowIfDisposed();
                if (entries.Contains(key))
                {
                    return false;
                }
                Entry entry;
                entry.Value = std::move(value);
                entry.Policy = policy;
                entry.Created = Time::DateTime::Now();
                entry.LastAccess = entry.Created;
                entry.Sequence = ++sequenceCounter;
                entries.Insert(key, std::move(entry));
            }
            return true;
        }

        template <typename T>
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="policy">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Add(const String& key, const T& value, const CacheItemPolicy& policy = CacheItemPolicy())
        {
            return Add(key, std::any(value), policy);
        }

        // --------------------------------------------------------------------
        // 读取
        // --------------------------------------------------------------------
        /// <summary>取出值副本；key 不存在或已过期返回空 any</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] std::any Get(const String& key)
        {
            std::any value;
            CacheItemPolicy expiredPolicy;
            bool expired = false;
            {
                std::lock_guard<std::mutex> lock(mutex);
                ThrowIfDisposed();
                Entry* entry = entries.TryGetValue(key);
                if (entry == nullptr)
                {
                    return std::any();
                }
                Time::DateTime now = Time::DateTime::Now();
                if (IsExpiredLocked(*entry, now))
                {
                    expiredPolicy = entry->Policy;
                    value = entry->Value;
                    entries.Erase(key);
                    expired = true;
                }
                else
                {
                    entry->LastAccess = now;
                    entry->Sequence = ++sequenceCounter;
                    return entry->Value;
                }
            }

            // 失效回调在锁外执行：回调里可以安全地再次访问缓存
            if (expired && expiredPolicy.RemovedCallback)
            {
                try
                {
                    expiredPolicy.RemovedCallback(
                        CacheEntryRemovedArguments(key, value, EvictionReason::Expired));
                }
                catch (...)
                {
                }
            }
            return std::any();
        }

        template <typename T>
        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const String& key, T& value)
        {
            std::any stored = Get(key);
            if (!stored.has_value())
            {
                return false;
            }
            const T* pointer = std::any_cast<T>(&stored);
            if (pointer == nullptr)
            {
                return false;
            }
            value = *pointer;
            return true;
        }

        template <typename T>
        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="defaultValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T Get(const String& key, const T& defaultValue)
        {
            T value{};
            if (TryGetValue(key, value))
            {
                return value;
            }
            return defaultValue;
        }

        /// <summary>存在就取，不存在就用工厂创建一个（工厂只在需要时执行一次）</summary>
        template <typename TFactory>
        auto GetOrCreate(const String& key, TFactory factory,
                         const CacheItemPolicy& policy = CacheItemPolicy())
            -> decltype(factory())
        {
            using TResult = decltype(factory());
            TResult value{};
            if (TryGetValue(key, value))
            {
                return value;
            }
            TResult created = factory();
            Set(key, created, policy);
            return created;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const String& key)
        {
            std::lock_guard<std::mutex> lock(mutex);
            ThrowIfDisposed();
            const Entry* entry = entries.TryGetValue(key);
            if (entry == nullptr)
            {
                return false;
            }
            return !IsExpiredLocked(*entry, Time::DateTime::Now());
        }

        // --------------------------------------------------------------------
        // 删除
        // --------------------------------------------------------------------
        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const String& key)
        {
            Entry removed;
            bool found = false;
            {
                std::lock_guard<std::mutex> lock(mutex);
                ThrowIfDisposed();
                Entry* entry = entries.TryGetValue(key);
                if (entry == nullptr)
                {
                    return false;
                }
                removed = *entry;
                entries.Erase(key);
                found = true;
            }
            if (found)
            {
                Collections::List<std::pair<String, Entry>> list;
                list.PushBack(std::make_pair(key, removed));
                InvokeRemovedCallbacks(list, EvictionReason::Removed);
            }
            return true;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear()
        {
            Collections::List<std::pair<String, Entry>> all;
            {
                std::lock_guard<std::mutex> lock(mutex);
                ThrowIfDisposed();
                for (const auto& pair : entries)
                {
                    all.PushBack(std::make_pair(pair.First, pair.Second));
                }
                entries.Clear();
            }
            InvokeRemovedCallbacks(all, EvictionReason::Removed);
        }

        /// <summary>按百分比裁剪（对应 .NET 的 Trim）</summary>
        /// <param name="percent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int64 Trim(Int32 percent)
        {
            if (percent <= 0 || percent > 100)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("percent");
            }
            Collections::List<std::pair<String, Entry>> evicted;
            {
                std::lock_guard<std::mutex> lock(mutex);
                ThrowIfDisposed();
                SizeType target = entries.Count() * static_cast<SizeType>(100 - percent) / 100;
                while (entries.Count() > target)
                {
                    String victim;
                    UInt64 oldest = 0xFFFFFFFFFFFFFFFFull;
                    for (const auto& pair : entries)
                    {
                        if (pair.Second.Sequence < oldest)
                        {
                            oldest = pair.Second.Sequence;
                            victim = pair.First;
                        }
                    }
                    if (victim.IsEmpty())
                    {
                        break;
                    }
                    Entry* entry = entries.TryGetValue(victim);
                    if (entry == nullptr)
                    {
                        break;
                    }
                    evicted.PushBack(std::make_pair(victim, *entry));
                    entries.Erase(victim);
                }
            }
            InvokeRemovedCallbacks(evicted, EvictionReason::Capacity);
            return static_cast<Int64>(evicted.Count());
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose()
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (disposed)
                {
                    return;
                }
                disposed = true;
                stopSweeper = true;   // 必须同时置位，否则扫描线程会一直等下去
            }
            sweeperSignal.notify_all();
            if (sweeper.joinable())
            {
                sweeper.join();
            }
            Collections::List<std::pair<String, Entry>> all;
            {
                std::lock_guard<std::mutex> lock(mutex);
                for (const auto& pair : entries)
                {
                    all.PushBack(std::make_pair(pair.First, pair.Second));
                }
                entries.Clear();
            }
            InvokeRemovedCallbacks(all, EvictionReason::Removed);
        }

    private:
        /// <summary>提供 <c>ThrowIfDisposed</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ThrowIfDisposed() const
        {
            if (disposed)
            {
                Runtime::ThrowHelpers::ThrowObjectDisposed("MemoryCache");
            }
        }
    };
}  // namespace ASL::Caching
