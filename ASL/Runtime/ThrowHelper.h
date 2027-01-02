#pragma once

// ============================================================================
//  ASL/Runtime/ThrowHelper.h
//  不内联抛出助手（ThrowHelper）——零依赖核心
//
//  为什么必须 noinline
//  --------------------------------------------------------------------------
//  * 在容器越界检查、可空解引用、格式校验这些位置直接写 throw，编译器会把
//    异常对象的构造、栈展开表（.pdata / LSDA）、以及可能的字符串拼接全部
//    内联进每个调用点。一个被 200 处调用的 operator[] 会让这些代码重复 200
//    份，代码尺寸和 icache 命中率都会被拖垮。
//  * 把 throw 收敛到一个 ASL_NOINLINE 的冷函数里，热路径只剩一次比较 +
//    一次 call；冷函数被集中到 .text 的尾部，不占用热路径的缓存行。
//  * 这也是 .NET JIT 里 ThrowHelper.ThrowXxx 的同一个思路：抛出点与检查点
//    分离，JIT 才能把正常路径排成顺序执行。
//
//  为什么本头文件零依赖
//  --------------------------------------------------------------------------
//  Runtime/Exceptions.h 会反向包含 String.h，而 String.h 又需要容器类型，
//  容器层直接包含会形成头文件环。因此本头文件只提供泛型 Throw<T>：
//  它对异常类型零依赖（模板在调用点实例化，调用点本来就可见异常类型），
//  Collections / IO / Net 等任何层都可以安全包含。
//  抛 ASL 异常体系的专用方法（ThrowArgumentNull 等）在 Exceptions.h 中
//  以命名空间级 noinline 自由函数提供。
// ============================================================================

#include "../Core/Types.h"

#include <utility>

namespace ASL::Runtime
{
    /// <summary>类型 <c>ThrowHelper</c>：把抛出点收敛到不内联冷函数的助手。</summary>
    /// <remarks>泛型 <c>Throw</c> 对异常类型零依赖；专用 ASL 异常抛出函数见
    /// <c>ASL/Runtime/Exceptions.h</c>。</remarks>
    class ThrowHelper
    {
    public:
        /// <summary>通用的不内联抛出：ThrowHelper::Throw&lt;ArgumentException&gt;(String("..."));</summary>
        /// <typeparam name="TException">要抛出的异常类型（在调用点实例化）。</typeparam>
        /// <typeparam name="TArguments">异常构造参数类型包。</typeparam>
        /// <param name="arguments">转发给异常构造函数的参数。</param>
        template <typename TException, typename... TArguments>
        [[noreturn]] ASL_NOINLINE static void Throw(TArguments&&... arguments)
        {
            throw TException(std::forward<TArguments>(arguments)...);
        }
    };
}  // namespace ASL::Runtime
