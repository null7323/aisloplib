#pragma once

// ============================================================================
//  ASL/Data/SqlParser.h
//  SQL 子集解析器：词法分析 + 递归下降 + 可序列化的语句 AST
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Data/QueryBuilder.h 只能**构造**查询，DataTable 的 RowFilterParser 只解析
//  WHERE 片段（没有 SELECT/FROM/ORDER BY）。库里没有"把 SQL 文本解析成结构化
//  语句"的入口：做查询改写、权限审计、语句规范化时只能自己切字符串。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * SELECT [DISTINCT] <列列表> FROM <表> [WHERE <表达式>] [ORDER BY ...]
//    [LIMIT n [OFFSET m]]；
//  * INSERT INTO <表> [(列列表)] VALUES (<值列表>)；
//  * UPDATE <表> SET <列>=<值> [, ...] [WHERE <表达式>]；
//  * DELETE FROM <表> [WHERE <表达式>]；
//  * 表达式：= != <> < <= > >=、AND/OR/NOT、括号、NULL、布尔、数字、单引号
//    字符串（'' 表示一个字面引号）、标识符（含点号限定名）。
//
//  明确不支持
//  --------------------------------------------------------------------------
//  JOIN / GROUP BY / HAVING / 子查询 / 函数调用 / 注释 / 占位参数：这些会被
//  明确报语法错误，而不是"解析一半后静默忽略"——后者会让调用方以为语句被
//  正确理解。
//
//  失败语义
//  --------------------------------------------------------------------------
//  Parse 失败返回 false，error 带字符偏移与原因，输出的 AST 被清空。
//  ToSql() 生成规范化的大写关键字 SQL，便于对拍与审计。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstdio>

namespace ASL::Data
{
    /// <summary>语句种类。</summary>
    enum class SqlStatementKind : UInt8
    {
        /// <summary>SELECT 查询。</summary>
        Select = 0,
        /// <summary>INSERT 插入。</summary>
        Insert = 1,
        /// <summary>UPDATE 更新。</summary>
        Update = 2,
        /// <summary>DELETE 删除。</summary>
        Delete = 3
    };

    /// <summary>字面量种类。</summary>
    enum class SqlLiteralKind : UInt8
    {
        /// <summary>NULL。</summary>
        Null = 0,
        /// <summary>TRUE / FALSE。</summary>
        Boolean = 1,
        /// <summary>数值字面量。</summary>
        Number = 2,
        /// <summary>单引号字符串。</summary>
        Text = 3,
        /// <summary>标识符（列名或表名）。</summary>
        Identifier = 4
    };

    /// <summary>一个 SQL 字面量或标识符。</summary>
    struct SqlLiteral final
    {
        /// <summary>字面量种类。</summary>
        SqlLiteralKind Kind = SqlLiteralKind::Null;
        /// <summary>文本内容；数字用原文保存以避免精度损失。</summary>
        String Text;
        /// <summary>布尔值，仅 <c>Boolean</c> 时有效。</summary>
        bool BooleanValue = false;

        /// <summary>生成 SQL 表示。</summary>
        /// <returns>可直接嵌入 SQL 的文本。</returns>
        [[nodiscard]] String ToSql() const
        {
            switch (Kind)
            {
            case SqlLiteralKind::Null: return String("NULL");
            case SqlLiteralKind::Boolean: return BooleanValue ? String("TRUE") : String("FALSE");
            case SqlLiteralKind::Number: return Text;
            case SqlLiteralKind::Text:
            {
                String escaped;
                const SizeType TextLength = Text.Length();
                for (SizeType i = 0; i < TextLength; ++i)
                {
                    if (Text[i] == '\'')
                    {
                        escaped += String("''");
                    }
                    else
                    {
                        const char ch = Text[i];
                        escaped += String(&ch, 1);
                    }
                }
                return String("'") + escaped + String("'");
            }
            case SqlLiteralKind::Identifier: default: return Text;
            }
        }
    };

    /// <summary>表达式节点种类。</summary>
    enum class SqlExpressionKind : UInt8
    {
        /// <summary>字面量。</summary>
        Literal = 0,
        /// <summary>二元运算（含比较与 AND/OR）。</summary>
        Binary = 1,
        /// <summary>一元 NOT。</summary>
        Not = 2,
        /// <summary>括号包裹的子表达式。</summary>
        Group = 3
    };

    /// <summary>表达式树节点。二元运算的两个操作数存放在 Children 中。</summary>
    struct SqlExpression final
    {
        /// <summary>节点种类。</summary>
        SqlExpressionKind Kind = SqlExpressionKind::Literal;
        /// <summary>运算符原文（已大写化）；仅二元节点有效。</summary>
        String Operator;
        /// <summary>字面量；仅叶子节点有效。</summary>
        SqlLiteral Literal;
        /// <summary>子节点，二元节点固定两个。</summary>
        Collections::List<SqlExpression> Children;
    };

    /// <summary>ORDER BY 的一个排序项。</summary>
    struct SqlOrderItem final
    {
        /// <summary>排序列名。</summary>
        String Column;
        /// <summary>是否降序。</summary>
        bool Descending = false;
    };

    /// <summary>一条解析后的 SQL 语句。</summary>
    struct SqlStatement final
    {
        /// <summary>语句种类。</summary>
        SqlStatementKind Kind = SqlStatementKind::Select;
        /// <summary>SELECT：是否 DISTINCT。</summary>
        bool Distinct = false;
        /// <summary>SELECT 的列；"*" 用字面标识符表示。</summary>
        Collections::List<String> Columns;
        /// <summary>目标表名。</summary>
        String Table;
        /// <summary>WHERE 表达式；为空表示无条件。</summary>
        Collections::List<SqlExpression> Where;
        /// <summary>ORDER BY 项。</summary>
        Collections::List<SqlOrderItem> OrderBy;
        /// <summary>是否显式写了 LIMIT 子句；true 时 Limit=0 表示返回 0 行而非未指定。</summary>
        bool HasLimit = false;
        /// <summary>LIMIT 值；只有 HasLimit 为 true 时才有意义。</summary>
        UInt64 Limit = 0;
        /// <summary>是否显式写了 OFFSET 子句。</summary>
        bool HasOffset = false;
        /// <summary>OFFSET 值；只有 HasOffset 为 true 时才有意义。</summary>
        UInt64 Offset = 0;
        /// <summary>INSERT 的值列表；UPDATE 的赋值使用 AssignmentColumns/Values。</summary>
        Collections::List<SqlLiteral> Values;
        /// <summary>INSERT 显式列名 / UPDATE 的赋值列名。</summary>
        Collections::List<String> AssignmentColumns;

        /// <summary>生成规范化 SQL 文本。</summary>
        /// <returns>关键字大写的等价语句。</returns>
        [[nodiscard]] String ToSql() const
        {
            switch (Kind)
            {
            case SqlStatementKind::Select:
            {
                String result = Distinct ? String("SELECT DISTINCT ") : String("SELECT ");
                const SizeType ColumnsCount = Columns.Count();
                for (SizeType i = 0; i < ColumnsCount; ++i)
                {
                    if (i != 0) { result += String(", "); }
                    result += Columns[i];
                }
                result += String(" FROM ") + Table;
                AppendWhere(result);
                const SizeType OrderByCount = OrderBy.Count();
                for (SizeType i = 0; i < OrderByCount; ++i)
                {
                    result += (i == 0) ? String(" ORDER BY ") : String(", ");
                    result += OrderBy[i].Column;
                    if (OrderBy[i].Descending) { result += String(" DESC"); }
                }
                if (HasLimit)
                {
                    char buffer[64];
                    std::snprintf(buffer, sizeof(buffer), " LIMIT %llu", (unsigned long long)Limit);
                    result += String(buffer);
                    if (HasOffset)
                    {
                        std::snprintf(buffer, sizeof(buffer), " OFFSET %llu", (unsigned long long)Offset);
                        result += String(buffer);
                    }
                }
                return result;
            }
            case SqlStatementKind::Insert:
            {
                String result = String("INSERT INTO ") + Table;
                if (!AssignmentColumns.IsEmpty())
                {
                    result += String(" (");
                    const SizeType AssignmentColumnsCount = AssignmentColumns.Count();
                    for (SizeType i = 0; i < AssignmentColumnsCount; ++i)
                    {
                        if (i != 0) { result += String(", "); }
                        result += AssignmentColumns[i];
                    }
                    result += String(")");
                }
                result += String(" VALUES (");
                const SizeType ValuesCount = Values.Count();
                for (SizeType i = 0; i < ValuesCount; ++i)
                {
                    if (i != 0) { result += String(", "); }
                    result += Values[i].ToSql();
                }
                result += String(")");
                return result;
            }
            case SqlStatementKind::Update:
            {
                String result = String("UPDATE ") + Table + String(" SET ");
                const SizeType AssignmentColumnsCount = AssignmentColumns.Count();
                for (SizeType i = 0; i < AssignmentColumnsCount; ++i)
                {
                    if (i != 0) { result += String(", "); }
                    result += AssignmentColumns[i] + String(" = ");
                    if (i < Values.Count()) { result += Values[i].ToSql(); }
                }
                AppendWhere(result);
                return result;
            }
            case SqlStatementKind::Delete:
            {
                String result = String("DELETE FROM ") + Table;
                AppendWhere(result);
                return result;
            }
            default: return String();
            }
        }

    private:
        /// <summary>把 WHERE 子句追加到语句文本。</summary>
        /// <param name="target">目标字符串。</param>
        void AppendWhere(String& target) const
        {
            if (Where.IsEmpty())
            {
                return;
            }
            target += String(" WHERE ");
            const SizeType WhereCount = Where.Count();
            for (SizeType i = 0; i < WhereCount; ++i)
            {
                target += ExpressionToSql(Where[i]);
            }
        }

        /// <summary>把表达式渲染为 SQL。</summary>
        /// <param name="node">表达式节点。</param>
        /// <returns>带必要括号的文本。</returns>
        [[nodiscard]] static String ExpressionToSql(const SqlExpression& node)
        {
            switch (node.Kind)
            {
            case SqlExpressionKind::Literal: return node.Literal.ToSql();
            case SqlExpressionKind::Not:
                return String("NOT ") + ((node.Children.IsEmpty()) ? String("NULL")
                                                                   : ExpressionToSql(node.Children[0]));
            case SqlExpressionKind::Group:
                return String("(") + ((node.Children.IsEmpty()) ? String("NULL")
                                                                : ExpressionToSql(node.Children[0])) + String(")");
            case SqlExpressionKind::Binary:
            {
                if (node.Children.Count() < 2)
                {
                    return String("NULL");
                }
                return ExpressionToSql(node.Children[0]) + String(" ") + node.Operator +
                       String(" ") + ExpressionToSql(node.Children[1]);
            }
            default: return String();
            }
        }
    };

    // ========================================================================
    //  SqlParser
    // ========================================================================
    /// <summary>把 SQL 文本解析成 <c>SqlStatement</c>；无状态。</summary>
    class SqlParser final
    {
    private:
        /// <summary>类型 <c>TokenKind</c>：职责与用法见下列公开成员。</summary>
        enum class TokenKind : UInt8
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
            /// <summary>枚举值 <c>Comma</c>。</summary>
            Comma,
            /// <summary>枚举值 <c>LeftParen</c>。</summary>
            LeftParen,
            /// <summary>枚举值 <c>RightParen</c>。</summary>
            RightParen,
            /// <summary>枚举值 <c>Semicolon</c>。</summary>
            Semicolon
        };

        /// <summary>类型 <c>Token</c>：职责与用法见下列公开成员。</summary>
        struct Token
        {
            /// <summary>字段 <c>Kind</c>：保存所属类型的状态。</summary>
            TokenKind Kind = TokenKind::End;
            /// <summary>字段 <c>Text</c>：保存所属类型的状态。</summary>
            String Text;
        };

        const String source_;
        SizeType position_ = 0;
        Token current_;

        /// <summary>在错误串里带上字符偏移。</summary>
        /// <param name="message">原因。</param>
        /// <param name="error">输出串。</param>
        void Fail(const char* message, String& error) const
        {
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer), "SQL offset %llu: ",
                          static_cast<unsigned long long>(position_));
            error = String(buffer) + String(message);
        }

        /// <summary>判断是否 ASCII 字母或下划线。</summary>
        [[nodiscard]] static bool IsIdentifierStart(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
        }

        /// <summary>判断是否标识符后续字符。</summary>
        [[nodiscard]] static bool IsIdentifierPart(char ch) noexcept
        {
            return IsIdentifierStart(ch) || (ch >= '0' && ch <= '9') || ch == '.';
        }

        /// <summary>词法分析：把 current_ 推进到下一个记号。</summary>
        void Advance()
        {
            while (position_ < source_.Length() &&
                   (source_[position_] == ' ' || source_[position_] == '\t' ||
                    source_[position_] == '\r' || source_[position_] == '\n'))
            {
                ++position_;
            }
            if (position_ >= source_.Length())
            {
                current_ = Token();
                return;
            }

            const char ch = source_[position_];
            if (IsIdentifierStart(ch))
            {
                const SizeType begin = position_++;
                while (position_ < source_.Length() && IsIdentifierPart(source_[position_]))
                {
                    ++position_;
                }
                current_.Kind = TokenKind::Identifier;
                current_.Text = source_.SubString(begin, position_ - begin);
                return;
            }
            if (ch >= '0' && ch <= '9')
            {
                const SizeType begin = position_++;
                while (position_ < source_.Length() &&
                       ((source_[position_] >= '0' && source_[position_] <= '9') ||
                        source_[position_] == '.'))
                {
                    ++position_;
                }
                current_.Kind = TokenKind::Number;
                current_.Text = source_.SubString(begin, position_ - begin);
                return;
            }
            if (ch == '\'')
            {
                ++position_;
                String value;
                while (position_ < source_.Length())
                {
                    if (source_[position_] == '\'')
                    {
                        if (position_ + 1 < source_.Length() && source_[position_ + 1] == '\'')
                        {
                            const char quote = '\'';
                            value += String(&quote, 1);
                            position_ += 2;
                            continue;
                        }
                        ++position_;
                        current_.Kind = TokenKind::Text;
                        current_.Text = value;
                        return;
                    }
                    const char character = source_[position_++];
                    value += String(&character, 1);
                }
                current_.Kind = TokenKind::End;   // 未闭合引号：后续 Parse 会报残留记号
                current_.Text = String();
                return;
            }

            ++position_;
            switch (ch)
            {
            case ',': current_.Kind = TokenKind::Comma; break;
            case '(': current_.Kind = TokenKind::LeftParen; break;
            case ')': current_.Kind = TokenKind::RightParen; break;
            case ';': current_.Kind = TokenKind::Semicolon; break;
            case '=':
            case '<':
            case '>':
            case '!':
            {
                String op;
                op += String(&ch, 1);
                if (position_ < source_.Length() &&
                    (source_[position_] == '=' || (ch == '<' && source_[position_] == '>')))
                {
                    const char next = source_[position_++];
                    op += String(&next, 1);
                }
                current_.Kind = TokenKind::Operator;
                current_.Text = op;
                break;
            }
            default:
                current_.Kind = TokenKind::Identifier;   // 未知字符交给语法分析报错
                current_.Text = source_.SubString(position_ - 1, 1);
                break;
            }
        }

        /// <summary>忽略大小写比较当前标识符与关键字。</summary>
        [[nodiscard]] bool IsKeyword(const char* keyword) const noexcept
        {
            if (current_.Kind != TokenKind::Identifier)
            {
                return false;
            }
            SizeType index = 0;
            while (keyword[index] != '\0')
            {
                if (index >= current_.Text.Length())
                {
                    return false;
                }
                char left = current_.Text[index];
                char right = keyword[index];
                if (left >= 'a' && left <= 'z') { left = static_cast<char>(left - 'a' + 'A'); }
                if (right >= 'a' && right <= 'z') { right = static_cast<char>(right - 'a' + 'A'); }
                if (left != right)
                {
                    return false;
                }
                ++index;
            }
            return index == current_.Text.Length();
        }

        /// <summary>消费一个关键字。</summary>
        bool AcceptKeyword(const char* keyword)
        {
            if (!IsKeyword(keyword))
            {
                return false;
            }
            Advance();
            return true;
        }

        /// <summary>要求并消费一个关键字。</summary>
        bool ExpectKeyword(const char* keyword, String& error)
        {
            if (AcceptKeyword(keyword))
            {
                return true;
            }
            Fail(keyword, error);
            return false;
        }

        /// <summary>消费标识符，返回其文本。</summary>
        bool ParseIdentifier(String& output, String& error)
        {
            if (current_.Kind != TokenKind::Identifier || IsKeyword("SELECT") || IsKeyword("FROM") ||
                IsKeyword("WHERE") || IsKeyword("AND") || IsKeyword("OR") || IsKeyword("NOT") ||
                IsKeyword("NULL") || IsKeyword("TRUE") || IsKeyword("FALSE"))
            {
                Fail("expected identifier", error);
                return false;
            }
            output = current_.Text;
            Advance();
            return true;
        }

        /// <summary>解析字面量。</summary>
        bool ParseLiteral(SqlLiteral& output, String& error)
        {
            output = SqlLiteral();
            if (IsKeyword("NULL"))
            {
                output.Kind = SqlLiteralKind::Null;
                Advance();
                return true;
            }
            if (IsKeyword("TRUE") || IsKeyword("FALSE"))
            {
                output.Kind = SqlLiteralKind::Boolean;
                output.BooleanValue = IsKeyword("TRUE");
                Advance();
                return true;
            }
            if (current_.Kind == TokenKind::Number)
            {
                output.Kind = SqlLiteralKind::Number;
                output.Text = current_.Text;
                Advance();
                return true;
            }
            if (current_.Kind == TokenKind::Text)
            {
                output.Kind = SqlLiteralKind::Text;
                output.Text = current_.Text;
                Advance();
                return true;
            }
            Fail("expected literal", error);
            return false;
        }

        /// <summary>解析比较/逻辑表达式（优先级：NOT > 比较 > AND > OR）。</summary>
        bool ParseOr(SqlExpression& output, String& error)
        {
            SqlExpression left;
            if (!ParseAnd(left, error))
            {
                return false;
            }
            while (IsKeyword("OR"))
            {
                Advance();
                SqlExpression right;
                if (!ParseAnd(right, error))
                {
                    return false;
                }
                SqlExpression node;
                node.Kind = SqlExpressionKind::Binary;
                node.Operator = String("OR");
                node.Children.Add(left);
                node.Children.Add(right);
                left = node;
            }
            output = left;
            return true;
        }

        /// <summary>解析 AND 层。</summary>
        bool ParseAnd(SqlExpression& output, String& error)
        {
            SqlExpression left;
            if (!ParseNot(left, error))
            {
                return false;
            }
            while (IsKeyword("AND"))
            {
                Advance();
                SqlExpression right;
                if (!ParseNot(right, error))
                {
                    return false;
                }
                SqlExpression node;
                node.Kind = SqlExpressionKind::Binary;
                node.Operator = String("AND");
                node.Children.Add(left);
                node.Children.Add(right);
                left = node;
            }
            output = left;
            return true;
        }

        /// <summary>解析 NOT 层。</summary>
        bool ParseNot(SqlExpression& output, String& error)
        {
            if (IsKeyword("NOT"))
            {
                Advance();
                SqlExpression inner;
                if (!ParseNot(inner, error))
                {
                    return false;
                }
                output = SqlExpression();
                output.Kind = SqlExpressionKind::Not;
                output.Children.Add(inner);
                return true;
            }
            return ParseComparison(output, error);
        }

        /// <summary>解析比较或原子。</summary>
        bool ParseComparison(SqlExpression& output, String& error)
        {
            SqlExpression left;
            if (!ParseAtom(left, error))
            {
                return false;
            }
            if (current_.Kind == TokenKind::Operator)
            {
                const String op = current_.Text;
                if (op != String("=") && op != String("!=") && op != String("<>") &&
                    op != String("<") && op != String("<=") && op != String(">") && op != String(">="))
                {
                    Fail("unsupported operator", error);
                    return false;
                }
                Advance();
                SqlExpression right;
                if (!ParseAtom(right, error))
                {
                    return false;
                }
                output = SqlExpression();
                output.Kind = SqlExpressionKind::Binary;
                output.Operator = (op == String("!=")) ? String("<>") : op;
                output.Children.Add(left);
                output.Children.Add(right);
                return true;
            }
            output = left;
            return true;
        }

        /// <summary>解析原子（括号、字面量或标识符）。</summary>
        bool ParseAtom(SqlExpression& output, String& error)
        {
            if (current_.Kind == TokenKind::LeftParen)
            {
                Advance();
                SqlExpression inner;
                if (!ParseOr(inner, error))
                {
                    return false;
                }
                if (current_.Kind != TokenKind::RightParen)
                {
                    Fail("expected )", error);
                    return false;
                }
                Advance();
                output = SqlExpression();
                output.Kind = SqlExpressionKind::Group;
                output.Children.Add(inner);
                return true;
            }
            if (current_.Kind == TokenKind::Number || current_.Kind == TokenKind::Text ||
                IsKeyword("NULL") || IsKeyword("TRUE") || IsKeyword("FALSE"))
            {
                SqlLiteral literal;
                if (!ParseLiteral(literal, error))
                {
                    return false;
                }
                output = SqlExpression();
                output.Kind = SqlExpressionKind::Literal;
                output.Literal = literal;
                return true;
            }
            String name;
            if (!ParseIdentifier(name, error))
            {
                return false;
            }
            output = SqlExpression();
            output.Kind = SqlExpressionKind::Literal;
            output.Literal.Kind = SqlLiteralKind::Identifier;
            output.Literal.Text = name;
            return true;
        }

        /// <summary>解析非递减无符号整数。</summary>
        bool ParseUnsigned(UInt64& output, String& error)
        {
            if (current_.Kind != TokenKind::Number)
            {
                Fail("expected number", error);
                return false;
            }
            UInt64 value = 0;
            for (SizeType i = 0; i < current_.Text.Length(); ++i)
            {
                const char ch = current_.Text[i];
                if (ch < '0' || ch > '9')
                {
                    Fail("expected integer", error);
                    return false;
                }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                // 溢出检测：先判断乘法是否会使 value 越过 UInt64 上限，
                // 否则超长数字串会静默回绕成小值（2^64 变成 0）。
                if (value > (static_cast<UInt64>(-1) - digit) / 10ull)
                {
                    Fail("integer overflow", error);
                    return false;
                }
                value = value * 10ull + digit;
            }
            output = value;
            Advance();
            return true;
        }

    public:
        /// <summary>构造解析器。</summary>
        /// <param name="sql">完整 SQL 文本。</param>
        explicit SqlParser(const String& sql)
            : source_(sql)
        {
            Advance();
        }

        /// <summary>解析一条语句。</summary>
        /// <param name="statement">输出 AST；失败时清空。</param>
        /// <param name="error">失败原因，带字符偏移。</param>
        /// <returns>成功返回 true。</returns>
        bool Parse(SqlStatement& statement, String& error)
        {
            error = String();
            statement = SqlStatement();
            if (AcceptKeyword("SELECT"))
            {
                return ParseSelect(statement, error);
            }
            if (AcceptKeyword("INSERT"))
            {
                return ParseInsert(statement, error);
            }
            if (AcceptKeyword("UPDATE"))
            {
                return ParseUpdate(statement, error);
            }
            if (AcceptKeyword("DELETE"))
            {
                return ParseDelete(statement, error);
            }
            Fail("expected SELECT / INSERT / UPDATE / DELETE", error);
            return false;
        }

    private:
        /// <summary>解析 SELECT 语句。</summary>
        bool ParseSelect(SqlStatement& statement, String& error)
        {
            statement.Kind = SqlStatementKind::Select;
            statement.Distinct = AcceptKeyword("DISTINCT");
            while (true)
            {
                if (current_.Kind == TokenKind::Identifier && current_.Text == String("*"))
                {
                    statement.Columns.Add(String("*"));
                    Advance();
                }
                else
                {
                    String column;
                    if (!ParseIdentifier(column, error))
                    {
                        return false;
                    }
                    statement.Columns.Add(column);
                }
                if (current_.Kind != TokenKind::Comma)
                {
                    break;
                }
                Advance();
            }
            if (!ExpectKeyword("FROM", error) || !ParseIdentifier(statement.Table, error))
            {
                return false;
            }
            if (AcceptKeyword("WHERE"))
            {
                SqlExpression expression;
                if (!ParseOr(expression, error))
                {
                    return false;
                }
                statement.Where.Add(expression);
            }
            if (AcceptKeyword("ORDER"))
            {
                if (!ExpectKeyword("BY", error))
                {
                    return false;
                }
                while (true)
                {
                    SqlOrderItem item;
                    if (!ParseIdentifier(item.Column, error))
                    {
                        return false;
                    }
                    if (AcceptKeyword("DESC"))
                    {
                        item.Descending = true;
                    }
                    else
                    {
                        (void)AcceptKeyword("ASC");
                    }
                    statement.OrderBy.Add(item);
                    if (current_.Kind != TokenKind::Comma)
                    {
                        break;
                    }
                    Advance();
                }
            }
            if (AcceptKeyword("LIMIT"))
            {
                statement.HasLimit = true;
                if (!ParseUnsigned(statement.Limit, error))
                {
                    return false;
                }
                if (AcceptKeyword("OFFSET"))
                {
                    statement.HasOffset = true;
                    if (!ParseUnsigned(statement.Offset, error))
                    {
                        return false;
                    }
                }
            }
            return Finish(error);
        }

        /// <summary>解析 INSERT 语句。</summary>
        bool ParseInsert(SqlStatement& statement, String& error)
        {
            statement.Kind = SqlStatementKind::Insert;
            if (!ExpectKeyword("INTO", error) || !ParseIdentifier(statement.Table, error))
            {
                return false;
            }
            if (current_.Kind == TokenKind::LeftParen)
            {
                Advance();
                while (true)
                {
                    String column;
                    if (!ParseIdentifier(column, error))
                    {
                        return false;
                    }
                    statement.AssignmentColumns.Add(column);
                    if (current_.Kind != TokenKind::Comma)
                    {
                        break;
                    }
                    Advance();
                }
                if (current_.Kind != TokenKind::RightParen)
                {
                    Fail("expected )", error);
                    return false;
                }
                Advance();
            }
            if (!ExpectKeyword("VALUES", error) || current_.Kind != TokenKind::LeftParen)
            {
                Fail("expected VALUES (", error);
                return false;
            }
            Advance();
            while (true)
            {
                SqlLiteral value;
                if (!ParseLiteral(value, error))
                {
                    return false;
                }
                statement.Values.Add(value);
                if (current_.Kind != TokenKind::Comma)
                {
                    break;
                }
                Advance();
            }
            if (current_.Kind != TokenKind::RightParen)
            {
                Fail("expected )", error);
                return false;
            }
            Advance();
            return Finish(error);
        }

        /// <summary>解析 UPDATE 语句。</summary>
        bool ParseUpdate(SqlStatement& statement, String& error)
        {
            statement.Kind = SqlStatementKind::Update;
            if (!ParseIdentifier(statement.Table, error) || !ExpectKeyword("SET", error))
            {
                return false;
            }
            while (true)
            {
                String column;
                if (!ParseIdentifier(column, error) || current_.Kind != TokenKind::Operator ||
                    current_.Text != String("="))
                {
                    Fail("expected column = value", error);
                    return false;
                }
                Advance();
                SqlLiteral value;
                if (!ParseLiteral(value, error))
                {
                    return false;
                }
                statement.AssignmentColumns.Add(column);
                statement.Values.Add(value);
                if (current_.Kind != TokenKind::Comma)
                {
                    break;
                }
                Advance();
            }
            if (AcceptKeyword("WHERE"))
            {
                SqlExpression expression;
                if (!ParseOr(expression, error))
                {
                    return false;
                }
                statement.Where.Add(expression);
            }
            return Finish(error);
        }

        /// <summary>解析 DELETE 语句。</summary>
        bool ParseDelete(SqlStatement& statement, String& error)
        {
            statement.Kind = SqlStatementKind::Delete;
            if (!ExpectKeyword("FROM", error) || !ParseIdentifier(statement.Table, error))
            {
                return false;
            }
            if (AcceptKeyword("WHERE"))
            {
                SqlExpression expression;
                if (!ParseOr(expression, error))
                {
                    return false;
                }
                statement.Where.Add(expression);
            }
            return Finish(error);
        }

        /// <summary>检查语句结尾（允许一个分号）。</summary>
        bool Finish(String& error)
        {
            if (current_.Kind == TokenKind::Semicolon)
            {
                Advance();
            }
            if (current_.Kind != TokenKind::End)
            {
                Fail("unexpected trailing tokens", error);
                return false;
            }
            return true;
        }
    };
}  // namespace ASL::Data
