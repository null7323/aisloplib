#pragma once

// ============================================================================
//  Extension/Validation.h
//  Validator —— 流式规则校验（Fluent Validation 风格的轻量子集）
//
//  语义
//  --------------------------------------------------------------------------
//    * 每个 Validator 绑定一个字段名与一个 String 值，链式追加规则；
//    * 规则无论前面是否失败都会全部执行，一次拿到完整错误清单
//      （而不是「第一条就返回」），适合表单 / 配置校验；
//    * Include(other) 可把另一个字段的错误合并进同一份结果；
//    * ThrowIfInvalid 抛 ArgumentException；不抛异常时用 IsValid/Errors。
//
//  约定
//  --------------------------------------------------------------------------
//    * Required 失败后其余规则仍会执行（空串自然也满足 MaxLength 等）；
//    * EmailLike 是「含 @ 且两侧非空、无空白」的宽松检查，不是 RFC 5322
//      完整校验；需要严格邮件校验请用本体的正则模块；
//    * 所有规则不修改被校验值。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Delegate.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Runtime/Exceptions.h"
#include "../../ASL/String.h"

#include <cctype>
#include <functional>
#include <string>

namespace ASL::Utility
{
    /// <summary>单条校验错误。</summary>
    struct ValidationError
    {
        /// <summary>字段名。</summary>
        String Field;
        /// <summary>错误描述。</summary>
        String Message;
    };

    /// <summary>字符串字段校验器。</summary>
    class Validator final
    {
    private:
        /// <summary>字段名。</summary>
        String field_;
        /// <summary>被校验值。</summary>
        String value_;
        /// <summary>累积错误。</summary>
        Collections::List<ValidationError> errors_;

        /// <summary>条件不满足时追加一条错误。</summary>
        /// <param name="condition">是否通过。</param>
        /// <param name="message">错误描述。</param>
        void FailIf(bool condition, const String& message)
        {
            if (!condition) { return; }
            ValidationError error;
            error.Field = field_;
            error.Message = message;
            errors_.Add(error);
        }

        /// <summary>值是否全为数字。</summary>
        /// <returns>全数字且非空时 true。</returns>
        [[nodiscard]] bool IsNumeric() const noexcept
        {
            if (value_.IsEmpty()) { return false; }
            for (SizeType i = 0; i < value_.Length(); ++i)
            {
                if (std::isdigit(static_cast<unsigned char>(value_.Data()[i])) == 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>值是否全为字母或数字。</summary>
        /// <returns>全为字母数字且非空时 true。</returns>
        [[nodiscard]] bool IsAlphanumeric() const noexcept
        {
            if (value_.IsEmpty()) { return false; }
            for (SizeType i = 0; i < value_.Length(); ++i)
            {
                if (std::isalnum(static_cast<unsigned char>(value_.Data()[i])) == 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>宽松的邮件格式检查。</summary>
        /// <returns>通过时 true。</returns>
        [[nodiscard]] bool IsEmailLike() const noexcept
        {
            SizeType at = value_.Length();
            SizeType atCount = 0;
            for (SizeType i = 0; i < value_.Length(); ++i)
            {
                const char character = value_.Data()[i];
                if (character == '@')
                {
                    ++atCount;
                    if (atCount == 1) { at = i; }
                }
                if (std::isspace(static_cast<unsigned char>(character)) != 0)
                {
                    return false;
                }
            }
            return atCount == 1 && at > 0 && at + 1 < value_.Length();
        }

    public:
        /// <summary>由字段名与值构造。</summary>
        /// <param name="field">字段名。</param>
        /// <param name="value">被校验值。</param>
        Validator(const String& field, const String& value)
            : field_(field), value_(value)
        {}

        /// <summary>字段名。</summary>
        /// <returns>字段名。</returns>
        [[nodiscard]] const String& Field() const noexcept { return field_; }

        /// <summary>被校验值。</summary>
        /// <returns>值。</returns>
        [[nodiscard]] const String& Value() const noexcept { return value_; }

        /// <summary>值必须非空。</summary>
        /// <param name="message">自定义错误消息。</param>
        /// <returns>自身引用。</returns>
        Validator& Required(const String& message = String("is required"))
        {
            FailIf(value_.IsEmpty(), message);
            return *this;
        }

        /// <summary>最小长度。</summary>
        /// <param name="length">最小长度。</param>
        /// <returns>自身引用。</returns>
        Validator& MinLength(SizeType length)
        {
            FailIf(value_.Length() < length, String("is too short"));
            return *this;
        }

        /// <summary>最大长度。</summary>
        /// <param name="length">最大长度。</param>
        /// <returns>自身引用。</returns>
        Validator& MaxLength(SizeType length)
        {
            FailIf(value_.Length() > length, String("is too long"));
            return *this;
        }

        /// <summary>长度区间（含端点）。</summary>
        /// <param name="minimum">最小长度。</param>
        /// <param name="maximum">最大长度。</param>
        /// <returns>自身引用。</returns>
        Validator& LengthBetween(SizeType minimum, SizeType maximum)
        {
            return MinLength(minimum).MaxLength(maximum);
        }

        /// <summary>必须全为数字。</summary>
        /// <returns>自身引用。</returns>
        Validator& Numeric()
        {
            FailIf(!IsNumeric(), String("must be numeric"));
            return *this;
        }

        /// <summary>必须全为字母或数字。</summary>
        /// <returns>自身引用。</returns>
        Validator& Alphanumeric()
        {
            FailIf(!IsAlphanumeric(), String("must be alphanumeric"));
            return *this;
        }

        /// <summary>宽松的邮件格式。</summary>
        /// <returns>自身引用。</returns>
        Validator& EmailLike()
        {
            FailIf(!IsEmailLike(), String("must be an email address"));
            return *this;
        }

        /// <summary>必须以指定前缀开头。</summary>
        /// <param name="prefix">前缀。</param>
        /// <returns>自身引用。</returns>
        Validator& StartsWith(const String& prefix)
        {
            bool matches = prefix.Length() <= value_.Length();
            for (SizeType i = 0; matches && i < prefix.Length(); ++i)
            {
                matches = value_.Data()[i] == prefix.Data()[i];
            }
            FailIf(!matches, String("has wrong prefix"));
            return *this;
        }

        /// <summary>必须以指定后缀结尾。</summary>
        /// <param name="suffix">后缀。</param>
        /// <returns>自身引用。</returns>
        Validator& EndsWith(const String& suffix)
        {
            bool matches = suffix.Length() <= value_.Length();
            const SizeType offset = value_.Length() - suffix.Length();
            for (SizeType i = 0; matches && i < suffix.Length(); ++i)
            {
                matches = value_.Data()[offset + i] == suffix.Data()[i];
            }
            FailIf(!matches, String("has wrong suffix"));
            return *this;
        }

        /// <summary>值必须在候选集合中。</summary>
        /// <param name="allowed">候选集合。</param>
        /// <returns>自身引用。</returns>
        Validator& OneOf(const Collections::List<String>& allowed)
        {
            bool found = false;
            for (SizeType i = 0; i < allowed.Count(); ++i)
            {
                if (allowed[i] == value_) { found = true; break; }
            }
            FailIf(!found, String("is not an allowed value"));
            return *this;
        }

        /// <summary>自定义谓词规则。</summary>
        /// <param name="predicate">通过时返回 true 的谓词。</param>
        /// <param name="message">错误描述。</param>
        /// <returns>自身引用。</returns>
        Validator& Must(const Delegate<bool(const String&)>& predicate,
                        const String& message)
        {
            if (predicate)
            {
                FailIf(!predicate(value_), message);
            }
            return *this;
        }

        /// <summary>合并另一个校验器的错误（跨字段汇总）。</summary>
        /// <param name="other">另一个校验器。</param>
        /// <returns>自身引用。</returns>
        Validator& Include(const Validator& other)
        {
            for (SizeType i = 0; i < other.errors_.Count(); ++i)
            {
                errors_.Add(other.errors_[i]);
            }
            return *this;
        }

        /// <summary>是否全部规则通过。</summary>
        /// <returns>无错误时 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return errors_.IsEmpty(); }

        /// <summary>错误条数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType ErrorCount() const noexcept { return errors_.Count(); }

        /// <summary>全部错误。</summary>
        /// <returns>错误列表。</returns>
        [[nodiscard]] const Collections::List<ValidationError>& Errors() const noexcept
        {
            return errors_;
        }

        /// <summary>第一条错误消息；无错误时返回空串。</summary>
        /// <returns>错误消息。</returns>
        [[nodiscard]] String FirstError() const
        {
            return errors_.IsEmpty() ? String() : errors_[0].Message;
        }

        /// <summary>存在错误时抛 ArgumentException。</summary>
        void ThrowIfInvalid() const
        {
            if (!errors_.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgument("validation failed", "value");
            }
        }
    };
}
