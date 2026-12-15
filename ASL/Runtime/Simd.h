#pragma once

// ============================================================================
//  ASL/Runtime/Simd.h
//  SIMD 抽象与批量运算（对应 System.Numerics.Vector<T> / Vector128<T> /
//  Vector256<T> 与 System.Runtime.Intrinsics 的用法习惯）
//
//  分层
//  --------------------------------------------------------------------------
//    SimdCapabilities  运行期能力探测（SSE2 / SSE4.1 / AVX / AVX2 / AVX-512）
//    Vector128<T>      128 位定长向量（4×float、2×double、4×Int32、2×Int64 ...）
//    Vector256<T>      256 位定长向量（AVX2 平台上由两条 SSE 通道 + 一条
//                      AVX 通道组成；没有 AVX2 时自动退化为两条 128 位）
//    Simd              批量算法门面（Sum / Dot / Add / Min / Max / Fill）
//
//  为什么 Vector 用"数组 + 定长循环"实现
//  --------------------------------------------------------------------------
//  * C++ 没有可移植的向量类型；`float[4]` 加定长循环在 -O2 下会被 LLVM/GCC
//    提升成一条 movups + addps，寄存器分配也比手写 __m128 成员更灵活；
//  * 真正需要"确保是哪种指令"的地方（水平归约、点积、批量加法）由 Simd
//    门面里的显式 intrinsic 实现，并且用 ASL_SIMD_SSE2 保护编译期可用性；
//  * 这样同一份头文件在没有 SSE 的架构（ARM 等）上也能编译，只是退化为
//    标量循环——与 .NET 的软件回退语义一致。
// ============================================================================

#include "../Core/CpuFeatures.h"
#include "../Core/Types.h"

#include <cmath>
#include <cstring>
#include <initializer_list>
#include <type_traits>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
    #define ASL_SIMD_SSE2 1
    #include <emmintrin.h>
    #include <xmmintrin.h>
#else
    #define ASL_SIMD_SSE2 0
#endif

namespace ASL::Runtime
{
    // ========================================================================
    //  SimdLevel / SimdCapabilities
    // ========================================================================
    /// <summary>类型 <c>SimdLevel</c>：职责与用法见下列公开成员。</summary>
    enum class SimdLevel : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Sse2</c>。</summary>
        Sse2 = 1,
        /// <summary>枚举值 <c>Sse41</c>。</summary>
        Sse41 = 2,
        /// <summary>枚举值 <c>Avx</c>。</summary>
        Avx = 3,
        /// <summary>枚举值 <c>Avx2</c>。</summary>
        Avx2 = 4,
        /// <summary>枚举值 <c>Avx512</c>。</summary>
        Avx512 = 5
    };

    // ---- SimdLevelExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>SimdLevelExtensions</c>：职责与用法见下列公开成员。</summary>
    class SimdLevelExtensions
    {
    public:
    /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
    /// <param name="level">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline const char* Name(SimdLevel level) noexcept
    {
        switch (level)
        {
        case SimdLevel::None: return "Scalar";
        case SimdLevel::Sse2: return "SSE2";
        case SimdLevel::Sse41: return "SSE4.1";
        case SimdLevel::Avx: return "AVX";
        case SimdLevel::Avx2: return "AVX2";
        case SimdLevel::Avx512: return "AVX-512";
        default: return "Unknown";
        }
    }
    };

    /// <summary>类型 <c>SimdCapabilities</c>：职责与用法见下列公开成员。</summary>
    struct SimdCapabilities
    {
        /// <summary>保存 <c>Sse2</c> 的状态；类型与取值范围见声明。</summary>
        bool Sse2;
        /// <summary>保存 <c>Sse41</c> 的状态；类型与取值范围见声明。</summary>
        bool Sse41;
        /// <summary>保存 <c>Sse42</c> 的状态；类型与取值范围见声明。</summary>
        bool Sse42;
        /// <summary>保存 <c>Avx</c> 的状态；类型与取值范围见声明。</summary>
        bool Avx;
        /// <summary>保存 <c>Avx2</c> 的状态；类型与取值范围见声明。</summary>
        bool Avx2;
        /// <summary>保存 <c>Fma</c> 的状态；类型与取值范围见声明。</summary>
        bool Fma;
        /// <summary>保存 <c>Avx512F</c> 的状态；类型与取值范围见声明。</summary>
        bool Avx512F;

        /// <summary>单条指令能处理的位数（128 / 256 / 512），标量回退为 0</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 VectorWidthBits() const noexcept
        {
            if (Avx512F)
            {
                return 512;
            }
            if (Avx2)
            {
                return 256;
            }
            if (Sse2)
            {
                return 128;
            }
            return 0;
        }

        /// <summary>提供 <c>Level</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SimdLevel Level() const noexcept
        {
            if (Avx512F) return SimdLevel::Avx512;
            if (Avx2) return SimdLevel::Avx2;
            if (Avx) return SimdLevel::Avx;
            if (Sse41) return SimdLevel::Sse41;
            if (Sse2) return SimdLevel::Sse2;
            return SimdLevel::None;
        }
    };

    // ========================================================================
    //  VectorBase —— Vector128 / Vector256 的共同实现
    // ========================================================================
#ifdef _MSC_VER
    #pragma warning(push)
    #pragma warning(disable : 4324)   // 结构体因对齐而填充
    // 4702 无法访问的代码：operator+ / - / * 等是
    //     if constexpr (float) { return SIMD; }
    //     else if constexpr (double) { return SIMD; }
    //     ...
    //     逐 lane 的通用实现
    // 这种形态下，实例化 Vector128<float> 时"逐 lane 的通用实现"确实不可达。
    // 那是设计如此（互斥分支），clang / gcc 不会报，MSVC 的模板实例化诊断会报。
    #pragma warning(disable : 4702)
#endif
    template <typename T, SizeType LaneCount>
    /// <summary>类型 <c>VectorBase</c>：职责与用法见下列公开成员。</summary>
    class VectorBase
    {
        static_assert(std::is_arithmetic_v<T>, "Vector element type must be arithmetic");

    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType = T;

        /// <summary>保存 <c>Lanes</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType Lanes = LaneCount;
        /// <summary>保存 <c>ByteWidth</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType ByteWidth = sizeof(T) * LaneCount;

        /// <summary>按 .NET 语义：默认构造是全零向量</summary>
        /// <param name="ByteWidth">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        alignas(ByteWidth) T lanes[LaneCount]{};

        /// <summary>提供 <c>VectorBase</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr VectorBase() noexcept = default;

        // --------------------------------------------------------------------
        // 创建
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Zero</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static VectorBase Zero() noexcept
        {
            return VectorBase();
        }

        /// <summary>设置 <c>SetAll</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static VectorBase SetAll(T value) noexcept
        {
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = value;
            }
            return result;
        }

        /// <summary>执行 <c>Load</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static VectorBase Load(const T* source) noexcept
        {
            VectorBase result;
            std::memcpy(result.lanes, source, ByteWidth);
            return result;
        }

        /// <summary>执行 <c>LoadAligned</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static VectorBase LoadAligned(const T* source) noexcept
        {
            // alignas 已保证目标对齐；源指针的对齐由调用方负责
            VectorBase result;
            std::memcpy(result.lanes, source, ByteWidth);
            return result;
        }

        /// <summary>只把第一个元素载入 0 号通道，其余清零（对应 LoadScalarVector128）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static VectorBase LoadScalar(const T* source) noexcept
        {
            VectorBase result;
            result.lanes[0] = *source;
            return result;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static VectorBase Create(std::initializer_list<T> values) noexcept
        {
            VectorBase result;
            SizeType index = 0;
            for (T value : values)
            {
                if (index >= LaneCount)
                {
                    break;
                }
                result.lanes[index++] = value;
            }
            return result;
        }

        // --------------------------------------------------------------------
        // 存取
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Store</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Store(T* destination) const noexcept
        {
            std::memcpy(destination, lanes, ByteWidth);
        }

        /// <summary>提供 <c>StoreAligned</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void StoreAligned(T* destination) const noexcept
        {
            std::memcpy(destination, lanes, ByteWidth);
        }

        /// <summary>获取 <c>GetElement</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T GetElement(SizeType index) const noexcept
        {
            return index < LaneCount ? lanes[index] : T(0);
        }

        /// <summary>设置 <c>SetElement</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetElement(SizeType index, T value) noexcept
        {
            if (index < LaneCount)
            {
                lanes[index] = value;
            }
        }

        /// <summary>返回替换了指定通道的新向量（对应 Vector128.WithElement）</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] VectorBase WithElement(SizeType index, T value) const noexcept
        {
            VectorBase result = *this;
            result.SetElement(index, value);
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] T& operator[](SizeType index) noexcept
        {
            return lanes[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept
        {
            return lanes[index];
        }

        // --------------------------------------------------------------------
        // 算术运算：128 位且元素类型匹配时走 SSE intrinsic，其余走定长循环
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] VectorBase operator+(const VectorBase& other) const noexcept
        {
#if ASL_SIMD_SSE2
            if constexpr (LaneCount * sizeof(T) == 16)
            {
                if constexpr (std::is_same_v<T, float>)
                {
                    return FromNative(_mm_add_ps(ToNativeFloat(), other.ToNativeFloat()));
                }
                else if constexpr (std::is_same_v<T, double>)
                {
                    return FromNative(_mm_add_pd(ToNativeDouble(), other.ToNativeDouble()));
                }
                else if constexpr (std::is_same_v<T, Int32> || std::is_same_v<T, UInt32>)
                {
                    return FromNativeInt(_mm_add_epi32(ToNativeInt(), other.ToNativeInt()));
                }
                else if constexpr (std::is_same_v<T, Int64> || std::is_same_v<T, UInt64>)
                {
                    return FromNativeInt(_mm_add_epi64(ToNativeInt(), other.ToNativeInt()));
                }
            }
#endif
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = static_cast<T>(lanes[i] + other.lanes[i]);
            }
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] VectorBase operator-(const VectorBase& other) const noexcept
        {
#if ASL_SIMD_SSE2
            if constexpr (LaneCount * sizeof(T) == 16)
            {
                if constexpr (std::is_same_v<T, float>)
                {
                    return FromNative(_mm_sub_ps(ToNativeFloat(), other.ToNativeFloat()));
                }
                else if constexpr (std::is_same_v<T, double>)
                {
                    return FromNative(_mm_sub_pd(ToNativeDouble(), other.ToNativeDouble()));
                }
                else if constexpr (std::is_same_v<T, Int32> || std::is_same_v<T, UInt32>)
                {
                    return FromNativeInt(_mm_sub_epi32(ToNativeInt(), other.ToNativeInt()));
                }
                else if constexpr (std::is_same_v<T, Int64> || std::is_same_v<T, UInt64>)
                {
                    return FromNativeInt(_mm_sub_epi64(ToNativeInt(), other.ToNativeInt()));
                }
            }
#endif
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = static_cast<T>(lanes[i] - other.lanes[i]);
            }
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] VectorBase operator*(const VectorBase& other) const noexcept
        {
#if ASL_SIMD_SSE2
            if constexpr (LaneCount * sizeof(T) == 16)
            {
                if constexpr (std::is_same_v<T, float>)
                {
                    return FromNative(_mm_mul_ps(ToNativeFloat(), other.ToNativeFloat()));
                }
                else if constexpr (std::is_same_v<T, double>)
                {
                    return FromNative(_mm_mul_pd(ToNativeDouble(), other.ToNativeDouble()));
                }
            }
#endif
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = static_cast<T>(lanes[i] * other.lanes[i]);
            }
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] VectorBase operator/(const VectorBase& other) const noexcept
        {
            // 整数除法没有 SIMD 指令，统一走标量（与 .NET 一致：Vector<T> 的
            // 整数除也是逐元素做的）
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = static_cast<T>(lanes[i] / other.lanes[i]);
            }
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] VectorBase operator-() const noexcept
        {
            return Zero() - *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] VectorBase operator&(const VectorBase& other) const noexcept
        {
            if constexpr (std::is_integral_v<T>)
            {
                VectorBase result;
                for (SizeType i = 0; i < LaneCount; ++i)
                {
                    result.lanes[i] = static_cast<T>(lanes[i] & other.lanes[i]);
                }
                return result;
            }
            else
            {
                // 浮点向量没有按位语义：编译期直接拒绝，避免静默给出错误结果
                static_assert(std::is_integral_v<T>,
                              "Bitwise operators require an integral vector type");
                return VectorBase();
            }
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] VectorBase operator|(const VectorBase& other) const noexcept
        {
            if constexpr (std::is_integral_v<T>)
            {
                VectorBase result;
                for (SizeType i = 0; i < LaneCount; ++i)
                {
                    result.lanes[i] = static_cast<T>(lanes[i] | other.lanes[i]);
                }
                return result;
            }
            else
            {
                // 浮点向量没有按位语义：编译期直接拒绝，避免静默给出错误结果
                static_assert(std::is_integral_v<T>,
                              "Bitwise operators require an integral vector type");
                return VectorBase();
            }
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] VectorBase operator^(const VectorBase& other) const noexcept
        {
            if constexpr (std::is_integral_v<T>)
            {
                VectorBase result;
                for (SizeType i = 0; i < LaneCount; ++i)
                {
                    result.lanes[i] = static_cast<T>(lanes[i] ^ other.lanes[i]);
                }
                return result;
            }
            else
            {
                // 浮点向量没有按位语义：编译期直接拒绝，避免静默给出错误结果
                static_assert(std::is_integral_v<T>,
                              "Bitwise operators require an integral vector type");
                return VectorBase();
            }
        }

        /// <summary>函数 <c>~</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] VectorBase operator~() const noexcept
        {
            if constexpr (std::is_integral_v<T>)
            {
                VectorBase result;
                for (SizeType i = 0; i < LaneCount; ++i)
                {
                    result.lanes[i] = static_cast<T>(~lanes[i]);
                }
                return result;
            }
            else
            {
                // 浮点向量没有按位语义：编译期直接拒绝，避免静默给出错误结果
                static_assert(std::is_integral_v<T>,
                              "Bitwise operators require an integral vector type");
                return VectorBase();
            }
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        VectorBase& operator+=(const VectorBase& other) noexcept
        {
            *this = *this + other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        VectorBase& operator-=(const VectorBase& other) noexcept
        {
            *this = *this - other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        VectorBase& operator*=(const VectorBase& other) noexcept
        {
            *this = *this * other;
            return *this;
        }

        // --------------------------------------------------------------------
        // 数学函数
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Min</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] VectorBase Min(const VectorBase& other) const noexcept
        {
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = lanes[i] < other.lanes[i] ? lanes[i] : other.lanes[i];
            }
            return result;
        }

        /// <summary>提供 <c>Max</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] VectorBase Max(const VectorBase& other) const noexcept
        {
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = lanes[i] < other.lanes[i] ? other.lanes[i] : lanes[i];
            }
            return result;
        }

        /// <summary>提供 <c>Abs</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] VectorBase Abs() const noexcept
        {
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                if constexpr (std::is_signed_v<T>)
                {
                    result.lanes[i] = static_cast<T>(lanes[i] < T(0) ? -lanes[i] : lanes[i]);
                }
                else
                {
                    result.lanes[i] = lanes[i];
                }
            }
            return result;
        }

        /// <summary>提供 <c>Sqrt</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] VectorBase Sqrt() const noexcept
        {
            static_assert(std::is_floating_point_v<T>, "Sqrt requires a floating-point vector");
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = static_cast<T>(std::sqrt(static_cast<double>(lanes[i])));
            }
            return result;
        }

        // --------------------------------------------------------------------
        // 比较：返回全 1 / 全 0 的掩码向量（与 SSE 的比较结果一致）
        // --------------------------------------------------------------------
        /// <summary>提供 <c>CompareEqual</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] VectorBase CompareEqual(const VectorBase& other) const noexcept
        {
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = lanes[i] == other.lanes[i] ? AllOnes() : T(0);
            }
            return result;
        }

        /// <summary>提供 <c>CompareLessThan</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] VectorBase CompareLessThan(const VectorBase& other) const noexcept
        {
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = lanes[i] < other.lanes[i] ? AllOnes() : T(0);
            }
            return result;
        }

        /// <summary>提供 <c>CompareGreaterThan</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] VectorBase CompareGreaterThan(const VectorBase& other) const noexcept
        {
            return other.CompareLessThan(*this);
        }

        /// <summary>所有通道都相等</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool EqualsAll(const VectorBase& other) const noexcept
        {
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                if (!(lanes[i] == other.lanes[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>提供 <c>EqualsAny</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool EqualsAny(const VectorBase& other) const noexcept
        {
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                if (lanes[i] == other.lanes[i])
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>按位选择：mask 通道为全 1 时取 a，否则取 b</summary>
        [[nodiscard]] static VectorBase Select(const VectorBase& mask, const VectorBase& a,
                                               const VectorBase& b) noexcept
        {
            VectorBase result;
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                result.lanes[i] = (mask.lanes[i] == AllOnes()) ? a.lanes[i] : b.lanes[i];
            }
            return result;
        }

        // --------------------------------------------------------------------
        // 归约
        // --------------------------------------------------------------------
        /// <summary>提供 <c>HorizontalSum</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T HorizontalSum() const noexcept
        {
            T sum = T(0);
            for (SizeType i = 0; i < LaneCount; ++i)
            {
                sum = static_cast<T>(sum + lanes[i]);
            }
            return sum;
        }

        /// <summary>提供 <c>HorizontalMin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T HorizontalMin() const noexcept
        {
            T value = lanes[0];
            for (SizeType i = 1; i < LaneCount; ++i)
            {
                value = lanes[i] < value ? lanes[i] : value;
            }
            return value;
        }

        /// <summary>提供 <c>HorizontalMax</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T HorizontalMax() const noexcept
        {
            T value = lanes[0];
            for (SizeType i = 1; i < LaneCount; ++i)
            {
                value = lanes[i] < value ? value : lanes[i];
            }
            return value;
        }

        /// <summary>提供 <c>Dot</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Dot(const VectorBase& other) const noexcept
        {
            return (*this * other).HorizontalSum();
        }

        // --------------------------------------------------------------------
        // 与平台原生寄存器的互转（供 Simd 门面里的 intrinsic 路径使用）
        // --------------------------------------------------------------------
#if ASL_SIMD_SSE2
        /// <summary>函数 <c>ToNativeFloat</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] __m128 ToNativeFloat() const noexcept
        {
            __m128 result;
            std::memcpy(&result, lanes, 16);
            return result;
        }

        /// <summary>提供 <c>ToNativeDouble</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] __m128d ToNativeDouble() const noexcept
        {
            __m128d result;
            std::memcpy(&result, lanes, 16);
            return result;
        }

        /// <summary>提供 <c>ToNativeInt</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] __m128i ToNativeInt() const noexcept
        {
            __m128i result;
            std::memcpy(&result, lanes, 16);
            return result;
        }

        /// <summary>从输入构造或解析出 <c>FromNative</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static VectorBase FromNative(__m128 value) noexcept
        {
            VectorBase result;
            std::memcpy(result.lanes, &value, 16);
            return result;
        }

        /// <summary>从输入构造或解析出 <c>FromNative</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static VectorBase FromNative(__m128d value) noexcept
        {
            VectorBase result;
            std::memcpy(result.lanes, &value, 16);
            return result;
        }

        /// <summary>从输入构造或解析出 <c>FromNativeInt</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static VectorBase FromNativeInt(__m128i value) noexcept
        {
            VectorBase result;
            std::memcpy(result.lanes, &value, 16);
            return result;
        }
#endif

    private:
        /// <summary>掩码"真"值：整数取全 1 位模式，浮点取 -1.0（与比较结果的语义一致）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr T AllOnes() noexcept
        {
            if constexpr (std::is_floating_point_v<T>)
            {
                return std::is_same_v<T, float> ? T(-1.0f) : T(-1.0);
            }
            else
            {
                return static_cast<T>(~static_cast<T>(0));
            }
        }

    };

    template <typename T>
    /// <summary>别名 <c>Vector128</c>：等价于声明中的目标类型。</summary>
    using Vector128 = VectorBase<T, 16 / sizeof(T)>;

    template <typename T>
    /// <summary>别名 <c>Vector256</c>：等价于声明中的目标类型。</summary>
    using Vector256 = VectorBase<T, 32 / sizeof(T)>;

#ifdef _MSC_VER
    #pragma warning(pop)
#endif

    // ========================================================================
    //  Simd —— 批量算法门面
    //
    //  说明：这里的 Sum / Dot / Add 都显式使用 SSE intrinsic，并通过 4 路
    //  累加器隐藏加法延迟；尾部元素用标量循环收尾。没有 SSE 的平台自动
    //  退化为纯标量实现，结果一致。
    // ========================================================================
    // ========================================================================
    //  SimdPlatform —— 运行期能力探测入口
    // ========================================================================
    /// <summary>类型 <c>SimdPlatform</c>：职责与用法见下列公开成员。</summary>
    class SimdPlatform
    {
    public:
    /// <summary>首次调用时探测并缓存（同 CpuFeatures 的策略：进程内只算一次）</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static const SimdCapabilities& Capabilities() noexcept
    {
        static const SimdCapabilities caps = []() noexcept
        {
            SimdCapabilities result{};
            result.Sse2 = CpuFeatures::HasSse2();
            result.Sse41 = CpuFeatures::HasSse41();
            result.Sse42 = CpuFeatures::HasSse42();
            result.Avx = CpuFeatures::HasAvx();
            result.Avx2 = CpuFeatures::HasAvx2();
            result.Fma = CpuFeatures::HasFma();
            result.Avx512F = CpuFeatures::HasAvx512F();
            return result;
        }();
        return caps;
    }

    /// <summary>提供 <c>ActiveLevel</c> 相关的功能；具体语义见实现。</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static SimdLevel ActiveLevel() noexcept
    {
        return Capabilities().Level();
    }

#ifdef _MSC_VER
    #pragma warning(push)
    #pragma warning(disable : 4324)   // 结构体因对齐而填充
#endif
    };

    /// <summary>类型 <c>Simd</c>：职责与用法见下列公开成员。</summary>
    class Simd
    {
    private:
#if ASL_SIMD_SSE2
        static float HorizontalSumPs(__m128 value) noexcept
        {
            // 两步折半：4 → 2 → 1
            __m128 shuffled = _mm_shuffle_ps(value, value, _MM_SHUFFLE(1, 0, 3, 2));
            value = _mm_add_ps(value, shuffled);
            shuffled = _mm_shuffle_ps(value, value, _MM_SHUFFLE(2, 3, 0, 1));
            value = _mm_add_ss(value, shuffled);
            return _mm_cvtss_f32(value);
        }

        /// <summary>提供 <c>HorizontalSumPd</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static double HorizontalSumPd(__m128d value) noexcept
        {
            __m128d shuffled = _mm_shuffle_pd(value, value, 1);
            value = _mm_add_pd(value, shuffled);
            return _mm_cvtsd_f64(value);
        }
#endif

    public:
        // --------------------------------------------------------------------
        // 能力
        // --------------------------------------------------------------------
        /// <summary>判断当前对象是否具有 <c>HasSse2</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static bool HasSse2() noexcept { return SimdPlatform::Capabilities().Sse2; }
        /// <summary>判断当前对象是否具有 <c>HasAvx2</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static bool HasAvx2() noexcept { return SimdPlatform::Capabilities().Avx2; }
        /// <summary>判断当前对象是否具有 <c>HasAvx512</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static bool HasAvx512() noexcept { return SimdPlatform::Capabilities().Avx512F; }

        /// <summary>提供 <c>ActiveLevelName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* ActiveLevelName() noexcept
        {
            return SimdLevelExtensions::Name(SimdPlatform::ActiveLevel());
        }

        // --------------------------------------------------------------------
        // 求和
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Sum</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static float Sum(const float* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0)
            {
                return 0.0f;
            }
#if ASL_SIMD_SSE2
            // 4 个独立累加器：乘加链的长度从 count 降到 count/16，
            // 足以让 addps 的 4 周期延迟被完全掩盖。
            __m128 acc0 = _mm_setzero_ps();
            __m128 acc1 = _mm_setzero_ps();
            __m128 acc2 = _mm_setzero_ps();
            __m128 acc3 = _mm_setzero_ps();
            SizeType index = 0;
            for (; index + 16 <= count; index += 16)
            {
                acc0 = _mm_add_ps(acc0, _mm_loadu_ps(data + index));
                acc1 = _mm_add_ps(acc1, _mm_loadu_ps(data + index + 4));
                acc2 = _mm_add_ps(acc2, _mm_loadu_ps(data + index + 8));
                acc3 = _mm_add_ps(acc3, _mm_loadu_ps(data + index + 12));
            }
            acc0 = _mm_add_ps(_mm_add_ps(acc0, acc1), _mm_add_ps(acc2, acc3));
            float total = HorizontalSumPs(acc0);
            for (; index < count; ++index)
            {
                total += data[index];
            }
            return total;
#else
            float total = 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                total += data[i];
            }
            return total;
#endif
        }

        /// <summary>提供 <c>Sum</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static double Sum(const double* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0)
            {
                return 0.0;
            }
#if ASL_SIMD_SSE2
            __m128d acc0 = _mm_setzero_pd();
            __m128d acc1 = _mm_setzero_pd();
            SizeType index = 0;
            for (; index + 4 <= count; index += 4)
            {
                acc0 = _mm_add_pd(acc0, _mm_loadu_pd(data + index));
                acc1 = _mm_add_pd(acc1, _mm_loadu_pd(data + index + 2));
            }
            __m128d acc = _mm_add_pd(acc0, acc1);
            double total = HorizontalSumPd(acc);
            for (; index < count; ++index)
            {
                total += data[index];
            }
            return total;
#else
            double total = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += data[i];
            }
            return total;
#endif
        }

        /// <summary>提供 <c>Sum</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 Sum(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0)
            {
                return 0;
            }
#if ASL_SIMD_SSE2
            __m128i acc0 = _mm_setzero_si128();
            __m128i acc1 = _mm_setzero_si128();
            SizeType index = 0;
            for (; index + 8 <= count; index += 8)
            {
                acc0 = _mm_add_epi32(acc0, _mm_loadu_si128(
                                                reinterpret_cast<const __m128i*>(data + index)));
                acc1 = _mm_add_epi32(acc1, _mm_loadu_si128(
                                                reinterpret_cast<const __m128i*>(data + index + 4)));
            }
            acc0 = _mm_add_epi32(acc0, acc1);
            alignas(16) Int32 partial[4];
            _mm_store_si128(reinterpret_cast<__m128i*>(partial), acc0);
            Int32 total = partial[0] + partial[1] + partial[2] + partial[3];
            for (; index < count; ++index)
            {
                total += data[index];
            }
            return total;
#else
            Int32 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += data[i];
            }
            return total;
#endif
        }

        /// <summary>提供 <c>Sum</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 Sum(const Int64* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0)
            {
                return 0;
            }
#if ASL_SIMD_SSE2
            __m128i acc = _mm_setzero_si128();
            SizeType index = 0;
            for (; index + 2 <= count; index += 2)
            {
                acc = _mm_add_epi64(acc, _mm_loadu_si128(
                                             reinterpret_cast<const __m128i*>(data + index)));
            }
            alignas(16) Int64 partial[2];
            _mm_store_si128(reinterpret_cast<__m128i*>(partial), acc);
            Int64 total = partial[0] + partial[1];
            for (; index < count; ++index)
            {
                total += data[index];
            }
            return total;
#else
            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += data[i];
            }
            return total;
#endif
        }

        // --------------------------------------------------------------------
        // 点积
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Dot</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static float Dot(const float* left, const float* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr || count == 0)
            {
                return 0.0f;
            }
#if ASL_SIMD_SSE2
            __m128 acc0 = _mm_setzero_ps();
            __m128 acc1 = _mm_setzero_ps();
            SizeType index = 0;
            for (; index + 8 <= count; index += 8)
            {
                acc0 = _mm_add_ps(acc0, _mm_mul_ps(_mm_loadu_ps(left + index),
                                                   _mm_loadu_ps(right + index)));
                acc1 = _mm_add_ps(acc1, _mm_mul_ps(_mm_loadu_ps(left + index + 4),
                                                   _mm_loadu_ps(right + index + 4)));
            }
            float total = HorizontalSumPs(_mm_add_ps(acc0, acc1));
            for (; index < count; ++index)
            {
                total += left[index] * right[index];
            }
            return total;
#else
            float total = 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                total += left[i] * right[i];
            }
            return total;
#endif
        }

        // --------------------------------------------------------------------
        // 逐元素批量运算（原地）
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Add(float* destination, const float* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr)
            {
                return;
            }
            SizeType index = 0;
#if ASL_SIMD_SSE2
            for (; index + 4 <= count; index += 4)
            {
                _mm_storeu_ps(destination + index,
                              _mm_add_ps(_mm_loadu_ps(destination + index),
                                         _mm_loadu_ps(source + index)));
            }
#endif
            for (; index < count; ++index)
            {
                destination[index] += source[index];
            }
        }

        /// <summary>提供 <c>Multiply</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Multiply(float* destination, const float* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr)
            {
                return;
            }
            SizeType index = 0;
#if ASL_SIMD_SSE2
            for (; index + 4 <= count; index += 4)
            {
                _mm_storeu_ps(destination + index,
                              _mm_mul_ps(_mm_loadu_ps(destination + index),
                                         _mm_loadu_ps(source + index)));
            }
#endif
            for (; index < count; ++index)
            {
                destination[index] *= source[index];
            }
        }

        /// <summary>AXPY：destination += scale * source（最常见的线性代数内核）</summary>
        /// <param name="scale">其类型与用途由方法签名决定。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Saxpy(float scale, const float* source, float* destination, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr)
            {
                return;
            }
            SizeType index = 0;
#if ASL_SIMD_SSE2
            __m128 factor = _mm_set1_ps(scale);
            for (; index + 4 <= count; index += 4)
            {
                _mm_storeu_ps(destination + index,
                              _mm_add_ps(_mm_loadu_ps(destination + index),
                                         _mm_mul_ps(factor, _mm_loadu_ps(source + index))));
            }
#endif
            for (; index < count; ++index)
            {
                destination[index] += scale * source[index];
            }
        }

        /// <summary>提供 <c>Fill</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Fill(float* destination, SizeType count, float value) noexcept
        {
            if (destination == nullptr)
            {
                return;
            }
            SizeType index = 0;
#if ASL_SIMD_SSE2
            __m128 packed = _mm_set1_ps(value);
            for (; index + 4 <= count; index += 4)
            {
                _mm_storeu_ps(destination + index, packed);
            }
#endif
            for (; index < count; ++index)
            {
                destination[index] = value;
            }
        }

        // --------------------------------------------------------------------
        // 归约
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Min</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static float Min(const float* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0)
            {
                return 0.0f;
            }
            float result = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                result = data[i] < result ? data[i] : result;
            }
            return result;
        }

        /// <summary>提供 <c>Max</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static float Max(const float* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0)
            {
                return 0.0f;
            }
            float result = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                result = result < data[i] ? data[i] : result;
            }
            return result;
        }

        template <typename T>
        /// <summary>提供 <c>Sum</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="vectors">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T Sum(const Vector128<T>* vectors, SizeType count) noexcept
        {
            T total = T(0);
            for (SizeType i = 0; i < count; ++i)
            {
                total = static_cast<T>(total + vectors[i].HorizontalSum());
            }
            return total;
        }
    };
}  // namespace ASL::Runtime
