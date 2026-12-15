#pragma once

// ============================================================================
//  ASL/Runtime/Object.h
//  所有"类"的可选基类（对应 System.Object）
//
//  C++ 不需要统一基类也能工作，所以这里不强制任何类型继承它。它存在的意义：
//    * 需要"任意对象"容器时（例如事件参数、插件对象表），可以用 Object*
//      承载，并通过 ToString / GetTypeName 取值；
//    * 需要与 .NET 语义对齐时，Equals / GetHashCode 的约定在这里写明。
//
//  约定（与 .NET 相同）：
//    1. Equals 自反、对称、传递；与 nullptr 比较恒为 false；
//    2. 相等的两个对象必须返回相同的哈希值；
//    3. ToString 只用于调试输出，不参与业务判断。
// ============================================================================

#include "../Core/Hash.h"
#include "../Core/Types.h"
#include "../String.h"

#include <typeinfo>

// RTTI 探测：clang 在 -fno-rtti 下仍会定义 __cpp_rtti，因此不能用它判断，
// 必须用 __has_feature(cxx_rtti)；MSVC 关闭 RTTI 后不再定义 _CPPRTTI。
#if defined(__clang__)
    #if __has_feature(cxx_rtti)
        #define ASL_HAS_RTTI 1
    #else
        #define ASL_HAS_RTTI 0
    #endif
#elif defined(_CPPRTTI)
    #define ASL_HAS_RTTI 1
#else
    #define ASL_HAS_RTTI 0
#endif

namespace ASL::Runtime
{
    /// <summary>类型 <c>Object</c>：职责与用法见下列公开成员。</summary>
    class Object
    {
    public:
        /// <summary>提供 <c>Object</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Object() = default;
        /// <summary>构造 <c>Object</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Object&amp;</c>。</param>
        Object(const Object&) = default;
        /// <summary>构造 <c>Object</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Object&amp;&amp;</c>。</param>
        Object(Object&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Object& operator=(const Object&) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Object& operator=(Object&&) noexcept = default;

        /// <summary>虚析构：通过 Object* 删除派生对象时行为正确</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~Object() = default;

        /// <summary>调试用文本；默认返回类型名</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String ToString() const
        {
            return String(GetTypeName());
        }

        /// <summary>运行时类型名（依赖 RTTI；关闭 RTTI 的构建请自行覆盖）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual const char* GetTypeName() const noexcept
        {
#if ASL_HAS_RTTI
            return typeid(*this).name();
#else
            // 关闭 RTTI 的构建里，派生类应自行覆盖本函数返回有意义的名字
            return "ASL::Runtime::Object";
#endif
        }

        /// <summary>默认按地址比较（与 .NET 的引用相等一致）</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual bool Equals(const Object& other) const noexcept
        {
            return this == &other;
        }

        /// <summary>默认哈希取地址</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual SizeType GetHashCode() const noexcept
        {
            return reinterpret_cast<SizeType>(this);
        }
    };
}  // namespace ASL::Runtime
