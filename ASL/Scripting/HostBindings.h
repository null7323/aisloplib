#pragma once

// ============================================================================
//  ASL/Scripting/HostBindings.h
//  零堆分配的脚本宿主函数表 + C++ 函数直接绑定
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  ScriptEngine::RegisterFunction 使用 std::function，捕获稍大的 lambda 就会
//  堆分配。本模块用 `Core/Delegate` 的 24 字节 SBO 承载宿主函数：小闭包（函数
//  指针、少量捕获）完全内联，只有大捕获才退化到堆。既不改动 ScriptEngine 的
//  既有热路径，也让"注册几十个轻量内置函数"不再产生分配。
//
//  能力
//  * Register / Unregister / Contains / Count / Clear：名字到函数表；
//  * Invoke：按名字调用，统一返回 ScriptValue；
//  * BindFunction：把 R(*)(Args...) 直接包装成宿主函数，自动做参数转换与
//    元数检查（不足或多传返回 Undefined）；
//  * IsInline：暴露存储方式，测试与诊断都能确认"没有堆分配"。
//
//  边界
//  --------------------------------------------------------------------------
//  名字重复注册返回 false；调用未知函数返回 false 且不写 out；
//  字符串参数只接受脚本 String，数值/布尔走 ToNumber 统一转换。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../String.h"
#include "ScriptValue.h"

#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>宿主函数登记表（SBO 存储，零额外间接层）。</summary>
    class HostBindings final
    {
    public:
        /// <summary>宿主函数签名：参数视图由调用方直接提供，不复制。</summary>
        using Function = Delegate<ScriptValue(ScriptRuntime&, const ScriptValue*, SizeType)>;

    private:
        /// <summary>名字到函数的映射（保持注册顺序）。</summary>
        std::vector<std::pair<String, Function>> entries_;

        /// <summary>单参数转换（标量 + 数值/文本数组）。</summary>
        template <typename T>
        [[nodiscard]] static std::decay_t<T> ConvertArgument(ScriptRuntime& runtime,
                                                             const ScriptValue& value)
        {
            using Value = std::decay_t<T>;
            if constexpr (std::is_same_v<Value, bool>)
            {
                return ScriptRuntime::ToNumber(value) != 0;
            }
            else if constexpr (std::is_integral_v<Value>)
            {
                return static_cast<T>(ScriptRuntime::ToNumber(value));
            }
            else if constexpr (std::is_floating_point_v<Value>)
            {
                return static_cast<T>(ScriptRuntime::ToNumber(value));
            }
            else if constexpr (std::is_same_v<Value, String>)
            {
                return value.IsString() ? value.AsString() : String();
            }
            else if constexpr (std::is_same_v<Value, std::vector<Float64>>)
            {
                std::vector<Float64> numbers;
                const std::vector<ScriptValue>* items =
                    StdlibDetail::ArrayItems(runtime, value);
                if (items != nullptr)
                {
                    numbers.reserve(items->size());
                    for (const ScriptValue& item : *items)
                    {
                        numbers.push_back(ScriptRuntime::ToNumber(item));
                    }
                }
                return numbers;
            }
            else if constexpr (std::is_same_v<Value, std::vector<String>>)
            {
                std::vector<String> texts;
                const std::vector<ScriptValue>* items =
                    StdlibDetail::ArrayItems(runtime, value);
                if (items != nullptr)
                {
                    texts.reserve(items->size());
                    for (const ScriptValue& item : *items)
                    {
                        texts.push_back(item.IsString() ? item.AsString() : String());
                    }
                }
                return texts;
            }
            else
            {
                return Value{};
            }
        }

        /// <summary>把返回值包装成脚本值（字符串/布尔/数组不再强转数字）。</summary>
        template <typename R>
        [[nodiscard]] static ScriptValue WrapResult(ScriptRuntime& runtime, const R& result)
        {
            if constexpr (std::is_same_v<R, String>)
            {
                return ScriptValue::Text(result);
            }
            else if constexpr (std::is_same_v<R, bool>)
            {
                return ScriptValue::Boolean(result);
            }
            else if constexpr (std::is_same_v<R, std::vector<Float64>>)
            {
                std::vector<ScriptValue> items;
                items.reserve(result.size());
                for (Float64 value : result) { items.push_back(ScriptValue::Number(value)); }
                return runtime.CreateArray(items.data(), items.size());
            }
            else if constexpr (std::is_same_v<R, std::vector<String>>)
            {
                std::vector<ScriptValue> items;
                items.reserve(result.size());
                for (const String& text : result) { items.push_back(ScriptValue::Text(text)); }
                return runtime.CreateArray(items.data(), items.size());
            }
            else
            {
                return ScriptValue::Number(static_cast<Float64>(result));
            }
        }

        /// <summary>展开参数包并调用原生函数。</summary>
        template <typename R, typename Native, typename... Args, std::size_t... Indices>
        [[nodiscard]] static ScriptValue InvokeNative(ScriptRuntime& runtime, Native native,
                                                      const ScriptValue* arguments,
                                                      std::index_sequence<Indices...>)
        {
            if constexpr (std::is_void_v<R>)
            {
                native(ConvertArgument<Args>(runtime, arguments[Indices])...);
                return ScriptValue::Undefined();
            }
            else
            {
                const R result = native(ConvertArgument<Args>(runtime, arguments[Indices])...);
                return WrapResult<R>(runtime, result);
            }
        }

        /// <summary>按名字查找。</summary>
        [[nodiscard]] Function* Find(StringView name) noexcept
        {
            for (auto& entry : entries_)
            {
                if (entry.first == name) { return &entry.second; }
            }
            return nullptr;
        }

        [[nodiscard]] const Function* Find(StringView name) const noexcept
        {
            for (const auto& entry : entries_)
            {
                if (entry.first == name) { return &entry.second; }
            }
            return nullptr;
        }

    public:
        /// <summary>构造 <c>HostBindings</c>：按参数初始化实例。</summary>
        HostBindings() = default;

        /// <summary>注册宿主函数；名字重复返回 false。</summary>
        [[nodiscard]] bool Register(StringView name, Function function)
        {
            if (name.Length() == 0 || Find(name) != nullptr) { return false; }
            entries_.push_back(std::make_pair(String(name.Data(), name.Length()),
                                              std::move(function)));
            return true;
        }

        /// <summary>注销；不存在返回 false。</summary>
        [[nodiscard]] bool Unregister(StringView name)
        {
            for (auto it = entries_.begin(); it != entries_.end(); ++it)
            {
                if (it->first == name)
                {
                    entries_.erase(it);
                    return true;
                }
            }
            return false;
        }

        /// <summary>是否注册。</summary>
        [[nodiscard]] bool Contains(StringView name) const noexcept
        {
            return Find(name) != nullptr;
        }

        /// <summary>注册数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>按名字调用；失败返回 false 且不写 out。</summary>
        [[nodiscard]] bool Invoke(StringView name, ScriptRuntime& runtime,
                                  const ScriptValue* arguments, SizeType count,
                                  ScriptValue& out) const
        {
            const Function* function = Find(name);
            if (function == nullptr) { return false; }
            out = (*function)(runtime, arguments, count);
            return true;
        }

        /// <summary>该函数的闭包是否内联存储（无堆分配）。</summary>
        [[nodiscard]] bool IsInline(StringView name) const noexcept
        {
            const Function* function = Find(name);
            return (function != nullptr) && function->IsInline();
        }

        /// <summary>清空表。</summary>
        void Clear() noexcept { entries_.clear(); }

        /// <summary>把 C++ 函数包装成宿主函数（小函数指针必然内联）。</summary>
        template <typename R, typename... Args>
        [[nodiscard]] static Function BindFunction(R (*native)(Args...))
        {
            return Function(
                [native](ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
                    -> ScriptValue
                {
                    if (count != sizeof...(Args)) { return ScriptValue::Undefined(); }
                    return InvokeNative<R, decltype(native), Args...>(
                        runtime, native, arguments, std::index_sequence_for<Args...>{});
                });
        }
    };
}  // namespace ASL::Scripting
