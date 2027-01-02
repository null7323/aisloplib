#pragma once

// ============================================================================
//  ASL/Reflection/Activator.h
//  按类型名创建实例 —— 对应 System.Activator.CreateInstance(string)
//
//  为什么是有“显式注册”的
//  --------------------------------------------------------------------------
//  .NET 的 Activator 能按名字创建对象，靠的是程序集元数据里每个类型都有
//  构造函数签名。C++ 编译完之后没有任何运行时类型信息能反推出“怎么 new”，
//  所以必须由代码显式登记工厂：注册一行、创建一次，没有反射魔法，也没有
//  宏展开的黑箱。
//
//      ASL::Activator::Register<Person>("Person");
//      Person* p = ASL::Activator::CreateInstance<Person>("Person");
//      delete p;
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 返回裸指针（`void*` 或模板版 `T*`），谁创建谁释放；不引入引用计数或
//    GC 语义——那会与“零开销”的目标冲突；
//  * 没有“按 Type 对象创建”，只用字符串名（C++ 没有 Type）；
//  * 名字区分大小写（与 .NET 的程序集内类型名一致）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <functional>
#include <map>
#include <mutex>
#include <string>

namespace ASL::Reflection
{
    /// <summary>类型 <c>Activator</c>：职责与用法见下列公开成员。</summary>
    class Activator
    {
    public:
        /// <summary>别名 <c>Factory</c>：等价于声明中的目标类型。</summary>
        using Factory = Delegate<void*()>;

        /// <summary>提供 <c>Activator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Activator() = delete;

        /// <summary>登记一个“无参构造”的类型；同名重复登记会覆盖（便于测试与热替换）</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <param name="factory">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void RegisterType(const String& typeName, Factory factory)
        {
            if (typeName.IsEmpty())
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentNullException>(String("typeName"));
            }
            if (!factory)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentNullException>(String("factory"));
            }
            std::lock_guard<std::mutex> guard(Sync());
            Registry()[ToKey(typeName)] = std::move(factory);
        }

        template <typename T>
        /// <summary>便捷重载：Register&lt;Person&gt;("Person")</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Register(const String& typeName)
        {
            static_assert(std::is_default_constructible_v<T>,
                          "Activator::Register<T> requires a default-constructible type");
            RegisterType(typeName, []() -> void* { return new T(); });
        }

        template <typename T, typename... TArgs>
        /// <summary>带构造参数的登记：Register&lt;Person&gt;("Person", 42, String("x"))</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Register(const String& typeName, TArgs&&... args)
        {
            auto captured = std::make_tuple(std::forward<TArgs>(args)...);
            RegisterType(typeName, [captured]() -> void* {
                return std::apply([](auto&&... values) -> void* {
                    return new T(values...);
                }, captured);
            });
        }

        /// <summary>按名字创建；未登记返回 nullptr（与 .NET 抛异常不同，这里给调用方选择权）</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* CreateInstance(const String& typeName)
        {
            std::lock_guard<std::mutex> guard(Sync());
            const auto found = Registry().find(ToKey(typeName));
            if (found == Registry().end())
            {
                return nullptr;
            }
            return found->second();
        }

        template <typename T>
        /// <summary>按名字创建并转成具体类型；未登记返回 nullptr</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T* CreateInstance(const String& typeName)
        {
            return static_cast<T*>(CreateInstance(typeName));
        }

        /// <summary>严格版：未登记时抛 InvalidOperationException（贴近 .NET 的行为）</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static void* CreateInstanceOrThrow(const String& typeName)
        {
            void* instance = CreateInstance(typeName);
            if (instance == nullptr)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("No parameterless constructor registered for type: ") + typeName);
            }
            return instance;
        }

        /// <summary>判断 <c>IsRegistered</c> 描述的条件是否成立。</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsRegistered(const String& typeName)
        {
            std::lock_guard<std::mutex> guard(Sync());
            return Registry().find(ToKey(typeName)) != Registry().end();
        }

        /// <summary>已登记的类型名（诊断用；顺序不保证）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static Collections::List<String> RegisteredTypeNames()
        {
            Collections::List<String> names;
            std::lock_guard<std::mutex> guard(Sync());
            for (const auto& entry : Registry())
            {
                names.PushBack(String(entry.first.c_str(), entry.first.size()));
            }
            return names;
        }

        /// <summary>清空注册表（测试用）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static void Clear()
        {
            std::lock_guard<std::mutex> guard(Sync());
            Registry().clear();
        }

    private:
        /// <summary>别名 <c>RegistryMap</c>：等价于声明中的目标类型。</summary>
        using RegistryMap = std::map<std::string, Factory>;

        /// <summary>提供 <c>Registry</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static RegistryMap& Registry()
        {
            static RegistryMap registry;
            return registry;
        }

        /// <summary>提供 <c>Sync</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static std::mutex& Sync()
        {
            static std::mutex mutex;
            return mutex;
        }

        /// <summary>提供 <c>ToKey</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static std::string ToKey(const String& typeName)
        {
            return std::string(typeName.Data(), typeName.Length());
        }
    };
}  // namespace ASL::Reflection
