#pragma once

// ============================================================================
//  ASL/Data/SqlTypes.h
//  可空 SQL 值类型（对应 System.Data.SqlTypes）
//
//  与普通值类型的区别
//  --------------------------------------------------------------------------
//  * **默认即 NULL**：`SqlInt32 value;` 就是一个 NULL 值，和 .NET 的
//    SqlTypes 结构体一致；
//  * 读取 `Value()` 时若为 NULL，抛 `SqlNullValueException`；
//  * 算术与比较都是**三值逻辑**：任一操作数为 NULL，结果就是 NULL；
//  * 比较返回 `SqlBoolean`（而不是 bool），这样 `NULL = 1` 得到 NULL 而不是
//    false，符合 T-SQL 语义。
//
//  内容
//  --------------------------------------------------------------------------
//    INullable / SqlTypeException / SqlNullValueException
//    SqlBoolean
//    SqlByte / SqlInt16 / SqlInt32 / SqlInt64      （SqlArithmetic<整数>）
//    SqlSingle / SqlDouble / SqlMoney / SqlDecimal （SqlArithmetic<浮点>）
//    SqlString / SqlDateTime / SqlBinary / SqlGuid
//
//  说明
//  --------------------------------------------------------------------------
//  * `SqlDecimal` 用 double 承载（15~16 位有效数字），不是 .NET 的 38 位定点
//    实现；需要高精度时请用 Mathematics::BigFloat 自行承载；
//  * `SqlMoney` 同样以 double 承载，保留 4 位小数的显示语义。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Core/Utility.h"
#include "../Core/Hash.h"
#include "../Runtime/Exceptions.h"
#include "../Runtime/Convert.h"
#include "../Runtime/Guid.h"
#include "../Time/DateTime.h"
#include "../String.h"
#include "../Collections/List.h"
#include "DataValue.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <type_traits>

namespace ASL
{
    // 与 System.Guid 对齐：运行时 Guid 同时以 ASL::Guid 可见
    /// <summary>别名 <c>Runtime::Guid</c>：等价于声明中的目标类型。</summary>
    using Runtime::Guid;
}  // namespace ASL

namespace ASL::Data::SqlTypes
{
    // ========================================================================
    //  异常
    // ========================================================================
    /// <summary>类型 <c>SqlTypeException</c>：职责与用法见下列公开成员。</summary>
    class SqlTypeException : public DataException
    {
    public:
        /// <summary>提供 <c>SqlTypeException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlTypeException() noexcept : DataException(String("SQL type error")) {}
        /// <summary>提供 <c>SqlTypeException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SqlTypeException(String text) noexcept : DataException(std::move(text)) {}
    };

    /// <summary>类型 <c>SqlNullValueException</c>：职责与用法见下列公开成员。</summary>
    class SqlNullValueException : public SqlTypeException
    {
    public:
        /// <summary>提供 <c>SqlNullValueException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlNullValueException() noexcept : SqlTypeException(String("Data is Null.")) {}
        /// <summary>提供 <c>SqlNullValueException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SqlNullValueException(String text) noexcept : SqlTypeException(std::move(text)) {}
    };

    /// <summary>可空值契约</summary>
    class INullable
    {
    public:
        /// <summary>提供 <c>~INullable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~INullable() = default;
        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual bool IsNull() const = 0;
    };

    /// <summary>函数 <c>ThrowNullValue</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    [[noreturn]] inline void ThrowNullValue()
    {
        Runtime::ThrowHelper::Throw<SqlNullValueException>(String("Data is Null. This method or property cannot be called "
                                           "on Null values."));
    }

    class SqlBoolean;

    // ========================================================================
    //  SqlBoolean —— 三值逻辑
    // ========================================================================
    class SqlBoolean : public INullable
    {
    public:
        /// <summary>提供 <c>SqlBoolean</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlBoolean() noexcept = default;
        /// <summary>提供 <c>SqlBoolean</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlBoolean(bool value) noexcept : stateValue(value ? 1 : 0) {}

        /// <summary>提供 <c>Null</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlBoolean Null() noexcept { return SqlBoolean(); }
        /// <summary>提供 <c>True</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlBoolean True() noexcept { return SqlBoolean(true); }
        /// <summary>提供 <c>False</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlBoolean False() noexcept { return SqlBoolean(false); }

        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept override { return stateValue == 2; }
        /// <summary>判断 <c>IsTrue</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsTrue() const noexcept { return stateValue == 1; }
        /// <summary>判断 <c>IsFalse</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsFalse() const noexcept { return stateValue == 0; }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Value() const
        {
            if (IsNull())
            {
                ThrowNullValue();
            }
            return stateValue == 1;
        }

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit operator bool() const { return Value(); }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlBoolean Parse(const String& text)
        {
            const String trimmed = text.Trim();
            if (trimmed.CompareTo(String("true")) == 0 || trimmed.CompareTo(String("1")) == 0)
            {
                return SqlBoolean(true);
            }
            if (trimmed.CompareTo(String("false")) == 0 || trimmed.CompareTo(String("0")) == 0)
            {
                return SqlBoolean(false);
            }
            if (trimmed.CompareTo(String("Null")) == 0 || trimmed.CompareTo(String("null")) == 0)
            {
                return SqlBoolean();
            }
            Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("Invalid SqlBoolean value: ") + text);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (IsNull())
            {
                return String("Null");
            }
            return stateValue == 1 ? String("True") : String("False");
        }

        // ---- 三值逻辑运算 ----
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator&(const SqlBoolean& other) const
        {
            // 0 优先：NULL & 0 = 0
            if ((IsFalse()) || other.IsFalse())
            {
                return SqlBoolean(false);
            }
            if (IsNull() || other.IsNull())
            {
                return SqlBoolean();
            }
            return SqlBoolean(true);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator|(const SqlBoolean& other) const
        {
            // 1 优先：NULL | 1 = 1
            if (IsTrue() || other.IsTrue())
            {
                return SqlBoolean(true);
            }
            if (IsNull() || other.IsNull())
            {
                return SqlBoolean();
            }
            return SqlBoolean(false);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator^(const SqlBoolean& other) const
        {
            if (IsNull() || other.IsNull())
            {
                return SqlBoolean();
            }
            return SqlBoolean(IsTrue() != other.IsTrue());
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator!() const
        {
            if (IsNull())
            {
                return SqlBoolean();
            }
            return SqlBoolean(IsFalse());
        }

        // 比较：任一为 NULL 则结果为 NULL
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator==(const SqlBoolean& other) const
        {
            if (IsNull() || other.IsNull())
            {
                return SqlBoolean();
            }
            return SqlBoolean(IsTrue() == other.IsTrue());
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator!=(const SqlBoolean& other) const
        {
            SqlBoolean equality = (*this == other);
            return !equality;
        }

        /// <summary>不区分 NULL 的相等（便于容器/测试使用）</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] bool Equals(const SqlBoolean& other) const noexcept
        {
            return stateValue == other.stateValue;
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int32 GetHashCode() const noexcept
        {
            return static_cast<Int32>(stateValue);
        }

    private:
        /// <summary>0 = false，1 = true，2 = null</summary>
        Byte stateValue = 2;
    };

    // ========================================================================
    //  SqlArithmetic<TTag> —— 数值型可空值
    // ========================================================================
    template <typename TValue, typename TTag = void>
    /// <summary>类型 <c>SqlArithmetic</c>：职责与用法见下列公开成员。</summary>
    class SqlArithmetic : public INullable
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = TValue;

        /// <summary>提供 <c>SqlArithmetic</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlArithmetic() noexcept = default;
        /// <summary>提供 <c>SqlArithmetic</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlArithmetic(TValue value) noexcept : storedValue(value), nullValue(false) {}

        /// <summary>提供 <c>Null</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlArithmetic Null() noexcept { return SqlArithmetic(); }

        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept override { return nullValue; }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TValue Value() const
        {
            if (nullValue)
            {
                ThrowNullValue();
            }
            return storedValue;
        }

        /// <summary>提供 <c>TValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit operator TValue() const { return Value(); }

        // ---- 解析 / 输出 ----------------------------------------------------
        /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryParse(const String& text, SqlArithmetic& result) noexcept
        {
            const String trimmed = text.Trim();
            if (trimmed.CompareTo(String("Null")) == 0 || trimmed.CompareTo(String("null")) == 0)
            {
                result = SqlArithmetic();
                return true;
            }
            if (trimmed.IsEmpty())
            {
                return false;
            }
            const char* begin = trimmed.CStr();
            char* end = nullptr;
            if constexpr (std::is_integral_v<TValue>)
            {
                const long long parsed = std::strtoll(begin, &end, 10);
                if (end == begin || *end != '\0')
                {
                    return false;
                }
                if (parsed < static_cast<long long>(NumericLimits::MinValue<TValue>()) ||
                    parsed > static_cast<long long>(NumericLimits::MaxValue<TValue>()))
                {
                    return false;
                }
                result = SqlArithmetic(static_cast<TValue>(parsed));
                return true;
            }
            else
            {
                const double parsed = std::strtod(begin, &end);
                if (end == begin || *end != '\0')
                {
                    return false;
                }
                result = SqlArithmetic(static_cast<TValue>(parsed));
                return true;
            }
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlArithmetic Parse(const String& text)
        {
            SqlArithmetic result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("Invalid SQL numeric value: ") + text);
            }
            return result;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (nullValue)
            {
                return String("Null");
            }
            if constexpr (std::is_integral_v<TValue>)
            {
                return Runtime::Convert::ToString(static_cast<Int64>(storedValue));
            }
            else
            {
                return Runtime::Convert::ToString(static_cast<double>(storedValue));
            }
        }

        // ---- 算术 ----------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlArithmetic operator+(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlArithmetic();
            }
            return SqlArithmetic(static_cast<TValue>(storedValue + other.storedValue));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlArithmetic operator-(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlArithmetic();
            }
            return SqlArithmetic(static_cast<TValue>(storedValue - other.storedValue));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlArithmetic operator*(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlArithmetic();
            }
            return SqlArithmetic(static_cast<TValue>(storedValue * other.storedValue));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlArithmetic operator/(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlArithmetic();
            }
            if (other.storedValue == TValue(0))
            {
                Runtime::ThrowHelpers::ThrowDivideByZero();
            }
            if constexpr (std::is_integral_v<TValue>)
            {
                // 有符号整数的最小值除以 -1 会溢出（C++ 里是未定义行为）；
                // .NET 的 SqlInt32/SqlInt64 在这里抛 OverflowException。
                if constexpr (std::is_signed_v<TValue>)
                {
                    if (storedValue == NumericLimits::MinValue<TValue>() &&
                        other.storedValue == TValue(-1))
                    {
                        Runtime::ThrowHelpers::ThrowOverflow();
                    }
                }
                return SqlArithmetic(static_cast<TValue>(storedValue / other.storedValue));
            }
            else
            {
                return SqlArithmetic(static_cast<TValue>(storedValue / other.storedValue));
            }
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlArithmetic operator%(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlArithmetic();
            }
            if constexpr (std::is_integral_v<TValue>)
            {
                if (other.storedValue == TValue(0))
                {
                    Runtime::ThrowHelpers::ThrowDivideByZero();
                }
                if constexpr (std::is_signed_v<TValue>)
                {
                    if (storedValue == NumericLimits::MinValue<TValue>() &&
                        other.storedValue == TValue(-1))
                    {
                        Runtime::ThrowHelpers::ThrowOverflow();
                    }
                }
                return SqlArithmetic(static_cast<TValue>(storedValue % other.storedValue));
            }
            else
            {
                return SqlArithmetic(static_cast<TValue>(std::fmod(storedValue, other.storedValue)));
            }
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlArithmetic operator-() const
        {
            if (nullValue)
            {
                return SqlArithmetic();
            }
            return SqlArithmetic(static_cast<TValue>(-storedValue));
        }

        // ---- 比较（返回 SqlBoolean） ---------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator==(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue == other.storedValue);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator!=(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue != other.storedValue);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator<(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue < other.storedValue);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator<=(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue <= other.storedValue);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator>(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue > other.storedValue);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator>=(const SqlArithmetic& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue >= other.storedValue);
        }

        /// <summary>不区分 NULL 的相等</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] bool Equals(const SqlArithmetic& other) const noexcept
        {
            if (nullValue != other.nullValue)
            {
                return false;
            }
            return nullValue || storedValue == other.storedValue;
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int32 GetHashCode() const noexcept
        {
            if (nullValue)
            {
                return 0;
            }
            return static_cast<Int32>(ASL::Hash<TValue>{}(storedValue));
        }

    private:
        TValue storedValue{};
        /// <summary>保存 <c>nullValue</c> 的状态；类型与取值范围见声明。</summary>
        bool nullValue = true;
    };

    // ---- 具名类型（与 .NET 的 SqlTypes 一一对应） --------------------------
    /// <summary>别名 <c>SqlByte</c>：等价于声明中的目标类型。</summary>
    using SqlByte = SqlArithmetic<Byte>;
    /// <summary>别名 <c>SqlInt16</c>：等价于声明中的目标类型。</summary>
    using SqlInt16 = SqlArithmetic<Int16>;
    /// <summary>别名 <c>SqlInt32</c>：等价于声明中的目标类型。</summary>
    using SqlInt32 = SqlArithmetic<Int32>;
    /// <summary>别名 <c>SqlInt64</c>：等价于声明中的目标类型。</summary>
    using SqlInt64 = SqlArithmetic<Int64>;

    /// <summary>类型 <c>SqlSingleTag</c>：职责与用法见下列公开成员。</summary>
    struct SqlSingleTag {};
    /// <summary>类型 <c>SqlDoubleTag</c>：职责与用法见下列公开成员。</summary>
    struct SqlDoubleTag {};
    /// <summary>类型 <c>SqlMoneyTag</c>：职责与用法见下列公开成员。</summary>
    struct SqlMoneyTag {};
    /// <summary>类型 <c>SqlDecimalTag</c>：职责与用法见下列公开成员。</summary>
    struct SqlDecimalTag {};

    /// <summary>别名 <c>SqlSingle</c>：等价于声明中的目标类型。</summary>
    using SqlSingle = SqlArithmetic<float, SqlSingleTag>;
    /// <summary>别名 <c>SqlDouble</c>：等价于声明中的目标类型。</summary>
    using SqlDouble = SqlArithmetic<double, SqlDoubleTag>;
    /// <summary>别名 <c>SqlMoney</c>：等价于声明中的目标类型。</summary>
    using SqlMoney = SqlArithmetic<double, SqlMoneyTag>;
    /// <summary>别名 <c>SqlDecimal</c>：等价于声明中的目标类型。</summary>
    using SqlDecimal = SqlArithmetic<double, SqlDecimalTag>;

    // ========================================================================
    //  SqlString
    // ========================================================================
    /// <summary>类型 <c>SqlString</c>：职责与用法见下列公开成员。</summary>
    class SqlString : public INullable
    {
    public:
        /// <summary>提供 <c>SqlString</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlString() = default;
        /// <summary>提供 <c>SqlString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlString(const String& value) : textValue(value), nullValue(false) {}
        /// <summary>提供 <c>SqlString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlString(const char* value)
            : textValue(value == nullptr ? String() : String(value))
            , nullValue(value == nullptr)
        {}

        /// <summary>提供 <c>Null</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlString Null() noexcept { return SqlString(); }

        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept override { return nullValue; }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const
        {
            if (nullValue)
            {
                ThrowNullValue();
            }
            return textValue;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Length() const
        {
            return nullValue ? 0 : textValue.Length();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlString operator+(const SqlString& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlString();
            }
            return SqlString(textValue + other.textValue);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        SqlString& operator+=(const SqlString& other)
        {
            if (!nullValue && !other.nullValue)
            {
                textValue = textValue + other.textValue;
            }
            else
            {
                nullValue = true;
                textValue = String();
            }
            return *this;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlString Parse(const String& text)
        {
            if (text.CompareTo(String("Null")) == 0 || text.CompareTo(String("null")) == 0)
            {
                return SqlString();
            }
            return SqlString(text);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            return nullValue ? String("Null") : textValue;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator==(const SqlString& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(textValue.CompareTo(other.textValue) == 0);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator!=(const SqlString& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(textValue.CompareTo(other.textValue) != 0);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator<(const SqlString& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(textValue.CompareTo(other.textValue) < 0);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator>(const SqlString& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(textValue.CompareTo(other.textValue) > 0);
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const SqlString& other) const noexcept
        {
            if (nullValue != other.nullValue)
            {
                return false;
            }
            return nullValue || textValue.CompareTo(other.textValue) == 0;
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int32 GetHashCode() const noexcept
        {
            return nullValue ? 0 : static_cast<Int32>(ASL::Hash<String>{}(textValue));
        }

    private:
        /// <summary>保存 <c>textValue</c> 的状态；类型与取值范围见声明。</summary>
        String textValue;
        /// <summary>保存 <c>nullValue</c> 的状态；类型与取值范围见声明。</summary>
        bool nullValue = true;
    };

    // ========================================================================
    //  SqlDateTime
    // ========================================================================
    /// <summary>类型 <c>SqlDateTime</c>：职责与用法见下列公开成员。</summary>
    class SqlDateTime : public INullable
    {
    public:
        /// <summary>提供 <c>SqlDateTime</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlDateTime() = default;
        /// <summary>提供 <c>SqlDateTime</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlDateTime(const DateTime& value) : storedValue(value), nullValue(false) {}

        /// <summary>提供 <c>Null</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlDateTime Null() noexcept { return SqlDateTime(); }

        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept override { return nullValue; }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const DateTime& Value() const
        {
            if (nullValue)
            {
                ThrowNullValue();
            }
            return storedValue;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlDateTime Parse(const String& text)
        {
            if (text.CompareTo(String("Null")) == 0 || text.CompareTo(String("null")) == 0)
            {
                return SqlDateTime();
            }
            DateTime parsed;
            if (!DateTime::TryParse(text.CStr(), parsed))
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("Invalid SqlDateTime value: ") + text);
            }
            return SqlDateTime(parsed);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            return nullValue ? String("Null") : storedValue.ToString();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator==(const SqlDateTime& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue.Ticks() == other.storedValue.Ticks());
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator!=(const SqlDateTime& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue.Ticks() != other.storedValue.Ticks());
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator<(const SqlDateTime& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue.Ticks() < other.storedValue.Ticks());
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator>(const SqlDateTime& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue.Ticks() > other.storedValue.Ticks());
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const SqlDateTime& other) const noexcept
        {
            if (nullValue != other.nullValue)
            {
                return false;
            }
            return nullValue || storedValue.Ticks() == other.storedValue.Ticks();
        }

    private:
        /// <summary>保存 <c>storedValue</c> 的状态；类型与取值范围见声明。</summary>
        DateTime storedValue;
        /// <summary>保存 <c>nullValue</c> 的状态；类型与取值范围见声明。</summary>
        bool nullValue = true;
    };

    // ========================================================================
    //  SqlBinary
    // ========================================================================
    /// <summary>类型 <c>SqlBinary</c>：职责与用法见下列公开成员。</summary>
    class SqlBinary : public INullable
    {
    public:
        /// <summary>提供 <c>SqlBinary</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlBinary() = default;
        /// <summary>提供 <c>SqlBinary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SqlBinary(Collections::List<Byte> value)
            : bytes(std::move(value))
            , nullValue(false)
        {}

        /// <summary>提供 <c>Null</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlBinary Null() noexcept { return SqlBinary(); }

        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept override { return nullValue; }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& Value() const
        {
            if (nullValue)
            {
                ThrowNullValue();
            }
            return bytes;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Length() const noexcept { return nullValue ? 0 : bytes.Count(); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBinary operator+(const SqlBinary& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBinary();
            }
            Collections::List<Byte> combined;
            combined.Reserve(bytes.Count() + other.bytes.Count());
            for (SizeType i = 0; i < bytes.Count(); ++i)
            {
                combined.PushBack(bytes[i]);
            }
            for (SizeType i = 0; i < other.bytes.Count(); ++i)
            {
                combined.PushBack(other.bytes[i]);
            }
            return SqlBinary(std::move(combined));
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (nullValue)
            {
                return String("Null");
            }
            StringBuilder builder;
            static const char* digits = "0123456789ABCDEF";
            const SizeType bytesCount = bytes.Count();
            for (SizeType i = 0; i < bytesCount; ++i)
            {
                builder.Append(digits[(bytes[i] >> 4) & 0x0F]);
                builder.Append(digits[bytes[i] & 0x0F]);
            }
            return builder.ToStringMove();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator==(const SqlBinary& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            if (bytes.Count() != other.bytes.Count())
            {
                return SqlBoolean(false);
            }
            const SizeType bytesCount = bytes.Count();
            for (SizeType i = 0; i < bytesCount; ++i)
            {
                if (bytes[i] != other.bytes[i])
                {
                    return SqlBoolean(false);
                }
            }
            return SqlBoolean(true);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator!=(const SqlBinary& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return !(*this == other);
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const SqlBinary& other) const noexcept
        {
            if (nullValue != other.nullValue)
            {
                return false;
            }
            if (nullValue)
            {
                return true;
            }
            if (bytes.Count() != other.bytes.Count())
            {
                return false;
            }
            for (SizeType i = 0; i < bytes.Count(); ++i)
            {
                if (bytes[i] != other.bytes[i])
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>保存 <c>bytes</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> bytes;
        /// <summary>保存 <c>nullValue</c> 的状态；类型与取值范围见声明。</summary>
        bool nullValue = true;
    };

    // ========================================================================
    //  SqlGuid
    // ========================================================================
    /// <summary>类型 <c>SqlGuid</c>：职责与用法见下列公开成员。</summary>
    class SqlGuid : public INullable
    {
    public:
        /// <summary>提供 <c>SqlGuid</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlGuid() = default;
        /// <summary>提供 <c>SqlGuid</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SqlGuid(const Guid& value) : storedValue(value), nullValue(false) {}

        /// <summary>提供 <c>Null</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlGuid Null() noexcept { return SqlGuid(); }

        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept override { return nullValue; }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Guid& Value() const
        {
            if (nullValue)
            {
                ThrowNullValue();
            }
            return storedValue;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SqlGuid Parse(const String& text)
        {
            if (text.CompareTo(String("Null")) == 0 || text.CompareTo(String("null")) == 0)
            {
                return SqlGuid();
            }
            return SqlGuid(Guid::Parse(text));
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            return nullValue ? String("Null") : storedValue.ToString();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator==(const SqlGuid& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return SqlBoolean(storedValue.ToString().CompareTo(other.storedValue.ToString()) == 0);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SqlBoolean operator!=(const SqlGuid& other) const
        {
            if (nullValue || other.nullValue)
            {
                return SqlBoolean();
            }
            return !(*this == other);
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const SqlGuid& other) const noexcept
        {
            if (nullValue != other.nullValue)
            {
                return false;
            }
            return nullValue ||
                   storedValue.ToString().CompareTo(other.storedValue.ToString()) == 0;
        }

    private:
        /// <summary>保存 <c>storedValue</c> 的状态；类型与取值范围见声明。</summary>
        Guid storedValue;
        /// <summary>保存 <c>nullValue</c> 的状态；类型与取值范围见声明。</summary>
        bool nullValue = true;
    };

}  // namespace ASL::Data::SqlTypes
