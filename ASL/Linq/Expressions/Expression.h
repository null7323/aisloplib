#pragma once

// ============================================================================
//  ASL/Linq/Expressions/Expression.h
//  表达式树 —— 对应 System.Linq.Expressions
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  .NET 的表达式树是"把 C# lambda 交给编译器编译成树"；C++ 没有这种语法钩子，
//  所以这里用**构建器 + 运算符重载**手工拼树，再用解释器执行（等价于
//  Expression.Compile 的解释执行路径）。
//
//  用法
//  --------------------------------------------------------------------------
//      using namespace ASL::Linq::Expressions;
//
//      Expr x = Parameter("x");
//      Expr body = (x * 2 + 1) > 10;
//
//      auto lambda = LambdaExpression<bool, Int32>(body, { x });
//      auto function = lambda.Compile();
//      bool result = function(6);      // true
//
//  支持的节点
//  --------------------------------------------------------------------------
//  * Constant / Parameter
//  * Add / Subtract / Multiply / Divide / Modulo / Negate
//  * Equal / NotEqual / LessThan / LessThanOrEqual / GreaterThan / GreaterThanOrEqual
//  * AndAlso / OrElse / Not / ExclusiveOr
//  * Conditional（三目）
//  * Convert（数值/布尔/文本之间的显式转换）
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Delegate.h"
#include "../../Core/Traits.h"
#include "../../Core/Types.h"
#include "../../Core/Utility.h"
#include "../../Memory/Pointer.h"
#include "../../Runtime/Convert.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"

#include <cmath>
#include <functional>
#include <initializer_list>
#include <type_traits>
#include <utility>

namespace ASL::Linq::Expressions
{
    // ========================================================================
    //  ExpressionType
    // ========================================================================
    /// <summary>类型 <c>ExpressionType</c>：职责与用法见下列公开成员。</summary>
    enum class ExpressionType : UInt8
    {
        /// <summary>枚举值 <c>Constant</c>。</summary>
        Constant = 0,
        /// <summary>枚举值 <c>Parameter</c>。</summary>
        Parameter,
        /// <summary>枚举值 <c>Add</c>。</summary>
        Add,
        /// <summary>枚举值 <c>Subtract</c>。</summary>
        Subtract,
        /// <summary>枚举值 <c>Multiply</c>。</summary>
        Multiply,
        /// <summary>枚举值 <c>Divide</c>。</summary>
        Divide,
        /// <summary>枚举值 <c>Modulo</c>。</summary>
        Modulo,
        /// <summary>枚举值 <c>Negate</c>。</summary>
        Negate,
        /// <summary>枚举值 <c>Equal</c>。</summary>
        Equal,
        /// <summary>枚举值 <c>NotEqual</c>。</summary>
        NotEqual,
        /// <summary>枚举值 <c>LessThan</c>。</summary>
        LessThan,
        /// <summary>枚举值 <c>LessThanOrEqual</c>。</summary>
        LessThanOrEqual,
        /// <summary>枚举值 <c>GreaterThan</c>。</summary>
        GreaterThan,
        /// <summary>枚举值 <c>GreaterThanOrEqual</c>。</summary>
        GreaterThanOrEqual,
        /// <summary>枚举值 <c>AndAlso</c>。</summary>
        AndAlso,
        /// <summary>枚举值 <c>OrElse</c>。</summary>
        OrElse,
        /// <summary>枚举值 <c>Not</c>。</summary>
        Not,
        /// <summary>枚举值 <c>ExclusiveOr</c>。</summary>
        ExclusiveOr,
        /// <summary>枚举值 <c>Conditional</c>。</summary>
        Conditional,
        /// <summary>枚举值 <c>Convert</c>。</summary>
        Convert
    };

    /// <summary>把节点类型枚举映射为稳定英文名称，供调试输出与表达式文本化使用。</summary>
    /// <param name="type">待转换的节点类型；传入未列出的枚举值时走兜底分支。</param>
    /// <returns>返回静态字符串指针，如 <c>Add</c>、<c>Conditional</c>；未识别的枚举值返回 <c>Unknown</c>。</returns>
    [[nodiscard]] inline const char* ExpressionTypeName(ExpressionType type) noexcept
    {
        switch (type)
        {
        case ExpressionType::Constant:           return "Constant";
        case ExpressionType::Parameter:          return "Parameter";
        case ExpressionType::Add:                return "Add";
        case ExpressionType::Subtract:           return "Subtract";
        case ExpressionType::Multiply:           return "Multiply";
        case ExpressionType::Divide:             return "Divide";
        case ExpressionType::Modulo:             return "Modulo";
        case ExpressionType::Negate:             return "Negate";
        case ExpressionType::Equal:              return "Equal";
        case ExpressionType::NotEqual:           return "NotEqual";
        case ExpressionType::LessThan:           return "LessThan";
        case ExpressionType::LessThanOrEqual:    return "LessThanOrEqual";
        case ExpressionType::GreaterThan:        return "GreaterThan";
        case ExpressionType::GreaterThanOrEqual: return "GreaterThanOrEqual";
        case ExpressionType::AndAlso:            return "AndAlso";
        case ExpressionType::OrElse:             return "OrElse";
        case ExpressionType::Not:                return "Not";
        case ExpressionType::ExclusiveOr:        return "ExclusiveOr";
        case ExpressionType::Conditional:        return "Conditional";
        case ExpressionType::Convert:            return "Convert";
        }
        return "Unknown";
    }

    // ========================================================================
    //  EvalValue —— 求值期的动态值
    // ========================================================================
    /// <summary>类型 <c>EvalValue</c>：职责与用法见下列公开成员。</summary>
    class EvalValue
    {
    public:
        /// <summary>类型 <c>Kind</c>：职责与用法见下列公开成员。</summary>
        enum class Kind : UInt8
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
            Text
        };

        /// <summary>构造 Null 类型的默认值：数值域均为零、文本为空串，用作未绑定参数的求值结果。</summary>
        EvalValue() = default;

        /// <summary>构造布尔型求值值，把布尔标志封装为动态值。</summary>
        /// <param name="value">要封装的布尔值，<c>true</c> 或 <c>false</c>。</param>
        /// <returns>返回 <c>Kind</c> 为 <c>Boolean</c> 的 <c>EvalValue</c>。</returns>
        static EvalValue FromBoolean(bool value)
        {
            EvalValue result;
            result.kindValue = Kind::Boolean;
            result.boolValue = value;
            return result;
        }

        /// <summary>构造整数型求值值，以 64 位补码保存，避免表达式求值时溢出到浮点路径。</summary>
        /// <param name="value">要封装的整数，可覆盖 <c>Int64</c> 全范围。</param>
        /// <returns>返回 <c>Kind</c> 为 <c>Integer</c> 的 <c>EvalValue</c>。</returns>
        static EvalValue FromInteger(Int64 value)
        {
            EvalValue result;
            result.kindValue = Kind::Integer;
            result.intValue = value;
            return result;
        }

        /// <summary>构造浮点型求值值，按双精度原样保存，供混合算术和文本转换使用。</summary>
        /// <param name="value">要封装的浮点值；<c>NaN</c> 与无穷大不做过滤，与数值写出逻辑不同。</param>
        /// <returns>返回 <c>Kind</c> 为 <c>Number</c> 的 <c>EvalValue</c>。</returns>
        static EvalValue FromNumber(double value)
        {
            EvalValue result;
            result.kindValue = Kind::Number;
            result.numberValue = value;
            return result;
        }

        /// <summary>构造文本型求值值，按值接管字符串缓冲，供比较和字符串化使用。</summary>
        /// <param name="value">要封装的文本，按值传入后移动保存；允许为空串。</param>
        /// <returns>返回 <c>Kind</c> 为 <c>Text</c> 的 <c>EvalValue</c>。</returns>
        static EvalValue FromText(String value)
        {
            EvalValue result;
            result.kindValue = Kind::Text;
            result.textValue = std::move(value);
            return result;
        }

        /// <summary>读取当前动态类型标签，决定后续该调用哪个 <c>AsXxx</c> 转换函数。</summary>
        /// <returns>返回 <c>Null</c>、<c>Boolean</c>、<c>Integer</c>、<c>Number</c> 或 <c>Text</c> 之一。</returns>
        [[nodiscard]] Kind Type() const noexcept { return kindValue; }
        /// <summary>判断是否为默认空值，用于区分未绑定参数与显式写入的零值。</summary>
        /// <returns><c>Kind</c> 为 <c>Null</c> 时返回 <c>true</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept { return kindValue == Kind::Null; }
        /// <summary>判断是否为整数型，决定算术是否走整数路径以避免精度损失。</summary>
        /// <returns><c>Kind</c> 为 <c>Integer</c> 时返回 <c>true</c>。</returns>
        [[nodiscard]] bool IsInteger() const noexcept { return kindValue == Kind::Integer; }
        /// <summary>判断是否为浮点型，与 <c>IsInteger</c> 一起用于选择算术分支。</summary>
        /// <returns><c>Kind</c> 为 <c>Number</c> 时返回 <c>true</c>。</returns>
        [[nodiscard]] bool IsNumber() const noexcept { return kindValue == Kind::Number; }

        /// <summary>按统一规则把任意动态类型解释为布尔：数值看是否为零，文本看是否为空。</summary>
        /// <returns>返回转换后的布尔值；<c>Null</c>、零值与空串为 <c>false</c>，其余为 <c>true</c>。</returns>
        [[nodiscard]] bool AsBoolean() const
        {
            switch (kindValue)
            {
            case Kind::Null:    return false;
            case Kind::Boolean: return boolValue;
            case Kind::Integer: return intValue != 0;
            case Kind::Number:  return numberValue != 0.0;
            case Kind::Text:    return !textValue.IsEmpty();
            }
            return false;
        }

        /// <summary>把当前值转为 64 位整数：布尔 true 记 1，浮点向零截断，文本走解析转换。</summary>
        /// <returns>返回转换结果；<c>Null</c> 或不可解析的文本返回 0。</returns>
        [[nodiscard]] Int64 AsInt64() const
        {
            switch (kindValue)
            {
            case Kind::Null:    return 0;
            case Kind::Boolean: return boolValue ? 1 : 0;
            case Kind::Integer: return intValue;
            case Kind::Number:  return static_cast<Int64>(numberValue);
            case Kind::Text:    return Runtime::Convert::ToInt64(textValue);
            }
            return 0;
        }

        /// <summary>把当前值转为双精度：布尔 true 记 1.0，整数转换可能丢失低位精度，文本走解析转换。</summary>
        /// <returns>返回转换结果；<c>Null</c> 或解析失败返回 0.0。</returns>
        [[nodiscard]] double AsDouble() const
        {
            switch (kindValue)
            {
            case Kind::Null:    return 0.0;
            case Kind::Boolean: return boolValue ? 1.0 : 0.0;
            case Kind::Integer: return static_cast<double>(intValue);
            case Kind::Number:  return numberValue;
            case Kind::Text:    return Runtime::Convert::ToDouble(textValue);
            }
            return 0.0;
        }

        /// <summary>把当前值格式化为文本，供表达式的 <c>ToString</c> 与诊断输出使用。</summary>
        /// <returns>返回转换结果：布尔为 <c>True</c>/<c>False</c>，数值用运行时转换，<c>Null</c> 返回空串。</returns>
        [[nodiscard]] String AsString() const
        {
            switch (kindValue)
            {
            case Kind::Null:    return String();
            case Kind::Boolean: return boolValue ? String("True") : String("False");
            case Kind::Integer: return Runtime::Convert::ToString(intValue);
            case Kind::Number:  return Runtime::Convert::ToString(numberValue);
            case Kind::Text:    return textValue;
            }
            return String();
        }

        /// <summary>数值 &gt; 布尔 &gt; 文本 的一致比较</summary>
        /// <param name="other">参与比较的另一个求值值，可为任意 <c>Kind</c>。</param>
        /// <returns>返回 -1、0、1 分别表示小于、相等、大于：数值与布尔统一按数值比较，文本按字典序，其余按 <c>Kind</c> 枚举顺序。</returns>
        /// <remarks>跨类别时按 <c>Kind</c> 排序而非先做类型转换，避免整数 1 与文本 "1" 被判为相等。</remarks>
        [[nodiscard]] int CompareTo(const EvalValue& other) const
        {
            const bool leftNumeric = IsInteger() || IsNumber() || kindValue == Kind::Boolean;
            const bool rightNumeric = other.IsInteger() || other.IsNumber() ||
                                      other.kindValue == Kind::Boolean;
            if (leftNumeric && rightNumeric)
            {
                if (IsInteger() && other.IsInteger())
                {
                    if (intValue < other.intValue) { return -1; }
                    return intValue > other.intValue ? 1 : 0;
                }
                const double left = AsDouble();
                const double right = other.AsDouble();
                if (left < right) { return -1; }
                return left > right ? 1 : 0;
            }
            if (kindValue == Kind::Text && other.kindValue == Kind::Text)
            {
                return textValue.CompareTo(other.textValue);
            }
            if (kindValue == other.kindValue)
            {
                return 0;
            }
            return static_cast<int>(kindValue) < static_cast<int>(other.kindValue) ? -1 : 1;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const EvalValue& other) const { return CompareTo(other) == 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const EvalValue& other) const { return CompareTo(other) != 0; }

    private:
        /// <summary>当前动态类型标签，决定以下四个域中哪一个保存有效值。</summary>
        Kind kindValue = Kind::Null;
        /// <summary><c>Boolean</c> 类型的值，其余类型下为未使用的初始状态。</summary>
        bool boolValue = false;
        /// <summary><c>Integer</c> 类型的 64 位值，其余类型下为未使用的初始状态。</summary>
        Int64 intValue = 0;
        /// <summary><c>Number</c> 类型的双精度值，其余类型下为未使用的初始状态。</summary>
        double numberValue = 0.0;
        /// <summary><c>Text</c> 类型的文本缓冲，其余类型下保持为空串。</summary>
        String textValue;
    };

    /// <summary>参数绑定表</summary>
    class EvaluationContext
    {
    public:
        /// <summary>追加一条参数绑定；允许同名重复绑定，查找时最先加入的项优先。</summary>
        /// <param name="name">参数名，区分大小写，须与 <c>Parameter</c> 节点的 <c>Name</c> 一致。</param>
        /// <param name="value">要绑定到该名称的值，可传 <c>Null</c> 型值表示未赋值。</param>
        void Bind(const String& name, const EvalValue& value)
        {
            bindings.PushBack(Pair<String, EvalValue>(name, value));
        }

        /// <summary>按名称在绑定表中线性查找，供 <c>Parameter</c> 节点求值时取值。</summary>
        /// <param name="name">待查找的参数名，区分大小写。</param>
        /// <returns>命中时返回首个同名绑定的值；未找到返回 <c>Null</c> 型 <c>EvalValue</c>。</returns>
        [[nodiscard]] EvalValue Lookup(const String& name) const
        {
            const SizeType bindingsCount = bindings.Count();
            for (SizeType i = 0; i < bindingsCount; ++i)
            {
                if (bindings[i].First.CompareTo(name) == 0)
                {
                    return bindings[i].Second;
                }
            }
            return EvalValue();
        }

        /// <summary>移除全部参数绑定，使同一个上下文可重复用于多次求值。</summary>
        void Clear() { bindings.Clear(); }

    private:
        /// <summary>按绑定顺序保存的名值对列表；同名项允许重复，查找以首次命中为准。</summary>
        Collections::List<Pair<String, EvalValue>> bindings;
    };

    template <typename T>
    /// <summary>C++ 值 -&gt; EvalValue</summary>
    /// <param name="value">待封装的 C++ 实参，支持布尔、整型、浮点、<c>String</c> 与 C 字符串。</param>
    /// <returns>返回对应 <c>Kind</c> 的求值值；其余类型在编译期触发 <c>static_assert</c>。</returns>
    /// <remarks>用 <c>if constexpr</c> 按 T 在编译期分派，无运行时开销；整型提升到 <c>Int64</c>，浮点提升到 <c>double</c>。</remarks>
    [[nodiscard]] EvalValue ToEvalValue(const T& value)
    {
        if constexpr (std::is_same_v<T, bool>)
        {
            return EvalValue::FromBoolean(value);
        }
        else if constexpr (std::is_integral_v<T>)
        {
            return EvalValue::FromInteger(static_cast<Int64>(value));
        }
        else if constexpr (std::is_floating_point_v<T>)
        {
            return EvalValue::FromNumber(static_cast<double>(value));
        }
        else if constexpr (std::is_same_v<T, String>)
        {
            return EvalValue::FromText(value);
        }
        else if constexpr (std::is_same_v<T, const char*> || std::is_same_v<T, char*>)
        {
            return EvalValue::FromText(String(value));
        }
        else
        {
            static_assert(sizeof(T) == 0, "Unsupported expression parameter type.");
        }
    }

    template <typename T>
    /// <summary>EvalValue -&gt; C++ 值</summary>
    /// <param name="value">求值结果；其 <c>Kind</c> 与 T 不匹配时按 <c>EvalValue</c> 的转换规则取值。</param>
    /// <returns>返回 T 类型的值；不支持的 T 在编译期触发 <c>static_assert</c>。</returns>
    /// <remarks>与 <c>ToEvalValue</c> 成对使用，分别承担实参绑定和返回值转换。</remarks>
    [[nodiscard]] T FromEvalValue(const EvalValue& value)
    {
        if constexpr (std::is_same_v<T, bool>)
        {
            return value.AsBoolean();
        }
        else if constexpr (std::is_integral_v<T>)
        {
            return static_cast<T>(value.AsInt64());
        }
        else if constexpr (std::is_floating_point_v<T>)
        {
            return static_cast<T>(value.AsDouble());
        }
        else if constexpr (std::is_same_v<T, String>)
        {
            return value.AsString();
        }
        else
        {
            static_assert(sizeof(T) == 0, "Unsupported expression result type.");
        }
    }

    // ========================================================================
    //  节点
    // ========================================================================
    class ExpressionNode;

    /// <summary>表达式句柄（可拷贝，内部共享节点）</summary>
    class Expr
    {
    public:
        /// <summary>构造不持有任何节点的空句柄；<c>IsValid</c> 返回 false，节点属性访问走安全默认值。</summary>
        Expr() = default;
        /// <summary>用已有节点指针构造句柄，内部共享而非拷贝节点；节点一经构造不再被改写。</summary>
        /// <param name="node">指向 <c>ExpressionNode</c> 的共享指针，传空指针可构造空句柄。</param>
        explicit Expr(Memory::SharedPointer<ExpressionNode> node) : nodePointer(std::move(node)) {}

        // 隐式常量：让 x + 1 / x > 10 这样的写法直接可用
        /// <summary>把 32 位整数包装成 <c>Constant</c> 节点，使 <c>x + 1</c> 一类表达式可直接书写。</summary>
        /// <param name="value">整数常量，按 <c>Integer</c> 型保存。</param>
        Expr(Int32 value) : Expr(MakeConstant(EvalValue::FromInteger(value))) {}
        /// <summary>把 64 位整数包装成常量节点，避免大整数被先截断为 32 位。</summary>
        /// <param name="value">64 位整数常量，覆盖 <c>Int64</c> 全范围。</param>
        Expr(Int64 value) : Expr(MakeConstant(EvalValue::FromInteger(value))) {}
        /// <summary>把双精度浮点包装成常量节点，按 <c>Number</c> 型保存。</summary>
        /// <param name="value">浮点常量，<c>NaN</c> 与无穷大原样保留。</param>
        Expr(double value) : Expr(MakeConstant(EvalValue::FromNumber(value))) {}
        /// <summary>把单精度浮点提升为双精度后包装成常量节点。</summary>
        /// <param name="value">单精度浮点常量，提升到 <c>double</c> 不改变数值。</param>
        Expr(float value) : Expr(MakeConstant(EvalValue::FromNumber(static_cast<double>(value)))) {}
        /// <summary>把布尔值包装成常量节点，按 <c>Boolean</c> 型保存，供逻辑运算使用。</summary>
        /// <param name="value">布尔常量。</param>
        Expr(bool value) : Expr(MakeConstant(EvalValue::FromBoolean(value))) {}
        /// <summary>把文本包装成常量节点，字符串内容按值拷贝进节点。</summary>
        /// <param name="value">文本常量，允许空串。</param>
        Expr(const String& value) : Expr(MakeConstant(EvalValue::FromText(value))) {}
        /// <summary>把 C 字符串包装成常量节点，先构造 <c>String</c> 再交给文本常量路径。</summary>
        /// <param name="value">以空字符结尾的 C 字符串，须为非 <c>nullptr</c>。</param>
        Expr(const char* value) : Expr(MakeConstant(EvalValue::FromText(String(value)))) {}

        /// <summary>判断句柄是否持有节点；空句柄的求值与文本化有安全默认行为，但不可构造复合表达式。</summary>
        /// <returns>内部共享指针非空时返回 <c>true</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return nodePointer.Get() != nullptr;
        }

        /// <summary>读取节点的 <c>ExpressionType</c> 标签，用于识别常量、参数、二元运算等节点种类。</summary>
        /// <returns>有效时返回实际节点类型；空句柄返回 <c>Constant</c> 作为默认值。</returns>
        [[nodiscard]] ExpressionType NodeType() const;
        /// <summary>读取 <c>Parameter</c> 节点的参数名，供绑定表按名取值。</summary>
        /// <returns>返回参数名的常量引用；非参数节点或空句柄返回空串的静态引用。</returns>
        [[nodiscard]] const String& ParameterName() const;
        /// <summary>读取 <c>Constant</c> 节点保存的求值值。</summary>
        /// <returns>返回常量值的副本；非常量节点或空句柄返回 <c>Null</c> 型 <c>EvalValue</c>。</returns>
        [[nodiscard]] EvalValue ConstantValue() const;
        /// <summary>把表达式渲染为可读文本，供调试与诊断输出。</summary>
        /// <returns>返回节点描述，如 <c>(x + 1)</c>；空句柄返回 <c>null</c>。</returns>
        [[nodiscard]] String ToString() const;

        /// <summary>在给定绑定表下递归解释执行表达式，是 <c>Compile</c> 生成委托的核心步骤。</summary>
        /// <param name="context">为 <c>Parameter</c> 节点提供取值的绑定表；缺少绑定时该参数求值为 <c>Null</c>。</param>
        /// <returns>返回求值结果；空句柄直接返回 <c>Null</c> 型 <c>EvalValue</c>。</returns>
        /// <remarks>按节点类型递归下降；短路运算只求值被选中的分支，除零等错误由运行时异常抛出。</remarks>
        [[nodiscard]] EvalValue Evaluate(const EvaluationContext& context) const
        {
            if (!IsValid())
            {
                return EvalValue();
            }
            return EvaluateNode(context);
        }

        /// <summary>读取内部共享节点指针，供工厂函数拼装复合表达式时复用同一节点。</summary>
        /// <returns>返回共享指针的常量引用；空句柄时该指针为空，调用方需先检查 <c>IsValid</c>。</returns>
        [[nodiscard]] const Memory::SharedPointer<ExpressionNode>& Node() const noexcept
        {
            return nodePointer;
        }

        // ---- 算术 ----
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator+(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator-(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator*(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator/(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator%(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator-() const;

        // ---- 比较 ----
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator==(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator!=(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator<(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator<=(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator>(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator>=(const Expr& other) const;

        // ---- 逻辑 ----
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator&&(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator||(const Expr& other) const;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Expr operator!() const;

    private:
        /// <summary>创建 <c>Constant</c> 节点并按值保存常量，供各常量构造函数复用。</summary>
        /// <param name="value">要保存的求值值，按值移动进节点，不与调用方共享缓冲。</param>
        /// <returns>返回新节点的共享指针。</returns>
        static Memory::SharedPointer<ExpressionNode> MakeConstant(EvalValue value);
        /// <summary>把求值转交给实际节点的 <c>Evaluate</c>，由节点自身按类型分派。</summary>
        /// <param name="context">向下传递的参数绑定表。</param>
        /// <returns>返回该节点的求值结果；调用前应确保句柄有效。</returns>
        [[nodiscard]] EvalValue EvaluateNode(const EvaluationContext& context) const;

        /// <summary>指向实际节点的共享指针；多个 <c>Expr</c> 可共享同一节点，节点构造后不再修改。</summary>
        Memory::SharedPointer<ExpressionNode> nodePointer;
    };

    // ========================================================================
    //  工厂
    // ========================================================================
    /// <summary>创建保存 32 位整数常量的 <c>Constant</c> 节点。</summary>
    /// <param name="value">整数常量，按 <c>Integer</c> 型保存。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>，可作为子表达式参与组合。</returns>
    [[nodiscard]] Expr Constant(Int32 value);
    /// <summary>创建保存 64 位整数常量的 <c>Constant</c> 节点。</summary>
    /// <param name="value">64 位整数常量，覆盖 <c>Int64</c> 全范围。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    [[nodiscard]] Expr Constant(Int64 value);
    /// <summary>创建保存双精度浮点常量的 <c>Constant</c> 节点。</summary>
    /// <param name="value">浮点常量，<c>NaN</c> 与无穷大原样保留。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    [[nodiscard]] Expr Constant(double value);
    /// <summary>创建保存布尔常量的 <c>Constant</c> 节点。</summary>
    /// <param name="value">布尔常量，用于逻辑运算与条件测试。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    [[nodiscard]] Expr Constant(bool value);
    /// <summary>创建保存文本常量的 <c>Constant</c> 节点，按值拷贝内容。</summary>
    /// <param name="value">文本常量，允许空串。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    [[nodiscard]] Expr Constant(const String& value);
    /// <summary>从 C 字符串创建文本常量节点。</summary>
    /// <param name="value">以空字符结尾的 C 字符串，须为非 <c>nullptr</c>。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    [[nodiscard]] Expr Constant(const char* value);
    /// <summary>创建 <c>Parameter</c> 节点，求值时按名称从绑定表取值。</summary>
    /// <param name="name">参数名，区分大小写，须与 <c>EvaluationContext.Bind</c> 使用的名称一致。</param>
    /// <returns>返回引用该参数节点的 <c>Expr</c>，供组合复合表达式。</returns>
    [[nodiscard]] Expr Parameter(const String& name);
    /// <summary>创建三目条件节点：test 求值为真时取 ifTrue，否则取 ifFalse。</summary>
    /// <param name="test">条件表达式，求值时按 <c>AsBoolean</c> 解释。</param>
    /// <param name="ifTrue">条件为真时求值并返回的子表达式。</param>
    /// <param name="ifFalse">条件为假时求值并返回的子表达式。</param>
    /// <returns>返回 <c>Conditional</c> 节点句柄；只有被选中的分支参与求值。</returns>
    [[nodiscard]] Expr Conditional(const Expr& test, const Expr& ifTrue, const Expr& ifFalse);
    /// <summary>创建短路逻辑与节点，等价于 <c>operator&amp;&amp;</c> 的显式形式。</summary>
    /// <param name="left">左侧操作数，按 <c>AsBoolean</c> 解释。</param>
    /// <param name="right">右侧操作数；left 为假时不参与求值。</param>
    /// <returns>返回 <c>AndAlso</c> 节点句柄，求值结果为布尔型。</returns>
    [[nodiscard]] Expr AndAlso(const Expr& left, const Expr& right);
    /// <summary>创建短路逻辑或节点，等价于 <c>operator||</c> 的显式形式。</summary>
    /// <param name="left">左侧操作数，按 <c>AsBoolean</c> 解释。</param>
    /// <param name="right">右侧操作数；left 为真时不参与求值。</param>
    /// <returns>返回 <c>OrElse</c> 节点句柄，求值结果为布尔型。</returns>
    [[nodiscard]] Expr OrElse(const Expr& left, const Expr& right);
    /// <summary>创建逻辑异或节点，两侧都会求值，结果为两者布尔值不等。</summary>
    /// <param name="left">左侧操作数，按 <c>AsBoolean</c> 解释。</param>
    /// <param name="right">右侧操作数，按 <c>AsBoolean</c> 解释。</param>
    /// <returns>返回 <c>ExclusiveOr</c> 节点句柄，求值结果为布尔型。</returns>
    [[nodiscard]] Expr ExclusiveOr(const Expr& left, const Expr& right);
    /// <summary>创建一元逻辑取反节点。</summary>
    /// <param name="operand">被取反的表达式，求值时按 <c>AsBoolean</c> 解释。</param>
    /// <returns>返回 <c>Not</c> 节点句柄，求值结果为布尔型。</returns>
    [[nodiscard]] Expr Not(const Expr& operand);

    // ========================================================================
    //  节点实现
    // ========================================================================
    /// <summary>类型 <c>ExpressionNode</c>：职责与用法见下列公开成员。</summary>
    class ExpressionNode
    {
    public:
        /// <summary>节点类型标签，决定求值与文本化走哪个分支，也决定下面哪个域保存有效数据。</summary>
        ExpressionType Type = ExpressionType::Constant;
        /// <summary>子节点列表：二元节点两个、一元节点一个、条件节点三个，叶子节点为空。</summary>
        Collections::List<Memory::SharedPointer<ExpressionNode>> Children;
        /// <summary>仅 <c>Constant</c> 节点使用的常量值，其余节点忽略该域。</summary>
        EvalValue ConstantValue;
        /// <summary>仅 <c>Parameter</c> 节点使用的参数名，其余节点忽略该域。</summary>
        String Name;

        /// <summary>按 <c>Type</c> 分派求值，效果等同于访问者模式对各类节点执行的 Visit。</summary>
        /// <param name="context">参数绑定表，供 <c>Parameter</c> 节点按名取值。</param>
        /// <returns>返回本节点的求值结果；未识别的类型返回 <c>Null</c> 型值。</returns>
        /// <remarks>用 switch 内联分派而非虚调用；新增节点类型时须同步扩展此处和 <c>Describe</c>。</remarks>
        [[nodiscard]] EvalValue Evaluate(const EvaluationContext& context) const;
        /// <summary>按 <c>Type</c> 生成可读文本，供表达式调试输出。</summary>
        /// <returns>返回节点描述，如 <c>(x + 1)</c>；常量返回其值、参数返回其名。</returns>
        /// <remarks>与 <c>Evaluate</c> 构成一对按类型分派的访问入口，不改写节点状态。</remarks>
        [[nodiscard]] String Describe() const;

    private:
        /// <summary>求值算术二元节点（加、减、乘、除、取模）。</summary>
        /// <param name="context">参数绑定表，向下传给左右两个子节点。</param>
        /// <returns>返回算术结果：两操作数均为整数时走整数路径，否则转双精度；除零抛异常。</returns>
        [[nodiscard]] EvalValue EvaluateBinary(const EvaluationContext& context) const;
        /// <summary>求值比较二元节点（相等至大于等于）。</summary>
        /// <param name="context">参数绑定表，向下传给左右两个子节点。</param>
        /// <returns>返回布尔结果，比较依据 <c>EvalValue.CompareTo</c> 的一致规则。</returns>
        [[nodiscard]] EvalValue EvaluateComparison(const EvaluationContext& context) const;
    };

    namespace Implementation
    {
        /// <summary>函数 <c>MakeBinary</c>：按参数完成对应操作。</summary>
        /// <param name="type">输入参数 <c>type</c>。</param>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline Memory::SharedPointer<ExpressionNode> MakeBinary(
            ExpressionType type, const Memory::SharedPointer<ExpressionNode>& left,
            const Memory::SharedPointer<ExpressionNode>& right)
        {
            Memory::SharedPointer<ExpressionNode> node = Memory::MakeShared<ExpressionNode>();
            node->Type = type;
            node->Children.PushBack(left);
            node->Children.PushBack(right);
            return node;
        }

        /// <summary>函数 <c>MakeUnary</c>：按参数完成对应操作。</summary>
        /// <param name="type">输入参数 <c>type</c>。</param>
        /// <param name="operand">输入参数 <c>operand</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline Memory::SharedPointer<ExpressionNode> MakeUnary(
            ExpressionType type, const Memory::SharedPointer<ExpressionNode>& operand)
        {
            Memory::SharedPointer<ExpressionNode> node = Memory::MakeShared<ExpressionNode>();
            node->Type = type;
            node->Children.PushBack(operand);
            return node;
        }
    }  // namespace Implementation

    /// <summary>函数 <c>MakeConstant</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::SharedPointer<ExpressionNode> Expr::MakeConstant(EvalValue value)
    {
        Memory::SharedPointer<ExpressionNode> node = Memory::MakeShared<ExpressionNode>();
        node->Type = ExpressionType::Constant;
        node->ConstantValue = std::move(value);
        return node;
    }

    /// <summary>函数 <c>NodeType</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline ExpressionType Expr::NodeType() const
    {
        return IsValid() ? nodePointer->Type : ExpressionType::Constant;
    }

    /// <summary>函数 <c>ParameterName</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const String& Expr::ParameterName() const
    {
        static const String empty;
        return IsValid() ? nodePointer->Name : empty;
    }

    /// <summary>函数 <c>ConstantValue</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline EvalValue Expr::ConstantValue() const
    {
        return IsValid() ? nodePointer->ConstantValue : EvalValue();
    }

    /// <summary>函数 <c>ToString</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String Expr::ToString() const
    {
        return IsValid() ? nodePointer->Describe() : String("null");
    }

    /// <summary>函数 <c>EvaluateNode</c>：按参数完成对应操作。</summary>
    /// <param name="context">输入参数 <c>context</c>。</param>
    /// <returns>操作结果。</returns>
    inline EvalValue Expr::EvaluateNode(const EvaluationContext& context) const
    {
        return nodePointer->Evaluate(context);
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator+(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::Add, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator-(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::Subtract, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator*(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::Multiply, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator/(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::Divide, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator%(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::Modulo, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator-() const
    {
        return Expr(Implementation::MakeUnary(ExpressionType::Negate, nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator==(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::Equal, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator!=(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::NotEqual, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator<(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::LessThan, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator<=(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::LessThanOrEqual, nodePointer,
                                               other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator>(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::GreaterThan, nodePointer,
                                               other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator>=(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::GreaterThanOrEqual, nodePointer,
                                               other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator&&(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::AndAlso, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="other">输入参数 <c>other</c>。</param>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator||(const Expr& other) const
    {
        return Expr(Implementation::MakeBinary(ExpressionType::OrElse, nodePointer, other.nodePointer));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Expr Expr::operator!() const
    {
        return Expr(Implementation::MakeUnary(ExpressionType::Not, nodePointer));
    }

    // ---- 工厂实现 ----------------------------------------------------------
    /// <summary>创建保存 32 位整数常量的 <c>Constant</c> 节点。</summary>
    /// <param name="value">整数常量，按 <c>Integer</c> 型保存。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>，可作为子表达式参与组合。</returns>
    inline Expr Constant(Int32 value) { return Expr(value); }
    /// <summary>创建保存 64 位整数常量的 <c>Constant</c> 节点。</summary>
    /// <param name="value">64 位整数常量，覆盖 <c>Int64</c> 全范围。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    inline Expr Constant(Int64 value) { return Expr(value); }
    /// <summary>创建保存双精度浮点常量的 <c>Constant</c> 节点。</summary>
    /// <param name="value">浮点常量，<c>NaN</c> 与无穷大原样保留。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    inline Expr Constant(double value) { return Expr(value); }
    /// <summary>创建保存布尔常量的 <c>Constant</c> 节点。</summary>
    /// <param name="value">布尔常量，用于逻辑运算与条件测试。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    inline Expr Constant(bool value) { return Expr(value); }
    /// <summary>创建保存文本常量的 <c>Constant</c> 节点，按值拷贝内容。</summary>
    /// <param name="value">文本常量，允许空串。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    inline Expr Constant(const String& value) { return Expr(value); }
    /// <summary>从 C 字符串创建文本常量节点。</summary>
    /// <param name="value">以空字符结尾的 C 字符串，须为非 <c>nullptr</c>。</param>
    /// <returns>返回引用该常量节点的 <c>Expr</c>。</returns>
    inline Expr Constant(const char* value) { return Expr(value); }

    /// <summary>创建 <c>Parameter</c> 节点，求值时按名称从绑定表取值。</summary>
    /// <param name="name">参数名，区分大小写，须与 <c>EvaluationContext.Bind</c> 使用的名称一致。</param>
    /// <returns>返回引用该参数节点的 <c>Expr</c>，供组合复合表达式。</returns>
    inline Expr Parameter(const String& name)
    {
        Memory::SharedPointer<ExpressionNode> node = Memory::MakeShared<ExpressionNode>();
        node->Type = ExpressionType::Parameter;
        node->Name = name;
        return Expr(std::move(node));
    }

    /// <summary>创建三目条件节点：test 求值为真时取 ifTrue，否则取 ifFalse。</summary>
    /// <param name="test">条件表达式，求值时按 <c>AsBoolean</c> 解释。</param>
    /// <param name="ifTrue">条件为真时求值并返回的子表达式。</param>
    /// <param name="ifFalse">条件为假时求值并返回的子表达式。</param>
    /// <returns>返回 <c>Conditional</c> 节点句柄；只有被选中的分支参与求值。</returns>
    inline Expr Conditional(const Expr& test, const Expr& ifTrue, const Expr& ifFalse)
    {
        Memory::SharedPointer<ExpressionNode> node = Memory::MakeShared<ExpressionNode>();
        node->Type = ExpressionType::Conditional;
        node->Children.PushBack(test.Node());
        node->Children.PushBack(ifTrue.Node());
        node->Children.PushBack(ifFalse.Node());
        return Expr(std::move(node));
    }

    /// <summary>创建短路逻辑与节点，等价于 <c>operator&amp;&amp;</c> 的显式形式。</summary>
    /// <param name="left">左侧操作数，按 <c>AsBoolean</c> 解释。</param>
    /// <param name="right">右侧操作数；left 为假时不参与求值。</param>
    /// <returns>返回 <c>AndAlso</c> 节点句柄，求值结果为布尔型。</returns>
    inline Expr AndAlso(const Expr& left, const Expr& right)
    {
        return Expr(Implementation::MakeBinary(ExpressionType::AndAlso, left.Node(), right.Node()));
    }

    /// <summary>创建短路逻辑或节点，等价于 <c>operator||</c> 的显式形式。</summary>
    /// <param name="left">左侧操作数，按 <c>AsBoolean</c> 解释。</param>
    /// <param name="right">右侧操作数；left 为真时不参与求值。</param>
    /// <returns>返回 <c>OrElse</c> 节点句柄，求值结果为布尔型。</returns>
    inline Expr OrElse(const Expr& left, const Expr& right)
    {
        return Expr(Implementation::MakeBinary(ExpressionType::OrElse, left.Node(), right.Node()));
    }

    /// <summary>创建逻辑异或节点，两侧都会求值，结果为两者布尔值不等。</summary>
    /// <param name="left">左侧操作数，按 <c>AsBoolean</c> 解释。</param>
    /// <param name="right">右侧操作数，按 <c>AsBoolean</c> 解释。</param>
    /// <returns>返回 <c>ExclusiveOr</c> 节点句柄，求值结果为布尔型。</returns>
    inline Expr ExclusiveOr(const Expr& left, const Expr& right)
    {
        return Expr(Implementation::MakeBinary(ExpressionType::ExclusiveOr, left.Node(), right.Node()));
    }

    /// <summary>创建一元逻辑取反节点。</summary>
    /// <param name="operand">被取反的表达式，求值时按 <c>AsBoolean</c> 解释。</param>
    /// <returns>返回 <c>Not</c> 节点句柄，求值结果为布尔型。</returns>
    inline Expr Not(const Expr& operand)
    {
        return Expr(Implementation::MakeUnary(ExpressionType::Not, operand.Node()));
    }

    // ---- 求值 --------------------------------------------------------------
    /// <summary>函数 <c>EvaluateBinary</c>：按参数完成对应操作。</summary>
    /// <param name="context">输入参数 <c>context</c>。</param>
    /// <returns>操作结果。</returns>
    inline EvalValue ExpressionNode::EvaluateBinary(const EvaluationContext& context) const
    {
        const EvalValue left = Children[0]->Evaluate(context);
        const EvalValue right = Children[1]->Evaluate(context);
        const bool bothInteger = left.IsInteger() && right.IsInteger();

        switch (Type)
        {
        case ExpressionType::Add:
            return bothInteger ? EvalValue::FromInteger(left.AsInt64() + right.AsInt64())
                               : EvalValue::FromNumber(left.AsDouble() + right.AsDouble());
        case ExpressionType::Subtract:
            return bothInteger ? EvalValue::FromInteger(left.AsInt64() - right.AsInt64())
                               : EvalValue::FromNumber(left.AsDouble() - right.AsDouble());
        case ExpressionType::Multiply:
            return bothInteger ? EvalValue::FromInteger(left.AsInt64() * right.AsInt64())
                               : EvalValue::FromNumber(left.AsDouble() * right.AsDouble());
        case ExpressionType::Divide:
            if (bothInteger)
            {
                const Int64 divisor = right.AsInt64();
                if (divisor == 0)
                {
                    Runtime::ThrowHelpers::ThrowDivideByZero();
                }
                return EvalValue::FromInteger(left.AsInt64() / divisor);
            }
            else
            {
                const double divisor = right.AsDouble();
                if (divisor == 0.0)
                {
                    Runtime::ThrowHelpers::ThrowDivideByZero();
                }
                return EvalValue::FromNumber(left.AsDouble() / divisor);
            }
        case ExpressionType::Modulo:
            if (bothInteger)
            {
                const Int64 divisor = right.AsInt64();
                if (divisor == 0)
                {
                    Runtime::ThrowHelpers::ThrowDivideByZero();
                }
                return EvalValue::FromInteger(left.AsInt64() % divisor);
            }
            else
            {
                return EvalValue::FromNumber(std::fmod(left.AsDouble(), right.AsDouble()));
            }
        default:
            return EvalValue();
        }
    }

    /// <summary>函数 <c>EvaluateComparison</c>：按参数完成对应操作。</summary>
    /// <param name="context">输入参数 <c>context</c>。</param>
    /// <returns>操作结果。</returns>
    inline EvalValue ExpressionNode::EvaluateComparison(const EvaluationContext& context) const
    {
        const EvalValue left = Children[0]->Evaluate(context);
        const EvalValue right = Children[1]->Evaluate(context);
        const int comparison = left.CompareTo(right);
        switch (Type)
        {
        case ExpressionType::Equal:              return EvalValue::FromBoolean(comparison == 0);
        case ExpressionType::NotEqual:           return EvalValue::FromBoolean(comparison != 0);
        case ExpressionType::LessThan:           return EvalValue::FromBoolean(comparison < 0);
        case ExpressionType::LessThanOrEqual:    return EvalValue::FromBoolean(comparison <= 0);
        case ExpressionType::GreaterThan:        return EvalValue::FromBoolean(comparison > 0);
        case ExpressionType::GreaterThanOrEqual: return EvalValue::FromBoolean(comparison >= 0);
        default:                                 return EvalValue();
        }
    }

    /// <summary>函数 <c>Evaluate</c>：按参数完成对应操作。</summary>
    /// <param name="context">输入参数 <c>context</c>。</param>
    /// <returns>操作结果。</returns>
    inline EvalValue ExpressionNode::Evaluate(const EvaluationContext& context) const
    {
        switch (Type)
        {
        case ExpressionType::Constant:
            return ConstantValue;
        case ExpressionType::Parameter:
            return context.Lookup(Name);
        case ExpressionType::Add:
        case ExpressionType::Subtract:
        case ExpressionType::Multiply:
        case ExpressionType::Divide:
        case ExpressionType::Modulo:
            return EvaluateBinary(context);
        case ExpressionType::Equal:
        case ExpressionType::NotEqual:
        case ExpressionType::LessThan:
        case ExpressionType::LessThanOrEqual:
        case ExpressionType::GreaterThan:
        case ExpressionType::GreaterThanOrEqual:
            return EvaluateComparison(context);
        case ExpressionType::AndAlso:
            return EvalValue::FromBoolean(Children[0]->Evaluate(context).AsBoolean() &&
                                          Children[1]->Evaluate(context).AsBoolean());
        case ExpressionType::OrElse:
            return EvalValue::FromBoolean(Children[0]->Evaluate(context).AsBoolean() ||
                                          Children[1]->Evaluate(context).AsBoolean());
        case ExpressionType::ExclusiveOr:
            return EvalValue::FromBoolean(Children[0]->Evaluate(context).AsBoolean() !=
                                          Children[1]->Evaluate(context).AsBoolean());
        case ExpressionType::Not:
            return EvalValue::FromBoolean(!Children[0]->Evaluate(context).AsBoolean());
        case ExpressionType::Negate:
        {
            const EvalValue operand = Children[0]->Evaluate(context);
            if (operand.IsInteger())
            {
                return EvalValue::FromInteger(-operand.AsInt64());
            }
            return EvalValue::FromNumber(-operand.AsDouble());
        }
        case ExpressionType::Conditional:
            return Children[0]->Evaluate(context).AsBoolean() ? Children[1]->Evaluate(context)
                                                              : Children[2]->Evaluate(context);
        case ExpressionType::Convert:
            return Children[0]->Evaluate(context);
        }
        return EvalValue();
    }

    /// <summary>函数 <c>Describe</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String ExpressionNode::Describe() const
    {
        switch (Type)
        {
        case ExpressionType::Constant:
            return ConstantValue.AsString();
        case ExpressionType::Parameter:
            return Name;
        case ExpressionType::Negate:
            return String("-(") + Children[0]->Describe() + String(")");
        case ExpressionType::Not:
            return String("!(") + Children[0]->Describe() + String(")");
        case ExpressionType::Conditional:
            return String("(") + Children[0]->Describe() + String(" ? ") +
                   Children[1]->Describe() + String(" : ") + Children[2]->Describe() + String(")");
        default:
            break;
        }

        const char* symbol = "?";
        switch (Type)
        {
        case ExpressionType::Add:                symbol = "+"; break;
        case ExpressionType::Subtract:           symbol = "-"; break;
        case ExpressionType::Multiply:           symbol = "*"; break;
        case ExpressionType::Divide:             symbol = "/"; break;
        case ExpressionType::Modulo:             symbol = "%"; break;
        case ExpressionType::Equal:              symbol = "=="; break;
        case ExpressionType::NotEqual:           symbol = "!="; break;
        case ExpressionType::LessThan:           symbol = "<"; break;
        case ExpressionType::LessThanOrEqual:    symbol = "<="; break;
        case ExpressionType::GreaterThan:        symbol = ">"; break;
        case ExpressionType::GreaterThanOrEqual: symbol = ">="; break;
        case ExpressionType::AndAlso:            symbol = "&&"; break;
        case ExpressionType::OrElse:             symbol = "||"; break;
        case ExpressionType::ExclusiveOr:        symbol = "^"; break;
        default: break;
        }
        return String("(") + Children[0]->Describe() + String(" ") + String(symbol) + String(" ") +
               Children[1]->Describe() + String(")");
    }

    // ========================================================================
    //  LambdaExpression<TReturn(TArgs...)>
    // ========================================================================
    template <typename TReturn, typename... TArguments>
    /// <summary>类型 <c>LambdaExpression</c>：职责与用法见下列公开成员。</summary>
    class LambdaExpression
    {
    public:
        /// <summary>别名 <c>Function</c>：等价于声明中的目标类型。</summary>
        using Function = Delegate<TReturn(TArguments...)>;

        /// <summary>构造无函数体、无形参的空 lambda；调用 <c>Compile</c> 前应先提供两者。</summary>
        LambdaExpression() = default;

        /// <summary>用表达式体和形参列表构造 lambda。</summary>
        /// <param name="lambdaBody">函数体表达式，通常是包含 <c>Parameter</c> 节点的复合表达式。</param>
        /// <param name="lambdaParameters">形参表达式列表，按值接管；元素应为 <c>Parameter</c> 节点。</param>
        LambdaExpression(Expr lambdaBody, Collections::List<Expr> lambdaParameters)
            : body(std::move(lambdaBody))
            , parameters(std::move(lambdaParameters))
        {}

        /// <summary>从初始化列表构造形参的重载，便于使用 <c>{ x, y }</c> 这样的写法。</summary>
        /// <param name="lambdaBody">函数体表达式，通常引用下面列出的形参节点。</param>
        /// <param name="lambdaParameters">形参表达式初始化列表，元素应为 <c>Parameter</c> 节点。</param>
        LambdaExpression(Expr lambdaBody, std::initializer_list<Expr> lambdaParameters)
            : body(std::move(lambdaBody))
            , parameters(lambdaParameters.begin(), lambdaParameters.begin() + lambdaParameters.size())
        {}

        /// <summary>读取函数体表达式句柄。</summary>
        /// <returns>返回内部 <c>Expr</c> 的常量引用，生命周期与 lambda 相同。</returns>
        [[nodiscard]] const Expr& Body() const noexcept { return body; }
        /// <summary>读取形参表达式列表。</summary>
        /// <returns>返回参数列表的常量引用，元素顺序与委托签名中的参数顺序一致。</returns>
        [[nodiscard]] const Collections::List<Expr>& Parameters() const noexcept { return parameters; }
        /// <summary>返回形参数量，供调用方核对实参数目。</summary>
        /// <returns>返回 <c>parameters</c> 中的元素个数；空 lambda 返回 0。</returns>
        [[nodiscard]] SizeType ParameterCount() const noexcept { return parameters.Count(); }

        /// <summary>生成 <c>(p1, p2) =&gt; body</c> 形式的可读文本。</summary>
        /// <returns>返回 lambda 的表达式文本；形参名取自各 <c>Parameter</c> 节点。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("(");
            const SizeType parametersCount = parameters.Count();
            for (SizeType i = 0; i < parametersCount; ++i)
            {
                if (i > 0)
                {
                    builder.Append(", ");
                }
                builder.Append(parameters[i].ParameterName());
            }
            builder.Append(") => ");
            builder.Append(body.ToString());
            return builder.ToStringMove();
        }

        /// <summary>解释执行版 Compile()（对应 Expression&lt;TDelegate&gt;.Compile）</summary>
        /// <returns>返回可调用委托：每次调用新建求值上下文，按位置绑定实参后解释执行函数体。</returns>
        /// <remarks>捕获函数体与形参的副本；与 .NET 编译成 IL 不同，这里返回解释执行闭包，无 JIT 但调用开销更高。</remarks>
        [[nodiscard]] Function Compile() const
        {
            const Expr localBody = body;
            const Collections::List<Expr> localParameters = parameters;
            return [localBody, localParameters](TArguments... arguments) -> TReturn
            {
                EvaluationContext context;
                SizeType index = 0;
                ((context.Bind(localParameters.Count() > index
                                   ? localParameters[index].ParameterName()
                                   : String(),
                               ToEvalValue(arguments)),
                  ++index),
                 ...);
                return FromEvalValue<TReturn>(localBody.Evaluate(context));
            };
        }

        /// <summary>一次性编译并调用 lambda，省去调用方手动保存委托。</summary>
        /// <param name="arguments">与 <c>TArguments</c> 一一对应的实参，按值转发给生成的委托。</param>
        /// <returns>返回解释执行结果，已由 <c>FromEvalValue</c> 转换为 <c>TReturn</c>。</returns>
        /// <remarks>每次调用都重新构造委托；重复调用同一 lambda 时应缓存 <c>Compile</c> 的结果。</remarks>
        [[nodiscard]] TReturn Invoke(TArguments... arguments) const
        {
            return Compile()(std::forward<TArguments>(arguments)...);
        }

    private:
        /// <summary>函数体表达式句柄；求值时按其中引用的形参从上下文取值。</summary>
        Expr body;
        /// <summary>形参表达式列表，顺序与委托签名的参数顺序一致。</summary>
        Collections::List<Expr> parameters;
    };

}  // namespace ASL::Linq::Expressions
