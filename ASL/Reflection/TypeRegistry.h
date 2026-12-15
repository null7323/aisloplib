#pragma once

// ============================================================================
//  ASL/Reflection/TypeRegistry.h
//  类型注册表与登记宏
//
//  用法（在全局作用域写一次即可）：
//  --------------------------------------------------------------------------
//      struct Person
//      {
//          String Name;
//          int    Age;
//          double Height;
//          String Greet() const { return String("Hi, ") + Name; }
//      };
//
//      ASL_REFLECT_BEGIN(Person, "Person")
//          builder.Field<&Person::Name>("Name");
//          builder.Field<&Person::Age>("Age");
//          builder.Field<&Person::Height>("Height");
//          builder.Method<&Person::Greet>("Greet");
//      ASL_REFLECT_END(Person)
//
//      // 运行时
//      const TypeInfo* info = TypeRegistry::Find("Person");
//      info->Describe(&person);
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. TypeInfo 在首次访问时惰性构建（函数内静态变量，线程安全），
//     指针在整个进程生命周期内稳定，可以安全缓存。
//  2. 宏展开只产生"一个 Reflector 特化 + 一个匿名命名空间的注册哨兵"，
//     不污染用户的命名空间。
//  3. 未登记类型也能安全使用 TypeOf<T>()，只是字段列表为空。
// ============================================================================

#include "TypeInfo.h"
#include "../Runtime/Convert.h"

#include <cstdlib>
#include <cstring>

namespace ASL::Reflection
{
    // 前置声明：注册表与构建器互相引用，构建器的完整定义放在文件后半部分
    template <typename T>
    class TypeInfoBuilder;

    // ------------------------------------------------------------------------
    // 用户可特化的反射描述器；默认表示"未登记"
    // ------------------------------------------------------------------------
    template <typename T>
    /// <summary>类型 <c>Reflector</c>：职责与用法见下列公开成员。</summary>
    struct Reflector
    {
        /// <summary>标记该类型是否已登记（供 IsReflectedV 与 Field 的嵌套描述使用）</summary>
        [[maybe_unused]] static constexpr bool IsReflected = false;
        /// <summary>保存 <c>StaticName</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* StaticName = "";
        /// <summary>提供 <c>Describe</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Describe(TypeInfoBuilder<T>& builder)
        {
            (void)builder;
        }
    };

    template <typename T>
    /// <summary>保存 <c>IsReflectedV</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr bool IsReflectedV = Reflector<RemoveCvRef<T>>::IsReflected;



    // ========================================================================
    //  TypeRegistry
    // ========================================================================
    /// <summary>类型 <c>TypeRegistry</c>：职责与用法见下列公开成员。</summary>
    class TypeRegistry
    {
    private:
        /// <summary>类型 <c>Entry</c>：职责与用法见下列公开成员。</summary>
        struct Entry
        {
            /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
            const char* name;
            const TypeInfo& (*factory)();
        };

        /// <summary>提供 <c>Entries</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Collections::List<Entry>& Entries()
        {
            static Collections::List<Entry> entries;
            return entries;
        }

    public:
        template <typename T>
        /// <summary>取得（必要时构建）类型描述</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const TypeInfo& TypeOf()
        {
            using Plain = RemoveCvRef<T>;
            static const TypeInfo info = []() -> TypeInfo
            {
                TypeInfo result(Reflector<Plain>::StaticName, sizeof(Plain), alignof(Plain));
                TypeInfoBuilder<Plain> builder(result);
                Reflector<Plain>::Describe(builder);
                return result;
            }();
            return info;
        }

        template <typename T>
        /// <summary>按名字登记类型（幂等：重复登记同名类型只保留第一份）</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Register(const char* name)
        {
            Collections::List<Entry>& entries = Entries();
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (entries[i].name == name || std::strcmp(entries[i].name, name) == 0)
                {
                    return;
                }
            }
            entries.PushBack(Entry{ name, &TypeOf<T> });
        }

        /// <summary>按名字查找</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const TypeInfo* Find(const char* name) noexcept
        {
            if (name == nullptr)
            {
                return nullptr;
            }
            for (SizeType i = 0; i < Entries().Count(); ++i)
            {
                if (std::strcmp(Entries()[i].name, name) == 0)
                {
                    return &Entries()[i].factory();
                }
            }
            return nullptr;
        }

        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static const TypeInfo* Find(std::string_view name) noexcept
        {
            for (SizeType i = 0; i < Entries().Count(); ++i)
            {
                if (name == Entries()[i].name)
                {
                    return &Entries()[i].factory();
                }
            }
            return nullptr;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static SizeType Count() noexcept
        {
            return Entries().Count();
        }

        /// <summary>提供 <c>At</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const TypeInfo& At(SizeType index) noexcept
        {
            return Entries()[index].factory();
        }

        /// <summary>提供 <c>NameAt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* NameAt(SizeType index) noexcept
        {
            return Entries()[index].name;
        }
    };

    // ========================================================================
    //  TypeInfoBuilder<T> —— 在 Describe 中登记字段 / 方法
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>TypeInfoBuilder</c>：职责与用法见下列公开成员。</summary>
    class TypeInfoBuilder
    {
    private:
        /// <summary>保存 <c>target</c> 的状态；类型与取值范围见声明。</summary>
        TypeInfo& target;

    public:
        /// <summary>提供 <c>TypeInfoBuilder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="typeInfo">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TypeInfoBuilder(TypeInfo& typeInfo) noexcept
            : target(typeInfo)
        {}

        template <auto MemberPointer>
        /// <summary>
        /// 登记数据成员：builder.Field&lt;&amp;Person::Age&gt;("Age")
        ///
        /// 成员指针必须作为模板参数传入：字段访问器是"无捕获 lambda"，
        /// 只有编译期常量才能转换成普通函数指针（这样也不需要
        /// offsetof 式的未定义行为）。
        /// </summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Field(const char* name)
        {
            static_assert(std::is_member_object_pointer_v<decltype(MemberPointer)>,
                          "Field() requires a pointer to data member.");

            using MemberType = RemoveCvRef<decltype(std::declval<T&>().*MemberPointer)>;

            auto getter = [](void* instance) -> void*
            {
                return static_cast<void*>(&(static_cast<T*>(instance)->*MemberPointer));
            };
            auto constGetter = [](const void* instance) -> const void*
            {
                return static_cast<const void*>(&(static_cast<const T*>(instance)->*MemberPointer));
            };

            // 若成员类型本身也登记过，交给它的描述器递归输出
            String (*provider)(const void*) = nullptr;
            const TypeInfo* (*nestedProvider)() = nullptr;
            if constexpr (IsReflectedV<MemberType>)
            {
                provider = [](const void* instance) -> String
                {
                    return TypeRegistry::TypeOf<MemberType>().Describe(instance);
                };
                nestedProvider = []() -> const TypeInfo*
                {
                    return &TypeRegistry::TypeOf<MemberType>();
                };
            }

            // 字段级编解码：
            //   1. 成员类型特化了 FieldCodec —— 用用户提供的实现；
            //   2. 标量（整数 / 浮点 / bool / 字符串）—— 挂上默认的文本编解码，
            //      这样反射层就天然支持"读出来 + 写回去"（TypeDescriptor 依赖它）。
            String (*encoder)(const void*) = nullptr;
            bool (*decoder)(const char*, SizeType, void*) = nullptr;
            if constexpr (FieldCodec<MemberType>::IsDefined)
            {
                encoder = [](const void* instance) -> String
                {
                    return FieldCodec<MemberType>::Encode(*static_cast<const MemberType*>(instance));
                };
                decoder = [](const char* text, SizeType length, void* instance) -> bool
                {
                    return FieldCodec<MemberType>::Decode(String(text, length),
                                                          *static_cast<MemberType*>(instance));
                };
            }
            else if constexpr (std::is_same_v<MemberType, bool>)
            {
                encoder = [](const void* instance) -> String
                {
                    return *static_cast<const bool*>(instance) ? String("true") : String("false");
                };
                decoder = [](const char* text, SizeType length, void* instance) -> bool
                {
                    const String value(text, length);
                    if (value == "true" || value == "1")
                    {
                        *static_cast<bool*>(instance) = true;
                        return true;
                    }
                    if (value == "false" || value == "0")
                    {
                        *static_cast<bool*>(instance) = false;
                        return true;
                    }
                    return false;
                };
            }
            else if constexpr (std::is_integral_v<MemberType>)
            {
                encoder = [](const void* instance) -> String
                {
                    return Runtime::Convert::ToString(
                        static_cast<Int64>(*static_cast<const MemberType*>(instance)));
                };
                decoder = [](const char* text, SizeType length, void* instance) -> bool
                {
                    const String value(text, length);
                    const char* begin = value.CStr();
                    if (begin == nullptr || *begin == '\0')
                    {
                        return false;
                    }
                    char* end = nullptr;
                    const long long parsed = std::strtoll(begin, &end, 10);
                    if (end == begin || *end != '\0')
                    {
                        return false;
                    }
                    *static_cast<MemberType*>(instance) = static_cast<MemberType>(parsed);
                    return true;
                };
            }
            else if constexpr (std::is_floating_point_v<MemberType>)
            {
                encoder = [](const void* instance) -> String
                {
                    return Runtime::Convert::ToString(
                        static_cast<double>(*static_cast<const MemberType*>(instance)));
                };
                decoder = [](const char* text, SizeType length, void* instance) -> bool
                {
                    const String value(text, length);
                    const char* begin = value.CStr();
                    if (begin == nullptr || *begin == '\0')
                    {
                        return false;
                    }
                    char* end = nullptr;
                    const double parsed = std::strtod(begin, &end);
                    if (end == begin || *end != '\0')
                    {
                        return false;
                    }
                    *static_cast<MemberType*>(instance) = static_cast<MemberType>(parsed);
                    return true;
                };
            }
            else if constexpr (std::is_same_v<MemberType, String>)
            {
                encoder = [](const void* instance) -> String
                {
                    return *static_cast<const String*>(instance);
                };
                decoder = [](const char* text, SizeType length, void* instance) -> bool
                {
                    *static_cast<String*>(instance) = String(text, length);
                    return true;
                };
            }

            target.AddField(FieldInfo(name,
                                      Implementation::TypeNameView<MemberType>(),
                                      sizeof(MemberType),
                                      Implementation::ClassifyField<MemberType>(),
                                      getter,
                                      constGetter,
                                      provider,
                                      nestedProvider,
                                      encoder,
                                      decoder,
                                      FieldCodec<MemberType>::IsJson));
        }

        template <auto MemberFunction>
        /// <summary>登记无参成员函数：builder.Method&lt;&amp;Person::Greet&gt;("Greet")</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Method(const char* name)
        {
            static_assert(std::is_member_function_pointer_v<decltype(MemberFunction)>,
                          "Method() requires a pointer to member function.");

            using ReturnType = decltype((std::declval<T&>().*MemberFunction)());
            static_assert(std::is_void_v<ReturnType> || !std::is_reference_v<ReturnType>,
                          "Method() does not support reference return types.");

            auto invoker = [](void* instance) -> String
            {
                T* self = static_cast<T*>(instance);
                if constexpr (std::is_void_v<ReturnType>)
                {
                    (self->*MemberFunction)();
                    return String();
                }
                else
                {
                    return Implementation::ToTextValue((self->*MemberFunction)());
                }
            };

            target.AddMethod(MethodInfo(name,
                                        Implementation::TypeNameView<ReturnType>(),
                                        invoker));
        }
    };

    /// <summary>静态注册哨兵：把"登记"这一步放到静态初始化阶段</summary>
    template <typename T>
    struct Registrar
    {
        /// <summary>提供 <c>Registrar</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Registrar(const char* name)
        {
            TypeRegistry::Register<T>(name);
        }
    };

    // ========================================================================
    //  ObjectInspector —— 反射便捷入口（静态函数）
    // ========================================================================
    /// <summary>类型 <c>ObjectInspector</c>：职责与用法见下列公开成员。</summary>
    class ObjectInspector
    {
    public:
        template <typename T>
        /// <summary>把对象按字段文本化，例如：Person { Name=Tom, Age=20 }</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Describe(const T& instance)
        {
            return TypeRegistry::TypeOf<T>().Describe(static_cast<const void*>(&instance));
        }

        template <typename T>
        /// <summary>按名字取字段并写入文本；字段不存在返回 false</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <param name="fieldName">其类型与用途由方法签名决定。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool TryGetFieldText(const T& instance, const char* fieldName, String& text)
        {
            const TypeInfo& info = TypeRegistry::TypeOf<T>();
            const FieldInfo* field = info.FindField(fieldName);
            if (field == nullptr)
            {
                return false;
            }
            text = field->GetText(static_cast<const void*>(&instance));
            return true;
        }

        template <typename T>
        /// <summary>按名字调用无参成员函数</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <param name="methodName">其类型与用途由方法签名决定。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool TryInvoke(T& instance, const char* methodName, String& result)
        {
            const TypeInfo& info = TypeRegistry::TypeOf<T>();
            const MethodInfo* method = info.FindMethod(methodName);
            if (method == nullptr)
            {
                return false;
            }
            result = method->Invoke(static_cast<void*>(&instance));
            return true;
        }
    };
}  // namespace ASL::Reflection

// ----------------------------------------------------------------------------
// 登记宏
//
//  ASL_REFLECT_BEGIN 打开一个 Reflector<TYPE> 特化的 Describe 函数体，
//  ASL_REFLECT_END  收尾并放置一个静态注册哨兵。
// ----------------------------------------------------------------------------
#define ASL_REFLECT_CONCAT_INNER(a, b) a##b
#define ASL_REFLECT_CONCAT(a, b) ASL_REFLECT_CONCAT_INNER(a, b)

#define ASL_REFLECT_BEGIN(TYPE, NAME)                                        \
    namespace ASL::Reflection                                                \
    {                                                                        \
        template <>                                                          \
        struct Reflector<TYPE>                                               \
        {                                                                    \
            [[maybe_unused]] static constexpr bool IsReflected = true;       \
            static constexpr const char* StaticName = NAME;                  \
            static void Describe(TypeInfoBuilder<TYPE>& builder)             \
            {

#define ASL_REFLECT_END(TYPE)                                                \
            }                                                                \
        };                                                                   \
        namespace                                                            \
        {                                                                    \
            const Registrar<TYPE> ASL_REFLECT_CONCAT(ReflectionRegistrar_,   \
                                                     __COUNTER__)(           \
                Reflector<TYPE>::StaticName);                                \
        }                                                                    \
    }
