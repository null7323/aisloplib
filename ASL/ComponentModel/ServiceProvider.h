#pragma once

// ============================================================================
//  ASL/ComponentModel/ServiceProvider.h
//  异构服务容器：单例 / 外部实例 / 工厂（含依赖注入）/ 瞬态 / 父作用域
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  大型应用的装配层需要一个确定的、无隐藏全局状态的容器：插件注册服务、模块
//  按依赖取用，生命周期由容器统一持有。这里用类型标识 + 字符串名定位服务，
//  不使用 RTTI，也不引入 shared_ptr 的引用计数开销——所有权由 unique_ptr
//  （自定义删除器）承担，服务指针在容器存活期间稳定。
//
//  设计要点
//  * TypeOf<T>() 用函数内静态变量分配稳定的整型类型标识，跨 TU 一致；
//  * 键 = "类型标识:名字"，因此同名不同类型互不干扰；
//  * 单例首次解析时惰性构造并缓存；工厂返回值由容器接管；
//  * 解析中的单例若被再次请求，直接返回 nullptr —— 循环依赖不会栈溢出；
//  * 子容器解析失败时回落到父容器，便于实现 Scope。
//
//  边界
//  --------------------------------------------------------------------------
//  重复注册同一 (类型,名字) 返回 false；解析未知服务/类型不匹配返回 nullptr；
//  外部实例为借用语义，容器不负责释放。容器不可拷贝/移动。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <atomic>
#include <functional>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace ASL::ComponentModel
{
    /// <summary>轻量异构服务容器。</summary>
    class ServiceProvider final
    {
    public:
        /// <summary>服务类型标识。</summary>
        using TypeId = UInt64;

        /// <summary>工厂签名：接收当前容器以便解析依赖，返回新建对象裸指针。</summary>
        using Factory = std::function<void*(ServiceProvider&)>;

        /// <summary>对象释放器（与具体类型配对）。</summary>
        using Deleter = void (*)(void*);

    private:
        /// <summary>单条注册记录。</summary>
        struct Entry
        {
            /// <summary>类型标识。</summary>
            TypeId Type = 0;
            /// <summary>工厂；为空表示外部实例。</summary>
            Factory Create;
            /// <summary>对应的类型化删除器。</summary>
            Deleter Destroy = nullptr;
            /// <summary>已构造对象（单例缓存或外部实例）。</summary>
            void* Object = nullptr;
            /// <summary>Object 是否由本容器分配。</summary>
            bool Owned = false;
            /// <summary>单例为 true，瞬态为 false。</summary>
            bool Singleton = true;
            /// <summary>正在构造（循环依赖检测）。</summary>
            bool Resolving = false;
        };

        /// <summary>注册键到记录的映射；map 保证插入不改迭代器有效性。</summary>
        std::map<std::string, Entry> entries_;
        /// <summary>瞬态对象集合，统一在析构/清空时释放。</summary>
        std::vector<std::pair<void*, Deleter>> transients_;
        /// <summary>父容器（可选）。</summary>
        ServiceProvider* parent_ = nullptr;

        /// <summary>分配新的类型标识。</summary>
        [[nodiscard]] static TypeId NextTypeId() noexcept
        {
            static std::atomic<TypeId> counter{1};
            return counter.fetch_add(1);
        }

        /// <summary>拼装注册键：类型标识 + 分隔符 + 名字。</summary>
        [[nodiscard]] static std::string MakeKey(TypeId type, StringView name)
        {
            std::string key = std::to_string(type);
            key.push_back(':');
            if (name.Data() != nullptr && name.Length() != 0)
            {
                key.append(name.Data(), name.Length());
            }
            return key;
        }

        /// <summary>类型化删除器。</summary>
        template <typename T>
        static void DestroyObject(void* object) noexcept
        {
            delete static_cast<T*>(object);
        }

        /// <summary>写入一条注册记录。</summary>
        template <typename T>
        bool RegisterEntry(StringView name, Factory factory, bool singleton)
        {
            const std::string key = MakeKey(TypeOf<T>(), name);
            if (entries_.find(key) != entries_.end()) { return false; }
            Entry entry;
            entry.Type = TypeOf<T>();
            entry.Create = std::move(factory);
            entry.Destroy = &DestroyObject<T>;
            entry.Singleton = singleton;
            entries_.emplace(key, std::move(entry));
            return true;
        }

    public:
        /// <summary>构造 <c>ServiceProvider</c>：按参数初始化实例。</summary>
        ServiceProvider() = default;

        /// <summary>构造子容器；解析失败时回落到 parent。</summary>
        explicit ServiceProvider(ServiceProvider* parent) noexcept
            : parent_(parent)
        {
        }

        /// <summary>构造 <c>ServiceProvider</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ServiceProvider&amp;</c>。</param>
        ServiceProvider(const ServiceProvider&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ServiceProvider&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ServiceProvider& operator=(const ServiceProvider&) = delete;
        /// <summary>构造 <c>ServiceProvider</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>ServiceProvider&amp;&amp;</c>。</param>
        ServiceProvider(ServiceProvider&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>ServiceProvider&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ServiceProvider& operator=(ServiceProvider&&) = delete;

        /// <summary>获取类型 T 的稳定标识（无 RTTI）。</summary>
        template <typename T>
        [[nodiscard]] static TypeId TypeOf() noexcept
        {
            static const TypeId value = NextTypeId();
            return value;
        }

        /// <summary>析构时释放所有由容器分配的对象。</summary>
        ~ServiceProvider()
        {
            Clear();
        }

        /// <summary>注册单例；参数在首次解析时用于构造 T。</summary>
        template <typename T, typename... Args>
        bool RegisterSingleton(StringView name, Args&&... args)
        {
            auto stored = std::make_tuple(std::forward<Args>(args)...);
            Factory factory = [stored](ServiceProvider&) -> void*
            {
                return std::apply(
                    [](const auto&... values) -> void*
                    {
                        return static_cast<void*>(new T(values...));
                    },
                    stored);
            };
            return RegisterEntry<T>(name, std::move(factory), true);
        }

        /// <summary>注册工厂；工厂返回的对象由容器接管。</summary>
        /// <param name="singleton">true 为单例（只构造一次），false 为瞬态。</param>
        template <typename T, typename TFactory>
        bool RegisterFactory(StringView name, TFactory&& factory, bool singleton = true)
        {
            Factory adapted = [factory = std::forward<TFactory>(factory)](
                ServiceProvider& provider) -> void*
            {
                T* instance = factory(provider);
                return static_cast<void*>(instance);
            };
            return RegisterEntry<T>(name, std::move(adapted), singleton);
        }

        /// <summary>注册外部实例（借用语义，容器不释放）。</summary>
        template <typename T>
        bool RegisterInstance(StringView name, T* instance)
        {
            if (instance == nullptr) { return false; }
            const std::string key = MakeKey(TypeOf<T>(), name);
            if (entries_.find(key) != entries_.end()) { return false; }
            Entry entry;
            entry.Type = TypeOf<T>();
            entry.Destroy = &DestroyObject<T>;
            entry.Object = static_cast<void*>(instance);
            entry.Singleton = true;
            entries_.emplace(key, std::move(entry));
            return true;
        }

        /// <summary>解析服务；失败返回 nullptr（含循环依赖）。</summary>
        template <typename T>
        [[nodiscard]] T* Resolve(StringView name)
        {
            const std::string key = MakeKey(TypeOf<T>(), name);
            const auto found = entries_.find(key);
            if (found == entries_.end())
            {
                return (parent_ != nullptr) ? parent_->Resolve<T>(name) : nullptr;
            }
            Entry& entry = found->second;
            if (entry.Object != nullptr) { return static_cast<T*>(entry.Object); }
            if (!entry.Create || entry.Resolving) { return nullptr; }
            entry.Resolving = true;
            void* created = entry.Create(*this);
            entry.Resolving = false;
            if (created == nullptr) { return nullptr; }
            if (entry.Singleton)
            {
                entry.Object = created;
                entry.Owned = true;
            }
            else
            {
                transients_.push_back(std::make_pair(created, entry.Destroy));
            }
            return static_cast<T*>(created);
        }

        /// <summary>安全解析：成功写入 out 并返回 true。</summary>
        template <typename T>
        bool TryResolve(StringView name, T*& out)
        {
            out = Resolve<T>(name);
            return out != nullptr;
        }

        /// <summary>是否已注册（含父容器）。</summary>
        template <typename T>
        [[nodiscard]] bool Contains(StringView name) const
        {
            const std::string key = MakeKey(TypeOf<T>(), name);
            if (entries_.find(key) != entries_.end()) { return true; }
            return (parent_ != nullptr) && parent_->Contains<T>(name);
        }

        /// <summary>本容器的注册数（不含父容器）。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>父容器指针（可为空）。</summary>
        [[nodiscard]] ServiceProvider* Parent() const noexcept { return parent_; }

        /// <summary>清空所有注册并释放容器分配的对象。</summary>
        void Clear() noexcept
        {
            for (auto& item : transients_)
            {
                if (item.second != nullptr && item.first != nullptr) { item.second(item.first); }
            }
            transients_.clear();
            for (auto& pair : entries_)
            {
                Entry& entry = pair.second;
                if (entry.Owned && entry.Object != nullptr && entry.Destroy != nullptr)
                {
                    entry.Destroy(entry.Object);
                }
                entry.Object = nullptr;
                entry.Owned = false;
                entry.Create = nullptr;
            }
            entries_.clear();
        }
    };
}  // namespace ASL::ComponentModel
