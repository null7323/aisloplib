#pragma once

// ============================================================================
//  ASL/Mathematics/SatSolving.h
//  布尔可满足性：CNF 容器 + DPLL（双观察文字）+ CDCL（first-UIP 子句学习）
//
//  内容
//  --------------------------------------------------------------------------
//    * Literal / Clause / CnfFormula —— 变量 0 基编号的 CNF 容器，保留重复文字与
//      恒真子句，支持单元/空子句检测、完整与部分赋值求值、DIMACS 往返读写；
//    * DpllSolver —— 双观察文字传播 + VSIDS 活跃度 + 相位保存 + 时序回溯；
//    * CdclSolver —— first-UIP 冲突分析、非时序回跳、学习、Luby/几何重启、按 LBD 缩减；
//    * SolveSat / SolveSatWithAssumptions / ModelCountBruteForce / IsTautology /
//      Implies / MakePigeonholeFormula 便捷入口。
//
//  约定
//  --------------------------------------------------------------------------
//    * 文字压成 32 位码 "2 * 变量下标 + (负 ? 1 : 0)"，负码表示无效文字；
//    * DIMACS 文本 1 基，容器内部 0 基，读写自动换算；
//    * 求解入口不抛异常：结论放进 SatResult，用两个 bool 区分 SAT / UNSAT / 未知；
//    * Assume 是一次性假设，语义为"公式且假设"；本文件不提取极小不可满足核，
//      结果里的 UnderAssumptions 只说明结论用到了假设。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/StaticVector.h"
#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>别名 <c>ASL::Collections::List</c>：等价于声明中的目标类型。</summary>
    using ASL::Collections::List; using ASL::Collections::SmallVector;

    // ========================================================================
    //  Literal
    // ========================================================================

    /// <summary>CNF 文字：变量下标（0 基）加符号位，内部压成 32 位码以便做观察表下标。</summary><remarks>变量下标上限为 MaxVariable，越界构造得到无效文字而不是断言失败。</remarks>
    class Literal final
    {
    public:
        /// <summary>支持的最大变量下标，再大则文字码会溢出 32 位。</summary>
        static constexpr Int32 MaxVariable = (1 << 30) - 1;
        /// <summary>无效文字的内部码。</summary>
        static constexpr Int32 InvalidCode = -1;

        /// <summary>构造变量 0 的正文字。</summary>
        Literal() noexcept = default;

        /// <summary>按变量下标与符号构造文字。</summary><param name="variable">变量下标，0 基；负值或超过上限时得到无效文字。</param>
        /// <param name="isNegative">true 表示负文字，即对变量取反。</param>
        explicit Literal(Int32 variable, bool isNegative = false) noexcept
            : code_(MakeCode(variable, isNegative))
        {
        }

        /// <summary>读取变量下标。</summary><returns>0 基变量下标；无效文字返回 -1。</returns>
        [[nodiscard]] Int32 Variable() const noexcept { return (code_ < 0) ? -1 : (code_ >> 1); }

        /// <summary>判断是否为负文字。</summary><returns>负文字返回 true；正文字与无效文字返回 false。</returns>
        [[nodiscard]] bool IsNegative() const noexcept { return code_ >= 0 && (code_ & 1) != 0; }

        /// <summary>读取内部文字码。</summary><returns>正文字为偶数、负文字为奇数；无效文字为 -1。</returns>
        [[nodiscard]] Int32 Code() const noexcept { return code_; }

        /// <summary>判断文字是否有效。</summary><returns>变量下标在支持范围内时返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return code_ >= 0; }

        /// <summary>取反文字。</summary><returns>符号相反的新文字；无效文字取反后仍是无效文字。</returns>
        [[nodiscard]] Literal Negated() const noexcept
        { Literal result; result.code_ = (code_ < 0) ? InvalidCode : (code_ ^ 1); return result; }

        /// <summary>由内部文字码还原文字。</summary><param name="code">文字码，通常是 Code 的返回值。</param><returns>对应文字；传入负码时得到无效文字。</returns>
        [[nodiscard]] static Literal FromCode(Int32 code) noexcept
        { Literal result; result.code_ = (code < 0) ? InvalidCode : code; return result; }

        /// <summary>由 DIMACS 整数还原文字。</summary><param name="dimacs">DIMACS 整数（1 基、带符号），例如 -3 表示第 3 个变量取反。</param>
        /// <returns>对应文字；传入 0 或超出支持范围时得到无效文字。</returns>
        [[nodiscard]] static Literal FromDimacs(Int32 dimacs) noexcept
        {
            if (dimacs == 0) { return FromCode(InvalidCode); }
            const Int64 magnitude =
                (dimacs > 0) ? static_cast<Int64>(dimacs) : -static_cast<Int64>(dimacs);
            if (magnitude - 1 > static_cast<Int64>(MaxVariable)) { return Literal(); }
            return Literal(static_cast<Int32>(magnitude - 1), dimacs < 0);
        }

        /// <summary>换算成 DIMACS 整数。</summary><returns>正文字返回正变量号，负文字返回负变量号，无效文字返回 0。</returns>
        [[nodiscard]] Int32 ToDimacs() const noexcept
        {
            if (code_ < 0) { return 0; }
            const Int32 number = (code_ >> 1) + 1;
            return ((code_ & 1) == 0) ? number : -number;
        }

        /// <summary>判断两个文字是否相同，即同变量同符号。</summary><param name="other">参与比较的另一个文字。</param><returns>文字码相等时返回 true。</returns>
        [[nodiscard]] bool operator==(const Literal& other) const noexcept
        { return code_ == other.code_; }

        /// <summary>判断两个文字是否不同。</summary><param name="other">参与比较的另一个文字。</param><returns>文字码不等时返回 true。</returns>
        [[nodiscard]] bool operator!=(const Literal& other) const noexcept
        { return code_ != other.code_; }

        /// <summary>按文字码排序，便于对文字数组做排序与去重。</summary><param name="other">参与比较的另一个文字。</param><returns>本文字码更小时返回 true。</returns>
        [[nodiscard]] bool operator<(const Literal& other) const noexcept
        { return code_ < other.code_; }

    private:
        /// <summary>把变量与符号压成文字码，越界时给出无效码。</summary><param name="variable">变量下标。</param><param name="isNegative">是否负文字。</param>
        /// <returns>文字码；变量越界时为 InvalidCode。</returns>
        [[nodiscard]] static Int32 MakeCode(Int32 variable, bool isNegative) noexcept
        {
            if (variable < 0 || variable > MaxVariable) { return InvalidCode; }
            return variable * 2 + (isNegative ? 1 : 0);
        }

        /// <summary>压缩后的文字码：偶数正、奇数负。</summary>
        Int32 code_ = 0;
    };

    // ========================================================================
    //  Clause
    // ========================================================================

    /// <summary>一个析取子句：文字序列，内联容量 8，超出后回退到堆。</summary><remarks>子句不化简：重复文字照原样保存，互补对（恒真子句）也不删除，以便原样回写。</remarks>
    class Clause final
    {
    public:
        /// <summary>子句的底层存储类型，内联 8 个文字。</summary>
        using Storage = SmallVector<Literal, 8>;

        /// <summary>构造空子句；空子句在任何赋值下都为假。</summary>
        Clause() noexcept = default;

        /// <summary>在末尾追加一个文字。</summary><param name="literal">待追加的文字，允许重复或与已有文字互补。</param>
        void Push(Literal literal) { literals_.PushBack(literal); }

        /// <summary>预留文字容量，避免逐条追加时反复扩容。</summary><param name="capacity">期望容纳的文字个数。</param>
        void Reserve(SizeType capacity) { literals_.Reserve(capacity); }

        /// <summary>清空所有文字，保留已分配容量。</summary>
        void Clear() noexcept { literals_.Clear(); }

        /// <summary>读取文字个数。</summary><returns>子句长度；空子句返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return literals_.Count(); }

        /// <summary>判断是否为空子句。</summary><returns>不含任何文字时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return literals_.Count() == 0; }

        /// <summary>判断是否为单元子句。</summary><returns>恰好含一个文字时返回 true。</returns>
        [[nodiscard]] bool IsUnit() const noexcept { return literals_.Count() == 1; }

        /// <summary>判断是否为二元子句。</summary><returns>恰好含两个文字时返回 true。</returns>
        [[nodiscard]] bool IsBinary() const noexcept { return literals_.Count() == 2; }

        /// <summary>按下标读取文字，不做越界检查。</summary><param name="index">0 基下标，必须小于 Count。</param><returns>该位置文字的只读引用。</returns>
        [[nodiscard]] const Literal& operator[](SizeType index) const noexcept
        { return literals_[index]; }

        /// <summary>只读访问底层文字序列。</summary><returns>文字序列的常引用，生命周期与本子句相同。</returns>
        [[nodiscard]] const Storage& Literals() const noexcept { return literals_; }

        /// <summary>判断子句是否包含某个文字。</summary><param name="literal">待查找的文字。</param><returns>找到完全相同的文字时返回 true。</returns>
        [[nodiscard]] bool Contains(Literal literal) const noexcept
        {
            const SizeType literals_Count = literals_.Count();
            for (SizeType index = 0; index < literals_Count; ++index)
            { if (literals_[index] == literal) { return true; } }
            return false;
        }

        /// <summary>判断子句是否为恒真子句。</summary><returns>同时含有某变量及其否定时返回 true。</returns><remarks>对每个文字查找其否定，长度 k 时最坏 O(k 平方)。</remarks>
        [[nodiscard]] bool IsTautology() const noexcept
        {
            const SizeType literals_Count = literals_.Count();
            for (SizeType index = 0; index < literals_Count; ++index)
            {
                for (SizeType other = index + 1; other < literals_.Count(); ++other)
                { if (literals_[other] == literals_[index].Negated()) { return true; } }
            }
            return false;
        }

        /// <summary>在完整赋值下求值。</summary><param name="assignment">按变量下标索引的赋值表；越界变量按 false 处理。</param>
        /// <returns>任一文字为真时返回 true；空子句返回 false。</returns>
        [[nodiscard]] bool IsSatisfiedBy(const List<bool>& assignment) const noexcept
        {
            const SizeType literals_Count = literals_.Count();
            for (SizeType index = 0; index < literals_Count; ++index)
            {
                const Int32 variable = literals_[index].Variable();
                if (variable < 0) { continue; }
                const SizeType slot = static_cast<SizeType>(variable);
                const bool value = (slot < assignment.Count()) ? assignment[slot] : false;
                if (value != literals_[index].IsNegative()) { return true; }
            }
            return false;
        }

    private:
        /// <summary>子句的文字序列。</summary>
        Storage literals_;
    };

    // ========================================================================
    //  CnfFormula
    // ========================================================================

    /// <summary>合取范式：子句列表加上变量计数，变量下标从 0 开始连续编号。</summary>
    /// <remarks> AddClause 自动把变量计数抬到"最大引用变量加一"，因此可以只用它逐条喂公式；AddVariable 用于声明未被任何子句引用的变量（DIMACS 头的变量数由此保留）。容器不做化简。 </remarks>
    class CnfFormula final
    {
    public:
        /// <summary>构造空公式：0 个变量、0 个子句。</summary>
        CnfFormula() noexcept = default;

        /// <summary>声明一个新变量。</summary><returns>新变量下标，等于调用前的 VariableCount。</returns>
        Int32 AddVariable() noexcept
        { const Int32 index = static_cast<Int32>(variableCount_); ++variableCount_; return index; }

        /// <summary>批量声明变量。</summary><param name="count">追加的变量个数，0 表示不做事。</param>
        void AddVariables(SizeType count) noexcept { variableCount_ += count; }

        /// <summary>追加一个子句，并自动抬高变量计数。</summary><param name="clause">待复制的子句，允许为空子句或恒真子句。</param>
        void AddClause(const Clause& clause)
        {
            for (SizeType index = 0; index < clause.Count(); ++index) { GrowToCover(clause[index]); }
            clauses_.Add(clause);
        }

        /// <summary>用花括号列表追加一个子句，便于在代码里书写小公式。</summary><param name="literals">文字初值列表；空列表表示加入一个空子句。</param>
        void AddClause(std::initializer_list<Literal> literals)
        {
            Clause clause; clause.Reserve(literals.size());
            for (const Literal& literal : literals)
            { GrowToCover(literal); clause.Push(literal); }
            clauses_.Add(clause);
        }

        /// <summary>用文字列表追加一个子句。</summary><param name="literals">文字列表；空列表表示加入一个空子句。</param>
        void AddClause(const List<Literal>& literals)
        {
            Clause clause; clause.Reserve(literals.Count());
            const SizeType literalsCount = literals.Count();
            for (SizeType index = 0; index < literalsCount; ++index)
            { GrowToCover(literals[index]); clause.Push(literals[index]); }
            clauses_.Add(clause);
        }

        /// <summary>变量个数。</summary><returns>已声明或被引用的最大变量下标加一。</returns>
        [[nodiscard]] SizeType VariableCount() const noexcept { return variableCount_; }

        /// <summary>子句个数。</summary><returns>子句条数，含空子句与恒真子句。</returns>
        [[nodiscard]] SizeType ClauseCount() const noexcept { return clauses_.Count(); }

        /// <summary>文字总数。</summary><returns>所有子句长度之和。</returns>
        [[nodiscard]] SizeType LiteralCount() const noexcept
        {
            SizeType total = 0;
            const SizeType clauses_Count = clauses_.Count();
            for (SizeType index = 0; index < clauses_Count; ++index)
            { total += clauses_[index].Count(); }
            return total;
        }

        /// <summary>只读访问全部子句。</summary><returns>子句列表的常引用，可按下标遍历。</returns>
        [[nodiscard]] const List<Clause>& Clauses() const noexcept { return clauses_; }

        /// <summary>按下标读取子句，不做越界检查。</summary><param name="index">0 基子句下标，必须小于 ClauseCount。</param><returns>该子句的只读引用。</returns>
        [[nodiscard]] const Clause& GetClause(SizeType index) const noexcept
        { return clauses_[index]; }

        /// <summary>统计空子句条数。</summary><returns>长度为 0 的子句条数。</returns>
        [[nodiscard]] SizeType EmptyClauseCount() const noexcept
        {
            SizeType total = 0;
            const SizeType clauses_Count = clauses_.Count();
            for (SizeType index = 0; index < clauses_Count; ++index)
            { total += clauses_[index].IsEmpty() ? 1 : 0; }
            return total;
        }

        /// <summary>统计单元子句条数。</summary><returns>长度为 1 的子句条数。</returns>
        [[nodiscard]] SizeType UnitClauseCount() const noexcept
        {
            SizeType total = 0;
            const SizeType clauses_Count = clauses_.Count();
            for (SizeType index = 0; index < clauses_Count; ++index)
            { total += clauses_[index].IsUnit() ? 1 : 0; }
            return total;
        }

        /// <summary>判断是否存在空子句。</summary><returns>任一条子句长度为 0 时返回 true，此时公式必然不可满足。</returns>
        [[nodiscard]] bool HasEmptyClause() const noexcept { return EmptyClauseCount() > 0; }

        /// <summary>廉价地判断公式是否显式不可满足。</summary><returns>存在空子句，或同一变量同时被正、负单元子句断言时返回 true。</returns>
        /// <remarks>返回 false 不代表公式可满足，只说明没有发现平凡矛盾。</remarks>
        [[nodiscard]] bool IsTriviallyUnsat() const noexcept
        {
            if (HasEmptyClause()) { return true; }
            const SizeType clauses_Count = clauses_.Count();
            for (SizeType first = 0; first < clauses_Count; ++first)
            {
                if (!clauses_[first].IsUnit()) { continue; }
                const Literal unit = clauses_[first][0].Negated();
                for (SizeType second = first + 1; second < clauses_.Count(); ++second)
                { if (clauses_[second].IsUnit() && clauses_[second][0] == unit) { return true; } }
            }
            return false;
        }

        /// <summary>在完整赋值下求值。</summary><param name="assignment">按变量下标索引的赋值表；越界变量按 false 处理。</param>
        /// <returns>所有子句都被满足时返回 true；含空子句时恒为 false。</returns>
        [[nodiscard]] bool Evaluate(const List<bool>& assignment) const noexcept
        {
            const SizeType clauses_Count = clauses_.Count();
            for (SizeType index = 0; index < clauses_Count; ++index)
            { if (!clauses_[index].IsSatisfiedBy(assignment)) { return false; } }
            return true;
        }

        /// <summary>清空子句并重置变量计数。</summary>
        void Clear() noexcept
        { clauses_.Clear(); variableCount_ = 0; }

        /// <summary>导出 DIMACS 文本。</summary><returns>以注释行与 p cnf 头开始的多行文本，每条子句以 0 结尾。</returns>
        [[nodiscard]] String ToDimacsString() const
        {
            StringBuilder builder; builder.Append("c ASL::Mathematics::CnfFormula\n");
            builder.Append("p cnf "); builder.Append(static_cast<UInt64>(variableCount_));
            builder.Append(' '); builder.Append(static_cast<UInt64>(clauses_.Count()));
            builder.Append('\n');
            const SizeType clauses_Count = clauses_.Count();
            for (SizeType index = 0; index < clauses_Count; ++index)
            {
                for (SizeType position = 0; position < clauses_[index].Count(); ++position)
                { builder.Append(static_cast<Int64>(clauses_[index][position].ToDimacs())); builder.Append(' '); }
                builder.Append("0\n");
            }
            return builder.ToString();
        }

        /// <summary>解析 DIMACS 文本并覆盖目标公式。</summary><param name="text">DIMACS 文本，可含注释行与 p cnf 头，子句以 0 结束。</param>
        /// <param name="formula">输出参数；解析前清空，失败时保留已解析的前缀部分。</param><returns>语法正确时返回 true；出现非法字符、变量号越界或子句未闭合时返回 false。</returns>
        /// <remarks>头部的子句数只当注释接受，实际子句数以解析结果为准；头部的变量数会被保留。</remarks>
        [[nodiscard]] static bool FromDimacs(StringView text, CnfFormula& formula)
        {
            formula.Clear(); const char* const data = text.Data();
            const SizeType length = text.Length(); SizeType index = 0;
            List<Literal> pending; bool clauseOpen = false;
            while (index < length)
            {
                while (index < length && IsSpace(data[index])) { ++index; }
                if (index >= length) { break; }
                const char mark = data[index];
                if (mark == 'c' || mark == 'C')
                { while (index < length && data[index] != '\n') { ++index; } continue; }
                if (mark == '%') { break; }
                if (mark == 'p' || mark == 'P')
                { if (!ParseHeader(data, length, index, formula)) { return false; } continue; }
                Int32 value = 0;
                if (!ParseInteger(data, length, index, value)) { return false; }
                if (value == 0)
                { formula.AddClause(pending); pending.Clear(); clauseOpen = false; continue; }
                const Literal literal = Literal::FromDimacs(value);
                if (!literal.IsValid()) { return false; }
                pending.Add(literal); clauseOpen = true;
            }
            return !clauseOpen;
        }

    private:
        /// <summary>判断字符是否为 DIMACS 空白。</summary><param name="character">待判断字符。</param><returns>空格、回车、换行或制表符时返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char character) noexcept
        { return character == ' ' || character == '\r' || character == '\n' || character == '\t'; }

        /// <summary>解析 p cnf 头部。</summary><param name="data">文本缓冲首地址。</param><param name="length">缓冲长度。</param>
        /// <param name="index">扫描位置，成功返回时越过头部关键字与两个数字。</param><param name="formula">接收声明变量数的目标公式。</param>
        /// <returns>头部形式合法时返回 true。</returns>
        [[nodiscard]] static bool ParseHeader(const char* data, SizeType length, SizeType& index, CnfFormula& formula)
        {
            ++index;
            while (index < length && IsSpace(data[index])) { ++index; }
            if (index + 3 > length || data[index] != 'c' || data[index + 1] != 'n' || data[index + 2] != 'f')
            { return false; }
            index += 3; Int32 declaredVariables = 0;
            Int32 declaredClauses = 0;
            if (!ParseInteger(data, length, index, declaredVariables) ||
                !ParseInteger(data, length, index, declaredClauses))
            { return false; }
            if (declaredVariables < 0) { return false; }
            formula.AddVariables(static_cast<SizeType>(declaredVariables));
            return true;
        }

        /// <summary>从当前位置读出一个十进制整数。</summary><param name="data">文本缓冲首地址。</param><param name="length">缓冲长度。</param>
        /// <param name="index">扫描位置，成功返回时停在整数之后。</param><param name="value">输出参数：解析出的整数。</param>
        /// <returns>读到合法且未溢出的整数时返回 true。</returns>
        [[nodiscard]] static bool ParseInteger(const char* data, SizeType length,
                                               SizeType& index, Int32& value) noexcept
        {
            while (index < length && IsSpace(data[index])) { ++index; }
            bool negative = false;
            if (index < length && (data[index] == '-' || data[index] == '+'))
            { negative = data[index] == '-'; ++index; }
            if (index >= length || data[index] < '0' || data[index] > '9') { return false; }
            Int64 accumulator = 0;
            while (index < length && data[index] >= '0' && data[index] <= '9')
            {
                accumulator = accumulator * 10 + static_cast<Int64>(data[index] - '0');
                if (accumulator > static_cast<Int64>(std::numeric_limits<Int32>::max()) + 1)
                { return false; }
                ++index;
            }
            if (negative) { accumulator = -accumulator; }
            if (accumulator > static_cast<Int64>(std::numeric_limits<Int32>::max()) ||
                accumulator < static_cast<Int64>(std::numeric_limits<Int32>::min()))
            { return false; }
            value = static_cast<Int32>(accumulator);
            return true;
        }

        /// <summary>把变量计数抬到能覆盖给定文字的下标。</summary><param name="literal">子句里出现的文字；无效文字被忽略。</param>
        void GrowToCover(Literal literal)
        {
            const Int32 variable = literal.Variable();
            if (variable >= 0 && static_cast<SizeType>(variable) + 1 > variableCount_)
            { variableCount_ = static_cast<SizeType>(variable) + 1; }
        }

        /// <summary>子句列表，顺序即录入顺序。</summary>
        List<Clause> clauses_;
        /// <summary>变量个数；任何被引用变量的下标都小于它。</summary>
        SizeType variableCount_ = 0;
    };

    // ========================================================================
    //  求解选项与结果
    // ========================================================================

    /// <summary>重启策略。</summary>
    enum class SatRestartPolicy : Int32
    {
        /// <summary>不重启，只适合很小的实例。</summary>
        None = 0,
        /// <summary>Luby 序列 1,1,2,1,1,2,4… 乘以单位长度，对未知难度分布最稳健。</summary>
        Luby = 1,
        /// <summary>几何增长 base、base 乘 factor、base 乘 factor 的平方…，适合冲突数很大的证明。</summary>
        Geometric = 2,
    };

    /// <summary>DPLL 与 CDCL 共用的可调参数；非法取值会被夹到最近的合法值。</summary>
    struct SatSolverOptions
    {
        /// <summary>VSIDS 变量活跃度衰减系数，取值在 0 与 1 之间；每次冲突后增量除以它。</summary>
        Float64 VariableDecay = 0.95;
        /// <summary>是否启用相位保存；关闭后每个决策都默认取负相位。</summary>
        bool PhaseSaving = true;
        /// <summary>重启策略；DPLL 不使用该字段。</summary>
        SatRestartPolicy RestartPolicy = SatRestartPolicy::Luby;
        /// <summary>Luby 序列的时间单位，即每个单位允许的冲突数。</summary>
        Int64 LubyUnit = 512;
        /// <summary>几何重启的首个间隔，单位是冲突数。</summary>
        Int64 GeometricBase = 100;
        /// <summary>几何重启的增长因子；不大于 1 时按 1.5 处理。</summary>
        Float64 GeometricFactor = 1.5;
        /// <summary>首次触发学习子句库缩减的规模阈值，最小按 100 处理。</summary>
        Int64 ReduceDbFirst = 800;
        /// <summary>每次缩减后阈值乘以该因子；不大于 1 时按 1.1 处理。</summary>
        Float64 ReduceDbGrowth = 1.1;
        /// <summary>缩减时非 glue 子句的保留比例，取值在 0 与 1 之间，越界按 0.5 处理。</summary>
        Float64 ReduceDbKeepRatio = 0.5;
        /// <summary>冲突预算；超限即返回未知。0 表示不限制。</summary>
        UInt64 ConflictBudget = 0;
        /// <summary>传播预算，按被检查的文字数计；超限即返回未知。0 表示不限制。</summary>
        UInt64 PropagationBudget = 0;
    };

    /// <summary>一次求解的结论以及本次调用的工作量统计。</summary>
    struct SatResult
    {
        /// <summary>是否找到了满足赋值；为真时 Assignment 有效。</summary>
        bool IsSatisfiable = false;
        /// <summary>是否已证明不可满足；需结合 UnderAssumptions 理解其含义。</summary>
        bool ProvedUnsat = false;
        /// <summary>结论是否用到了假设集；为真时 UNSAT 只表示公式加假设不可满足。</summary>
        bool UnderAssumptions = false;
        /// <summary>满足赋值，按变量下标索引，长度等于公式的变量个数。</summary>
        List<bool> Assignment;
        /// <summary>本次调用新增的决策数。</summary>
        UInt64 Decisions = 0;
        /// <summary>本次调用新增的传播次数，即被检查过的文字个数。</summary>
        UInt64 Propagations = 0;
        /// <summary>本次调用新增的冲突数。</summary>
        UInt64 Conflicts = 0;
        /// <summary>本次调用新增的重启次数；DPLL 恒为 0。</summary>
        UInt64 Restarts = 0;
        /// <summary>本次调用新增的学习子句条数；DPLL 恒为 0。</summary>
        UInt64 LearntClauses = 0;
        /// <summary>本次调用新增的学习子句库缩减次数。</summary>
        UInt64 Reductions = 0;
        /// <summary>本次调用的实际耗时，单位秒。</summary>
        Float64 Seconds = 0.0;

        /// <summary>判断是否已有确定结论。</summary><returns>已判定可满足或不可满足时返回 true。</returns>
        [[nodiscard]] bool IsDecided() const noexcept { return IsSatisfiable || ProvedUnsat; }

        /// <summary>判断是否因预算耗尽而放弃。</summary><returns>既无模型也未证明不可满足时返回 true。</returns>
        [[nodiscard]] bool IsUnknown() const noexcept { return !IsSatisfiable && !ProvedUnsat; }
    };

    /// <summary>求解器对象整个生命周期内的累计统计量快照。</summary>
    struct SatStatistics
    {
        /// <summary>累计决策数。</summary>
        UInt64 Decisions = 0;
        /// <summary>累计传播次数。</summary>
        UInt64 Propagations = 0;
        /// <summary>累计冲突数。</summary>
        UInt64 Conflicts = 0;
        /// <summary>累计重启次数。</summary>
        UInt64 Restarts = 0;
        /// <summary>学习子句库当前条数。</summary>
        UInt64 LearntClauses = 0;
        /// <summary>累计缩减次数。</summary>
        UInt64 Reductions = 0;
        /// <summary>最近一次求解的耗时，单位秒。</summary>
        Float64 LastSolveSeconds = 0.0;
    };

    namespace detail
    {
        /// <summary>三值赋值中的"未赋值"。</summary>
        inline constexpr Int8 ValueUnassigned = -1;
        /// <summary>三值赋值中的"假"。</summary>
        inline constexpr Int8 ValueFalse = 0;
        /// <summary>三值赋值中的"真"。</summary>
        inline constexpr Int8 ValueTrue = 1;
        /// <summary>子句句柄，指向展平数组里的长度槽。</summary>
        using ClauseRef = Int32;
        /// <summary>无效句柄；原因字段为它表示决策或公理赋值。</summary>
        inline constexpr ClauseRef NoClause = -1;

        /// <summary>DPLL 与 CDCL 共用的传播内核：展平子句库、双观察文字、VSIDS 活跃度堆与冲突分析。</summary>
        /// <remarks> 子句在 arena_ 里展平为 [长度][LBD][文字…]，句柄就是长度槽的下标；watches_[p] 存放 "当 p 为真时需要检查"的子句。删除子句只把长度槽改成 -1，随后过滤观察表，并在废弃空间
        /// 过半时整体搬迁压缩。内核不含控制流：搜索循环与回溯策略由上层求解器决定。 </remarks>
        class SatKernel final
        {
        public:
            /// <summary>观察表项：子句句柄加上另一侧观察文字，用于提前判定子句已满足。</summary>
            struct Watcher
            {
                /// <summary>子句句柄。</summary>
                ClauseRef Ref = NoClause;
                /// <summary>另一侧被观察的文字码。</summary>
                Int32 Blocker = 0;
            };

            /// <summary>活跃度堆条目；同一变量可能有多条，取活跃度最大的那条。</summary>
            struct OrderEntry
            {
                /// <summary>记录该条时的活跃度。</summary>
                Float64 Activity = 0.0;
                /// <summary>变量下标。</summary>
                Int32 Variable = -1;
            };

            /// <summary>让优先队列按活跃度取最大的比较器。</summary>
            struct OrderLess
            {
                /// <summary>比较两个条目的活跃度。</summary><param name="left">左条目。</param><param name="right">右条目。</param>
                /// <returns>left 的活跃度严格更小时返回 true。</returns>
                [[nodiscard]] bool operator()(const OrderEntry& left, const OrderEntry& right) const noexcept
                { return left.Activity < right.Activity; }
            };

            /// <summary>学习子句表项。</summary>
            struct LearntEntry
            {
                /// <summary>子句句柄。</summary>
                ClauseRef Ref = NoClause;
                /// <summary>子句的 LBD，即覆盖的不同决策层数。</summary>
                Int32 Lbd = 0;
            };

            /// <summary>重置为空内核并应用选项。</summary><param name="options">求解选项。</param>
            void Reset(const SatSolverOptions& options)
            {
                arena_.clear(); watches_.clear();
                problemRefs_.clear(); learnts_.clear();
                value_.clear(); level_.clear();
                reason_.clear(); trail_.clear();
                trailLim_.clear(); phase_.clear();
                activity_.clear(); seen_.clear();
                mark_.clear(); levelStamp_.clear();
                scratch_.clear();
                while (!order_.empty()) { order_.pop(); }
                qhead_ = 0; variableCount_ = 0;
                variableIncrement_ = 1.0;
                variableDecay_ = (options.VariableDecay > 0.0 && options.VariableDecay < 1.0)
                                     ? options.VariableDecay : 0.95;
                phaseSaving_ = options.PhaseSaving; triviallyUnsat_ = false;
                levelStampCounter_ = 0; totalDecisions_ = 0;
                totalPropagations_ = 0; totalConflicts_ = 0;
            }

            /// <summary>把变量个数至少扩大到给定值，新增变量初始未赋值且活跃度为 0。</summary><param name="variableCount">需要的变量个数。</param>
            void EnsureVars(SizeType variableCount)
            {
                if (variableCount <= variableCount_) { return; }
                const SizeType previous = variableCount_; variableCount_ = variableCount;
                value_.resize(variableCount_, ValueUnassigned); level_.resize(variableCount_, 0);
                reason_.resize(variableCount_, NoClause); activity_.resize(variableCount_, 0.0);
                phase_.resize(variableCount_, 0); seen_.resize(variableCount_, 0);
                levelStamp_.resize(variableCount_ + 1, 0); mark_.resize(variableCount_ * 2, 0);
                watches_.resize(variableCount_ * 2);
                for (SizeType variable = previous; variable < variableCount_; ++variable)
                { order_.push(OrderEntry{0.0, static_cast<Int32>(variable)}); }
            }

            /// <summary>变量个数。</summary><returns>已分配的变量数。</returns>
            [[nodiscard]] SizeType VariableCount() const noexcept { return variableCount_; }

            /// <summary>学习子句条数。</summary><returns>学习库当前条数。</returns>
            [[nodiscard]] SizeType LearntClauseCount() const noexcept { return learnts_.size(); }

            /// <summary>是否已在装载阶段发现不可满足。</summary><returns>出现过空子句或矛盾单元子句时返回 true。</returns>
            [[nodiscard]] bool IsTriviallyUnsat() const noexcept { return triviallyUnsat_; }

            /// <summary>累计决策数。</summary><returns>内核生命周期内的决策总数。</returns>
            [[nodiscard]] UInt64 TotalDecisions() const noexcept { return totalDecisions_; }

            /// <summary>累计传播次数。</summary><returns>被检查过的文字总数。</returns>
            [[nodiscard]] UInt64 TotalPropagations() const noexcept { return totalPropagations_; }

            /// <summary>累计冲突数。</summary><returns>内核生命周期内的冲突总数。</returns>
            [[nodiscard]] UInt64 TotalConflicts() const noexcept { return totalConflicts_; }

            /// <summary>当前决策层数。</summary><returns>决策层数，第 0 层是不依赖任何决策的传播结果。</returns>
            [[nodiscard]] Int32 DecisionLevel() const noexcept
            { return static_cast<Int32>(trailLim_.size()); }

            /// <summary>记录一次决策。</summary>
            void NoteDecision() noexcept { ++totalDecisions_; }

            /// <summary>记录一次冲突并衰减变量活跃度增量。</summary>
            void NoteConflict() noexcept
            { ++totalConflicts_; variableIncrement_ /= variableDecay_; }

            /// <summary>开一个新的决策层。</summary>
            void NewDecisionLevel() { trailLim_.push_back(trail_.size()); }

            /// <summary>取某层（1 基）的决策文字码。</summary><param name="level">层号，范围是 1 到当前层数。</param><returns>该层第一个被赋真的文字码。</returns>
            [[nodiscard]] Int32 DecisionCodeOfLevel(Int32 level) const noexcept
            { return trail_[trailLim_[static_cast<SizeType>(level - 1)]]; }

            /// <summary>按文字码求三值。</summary><param name="code">文字码；负值视为未赋值。</param><returns>真返回 1、假返回 0、未赋值返回 -1。</returns>
            [[nodiscard]] Int8 ValueOfCode(Int32 code) const noexcept
            {
                if (code < 0) { return ValueUnassigned; }
                const Int8 raw = value_[static_cast<SizeType>(code >> 1)];
                if (raw == ValueUnassigned) { return ValueUnassigned; }
                if ((code & 1) == 0) { return raw; }
                return (raw == ValueTrue) ? ValueFalse : ValueTrue;
            }

            /// <summary>把某个文字赋真并入栈。</summary><param name="literal">待赋真的文字。</param>
            /// <param name="reason">原因子句句柄；决策与公理传 NoClause。</param><returns>赋值后一致返回 true；与现有赋值冲突返回 false。</returns>
            [[nodiscard]] bool Enqueue(Literal literal, ClauseRef reason)
            { return EnqueueCode(literal.Code(), reason); }

            /// <summary>按文字码赋真并入栈。</summary><param name="code">文字码。</param><param name="reason">原因子句句柄，无原因时传 NoClause。</param>
            /// <returns>赋值后一致返回 true；与现有赋值冲突返回 false。</returns>
            [[nodiscard]] bool EnqueueCode(Int32 code, ClauseRef reason)
            {
                if (code < 0) { return false; }
                const SizeType variable = static_cast<SizeType>(code >> 1); const Int8 current = ValueOfCode(code);
                if (current != ValueUnassigned) { return current == ValueTrue; }
                value_[variable] = ((code & 1) == 0) ? ValueTrue : ValueFalse; level_[variable] = DecisionLevel();
                reason_[variable] = reason; trail_.push_back(code);
                return true;
            }

            /// <summary>回退到指定决策层，撤销其上的全部赋值并恢复相位。</summary><param name="level">目标层数，0 表示只保留第 0 层的推论。</param>
            void CancelUntil(Int32 level)
            {
                if (static_cast<Int32>(trailLim_.size()) <= level) { return; }
                const SizeType target = trailLim_[static_cast<SizeType>(level)];
                for (SizeType index = trail_.size(); index > target; --index)
                {
                    const Int32 code = trail_[index - 1]; const SizeType variable = static_cast<SizeType>(code >> 1);
                    if (phaseSaving_)
                    { phase_[variable] = static_cast<UInt8>((code & 1) == 0 ? 1 : 0); }
                    value_[variable] = ValueUnassigned; reason_[variable] = NoClause;
                    if (level_[variable] > 0)
                    { order_.push(OrderEntry{activity_[variable], static_cast<Int32>(variable)}); }
                    level_[variable] = 0;
                }
                trail_.resize(target); trailLim_.resize(static_cast<SizeType>(level));
                qhead_ = target; CompactOrder();
            }

            /// <summary>加入一条问题子句。</summary><param name="clause">待加入的子句；重复文字去重、恒真子句丢弃、单元子句直接入栈。</param>
            /// <returns>加入后仍有可能可满足时返回 true。</returns>
            [[nodiscard]] bool AddProblemClause(const Clause& clause)
            {
                Int32 highest = -1;
                for (SizeType index = 0; index < clause.Count(); ++index)
                { if (clause[index].Variable() > highest) { highest = clause[index].Variable(); } }
                if (highest < 0)
                { triviallyUnsat_ = true; return false; }
                EnsureVars(static_cast<SizeType>(highest) + 1); scratch_.clear();
                bool tautology = false;
                for (SizeType index = 0; index < clause.Count(); ++index)
                {
                    const Int32 code = clause[index].Code();
                    if (code < 0 || mark_[static_cast<SizeType>(code)] != 0) { continue; }
                    if (mark_[static_cast<SizeType>(code) ^ 1] != 0)
                    { tautology = true; break; }
                    mark_[static_cast<SizeType>(code)] = 1; scratch_.push_back(code);
                }
                for (const Int32 code : scratch_) { mark_[static_cast<SizeType>(code)] = 0; }
                if (tautology) { return true; }
                if (scratch_.empty())
                { triviallyUnsat_ = true; return false; }
                if (scratch_.size() == 1)
                { if (!EnqueueCode(scratch_[0], NoClause)) { triviallyUnsat_ = true; return false; } return true; }
                const ClauseRef ref = Allocate(static_cast<Int32>(scratch_.size()), 0);
                Int32* const literals = arena_.data() + ref + 2;
                for (SizeType index = 0; index < scratch_.size(); ++index)
                { literals[index] = scratch_[index]; }
                Attach(ref); problemRefs_.push_back(ref);
                return true;
            }

            /// <summary>从传播队列头部做单元传播直到不动点。</summary><returns>冲突子句句柄；没有冲突时返回 NoClause。</returns>
            [[nodiscard]] ClauseRef Propagate()
            {
                while (qhead_ < trail_.size())
                {
                    const Int32 propagated = trail_[qhead_++]; ++totalPropagations_;
                    const Int32 falsified = propagated ^ 1;
                    std::vector<Watcher>& watchList = watches_[static_cast<SizeType>(propagated)]; SizeType read = 0;
                    SizeType write = 0;
                    while (read < watchList.size())
                    {
                        const Watcher watcher = watchList[read]; const ClauseRef ref = watcher.Ref;
                        if (arena_[static_cast<SizeType>(ref)] < 0)
                        { ++read; continue; }
                        if (ValueOfCode(watcher.Blocker) == ValueTrue)
                        { watchList[write++] = watcher; ++read; continue; }
                        Int32* const literals = arena_.data() + ref + 2;
                        const Int32 size = arena_[static_cast<SizeType>(ref)];
                        if (literals[0] == falsified)
                        { literals[0] = literals[1]; literals[1] = falsified; }
                        ++read; const Int32 first = literals[0];
                        const Watcher moved{ref, first};
                        if (ValueOfCode(first) == ValueTrue)
                        { watchList[write++] = moved; continue; }
                        bool relocated = false;
                        for (Int32 slot = 2; slot < size; ++slot)
                        {
                            if (ValueOfCode(literals[slot]) != ValueFalse)
                            {
                                literals[1] = literals[slot]; literals[slot] = falsified;
                                watches_[static_cast<SizeType>(literals[1]) ^ 1].push_back(moved); relocated = true;
                                break;
                            }
                        }
                        if (relocated) { continue; }
                        watchList[write++] = moved; const Int8 firstValue = ValueOfCode(first);
                        if (firstValue == ValueFalse)
                        {
                            while (read < watchList.size())
                            { watchList[write++] = watchList[read++]; }
                            watchList.resize(write); qhead_ = trail_.size();
                            return ref;
                        }
                        if (firstValue == ValueUnassigned)
                        { static_cast<void>(EnqueueCode(first, ref)); }
                    }
                    watchList.resize(write);
                }
                return NoClause;
            }

            /// <summary>取活跃度最高的未赋值变量作为决策文字。</summary><param name="code">输出参数：决策文字码，符号来自相位保存。</param>
            /// <returns>还有未赋值变量时返回 true；全部已赋值返回 false。</returns>
            [[nodiscard]] bool PickBranchLiteral(Int32& code)
            {
                for (;;)
                {
                    while (!order_.empty())
                    {
                        const OrderEntry entry = order_.top(); order_.pop();
                        const SizeType variable = static_cast<SizeType>(entry.Variable);
                        if (value_[variable] != ValueUnassigned) { continue; }
                        if (entry.Activity < activity_[variable])
                        { order_.push(OrderEntry{activity_[variable], entry.Variable}); continue; }
                        code = entry.Variable * 2 + ((phase_[variable] != 0) ? 0 : 1);
                        return true;
                    }
                    RebuildOrder();
                    if (order_.empty()) { return false; }
                }
            }

            /// <summary>first-UIP 冲突分析，附带一层自包含极小化。</summary><param name="conflict">冲突子句句柄。</param>
            /// <param name="learnt">输出参数：学习子句文字码，第 0 项为断言文字。</param><param name="backjumpLevel">输出参数：应回跳到的决策层。</param>
            /// <param name="lbd">输出参数：学习子句的 LBD。</param>
            /// <remarks> 极小化只做一层检查：若某学习文字的其余原因文字都已出现在学习子句中，该文字可删除。 这比 MiniSat 的递归极小化弱，但绝对安全且开销恒定。 </remarks>
            void Analyze(ClauseRef conflict, std::vector<Int32>& learnt, Int32& backjumpLevel, Int32& lbd)
            {
                learnt.clear(); learnt.push_back(NoClause);
                Int32 pathCount = 0; Int32 resolved = -1;
                SizeType trailIndex = trail_.size(); ClauseRef reason = conflict;
                const Int32 currentLevel = DecisionLevel();
                do
                {
                    const Int32* const literals = arena_.data() + reason + 2;
                    const Int32 size = arena_[static_cast<SizeType>(reason)];
                    for (Int32 slot = (resolved < 0) ? 0 : 1; slot < size; ++slot)
                    {
                        const Int32 code = literals[slot]; const SizeType variable = static_cast<SizeType>(code >> 1);
                        if (seen_[variable] != 0 || level_[variable] == 0) { continue; }
                        BumpActivity(static_cast<Int32>(variable)); seen_[variable] = 1;
                        analysed_.push_back(code);
                        if (level_[variable] >= currentLevel) { ++pathCount; }
                        else { learnt.push_back(code); }
                    }
                    do
                    {
                        --trailIndex;
                    } while (seen_[static_cast<SizeType>(trail_[trailIndex] >> 1)] == 0);
                    resolved = trail_[trailIndex]; reason = reason_[static_cast<SizeType>(resolved >> 1)];
                    seen_[static_cast<SizeType>(resolved >> 1)] = 0; --pathCount;
                } while (pathCount > 0);
                learnt[0] = resolved ^ 1;
                for (SizeType index = 1; index < learnt.size(); ++index)
                { seen_[static_cast<SizeType>(learnt[index] >> 1)] = 1; }
                minimized_.clear(); minimized_.push_back(learnt[0]);
                for (SizeType index = 1; index < learnt.size(); ++index)
                { if (!IsRedundant(learnt[index])) { minimized_.push_back(learnt[index]); } }
                for (SizeType index = 1; index < learnt.size(); ++index)
                { seen_[static_cast<SizeType>(learnt[index] >> 1)] = 0; }
                for (const Int32 code : analysed_) { seen_[static_cast<SizeType>(code >> 1)] = 0; }
                analysed_.clear(); learnt.swap(minimized_);
                if (learnt.size() == 1)
                {
                    backjumpLevel = 0;
                }
                else
                {
                    SizeType best = 1;
                    for (SizeType index = 2; index < learnt.size(); ++index)
                    {
                        if (level_[static_cast<SizeType>(learnt[index] >> 1)] >
                            level_[static_cast<SizeType>(learnt[best] >> 1)])
                        { best = index; }
                    }
                    const Int32 swap = learnt[1]; learnt[1] = learnt[best];
                    learnt[best] = swap; backjumpLevel = level_[static_cast<SizeType>(learnt[1] >> 1)];
                }
                lbd = ComputeLbd(learnt);
            }

            /// <summary>把学习子句写入子句库并挂上观察表。</summary><param name="literals">学习子句文字码，第 0 项必须是断言文字。</param>
            /// <param name="lbd">该子句的 LBD，用于后续缩减。</param><returns>新子句句柄，可直接用作断言文字的原因子句。</returns>
            [[nodiscard]] ClauseRef AddLearntClause(const std::vector<Int32>& literals, Int32 lbd)
            {
                const ClauseRef ref = Allocate(static_cast<Int32>(literals.size()), lbd);
                Int32* const target = arena_.data() + ref + 2;
                for (SizeType index = 0; index < literals.size(); ++index)
                { target[index] = literals[index]; }
                if (literals.size() >= 2) { Attach(ref); }
                learnts_.push_back(LearntEntry{ref, lbd});
                return ref;
            }

            /// <summary>按 LBD 缩减学习子句库。</summary><param name="keepRatio">非 glue 子句的保留比例，0.5 表示删掉一半候选。</param>
            /// <returns>本次删除的子句条数。</returns>
            /// <remarks> LBD 不大于 2 的 glue 子句、二元子句以及仍被当作原因使用的锁定子句永不删除； 其余按 LBD 降序与长度降序淘汰，删除后过滤观察表，废弃空间过半时整体搬迁压缩。 </remarks>
            SizeType ReduceDb(Float64 keepRatio)
            {
                locked_.clear();
                for (SizeType variable = 0; variable < variableCount_; ++variable)
                {
                    const ClauseRef reason = reason_[variable];
                    if (reason >= 0 && value_[variable] != ValueUnassigned)
                    { locked_.push_back(reason); }
                }
                candidates_.clear();
                for (SizeType index = 0; index < learnts_.size(); ++index)
                {
                    const LearntEntry& entry = learnts_[index];
                    if (entry.Lbd <= 2 || arena_[static_cast<SizeType>(entry.Ref)] <= 2) { continue; }
                    if (std::find(locked_.begin(), locked_.end(), entry.Ref) != locked_.end())
                    { continue; }
                    candidates_.push_back(index);
                }
                if (candidates_.empty()) { return 0; }
                const SatKernel* const self = this;
                std::sort(candidates_.begin(), candidates_.end(), [self](SizeType left, SizeType right)
                          {
                              const LearntEntry& first = self->learnts_[left];
                              const LearntEntry& second = self->learnts_[right];
                              if (first.Lbd != second.Lbd) { return first.Lbd > second.Lbd; }
                              return self->arena_[static_cast<SizeType>(first.Ref)] >
                                     self->arena_[static_cast<SizeType>(second.Ref)];
                          });
                const Float64 ratio = (keepRatio > 0.0 && keepRatio < 1.0) ? keepRatio : 0.5;
                SizeType removeCount = static_cast<SizeType>(
                    static_cast<Float64>(candidates_.size()) * (1.0 - ratio));
                if (removeCount == 0) { removeCount = 1; }
                SizeType wasted = 0;
                for (SizeType index = 0; index < removeCount; ++index)
                {
                    const ClauseRef ref = learnts_[candidates_[index]].Ref;
                    wasted += static_cast<SizeType>(arena_[static_cast<SizeType>(ref)] + 2);
                    arena_[static_cast<SizeType>(ref)] = -1;
                }
                for (std::vector<Watcher>& list : watches_)
                {
                    SizeType write = 0;
                    for (SizeType read = 0; read < list.size(); ++read)
                    { if (arena_[static_cast<SizeType>(list[read].Ref)] >= 0) { list[write++] = list[read]; } }
                    list.resize(write);
                }
                SizeType kept = 0;
                for (SizeType index = 0; index < learnts_.size(); ++index)
                {
                    if (arena_[static_cast<SizeType>(learnts_[index].Ref)] >= 0)
                    { learnts_[kept++] = learnts_[index]; }
                }
                learnts_.resize(kept);
                if (wasted * 2 > arena_.size()) { Relocate(); }
                return removeCount;
            }

            /// <summary>导出当前赋值。</summary><returns>按变量下标索引的布尔列表；未赋值变量记为 false。</returns>
            [[nodiscard]] List<bool> Model() const
            {
                List<bool> model; model.Resize(variableCount_, false);
                for (SizeType variable = 0; variable < variableCount_; ++variable)
                { model[variable] = value_[variable] == ValueTrue; }
                return model;
            }

        private:
            ClauseRef Allocate(Int32 size, Int32 lbd)
            {
                const ClauseRef ref = static_cast<ClauseRef>(arena_.size()); arena_.push_back(size);
                arena_.push_back(lbd); arena_.resize(arena_.size() + static_cast<SizeType>(size), 0);
                return ref;
            }

            void Attach(ClauseRef ref)
            {
                if (arena_[static_cast<SizeType>(ref)] < 2) { return; }
                const Int32* const literals = arena_.data() + ref + 2; const Int32 first = literals[0];
                const Int32 second = literals[1];
                watches_[static_cast<SizeType>(first) ^ 1].push_back(Watcher{ref, second});
                watches_[static_cast<SizeType>(second) ^ 1].push_back(Watcher{ref, first});
            }

            [[nodiscard]] bool IsLocked(ClauseRef ref) const noexcept
            {
                const SizeType variable =
                    static_cast<SizeType>(arena_[static_cast<SizeType>(ref) + 2] >> 1);
                return value_[variable] == ValueTrue && reason_[variable] == ref;
            }

            [[nodiscard]] bool IsRedundant(Int32 literal) const noexcept
            {
                const ClauseRef reason = reason_[static_cast<SizeType>(literal >> 1)];
                if (reason == NoClause) { return false; }
                const Int32* const literals = arena_.data() + reason + 2;
                const Int32 size = arena_[static_cast<SizeType>(reason)];
                for (Int32 slot = 1; slot < size; ++slot)
                {
                    const SizeType variable = static_cast<SizeType>(literals[slot] >> 1);
                    if (level_[variable] != 0 && seen_[variable] == 0) { return false; }
                }
                return true;
            }

            void BumpActivity(Int32 variable)
            {
                const SizeType slot = static_cast<SizeType>(variable); activity_[slot] += variableIncrement_;
                if (activity_[slot] > 1.0e100)
                {
                    for (SizeType index = 0; index < variableCount_; ++index)
                    { activity_[index] *= 1.0e-100; }
                    variableIncrement_ *= 1.0e-100;
                }
                order_.push(OrderEntry{activity_[slot], variable});
                CompactOrder();
            }

            void CompactOrder()
            { if (order_.size() <= variableCount_ * 4 + 64) { return; } RebuildOrder(); }

            void RebuildOrder()
            {
                while (!order_.empty()) { order_.pop(); }
                for (SizeType variable = 0; variable < variableCount_; ++variable)
                {
                    if (value_[variable] == ValueUnassigned)
                    { order_.push(OrderEntry{activity_[variable], static_cast<Int32>(variable)}); }
                }
            }

            [[nodiscard]] Int32 ComputeLbd(const std::vector<Int32>& literals)
            {
                ++levelStampCounter_; Int32 count = 0;
                for (const Int32 code : literals)
                {
                    const SizeType level =
                        static_cast<SizeType>(level_[static_cast<SizeType>(code >> 1)]);
                    if (levelStamp_[level] != levelStampCounter_)
                    { levelStamp_[level] = levelStampCounter_; ++count; }
                }
                return count;
            }

            void Relocate()
            {
                remap_.assign(arena_.size(), NoClause); std::vector<Int32> fresh;
                for (SizeType index = 0; index < problemRefs_.size(); ++index)
                { problemRefs_[index] = CopyClause(problemRefs_[index], fresh); }
                for (SizeType index = 0; index < learnts_.size(); ++index)
                { learnts_[index].Ref = CopyClause(learnts_[index].Ref, fresh); }
                arena_.swap(fresh);
                for (std::vector<Watcher>& list : watches_) { list.clear(); }
                for (const ClauseRef ref : problemRefs_) { Attach(ref); }
                for (const LearntEntry& entry : learnts_) { Attach(entry.Ref); }
                for (SizeType variable = 0; variable < variableCount_; ++variable)
                {
                    if (reason_[variable] != NoClause)
                    { reason_[variable] = remap_[static_cast<SizeType>(reason_[variable])]; }
                }
            }

            ClauseRef CopyClause(ClauseRef ref, std::vector<Int32>& fresh)
            {
                const SizeType source = static_cast<SizeType>(ref); const Int32 size = arena_[source];
                const ClauseRef target = static_cast<ClauseRef>(fresh.size()); fresh.push_back(size);
                fresh.push_back(arena_[source + 1]);
                for (Int32 slot = 0; slot < size; ++slot)
                { fresh.push_back(arena_[source + 2 + static_cast<SizeType>(slot)]); }
                remap_[source] = target;
                return target;
            }

            std::vector<Int32> arena_; std::vector<std::vector<Watcher>> watches_;
            std::vector<ClauseRef> problemRefs_; std::vector<LearntEntry> learnts_;
            std::vector<Int8> value_; std::vector<Int32> level_;
            std::vector<ClauseRef> reason_; std::vector<Int32> trail_;
            std::vector<SizeType> trailLim_; std::vector<UInt8> phase_;
            std::vector<Float64> activity_;
            std::priority_queue<OrderEntry, std::vector<OrderEntry>, OrderLess> order_; std::vector<UInt8> seen_;
            std::vector<UInt8> mark_; std::vector<Int32> levelStamp_;
            std::vector<Int32> scratch_; std::vector<Int32> minimized_;
            std::vector<Int32> analysed_; std::vector<ClauseRef> locked_;
            std::vector<SizeType> candidates_; std::vector<Int32> remap_;
            SizeType qhead_ = 0; SizeType variableCount_ = 0;
            Float64 variableIncrement_ = 1.0; Float64 variableDecay_ = 0.95;
            bool phaseSaving_ = true; bool triviallyUnsat_ = false;
            Int32 levelStampCounter_ = 0; UInt64 totalDecisions_ = 0;
            UInt64 totalPropagations_ = 0; UInt64 totalConflicts_ = 0;
        };
    }  // namespace detail


    // ========================================================================
    //  DpllSolver —— 双观察文字 + VSIDS + 相位保存 + 时序回溯
    // ========================================================================

    /// <summary>DPLL 求解器：双观察文字传播、VSIDS 变量活跃度、相位保存、严格时序回溯。</summary>
    /// <remarks> 决策栈每层记录一个（变量, 已试极性）对：先试一个极性，失败后试另一个，两个极性都失败 才弹出该层。因此这是完备的字典序树搜索，但没有任何学习与重启，在鸽巢类实例上会指数 爆炸；保留它作为对照实现，用来说明
    /// CDCL 的收益。 </remarks>
    class DpllSolver final
    {
    public:
        /// <summary>构造求解器并采用默认选项。</summary>
        DpllSolver() = default;

        /// <summary>构造求解器并采用给定选项。</summary><param name="options">求解选项。</param>
        explicit DpllSolver(const SatSolverOptions& options)
            : options_(options)
        {
        }

        /// <summary>替换求解选项。</summary><param name="options">新的选项，仅影响后续求解。</param>
        void SetOptions(const SatSolverOptions& options) noexcept { options_ = options; }

        /// <summary>读取当前求解选项。</summary><returns>选项的常引用。</returns>
        [[nodiscard]] const SatSolverOptions& Options() const noexcept { return options_; }

        /// <summary>加载整条公式，替换此前的全部内容。</summary><param name="formula">待求解的公式；不做化简，原样读入。</param>
        void Load(const CnfFormula& formula)
        {
            kernel_.Reset(options_); assumptions_.Clear();
            decisions_.clear(); variableCount_ = formula.VariableCount();
            kernel_.EnsureVars(variableCount_);
            for (SizeType index = 0; index < formula.ClauseCount(); ++index)
            { static_cast<void>(kernel_.AddProblemClause(formula.GetClause(index))); }
        }

        /// <summary>追加一条子句，保留此前的活跃度与相位。</summary><param name="clause">待追加的子句。</param>
        /// <returns>该子句被接受时返回 true；空子句或矛盾单元子句返回 false。</returns>
        [[nodiscard]] bool AddClause(const Clause& clause)
        {
            if (clause.Count() == 0) { return false; }
            for (SizeType index = 0; index < clause.Count(); ++index)
            {
                const Int32 variable = clause[index].Variable();
                if (variable >= 0 && static_cast<SizeType>(variable) + 1 > variableCount_)
                { variableCount_ = static_cast<SizeType>(variable) + 1; }
            }
            return kernel_.AddProblemClause(clause);
        }

        /// <summary>为下一次求解加入一条临时假设。</summary><param name="literal">被假定为真的文字。</param>
        /// <remarks>假设只作用于紧接着的那一次 Solve，求解结束后自动清空。</remarks>
        void Assume(Literal literal) { assumptions_.Add(literal); }

        /// <summary>清空假设集。</summary>
        void ClearAssumptions() { assumptions_.Clear(); }

        /// <summary>读取当前假设集。</summary><returns>假设文字的常引用列表。</returns>
        [[nodiscard]] const List<Literal>& Assumptions() const noexcept { return assumptions_; }

        /// <summary>变量个数。</summary><returns>已装载公式的变量个数，含未被引用的变量。</returns>
        [[nodiscard]] SizeType VariableCount() const noexcept { return variableCount_; }

        /// <summary>求解器累计统计量。</summary><returns>决策、传播、冲突等累计计数快照。</returns>
        [[nodiscard]] SatStatistics Statistics() const
        {
            SatStatistics statistics; statistics.Decisions = kernel_.TotalDecisions();
            statistics.Propagations = kernel_.TotalPropagations(); statistics.Conflicts = kernel_.TotalConflicts();
            statistics.LastSolveSeconds = lastSeconds_;
            return statistics;
        }

        /// <summary>执行一次求解。</summary><returns>结论与本次调用的工作量统计。</returns><remarks>每次调用都从第 0 层重新开始，但活跃度与相位从上次延续。</remarks>
        [[nodiscard]] SatResult Solve()
        {
            const Clock::time_point started = Clock::now(); SatResult result;
            const UInt64 decisionsBefore = kernel_.TotalDecisions();
            const UInt64 propagationsBefore = kernel_.TotalPropagations();
            const UInt64 conflictsBefore = kernel_.TotalConflicts();
            result.UnderAssumptions = !assumptions_.IsEmpty(); decisions_.clear();
            if (kernel_.IsTriviallyUnsat())
            {
                result.ProvedUnsat = true;
            }
            else
            {
                kernel_.CancelUntil(0);
                if (!ApplyAssumptions()) { result.ProvedUnsat = true; }
                else { static_cast<void>(Search(result)); }
            }
            if (result.IsSatisfiable) { result.Assignment = kernel_.Model(); }
            Finish(result, decisionsBefore, propagationsBefore, conflictsBefore, started);
            return result;
        }

    private:
        /// <summary>别名 <c>Clock</c>：等价于声明中的目标类型。</summary>
        using Clock = std::chrono::steady_clock;

        /// <summary>类型 <c>DecisionFrame</c>：职责与用法见下列公开成员。</summary>
        struct DecisionFrame
        {
            /// <summary>字段 <c>Code</c>：保存所属类型的状态。</summary>
            Int32 Code = 0; bool TriedOpposite = false;
        };

        void Finish(SatResult& result, UInt64 decisionsBefore, UInt64 propagationsBefore, UInt64 conflictsBefore,
                    const Clock::time_point& started)
        {
            result.Decisions = kernel_.TotalDecisions() - decisionsBefore;
            result.Propagations = kernel_.TotalPropagations() - propagationsBefore;
            result.Conflicts = kernel_.TotalConflicts() - conflictsBefore;
            result.Seconds = std::chrono::duration<Float64>(Clock::now() - started).count();
            lastSeconds_ = result.Seconds; assumptions_.Clear();
        }

        [[nodiscard]] bool ApplyAssumptions()
        {
            for (SizeType index = 0; index < assumptions_.Count(); ++index)
            { if (!kernel_.Enqueue(assumptions_[index], detail::NoClause)) { return false; } }
            return true;
        }

        [[nodiscard]] bool Search(SatResult& result)
        {
            for (;;)
            {
                if (kernel_.Propagate() != detail::NoClause)
                {
                    kernel_.NoteConflict();
                    if (!BacktrackOnConflict())
                    { result.ProvedUnsat = true; return true; }
                    if (options_.ConflictBudget != 0 && kernel_.TotalConflicts() >= options_.ConflictBudget)
                    { return false; }
                    continue;
                }
                Int32 decision = 0;
                if (!kernel_.PickBranchLiteral(decision))
                { result.IsSatisfiable = true; return true; }
                kernel_.NoteDecision(); kernel_.NewDecisionLevel();
                static_cast<void>(kernel_.EnqueueCode(decision, detail::NoClause));
                decisions_.push_back(DecisionFrame{decision, false});
            }
        }

        [[nodiscard]] bool BacktrackOnConflict()
        {
            while (!decisions_.empty() && decisions_.back().TriedOpposite)
            { kernel_.CancelUntil(kernel_.DecisionLevel() - 1); decisions_.pop_back(); }
            if (decisions_.empty()) { return false; }
            const Int32 code = decisions_.back().Code; kernel_.CancelUntil(kernel_.DecisionLevel() - 1);
            decisions_.back().TriedOpposite = true; kernel_.NewDecisionLevel();
            static_cast<void>(kernel_.EnqueueCode(code ^ 1, detail::NoClause));
            return true;
        }

        detail::SatKernel kernel_; SatSolverOptions options_;
        List<Literal> assumptions_; std::vector<DecisionFrame> decisions_;
        SizeType variableCount_ = 0; Float64 lastSeconds_ = 0.0;
    };

    // ========================================================================
    //  CdclSolver —— first-UIP + 非时序回跳 + 学习 + 重启 + LBD 缩减
    // ========================================================================

    /// <summary>CDCL 求解器：first-UIP 冲突分析、非时序回跳、子句学习、重启与按 LBD 的学习库缩减。</summary>
    /// <remarks> 这是本文件的主要实现，能证明鸽巢 PHP(9,8) 不可满足。要点：变量活跃度采用 VSIDS 风格， 冲突分析时提高且增量按 VariableDecay 指数增长；相位保存让回溯后的决策沿上次符号； 重启按
    /// Luby 或几何策略并保留学习库；学习库按 LBD 淘汰，glue 子句与锁定子句永不删除。 增量口径：AddClause 与 Assume 都不清空学习库，只有 Load 重置。 </remarks>
    class CdclSolver final
    {
    public:
        /// <summary>构造求解器并采用默认选项。</summary>
        CdclSolver() = default;

        /// <summary>构造求解器并采用给定选项。</summary><param name="options">求解选项。</param>
        explicit CdclSolver(const SatSolverOptions& options)
            : options_(options)
        {
        }

        /// <summary>替换求解选项。</summary><param name="options">新的选项，只影响后续求解。</param>
        void SetOptions(const SatSolverOptions& options) noexcept { options_ = options; }

        /// <summary>读取当前求解选项。</summary><returns>选项的常引用。</returns>
        [[nodiscard]] const SatSolverOptions& Options() const noexcept { return options_; }

        /// <summary>加载整条公式，替换此前的全部内容。</summary><param name="formula">待求解的公式。</param><remarks>重置学习库、活跃度、计数器与假设集。</remarks>
        void Load(const CnfFormula& formula)
        {
            kernel_.Reset(options_); assumptions_.Clear();
            variableCount_ = formula.VariableCount(); kernel_.EnsureVars(variableCount_);
            for (SizeType index = 0; index < formula.ClauseCount(); ++index)
            { static_cast<void>(kernel_.AddProblemClause(formula.GetClause(index))); }
            learntLimit_ = (options_.ReduceDbFirst < 100) ? 100 : options_.ReduceDbFirst; restarts_ = 0;
            reductions_ = 0; restartIndex_ = 0;
            restartBudget_ = 0; conflictsSinceRestart_ = 0;
        }

        /// <summary>追加一条子句，保留学习库与活跃度。</summary><param name="clause">待追加的子句。</param>
        /// <returns>该子句被接受时返回 true；空子句或矛盾单元子句返回 false。</returns>
        [[nodiscard]] bool AddClause(const Clause& clause)
        {
            if (clause.Count() == 0) { return false; }
            for (SizeType index = 0; index < clause.Count(); ++index)
            {
                const Int32 variable = clause[index].Variable();
                if (variable >= 0 && static_cast<SizeType>(variable) + 1 > variableCount_)
                { variableCount_ = static_cast<SizeType>(variable) + 1; }
            }
            return kernel_.AddProblemClause(clause);
        }

        /// <summary>为下一次求解加入一条临时假设。</summary><param name="literal">被假定为真的文字。</param>
        /// <remarks> 假设作用于紧接着的那一次 Solve，调用结束后自动清空。结论是公式加假设的可满足性； 本实现不提取假设子集，因此 UnderAssumptions 只表示结论用到了假设，不构成极小核。 </remarks>
        void Assume(Literal literal) { assumptions_.Add(literal); }

        /// <summary>清空假设集。</summary>
        void ClearAssumptions() { assumptions_.Clear(); }

        /// <summary>读取当前假设集。</summary><returns>假设文字的常引用列表。</returns>
        [[nodiscard]] const List<Literal>& Assumptions() const noexcept { return assumptions_; }

        /// <summary>变量个数。</summary><returns>已装载公式的变量个数。</returns>
        [[nodiscard]] SizeType VariableCount() const noexcept { return variableCount_; }

        /// <summary>学习子句库当前条数。</summary><returns>尚未被缩减删除的学习子句条数。</returns>
        [[nodiscard]] SizeType LearntClauseCount() const noexcept
        { return kernel_.LearntClauseCount(); }

        /// <summary>求解器累计统计量。</summary><returns>决策、传播、冲突、重启与学习库规模快照。</returns>
        [[nodiscard]] SatStatistics Statistics() const
        {
            SatStatistics statistics; statistics.Decisions = kernel_.TotalDecisions();
            statistics.Propagations = kernel_.TotalPropagations(); statistics.Conflicts = kernel_.TotalConflicts();
            statistics.Restarts = static_cast<UInt64>(restarts_);
            statistics.LearntClauses = static_cast<UInt64>(kernel_.LearntClauseCount());
            statistics.Reductions = static_cast<UInt64>(reductions_); statistics.LastSolveSeconds = lastSeconds_;
            return statistics;
        }

        /// <summary>执行一次求解。</summary><returns>结论与本次调用的工作量统计。</returns>
        /// <remarks> 每次调用都从第 0 层重新开始，但保留上一次的学习子句与活跃度， 因此加点后重解是真正增量的，第二次调用通常显著更快。 </remarks>
        [[nodiscard]] SatResult Solve()
        {
            const Clock::time_point started = Clock::now(); SatResult result;
            const UInt64 decisionsBefore = kernel_.TotalDecisions();
            const UInt64 propagationsBefore = kernel_.TotalPropagations();
            const UInt64 conflictsBefore = kernel_.TotalConflicts();
            const SizeType learntBefore = kernel_.LearntClauseCount(); const Int32 reductionsBefore = reductions_;
            const Int32 restartsBefore = restarts_; result.UnderAssumptions = !assumptions_.IsEmpty();
            if (kernel_.IsTriviallyUnsat())
            {
                result.ProvedUnsat = true;
            }
            else
            {
                kernel_.CancelUntil(0);
                if (!ApplyAssumptions())
                {
                    result.ProvedUnsat = true;
                }
                else
                {
                    conflictsSinceRestart_ = 0; restartBudget_ = NextRestartBudget();
                    static_cast<void>(Search(result));
                }
            }
            if (result.IsSatisfiable) { result.Assignment = kernel_.Model(); }
            Finish(result, decisionsBefore, propagationsBefore, conflictsBefore,
                   learntBefore, reductionsBefore, restartsBefore, started);
            return result;
        }

    private:
        /// <summary>别名 <c>Clock</c>：等价于声明中的目标类型。</summary>
        using Clock = std::chrono::steady_clock;

        void Finish(SatResult& result, UInt64 decisionsBefore, UInt64 propagationsBefore, UInt64 conflictsBefore,
                    SizeType learntBefore, Int32 reductionsBefore,
                    Int32 restartsBefore, const Clock::time_point& started)
        {
            const SizeType learntNow = kernel_.LearntClauseCount();
            result.Decisions = kernel_.TotalDecisions() - decisionsBefore;
            result.Propagations = kernel_.TotalPropagations() - propagationsBefore;
            result.Conflicts = kernel_.TotalConflicts() - conflictsBefore;
            result.LearntClauses =
                static_cast<UInt64>((learntNow > learntBefore) ? (learntNow - learntBefore) : 0);
            result.Reductions = static_cast<UInt64>(reductions_ - reductionsBefore);
            result.Restarts = static_cast<UInt64>(restarts_ - restartsBefore);
            result.Seconds = std::chrono::duration<Float64>(Clock::now() - started).count();
            lastSeconds_ = result.Seconds; assumptions_.Clear();
        }

        [[nodiscard]] bool ApplyAssumptions()
        {
            for (SizeType index = 0; index < assumptions_.Count(); ++index)
            { if (!kernel_.Enqueue(assumptions_[index], detail::NoClause)) { return false; } }
            return true;
        }

        [[nodiscard]] Int64 NextRestartBudget()
        {
            switch (options_.RestartPolicy)
            {
            case SatRestartPolicy::None:
                return std::numeric_limits<Int64>::max();
            case SatRestartPolicy::Geometric:
            {
                const Float64 factor =
                    (options_.GeometricFactor > 1.0) ? options_.GeometricFactor : 1.5;
                const Int64 base = (options_.GeometricBase > 0) ? options_.GeometricBase : 100;
                Float64 budget = static_cast<Float64>(base);
                for (Int32 step = 0; step < restartIndex_; ++step) { budget *= factor; }
                ++restartIndex_;
                if (budget > 1.0e15) { return std::numeric_limits<Int64>::max(); }
                const Int64 rounded = static_cast<Int64>(budget);
                return (rounded < 1) ? 1 : rounded;
            }
            case SatRestartPolicy::Luby:
            default:
            {
                const Int64 unit = (options_.LubyUnit > 0) ? options_.LubyUnit : 100;
                const Int64 budget = unit * LubyValue(restartIndex_); ++restartIndex_;
                return (budget < 1) ? 1 : budget;
            }
            }
        }

        [[nodiscard]] static Int64 LubyValue(Int32 index) noexcept
        {
            Int64 size = 1; Int32 sequence = 0;
            while (size < static_cast<Int64>(index) + 1)
            { size = 2 * size + 1; ++sequence; if (sequence > 20) { return 1; } }
            while (size - 1 != static_cast<Int64>(index))
            { size = (size - 1) / 2; --sequence; index = static_cast<Int32>(static_cast<Int64>(index) % size); }
            return static_cast<Int64>(1) << ((sequence > 0) ? sequence : 0);
        }

        [[nodiscard]] bool ShouldRestart() const noexcept
        { return options_.RestartPolicy != SatRestartPolicy::None && conflictsSinceRestart_ >= restartBudget_; }

        [[nodiscard]] bool ShouldReduceDb() const noexcept
        { return static_cast<Int64>(kernel_.LearntClauseCount()) >= learntLimit_; }

        void ReduceDb()
        {
            kernel_.ReduceDb(options_.ReduceDbKeepRatio); ++reductions_;
            const Float64 growth = (options_.ReduceDbGrowth > 1.0) ? options_.ReduceDbGrowth : 1.1;
            Float64 next = static_cast<Float64>(learntLimit_) * growth;
            if (next > 1.0e12) { next = 1.0e12; }
            learntLimit_ = static_cast<Int64>(next);
        }

        [[nodiscard]] bool Search(SatResult& result)
        {
            for (;;)
            {
                const detail::ClauseRef conflict = kernel_.Propagate();
                if (conflict != detail::NoClause)
                {
                    kernel_.NoteConflict(); ++conflictsSinceRestart_;
                    if (kernel_.DecisionLevel() == 0)
                    { result.ProvedUnsat = true; return true; }
                    kernel_.Analyze(conflict, learnt_, backjumpLevel_, learntLbd_);
                    kernel_.CancelUntil(backjumpLevel_);
                    const detail::ClauseRef ref = kernel_.AddLearntClause(learnt_, learntLbd_);
                    static_cast<void>(kernel_.EnqueueCode(learnt_[0], ref));
                    if (ShouldReduceDb()) { ReduceDb(); }
                    const bool conflictOut = options_.ConflictBudget != 0 &&
                                             kernel_.TotalConflicts() >= options_.ConflictBudget;
                    const bool propagationOut =
                        options_.PropagationBudget != 0 && kernel_.TotalPropagations() >= options_.PropagationBudget;
                    if (conflictOut || propagationOut) { return false; }
                    if (ShouldRestart())
                    {
                        kernel_.CancelUntil(0); ++restarts_;
                        conflictsSinceRestart_ = 0; restartBudget_ = NextRestartBudget();
                    }
                    continue;
                }
                if (ShouldRestart())
                {
                    kernel_.CancelUntil(0); ++restarts_;
                    conflictsSinceRestart_ = 0; restartBudget_ = NextRestartBudget();
                    continue;
                }
                Int32 decision = 0;
                if (!kernel_.PickBranchLiteral(decision))
                { result.IsSatisfiable = true; return true; }
                kernel_.NoteDecision(); kernel_.NewDecisionLevel();
                static_cast<void>(kernel_.EnqueueCode(decision, detail::NoClause));
            }
        }

        detail::SatKernel kernel_; SatSolverOptions options_;
        List<Literal> assumptions_; std::vector<Int32> learnt_;
        Int32 learntLbd_ = 0; Int32 backjumpLevel_ = 0;
        SizeType variableCount_ = 0; Int64 learntLimit_ = 4000;
        Int32 restarts_ = 0; Int32 reductions_ = 0;
        Int32 restartIndex_ = 0; Int64 restartBudget_ = 0;
        Int64 conflictsSinceRestart_ = 0; Float64 lastSeconds_ = 0.0;
    };

    // ========================================================================
    //  自由函数入口
    // ========================================================================

    /// <summary>用 CDCL 求解一条公式。</summary><param name="formula">待求解的公式。</param><param name="options">求解选项。</param>
    /// <returns>结论与工作量统计。</returns>
    [[nodiscard]] inline SatResult SolveSat(const CnfFormula& formula,
                                            const SatSolverOptions& options = SatSolverOptions())
    { CdclSolver solver(options); solver.Load(formula); return solver.Solve(); }

    /// <summary>用 CDCL 求解一条公式，并额外施加一组假设。</summary><param name="formula">待求解的公式。</param>
    /// <param name="assumptions">一次性假设文字列表。</param><param name="options">求解选项。</param>
    /// <returns>结论与工作量统计；UnderAssumptions 标记结论用到了假设。</returns>
    [[nodiscard]] inline SatResult SolveSatWithAssumptions(const CnfFormula& formula,
                                                           const List<Literal>& assumptions,
                                                           const SatSolverOptions& options =
                                                               SatSolverOptions())
    {
        CdclSolver solver(options); solver.Load(formula);
        for (SizeType index = 0; index < assumptions.Count(); ++index)
        { solver.Assume(assumptions[index]); }
        return solver.Solve();
    }

    /// <summary>穷举计数一条公式的模型个数，仅用于小规模标准答案比对。</summary><param name="formula">待计数的公式。</param>
    /// <param name="limit">计数上限，达到即提前停止；0 表示不限制。</param><returns>模型个数；被 limit 截断时等于该上限。</returns>
    /// <remarks> 复杂度是 2 的变量数次方乘以子句数，变量数超过 24 就应改用真正的模型计数器； 变量数超过 30 或公式含空子句时直接返回 0，不做枚举。 </remarks>
    [[nodiscard]] inline UInt64 ModelCountBruteForce(const CnfFormula& formula, UInt64 limit = 0)
    {
        const SizeType variableCount = formula.VariableCount();
        if (variableCount > 30 || formula.HasEmptyClause()) { return 0; }
        List<bool> assignment; assignment.Resize(variableCount, false);
        const UInt64 total = static_cast<UInt64>(1) << variableCount; UInt64 models = 0;
        for (UInt64 mask = 0; mask < total; ++mask)
        {
            for (SizeType variable = 0; variable < variableCount; ++variable)
            { assignment[variable] = ((mask >> variable) & 1ULL) != 0; }
            if (formula.Evaluate(assignment))
            { ++models; if (limit != 0 && models >= limit) { return models; } }
        }
        return models;
    }

    /// <summary>判断一条公式是否为恒真式，即对所有赋值都为真。</summary><param name="formula">待判定的公式。</param>
    /// <returns>恒真时返回 true；不含任何子句的空公式也返回 true。</returns>
    /// <remarks> 合取式恒真当且仅当每个合取子句都恒真，而子句恒真当且仅当它同时含有某变量及其否定， 因此逐条检查互补文字既精确又不需要调用求解器。 </remarks>
    [[nodiscard]] inline bool IsTautology(const CnfFormula& formula)
    {
        for (SizeType index = 0; index < formula.ClauseCount(); ++index)
        { if (!formula.GetClause(index).IsTautology()) { return false; } }
        return true;
    }

    /// <summary>判断公式 a 是否蕴含公式 b，即 a 为真时 b 必为真。</summary><param name="premise">前提公式 a。</param>
    /// <param name="conclusion">结论公式 b。</param><returns>a 蕴含 b 时返回 true。</returns>
    /// <remarks> a 蕴含 b 等价于对 b 的每条子句 C 都有「a 且 C 的全部文字取反」不可满足， 因此逐条子句做一次单元取反求解即可，比整体取范式更省事也更容易保证正确。 变量空间按两式较大者对齐，未引用的高位变量保持自由。 </remarks>
    [[nodiscard]] inline bool Implies(const CnfFormula& premise, const CnfFormula& conclusion)
    {
        const SizeType variableCount =
            (premise.VariableCount() > conclusion.VariableCount()) ? premise.VariableCount()
                                                                   : conclusion.VariableCount();
        for (SizeType index = 0; index < conclusion.ClauseCount(); ++index)
        {
            const Clause& clause = conclusion.GetClause(index); CnfFormula probe;
            probe.AddVariables(variableCount);
            for (SizeType source = 0; source < premise.ClauseCount(); ++source)
            { probe.AddClause(premise.GetClause(source)); }
            for (SizeType position = 0; position < clause.Count(); ++position)
            { probe.AddClause({clause[position].Negated()}); }
            if (SolveSat(probe).IsSatisfiable) { return false; }
        }
        return true;
    }

    /// <summary>构造鸽巢原理实例 PHP(pigeons, holes)：把 pigeons 只鸽子塞进 holes 个洞。</summary><param name="pigeons">鸽子数。</param>
    /// <param name="holes">洞数。</param><returns>CNF 公式；变量（鸽, 洞）按 pigeon 乘 holes 加 hole 编号。</returns>
    /// <remarks> 卫星式编码：每只鸽子至少占一个洞，且任意两只鸽子不能共享同一个洞。 鸽子数大于洞数时不可满足，相等时可满足。 </remarks>
    [[nodiscard]] inline CnfFormula MakePigeonholeFormula(SizeType pigeons, SizeType holes)
    {
        CnfFormula formula; formula.AddVariables(pigeons * holes);
        for (SizeType pigeon = 0; pigeon < pigeons; ++pigeon)
        {
            Clause atLeastOne; atLeastOne.Reserve(holes);
            for (SizeType hole = 0; hole < holes; ++hole)
            { atLeastOne.Push(Literal(static_cast<Int32>(pigeon * holes + hole), false)); }
            formula.AddClause(atLeastOne);
        }
        for (SizeType hole = 0; hole < holes; ++hole)
        {
            for (SizeType first = 0; first < pigeons; ++first)
            {
                for (SizeType second = first + 1; second < pigeons; ++second)
                {
                    const Int32 left = static_cast<Int32>(first * holes + hole);
                    const Int32 right = static_cast<Int32>(second * holes + hole);
                    formula.AddClause({Literal(left, true), Literal(right, true)});
                }
            }
        }
        return formula;
    }
}  // namespace ASL::Mathematics
