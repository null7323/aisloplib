#pragma once

// ============================================================================
//  ASL/Mathematics/Fourier.h
//  离散傅里叶变换（DFT / FFT），模板化支持 float / double / long double
//
//  提供内容
//  --------------------------------------------------------------------------
//    * ComplexValue<T>      —— 模板复数（与 Numerics::Complex 的 double 固定
//                              精度版本互补，这里是"一般数字类型"）
//    * Fourier::Dft         —— O(n^2) 直接定义式，作为参考实现/小规模使用
//    * Fourier::Fft         —— 基 2 迭代 Cooley-Tukey，O(n log n)，n 必须是
//                              2 的幂；内部用预计算旋转因子 + 位反转表
//    * Fourier::FftAny      —— Bluestein（chirp-z）算法，任意长度 O(m log m)
//    * Fourier::RealFft     —— 实数输入打包 FFT，工作量约为复数版一半
//    * Fourier::Inverse*    —— 逆变换（共轭旋转因子 + 1/n 缩放）
//    * FftPlan<T>           —— 可复用的计划对象，缓存位反转表与旋转因子；
//                              对同一长度反复变换时应优先使用它
//    * 幅度 / 相位 / 功率谱 / 频率轴、Hann/Hamming/Blackman/Blackman-Harris
//      窗、FFT 卷积、fftshift
//
//  数值约定
//  --------------------------------------------------------------------------
//  1. 正变换用 exp(-2πi·kn/N)（与 .NET / NumPy 的默认约定一致），
//     逆变换用 exp(+2πi·kn/N) 并除以 N，因此 Inverse(Fft(x)) == x。
//  2. 角度统一用 `((j*k) % n)` 约减后再乘 2π/n，避免大 index 时三角函数
//     精度下降；累加仍在 T 上进行。
//  3. 所有函数在长度不合法时抛 Runtime::ArgumentException；
//     `TryXxx` 形式（如 FftInPlace）返回 bool 而不抛。
//  4. 头文件只依赖 <cmath> / <type_traits> / Collections::List，不引入
//     std::complex，便于 MSVC 与 clang 行为一致。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <cmath>
#include <type_traits>

namespace ASL::Mathematics
{
    template <typename T>
    /// <summary>模板化的圆周率（比 3.14159265358979323846 多保留几位，long double 也够用）</summary>
    inline constexpr T FourierPi = static_cast<T>(3.141592653589793238462643383279502884L);

    // ========================================================================
    //  ComplexValue<T>
    // ========================================================================
    /// <summary>
    /// 模板复数，字段布局与 <see cref="ASL::Numerics::Complex"/> 一致
    /// （<c>Real</c> / <c>Imaginary</c>），但标量类型可由调用方指定。
    /// </summary>
    /// <typeparam name="T">标量类型，必须是 float / double / long double。</typeparam>
    /// <remarks>
    /// 与 .NET 的 <c>System.Numerics.Complex</c> 语义一致：正变换使用
    /// <c>exp(-iθ)</c> 约定。这里刻意不依赖 <c>std::complex</c>，
    /// 以保证 MSVC 与 clang 的算术结果逐位一致。
    /// </remarks>
    template <typename T>
    struct ComplexValue
    {
        static_assert(std::is_floating_point<T>::value,
                      "ComplexValue<T> requires a floating-point scalar type.");

        /// <summary>实部。</summary>
        T Real;

        /// <summary>虚部。</summary>
        T Imaginary;

        /// <summary>构造零复数 (0, 0)。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr ComplexValue() noexcept
            : Real(static_cast<T>(0))
            , Imaginary(static_cast<T>(0))
        {}

        /// <summary>用实部与虚部构造。</summary>
        /// <param name="real">实部。</param>
        /// <param name="imaginary">虚部。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr ComplexValue(T real, T imaginary) noexcept
            : Real(real)
            , Imaginary(imaginary)
        {}

        template <typename U, typename = std::enable_if_t<std::is_floating_point<U>::value>>
        /// <summary>从另一种标量精度的复数转换（隐式收窄/放宽由调用方决定）。</summary>
        /// <param name="other">源复数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr explicit ComplexValue(const ComplexValue<U>& other) noexcept
            : Real(static_cast<T>(other.Real))
            , Imaginary(static_cast<T>(other.Imaginary))
        {}

        /// <summary>返回 (0, 0)。</summary>
        /// <returns>零复数。</returns>
        [[nodiscard]] static constexpr ComplexValue Zero() noexcept
        {
            return ComplexValue(static_cast<T>(0), static_cast<T>(0));
        }

        /// <summary>返回 (1, 0)。</summary>
        /// <returns>乘法单位元。</returns>
        [[nodiscard]] static constexpr ComplexValue One() noexcept
        {
            return ComplexValue(static_cast<T>(1), static_cast<T>(0));
        }

        /// <summary>返回 (0, 1)。</summary>
        /// <returns>虚数单位。</returns>
        [[nodiscard]] static constexpr ComplexValue ImaginaryOne() noexcept
        {
            return ComplexValue(static_cast<T>(0), static_cast<T>(1));
        }

        /// <summary>由极坐标构造：<c>magnitude * (cos φ + i sin φ)</c>。</summary>
        /// <param name="magnitude">模长，应为非负。</param>
        /// <param name="phase">相位（弧度）。</param>
        /// <returns>对应的复数。</returns>
        [[nodiscard]] static ComplexValue FromPolar(T magnitude, T phase) noexcept
        {
            return ComplexValue(magnitude * std::cos(phase), magnitude * std::sin(phase));
        }

        /// <summary>计算模长 <c>sqrt(re² + im²)</c>。</summary>
        /// <returns>非负模长。</returns>
        [[nodiscard]] T Magnitude() const noexcept
        {
            return std::sqrt(Real * Real + Imaginary * Imaginary);
        }

        /// <summary>计算相位（弧度，范围 (-π, π]）。</summary>
        /// <returns>相位角。</returns>
        [[nodiscard]] T Phase() const noexcept
        {
            return std::atan2(Imaginary, Real);
        }

        /// <summary>返回共轭复数 <c>(re, -im)</c>。</summary>
        /// <returns>共轭值。</returns>
        [[nodiscard]] constexpr ComplexValue Conjugate() const noexcept
        {
            return ComplexValue(Real, -Imaginary);
        }

        /// <summary>返回相反数 <c>(-re, -im)</c>。</summary>
        /// <returns>相反数。</returns>
        [[nodiscard]] constexpr ComplexValue Negate() const noexcept
        {
            return ComplexValue(-Real, -Imaginary);
        }

        /// <summary>复数加法。</summary>
        /// <param name="other">加数。</param>
        /// <returns>和。</returns>
        [[nodiscard]] constexpr ComplexValue operator+(const ComplexValue& other) const noexcept
        {
            return ComplexValue(Real + other.Real, Imaginary + other.Imaginary);
        }

        /// <summary>复数减法。</summary>
        /// <param name="other">减数。</param>
        /// <returns>差。</returns>
        [[nodiscard]] constexpr ComplexValue operator-(const ComplexValue& other) const noexcept
        {
            return ComplexValue(Real - other.Real, Imaginary - other.Imaginary);
        }

        /// <summary>复数乘法 <c>(a+bi)(c+di) = (ac-bd) + (ad+bc)i</c>。</summary>
        /// <param name="other">乘数。</param>
        /// <returns>积。</returns>
        [[nodiscard]] constexpr ComplexValue operator*(const ComplexValue& other) const noexcept
        {
            return ComplexValue(Real * other.Real - Imaginary * other.Imaginary,
                                Real * other.Imaginary + Imaginary * other.Real);
        }

        /// <summary>复数除法（分母用模平方展开，避免引入额外分支）。</summary>
        /// <param name="other">除数，模长不应为 0。</param>
        /// <returns>商。</returns>
        [[nodiscard]] ComplexValue operator/(const ComplexValue& other) const noexcept
        {
            const T denominator = other.Real * other.Real + other.Imaginary * other.Imaginary;
            return ComplexValue((Real * other.Real + Imaginary * other.Imaginary) / denominator,
                                (Imaginary * other.Real - Real * other.Imaginary) / denominator);
        }

        /// <summary>标量乘法。</summary>
        /// <param name="scalar">标量因子。</param>
        /// <returns>缩放后的复数。</returns>
        [[nodiscard]] constexpr ComplexValue operator*(T scalar) const noexcept
        {
            return ComplexValue(Real * scalar, Imaginary * scalar);
        }

        /// <summary>标量除法。</summary>
        /// <param name="scalar">标量除数，不应为 0。</param>
        /// <returns>缩放后的复数。</returns>
        [[nodiscard]] constexpr ComplexValue operator/(T scalar) const noexcept
        {
            return ComplexValue(Real / scalar, Imaginary / scalar);
        }

        /// <summary>原地累加。</summary>
        /// <param name="other">加数。</param>
        /// <returns>自身引用。</returns>
        ComplexValue& operator+=(const ComplexValue& other) noexcept
        {
            Real += other.Real;
            Imaginary += other.Imaginary;
            return *this;
        }

        /// <summary>原地累减。</summary>
        /// <param name="other">减数。</param>
        /// <returns>自身引用。</returns>
        ComplexValue& operator-=(const ComplexValue& other) noexcept
        {
            Real -= other.Real;
            Imaginary -= other.Imaginary;
            return *this;
        }

        /// <summary>按位相等比较（不做容差）。</summary>
        /// <param name="other">比较对象。</param>
        /// <returns>两个分量都相等时为 true。</returns>
        [[nodiscard]] constexpr bool operator==(const ComplexValue& other) const noexcept
        {
            return Real == other.Real && Imaginary == other.Imaginary;
        }

        /// <summary>按位不等比较。</summary>
        /// <param name="other">比较对象。</param>
        /// <returns>任一分量不等时为 true。</returns>
        [[nodiscard]] constexpr bool operator!=(const ComplexValue& other) const noexcept
        {
            return !(*this == other);
        }
    };

    /// <summary>标量在左的复数乘法，便于写 <c>2.0 * z</c>。</summary>
    /// <param name="scalar">标量因子。</param>
    /// <param name="value">复数。</param>
    /// <returns>缩放后的复数。</returns>
    template <typename T>
    [[nodiscard]] constexpr ComplexValue<T> operator*(T scalar, const ComplexValue<T>& value) noexcept
    {
        return value * scalar;
    }

    // ========================================================================
    //  FftPlan<T> —— 可复用的变换计划
    // ========================================================================
    /// <summary>
    /// 预计算好的基 2 FFT 计划。构造时建立位反转表与旋转因子表，
    /// 之后每次 <see cref="Forward"/> / <see cref="Inverse"/> 只做纯粹的
    /// 蝶形运算，不分配内存、不调用三角函数——对固定长度反复变换（音频分帧、
    /// 卷积、Bluestein 子变换）能明显降低开销。
    /// </summary>
    /// <typeparam name="T">标量类型。</typeparam>
    /// <remarks>
    /// 长度必须是 2 的幂且大于 0；不满足时构造函数抛
    /// <see cref="ASL::Runtime::ArgumentException"/>。
    /// </remarks>
    template <typename T>
    class FftPlan
    {
        static_assert(std::is_floating_point<T>::value,
                      "FftPlan<T> requires a floating-point scalar type.");

    public:
        /// <summary>构造指定长度的计划。</summary>
        /// <param name="size">变换长度，必须是 2 的幂且 &gt; 0。</param>
        /// <exception cref="ASL::Runtime::ArgumentException">
        /// <paramref name="size"/> 为 0 或不是 2 的幂。
        /// </exception>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FftPlan(SizeType size)
            : transformSize(size)
        {
            if (size == 0 || (size & (size - 1)) != 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("FftPlan: size must be a positive power of two."));
            }

            bitReverse.Resize(size);
            const int bits = BitOperations::CountTrailingZeros(size);
            for (SizeType i = 0; i < size; ++i)
            {
                UInt32 reversed = 0;
                for (int bit = 0; bit < bits; ++bit)
                {
                    if ((i >> bit) & 1u) { reversed |= 1u << (bits - 1 - bit); }
                }
                bitReverse[i] = static_cast<SizeType>(reversed);
            }

            // 旋转因子只需要前 n/2 个：exp(-2πi·k/n)
            twiddles.Resize(size / 2);
            const T twoPi = static_cast<T>(2) * FourierPi<T>;
            for (SizeType k = 0; k < size / 2; ++k)
            {
                const T angle = -twoPi * static_cast<T>(k) / static_cast<T>(size);
                twiddles[k] = ComplexValue<T>(std::cos(angle), std::sin(angle));
            }
        }

        /// <summary>变换长度。</summary>
        /// <returns>构造时传入的 2 的幂长度。</returns>
        [[nodiscard]] SizeType SizeValue() const noexcept { return transformSize; }

        /// <summary>原地正变换（<c>exp(-2πi·kn/N)</c> 约定），不缩放。</summary>
        /// <param name="data">长度必须等于 <see cref="SizeValue"/> 的复数数组。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Forward(ComplexValue<T>* data) const noexcept
        {
            TransformImpl<false>(data);
        }

        /// <summary>原地逆变换（<c>exp(+2πi·kn/N)</c> 约定），结果除以 N。</summary>
        /// <param name="data">长度必须等于 <see cref="SizeValue"/> 的复数数组。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Inverse(ComplexValue<T>* data) const noexcept
        {
            TransformImpl<true>(data);
        }

    private:
        /// <summary>提供 <c>Transform</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="inverse">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        /// <summary>
        /// 迭代基 2 蝶形。方向用模板参数给出而不是运行时 bool，
        /// 内层循环因此没有分支，共轭与 1/N 缩放都能被编译器常量化。
        /// </summary>
        template <bool Inverse>
        /// <summary>提供 <c>TransformImpl</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TransformImpl(ComplexValue<T>* data) const noexcept
        {
            const SizeType n = transformSize;

            // 位反转置换
            for (SizeType i = 0; i < n; ++i)
            {
                const SizeType j = bitReverse[i];
                if (i < j)
                {
                    const ComplexValue<T> temporary = data[i];
                    data[i] = data[j];
                    data[j] = temporary;
                }
            }

            // 迭代蝶形：len 为当前合并的块长度
            for (SizeType len = 2; len <= n; len <<= 1)
            {
                const SizeType half = len / 2;
                const SizeType step = n / len;
                for (SizeType base = 0; base < n; base += len)
                {
                    ComplexValue<T>* lower = data + base;
                    ComplexValue<T>* upper = lower + half;
                    for (SizeType j = 0; j < half; ++j)
                    {
                        ComplexValue<T> w = twiddles[j * step];
                        if constexpr (Inverse) { w.Imaginary = -w.Imaginary; }

                        const ComplexValue<T> even = lower[j];
                        const ComplexValue<T> odd = upper[j] * w;
                        lower[j] = even + odd;
                        upper[j] = even - odd;
                    }
                }
            }

            if constexpr (Inverse)
            {
                const T scale = static_cast<T>(1) / static_cast<T>(n);
                for (SizeType i = 0; i < n; ++i) { data[i] = data[i] * scale; }
            }
        }

        /// <summary>保存 <c>transformSize</c> 的状态；类型与取值范围见声明。</summary>
        SizeType transformSize = 0;
        /// <summary>保存 <c>bitReverse</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<SizeType> bitReverse;
        /// <summary>保存 <c>twiddles</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<ComplexValue<T>> twiddles;
    };

    // ========================================================================
    //  Fourier —— 无状态门面
    // ========================================================================
    /// <summary>
    /// 离散傅里叶变换门面。所有方法都是静态的；对固定长度反复变换时，
    /// 请直接使用 <see cref="FftPlan{T}"/> 以避免重复建表。
    /// </summary>
    /// <remarks>
    /// 索引约定：正变换 <c>X[k] = Σ x[j]·exp(-2πi·jk/N)</c>；
    /// 逆变换 <c>x[j] = (1/N)·Σ X[k]·exp(+2πi·jk/N)</c>。
    /// </remarks>
    class Fourier
    {
    public:
        /// <summary>判断是否为 2 的幂（0 返回 false）。</summary>
        /// <param name="value">待判断的长度。</param>
        /// <returns>是 2 的幂时为 true。</returns>
        [[nodiscard]] static bool IsPowerOfTwo(SizeType value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }

        /// <summary>返回不小于 <paramref name="value"/> 的最小 2 的幂。</summary>
        /// <param name="value">下界。</param>
        /// <returns>最小的 2 的幂；<paramref name="value"/> 为 0 时返回 1。</returns>
        /// <exception cref="ASL::Runtime::OverflowException">长度超出可表示范围。</exception>
        [[nodiscard]] static SizeType NextPowerOfTwo(SizeType value)
        {
            if (value <= 1) { return 1; }
            SizeType result = 1;
            while (result < value)
            {
                if (result > (static_cast<SizeType>(-1) >> 1))
                {
                    ASL_THROW(Runtime::OverflowException,
                              String("Fourier::NextPowerOfTwo: length overflow."));
                }
                result <<= 1;
            }
            return result;
        }

        /// <summary>直接按定义式做 O(n²) 离散傅里叶变换（参考实现）。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="input">输入复数序列。</param>
        /// <param name="length">序列长度，必须 &gt; 0。</param>
        /// <returns>长度为 <paramref name="length"/> 的频谱。</returns>
        /// <exception cref="ASL::Runtime::ArgumentException">
        /// <paramref name="input"/> 为空或 <paramref name="length"/> 为 0。
        /// </exception>
        template <typename T>
        [[nodiscard]] static Collections::List<ComplexValue<T>> Dft(
            const ComplexValue<T>* input, SizeType length)
        {
            if (input == nullptr || length == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::Dft: input must not be empty."));
            }

            Collections::List<ComplexValue<T>> output(length);
            const T twoPi = static_cast<T>(2) * FourierPi<T>;
            for (SizeType k = 0; k < length; ++k)
            {
                T realPart = static_cast<T>(0);
                T imaginaryPart = static_cast<T>(0);
                const SizeType step = k % length;
                for (SizeType j = 0; j < length; ++j)
                {
                    // 用 (j*k) % n 约减角度，避免大 index 时精度下降
                    const SizeType index = (j * step) % length;
                    const T angle = -twoPi * static_cast<T>(index) / static_cast<T>(length);
                    const T c = std::cos(angle);
                    const T s = std::sin(angle);
                    realPart += input[j].Real * c - input[j].Imaginary * s;
                    imaginaryPart += input[j].Real * s + input[j].Imaginary * c;
                }
                output[k] = ComplexValue<T>(realPart, imaginaryPart);
            }
            return output;
        }

        template <typename T>
        /// <summary>对实数序列做 O(n²) 直接 DFT，虚部输入按 0 处理。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="input">实输入序列。</param>
        /// <param name="length">序列长度，必须 &gt; 0。</param>
        /// <returns>长度为 <paramref name="length"/> 的频谱。</returns>
        [[nodiscard]] static Collections::List<ComplexValue<T>> Dft(const T* input, SizeType length)
        {
            if (input == nullptr || length == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::Dft: input must not be empty."));
            }
            Collections::List<ComplexValue<T>> converted(length);
            for (SizeType i = 0; i < length; ++i)
            {
                converted[i] = ComplexValue<T>(input[i], static_cast<T>(0));
            }
            return Dft(converted.Data(), length);
        }

        /// <summary>原地基 2 FFT；长度不是 2 的幂时返回 false 且不改动数据。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="data">输入输出缓冲区，长度由 <paramref name="length"/> 指定。</param>
        /// <param name="length">长度，必须是 2 的幂。</param>
        /// <param name="inverse">为 true 时做逆变换（含 1/N 缩放）。</param>
        /// <returns>成功时为 true。</returns>
        template <typename T>
        [[nodiscard]] static bool TryFftInPlace(ComplexValue<T>* data, SizeType length,
                                                bool inverse = false)
        {
            if (data == nullptr || !IsPowerOfTwo(length)) { return false; }
            FftPlan<T> plan(length);
            if (inverse) { plan.Inverse(data); } else { plan.Forward(data); }
            return true;
        }

        template <typename T>
        /// <summary>原地基 2 FFT，长度非法时抛异常。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="data">输入输出缓冲区。</param>
        /// <param name="length">长度，必须是 2 的幂。</param>
        /// <param name="inverse">为 true 时做逆变换。</param>
        /// <exception cref="ASL::Runtime::ArgumentException">长度为 0 或不是 2 的幂。</exception>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void FftInPlace(ComplexValue<T>* data, SizeType length, bool inverse = false)
        {
            if (!TryFftInPlace(data, length, inverse))
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::FftInPlace: length must be a positive power of two."));
            }
        }

        /// <summary>基 2 FFT（复制输入，返回新序列）。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="input">输入复数序列。</param>
        /// <param name="length">长度，必须是 2 的幂。</param>
        /// <returns>频谱。</returns>
        /// <exception cref="ASL::Runtime::ArgumentException">长度非法。</exception>
        template <typename T>
        [[nodiscard]] static Collections::List<ComplexValue<T>> Fft(
            const ComplexValue<T>* input, SizeType length)
        {
            if (input == nullptr || !IsPowerOfTwo(length))
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::Fft: length must be a positive power of two."));
            }
            Collections::List<ComplexValue<T>> output(length);
            for (SizeType i = 0; i < length; ++i) { output[i] = input[i]; }
            FftPlan<T> plan(length);
            plan.Forward(output.Data());
            return output;
        }

        template <typename T>
        /// <summary>对实数序列做基 2 FFT。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="input">实输入序列。</param>
        /// <param name="length">长度，必须是 2 的幂。</param>
        /// <returns>频谱。</returns>
        [[nodiscard]] static Collections::List<ComplexValue<T>> Fft(const T* input, SizeType length)
        {
            if (input == nullptr || !IsPowerOfTwo(length))
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::Fft: length must be a positive power of two."));
            }
            Collections::List<ComplexValue<T>> converted(length);
            for (SizeType i = 0; i < length; ++i)
            {
                converted[i] = ComplexValue<T>(input[i], static_cast<T>(0));
            }
            FftPlan<T> plan(length);
            plan.Forward(converted.Data());
            return converted;
        }

        /// <summary>逆变换（基 2）；长度必须是 2 的幂。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="input">频谱。</param>
        /// <param name="length">长度。</param>
        /// <returns>时域序列，已按 1/N 缩放。</returns>
        template <typename T>
        [[nodiscard]] static Collections::List<ComplexValue<T>> Inverse(
            const ComplexValue<T>* input, SizeType length)
        {
            if (input == nullptr || !IsPowerOfTwo(length))
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::Inverse: length must be a positive power of two."));
            }
            Collections::List<ComplexValue<T>> output(length);
            for (SizeType i = 0; i < length; ++i) { output[i] = input[i]; }
            FftPlan<T> plan(length);
            plan.Inverse(output.Data());
            return output;
        }

        /// <summary>
        /// 任意长度的 FFT（Bluestein / chirp-z 算法），O(m log m)，
        /// 其中 m 是不小于 2N-1 的 2 的幂。质数长度也能用。
        /// </summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="input">输入复数序列。</param>
        /// <param name="length">长度，必须 &gt; 0。</param>
        /// <returns>频谱。</returns>
        /// <exception cref="ASL::Runtime::ArgumentException">输入为空。</exception>
        /// <remarks>
        /// 长度本来就是 2 的幂时直接走 <see cref="Fft"/>，不会多绕一圈。
        /// </remarks>
        template <typename T>
        [[nodiscard]] static Collections::List<ComplexValue<T>> FftAny(
            const ComplexValue<T>* input, SizeType length)
        {
            if (input == nullptr || length == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::FftAny: input must not be empty."));
            }
            if (IsPowerOfTwo(length)) { return Fft(input, length); }

            const SizeType padded = NextPowerOfTwo(length * 2 - 1);
            const SizeType period = length * 2;

            // chirp: w[k] = exp(-iπk²/n)，用 (k² mod 2n) 约减角度
            Collections::List<ComplexValue<T>> chirp(length);
            for (SizeType k = 0; k < length; ++k)
            {
                const SizeType reduced = (k * k) % period;
                const T angle = -FourierPi<T> * static_cast<T>(reduced) / static_cast<T>(length);
                chirp[k] = ComplexValue<T>(std::cos(angle), std::sin(angle));
            }

            Collections::List<ComplexValue<T>> a(padded);
            Collections::List<ComplexValue<T>> b(padded);
            for (SizeType k = 0; k < length; ++k)
            {
                a[k] = input[k] * chirp[k];
                b[k] = chirp[k].Conjugate();
                if (k != 0) { b[padded - k] = chirp[k].Conjugate(); }
            }

            FftPlan<T> plan(padded);
            plan.Forward(a.Data());
            plan.Forward(b.Data());
            for (SizeType i = 0; i < padded; ++i) { a[i] = a[i] * b[i]; }
            plan.Inverse(a.Data());

            Collections::List<ComplexValue<T>> output(length);
            for (SizeType k = 0; k < length; ++k) { output[k] = a[k] * chirp[k]; }
            return output;
        }

        template <typename T>
        /// <summary>对实数序列做任意长度 FFT（内部走 Bluestein）。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="input">实输入序列。</param>
        /// <param name="length">长度，必须 &gt; 0。</param>
        /// <returns>频谱。</returns>
        [[nodiscard]] static Collections::List<ComplexValue<T>> FftAny(const T* input, SizeType length)
        {
            if (input == nullptr || length == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::FftAny: input must not be empty."));
            }
            Collections::List<ComplexValue<T>> converted(length);
            for (SizeType i = 0; i < length; ++i)
            {
                converted[i] = ComplexValue<T>(input[i], static_cast<T>(0));
            }
            return FftAny(converted.Data(), length);
        }

        /// <summary>任意长度逆变换：先共轭 → FftAny → 共轭 → 除以 N。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="input">频谱。</param>
        /// <param name="length">长度，必须 &gt; 0。</param>
        /// <returns>时域序列。</returns>
        template <typename T>
        [[nodiscard]] static Collections::List<ComplexValue<T>> InverseAny(
            const ComplexValue<T>* input, SizeType length)
        {
            if (input == nullptr || length == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::InverseAny: input must not be empty."));
            }
            if (IsPowerOfTwo(length)) { return Inverse(input, length); }

            Collections::List<ComplexValue<T>> conjugated(length);
            for (SizeType i = 0; i < length; ++i) { conjugated[i] = input[i].Conjugate(); }
            Collections::List<ComplexValue<T>> transformed = FftAny(conjugated.Data(), length);
            const T scale = static_cast<T>(1) / static_cast<T>(length);
            for (SizeType i = 0; i < length; ++i)
            {
                transformed[i] = transformed[i].Conjugate() * scale;
            }
            return transformed;
        }

        /// <summary>
        /// 实数输入的 FFT。偶数长度时利用共轭对称性只做 N/2 点复数 FFT，
        /// 返回 N/2+1 个非冗余频点（0..N/2）；奇数长度时退回完整 FFT，
        /// 同样只返回前 N/2+1 个频点。长度必须 ≥ 2。
        /// </summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="input">实输入序列。</param>
        /// <param name="length">长度，必须 ≥ 2。</param>
        /// <returns>长度为 <c>N/2+1</c> 的频谱。</returns>
        /// <exception cref="ASL::Runtime::ArgumentException">长度小于 2。</exception>
        /// <remarks>
        /// 偶数长度是本头文件里对实数信号最省算力的入口：相比把实部塞进复数再
        /// 调用 <see cref="Fft"/>，复杂乘法大约少一半。N/2 不是 2 的幂时会用
        /// Bluestein 完成子变换，因此任意偶数长度都可用。
        /// </remarks>
        template <typename T>
        [[nodiscard]] static Collections::List<ComplexValue<T>> RealFft(
            const T* input, SizeType length)
        {
            if (input == nullptr || length < 2)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::RealFft: length must be >= 2."));
            }

            const SizeType half = length / 2;

            // 奇数长度没有可打包的对称结构，直接做完整变换后取前半段
            if ((length & 1u) != 0)
            {
                Collections::List<ComplexValue<T>> converted(length);
                for (SizeType i = 0; i < length; ++i)
                {
                    converted[i] = ComplexValue<T>(input[i], static_cast<T>(0));
                }
                const auto full = FftAny(converted.Data(), length);
                Collections::List<ComplexValue<T>> truncated(half + 1);
                for (SizeType k = 0; k <= half; ++k) { truncated[k] = full[k]; }
                return truncated;
            }

            Collections::List<ComplexValue<T>> packed(half);
            for (SizeType k = 0; k < half; ++k)
            {
                packed[k] = ComplexValue<T>(input[2 * k], input[2 * k + 1]);
            }

            if (IsPowerOfTwo(half))
            {
                FftPlan<T> plan(half);
                plan.Forward(packed.Data());
            }
            else
            {
                packed = FftAny(packed.Data(), half);
            }

            Collections::List<ComplexValue<T>> output(half + 1);
            const T twoPi = static_cast<T>(2) * FourierPi<T>;

            // 旋转因子按固定步长递推，每 128 点重算一次以抑制误差累积：
            // 这样 N/2 次三角函数降到 N/256 次，后处理从 O(n) 次 trig 变 O(n/256)。
            const T stepAngle = -twoPi / static_cast<T>(length);
            const ComplexValue<T> step(std::cos(stepAngle), std::sin(stepAngle));
            ComplexValue<T> w(static_cast<T>(1), static_cast<T>(0));
            for (SizeType k = 0; k <= half; ++k)
            {
                if ((k & 127u) == 0)
                {
                    const T angle = -twoPi * static_cast<T>(k) / static_cast<T>(length);
                    w = ComplexValue<T>(std::cos(angle), std::sin(angle));
                }

                const SizeType mirror = (half - k) % half;
                const ComplexValue<T> a = packed[k % half];
                const ComplexValue<T> b = packed[mirror].Conjugate();
                const ComplexValue<T> evenPart = (a + b) * static_cast<T>(0.5);
                // O[k] = (a - b) / (2i) = ((a.im - b.im)/2, (b.re - a.re)/2)
                const ComplexValue<T> oddPart =
                    ComplexValue<T>((a.Imaginary - b.Imaginary) * static_cast<T>(0.5),
                                    (b.Real - a.Real) * static_cast<T>(0.5));
                output[k] = evenPart + w * oddPart;
                w = w * step;
            }
            return output;
        }

        /// <summary>取频谱的模长序列。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="spectrum">频谱。</param>
        /// <param name="length">频谱长度。</param>
        /// <returns>模长序列。</returns>
        template <typename T>
        [[nodiscard]] static Collections::List<T> Magnitude(
            const ComplexValue<T>* spectrum, SizeType length)
        {
            if (spectrum == nullptr || length == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::Magnitude: spectrum must not be empty."));
            }
            Collections::List<T> result(length);
            for (SizeType i = 0; i < length; ++i) { result[i] = spectrum[i].Magnitude(); }
            return result;
        }

        /// <summary>取频谱的相位序列（弧度）。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="spectrum">频谱。</param>
        /// <param name="length">频谱长度。</param>
        /// <returns>相位序列。</returns>
        template <typename T>
        [[nodiscard]] static Collections::List<T> Phase(
            const ComplexValue<T>* spectrum, SizeType length)
        {
            if (spectrum == nullptr || length == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::Phase: spectrum must not be empty."));
            }
            Collections::List<T> result(length);
            for (SizeType i = 0; i < length; ++i) { result[i] = spectrum[i].Phase(); }
            return result;
        }

        /// <summary>取功率谱 <c>|X[k]|²</c>。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="spectrum">频谱。</param>
        /// <param name="length">频谱长度。</param>
        /// <returns>功率序列。</returns>
        template <typename T>
        [[nodiscard]] static Collections::List<T> PowerSpectrum(
            const ComplexValue<T>* spectrum, SizeType length)
        {
            if (spectrum == nullptr || length == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::PowerSpectrum: spectrum must not be empty."));
            }
            Collections::List<T> result(length);
            for (SizeType i = 0; i < length; ++i)
            {
                result[i] = spectrum[i].Real * spectrum[i].Real
                          + spectrum[i].Imaginary * spectrum[i].Imaginary;
            }
            return result;
        }

        template <typename T>
        /// <summary>
        /// 生成频率轴（周期的每单位）。返回 N/2+1 个点，对应
        /// <see cref="RealFft"/> 的输出。
        /// </summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="length">采样点数 N。</param>
        /// <param name="sampleRate">采样率（Hz 或任意单位）。</param>
        /// <returns>长度为 N/2+1 的频率序列。</returns>
        [[nodiscard]] static Collections::List<T> Frequencies(SizeType length, T sampleRate)
        {
            if (length == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::Frequencies: length must be positive."));
            }
            Collections::List<T> result(length / 2 + 1);
            for (SizeType k = 0; k <= length / 2; ++k)
            {
                result[k] = sampleRate * static_cast<T>(k) / static_cast<T>(length);
            }
            return result;
        }

        template <typename T>
        /// <summary>Hann 窗（升余弦），两端为 0。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="length">窗长。</param>
        /// <returns>窗系数序列。</returns>
        [[nodiscard]] static Collections::List<T> HannWindow(SizeType length)
        {
            return CosineWindow(length, static_cast<T>(0.5), static_cast<T>(0.5), static_cast<T>(0));
        }

        template <typename T>
        /// <summary>Hamming 窗。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="length">窗长。</param>
        /// <returns>窗系数序列。</returns>
        [[nodiscard]] static Collections::List<T> HammingWindow(SizeType length)
        {
            return CosineWindow(length, static_cast<T>(0.54), static_cast<T>(0.46), static_cast<T>(0));
        }

        template <typename T>
        /// <summary>Blackman 窗。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="length">窗长。</param>
        /// <returns>窗系数序列。</returns>
        [[nodiscard]] static Collections::List<T> BlackmanWindow(SizeType length)
        {
            return CosineWindow(length, static_cast<T>(0.42), static_cast<T>(0.5), static_cast<T>(0.08));
        }

        template <typename T>
        /// <summary>Blackman-Harris 4 项窗（旁瓣更低，主瓣更宽）。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="length">窗长。</param>
        /// <returns>窗系数序列。</returns>
        [[nodiscard]] static Collections::List<T> BlackmanHarrisWindow(SizeType length)
        {
            if (length == 0) { return Collections::List<T>(); }
            if (length == 1)
            {
                Collections::List<T> single(1);
                single[0] = static_cast<T>(1);
                return single;
            }
            Collections::List<T> result(length);
            const T twoPi = static_cast<T>(2) * FourierPi<T>;
            const T denominator = static_cast<T>(length - 1);
            for (SizeType i = 0; i < length; ++i)
            {
                const T x = twoPi * static_cast<T>(i) / denominator;
                result[i] = static_cast<T>(0.35875)
                          - static_cast<T>(0.48829) * std::cos(x)
                          + static_cast<T>(0.14128) * std::cos(static_cast<T>(2) * x)
                          - static_cast<T>(0.01168) * std::cos(static_cast<T>(3) * x);
            }
            return result;
        }

        template <typename T>
        /// <summary>矩形窗（全 1），保留它是为了让窗函数接口完整。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="length">窗长。</param>
        /// <returns>全 1 序列。</returns>
        [[nodiscard]] static Collections::List<T> RectangularWindow(SizeType length)
        {
            Collections::List<T> result(length);
            for (SizeType i = 0; i < length; ++i) { result[i] = static_cast<T>(1); }
            return result;
        }

        template <typename T>
        /// <summary>把零频分量搬到中心（等价于 <c>fftshift</c>），原地旋转 N/2。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="data">待旋转的序列。</param>
        /// <param name="length">长度。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Shift(ComplexValue<T>* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 2) { return; }
            const SizeType half = length / 2;
            for (SizeType i = 0; i < half; ++i)
            {
                const ComplexValue<T> temporary = data[i];
                data[i] = data[i + half];
                data[i + half] = temporary;
            }
        }

        /// <summary>线性卷积，用 FFT 实现（零填充到不小于 na+nb-1 的 2 的幂）。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="left">第一个序列。</param>
        /// <param name="leftLength">第一个序列长度。</param>
        /// <param name="right">第二个序列。</param>
        /// <param name="rightLength">第二个序列长度。</param>
        /// <returns>长度为 <c>na+nb-1</c> 的卷积结果。</returns>
        /// <exception cref="ASL::Runtime::ArgumentException">任一序列为空。</exception>
        template <typename T>
        [[nodiscard]] static Collections::List<T> Convolve(
            const T* left, SizeType leftLength, const T* right, SizeType rightLength)
        {
            if (left == nullptr || right == nullptr || leftLength == 0 || rightLength == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Fourier::Convolve: inputs must not be empty."));
            }
            const SizeType resultLength = leftLength + rightLength - 1;
            const SizeType padded = NextPowerOfTwo(resultLength);

            // 把两个实序列打包成 z[i] = a[i] + i·b[i]，只做**一次**正变换：
            //   Z = A + i·B  =>  A = (Z[k] + conj(Z[-k]))/2,
            //                    B = (Z[k] - conj(Z[-k]))/(2i)
            // 相比「两次正变换 + 一次逆变换」，FFT 次数从 3 次降到 2 次。
            Collections::List<ComplexValue<T>> packed(padded);
            for (SizeType i = 0; i < padded; ++i)
            {
                const T realPart = i < leftLength ? left[i] : static_cast<T>(0);
                const T imaginaryPart = i < rightLength ? right[i] : static_cast<T>(0);
                packed[i] = ComplexValue<T>(realPart, imaginaryPart);
            }

            FftPlan<T> plan(padded);
            plan.Forward(packed.Data());

            Collections::List<ComplexValue<T>> product(padded);
            for (SizeType k = 0; k < padded; ++k)
            {
                const SizeType mirror = (padded - k) % padded;
                const ComplexValue<T> forwardValue = packed[k];
                const ComplexValue<T> backwardValue = packed[mirror].Conjugate();
                const ComplexValue<T> a = (forwardValue + backwardValue) * static_cast<T>(0.5);
                const ComplexValue<T> b =
                    ComplexValue<T>((forwardValue.Imaginary - backwardValue.Imaginary)
                                        * static_cast<T>(0.5),
                                    (backwardValue.Real - forwardValue.Real)
                                        * static_cast<T>(0.5));
                product[k] = a * b;
            }

            plan.Inverse(product.Data());

            Collections::List<T> output(resultLength);
            for (SizeType i = 0; i < resultLength; ++i) { output[i] = product[i].Real; }
            return output;
        }

    private:
        template <typename T>
        /// <summary>通用余弦窗：<c>a0 - a1·cos(2πi/(N-1)) + a2·cos(4πi/(N-1))</c>。</summary>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="a0">其类型与用途由方法签名决定。</param>
        /// <param name="a1">其类型与用途由方法签名决定。</param>
        /// <param name="a2">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<T> CosineWindow(SizeType length, T a0, T a1, T a2)
        {
            if (length == 0) { return Collections::List<T>(); }
            if (length == 1)
            {
                Collections::List<T> single(1);
                single[0] = static_cast<T>(1);
                return single;
            }
            Collections::List<T> result(length);
            const T twoPi = static_cast<T>(2) * FourierPi<T>;
            const T denominator = static_cast<T>(length - 1);
            for (SizeType i = 0; i < length; ++i)
            {
                const T x = twoPi * static_cast<T>(i) / denominator;
                result[i] = a0 - a1 * std::cos(x) + a2 * std::cos(static_cast<T>(2) * x);
            }
            return result;
        }
    };
}  // namespace ASL::Mathematics

namespace ASL
{
    /// <summary>别名 <c>Mathematics::ComplexValue</c>：等价于声明中的目标类型。</summary>
    using Mathematics::ComplexValue;
    /// <summary>别名 <c>Mathematics::FftPlan</c>：等价于声明中的目标类型。</summary>
    using Mathematics::FftPlan;
    /// <summary>别名 <c>Mathematics::Fourier</c>：等价于声明中的目标类型。</summary>
    using Mathematics::Fourier;
}  // namespace ASL
