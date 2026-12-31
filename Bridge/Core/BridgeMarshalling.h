#pragma once

// ============================================================================
//  Bridge/Core/BridgeMarshalling.h
//  强类型编组器：BridgeValue ↔ C++ 标量 / 记录 / JSON
//
//  设计目标
//  --------------------------------------------------------------------------
//  外部语言通过 BridgeValue 传参，C++ 侧函数仍可使用强类型。BridgeScalar<T>
//  提供带范围检查的读写；BridgeRecord 提供对象字段的必填/选填读取；
//  BridgeJsonBridge 提供与 ASL JSON 的双向转换。任何溢出、类型不符或越界
//  都返回 BridgeError，绝不静默截断。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/Serialization/Json.h"
#include "../../ASL/String.h"
#include "BridgeError.h"
#include "BridgeValue.h"

#include <cmath>
#include <limits>
#include <type_traits>
#include <utility>

namespace ASL::Bridge
{
    /// <summary>把 BridgeValue 编组为指定 C++ 标量的强类型编组器。</summary>
    /// <typeparam name="T">目标 C++ 类型（布尔、整数、浮点或 String）。</typeparam>
    template <typename T>
    class BridgeScalar final
    {
    public:
        /// <summary>从 BridgeValue 解出目标标量。</summary>
        /// <param name="source">源值。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool Read(const BridgeValue& source, T& output, BridgeError& error)
        {
            if constexpr (std::is_same_v<T, bool>)
            {
                if (!source.IsBoolean())
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("expected boolean"), String("BridgeScalar"));
                    return false;
                }
                output = source.AsBoolean();
                return true;
            }
            else if constexpr (std::is_integral_v<T>)
            {
                if (!source.IsNumber())
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("expected numeric value"), String("BridgeScalar"));
                    return false;
                }
                const Float64 number = source.AsFloat();
                if (!std::isfinite(number))
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("non-finite number cannot convert to integer"),
                                        String("BridgeScalar"));
                    return false;
                }
                if constexpr (std::is_signed_v<T>)
                {
                    const Float64 lo = static_cast<Float64>((std::numeric_limits<T>::min)());
                    const Float64 hi = -static_cast<Float64>((std::numeric_limits<T>::min)());
                    if (number < lo || number >= hi)
                    {
                        error = BridgeError(BridgeStatus::OutOfRange,
                                            String("signed integer out of range"),
                                            String("BridgeScalar"));
                        return false;
                    }
                    output = static_cast<T>(number);
                }
                else
                {
                    const Float64 hi = static_cast<Float64>((std::numeric_limits<T>::max)()) + 1.0;
                    if (number < 0.0 || number >= hi)
                    {
                        error = BridgeError(BridgeStatus::OutOfRange,
                                            String("unsigned integer out of range"),
                                            String("BridgeScalar"));
                        return false;
                    }
                    output = static_cast<T>(number);
                }
                return true;
            }
            else if constexpr (std::is_floating_point_v<T>)
            {
                if (!source.IsNumber())
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("expected numeric value"), String("BridgeScalar"));
                    return false;
                }
                const Float64 number = source.AsFloat();
                if constexpr (sizeof(T) < sizeof(Float64))
                {
                    if (!std::isfinite(number) &&
                        std::fabs(number) > static_cast<Float64>((std::numeric_limits<T>::max)()))
                    {
                        error = BridgeError(BridgeStatus::OutOfRange,
                                            String("float out of range"), String("BridgeScalar"));
                        return false;
                    }
                }
                output = static_cast<T>(number);
                return true;
            }
            else if constexpr (std::is_same_v<T, String>)
            {
                if (!source.IsString())
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("expected string"), String("BridgeScalar"));
                    return false;
                }
                output = source.AsString();
                return true;
            }
            else
            {
                error = BridgeError(BridgeStatus::Unsupported,
                                    String("unsupported scalar type"), String("BridgeScalar"));
                return false;
            }
        }

        /// <summary>把 C++ 标量包装成 BridgeValue。</summary>
        /// <param name="value">源标量。</param>
        /// <returns>对应的 BridgeValue。</returns>
        [[nodiscard]] static BridgeValue Write(const T& value)
        {
            if constexpr (std::is_same_v<T, bool>)
            {
                return BridgeValue::Boolean(value);
            }
            else if constexpr (std::is_integral_v<T>)
            {
                if constexpr (std::is_signed_v<T>)
                {
                    return BridgeValue::Integer(static_cast<Int64>(value));
                }
                else
                {
                    return BridgeValue::Integer(static_cast<Int64>(value));
                }
            }
            else if constexpr (std::is_floating_point_v<T>)
            {
                return BridgeValue::Float(static_cast<Float64>(value));
            }
            else if constexpr (std::is_same_v<T, String>)
            {
                return BridgeValue::Text(value);
            }
            else
            {
                return BridgeValue::Null();
            }
        }
    };

    /// <summary>对象字段访问器：提供必填字段、选填字段与类型化读取。</summary>
    class BridgeRecord final
    {
    public:
        /// <summary>包装一个对象值（非对象时按空对象处理）。</summary>
        /// <param name="value">对象值。</param>
        explicit BridgeRecord(const BridgeValue& value) noexcept : value_(&value) {}

        /// <summary>取得底层值引用。</summary>
        /// <returns>包装的 BridgeValue。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return *value_; }

        /// <summary>判断是否为对象类型。</summary>
        /// <returns>为 Object 返回 true。</returns>
        [[nodiscard]] bool IsObject() const noexcept { return value_->IsObject(); }

        /// <summary>读取必填字段。</summary>
        /// <param name="key">字段名。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>字段值指针；缺失时返回 nullptr 并填写错误。</returns>
        [[nodiscard]] const BridgeValue* Require(const String& key, BridgeError& error) const
        {
            const BridgeValue* found = value_->Find(key);
            if (found == nullptr)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing required field: ") + key,
                                    String("BridgeRecord"));
            }
            return found;
        }

        /// <summary>读取选填字段。</summary>
        /// <param name="key">字段名。</param>
        /// <param name="fallback">字段缺失时的返回值。</param>
        /// <returns>字段值或回退值。</returns>
        [[nodiscard]] BridgeValue Optional(const String& key,
                                           BridgeValue fallback = BridgeValue::Null()) const
        {
            const BridgeValue* found = value_->Find(key);
            return found != nullptr ? *found : fallback;
        }

        /// <summary>按强类型读取必填字段。</summary>
        /// <typeparam name="T">目标标量类型。</typeparam>
        /// <param name="key">字段名。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>读取与转换成功返回 true。</returns>
        template <typename T>
        [[nodiscard]] bool ReadRequired(const String& key, T& output, BridgeError& error) const
        {
            const BridgeValue* found = Require(key, error);
            return found != nullptr && BridgeScalar<T>::Read(*found, output, error);
        }

        /// <summary>按强类型读取选填字段。</summary>
        /// <typeparam name="T">目标标量类型。</typeparam>
        /// <param name="key">字段名。</param>
        /// <param name="output">输出值；缺失时保持不变。</param>
        /// <param name="fallback">缺失时的默认值。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>字段存在且转换成功返回 true；缺失返回 true 且不修改 output。</returns>
        template <typename T>
        [[nodiscard]] bool ReadOptional(const String& key, T& output, const T& fallback,
                                        BridgeError& error) const
        {
            const BridgeValue* found = value_->Find(key);
            if (found == nullptr) { output = fallback; return true; }
            return BridgeScalar<T>::Read(*found, output, error);
        }

    private:
        /// <summary>被包装的值指针。</summary>
        const BridgeValue* value_;
    };

    /// <summary>BridgeValue 与 ASL JSON 的双向编组门面。</summary>
    class BridgeJsonBridge final
    {
    public:
        /// <summary>把 BridgeValue 编为 JSON 文本。</summary>
        /// <param name="value">源值。</param>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] static String Serialize(const BridgeValue& value)
        {
            return value.ToJsonText();
        }

        /// <summary>从 JSON 文本解出 BridgeValue。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Deserialize(const String& text, BridgeValue& output,
                                              BridgeError& error)
        {
            return BridgeValue::FromJsonText(text, output, error);
        }

        /// <summary>为对象键名转换命名风格（snake_case ↔ camelCase）。</summary>
        /// <param name="value">源值。</param>
        /// <param name="toCamel">为 true 转 camelCase，否则转 snake_case。</param>
        /// <returns>键名转换后的新值；非对象原样返回。</returns>
        [[nodiscard]] static BridgeValue ConvertKeyStyle(const BridgeValue& value, bool toCamel)
        {
            if (value.IsArray())
            {
                BridgeValue::ArrayStorage items;
                items.reserve(value.AsArray().size());
                for (const BridgeValue& item : value.AsArray())
                {
                    items.push_back(ConvertKeyStyle(item, toCamel));
                }
                return BridgeValue(std::move(items));
            }
            if (!value.IsObject()) { return value; }
            BridgeValue result = BridgeValue::Object();
            for (const auto& member : value.AsObject())
            {
                result.Set(ConvertKey(member.First, toCamel),
                           ConvertKeyStyle(member.Second, toCamel));
            }
            return result;
        }

    private:
        /// <summary>转换单个键名。</summary>
        /// <param name="key">源键名。</param>
        /// <param name="toCamel">目标风格。</param>
        /// <returns>转换后的键名。</returns>
        [[nodiscard]] static String ConvertKey(const String& key, bool toCamel)
        {
            StringBuilder builder;
            bool upperNext = false;
            for (SizeType i = 0; i < key.Length(); ++i)
            {
                const char c = key[i];
                if (c == '_')
                {
                    if (toCamel) { upperNext = true; }
                    else { builder.Append('_'); }
                    continue;
                }
                if (!toCamel && c >= 'A' && c <= 'Z')
                {
                    if (i > 0 && key[i - 1] != '_') { builder.Append('_'); }
                    builder.Append(static_cast<char>(c - 'A' + 'a'));
                    continue;
                }
                if (toCamel && upperNext && c >= 'a' && c <= 'z')
                {
                    builder.Append(static_cast<char>(c - 'a' + 'A'));
                    upperNext = false;
                    continue;
                }
                upperNext = false;
                builder.Append(c);
            }
            return builder.ToStringMove();
        }
    };
}
