#pragma once

// ============================================================================
//  ASL/Data/QueryBuilder.h
//  轻量 SQL 文本构造器（只拼字符串与参数，不连接数据库）
//
//  职责边界
//  --------------------------------------------------------------------------
//  * 本头**不持有连接、不发命令、不做类型转换**：产出物只有两样东西——
//    一段 SQL 文本，和一份按位置排好的参数表。
//  * **值一律走占位符**：任何来自调用方的数据都不会被拼进 SQL 文本，
//    因此不需要在值上做转义。唯一例外是 WhereRaw / InsertQuery::Set 的列名，
//    前者原样拼接，后者见下方"标识符"一条。
//  * **标识符（表名 / 列名 / 别名）会按方言加定界符**：SqlServer 用 [x]，
//    MySql 用 `x`，其余用 "x"。定界不等于校验：需要拿不可信输入当列名时，
//    先过 SqlBuilder::IsSafeIdentifier。
//  * **参数值是文本**：SqlParameter 只存 String，由调用方保证它与列类型匹配。
//    Common::DbParameter（见 Data/Common/DbCommon.h）额外带 DbType 与
//    DataValue，属于执行期契约；两者之间需要一层显式桥接，本头不代劳，
//    以免把值模型和文本构造耦在一起。
//
//  方言差异（构造器已按此生成，调用方无需分支）
//  --------------------------------------------------------------------------
//      方言         标识符定界   参数写法            分页
//      Generic      "x"         @name               LIMIT m OFFSET n
//      SqlServer    [x]         @name               OFFSET n ROWS FETCH NEXT m ROWS ONLY
//      PostgreSql   "x"         $1（从 1 起）       LIMIT m OFFSET n
//      MySql        `x`         ?                   LIMIT m OFFSET n
//      Sqlite       "x"         ?                   LIMIT m OFFSET n
//
//  例
//  --------------------------------------------------------------------------
//      SelectQuery query(SqlDialect::SqlServer);
//      query.From("Users", "u")
//           .Select({ "Id", "Name" })
//           .Where("u.Age>?", "p0", "18")
//           .OrderBy("Name")
//           .Limit(10);
//      // SELECT [Id],[Name] FROM [Users] AS [u]
//      // WHERE u.Age>@p0 ORDER BY [Name] ASC OFFSET 0 ROWS FETCH NEXT 10 ROWS ONLY
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Convert.h"
#include "../String.h"

namespace ASL::Data
{
    // ========================================================================
    //  SqlDialect —— 目标方言
    // ========================================================================
    /// <summary>
    /// 生成 SQL 时面向的数据库方言，只影响文本形态（定界符、参数写法、分页），不影响语义。
    /// </summary>
    /// <remarks>
    /// <c>Generic</c> 按 ANSI SQL 生成（双引号定界、<c>@name</c> 命名参数、<c>LIMIT/OFFSET</c>），
    /// 能覆盖大多数遵循标准的库；但 SQL Server 与 MySQL 都不接受这套写法，别拿它当"通用可执行"。
    /// 枚举值有显式底层类型，可安全地存进配置或做位运算式的版本判断。
    /// </remarks>
    enum class SqlDialect : UInt8
    {
        /// <summary>枚举值 <c>Generic</c>。</summary>
        Generic,
        /// <summary>枚举值 <c>SqlServer</c>。</summary>
        SqlServer,
        /// <summary>枚举值 <c>PostgreSql</c>。</summary>
        PostgreSql,
        /// <summary>枚举值 <c>MySql</c>。</summary>
        MySql,
        /// <summary>枚举值 <c>Sqlite</c>。</summary>
        Sqlite
    };

    namespace Implementation
    {
        /// <summary>把非负整数转成十进制文本，供拼接 LIMIT / 参数编号等片段使用。</summary>
        /// <param name="value">要转换的值；负数原样带负号输出，调用方应先自行夹取范围。</param>
        /// <returns>十进制文本，无前导零。</returns>
        [[nodiscard]] inline String IntToText(Int32 value)
        {
            return Runtime::Convert::ToString(static_cast<Int64>(value));
        }

        /// <summary>把 <paramref name="text"/> 里所有的 <c>?</c> 换成 <paramref name="replacement"/>。</summary>
        /// <param name="text">待替换的片段，通常是一段 WHERE 条件。</param>
        /// <param name="replacement">替换成的参数引用（已经是目标方言的写法）。</param>
        /// <returns>替换后的新串；不含 <c>?</c> 时原样返回一份拷贝。</returns>
        /// <remarks>
        /// 不做词法分析：字符串常量或注释里的 <c>?</c> 也会被替换，因此条件片段里不要出现含问号的字面量。
        /// 多个 <c>?</c> 会被替换成同一个引用，正常用法是每个条件只写一个。
        /// </remarks>
        [[nodiscard]] inline String ReplacePlaceholder(const String& text, const String& replacement)
        {
            SizeType found = text.IndexOf('?');
            if (found == InvalidIndex)
            {
                return text;
            }

            String result;
            SizeType start = 0;
            while (found != InvalidIndex)
            {
                result.Append(text.SubString(start, found - start));
                result.Append(replacement);
                start = found + 1;
                found = text.IndexOf('?', start);
            }
            result.Append(text.SubString(start));
            return result;
        }

        /// <summary>去掉参数名开头的方言前缀字符（<c>@ $ ? :</c>），只留裸名字。</summary>
        /// <param name="name">调用方给的名字，可能自带前缀，也可能只有裸名。</param>
        /// <returns>去掉前缀后的名字；全是前缀字符时返回空串。</returns>
        /// <remarks>
        /// <c>SqlParameter::Name</c> 统一存裸名，前缀由方言决定，避免同一份代码里
        /// 出现 <c>@@p0</c> 这类双前缀。
        /// </remarks>
        [[nodiscard]] inline String NormalizeParameterName(const String& name)
        {
            SizeType start = 0;
            const SizeType nameLength = name.Length();
            while (start < nameLength)
            {
                const char ch = name[start];
                if (ch == '@' || ch == '$' || ch == '?' || ch == ':')
                {
                    ++start;
                }
                else
                {
                    break;
                }
            }
            return name.SubString(start);
        }
    }  // namespace Implementation

    // ========================================================================
    //  SqlDialectInfo —— 方言能力查询
    // ========================================================================
    /// <summary>
    /// 方言相关的三个纯函数：参数前缀、标识符定界、分页片段。无状态、可任意并发调用。
    /// </summary>
    /// <remarks>
    /// 全部为静态函数，不需要实例；失败路径一律返回空串或原样返回，不抛异常。
    /// </remarks>
    class SqlDialectInfo final
    {
    public:
        /// <summary>返回该方言的单个参数前缀字符。</summary>
        /// <returns><c>@</c>（Generic / SqlServer）、<c>$</c>（PostgreSql）或 <c>?</c>（MySql / Sqlite）。</returns>
        /// <remarks>
        /// 这个字符只说明"参数以什么开头"，不足以还原完整引用：PostgreSql 是带序号的
        /// <c>$1</c>（序号从 1 开始，不能用名字拼），MySql / Sqlite 是裸 <c>?</c>（没有名字）。
        /// 真正生成引用请用 SelectQuery 等构造器，或 <c>SqlBuilder::Bind</c>。
        /// </remarks>
        [[nodiscard]] static char ParameterPrefix(SqlDialect dialect) noexcept
        {
            switch (dialect)
            {
            case SqlDialect::SqlServer:
            case SqlDialect::Generic:
                return '@';
            case SqlDialect::PostgreSql:
                return '$';
            case SqlDialect::MySql:
            case SqlDialect::Sqlite:
                return '?';
            }
            return '@';
        }

        /// <summary>按方言给标识符加定界符，内部的结束定界符会被加倍转义。</summary>
        /// <param name="dialect">目标方言，决定用哪种定界符。</param>
        /// <param name="identifier">原始标识符，允许含空格、关键字、点号等任意字符。</param>
        /// <returns>形如 <c>[x]</c> / <c>"x"</c> / <c>`x`</c> 的结果。</returns>
        /// <remarks>
        /// 定界符：SqlServer 用方括号，MySql 用反引号，Generic / PostgreSql / Sqlite 用双引号。
        /// <c>]</c>、<c>"</c>、<c>`</c> 在内部出现时按 SQL 规范写成两份（如 <c>a]b</c> 变成 <c>[a]]b]</c>），
        /// 因此特殊字符不会截断标识符。
        /// 注意这是**定界不是校验**：任何字符串都能变成一个合法标识符，但不保证对象存在，
        /// 也不阻止把 <c>"x; DROP TABLE t"</c> 当成一个（不存在的）列名——拿不可信输入当标识符前，
        /// 先用 <c>SqlBuilder::IsSafeIdentifier</c> 过滤。
        /// 传空串会得到一对空定界符（如 <c>[]</c>），通常说明调用方漏了赋值，应视为错误。
        /// </remarks>
        [[nodiscard]] static String QuoteIdentifier(SqlDialect dialect, const String& identifier)
        {
            char open = '"';
            char close = '"';
            switch (dialect)
            {
            case SqlDialect::SqlServer:
                open = '[';
                close = ']';
                break;
            case SqlDialect::MySql:
                open = '`';
                close = '`';
                break;
            case SqlDialect::PostgreSql:
            case SqlDialect::Sqlite:
            case SqlDialect::Generic:
                break;
            }

            String result;
            result.Append(open);
            const SizeType identifierLength = identifier.Length();
            for (SizeType i = 0; i < identifierLength; ++i)
            {
                const char ch = identifier[i];
                if (ch == close)
                {
                    result.Append(close);
                }
                result.Append(ch);
            }
            result.Append(close);
            return result;
        }

        /// <summary>生成分页片段，返回值不带前导空格，由调用方决定如何拼接。</summary>
        /// <param name="dialect">目标方言。</param>
        /// <param name="limit">最大行数；小于等于 0 表示不限。</param>
        /// <param name="offset">跳过的行数；小于等于 0 视为 0。</param>
        /// <returns>
        /// 片段文本；<paramref name="limit"/> 与 <paramref name="offset"/> 都无效时返回空串。
        /// </returns>
        /// <remarks>
        /// 各方言产物：
        /// <list type="bullet">
        /// <item>Generic / PostgreSql：<c>LIMIT m OFFSET n</c>，offset 为 0 时省略后半段。</item>
        /// <item>MySql：同上。</item>
        /// <item>Sqlite：同上；但只有 offset 时必须补 <c>LIMIT -1</c>（SQLite 不接受裸 OFFSET），这里已生成。</item>
        /// <item>SqlServer：<c>OFFSET n ROWS FETCH NEXT m ROWS ONLY</c>；只有 offset 时退化为 <c>OFFSET n ROWS</c>。</item>
        /// </list>
        /// SQL Server 的这套写法**要求语句里已经有 ORDER BY**，否则执行报错；SelectQuery 因此固定把它放在
        /// ORDER BY 之后。没有排序需求时也要显式写一个（哪怕语义上无所谓）。
        /// </remarks>
        [[nodiscard]] static String LimitClause(SqlDialect dialect, Int32 limit, Int32 offset)
        {
            const Int32 rowCount = limit > 0 ? limit : 0;
            const Int32 skip = offset > 0 ? offset : 0;
            if (rowCount == 0 && skip == 0)
            {
                return String();
            }

            if (dialect == SqlDialect::SqlServer)
            {
                String text("OFFSET ");
                text += Implementation::IntToText(skip);
                text += " ROWS";
                if (rowCount > 0)
                {
                    text += " FETCH NEXT ";
                    text += Implementation::IntToText(rowCount);
                    text += " ROWS ONLY";
                }
                return text;
            }

            if (dialect == SqlDialect::Sqlite && rowCount == 0)
            {
                String text("LIMIT -1 OFFSET ");
                text += Implementation::IntToText(skip);
                return text;
            }

            String text("LIMIT ");
            text += Implementation::IntToText(rowCount);
            if (skip > 0)
            {
                text += " OFFSET ";
                text += Implementation::IntToText(skip);
            }
            return text;
        }
    };

    namespace Implementation
    {
        /// <summary>
        /// 生成第 <paramref name="ordinal"/> 个（0 基）参数的 SQL 引用，已含目标方言的前缀 / 序号。
        /// </summary>
        /// <param name="dialect">目标方言。</param>
        /// <param name="ordinal">该参数在整个参数表中的 0 基下标，决定 PostgreSql 的 <c>$n</c> 编号。</param>
        /// <param name="bareName">不带前缀的参数名，仅命名参数方言使用。</param>
        /// <returns><c>@p0</c> / <c>$1</c> / <c>?</c> 之一。</returns>
        /// <remarks>
        /// PostgreSql 只接受位置编号（<c>$1</c> 从 1 开始），MySql / Sqlite 只接受裸 <c>?</c>；
        /// 这两种情况下 <paramref name="bareName"/> 被忽略，参数名只用于让 SqlParameter 表与位置对齐。
        /// </remarks>
        [[nodiscard]] inline String ParameterReference(SqlDialect dialect, SizeType ordinal, const String& bareName)
        {
            if (dialect == SqlDialect::PostgreSql)
            {
                String text("$");
                text += Runtime::Convert::ToString(static_cast<Int64>(ordinal + 1));
                return text;
            }
            if (dialect == SqlDialect::MySql || dialect == SqlDialect::Sqlite)
            {
                return String("?");
            }

            String text;
            text.Append(SqlDialectInfo::ParameterPrefix(dialect));
            text += bareName;
            return text;
        }

        /// <summary>统计文本里 <c>?</c> 的个数，用于校验占位符与值的数量是否匹配。</summary>
        /// <param name="text">待统计的 SQL 模板。</param>
        /// <returns>问号出现次数；同样不做词法分析，字符串常量里的问号会被算进去。</returns>
        [[nodiscard]] inline SizeType CountPlaceholders(const String& text) noexcept
        {
            SizeType count = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '?')
                {
                    ++count;
                }
            }
            return count;
        }
    }  // namespace Implementation

    // ========================================================================
    //  SqlParameter —— 文本参数
    // ========================================================================
    /// <summary>
    /// 一个待绑定的参数：裸名字加文本值。构造器只负责收集，不负责类型与转义。
    /// </summary>
    /// <remarks>
    /// <para>
    /// <c>Name</c> 不带方言前缀（如 <c>"p0"</c>），前缀由 SQL 文本按方言补；
    /// 这样同一份参数表可以直接喂给任何方言的语句，不会出现 <c>@@p0</c>。
    /// </para>
    /// <para>
    /// <c>Value</c> 是文本形式，调用方必须保证它与目标列的类型匹配（日期格式、小数点、
    /// 布尔写 <c>1/0</c> 还是 <c>true/false</c> 都由调用方决定）。本层不做任何转换，
    /// 也不会把值拼进 SQL——正因为如此，值里出现引号、分号、注释符都不构成注入。
    /// </para>
    /// <para>
    /// 需要 NULL 时不能靠空串表达（空串是合法的文本值）；请改用
    /// <c>WhereRaw("col IS NULL")</c> 之类的条件，或在使用 Common::DbParameter 时显式给
    /// <c>DataValue()</c>。
    /// </para>
    /// </remarks>
    struct SqlParameter
    {
        /// <summary>裸参数名（无前缀），如 <c>p0</c>；命名方言下与 SQL 中的引用一一对应。</summary>
        String Name;
        /// <summary>参数的文本值，由调用方负责与列类型匹配；不参与 SQL 拼接。</summary>
        String Value;
    };

    // ========================================================================
    //  SelectQuery
    // ========================================================================
    /// <summary>
    /// 单表 SELECT 构造器：列、表、WHERE / GROUP BY / HAVING / ORDER BY、分页，按调用顺序累积。
    /// </summary>
    /// <remarks>
    /// <para>
    /// 只支持单个 FROM 项（表名 + 可选别名），不做 JOIN 生成；需要 JOIN 时用 <c>From</c> 传入
    /// 已写好的表表达式（如 <c>"a JOIN b ON a.id=b.aid"</c>），或直接用 <c>SqlBuilder::Bind</c>。
    /// </para>
    /// <para>
    /// 列、表、别名、ORDER BY / GROUP BY 的标识符在渲染时按方言加定界符；WHERE / HAVING 的
    /// 条件片段由调用方撰写，其中的列名不会被自动定界。
    /// </para>
    /// </remarks>
    class SelectQuery final
    {
    public:
        /// <summary>构造一个空查询，方言在构造时固定，之后不可更改。</summary>
        /// <param name="dialect">目标方言；默认 <c>Generic</c>（ANSI 风格）。</param>
        explicit SelectQuery(SqlDialect dialect_ = SqlDialect::Generic)
            : dialect(dialect_)
        {}

        /// <summary>设置 FROM 项，可重复调用（后一次覆盖前一次）。</summary>
        /// <param name="table">表名，允许含 schema 前缀（会被整体定界）；传空串时 <c>ToSql</c> 返回空串。</param>
        /// <param name="alias">可选别名，会生成 <c>AS 别名</c>；空串表示不加别名。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        SelectQuery& From(const String& table, const String& alias = String())
        {
            this->table = table;
            this->alias = alias;
            return *this;
        }

        /// <summary>设置投影列，覆盖之前设置的内容。</summary>
        /// <param name="columns">列名列表（裸名，渲染时定界）；传空列表表示 <c>*</c>。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>不支持 <c>COUNT(*)</c> 这类表达式——它会被当成一个整体标识符而定界。</remarks>
        SelectQuery& Select(const Collections::List<String>& columns)
        {
            selectColumns = columns;
            return *this;
        }

        /// <summary>追加一个带参数的条件，多个条件之间用 <c>AND</c> 连接。</summary>
        /// <param name="condition">
        /// 条件片段，其中的 <c>?</c> 会被替换成该方言的参数引用（如 <c>[x]=?</c> 变成 <c>[x]=@p0</c>）。
        /// 片段里的列名由调用方自行撰写与定界，本方法不改写除 <c>?</c> 之外的任何字符。
        /// </param>
        /// <param name="parameterName">参数名，可带 <c>@</c> / <c>$</c> / <c>:</c> 前缀（会被剥掉），存进参数表时一律是裸名。</param>
        /// <param name="value">参数文本值，只进参数表，绝不拼进 SQL。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>
        /// 参数按调用顺序追加，PostgreSql 的 <c>$n</c> 编号也按这个顺序生成；因此应先写 WHERE 再写 HAVING，
        /// 否则参数编号会与 SQL 中出现的先后不一致（仍然合法，只是可读性差）。
        /// 条件里若没有 <c>?</c>，该参数仍会进入参数表却不会被 SQL 引用——那是调用方错误，
        /// 无参条件请用 <c>WhereRaw</c>。
        /// </remarks>
        SelectQuery& Where(const String& condition, const String& parameterName, const String& value)
        {
            const String bareName = Implementation::NormalizeParameterName(parameterName);
            const String reference = Implementation::ParameterReference(dialect, parameters.Count(), bareName);
            parameters.PushBack(SqlParameter{ bareName, value });
            whereParts.PushBack(Implementation::ReplacePlaceholder(condition, reference));
            return *this;
        }

        /// <summary>追加一个原样拼接的条件，不产生参数。</summary>
        /// <param name="condition">完整的条件文本，例如 <c>"deleted_at IS NULL"</c>。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>
        /// <b>危险</b>：文本原样进入 SQL，不做任何转义或改写。若其中含来自用户的拼接结果，
        /// 直接就构成 SQL 注入。只在两种情况下使用：(1) 整个条件是编译期常量；
        /// (2) 调用方已把用户输入自己转成参数并显式写过占位符。
        /// 能用 <c>Where</c> 就别用这个。
        /// </remarks>
        SelectQuery& WhereRaw(const String& condition)
        {
            whereParts.PushBack(condition);
            return *this;
        }

        /// <summary>追加一个排序项，多个排序项之间用逗号连接。</summary>
        /// <param name="column">列名（裸名，渲染时定界）；不接受表达式。</param>
        /// <param name="descending">true 生成 <c>DESC</c>，false 生成 <c>ASC</c>。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>SQL Server 的分页片段要求语句带 ORDER BY，<c>Limit</c> 之前至少调用一次本方法（或自行保证）。</remarks>
        SelectQuery& OrderBy(const String& column, bool descending = false)
        {
            orderTerms.PushBack(OrderTerm{ column, descending });
            return *this;
        }

        /// <summary>追加一个分组列，多个分组列之间用逗号连接。</summary>
        /// <param name="column">列名（裸名，渲染时定界）；不接受 <c>CASE</c> 等表达式。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        SelectQuery& GroupBy(const String& column)
        {
            groupColumns.PushBack(column);
            return *this;
        }

        /// <summary>追加一个 HAVING 条件，占位符契约与 <c>Where</c> 完全相同。</summary>
        /// <param name="condition">条件片段，含一个 <c>?</c>。</param>
        /// <param name="parameterName">参数名（可带前缀，会被剥掉）。</param>
        /// <param name="value">参数文本值。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>多个 HAVING 条件之间用 <c>AND</c> 连接。</remarks>
        SelectQuery& Having(const String& condition, const String& parameterName, const String& value)
        {
            const String bareName = Implementation::NormalizeParameterName(parameterName);
            const String reference = Implementation::ParameterReference(dialect, parameters.Count(), bareName);
            parameters.PushBack(SqlParameter{ bareName, value });
            havingParts.PushBack(Implementation::ReplacePlaceholder(condition, reference));
            return *this;
        }

        /// <summary>设置分页，覆盖之前的设置。</summary>
        /// <param name="count">最大行数；小于等于 0 表示不限。</param>
        /// <param name="offset">跳过行数；小于等于 0 视为 0。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>片段形态由 <c>SqlDialectInfo::LimitClause</c> 决定，SQL Server 下会生成 OFFSET ... FETCH 形式。</remarks>
        SelectQuery& Limit(Int32 count, Int32 offset = 0)
        {
            limitCount = count;
            limitOffset = offset;
            return *this;
        }

        /// <summary>按当前状态渲染完整 SQL。</summary>
        /// <returns>SQL 文本；表名为空时返回空串。</returns>
        /// <remarks>
        /// 本方法不修改对象（可重复调用，结果相同），也不做任何转义以外的事情——参数值不在文本里。
        /// 子句顺序固定为 SELECT / FROM / WHERE / GROUP BY / HAVING / ORDER BY / 分页。
        /// </remarks>
        [[nodiscard]] String ToSql() const
        {
            if (table.IsEmpty())
            {
                return String();
            }

            String sql("SELECT ");
            if (selectColumns.Count() == 0)
            {
                sql += "*";
            }
            else
            {
                const SizeType selectColumnsCount = selectColumns.Count();
                for (SizeType i = 0; i < selectColumnsCount; ++i)
                {
                    if (i > 0)
                    {
                        sql += ",";
                    }
                    sql += SqlDialectInfo::QuoteIdentifier(dialect, selectColumns[i]);
                }
            }

            sql += " FROM ";
            sql += SqlDialectInfo::QuoteIdentifier(dialect, table);
            if (!alias.IsEmpty())
            {
                sql += " AS ";
                sql += SqlDialectInfo::QuoteIdentifier(dialect, alias);
            }

            AppendConjunction(sql, " WHERE ", whereParts);
            if (groupColumns.Count() > 0)
            {
                sql += " GROUP BY ";
                const SizeType groupColumnsCount = groupColumns.Count();
                for (SizeType i = 0; i < groupColumnsCount; ++i)
                {
                    if (i > 0)
                    {
                        sql += ",";
                    }
                    sql += SqlDialectInfo::QuoteIdentifier(dialect, groupColumns[i]);
                }
            }
            AppendConjunction(sql, " HAVING ", havingParts);

            if (orderTerms.Count() > 0)
            {
                sql += " ORDER BY ";
                const SizeType orderTermsCount = orderTerms.Count();
                for (SizeType i = 0; i < orderTermsCount; ++i)
                {
                    if (i > 0)
                    {
                        sql += ",";
                    }
                    sql += SqlDialectInfo::QuoteIdentifier(dialect, orderTerms[i].Column);
                    sql += orderTerms[i].Descending ? " DESC" : " ASC";
                }
            }

            const String limitText = SqlDialectInfo::LimitClause(dialect, limitCount, limitOffset);
            if (!limitText.IsEmpty())
            {
                sql += " ";
                sql += limitText;
            }
            return sql;
        }

        /// <summary>参数表（只读视图），顺序即 SQL 中参数出现的顺序。</summary>
        /// <returns>内部列表的常量引用，生命周期同本对象；渲染 SQL 不会改变它。</returns>
        [[nodiscard]] const Collections::List<SqlParameter>& Parameters() const noexcept
        {
            return parameters;
        }

        /// <summary>参数个数，等价于 <c>Parameters().Count()</c>。</summary>
        /// <returns>已累积的参数数量；没有任何 Where / Having 时为 0。</returns>
        [[nodiscard]] SizeType ParameterCount() const noexcept
        {
            return parameters.Count();
        }

    private:
        /// <summary>类型 <c>OrderTerm</c>：职责与用法见下列公开成员。</summary>
        struct OrderTerm
        {
            /// <summary>字段 <c>Column</c>：保存所属类型的状态。</summary>
            String Column;
            /// <summary>字段 <c>Descending</c>：保存所属类型的状态。</summary>
            bool Descending = false;
        };

        static void AppendConjunction(String& sql, const char* leadIn,
                                      const Collections::List<String>& parts)
        {
            if (parts.Count() == 0)
            {
                return;
            }
            sql += leadIn;
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                if (i > 0)
                {
                    sql += " AND ";
                }
                sql += parts[i];
            }
        }

        SqlDialect dialect;
        String table;
        String alias;
        Collections::List<String> selectColumns;
        Collections::List<String> whereParts;
        Collections::List<String> groupColumns;
        Collections::List<String> havingParts;
        Collections::List<OrderTerm> orderTerms;
        Collections::List<SqlParameter> parameters;
        Int32 limitCount = 0;
        Int32 limitOffset = 0;
    };

    // ========================================================================
    //  InsertQuery
    // ========================================================================
    /// <summary>
    /// 单行 INSERT 构造器：每调用一次 <c>Set</c> 产生一列，并自动占用一个参数名。
    /// </summary>
    /// <remarks>
    /// 不支持多行 VALUES、INSERT ... SELECT，也不生成 <c>DEFAULT</c> 占位；
    /// 只需要部分列时，未列出的列必须由数据库端有默认值。
    /// </remarks>
    class InsertQuery final
    {
    public:
        /// <summary>构造一条针对指定表的插入语句。</summary>
        /// <param name="table">目标表名，允许含 schema 前缀；空串时 <c>ToSql</c> 返回空串。</param>
        /// <param name="dialect">目标方言，默认 <c>Generic</c>。</param>
        explicit InsertQuery(const String& table, SqlDialect dialect_ = SqlDialect::Generic)
            : dialect(dialect_)
            , targetTable(table)
        {}

        /// <summary>追加一列及其值，参数名自动取 <c>p0</c>、<c>p1</c>……</summary>
        /// <param name="column">列名（裸名，渲染时定界）。</param>
        /// <param name="value">该列的文本值，只进参数表，不拼进 SQL。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>
        /// 列顺序与参数顺序严格按调用顺序一一对应；同一列重复 <c>Set</c> 会生成重复的列名，
        /// 数据库通常直接报错（本层不去重，保持"你写什么就是什么"）。
        /// </remarks>
        InsertQuery& Set(const String& column, const String& value)
        {
            const String name = String("p") + Implementation::IntToText(static_cast<Int32>(parameters.Count()));
            columns.PushBack(column);
            parameters.PushBack(SqlParameter{ name, value });
            return *this;
        }

        /// <summary>渲染 <c>INSERT INTO 表 (列...) VALUES (参数...)</c>。</summary>
        /// <returns>SQL 文本；表名为空或一个 <c>Set</c> 都没有时返回空串（后者无法构成合法语句）。</returns>
        /// <remarks>参数引用按方言生成：命名方言得到 <c>@p0</c>，PostgreSql 得到 <c>$1</c>，MySql / Sqlite 得到 <c>?</c>。</remarks>
        [[nodiscard]] String ToSql() const
        {
            if (targetTable.IsEmpty() || columns.Count() == 0)
            {
                return String();
            }

            String sql("INSERT INTO ");
            sql += SqlDialectInfo::QuoteIdentifier(dialect, targetTable);
            sql += " (";
            const SizeType columnsCount = columns.Count();
            for (SizeType i = 0; i < columnsCount; ++i)
            {
                if (i > 0)
                {
                    sql += ",";
                }
                sql += SqlDialectInfo::QuoteIdentifier(dialect, columns[i]);
            }
            sql += ") VALUES (";
            const SizeType parametersCount = parameters.Count();
            for (SizeType i = 0; i < parametersCount; ++i)
            {
                if (i > 0)
                {
                    sql += ",";
                }
                sql += Implementation::ParameterReference(dialect, i, parameters[i].Name);
            }
            sql += ")";
            return sql;
        }

        /// <summary>参数表（只读），顺序与 <c>Set</c> 的调用顺序一致。</summary>
        /// <returns>内部列表的常量引用，生命周期同本对象。</returns>
        [[nodiscard]] const Collections::List<SqlParameter>& Parameters() const noexcept
        {
            return parameters;
        }

    private:
        SqlDialect dialect;
        String targetTable;
        Collections::List<String> columns;
        Collections::List<SqlParameter> parameters;
    };

    // ========================================================================
    //  UpdateQuery
    // ========================================================================
    /// <summary>
    /// UPDATE 构造器：SET 列表 + 可选 WHERE，参数按调用顺序编号。
    /// </summary>
    /// <remarks>
    /// WHERE 用 <c>AND</c> 连接；不调用 <c>Where</c> / <c>WhereRaw</c> 时 SQL 里没有 WHERE 子句，
    /// 会更新整张表——这是合法语句，但通常不是想要的，调用方应自行确认。
    /// </remarks>
    class UpdateQuery final
    {
    public:
        /// <summary>构造一条针对指定表的更新语句。</summary>
        /// <param name="table">目标表名，允许含 schema 前缀；空串时 <c>ToSql</c> 返回空串。</param>
        /// <param name="dialect">目标方言，默认 <c>Generic</c>。</param>
        explicit UpdateQuery(const String& table, SqlDialect dialect_ = SqlDialect::Generic)
            : dialect(dialect_)
            , targetTable(table)
        {}

        /// <summary>追加一个 <c>列=参数</c> 赋值，参数名自动取 <c>p0</c>、<c>p1</c>……</summary>
        /// <param name="column">列名（裸名，渲染时定界）。</param>
        /// <param name="value">该列的文本值，只进参数表，不拼进 SQL。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        UpdateQuery& Set(const String& column, const String& value)
        {
            const String name = String("p") + Implementation::IntToText(static_cast<Int32>(parameters.Count()));
            assignments.PushBack(column);
            parameters.PushBack(SqlParameter{ name, value });
            return *this;
        }

        /// <summary>追加一个带参数的 WHERE 条件，多个条件之间用 <c>AND</c> 连接。</summary>
        /// <param name="condition">条件片段，其中的 <c>?</c> 会被替换成方言对应的参数引用。</param>
        /// <param name="parameterName">参数名，可带前缀（会被剥掉）。</param>
        /// <param name="value">参数文本值。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>参数编号接在 SET 参数之后，因此 SET 的 <c>p0/p1</c> 不会被 WHERE 覆盖。</remarks>
        UpdateQuery& Where(const String& condition, const String& parameterName, const String& value)
        {
            const String bareName = Implementation::NormalizeParameterName(parameterName);
            const String reference = Implementation::ParameterReference(dialect, parameters.Count(), bareName);
            parameters.PushBack(SqlParameter{ bareName, value });
            whereParts.PushBack(Implementation::ReplacePlaceholder(condition, reference));
            return *this;
        }

        /// <summary>追加一个原样拼接的 WHERE 条件，不产生参数。</summary>
        /// <param name="condition">完整条件文本。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>
        /// <b>危险</b>：不做任何转义，用户输入直接拼进来就是 SQL 注入。仅用于编译期常量条件，
        /// 或调用方已经自行参数化的片段。能用 <c>Where</c> 就别用这个。
        /// </remarks>
        UpdateQuery& WhereRaw(const String& condition)
        {
            whereParts.PushBack(condition);
            return *this;
        }

        /// <summary>渲染 <c>UPDATE 表 SET ... WHERE ...</c>。</summary>
        /// <returns>
        /// SQL 文本。**没有任何 <c>Set</c> 时返回空串**——<c>UPDATE t SET</c> 不是合法 SQL，
        /// 调用方应把空串视为"忘记设置字段"的错误而不是可执行语句。
        /// 表名为空时同样返回空串。
        /// </returns>
        [[nodiscard]] String ToSql() const
        {
            if (targetTable.IsEmpty() || assignments.Count() == 0)
            {
                return String();
            }

            String sql("UPDATE ");
            sql += SqlDialectInfo::QuoteIdentifier(dialect, targetTable);
            sql += " SET ";
            const SizeType assignmentsCount = assignments.Count();
            for (SizeType i = 0; i < assignmentsCount; ++i)
            {
                if (i > 0)
                {
                    sql += ",";
                }
                sql += SqlDialectInfo::QuoteIdentifier(dialect, assignments[i]);
                sql += "=";
                sql += Implementation::ParameterReference(dialect, i, parameters[i].Name);
            }

            if (whereParts.Count() > 0)
            {
                sql += " WHERE ";
                const SizeType wherePartsCount = whereParts.Count();
                for (SizeType i = 0; i < wherePartsCount; ++i)
                {
                    if (i > 0)
                    {
                        sql += " AND ";
                    }
                    sql += whereParts[i];
                }
            }
            return sql;
        }

        /// <summary>参数表（只读），顺序为 SET 在前、WHERE 在后。</summary>
        /// <returns>内部列表的常量引用，生命周期同本对象。</returns>
        [[nodiscard]] const Collections::List<SqlParameter>& Parameters() const noexcept
        {
            return parameters;
        }

    private:
        SqlDialect dialect;
        String targetTable;
        Collections::List<String> assignments;
        Collections::List<String> whereParts;
        Collections::List<SqlParameter> parameters;
    };

    // ========================================================================
    //  DeleteQuery
    // ========================================================================
    /// <summary>
    /// DELETE 构造器：只生成 <c>DELETE FROM 表 [WHERE ...]</c>。
    /// </summary>
    /// <remarks>
    /// 不生成 <c>TRUNCATE</c>，也不支持 <c>DELETE ... USING</c> / 多表删除；
    /// 复杂场景请直接写 SQL 再交给 <c>SqlBuilder::Bind</c> 处理占位符。
    /// </remarks>
    class DeleteQuery final
    {
    public:
        /// <summary>构造一条针对指定表的删除语句。</summary>
        /// <param name="table">目标表名，允许含 schema 前缀；空串时 <c>ToSql</c> 返回空串。</param>
        /// <param name="dialect">目标方言，默认 <c>Generic</c>。</param>
        explicit DeleteQuery(const String& table, SqlDialect dialect_ = SqlDialect::Generic)
            : dialect(dialect_)
            , targetTable(table)
        {}

        /// <summary>追加一个带参数的 WHERE 条件，多个条件之间用 <c>AND</c> 连接。</summary>
        /// <param name="condition">条件片段，其中的 <c>?</c> 会被替换成方言对应的参数引用。</param>
        /// <param name="parameterName">参数名，可带前缀（会被剥掉）。</param>
        /// <param name="value">参数文本值。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        DeleteQuery& Where(const String& condition, const String& parameterName, const String& value)
        {
            const String bareName = Implementation::NormalizeParameterName(parameterName);
            const String reference = Implementation::ParameterReference(dialect, parameters.Count(), bareName);
            parameters.PushBack(SqlParameter{ bareName, value });
            whereParts.PushBack(Implementation::ReplacePlaceholder(condition, reference));
            return *this;
        }

        /// <summary>追加一个原样拼接的 WHERE 条件，不产生参数。</summary>
        /// <param name="condition">完整条件文本。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>
        /// <b>危险</b>：不做任何转义，用户输入直接拼进来就是 SQL 注入。仅用于编译期常量条件，
        /// 或调用方已经自行参数化的片段。能用 <c>Where</c> 就别用这个。
        /// </remarks>
        DeleteQuery& WhereRaw(const String& condition)
        {
            whereParts.PushBack(condition);
            return *this;
        }

        /// <summary>渲染删除语句。</summary>
        /// <returns>
        /// SQL 文本；表名为空时返回空串。**没调用过 <c>Where</c> / <c>WhereRaw</c> 时生成的是
        /// 无 WHERE 的 <c>DELETE FROM 表</c>，会清空整张表**——语句合法，但调用方必须自己确认这不是误用。
        /// </returns>
        [[nodiscard]] String ToSql() const
        {
            if (targetTable.IsEmpty())
            {
                return String();
            }

            String sql("DELETE FROM ");
            sql += SqlDialectInfo::QuoteIdentifier(dialect, targetTable);
            if (whereParts.Count() > 0)
            {
                sql += " WHERE ";
                const SizeType wherePartsCount = whereParts.Count();
                for (SizeType i = 0; i < wherePartsCount; ++i)
                {
                    if (i > 0)
                    {
                        sql += " AND ";
                    }
                    sql += whereParts[i];
                }
            }
            return sql;
        }

        /// <summary>参数表（只读），顺序即 WHERE 中参数出现的顺序。</summary>
        /// <returns>内部列表的常量引用，生命周期同本对象。</returns>
        [[nodiscard]] const Collections::List<SqlParameter>& Parameters() const noexcept
        {
            return parameters;
        }

    private:
        SqlDialect dialect;
        String targetTable;
        Collections::List<String> whereParts;
        Collections::List<SqlParameter> parameters;
    };

    // ========================================================================
    //  SqlBuilder —— 面向手写 SQL 的占位符工具
    // ========================================================================
    /// <summary>
    /// 处理"已经有 SQL 模板"的场景：把通用 <c>?</c> 占位符改写成方言写法，并收集参数。
    /// </summary>
    /// <remarks>
    /// 这些函数都只做文本替换与列表追加，不解析 SQL、不感知语句类型。
    /// 模板里若出现字符串常量或注释中的 <c>?</c>，同样会被当作占位符——手写模板时请避开。
    /// </remarks>
    class SqlBuilder final
    {
    public:
        /// <summary>按方言把 <c>?</c> 占位符替换为编号参数，并按顺序收集值。</summary>
        /// <param name="templateSql">含 <c>?</c> 的 SQL 模板；问号个数必须与 <paramref name="values"/> 一致。</param>
        /// <param name="dialect">目标方言，决定替换成 <c>@p0</c>、<c>$1</c> 还是保持 <c>?</c>。</param>
        /// <param name="values">按占位符出现顺序排列的文本值。</param>
        /// <param name="parameters">输出参数表，新参数追加在已有元素之后，编号接续其 <c>Count()</c>。</param>
        /// <returns>改写后的 SQL；数量不一致时返回空串且不修改 <paramref name="parameters"/>。</returns>
        /// <remarks>
        /// <para>
        /// 命名方言（Generic / SqlServer）得到 <c>@p0</c>、<c>@p1</c>；PostgreSql 得到 <c>$1</c>、<c>$2</c>
        /// （从 1 开始）；MySql / Sqlite 的 SQL 保持 <c>?</c> 不变，只把值按顺序塞进参数表。
        /// </para>
        /// <para>
        /// 追加而非清空，是为了让调用方能分多段拼一条语句：第二段调用会自动从 <c>p3</c> / <c>$4</c> 继续编号。
        /// 数量校验在写入前完成，失败时参数表保持原样，便于调用方重试或报错。
        /// </para>
        /// </remarks>
        [[nodiscard]] static String Bind(const String& templateSql, SqlDialect dialect,
                                         const Collections::List<String>& values,
                                         Collections::List<SqlParameter>& parameters)
        {
            if (Implementation::CountPlaceholders(templateSql) != values.Count())
            {
                return String();
            }

            const SizeType base = parameters.Count();
            String result;
            SizeType start = 0;
            SizeType found = templateSql.IndexOf('?');
            SizeType valueIndex = 0;
            while (found != InvalidIndex)
            {
                result.Append(templateSql.SubString(start, found - start));

                const String name = String("p") + Implementation::IntToText(static_cast<Int32>(base + valueIndex));
                parameters.PushBack(SqlParameter{ name, values[valueIndex] });
                result += Implementation::ParameterReference(dialect, base + valueIndex, name);

                ++valueIndex;
                start = found + 1;
                found = templateSql.IndexOf('?', start);
            }
            result.Append(templateSql.SubString(start));
            return result;
        }

        /// <summary>把一组值拼成 <c>IN (...)</c> 需要的括号列表，每个值占一个参数。</summary>
        /// <param name="values">参与 IN 的文本值。</param>
        /// <param name="dialect">目标方言，决定括号里的引用写法。</param>
        /// <param name="parameters">输出参数表，新参数追加在已有元素之后。</param>
        /// <param name="prefix">参数名前缀，默认 <c>p</c>，即 <c>p0</c>、<c>p1</c>……</param>
        /// <returns>
        /// 形如 <c>(@p0,@p1,@p2)</c> 的片段；<paramref name="values"/> 为空时返回空串
        /// （<c>IN ()</c> 在所有方言里都是语法错误，调用方应据此跳过整个条件）。
        /// </returns>
        /// <remarks>
        /// 值本身只进参数表，不会被拼进括号里，因此不需要对引号做任何处理，天然免疫注入。
        /// 编号同样接续 <paramref name="parameters"/> 的现有长度，可与 <c>Bind</c> 混用。
        /// </remarks>
        [[nodiscard]] static String InList(const Collections::List<String>& values, SqlDialect dialect,
                                           Collections::List<SqlParameter>& parameters,
                                           const String& prefix = String("p"))
        {
            if (values.Count() == 0)
            {
                return String();
            }

            const SizeType base = parameters.Count();
            String result("(");
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (i > 0)
                {
                    result += ",";
                }
                const String name = prefix + Implementation::IntToText(static_cast<Int32>(base + i));
                parameters.PushBack(SqlParameter{ name, values[i] });
                result += Implementation::ParameterReference(dialect, base + i, name);
            }
            result += ")";
            return result;
        }

        /// <summary>校验字符串能否安全地当作一个未定界的标识符拼进 SQL。</summary>
        /// <param name="identifier">待校验的列名 / 表名。</param>
        /// <returns>非空且全部字符都属于 ASCII 字母、数字、下划线时返回 true。</returns>
        /// <remarks>
        /// 用于挡住 <c>a-b</c>、<c>a;drop</c>、<c>a b</c>、<c>a)</c> 这类会把语句改写出别的结构（或直接语法错误）的输入。
        /// 它只做白名单字符检查：通过检查不代表对象存在，也不处理非 ASCII 标识符（中文列名会被拒绝，
        /// 那种情况应改用 <c>SqlDialectInfo::QuoteIdentifier</c> 定界后再拼）。
        /// </remarks>
        [[nodiscard]] static bool IsSafeIdentifier(const String& identifier) noexcept
        {
            if (identifier.IsEmpty())
            {
                return false;
            }
            const SizeType identifierLength = identifier.Length();
            for (SizeType i = 0; i < identifierLength; ++i)
            {
                const char ch = identifier[i];
                const bool allowed = (ch >= 'A' && ch <= 'Z')
                    || (ch >= 'a' && ch <= 'z')
                    || (ch >= '0' && ch <= '9')
                    || ch == '_';
                if (!allowed)
                {
                    return false;
                }
            }
            return true;
        }
    };

}  // namespace ASL::Data
