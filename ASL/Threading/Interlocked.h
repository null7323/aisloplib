#pragma once

// ============================================================================
//  ASL/Threading/Interlocked.h
//  原子操作（对应 System.Threading.Interlocked）
//
//  SpinWait / SpinLock 已移到 SpinLock.h：那里的实现是 .NET 语义的完整版，
//  本头文件只负责转发包含，保证老的 #include 顺序仍然可用。
//
//  为什么用 std::atomic_ref
//  --------------------------------------------------------------------------
//  * .NET 的 Interlocked 直接作用在普通变量上（ref 参数），C++ 的
//    std::atomic 则要求变量本身是原子类型——两者的类型语义不兼容。
//  * C++20 的 std::atomic_ref<T> 正好补上这一层：给一个普通 T& 临时套上
//    原子视图，语义与 Interlocked.Add(ref int, int) 完全对应，且不改变
//    调用方的变量类型。
//  * 代价是要求对象地址按 T 的大小对齐（C++ 的对齐规则本来就保证了这一点，
//    只有 #pragma pack 的紧凑结构体需要小心）。
// ============================================================================

#include "../Core/Types.h"
#include "Thread.h"
#include "SpinLock.h"

#include <atomic>
#include <type_traits>

#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
    #include <intrin.h>
#endif

namespace ASL::Threading
{
    // ========================================================================
    //  Interlocked
    // ========================================================================
    /// <summary>类型 <c>Interlocked</c>：职责与用法见下列公开成员。</summary>
    class Interlocked final
    {
    private:
        template <typename T>
        /// <summary>只允许 4 / 8 字节的平凡类型：与 .NET Interlocked 的可用类型一致</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Validate()
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "Interlocked requires a trivially copyable type");
            static_assert(sizeof(T) == 4 || sizeof(T) == 8,
                          "Interlocked supports 4-byte and 8-byte types only");
        }

    public:
        // --------------------------------------------------------------------
        // 加 / 减
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Increment</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 Increment(Int32& location) noexcept
        {
            return std::atomic_ref<Int32>(location).fetch_add(1, std::memory_order_seq_cst) + 1;
        }

        /// <summary>提供 <c>Increment</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int64 Increment(Int64& location) noexcept
        {
            return std::atomic_ref<Int64>(location).fetch_add(1, std::memory_order_seq_cst) + 1;
        }

        /// <summary>提供 <c>Decrement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 Decrement(Int32& location) noexcept
        {
            return std::atomic_ref<Int32>(location).fetch_sub(1, std::memory_order_seq_cst) - 1;
        }

        /// <summary>提供 <c>Decrement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int64 Decrement(Int64& location) noexcept
        {
            return std::atomic_ref<Int64>(location).fetch_sub(1, std::memory_order_seq_cst) - 1;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 Add(Int32& location, Int32 value) noexcept
        {
            return std::atomic_ref<Int32>(location).fetch_add(value, std::memory_order_seq_cst) + value;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int64 Add(Int64& location, Int64 value) noexcept
        {
            return std::atomic_ref<Int64>(location).fetch_add(value, std::memory_order_seq_cst) + value;
        }

        // --------------------------------------------------------------------
        // 交换 / 比较交换
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>提供 <c>Exchange</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static T Exchange(T& location, T value) noexcept
        {
            Validate<T>();
            return std::atomic_ref<T>(location).exchange(value, std::memory_order_seq_cst);
        }

        template <typename T>
        /// <summary>相等时写入 value，返回读到的原值</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="comparand">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static T CompareExchange(T& location, T value, T comparand) noexcept
        {
            Validate<T>();
            std::atomic_ref<T> reference(location);
            reference.compare_exchange_strong(comparand, value, std::memory_order_seq_cst);
            return comparand;
        }

        // --------------------------------------------------------------------
        // 按位与 / 或 / 异或
        // --------------------------------------------------------------------
        /// <summary>提供 <c>And</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 And(Int32& location, Int32 value) noexcept
        {
            return std::atomic_ref<Int32>(location).fetch_and(value, std::memory_order_seq_cst);
        }

        /// <summary>提供 <c>And</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int64 And(Int64& location, Int64 value) noexcept
        {
            return std::atomic_ref<Int64>(location).fetch_and(value, std::memory_order_seq_cst);
        }

        /// <summary>提供 <c>Or</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 Or(Int32& location, Int32 value) noexcept
        {
            return std::atomic_ref<Int32>(location).fetch_or(value, std::memory_order_seq_cst);
        }

        /// <summary>提供 <c>Or</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int64 Or(Int64& location, Int64 value) noexcept
        {
            return std::atomic_ref<Int64>(location).fetch_or(value, std::memory_order_seq_cst);
        }

        /// <summary>提供 <c>Xor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 Xor(Int32& location, Int32 value) noexcept
        {
            return std::atomic_ref<Int32>(location).fetch_xor(value, std::memory_order_seq_cst);
        }

        // --------------------------------------------------------------------
        // 读 / 写
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T Read(const T& location) noexcept
        {
            Validate<T>();
            // atomic_ref 要求非常量引用；读取语义上不修改对象，这里的
            // const_cast 只是为了让标准库的类型检查通过。
            T& mutableLocation = const_cast<T&>(location);
            return std::atomic_ref<T>(mutableLocation).load(std::memory_order_seq_cst);
        }

        template <typename T>
        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="location">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Write(T& location, T value) noexcept
        {
            Validate<T>();
            std::atomic_ref<T>(location).store(value, std::memory_order_seq_cst);
        }

        // --------------------------------------------------------------------
        // 内存栅栏
        // --------------------------------------------------------------------
        /// <summary>提供 <c>MemoryBarrier</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void MemoryBarrier() noexcept
        {
            std::atomic_thread_fence(std::memory_order_seq_cst);
        }

        /// <summary>提供 <c>AcquireFence</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AcquireFence() noexcept
        {
            std::atomic_thread_fence(std::memory_order_acquire);
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ReleaseFence() noexcept
        {
            std::atomic_thread_fence(std::memory_order_release);
        }

        /// <summary>自旋提示：让超线程核心把执行资源让给同物理核的另一条逻辑线程</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Pause() noexcept
        {
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
            ::_mm_pause();
#elif defined(__x86_64__) || defined(__i386__)
            __builtin_ia32_pause();
#elif defined(__aarch64__)
            __asm__ __volatile__("yield");
#else
            std::atomic_signal_fence(std::memory_order_seq_cst);
#endif
        }
    };

}  // namespace ASL::Threading
