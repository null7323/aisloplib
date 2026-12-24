// ============================================================================
//  ASL/CodeDom/SqlDdlGenerator.h
//  SQL DDL 生成器：把表/列描述渲染成 CREATE TABLE 语句
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  CodeDom/ 已有 C++ 源码与 C# 模型生成，但把内部 schema 落成数据库结构一直是
//  手写 SQL 的高频脏活：列类型、可空性、默认值、主键/唯一约束、外键与方言引号
//  规则散落在各处。本文件把这些规则收敛到一处，输出确定、可 diff。
//
//  支持的输出
//  --------------------------------------------------------------------------
//    * 方言：Generic / SQLite / PostgreSQL / MySQL（引号分别是 " 与 `）；
//    * 列：类型映射、NOT NULL、DEFAULT、UNIQUE、REFERENCES 外键；
//    * 主键：单列写成列级 PRIMARY KEY，多列写成表级 PRIMARY KEY (...)；
//    * 可选 CREATE TABLE IF NOT EXISTS，多表按输入顺序以空行分隔。
//
//  边界
//  --------------------------------------------------------------------------
//  所有名字在写入前校验（标识符白名单 + 重复列检查 + 列数非空），
//  失败时输出保持原状；不对 SQL 方言的保留字做转义以外的特殊处理。
// ============================================================================
#ifndef ASL_CODEDOM_SQLDDLGENERATOR_H
#define ASL_CODEDOM_SQLDDLGENERATOR_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "CodeBuilder.h"

namespace ASL::CodeDom
{
    /// <summary>SQL 方言。</summary>
    enum class SqlDialect : UInt8
    {
        /// <summary>通用方言，标识符用双引号。</summary>
        Generic = 0,
        /// <summary>SQLite，标识符用双引号。</summary>
        Sqlite = 1,
        /// <summary>PostgreSQL，标识符用双引号。</summary>
        Postgres = 2,
        /// <summary>MySQL，标识符用反引号。</summary>
        MySql = 3
    };

    /// <summary>一列描述。</summary>
    struct SqlColumn
    {
        /// <summary>列名。</summary>
        String Name;
        /// <summary>类型（可用 ASL 类型名，生成时映射为 SQL 类型）。</summary>
        String Type;
        /// <summary>是否主键。</summary>
        bool PrimaryKey = false;
        /// <summary>是否 NOT NULL。</summary>
        bool NotNull = false;
        /// <summary>是否 UNIQUE。</summary>
        bool Unique = false;
        /// <summary>默认值表达式；为空表示不写 DEFAULT。</summary>
        String DefaultValue;
        /// <summary>外键引用的表名；为空表示无外键。</summary>
        String ReferenceTable;
        /// <summary>外键引用的列名（引用表非空时使用）。</summary>
        String ReferenceColumn;
    };

    /// <summary>一张表描述。</summary>
    struct SqlTable
    {
        /// <summary>可选的 schema 前缀（如 public）。</summary>
        String Schema;
        /// <summary>表名。</summary>
        String Name;
        /// <summary>列列表（按输出顺序）。</summary>
        Collections::List<SqlColumn> Columns;
    };

    /// <summary>DDL 生成器。</summary>
    class SqlDdlGenerator final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SqlDdlGenerator() = delete;

        /// <summary>生成单张表的 CREATE TABLE 语句。</summary>
        /// <param name="table">表描述。</param>
        /// <param name="dialect">目标方言。</param>
        /// <param name="output">输出 SQL；失败时保持不变。</param>
        /// <param name="ifNotExists">是否写 IF NOT EXISTS。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Emit(const SqlTable& table, SqlDialect dialect, String& output,
                         bool ifNotExists = false, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!IsValidIdentifier(StringView(table.Name)))
            {
                SetNamedError(error, "表名不是合法标识符：", table.Name);
                return false;
            }
            if (!table.Schema.IsEmpty() &&
                !IsValidIdentifier(StringView(table.Schema)))
            {
                SetNamedError(error, "schema 不是合法标识符：", table.Schema);
                return false;
            }
            if (table.Columns.IsEmpty())
            {
                SetNamedError(error, "表没有列：", table.Name);
                return false;
            }
            for (SizeType index = 0; index < table.Columns.Count(); ++index)
            {
                const SqlColumn& column = table.Columns[index];
                if (!IsValidIdentifier(StringView(column.Name)))
                {
                    SetNamedError(error, "列名不是合法标识符：", column.Name);
                    return false;
                }
                if (column.Type.IsEmpty())
                {
                    SetNamedError(error, "列缺少类型：", column.Name);
                    return false;
                }
                for (SizeType other = 0; other < index; ++other)
                {
                    if (table.Columns[other].Name == column.Name)
                    {
                        SetNamedError(error, "列名重复：", column.Name);
                        return false;
                    }
                }
                if (!column.ReferenceTable.IsEmpty())
                {
                    if (!IsValidIdentifier(StringView(column.ReferenceTable)))
                    {
                        SetNamedError(error, "外键表名不是合法标识符：",
                                      column.ReferenceTable);
                        return false;
                    }
                    if (!column.ReferenceColumn.IsEmpty() &&
                        !IsValidIdentifier(StringView(column.ReferenceColumn)))
                    {
                        SetNamedError(error, "外键列名不是合法标识符：",
                                      column.ReferenceColumn);
                        return false;
                    }
                }
            }

            // 统计主键列数：单列走列级约束，多列走表级约束
            SizeType primaryKeyCount = 0;
            for (SizeType index = 0; index < table.Columns.Count(); ++index)
            {
                if (table.Columns[index].PrimaryKey) { ++primaryKeyCount; }
            }

            CodeWriter writer(String("\n"), 4);
            String header("CREATE TABLE ");
            if (ifNotExists) { header.Append("IF NOT EXISTS "); }
            if (!table.Schema.IsEmpty())
            {
                header.Append(QuoteName(table.Schema, dialect, true));
                header.PushBack('.');
            }
            header.Append(QuoteName(table.Name, dialect, true));
            header.Append(" (");
            writer.Line(header);
            writer.Indent();
            for (SizeType index = 0; index < table.Columns.Count(); ++index)
            {
                const SqlColumn& column = table.Columns[index];
                String line = QuoteName(column.Name, dialect, true);
                line.PushBack(' ');
                line.Append(MapType(StringView(column.Type)));
                if (column.NotNull || column.PrimaryKey) { line.Append(" NOT NULL"); }
                if (!column.DefaultValue.IsEmpty())
                {
                    line.Append(" DEFAULT ");
                    line.Append(column.DefaultValue);
                }
                if (column.Unique) { line.Append(" UNIQUE"); }
                if (column.PrimaryKey && primaryKeyCount == 1)
                {
                    line.Append(" PRIMARY KEY");
                }
                if (!column.ReferenceTable.IsEmpty())
                {
                    line.Append(" REFERENCES ");
                    line.Append(QuoteName(column.ReferenceTable, dialect, true));
                    if (!column.ReferenceColumn.IsEmpty())
                    {
                        line.Append(" (");
                        line.Append(QuoteName(column.ReferenceColumn, dialect, true));
                        line.PushBack(')');
                    }
                }
                const bool moreColumns = index + 1 < table.Columns.Count();
                if (moreColumns || primaryKeyCount > 1) { line.PushBack(','); }
                writer.Line(line);
            }
            if (primaryKeyCount > 1)
            {
                String line("PRIMARY KEY (");
                bool first = true;
                for (SizeType index = 0; index < table.Columns.Count(); ++index)
                {
                    if (!table.Columns[index].PrimaryKey) { continue; }
                    if (!first) { line.Append(", "); }
                    first = false;
                    line.Append(QuoteName(table.Columns[index].Name, dialect, true));
                }
                line.PushBack(')');
                writer.Line(line);
            }
            writer.Unindent();
            writer.Line(String(");"));
            output = writer.Text();
            return true;
        }

        /// <summary>生成多张表的 DDL（按输入顺序，空行分隔）。</summary>
        /// <param name="tables">表列表。</param>
        /// <param name="dialect">目标方言。</param>
        /// <param name="output">输出 SQL；任一表失败时保持不变。</param>
        /// <param name="ifNotExists">是否写 IF NOT EXISTS。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool EmitSchema(const Collections::List<SqlTable>& tables, SqlDialect dialect,
                               String& output, bool ifNotExists = false,
                               String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (tables.IsEmpty())
            {
                SetError(error, "schema 中没有表");
                return false;
            }
            String combined;
            for (SizeType index = 0; index < tables.Count(); ++index)
            {
                String statement;
                if (!Emit(tables[index], dialect, statement, ifNotExists, error))
                {
                    return false;
                }
                if (index > 0) { combined.PushBack('\n'); }
                combined.Append(statement);
            }
            output = std::move(combined);
            return true;
        }

        /// <summary>把 ASL 概念类型映射为 SQL 类型。</summary>
        /// <param name="type">类型名。</param>
        /// <returns>SQL 类型名；未知类型原样返回。</returns>
        static String MapType(StringView type)
        {
            const String name(type.Trim());
            if (name == String("Int8")) { return String("SMALLINT"); }
            if (name == String("UInt8")) { return String("SMALLINT"); }
            if (name == String("Int16")) { return String("SMALLINT"); }
            if (name == String("UInt16")) { return String("INTEGER"); }
            if (name == String("Int32")) { return String("INTEGER"); }
            if (name == String("UInt32")) { return String("BIGINT"); }
            if (name == String("Int64")) { return String("BIGINT"); }
            if (name == String("UInt64")) { return String("NUMERIC(20)"); }
            if (name == String("Float32")) { return String("REAL"); }
            if (name == String("Float64")) { return String("DOUBLE PRECISION"); }
            if (name == String("Boolean")) { return String("BOOLEAN"); }
            if (name == String("String")) { return String("TEXT"); }
            if (name == String("Bytes")) { return String("BLOB"); }
            if (name == String("DateTime")) { return String("TIMESTAMP"); }
            if (name == String("Guid")) { return String("UUID"); }
            return name;
        }

        /// <summary>按方言给标识符加引号。</summary>
        /// <param name="name">标识符。</param>
        /// <param name="dialect">方言。</param>
        /// <param name="quote">是否加引号（false 时原样返回）。</param>
        /// <returns>带引号的标识符。</returns>
        static String QuoteName(const String& name, SqlDialect dialect, bool quote)
        {
            if (!quote) { return name; }
            const char mark = dialect == SqlDialect::MySql ? '`' : '"';
            String text;
            text.PushBack(mark);
            const SizeType nameLength = name.Length();
            for (SizeType index = 0; index < nameLength; ++index)
            {
                const char c = name[index];
                if (c == mark) { text.PushBack(mark); }
                text.PushBack(c);
            }
            text.PushBack(mark);
            return text;
        }

        /// <summary>是否为合法 SQL 标识符（字母/下划线开头，仅字母数字下划线）。</summary>
        /// <param name="name">名字。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValidIdentifier(StringView name)
        {
            const StringView trimmed = name.Trim();
            if (trimmed.IsEmpty()) { return false; }
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                const char c = trimmed.Data()[index];
                const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
                const bool digit = c >= '0' && c <= '9';
                if (index == 0)
                {
                    if (!letter && c != '_') { return false; }
                    continue;
                }
                if (!letter && !digit && c != '_') { return false; }
            }
            return true;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>设置带名字的错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="prefix">前缀。</param>
        /// <param name="name">名字。</param>
        static void SetNamedError(String* error, const char* prefix, const String& name)
        {
            if (error == nullptr) { return; }
            String text(prefix);
            text.Append(name);
            *error = std::move(text);
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_SQLDDLGENERATOR_H
