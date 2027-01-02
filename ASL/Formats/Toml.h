#pragma once

// ============================================================================
//  ASL/Formats/Toml.h
//  TOML 1.0 解析器 —— Formats::Toml::Parse / Document / Table / Value
//
//  BCL 没有 TOML，这里是按 toml.io 的 v1.0.0 规范补的独立模块。
//
//  支持范围（TOML 1.0）
//  --------------------------------------------------------------------------
//  * 注释、空行、CRLF / LF；
//  * 键：裸键 [A-Za-z0-9_-]、基本字符串键、字面量字符串键、点分键；
//  * 字符串：基本 / 字面量 / 多行基本（含行尾续行）/ 多行字面量，
//    \uXXXX 与 \UXXXXXXXX 转义（代理区与 > U+10FFFF 会报错）；
//  * 数值：十进制 / 0x / 0o / 0b 整数（下划线分隔、溢出检查）、
//    浮点（含 inf / nan 与指数），并拒绝前导零；
//  * 布尔、数组（可跨行、可尾随逗号）、内联表；
//  * 日期时间四种形态：偏移日期时间、本地日期时间、本地日期、本地时间，
//    并按年月日 / 闰年 / 闰秒校验；
//  * 标准表 [a.b] 与表数组 [[a.b]]，并区分"隐式表 / 点分键创建 / 显式定义 / 内联"
//    四种状态 —— 重复定义、把内联表再展开、把标量当表用都会报错。
//
//  与 .NET 的关系
//  --------------------------------------------------------------------------
//  完全独立；错误用 Expected<Document, ParseError> 返回，不抛异常给调用者。
//
//  已知取舍
//  --------------------------------------------------------------------------
//  * 解析结果是只读树：Table / Array 用 shared_ptr 共享，拷贝 Value 不深拷贝；
//  * Table::TryGetPath 用 '.' 粗略切分，无法表达含点的引号键（请逐级 TryGet）；
//  * 位置信息按 UTF-8 字节计列号（不是码点数），够定位到行即可。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Expected.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cmath>
#include <cstdlib>
#include <limits>
#include <memory>
#include <utility>
#include <variant>

namespace ASL::Formats::Toml
{
    class Table;
    class Array;

    namespace Implementation
    {
        /// <summary>递归下降解析器（前置声明，供三个类声明友元）。</summary>
        struct Parser;
    }

    /// <summary>TOML 值类型。</summary>
    enum class Type : UInt8
    {
        /// <summary>表（含根表、内联表、表数组的元素）。</summary>
        Table = 0,
        /// <summary>数组。</summary>
        Array = 1,
        /// <summary>字符串。</summary>
        String = 2,
        /// <summary>64 位有符号整数。</summary>
        Integer = 3,
        /// <summary>双精度浮点。</summary>
        Float = 4,
        /// <summary>布尔。</summary>
        Boolean = 5,
        /// <summary>日期/时间。</summary>
        DateTime = 6
    };

    /// <summary>日期时间的四种形态。</summary>
    enum class DateTimeKind : UInt8
    {
        /// <summary>1979-05-27T07:32:00Z（带偏移）。</summary>
        OffsetDateTime = 0,
        /// <summary>1979-05-27T07:32:00（无偏移）。</summary>
        LocalDateTime = 1,
        /// <summary>1979-05-27。</summary>
        LocalDate = 2,
        /// <summary>07:32:00。</summary>
        LocalTime = 3
    };

    /// <summary>解析后的日期时间（字段已校验，<c>Text</c> 保留原始写法）。</summary>
    struct DateTime
    {
        /// <summary>形态。</summary>
        DateTimeKind Kind = DateTimeKind::LocalDateTime;
        /// <summary>年（本地时间形态为 0）。</summary>
        Int32 Year = 0;
        /// <summary>月 1..12（本地时间形态为 0）。</summary>
        Int32 Month = 0;
        /// <summary>日 1..31（本地时间形态为 0）。</summary>
        Int32 Day = 0;
        /// <summary>时 0..23。</summary>
        Int32 Hour = 0;
        /// <summary>分 0..59。</summary>
        Int32 Minute = 0;
        /// <summary>秒 0..60（允许闰秒）。</summary>
        Int32 Second = 0;
        /// <summary>纳秒 0..999999999。</summary>
        UInt32 Nanosecond = 0;
        /// <summary>与 UTC 的偏移分钟数（仅 OffsetDateTime）。</summary>
        Int32 OffsetMinutes = 0;
        /// <summary>原始文本。</summary>
        String Text;
    };

    /// <summary>TOML 值（只读树节点；表/数组通过 shared_ptr 共享）。</summary>
    class Value
    {
    private:
        friend struct Implementation::Parser;

        /// <summary>当前类型标签。</summary>
        Type type = Type::Table;
        /// <summary>实际存储。</summary>
        std::variant<String, Int64, double, bool, DateTime,
                     std::shared_ptr<Table>, std::shared_ptr<Array>> data;

        /// <summary>类型不匹配时的统一报错。</summary>
        /// <param name="expected">期望的类型名。</param>
        [[noreturn]] void ThrowWrongType(const char* expected) const
        {
            String message = String("TOML value is not a ");
            message = message + String(expected);
            message = message + String(".");
            Runtime::ThrowHelpers::ThrowInvalidOperation(message.CStr());
        }

    public:
        /// <summary>构造一个空表值（默认构造仅用于容器占位）。</summary>
        Value()
            : type(Type::Table)
            , data(std::in_place_type<std::shared_ptr<Table>>, std::make_shared<Table>())
        {}

        /// <summary>构造布尔值。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Value(bool value)
            : type(Type::Boolean), data(value)
        {}

        /// <summary>构造整数值。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Value(Int64 value)
            : type(Type::Integer), data(value)
        {}

        /// <summary>构造浮点值。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Value(double value)
            : type(Type::Float), data(value)
        {}

        /// <summary>构造字符串值。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Value(String value)
            : type(Type::String), data(std::move(value))
        {}

        /// <summary>构造字符串值（C 字符串）。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Value(const char* value)
            : type(Type::String), data(String(value))
        {}

        /// <summary>构造日期时间值。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Value(DateTime value)
            : type(Type::DateTime), data(std::move(value))
        {}

        /// <summary>由表指针构造表值。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Value FromTable(std::shared_ptr<Table> value)
        {
            Value result;
            result.type = Type::Table;
            result.data = std::move(value);
            return result;
        }

        /// <summary>由数组指针构造数组值。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Value FromArray(std::shared_ptr<Array> value)
        {
            Value result;
            result.type = Type::Array;
            result.data = std::move(value);
            return result;
        }

        /// <summary>当前类型。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Type Kind() const noexcept { return type; }

        /// <summary>是否为表。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsTable() const noexcept { return type == Type::Table; }
        /// <summary>是否为数组。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsArray() const noexcept { return type == Type::Array; }
        /// <summary>是否为字符串。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsString() const noexcept { return type == Type::String; }
        /// <summary>是否为整数。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsInteger() const noexcept { return type == Type::Integer; }
        /// <summary>是否为浮点。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsFloat() const noexcept { return type == Type::Float; }
        /// <summary>是否为布尔。</summary>
        [[nodiscard]] bool IsBoolean() const noexcept { return type == Type::Boolean; }
        /// <summary>是否为日期时间。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsDateTime() const noexcept { return type == Type::DateTime; }

        /// <summary>取字符串（类型不符抛 InvalidOperationException）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& AsString() const
        {
            if (type != Type::String) { ThrowWrongType("string"); }
            return std::get<String>(data);
        }

        /// <summary>取整数（类型不符抛异常）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 AsInteger() const
        {
            if (type != Type::Integer) { ThrowWrongType("integer"); }
            return std::get<Int64>(data);
        }

        /// <summary>取浮点（整数也可读出，整数按值转换）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double AsFloat() const
        {
            if (type == Type::Float) { return std::get<double>(data); }
            if (type == Type::Integer) { return static_cast<double>(std::get<Int64>(data)); }
            ThrowWrongType("float");
        }

        /// <summary>取布尔（类型不符抛异常）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool AsBoolean() const
        {
            if (type != Type::Boolean) { ThrowWrongType("boolean"); }
            return std::get<bool>(data);
        }

        /// <summary>取日期时间（类型不符抛异常）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const DateTime& AsDateTime() const
        {
            if (type != Type::DateTime) { ThrowWrongType("date-time"); }
            return std::get<DateTime>(data);
        }

        /// <summary>取表（类型不符抛异常）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Table& AsTable() const;

        /// <summary>取数组（类型不符抛异常）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Array& AsArray() const;

        /// <summary>尝试取字符串（类型不符返回 nullptr）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String* TryString() const noexcept
        {
            return type == Type::String ? &std::get<String>(data) : nullptr;
        }

        /// <summary>尝试取整数（类型不符返回 nullptr）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Int64* TryInteger() const noexcept
        {
            return type == Type::Integer ? &std::get<Int64>(data) : nullptr;
        }

        /// <summary>尝试取浮点（类型不符返回 nullptr）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const double* TryFloat() const noexcept
        {
            return type == Type::Float ? &std::get<double>(data) : nullptr;
        }

        /// <summary>尝试取布尔（类型不符返回 nullptr）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const bool* TryBoolean() const noexcept
        {
            return type == Type::Boolean ? &std::get<bool>(data) : nullptr;
        }

        /// <summary>尝试取日期时间（类型不符返回 nullptr）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const DateTime* TryDateTime() const noexcept
        {
            return type == Type::DateTime ? &std::get<DateTime>(data) : nullptr;
        }

        /// <summary>尝试取表（类型不符返回 nullptr）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Table* TryTable() const noexcept
        {
            return type == Type::Table ? std::get<std::shared_ptr<Table>>(data).get() : nullptr;
        }

        /// <summary>尝试取数组（类型不符返回 nullptr）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Array* TryArray() const noexcept
        {
            return type == Type::Array ? std::get<std::shared_ptr<Array>>(data).get() : nullptr;
        }
    };

    /// <summary>TOML 数组（有序，元素可为任意类型）。</summary>
    class Array
    {
    private:
        friend struct Implementation::Parser;

        /// <summary>元素存储。</summary>
        Collections::List<Value> items;

    public:
        /// <summary>元素个数。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return items.Count(); }

        /// <summary>是否为空。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return items.IsEmpty(); }

        /// <summary>按下标取元素（越界抛异常）。</summary>
        /// <param name="index">下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] const Value& operator[](SizeType index) const
        {
            if (index >= items.Count()) { Runtime::ThrowHelpers::ThrowIndexOutOfRange(); }
            return items[index];
        }

        /// <summary>底层只读列表（便于范围 for）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Value>& Items() const noexcept { return items; }
    };

    /// <summary>TOML 表（保持键的插入顺序）。</summary>
    class Table
    {
    private:
        friend struct Implementation::Parser;

        /// <summary>表的定义状态，用于识别 TOML 的重复定义规则。</summary>
        enum class State : UInt8
        {
            /// <summary>作为父路径被隐式创建（后续可用 [a] 显式定义）。</summary>
            Implicit = 0,
            /// <summary>由点分键创建（不允许再用 [a] 定义）。</summary>
            Dotted = 1,
            /// <summary>由 [a] 或内联表显式定义。</summary>
            Explicit = 2,
            /// <summary>内联表（不允许任何后续展开）。</summary>
            Inline = 3
        };

        /// <summary>一个键值对。</summary>
        struct Entry
        {
            /// <summary>键。</summary>
            String Key;
            /// <summary>值。</summary>
            Value Value;
        };

        /// <summary>有序条目。</summary>
        Collections::List<Entry> entries;
        /// <summary>定义状态。</summary>
        State state = State::Implicit;

        /// <summary>按键查找（可变）。</summary>
        /// <param name="key">键。</param>
        /// <returns>未找到返回 nullptr。</returns>
        [[nodiscard]] Entry* FindMutable(StringView key) noexcept
        {
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (entries[i].Key == key) { return &entries[i]; }
            }
            return nullptr;
        }

    public:
        /// <summary>键值对个数。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries.Count(); }

        /// <summary>是否为空表。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return entries.IsEmpty(); }

        /// <summary>按顺序取第 index 个键。</summary>
        /// <param name="index">下标。</param>
        /// <returns>键引用。</returns>
        [[nodiscard]] const String& KeyAt(SizeType index) const
        {
            if (index >= entries.Count()) { Runtime::ThrowHelpers::ThrowIndexOutOfRange(); }
            return entries[index].Key;
        }

        /// <summary>按顺序取第 index 个值。</summary>
        /// <param name="index">下标。</param>
        /// <returns>值引用。</returns>
        [[nodiscard]] const Value& ValueAt(SizeType index) const
        {
            if (index >= entries.Count()) { Runtime::ThrowHelpers::ThrowIndexOutOfRange(); }
            return entries[index].Value;
        }

        /// <summary>按键查找值。</summary>
        /// <param name="key">键。</param>
        /// <returns>未找到返回 nullptr。</returns>
        [[nodiscard]] const Value* TryGet(StringView key) const noexcept
        {
            const SizeType entriesCount = entries.Count();
            for (SizeType i = 0; i < entriesCount; ++i)
            {
                if (entries[i].Key == key) { return &entries[i].Value; }
            }
            return nullptr;
        }

        /// <summary>是否包含某个键。</summary>
        /// <param name="key">键。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Contains(StringView key) const noexcept { return TryGet(key) != nullptr; }

        /// <summary>按点分路径查找（<c>a.b.c</c>；无法表达含点的引号键）。</summary>
        /// <param name="dottedPath">点分路径。</param>
        /// <returns>未找到返回 nullptr。</returns>
        [[nodiscard]] const Value* TryGetPath(StringView dottedPath) const noexcept
        {
            const Value* current = nullptr;
            const Table* table = this;
            SizeType start = 0;
            for (SizeType i = 0; i <= dottedPath.Length(); ++i)
            {
                if (i != dottedPath.Length() && dottedPath[i] != '.') { continue; }
                if (table == nullptr) { return nullptr; }
                current = table->TryGet(dottedPath.SubView(start, i - start));
                if (current == nullptr) { return nullptr; }
                table = current->TryTable();
                start = i + 1;
            }
            return current;
        }

        /// <summary>按键取子表。</summary>
        /// <param name="key">键。</param>
        /// <returns>未找到或类型不符返回 nullptr。</returns>
        [[nodiscard]] const Table* TryGetTable(StringView key) const noexcept
        {
            const Value* value = TryGet(key);
            return value == nullptr ? nullptr : value->TryTable();
        }

        /// <summary>按键取数组。</summary>
        /// <param name="key">键。</param>
        /// <returns>未找到或类型不符返回 nullptr。</returns>
        [[nodiscard]] const Array* TryGetArray(StringView key) const noexcept
        {
            const Value* value = TryGet(key);
            return value == nullptr ? nullptr : value->TryArray();
        }

        /// <summary>按键取字符串。</summary>
        /// <param name="key">键。</param>
        /// <param name="result">输出。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryGetString(StringView key, String& result) const
        {
            const Value* value = TryGet(key);
            if (value == nullptr || !value->IsString()) { return false; }
            result = value->AsString();
            return true;
        }

        /// <summary>按键取整数。</summary>
        /// <param name="key">键。</param>
        /// <param name="result">输出。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryGetInteger(StringView key, Int64& result) const
        {
            const Value* value = TryGet(key);
            if (value == nullptr || !value->IsInteger()) { return false; }
            result = value->AsInteger();
            return true;
        }

        /// <summary>按键取浮点（整数也能读出）。</summary>
        /// <param name="key">键。</param>
        /// <param name="result">输出。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryGetFloat(StringView key, double& result) const
        {
            const Value* value = TryGet(key);
            if (value == nullptr) { return false; }
            if (!value->IsFloat() && !value->IsInteger()) { return false; }
            result = value->AsFloat();
            return true;
        }

        /// <summary>按键取布尔。</summary>
        /// <param name="key">键。</param>
        /// <param name="result">输出。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryGetBoolean(StringView key, bool& result) const
        {
            const Value* value = TryGet(key);
            if (value == nullptr || !value->IsBoolean()) { return false; }
            result = value->AsBoolean();
            return true;
        }
    };

    /// <summary>解析错误（位置按 1 起始的行/列）。</summary>
    struct ParseError
    {
        /// <summary>行号（从 1 开始）。</summary>
        SizeType Line = 0;
        /// <summary>列号（UTF-8 字节，从 1 开始）。</summary>
        SizeType Column = 0;
        /// <summary>错误描述。</summary>
        String Message;
    };

    /// <summary>解析结果：一份文档就是根表。</summary>
    struct Document
    {
        /// <summary>根表。</summary>
        Table Root;
    };

    /// <summary>函数 <c>AsTable</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const Table& Value::AsTable() const
    {
        if (type != Type::Table) { ThrowWrongType("table"); }
        return *std::get<std::shared_ptr<Table>>(data);
    }

    /// <summary>函数 <c>AsArray</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const Array& Value::AsArray() const
    {
        if (type != Type::Array) { ThrowWrongType("array"); }
        return *std::get<std::shared_ptr<Array>>(data);
    }

    namespace Implementation
    {
        /// <summary>内部解析失败信号（只在 Parse 内部传播）。</summary>
        struct ParseFailure
        {
            /// <summary>行号。</summary>
            SizeType Line = 0;
            /// <summary>列号。</summary>
            SizeType Column = 0;
            /// <summary>描述。</summary>
            String Message;
        };

        /// <summary>递归下降解析器。</summary>
        struct Parser
        {
            /// <summary>源文本。</summary>
            const char* text = nullptr;
            /// <summary>源长度。</summary>
            SizeType length = 0;
            /// <summary>当前字节位置。</summary>
            SizeType index = 0;
            /// <summary>当前行号（从 1 开始）。</summary>
            SizeType line = 1;
            /// <summary>当前列号（从 1 开始）。</summary>
            SizeType column = 1;

            /// <summary>构造。</summary>
            /// <param name="data">源文本。</param>
            /// <param name="size">长度。</param>
            Parser(const char* data, SizeType size) noexcept
                : text(data), length(size)
            {}

            /// <summary>是否已到结尾。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] bool AtEnd() const noexcept { return index >= length; }

            /// <summary>向前看第 offset 个字节（越界返回 '\0'）。</summary>
            /// <param name="offset">偏移。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] char Peek(SizeType offset = 0) const noexcept
            {
                return index + offset < length ? text[index + offset] : '\0';
            }

            /// <summary>前进一个字节并维护行列号。</summary>
            /// <returns>被消费的字符。</returns>
            char Advance() noexcept
            {
                const char value = text[index];
                ++index;
                if (value == '\n')
                {
                    ++line;
                    column = 1;
                }
                else
                {
                    ++column;
                }
                return value;
            }

            /// <summary>前进 count 个字节。</summary>
            /// <param name="count">字节数。</param>
            void Advance(SizeType count) noexcept
            {
                for (SizeType i = 0; i < count && index < length; ++i) { Advance(); }
            }

            /// <summary>抛出解析失败。</summary>
            /// <param name="message">描述。</param>
            [[noreturn]] void Fail(const char* message) const
            {
                Runtime::ThrowHelper::Throw<ParseFailure>(line, column, String(message));
            }

            /// <summary>是否为十进制数字。</summary>
            /// <param name="value">字符。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static bool IsDigit(char value) noexcept
            {
                return value >= '0' && value <= '9';
            }

            /// <summary>跳过空格与制表符。</summary>
            void SkipSpaces() noexcept
            {
                while (!AtEnd() && (Peek() == ' ' || Peek() == '\t')) { Advance(); }
            }

            /// <summary>跳过注释（调用时 Peek() 必须是 '#'）。</summary>
            void SkipComment() noexcept
            {
                while (!AtEnd() && Peek() != '\n') { Advance(); }
            }

            /// <summary>跳过空白、换行与注释。</summary>
            void SkipTrivia() noexcept
            {
                while (!AtEnd())
                {
                    const char value = Peek();
                    if (value == ' ' || value == '\t' || value == '\r' || value == '\n')
                    {
                        Advance();
                    }
                    else if (value == '#')
                    {
                        SkipComment();
                    }
                    else
                    {
                        break;
                    }
                }
            }

            /// <summary>要求行尾（允许行尾注释），并消费换行。</summary>
            void ExpectLineEnd()
            {
                SkipSpaces();
                if (Peek() == '#') { SkipComment(); }
                if (AtEnd()) { return; }
                if (Peek() == '\r') { Advance(); }
                if (Peek() != '\n') { Fail("Expected end of line."); }
                Advance();
            }

            /// <summary>要求指定字符。</summary>
            /// <param name="expected">字符。</param>
            void Expect(char expected)
            {
                if (Peek() != expected) { Fail("Unexpected character."); }
                Advance();
            }

            /// <summary>读取固定位数的十进制数（日期时间用）。</summary>
            /// <param name="digits">位数。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Int32 ParseFixedInt(SizeType digits)
            {
                Int32 value = 0;
                for (SizeType i = 0; i < digits; ++i)
                {
                    if (!IsDigit(Peek())) { Fail("Expected a digit."); }
                    value = value * 10 + static_cast<Int32>(Peek() - '0');
                    Advance();
                }
                return value;
            }

            /// <summary>是否为闰年。</summary>
            /// <param name="year">年份。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static bool IsLeapYear(Int32 year) noexcept
            {
                return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
            }

            /// <summary>某年某月的天数。</summary>
            /// <param name="year">年。</param>
            /// <param name="month">月。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static Int32 DaysInMonth(Int32 year, Int32 month) noexcept
            {
                static const Int32 days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
                if (month == 2 && IsLeapYear(year)) { return 29; }
                return days[month - 1];
            }

            /// <summary>追加一个码点的 UTF-8 编码。</summary>
            /// <param name="target">目标字符串。</param>
            /// <param name="codePoint">码点。</param>
            static void AppendCodePoint(String& target, UInt32 codePoint)
            {
                if (codePoint <= 0x7Fu)
                {
                    target.PushBack(static_cast<char>(codePoint));
                }
                else if (codePoint <= 0x7FFu)
                {
                    target.PushBack(static_cast<char>(0xC0u | (codePoint >> 6)));
                    target.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
                }
                else if (codePoint <= 0xFFFFu)
                {
                    target.PushBack(static_cast<char>(0xE0u | (codePoint >> 12)));
                    target.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                    target.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
                }
                else
                {
                    target.PushBack(static_cast<char>(0xF0u | (codePoint >> 18)));
                    target.PushBack(static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)));
                    target.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                    target.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
                }
            }

            /// <summary>解析 4 位或 8 位十六进制转义。</summary>
            /// <param name="digits">位数。</param>
            /// <returns>码点。</returns>
            UInt32 ParseHexEscape(SizeType digits)
            {
                UInt32 value = 0;
                for (SizeType i = 0; i < digits; ++i)
                {
                    const char c = Peek();
                    UInt32 digit = 0;
                    if (c >= '0' && c <= '9') { digit = static_cast<UInt32>(c - '0'); }
                    else if (c >= 'a' && c <= 'f') { digit = static_cast<UInt32>(c - 'a' + 10); }
                    else if (c >= 'A' && c <= 'F') { digit = static_cast<UInt32>(c - 'A' + 10); }
                    else { Fail("Invalid hex digit in escape."); }
                    value = value * 16 + digit;
                    Advance();
                }
                if (value > 0x10FFFFu || (value >= 0xD800u && value <= 0xDFFFu))
                {
                    Fail("Escape is not a valid Unicode scalar value.");
                }
                return value;
            }

            /// <summary>处理转义序列（调用时已消费反斜杠）。</summary>
            /// <param name="target">目标字符串。</param>
            void AppendEscape(String& target)
            {
                const char c = Peek();
                switch (c)
                {
                case 'b': target.PushBack('\b'); Advance(); return;
                case 't': target.PushBack('\t'); Advance(); return;
                case 'n': target.PushBack('\n'); Advance(); return;
                case 'f': target.PushBack('\f'); Advance(); return;
                case 'r': target.PushBack('\r'); Advance(); return;
                case '"': target.PushBack('"'); Advance(); return;
                case '\\': target.PushBack('\\'); Advance(); return;
                case 'u': Advance(); AppendCodePoint(target, ParseHexEscape(4)); return;
                case 'U': Advance(); AppendCodePoint(target, ParseHexEscape(8)); return;
                default: Fail("Invalid escape sequence.");
                }
            }

            /// <summary>是否为字符串中禁止直接出现的控制字符。</summary>
            /// <param name="value">字符。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static bool IsForbiddenControl(char value) noexcept
            {
                const auto byte = static_cast<unsigned char>(value);
                return (byte < 0x20u && value != '\t') || byte == 0x7Fu;
            }

            /// <summary>解析单行基本字符串。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            String ParseBasicString()
            {
                Advance();
                String result;
                for (;;)
                {
                    if (AtEnd()) { Fail("Unterminated string."); }
                    const char c = Peek();
                    if (c == '"') { Advance(); break; }
                    if (c == '\\') { Advance(); AppendEscape(result); continue; }
                    if (IsForbiddenControl(c)) { Fail("Control characters must be escaped."); }
                    result.PushBack(c);
                    Advance();
                }
                return result;
            }

            /// <summary>解析单行字面量字符串。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            String ParseLiteralString()
            {
                Advance();
                String result;
                for (;;)
                {
                    if (AtEnd()) { Fail("Unterminated string."); }
                    const char c = Peek();
                    if (c == '\'') { Advance(); break; }
                    if (IsForbiddenControl(c)) { Fail("Control characters are not allowed in literal strings."); }
                    result.PushBack(c);
                    Advance();
                }
                return result;
            }

            /// <summary>解析多行基本字符串。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            String ParseMultilineBasicString()
            {
                Advance(3);
                if (Peek() == '\r' && Peek(1) == '\n') { Advance(2); }
                else if (Peek() == '\n') { Advance(); }

                String result;
                for (;;)
                {
                    if (AtEnd()) { Fail("Unterminated multi-line string."); }

                    if (Peek() == '"')
                    {
                        SizeType quotes = 0;
                        while (Peek(quotes) == '"') { ++quotes; }
                        if (quotes >= 3)
                        {
                            const SizeType content = quotes - 3;
                            if (content > 2) { Fail("Too many quotes at the end of a multi-line string."); }
                            for (SizeType i = 0; i < content; ++i) { result.PushBack('"'); }
                            Advance(quotes);
                            break;
                        }
                        for (SizeType i = 0; i < quotes; ++i) { result.PushBack('"'); }
                        Advance(quotes);
                        continue;
                    }

                    if (Peek() == '\\')
                    {
                        SizeType probe = 1;
                        while (Peek(probe) == ' ' || Peek(probe) == '\t') { ++probe; }
                        if (Peek(probe) == '\r' || Peek(probe) == '\n')
                        {
                            // 行尾反斜杠：吞掉换行与后续所有空白
                            Advance(probe);
                            while (Peek() == ' ' || Peek() == '\t' || Peek() == '\r' || Peek() == '\n')
                            {
                                Advance();
                            }
                            continue;
                        }
                        Advance();
                        AppendEscape(result);
                        continue;
                    }

                    const char c = Peek();
                    if (c != '\n' && c != '\r' && IsForbiddenControl(c))
                    {
                        Fail("Control characters must be escaped.");
                    }
                    result.PushBack(c);
                    Advance();
                }
                return result;
            }

            /// <summary>解析多行字面量字符串。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            String ParseMultilineLiteralString()
            {
                Advance(3);
                if (Peek() == '\r' && Peek(1) == '\n') { Advance(2); }
                else if (Peek() == '\n') { Advance(); }

                String result;
                for (;;)
                {
                    if (AtEnd()) { Fail("Unterminated multi-line string."); }
                    if (Peek() == '\'')
                    {
                        SizeType quotes = 0;
                        while (Peek(quotes) == '\'') { ++quotes; }
                        if (quotes >= 3)
                        {
                            const SizeType content = quotes - 3;
                            if (content > 2) { Fail("Too many quotes at the end of a multi-line string."); }
                            for (SizeType i = 0; i < content; ++i) { result.PushBack('\''); }
                            Advance(quotes);
                            break;
                        }
                        for (SizeType i = 0; i < quotes; ++i) { result.PushBack('\''); }
                        Advance(quotes);
                        continue;
                    }
                    const char c = Peek();
                    if (c != '\n' && c != '\r' && IsForbiddenControl(c))
                    {
                        Fail("Control characters are not allowed in literal strings.");
                    }
                    result.PushBack(c);
                    Advance();
                }
                return result;
            }

            /// <summary>解析一个键（裸键或引号键）。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            String ParseKey()
            {
                const char first = Peek();
                if (first == '"') { return ParseBasicString(); }
                if (first == '\'') { return ParseLiteralString(); }

                String key;
                while (!AtEnd())
                {
                    const char c = Peek();
                    const bool bare = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                                      (c >= '0' && c <= '9') || c == '_' || c == '-';
                    if (!bare) { break; }
                    key.PushBack(c);
                    Advance();
                }
                if (key.IsEmpty()) { Fail("Expected a key."); }
                return key;
            }

            /// <summary>解析点分键。</summary>
            /// <param name="path">输出路径。</param>
            void ParseDottedKey(Collections::List<String>& path)
            {
                for (;;)
                {
                    SkipSpaces();
                    path.PushBack(ParseKey());
                    SkipSpaces();
                    if (Peek() != '.') { break; }
                    Advance();
                }
            }

            /// <summary>解析布尔。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Value ParseBoolean()
            {
                if (Peek() == 't')
                {
                    if (Peek(1) != 'r' || Peek(2) != 'u' || Peek(3) != 'e') { Fail("Invalid value."); }
                    Advance(4);
                    return Value(true);
                }
                if (Peek(1) != 'a' || Peek(2) != 'l' || Peek(3) != 's' || Peek(4) != 'e')
                {
                    Fail("Invalid value.");
                }
                Advance(5);
                return Value(false);
            }

            /// <summary>扫描数字主体（去掉下划线），同时判定是否为浮点。</summary>
            /// <param name="isFloat">输出：是否为浮点。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            String ReadNumericToken(bool& isFloat)
            {
                String token;
                bool previousDigit = false;
                bool seenDigit = false;
                isFloat = false;
                for (;;)
                {
                    const char c = Peek();
                    if (IsDigit(c))
                    {
                        token.PushBack(c);
                        Advance();
                        previousDigit = true;
                        seenDigit = true;
                        continue;
                    }
                    if (c == '_')
                    {
                        if (!previousDigit || !IsDigit(Peek(1))) { Fail("Underscores must separate digits."); }
                        Advance();
                        previousDigit = false;
                        continue;
                    }
                    if (c == '.' && !isFloat)
                    {
                        if (!IsDigit(Peek(1))) { Fail("Fraction part requires digits."); }
                        isFloat = true;
                        token.PushBack('.');
                        Advance();
                        previousDigit = false;
                        continue;
                    }
                    if ((c == 'e' || c == 'E') && seenDigit)
                    {
                        isFloat = true;
                        token.PushBack('e');
                        Advance();
                        if (Peek() == '+' || Peek() == '-')
                        {
                            token.PushBack(Advance());
                        }
                        if (!IsDigit(Peek())) { Fail("Exponent requires digits."); }
                        previousDigit = false;
                        continue;
                    }
                    break;
                }
                if (!seenDigit) { Fail("Invalid number."); }
                return token;
            }

            /// <summary>解析数值（整数 / 浮点 / inf / nan）。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Value ParseNumber()
            {
                bool negative = false;
                bool positive = false;
                if (Peek() == '+') { positive = true; Advance(); }
                else if (Peek() == '-') { negative = true; Advance(); }

                if (Peek() == 'i')
                {
                    if (Peek(1) != 'n' || Peek(2) != 'f') { Fail("Invalid number."); }
                    Advance(3);
                    return Value(negative ? -std::numeric_limits<double>::infinity()
                                          : std::numeric_limits<double>::infinity());
                }
                if (Peek() == 'n')
                {
                    if (Peek(1) != 'a' || Peek(2) != 'n') { Fail("Invalid number."); }
                    Advance(3);
                    return Value(negative ? -std::numeric_limits<double>::quiet_NaN()
                                          : std::numeric_limits<double>::quiet_NaN());
                }

                // 非十进制前缀（TOML 规定小写，且不允许符号以外的修饰）
                if (Peek() == '0' && (Peek(1) == 'x' || Peek(1) == 'o' || Peek(1) == 'b'))
                {
                    const char prefix = Peek(1);
                    Advance(2);
                    const unsigned radix = prefix == 'x' ? 16u : (prefix == 'o' ? 8u : 2u);
                    UInt64 magnitude = 0;
                    bool any = false;
                    bool previousDigit = false;
                    for (;;)
                    {
                        const char c = Peek();
                        unsigned digit = 0;
                        bool valid = false;
                        if (c >= '0' && c <= '9') { digit = static_cast<unsigned>(c - '0'); valid = digit < radix; }
                        else if (c >= 'a' && c <= 'f') { digit = static_cast<unsigned>(c - 'a' + 10); valid = digit < radix; }
                        else if (c >= 'A' && c <= 'F') { digit = static_cast<unsigned>(c - 'A' + 10); valid = digit < radix; }
                        if (valid)
                        {
                            if (magnitude > (0xFFFFFFFFFFFFFFFFull - digit) / radix)
                            {
                                Fail("Integer literal overflows 64 bits.");
                            }
                            magnitude = magnitude * radix + digit;
                            any = true;
                            previousDigit = true;
                            Advance();
                            continue;
                        }
                        if (c == '_')
                        {
                            if (!previousDigit || Peek(1) == '\0') { Fail("Underscores must separate digits."); }
                            Advance();
                            previousDigit = false;
                            continue;
                        }
                        break;
                    }
                    if (!any) { Fail("Invalid integer literal."); }
                    if (positive || negative)
                    {
                        // TOML 不允许对十六进制等带符号
                        Fail("Signs are not allowed on non-decimal integers.");
                    }
                    if (magnitude > 0x7FFFFFFFFFFFFFFFull)
                    {
                        Fail("Integer literal overflows Int64.");
                    }
                    return Value(static_cast<Int64>(magnitude));
                }

                bool isFloat = false;
                const String token = ReadNumericToken(isFloat);
                if (!isFloat && token.Length() > 1 && token[0] == '0')
                {
                    Fail("Leading zeros are not allowed.");
                }
                if (isFloat)
                {
                    char* end = nullptr;
                    const double parsed = std::strtod(token.CStr(), &end);
                    if (end == nullptr || *end != '\0') { Fail("Invalid floating-point literal."); }
                    return Value(negative ? -parsed : parsed);
                }
                if (token.Length() > 19) { Fail("Integer literal overflows 64 bits."); }
                UInt64 magnitude = 0;
                for (SizeType i = 0; i < token.Length(); ++i)
                {
                    const unsigned digit = static_cast<unsigned>(token[i] - '0');
                    if (magnitude > (0xFFFFFFFFFFFFFFFFull - digit) / 10u)
                    {
                        Fail("Integer literal overflows 64 bits.");
                    }
                    magnitude = magnitude * 10u + digit;
                }
                if (negative)
                {
                    if (magnitude > 0x8000000000000000ull) { Fail("Integer literal overflows Int64."); }
                    return Value(static_cast<Int64>(0ull - magnitude));
                }
                if (magnitude > 0x7FFFFFFFFFFFFFFFull) { Fail("Integer literal overflows Int64."); }
                return Value(static_cast<Int64>(magnitude));
            }

            /// <summary>解析时间部分（HH:MM:SS[.frac]）。</summary>
            /// <param name="value">输出。</param>
            void ParseTimePart(DateTime& value)
            {
                value.Hour = ParseFixedInt(2);
                Expect(':');
                value.Minute = ParseFixedInt(2);
                Expect(':');
                value.Second = ParseFixedInt(2);
                if (Peek() != '.') { return; }
                Advance();
                if (!IsDigit(Peek())) { Fail("Fractional seconds require digits."); }
                UInt32 scale = 100000000u;
                while (IsDigit(Peek()))
                {
                    if (scale != 0)
                    {
                        value.Nanosecond += static_cast<UInt32>(Peek() - '0') * scale;
                        scale /= 10;
                    }
                    Advance();
                }
            }

            /// <summary>解析日期时间（四种形态）。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            DateTime ParseDateTime()
            {
                DateTime value;
                const SizeType start = index;

                if (IsDigit(Peek(0)) && IsDigit(Peek(1)) && IsDigit(Peek(2)) && IsDigit(Peek(3)) && Peek(4) == '-')
                {
                    value.Year = ParseFixedInt(4);
                    Expect('-');
                    value.Month = ParseFixedInt(2);
                    Expect('-');
                    value.Day = ParseFixedInt(2);

                    const bool hasTime = (Peek() == 'T' || Peek() == 't') ||
                                         (Peek() == ' ' && IsDigit(Peek(1)) && IsDigit(Peek(2)) && Peek(3) == ':');
                    if (hasTime)
                    {
                        Advance();
                        ParseTimePart(value);
                        if (Peek() == 'Z' || Peek() == 'z')
                        {
                            Advance();
                            value.Kind = DateTimeKind::OffsetDateTime;
                            value.OffsetMinutes = 0;
                        }
                        else if (Peek() == '+' || Peek() == '-')
                        {
                            const bool negative = (Peek() == '-');
                            Advance();
                            const Int32 hours = ParseFixedInt(2);
                            Expect(':');
                            const Int32 minutes = ParseFixedInt(2);
                            if (hours > 23 || minutes > 59) { Fail("Invalid UTC offset."); }
                            value.OffsetMinutes = (hours * 60 + minutes) * (negative ? -1 : 1);
                            value.Kind = DateTimeKind::OffsetDateTime;
                        }
                        else
                        {
                            value.Kind = DateTimeKind::LocalDateTime;
                        }
                    }
                    else
                    {
                        value.Kind = DateTimeKind::LocalDate;
                    }

                    if (value.Month < 1 || value.Month > 12) { Fail("Month out of range."); }
                    if (value.Day < 1 || value.Day > DaysInMonth(value.Year, value.Month))
                    {
                        Fail("Day out of range.");
                    }
                }
                else
                {
                    ParseTimePart(value);
                    value.Kind = DateTimeKind::LocalTime;
                }

                if (value.Hour > 23 || value.Minute > 59 || value.Second > 60)
                {
                    Fail("Time component out of range.");
                }

                value.Text = String(text + start, index - start);
                return value;
            }

            /// <summary>解析数组。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            std::shared_ptr<Array> ParseArray()
            {
                Advance();
                auto array = std::make_shared<Array>();
                for (;;)
                {
                    SkipTrivia();
                    if (AtEnd()) { Fail("Unterminated array."); }
                    if (Peek() == ']') { Advance(); break; }
                    array->items.PushBack(ParseValue());
                    SkipTrivia();
                    if (Peek() == ',') { Advance(); continue; }
                    if (Peek() == ']') { Advance(); break; }
                    Fail("Expected ',' or ']' in array.");
                }
                return array;
            }

            /// <summary>解析内联表。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            std::shared_ptr<Table> ParseInlineTable()
            {
                Advance();
                auto table = std::make_shared<Table>();
                table->state = Table::State::Inline;
                SkipSpaces();
                if (Peek() == '}')
                {
                    Advance();
                    return table;
                }
                for (;;)
                {
                    SkipSpaces();
                    Collections::List<String> path;
                    ParseDottedKey(path);
                    SkipSpaces();
                    if (Peek() != '=') { Fail("Expected '=' in inline table."); }
                    Advance();
                    SkipSpaces();
                    InsertValue(*table, path, ParseValue());
                    SkipSpaces();
                    if (Peek() == ',') { Advance(); continue; }
                    if (Peek() == '}') { Advance(); break; }
                    Fail("Expected ',' or '}' in inline table.");
                }
                return table;
            }

            /// <summary>解析任意值。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Value ParseValue()
            {
                const char c = Peek();
                if (c == '"')
                {
                    if (Peek(1) == '"' && Peek(2) == '"') { return Value(ParseMultilineBasicString()); }
                    return Value(ParseBasicString());
                }
                if (c == '\'')
                {
                    if (Peek(1) == '\'' && Peek(2) == '\'') { return Value(ParseMultilineLiteralString()); }
                    return Value(ParseLiteralString());
                }
                if (c == '[') { return Value::FromArray(ParseArray()); }
                if (c == '{') { return Value::FromTable(ParseInlineTable()); }
                if (c == 't' || c == 'f') { return ParseBoolean(); }
                if (c == 'i' || c == 'n') { return ParseNumber(); }

                // 日期/时间必须以 4 位年份 + '-'（日期）或 dd:dd:（时间）开头；
                // 只看"某处有 '-'"会把 1.5e-3 这类浮点误判成日期。
                const bool datePrefix = IsDigit(Peek(0)) && IsDigit(Peek(1)) && IsDigit(Peek(2)) &&
                                        IsDigit(Peek(3)) && Peek(4) == '-';
                const bool timePrefix = IsDigit(Peek(0)) && IsDigit(Peek(1)) && Peek(2) == ':' &&
                                        IsDigit(Peek(3)) && IsDigit(Peek(4)) && Peek(5) == ':';
                if (datePrefix || timePrefix)
                {
                    return Value(ParseDateTime());
                }
                if (c == '+' || c == '-' || IsDigit(c)) { return ParseNumber(); }
                Fail("Expected a value.");
            }

            /// <summary>在一个表内插入键值（path 为点分键）。</summary>
            /// <param name="table">目标表。</param>
            /// <param name="path">键路径。</param>
            /// <param name="value">值。</param>
            void InsertValue(Table& table, const Collections::List<String>& path, Value value)
            {
                Table* current = &table;
                for (SizeType i = 0; i + 1 < path.Count(); ++i)
                {
                    current = EnsureTable(*current, path[i], true);
                }
                const String& lastName = path[path.Count() - 1];
                if (current->FindMutable(StringView(lastName)) != nullptr)
                {
                    Fail("Duplicate key.");
                }
                current->entries.PushBack(Table::Entry{ lastName, std::move(value) });
            }

            /// <summary>确保子表存在（不存在则按需创建）。</summary>
            /// <param name="parent">父表。</param>
            /// <param name="key">键。</param>
            /// <param name="viaDottedKey">是否由点分键创建。</param>
            /// <returns>子表指针。</returns>
            Table* EnsureTable(Table& parent, const String& key, bool viaDottedKey)
            {
                Table::Entry* existing = parent.FindMutable(StringView(key));
                if (existing != nullptr)
                {
                    if (existing->Value.type != Type::Table) { Fail("Key is already used by a non-table value."); }
                    Table* table = std::get<std::shared_ptr<Table>>(existing->Value.data).get();
                    if (table->state == Table::State::Inline) { Fail("Cannot extend an inline table."); }
                    return table;
                }
                auto created = std::make_shared<Table>();
                created->state = viaDottedKey ? Table::State::Dotted : Table::State::Implicit;
                parent.entries.PushBack(Table::Entry{ key, Value::FromTable(created) });
                return created.get();
            }

            /// <summary>处理 [a.b] 表头。</summary>
            /// <param name="root">根表。</param>
            /// <param name="path">表路径。</param>
            /// <returns>该表的指针（后续键值写入这里）。</returns>
            Table* CreateTable(Table& root, const Collections::List<String>& path)
            {
                Table* current = &root;
                for (SizeType i = 0; i + 1 < path.Count(); ++i)
                {
                    current = EnsureTable(*current, path[i], false);
                }
                const String& lastName = path[path.Count() - 1];
                Table::Entry* existing = current->FindMutable(StringView(lastName));
                if (existing != nullptr)
                {
                    if (existing->Value.type != Type::Table)
                    {
                        Fail("Cannot redefine a non-table value as a table.");
                    }
                    Table* table = std::get<std::shared_ptr<Table>>(existing->Value.data).get();
                    if (table->state == Table::State::Inline) { Fail("Cannot extend an inline table."); }
                    if (table->state == Table::State::Explicit) { Fail("Table is already defined."); }
                    if (table->state == Table::State::Dotted)
                    {
                        Fail("Cannot define a table already created by a dotted key.");
                    }
                    table->state = Table::State::Explicit;
                    return table;
                }
                auto created = std::make_shared<Table>();
                created->state = Table::State::Explicit;
                current->entries.PushBack(Table::Entry{ lastName, Value::FromTable(created) });
                return created.get();
            }

            /// <summary>确保路径中间段是表或"表数组的最后一个元素"。</summary>
            /// <param name="parent">父表。</param>
            /// <param name="key">键。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Table* EnsureTableOrArrayTail(Table& parent, const String& key)
            {
                Table::Entry* existing = parent.FindMutable(StringView(key));
                if (existing == nullptr)
                {
                    auto created = std::make_shared<Table>();
                    created->state = Table::State::Implicit;
                    parent.entries.PushBack(Table::Entry{ key, Value::FromTable(created) });
                    return created.get();
                }
                if (existing->Value.type == Type::Table)
                {
                    Table* table = std::get<std::shared_ptr<Table>>(existing->Value.data).get();
                    if (table->state == Table::State::Inline) { Fail("Cannot extend an inline table."); }
                    return table;
                }
                if (existing->Value.type == Type::Array)
                {
                    Array* array = std::get<std::shared_ptr<Array>>(existing->Value.data).get();
                    if (array->items.IsEmpty()) { Fail("Array of tables is empty."); }
                    Value& last = array->items[array->items.Count() - 1];
                    if (last.type != Type::Table) { Fail("Array does not contain tables."); }
                    return std::get<std::shared_ptr<Table>>(last.data).get();
                }
                Fail("Key is already used by a scalar value.");
            }

            /// <summary>处理 [[a.b]] 表头。</summary>
            /// <param name="root">根表。</param>
            /// <param name="path">路径。</param>
            /// <returns>新建元素表的指针。</returns>
            Table* CreateArrayOfTables(Table& root, const Collections::List<String>& path)
            {
                Table* current = &root;
                for (SizeType i = 0; i + 1 < path.Count(); ++i)
                {
                    current = EnsureTableOrArrayTail(*current, path[i]);
                }
                const String& lastName = path[path.Count() - 1];
                Table::Entry* existing = current->FindMutable(StringView(lastName));

                auto created = std::make_shared<Table>();
                created->state = Table::State::Explicit;

                if (existing == nullptr)
                {
                    auto array = std::make_shared<Array>();
                    array->items.PushBack(Value::FromTable(created));
                    current->entries.PushBack(Table::Entry{ lastName, Value::FromArray(array) });
                    return created.get();
                }
                if (existing->Value.type != Type::Array)
                {
                    Fail("Key is already used by a non-array value.");
                }
                Array* array = std::get<std::shared_ptr<Array>>(existing->Value.data).get();
                for (SizeType i = 0; i < array->items.Count(); ++i)
                {
                    if (array->items[i].type != Type::Table) { Fail("Array is not an array of tables."); }
                }
                array->items.PushBack(Value::FromTable(created));
                return created.get();
            }

            /// <summary>解析表头并返回后续键值使用的表。</summary>
            /// <param name="root">根表。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Table* ParseHeader(Table& root)
            {
                Expect('[');
                const bool arrayOfTables = (Peek() == '[');
                if (arrayOfTables) { Advance(); }

                Collections::List<String> path;
                ParseDottedKey(path);
                SkipSpaces();
                Expect(']');
                if (arrayOfTables) { Expect(']'); }
                ExpectLineEnd();

                return arrayOfTables ? CreateArrayOfTables(root, path) : CreateTable(root, path);
            }

            /// <summary>解析整个文档。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Document ParseDocument()
            {
                Document document;
                Table* current = &document.Root;
                for (;;)
                {
                    SkipTrivia();
                    if (AtEnd()) { break; }
                    if (Peek() == '[')
                    {
                        current = ParseHeader(document.Root);
                        continue;
                    }
                    Collections::List<String> path;
                    ParseDottedKey(path);
                    SkipSpaces();
                    Expect('=');
                    SkipSpaces();
                    InsertValue(*current, path, ParseValue());
                    ExpectLineEnd();
                }
                return document;
            }
        };
    }  // namespace Implementation

    /// <summary>解析 TOML 文本。</summary>
    /// <param name="text">UTF-8 源文本。</param>
    /// <returns>成功时为文档，失败时为带行列号的 ParseError。</returns>
    [[nodiscard]] inline Expected<Document, ParseError> Parse(StringView text)
    {
        Implementation::Parser parser(text.Data(), text.Length());
        try
        {
            return Expected<Document, ParseError>(parser.ParseDocument());
        }
        catch (const Implementation::ParseFailure& failure)
        {
            ParseError error;
            error.Line = failure.Line;
            error.Column = failure.Column;
            error.Message = failure.Message;
            return Expected<Document, ParseError>(Unexpected<ParseError>(error));
        }
    }
}  // namespace ASL::Formats::Toml
