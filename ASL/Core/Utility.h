#pragma once

// ============================================================================
//  ASL/Core/Utility.h
//  通用小工具：键值对、可选值、交换等
// ============================================================================

#include "Types.h"
#include "Traits.h"

#include <utility>

namespace ASL
{
    // ========================================================================
    //  Pair —— 键值对
    // ========================================================================
    template <typename FirstType, typename SecondType>
    /// <summary>类型 <c>Pair</c>：职责与用法见下列公开成员。</summary>
    struct Pair
    {
        /// <summary>别名 <c>FirstArgumentType</c>：等价于声明中的目标类型。</summary>
        using FirstArgumentType  = FirstType;
        /// <summary>别名 <c>SecondArgumentType</c>：等价于声明中的目标类型。</summary>
        using SecondArgumentType = SecondType;

        /// <summary>保存 <c>First</c> 的状态；类型与取值范围见声明。</summary>
        FirstType First;
        /// <summary>保存 <c>Second</c> 的状态；类型与取值范围见声明。</summary>
        SecondType Second;

        /// <summary>提供 <c>Pair</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair() noexcept(std::is_nothrow_default_constructible_v<FirstType> &&
                        std::is_nothrow_default_constructible_v<SecondType>)
            : First()
            , Second()
        {}

        /// <summary>提供 <c>Pair</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="second">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair(const FirstType& first, const SecondType& second)
            : First(first)
            , Second(second)
        {}

        template <typename U1, typename U2>
        /// <summary>提供 <c>Pair</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="second">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair(U1&& first, U2&& second)
            : First(std::forward<U1>(first))
            , Second(std::forward<U2>(second))
        {}

        /// <summary>构造 <c>Pair</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Pair&amp;</c>。</param>
        Pair(const Pair&) = default;
        /// <summary>构造 <c>Pair</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Pair&amp;&amp;</c>。</param>
        Pair(Pair&&) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Pair& operator=(const Pair&) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Pair& operator=(Pair&&) = default;

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(Pair& other) noexcept
        {
            using std::swap;
            swap(First, other.First);
            swap(Second, other.Second);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Pair& other) const
        {
            return First == other.First && Second == other.Second;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Pair& other) const
        {
            return !(*this == other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const Pair& other) const
        {
            if (First < other.First)
            {
                return true;
            }
            if (other.First < First)
            {
                return false;
            }
            return Second < other.Second;
        }
    };

    template <typename FirstType, typename SecondType>
    /// <summary>构造并返回 <c>MakePair</c> 描述的新实例或结果。</summary>
    /// <param name="first">其类型与用途由方法签名决定。</param>
    /// <param name="second">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Pair<FirstType, SecondType> MakePair(FirstType&& first, SecondType&& second)
    {
        return Pair<FirstType, SecondType>(std::forward<FirstType>(first), std::forward<SecondType>(second));
    }

    /// <summary>.NET 风格别名</summary>
    template <typename Key, typename Value>
    using KeyValuePair = Pair<Key, Value>;

    // ========================================================================
    //  Optional —— 可能为空的值容器（栈上存储，无堆分配）
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>Optional</c>：职责与用法见下列公开成员。</summary>
    class Optional
    {
    private:
        /// <summary>提供 <c>alignas</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="T">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        alignas(T) unsigned char storage[sizeof(T)];
        /// <summary>保存 <c>hasValue</c> 的状态；类型与取值范围见声明。</summary>
        bool hasValue;

        /// <summary>提供 <c>Pointer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Pointer() noexcept
        {
            return reinterpret_cast<T*>(storage);
        }

        /// <summary>提供 <c>Pointer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* Pointer() const noexcept
        {
            return reinterpret_cast<const T*>(storage);
        }

    public:
        /// <summary>提供 <c>Optional</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Optional() noexcept
            : hasValue(false)
        {}

        /// <summary>提供 <c>Optional</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Optional(const T& value)
            : hasValue(true)
        {
            ::new (static_cast<void*>(storage)) T(value);
        }

        /// <summary>提供 <c>Optional</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Optional(T&& value)
            : hasValue(true)
        {
            ::new (static_cast<void*>(storage)) T(std::move(value));
        }

        /// <summary>提供 <c>Optional</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Optional(const Optional& other)
            : hasValue(other.hasValue)
        {
            if (hasValue)
            {
                ::new (static_cast<void*>(storage)) T(*other.Pointer());
            }
        }

        /// <summary>提供 <c>Optional</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Optional(Optional&& other) noexcept(std::is_nothrow_move_constructible_v<T>)
            : hasValue(other.hasValue)
        {
            if (hasValue)
            {
                ::new (static_cast<void*>(storage)) T(std::move(*other.Pointer()));
            }
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Optional& operator=(const Optional& other)
        {
            if (this != &other)
            {
                Reset();
                if (other.hasValue)
                {
                    ::new (static_cast<void*>(storage)) T(*other.Pointer());
                    hasValue = true;
                }
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Optional& operator=(Optional&& other) noexcept(std::is_nothrow_move_constructible_v<T>)
        {
            if (this != &other)
            {
                Reset();
                if (other.hasValue)
                {
                    ::new (static_cast<void*>(storage)) T(std::move(*other.Pointer()));
                    hasValue = true;
                }
            }
            return *this;
        }

        /// <summary>提供 <c>~Optional</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Optional()
        {
            Reset();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            if (hasValue)
            {
                Pointer()->~T();
                hasValue = false;
            }
        }

        /// <summary>判断当前对象是否具有 <c>HasValue</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasValue() const noexcept
        {
            return hasValue;
        }

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] explicit operator bool() const noexcept
        {
            return hasValue;
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T& Value()
        {
            return *Pointer();
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        const T& Value() const
        {
            return *Pointer();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        T& operator*() noexcept
        {
            return *Pointer();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        const T& operator*() const noexcept
        {
            return *Pointer();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        T* operator->() noexcept
        {
            return Pointer();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        const T* operator->() const noexcept
        {
            return Pointer();
        }

        /// <summary>无值时返回 fallback</summary>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T ValueOr(const T& fallback) const
        {
            return hasValue ? *Pointer() : fallback;
        }
    };

    // ========================================================================
    //  交换与地址
    // ========================================================================

    template <typename T>
    /// <summary>通用交换：内置数组特化为逐元素交换</summary>
    /// <param name="lhs">其类型与用途由方法签名决定。</param>
    /// <param name="rhs">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void Swap(T& lhs, T& rhs) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                              std::is_nothrow_move_assignable_v<T>)
    {
        T temp = std::move(lhs);
        lhs = std::move(rhs);
        rhs = std::move(temp);
    }

    template <typename T, SizeType N>
    /// <summary>函数 <c>Swap</c>：按参数完成对应操作。</summary>
    /// <param name="arg1">输入参数 <c>T (&amp;lhs)[N]</c>。</param>
    /// <param name="arg2">输入参数 <c>T (&amp;rhs)[N]</c>。</param>
    /// <returns>操作结果。</returns>
    inline void Swap(T (&lhs)[N], T (&rhs)[N]) noexcept(std::is_nothrow_swappable_v<T>)
    {
        for (SizeType i = 0; i < N; ++i)
        {
            Swap(lhs[i], rhs[i]);
        }
    }

    template <typename T>
    /// <summary>取对象真实地址（绕过 operator&amp; 重载）</summary>
    /// <param name="reference">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline T* AddressOf(T& reference) noexcept
    {
        return std::addressof(reference);
    }

    template <typename T, typename U = T>
    /// <summary>用 newValue 替换 target，返回旧值</summary>
    /// <param name="target">其类型与用途由方法签名决定。</param>
    /// <param name="newValue">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline T Exchange(T& target, U&& newValue)
    {
        T old = std::move(target);
        target = std::forward<U>(newValue);
        return old;
    }

}  // namespace ASL
