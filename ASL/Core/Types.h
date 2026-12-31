#pragma once

// ============================================================================
//  ASL/Core/Types.h
//  eXtension Class Library —— 基础类型层
//
//  职责：
//    * 平台 / 编译器能力探测
//    * 固定宽度整数别名（PascalCase，与 .NET 风格对齐）
//    * 字节序探测与字节交换原语
//    * 通用辅助基类（禁止拷贝 / 禁止移动）
//
//  约定：
//    * 对外暴露的类型名、函数名一律 PascalCase
//    * 局部变量与内部实现细节一律 camelCase
//    * 左大括号另起一行（Allman 风格）
//
//  宏卫生（必须在任何标准库头之前）
//  ----------------------------------------------------------------------------
//  <windows.h> 的 min / max 是函数式宏，连 std::numeric_limits<T>::max()
//  这种完全合法的限定名都会改写。用户 TU 若先包含过 windows.h，本文件
//  里的声明就会直接编译失败；而本文件是几乎所有 ASL 头的公共底层，
//  在这里清一次就能覆盖"任意单头包含顺序"。聚合头 ASL.h 与每个
//  windows.h 引入点还有重复清理，用于覆盖用户中途再引入 SDK 头的情况。
// ----------------------------------------------------------------------------
#if defined(min)
    #undef min
#endif
#if defined(max)
    #undef max
#endif
#if defined(small)
    #undef small
#endif
#if defined(interface)
    #undef interface
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>

// ----------------------------------------------------------------------------
// 平台探测
// ----------------------------------------------------------------------------
#if defined(_WIN32) || defined(_WIN64)
    #define ASL_PLATFORM_WINDOWS 1
    #define ASL_PLATFORM_POSIX   0
#else
    #define ASL_PLATFORM_WINDOWS 0
    #define ASL_PLATFORM_POSIX   1
#endif

// 平台宏已就绪：此处引入可选模块开关（Drawing / Media 等）
#include "Features.h"

// ----------------------------------------------------------------------------
//  wchar_t 宽度
//
//  wchar_t 的宽度由平台决定：Windows 是 16 位（UTF-16 的天然载体），
//  主流 Unix 是 32 位。String.h 用这个宏决定 U16String 指向哪条类型，
//  所以它必须能在预处理器阶段求值（sizeof 做不到）。
// ----------------------------------------------------------------------------
#if ASL_PLATFORM_WINDOWS || (defined(__SIZEOF_WCHAR_T__) && __SIZEOF_WCHAR_T__ == 2) || \
    (defined(__WCHAR_MAX__) && __WCHAR_MAX__ <= 0xFFFF)
    #define ASL_WCHAR_IS_UTF16 1
#else
    #define ASL_WCHAR_IS_UTF16 0
#endif

#if defined(__clang__)
    #define ASL_COMPILER_CLANG 1
    #define ASL_COMPILER_MSVC  0
    #define ASL_COMPILER_GCC   0
#elif defined(_MSC_VER)
    #define ASL_COMPILER_CLANG 0
    #define ASL_COMPILER_MSVC  1
    #define ASL_COMPILER_GCC   0
#elif defined(__GNUC__)
    #define ASL_COMPILER_CLANG 0
    #define ASL_COMPILER_MSVC  0
    #define ASL_COMPILER_GCC   1
#else
    #define ASL_COMPILER_CLANG 0
    #define ASL_COMPILER_MSVC  0
    #define ASL_COMPILER_GCC   0
#endif

// ----------------------------------------------------------------------------
// 指令集 / 内建能力探测
// ----------------------------------------------------------------------------
#if defined(__AVX2__) && !defined(ASL_DISABLE_AVX2)
    #define ASL_HAS_AVX2 1
#else
    #define ASL_HAS_AVX2 0
#endif

// 运行期 AVX2 分派（clang / GCC 的 x86 目标支持函数级 target 属性）：
//   编译时未加 -mavx2（默认可移植构建）且编译器支持 target("avx2") 时，
//   头文件里的 AVX2 内核仍会被编译成独立函数；调用点先经 RuntimeHasAvx2()
//   查询（一次 CPUID 缓存结果），只有当前 CPU 与操作系统都支持 AVX2 才进入。
//   生成的可执行文件在只有 SSE2 的机器上仍然安全（永不执行 AVX2 指令）。
//   MSVC 没有 target 属性，保持「-mavx2 编译才启用」的编译期路径。
#if !ASL_HAS_AVX2 && !defined(ASL_DISABLE_AVX2) &&                             \
    (ASL_COMPILER_CLANG || ASL_COMPILER_GCC) &&                                \
    (defined(__x86_64__) || defined(__i386__) || defined(_M_X64) || defined(_M_IX86))
    #define ASL_HAS_RUNTIME_AVX2 1
    #define ASL_AVX2_TARGET __attribute__((target("avx2")))
#else
    #define ASL_HAS_RUNTIME_AVX2 0
    #define ASL_AVX2_TARGET
#endif

#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
    #include <immintrin.h>
#endif
#if ASL_HAS_RUNTIME_AVX2 && defined(_MSC_VER)
    #include <intrin.h>
#endif

// SSE2 是 x86-64 的基线指令集：即使没开 -mavx2，16 字节比较/移位也永远可用。
// 绝大多数"没写编译开关"的构建（包括本项目的默认脚本）都靠这条路径拿到向量化，
// 否则 String::ToLower / MemoryExtensions::ToLowerInvariant 会退回逐字节循环。
#if defined(__SSE2__) ||                                                     \
    (ASL_COMPILER_MSVC && (defined(_M_X64) || defined(_M_AMD64) ||            \
                           (defined(_M_IX86_FP) && _M_IX86_FP >= 2)))
    #define ASL_HAS_SSE2 1
#else
    #define ASL_HAS_SSE2 0
#endif

#if ASL_HAS_SSE2 && !(ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2)
    #include <emmintrin.h>
#endif

#if defined(__SIZEOF_INT128__) && !defined(ASL_NO_INT128)
    #define ASL_HAS_INT128 1
#else
    #define ASL_HAS_INT128 0
#endif

#if ASL_COMPILER_MSVC
    #include <intrin.h>
#endif

// 分支预测提示：把极可能成立 / 极不可能成立的条件告诉编译器
#if ASL_COMPILER_CLANG || ASL_COMPILER_GCC
    #define ASL_LIKELY(x)   __builtin_expect(!!(x), 1)
    #define ASL_UNLIKELY(x) __builtin_expect(!!(x), 0)
    #define ASL_FORCEINLINE __attribute__((always_inline)) inline
    #define ASL_NOINLINE    __attribute__((noinline))
#elif ASL_COMPILER_MSVC
    #define ASL_LIKELY(x)   (x)
    #define ASL_UNLIKELY(x) (x)
    #define ASL_FORCEINLINE __forceinline
    #define ASL_NOINLINE    __declspec(noinline)
#else
    #define ASL_LIKELY(x)   (x)
    #define ASL_UNLIKELY(x) (x)
    #define ASL_FORCEINLINE inline
    #define ASL_NOINLINE
#endif

//  空成员优化标记：让无状态的删除器 / 比较器 / 哈希器不占用对象空间
//  MSVC ABI 下标准 [[no_unique_address]] 无效，需使用 [[msvc::no_unique_address]]
#if ASL_COMPILER_CLANG
    #if ASL_PLATFORM_WINDOWS
        #define ASL_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
    #else
        #define ASL_NO_UNIQUE_ADDRESS [[no_unique_address]]
    #endif
#elif ASL_COMPILER_MSVC && defined(_MSC_VER) && (_MSC_VER >= 1929)
    #define ASL_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
#else
    #define ASL_NO_UNIQUE_ADDRESS
#endif

//  assumptive：向优化器声明不变量（Clang 支持 __builtin_assume）
#if ASL_COMPILER_CLANG
    #define ASL_ASSUME(x) __builtin_assume(x)
#else
    #define ASL_ASSUME(x) ((void)0)
#endif

namespace ASL
{
    namespace Detail
    {
        /// <summary>
        /// 把地址所在缓存行预取到一级缓存（哈希表等含串行随机访问的结构用）。
        /// </summary>
        /// <param name="address">要预取的地址；允许是尚未验证的推测地址。</param>
        /// <remarks>
        /// 预取不改变程序语义，越界或未映射的近邻地址也只会被硬件忽略；
        /// 目标是在探测元数据的同时把元素所在缓存行的访存请求提前发出。
        /// </remarks>
        inline void PrefetchRead(const void* address) noexcept
        {
#if ASL_HAS_SSE2 || ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            _mm_prefetch(reinterpret_cast<const char*>(address), _MM_HINT_T0);
#elif defined(__GNUC__) || defined(__clang__)
            __builtin_prefetch(address);
#else
            (void)address;
#endif
        }

        /// <summary>
        /// 运行期探测当前 CPU 与操作系统是否允许执行 AVX2 指令（结果只计算一次）。
        /// </summary>
        /// <remarks>
        /// 检查顺序：CPUID 最大叶、AVX/OSXSAVE 位、XCR0 对 XMM/YMM 状态的保存、
        /// 叶 7 的 AVX2 位。即使在未启用 -mavx2 的默认可移植构建里也能安全判断，
        /// 用于把 AVX2 内核限制在真正支持的机器上执行。
        /// </remarks>
        /// <returns>支持 AVX2 时返回 true；否则返回 false。</returns>
        inline bool RuntimeHasAvx2() noexcept
        {
#if ASL_HAS_RUNTIME_AVX2
            static const bool supported = []() noexcept
            {
                int registers[4] = { 0, 0, 0, 0 };
#if defined(_MSC_VER)
                __cpuidex(registers, 0, 0);
                const int maximumLeaf = registers[0];
                if (maximumLeaf < 1) { return false; }
                __cpuidex(registers, 1, 0);
                const bool osxsave = (registers[2] & (1 << 27)) != 0;
                const bool avx = (registers[2] & (1 << 28)) != 0;
                if (!osxsave || !avx) { return false; }
                if ((_xgetbv(0) & 0x6) != 0x6) { return false; }
                if (maximumLeaf < 7) { return false; }
                __cpuidex(registers, 7, 0);
                return (registers[1] & (1 << 5)) != 0;
#else
                unsigned int eax = 0;
                unsigned int ebx = 0;
                unsigned int ecx = 0;
                unsigned int edx = 0;
                if (__get_cpuid_count(0, 0, &eax, &ebx, &ecx, &edx) == 0) { return false; }
                const unsigned int maximumLeaf = eax;
                if (maximumLeaf < 1) { return false; }
                if (__get_cpuid_count(1, 0, &eax, &ebx, &ecx, &edx) == 0) { return false; }
                const bool osxsave = (ecx & (1u << 27)) != 0;
                const bool avx = (ecx & (1u << 28)) != 0;
                if (!osxsave || !avx) { return false; }
                unsigned int xcr0Low = 0;
                unsigned int xcr0High = 0;
                __asm__ __volatile__("xgetbv" : "=a"(xcr0Low), "=d"(xcr0High) : "c"(0));
                if ((xcr0Low & 0x6u) != 0x6u) { return false; }
                if (maximumLeaf < 7) { return false; }
                if (__get_cpuid_count(7, 0, &eax, &ebx, &ecx, &edx) == 0) { return false; }
                return (ebx & (1u << 5)) != 0;
#endif
            }();
            return supported;
#else
            return ASL_HAS_AVX2 != 0;
#endif
        }
    }  // namespace Detail

    // ------------------------------------------------------------------------
    // 固定宽度整数别名（对外暴露，PascalCase）
    // ------------------------------------------------------------------------
    /// <summary>别名 <c>Int8</c>：等价于声明中的目标类型。</summary>
    using Int8    = signed char;
    /// <summary>别名 <c>UInt8</c>：等价于声明中的目标类型。</summary>
    using UInt8   = unsigned char;
    /// <summary>别名 <c>Int16</c>：等价于声明中的目标类型。</summary>
    using Int16   = short;
    /// <summary>别名 <c>UInt16</c>：等价于声明中的目标类型。</summary>
    using UInt16  = unsigned short;
    /// <summary>别名 <c>Int32</c>：等价于声明中的目标类型。</summary>
    using Int32   = int;
    /// <summary>别名 <c>UInt32</c>：等价于声明中的目标类型。</summary>
    using UInt32  = unsigned int;
    /// <summary>别名 <c>Int64</c>：等价于声明中的目标类型。</summary>
    using Int64   = long long;
    /// <summary>别名 <c>UInt64</c>：等价于声明中的目标类型。</summary>
    using UInt64  = unsigned long long;

    /// <summary>别名 <c>Float32</c>：等价于声明中的目标类型。</summary>
    using Float32 = float;
    /// <summary>别名 <c>Float64</c>：等价于声明中的目标类型。</summary>
    using Float64 = double;

    /// <summary>元素个数 / 字节长度 / 索引使用的无符号整型；命名为 SizeType 以避免与 Drawing::Size 及成员 Size() 冲突。</summary>
    using SizeType = std::size_t;
    /// <summary>兼容旧名的别名；新代码请统一使用 SizeType。</summary>
    using Size = SizeType;
    /// <summary>别名 <c>Pointer</c>：等价于声明中的目标类型。</summary>
    using Pointer = std::ptrdiff_t;

    /// <summary>别名 <c>Byte</c>：等价于声明中的目标类型。</summary>
    using Byte    = std::uint8_t;
    /// <summary>别名 <c>NullPtr</c>：等价于声明中的目标类型。</summary>
    using NullPtr = std::nullptr_t;

    /// <summary>原生指针别名（对应 .NET IntPtr/UIntPtr 的 void* 语义）</summary>
    using IntPtr  = void*;
    /// <summary>别名 <c>UIntPtr</c>：等价于声明中的目标类型。</summary>
    using UIntPtr = void*;

    /// <summary>地址宽度整数：指针与整数互转、地址算术使用，不表示句柄本身</summary>
    using NativeInteger        = std::intptr_t;
    /// <summary>别名 <c>NativeUnsignedInteger</c>：等价于声明中的目标类型。</summary>
    using NativeUnsignedInteger = std::uintptr_t;

    /// <summary>无效索引 / 查找失败的统一哨兵值（容器与算法通用）</summary>
    inline constexpr SizeType InvalidIndex = static_cast<SizeType>(-1);

    // ------------------------------------------------------------------------
    // System.MidpointRounding：中点舍入模式。
    //
    // 放在 Types.h 而不是某个数学头文件里，是因为 Math / MathF / Decimal /
    // Decimal32/64/128 都要用同一个枚举；分散定义会造成同一个语义出现多个
    // 不兼容的类型。
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>MidpointRounding</c>：职责与用法见下列公开成员。</summary>
    enum class MidpointRounding : Int32
    {
        /// <summary>枚举值 <c>ToEven</c>。</summary>
        ToEven             = 0,
        /// <summary>枚举值 <c>AwayFromZero</c>。</summary>
        AwayFromZero       = 1,
        /// <summary>枚举值 <c>ToZero</c>。</summary>
        ToZero             = 2,
        /// <summary>枚举值 <c>ToNegativeInfinity</c>。</summary>
        ToNegativeInfinity = 3,
        /// <summary>枚举值 <c>ToPositiveInfinity</c>。</summary>
        ToPositiveInfinity = 4,
    };

    // ------------------------------------------------------------------------
    // 128 位整数（可选能力）
    //
    // 重要：MSVC 的 cl.exe 并不提供 __int128，只有 Clang / GCC 提供。
    // 因此 ASL 的公共语义绝不依赖它：大整数内核默认使用
    // “32 位 limb + 64 位中间结果”的可移植路径，仅当 ASL_HAS_INT128 为真
    // 且用户显式开启 ASL_BIGINT_USE_64BIT_LIMBS 时才切换到 64 位 limb。
    // ------------------------------------------------------------------------
    #if ASL_HAS_INT128
        /// <summary>别名 <c>Int128</c>：等价于声明中的目标类型。</summary>
        using Int128  = __int128;
        /// <summary>别名 <c>UInt128</c>：等价于声明中的目标类型。</summary>
        using UInt128 = unsigned __int128;
    #endif

    // ------------------------------------------------------------------------
    // 数值极限便捷访问（std::numeric_limits 的短写法）
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>NumericLimits</c>：职责与用法见下列公开成员。</summary>
    class NumericLimits
    {
    public:
        template <typename T>
        /// <summary>返回整型 T 的最大可表示值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T MaxValue() noexcept
        {
            return std::numeric_limits<T>::max();
        }

        template <typename T>
        /// <summary>返回整型 T 的最小可表示值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T MinValue() noexcept
        {
            return std::numeric_limits<T>::lowest();
        }

        template <typename T>
        /// <summary>返回浮点型 T 的最小正规格化值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T Epsilon() noexcept
        {
            return std::numeric_limits<T>::epsilon();
        }
    };

    // ------------------------------------------------------------------------
    // 字节序
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>Endian</c>：职责与用法见下列公开成员。</summary>
    enum class Endian : UInt8
    {
        /// <summary>枚举值 <c>Little</c>。</summary>
        Little = 0,
        /// <summary>枚举值 <c>Big</c>。</summary>
        Big    = 1,
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 2
    };

    /// <summary>当前目标机的字节序（编译期常量）</summary>
    inline constexpr Endian NativeEndian =
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
        Endian::Big;
#else
        /// <summary>字段 <c>Little</c>：保存所属类型的状态。</summary>
        Endian::Little;
#endif

    // ------------------------------------------------------------------------
    // 位操作与宽乘法（编译器内建 + 可移植回退）
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>BitOperations</c>：职责与用法见下列公开成员。</summary>
    class BitOperations final
    {
    public:
        template <typename T>
        /// <summary>编译期字节交换（8/16/32/64 位）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T ByteSwap(T value) noexcept
        {
            static_assert(std::is_integral_v<T>, "ByteSwap requires an integral type.");

            if constexpr (sizeof(T) == 1)
            {
                return value;
            }
            else if constexpr (sizeof(T) == 2)
            {
                return static_cast<T>((static_cast<UInt16>(value) >> 8) |
                                      (static_cast<UInt16>(value) << 8));
            }
            else if constexpr (sizeof(T) == 4)
            {
                UInt32 v = static_cast<UInt32>(value);
                v = ((v & 0x00FF00FFu) << 8) | ((v & 0xFF00FF00u) >> 8);
                v = (v << 16) | (v >> 16);
                return static_cast<T>(v);
            }
            else if constexpr (sizeof(T) == 8)
            {
                UInt64 v = static_cast<UInt64>(value);
                v = ((v & 0x00FF00FF00FF00FFull) << 8)  | ((v & 0xFF00FF00FF00FF00ull) >> 8);
                v = ((v & 0x0000FFFF0000FFFFull) << 16) | ((v & 0xFFFF0000FFFF0000ull) >> 16);
                v = (v << 32) | (v >> 32);
                return static_cast<T>(v);
            }
            else
            {
                static_assert(sizeof(T) <= 8, "ByteSwap supports at most 64-bit integers.");
                return value;
            }
        }

        template <typename T>
        /// <summary>统计前导零个数（x == 0 时返回位宽）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline int CountLeadingZeros(T value) noexcept
        {
            static_assert(std::is_unsigned_v<T> && std::is_integral_v<T>, "Requires unsigned integer.");
            if (value == 0)
            {
                return static_cast<int>(sizeof(T) * 8);
            }

#if ASL_COMPILER_CLANG || ASL_COMPILER_GCC
            if constexpr (sizeof(T) == 4)
            {
                return __builtin_clz(static_cast<UInt32>(value));
            }
            else if constexpr (sizeof(T) == 8)
            {
                return __builtin_clzll(static_cast<UInt64>(value));
            }
            else
            {
                int count = 0;
                T mask = static_cast<T>(T(1) << (sizeof(T) * 8 - 1));
                while ((value & mask) == 0)
                {
                    ++count;
                    mask >>= 1;
                }
                return count;
            }
#elif ASL_COMPILER_MSVC
            unsigned long index = 0;
            if constexpr (sizeof(T) <= 4)
            {
                _BitScanReverse(&index, static_cast<unsigned long>(value));
                return static_cast<int>(sizeof(T) * 8 - 1 - index);
            }
            else
            {
                _BitScanReverse64(&index, static_cast<UInt64>(value));
                return static_cast<int>(sizeof(T) * 8 - 1 - index);
            }
#else
            int count = 0;
            T mask = static_cast<T>(T(1) << (sizeof(T) * 8 - 1));
            while ((value & mask) == 0)
            {
                ++count;
                mask >>= 1;
            }
            return count;
#endif
        }

        template <typename T>
        /// <summary>统计尾随零个数（x == 0 时返回位宽）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline int CountTrailingZeros(T value) noexcept
        {
            static_assert(std::is_unsigned_v<T> && std::is_integral_v<T>, "Requires unsigned integer.");
            if (value == 0)
            {
                return static_cast<int>(sizeof(T) * 8);
            }

#if ASL_COMPILER_CLANG || ASL_COMPILER_GCC
            if constexpr (sizeof(T) == 4)
            {
                return __builtin_ctz(static_cast<UInt32>(value));
            }
            else if constexpr (sizeof(T) == 8)
            {
                return __builtin_ctzll(static_cast<UInt64>(value));
            }
            else
            {
                return __builtin_ctz(static_cast<UInt32>(value));
            }
#elif ASL_COMPILER_MSVC
            unsigned long index = 0;
            if constexpr (sizeof(T) <= 4)
            {
                _BitScanForward(&index, static_cast<unsigned long>(value));
            }
            else
            {
                _BitScanForward64(&index, static_cast<UInt64>(value));
            }
            return static_cast<int>(index);
#else
            int count = 0;
            while ((value & T(1)) == 0)
            {
                ++count;
                value >>= 1;
            }
            return count;
#endif
        }

        template <typename T>
        /// <summary>统计置位个数（population count）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline int PopCount(T value) noexcept
        {
            static_assert(std::is_unsigned_v<T> && std::is_integral_v<T>, "Requires unsigned integer.");
#if ASL_COMPILER_CLANG || ASL_COMPILER_GCC
            if constexpr (sizeof(T) <= 4)
            {
                return __builtin_popcount(static_cast<UInt32>(value));
            }
            else
            {
                return __builtin_popcountll(static_cast<UInt64>(value));
            }
#elif ASL_COMPILER_MSVC && ASL_HAS_AVX2
            return static_cast<int>(__popcnt64(static_cast<UInt64>(value)));
#else
            int count = 0;
            while (value != 0)
            {
                count += static_cast<int>(value & T(1));
                value >>= 1;
            }
            return count;
#endif
        }

        /// <summary>向上取整到 2 的幂（0 返回 1）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr SizeType RoundUpToPowerOfTwo(SizeType value) noexcept
        {
            if (value == 0)
            {
                return 1;
            }
            --value;
            for (SizeType shift = 1; shift < sizeof(SizeType) * 8; shift <<= 1)
            {
                value |= value >> shift;
            }
            return value + 1;
        }

        /// <summary>判断是否为 2 的幂</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr bool IsPowerOfTwo(SizeType value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }

        template <typename T>
        /// <summary>循环左移</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T RotateLeft(T value, int bits) noexcept
        {
            static_assert(std::is_unsigned_v<T>, "RotateLeft requires unsigned integer.");
            constexpr int width = static_cast<int>(sizeof(T) * 8);
            int shift = bits % width;
            return static_cast<T>((value << shift) | (value >> ((width - shift) % width)));
        }

        template <typename T>
        /// <summary>循环右移</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T RotateRight(T value, int bits) noexcept
        {
            static_assert(std::is_unsigned_v<T>, "RotateRight requires unsigned integer.");
            constexpr int width = static_cast<int>(sizeof(T) * 8);
            int shift = bits % width;
            return static_cast<T>((value >> shift) | (value << ((width - shift) % width)));
        }

        /// <summary>64 x 64 -&gt; 128 的高 64 位</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline UInt64 Multiply64High(UInt64 a, UInt64 b) noexcept
        {
#if ASL_HAS_INT128
            return static_cast<UInt64>((static_cast<UInt128>(a) * static_cast<UInt128>(b)) >> 64);
#elif ASL_COMPILER_MSVC && (defined(_M_X64) || defined(_M_AMD64))
            return __umulh(a, b);
#else
            constexpr UInt64 mask32 = 0xFFFFFFFFull;
            UInt64 aLow  = a & mask32;
            UInt64 aHigh = a >> 32;
            UInt64 bLow  = b & mask32;
            UInt64 bHigh = b >> 32;

            UInt64 lowLow     = aLow * bLow;
            UInt64 lowHigh    = aLow * bHigh;
            UInt64 highLow    = aHigh * bLow;
            UInt64 highHigh   = aHigh * bHigh;

            UInt64 middle = (lowLow >> 32) + (lowHigh & mask32) + (highLow & mask32);
            return highHigh + (lowHigh >> 32) + (highLow >> 32) + (middle >> 32);
#endif
        }

        /// <summary>64 x 64 -&gt; 128，同时返回高 / 低两半</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void Multiply64To128(UInt64 a, UInt64 b, UInt64& high, UInt64& low) noexcept
        {
#if ASL_HAS_INT128
            UInt128 product = static_cast<UInt128>(a) * static_cast<UInt128>(b);
            low = static_cast<UInt64>(product);
            high = static_cast<UInt64>(product >> 64);
#elif ASL_COMPILER_MSVC && (defined(_M_X64) || defined(_M_AMD64))
            low = _umul128(a, b, &high);
#else
            constexpr UInt64 mask32 = 0xFFFFFFFFull;
            UInt64 aLow  = a & mask32;
            UInt64 aHigh = a >> 32;
            UInt64 bLow  = b & mask32;
            UInt64 bHigh = b >> 32;

            UInt64 lowLow   = aLow * bLow;
            UInt64 lowHigh  = aLow * bHigh;
            UInt64 highLow  = aHigh * bLow;
            UInt64 highHigh = aHigh * bHigh;

            UInt64 middle = (lowLow >> 32) + (lowHigh & mask32) + (highLow & mask32);
            low  = (lowLow & mask32) | (middle << 32);
            high = highHigh + (lowHigh >> 32) + (highLow >> 32) + (middle >> 32);
#endif
        }

        /// <summary>32 x 32 -&gt; 64（所有平台均由单条指令完成）</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr UInt64 Multiply32To64(UInt32 a, UInt32 b) noexcept
        {
            return static_cast<UInt64>(a) * static_cast<UInt64>(b);
        }
    };

    // ------------------------------------------------------------------------
    // 字节序转换（对应 BinaryPrimitives 的语义）
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>Endianness</c>：职责与用法见下列公开成员。</summary>
    class Endianness
    {
    public:
        template <typename T>
        /// <summary>主机序 -&gt; 大端（网络字节序）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T ToBigEndian(T value) noexcept
        {
            if constexpr (NativeEndian == Endian::Little)
            {
                return BitOperations::ByteSwap(value);
            }
            else
            {
                return value;
            }
        }

        template <typename T>
        /// <summary>主机序 -&gt; 小端</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T ToLittleEndian(T value) noexcept
        {
            if constexpr (NativeEndian == Endian::Big)
            {
                return BitOperations::ByteSwap(value);
            }
            else
            {
                return value;
            }
        }

        template <typename T>
        /// <summary>大端（网络字节序） -&gt; 主机序</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T FromBigEndian(T value) noexcept
        {
            return ToBigEndian(value);
        }

        template <typename T>
        /// <summary>小端 -&gt; 主机序</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr T FromLittleEndian(T value) noexcept
        {
            return ToLittleEndian(value);
        }

        /// <summary>从任意字节缓冲按指定字节序读取整数（未对齐安全）</summary>
        template <typename T>
        [[nodiscard]] static inline T ReadInteger(const void* bytes,
                                                 Endian order = Endian::Little) noexcept
        {
            static_assert(std::is_integral_v<T>, "ReadInteger requires an integral type.");
            T value;
            std::memcpy(&value, bytes, sizeof(T));
            if (order != NativeEndian && NativeEndian != Endian::Unknown)
            {
                value = BitOperations::ByteSwap(value);
            }
            return value;
        }

        /// <summary>将整数按指定字节序写入任意字节缓冲（未对齐安全）</summary>
        template <typename T>
        static inline void WriteInteger(void* bytes, T value,
                                        Endian order = Endian::Little) noexcept
        {
            static_assert(std::is_integral_v<T>, "WriteInteger requires an integral type.");
            if (order != NativeEndian && NativeEndian != Endian::Unknown)
            {
                value = BitOperations::ByteSwap(value);
            }
            std::memcpy(bytes, &value, sizeof(T));
        }
    };

    // ------------------------------------------------------------------------
    // 对齐计算（alignment 必须是 2 的幂）
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>Alignment</c>：职责与用法见下列公开成员。</summary>
    class Alignment
    {
    public:
        /// <summary>向上对齐：把 value 提升到 alignment 的整数倍</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="alignment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr SizeType AlignUp(SizeType value, SizeType alignment) noexcept
        {
            return (value + alignment - 1) & ~(alignment - 1);
        }

        /// <summary>向下对齐</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="alignment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr SizeType AlignDown(SizeType value, SizeType alignment) noexcept
        {
            return value & ~(alignment - 1);
        }
    };

    // ------------------------------------------------------------------------
    // 辅助基类
    // ------------------------------------------------------------------------

    /// <summary>禁止拷贝语义的基类（空基类优化，零开销）</summary>
    class NonCopyable
    {
    protected:
        /// <summary>提供 <c>NonCopyable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NonCopyable() noexcept = default;
        /// <summary>提供 <c>~NonCopyable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~NonCopyable() noexcept = default;

        NonCopyable(const NonCopyable&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        NonCopyable& operator=(const NonCopyable&) = delete;
    };

    /// <summary>禁止拷贝与移动的基类</summary>
    class NonMovable : private NonCopyable
    {
    protected:
        /// <summary>提供 <c>NonMovable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NonMovable() noexcept = default;
        /// <summary>提供 <c>~NonMovable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~NonMovable() noexcept = default;

        NonMovable(NonMovable&&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        NonMovable& operator=(NonMovable&&) = delete;
    };

    /// <summary>编译期字符串字面量容器：用于反射里携带类型名 / 字段名而不产生动态分配</summary>
    template <SizeType N>
    struct FixedString
    {
        char data[N]{};

        /// <summary>构造 <c>FixedString</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const char (&amp;text)[N]</c>。</param>
        constexpr FixedString(const char (&text)[N]) noexcept
        {
            for (SizeType i = 0; i < N; ++i)
            {
                data[i] = text[i];
            }
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] constexpr SizeType Length() const noexcept
        {
            return N - 1;
        }

        /// <summary>提供 <c>CStr</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr const char* CStr() const noexcept
        {
            return data;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] operator const char* () const noexcept
        {
            return data;
        }
    };

}  // namespace ASL
