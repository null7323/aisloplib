#pragma once

// ============================================================================
//  ASL/Data/DataValue.h
//  值模型（System.Data 的公共基础件）
//
//    * DataException 家族：DataException / ConstraintException /
//      DuplicateNameException / NoNullAllowedException / ReadOnlyException /
//      DeletedRowInaccessibleException / RowNotInTableException
//    * DataRowState —— 行状态机
//    * DataType     —— 列的数据类型
//    * DataValue    —— 单元格值（Null / Boolean / Integer / Number / Text / DateTime）
//
//  这些类型与 DataTable 分离，是为了让 DbDataReader 这类"表之外的读取器"
//  也能只依赖值模型，而不必把整张表拖进来。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Runtime/Convert.h"
#include "../Time/DateTime.h"
#include "../String.h"

#include <cstdlib>
#include <cstring>

namespace ASL::Data
{
    // ========================================================================
    //  异常（对应 System.Data 下的异常类型）
    // ========================================================================
    /// <summary>类型 <c>DataException</c>：职责与用法见下列公开成员。</summary>
    class DataException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>DataException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataException() noexcept : Runtime::SystemException(String("Data error")) {}
        /// <summary>提供 <c>DataException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DataException(String text) noexcept : Runtime::SystemException(std::move(text)) {}
    };

    /// <summary>类型 <c>ConstraintException</c>：职责与用法见下列公开成员。</summary>
    class ConstraintException : public DataException
    {
    public:
        /// <summary>提供 <c>ConstraintException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ConstraintException(String text) noexcept : DataException(std::move(text)) {}
    };

    /// <summary>类型 <c>DuplicateNameException</c>：职责与用法见下列公开成员。</summary>
    class DuplicateNameException : public DataException
    {
    public:
        /// <summary>提供 <c>DuplicateNameException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DuplicateNameException(String text) noexcept : DataException(std::move(text)) {}
    };

    /// <summary>类型 <c>NoNullAllowedException</c>：职责与用法见下列公开成员。</summary>
    class NoNullAllowedException : public ConstraintException
    {
    public:
        /// <summary>提供 <c>NoNullAllowedException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit NoNullAllowedException(String text) noexcept : ConstraintException(std::move(text)) {}
    };

    /// <summary>类型 <c>ReadOnlyException</c>：职责与用法见下列公开成员。</summary>
    class ReadOnlyException : public DataException
    {
    public:
        /// <summary>执行 <c>ReadOnlyException</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ReadOnlyException(String text) noexcept : DataException(std::move(text)) {}
    };

    /// <summary>类型 <c>DeletedRowInaccessibleException</c>：职责与用法见下列公开成员。</summary>
    class DeletedRowInaccessibleException : public DataException
    {
    public:
        /// <summary>提供 <c>DeletedRowInaccessibleException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DeletedRowInaccessibleException(String text) noexcept : DataException(std::move(text)) {}
    };

    /// <summary>类型 <c>RowNotInTableException</c>：职责与用法见下列公开成员。</summary>
    class RowNotInTableException : public DataException
    {
    public:
        /// <summary>提供 <c>RowNotInTableException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit RowNotInTableException(String text) noexcept : DataException(std::move(text)) {}
    };

    // ========================================================================
    //  DataRowState —— 行状态
    // ========================================================================
    /// <summary>类型 <c>DataRowState</c>：职责与用法见下列公开成员。</summary>
    enum class DataRowState : UInt8
    {
        /// <summary>枚举值 <c>Detached</c>。</summary>
        Detached = 1,
        /// <summary>枚举值 <c>Unchanged</c>。</summary>
        Unchanged = 2,
        /// <summary>枚举值 <c>Added</c>。</summary>
        Added = 4,
        /// <summary>枚举值 <c>Deleted</c>。</summary>
        Deleted = 8,
        /// <summary>枚举值 <c>Modified</c>。</summary>
        Modified = 16
    };

    /// <summary>执行 <c>DataRowStateName</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="state">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline const char* DataRowStateName(DataRowState state) noexcept
    {
        switch (state)
        {
        case DataRowState::Detached:  return "Detached";
        case DataRowState::Unchanged: return "Unchanged";
        case DataRowState::Added:     return "Added";
        case DataRowState::Deleted:   return "Deleted";
        case DataRowState::Modified:  return "Modified";
        }
        return "Unknown";
    }

    // ========================================================================
    //  DataType —— 列的数据类型
    // ========================================================================
    /// <summary>类型 <c>DataType</c>：职责与用法见下列公开成员。</summary>
    enum class DataType : UInt8
    {
        /// <summary>枚举值 <c>Object</c>。</summary>
        Object = 0,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean,
        /// <summary>枚举值 <c>Int16</c>。</summary>
        Int16,
        /// <summary>枚举值 <c>Int32</c>。</summary>
        Int32,
        /// <summary>枚举值 <c>Int64</c>。</summary>
        Int64,
        /// <summary>枚举值 <c>UInt32</c>。</summary>
        UInt32,
        /// <summary>枚举值 <c>UInt64</c>。</summary>
        UInt64,
        /// <summary>枚举值 <c>Single</c>。</summary>
        Single,
        /// <summary>枚举值 <c>Double</c>。</summary>
        Double,
        /// <summary>枚举值 <c>Decimal</c>。</summary>
        Decimal,
        /// <summary>枚举值 <c>Text</c>。</summary>
        Text,
        /// <summary>枚举值 <c>DateTime</c>。</summary>
        DateTime
    };

    /// <summary>执行 <c>DataTypeName</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="type">类型标识。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline const char* DataTypeName(DataType type) noexcept
    {
        switch (type)
        {
        case DataType::Object:   return "Object";
        case DataType::Boolean:  return "Boolean";
        case DataType::Int16:    return "Int16";
        case DataType::Int32:    return "Int32";
        case DataType::Int64:    return "Int64";
        case DataType::UInt32:   return "UInt32";
        case DataType::UInt64:   return "UInt64";
        case DataType::Single:   return "Single";
        case DataType::Double:   return "Double";
        case DataType::Decimal:  return "Decimal";
        case DataType::Text:     return "String";
        case DataType::DateTime: return "DateTime";
        }
        return "Object";
    }

    // ========================================================================
    //  DataValue —— 单元格值
    // ========================================================================
    /// <summary>类型 <c>DataValueKind</c>：职责与用法见下列公开成员。</summary>
    enum class DataValueKind : UInt8
    {
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null = 0,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean,
        /// <summary>枚举值 <c>Integer</c>。</summary>
        Integer,
        /// <summary>枚举值 <c>Number</c>。</summary>
        Number,
        /// <summary>枚举值 <c>Text</c>。</summary>
        Text,
        /// <summary>枚举值 <c>DateTime</c>。</summary>
        DateTime
    };

    namespace Implementation
    {
        /// <summary>函数 <c>IdentifierEquals</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <param name="ignoreCase">输入参数 <c>ignoreCase</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline bool IdentifierEquals(const String& left, const String& right,
                                                   bool ignoreCase) noexcept
        {
            if (!ignoreCase)
            {
                return left.CompareTo(right) == 0;
            }
            if (left.Length() != right.Length())
            {
                return false;
            }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'a' && a <= 'z') { a = static_cast<char>(a - 'a' + 'A'); }
                if (b >= 'a' && b <= 'z') { b = static_cast<char>(b - 'a' + 'A'); }
                if (a != b)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>尝试完成 <c>TryParseInt64</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] inline bool TryParseInt64(const String& text, Int64& result) noexcept
        {
            const char* begin = text.CStr();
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
            result = static_cast<Int64>(parsed);
            return true;
        }

        /// <summary>尝试完成 <c>TryParseDouble</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] inline bool TryParseDouble(const String& text, double& result) noexcept
        {
            const char* begin = text.CStr();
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
            result = parsed;
            return true;
        }
    }  // namespace Implementation

    /// <summary>类型 <c>DataValue</c>：职责与用法见下列公开成员。</summary>
    class DataValue
    {
    public:
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue() = default;

        /// <summary>提供 <c>Null</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static DataValue Null()
        {
            return DataValue();
        }

        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(bool value) : valueKind(DataValueKind::Boolean)
        {
            storage.integer = value ? 1 : 0;
        }

        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(Int16 value) : valueKind(DataValueKind::Integer) { storage.integer = value; }
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(Int32 value) : valueKind(DataValueKind::Integer) { storage.integer = value; }
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(Int64 value) : valueKind(DataValueKind::Integer) { storage.integer = value; }
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(UInt16 value) : valueKind(DataValueKind::Integer) { storage.integer = value; }
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(UInt32 value) : valueKind(DataValueKind::Integer) { storage.integer = value; }
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(UInt64 value) : valueKind(DataValueKind::Integer)
        {
            storage.integer = static_cast<Int64>(value);
        }
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(float value) : valueKind(DataValueKind::Number) { storage.number = value; }
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(double value) : valueKind(DataValueKind::Number) { storage.number = value; }
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(const char* value)
            : valueKind(value == nullptr ? DataValueKind::Null : DataValueKind::Text)
            , text(value == nullptr ? String() : String(value))
        {}
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(const String& value) : valueKind(DataValueKind::Text), text(value) {}
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(String&& value) : valueKind(DataValueKind::Text), text(std::move(value)) {}
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(const DateTime& value) : valueKind(DataValueKind::DateTime), dateTime(value) {}
        /// <summary>提供 <c>DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataValue(DateTime&& value) : valueKind(DataValueKind::DateTime), dateTime(std::move(value)) {}

        /// <summary>函数 <c>DataValue</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const DataValue&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        DataValue(const DataValue&) = default;
        /// <summary>函数 <c>DataValue</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>DataValue&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        DataValue(DataValue&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        DataValue& operator=(const DataValue&) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        DataValue& operator=(DataValue&&) noexcept = default;
        /// <summary>提供 <c>~DataValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~DataValue() = default;

        /// <summary>提供 <c>Kind</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DataValueKind Kind() const noexcept { return valueKind; }
        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept { return valueKind == DataValueKind::Null; }
        /// <summary>判断 <c>IsNumeric</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNumeric() const noexcept
        {
            return valueKind == DataValueKind::Integer || valueKind == DataValueKind::Number;
        }

        // ---- 取值（允许跨类型转换，失败抛 FormatException / OverflowException） ----
        /// <summary>提供 <c>AsBoolean</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool AsBoolean() const
        {
            switch (valueKind)
            {
            case DataValueKind::Null:     return false;
            case DataValueKind::Boolean:
            case DataValueKind::Integer:  return storage.integer != 0;
            case DataValueKind::Number:   return storage.number != 0.0;
            case DataValueKind::Text:     return Runtime::Convert::ToBoolean(text);
            case DataValueKind::DateTime: return dateTime.Ticks() != 0;
            }
            return false;
        }

        /// <summary>提供 <c>AsInt64</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 AsInt64() const
        {
            switch (valueKind)
            {
            case DataValueKind::Null:     return 0;
            case DataValueKind::Boolean:
            case DataValueKind::Integer:  return storage.integer;
            case DataValueKind::Number:   return static_cast<Int64>(storage.number);
            case DataValueKind::Text:
            {
                Int64 parsed = 0;
                if (Implementation::TryParseInt64(text, parsed))
                {
                    return parsed;
                }
                double numeric = 0;
                if (Implementation::TryParseDouble(text, numeric))
                {
                    return static_cast<Int64>(numeric);
                }
                Runtime::ThrowHelpers::ThrowFormat();
            }
            case DataValueKind::DateTime: return dateTime.Ticks();
            }
            return 0;
        }

        /// <summary>提供 <c>AsInt32</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 AsInt32() const
        {
            const Int64 value = AsInt64();
            if (value < NumericLimits::MinValue<Int32>() || value > NumericLimits::MaxValue<Int32>())
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return static_cast<Int32>(value);
        }

        /// <summary>提供 <c>AsDouble</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double AsDouble() const
        {
            switch (valueKind)
            {
            case DataValueKind::Null:     return 0.0;
            case DataValueKind::Boolean:
            case DataValueKind::Integer:  return static_cast<double>(storage.integer);
            case DataValueKind::Number:   return storage.number;
            case DataValueKind::Text:
            {
                double parsed = 0;
                if (Implementation::TryParseDouble(text, parsed))
                {
                    return parsed;
                }
                Runtime::ThrowHelpers::ThrowFormat();
            }
            case DataValueKind::DateTime: return static_cast<double>(dateTime.Ticks());
            }
            return 0.0;
        }

        /// <summary>提供 <c>AsString</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String AsString() const
        {
            switch (valueKind)
            {
            case DataValueKind::Null:     return String();
            case DataValueKind::Boolean:  return storage.integer != 0 ? String("True") : String("False");
            case DataValueKind::Integer:  return Runtime::Convert::ToString(storage.integer);
            case DataValueKind::Number:   return Runtime::Convert::ToString(storage.number);
            case DataValueKind::Text:     return text;
            case DataValueKind::DateTime: return dateTime.ToString();
            }
            return String();
        }

        /// <summary>提供 <c>AsDateTime</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AsDateTime() const
        {
            switch (valueKind)
            {
            case DataValueKind::Null:     return DateTime();
            case DataValueKind::DateTime: return dateTime;
            case DataValueKind::Text:
            {
                DateTime parsed;
                if (DateTime::TryParse(text.CStr(), parsed))
                {
                    return parsed;
                }
                Runtime::ThrowHelpers::ThrowFormat();
            }
            case DataValueKind::Boolean:
            case DataValueKind::Integer:  return DateTime::FromTicks(storage.integer);
            case DataValueKind::Number:   return DateTime::FromTicks(static_cast<Int64>(storage.number));
            }
            return DateTime();
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            return AsString();
        }

        /// <summary>SQL 风格比较：Null 视为最小；数值跨 Integer/Number 比较；Text 按序数比较</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] int CompareTo(const DataValue& other) const
        {
            if (valueKind == DataValueKind::Null || other.valueKind == DataValueKind::Null)
            {
                if (valueKind == other.valueKind)
                {
                    return 0;
                }
                return valueKind == DataValueKind::Null ? -1 : 1;
            }

            if (IsNumeric() && other.IsNumeric())
            {
                if (valueKind == DataValueKind::Integer && other.valueKind == DataValueKind::Integer)
                {
                    if (storage.integer < other.storage.integer) { return -1; }
                    return storage.integer > other.storage.integer ? 1 : 0;
                }
                const double left = AsDouble();
                const double right = other.AsDouble();
                if (left < right) { return -1; }
                return left > right ? 1 : 0;
            }

            if (valueKind == DataValueKind::Boolean && other.valueKind == DataValueKind::Boolean)
            {
                const Int64 left = storage.integer != 0 ? 1 : 0;
                const Int64 right = other.storage.integer != 0 ? 1 : 0;
                return left < right ? -1 : (left > right ? 1 : 0);
            }

            if (valueKind == DataValueKind::DateTime && other.valueKind == DataValueKind::DateTime)
            {
                if (dateTime.Ticks() < other.dateTime.Ticks()) { return -1; }
                return dateTime.Ticks() > other.dateTime.Ticks() ? 1 : 0;
            }

            // 混合类型：退化为文本比较（与 DataTable 的宽松比较语义一致）
            return AsString().CompareTo(other.AsString());
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const DataValue& other) const { return CompareTo(other) == 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const DataValue& other) const { return CompareTo(other) != 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const DataValue& other) const { return CompareTo(other) < 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<=(const DataValue& other) const { return CompareTo(other) <= 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>(const DataValue& other) const { return CompareTo(other) > 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>=(const DataValue& other) const { return CompareTo(other) >= 0; }

    private:
        /// <summary>类型 <c>Storage</c>：职责与用法见下列公开成员。</summary>
        union Storage
        {
            Int64 integer;
            double number;
        };

        /// <summary>保存 <c>valueKind</c> 的状态；类型与取值范围见声明。</summary>
        DataValueKind valueKind = DataValueKind::Null;
        Storage storage{ 0 };
        /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
        String text;
        /// <summary>保存 <c>dateTime</c> 的状态；类型与取值范围见声明。</summary>
        DateTime dateTime;
    };

}  // namespace ASL::Data
