#pragma once

// ============================================================================
//  ASL/Data/Common/DbCommon.h
//  数据提供程序契约（对应 System.Data.Common）
//
//  这一层**只定义契约**，不绑定任何具体数据库：
//
//      DbConnection   连接（Open / Close / State / CreateCommand）
//      DbCommand      命令（CommandText / Parameters / ExecuteXxx）
//      DbDataReader   只进只读的结果集游标
//      DbParameter    参数（名字 / DbType / 值 / 方向）
//      DbTransaction  事务边界
//      DbException    提供程序异常的基类
//
//  实现方只需继承这些基类；上层代码面向契约编程，换驱动不改调用方。
//  内置的 DataTableReader（见 Data/DataTable.h）就是 DbDataReader 的一个实现，
//  把内存表当作只读结果集来读。
// ============================================================================

#include "../DataValue.h"

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Collections/List.h"

#include <utility>

namespace ASL::Data::Common
{
    // ========================================================================
    //  DbType —— 参数 / 列的逻辑类型
    // ========================================================================
    /// <summary>
    /// 参数与结果列的“逻辑类型”，取值与 <c>System.Data.DbType</c> 完全一致（含数值）。
    /// </summary>
    /// <remarks>
    /// 本层只把它当作标注，不做任何转换或校验；具体映射成哪种物理列类型由提供程序决定。
    /// 值 24 与 .NET 一样留空（历史遗留），判断有效性时不要假设枚举值连续。
    /// </remarks>
    enum class DbType : Int32
    {
        /// <summary>枚举值 <c>AnsiString</c>。</summary>
        AnsiString = 0,
        /// <summary>枚举值 <c>Binary</c>。</summary>
        Binary = 1,
        /// <summary>枚举值 <c>Byte</c>。</summary>
        Byte = 2,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean = 3,
        /// <summary>枚举值 <c>Currency</c>。</summary>
        Currency = 4,
        /// <summary>枚举值 <c>Date</c>。</summary>
        Date = 5,
        /// <summary>枚举值 <c>DateTime</c>。</summary>
        DateTime = 6,
        /// <summary>枚举值 <c>Decimal</c>。</summary>
        Decimal = 7,
        /// <summary>枚举值 <c>Double</c>。</summary>
        Double = 8,
        /// <summary>枚举值 <c>Guid</c>。</summary>
        Guid = 9,
        /// <summary>枚举值 <c>Int16</c>。</summary>
        Int16 = 10,
        /// <summary>枚举值 <c>Int32</c>。</summary>
        Int32 = 11,
        /// <summary>枚举值 <c>Int64</c>。</summary>
        Int64 = 12,
        /// <summary>枚举值 <c>Object</c>。</summary>
        Object = 13,
        /// <summary>枚举值 <c>SByte</c>。</summary>
        SByte = 14,
        /// <summary>枚举值 <c>Single</c>。</summary>
        Single = 15,
        /// <summary>枚举值 <c>String</c>。</summary>
        String = 16,
        /// <summary>枚举值 <c>Time</c>。</summary>
        Time = 17,
        /// <summary>枚举值 <c>UInt16</c>。</summary>
        UInt16 = 18,
        /// <summary>枚举值 <c>UInt32</c>。</summary>
        UInt32 = 19,
        /// <summary>枚举值 <c>UInt64</c>。</summary>
        UInt64 = 20,
        /// <summary>枚举值 <c>VarNumeric</c>。</summary>
        VarNumeric = 21,
        /// <summary>枚举值 <c>AnsiStringFixedLength</c>。</summary>
        AnsiStringFixedLength = 22,
        /// <summary>枚举值 <c>StringFixedLength</c>。</summary>
        StringFixedLength = 23,
        /// <summary>枚举值 <c>Xml</c>。</summary>
        Xml = 25,
        /// <summary>枚举值 <c>DateTime2</c>。</summary>
        DateTime2 = 26,
        /// <summary>枚举值 <c>DateTimeOffset</c>。</summary>
        DateTimeOffset = 27
    };

    /// <summary>参数的数据流向，取值与 <c>System.Data.ParameterDirection</c> 相同。</summary>
    /// <remarks>
    /// 除 <c>Input</c> 外的取值都要求提供程序支持（通常只有存储过程场景）；
    /// 使用 <c>Output</c> / <c>InputOutput</c> 时需由提供程序在执行后回填 <c>DbParameter::Value</c>。
    /// </remarks>
    enum class ParameterDirection : Int32
    {
        /// <summary>枚举值 <c>Input</c>。</summary>
        Input = 1,
        /// <summary>枚举值 <c>Output</c>。</summary>
        Output = 2,
        /// <summary>枚举值 <c>InputOutput</c>。</summary>
        InputOutput = 3,
        /// <summary>枚举值 <c>ReturnValue</c>。</summary>
        ReturnValue = 6
    };

    /// <summary>
    /// 连接的生命周期状态。取值是位标志（1/2/4/8/16），可与 <c>HasFlag</c> 组合判断。
    /// </summary>
    /// <remarks>
    /// <c>Closed</c> 为 0，因此对 <c>Closed</c> 调用 <c>HasFlag</c> 永远返回 false——
    /// 判断“是否已关闭”请直接比较 <c>State() == ConnectionState::Closed</c>。
    /// 基类只会在 <c>Open</c> 与 <c>Closed</c> 之间切换，其余值需提供程序自行上报。
    /// </remarks>
    enum class ConnectionState : Int32
    {
        /// <summary>枚举值 <c>Closed</c>。</summary>
        Closed = 0,
        /// <summary>枚举值 <c>Open</c>。</summary>
        Open = 1,
        /// <summary>枚举值 <c>Connecting</c>。</summary>
        Connecting = 2,
        /// <summary>枚举值 <c>Executing</c>。</summary>
        Executing = 4,
        /// <summary>枚举值 <c>Fetching</c>。</summary>
        Fetching = 8,
        /// <summary>枚举值 <c>Broken</c>。</summary>
        Broken = 16
    };

    /// <summary>判断位标志 <paramref name="flag"/> 是否在 <paramref name="value"/> 中置位（按位与不为 0）。</summary>
    /// <param name="value">要检查的状态组合，可同时含多个位（如 Open 与 Broken）。</param>
    /// <param name="flag">要测试的单个标志；传 <c>ConnectionState::Closed</c> 时恒为 false，因为它的值是 0。</param>
    /// <returns>至少有一个公共位被置位时为 true；<paramref name="flag"/> 为 0 时恒为 false。</returns>
    [[nodiscard]] inline bool HasFlag(ConnectionState value, ConnectionState flag) noexcept
    {
        return (static_cast<Int32>(value) & static_cast<Int32>(flag)) != 0;
    }

    // ========================================================================
    //  DbException —— 提供程序异常基类
    // ========================================================================
    /// <summary>类型 <c>DbException</c>：职责与用法见下列公开成员。</summary>
    class DbException : public DataException
    {
    public:
        /// <summary>用默认消息 <c>"Database error"</c> 构造异常。</summary>
        /// <remarks>基类 <c>DataException</c> 保证 <c>Message()</c> 至少有一段可读文本，便于兜底显示。</remarks>
        DbException() noexcept : DataException(String("Database error")) {}
        /// <summary>用自定义消息构造异常，消息会原样保存。</summary>
        /// <param name="text">错误描述，通常是驱动返回的原始错误文本；传空串合法，但不建议（会丢失诊断信息）。</param>
        explicit DbException(String text) noexcept : DataException(std::move(text)) {}
    };

    // ========================================================================
    //  DbParameter
    // ========================================================================
    /// <summary>类型 <c>DbParameter</c>：职责与用法见下列公开成员。</summary>
    class DbParameter
    {
    public:
        /// <summary>构造一个“无名、类型为 <c>DbType::String</c>、值为 Null”的输入参数。</summary>
        /// <remarks>
        /// 主要用于工厂 <c>DbProviderFactory::CreateParameter</c> 的默认实现，之后再用 setter 补全字段。
        /// 参数对象只是描述信息，真正绑定发生在命令执行时，因此可自由拷贝构造。
        /// </remarks>
        DbParameter() = default;

        /// <summary>按名字与逻辑类型构造参数，值保持为 Null（即数据库 NULL，而非空串）。</summary>
        /// <param name="parameterName">
        /// 参数名，通常带提供程序前缀（如 <c>"@id"</c> 或 <c>":id"</c>）；是否允许省略前缀由提供程序决定。
        /// </param>
        /// <param name="type">提供程序侧的类型，默认 <c>DbType::String</c>。</param>
        explicit DbParameter(const String& parameterName, DbType type = DbType::String)
            : name(parameterName)
            , dbType(type)
        {}

        /// <summary>按名字、类型与初值构造参数，最常用的形式。</summary>
        /// <param name="parameterName">参数名；允许空串（顺序绑定的匿名占位由提供程序自行编号）。</param>
        /// <param name="type">提供程序侧的类型，决定 <paramref name="parameterValue"/> 如何转换。</param>
        /// <param name="parameterValue">参数值；传默认构造的 <c>DataValue</c> 表示 NULL。</param>
        DbParameter(const String& parameterName, DbType type, const DataValue& parameterValue)
            : name(parameterName)
            , dbType(type)
            , value(parameterValue)
        {}

        /// <summary>读取参数名，原样返回构造时给出的字符串，不做前缀解析。</summary>
        /// <returns>参数名的常量引用（生命周期同本对象）；未设置时为空串。</returns>
        [[nodiscard]] const String& ParameterName() const noexcept { return name; }
        /// <summary>设置参数名。</summary>
        /// <param name="value_">新的参数名；不做格式校验，空串合法，是否被接受取决于提供程序。</param>
        void SetParameterName(const String& value_) { name = value_; }

        /// <summary>读取参数声明的逻辑类型。</summary>
        /// <returns>当前 <c>DbType</c>；默认 <c>DbType::String</c>。</returns>
        [[nodiscard]] DbType Type() const noexcept { return dbType; }
        /// <summary>修改逻辑类型。</summary>
        /// <param name="value_">新的 <c>DbType</c>；只影响后续执行时的绑定与转换，不会回溯修改已执行的语句。</param>
        void SetType(DbType value_) noexcept { dbType = value_; }

        /// <summary>读取参数值。</summary>
        /// <returns>值的常量引用；未赋值时为 Null（对应 DBNull），注意与“空字符串”不同。</returns>
        [[nodiscard]] const DataValue& Value() const noexcept { return value; }
        /// <summary>设置参数值，接受 <c>DataValue</c> 支持的任何类型（整数/浮点/文本/布尔/日期）。</summary>
        /// <param name="value_">新的值；表示 NULL 请显式传 <c>DataValue()</c>，不要传空 <c>String</c>。</param>
        void SetValue(const DataValue& value_) { value = value_; }

        /// <summary>读取参数的数据流向。</summary>
        /// <returns>当前方向，默认 <c>ParameterDirection::Input</c>。</returns>
        [[nodiscard]] ParameterDirection Direction() const noexcept { return direction; }
        /// <summary>设置数据流向。</summary>
        /// <param name="value_">新的方向；<c>Output</c> / <c>InputOutput</c> / <c>ReturnValue</c> 需提供程序支持，否则执行时报不支持。</param>
        void SetDirection(ParameterDirection value_) noexcept { direction = value_; }

        /// <summary>读取“是否允许 NULL”的元数据标记。</summary>
        /// <returns>默认 false。该标记只作提示，不阻止把 <c>Value</c> 设成 Null。</returns>
        [[nodiscard]] bool IsNullable() const noexcept { return nullable; }
        /// <summary>设置“是否允许 NULL”的元数据标记。</summary>
        /// <param name="value_">true 表示声明该列/参数可为空；是否被驱动采纳由提供程序决定。</param>
        void SetIsNullable(bool value_) noexcept { nullable = value_; }

        /// <summary>读取参数（或对应列）的最大长度。</summary>
        /// <returns>以元素个数计的长度；0 表示未指定，交由提供程序推断（定长类型表示固定宽度）。</returns>
        [[nodiscard]] SizeType Size_() const noexcept { return size; }
        /// <summary>设置最大长度。</summary>
        /// <param name="value_">元素个数，0 表示未指定；对变长文本/二进制用于声明缓冲区上限。</param>
        void SetSize(SizeType value_) noexcept { size = value_; }

        /// <summary>读取十进制数的有效位数（precision）。</summary>
        /// <returns>0 表示未指定；非 0 时通常与 <c>Scale</c> 一起描述定点数。</returns>
        [[nodiscard]] Byte Precision() const noexcept { return precision; }
        /// <summary>设置十进制数的有效位数。</summary>
        /// <param name="value_">0 到 255，0 表示未指定；超出底层类型的位数由提供程序决定如何处理。</param>
        void SetPrecision(Byte value_) noexcept { precision = value_; }

        /// <summary>读取小数位数（scale）。</summary>
        /// <returns>0 表示未指定或确实没有小数位，二者无法区分。</returns>
        [[nodiscard]] Byte Scale() const noexcept { return scale; }
        /// <summary>设置小数位数。</summary>
        /// <param name="value_">0 到 255；应不大于 <c>Precision</c>，此约束由提供程序校验。</param>
        void SetScale(Byte value_) noexcept { scale = value_; }

        /// <summary>读取结果列映射的源列名。</summary>
        /// <returns>源列名；未设置时为空串。按值返回，可安全脱离本对象使用。</returns>
        [[nodiscard]] String SourceColumn() const { return sourceColumn; }
        /// <summary>设置结果列映射的源列名。</summary>
        /// <param name="value_">DataAdapter 填充参数时读取的列名；本库的提供程序可忽略该字段。</param>
        void SetSourceColumn(const String& value_) { sourceColumn = value_; }

    private:
        /// <summary>参数名，含提供程序前缀时原样保留。</summary>
        String name;
        /// <summary>提供程序侧的逻辑类型，默认 <c>DbType::String</c>。</summary>
        DbType dbType = DbType::String;
        /// <summary>参数值；默认 Null，代表数据库 NULL。</summary>
        DataValue value;
        /// <summary>数据流向，默认 <c>Input</c>。</summary>
        ParameterDirection direction = ParameterDirection::Input;
        /// <summary>是否允许 NULL 的元数据标记，默认 false（仅提示用途）。</summary>
        bool nullable = false;
        /// <summary>最大长度（元素个数），0 表示未指定。</summary>
        SizeType size = 0;
        /// <summary>十进制有效位数，0 表示未指定。</summary>
        Byte precision = 0;
        /// <summary>小数位数，0 表示未指定。</summary>
        Byte scale = 0;
        /// <summary>结果列映射的源列名，未设置时为空串。</summary>
        String sourceColumn;
    };

    // ========================================================================
    //  DbDataReader —— 只进只读游标
    // ========================================================================
    /// <summary>类型 <c>DbDataReader</c>：职责与用法见下列公开成员。</summary>
    class DbDataReader
    {
    public:
        /// <summary>构造游标基类，不持有任何数据；初始状态为“未关闭、无当前行”。</summary>
        DbDataReader() = default;
        /// <summary>虚析构，派生类在此释放底层游标与语句句柄。</summary>
        /// <remarks>析构不保证隐式调用 <c>Close</c>；需要确定性释放时显式关闭。</remarks>
        virtual ~DbDataReader() = default;

        /// <summary>构造 <c>DbDataReader</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DbDataReader&amp;</c>。</param>
        DbDataReader(const DbDataReader&) = delete;
        /// <summary>禁用拷贝赋值：游标是一次性的前进式状态，复制没有合理语义。</summary>
        DbDataReader& operator=(const DbDataReader&) = delete;

        // ---- 由实现方提供 --------------------------------------------------
        /// <summary>前进到结果集的下一行。</summary>
        /// <returns>成功定位到一行返回 true；已到末尾（或已关闭）返回 false。</returns>
        /// <remarks>
        /// 游标只进不退，且首次调用 <c>Read</c> 之前没有“当前行”，必须先调用一次才能取值。
        /// 返回 false 之后再次调用应继续返回 false，实现不要回绕。
        /// </remarks>
        virtual bool Read() = 0;
        /// <summary>当前结果集的列数。</summary>
        /// <returns>列数，从 0 开始编号；无结果集时为 0。该值在同一结果集内不变。</returns>
        [[nodiscard]] virtual SizeType FieldCount() const = 0;
        /// <summary>取第 <paramref name="ordinal"/> 列的列名。</summary>
        /// <param name="ordinal">列序数，从 0 开始，应小于 <c>FieldCount()</c>；越界行为由实现决定（基类不校验）。</param>
        /// <returns>列名（如 <c>"id"</c> 或 <c>"COUNT(*)"</c>）；实现无名字时通常返回空串。</returns>
        [[nodiscard]] virtual String GetName(SizeType ordinal) const = 0;
        /// <summary>取当前行第 <paramref name="ordinal"/> 列的值，类型由 <c>DataValue</c> 承载。</summary>
        /// <param name="ordinal">列序数，从 0 开始；必须在当前行有效。</param>
        /// <returns>列值；数据库 NULL 表现为 <c>DataValue</c> 的 Null（<c>IsNull()</c> 为 true）。</returns>
        [[nodiscard]] virtual DataValue GetValue(SizeType ordinal) const = 0;
        /// <summary>判断第 <paramref name="ordinal"/> 列是否为 NULL。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>该列为 NULL 时 true。</returns>
        /// <remarks>默认实现走 <c>GetValue</c> 再判 Null；驱动若有更廉价的空值标志位应覆写以避免物化整列值。</remarks>
        [[nodiscard]] virtual bool IsDBNull(SizeType ordinal) const
        {
            return GetValue(ordinal).IsNull();
        }
        /// <summary>关闭游标并置位 <c>closed</c> 标志。</summary>
        /// <remarks>基类只改标志，派生类应覆写以释放语句与结果集；允许重复调用（幂等）。</remarks>
        virtual void Close() noexcept { closed = true; }

        // ---- 通用实现 ------------------------------------------------------
        /// <summary>前进到下一个结果集（一条命令返回多段结果时使用）。</summary>
        /// <returns>还有下一个结果集时返回 true；默认实现恒为 false，表示“只有一个结果集”。</returns>
        /// <remarks>切换后当前行失效，需重新 <c>Read</c>；与 .NET 不同，这里不隐式关闭上一段结果。</remarks>
        [[nodiscard]] virtual bool NextResult() { return false; }

        /// <summary>按列名查列序数。</summary>
        /// <param name="columnName">列名，按序数逐字比较（区分大小写，不做前缀/引号归一化）。</param>
        /// <returns>第一个匹配列的序数，可直接喂给 <c>GetValue</c> 等取值函数。</returns>
        /// <remarks>线性扫描，复杂度 O(FieldCount)；列不存在时抛 <c>IndexOutOfRangeException</c>。循环里请缓存结果。</remarks>
        [[nodiscard]] virtual SizeType GetOrdinal(const String& columnName) const
        {
            for (SizeType i = 0; i < FieldCount(); ++i)
            {
                if (GetName(i).CompareTo(columnName) == 0)
                {
                    return i;
                }
            }
            Runtime::ThrowHelper::Throw<Runtime::IndexOutOfRangeException>(
                String("Column not found: ") + columnName);
        }

        /// <summary>结果集是否至少有一行可读。</summary>
        /// <returns>实现未知时返回 false（默认）；true 表示随后的 <c>Read</c> 至少能成功一次。</returns>
        /// <remarks>
        /// 这是可选的优化提示，false 不代表结果集为空。需要确定有没有数据时，直接调用 <c>Read</c>。
        /// </remarks>
        [[nodiscard]] virtual bool HasRows() const { return false; }
        /// <summary>结果集的嵌套深度。</summary>
        /// <returns>默认 0，表示扁平结果集；嵌套（如多游标）时由实现递增。</returns>
        [[nodiscard]] virtual SizeType Depth() const noexcept { return 0; }
        /// <summary>受本命令影响的总行数。</summary>
        /// <returns>默认 0。对 SELECT 通常无意义；批量 DML 时由实现累加。</returns>
        [[nodiscard]] virtual SizeType RecordsAffected() const noexcept { return 0; }
        /// <summary>游标是否已关闭。</summary>
        /// <returns><c>Close</c> 被调用过则为 true；仅反映标志位，不探测底层连接状态。</returns>
        [[nodiscard]] bool IsClosed() const noexcept { return closed; }

        /// <summary>按布尔读取列值。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>转换后的布尔值：NULL 视为 false，数值非 0 为 true，文本按 <c>Convert::ToBoolean</c> 解析。</returns>
        /// <remarks>文本无法解析成布尔时抛 <c>FormatException</c>；需要严格区分 NULL 请先调 <c>IsDBNull</c>。</remarks>
        [[nodiscard]] bool GetBoolean(SizeType ordinal) const { return GetValue(ordinal).AsBoolean(); }
        /// <summary>按 8 位无符号整数读取列值。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>取 <c>AsInt64</c> 后窄化为 <c>Byte</c>。</returns>
        /// <remarks>不做范围检查：超出 0~255 会被静默截断（按模 256 回绕）。需要校验时自行读 <c>Int64</c> 判断。</remarks>
        [[nodiscard]] Byte GetByte(SizeType ordinal) const { return static_cast<Byte>(GetValue(ordinal).AsInt64()); }
        /// <summary>按 16 位有符号整数读取列值。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>取 <c>AsInt64</c> 后窄化为 <c>Int16</c>。</returns>
        /// <remarks>同样不做范围检查，越界值会被静默截断而非抛异常。</remarks>
        [[nodiscard]] Int16 GetInt16(SizeType ordinal) const { return static_cast<Int16>(GetValue(ordinal).AsInt64()); }
        /// <summary>按 32 位有符号整数读取列值。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>转换后的 <c>Int32</c>。</returns>
        /// <remarks>走 <c>AsInt32</c>，会做范围检查：超出 <c>Int32</c> 范围抛 <c>OverflowException</c>，文本无法解析抛 <c>FormatException</c>。</remarks>
        [[nodiscard]] Int32 GetInt32(SizeType ordinal) const { return GetValue(ordinal).AsInt32(); }
        /// <summary>按 64 位有符号整数读取列值。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>转换后的 <c>Int64</c>；NULL 为 0，浮点按截断取整，日期时间取 Ticks。</returns>
        /// <remarks>文本既不是整数也不是浮点时抛 <c>FormatException</c>；浮点越界属未定义行为，请先自行校验。</remarks>
        [[nodiscard]] Int64 GetInt64(SizeType ordinal) const { return GetValue(ordinal).AsInt64(); }
        /// <summary>按单精度浮点读取列值。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>取 <c>AsDouble</c> 后窄化为 <c>float</c>。</returns>
        /// <remarks>窄化可能丢精度，超出 <c>float</c> 范围会得到无穷大而不是异常。</remarks>
        [[nodiscard]] float GetFloat(SizeType ordinal) const { return static_cast<float>(GetValue(ordinal).AsDouble()); }
        /// <summary>按双精度浮点读取列值。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>转换后的 <c>double</c>；NULL 为 0.0，整数直接转换，日期时间取 Ticks。</returns>
        /// <remarks>文本无法解析为数字时抛 <c>FormatException</c>。</remarks>
        [[nodiscard]] double GetDouble(SizeType ordinal) const { return GetValue(ordinal).AsDouble(); }
        /// <summary>按字符串读取列值。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>转换后的文本；NULL 返回空串，布尔返回 <c>"True"</c>/<c>"False"</c>，数值走通用格式化。</returns>
        /// <remarks>NULL 与空串无法区分，需要区分时用 <c>IsDBNull</c> 先判断。</remarks>
        [[nodiscard]] String GetString(SizeType ordinal) const { return GetValue(ordinal).AsString(); }
        /// <summary>按日期时间读取列值。</summary>
        /// <param name="ordinal">列序数，从 0 开始。</param>
        /// <returns>转换后的 <c>DateTime</c>；NULL 返回默认值（0 ticks），数值按 Ticks 解释。</returns>
        /// <remarks>文本无法按日期解析时抛 <c>FormatException</c>；NULL 的默认值不是“现在”，不要依赖它。</remarks>
        [[nodiscard]] DateTime GetDateTime(SizeType ordinal) const { return GetValue(ordinal).AsDateTime(); }

    protected:
        /// <summary>是否已关闭；由 <c>Close</c> 置位，供 <c>IsClosed</c> 汇报。</summary>
        bool closed = false;
    };

    // ========================================================================
    //  DbTransaction
    // ========================================================================
    /// <summary>类型 <c>DbTransaction</c>：职责与用法见下列公开成员。</summary>
    class DbTransaction
    {
    public:
        /// <summary>构造事务基类，初始为“未完成”状态。</summary>
        DbTransaction() = default;
        /// <summary>虚析构。析构不会自动回滚，未提交的事务由连接关闭/驱动自行处理。</summary>
        virtual ~DbTransaction() = default;

        /// <summary>构造 <c>DbTransaction</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DbTransaction&amp;</c>。</param>
        DbTransaction(const DbTransaction&) = delete;
        /// <summary>禁用拷贝赋值：事务是独占的会话状态，不能有两个副本各自提交。</summary>
        DbTransaction& operator=(const DbTransaction&) = delete;

        /// <summary>提交事务，使本次事务内的修改持久化。</summary>
        /// <remarks>
        /// 实现应在成功后把 <c>completed</c> 置 true，并让 <c>IsCompleted</c> 随之变为 true；
        /// 重复提交或提交已完成的事务通常抛 <c>DbException</c>（由实现约定）。
        /// </remarks>
        virtual void Commit() = 0;
        /// <summary>回滚事务，撤销本次事务内的所有修改。</summary>
        /// <remarks>实现同样应置 <c>completed</c>；连接已断时可能抛 <c>DbException</c>。</remarks>
        virtual void Rollback() = 0;

        /// <summary>事务是否已提交或已回滚。</summary>
        /// <returns>已结束为 true；基类读 <c>completed</c> 标志，初始 false。</returns>
        [[nodiscard]] virtual bool IsCompleted() const noexcept { return completed; }

    protected:
        /// <summary>事务是否已结束（提交或回滚）；由派生类在 <c>Commit</c>/<c>Rollback</c> 中置位。</summary>
        bool completed = false;
    };

    // ========================================================================
    //  DbCommand
    // ========================================================================
    /// <summary>类型 <c>DbCommand</c>：职责与用法见下列公开成员。</summary>
    class DbCommand
    {
    public:
        /// <summary>构造命令基类：文本为空、无参数、超时 30 秒、未预处理。</summary>
        DbCommand() = default;
        /// <summary>虚析构。注意基类不拥有参数与游标，派生类不要在这里 delete 调用方持有的对象。</summary>
        virtual ~DbCommand() = default;

        /// <summary>构造 <c>DbCommand</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DbCommand&amp;</c>。</param>
        DbCommand(const DbCommand&) = delete;
        /// <summary>禁用拷贝赋值：命令绑定着提供程序侧的状态，复制语义不明确。</summary>
        DbCommand& operator=(const DbCommand&) = delete;

        // ---- 由实现方提供 --------------------------------------------------
        /// <summary>读取命令文本（SQL 语句、批处理或存储过程名）。</summary>
        /// <returns>设置时的原始字符串，不做规范化；初始为空串。</returns>
        [[nodiscard]] virtual String CommandText() const = 0;
        /// <summary>设置命令文本。</summary>
        /// <param name="text">
        /// SQL 文本或存储过程名，按提供程序的方言书写；空串表示“未设置”，执行时应报错。
        /// 占位符风格（<c>@name</c> / <c>:name</c> / <c>?</c>）由提供程序决定。
        /// </param>
        /// <remarks>本层不清空已有参数，也不重置预处理标志；文本变化后旧的 <c>Prepare</c> 结果可能失效，需重新<b>Prepare</b>。</remarks>
        virtual void SetCommandText(const String& text) = 0;

        /// <summary>返回受影响行数</summary>
        /// <returns>
        /// DML 的受影响行数；语句不产生行计数（如 DDL、部分驱动的 SELECT）时通常为 0，
        /// 驱动无法统计时可能返回 -1，具体以提供程序文档为准。
        /// </returns>
        /// <remarks>会真正改写数据库；未显式开启事务时每条语句自成隐式事务。</remarks>
        virtual Int64 ExecuteNonQuery() = 0;

        /// <summary>返回结果集第一行第一列</summary>
        /// <returns>首行首列的 <c>DataValue</c>；无结果集或结果集为空时返回 Null（<c>IsNull()</c> 为 true），而非 0。</returns>
        /// <remarks>与 .NET 一致：只取第一列，其余列与行被丢弃；未读的行不会自动消费，需由实现负责收尾。</remarks>
        virtual DataValue ExecuteScalar() = 0;

        /// <summary>返回游标；**调用方负责 delete**</summary>
        /// <returns>新分配的 <c>DbDataReader</c>，位置在首行之前，必须先调用 <c>Read</c> 才能取值。</returns>
        /// <remarks>
        /// 调用方必须 <c>delete</c> 返回值，否则泄漏（本层不使用智能指针）。
        /// 游标存活期间连接通常处于“已占用”状态，不能再执行其它命令。
        /// </remarks>
        [[nodiscard]] virtual DbDataReader* ExecuteReader() = 0;

        // ---- 通用 ----------------------------------------------------------
        /// <summary>参数集合的可变视图，用于直接增删改参数。</summary>
        /// <returns>命令内部参数列表的引用；初始为空。生命周期同命令对象。</returns>
        /// <remarks>
        /// 直接操作列表会绕过 <c>AddParameter</c> 的封装，需自行保证容器重新分配后不再持有旧引用。
        /// 执行时按集合顺序绑定（具名占位符由提供程序按名字匹配）。
        /// </remarks>
        [[nodiscard]] Collections::List<DbParameter>& Parameters() noexcept { return parameters; }
        /// <summary>参数集合的只读视图。</summary>
        /// <returns>命令内部参数列表的常量引用，适合遍历与统计，不触发拷贝。</returns>
        [[nodiscard]] const Collections::List<DbParameter>& Parameters() const noexcept
        {
            return parameters;
        }

        /// <summary>追加一个参数并返回它的引用，便于链式设置方向、长度等属性。</summary>
        /// <param name="parameterName">参数名，需与命令文本里的占位符对应（含前缀，如 <c>"@id"</c>）；空串仅在顺序绑定方言下可用。</param>
        /// <param name="type">提供程序侧类型，决定值如何转换；与库中列类型不符时可能被驱动拒绝。</param>
        /// <param name="value">参数值；<c>DataValue()</c> 表示 NULL。</param>
        /// <returns>刚追加参数的引用。</returns>
        /// <remarks>
        /// 危险点：返回的是列表元素引用，后续再 <c>AddParameter</c>（或直接改 <c>Parameters()</c>）触发扩容后该引用悬空。
        /// 需要跨多次追加保存参数时，请改用下标或先 <c>Reserve</c>。
        /// </remarks>
        DbParameter& AddParameter(const String& parameterName, DbType type, const DataValue& value)
        {
            parameters.PushBack(DbParameter(parameterName, type, value));
            return parameters[parameters.Count() - 1];
        }

        /// <summary>清空全部参数，不影响命令文本与预处理标志。</summary>
        void ClearParameters() { parameters.Clear(); }

        /// <summary>读取命令执行超时（秒）。</summary>
        /// <returns>超时秒数，默认 30；0 的含义由提供程序约定（多数驱动视为“不限”）。</returns>
        [[nodiscard]] Int32 CommandTimeout() const noexcept { return commandTimeout; }
        /// <summary>设置命令执行超时。</summary>
        /// <param name="seconds">超时秒数，默认 30；负数是否合法由提供程序决定，通常执行时抛参数异常。</param>
        void SetCommandTimeout(Int32 seconds) noexcept { commandTimeout = seconds; }

        /// <summary>命令是否已标记为“已预处理”。</summary>
        /// <returns>调用过 <c>Prepare</c> 且未被重置时为 true。</returns>
        [[nodiscard]] bool IsPrepared() const noexcept { return prepared; }
        /// <summary>请求预处理（生成执行计划、绑定参数类型）。</summary>
        /// <remarks>
        /// 基类只把 <c>prepared</c> 置 true，不做任何真实编译；需要真正预编译的提供程序应覆写，
        /// 并在命令文本变化时自行失效该标志。重复调用应幂等。
        /// </remarks>
        virtual void Prepare() { prepared = true; }
        /// <summary>尽力取消正在执行的命令。</summary>
        /// <remarks>
        /// 默认空实现（不支持取消）；覆写时须线程安全，且只能“尽力”——取消后连接状态可能仍不可用，
        /// 与 .NET 一样不保证目标语句立即停止。
        /// </remarks>
        virtual void Cancel() {}

    protected:
        /// <summary>命令的参数列表，执行时按此顺序/名字绑定。</summary>
        Collections::List<DbParameter> parameters;
        /// <summary>命令超时秒数，默认 30；0 通常表示不限。</summary>
        Int32 commandTimeout = 30;
        /// <summary>是否已预处理；基类仅由 <c>Prepare</c> 置位。</summary>
        bool prepared = false;
    };

    // ========================================================================
    //  DbConnection
    // ========================================================================
    /// <summary>类型 <c>DbConnection</c>：职责与用法见下列公开成员。</summary>
    class DbConnection
    {
    public:
        /// <summary>构造连接基类：未打开、超时 15 秒、连接串为空。</summary>
        DbConnection() = default;
        /// <summary>虚析构。基类不会自动 <c>Close</c>，需要确定性释放请在派生类或调用方显式关闭。</summary>
        virtual ~DbConnection() = default;

        /// <summary>构造 <c>DbConnection</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DbConnection&amp;</c>。</param>
        DbConnection(const DbConnection&) = delete;
        /// <summary>禁用拷贝赋值：连接代表独占的会话与套接字，复制无意义。</summary>
        DbConnection& operator=(const DbConnection&) = delete;

        // ---- 由实现方提供 --------------------------------------------------
        /// <summary>读取连接串原文。</summary>
        /// <returns>设置时的原始字符串，不做解析或脱敏；未设置时为空串。</returns>
        [[nodiscard]] virtual String ConnectionString() const = 0;
        /// <summary>设置连接串。</summary>
        /// <param name="value">提供程序方言的连接串（主机、库名、凭据等），空串表示“无效配置”。</param>
        /// <remarks>通常只在关闭状态下生效；已打开时多数实现要求先 <c>Close</c> 再重新 <c>Open</c>。</remarks>
        virtual void SetConnectionString(const String& value) = 0;

        /// <summary>打开连接。</summary>
        /// <remarks>
        /// 失败时抛 <c>DbException</c> 的派生类型（网络不可达、认证失败、库不存在等），
        /// 并应保持 <c>State()</c> 为非 Open；实现须在成功后把 <c>opened</c> 置 true。
        /// 不得依赖析构自动关闭。
        /// </remarks>
        virtual void Open() = 0;
        /// <summary>关闭连接并释放底层会话。</summary>
        /// <remarks>应幂等（重复关闭不报错），并让 <c>State()</c> 回到 <c>Closed</c>；未关闭的游标/事务随之失效。</remarks>
        virtual void Close() = 0;

        /// <summary>返回新建的命令对象；**调用方负责 delete**</summary>
        /// <returns>绑定到本连接的 <c>DbCommand</c>，命令文本为空、无参数。</returns>
        /// <remarks>调用方必须 <c>delete</c>；命令不拥有连接，连接先析构会使命令失效。</remarks>
        [[nodiscard]] virtual DbCommand* CreateCommand() = 0;

        /// <summary>开启事务。</summary>
        /// <returns>新事务对象，调用方负责 <c>delete</c>；默认实现抛 <c>NotSupportedException</c>。</returns>
        /// <remarks>
        /// 需要事务的提供程序应覆写此方法。事务与连接一一绑定，同一连接上并发事务的支持程度由驱动决定；
        /// 事务未结束就关闭连接，通常导致隐式回滚。
        /// </remarks>
        virtual DbTransaction* BeginTransaction()
        {
            Runtime::ThrowHelpers::ThrowNotSupported("Transactions are not supported by this provider.");
        }

        // ---- 通用 ----------------------------------------------------------
        /// <summary>读取当前连接状态。</summary>
        /// <returns>基类仅依据 <c>opened</c> 返回 <c>Open</c> 或 <c>Closed</c>；实现可覆写以报告 <c>Connecting</c>/<c>Broken</c>。</returns>
        /// <remarks>该查询不做网络探测，反映的是最后一次操作后的已知状态。</remarks>
        [[nodiscard]] virtual ConnectionState State() const noexcept
        {
            return opened ? ConnectionState::Open : ConnectionState::Closed;
        }

        /// <summary>是否处于打开状态。</summary>
        /// <returns><c>State()</c> 恰为 <c>Open</c> 时 true；<c>Broken</c>/<c>Fetching</c> 等状态都返回 false。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return State() == ConnectionState::Open;
        }

        /// <summary>读取连接超时（秒）。</summary>
        /// <returns>超时秒数，默认 15；仅作配置，基类不执行任何超时控制。</returns>
        [[nodiscard]] Int32 ConnectionTimeout() const noexcept { return connectionTimeout; }
        /// <summary>设置连接超时。</summary>
        /// <param name="seconds">超时秒数，默认 15；0 或负数是否表示“不限”由提供程序决定。</param>
        void SetConnectionTimeout(Int32 seconds) noexcept { connectionTimeout = seconds; }

        /// <summary>当前选中的数据库名。</summary>
        /// <returns>基类返回空串（表示“未提供”）；实现应覆写为真实库名或空串。</returns>
        [[nodiscard]] virtual String Database() const { return String(); }
        /// <summary>数据源标识（主机名/实例名/文件路径）。</summary>
        /// <returns>基类返回空串；实现覆写时通常返回连接串中的主机部分。</returns>
        [[nodiscard]] virtual String DataSource() const { return String(); }
        /// <summary>服务端版本字符串。</summary>
        /// <returns>基类返回空串；实现覆写后可用于特性探测与诊断日志。</returns>
        [[nodiscard]] virtual String ServerVersion() const { return String(); }

    protected:
        /// <summary>是否已打开；派生类在 <c>Open</c> 成功时置 true、<c>Close</c> 时置 false，供 <c>State</c> 汇报。</summary>
        bool opened = false;
        /// <summary>连接超时秒数，默认 15；仅作为配置值保存。</summary>
        Int32 connectionTimeout = 15;
    };

    // ========================================================================
    //  DbProviderFactory —— 工厂契约
    // ========================================================================
    /// <summary>类型 <c>DbProviderFactory</c>：职责与用法见下列公开成员。</summary>
    class DbProviderFactory
    {
    public:
        /// <summary>构造工厂基类。</summary>
        DbProviderFactory() = default;
        /// <summary>虚析构，派生工厂可在此释放缓存。</summary>
        virtual ~DbProviderFactory() = default;

        /// <summary>工厂的不变名（invariant name），用于在配置里定位提供程序。</summary>
        /// <returns>形如 <c>"System.Data.SqlClient"</c> 的稳定标识，不做本地化；调用方按它做分发。</returns>
        [[nodiscard]] virtual String InvariantName() const = 0;
        /// <summary>创建一个未打开的连接。</summary>
        /// <returns>新分配的连接，调用方负责 <c>delete</c>；连接串为空，需自行设置后 <c>Open</c>。</returns>
        [[nodiscard]] virtual DbConnection* CreateConnection() const = 0;
        /// <summary>创建一个尚未绑定连接的命令。</summary>
        /// <returns>新分配的命令，调用方负责 <c>delete</c>；与 .NET 一致，命令的 <c>Connection</c> 需另行赋值。</returns>
        [[nodiscard]] virtual DbCommand* CreateCommand() const = 0;
        /// <summary>创建一个默认参数。</summary>
        /// <returns>按值返回的空参数（无名、<c>DbType::String</c>、值为 Null）。</returns>
        /// <remarks>与 .NET 不同，这里返回值而不是所有权指针，避免工厂路径上额外的 delete 负担。</remarks>
        [[nodiscard]] virtual DbParameter CreateParameter() const { return DbParameter(); }

        /// <summary>该提供程序是否能枚举可用数据源（对应 .NET 的 <c>DbDataSourceEnumerator</c>）。</summary>
        /// <returns>默认 false，表示不支持；true 时调用方才会去枚举实例列表。</returns>
        [[nodiscard]] virtual bool CanCreateDataSourceEnumerator() const noexcept { return false; }
    };

}  // namespace ASL::Data::Common
