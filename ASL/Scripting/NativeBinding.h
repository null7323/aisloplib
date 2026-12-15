#pragma once

// ============================================================================
//  ASL/Scripting/NativeBinding.h
//  宿主（C++）绑定：把普通 C++ 函数与方法暴露给脚本
//
//    * MakeNativeFunction<R(Args...)>(fn)  —— 生成 HostFunction（自动参数转换）
//    * BindFunction(engine, name, fn)      —— 注册为全局函数
//    * BindValue(engine, name, value)      —— 注册全局常量
//    * NativeObjectBinder<T>               —— 把 C++ 对象的方法挂成脚本对象
//
//  设计边界
//  --------------------------------------------------------------------------
//  * 只支持**值语义**的参数与返回值：整型 / 浮点 / bool / 字符串 / ScriptValue；
//    不支持任意结构体自动编组，需要时请写显式转换函数；
//  * 参数按值转换后传入，因此形参写 `const std::string&` 或 `std::string` 都可以；
//  * 参数缺失或类型不符时**不抛 C++ 异常**，而是写入 runtime 的宿主错误，
//    VM 会把它转成正常的脚本执行错误（`ScriptResult::Error`）；
//  * 宿主回调里抛出的 C++ 异常同样被捕获并转成脚本错误，不会穿透 VM；
//  * 对象绑定用 shared_ptr 持有实例，脚本对象的生命周期不延长实例寿命，
//    但方法调用期间一定有效；属性不提供隐式 getter（读值请绑成方法）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Memory/Pointer.h"
#include "ScriptValue.h"

#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

namespace ASL::Scripting
{
    namespace NativeDetail
    {
        /// <summary>识别序列容器（ASL::Collections::List 与 std::vector）。</summary>
        template <typename T>
        struct IsSequence : std::false_type {};

        template <typename T, typename Allocator>
        /// <summary>类型 <c>IsSequence</c>：职责与用法见下列公开成员。</summary>
        struct IsSequence<Collections::List<T, Allocator>> : std::true_type {};

        template <typename T, typename Allocator>
        /// <summary>类型 <c>IsSequence</c>：职责与用法见下列公开成员。</summary>
        struct IsSequence<std::vector<T, Allocator>> : std::true_type {};

        /// <summary>取序列的元素类型。</summary>
        template <typename T>
        struct SequenceElement;

        template <typename T, typename Allocator>
        /// <summary>类型 <c>SequenceElement</c>：职责与用法见下列公开成员。</summary>
        struct SequenceElement<Collections::List<T, Allocator>>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = T;
        };

        template <typename T, typename Allocator>
        /// <summary>类型 <c>SequenceElement</c>：职责与用法见下列公开成员。</summary>
        struct SequenceElement<std::vector<T, Allocator>>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = T;
        };

        /// <summary>序列追加一个元素（List 用 PushBack，vector 用 push_back）。</summary>
        template <typename Container, typename Value>
        void AppendSequence(Container& container, Value&& value)
        {
            if constexpr (requires { container.PushBack(std::forward<Value>(value)); })
            {
                container.PushBack(std::forward<Value>(value));
            }
            else
            {
                container.push_back(std::forward<Value>(value));
            }
        }

        /// <summary>清空序列。</summary>
        template <typename Container>
        void ClearSequence(Container& container)
        {
            if constexpr (requires { container.Clear(); })
            {
                container.Clear();
            }
            else
            {
                container.clear();
            }
        }

        /// <summary>预分配序列容量。</summary>
        template <typename Container>
        void ReserveSequence(Container& container, SizeType count)
        {
            if constexpr (requires { container.Reserve(count); })
            {
                container.Reserve(count);
            }
            else
            {
                container.reserve(count);
            }
        }

        /// <summary>序列长度。</summary>
        template <typename Container>
        [[nodiscard]] SizeType SequenceSize(const Container& container)
        {
            if constexpr (requires { container.Count(); })
            {
                return container.Count();
            }
            else
            {
                return static_cast<SizeType>(container.size());
            }
        }

        /// <summary>从脚本值读出一个 C++ 参数。</summary>
        /// <param name="runtime">运行时（数组参数需要读长度与元素）。</param>
        /// <param name="value">脚本值。</param>
        /// <param name="out">输出参数。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功时 true。</returns>
        template <typename T>
        [[nodiscard]] bool ReadArgument(const ScriptRuntime& runtime, const ScriptValue& value,
                                        T& out, String& error)
        {
            (void)runtime;
            if constexpr (std::is_same_v<T, ScriptValue>)
            {
                out = value;
                return true;
            }
            else if constexpr (std::is_same_v<T, bool>)
            {
                if (value.Type() == ScriptType::Boolean)
                {
                    out = value.AsBoolean();
                    return true;
                }
                if (value.Type() == ScriptType::Number)
                {
                    out = value.AsNumber() != 0.0;
                    return true;
                }
                error = String("expected boolean argument");
                return false;
            }
            else if constexpr (std::is_same_v<T, String>)
            {
                if (value.Type() != ScriptType::String)
                {
                    error = String("expected string argument");
                    return false;
                }
                out = value.AsString();
                return true;
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                if (value.Type() != ScriptType::String)
                {
                    error = String("expected string argument");
                    return false;
                }
                out.assign(ViewOf(value.AsString()));
                return true;
            }
            else if constexpr (std::is_same_v<T, StringView> ||
                               std::is_same_v<T, std::string_view>)
            {
                if (value.Type() != ScriptType::String)
                {
                    error = String("expected string argument");
                    return false;
                }
                const std::string_view view = ViewOf(value.AsString());
                out = T(view.data(), static_cast<SizeType>(view.size()));
                return true;
            }
            else if constexpr (IsSequence<T>::value)
            {
                using Element = typename SequenceElement<T>::Type;
                if (value.Type() != ScriptType::Array)
                {
                    error = String("expected array argument");
                    return false;
                }
                const Float64 rawLength = runtime.Length(value).AsNumber();
                const SizeType length = rawLength <= 0.0
                                            ? 0u
                                            : static_cast<SizeType>(rawLength);
                ClearSequence(out);
                ReserveSequence(out, length);
                for (SizeType i = 0; i < length; ++i)
                {
                    const ScriptValue item =
                        runtime.GetIndex(value, ScriptValue::Number(static_cast<Float64>(i)));
                    Element element{};
                    String itemError;
                    if (!ReadArgument(runtime, item, element, itemError))
                    {
                        error = itemError;
                        return false;
                    }
                    AppendSequence(out, std::move(element));
                }
                return true;
            }
            else if constexpr (std::is_arithmetic_v<T>)
            {
                if (value.Type() != ScriptType::Number &&
                    value.Type() != ScriptType::Boolean)
                {
                    error = String("expected number argument");
                    return false;
                }
                out = static_cast<T>(ScriptRuntime::ToNumber(value));
                return true;
            }
            else
            {
                static_assert(sizeof(T) == 0,
                              "unsupported native parameter type; "
                              "use arithmetic, bool, String, std::string or ScriptValue");
            }
        }

        /// <summary>逐个读取参数；任一失败即短路，错误里带上参数序号。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="arguments">参数数组。</param>
        /// <param name="values">输出元组。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>全部成功时 true。</returns>
        template <typename Tuple, SizeType... Index>
        [[nodiscard]] bool ReadAllArguments(const ScriptRuntime& runtime,
                                            const ScriptValue* arguments, Tuple& values,
                                            String& error, std::index_sequence<Index...>)
        {
            bool ok = true;
            const auto step = [&](auto& slot, SizeType position)
            {
                if (!ok) { return; }
                String local;
                if (!ReadArgument(runtime, arguments[position], slot, local))
                {
                    error = String("argument ");
                    error.Append(FormatNumberValue(static_cast<Float64>(position + 1)));
                    error.Append(": ");
                    error.Append(local);
                    ok = false;
                }
            };
            (step(std::get<Index>(values), static_cast<SizeType>(Index)), ...);
            return ok;
        }

        /// <summary>把 C++ 返回值包装成脚本值。</summary>
        /// <param name="runtime">运行时（数组返回值需要构造脚本数组）。</param>
        /// <param name="value">返回值。</param>
        /// <returns>脚本值。</returns>
        template <typename T>
        [[nodiscard]] ScriptValue WrapResult(ScriptRuntime& runtime, const T& value)
        {
            using Decayed = std::decay_t<T>;
            if constexpr (std::is_same_v<Decayed, ScriptValue>)
            {
                return value;
            }
            else if constexpr (std::is_same_v<Decayed, bool>)
            {
                return ScriptValue::Boolean(value);
            }
            else if constexpr (std::is_same_v<Decayed, String>)
            {
                return ScriptValue::Text(value);
            }
            else if constexpr (std::is_same_v<Decayed, std::string>)
            {
                return ScriptValue::Text(MakeScriptString(value));
            }
            else if constexpr (std::is_same_v<Decayed, StringView> ||
                               std::is_same_v<Decayed, std::string_view>)
            {
                return ScriptValue::Text(MakeScriptString(value.data(), value.size()));
            }
            else if constexpr (std::is_same_v<Decayed, const char*> ||
                               std::is_same_v<Decayed, char*>)
            {
                return value == nullptr
                           ? ScriptValue::Text(String())
                           : ScriptValue::Text(MakeScriptString(
                                 value, static_cast<SizeType>(std::strlen(value))));
            }
            else if constexpr (IsSequence<Decayed>::value)
            {
                Collections::List<ScriptValue> items;
                items.Reserve(SequenceSize(value));
                for (const auto& element : value)
                {
                    items.PushBack(WrapResult(runtime, element));
                }
                return runtime.CreateArray(items.Data(), items.Count());
            }
            else if constexpr (std::is_arithmetic_v<Decayed>)
            {
                return ScriptValue::Number(static_cast<Float64>(value));
            }
            else
            {
                static_assert(sizeof(Decayed) == 0,
                              "unsupported native return type; "
                              "use arithmetic, bool, String, std::string, const char*, "
                              "std::vector or ScriptValue");
            }
        }

        /// <summary>用元组调用并包装结果（void 返回 undefined）。</summary>
        /// <typeparam name="R">返回类型。</typeparam>
        /// <param name="runtime">运行时。</param>
        /// <param name="function">目标函数。</param>
        /// <param name="values">已转换的参数。</param>
        /// <returns>脚本值。</returns>
        template <typename R, typename Function, typename Tuple>
        [[nodiscard]] ScriptValue CallWithValues(ScriptRuntime& runtime,
                                                 const Function& function, Tuple& values)
        {
            if constexpr (std::is_void_v<R>)
            {
                std::apply(function, values);
                return ScriptValue::Undefined();
            }
            else
            {
                return WrapResult(runtime, std::apply(function, values));
            }
        }
    }  // namespace NativeDetail

    /// <summary>把类型安全的 C++ 可调用对象包装成 HostFunction。</summary>
    /// <typeparam name="R">返回类型。</typeparam>
    /// <typeparam name="Args">参数类型。</typeparam>
    /// <param name="function">目标函数。</param>
    /// <returns>宿主函数；参数错误或异常会写入 runtime 的宿主错误。</returns>
    template <typename R, typename... Args>
    [[nodiscard]] HostFunction MakeNativeFunction(Delegate<R(Args...)> function)
    {
        return [function = std::move(function)](ScriptRuntime& runtime,
                                                const ScriptValue* arguments,
                                                SizeType count) -> ScriptValue
        {
            if (count < sizeof...(Args))
            {
                String message("native function expects ");
                message.Append(FormatNumberValue(static_cast<Float64>(sizeof...(Args))));
                message.Append(" argument(s), got ");
                message.Append(FormatNumberValue(static_cast<Float64>(count)));
                runtime.SetHostError(message);
                return ScriptValue::Undefined();
            }

            std::tuple<std::decay_t<Args>...> values{};
            String error;
            if (!NativeDetail::ReadAllArguments(runtime, arguments, values, error,
                                                std::index_sequence_for<Args...>{}))
            {
                runtime.SetHostError(error);
                return ScriptValue::Undefined();
            }

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
            try
            {
                return NativeDetail::CallWithValues<R>(runtime, function, values);
            }
            catch (const std::exception& exception)
            {
                runtime.SetHostError(MakeScriptString(exception.what()));
                return ScriptValue::Undefined();
            }
            catch (...)
            {
                runtime.SetHostError(String("native function threw an exception"));
                return ScriptValue::Undefined();
            }
#else
            return NativeDetail::CallWithValues<R>(runtime, function, values);
#endif
        };
    }

    /// <summary>把函数指针包装成 HostFunction。</summary>
    /// <typeparam name="R">返回类型。</typeparam>
    /// <typeparam name="Args">参数类型。</typeparam>
    /// <param name="function">函数指针。</param>
    /// <returns>宿主函数。</returns>
    template <typename R, typename... Args>
    [[nodiscard]] HostFunction MakeNativeFunction(R (*function)(Args...))
    {
        return MakeNativeFunction<R, Args...>(Delegate<R(Args...)>(function));
    }

    /// <summary>注册全局宿主函数。</summary>
    /// <typeparam name="Engine">引擎类型（ScriptEngine 或其兼容实现）。</typeparam>
    /// <typeparam name="R">返回类型。</typeparam>
    /// <typeparam name="Args">参数类型。</typeparam>
    /// <param name="engine">引擎。</param>
    /// <param name="name">脚本可见的名字。</param>
    /// <param name="function">函数指针。</param>
    template <typename Engine, typename R, typename... Args>
    void BindFunction(Engine& engine, const StringView& name, R (*function)(Args...))
    {
        engine.RegisterFunction(name, MakeNativeFunction<R, Args...>(function));
    }

    /// <summary>注册全局宿主函数（可捕获 lambda）。</summary>
    /// <typeparam name="Engine">引擎类型。</typeparam>
    /// <typeparam name="R">返回类型。</typeparam>
    /// <typeparam name="Args">参数类型。</typeparam>
    /// <param name="engine">引擎。</param>
    /// <param name="name">脚本可见的名字。</param>
    /// <param name="function">可调用对象。</param>
    template <typename Engine, typename R, typename... Args>
    void BindFunction(Engine& engine, const StringView& name, Delegate<R(Args...)> function)
    {
        engine.RegisterFunction(name, MakeNativeFunction<R, Args...>(std::move(function)));
    }

    /// <summary>注册全局值（标量 / 字符串）。</summary>
    /// <typeparam name="Engine">引擎类型。</typeparam>
    /// <typeparam name="T">值类型。</typeparam>
    /// <param name="engine">引擎。</param>
    /// <param name="name">脚本可见的名字。</param>
    /// <param name="value">值。</param>
    template <typename Engine, typename T>
    void BindValue(Engine& engine, const StringView& name, const T& value)
    {
        engine.SetGlobal(name, NativeDetail::WrapResult(engine.Runtime(), value));
    }

    /// <summary>把一组宿主函数与常量挂到一个脚本对象上（避免污染全局）。</summary>
    /// <remarks>
    /// 对象是句柄语义，因此先注册到全局、之后继续 <c>Function</c> / <c>Value</c>
    /// 也能立即可见，不需要重新赋值：
    /// <code>
    ///     auto math = BindNamespace(engine, "math");
    ///     math.Function("add", +[](double a, double b) { return a + b; });
    ///     math.Value("pi", 3.141592653589793);
    /// </code>
    /// </remarks>
    class NativeNamespaceBinder final
    {
    public:
        /// <summary>构造绑定器（自动创建一个空对象）。</summary>
        /// <param name="runtime">脚本运行时。</param>
        explicit NativeNamespaceBinder(ScriptRuntime& runtime)
            : runtime(runtime)
        {
            value = runtime.CreateObject();
        }

        /// <summary>挂一个函数。</summary>
        /// <typeparam name="R">返回类型。</typeparam>
        /// <typeparam name="Args">参数类型。</typeparam>
        /// <param name="name">脚本可见的名字。</param>
        /// <param name="function">函数指针。</param>
        /// <returns>绑定器自身。</returns>
        template <typename R, typename... Args>
        NativeNamespaceBinder& Function(const char* name, R (*function)(Args...))
        {
            runtime.SetField(value, name,
                             runtime.CreateHostFunction(
                                 MakeNativeFunction<R, Args...>(function)));
            return *this;
        }

        /// <summary>挂一个可捕获 lambda。</summary>
        /// <typeparam name="R">返回类型。</typeparam>
        /// <typeparam name="Args">参数类型。</typeparam>
        /// <param name="name">脚本可见的名字。</param>
        /// <param name="function">可调用对象。</param>
        /// <returns>绑定器自身。</returns>
        template <typename R, typename... Args>
        NativeNamespaceBinder& Function(const char* name, Delegate<R(Args...)> function)
        {
            runtime.SetField(value, name,
                             runtime.CreateHostFunction(
                                 MakeNativeFunction<R, Args...>(std::move(function))));
            return *this;
        }

        /// <summary>挂一个常量。</summary>
        /// <typeparam name="T">值类型。</typeparam>
        /// <param name="name">脚本可见的名字。</param>
        /// <param name="value">值。</param>
        /// <returns>绑定器自身。</returns>
        template <typename T>
        NativeNamespaceBinder& Value(const char* name, const T& value)
        {
            runtime.SetField(this->value, name, NativeDetail::WrapResult(runtime, value));
            return *this;
        }

        /// <summary>取脚本对象。</summary>
        /// <returns>对象值。</returns>
        [[nodiscard]] ScriptValue Build() const { return value; }

    private:
        ScriptRuntime& runtime;
        ScriptValue value;
    };

    /// <summary>创建命名空间绑定器，并立即挂到全局。</summary>
    /// <typeparam name="Engine">引擎类型。</typeparam>
    /// <param name="engine">引擎。</param>
    /// <param name="name">脚本可见的对象名。</param>
    /// <returns>绑定器；后续 Function / Value 立即可见。</returns>
    template <typename Engine>
    [[nodiscard]] NativeNamespaceBinder BindNamespace(Engine& engine, const StringView& name)
    {
        NativeNamespaceBinder binder(engine.Runtime());
        engine.SetGlobal(name, binder.Build());
        return binder;
    }

    /// <summary>把 C++ 对象的方法绑定成脚本对象。</summary>
    /// <typeparam name="T">对象类型。</typeparam>
    template <typename T>
    class NativeObjectBinder final
    {
    public:
        /// <summary>构造绑定器。</summary>
        /// <param name="runtime">脚本运行时（用于创建对象与宿主函数）。</param>
        /// <param name="object">被绑定的实例。</param>
        NativeObjectBinder(ScriptRuntime& runtime, Delegate<T*()> accessor)
            : runtime(runtime), accessor(std::move(accessor))
        {
            value = runtime.CreateObject();
        }

        /// <summary>绑定普通成员函数。</summary>
        /// <typeparam name="R">返回类型。</typeparam>
        /// <typeparam name="Args">参数类型。</typeparam>
        /// <param name="name">脚本可见的方法名。</param>
        /// <param name="method">成员函数指针。</param>
        /// <returns>绑定器自身，便于链式调用。</returns>
        template <typename R, typename... Args>
        NativeObjectBinder& Method(const char* name, R (T::*method)(Args...))
        {
            Delegate<R(Args...)> call =
                [accessor = accessor, method](Args... arguments) -> R
            {
                return ((*accessor()).*method)(std::forward<Args>(arguments)...);
            };
            AddMethod(name, std::move(call));
            return *this;
        }

        /// <summary>绑定 const 成员函数。</summary>
        /// <typeparam name="R">返回类型。</typeparam>
        /// <typeparam name="Args">参数类型。</typeparam>
        /// <param name="name">脚本可见的方法名。</param>
        /// <param name="method">const 成员函数指针。</param>
        /// <returns>绑定器自身。</returns>
        template <typename R, typename... Args>
        NativeObjectBinder& ConstMethod(const char* name, R (T::*method)(Args...) const)
        {
            Delegate<R(Args...)> call =
                [accessor = accessor, method](Args... arguments) -> R
            {
                return ((*accessor()).*method)(std::forward<Args>(arguments)...);
            };
            AddMethod(name, std::move(call));
            return *this;
        }

        /// <summary>绑定「以对象为第一个参数」的自由函数。</summary>
        /// <typeparam name="R">返回类型。</typeparam>
        /// <typeparam name="Args">其余参数类型。</typeparam>
        /// <param name="name">脚本可见的方法名。</param>
        /// <param name="function">自由函数。</param>
        /// <returns>绑定器自身。</returns>
        template <typename R, typename... Args>
        NativeObjectBinder& Function(const char* name, R (*function)(T&, Args...))
        {
            Delegate<R(Args...)> call =
                [accessor = accessor, function](Args... arguments) -> R
            {
                return function(*accessor(), std::forward<Args>(arguments)...);
            };
            AddMethod(name, std::move(call));
            return *this;
        }

        /// <summary>生成脚本对象。</summary>
        /// <returns>已挂好方法的对象值。</returns>
        [[nodiscard]] ScriptValue Build() const { return value; }

    private:
        /// <summary>把可调用对象注册为对象字段。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="call">可调用对象。</param>
        template <typename R, typename... Args>
        void AddMethod(const char* name, Delegate<R(Args...)> call)
        {
            runtime.SetField(value, name,
                             runtime.CreateHostFunction(
                                 MakeNativeFunction<R, Args...>(std::move(call))));
        }

        ScriptRuntime& runtime;
        /// <summary>取实例地址；不同持有方式由 BindObject 的重载决定。</summary>
        Delegate<T*()> accessor;
        ScriptValue value;
    };

    /// <summary>创建对象绑定器。</summary>
    /// <typeparam name="Engine">引擎类型。</typeparam>
    /// <typeparam name="T">对象类型。</typeparam>
    /// <param name="engine">引擎。</param>
    /// <param name="object">被绑定的实例。</param>
    /// <returns>绑定器；用 Method/ConstMethod 挂方法后 Build 取对象。</returns>
    template <typename Engine, typename T>
    [[nodiscard]] NativeObjectBinder<T> BindObject(Engine& engine, Memory::SharedPointer<T> object)
    {
        return NativeObjectBinder<T>(
            engine.Runtime(), [object]() -> T* { return object.Get(); });
    }

    /// <summary>绑定 STL shared_ptr 持有的对象（兼容重载）。</summary>
    /// <typeparam name="Engine">引擎类型。</typeparam>
    /// <typeparam name="T">对象类型。</typeparam>
    /// <param name="engine">引擎。</param>
    /// <param name="object">被绑定的实例。</param>
    /// <returns>绑定器。</returns>
    template <typename Engine, typename T>
    [[nodiscard]] NativeObjectBinder<T> BindObject(Engine& engine, std::shared_ptr<T> object)
    {
        return NativeObjectBinder<T>(
            engine.Runtime(), [object]() -> T* { return object.get(); });
    }

    /// <summary>绑定由调用方保证生命周期的对象引用。</summary>
    /// <typeparam name="Engine">引擎类型。</typeparam>
    /// <typeparam name="T">对象类型。</typeparam>
    /// <param name="engine">引擎。</param>
    /// <param name="object">被绑定的实例（必须比引擎活得久）。</param>
    /// <returns>绑定器。</returns>
    template <typename Engine, typename T>
    [[nodiscard]] NativeObjectBinder<T> BindObject(Engine& engine, T& object)
    {
        return NativeObjectBinder<T>(
            engine.Runtime(), [&object]() -> T* { return &object; });
    }
}
