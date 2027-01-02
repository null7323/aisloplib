#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Runtime/Nullable.h
//  Nullable<T>（对应 System.Nullable<T>）
//
//  C++ 里 Optional<T> 已经承担了"可能没有值"的语义，因此这里不重新实现，
//  而是给出与 .NET 同名的别名，让从 C# 迁移过来的代码保持可读：
//
//      Nullable<int> count;          // 没有值
//      if (count.HasValue()) { ... }
//      int shown = count.ValueOr(0);
//
//  同时提供 NullableReference：与 Nullable<T> 不同，它允许 T 本身是引用类型
//  （String 等），语义仍是"值可能缺省"，用于配置文件的可选字段。
// ============================================================================

#include "../Core/Utility.h"
#include "../String.h"

namespace ASL::Runtime
{
    /// <summary>.NET 风格别名：与 Optional 完全等价</summary>
    template <typename T>
    using Nullable = Optional<T>;

    /// <summary>空引用语义的封装：比 Optional&lt;String&gt; 多一层"空串也算缺省"的判断</summary>
    class NullableString
    {
    private:
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        String value;
        /// <summary>保存 <c>present</c> 的状态；类型与取值范围见声明。</summary>
        bool present;

    public:
        /// <summary>提供 <c>NullableString</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NullableString() noexcept
            : present(false)
        {}

        /// <summary>提供 <c>NullableString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NullableString(const String& text)
            : value(text)
            , present(true)
        {}

        /// <summary>提供 <c>NullableString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit NullableString(const char* text)
            : value(text != nullptr ? String(text) : String())
            , present(text != nullptr)
        {}

        /// <summary>判断当前对象是否具有 <c>HasValue</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasValue() const noexcept
        {
            return present;
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const
        {
            if (!present)
            {
                Runtime::ThrowHelper::Throw<InvalidOperationException>(String("Nullable has no value"));
            }
            return value;
        }

        /// <summary>提供 <c>ValueOr</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ValueOr(const String& fallback) const
        {
            return present ? value : fallback;
        }

        /// <summary>有值且非空串</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool HasContent() const noexcept
        {
            return present && !value.IsEmpty();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            present = false;
            value = String();
        }

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] explicit operator bool() const noexcept
        {
            return present;
        }
    };
}  // namespace ASL::Runtime
