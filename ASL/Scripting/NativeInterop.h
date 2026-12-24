#pragma once

// ============================================================================
//  ASL/Scripting/NativeInterop.h
//  本机代码 ↔ 虚拟机的类型化互操作层
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  VM 已经支持双向调用（脚本调宿主函数、宿主用 VirtualMachine::Invoke 调
//  脚本函数），但两侧的胶水都要手写：宿主函数签名是
//  ScriptValue(ScriptRuntime&, const ScriptValue*, SizeType)，每个参数都要
//  自己 ToNumber/AsString，返回值要自己包 ScriptValue，实参个数还要自己查。
//  写三个函数就有几十行样板，且容易漏判类型。
//
//  本层提供两件事：
//  1. RegisterTyped(engine, "name", lambda)：从 lambda 的签名自动推导参数与
//     返回值类型，自动做个数检查与转换（int/float/bool/String/const char*）；
//  2. ScriptCallable：把「模块 + 函数值」绑成一个可调用对象，宿主可以带
//     类型化实参调用脚本闭包，用于事件回调、定时器、异步结果回送。
//
//  规则
//  --------------------------------------------------------------------------
//  * 参数个数不足时补默认值（数值 0 / 假 / 空串），多余实参忽略；
//  * 返回值只支持 void / bool / 整型 / 浮点 / String；
//  * ScriptCallable 持有模块的共享所有权，脚本模块被释放后仍可安全调用。
//
//  边界
//  --------------------------------------------------------------------------
//  lambda 必须是可推导签名的（无重载 operator()、无默认参数、非变参）；
//  不满足时编译期报错，而不是运行期静默失败。
// ============================================================================

#include "ScriptEngine.h"

#include <memory>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>值转换工具。</summary>
    class Interop final
    {
    public:
        /// <summary>构造 <c>Interop</c>：按参数初始化实例。</summary>
        Interop() = delete;

        /// <summary>取整数（非数值按 0）。</summary>
        [[nodiscard]] static Int64 ToInt(const ScriptValue& value) noexcept
        {
            return static_cast<Int64>(ScriptRuntime::ToNumber(value));
        }

        /// <summary>取浮点。</summary>
        [[nodiscard]] static Float64 ToFloat(const ScriptValue& value) noexcept
        {
            return ScriptRuntime::ToNumber(value);
        }

        /// <summary>取布尔（非零为真）。</summary>
        [[nodiscard]] static bool ToBool(const ScriptValue& value) noexcept
        {
            return ScriptRuntime::ToNumber(value) != 0.0;
        }

        /// <summary>取字符串（非字符串按空串）。</summary>
        [[nodiscard]] static String ToText(const ScriptValue& value)
        {
            return value.IsString() ? value.AsString() : String();
        }

        /// <summary>构造数值。</summary>
        [[nodiscard]] static ScriptValue FromNumber(Float64 value) noexcept
        {
            return ScriptValue::Number(value);
        }

        /// <summary>构造字符串。</summary>
        [[nodiscard]] static ScriptValue FromText(const String& text)
        {
            return ScriptValue::Text(text);
        }

        /// <summary>构造布尔。</summary>
        [[nodiscard]] static ScriptValue FromBool(bool value) noexcept
        {
            return ScriptValue::Boolean(value);
        }

        /// <summary>任意 C++ 值 → 脚本值。</summary>
        template <typename T>
        [[nodiscard]] static ScriptValue ToValue(const T& value)
        {
            if constexpr (std::is_same_v<std::decay_t<T>, ScriptValue>)
            {
                return value;
            }
            else if constexpr (std::is_same_v<std::decay_t<T>, bool>)
            {
                return ScriptValue::Boolean(value);
            }
            else if constexpr (std::is_integral_v<std::decay_t<T>>
                               || std::is_floating_point_v<std::decay_t<T>>)
            {
                return ScriptValue::Number(static_cast<Float64>(value));
            }
            else if constexpr (std::is_same_v<std::decay_t<T>, String>)
            {
                return ScriptValue::Text(value);
            }
            else if constexpr (std::is_same_v<std::decay_t<T>, const char*>
                               || std::is_same_v<std::decay_t<T>, char*>)
            {
                return ScriptValue::Text(String(value));
            }
            else if constexpr (std::is_same_v<std::decay_t<T>, std::string>)
            {
                return ScriptValue::Text(String(value.c_str()));
            }
            else
            {
                static_assert(sizeof(T) == 0, "unsupported argument type");
                return ScriptValue::Undefined();
            }
        }

        /// <summary>脚本值 → 任意 C++ 值。</summary>
        template <typename T>
        [[nodiscard]] static T FromValue(const ScriptValue& value)
        {
            if constexpr (std::is_same_v<T, ScriptValue>)
            {
                return value;
            }
            else if constexpr (std::is_same_v<T, bool>)
            {
                return ToBool(value);
            }
            else if constexpr (std::is_integral_v<T>)
            {
                return static_cast<T>(ToInt(value));
            }
            else if constexpr (std::is_floating_point_v<T>)
            {
                return static_cast<T>(ToFloat(value));
            }
            else if constexpr (std::is_same_v<T, String>)
            {
                return ToText(value);
            }
            else
            {
                static_assert(sizeof(T) == 0, "unsupported return type");
                return T{};
            }
        }

        /// <summary>值是否可调用（脚本函数或宿主函数）。</summary>
        /// <param name="value">脚本值。</param>
        /// <returns>可调用返回 true。</returns>
        [[nodiscard]] static bool IsCallable(const ScriptValue& value) noexcept
        {
            return value.Type() == ScriptType::Function || value.Type() == ScriptType::Native;
        }

        /// <summary>脚本函数的形参个数；宿主函数或非函数返回 -1。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">脚本值。</param>
        /// <returns>形参个数，未知为 -1。</returns>
        [[nodiscard]] static Int32 CallableArity(const ScriptRuntime& runtime,
                                                 const ScriptValue& value)
        {
            if (value.Type() != ScriptType::Function) { return -1; }
            const ScriptRuntime::FunctionInfo* info =
                runtime.GetFunction(value.HandleValue());
            return info == nullptr ? -1 : static_cast<Int32>(info->ParameterCount);
        }

        /// <summary>脚本数组 → 数值向量（非数组返回空）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">数组值。</param>
        /// <returns>数值列表。</returns>
        [[nodiscard]] static std::vector<Float64> ToNumbers(const ScriptRuntime& runtime,
                                                           const ScriptValue& value)
        {
            std::vector<Float64> numbers;
            const std::vector<ScriptValue>* items =
                StdlibDetail::ArrayItems(runtime, value);
            if (items == nullptr) { return numbers; }
            numbers.reserve(items->size());
            for (const ScriptValue& item : *items)
            {
                numbers.push_back(ScriptRuntime::ToNumber(item));
            }
            return numbers;
        }

        /// <summary>数值向量 → 脚本数组。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="numbers">数值列表。</param>
        /// <returns>脚本数组。</returns>
        [[nodiscard]] static ScriptValue FromNumbers(ScriptRuntime& runtime,
                                                    const std::vector<Float64>& numbers)
        {
            std::vector<ScriptValue> items;
            items.reserve(numbers.size());
            for (Float64 number : numbers)
            {
                items.push_back(ScriptValue::Number(number));
            }
            return runtime.CreateArray(items.data(), items.size());
        }

        /// <summary>脚本数组 → 32 位整数向量（非数组返回空，元素截断取整）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">数组值。</param>
        /// <returns>整数列表。</returns>
        [[nodiscard]] static std::vector<Int32> ToInts(const ScriptRuntime& runtime,
                                                     const ScriptValue& value)
        {
            std::vector<Int32> numbers;
            const std::vector<ScriptValue>* items =
                StdlibDetail::ArrayItems(runtime, value);
            if (items == nullptr) { return numbers; }
            numbers.reserve(items->size());
            for (const ScriptValue& item : *items)
            {
                numbers.push_back(static_cast<Int32>(ToInt(item)));
            }
            return numbers;
        }

        /// <summary>32 位整数向量 → 脚本数组。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="numbers">整数列表。</param>
        /// <returns>脚本数组。</returns>
        [[nodiscard]] static ScriptValue FromInts(ScriptRuntime& runtime,
                                                  const std::vector<Int32>& numbers)
        {
            std::vector<ScriptValue> items;
            items.reserve(numbers.size());
            for (Int32 number : numbers)
            {
                items.push_back(ScriptValue::Number(static_cast<Float64>(number)));
            }
            return runtime.CreateArray(items.data(), items.size());
        }

        /// <summary>脚本数组 → 64 位整数向量（非数组返回空）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">数组值。</param>
        /// <returns>整数列表。</returns>
        [[nodiscard]] static std::vector<Int64> ToInt64s(const ScriptRuntime& runtime,
                                                        const ScriptValue& value)
        {
            std::vector<Int64> numbers;
            const std::vector<ScriptValue>* items =
                StdlibDetail::ArrayItems(runtime, value);
            if (items == nullptr) { return numbers; }
            numbers.reserve(items->size());
            for (const ScriptValue& item : *items)
            {
                numbers.push_back(ToInt(item));
            }
            return numbers;
        }

        /// <summary>64 位整数向量 → 脚本数组。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="numbers">整数列表。</param>
        /// <returns>脚本数组。</returns>
        [[nodiscard]] static ScriptValue FromInt64s(ScriptRuntime& runtime,
                                                    const std::vector<Int64>& numbers)
        {
            std::vector<ScriptValue> items;
            items.reserve(numbers.size());
            for (Int64 number : numbers)
            {
                items.push_back(ScriptValue::Number(static_cast<Float64>(number)));
            }
            return runtime.CreateArray(items.data(), items.size());
        }

        /// <summary>脚本数组 → 布尔向量（非数组返回空，按真值转换）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">数组值。</param>
        /// <returns>布尔列表。</returns>
        [[nodiscard]] static std::vector<bool> ToBools(const ScriptRuntime& runtime,
                                                      const ScriptValue& value)
        {
            std::vector<bool> flags;
            const std::vector<ScriptValue>* items =
                StdlibDetail::ArrayItems(runtime, value);
            if (items == nullptr) { return flags; }
            flags.reserve(items->size());
            for (const ScriptValue& item : *items)
            {
                flags.push_back(ToBool(item));
            }
            return flags;
        }

        /// <summary>布尔向量 → 脚本数组。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="flags">布尔列表。</param>
        /// <returns>脚本数组。</returns>
        [[nodiscard]] static ScriptValue FromBools(ScriptRuntime& runtime,
                                                   const std::vector<bool>& flags)
        {
            std::vector<ScriptValue> items;
            items.reserve(flags.size());
            for (bool flag : flags)
            {
                items.push_back(ScriptValue::Boolean(flag));
            }
            return runtime.CreateArray(items.data(), items.size());
        }

        /// <summary>脚本数组 → 文本向量（非字符串元素转空串）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">数组值。</param>
        /// <returns>文本列表。</returns>
        [[nodiscard]] static std::vector<String> ToTexts(const ScriptRuntime& runtime,
                                                        const ScriptValue& value)
        {
            std::vector<String> texts;
            const std::vector<ScriptValue>* items =
                StdlibDetail::ArrayItems(runtime, value);
            if (items == nullptr) { return texts; }
            texts.reserve(items->size());
            for (const ScriptValue& item : *items)
            {
                texts.push_back(item.IsString() ? item.AsString() : String());
            }
            return texts;
        }

        /// <summary>脚本对象字段数（非对象返回 0）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">对象值。</param>
        /// <returns>字段个数。</returns>
        [[nodiscard]] static SizeType FieldCount(const ScriptRuntime& runtime,
                                                 const ScriptValue& value)
        {
            if (value.Type() != ScriptType::Object ||
                value.HandleValue() >= runtime.Objects().size())
            {
                return 0;
            }
            return runtime.Objects()[value.HandleValue()].Fields.Count();
        }

        /// <summary>重命名字段（保持插入位置）；缺失或新名为空返回 false。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="object">目标对象。</param>
        /// <param name="from">旧字段名。</param>
        /// <param name="to">新字段名。</param>
        /// <returns>改名成功返回 true。</returns>
        static bool RenameField(ScriptRuntime& runtime, const ScriptValue& object,
                                const String& from, const String& to)
        {
            if (object.Type() != ScriptType::Object ||
                object.HandleValue() >= runtime.Objects().size() ||
                from.IsEmpty() || to.IsEmpty())
            {
                return false;
            }
            auto& fields = runtime.Objects()[object.HandleValue()].Fields;
            for (SizeType index = 0; index < fields.Count(); ++index)
            {
                if (String(fields[index].Key.c_str()) != from) { continue; }
                fields[index].Key = std::string(to.Data(), to.Length());
                return true;
            }
            return false;
        }

        /// <summary>删除字段；字段不存在或目标非对象返回 false。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="object">目标对象。</param>
        /// <param name="name">字段名。</param>
        /// <returns>删除成功返回 true。</returns>
        static bool RemoveField(ScriptRuntime& runtime, const ScriptValue& object,
                                const String& name)
        {
            if (object.Type() != ScriptType::Object ||
                object.HandleValue() >= runtime.Objects().size() || name.IsEmpty())
            {
                return false;
            }
            auto& fields = runtime.Objects()[object.HandleValue()].Fields;
            for (SizeType index = 0; index < fields.Count(); ++index)
            {
                if (String(fields[index].Key.c_str()) != name) { continue; }
                fields.RemoveAt(static_cast<Int32>(index));
                return true;
            }
            return false;
        }

        /// <summary>脚本对象 → 字段列表（非对象返回空）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">对象值。</param>
        /// <returns>键值对列表。</returns>
        [[nodiscard]] static std::vector<std::pair<String, ScriptValue>> ToFields(
            const ScriptRuntime& runtime, const ScriptValue& value)
        {
            std::vector<std::pair<String, ScriptValue>> fields;
            if (value.Type() != ScriptType::Object ||
                value.HandleValue() >= runtime.Objects().size())
            {
                return fields;
            }
            const auto& storage = runtime.Objects()[value.HandleValue()];
            fields.reserve(storage.Fields.Count());
            for (SizeType index = 0; index < storage.Fields.Count(); ++index)
            {
                const auto& field = storage.Fields[index];
                fields.emplace_back(String(field.Key.c_str()), field.Value);
            }
            return fields;
        }

        /// <summary>字段列表 → 脚本对象。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="fields">键值对列表。</param>
        /// <returns>脚本对象。</returns>
        [[nodiscard]] static ScriptValue FromFields(
            ScriptRuntime& runtime,
            const std::vector<std::pair<String, ScriptValue>>& fields)
        {
            ScriptValue object = runtime.CreateObject();
            auto& storage = runtime.Objects()[object.HandleValue()];
            for (const auto& pair : fields)
            {
                ScriptRuntime::ScriptField field;
                field.Key = std::string(pair.first.Data(), pair.first.Length());
                field.Value = pair.second;
                storage.Fields.PushBack(field);
            }
            return object;
        }

        /// <summary>数值字段列表 → 脚本对象。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="fields">键与数值。</param>
        /// <returns>脚本对象。</returns>
        [[nodiscard]] static ScriptValue FromNumberFields(
            ScriptRuntime& runtime,
            const std::vector<std::pair<String, Float64>>& fields)
        {
            std::vector<std::pair<String, ScriptValue>> values;
            values.reserve(fields.size());
            for (const auto& pair : fields)
            {
                values.emplace_back(pair.first, ScriptValue::Number(pair.second));
            }
            return FromFields(runtime, values);
        }

        /// <summary>文本向量 → 脚本数组。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="texts">文本列表。</param>
        /// <returns>脚本数组。</returns>
        [[nodiscard]] static ScriptValue FromTexts(ScriptRuntime& runtime,
                                                  const std::vector<String>& texts)
        {
            std::vector<ScriptValue> items;
            items.reserve(texts.size());
            for (const String& text : texts)
            {
                items.push_back(ScriptValue::Text(text));
            }
            return runtime.CreateArray(items.data(), items.size());
        }

        /// <summary>
        /// 深拷贝脚本值：数组与对象逐层复制，标量原样返回。
        /// 循环引用靠 <paramref name="depthLimit"/> 截断（到达上限时返回原引用），
        /// 因此不会无限递归。
        /// </summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">源值。</param>
        /// <param name="depthLimit">剩余可复制层数。</param>
        /// <returns>拷贝后的值。</returns>
        [[nodiscard]] static ScriptValue CloneValue(ScriptRuntime& runtime,
                                                    const ScriptValue& value,
                                                    SizeType depthLimit = 64)
        {
            if (depthLimit == 0) { return value; }
            if (value.Type() == ScriptType::Object &&
                value.HandleValue() < runtime.Objects().size())
            {
                const auto fields = ToFields(runtime, value);
                ScriptValue copy = runtime.CreateObject();
                for (const auto& field : fields)
                {
                    runtime.SetField(copy,
                                     std::string_view(field.first.CStr(),
                                                      field.first.Length()),
                                     CloneValue(runtime, field.second, depthLimit - 1));
                }
                return copy;
            }
            if (value.Type() == ScriptType::Array &&
                value.HandleValue() < runtime.Arrays().size())
            {
                const std::vector<ScriptValue>& source =
                    runtime.Arrays()[value.HandleValue()].Items;
                std::vector<ScriptValue> items;
                items.reserve(source.size());
                for (const ScriptValue& item : source)
                {
                    items.push_back(CloneValue(runtime, item, depthLimit - 1));
                }
                return runtime.CreateArray(items.data(), items.size());
            }
            return value;
        }

        /// <summary>
        /// 把源对象的字段合并进目标对象（浅合并；值是共享引用，需要隔离请先
        /// 用 <c>CloneValue</c>）。目标与源相同时先快照字段，避免边写边读。
        /// </summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="target">目标对象。</param>
        /// <param name="source">源对象。</param>
        /// <param name="overwrite">同名键是否覆盖。</param>
        /// <returns>实际写入的字段数。</returns>
        [[nodiscard]] static SizeType MergeFields(ScriptRuntime& runtime,
                                                  const ScriptValue& target,
                                                  const ScriptValue& source,
                                                  bool overwrite = true)
        {
            if (target.Type() != ScriptType::Object ||
                source.Type() != ScriptType::Object)
            {
                return 0;
            }
            const auto fields = ToFields(runtime, source);
            std::vector<String> existing;
            if (!overwrite) { existing = KeysOf(runtime, target); }
            SizeType applied = 0;
            for (const auto& field : fields)
            {
                bool present = false;
                for (const String& key : existing)
                {
                    if (key == field.first) { present = true; break; }
                }
                if (present) { continue; }
                runtime.SetField(target,
                                 std::string_view(field.first.CStr(),
                                                  field.first.Length()),
                                 field.second);
                ++applied;
            }
            return applied;
        }

        /// <summary>脚本对象的字段名列表（非对象返回空）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">对象值。</param>
        /// <returns>字段名列表。</returns>
        [[nodiscard]] static std::vector<String> KeysOf(const ScriptRuntime& runtime,
                                                        const ScriptValue& value)
        {
            std::vector<String> keys;
            if (value.Type() != ScriptType::Object ||
                value.HandleValue() >= runtime.Objects().size())
            {
                return keys;
            }
            const auto& storage = runtime.Objects()[value.HandleValue()];
            keys.reserve(storage.Fields.Count());
            for (SizeType index = 0; index < storage.Fields.Count(); ++index)
            {
                keys.emplace_back(storage.Fields[index].Key.c_str());
            }
            return keys;
        }

        /// <summary>按字段名取脚本值；字段缺失或目标非对象返回 false。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="object">对象值。</param>
        /// <param name="name">字段名。</param>
        /// <param name="value">输出字段值。</param>
        /// <returns>字段存在且值非 undefined 时 true。</returns>
        [[nodiscard]] static bool TryGetField(const ScriptRuntime& runtime,
                                              const ScriptValue& object,
                                              const String& name, ScriptValue& value)
        {
            if (object.Type() != ScriptType::Object) { return false; }
            value = runtime.GetField(object,
                                     std::string_view(name.CStr(), name.Length()));
            return !value.IsUndefined();
        }

        /// <summary>取数值字段（缺失或非数值用回退值）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="object">对象值。</param>
        /// <param name="name">字段名。</param>
        /// <param name="fallback">回退值。</param>
        /// <returns>字段数值或回退值。</returns>
        [[nodiscard]] static Float64 GetNumberField(const ScriptRuntime& runtime,
                                                    const ScriptValue& object,
                                                    const String& name,
                                                    Float64 fallback = 0.0)
        {
            ScriptValue value;
            if (!TryGetField(runtime, object, name, value)) { return fallback; }
            return value.IsNumber() ? value.AsNumber() : fallback;
        }

        /// <summary>取文本字段（缺失或非字符串用回退值）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="object">对象值。</param>
        /// <param name="name">字段名。</param>
        /// <param name="fallback">回退值。</param>
        /// <returns>字段文本或回退值。</returns>
        [[nodiscard]] static String GetTextField(const ScriptRuntime& runtime,
                                                 const ScriptValue& object,
                                                 const String& name,
                                                 const String& fallback = String())
        {
            ScriptValue value;
            if (!TryGetField(runtime, object, name, value)) { return fallback; }
            return value.IsString() ? value.AsString() : fallback;
        }

        /// <summary>取布尔字段（按真值转换；缺失用回退值）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="object">对象值。</param>
        /// <param name="name">字段名。</param>
        /// <param name="fallback">回退值。</param>
        /// <returns>字段真值或回退值。</returns>
        [[nodiscard]] static bool GetBoolField(const ScriptRuntime& runtime,
                                               const ScriptValue& object,
                                               const String& name,
                                               bool fallback = false)
        {
            ScriptValue value;
            if (!TryGetField(runtime, object, name, value)) { return fallback; }
            return ToBool(value);
        }

        /// <summary>写数值字段（目标不是对象返回 false）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="object">对象值。</param>
        /// <param name="name">字段名。</param>
        /// <param name="value">数值。</param>
        /// <returns>写入返回 true。</returns>
        static bool SetNumberField(ScriptRuntime& runtime, const ScriptValue& object,
                                   const String& name, Float64 value)
        {
            if (object.Type() != ScriptType::Object) { return false; }
            runtime.SetField(object, std::string_view(name.CStr(), name.Length()),
                             ScriptValue::Number(value));
            return true;
        }

        /// <summary>写文本字段（目标不是对象返回 false）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="object">对象值。</param>
        /// <param name="name">字段名。</param>
        /// <param name="text">文本。</param>
        /// <returns>写入返回 true。</returns>
        static bool SetTextField(ScriptRuntime& runtime, const ScriptValue& object,
                                 const String& name, const String& text)
        {
            if (object.Type() != ScriptType::Object) { return false; }
            runtime.SetField(object, std::string_view(name.CStr(), name.Length()),
                             ScriptValue::Text(text));
            return true;
        }

        /// <summary>写布尔字段（目标不是对象返回 false）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="object">对象值。</param>
        /// <param name="name">字段名。</param>
        /// <param name="flag">真值。</param>
        /// <returns>写入返回 true。</returns>
        static bool SetBoolField(ScriptRuntime& runtime, const ScriptValue& object,
                                 const String& name, bool flag)
        {
            if (object.Type() != ScriptType::Object) { return false; }
            runtime.SetField(object, std::string_view(name.CStr(), name.Length()),
                             ScriptValue::Boolean(flag));
            return true;
        }

        /// <summary>结构深比较：数组逐元素、对象逐字段（字段顺序无关）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>类型与内容都相同返回 true；NaN 与自身不相等。</returns>
        [[nodiscard]] static bool DeepEquals(const ScriptRuntime& runtime,
                                            const ScriptValue& left,
                                            const ScriptValue& right)
        {
            return DeepEqualsAt(runtime, left, right, 0);
        }

        /// <summary>按点分路径读取属性（数组段用数字下标）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="root">根值。</param>
        /// <param name="path">形如 <c>user.tags.0.name</c> 的路径；空路径返回根值。</param>
        /// <returns>路径末端值；任一段缺失返回 undefined。</returns>
        [[nodiscard]] static ScriptValue GetPath(const ScriptRuntime& runtime,
                                                const ScriptValue& root,
                                                StringView path)
        {
            if (path.IsEmpty()) { return root; }
            ScriptValue current = root;
            SizeType start = 0;
            while (start <= path.Length())
            {
                SizeType end = start;
                while (end < path.Length() && path.Data()[end] != '.') { ++end; }
                if (end > start)
                {
                    const StringView segment = path.SubView(start, end - start);
                    current = runtime.GetField(
                        current, std::string_view(segment.Data(), segment.Length()));
                }
                if (end >= path.Length()) { break; }
                start = end + 1;
            }
            return current;
        }

        /// <summary>按点分路径写属性（末端写入对象字段或数组下标）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="root">根值。</param>
        /// <param name="path">点分路径。</param>
        /// <param name="value">新值。</param>
        /// <returns>父节点可写返回 true；中间段缺失或父节点非容器返回 false。</returns>
        static bool SetPath(ScriptRuntime& runtime, const ScriptValue& root,
                            StringView path, const ScriptValue& value)
        {
            if (path.IsEmpty()) { return false; }
            SizeType lastDot = 0;
            bool found = false;
            const SizeType pathLength = path.Length();
            for (SizeType index = 0; index < pathLength; ++index)
            {
                if (path.Data()[index] == '.')
                {
                    lastDot = index;
                    found = true;
                }
            }
            if (!found)
            {
                return SetPathSegment(runtime, root, path, value);
            }
            const ScriptValue parent = GetPath(runtime, root,
                                               path.SubView(0, lastDot));
            return SetPathSegment(runtime, parent,
                                  path.SubView(lastDot + 1,
                                               path.Length() - lastDot - 1),
                                  value);
        }

        /// <summary>路径是否存在且末端不是 undefined。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="root">根值。</param>
        /// <param name="path">点分路径。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool HasPath(const ScriptRuntime& runtime,
                                         const ScriptValue& root, StringView path)
        {
            return !GetPath(runtime, root, path).IsUndefined();
        }

        /// <summary>脚本值 → JSON 文本（函数与 undefined 落成 null）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">脚本值。</param>
        /// <param name="pretty">是否缩进输出。</param>
        /// <returns>JSON 文本。</returns>
        [[nodiscard]] static String ToJsonText(ScriptRuntime& runtime,
                                              const ScriptValue& value,
                                              bool pretty = false)
        {
            return ScriptValueToJson(runtime, value, 0).ToText(pretty);
        }

        /// <summary>JSON 文本 → 脚本值。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="text">JSON 文本。</param>
        /// <param name="value">输出脚本值；失败时保持原值。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool FromJsonText(ScriptRuntime& runtime, const String& text,
                                 ScriptValue& value, String& error)
        {
            Serialization::JsonValue document;
            if (!Serialization::JsonValue::TryParse(text, document, &error))
            {
                return false;
            }
            value = JsonToScriptValue(runtime, document);
            return true;
        }

    private:
        /// <summary>把数字段解析为非负下标。</summary>
        /// <param name="segment">路径段。</param>
        /// <param name="index">输出下标。</param>
        /// <returns>全部为数字返回 true。</returns>
        [[nodiscard]] static bool ParseIndexSegment(StringView segment,
                                                    Int64& index) noexcept
        {
            if (segment.IsEmpty()) { return false; }
            Int64 value = 0;
            const SizeType segmentLength = segment.Length();
            for (SizeType i = 0; i < segmentLength; ++i)
            {
                const char c = segment.Data()[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10 + (c - '0');
                if (value > 0x7FFFFFFFll) { return false; }
            }
            index = value;
            return true;
        }

        /// <summary>写单个路径段：对象字段或数组下标。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="parent">父值。</param>
        /// <param name="segment">末端段。</param>
        /// <param name="value">新值。</param>
        /// <returns>写入成功返回 true。</returns>
        static bool SetPathSegment(ScriptRuntime& runtime,
                                   const ScriptValue& parent, StringView segment,
                                   const ScriptValue& value)
        {
            if (segment.IsEmpty()) { return false; }
            if (parent.Type() == ScriptType::Object)
            {
                runtime.SetField(parent,
                                 std::string_view(segment.Data(), segment.Length()),
                                 value);
                return true;
            }
            if (parent.Type() == ScriptType::Array)
            {
                Int64 index = 0;
                if (!ParseIndexSegment(segment, index)) { return false; }
                if (parent.HandleValue() >= runtime.Arrays().size()) { return false; }
                if (static_cast<SizeType>(index) >=
                    runtime.Arrays()[parent.HandleValue()].Items.size())
                {
                    return false;
                }
                runtime.SetIndex(parent, ScriptValue::Number(
                                             static_cast<Float64>(index)),
                                 value);
                return true;
            }
            return false;
        }

        /// <summary>深比较的最大递归深度（更深的循环引用按不相等处理）。</summary>
        static constexpr SizeType MaxDeepEqualsDepth = 64;

        /// <summary>递归深比较实现。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool DeepEqualsAt(const ScriptRuntime& runtime,
                                               const ScriptValue& left,
                                               const ScriptValue& right, SizeType depth)
        {
            if (left.Type() != right.Type()) { return false; }
            switch (left.Type())
            {
            case ScriptType::Undefined:
            case ScriptType::Null:
                return true;
            case ScriptType::Boolean:
                return left.AsBoolean() == right.AsBoolean();
            case ScriptType::Number:
                // 与 === 一致：NaN 不等于任何值，+0 与 -0 相等
                return left.AsNumber() == right.AsNumber();
            case ScriptType::String:
                return left.AsString() == right.AsString();
            case ScriptType::Array:
            {
                // 同一句柄即同一数组，直接相等（顺带避免自引用死循环）
                if (left.HandleValue() == right.HandleValue()) { return true; }
                if (depth >= MaxDeepEqualsDepth) { return false; }
                const std::vector<ScriptValue>* a =
                    StdlibDetail::ArrayItems(runtime, left);
                const std::vector<ScriptValue>* b =
                    StdlibDetail::ArrayItems(runtime, right);
                if (a == nullptr || b == nullptr || a->size() != b->size())
                {
                    return false;
                }
                for (SizeType i = 0; i < a->size(); ++i)
                {
                    if (!DeepEqualsAt(runtime, (*a)[i], (*b)[i], depth + 1))
                    {
                        return false;
                    }
                }
                return true;
            }
            case ScriptType::Object:
            {
                if (left.HandleValue() == right.HandleValue()) { return true; }
                if (depth >= MaxDeepEqualsDepth) { return false; }
                if (left.HandleValue() >= runtime.Objects().size() ||
                    right.HandleValue() >= runtime.Objects().size())
                {
                    return false;
                }
                const ScriptRuntime::ScriptObject& a =
                    runtime.Objects()[left.HandleValue()];
                const ScriptRuntime::ScriptObject& b =
                    runtime.Objects()[right.HandleValue()];
                if (a.Fields.Count() != b.Fields.Count()) { return false; }
                for (SizeType i = 0; i < a.Fields.Count(); ++i)
                {
                    const std::string_view key(a.Fields[i].Key);
                    bool matched = false;
                    for (SizeType j = 0; j < b.Fields.Count(); ++j)
                    {
                        if (std::string_view(b.Fields[j].Key) != key) { continue; }
                        if (!DeepEqualsAt(runtime, a.Fields[i].Value,
                                          b.Fields[j].Value, depth + 1))
                        {
                            return false;
                        }
                        matched = true;
                        break;
                    }
                    if (!matched) { return false; }
                }
                return true;
            }
            default:
                // 函数 / 原生函数按同一句柄判定
                return left.HandleValue() == right.HandleValue();
            }
        }
    };

    /// <summary>从 lambda / 函数指针推导签名的辅助。</summary>
    template <typename T>
    struct CallableTraits;

    template <typename R, typename... Args>
    /// <summary>类型 <c>CallableTraits</c>：职责与用法见下列公开成员。</summary>
    struct CallableTraits<R(*)(Args...)>
    {
        /// <summary>返回类型。</summary>
        using Return = R;
        /// <summary>参数元组。</summary>
        using Arguments = std::tuple<Args...>;
    };

    template <typename C, typename R, typename... Args>
    /// <summary>类型 <c>CallableTraits</c>：职责与用法见下列公开成员。</summary>
    struct CallableTraits<R(C::*)(Args...) const>
    {
        /// <summary>返回类型。</summary>
        using Return = R;
        /// <summary>参数元组。</summary>
        using Arguments = std::tuple<Args...>;
    };

    template <typename C, typename R, typename... Args>
    /// <summary>类型 <c>CallableTraits</c>：职责与用法见下列公开成员。</summary>
    struct CallableTraits<R(C::*)(Args...)>
    {
        /// <summary>返回类型。</summary>
        using Return = R;
        /// <summary>参数元组。</summary>
        using Arguments = std::tuple<Args...>;
    };

    /// <summary>把 lambda 包成带类型转换的宿主函数。</summary>
    template <typename Callable, typename Return, typename... Args, std::size_t... Index>
    HostFunction MakeHostFunctionImpl(Callable callable, std::tuple<Args...>*,
                                       std::index_sequence<Index...>)
    {
        return [callable](ScriptRuntime&, const ScriptValue* arguments,
                          SizeType count) -> ScriptValue
        {
            const auto pick = [&](std::size_t index) -> const ScriptValue&
            {
                static const ScriptValue undefined = ScriptValue::Undefined();
                return (index < count) ? arguments[index] : undefined;
            };
            if constexpr (std::is_void_v<Return>)
            {
                callable(Interop::FromValue<std::decay_t<Args>>(pick(Index))...);
                return ScriptValue::Undefined();
            }
            else
            {
                const Return value =
                    callable(Interop::FromValue<std::decay_t<Args>>(pick(Index))...);
                return Interop::ToValue(value);
            }
        };
    }

    /// <summary>注册类型化宿主函数（参数/返回值自动转换）。</summary>
    template <typename Callable>
    void RegisterTyped(ScriptEngine& engine, StringView name, Callable callable)
    {
        using Traits = CallableTraits<decltype(&Callable::operator())>;
        using Arguments = typename Traits::Arguments;
        using Return = typename Traits::Return;
        constexpr std::size_t arity = std::tuple_size_v<Arguments>;
        engine.RegisterFunction(name,
            MakeHostFunctionImpl<Callable, Return>(callable,
                static_cast<Arguments*>(nullptr),
                std::make_index_sequence<arity>{}));
    }

    /// <summary>可被宿主重复调用的脚本函数（模块 + 函数值）。</summary>
    class ScriptCallable final
    {
    public:
        /// <summary>构造 <c>ScriptCallable</c>：按参数初始化实例。</summary>
        ScriptCallable() = default;

        /// <summary>构造。</summary>
        ScriptCallable(std::shared_ptr<const ScriptModule> module, ScriptValue function)
            : module_(std::move(module)), function_(std::move(function))
        {
        }

        /// <summary>是否持有可调用值。</summary>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return module_ != nullptr
                && (function_.Type() == ScriptType::Function
                    || function_.Type() == ScriptType::Native);
        }

        /// <summary>带实参调用。</summary>
        [[nodiscard]] bool Call(ScriptEngine& engine, const std::vector<ScriptValue>& arguments,
                                 ScriptResult& result) const
        {
            if (!IsValid())
            {
                result = ScriptResult{};
                result.Error = String("callable is empty");
                return false;
            }
            return engine.Invoke(*module_, function_, arguments, result);
        }

        /// <summary>类型化调用（实参自动转脚本值）。</summary>
        template <typename... Args>
        [[nodiscard]] bool Call(ScriptEngine& engine, ScriptResult& result,
                                 Args&&... args) const
        {
            std::vector<ScriptValue> values;
            values.reserve(sizeof...(Args));
            (values.push_back(Interop::ToValue(std::forward<Args>(args))), ...);
            return Call(engine, values, result);
        }

    private:
        /// <summary>模块共享所有权。</summary>
        std::shared_ptr<const ScriptModule> module_;
        /// <summary>函数值。</summary>
        ScriptValue function_;
    };
}  // namespace ASL::Scripting
