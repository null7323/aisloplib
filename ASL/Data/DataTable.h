#pragma once

// ============================================================================
//  ASL/Data/DataTable.h
//  内存关系表（对应 System.Data 命名空间：DataTable / DataRow / DataColumn /
//  DataView / DataSet / DataRelation / DataTableReader）
//
//  设计要点
//  --------------------------------------------------------------------------
//  * **无 ADO.NET 提供程序**：这里只有"内存表"这一层，也就是 DataTable 及其
//    周边类型；DbConnection / DbCommand 属于提供程序契约，不在本模块。
//  * **值语义的单元格**：单元格保存 DataValue（Null / Boolean / Integer /
//    Number / Text / DateTime），列声明 DataType 负责强制转换与范围检查。
//  * **行状态机**：Detached -> Added -> Unchanged -> Modified / Deleted，
//    与 .NET 的 DataRowState 一致，AcceptChanges / RejectChanges 依此推进。
//  * **约束**：非空（AllowDBNull）、唯一（Unique）、主键（PrimaryKey）在
//    插入与赋值时检查，违反抛 ConstraintException / NoNullAllowedException。
//  * **表达式**：Select / DataView.RowFilter 支持 SQL 风格的子集
//    （比较、AND / OR / NOT、括号、IS [NOT] NULL、[NOT] LIKE），
//    排序支持 "Col ASC, Other DESC"。
//
//  用法
//  --------------------------------------------------------------------------
//      DataTable table("People");
//      table.Columns().Add("Id", DataType::Int32);
//      table.Columns().Add("Name", DataType::Text);
//      table.Columns().Add("Age", DataType::Int32);
//      table.SetPrimaryKey({ "Id" });
//
//      table.Rows().Add({ DataValue(1), DataValue("Ada"), DataValue(36) });
//      table.Rows().Add({ DataValue(2), DataValue("Linus"), DataValue(54) });
//
//      List<DataRow*> adults = table.Select("Age >= 18", "Age DESC");
//      for (SizeType i = 0; i < adults.Count(); ++i)
//      {
//          std::printf("%s\n", adults[i]->operator[](String("Name")).AsString().CStr());
//      }
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Runtime/Convert.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Time/DateTime.h"
#include "Common/DbCommon.h"
#include "DataValue.h"


#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <utility>

namespace ASL::Data
{
    // ========================================================================
    //  前置声明
    // ========================================================================
    class DataTable;
    class DataRow;
    class DataRowCollection;
    class DataColumnCollection;
    class DataView;
    class DataSet;
    class DataTableReader;

    // ========================================================================
    //  DataColumn
    // ========================================================================
    class DataColumn
    {
        /// <summary>字段 <c>DataTable</c>：保存所属类型的状态。</summary>
        friend class DataTable;
        /// <summary>字段 <c>DataColumnCollection</c>：保存所属类型的状态。</summary>
        friend class DataColumnCollection;

    public:
        /// <summary>默认构造一个未归属任何表的列：类型为 Text、允许 DBNull、不唯一、非只读、非自增。</summary>
        /// <remarks><para>此时 <c>Table()</c> 为 null、<c>Ordinal()</c> 为 <c>InvalidIndex</c>；需经 <c>DataColumnCollection.Add</c> 加入表后才绑定。</para></remarks>
        DataColumn() = default;

        /// <summary>按列名与类型构造列，用于向表中添加声明了具体数据类型的列。</summary>
        /// <param name="name">列名；加入表后在表内应唯一，重复会抛 <c>DuplicateNameException</c>。</param>
        /// <param name="type">列的数据类型，决定赋值的转换规则与取值范围；默认 <c>DataType::Text</c>。</param>
        /// <remarks><para>未指定默认值时，新行该单元格取 <c>DefaultForType(type)</c>：数值为零、文本为空串、Object 为 DBNull。</para></remarks>
        DataColumn(const String& name, DataType type = DataType::Text)
            : columnName(name)
            , dataType(type)
        {
            // 与 .NET 一致：未显式设置 DefaultValue 时，新行的单元格是 DBNull
        }

        /// <summary>构造带显式默认值的列；新增行以该值初始化单元格，而非按类型推导的零值。</summary>
        /// <param name="name">列名；加入表后在表内应唯一。</param>
        /// <param name="type">列的数据类型；默认值会按此类型经 <c>Coerce</c> 规整。</param>
        /// <param name="value">新增行该列的初始值；传空 <c>DataValue</c> 等价于 DBNull。</param>
        DataColumn(const String& name, DataType type, const DataValue& value)
            : columnName(name)
            , dataType(type)
            , defaultValue(value)
        {}

        /// <summary>获取列名，它在所属表内作为列的查找键。</summary>
        /// <returns>列名字符串；查找时是否区分大小写由所属表的 <c>CaseSensitive</c> 决定。</returns>
        [[nodiscard]] const String& ColumnName() const noexcept { return columnName; }
        /// <summary>重命名列；若列已在表中，改名后旧名称查找将失效。</summary>
        /// <param name="name">新列名，可为空串；重复名称由 <c>DataColumnCollection.Add</c> 校验。</param>
        void SetColumnName(const String& name) { columnName = name; }

        /// <summary>获取列的数据类型，决定赋值时的强制转换与目标范围。</summary>
        /// <returns>列的 <c>DataType</c> 枚举值。</returns>
        [[nodiscard]] DataType Type() const noexcept { return dataType; }
        /// <summary>设置列的数据类型；已有单元格不会自动转换，调用方需保证值兼容。</summary>
        /// <param name="type">目标类型，取自 <c>DataType</c> 枚举。</param>
        void SetDataType(DataType type) { dataType = type; }

        /// <summary>获取是否允许单元格为 DBNull；关闭后写入空值会抛 <c>NoNullAllowedException</c>。</summary>
        /// <returns>true 表示允许空值（默认）；false 表示该列非空。</returns>
        [[nodiscard]] bool AllowDBNull() const noexcept { return allowNull; }
        /// <summary>设置是否允许 DBNull 约束，通常在加入表前配置。</summary>
        /// <param name="value">true 允许空值，false 禁止空值。</param>
        void SetAllowDBNull(bool value) noexcept { allowNull = value; }

        /// <summary>获取是否施加唯一约束；开启后非 DBNull 的列值在表内不得重复。</summary>
        /// <returns>true 表示启用唯一约束（默认 false）。</returns>
        [[nodiscard]] bool Unique() const noexcept { return unique; }
        /// <summary>设置唯一约束；开启时应确保现有数据无重复，否则后续校验抛 <c>ConstraintException</c>。</summary>
        /// <param name="value">true 启用唯一约束，false 关闭。</param>
        void SetUnique(bool value) noexcept { unique = value; }

        /// <summary>获取是否只读；已附加行的只读列不能通过 <c>SetValue</c> 修改，但 Detached 行仍可赋值。</summary>
        /// <returns>true 表示只读（默认 false）。</returns>
        [[nodiscard]] bool ReadOnly() const noexcept { return readOnly; }
        /// <summary>设置只读标志，用于保护诸如主键或计算列不被写入。</summary>
        /// <param name="value">true 禁止改写已入表行的该列，false 允许。</param>
        void SetReadOnly(bool value) noexcept { readOnly = value; }

        /// <summary>获取新增行时该列的初始值；默认构造下为 DBNull，除非由构造函数显式指定。</summary>
        /// <returns>对列的默认 <c>DataValue</c> 的常量引用。</returns>
        [[nodiscard]] const DataValue& DefaultValue() const noexcept { return defaultValue; }
        /// <summary>设置新增行的初始值；<c>NewRow</c> 会拷贝它，但不回溯修改已有行。</summary>
        /// <param name="value">新的默认值；注：仅在该列 DBNull 时用于新行填充。</param>
        void SetDefaultValue(const DataValue& value) { defaultValue = value; }

        /// <summary>获取是否启用自增；开启后插入行时为空的自增列会自动填号。</summary>
        /// <returns>true 表示启用自增（默认 false）。</returns>
        [[nodiscard]] bool AutoIncrement() const noexcept { return autoIncrement; }
        /// <summary>设置自增开关，通常配合 <c>AutoIncrementSeed</c> 与 <c>AutoIncrementStep</c> 使用。</summary>
        /// <param name="value">true 启用，false 关闭。</param>
        void SetAutoIncrement(bool value) noexcept { autoIncrement = value; }

        /// <summary>获取自增列的起始种子（下界），插入时填号从该值开始。</summary>
        /// <returns>起始种子，默认 0。</returns>
        [[nodiscard]] Int64 AutoIncrementSeed() const noexcept { return autoIncrementSeed; }
        /// <summary>设置自增种子；仅影响后续插入，已有行不变。</summary>
        /// <param name="value">新的起始值，可为负数。</param>
        void SetAutoIncrementSeed(Int64 value) noexcept { autoIncrementSeed = value; }

        /// <summary>获取自增列相邻两行的增量步长。</summary>
        /// <returns>步长，默认 1。</returns>
        [[nodiscard]] Int64 AutoIncrementStep() const noexcept { return autoIncrementStep; }
        /// <summary>设置自增步长；填号时实际取当前最大值加该步长。</summary>
        /// <param name="value">步长，可为负数以实现递减。</param>
        void SetAutoIncrementStep(Int64 value) noexcept { autoIncrementStep = value; }

        /// <summary>获取文本列允许的字符数上限；0 表示不限制长度。</summary>
        /// <returns>最大字符数，默认 0。</returns>
        [[nodiscard]] SizeType MaxLength() const noexcept { return maxLength; }
        /// <summary>设置文本列长度上限；<c>Coerce</c> 在超长时抛 <c>ConstraintException</c>。</summary>
        /// <param name="value">最大字符数；0 表示不限制，仅对 Text 列生效。</param>
        void SetMaxLength(SizeType value) noexcept { maxLength = value; }

        /// <summary>获取该列所属的表；加入表前为 null。</summary>
        /// <returns>所属 <c>DataTable</c> 指针，或 null。</returns>
        [[nodiscard]] DataTable* Table() const noexcept { return table; }

        /// <summary>列在表中的序号（不在表中返回 InvalidIndex）</summary>
        /// <returns>从 0 开始的列序号；列未加入任何表时返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] SizeType Ordinal() const noexcept;

        /// <summary>返回与数据类型对应的零值，用于 <c>NewRow</c> 填充未指定默认值的单元格。</summary>
        /// <param name="type">目标数据类型，取自 <c>DataType</c> 枚举。</param>
        /// <returns>对应类型的默认值：数值为 0、文本为空串、DateTime 为默认时刻、Object 为 DBNull。</returns>
        [[nodiscard]] static DataValue DefaultForType(DataType type)
        {
            switch (type)
            {
            case DataType::Boolean:  return DataValue(false);
            case DataType::Int16:
            case DataType::Int32:
            case DataType::Int64:
            case DataType::UInt32:
            case DataType::UInt64:   return DataValue(static_cast<Int64>(0));
            case DataType::Single:
            case DataType::Double:
            case DataType::Decimal:  return DataValue(0.0);
            case DataType::Text:     return DataValue(String());
            case DataType::DateTime: return DataValue(DateTime());
            case DataType::Object:   return DataValue();
            }
            return DataValue();
        }

    private:
        /// <summary>列名，在所属表内作为查找键；由 <c>SetColumnName</c> 修改。</summary>
        String columnName;
        /// <summary>列的数据类型，决定 <c>Coerce</c> 的转换规则；默认 Text。</summary>
        DataType dataType = DataType::Text;
        /// <summary>非空约束开关；为 false 时写入 DBNull 抛异常，默认 true（允许）。</summary>
        bool allowNull = true;
        /// <summary>唯一约束开关；为 true 时列值在表内不得重复。</summary>
        bool unique = false;
        /// <summary>只读开关；为 true 时已入表行不能改写该列。</summary>
        bool readOnly = false;
        /// <summary>自增开关；为 true 时插入行自动为 DBNull 单元格填号。</summary>
        bool autoIncrement = false;
        /// <summary>自增起始种子。</summary>
        Int64 autoIncrementSeed = 0;
        /// <summary>自增步长，可为负。</summary>
        Int64 autoIncrementStep = 1;
        /// <summary>文本列最大字符数；0 表示不限。</summary>
        SizeType maxLength = 0;
        /// <summary>新增行该列的初始值。</summary>
        DataValue defaultValue;
        /// <summary>所属表的回指，未入表时为 null；由 <c>DataColumnCollection.Add</c> 设置。</summary>
        DataTable* table = nullptr;
    };

    // ========================================================================
    //  DataRow
    // ========================================================================
    /// <summary>类型 <c>DataRow</c>：职责与用法见下列公开成员。</summary>
    class DataRow
    {
        friend class DataTable;
        friend class DataRowCollection;
        friend class DataColumnCollection;
        friend class DataTableReader;
        friend class DataRelation;

    public:
        /// <summary>禁止默认构造：行必须由 <c>DataTable.NewRow</c> 创建并绑定到表。</summary>
        DataRow() = delete;
        /// <summary>构造 <c>DataRow</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DataRow&amp;</c>。</param>
        DataRow(const DataRow&) = delete;
        /// <summary>禁止赋值：行由表独占管理，只可通过 <c>ImportRow</c> 复制其数据。</summary>
        DataRow& operator=(const DataRow&) = delete;

        /// <summary>获取拥有本行的表。</summary>
        /// <returns>所属 <c>DataTable</c> 指针；Detached 行在归属被清除后可能为 null。</returns>
        [[nodiscard]] DataTable* Table() const noexcept { return owner; }
        /// <summary>获取行的状态机当前状态，决定可见性与可写性。</summary>
        /// <returns>Detached / Added / Unchanged / Modified / Deleted 之一。</returns>
        [[nodiscard]] DataRowState RowState() const noexcept { return state; }
        /// <summary>本实现不设行级错误集合，恒为无错误。</summary>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] bool HasErrors() const noexcept { return false; }
        /// <summary>获取行的单元格数目，等于所属表的列数。</summary>
        /// <returns>列（单元格）数量。</returns>
        [[nodiscard]] SizeType ColumnCount() const noexcept { return values.Count(); }

        /// <summary>非 const 访问会标记行为 Modified（对应 .NET 的下标赋值语义）</summary>
        DataValue& operator[](SizeType index)
        {
            EnsureAccessible();
            MarkModified();
            return values[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        DataValue& operator[](const String& name)
        {
            return operator[](RequireColumn(name));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const DataValue& operator[](SizeType index) const
        {
            EnsureAccessible();
            return values[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const DataValue& operator[](const String& name) const
        {
            return operator[](RequireColumn(name));
        }

        /// <summary>按列序号写入单元格：先做类型转换与约束校验，校验失败则回滚并把行标记为 Modified。</summary>
        /// <param name="index">列序号，须小于 <c>ColumnCount()</c>，否则抛越界异常。</param>
        /// <param name="value">新值；DBNull 能否写入取决于该列的 <c>AllowDBNull</c>。</param>
        /// <remarks><para>只读列在行已入表时抛 <c>ReadOnlyException</c>；越界抛参数越界异常。</para></remarks>
        void SetValue(SizeType index, const DataValue& value);
        /// <summary>按列名写入单元格，等价于 <c>SetValue(IndexOfColumn(name), value)</c>。</summary>
        /// <param name="name">列名，按表的 <c>CaseSensitive</c> 规则匹配；找不到抛 <c>DataException</c>。</param>
        /// <param name="value">新值，转换与约束规则同序号重载。</param>
        void SetValue(const String& name, const DataValue& value)
        {
            SetValue(RequireColumn(name), value);
        }

        /// <summary>判断指定列的单元格是否为 DBNull。</summary>
        /// <param name="index">列序号，须在有效范围内。</param>
        /// <returns>为 DBNull 返回 true，否则 false。</returns>
        [[nodiscard]] bool IsNull(SizeType index) const { return operator[](index).IsNull(); }
        /// <summary>按列名判断单元格是否为 DBNull。</summary>
        /// <param name="name">列名，按表的大小写规则匹配。</param>
        /// <returns>为 DBNull 返回 true。</returns>
        [[nodiscard]] bool IsNull(const String& name) const { return operator[](name).IsNull(); }

        /// <summary>把当前值写回"原始值"并把状态置为 Unchanged</summary>
        void AcceptChanges();
        /// <summary>丢弃自上次 AcceptChanges 以来的修改</summary>
        void RejectChanges();

        /// <summary>标记删除；Added 行会被立刻移除</summary>
        void Delete();

        /// <summary>该行是否属于某个表（Detached 之外的状态都算）</summary>
        /// <returns>非 Detached 返回 true。</returns>
        [[nodiscard]] bool IsAttached() const noexcept { return state != DataRowState::Detached; }

        /// <summary>获取整行单元格值的副本，顺序与表的列顺序一致。</summary>
        /// <returns>当前值的 <c>List</c> 拷贝，修改它不影响本行。</returns>
        [[nodiscard]] Collections::List<DataValue> Values() const { return values; }

    private:
        /// <summary>内部构造函数，把新行绑定到指定的表。</summary>
        /// <param name="ownerTable">所属表指针，不可为空；实际创建由 <c>DataTable.NewRow</c> 负责。</param>
        explicit DataRow(DataTable* ownerTable) : owner(ownerTable) {}

        /// <summary>访问前校验，已删除的行不可再读取单元格。</summary>
        /// <remarks><para>状态为 Deleted 时抛 <c>DeletedRowInaccessibleException</c>。</para></remarks>
        void EnsureAccessible() const
        {
            if (state == DataRowState::Deleted)
            {
                Runtime::ThrowHelper::Throw<DeletedRowInaccessibleException>(
                    String("Cannot access a deleted row."));
            }
        }

        /// <summary>把 Unchanged 行推进为 Modified，其余状态保持不变。</summary>
        void MarkModified()
        {
            if (state == DataRowState::Unchanged)
            {
                state = DataRowState::Modified;
            }
        }

        /// <summary>按列名解析出列序号，供重载访问器复用。</summary>
        /// <param name="name">列名，按表的大小写规则匹配。</param>
        /// <returns>列的序号；行未入表或列不存在时抛异常。</returns>
        [[nodiscard]] SizeType RequireColumn(const String& name) const;

        /// <summary>所属表的回指；Detached 且被移除后为 null。</summary>
        DataTable* owner = nullptr;
        /// <summary>当前单元格值，顺序与表的列顺序一致。</summary>
        Collections::List<DataValue> values;
        /// <summary>上次 AcceptChanges 时的值快照，用于 RejectChanges 回滚。</summary>
        Collections::List<DataValue> originalValues;
        /// <summary>行状态机的当前状态。</summary>
        DataRowState state = DataRowState::Detached;
        /// <summary>originalValues 是否已被填充，首次修改时惰性建立快照。</summary>
        bool hasOriginal = false;
    };

    // ========================================================================
    //  DataRowCollection
    // ========================================================================
    /// <summary>类型 <c>DataRowCollection</c>：职责与用法见下列公开成员。</summary>
    class DataRowCollection
    {
    public:
        /// <summary>构造绑定到指定表的行集合；由 <c>DataTable.Rows()</c> 返回，调用方一般不自行创建。</summary>
        /// <param name="table">所属表指针，不能为空；所有增删操作作用于该表。</param>
        explicit DataRowCollection(DataTable* table) noexcept : owner(table) {}

        /// <summary>拷贝构造（禁止）：行集合是所属表的视图，不能脱离表复制。</summary>
        /// <param name="arg1">被禁止的源对象。</param>
        DataRowCollection(const DataRowCollection&) = delete;
        /// <summary>禁止赋值：行集合是表的视图，不允许整体替换。</summary>
        DataRowCollection& operator=(const DataRowCollection&) = delete;

        /// <summary>获取集合中当前的行数，含 Added / Modified / Deleted 行。</summary>
        /// <returns>行指针的数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rows.Count(); }
        /// <summary>判断集合是否没有任何行。</summary>
        /// <returns>行数为 0 返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return rows.IsEmpty(); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        DataRow& operator[](SizeType index);
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const DataRow& operator[](SizeType index) const;

        /// <summary>Rows.Add(1, "Ada") —— 按列顺序给出值</summary>
        /// <param name="values">按表列顺序排列的初始值；不足的列取默认值，多余的被忽略；DBNull 项保留为默认值。</param>
        /// <returns>新建行的引用，状态为 Added，由表拥有其生命周期。</returns>
        DataRow& Add(std::initializer_list<DataValue> values);
        /// <summary>用列表中的值按列顺序新建并加入一行。</summary>
        /// <param name="values">逐列初始值，长度超过列数时截断，不足时补默认值。</param>
        /// <returns>新增行的引用。</returns>
        DataRow& Add(const Collections::List<DataValue>& values);
        /// <summary>新建一行全为默认值（或自增填充）并加入表。</summary>
        /// <returns>新增行的引用，状态为 Added。</returns>
        DataRow& Add();
        /// <summary>把已存在的行（通常来自另一个表）导入本表</summary>
        /// <param name="row">来源行；其内容被复制，源行不受影响。</param>
        void Add(DataRow& row);
        /// <summary>按值复制一行到本表；源行保持原状，新行状态为 Added。</summary>
        /// <param name="row">要复制的行，可来自其它表。</param>
        void ImportRow(const DataRow& row);

        /// <summary>按指针从集合中移除并释放一行。</summary>
        /// <param name="row">目标行的指针；不属于本表时抛 <c>RowNotInTableException</c>。</param>
        void Remove(DataRow& row);
        /// <summary>按下标移除并释放一行，同时同步集合下标。</summary>
        /// <param name="index">行下标，越界抛异常。</param>
        void RemoveAt(SizeType index);
        /// <summary>移除并释放全部行，表结构（列定义）保持不变。</summary>
        void Clear();

        /// <summary>按指针判断某行是否属于本集合，使用地址相等比较。</summary>
        /// <param name="row">待查行指针，可为 null（此时返回 false）。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] bool Contains(DataRow* row) const;

        /// <summary>按主键首列的值查找行；未定义主键时直接返回 null。</summary>
        /// <param name="key">要匹配的主键值；使用 <c>DataValue</c> 的相等语义。</param>
        /// <returns>首个匹配且未删除的行指针，找不到返回 null。</returns>
        [[nodiscard]] DataRow* Find(const DataValue& key);

        /// <summary>返回指向首行的可变迭代器。</summary>
        /// <returns>行指针列表的迭代器；空集合时等于 <c>End()</c>。</returns>
        [[nodiscard]] Collections::List<DataRow*>::Iterator Begin() noexcept { return rows.Begin(); }
        /// <summary>返回指向末行之后的迭代器。</summary>
        /// <returns>用于与 <c>Begin()</c> 配对的结束迭代器。</returns>
        [[nodiscard]] Collections::List<DataRow*>::Iterator End() noexcept { return rows.End(); }
        /// <summary>返回指向首行的只读迭代器。</summary>
        /// <returns>常量迭代器，不可通过该迭代器改行。</returns>
        [[nodiscard]] Collections::List<DataRow*>::ConstIterator Begin() const noexcept { return rows.Begin(); }
        /// <summary>返回只读的结束迭代器。</summary>
        /// <returns>与 const <c>Begin()</c> 配对的结束位置。</returns>
        [[nodiscard]] Collections::List<DataRow*>::ConstIterator End() const noexcept { return rows.End(); }

    private:
        friend class DataTable;
        friend class DataColumnCollection;
        friend class DataRelation;

        /// <summary>所属表的回指，增删操作作用于该表。</summary>
        DataTable* owner = nullptr;
        /// <summary>行指针数组，元素由本集合通过 new/delete 管理。</summary>
        Collections::List<DataRow*> rows;
    };

    // ========================================================================
    //  DataColumnCollection
    // ========================================================================
    /// <summary>类型 <c>DataColumnCollection</c>：职责与用法见下列公开成员。</summary>
    class DataColumnCollection
    {
    public:
        /// <summary>构造绑定到指定表的列集合；由 <c>DataTable.Columns()</c> 返回。</summary>
        /// <param name="table">所属表指针，不能为空；增删列会同时影响该表的行结构。</param>
        explicit DataColumnCollection(DataTable* table) noexcept : owner(table) {}

        /// <summary>获取表中列的数目。</summary>
        /// <returns>列定义的数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept;
        /// <summary>判断表是否没有定义任何列。</summary>
        /// <returns>列数为 0 返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept;

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        DataColumn& operator[](SizeType index);
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const DataColumn& operator[](SizeType index) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        DataColumn& operator[](const String& name);
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const DataColumn& operator[](const String& name) const;

        /// <summary>新增一列定义；重复列名抛 <c>DuplicateNameException</c>。</summary>
        /// <param name="name">列名，默认类型 Text。</param>
        /// <param name="type">列的数据类型，默认 Text。</param>
        /// <returns>新增列的引用，已绑定到本表。</returns>
        DataColumn& Add(const String& name, DataType type = DataType::Text);
        /// <summary>拷贝一个列定义加入集合；同名抛 <c>DuplicateNameException</c>。</summary>
        /// <param name="column">列模板，其约束、默认值等属性被逐一复制。</param>
        /// <returns>新增列的引用。</returns>
        DataColumn& Add(const DataColumn& column);
        /// <summary>新增带默认值的列，用于需要固定初始值的列（如时间戳）。</summary>
        /// <param name="name">列名。</param>
        /// <param name="type">列的数据类型。</param>
        /// <param name="defaultValue">新增行的初始值。</param>
        /// <returns>新增列的引用。</returns>
        DataColumn& Add(const String& name, DataType type, const DataValue& defaultValue);

        /// <summary>判断是否存在指定名称的列。</summary>
        /// <param name="name">列名，按表的 <c>CaseSensitive</c> 规则匹配。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const String& name) const;
        /// <summary>按列名查找列定义。</summary>
        /// <param name="name">列名，按表的大小写规则匹配。</param>
        /// <returns>列指针，找不到返回 null。</returns>
        [[nodiscard]] DataColumn* Find(const String& name) const;
        /// <summary>返回列名对应的从 0 开始的序号。</summary>
        /// <param name="name">列名。</param>
        /// <returns>列序号，找不到返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] SizeType IndexOf(const String& name) const;

        /// <summary>按列名删除列，并同步每行的单元格与主键定义。</summary>
        /// <param name="name">列名，找不到抛 <c>DataException</c>。</param>
        void Remove(const String& name);
        /// <summary>按下标删除列，同时调整主键序号与各行的单元格。</summary>
        /// <param name="index">列序号，越界抛异常。</param>
        void RemoveAt(SizeType index);
        /// <summary>清空所有列定义及主键，行数据不会被保留。</summary>
        void Clear();

        /// <summary>返回指向首列的可变迭代器。</summary>
        /// <returns>列列表的迭代器。</returns>
        [[nodiscard]] Collections::List<DataColumn>::Iterator Begin();
        /// <summary>返回结束迭代器。</summary>
        /// <returns>与 <c>Begin()</c> 配对。</returns>
        [[nodiscard]] Collections::List<DataColumn>::Iterator End();
        /// <summary>返回指向首列的只读迭代器。</summary>
        /// <returns>常量迭代器。</returns>
        [[nodiscard]] Collections::List<DataColumn>::ConstIterator Begin() const;
        /// <summary>返回只读结束迭代器。</summary>
        /// <returns>与 const <c>Begin()</c> 配对。</returns>
        [[nodiscard]] Collections::List<DataColumn>::ConstIterator End() const;

    private:
        friend class DataTable;

        /// <summary>所属表的回指。</summary>
        DataTable* owner = nullptr;
    };

    // ========================================================================
    //  表达式求值（Select / DataView.RowFilter）
    // ========================================================================
    namespace Implementation
    {
        /// <summary>类型 <c>RowFilterParser</c>：职责与用法见下列公开成员。</summary>
        class RowFilterParser
        {
        public:
            /// <summary>别名 <c>Predicate</c>：等价于声明中的目标类型。</summary>
            using Predicate = Delegate<bool(const DataRow&)>;

            /// <summary>构造筛选表达式解析器，并预读第一个词法记号。</summary>
            /// <param name="expression">筛选表达式字符串，支持比较、AND/OR/NOT、IS NULL、LIKE；空串表示全通过。</param>
            /// <param name="table">提供列定义的表，用于把列名解析为序号。</param>
            /// <param name="caseSensitive">决定关键字与列名比较是否区分大小写。</param>
            RowFilterParser(const String& expression, const DataTable& table, bool caseSensitive)
                : source(expression)
                , owner(table)
                , ignoreCase(!caseSensitive)
            {
                Advance();
            }

            /// <summary>解析并返回谓词；表达式为空时返回"全部通过"</summary>
            /// <returns>可对 <c>DataRow</c> 求值的谓词；残留记号或语法错误抛 <c>DataException</c>。</returns>
            Predicate Parse()
            {
                if (current.kind == TokenKind::End)
                {
                    return [](const DataRow&) { return true; };
                }
                Predicate predicate = ParseOr();
                if (current.kind != TokenKind::End)
                {
                    Fail("Unexpected token");
                }
                return predicate;
            }

        private:
            /// <summary>类型 <c>TokenKind</c>：职责与用法见下列公开成员。</summary>
            enum class TokenKind
            {
                /// <summary>枚举值 <c>End</c>。</summary>
                End,
                /// <summary>枚举值 <c>Identifier</c>。</summary>
                Identifier,
                /// <summary>枚举值 <c>Number</c>。</summary>
                Number,
                /// <summary>枚举值 <c>Text</c>。</summary>
                Text,
                /// <summary>枚举值 <c>Operator</c>。</summary>
                Operator,
                /// <summary>枚举值 <c>LeftParen</c>。</summary>
                LeftParen,
                /// <summary>枚举值 <c>RightParen</c>。</summary>
                RightParen,
                /// <summary>枚举值 <c>Keyword</c>。</summary>
                Keyword
            };

            /// <summary>类型 <c>Token</c>：职责与用法见下列公开成员。</summary>
            struct Token
            {
                /// <summary>记号类别。</summary>
                TokenKind kind = TokenKind::End;
                /// <summary>记号的原文（标识符、文本字面量或运算符）。</summary>
                String text;
                /// <summary>数值字面量的解析结果。</summary>
                double number = 0.0;
            };

            /// <summary>类型 <c>Keyword</c>：职责与用法见下列公开成员。</summary>
            enum class Keyword
            {
                /// <summary>枚举值 <c>None</c>。</summary>
                None,
                /// <summary>枚举值 <c>And</c>。</summary>
                And,
                /// <summary>枚举值 <c>Or</c>。</summary>
                Or,
                /// <summary>枚举值 <c>Not</c>。</summary>
                Not,
                /// <summary>枚举值 <c>Is</c>。</summary>
                Is,
                /// <summary>枚举值 <c>Null</c>。</summary>
                Null,
                /// <summary>枚举值 <c>Like</c>。</summary>
                Like,
                /// <summary>枚举值 <c>True</c>。</summary>
                True,
                /// <summary>枚举值 <c>False</c>。</summary>
                False
            };

            [[noreturn]] void Fail(const char* message) const
            {
                Runtime::ThrowHelper::Throw<DataException>(String(message) + String(": ") + source);
            }

            /// <summary>忽略 ASCII 大小写比较文本与关键字字面量。</summary>
            /// <param name="text">待比较的源文本。</param>
            /// <param name="expected">以 null 结尾的关键字，如 <c>"AND"</c>。</param>
            /// <returns>长度相同且逐字符（忽略大小写）相等返回 true。</returns>
            static bool EqualsIgnoreCase(const String& text, const char* expected) noexcept
            {
                const SizeType length = std::strlen(expected);
                if (text.Length() != length)
                {
                    return false;
                }
                for (SizeType i = 0; i < length; ++i)
                {
                    char left = text[i];
                    char right = expected[i];
                    if (left >= 'a' && left <= 'z') { left = static_cast<char>(left - 'a' + 'A'); }
                    if (right >= 'a' && right <= 'z') { right = static_cast<char>(right - 'a' + 'A'); }
                    if (left != right)
                    {
                        return false;
                    }
                }
                return true;
            }

            /// <summary>把标识符识别为筛选表达式关键字。</summary>
            /// <param name="text">词法分析得到的标识符文本。</param>
            /// <returns>匹配的 <c>Keyword</c>；非关键字返回 <c>Keyword::None</c>。</returns>
            [[nodiscard]] static Keyword RecognizeKeyword(const String& text) noexcept
            {
                if (EqualsIgnoreCase(text, "AND")) { return Keyword::And; }
                if (EqualsIgnoreCase(text, "OR")) { return Keyword::Or; }
                if (EqualsIgnoreCase(text, "NOT")) { return Keyword::Not; }
                if (EqualsIgnoreCase(text, "IS")) { return Keyword::Is; }
                if (EqualsIgnoreCase(text, "NULL")) { return Keyword::Null; }
                if (EqualsIgnoreCase(text, "LIKE")) { return Keyword::Like; }
                if (EqualsIgnoreCase(text, "TRUE")) { return Keyword::True; }
                if (EqualsIgnoreCase(text, "FALSE")) { return Keyword::False; }
                return Keyword::None;
            }

            /// <summary>跳过空白并读取下一个词法记号，更新 <c>current</c> 与 <c>currentKeyword</c>。</summary>
            void Advance();

            /// <summary>判断当前记号是否为指定关键字。</summary>
            /// <param name="keyword">期望的关键字。</param>
            /// <returns>当前记号是该关键字返回 true。</returns>
            [[nodiscard]] bool IsKeyword(Keyword keyword) const noexcept
            {
                return current.kind == TokenKind::Keyword && currentKeyword == keyword;
            }

            /// <summary>若当前记号匹配关键字则消费它。</summary>
            /// <param name="keyword">期望的关键字。</param>
            /// <returns>消费成功返回 true 且前进到下一记号，否则返回 false 且不移动。</returns>
            bool AcceptKeyword(Keyword keyword)
            {
                if (!IsKeyword(keyword))
                {
                    return false;
                }
                Advance();
                return true;
            }

            /// <summary>要求当前记号必须是指定的关键字，否则抛异常。</summary>
            /// <param name="keyword">期望的关键字。</param>
            /// <param name="message">失败时的错误说明。</param>
            void ExpectKeyword(Keyword keyword, const char* message)
            {
                if (!AcceptKeyword(keyword))
                {
                    Fail(message);
                }
            }

            /// <summary>解析 OR 层级（最低优先级）。</summary>
            /// <returns>由 OR 连接的谓词。</returns>
            Predicate ParseOr();
            /// <summary>解析 AND 层级。</summary>
            /// <returns>由 AND 连接的谓词。</returns>
            Predicate ParseAnd();
            /// <summary>解析 NOT 层级。</summary>
            /// <returns>取反后的谓词。</returns>
            Predicate ParseNot();
            /// <summary>解析括号、列名条件或常量表达式。</summary>
            /// <returns>基础谓词。</returns>
            Predicate ParsePrimary();
            /// <summary>解析以列标识符开头的条件。</summary>
            /// <returns>对应列条件的谓词。</returns>
            Predicate ParseColumnPredicate();
            /// <summary>解析列与字面量之间的比较运算。</summary>
            /// <param name="columnIndex">左值列的序号。</param>
            /// <returns>按比较运算符求值的谓词；DBNull 参与比较恒为 false。</returns>
            Predicate ParseComparison(SizeType columnIndex);
            /// <summary>解析 <c>IS [NOT] NULL</c> 条件。</summary>
            /// <param name="columnIndex">目标列序号。</param>
            /// <param name="negated">true 表示 <c>IS NOT NULL</c>。</param>
            /// <returns>判断单元格是否为空的谓词。</returns>
            Predicate ParseIsNull(SizeType columnIndex, bool negated);
            /// <summary>解析 <c>[NOT] LIKE</c> 模式匹配条件。</summary>
            /// <param name="columnIndex">目标列序号。</param>
            /// <param name="negated">true 表示 <c>NOT LIKE</c>。</param>
            /// <returns>按通配符模式匹配的谓词；模式必须是文本字面量。</returns>
            Predicate ParseLike(SizeType columnIndex, bool negated);
            /// <summary>解析数值、文本或布尔/NULL 字面量并前进。</summary>
            /// <returns>对应的 <c>DataValue</c>；无字面量时抛异常。</returns>
            DataValue ParseLiteral();

            /// <summary>按列名查出列序号。</summary>
            /// <param name="name">表达式中出现的列名。</param>
            /// <returns>列序号；未找到抛 <c>DataException</c>。</returns>
            [[nodiscard]] SizeType ResolveColumn(const String& name) const;

            [[nodiscard]] static bool LikeMatch(const String& text, const String& pattern,
                                                bool ignoreCase);

            /// <summary>待解析的筛选表达式原文。</summary>
            String source;
            /// <summary>提供列定义的表，用于解析列名。</summary>
            const DataTable& owner;
            /// <summary>关键字与列名比较是否忽略大小写。</summary>
            bool ignoreCase = false;

            /// <summary>词法分析在 <c>source</c> 中的当前偏移。</summary>
            SizeType cursor = 0;
            /// <summary>当前预读的记号。</summary>
            Token current;
            /// <summary>当前记号对应的关键字，非关键字为 None。</summary>
            Keyword currentKeyword = Keyword::None;
        };
    }  // namespace Implementation

    // ========================================================================
    //  DataTable
    // ========================================================================
    /// <summary>类型 <c>DataTable</c>：职责与用法见下列公开成员。</summary>
    class DataTable
    {
        friend class DataRow;
        friend class DataRowCollection;
        friend class DataColumnCollection;
        friend class DataView;
        friend class DataTableReader;
        friend class DataSet;
        friend class DataTableCollection;
        friend class DataRelation;
        friend class Implementation::RowFilterParser;

    public:
        /// <summary>构造没有名称、没有列的内存表。</summary>
        /// <remarks><para>新增数据时需先用 <c>Columns()</c> 定义列。</para></remarks>
        DataTable() = default;
        /// <summary>构造带名称的表；名称用于 <c>DataSet</c> 内查找和报错信息。</summary>
        /// <param name="tableName">表名，可为空串；在 DataSet 内应唯一。</param>
        explicit DataTable(const String& tableName) : name(tableName) {}
        /// <summary>析构时释放所有行，列的默认值等资源一并销毁。</summary>
        ~DataTable();

        /// <summary>构造 <c>DataTable</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DataTable&amp;</c>。</param>
        DataTable(const DataTable&) = delete;
        /// <summary>禁止拷贝赋值：行含指向表的回指，拷贝需重建绑定，故只提供移动语义。</summary>
        DataTable& operator=(const DataTable&) = delete;
        /// <summary>移动构造，转移列与行的所有权并重置各回指指向新表。</summary>
        /// <param name="other">被移动的表；移动后其行集合为空，不应再使用其数据。</param>
        DataTable(DataTable&& other) noexcept;
        /// <summary>移动赋值，先释放本表已有行再接管来源表的行与列。</summary>
        /// <param name="other">被移动的表，自赋值时不做任何操作。</param>
        DataTable& operator=(DataTable&& other) noexcept;

        // ---- 元数据 --------------------------------------------------------
        /// <summary>获取表名。</summary>
        /// <returns>表名字符串，默认空串。</returns>
        [[nodiscard]] const String& TableName() const noexcept { return name; }
        /// <summary>设置表名；不影响其在 DataSet 中的登记。</summary>
        /// <param name="value">新表名，可为空串。</param>
        void SetTableName(const String& value) { name = value; }
        /// <summary>获取表的 XML 命名空间。</summary>
        /// <returns>命名空间字符串，默认空串。</returns>
        [[nodiscard]] const String& Namespace() const noexcept { return nameSpace; }
        /// <summary>设置表的 XML 命名空间。</summary>
        /// <param name="value">命名空间 URI，可为空串。</param>
        void SetNamespace(const String& value) { nameSpace = value; }

        /// <summary>获取列名匹配与表达式求值是否区分大小写。</summary>
        /// <returns>true 表示区分大小写，默认 false。</returns>
        [[nodiscard]] bool CaseSensitive() const noexcept { return caseSensitive; }
        /// <summary>设置大小写敏感性；影响列查找、筛选与排序中的标识符比较。</summary>
        /// <param name="value">true 区分大小写，false 忽略大小写。</param>
        void SetCaseSensitive(bool value) noexcept { caseSensitive = value; }

        /// <summary>返回列定义的集合视图，用于增删列。</summary>
        /// <returns>绑定到本表的 <c>DataColumnCollection</c>。</returns>
        [[nodiscard]] DataColumnCollection Columns() noexcept { return DataColumnCollection(this); }
        /// <summary>返回只读的列集合视图。</summary>
        /// <returns>常量 <c>DataColumnCollection</c>。</returns>
        [[nodiscard]] const DataColumnCollection Columns() const noexcept
        {
            return DataColumnCollection(const_cast<DataTable*>(this));
        }
        /// <summary>返回本表的行集合，用于增删与遍历行。</summary>
        /// <returns>行集合引用，其生命周期与表一致。</returns>
        [[nodiscard]] DataRowCollection& Rows() noexcept { return rowCollection; }
        /// <summary>返回只读的行集合视图。</summary>
        /// <returns>常量行集合引用。</returns>
        [[nodiscard]] const DataRowCollection& Rows() const noexcept { return rowCollection; }

        /// <summary>对应 DataTable.DataSet 属性</summary>
        /// <returns>所属 <c>DataSet</c> 指针，独立表返回 null。</returns>
        [[nodiscard]] DataSet* GetDataSet() const noexcept { return dataSet; }

        /// <summary>按列名解析列序号。</summary>
        /// <param name="columnName">列名，匹配规则由 <c>CaseSensitive</c> 决定。</param>
        /// <returns>从 0 开始的列序号，找不到返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] SizeType IndexOfColumn(const String& columnName) const;

        /// <summary>主键（列序号集合）；空表示没有主键</summary>
        /// <param name="columnIndices">构成主键的列序号，须都在有效范围内，否则抛越界异常；空集合清除主键。</param>
        void SetPrimaryKey(std::initializer_list<SizeType> columnIndices);
        /// <summary>按列名设置主键，是序号重载的便捷形式。</summary>
        /// <param name="columnNames">列名序列，找不到的列抛 <c>DataException</c>；空集合清除主键。</param>
        void SetPrimaryKey(std::initializer_list<const char*> columnNames);
        /// <summary>获取当前主键的列序号列表。</summary>
        /// <returns>主键列序号的常量引用；空列表表示无主键。</returns>
        [[nodiscard]] const Collections::List<SizeType>& PrimaryKey() const noexcept { return primaryKey; }

        // ---- 行操作 --------------------------------------------------------
        /// <summary>创建一条 Detached 行（不加入表）</summary>
        /// <returns>新行指针，各列已按默认值初始化，需由 <c>Rows</c> 加入表或自行释放。</returns>
        [[nodiscard]] DataRow* NewRow();

        /// <summary>判断表中是否有处于非 Unchanged 状态的行。</summary>
        /// <returns>存在 Added / Modified / Deleted 行返回 true。</returns>
        [[nodiscard]] bool HasChanges() const;

        /// <summary>提交所有行改动：删除 Deleted 行、把其余行状态置为 Unchanged。</summary>
        void AcceptChanges();
        /// <summary>回滚所有行改动：移除 Added 行、恢复 Modified 行、复活 Deleted 行。</summary>
        void RejectChanges();

        /// <summary>移除并释放所有行，保留列定义。</summary>
        void Clear();
        /// <summary>把另一张表的行按值合并进本表，新增行状态为 Added。</summary>
        /// <param name="other">来源表，其 Deleted 行被跳过；两表列数应一致。</param>
        void Merge(const DataTable& other);

        /// <summary>复制表结构（列名、类型、约束、主键）但不复制数据行。</summary>
        /// <returns>仅含架构的空表。</returns>
        [[nodiscard]] DataTable Clone() const;
        /// <summary>复制表结构和全部数据行，所有行以 Unchanged 状态加入。</summary>
        /// <returns>结构与数据均相同的独立副本。</returns>
        [[nodiscard]] DataTable Copy() const;
        /// <summary>仅复制发生改动的行到一张同架构表中。</summary>
        /// <returns>只含 Added / Modified / Deleted 行的表；无改动时返回空架构表。</returns>
        [[nodiscard]] DataTable GetChanges() const;

        // ---- 查询 ----------------------------------------------------------
        /// <summary>返回所有未删除的行。</summary>
        /// <returns>行指针列表，Deleting 状态的行被排除。</returns>
        [[nodiscard]] Collections::List<DataRow*> Select() const;
        /// <summary>按筛选表达式与排序规则查询行，语法见文件头部说明。</summary>
        /// <param name="filter">SQL 风格筛选表达式，如 <c>Age &gt;= 18</c>；空串表示不过滤。</param>
        /// <param name="sort">排序子句，如 <c>Name ASC, Age DESC</c>；空串表示不排序。</param>
        /// <returns>满足条件的行指针列表；表达式非法时抛 <c>DataException</c>。</returns>
        [[nodiscard]] Collections::List<DataRow*> Select(const String& filter,
                                                         const String& sort = String()) const;

        template <typename TPredicate>
        /// <summary>用自定义谓词筛选未删除的行，比字符串表达式更灵活。</summary>
        /// <param name="predicate">可调用对象，接受 <c>const DataRow&amp;</c> 返回 bool。</param>
        /// <returns>使谓词为 true 的行指针列表。</returns>
        [[nodiscard]] Collections::List<DataRow*> SelectWhere(TPredicate predicate) const
        {
            Collections::List<DataRow*> result;
            for (SizeType i = 0; i < rowCollection.Count(); ++i)
            {
                DataRow* row = rowCollection.rows[i];
                if (row->state != DataRowState::Deleted && predicate(*row))
                {
                    result.PushBack(row);
                }
            }
            return result;
        }

        /// <summary>Compute("SUM(Price)", "Price &gt; 0") —— 支持 COUNT / SUM / AVG / MIN / MAX</summary>
        /// <param name="expression">聚合表达式，如 <c>COUNT(*)</c>、<c>AVG(Age)</c>；函数名不区分大小写。</param>
        /// <param name="filter">先筛选再聚合，语法同 <c>Select</c>；空串表示对所有行聚合。</param>
        /// <returns>聚合值；COUNT 返回 Int64 计数，SUM 在整数列上保持整数；无有效输入时返回 DBNull。</returns>
        /// <remarks><para>不支持的函数名或列名抛 <c>DataException</c>。</para></remarks>
        [[nodiscard]] DataValue Compute(const String& expression, const String& filter) const;

        /// <summary>返回一个绑定到本表、无筛选无排序的默认视图。</summary>
        /// <returns>新的 <c>DataView</c>，不影响表本身。</returns>
        [[nodiscard]] DataView DefaultView() const;

        /// <summary>创建基于当前行快照的只进只读读取器。</summary>
        /// <returns><c>DataTableReader</c>，其行集在构造时固定。</returns>
        [[nodiscard]] DataTableReader CreateDataReader() const;

        /// <summary>把一行加入表并检查约束</summary>
        /// <param name="row">要插入的行，须绑定到本表且列数匹配；take ownership，失败时会被释放。</param>
        /// <param name="acceptChanges">true 使新行状态为 Unchanged 并写入原始值，false 为 Added。</param>
        /// <remarks><para>会先填充自增列再校验约束；违反约束时行被删除并抛异常。</para></remarks>
        void InsertRow(DataRow* row, bool acceptChanges);

        /// <summary>从表中摘除并释放一行（供 DataRow::Delete 处理 Added 行）</summary>
        /// <param name="row">要移除的 Added 行指针。</param>
        void RemoveDetachedRow(DataRow* row);

        /// <summary>检查一行是否满足非空 / 唯一 / 主键约束；ignore 为自身（更新时跳过）</summary>
        /// <param name="row">待校验的行。</param>
        /// <param name="ignore">更新时跳过的行（通常是该行自身），可为 null。</param>
        /// <remarks><para>违反约束时分别抛 <c>NoNullAllowedException</c> 或 <c>ConstraintException</c>。</para></remarks>
        void ValidateRow(const DataRow& row, const DataRow* ignore) const;

        /// <summary>按列声明的类型转换值</summary>
        /// <param name="columnIndex">目标列序号。</param>
        /// <param name="value">待转换的值；DBNull 原样返回。</param>
        /// <returns>符合该列类型的 <c>DataValue</c>；越界或超长抛异常。</returns>
        [[nodiscard]] DataValue Coerce(SizeType columnIndex, const DataValue& value) const;

    private:
        /// <summary>设置所属 <c>DataSet</c>，由 <c>DataTableCollection.Add</c> 在登记时调用。</summary>
        /// <param name="source">所属集指针，可为 null 表示独立表。</param>
        void AttachSource(DataSet* source) noexcept { dataSet = source; }
        /// <summary>释放所有行，供析构与移动赋值复用。</summary>
        void DisposeRows() noexcept;
        /// <summary>把本表的列名、类型、约束、主键复制到目标表。</summary>
        /// <param name="target">接收架构的目标表；其原有列与主键会被追加而非替换。</param>
        void CopySchemaInto(DataTable& target) const;
        /// <summary>按当前架构克隆一行的数据（不含状态）。</summary>
        /// <param name="source">要复制的行。</param>
        /// <returns>属于本表的 Detached 新行指针，由调用方决定加入或释放。</returns>
        [[nodiscard]] DataRow* CloneRow(const DataRow& source) const;
        /// <summary>按序号取列名，供 <c>DataRelation</c> 与排序使用。</summary>
        /// <param name="index">列序号，假定已合法。</param>
        /// <returns>对应列名的常量引用。</returns>
        [[nodiscard]] const String& ColumnName(SizeType index) const;

        /// <summary>表名。</summary>
        String name;
        /// <summary>XML 命名空间。</summary>
        String nameSpace;
        /// <summary>列名匹配是否区分大小写。</summary>
        bool caseSensitive = false;
        /// <summary>列定义的有序集合。</summary>
        Collections::List<DataColumn> columns;
        DataRowCollection rowCollection{ this };
        /// <summary>主键列序号列表，空表示无主键。</summary>
        Collections::List<SizeType> primaryKey;
        /// <summary>所属数据集指针，独立表为 null。</summary>
        DataSet* dataSet = nullptr;
    };

    // ========================================================================
    //  DataTableReader
    // ========================================================================
    /// <summary>把 DataTable 当作只进只读结果集（对应 DataTableReader : DbDataReader）</summary>
    class DataTableReader : public Common::DbDataReader
    {
    public:
        /// <summary>构造读取器，并对源表取一次行快照。</summary>
        /// <param name="table">要读取的表；构造后表的变化不反映到读取器。</param>
        explicit DataTableReader(const DataTable& table) : source(&table)
        {
            rows = table.Select();
        }

        /// <summary>前进到下一行；首次调用定位到第一行。</summary>
        /// <returns>还有可读行返回 true，到达末尾返回 false。</returns>
        [[nodiscard]] bool Read() override
        {
            if (cursor + 1 >= rows.Count())
            {
                cursor = rows.Count() == 0 ? 0 : rows.Count();
                return false;
            }
            ++cursor;
            return true;
        }

        /// <summary>标记读取器已关闭；本实现不改变已有数据。</summary>
        void Close() noexcept override { closed = true; }

        /// <summary>获取当前行的列数。</summary>
        /// <returns>源表的列数。</returns>
        [[nodiscard]] SizeType FieldCount() const override { return source->columns.Count(); }
        /// <summary>按序号取列名。</summary>
        /// <param name="index">列序号。</param>
        /// <returns>对应列名；越界行为未定义。</returns>
        [[nodiscard]] String GetName(SizeType index) const override
        {
            return source->columns[index].ColumnName();
        }
        /// <summary>按列名取列序号。</summary>
        /// <param name="columnName">列名，匹配规则同 <c>DataTable.IndexOfColumn</c>。</param>
        /// <returns>列序号，找不到返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] SizeType GetOrdinal(const String& columnName) const override
        {
            return source->IndexOfColumn(columnName);
        }
        /// <summary>取当前行指定列的值。</summary>
        /// <param name="index">列序号，须在 <c>FieldCount()</c> 范围内且已 <c>Read</c> 到有效行。</param>
        /// <returns>该单元格的 <c>DataValue</c>。</returns>
        [[nodiscard]] DataValue GetValue(SizeType index) const override
        {
            return rows[cursor]->operator[](index);
        }
        /// <summary>判断当前行某列是否为 DBNull。</summary>
        /// <param name="index">列序号。</param>
        /// <returns>为 DBNull 返回 true。</returns>
        [[nodiscard]] bool IsDBNull(SizeType index) const override { return rows[cursor]->IsNull(index); }
        /// <summary>本读取器不支持嵌套结果集。</summary>
        /// <returns>恒为 0。</returns>
        [[nodiscard]] SizeType Depth() const noexcept override { return 0; }
        /// <summary>判断快照中是否至少有一行。</summary>
        /// <returns>行集非空返回 true。</returns>
        [[nodiscard]] bool HasRows() const noexcept override { return !rows.IsEmpty(); }

    private:
        /// <summary>源表指针，仅用于读取列定义。</summary>
        const DataTable* source = nullptr;
        /// <summary>构造时取得的行快照。</summary>
        Collections::List<DataRow*> rows;
        /// <summary>当前行下标，初值为 -1 表示尚未读取。</summary>
        SizeType cursor = static_cast<SizeType>(-1);
    };

    // ========================================================================
    //  DataView
    // ========================================================================
    /// <summary>类型 <c>DataView</c>：职责与用法见下列公开成员。</summary>
    class DataView
    {
    public:
        /// <summary>构造未绑定表的空视图。</summary>
        DataView() = default;
        /// <summary>构造绑定到指定表的视图。</summary>
        /// <param name="table">底层数据表；视图通过筛选与排序展现其行的子集。</param>
        explicit DataView(DataTable& table) : source(&table) {}

        /// <summary>获取视图绑定的表。</summary>
        /// <returns>源表指针，未绑定时为 null。</returns>
        [[nodiscard]] DataTable* Table() const noexcept { return source; }
        /// <summary>重新绑定到底层表并使缓存失效。</summary>
        /// <param name="table">新的源表，可为 null 表示清空视图。</param>
        void SetTable(DataTable* table)
        {
            source = table;
            dirty = true;
        }

        /// <summary>获取当前排序表达式。</summary>
        /// <returns>排序子句，如 <c>Name ASC, Age DESC</c>；空串表示不排序。</returns>
        [[nodiscard]] const String& Sort() const noexcept { return sortExpression; }
        /// <summary>设置排序表达式并使缓存失效，下次访问时重算。</summary>
        /// <param name="value">排序子句；空串取消排序。</param>
        void SetSort(const String& value)
        {
            sortExpression = value;
            dirty = true;
        }

        /// <summary>获取当前行筛选表达式。</summary>
        /// <returns>筛选表达式，空串表示不过滤。</returns>
        [[nodiscard]] const String& RowFilter() const noexcept { return filterExpression; }
        /// <summary>设置筛选表达式并使缓存失效。</summary>
        /// <param name="value">SQL 风格筛选表达式；空串取消过滤。</param>
        void SetRowFilter(const String& value)
        {
            filterExpression = value;
            dirty = true;
        }

        /// <summary>获取当前视图中的行数，必要时先刷新缓存。</summary>
        /// <returns>经筛选后可见的行数。</returns>
        [[nodiscard]] SizeType Count()
        {
            Refresh();
            return view.Count();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        DataRow& operator[](SizeType index)
        {
            Refresh();
            return *view[index];
        }

        /// <summary>按当前筛选与排序重新生成可见行缓存；缓存未失效时不重复计算。</summary>
        void Refresh();
        /// <summary>标记缓存已失效，使下次访问时强制刷新。</summary>
        void Invalidate() noexcept { dirty = true; }

        /// <summary>把当前可见行导出为独立的新表（含架构）。</summary>
        /// <param name="tableName">新表名，默认 <c>"Table"</c>。</param>
        /// <returns>包含视图行且状态均为 Unchanged 的表。</returns>
        [[nodiscard]] DataTable ToTable(const String& tableName = String("Table")) const;

    private:
        /// <summary>底层数据表指针。</summary>
        DataTable* source = nullptr;
        /// <summary>排序表达式。</summary>
        String sortExpression;
        /// <summary>行筛选表达式。</summary>
        String filterExpression;
        /// <summary>最近一次刷新得到的可见行缓存。</summary>
        Collections::List<DataRow*> view;
        /// <summary>缓存是否需要重算，初次为 true。</summary>
        bool dirty = true;
    };

    // ========================================================================
    //  DataRelation
    // ========================================================================
    /// <summary>类型 <c>DataRelation</c>：职责与用法见下列公开成员。</summary>
    class DataRelation
    {
        friend class DataSet;

    public:
        /// <summary>默认构造一个未关联任何表的空关系；使用前需由 <c>DataSet.AddRelation</c> 初始化。</summary>
        DataRelation() = default;

        /// <summary>构造 <c>DataRelation</c>：按参数初始化实例。</summary>
        /// <param name="relationName">输入参数 <c>relationName</c>。</param>
        /// <param name="parentTable">输入参数 <c>parentTable</c>。</param>
        /// <param name="parentColumn">输入参数 <c>parentColumn</c>。</param>
        /// <param name="childTable">输入参数 <c>childTable</c>。</param>
        /// <param name="childColumn">输入参数 <c>childColumn</c>。</param>
        DataRelation(const String& relationName, DataTable& parentTable, const String& parentColumn,
                     DataTable& childTable, const String& childColumn)
            : name(relationName)
            , parent(&parentTable)
            , child(&childTable)
            , parentColumnIndex(parentTable.IndexOfColumn(parentColumn))
            , childColumnIndex(childTable.IndexOfColumn(childColumn))
        {
            if (parentColumnIndex == InvalidIndex || childColumnIndex == InvalidIndex)
            {
                Runtime::ThrowHelper::Throw<DataException>(String("DataRelation: column not found"));
            }
        }

        /// <summary>获取关系名称。</summary>
        /// <returns>构造时传入的关系名。</returns>
        [[nodiscard]] const String& RelationName() const noexcept { return name; }
        /// <summary>获取关系中的父表。</summary>
        /// <returns>父表指针。</returns>
        [[nodiscard]] DataTable* ParentTable() const noexcept { return parent; }
        /// <summary>获取关系中的子表。</summary>
        /// <returns>子表指针。</returns>
        [[nodiscard]] DataTable* ChildTable() const noexcept { return child; }
        /// <summary>获取父表关联列的序号。</summary>
        /// <returns>父列序号；默认构造时为 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] SizeType ParentColumnIndex() const noexcept { return parentColumnIndex; }
        /// <summary>获取子表关联列的序号。</summary>
        /// <returns>子列序号；默认构造时为 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] SizeType ChildColumnIndex() const noexcept { return childColumnIndex; }

        /// <summary>获取父表关联列的名称。</summary>
        /// <returns>父列名字符串。</returns>
        [[nodiscard]] String ParentColumnName() const
        {
            return parent->ColumnName(parentColumnIndex);
        }

        /// <summary>获取子表关联列的名称。</summary>
        /// <returns>子列名字符串。</returns>
        [[nodiscard]] String ChildColumnName() const
        {
            return child->ColumnName(childColumnIndex);
        }

        /// <summary>取父行对应的全部子行（不含已删除行）</summary>
        /// <param name="parentRow">父表中的行，其父列值作为匹配键。</param>
        /// <returns>子表中关联列值相等的行列表；按 <c>DataValue</c> 相等比较。</returns>
        [[nodiscard]] Collections::List<DataRow*> GetChildRows(const DataRow& parentRow) const
        {
            Collections::List<DataRow*> result;
            const DataValue key = parentRow[parentColumnIndex];
            for (SizeType i = 0; i < child->rowCollection.Count(); ++i)
            {
                DataRow* row = child->rowCollection.rows[i];
                if (row->state == DataRowState::Deleted)
                {
                    continue;
                }
                if (row->values[childColumnIndex] == key)
                {
                    result.PushBack(row);
                }
            }
            return result;
        }

        /// <summary>取子行对应的父行（找不到返回 nullptr）</summary>
        /// <param name="childRow">子表中的行，其子列值作为匹配键。</param>
        /// <returns>首个关联列值相等的父行，未找到返回 null。</returns>
        [[nodiscard]] DataRow* GetParentRow(const DataRow& childRow) const
        {
            const DataValue key = childRow[childColumnIndex];
            for (SizeType i = 0; i < parent->rowCollection.Count(); ++i)
            {
                DataRow* row = parent->rowCollection.rows[i];
                if (row->state == DataRowState::Deleted)
                {
                    continue;
                }
                if (row->values[parentColumnIndex] == key)
                {
                    return row;
                }
            }
            return nullptr;
        }

    private:
        /// <summary>关系名称。</summary>
        String name;
        /// <summary>父表指针。</summary>
        DataTable* parent = nullptr;
        /// <summary>子表指针。</summary>
        DataTable* child = nullptr;
        /// <summary>父表关联列序号。</summary>
        SizeType parentColumnIndex = InvalidIndex;
        /// <summary>子表关联列序号。</summary>
        SizeType childColumnIndex = InvalidIndex;
    };

    // ========================================================================
    //  DataSet
    // ========================================================================
    /// <summary>类型 <c>DataTableCollection</c>：职责与用法见下列公开成员。</summary>
    class DataTableCollection
    {
    public:
        /// <summary>构造绑定到指定数据集的表集合；由 <c>DataSet.Tables()</c> 返回。</summary>
        /// <param name="ownerSet">所属数据集指针，不能为空。</param>
        explicit DataTableCollection(DataSet* ownerSet) noexcept : owner(ownerSet) {}

        /// <summary>获取数据集中表的数目。</summary>
        /// <returns>表数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        DataTable& operator[](SizeType index);
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const DataTable& operator[](SizeType index) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="tableName">输入参数 <c>tableName</c>。</param>
        /// <returns>操作结果。</returns>
        DataTable& operator[](const String& tableName);
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="tableName">输入参数 <c>tableName</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const DataTable& operator[](const String& tableName) const;

        /// <summary>按名称新建并加入一张空表；重名抛 <c>DuplicateNameException</c>。</summary>
        /// <param name="tableName">表名，默认 <c>"Table"</c>。</param>
        /// <returns>新表的引用。</returns>
        DataTable& Add(const String& tableName = String("Table"));
        /// <summary>移动加入一张已构造的表；重名抛 <c>DuplicateNameException</c>。</summary>
        /// <param name="table">要接管的表，移动后原对象不再持有数据。</param>
        /// <returns>加入后表的引用。</returns>
        DataTable& Add(DataTable&& table);

        /// <summary>判断是否存在指定名称的表。</summary>
        /// <param name="tableName">表名，区分大小写比较。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const String& tableName) const;
        /// <summary>按名称查找表。</summary>
        /// <param name="tableName">表名。</param>
        /// <returns>表指针，找不到返回 null。</returns>
        [[nodiscard]] DataTable* Find(const String& tableName) const;

        /// <summary>按名称移除并释放一张表。</summary>
        /// <param name="tableName">表名，不存在时不做任何操作。</param>
        void Remove(const String& tableName);
        /// <summary>移除并释放所有表。</summary>
        void Clear();

    private:
        /// <summary>所属数据集指针。</summary>
        DataSet* owner = nullptr;
    };

    /// <summary>类型 <c>DataSet</c>：职责与用法见下列公开成员。</summary>
    class DataSet
    {
        friend class DataTableCollection;
        friend class DataTable;

    public:
        /// <summary>构造没有名称、没有表的数据集。</summary>
        DataSet() = default;
        /// <summary>构造带名称的数据集。</summary>
        /// <param name="dataSetName">数据集名称，可为空串。</param>
        explicit DataSet(const String& dataSetName) : name(dataSetName) {}
        /// <summary>析构时释放其中所有表。</summary>
        ~DataSet();

        /// <summary>构造 <c>DataSet</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DataSet&amp;</c>。</param>
        DataSet(const DataSet&) = delete;
        /// <summary>禁止拷贝赋值：表含指回数据集的指针，只提供移动语义。</summary>
        DataSet& operator=(const DataSet&) = delete;
        /// <summary>移动构造，接管来源的表与关系并重设其归属。</summary>
        /// <param name="other">被移动的数据集，移动后不再持有表。</param>
        DataSet(DataSet&& other) noexcept;
        /// <summary>移动赋值，先释放本数据集的表再接管来源表。</summary>
        /// <param name="other">被移动的数据集，自赋值时无操作。</param>
        DataSet& operator=(DataSet&& other) noexcept;

        /// <summary>获取数据集名称。</summary>
        /// <returns>名称字符串，默认空串。</returns>
        [[nodiscard]] const String& DataSetName() const noexcept { return name; }
        /// <summary>设置数据集名称。</summary>
        /// <param name="value">新名称，可为空串。</param>
        void SetDataSetName(const String& value) { name = value; }

        /// <summary>返回表集合视图，用于增删表。</summary>
        /// <returns>绑定到本数据集的 <c>DataTableCollection</c>。</returns>
        [[nodiscard]] DataTableCollection Tables() noexcept { return DataTableCollection(this); }
        /// <summary>返回只读的表集合视图。</summary>
        /// <returns>常量 <c>DataTableCollection</c>。</returns>
        [[nodiscard]] const DataTableCollection Tables() const noexcept
        {
            return DataTableCollection(const_cast<DataSet*>(this));
        }

        /// <summary>获取父子关系列表，由 <c>AddRelation</c> 添加。</summary>
        /// <returns>关系列表的可变引用。</returns>
        [[nodiscard]] Collections::List<DataRelation>& Relations() noexcept { return relations; }
        /// <summary>获取关系列表的只读引用。</summary>
        /// <returns>常量关系列表。</returns>
        [[nodiscard]] const Collections::List<DataRelation>& Relations() const noexcept
        {
            return relations;
        }

        /// <summary>函数 <c>AddRelation</c>：按参数完成对应操作。</summary>
        /// <param name="relationName">输入参数 <c>relationName</c>。</param>
        /// <param name="parentTableName">输入参数 <c>parentTableName</c>。</param>
        /// <param name="parentColumnName">输入参数 <c>parentColumnName</c>。</param>
        /// <param name="childTableName">输入参数 <c>childTableName</c>。</param>
        /// <param name="childColumnName">输入参数 <c>childColumnName</c>。</param>
        /// <returns>操作结果。</returns>
        DataRelation& AddRelation(const String& relationName,
                                  const String& parentTableName, const String& parentColumnName,
                                  const String& childTableName, const String& childColumnName);

        /// <summary>对数据集中所有表提交改动。</summary>
        void AcceptChanges();
        /// <summary>回滚数据集中所有表的改动。</summary>
        void RejectChanges();
        /// <summary>清空数据集中所有表的数据行，保留表结构。</summary>
        void Clear();

        /// <summary>判断数据集中是否有任何表存在未提交改动。</summary>
        /// <returns>任一表 <c>HasChanges()</c> 为真返回 true。</returns>
        [[nodiscard]] bool HasChanges() const;

        /// <summary>复制数据集结构（各表架构与名称），不复制行数据。</summary>
        /// <returns>仅含架构的数据集副本。</returns>
        [[nodiscard]] DataSet Clone() const;
        /// <summary>复制数据集结构及所有表数据。</summary>
        /// <returns>结构与数据均相同的独立副本。</returns>
        [[nodiscard]] DataSet Copy() const;

    private:
        /// <summary>按名称查找表。</summary>
        /// <param name="tableName">表名，区分大小写比较。</param>
        /// <returns>表指针，找不到返回 null。</returns>
        [[nodiscard]] DataTable* FindTable(const String& tableName) const;

        /// <summary>数据集名称。</summary>
        String name;
        /// <summary>表指针数组，由本数据集通过 new/delete 管理。</summary>
        Collections::List<DataTable*> tables;
        /// <summary>父子关系列表。</summary>
        Collections::List<DataRelation> relations;
    };

    /// <summary>函数 <c>Ordinal</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline SizeType DataColumn::Ordinal() const noexcept
    {
        if (table == nullptr)
        {
            return InvalidIndex;
        }
        return table->IndexOfColumn(columnName);
    }

    // ========================================================================
    //  实现：DataRow / DataRowCollection
    // ========================================================================
    /// <summary>函数 <c>RequireColumn</c>：按参数完成对应操作。</summary>
    /// <param name="columnName">输入参数 <c>columnName</c>。</param>
    /// <returns>操作结果。</returns>
    inline SizeType DataRow::RequireColumn(const String& columnName) const
    {
        if (owner == nullptr)
        {
            Runtime::ThrowHelper::Throw<RowNotInTableException>(String("Row is not attached to a table."));
        }
        const SizeType index = owner->IndexOfColumn(columnName);
        if (index == InvalidIndex)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Column not found: ") + columnName);
        }
        return index;
    }

    /// <summary>函数 <c>SetValue</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataRow::SetValue(SizeType index, const DataValue& value)
    {
        EnsureAccessible();
        if (owner == nullptr || index >= values.Count())
        {
            Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
        }
        const DataColumn& column = owner->columns[index];
        if (column.ReadOnly() && state != DataRowState::Detached)
        {
            Runtime::ThrowHelper::Throw<ReadOnlyException>(
                String("Column is read-only: ") + column.ColumnName());
        }

        const DataValue previous = values[index];
        values[index] = owner->Coerce(index, value);
        try
        {
            owner->ValidateRow(*this, this);
        }
        catch (...)
        {
            values[index] = previous;
            throw;
        }

        if (state == DataRowState::Unchanged || state == DataRowState::Modified)
        {
            if (!hasOriginal)
            {
                originalValues = values;
                hasOriginal = true;
            }
            state = DataRowState::Modified;
        }
    }

    /// <summary>函数 <c>AcceptChanges</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataRow::AcceptChanges()
    {
        if (state == DataRowState::Deleted || state == DataRowState::Detached)
        {
            return;
        }
        originalValues = values;
        hasOriginal = true;
        state = DataRowState::Unchanged;
    }

    /// <summary>函数 <c>RejectChanges</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataRow::RejectChanges()
    {
        if (state == DataRowState::Deleted)
        {
            state = DataRowState::Unchanged;
            return;
        }
        if (state == DataRowState::Modified && hasOriginal)
        {
            values = originalValues;
            state = DataRowState::Unchanged;
        }
    }

    /// <summary>函数 <c>Delete</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataRow::Delete()
    {
        if (owner == nullptr)
        {
            return;
        }
        // Added 行没有落库，直接移除；其余行先打上 Deleted 标记，等 AcceptChanges 时清理
        if (state == DataRowState::Added)
        {
            DataTable* table = owner;
            state = DataRowState::Detached;
            table->RemoveDetachedRow(this);
            return;
        }
        if (state == DataRowState::Unchanged || state == DataRowState::Modified)
        {
            state = DataRowState::Deleted;
        }
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataRow& DataRowCollection::operator[](SizeType index)
    {
        if (index >= rows.Count())
        {
            Runtime::ThrowHelpers::ThrowIndexOutOfRange();
        }
        return *rows[index];
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline const DataRow& DataRowCollection::operator[](SizeType index) const
    {
        if (index >= rows.Count())
        {
            Runtime::ThrowHelpers::ThrowIndexOutOfRange();
        }
        return *rows[index];
    }

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="values">输入参数 <c>values</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataRow& DataRowCollection::Add(std::initializer_list<DataValue> values)
    {
        Collections::List<DataValue> items(values.begin(), values.begin() + values.size());
        return Add(items);
    }

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="values">输入参数 <c>values</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataRow& DataRowCollection::Add(const Collections::List<DataValue>& values)
    {
        DataRow* row = owner->NewRow();
        const SizeType count = values.Count();
        const SizeType columnCount = row->values.Count();
        for (SizeType i = 0; i < count && i < columnCount; ++i)
        {
            if (!values[i].IsNull())
            {
                row->values[i] = owner->Coerce(i, values[i]);
            }
        }
        owner->InsertRow(row, false);
        return *row;
    }

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataRow& DataRowCollection::Add()
    {
        DataRow* row = owner->NewRow();
        owner->InsertRow(row, false);
        return *row;
    }

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="row">输入参数 <c>row</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataRowCollection::Add(DataRow& row)
    {
        ImportRow(row);
    }

    /// <summary>函数 <c>ImportRow</c>：按参数完成对应操作。</summary>
    /// <param name="row">输入参数 <c>row</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataRowCollection::ImportRow(const DataRow& row)
    {
        DataRow* copy = owner->NewRow();
        const SizeType count = row.values.Count();
        for (SizeType i = 0; i < count && i < copy->values.Count(); ++i)
        {
            copy->values[i] = owner->Coerce(i, row.values[i]);
        }
        owner->InsertRow(copy, false);
    }

    /// <summary>函数 <c>Remove</c>：按参数完成对应操作。</summary>
    /// <param name="row">输入参数 <c>row</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataRowCollection::Remove(DataRow& row)
    {
        for (SizeType i = 0; i < rows.Count(); ++i)
        {
            if (rows[i] == &row)
            {
                // 先摘掉回指，再释放对象（避免在 delete 之后访问 row 的成员）
                row.owner = nullptr;
                delete rows[i];
                rows.RemoveAt(static_cast<Int32>(i));
                return;
            }
        }
        Runtime::ThrowHelper::Throw<RowNotInTableException>(String("Row does not belong to this table."));
    }

    /// <summary>函数 <c>RemoveAt</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataRowCollection::RemoveAt(SizeType index)
    {
        if (index >= rows.Count())
        {
            Runtime::ThrowHelpers::ThrowIndexOutOfRange();
        }
        delete rows[index];
        rows.RemoveAt(static_cast<Int32>(index));
    }

    /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataRowCollection::Clear()
    {
        for (SizeType i = 0; i < rows.Count(); ++i)
        {
            delete rows[i];
        }
        rows.Clear();
    }

    /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
    /// <param name="row">输入参数 <c>row</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool DataRowCollection::Contains(DataRow* row) const
    {
        for (SizeType i = 0; i < rows.Count(); ++i)
        {
            if (rows[i] == row)
            {
                return true;
            }
        }
        return false;
    }

    /// <summary>函数 <c>Find</c>：按参数完成对应操作。</summary>
    /// <param name="key">输入参数 <c>key</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataRow* DataRowCollection::Find(const DataValue& key)
    {
        if (owner->primaryKey.IsEmpty())
        {
            return nullptr;
        }
        const SizeType columnIndex = owner->primaryKey[0];
        for (SizeType i = 0; i < rows.Count(); ++i)
        {
            if (rows[i]->state == DataRowState::Deleted)
            {
                continue;
            }
            if (rows[i]->values[columnIndex] == key)
            {
                return rows[i];
            }
        }
        return nullptr;
    }

    // ========================================================================
    //  实现：DataColumnCollection
    // ========================================================================
    /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline SizeType DataColumnCollection::Count() const noexcept { return owner->columns.Count(); }
    /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline bool DataColumnCollection::IsEmpty() const noexcept { return owner->columns.IsEmpty(); }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataColumn& DataColumnCollection::operator[](SizeType index)
    {
        if (index >= owner->columns.Count())
        {
            Runtime::ThrowHelpers::ThrowIndexOutOfRange();
        }
        return owner->columns[index];
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline const DataColumn& DataColumnCollection::operator[](SizeType index) const
    {
        if (index >= owner->columns.Count())
        {
            Runtime::ThrowHelpers::ThrowIndexOutOfRange();
        }
        return owner->columns[index];
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataColumn& DataColumnCollection::operator[](const String& name)
    {
        const SizeType index = owner->IndexOfColumn(name);
        if (index == InvalidIndex)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Column not found: ") + name);
        }
        return owner->columns[index];
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <returns>操作结果。</returns>
    inline const DataColumn& DataColumnCollection::operator[](const String& name) const
    {
        const SizeType index = owner->IndexOfColumn(name);
        if (index == InvalidIndex)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Column not found: ") + name);
        }
        return owner->columns[index];
    }

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <param name="type">输入参数 <c>type</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataColumn& DataColumnCollection::Add(const String& name, DataType type)
    {
        return Add(DataColumn(name, type));
    }

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <param name="type">输入参数 <c>type</c>。</param>
    /// <param name="defaultValue">输入参数 <c>defaultValue</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataColumn& DataColumnCollection::Add(const String& name, DataType type,
                                                const DataValue& defaultValue)
    {
        return Add(DataColumn(name, type, defaultValue));
    }

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="column">输入参数 <c>column</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataColumn& DataColumnCollection::Add(const DataColumn& column)
    {
        if (owner->IndexOfColumn(column.ColumnName()) != InvalidIndex)
        {
            Runtime::ThrowHelper::Throw<DuplicateNameException>(String("A column named '") + column.ColumnName() +
                                         String("' already belongs to this table."));
        }
        DataColumn copy = column;
        copy.table = owner;
        owner->columns.PushBack(std::move(copy));
        return owner->columns[owner->columns.Count() - 1];
    }

    /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool DataColumnCollection::Contains(const String& name) const
    {
        return owner->IndexOfColumn(name) != InvalidIndex;
    }

    /// <summary>函数 <c>Find</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataColumn* DataColumnCollection::Find(const String& name) const
    {
        const SizeType index = owner->IndexOfColumn(name);
        return index == InvalidIndex ? nullptr : &owner->columns[index];
    }

    /// <summary>函数 <c>IndexOf</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <returns>操作结果。</returns>
    inline SizeType DataColumnCollection::IndexOf(const String& name) const
    {
        return owner->IndexOfColumn(name);
    }

    /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataColumnCollection::Clear()
    {
        owner->columns.Clear();
        owner->primaryKey.Clear();
    }

    /// <summary>函数 <c>RemoveAt</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataColumnCollection::RemoveAt(SizeType index)
    {
        if (index >= owner->columns.Count())
        {
            Runtime::ThrowHelpers::ThrowIndexOutOfRange();
        }
        owner->columns.RemoveAt(static_cast<Int32>(index));
        // 主键列序号需要跟着调整
        for (SizeType i = 0; i < owner->primaryKey.Count();)
        {
            if (owner->primaryKey[i] == index)
            {
                owner->primaryKey.RemoveAt(static_cast<Int32>(i));
            }
            else
            {
                if (owner->primaryKey[i] > index)
                {
                    --owner->primaryKey[i];
                }
                ++i;
            }
        }
        // 每行的单元格同步删除
        for (SizeType r = 0; r < owner->rowCollection.Count(); ++r)
        {
            DataRow* row = owner->rowCollection.rows[r];
            if (index < row->values.Count())
            {
                row->values.RemoveAt(static_cast<Int32>(index));
            }
            if (index < row->originalValues.Count())
            {
                row->originalValues.RemoveAt(static_cast<Int32>(index));
            }
        }
    }

    /// <summary>函数 <c>Remove</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataColumnCollection::Remove(const String& name)
    {
        const SizeType index = owner->IndexOfColumn(name);
        if (index == InvalidIndex)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Column not found: ") + name);
        }
        RemoveAt(index);
    }

    /// <summary>函数 <c>Begin</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<DataColumn>::Iterator DataColumnCollection::Begin()
    {
        return owner->columns.Begin();
    }

    /// <summary>函数 <c>End</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<DataColumn>::Iterator DataColumnCollection::End()
    {
        return owner->columns.End();
    }

    /// <summary>函数 <c>Begin</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<DataColumn>::ConstIterator DataColumnCollection::Begin() const
    {
        return owner->columns.Begin();
    }

    /// <summary>函数 <c>End</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<DataColumn>::ConstIterator DataColumnCollection::End() const
    {
        return owner->columns.End();
    }

    // ========================================================================
    //  实现：DataTable
    // ========================================================================
    /// <summary>函数 <c>~DataTable</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataTable::~DataTable()
    {
        DisposeRows();
    }

    /// <summary>函数 <c>DisposeRows</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataTable::DisposeRows() noexcept
    {
        rowCollection.Clear();
    }

    /// <summary>函数 <c>DataTable</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataTable::DataTable(DataTable&& other) noexcept
        : name(std::move(other.name))
        , nameSpace(std::move(other.nameSpace))
        , caseSensitive(other.caseSensitive)
        , columns(std::move(other.columns))
        , rowCollection(this)
        , primaryKey(std::move(other.primaryKey))
        , dataSet(nullptr)
    {
        // 搬迁行指针与列回指
        for (SizeType i = 0; i < other.rowCollection.rows.Count(); ++i)
        {
            rowCollection.rows.PushBack(other.rowCollection.rows[i]);
            other.rowCollection.rows[i] = nullptr;
        }
        other.rowCollection.rows.Clear();
        for (SizeType i = 0; i < columns.Count(); ++i)
        {
            columns[i].table = this;
        }
        for (SizeType i = 0; i < rowCollection.rows.Count(); ++i)
        {
            rowCollection.rows[i]->owner = this;
        }
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataTable& DataTable::operator=(DataTable&& other) noexcept
    {
        if (this != &other)
        {
            DisposeRows();
            columns.Clear();
            name = std::move(other.name);
            nameSpace = std::move(other.nameSpace);
            caseSensitive = other.caseSensitive;
            columns = std::move(other.columns);
            primaryKey = std::move(other.primaryKey);
            for (SizeType i = 0; i < other.rowCollection.rows.Count(); ++i)
            {
                rowCollection.rows.PushBack(other.rowCollection.rows[i]);
                other.rowCollection.rows[i] = nullptr;
            }
            other.rowCollection.rows.Clear();
            for (SizeType i = 0; i < columns.Count(); ++i)
            {
                columns[i].table = this;
            }
            for (SizeType i = 0; i < rowCollection.rows.Count(); ++i)
            {
                rowCollection.rows[i]->owner = this;
            }
        }
        return *this;
    }

    /// <summary>函数 <c>IndexOfColumn</c>：按参数完成对应操作。</summary>
    /// <param name="columnName">输入参数 <c>columnName</c>。</param>
    /// <returns>操作结果。</returns>
    inline SizeType DataTable::IndexOfColumn(const String& columnName) const
    {
        const bool ignoreCase = !caseSensitive;
        for (SizeType i = 0; i < columns.Count(); ++i)
        {
            const String& candidate = columns[i].ColumnName();
            if (ignoreCase)
            {
                if (Implementation::IdentifierEquals(candidate, columnName, true))
                {
                    return i;
                }
            }
            else if (candidate.CompareTo(columnName) == 0)
            {
                return i;
            }
        }
        return InvalidIndex;
    }

    /// <summary>函数 <c>ColumnName</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline const String& DataTable::ColumnName(SizeType index) const
    {
        return columns[index].ColumnName();
    }

    /// <summary>函数 <c>SetPrimaryKey</c>：按参数完成对应操作。</summary>
    /// <param name="columnIndices">输入参数 <c>columnIndices</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataTable::SetPrimaryKey(std::initializer_list<SizeType> columnIndices)
    {
        primaryKey.Clear();
        for (SizeType index : columnIndices)
        {
            if (index >= columns.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("columnIndices");
            }
            primaryKey.PushBack(index);
        }
    }

    /// <summary>函数 <c>SetPrimaryKey</c>：按参数完成对应操作。</summary>
    /// <param name="columnNames">输入参数 <c>columnNames</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataTable::SetPrimaryKey(std::initializer_list<const char*> columnNames)
    {
        primaryKey.Clear();
        for (const char* columnName : columnNames)
        {
            const SizeType index = IndexOfColumn(String(columnName));
            if (index == InvalidIndex)
            {
                Runtime::ThrowHelper::Throw<DataException>(String("Primary key column not found: ") + String(columnName));
            }
            primaryKey.PushBack(index);
        }
    }

    /// <summary>函数 <c>NewRow</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataRow* DataTable::NewRow()
    {
        DataRow* row = new DataRow(this);
        row->values.Reserve(columns.Count());
        for (SizeType i = 0; i < columns.Count(); ++i)
        {
            row->values.PushBack(columns[i].DefaultValue());
        }
        row->state = DataRowState::Detached;
        return row;
    }

    /// <summary>函数 <c>ValidateRow</c>：按参数完成对应操作。</summary>
    /// <param name="row">输入参数 <c>row</c>。</param>
    /// <param name="ignore">输入参数 <c>ignore</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataTable::ValidateRow(const DataRow& row, const DataRow* ignore) const
    {
        for (SizeType i = 0; i < columns.Count(); ++i)
        {
            if (i >= row.values.Count())
            {
                break;
            }
            if (!columns[i].AllowDBNull() && row.values[i].IsNull())
            {
                Runtime::ThrowHelper::Throw<NoNullAllowedException>(String("Column '") + columns[i].ColumnName() +
                                             String("' does not allow null values."));
            }
        }

        // 唯一约束
        for (SizeType c = 0; c < columns.Count(); ++c)
        {
            if (!columns[c].Unique())
            {
                continue;
            }
            const DataValue& key = row.values[c];
            if (key.IsNull())
            {
                continue;
            }
            for (SizeType r = 0; r < rowCollection.rows.Count(); ++r)
            {
                const DataRow* other = rowCollection.rows[r];
                if (other == ignore || other == &row || other->state == DataRowState::Deleted)
                {
                    continue;
                }
                if (other->values[c] == key)
                {
                    Runtime::ThrowHelper::Throw<ConstraintException>(String("Column '") + columns[c].ColumnName() +
                                              String("' is unique; duplicate value: ") + key.AsString());
                }
            }
        }

        // 主键约束
        if (!primaryKey.IsEmpty())
        {
            for (SizeType r = 0; r < rowCollection.rows.Count(); ++r)
            {
                const DataRow* other = rowCollection.rows[r];
                if (other == ignore || other == &row || other->state == DataRowState::Deleted)
                {
                    continue;
                }
                bool same = true;
                for (SizeType k = 0; k < primaryKey.Count(); ++k)
                {
                    const SizeType c = primaryKey[k];
                    if (!(other->values[c] == row.values[c]))
                    {
                        same = false;
                        break;
                    }
                }
                if (same)
                {
                    Runtime::ThrowHelper::Throw<ConstraintException>(String("Primary key violation on table '") + name + String("'."));
                }
            }
        }
    }

    /// <summary>函数 <c>Coerce</c>：按参数完成对应操作。</summary>
    /// <param name="columnIndex">输入参数 <c>columnIndex</c>。</param>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataValue DataTable::Coerce(SizeType columnIndex, const DataValue& value) const
    {
        const DataColumn& column = columns[columnIndex];
        if (value.IsNull())
        {
            return value;
        }
        switch (column.Type())
        {
        case DataType::Object:
            return value;
        case DataType::Text:
        {
            String text = value.AsString();
            if (column.MaxLength() > 0 && text.Length() > column.MaxLength())
            {
                Runtime::ThrowHelper::Throw<ConstraintException>(String("Value exceeds MaxLength of column '") +
                                          column.ColumnName() + String("'."));
            }
            return DataValue(std::move(text));
        }
        case DataType::Boolean:
            return DataValue(value.AsBoolean());
        case DataType::Int16:
        {
            const Int64 number = value.AsInt64();
            if (number < NumericLimits::MinValue<Int16>() || number > NumericLimits::MaxValue<Int16>())
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return DataValue(static_cast<Int16>(number));
        }
        case DataType::Int32:
        {
            const Int64 number = value.AsInt64();
            if (number < NumericLimits::MinValue<Int32>() || number > NumericLimits::MaxValue<Int32>())
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return DataValue(static_cast<Int32>(number));
        }
        case DataType::Int64:
            return DataValue(value.AsInt64());
        case DataType::UInt32:
        {
            const Int64 number = value.AsInt64();
            if (number < 0 || number > static_cast<Int64>(NumericLimits::MaxValue<UInt32>()))
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return DataValue(static_cast<UInt32>(number));
        }
        case DataType::UInt64:
        {
            const Int64 number = value.AsInt64();
            if (number < 0)
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return DataValue(number);
        }
        case DataType::Single:
        case DataType::Double:
        case DataType::Decimal:
            return DataValue(value.AsDouble());
        case DataType::DateTime:
            return DataValue(value.AsDateTime());
        }
        return value;
    }

    /// <summary>函数 <c>RemoveDetachedRow</c>：按参数完成对应操作。</summary>
    /// <param name="row">输入参数 <c>row</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataTable::RemoveDetachedRow(DataRow* row)
    {
        for (SizeType i = 0; i < rowCollection.rows.Count(); ++i)
        {
            if (rowCollection.rows[i] == row)
            {
                rowCollection.rows.RemoveAt(static_cast<Int32>(i));
                row->owner = nullptr;
                delete row;
                return;
            }
        }
    }

    /// <summary>函数 <c>InsertRow</c>：按参数完成对应操作。</summary>
    /// <param name="row">输入参数 <c>row</c>。</param>
    /// <param name="acceptChanges">输入参数 <c>acceptChanges</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataTable::InsertRow(DataRow* row, bool acceptChanges)
    {
        if (row == nullptr)
        {
            Runtime::ThrowHelpers::ThrowArgumentNull("row");
        }
        if (row->owner != this)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Row belongs to another table."));
        }
        if (row->values.Count() != columns.Count())
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Row column count does not match the table."));
        }

        // 自增列补齐
        for (SizeType i = 0; i < columns.Count(); ++i)
        {
            if (!columns[i].AutoIncrement() || !row->values[i].IsNull())
            {
                continue;
            }
            Int64 next = columns[i].AutoIncrementSeed();
            for (SizeType r = 0; r < rowCollection.rows.Count(); ++r)
            {
                const DataValue& existing = rowCollection.rows[r]->values[i];
                if (!existing.IsNull() && existing.AsInt64() >= next)
                {
                    next = existing.AsInt64() + columns[i].AutoIncrementStep();
                }
            }
            row->values[i] = DataValue(next);
        }

        try
        {
            ValidateRow(*row, nullptr);
        }
        catch (...)
        {
            // 行尚未入表，失败时必须释放，避免调用方泄漏
            delete row;
            throw;
        }

        row->state = acceptChanges ? DataRowState::Unchanged : DataRowState::Added;
        if (acceptChanges)
        {
            row->originalValues = row->values;
            row->hasOriginal = true;
        }
        rowCollection.rows.PushBack(row);
    }

    /// <summary>函数 <c>HasChanges</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline bool DataTable::HasChanges() const
    {
        for (SizeType i = 0; i < rowCollection.Count(); ++i)
        {
            if (rowCollection.rows[i]->state != DataRowState::Unchanged)
            {
                return true;
            }
        }
        return false;
    }

    /// <summary>函数 <c>AcceptChanges</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataTable::AcceptChanges()
    {
        for (SizeType i = 0; i < rowCollection.rows.Count();)
        {
            DataRow* row = rowCollection.rows[i];
            if (row->state == DataRowState::Deleted)
            {
                delete row;
                rowCollection.rows.RemoveAt(static_cast<Int32>(i));
                continue;
            }
            row->AcceptChanges();
            ++i;
        }
    }

    /// <summary>函数 <c>RejectChanges</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataTable::RejectChanges()
    {
        for (SizeType i = 0; i < rowCollection.rows.Count();)
        {
            DataRow* row = rowCollection.rows[i];
            if (row->state == DataRowState::Added)
            {
                delete row;
                rowCollection.rows.RemoveAt(static_cast<Int32>(i));
                continue;
            }
            row->RejectChanges();
            ++i;
        }
    }

    /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataTable::Clear()
    {
        rowCollection.Clear();
    }

    /// <summary>函数 <c>CopySchemaInto</c>：按参数完成对应操作。</summary>
    /// <param name="target">输入参数 <c>target</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataTable::CopySchemaInto(DataTable& target) const
    {
        target.name = name;
        target.nameSpace = nameSpace;
        target.caseSensitive = caseSensitive;
        for (SizeType i = 0; i < columns.Count(); ++i)
        {
            DataColumn copy = columns[i];
            copy.table = &target;
            target.columns.PushBack(std::move(copy));
        }
        target.primaryKey = primaryKey;
    }

    /// <summary>函数 <c>Clone</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataTable DataTable::Clone() const
    {
        DataTable result;
        CopySchemaInto(result);
        return result;
    }

    /// <summary>函数 <c>CloneRow</c>：按参数完成对应操作。</summary>
    /// <param name="source">输入参数 <c>source</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataRow* DataTable::CloneRow(const DataRow& source) const
    {
        DataRow* row = const_cast<DataTable*>(this)->NewRow();
        for (SizeType i = 0; i < source.values.Count() && i < row->values.Count(); ++i)
        {
            row->values[i] = source.values[i];
        }
        return row;
    }

    /// <summary>函数 <c>Copy</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataTable DataTable::Copy() const
    {
        DataTable result = Clone();
        for (SizeType i = 0; i < rowCollection.Count(); ++i)
        {
            const DataRow* source = rowCollection.rows[i];
            DataRow* copy = result.CloneRow(*source);
            copy->state = DataRowState::Unchanged;
            copy->originalValues = copy->values;
            copy->hasOriginal = true;
            result.rowCollection.rows.PushBack(copy);
        }
        return result;
    }

    /// <summary>函数 <c>GetChanges</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataTable DataTable::GetChanges() const
    {
        DataTable result = Clone();
        for (SizeType i = 0; i < rowCollection.Count(); ++i)
        {
            const DataRow* source = rowCollection.rows[i];
            if (source->state == DataRowState::Unchanged || source->state == DataRowState::Detached)
            {
                continue;
            }
            DataRow* copy = result.CloneRow(*source);
            copy->state = source->state;
            copy->originalValues = copy->values;
            copy->hasOriginal = true;
            result.rowCollection.rows.PushBack(copy);
        }
        return result;
    }

    /// <summary>函数 <c>Merge</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataTable::Merge(const DataTable& other)
    {
        for (SizeType i = 0; i < other.rowCollection.Count(); ++i)
        {
            const DataRow* source = other.rowCollection.rows[i];
            if (source->state == DataRowState::Deleted)
            {
                continue;
            }
            DataRow* copy = CloneRow(*source);
            InsertRow(copy, false);
        }
    }

    /// <summary>函数 <c>Select</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<DataRow*> DataTable::Select() const
    {
        Collections::List<DataRow*> result;
        for (SizeType i = 0; i < rowCollection.Count(); ++i)
        {
            DataRow* row = rowCollection.rows[i];
            if (row->state != DataRowState::Deleted)
            {
                result.PushBack(row);
            }
        }
        return result;
    }

    /// <summary>函数 <c>Select</c>：按参数完成对应操作。</summary>
    /// <param name="filter">输入参数 <c>filter</c>。</param>
    /// <param name="sort">输入参数 <c>sort</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<DataRow*> DataTable::Select(const String& filter,
                                                          const String& sort) const
    {
        Implementation::RowFilterParser parser(filter, *this, caseSensitive);
        auto predicate = parser.Parse();

        Collections::List<DataRow*> result;
        for (SizeType i = 0; i < rowCollection.Count(); ++i)
        {
            DataRow* row = rowCollection.rows[i];
            if (row->state == DataRowState::Deleted)
            {
                continue;
            }
            if (predicate(*row))
            {
                result.PushBack(row);
            }
        }

        if (!sort.IsEmpty())
        {
            // 解析 "Col ASC, Other DESC"
            struct SortKey
            {
                /// <summary>参与排序的列序号。</summary>
                SizeType columnIndex;
                /// <summary>true 表示降序，false 为升序。</summary>
                bool descending;
            };
            Collections::List<SortKey> keys;
            Collections::List<String> parts = sort.Split(',');
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                String part = parts[i].Trim();
                if (part.IsEmpty())
                {
                    continue;
                }
                bool descending = false;
                Collections::List<String> words = part.Split(' ');
                Collections::List<String> tokens;
                for (SizeType w = 0; w < words.Count(); ++w)
                {
                    if (!words[w].IsEmpty())
                    {
                        tokens.PushBack(words[w]);
                    }
                }
                if (tokens.IsEmpty())
                {
                    continue;
                }
                if (tokens.Count() > 1)
                {
                    if (Implementation::IdentifierEquals(tokens[1], String("DESC"), true))
                    {
                        descending = true;
                    }
                }
                const SizeType index = IndexOfColumn(tokens[0]);
                if (index == InvalidIndex)
                {
                    Runtime::ThrowHelper::Throw<DataException>(String("Sort column not found: ") + tokens[0]);
                }
                keys.PushBack(SortKey{ index, descending });
            }

            DataRow** data = result.Data();
            std::stable_sort(data, data + result.Count(), [&keys](const DataRow* left, const DataRow* right)
            {
                for (SizeType k = 0; k < keys.Count(); ++k)
                {
                    const DataValue& a = left->values[keys[k].columnIndex];
                    const DataValue& b = right->values[keys[k].columnIndex];
                    const int comparison = a.CompareTo(b);
                    if (comparison != 0)
                    {
                        return keys[k].descending ? comparison > 0 : comparison < 0;
                    }
                }
                return false;
            });
        }

        return result;
    }

    /// <summary>函数 <c>Compute</c>：按参数完成对应操作。</summary>
    /// <param name="expression">输入参数 <c>expression</c>。</param>
    /// <param name="filter">输入参数 <c>filter</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataValue DataTable::Compute(const String& expression, const String& filter) const
    {
        const String text = expression.Trim();
        const SizeType open = text.IndexOf('(');
        const SizeType close = text.LastIndexOf(')');
        if (open == InvalidIndex || close == InvalidIndex || close < open)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Invalid aggregate expression: ") + expression);
        }
        const String function = text.SubString(0, open).Trim();
        const String columnName = text.SubString(open + 1, close - open - 1).Trim();
        const SizeType columnIndex = IndexOfColumn(columnName);
        if (columnIndex == InvalidIndex)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Aggregate column not found: ") + columnName);
        }

        Collections::List<DataRow*> rows = Select(filter);
        const bool isCount = Implementation::IdentifierEquals(function, String("COUNT"), true);
        if (isCount)
        {
            return DataValue(static_cast<Int64>(rows.Count()));
        }

        const bool isSum = Implementation::IdentifierEquals(function, String("SUM"), true);
        const bool isAvg = Implementation::IdentifierEquals(function, String("AVG"), true);
        const bool isMin = Implementation::IdentifierEquals(function, String("MIN"), true);
        const bool isMax = Implementation::IdentifierEquals(function, String("MAX"), true);
        if (!isSum && !isAvg && !isMin && !isMax)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Unsupported aggregate function: ") + function);
        }

        bool hasValue = false;
        double sum = 0.0;
        double best = 0.0;
        DataValue bestValue;
        SizeType counted = 0;
        for (SizeType i = 0; i < rows.Count(); ++i)
        {
            const DataValue& value = rows[i]->values[columnIndex];
            if (value.IsNull())
            {
                continue;
            }
            ++counted;
            if (isSum || isAvg)
            {
                sum += value.AsDouble();
                hasValue = true;
                continue;
            }
            if (!hasValue)
            {
                best = value.AsDouble();
                bestValue = value;
                hasValue = true;
                continue;
            }
            const double current = value.AsDouble();
            if ((isMin && current < best) || (isMax && current > best))
            {
                best = current;
                bestValue = value;
            }
        }

        if (!hasValue)
        {
            return DataValue();
        }
        if (isMin || isMax)
        {
            return bestValue;
        }
        if (isAvg)
        {
            if (counted == 0)
            {
                return DataValue();
            }
            return DataValue(sum / static_cast<double>(counted));
        }
        // SUM：全为整数时保持整数结果
        bool allInteger = true;
        for (SizeType i = 0; i < rows.Count(); ++i)
        {
            const DataValue& value = rows[i]->values[columnIndex];
            if (!value.IsNull() && value.Kind() != DataValueKind::Integer)
            {
                allInteger = false;
                break;
            }
        }
        if (allInteger)
        {
            return DataValue(static_cast<Int64>(sum));
        }
        return DataValue(sum);
    }

    /// <summary>函数 <c>DefaultView</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataView DataTable::DefaultView() const
    {
        return DataView(*const_cast<DataTable*>(this));
    }

    /// <summary>函数 <c>CreateDataReader</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataTableReader DataTable::CreateDataReader() const
    {
        return DataTableReader(*this);
    }

    // ========================================================================
    //  实现：DataView
    // ========================================================================
    /// <summary>函数 <c>Refresh</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataView::Refresh()
    {
        if (!dirty)
        {
            return;
        }
        view.Clear();
        if (source != nullptr)
        {
            view = source->Select(filterExpression, sortExpression);
        }
        dirty = false;
    }

    /// <summary>函数 <c>ToTable</c>：按参数完成对应操作。</summary>
    /// <param name="tableName">输入参数 <c>tableName</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataTable DataView::ToTable(const String& tableName) const
    {
        if (source == nullptr)
        {
            return DataTable(tableName);
        }
        DataTable result = source->Clone();
        result.SetTableName(tableName);
        for (SizeType i = 0; i < view.Count(); ++i)
        {
            result.Rows().ImportRow(*view[i]);
        }
        result.AcceptChanges();
        return result;
    }

    // ========================================================================
    //  实现：表达式解析器
    // ========================================================================
    /// <summary>函数 <c>Advance</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void Implementation::RowFilterParser::Advance()
    {
        currentKeyword = Keyword::None;
        while (cursor < source.Length() && (source[cursor] == ' ' || source[cursor] == '\t' ||
                                            source[cursor] == '\r' || source[cursor] == '\n'))
        {
            ++cursor;
        }
        if (cursor >= source.Length())
        {
            current.kind = TokenKind::End;
            current.text = String();
            return;
        }

        const char character = source[cursor];
        if (character == '(')
        {
            ++cursor;
            current.kind = TokenKind::LeftParen;
            current.text = String("(");
            return;
        }
        if (character == ')')
        {
            ++cursor;
            current.kind = TokenKind::RightParen;
            current.text = String(")");
            return;
        }
        if (character == '\'')
        {
            ++cursor;
            StringBuilder builder;
            while (cursor < source.Length())
            {
                const char value = source[cursor];
                if (value == '\'')
                {
                    if (cursor + 1 < source.Length() && source[cursor + 1] == '\'')
                    {
                        builder.Append('\'');
                        cursor += 2;
                        continue;
                    }
                    ++cursor;
                    current.kind = TokenKind::Text;
                    current.text = builder.ToString();
                    return;
                }
                builder.Append(value);
                ++cursor;
            }
            Fail("Unterminated string literal");
        }
        if ((character >= '0' && character <= '9') || character == '-' || character == '+' ||
            character == '.')
        {
            const SizeType start = cursor;
            ++cursor;
            while (cursor < source.Length())
            {
                const char value = source[cursor];
                if ((value >= '0' && value <= '9') || value == '.' || value == 'e' || value == 'E' ||
                    value == '-' || value == '+')
                {
                    ++cursor;
                    continue;
                }
                break;
            }
            current.kind = TokenKind::Number;
            current.text = source.SubString(start, cursor - start);
            double parsed = 0.0;
            if (!Implementation::TryParseDouble(current.text, parsed))
            {
                Fail("Invalid number");
            }
            current.number = parsed;
            return;
        }
        if (character == '=' || character == '<' || character == '>' || character == '!')
        {
            const SizeType start = cursor;
            ++cursor;
            if (cursor < source.Length())
            {
                const char next = source[cursor];
                if ((character == '<' && (next == '>' || next == '=')) ||
                    (character == '>' && next == '=') ||
                    (character == '!' && next == '='))
                {
                    ++cursor;
                }
            }
            current.kind = TokenKind::Operator;
            current.text = source.SubString(start, cursor - start);
            return;
        }
        if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
            character == '_' || character == '[')
        {
            const bool bracketed = character == '[';
            if (bracketed)
            {
                ++cursor;
            }
            const SizeType start = cursor;
            while (cursor < source.Length())
            {
                const char value = source[cursor];
                if ((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
                    (value >= '0' && value <= '9') || value == '_' || value == '.')
                {
                    ++cursor;
                    continue;
                }
                break;
            }
            current.text = source.SubString(start, cursor - start);
            if (bracketed)
            {
                if (cursor < source.Length() && source[cursor] == ']')
                {
                    ++cursor;
                }
            }
            currentKeyword = RecognizeKeyword(current.text);
            current.kind = currentKeyword == Keyword::None ? TokenKind::Identifier : TokenKind::Keyword;
            return;
        }

        Fail("Unexpected character");
    }

    /// <summary>函数 <c>ResolveColumn</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <returns>操作结果。</returns>
    inline SizeType Implementation::RowFilterParser::ResolveColumn(const String& name) const
    {
        const SizeType index = owner.IndexOfColumn(name);
        if (index == InvalidIndex)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Column not found in filter: ") + name);
        }
        return index;
    }

    /// <summary>函数 <c>LikeMatch</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <param name="pattern">输入参数 <c>pattern</c>。</param>
    /// <param name="ignoreCase">输入参数 <c>ignoreCase</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Implementation::RowFilterParser::LikeMatch(const String& text, const String& pattern,
                                                           bool ignoreCase)
    {
        // 经典回溯匹配，支持 % 与 _
        SizeType textIndex = 0;
        SizeType patternIndex = 0;
        SizeType starIndex = static_cast<SizeType>(-1);
        SizeType matchIndex = 0;
        while (textIndex < text.Length())
        {
            if (patternIndex < pattern.Length() &&
                (pattern[patternIndex] == '_' ||
                 (pattern[patternIndex] != '%' &&
                  (ignoreCase
                       ? (std::tolower(static_cast<unsigned char>(text[textIndex])) ==
                          std::tolower(static_cast<unsigned char>(pattern[patternIndex])))
                       : text[textIndex] == pattern[patternIndex]))))
            {
                ++textIndex;
                ++patternIndex;
                continue;
            }
            if (patternIndex < pattern.Length() && pattern[patternIndex] == '%')
            {
                starIndex = patternIndex;
                matchIndex = textIndex;
                ++patternIndex;
                continue;
            }
            if (starIndex != static_cast<SizeType>(-1))
            {
                patternIndex = starIndex + 1;
                ++matchIndex;
                textIndex = matchIndex;
                continue;
            }
            return false;
        }
        while (patternIndex < pattern.Length() && pattern[patternIndex] == '%')
        {
            ++patternIndex;
        }
        return patternIndex == pattern.Length();
    }

    /// <summary>函数 <c>ParseLiteral</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataValue Implementation::RowFilterParser::ParseLiteral()
    {
        if (current.kind == TokenKind::Number)
        {
            double number = current.number;
            Advance();
            return DataValue(number);
        }
        if (current.kind == TokenKind::Text)
        {
            String text = current.text;
            Advance();
            return DataValue(std::move(text));
        }
        if (IsKeyword(Keyword::True))
        {
            Advance();
            return DataValue(true);
        }
        if (IsKeyword(Keyword::False))
        {
            Advance();
            return DataValue(false);
        }
        if (IsKeyword(Keyword::Null))
        {
            Advance();
            return DataValue();
        }
        Fail("Literal expected");
    }

    /// <summary>解析并生成比较运算谓词（=、&lt;&gt;、&lt;、&lt;=、&gt;、&gt;=）。</summary>
    /// <param name="columnIndex">左值列的序号。</param>
    /// <returns>按运算符求值的谓词；任一侧为 DBNull 时恒为 false。</returns>
    inline Implementation::RowFilterParser::Predicate
    Implementation::RowFilterParser::ParseComparison(SizeType columnIndex)
    {
        const String op = current.text;
        Advance();
        const DataValue literal = ParseLiteral();

        int operation = 0;
        if (op == "=") { operation = 0; }
        else if (op == "<>" || op == "!=") { operation = 1; }
        else if (op == "<") { operation = 2; }
        else if (op == "<=") { operation = 3; }
        else if (op == ">") { operation = 4; }
        else if (op == ">=") { operation = 5; }
        else { Fail("Unsupported comparison operator"); }

        return [columnIndex, literal, operation](const DataRow& row)
        {
            const DataValue& cell = row[columnIndex];
            if (cell.IsNull() || literal.IsNull())
            {
                return false;
            }
            const int comparison = cell.CompareTo(literal);
            switch (operation)
            {
            case 0: return comparison == 0;
            case 1: return comparison != 0;
            case 2: return comparison < 0;
            case 3: return comparison <= 0;
            case 4: return comparison > 0;
            case 5: return comparison >= 0;
            default: return false;
            }
        };
    }

    /// <summary>解析 IS [NOT] NULL 条件。</summary>
    /// <param name="columnIndex">目标列序号。</param>
    /// <param name="negated">true 表示 IS NOT NULL。</param>
    /// <returns>判断单元格是否为空的谓词。</returns>
    inline Implementation::RowFilterParser::Predicate
    Implementation::RowFilterParser::ParseIsNull(SizeType columnIndex, bool negated)
    {
        return [columnIndex, negated](const DataRow& row)
        {
            const bool isNull = row[columnIndex].IsNull();
            return negated ? !isNull : isNull;
        };
    }

    /// <summary>解析 [NOT] LIKE 模式匹配条件。</summary>
    /// <param name="columnIndex">目标列序号。</param>
    /// <param name="negated">true 表示 NOT LIKE。</param>
    /// <returns>按通配符模式匹配的谓词；模式必须是文本字面量。</returns>
    inline Implementation::RowFilterParser::Predicate
    Implementation::RowFilterParser::ParseLike(SizeType columnIndex, bool negated)
    {
        if (current.kind != TokenKind::Text)
        {
            Fail("LIKE expects a string pattern");
        }
        const String pattern = current.text;
        Advance();
        const bool ignore = ignoreCase;
        return [columnIndex, pattern, negated, ignore](const DataRow& row)
        {
            const DataValue& cell = row[columnIndex];
            if (cell.IsNull())
            {
                return false;
            }
            const bool matched = LikeMatch(cell.AsString(), pattern, ignore);
            return negated ? !matched : matched;
        };
    }

    /// <summary>解析括号、列名条件或常量表达式。</summary>
    /// <returns>基础谓词。</returns>
    inline Implementation::RowFilterParser::Predicate
    Implementation::RowFilterParser::ParsePrimary()
    {
        if (current.kind == TokenKind::LeftParen)
        {
            Advance();
            Predicate inner = ParseOr();
            if (current.kind != TokenKind::RightParen)
            {
                Fail("Missing ')'");
            }
            Advance();
            return inner;
        }

        if (current.kind == TokenKind::Identifier)
        {
            const SizeType columnIndex = ResolveColumn(current.text);
            Advance();
            if (current.kind == TokenKind::Operator)
            {
                return ParseComparison(columnIndex);
            }
            if (IsKeyword(Keyword::Is))
            {
                Advance();
                const bool negated = AcceptKeyword(Keyword::Not);
                ExpectKeyword(Keyword::Null, "IS expects NULL");
                return ParseIsNull(columnIndex, negated);
            }
            bool negated = false;
            if (IsKeyword(Keyword::Not))
            {
                Advance();
                negated = true;
            }
            if (IsKeyword(Keyword::Like))
            {
                Advance();
                return ParseLike(columnIndex, negated);
            }
            if (negated)
            {
                Fail("NOT expects LIKE");
            }
            // 单独的列名：按布尔真值判断
            return [columnIndex](const DataRow& row)
            {
                const DataValue& cell = row[columnIndex];
                if (cell.IsNull())
                {
                    return false;
                }
                return cell.AsBoolean();
            };
        }

        // 常量表达式
        const DataValue constant = ParseLiteral();
        return [constant](const DataRow&) { return constant.AsBoolean(); };
    }

    /// <summary>函数 <c>ParseNot</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParseNot()
    {
        if (AcceptKeyword(Keyword::Not))
        {
            Predicate inner = ParseNot();
            return [inner](const DataRow& row) { return !inner(row); };
        }
        return ParsePrimary();
    }

    /// <summary>函数 <c>ParseAnd</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParseAnd()
    {
        Predicate left = ParseNot();
        while (IsKeyword(Keyword::And))
        {
            Advance();
            Predicate right = ParseNot();
            Predicate combined = [left, right](const DataRow& row)
            {
                return left(row) && right(row);
            };
            left = std::move(combined);
        }
        return left;
    }

    /// <summary>函数 <c>ParseOr</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParseOr()
    {
        Predicate left = ParseAnd();
        while (IsKeyword(Keyword::Or))
        {
            Advance();
            Predicate right = ParseAnd();
            Predicate combined = [left, right](const DataRow& row)
            {
                return left(row) || right(row);
            };
            left = std::move(combined);
        }
        return left;
    }

    // ========================================================================
    //  实现：DataTableCollection / DataSet
    // ========================================================================
    /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline SizeType DataTableCollection::Count() const noexcept { return owner->tables.Count(); }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataTable& DataTableCollection::operator[](SizeType index)
    {
        if (index >= owner->tables.Count())
        {
            Runtime::ThrowHelpers::ThrowIndexOutOfRange();
        }
        return *owner->tables[index];
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline const DataTable& DataTableCollection::operator[](SizeType index) const
    {
        if (index >= owner->tables.Count())
        {
            Runtime::ThrowHelpers::ThrowIndexOutOfRange();
        }
        return *owner->tables[index];
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="tableName">输入参数 <c>tableName</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataTable& DataTableCollection::operator[](const String& tableName)
    {
        DataTable* table = Find(tableName);
        if (table == nullptr)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Table not found: ") + tableName);
        }
        return *table;
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="tableName">输入参数 <c>tableName</c>。</param>
    /// <returns>操作结果。</returns>
    inline const DataTable& DataTableCollection::operator[](const String& tableName) const
    {
        DataTable* table = owner->FindTable(tableName);
        if (table == nullptr)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("Table not found: ") + tableName);
        }
        return *table;
    }

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="tableName">输入参数 <c>tableName</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataTable& DataTableCollection::Add(const String& tableName)
    {
        if (Contains(tableName))
        {
            Runtime::ThrowHelper::Throw<DuplicateNameException>(String("A table named '") + tableName +
                                         String("' already belongs to this DataSet."));
        }
        DataTable* table = new DataTable(tableName);
        table->AttachSource(owner);
        owner->tables.PushBack(table);
        return *table;
    }

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="table">输入参数 <c>table</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataTable& DataTableCollection::Add(DataTable&& table)
    {
        if (Contains(table.TableName()))
        {
            Runtime::ThrowHelper::Throw<DuplicateNameException>(String("A table named '") + table.TableName() +
                                         String("' already belongs to this DataSet."));
        }
        DataTable* created = new DataTable(std::move(table));
        created->AttachSource(owner);
        owner->tables.PushBack(created);
        return *created;
    }

    /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
    /// <param name="tableName">输入参数 <c>tableName</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool DataTableCollection::Contains(const String& tableName) const
    {
        return Find(tableName) != nullptr;
    }

    /// <summary>函数 <c>Find</c>：按参数完成对应操作。</summary>
    /// <param name="tableName">输入参数 <c>tableName</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataTable* DataTableCollection::Find(const String& tableName) const
    {
        return owner->FindTable(tableName);
    }

    /// <summary>函数 <c>Remove</c>：按参数完成对应操作。</summary>
    /// <param name="tableName">输入参数 <c>tableName</c>。</param>
    /// <returns>操作结果。</returns>
    inline void DataTableCollection::Remove(const String& tableName)
    {
        for (SizeType i = 0; i < owner->tables.Count(); ++i)
        {
            if (owner->tables[i]->TableName().CompareTo(tableName) == 0)
            {
                delete owner->tables[i];
                owner->tables.RemoveAt(static_cast<Int32>(i));
                return;
            }
        }
    }

    /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataTableCollection::Clear()
    {
        for (SizeType i = 0; i < owner->tables.Count(); ++i)
        {
            delete owner->tables[i];
        }
        owner->tables.Clear();
    }

    /// <summary>函数 <c>DataSet</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataSet::DataSet(DataSet&& other) noexcept
        : name(std::move(other.name))
        , tables(std::move(other.tables))
        , relations(std::move(other.relations))
    {
        other.tables.Clear();
        other.relations.Clear();
        for (SizeType i = 0; i < tables.Count(); ++i)
        {
            tables[i]->AttachSource(this);
        }
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataSet& DataSet::operator=(DataSet&& other) noexcept
    {
        if (this != &other)
        {
            for (SizeType i = 0; i < tables.Count(); ++i)
            {
                delete tables[i];
            }
            tables.Clear();
            relations.Clear();
            name = std::move(other.name);
            tables = std::move(other.tables);
            relations = std::move(other.relations);
            other.tables.Clear();
            other.relations.Clear();
            for (SizeType i = 0; i < tables.Count(); ++i)
            {
                tables[i]->AttachSource(this);
            }
        }
        return *this;
    }

    /// <summary>函数 <c>~DataSet</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataSet::~DataSet()
    {
        for (SizeType i = 0; i < tables.Count(); ++i)
        {
            delete tables[i];
        }
        tables.Clear();
    }

    /// <summary>函数 <c>FindTable</c>：按参数完成对应操作。</summary>
    /// <param name="tableName">输入参数 <c>tableName</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataTable* DataSet::FindTable(const String& tableName) const
    {
        for (SizeType i = 0; i < tables.Count(); ++i)
        {
            if (tables[i]->TableName().CompareTo(tableName) == 0)
            {
                return tables[i];
            }
        }
        return nullptr;
    }

    /// <summary>函数 <c>AddRelation</c>：按参数完成对应操作。</summary>
    /// <param name="relationName">输入参数 <c>relationName</c>。</param>
    /// <param name="parentTableName">输入参数 <c>parentTableName</c>。</param>
    /// <param name="parentColumnName">输入参数 <c>parentColumnName</c>。</param>
    /// <param name="childTableName">输入参数 <c>childTableName</c>。</param>
    /// <param name="childColumnName">输入参数 <c>childColumnName</c>。</param>
    /// <returns>操作结果。</returns>
    inline DataRelation& DataSet::AddRelation(const String& relationName,
                                              const String& parentTableName,
                                              const String& parentColumnName,
                                              const String& childTableName,
                                              const String& childColumnName)
    {
        DataTable* parentTable = FindTable(parentTableName);
        DataTable* childTable = FindTable(childTableName);
        if (parentTable == nullptr || childTable == nullptr)
        {
            Runtime::ThrowHelper::Throw<DataException>(String("DataRelation: table not found"));
        }
        relations.PushBack(DataRelation(relationName, *parentTable, parentColumnName,
                                        *childTable, childColumnName));
        return relations[relations.Count() - 1];
    }

    /// <summary>函数 <c>AcceptChanges</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataSet::AcceptChanges()
    {
        for (SizeType i = 0; i < tables.Count(); ++i)
        {
            tables[i]->AcceptChanges();
        }
    }

    /// <summary>函数 <c>RejectChanges</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataSet::RejectChanges()
    {
        for (SizeType i = 0; i < tables.Count(); ++i)
        {
            tables[i]->RejectChanges();
        }
    }

    /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void DataSet::Clear()
    {
        for (SizeType i = 0; i < tables.Count(); ++i)
        {
            tables[i]->Clear();
        }
    }

    /// <summary>函数 <c>HasChanges</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline bool DataSet::HasChanges() const
    {
        for (SizeType i = 0; i < tables.Count(); ++i)
        {
            if (tables[i]->HasChanges())
            {
                return true;
            }
        }
        return false;
    }

    /// <summary>函数 <c>Clone</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataSet DataSet::Clone() const
    {
        DataSet result(name);
        for (SizeType i = 0; i < tables.Count(); ++i)
        {
            result.tables.PushBack(new DataTable(tables[i]->Clone()));
            result.tables[result.tables.Count() - 1]->AttachSource(&result);
        }
        return result;
    }

    /// <summary>函数 <c>Copy</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DataSet DataSet::Copy() const
    {
        DataSet result(name);
        for (SizeType i = 0; i < tables.Count(); ++i)
        {
            result.tables.PushBack(new DataTable(tables[i]->Copy()));
            result.tables[result.tables.Count() - 1]->AttachSource(&result);
        }
        return result;
    }

}  // namespace ASL::Data
