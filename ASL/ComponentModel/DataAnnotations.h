#pragma once

// ============================================================================
//  ASL/ComponentModel/DataAnnotations.h
//  数据校验特性（对应 System.ComponentModel.DataAnnotations）
//
//    ValidationAttribute       —— 所有校验特性的基类
//    RequiredAttribute         —— 必填
//    StringLengthAttribute     —— 字符串长度区间
//    MinLengthAttribute / MaxLengthAttribute
//    RangeAttribute            —— 数值区间
//    RegularExpressionAttribute—— 正则匹配
//    CompareAttribute          —— 与另一个值相等
//    ValidationResult / ValidationContext
//    Validator                 —— 批量校验入口
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * C++ 没有运行时反射，特性不能"贴在字段上"由框架自动发现；
//    这里把特性做成**可携带的校验对象**，由调用方显式传入值：
//        DataAnnotations::RangeAttribute range(0, 100);
//        ValidationResult result;
//        range.TryValidate(120, context, result);      // false
//  * 值统一以 String / Int64 / double 三种形态传入，覆盖配置、表单、JSON
//    这类"文本或数值"的常见来源；自定义特性只需覆写对应的 IsValid 重载。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Text/RegularExpressions.h"

namespace ASL::ComponentModel::DataAnnotations
{
    // ========================================================================
    //  结果与上下文
    // ========================================================================
    /// <summary>类型 <c>ValidationResult</c>：职责与用法见下列公开成员。</summary>
    class ValidationResult
    {
    public:
        /// <summary>失败原因文案；为空串表示校验通过。</summary>
        String ErrorMessage;
        /// <summary>出错成员的路径列表（通常是属性名）；可为空，表示不区分具体成员。</summary>
        Collections::List<String> MemberNames;

        /// <summary>构造"通过"的结果（对应 .NET 的 <c>ValidationResult.Success</c>）。</summary>
        /// <remarks>本类型用"<c>ErrorMessage</c> 为空"表示成功，因此默认构造即成功态。</remarks>
        ValidationResult() = default;

        /// <summary>用一条错误文案构造失败结果。</summary>
        /// <param name="message">失败原因；传空串会得到一个"通过"的结果（不校验非空）。</param>
        explicit ValidationResult(const String& message)
            : ErrorMessage(message)
        {}

        /// <summary>用错误文案与出错成员名构造失败结果。</summary>
        /// <param name="message">失败原因，通常来自 <c>BuildErrorMessage</c>。</param>
        /// <param name="memberName">出错成员名，追加到 <c>MemberNames</c>；可为空串（仍会占用一个元素）。</param>
        ValidationResult(const String& message, const String& memberName)
            : ErrorMessage(message)
        {
            MemberNames.PushBack(memberName);
        }

        /// <summary>判断结果是否为"通过"。</summary>
        /// <returns><c>ErrorMessage</c> 为空时为 true。</returns>
        /// <remarks>
        /// 只看错误文案，不看 <c>MemberNames</c>：手工塞了成员名但文案为空的结果仍算通过。
        /// </remarks>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return ErrorMessage.IsEmpty();
        }
    };

    /// <summary>类型 <c>ValidationContext</c>：职责与用法见下列公开成员。</summary>
    class ValidationContext
    {
    public:
        /// <summary>被校验对象的显示名（通常是属性名或字段名）</summary>
        String DisplayName;
        /// <summary>被校验成员的路径（可为空）</summary>
        String MemberName;
        /// <summary>被校验对象的指针（可为空；自定义特性可用来做跨字段校验）</summary>
        const void* ObjectInstance;

        /// <summary>构造不含任何信息的上下文。显示名与成员名均为空，出错文案会退回 "value"。</summary>
        ValidationContext() noexcept
            : ObjectInstance(nullptr)
        {}

        /// <summary>只指定显示名的上下文（最常见用法：校验单个字段）。</summary>
        /// <param name="displayName">用于错误文案的字段名，可为空串（此时文案使用 "value"）。</param>
        explicit ValidationContext(const String& displayName)
            : DisplayName(displayName)
            , ObjectInstance(nullptr)
        {}

        /// <summary>同时指定显示名与所属对象，便于自定义特性做跨字段校验。</summary>
        /// <param name="displayName">用于错误文案的字段名，可为空串。</param>
        /// <param name="instance">被校验对象的地址，可为 nullptr；本类只保存指针，不参与生命周期管理。</param>
        ValidationContext(const String& displayName, const void* instance)
            : DisplayName(displayName)
            , ObjectInstance(instance)
        {}
    };

    // ========================================================================
    //  ValidationException
    // ========================================================================
    /// <summary>类型 <c>ValidationException</c>：职责与用法见下列公开成员。</summary>
    class ValidationException : public Runtime::Exception
    {
    private:
        /// <summary>随异常一起携带的全部失败结果（按发现顺序），可能为空。</summary>
        Collections::List<ValidationResult> results;

    public:
        /// <summary>只用一条消息构造异常，不携带结构化结果。</summary>
        /// <param name="message">异常消息，通常取第一条失败文案。</param>
        explicit ValidationException(const String& message)
            : Runtime::Exception(message)
        {}

        /// <summary>构造异常并接管全部失败结果。</summary>
        /// <param name="message">异常消息。</param>
        /// <param name="validationResults">失败结果列表，被移入异常对象（调用方之后不可再用原列表内容）。</param>
        ValidationException(const String& message, Collections::List<ValidationResult> validationResults)
            : Runtime::Exception(message)
            , results(std::move(validationResults))
        {}

        /// <summary>取随异常携带的失败结果。</summary>
        /// <returns>结果列表的常量引用，生命周期与异常对象相同；<c>Results()[0]</c> 即消息来源（若存在）。</returns>
        /// <remarks>返回引用而非副本，避免在异常路径上再分配；如需长期保存请自行复制。</remarks>
        [[nodiscard]] const Collections::List<ValidationResult>& Results() const noexcept
        {
            return results;
        }
    };

    // ========================================================================
    //  ValidationAttribute
    // ========================================================================
    /// <summary>类型 <c>ValidationAttribute</c>：职责与用法见下列公开成员。</summary>
    class ValidationAttribute
    {
    public:
        /// <summary>自定义错误消息；为空时使用特性自带的默认文案</summary>
        String ErrorMessage;

        /// <summary>虚析构：允许通过基类指针管理派生特性（例如放进 <c>List&lt;ValidationAttribute*&gt;</c>）。</summary>
        virtual ~ValidationAttribute() = default;

        /// <summary>校验字符串值（默认放行，交给子类覆盖）</summary>
        /// <param name="value">待校验文本，通常来自配置或表单输入。</param>
        /// <returns>基类恒为 true；子类在值不满足约束时返回 false。</returns>
        /// <remarks>派生类只需覆盖与自己相关的重载，其余形态会退化为"转成文本再校验"。</remarks>
        [[nodiscard]] virtual bool IsValid(const String& value) const
        {
            (void)value;
            return true;
        }

        /// <summary>校验 64 位整数；默认转成文本后走字符串规则</summary>
        /// <param name="value">待校验整数（如计数、ID 或 JSON 数值）。</param>
        /// <returns>转成十进制文本后交给 <see cref="IsValid(const String&amp;)"/> 的结果。</returns>
        /// <remarks>便于只为文本实现了一次校验的特性也能直接吃数值；对数值敏感的约束应覆盖本重载。</remarks>
        [[nodiscard]] virtual bool IsValid(Int64 value) const
        {
            return IsValid(Format(value));
        }

        /// <summary>校验浮点数；默认转成文本后走字符串规则</summary>
        /// <param name="value">待校验浮点数。</param>
        /// <returns>转成文本后交给 <see cref="IsValid(const String&amp;)"/> 的结果。</returns>
        /// <remarks>文本化使用 <c>StringBuilder</c> 的默认数字格式，存在精度与小数点差异；区间类校验请覆盖本重载。</remarks>
        [[nodiscard]] virtual bool IsValid(double value) const
        {
            return IsValid(Format(value));
        }

        /// <summary>校验并把失败原因写入 result（成功时 result 被清空）</summary>
        /// <param name="value">待校验文本。</param>
        /// <param name="context">校验上下文，失败时从中取 <c>DisplayName</c> 拼文案、<c>MemberName</c> 填成员路径。</param>
        /// <param name="result">输出：成功时被重置为空结果，失败时为"文案 + 成员路径"的新结果。</param>
        /// <returns>校验通过时为 true。</returns>
        /// <remarks>
        /// 无论成功失败都会覆盖 <paramref name="result"/>，可复用同一个对象连续校验多个值；
        /// 不抛异常，适合批量校验场景（聚合全部失败项）。
        /// </remarks>
        bool TryValidate(const String& value, const ValidationContext& context,
                         ValidationResult& result) const
        {
            if (IsValid(value))
            {
                result = ValidationResult();
                return true;
            }
            result = ValidationResult(BuildErrorMessage(context), context.MemberName);
            return false;
        }

        /// <summary>校验整数并写入失败原因（成功时 <paramref name="result"/> 被清空）。</summary>
        /// <param name="value">待校验整数。</param>
        /// <param name="context">校验上下文，用于生成文案与成员路径。</param>
        /// <param name="result">输出：覆盖为本次的结果。</param>
        /// <returns>校验通过时为 true。</returns>
        /// <remarks>与字符串重载语义一致，只是走 <see cref="IsValid(Int64)"/>；避免先把整数手工转成文本。</remarks>
        bool TryValidate(Int64 value, const ValidationContext& context, ValidationResult& result) const
        {
            if (IsValid(value))
            {
                result = ValidationResult();
                return true;
            }
            result = ValidationResult(BuildErrorMessage(context), context.MemberName);
            return false;
        }

        /// <summary>校验浮点数并写入失败原因（成功时 <paramref name="result"/> 被清空）。</summary>
        /// <param name="value">待校验浮点数。</param>
        /// <param name="context">校验上下文，用于生成文案与成员路径。</param>
        /// <param name="result">输出：覆盖为本次的结果。</param>
        /// <returns>校验通过时为 true。</returns>
        bool TryValidate(double value, const ValidationContext& context, ValidationResult& result) const
        {
            if (IsValid(value))
            {
                result = ValidationResult();
                return true;
            }
            result = ValidationResult(BuildErrorMessage(context), context.MemberName);
            return false;
        }

        /// <summary>失败时抛 ValidationException（与 .NET 的 Validate 对应）</summary>
        /// <param name="value">待校验文本。</param>
        /// <param name="context">校验上下文，用于生成异常消息中的字段名。</param>
        /// <remarks>
        /// 与 .NET 的差异：异常只带消息，<c>ValidationException::Results()</c> 为空；
        /// 需要结构化结果请改用 <see cref="TryValidate(const String&amp;, const ValidationContext&amp;, ValidationResult&amp;)"/>
        /// 或 <c>Validator::ValidateValue</c>。
        /// </remarks>
        void Validate(const String& value, const ValidationContext& context) const
        {
            if (!IsValid(value))
            {
                Runtime::ThrowHelper::Throw<ValidationException>(BuildErrorMessage(context));
            }
        }

        /// <summary>特性的类型名（诊断输出用）</summary>
        /// <returns>稳定的 ASCII 类型名；派生类覆盖后返回自身名称，便于日志与错误归因。</returns>
        /// <remarks>不使用 RTTI，因此在无 RTTI 的构建下依然可用。</remarks>
        [[nodiscard]] virtual const char* TypeName() const noexcept
        {
            return "ValidationAttribute";
        }

    protected:
        /// <summary>生成失败文案：优先用调用方设置的 <c>ErrorMessage</c>，否则用特性自带的默认句式。</summary>
        /// <param name="context">校验上下文，取其中的 <c>DisplayName</c> 作为字段名。</param>
        /// <returns>非空的错误消息。</returns>
        /// <remarks>
        /// 基类默认给出 "The field X is invalid."，<c>DisplayName</c> 为空时退化为 "value"；
        /// 派生类可覆盖以输出更具体的提示（本文件中各内置特性均已覆盖）。
        /// </remarks>
        [[nodiscard]] virtual String BuildErrorMessage(const ValidationContext& context) const
        {
            if (!ErrorMessage.IsEmpty())
            {
                return ErrorMessage;
            }
            StringBuilder builder;
            builder.Append("The field ");
            builder.Append(context.DisplayName.IsEmpty() ? String("value") : context.DisplayName);
            builder.Append(" is invalid.");
            return builder.ToStringMove();
        }

        /// <summary>把整数转成十进制文本，供"文本规则复用"路径使用。</summary>
        /// <param name="value">待转换的整数。</param>
        /// <returns>不带千分位、不带正号的十进制表示。</returns>
        [[nodiscard]] static String Format(Int64 value)
        {
            StringBuilder builder;
            builder.Append(value);
            return builder.ToStringMove();
        }

        /// <summary>把浮点数转成文本，供"文本规则复用"路径使用。</summary>
        /// <param name="value">待转换的浮点数。</param>
        /// <returns>默认格式的文本表示（可能含小数点或科学计数法，视实现而定）。</returns>
        /// <remarks>存在精度损失风险，不应作为数值等价判断的依据。</remarks>
        [[nodiscard]] static String Format(double value)
        {
            StringBuilder builder;
            builder.Append(value);
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  RequiredAttribute
    // ========================================================================
    /// <summary>类型 <c>RequiredAttribute</c>：职责与用法见下列公开成员。</summary>
    class RequiredAttribute final : public ValidationAttribute
    {
    public:
        /// <summary>为 true 时允许空字符串（但 null 仍然不允许）</summary>
        /// <remarks>
        /// 注意实现细节：空串在检查该标志**之前**就被判为不合格，因此它实际只放宽
        /// "非空但全为空白"的输入；这与 .NET 中"允许空串"的语义不同。
        /// </remarks>
        bool AllowEmptyStrings;

        /// <summary>构造必填校验，默认不接受空串，也把全空白视为未填写。</summary>
        RequiredAttribute()
            : AllowEmptyStrings(false)
        {}

        /// <summary>校验值是否"已填写"。</summary>
        /// <param name="value">待校验文本；空串一律不合格。</param>
        /// <returns>含至少一个非空白字符时为 true；全空白或空串为 false。</returns>
        /// <remarks>
        /// 空白集合固定为空格、制表符、回车、换行（不含其他 Unicode 空白）；
        /// <c>AllowEmptyStrings</c> 为 true 时只跳过"全空白"判定。
        /// </remarks>
        [[nodiscard]] bool IsValid(const String& value) const override
        {
            if (value.IsEmpty())
            {
                return false;   // 空值 / null 一律不合法
            }
            if (AllowEmptyStrings)
            {
                return true;
            }
            // 全是空白也视为未填写
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                char character = value[i];
                if (character != ' ' && character != '\t' && character != '\r' && character != '\n')
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>返回特性名 <c>"RequiredAttribute"</c>。</summary>
        /// <returns>固定的 ASCII 字面量，不需要释放。</returns>
        [[nodiscard]] const char* TypeName() const noexcept override
        {
            return "RequiredAttribute";
        }

    protected:
        /// <summary>生成必填失败文案。</summary>
        /// <param name="context">校验上下文，取 <c>DisplayName</c> 作为字段名。</param>
        /// <returns><c>ErrorMessage</c> 已设置时原样返回；否则为 "The X field is required."。</returns>
        [[nodiscard]] String BuildErrorMessage(const ValidationContext& context) const override
        {
            if (!ErrorMessage.IsEmpty())
            {
                return ErrorMessage;
            }
            return String("The ") +
                   (context.DisplayName.IsEmpty() ? String("value") : context.DisplayName) +
                   String(" field is required.");
        }
    };

    // ========================================================================
    //  长度
    // ========================================================================
    /// <summary>类型 <c>StringLengthAttribute</c>：职责与用法见下列公开成员。</summary>
    class StringLengthAttribute final : public ValidationAttribute
    {
    private:
        /// <summary>允许的最大长度（含），在字符单元层面计数。</summary>
        SizeType maximumLength;
        /// <summary>允许的最小长度（含）；默认 0 表示不设下限。</summary>
        SizeType minimumLengthValue;

    public:
        /// <summary>构造"最长不超过 N"的长度校验，下限为 0。</summary>
        /// <param name="maximum">最大长度（含）；为 0 时只接受空串。</param>
        /// <remarks>最大值不做上限检查；若 <paramref name="maximum"/> 小于后续设置的最小长度，则任何值都不合格。</remarks>
        explicit StringLengthAttribute(SizeType maximum)
            : maximumLength(maximum)
            , minimumLengthValue(0)
        {}

        /// <summary>构造带上下限的长度校验（对应 .NET 的 StringLength(int, MinimumLength = ...)）。</summary>
        /// <param name="maximum">最大长度（含）。</param>
        /// <param name="minimum">最小长度（含）。</param>
        /// <remarks>不校验 <paramref name="minimum"/> ≤ <paramref name="maximum"/>，顺序颠倒时结果恒为不合格。</remarks>
        StringLengthAttribute(SizeType maximum, SizeType minimum)
            : maximumLength(maximum)
            , minimumLengthValue(minimum)
        {}

        /// <summary>调整最小长度（对应 .NET 的 MinimumLength 可写属性）。</summary>
        /// <param name="value">新的最小长度（含），0 表示不设下限。</param>
        void SetMinimumLength(SizeType value) noexcept { minimumLengthValue = value; }

        /// <summary>读取最大长度。</summary>
        /// <returns>构造时传入的上限（含）。</returns>
        [[nodiscard]] SizeType MaximumLength() const noexcept { return maximumLength; }
        /// <summary>读取最小长度。</summary>
        /// <returns>当前下限（含）；未设置过时为 0。</returns>
        [[nodiscard]] SizeType MinimumLength() const noexcept { return minimumLengthValue; }

        /// <summary>校验长度是否落在 [最小, 最大] 闭区间内。</summary>
        /// <param name="value">待校验文本；按字节/码元计数，非 UTF-8 语义。</param>
        /// <returns>长度在区间内时为 true。</returns>
        /// <remarks>计数口径是 <c>String::Length()</c>（字符单元），多字节字符按实际存储字节计，与"用户可见字符数"可能不同。</remarks>
        [[nodiscard]] bool IsValid(const String& value) const override
        {
            SizeType length = value.Length();
            return length <= maximumLength && length >= minimumLengthValue;
        }

        /// <summary>返回特性名 <c>"StringLengthAttribute"</c>。</summary>
        /// <returns>固定的 ASCII 字面量。</returns>
        [[nodiscard]] const char* TypeName() const noexcept override
        {
            return "StringLengthAttribute";
        }

    protected:
        /// <summary>生成长度不足/超限的失败文案。</summary>
        /// <param name="context">校验上下文，取 <c>DisplayName</c> 作为字段名。</param>
        /// <returns>
        /// <c>ErrorMessage</c> 已设置时原样返回；否则为 "The X must be a string with a maximum length of N."，
        /// 当下限大于 0 时再附加 " and a minimum length of M"。
        /// </returns>
        [[nodiscard]] String BuildErrorMessage(const ValidationContext& context) const override
        {
            if (!ErrorMessage.IsEmpty())
            {
                return ErrorMessage;
            }
            StringBuilder builder;
            builder.Append("The field ");
            builder.Append(context.DisplayName.IsEmpty() ? String("value") : context.DisplayName);
            builder.Append(" must be a string with a maximum length of ");
            builder.Append(static_cast<Int64>(maximumLength));
            if (minimumLengthValue > 0)
            {
                builder.Append(" and a minimum length of ");
                builder.Append(static_cast<Int64>(minimumLengthValue));
            }
            builder.Append('.');
            return builder.ToStringMove();
        }
    };

    /// <summary>类型 <c>MinLengthAttribute</c>：职责与用法见下列公开成员。</summary>
    class MinLengthAttribute final : public ValidationAttribute
    {
    private:
        /// <summary>允许的最小长度（含）。</summary>
        SizeType minimumLength;

    public:
        /// <summary>构造"至少 N 个字符"的下限校验，不设上限。</summary>
        /// <param name="minimum">最小长度（含）；为 0 时任何输入都通过。</param>
        explicit MinLengthAttribute(SizeType minimum)
            : minimumLength(minimum)
        {}

        /// <summary>校验长度是否不小于下限。</summary>
        /// <param name="value">待校验文本；空串只在 <c>minimumLength</c> 为 0 时通过。</param>
        /// <returns>长度 ≥ 下限时为 true。</returns>
        [[nodiscard]] bool IsValid(const String& value) const override
        {
            return value.Length() >= minimumLength;
        }

        /// <summary>返回特性名 <c>"MinLengthAttribute"</c>。</summary>
        /// <returns>固定的 ASCII 字面量。</returns>
        [[nodiscard]] const char* TypeName() const noexcept override
        {
            return "MinLengthAttribute";
        }
    };

    /// <summary>类型 <c>MaxLengthAttribute</c>：职责与用法见下列公开成员。</summary>
    class MaxLengthAttribute final : public ValidationAttribute
    {
    private:
        /// <summary>允许的最大长度（含）。</summary>
        SizeType maximumLength;

    public:
        /// <summary>构造"至多 N 个字符"的上限校验，不设下限。</summary>
        /// <param name="maximum">最大长度（含）；为 0 时只接受空串。</param>
        explicit MaxLengthAttribute(SizeType maximum)
            : maximumLength(maximum)
        {}

        /// <summary>校验长度是否不超过上限。</summary>
        /// <param name="value">待校验文本。</param>
        /// <returns>长度 ≤ 上限时为 true。</returns>
        [[nodiscard]] bool IsValid(const String& value) const override
        {
            return value.Length() <= maximumLength;
        }

        /// <summary>返回特性名 <c>"MaxLengthAttribute"</c>。</summary>
        /// <returns>固定的 ASCII 字面量。</returns>
        [[nodiscard]] const char* TypeName() const noexcept override
        {
            return "MaxLengthAttribute";
        }
    };

    // ========================================================================
    //  RangeAttribute
    // ========================================================================
    /// <summary>类型 <c>RangeAttribute</c>：职责与用法见下列公开成员。</summary>
    class RangeAttribute final : public ValidationAttribute
    {
    private:
        /// <summary>下界（含），统一以 double 保存。</summary>
        double minimum;
        /// <summary>上界（含），统一以 double 保存。</summary>
        double maximum;

    public:
        /// <summary>用浮点上下界构造区间校验（对应 .NET 的 Range(double, double)）。</summary>
        /// <param name="minimumValue">下界（含）。</param>
        /// <param name="maximumValue">上界（含）。</param>
        /// <remarks>不校验下界 ≤ 上界；顺序颠倒时任何值都不合格。边界比较采用双精度，过大整数会有精度损失。</remarks>
        RangeAttribute(double minimumValue, double maximumValue)
            : minimum(minimumValue)
            , maximum(maximumValue)
        {}

        /// <summary>用 32 位整数上下界构造区间校验。</summary>
        /// <param name="minimumValue">下界（含）。</param>
        /// <param name="maximumValue">上界（含）。</param>
        /// <remarks>内部转为 double 保存，32 位范围内可精确表示，无精度问题。</remarks>
        RangeAttribute(Int32 minimumValue, Int32 maximumValue)
            : minimum(static_cast<double>(minimumValue))
            , maximum(static_cast<double>(maximumValue))
        {}

        /// <summary>用 64 位整数上下界构造区间校验。</summary>
        /// <param name="minimumValue">下界（含）。</param>
        /// <param name="maximumValue">上界（含）。</param>
        /// <remarks>
        /// 内部转 double 保存，超过 2^53 的整数无法精确表示，边界附近的极端值可能误判；
        /// 需要精确的 64 位区间请自行实现特性。
        /// </remarks>
        RangeAttribute(Int64 minimumValue, Int64 maximumValue)
            : minimum(static_cast<double>(minimumValue))
            , maximum(static_cast<double>(maximumValue))
        {}

        /// <summary>读取下界。</summary>
        /// <returns>构造时传入的下界（含），已转换为 double。</returns>
        [[nodiscard]] double Minimum() const noexcept { return minimum; }
        /// <summary>读取上界。</summary>
        [[nodiscard]] double Maximum() const noexcept { return maximum; }

        /// <summary>校验整数是否在 [下界, 上界] 内。</summary>
        /// <param name="value">待校验整数，先按 double 转换再比较。</param>
        /// <returns>在闭区间内时为 true。</returns>
        [[nodiscard]] bool IsValid(Int64 value) const override
        {
            return static_cast<double>(value) >= minimum && static_cast<double>(value) <= maximum;
        }

        /// <summary>校验浮点数是否在 [下界, 上界] 内。</summary>
        /// <param name="value">待校验浮点数。</param>
        /// <returns>在闭区间内时为 true。</returns>
        /// <remarks>NaN 与任何边界比较均为 false，因此 NaN 会被判为不合格；±Inf 按数值大小正常比较。</remarks>
        [[nodiscard]] bool IsValid(double value) const override
        {
            return value >= minimum && value <= maximum;
        }

        /// <summary>文本形态：能解析成数字就按数值比较，否则判为不合法</summary>
        /// <param name="value">待校验文本，如来自配置文件或查询串。</param>
        /// <returns>解析成功且落在闭区间内时为 true；空串或含非法字符时为 false。</returns>
        /// <remarks>
        /// 解析器只接受"可选正负号 + 十进制数字 + 至多一个小数点"，不支持空白、
        /// 科学计数法、千分位与十六进制；因此 <c>"1e3"</c>、<c>" 5"</c> 都会被判为不合格。
        /// </remarks>
        [[nodiscard]] bool IsValid(const String& value) const override
        {
            if (value.IsEmpty())
            {
                return false;
            }
            double parsed = 0.0;
            if (!TryParseNumber(value, parsed))
            {
                return false;
            }
            return parsed >= minimum && parsed <= maximum;
        }

        /// <summary>返回特性名 <c>"RangeAttribute"</c>。</summary>
        /// <returns>固定的 ASCII 字面量。</returns>
        [[nodiscard]] const char* TypeName() const noexcept override
        {
            return "RangeAttribute";
        }

    private:
        /// <summary>极简十进制解析：只认符号、数字与单个小数点。</summary>
        /// <param name="text">待解析文本，调用方需保证非空（内部直接读 <c>text[0]</c>）。</param>
        /// <param name="output">输出：解析出的数值；成功时才写入。</param>
        /// <returns>至少读到一位数字且无非法字符时为 true。</returns>
        /// <remarks>
        /// 不接受指数、千分位、Infinity/NaN 字面量与前导/后置空白；小数点可出现在任意位置
        /// （<c>".5"</c>、<c>"5."</c> 均可），且不校验重复符号。
        /// 逐位累乘，长小数存在浮点舍入误差。
        /// </remarks>
        [[nodiscard]] static bool TryParseNumber(const String& text, double& output)
        {
            SizeType index = 0;
            bool negative = false;
            if (text[0] == '-' || text[0] == '+')
            {
                negative = text[0] == '-';
                index = 1;
            }
            bool seenDigit = false;
            bool seenDot = false;
            double value = 0.0;
            double fraction = 1.0;
            for (; index < text.Length(); ++index)
            {
                char character = text[index];
                if (character >= '0' && character <= '9')
                {
                    seenDigit = true;
                    if (seenDot)
                    {
                        fraction /= 10.0;
                        value += static_cast<double>(character - '0') * fraction;
                    }
                    else
                    {
                        value = value * 10.0 + static_cast<double>(character - '0');
                    }
                }
                else if (character == '.' && !seenDot)
                {
                    seenDot = true;
                }
                else
                {
                    return false;
                }
            }
            if (!seenDigit)
            {
                return false;
            }
            output = negative ? -value : value;
            return true;
        }
    };

    // ========================================================================
    //  RegularExpressionAttribute
    // ========================================================================
    /// <summary>类型 <c>RegularExpressionAttribute</c>：职责与用法见下列公开成员。</summary>
    class RegularExpressionAttribute final : public ValidationAttribute
    {
    private:
        /// <summary>原始正则模式串，保留以便 <see cref="Pattern"/> 回读与诊断。</summary>
        String pattern;
        /// <summary>构造时即编译好的正则对象，校验时直接复用，避免每次匹配重新解析。</summary>
        Text::Regex compiled;

    public:
        /// <summary>用正则模式构造校验特性（对应 .NET 的 RegularExpressionAttribute）。</summary>
        /// <param name="expression">正则模式串；在构造时一次性编译，之后不可更改。</param>
        /// <remarks>
        /// 编译发生在构造期，因此把特性对象做成静态或长期复用的成员能显著省掉重复编译；
        /// 模式非法时的行为由 <c>Text::Regex</c> 构造函数决定（通常抛异常）。
        /// </remarks>
        explicit RegularExpressionAttribute(const String& expression)
            : pattern(expression)
            , compiled(expression)
        {}

        /// <summary>取构造时传入的原始模式串。</summary>
        /// <returns>模式串的常量引用，生命周期与本对象相同；便于拼装错误消息或日志。</returns>
        [[nodiscard]] const String& Pattern() const noexcept
        {
            return pattern;
        }

        /// <summary>判断文本是否匹配模式。</summary>
        /// <param name="value">待校验文本。</param>
        /// <returns>匹配时为 true；空串**直接返回 true**（视为"未填写"，交给必填校验处理）。</returns>
        /// <remarks>
        /// 语义与 .NET 一致：空值不参与格式校验，因此本特性无法表达"必须非空且匹配"，
        /// 该组合需与 <see cref="RequiredAttribute"/> 联合使用。
        /// 是否要求整串匹配取决于模式本身（请自行使用 ^ 与 $ 锚定）。
        /// </remarks>
        [[nodiscard]] bool IsValid(const String& value) const override
        {
            if (value.IsEmpty())
            {
                return true;   // 空值交给 RequiredAttribute 处理
            }
            return compiled.IsMatch(value);
        }

        /// <summary>返回特性名 <c>"RegularExpressionAttribute"</c>。</summary>
        /// <returns>固定的 ASCII 字面量。</returns>
        [[nodiscard]] const char* TypeName() const noexcept override
        {
            return "RegularExpressionAttribute";
        }
    };

    // ========================================================================
    //  CompareAttribute
    // ========================================================================
    /// <summary>类型 <c>CompareAttribute</c>：职责与用法见下列公开成员。</summary>
    class CompareAttribute final : public ValidationAttribute
    {
    private:
        /// <summary>被比较字段的显示名（如"确认密码"场景中的"密码"），仅用于提示文案。</summary>
        String otherDisplayName;

    public:
        // 名字与基类的单参数 IsValid 重载相同：显式引入基类版本，避免名字隐藏
        /// <summary>别名 <c>ValidationAttribute::IsValid</c>：等价于声明中的目标类型。</summary>
        using ValidationAttribute::IsValid;

        /// <summary>构造相等性校验，记录被比较字段的名称。</summary>
        /// <param name="otherName">另一个字段的名称，只作展示用途，不参与比较。</param>
        explicit CompareAttribute(const String& otherName)
            : otherDisplayName(otherName)
        {}

        /// <summary>两个值是否一致（由调用方提供另一个值）</summary>
        /// <param name="value">当前字段的值。</param>
        /// <param name="other">与之比较的另一个值，需调用方自行取出后传入。</param>
        /// <returns>两串完全相同（区分大小写、逐字节比较）时为 true。</returns>
        /// <remarks>
        /// 这是**非虚的重载**，基类的单参数 <c>IsValid</c> 仍是默认放行 true，
        /// 因此 <c>TryValidate</c> / <c>Validate</c> 对 CompareAttribute 恒成功；
        /// 必须显式调用这个双参数版本才能得到真实结果。
        /// </remarks>
        [[nodiscard]] bool IsValid(const String& value, const String& other) const
        {
            return value == other;
        }

        /// <summary>取被比较字段的显示名。</summary>
        /// <returns>构造时传入的名称引用；可用于生成"两次输入不一致"的提示。</returns>
        [[nodiscard]] const String& OtherDisplayName() const noexcept
        {
            return otherDisplayName;
        }

        /// <summary>返回特性名 <c>"CompareAttribute"</c>。</summary>
        /// <returns>固定的 ASCII 字面量。</returns>
        [[nodiscard]] const char* TypeName() const noexcept override
        {
            return "CompareAttribute";
        }
    };

    // ========================================================================
    //  Validator
    // ========================================================================
    /// <summary>类型 <c>Validator</c>：职责与用法见下列公开成员。</summary>
    class Validator
    {
    public:
        /// <summary>依次运行所有特性；任一失败就把结果追加到 results</summary>
        /// <param name="value">待校验文本，会被原样传给每个特性。</param>
        /// <param name="attributes">特性指针列表；其中的 nullptr 元素被跳过，空列表视为全部通过。</param>
        /// <param name="context">校验上下文，所有特性共用同一份显示名与成员路径。</param>
        /// <param name="results">输出：追加（不覆盖）所有失败结果；调用方通常传入空列表以收集全部问题。</param>
        /// <returns>全部特性都通过（或列表为空）时为 true；只要有一条失败即为 false。</returns>
        /// <remarks>
        /// 采用"跑完全部特性"的策略而非短路，便于一次给出所有错误；
        /// 复杂度为 O(特性数 × 单次校验开销)，不发生活跃的堆分配（结果除外）。
        /// 本类方法均为静态且无共享状态，天然可重入，但传入的 <paramref name="results"/> 不可与其他线程共享。
        /// </remarks>
        [[nodiscard]] static bool TryValidateValue(
            const String& value,
            const Collections::List<ValidationAttribute*>& attributes,
            const ValidationContext& context,
            Collections::List<ValidationResult>& results)
        {
            bool valid = true;
            for (SizeType i = 0; i < attributes.Count(); ++i)
            {
                ValidationAttribute* attribute = attributes[i];
                if (attribute == nullptr)
                {
                    continue;
                }
                ValidationResult result;
                if (!attribute->TryValidate(value, context, result))
                {
                    results.PushBack(result);
                    valid = false;
                }
            }
            return valid;
        }

        /// <summary>依次用所有特性校验整数，并把失败结果追加到 results。</summary>
        /// <param name="value">待校验整数。</param>
        /// <param name="attributes">特性指针列表；nullptr 元素被跳过。</param>
        /// <param name="context">校验上下文。</param>
        /// <param name="results">输出：追加所有失败结果，不清空原内容。</param>
        /// <returns>全部通过时为 true。</returns>
        /// <remarks>与字符串重载同策略（不短路、跳过空指针）；适合校验 ID、数量这类数值字段。</remarks>
        [[nodiscard]] static bool TryValidateValue(
            Int64 value,
            const Collections::List<ValidationAttribute*>& attributes,
            const ValidationContext& context,
            Collections::List<ValidationResult>& results)
        {
            bool valid = true;
            for (SizeType i = 0; i < attributes.Count(); ++i)
            {
                ValidationAttribute* attribute = attributes[i];
                if (attribute == nullptr)
                {
                    continue;
                }
                ValidationResult result;
                if (!attribute->TryValidate(value, context, result))
                {
                    results.PushBack(result);
                    valid = false;
                }
            }
            return valid;
        }

        /// <summary>失败时抛 ValidationException</summary>
        /// <param name="value">待校验文本。</param>
        /// <param name="attributes">特性指针列表；nullptr 元素被跳过。</param>
        /// <param name="context">校验上下文。</param>
        /// <remarks>
        /// 异常消息取第一条失败文案，全部失败结果通过 <c>ValidationException::Results()</c> 一并带出；
        /// 若列表为空却判定失败（如特性返回 false 但未生成结果），消息退化为 "Validation failed"。
        /// 另有整数版本可按需补充；当前只提供文本入口。
        /// </remarks>
        static void ValidateValue(const String& value,
                                  const Collections::List<ValidationAttribute*>& attributes,
                                  const ValidationContext& context)
        {
            Collections::List<ValidationResult> results;
            if (!TryValidateValue(value, attributes, context, results))
            {
                Runtime::ThrowHelper::Throw<ValidationException>(
                    results.IsEmpty() ? String("Validation failed") : results[0].ErrorMessage,
                    std::move(results));
            }
        }
    };
}  // namespace ASL::ComponentModel::DataAnnotations
