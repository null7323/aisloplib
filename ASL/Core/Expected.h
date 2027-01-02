#pragma once

// ============================================================================
//  ASL/Core/Expected.h
//  Expected&lt;T, E&gt; —— 值或错误的二选一返回类型
//
//    Boost.Outcome / C++23 std::expected 风格的轻量实现（只依赖 C++20）。
//
//  用法
//  --------------------------------------------------------------------------
//      Expected<int, String> Parse(StringView text)
//      {
//          if (text.IsEmpty()) { return Unexpected(String("empty")); }
//          return Expected<int, String>(42);
//      }
//
//      auto result = Parse("abc")
//          .Transform([](int v) { return v * 2; })
//          .AndThen([](int v) { return Expected<int, String>(v + 1); })
//          .OrElse([](const String&) { return Expected<int, String>(0); });
//      int value = result.Value();
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 值语义、可拷贝可移动；错误值用 Unexpected&lt;E&gt; 显式包装；
//  * Transform / AndThen / OrElse / TransformError 组成一元式链式调用，
//    与 std::expected 的 monadic 接口一致，可避免层层 if 判断；
//  * 所有查询都有 [[nodiscard]]；Value()/Error() 在状态不匹配时抛
//    InvalidOperationException，其余操作不抛异常；
//  * Expected&lt;void, E&gt; 特化用于"只关心成功/失败"的函数。
// ============================================================================

#include "Types.h"
#include "../Runtime/Exceptions.h"

#include <functional>
#include <type_traits>
#include <utility>
#include <variant>

namespace ASL
{
    // ========================================================================
    //  Unexpected —— 错误值的显式包装（对应 std::unexpected）
    // ========================================================================
    template <typename E>
    /// <summary>类型 <c>Unexpected</c>：职责与用法见下列公开成员。</summary>
    class Unexpected
    {
    private:
        /// <summary>保存 <c>errorValue</c> 的状态；类型与取值范围见声明。</summary>
        E errorValue;

    public:
        /// <summary>提供 <c>Unexpected</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Unexpected(const E& error)
            : errorValue(error)
        {}

        /// <summary>提供 <c>Unexpected</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Unexpected(E&& error) noexcept(std::is_nothrow_move_constructible_v<E>)
            : errorValue(std::move(error))
        {}

        /// <summary>错误值（常量访问）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const E& Value() const noexcept { return errorValue; }

        /// <summary>错误值（可变访问）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] E& Value() noexcept { return errorValue; }
    };

    template <typename E>
    /// <summary>构造 Unexpected（便于推导错误类型）</summary>
    /// <param name="error">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] Unexpected<std::decay_t<E>> MakeUnexpected(E&& error)
        noexcept(std::is_nothrow_constructible_v<std::decay_t<E>, E&&>)
    {
        return Unexpected<std::decay_t<E>>(std::forward<E>(error));
    }

    namespace Implementation
    {
        /// <summary>成功值包装（让 T 与 E 同型时 variant 仍能区分）</summary>
        template <typename T>
        struct ExpectedValueBox
        {
            /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
            T value;
        };

        /// <summary>错误值包装（让 T 与 E 同型时 variant 仍能区分）</summary>
        template <typename E>
        struct ExpectedErrorBox
        {
            /// <summary>保存 <c>error</c> 的状态；类型与取值范围见声明。</summary>
            E error;
        };
    }  // namespace Implementation

    // ========================================================================
    //  Expected<T, E>
    // ========================================================================
    template <typename T, typename E>
    /// <summary>类型 <c>Expected</c>：职责与用法见下列公开成员。</summary>
    class Expected
    {
    private:
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        std::variant<Implementation::ExpectedValueBox<T>, Implementation::ExpectedErrorBox<E>> state;

        /// <summary>提供 <c>ThrowBadAccess</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[noreturn]] static void ThrowBadAccess()
        {
            Runtime::ThrowHelpers::ThrowInvalidOperation("Expected does not hold the requested state.");
        }

    public:
        /// <summary>成功值类型</summary>
        using ValueType = T;
        /// <summary>错误值类型</summary>
        using ErrorType = E;

        /// <summary>提供 <c>Expected</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Expected(const T& value)
            : state(std::in_place_index<0>, Implementation::ExpectedValueBox<T>{value})
        {}

        /// <summary>提供 <c>Expected</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Expected(T&& value) noexcept(std::is_nothrow_move_constructible_v<T>)
            : state(std::in_place_index<0>, Implementation::ExpectedValueBox<T>{std::move(value)})
        {}

        /// <summary>提供 <c>Expected</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Expected(const Unexpected<E>& error)
            : state(std::in_place_index<1>, Implementation::ExpectedErrorBox<E>{error.Value()})
        {}

        /// <summary>提供 <c>Expected</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Expected(Unexpected<E>&& error) noexcept(std::is_nothrow_move_constructible_v<E>)
            : state(std::in_place_index<1>, Implementation::ExpectedErrorBox<E>{std::move(error.Value())})
        {}

        /// <summary>构造成功值（对应 std::expected 的 in-place 构造）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Expected Success(const T& value) { return Expected(value); }

        /// <summary>构造失败值</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Expected Failure(const E& error) { return Expected(Unexpected<E>(error)); }

        /// <summary>是否持有成功值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool HasValue() const noexcept { return state.index() == 0; }

        /// <summary>是否持有成功值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] explicit operator bool() const noexcept { return HasValue(); }

        /// <summary>成功值（状态不匹配时抛 InvalidOperationException）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T& Value() const
        {
            if (!HasValue()) { ThrowBadAccess(); }
            return std::get<0>(state).value;
        }

        /// <summary>成功值（可变访问）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& Value()
        {
            if (!HasValue()) { ThrowBadAccess(); }
            return std::get<0>(state).value;
        }

        /// <summary>错误值（状态不匹配时抛 InvalidOperationException）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const E& Error() const
        {
            if (HasValue()) { ThrowBadAccess(); }
            return std::get<1>(state).error;
        }

        /// <summary>错误值（可变访问）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] E& Error()
        {
            if (HasValue()) { ThrowBadAccess(); }
            return std::get<1>(state).error;
        }

        /// <summary>提供 <c>operator*</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T& operator*() const { return Value(); }

        /// <summary>提供 <c>operator-&gt;</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* operator->() const { return &Value(); }

        /// <summary>成功值或兜底值</summary>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T ValueOr(const T& fallback) const
        {
            return HasValue() ? Value() : fallback;
        }

        /// <summary>尝试取成功值</summary>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TryGetValue(T& result) const
        {
            if (!HasValue()) { return false; }
            result = Value();
            return true;
        }

        /// <summary>尝试取错误值</summary>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TryGetError(E& result) const
        {
            if (HasValue()) { return false; }
            result = Error();
            return true;
        }

        template <typename TFunction>
        /// <summary>对成功值做映射（对应 std::expected::transform）</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] auto Transform(TFunction&& function) const
            -> Expected<std::decay_t<std::invoke_result_t<TFunction, const T&>>, E>
        {
            using Result = Expected<std::decay_t<std::invoke_result_t<TFunction, const T&>>, E>;
            if (!HasValue()) { return Result(Unexpected<E>(Error())); }
            return Result(std::invoke(std::forward<TFunction>(function), Value()));
        }

        template <typename TFunction>
        /// <summary>对成功值做一元绑定（对应 std::expected::and_then）</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] auto AndThen(TFunction&& function) const
            -> std::decay_t<std::invoke_result_t<TFunction, const T&>>
        {
            using Result = std::decay_t<std::invoke_result_t<TFunction, const T&>>;
            if (!HasValue()) { return Result(Unexpected<E>(Error())); }
            return std::invoke(std::forward<TFunction>(function), Value());
        }

        template <typename TFunction>
        /// <summary>错误时恢复（对应 std::expected::or_else）</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] auto OrElse(TFunction&& function) const
            -> std::decay_t<std::invoke_result_t<TFunction, const E&>>
        {
            using Result = std::decay_t<std::invoke_result_t<TFunction, const E&>>;
            if (HasValue()) { return Result(Value()); }
            return std::invoke(std::forward<TFunction>(function), Error());
        }

        template <typename TFunction>
        /// <summary>对错误值做映射（对应 std::expected::transform_error）</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] auto TransformError(TFunction&& function) const
            -> Expected<T, std::decay_t<std::invoke_result_t<TFunction, const E&>>>
        {
            using NewError = std::decay_t<std::invoke_result_t<TFunction, const E&>>;
            using Result = Expected<T, NewError>;
            if (HasValue()) { return Result(Value()); }
            return Result(MakeUnexpected(std::invoke(std::forward<TFunction>(function), Error())));
        }

        /// <summary>提供 <c>operator==</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator==(const Expected& other) const
        {
            if (HasValue() != other.HasValue()) { return false; }
            return HasValue() ? Value() == other.Value() : Error() == other.Error();
        }

        /// <summary>提供 <c>operator!=</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator!=(const Expected& other) const { return !(*this == other); }
    };

    // ========================================================================
    //  Expected<void, E> —— 只表达成功/失败
    // ========================================================================
    template <typename E>
    /// <summary>类型 <c>Expected</c>：职责与用法见下列公开成员。</summary>
    class Expected<void, E>
    {
    private:
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        std::variant<std::monostate, Implementation::ExpectedErrorBox<E>> state;

        /// <summary>提供 <c>ThrowBadAccess</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[noreturn]] static void ThrowBadAccess()
        {
            Runtime::ThrowHelpers::ThrowInvalidOperation("Expected does not hold the requested state.");
        }

    public:
        /// <summary>成功值类型</summary>
        using ValueType = void;
        /// <summary>错误值类型</summary>
        using ErrorType = E;

        /// <summary>提供 <c>Expected</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Expected() noexcept
            : state(std::in_place_index<0>, std::monostate{})
        {}

        /// <summary>提供 <c>Expected</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Expected(const Unexpected<E>& error)
            : state(std::in_place_index<1>, Implementation::ExpectedErrorBox<E>{error.Value()})
        {}

        /// <summary>提供 <c>Expected</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Expected(Unexpected<E>&& error) noexcept(std::is_nothrow_move_constructible_v<E>)
            : state(std::in_place_index<1>, Implementation::ExpectedErrorBox<E>{std::move(error.Value())})
        {}

        /// <summary>构造成功状态</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Expected Success() noexcept { return Expected(); }

        /// <summary>构造失败状态</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Expected Failure(const E& error) { return Expected(Unexpected<E>(error)); }

        /// <summary>是否成功</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool HasValue() const noexcept { return state.index() == 0; }

        /// <summary>是否成功</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] explicit operator bool() const noexcept { return HasValue(); }

        /// <summary>断言成功（失败时抛 InvalidOperationException）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Value() const
        {
            if (!HasValue()) { ThrowBadAccess(); }
        }

        /// <summary>错误值（状态不匹配时抛 InvalidOperationException）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const E& Error() const
        {
            if (HasValue()) { ThrowBadAccess(); }
            return std::get<1>(state).error;
        }

        /// <summary>尝试取错误值</summary>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TryGetError(E& result) const
        {
            if (HasValue()) { return false; }
            result = Error();
            return true;
        }

        template <typename TFunction>
        /// <summary>成功时调用无参函数（对应 std::expected::transform）</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] auto Transform(TFunction&& function) const
            -> Expected<std::decay_t<std::invoke_result_t<TFunction>>, E>
        {
            using Result = Expected<std::decay_t<std::invoke_result_t<TFunction>>, E>;
            if (!HasValue()) { return Result(Unexpected<E>(Error())); }
            return Result(std::invoke(std::forward<TFunction>(function)));
        }

        template <typename TFunction>
        /// <summary>错误时恢复</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] auto OrElse(TFunction&& function) const
            -> std::decay_t<std::invoke_result_t<TFunction, const E&>>
        {
            using Result = std::decay_t<std::invoke_result_t<TFunction, const E&>>;
            if (HasValue()) { return Result(); }
            return std::invoke(std::forward<TFunction>(function), Error());
        }

        /// <summary>提供 <c>operator==</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator==(const Expected& other) const
        {
            if (HasValue() != other.HasValue()) { return false; }
            return HasValue() ? true : Error() == other.Error();
        }

        /// <summary>提供 <c>operator!=</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator!=(const Expected& other) const { return !(*this == other); }
    };
}  // namespace ASL
