#pragma once

// ============================================================================
//  Extension/Signal.h
//  类型化信号槽与事件总线（.NET event / Boost.Signals2 风格的极简实现）
//
//  内容
//  --------------------------------------------------------------------------
//    Subscription       —— RAII 订阅令牌，析构自动断连，可移动不可拷贝
//    Signal<Args...>    —— 编译期确定参数类型的信号，按订阅顺序同步触发
//    EventBus           —— 字符串主题 + 编译期类型键的事件总线（不用 RTTI）
//
//  设计约定
//  --------------------------------------------------------------------------
//    * 不使用 shared_ptr / weak_ptr：槽由信号自身持有，Unsubscribe 只做标记，
//      发射期间延迟压缩，保证回调里退订不会让迭代器失效；
//    * Emit 使用**回调快照**：本次发射中新增/退订的槽从下一次发射起生效；
//    * 同步触发，不做队列、不跨线程；多线程场景请自行加锁；
//    * 生命周期：Subscription 不得比产生它的 Signal / EventBus 活得更久
//      （与绝大多数 C++ 信号库一致，析构顺序由调用方负责）。
// ============================================================================

#include "../../ASL/Core/Delegate.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <functional>
#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Utility
{
    /// <summary>RAII 订阅令牌。</summary>
    class Subscription final
    {
    private:
        /// <summary>断连动作。</summary>
        Delegate<void()> disconnect_;

    public:
        /// <summary>构造空令牌。</summary>
        Subscription() = default;

        /// <summary>由断连动作构造令牌。</summary>
        /// <param name="action">断连动作。</param>
        explicit Subscription(Delegate<void()> action)
            : disconnect_(std::move(action))
        {}

        /// <summary>析构时自动断连。</summary>
        ~Subscription() { Disconnect(); }

        /// <summary>移动构造。</summary>
        /// <param name="other">源令牌。</param>
        Subscription(Subscription&& other) noexcept = default;

        /// <summary>移动赋值（先断开当前连接）。</summary>
        /// <param name="other">源令牌。</param>
        /// <returns>自身引用。</returns>
        Subscription& operator=(Subscription&& other) noexcept
        {
            if (this != &other)
            {
                Disconnect();
                disconnect_ = std::move(other.disconnect_);
            }
            return *this;
        }

        /// <summary>禁止拷贝。</summary>
        Subscription(const Subscription&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        Subscription& operator=(const Subscription&) = delete;

        /// <summary>是否仍保持连接。</summary>
        /// <returns>已连接时 true。</returns>
        [[nodiscard]] bool IsConnected() const noexcept
        {
            return static_cast<bool>(disconnect_);
        }

        /// <summary>主动断连（幂等）。</summary>
        void Disconnect() noexcept
        {
            if (!disconnect_) { return; }
            Delegate<void()> action = std::move(disconnect_);
            disconnect_ = nullptr;
            action();
        }
    };

    /// <summary>类型化信号。</summary>
    /// <typeparam name="Args">回调参数类型。</typeparam>
    template <typename... Args>
    class Signal final
    {
    public:
        /// <summary>回调函数类型。</summary>
        using Handler = Delegate<void(Args...)>;

    private:
        /// <summary>槽。</summary>
        struct Slot
        {
            /// <summary>订阅编号。</summary>
            UInt64 Id = 0;
            /// <summary>回调。</summary>
            Handler Callback;
            /// <summary>是否仍有效。</summary>
            bool Active = true;
        };

        /// <summary>槽数组（按订阅顺序）。</summary>
        std::vector<Slot> slots_;
        /// <summary>下一个订阅编号。</summary>
        UInt64 nextId_ = 1;
        /// <summary>当前发射嵌套层数。</summary>
        mutable SizeType emissionDepth_ = 0;

        /// <summary>清掉失效槽（仅在非发射期间调用）。</summary>
        void Compact()
        {
            slots_.erase(std::remove_if(slots_.begin(), slots_.end(),
                                        [](const Slot& slot) { return !slot.Active; }),
                         slots_.end());
        }

    public:
        /// <summary>构造空信号。</summary>
        Signal() = default;

        /// <summary>禁止拷贝（回调按对象身份注册）。</summary>
        Signal(const Signal&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        Signal& operator=(const Signal&) = delete;

        /// <summary>订阅并返回编号。</summary>
        /// <param name="handler">回调函数。</param>
        /// <returns>订阅编号。</returns>
        [[nodiscard]] UInt64 Subscribe(Handler handler)
        {
            if (!handler)
            {
                return 0;
            }
            if (emissionDepth_ == 0) { Compact(); }
            Slot slot;
            slot.Id = nextId_++;
            slot.Callback = std::move(handler);
            slots_.push_back(std::move(slot));
            return slots_.back().Id;
        }

        /// <summary>订阅并返回 RAII 令牌。</summary>
        /// <param name="handler">回调函数。</param>
        /// <returns>订阅令牌。</returns>
        [[nodiscard]] Subscription Connect(Handler handler)
        {
            const UInt64 id = Subscribe(std::move(handler));
            if (id == 0) { return Subscription(); }
            return Subscription([this, id]() { (void)Unsubscribe(id); });
        }

        /// <summary>按编号退订。</summary>
        /// <param name="id">订阅编号。</param>
        /// <returns>找到并退订时 true。</returns>
        bool Unsubscribe(UInt64 id) noexcept
        {
            bool found = false;
            for (Slot& slot : slots_)
            {
                if (slot.Id == id && slot.Active)
                {
                    slot.Active = false;
                    found = true;
                    break;
                }
            }
            if (found && emissionDepth_ == 0) { Compact(); }
            return found;
        }

        /// <summary>活跃订阅数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType SubscriberCount() const noexcept
        {
            SizeType count = 0;
            for (const Slot& slot : slots_)
            {
                if (slot.Active) { ++count; }
            }
            return count;
        }

        /// <summary>同步触发所有活跃回调（使用快照）。</summary>
        /// <param name="args">回调参数。</param>
        void Emit(Args... args) const
        {
            std::vector<Handler> snapshot;
            snapshot.reserve(slots_.size());
            for (const Slot& slot : slots_)
            {
                if (slot.Active) { snapshot.push_back(slot.Callback); }
            }
            ++emissionDepth_;
            for (const Handler& handler : snapshot) { handler(args...); }
            --emissionDepth_;
        }

        /// <summary>清空所有订阅。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.Active = false; }
            if (emissionDepth_ == 0) { slots_.clear(); }
        }
    };

    /// <summary>按主题与负载类型分发的事件总线。</summary>
    class EventBus final
    {
    private:
        /// <summary>总线槽。</summary>
        struct Slot
        {
            /// <summary>订阅编号。</summary>
            UInt64 Id = 0;
            /// <summary>主题。</summary>
            String Topic;
            /// <summary>负载类型键。</summary>
            UInt64 TypeKey = 0;
            /// <summary>类型擦除后的调用器。</summary>
            Delegate<void(const void*)> Invoke;
            /// <summary>是否仍有效。</summary>
            bool Active = true;
        };

        /// <summary>槽数组。</summary>
        std::vector<Slot> slots_;
        /// <summary>下一个订阅编号。</summary>
        UInt64 nextId_ = 1;
        /// <summary>发射嵌套层数。</summary>
        mutable SizeType emissionDepth_ = 0;

        /// <summary>按类型生成进程内唯一的键（不依赖 RTTI）。</summary>
        /// <typeparam name="T">负载类型。</typeparam>
        /// <returns>类型键。</returns>
        /// <remarks>地址先转 NativeUnsignedInteger 整数域；UIntPtr 现为 void* 无法 static_cast 到整数。</remarks>
        template <typename T>
        [[nodiscard]] static UInt64 KeyOf() noexcept
        {
            static char marker = 0;
            return static_cast<UInt64>(reinterpret_cast<NativeUnsignedInteger>(&marker));
        }

        /// <summary>清掉失效槽。</summary>
        void Compact()
        {
            slots_.erase(std::remove_if(slots_.begin(), slots_.end(),
                                        [](const Slot& slot) { return !slot.Active; }),
                         slots_.end());
        }

    public:
        /// <summary>构造空总线。</summary>
        EventBus() = default;

        /// <summary>禁止拷贝。</summary>
        EventBus(const EventBus&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        EventBus& operator=(const EventBus&) = delete;

        template <typename T>
        /// <summary>订阅某主题上类型为 T 的事件。</summary>
        /// <typeparam name="T">负载类型。</typeparam>
        /// <param name="topic">主题。</param>
        /// <param name="handler">回调。</param>
        /// <returns>RAII 订阅令牌；回调为空时返回空令牌。</returns>
        [[nodiscard]] Subscription Subscribe(const String& topic,
                                             Delegate<void(const T&)> handler)
        {
            if (!handler) { return Subscription(); }
            if (emissionDepth_ == 0) { Compact(); }
            using KeyType = std::remove_cv_t<std::remove_reference_t<T>>;
            Slot slot;
            slot.Id = nextId_++;
            slot.Topic = topic;
            slot.TypeKey = KeyOf<KeyType>();
            slot.Invoke = [handler](const void* payload)
            {
                handler(*static_cast<const KeyType*>(payload));
            };
            slots_.push_back(std::move(slot));
            const UInt64 id = slots_.back().Id;
            return Subscription([this, id]() { (void)Unsubscribe(id); });
        }

        /// <summary>按编号退订。</summary>
        /// <param name="id">订阅编号。</param>
        /// <returns>找到并退订时 true。</returns>
        bool Unsubscribe(UInt64 id) noexcept
        {
            bool found = false;
            for (Slot& slot : slots_)
            {
                if (slot.Id == id && slot.Active)
                {
                    slot.Active = false;
                    found = true;
                    break;
                }
            }
            if (found && emissionDepth_ == 0) { Compact(); }
            return found;
        }

        template <typename T>
        /// <summary>向某主题发布类型为 T 的事件。</summary>
        /// <typeparam name="T">负载类型。</typeparam>
        /// <param name="topic">主题。</param>
        /// <param name="payload">负载。</param>
        /// <returns>被调用的订阅者数量。</returns>
        [[nodiscard]] SizeType Publish(const String& topic, const T& payload) const
        {
            using KeyType = std::remove_cv_t<std::remove_reference_t<T>>;
            const UInt64 key = KeyOf<KeyType>();
            std::vector<Delegate<void(const void*)>> snapshot;
            for (const Slot& slot : slots_)
            {
                if (slot.Active && slot.TypeKey == key && slot.Topic == topic)
                {
                    snapshot.push_back(slot.Invoke);
                }
            }
            ++emissionDepth_;
            for (const auto& invoke : snapshot) { invoke(&payload); }
            --emissionDepth_;
            return snapshot.size();
        }

        /// <summary>活跃订阅数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType SubscriberCount() const noexcept
        {
            SizeType count = 0;
            for (const Slot& slot : slots_)
            {
                if (slot.Active) { ++count; }
            }
            return count;
        }

        /// <summary>清空所有订阅。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.Active = false; }
            if (emissionDepth_ == 0) { slots_.clear(); }
        }
    };
}
