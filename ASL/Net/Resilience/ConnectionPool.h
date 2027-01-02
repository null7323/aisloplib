#pragma once

// ============================================================================
//  ASL/Net/Resilience/ConnectionPool.h
//  按键连接池：空闲连接借还、每键上限、空闲过期清理
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 键是端点字符串（如 "10.0.0.1:8080"），值是任意可移动对象（Socket、
//    自定义连接包装等），由调用方负责真实连接的建立与关闭语义；
//  * Acquire 优先取空闲连接（LIFO 复用热连接），没有则返回空让调用方新建；
//  * Release 归还连接；空闲数超上限时转交丢弃回调交还调用方关闭；
//  * PurgeIdle 清理超过空闲时限的连接（keep-alive 过期场景）。
//
//  与 NetTransportTools.h 的 ConnectionPoolPolicy 的分工：Policy 是容量钳制
//  与空闲回收的纯策略计算；本类是持有连接对象的运行时容器。
//
//  非线程安全：多线程使用需外部同步（HttpClient 既有缓存即单连接特例）。
// ============================================================================

#include "../../Collections/Dictionary.h"
#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Memory/Pointer.h"
#include "../../String.h"

#include <utility>

namespace ASL::Net::Resilience
{
    /// <summary>按键复用的连接池。</summary>
    /// <typeparam name="T">被池化的连接对象类型（需可移动）。</typeparam>
    template <typename T>
    class ConnectionPool final
    {
    public:
        /// <summary>池化的连接对象句柄。</summary>
        using Handle = Memory::SharedPointer<T>;

        /// <summary>以默认参数构造：每键空闲上限 4，空闲时限 60 秒。</summary>
        ConnectionPool() noexcept = default;

        /// <summary>构造连接池。</summary>
        /// <param name="maxIdlePerKey">每键保留的空闲连接上限（至少 1）。</param>
        /// <param name="idleTimeoutMs">空闲连接过期时长（毫秒，至少 1）。</param>
        ConnectionPool(UInt32 maxIdlePerKey, Int64 idleTimeoutMs) noexcept
            : maxIdlePerKey_(maxIdlePerKey < 1u ? 1u : maxIdlePerKey)
            , idleTimeoutMs_(idleTimeoutMs < 1 ? 1 : idleTimeoutMs)
        {}

        /// <summary>注册连接被丢弃时的回调（调用方在此关闭真实连接）。</summary>
        /// <param name="discard">回调函数；参数为被丢弃的连接句柄。</param>
        void SetDiscardHandler(void (*discard)(const Handle&)) noexcept
        {
            discard_ = discard;
        }

        /// <summary>从池中取出该键的一个空闲连接（LIFO，优先热连接）。</summary>
        /// <param name="key">端点键。</param>
        /// <returns>空闲连接句柄；池中无空闲返回空句柄。</returns>
        [[nodiscard]] Handle Acquire(const String& key)
        {
            Pool* pool = pools.TryGetValue(key);
            if (pool == nullptr || pool->idle.IsEmpty())
            {
                ++misses_;
                return Handle();
            }
            IdleSlot slot = std::move(pool->idle[pool->idle.Count() - 1u]);
            pool->idle.RemoveAt(pool->idle.Count() - 1u);
            ++hits_;
            return std::move(slot.connection);
        }

        /// <summary>归还连接到该键的空闲池；超出上限或池已满时转交丢弃回调。</summary>
        /// <param name="key">端点键。</param>
        /// <param name="connection">要归还的连接句柄。</param>
        /// <param name="nowMs">当前时刻（毫秒，写入空闲起始时间）。</param>
        /// <returns>入池返回 true；被丢弃返回 false。</returns>
        bool Release(const String& key, Handle connection, Int64 nowMs)
        {
            if (!connection)
            {
                return false;
            }
            Pool* pool = pools.TryGetValue(key);
            if (pool == nullptr)
            {
                Pool fresh;
                pools.InsertOrAssign(key, std::move(fresh));
                pool = pools.TryGetValue(key);
            }
            if (pool->idle.Count() >= maxIdlePerKey_)
            {
                Discard(connection);
                return false;
            }
            IdleSlot slot;
            slot.connection = std::move(connection);
            slot.idleSinceMs = nowMs;
            pool->idle.Add(std::move(slot));
            return true;
        }

        /// <summary>清理所有键下超过空闲时限的连接。</summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>清理掉的连接数。</returns>
        SizeType PurgeIdle(Int64 nowMs)
        {
            SizeType removed = 0;
            for (auto it = pools.Begin(); it != pools.End(); ++it)
            {
                Pool& pool = it->Second;
                SizeType write = 0;
                for (SizeType i = 0; i < pool.idle.Count(); ++i)
                {
                    if (nowMs - pool.idle[i].idleSinceMs >= idleTimeoutMs_)
                    {
                        Discard(pool.idle[i].connection);
                        ++removed;
                        continue;
                    }
                    if (write != i)
                    {
                        pool.idle[write] = std::move(pool.idle[i]);
                    }
                    ++write;
                }
                while (pool.idle.Count() > write)
                {
                    pool.idle.RemoveAt(pool.idle.Count() - 1u);
                }
            }
            return removed;
        }

        /// <summary>清空全部空闲连接（全部转交丢弃回调）。</summary>
        void Clear()
        {
            for (auto it = pools.Begin(); it != pools.End(); ++it)
            {
                for (SizeType i = 0; i < it->Second.idle.Count(); ++i)
                {
                    Discard(it->Second.idle[i].connection);
                }
            }
            pools.Clear();
        }

        /// <summary>取得全部键的空闲连接总数。</summary>
        /// <returns>空闲连接数。</returns>
        [[nodiscard]] SizeType IdleCount() const noexcept
        {
            SizeType total = 0;
            for (auto it = pools.Begin(); it != pools.End(); ++it)
            {
                total += it->Second.idle.Count();
            }
            return total;
        }

        /// <summary>取得命中数（Acquire 拿到空闲连接的次数）。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] UInt64 Hits() const noexcept { return hits_; }

        /// <summary>取得未命中数（Acquire 时无空闲连接的次数）。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] UInt64 Misses() const noexcept { return misses_; }

    private:
        /// <summary>单个空闲连接槽位。</summary>
        struct IdleSlot final
        {
            /// <summary>空闲连接。</summary>
            Handle connection;
            /// <summary>进入空闲的时刻（毫秒）。</summary>
            Int64 idleSinceMs = 0;
        };

        /// <summary>单键的空闲连接列表。</summary>
        struct Pool final
        {
            /// <summary>空闲连接栈（LIFO 复用）。</summary>
            Collections::List<IdleSlot> idle;
        };

        /// <summary>交还丢弃回调或直接释放。</summary>
        /// <param name="connection">要处置的连接句柄。</param>
        void Discard(const Handle& connection)
        {
            if (discard_ != nullptr)
            {
                discard_(connection);
            }
        }

        /// <summary>键到空闲池的映射。</summary>
        Collections::Dictionary<String, Pool> pools;
        /// <summary>每键空闲连接上限。</summary>
        UInt32 maxIdlePerKey_ = 4u;
        /// <summary>空闲过期时长（毫秒）。</summary>
        Int64 idleTimeoutMs_ = 60000;
        /// <summary>丢弃回调。</summary>
        void (*discard_)(const Handle&) = nullptr;
        /// <summary>命中计数。</summary>
        UInt64 hits_ = 0;
        /// <summary>未命中计数。</summary>
        UInt64 misses_ = 0;
    };
}  // namespace ASL::Net::Resilience
