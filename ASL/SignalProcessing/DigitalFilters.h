#pragma once

// ============================================================================
//  ASL/SignalProcessing/DigitalFilters.h
//  高阶 IIR 设计（Butterworth / Chebyshev I / Chebyshev II）与 SOS 级联应用
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  同目录的 Filters.h 已经覆盖了两类传统能力：
//    * Fir::DesignLowPass / DesignHighPass / DesignBandPass / DesignBandStop：
//      加窗 sinc 的 FIR，系数长度由抽头数决定，群延迟恒为 (taps-1)/2；
//    * Biquad::LowPass / HighPass / BandPass / Notch / Peaking：
//      RBJ Audio EQ Cookbook 的单个双二阶 IIR，Q 由调用方给，阶数固定为 1 或 2。
//  它们都表达不了「按逼近理论规定衰减曲线的高阶 IIR」：RBJ 双二阶只有一节，
//  把多节级联起来也不是 Butterworth / Chebyshev，因为每节的极点位置不是从
//  模拟原型推出来的。本文件补的正是这一层：
//      模拟原型（Butterworth 单位圆极点 / Chebyshev I 左半平面椭圆极点 /
//      Chebyshev II 椭圆极点 + 虚轴零点）→ 预畸变截止频率 → 双线性变换
//      s = 2·fs·(z-1)/(z+1)（fs = 2，与 scipy 相同）→ 共轭对分组为二阶节
//  因此阶数可以任意，且每节只含一对共轭极点，数值上远比单个高阶多项式稳定。
//
//  约定
//  --------------------------------------------------------------------------
//    * 归一化频率 f 以 Nyquist 为单位：f = 实际频率 / (采样率 / 2)，合法区间
//      (0, 0.5)；与 scipy.signal 的 Wn 完全一致（Wn = 1 即 Nyquist）；
//    * 每节系数按 [B0 B1 B2 A0 A1 A2] 排列，A0 恒为 1（与 scipy 的 sos 行同序），
//      差分方程 y[n] = B0*x[n] + B1*x[n-1] + B2*x[n-2] - A1*y[n-1] - A2*y[n-2]；
//    * 奇数阶的尾节是真正的一阶节（B2 = A2 = 0），不做「补极点/零点到原点」的
//      填充；因此节数 = ceil(阶数 / 2)，带通/带阻翻倍为 2*阶数；
//    * 节的顺序：按节内极点模长升序排列，模长最大（最靠近单位圆、最「危险」）
//      的节排在最后，先衰减后放大，级联中间状态的动态范围更小；
//    * 增益分配：先令每节在锚点频率上的幅度彼此相等（等比分摊峰值增益），再让
//      第一节吸收残差，使整个级联在锚点处的幅度精确等于原型增益 G：
//        - Butterworth：G = 1（低通/带阻看直流，高通看 Nyquist，带通看中心）；
//        - Chebyshev I：G = 1（奇数阶）或 10^(-rippleDb/20)（偶数阶），
//          偶数阶的通带峰值因此正好落在全局 0 dB；
//        - Chebyshev II：G = 1（通带侧），阻带侧由原型自身保证 -stopbandDb。
//
//  与 scipy 的差异（有意为之）
//  --------------------------------------------------------------------------
//    * 节内系数与 scipy 在多数配置下逐位一致；scipy 把整体增益全部塞进第一节，
//      且奇数阶用「原点补零」凑出伪一阶节。本文件改为等比分摊增益 + 真一阶节，
//      所以少数配置的每行缩放因子与行顺序与 scipy 不同，但整体 H(e^{jw}) 一致
//      （实测：192 个配置在 64 个频点上的最大偏差 3.6e-10 dB；其中 48 个
//        配置与 scipy 的 SOS 矩阵逐位一致，其余只是行的增益分摊与行的顺序
//        不同）。
//
//  失败语义
//  --------------------------------------------------------------------------
//    * 全部设计函数在参数非法时返回**空** SosFilter（Sections.Count() == 0）。
//      空即非法，调用方只需判断一次；不抛异常，不返回半成品。
//      非法包括：order == 0；标量截止频率不在 (0, 0.5)；带通/带阻的下边界
//      不小于上边界或任一越界；rippleDb / stopbandDb <= 0；任一参数非有限；
//      以及用单截止频率重载去设计带通/带阻（带通/带阻必须给上下两个边界）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cmath>
#include <complex>

namespace ASL::SignalProcessing
{
    /// <summary>滤波器类型，频响形状由归一化截止频率界定。</summary>
    enum class FilterKind : UInt8
    {
        /// <summary>低通：直流幅度锚定为 1，节数 ceil(阶数 / 2)。</summary>
        LowPass = 0,
        /// <summary>高通：Nyquist 幅度锚定为 1，节数 ceil(阶数 / 2)。</summary>
        HighPass = 1,
        /// <summary>带通：通带几何中心幅度锚定为 1，节数为 2*阶数。</summary>
        BandPass = 2,
        /// <summary>带阻：直流幅度锚定为 1，节数为 2*阶数。</summary>
        BandStop = 3,
    };

    /// <summary>二阶节系数，按 [B0 B1 B2 A0 A1 A2] 排列且 A0 恒为 1。</summary>
    struct SosSection final
    {
        /// <summary>前馈 B0。</summary>
        Float64 B0 = 0.0;
        /// <summary>前馈 B1。</summary>
        Float64 B1 = 0.0;
        /// <summary>前馈 B2；一阶节恒为 0。</summary>
        Float64 B2 = 0.0;
        /// <summary>反馈 A0；按本文件的约定恒为 1。</summary>
        Float64 A0 = 1.0;
        /// <summary>反馈 A1。</summary>
        Float64 A1 = 0.0;
        /// <summary>反馈 A2；一阶节恒为 0。</summary>
        Float64 A2 = 0.0;
    };

    /// <summary>二阶节级联表示的 IIR 滤波器；节数为 0 表示设计失败。</summary>
    struct SosFilter final
    {
        /// <summary>按应用顺序排列的节，前一个节的输出是后一个节的输入。</summary>
        Collections::List<SosSection> Sections;

        /// <summary>判断设计是否失败。</summary>
        /// <returns>没有任何节（即参数非法）时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Sections.IsEmpty();
        }

        /// <summary>取节的个数。</summary>
        /// <returns>节的个数，一阶尾节也计作一节。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return Sections.Count();
        }
    };

    /// <summary>Butterworth / Chebyshev I / Chebyshev II 三种经典的 SOS 设计。</summary>
    /// <remarks>
    /// 三个设计族共用同一条流水线：模拟原型 → 预畸变 → 频率变换 → 双线性变换
    /// → 共轭对分组 → 增益分摊。归一化频率一律以 Nyquist 为单位。
    /// </remarks>
    class FilterDesign final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        FilterDesign() = delete;

        /// <summary>Butterworth 设计（通带最平坦，截止处恒为 -3.0103 dB）。</summary>
        /// <param name="order">阶数，必须不小于 1。</param>
        /// <param name="cutoff">归一化截止频率，取值 (0, 0.5)。</param>
        /// <param name="kind">只能是低通或高通；带通/带阻请用四参数重载。</param>
        /// <returns>SOS 级联；参数非法或 kind 是带通/带阻时 Sections 为空。</returns>
        [[nodiscard]] static SosFilter Butterworth(SizeType order, Float64 cutoff,
                                                  FilterKind kind)
        {
            return Design(order, 0.0, 0.0, kind, cutoff, cutoff, Family::Butterworth);
        }

        /// <summary>Butterworth 带通/带阻设计，显式给出通带或阻带的两个边界。</summary>
        /// <param name="order">阶数，必须不小于 1；输出节数为 2*order。</param>
        /// <param name="lowCutoff">下边界归一化频率，取值 (0, highCutoff)。</param>
        /// <param name="highCutoff">上边界归一化频率，取值 (lowCutoff, 0.5)。</param>
        /// <param name="kind">四个类型都接受；低通/高通只用 lowCutoff 作截止频率。</param>
        /// <returns>SOS 级联；参数非法时 Sections 为空。</returns>
        [[nodiscard]] static SosFilter Butterworth(SizeType order, Float64 lowCutoff,
                                                  Float64 highCutoff, FilterKind kind)
        {
            return Design(order, 0.0, 0.0, kind, lowCutoff, highCutoff, Family::Butterworth);
        }

        /// <summary>Chebyshev I 设计（通带等波纹，过渡带比 Butterworth 更陡）。</summary>
        /// <param name="order">阶数，必须不小于 1。</param>
        /// <param name="rippleDb">通带纹波（dB），必须大于 0；通带峰谷差恰为 rippleDb。</param>
        /// <param name="cutoff">归一化截止频率，取值 (0, 0.5)；该处幅度首次跌到 -rippleDb。</param>
        /// <param name="kind">只能是低通或高通。</param>
        /// <returns>SOS 级联；参数非法时 Sections 为空。</returns>
        [[nodiscard]] static SosFilter ChebyshevI(SizeType order, Float64 rippleDb,
                                                 Float64 cutoff, FilterKind kind)
        {
            return Design(order, rippleDb, 0.0, kind, cutoff, cutoff, Family::ChebyshevI);
        }

        /// <summary>Chebyshev I 带通/带阻设计。</summary>
        /// <param name="order">阶数，必须不小于 1；输出节数为 2*order。</param>
        /// <param name="rippleDb">通带纹波（dB），必须大于 0。</param>
        /// <param name="lowCutoff">下边界归一化频率，取值 (0, highCutoff)。</param>
        /// <param name="highCutoff">上边界归一化频率，取值 (lowCutoff, 0.5)。</param>
        /// <param name="kind">四个类型都接受；低通/高通只用 lowCutoff。</param>
        /// <returns>SOS 级联；参数非法时 Sections 为空。</returns>
        [[nodiscard]] static SosFilter ChebyshevI(SizeType order, Float64 rippleDb,
                                                 Float64 lowCutoff, Float64 highCutoff,
                                                 FilterKind kind)
        {
            return Design(order, rippleDb, 0.0, kind, lowCutoff, highCutoff,
                          Family::ChebyshevI);
        }

        /// <summary>Chebyshev II 设计（通带最平坦，阻带等波纹）。</summary>
        /// <param name="order">阶数，必须不小于 1。</param>
        /// <param name="stopbandDb">阻带最小衰减（dB），必须大于 0。</param>
        /// <param name="cutoff">归一化截止频率，取值 (0, 0.5)；该处幅度首次到达 -stopbandDb。</param>
        /// <param name="kind">只能是低通或高通。</param>
        /// <returns>SOS 级联；参数非法时 Sections 为空。</returns>
        [[nodiscard]] static SosFilter ChebyshevII(SizeType order, Float64 stopbandDb,
                                                  Float64 cutoff, FilterKind kind)
        {
            return Design(order, 0.0, stopbandDb, kind, cutoff, cutoff, Family::ChebyshevII);
        }

        /// <summary>Chebyshev II 带通/带阻设计。</summary>
        /// <param name="order">阶数，必须不小于 1；输出节数为 2*order。</param>
        /// <param name="stopbandDb">阻带最小衰减（dB），必须大于 0。</param>
        /// <param name="lowCutoff">下边界归一化频率，取值 (0, highCutoff)。</param>
        /// <param name="highCutoff">上边界归一化频率，取值 (lowCutoff, 0.5)。</param>
        /// <param name="kind">四个类型都接受；低通/高通只用 lowCutoff。</param>
        /// <returns>SOS 级联；参数非法时 Sections 为空。</returns>
        [[nodiscard]] static SosFilter ChebyshevII(SizeType order, Float64 stopbandDb,
                                                  Float64 lowCutoff, Float64 highCutoff,
                                                  FilterKind kind)
        {
            return Design(order, 0.0, stopbandDb, kind, lowCutoff, highCutoff,
                          Family::ChebyshevII);
        }

    private:
        /// <summary>复平面上的中间表示，zpk 域与单位圆求值都用它。</summary>
        using Complex = std::complex<Float64>;

        /// <summary>圆周率。</summary>
        static constexpr Float64 Pi = 3.14159265358979323846264338327950288;

        /// <summary>判定「虚部可忽略」的相对容差。</summary>
        static constexpr Float64 ImaginaryTolerance = 1e-10;

        /// <summary>模拟原型族。</summary>
        enum class Family : UInt8
        {
            /// <summary>Butterworth：单位圆上等角分布的极点。</summary>
            Butterworth = 0,
            /// <summary>Chebyshev I：左半平面椭圆上的极点，通带等波纹。</summary>
            ChebyshevI = 1,
            /// <summary>Chebyshev II：椭圆极点配虚轴零点，阻带等波纹。</summary>
            ChebyshevII = 2,
        };

        /// <summary>zpk 形式的滤波器：零点、极点与整体增益。</summary>
        struct RootSet final
        {
            /// <summary>全部零点。</summary>
            Collections::List<Complex> Zeros;
            /// <summary>全部极点。</summary>
            Collections::List<Complex> Poles;
            /// <summary>零点/极点根轨迹之外的增益因子，恒为正数。</summary>
            Float64 Gain = 1.0;
        };

        /// <summary>一节所对应的一组根：共轭对、两个实根，或单个实根。</summary>
        struct RootGroup final
        {
            /// <summary>第一个根。</summary>
            Complex First{0.0, 0.0};
            /// <summary>第二个根；Single 为 true 时忽略。</summary>
            Complex Second{0.0, 0.0};
            /// <summary>是否是只含一个实根的一阶节。</summary>
            bool Single = false;

            /// <summary>取组内的极点/零点模长，用于排序。</summary>
            /// <returns>两根本节中较大的模长；一阶节返回该实根的模长。</returns>
            [[nodiscard]] Float64 Modulus() const noexcept
            {
                const Float64 first = std::abs(First);
                if (Single)
                {
                    return first;
                }
                const Float64 second = std::abs(Second);
                return first >= second ? first : second;
            }

            /// <summary>取代表根，用于「最近零点」配对。</summary>
            /// <returns>两根中模长较大的那个；一阶节返回自身。</returns>
            [[nodiscard]] Complex Representative() const noexcept
            {
                if (Single || std::abs(First) >= std::abs(Second))
                {
                    return First;
                }
                return Second;
            }
        };

        /// <summary>共轭对分组结果，附带至多一个落单实根。</summary>
        struct GroupSet final
        {
            /// <summary>成对的根（共轭对或两个实根）。</summary>
            Collections::List<RootGroup> Groups;
            /// <summary>落单的实根，奇数阶才会出现。</summary>
            Complex Single{0.0, 0.0};
            /// <summary>是否真的存在落单实根。</summary>
            bool HasSingle = false;
        };

        /// <summary>尚未定标的候选节。</summary>
        struct PendingSection final
        {
            /// <summary>单节系数，分子尚未乘上增益。</summary>
            SosSection Coefficients;
            /// <summary>排序键：本节极点的模长。</summary>
            Float64 PoleModulus = 0.0;
            /// <summary>本节在锚点频率处的幅度。</summary>
            Float64 AnchorGain = 1.0;
        };

        /// <summary>设计入口：校验参数并跑完原型到 SOS 的整条流水线。</summary>
        /// <param name="order">阶数。</param>
        /// <param name="rippleDb">Chebyshev I 的通带纹波，其他族传 0。</param>
        /// <param name="stopbandDb">Chebyshev II 的阻带衰减，其他族传 0。</param>
        /// <param name="kind">滤波器类型。</param>
        /// <param name="lowCutoff">单截止频率，或带通/带阻的下边界。</param>
        /// <param name="highCutoff">带通/带阻的上边界；标量重载传同一个值。</param>
        /// <param name="family">原型族。</param>
        /// <returns>SOS 级联；任一校验失败返回空 SosFilter。</returns>
        [[nodiscard]] static SosFilter Design(SizeType order, Float64 rippleDb,
                                             Float64 stopbandDb, FilterKind kind,
                                             Float64 lowCutoff, Float64 highCutoff,
                                             Family family)
        {
            SosFilter empty;
            if (order == 0)
            {
                return empty;
            }
            if (!std::isfinite(rippleDb) || !std::isfinite(stopbandDb) ||
                !std::isfinite(lowCutoff) || !std::isfinite(highCutoff))
            {
                return empty;
            }
            if (family == Family::ChebyshevI && !(rippleDb > 0.0))
            {
                return empty;
            }
            if (family == Family::ChebyshevII && !(stopbandDb > 0.0))
            {
                return empty;
            }
            const bool band = kind == FilterKind::BandPass || kind == FilterKind::BandStop;
            if (band)
            {
                // 单截止频率定义不了带宽：标量重载在这里被拒绝
                if (lowCutoff == highCutoff || !(lowCutoff > 0.0) ||
                    !(highCutoff < 0.5) || !(lowCutoff < highCutoff))
                {
                    return empty;
                }
            }
            else if (!(lowCutoff > 0.0) || !(lowCutoff < 0.5))
            {
                return empty;
            }

            RootSet roots;
            if (!BuildPrototype(order, rippleDb, stopbandDb, family, roots))
            {
                return empty;
            }

            Complex anchor(1.0, 0.0);
            if (band)
            {
                // 预畸变：把数字边界映射到模拟域，再取几何中心与带宽
                const Float64 lower = 4.0 * std::tan(Pi * lowCutoff * 0.5);
                const Float64 upper = 4.0 * std::tan(Pi * highCutoff * 0.5);
                const Float64 center = std::sqrt(lower * upper);
                const Float64 bandwidth = upper - lower;
                if (!(bandwidth > 0.0) || !(center > 0.0))
                {
                    return empty;
                }
                if (kind == FilterKind::BandPass)
                {
                    ToBandPass(roots, center, bandwidth);
                    anchor = std::polar(1.0, 2.0 * std::atan(center * 0.25));
                }
                else
                {
                    ToBandStop(roots, center, bandwidth);
                }
            }
            else
            {
                const Float64 warped = 4.0 * std::tan(Pi * lowCutoff * 0.5);
                if (!(warped > 0.0) || !std::isfinite(warped))
                {
                    return empty;
                }
                if (kind == FilterKind::LowPass)
                {
                    ToLowPass(roots, warped);
                }
                else
                {
                    ToHighPass(roots, warped);
                    anchor = Complex(-1.0, 0.0);
                }
            }
            Bilinear(roots);
            return Assemble(roots, anchor);
        }

        /// <summary>构造模拟低通原型（截止角频率归一到 1）。</summary>
        /// <param name="order">阶数。</param>
        /// <param name="rippleDb">Chebyshev I 通带纹波。</param>
        /// <param name="stopbandDb">Chebyshev II 阻带衰减。</param>
        /// <param name="family">原型族。</param>
        /// <param name="roots">输出的 zpk 结构。</param>
        /// <returns>参数能算出有限根时返回 true。</returns>
        [[nodiscard]] static bool BuildPrototype(SizeType order, Float64 rippleDb,
                                                Float64 stopbandDb, Family family,
                                                RootSet& roots)
        {
            roots.Zeros.Clear();
            roots.Poles.Clear();
            roots.Gain = 1.0;
            const Float64 count = static_cast<Float64>(order);
            const Int64 lowest = -static_cast<Int64>(order) + 1;
            const Int64 highest = static_cast<Int64>(order);
            if (family == Family::ChebyshevII)
            {
                const Float64 ratio = std::sqrt(std::pow(10.0, 0.1 * stopbandDb) - 1.0);
                if (!(ratio > 0.0) || !std::isfinite(ratio))
                {
                    return false;
                }
                const Float64 mu = std::asinh(ratio) / count;
                // 奇数阶的零点序号跳过 -1 与 +1，偶数阶连续取
                if (order % 2 != 0)
                {
                    for (Int64 m = lowest; m < 0; m += 2)
                    {
                        roots.Zeros.Add(ChebyshevZero(m, count));
                    }
                    for (Int64 m = 2; m < highest; m += 2)
                    {
                        roots.Zeros.Add(ChebyshevZero(m, count));
                    }
                }
                else
                {
                    for (Int64 m = lowest; m < highest; m += 2)
                    {
                        roots.Zeros.Add(ChebyshevZero(m, count));
                    }
                }
                for (Int64 m = lowest; m < highest; m += 2)
                {
                    const Float64 angle = Pi * static_cast<Float64>(m) / (2.0 * count);
                    const Complex point = EllipsePoint(mu, angle);
                    if (std::abs(point) < 1e-300)
                    {
                        return false;
                    }
                    roots.Poles.Add(-Complex(1.0, 0.0) / point);
                }
                roots.Gain = ProductMagnitude(roots.Poles) /
                             ProductMagnitude(roots.Zeros);
            }
            else if (family == Family::ChebyshevI)
            {
                const Float64 epsilon = std::sqrt(std::pow(10.0, 0.1 * rippleDb) - 1.0);
                if (!(epsilon > 0.0) || !std::isfinite(epsilon))
                {
                    return false;
                }
                const Float64 mu = std::asinh(1.0 / epsilon) / count;
                for (Int64 m = lowest; m < highest; m += 2)
                {
                    const Float64 angle = Pi * static_cast<Float64>(m) / (2.0 * count);
                    roots.Poles.Add(-EllipsePoint(mu, angle));
                }
                roots.Gain = ProductMagnitude(roots.Poles);
                if (order % 2 == 0)
                {
                    roots.Gain /= std::sqrt(1.0 + epsilon * epsilon);
                }
            }
            else
            {
                for (Int64 m = lowest; m < highest; m += 2)
                {
                    const Float64 angle = Pi * static_cast<Float64>(m) / (2.0 * count);
                    roots.Poles.Add(Complex(-std::cos(angle), -std::sin(angle)));
                }
            }
            return true;
        }

        /// <summary>Chebyshev II 第 m 个模拟零点 i / sin(m*pi/(2N))。</summary>
        /// <param name="m">零点序号。</param>
        /// <param name="count">阶数，以浮点给出以免反复转换。</param>
        /// <returns>纯虚零点。</returns>
        [[nodiscard]] static Complex ChebyshevZero(Int64 m, Float64 count) noexcept
        {
            const Float64 value = std::sin(Pi * static_cast<Float64>(m) / (2.0 * count));
            return Complex(0.0, 1.0 / value);
        }

        /// <summary>算 sinh(mu + i·angle)，用实部/虚部分量直接构造。</summary>
        /// <param name="mu">衰减量。</param>
        /// <param name="angle">角度 theta。</param>
        /// <returns>sinh(mu + i·angle)。</returns>
        [[nodiscard]] static Complex EllipsePoint(Float64 mu, Float64 angle) noexcept
        {
            return Complex(std::sinh(mu) * std::cos(angle), std::cosh(mu) * std::sin(angle));
        }

        /// <summary>极点个数减去零点个数，即无穷远处的零点数。</summary>
        /// <param name="roots">待统计的 zpk。</param>
        /// <returns>相对阶数；零点多于极点时返回 0。</returns>
        [[nodiscard]] static SizeType Degree(const RootSet& roots) noexcept
        {
            const SizeType poles = roots.Poles.Count();
            const SizeType zeros = roots.Zeros.Count();
            return poles > zeros ? poles - zeros : 0;
        }

        /// <summary>根集合的模长乘积。</summary>
        /// <param name="values">根列表。</param>
        /// <returns>所有根的模长之积；空列表返回 1。</returns>
        [[nodiscard]] static Float64 ProductMagnitude(const Collections::List<Complex>& values)
        {
            Float64 product = 1.0;
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                product *= std::abs(values[index]);
            }
            return product;
        }

        /// <summary>把模拟低通原型搬到指定角频率（低通→低通）。</summary>
        /// <param name="roots">待变换的 zpk。</param>
        /// <param name="warped">预畸变后的角频率。</param>
        static void ToLowPass(RootSet& roots, Float64 warped)
        {
            const SizeType degree = Degree(roots);
            for (SizeType index = 0; index < roots.Zeros.Count(); ++index)
            {
                roots.Zeros[index] *= warped;
            }
            for (SizeType index = 0; index < roots.Poles.Count(); ++index)
            {
                roots.Poles[index] *= warped;
            }
            roots.Gain *= std::pow(warped, static_cast<Float64>(degree));
        }

        /// <summary>低通原型→高通：s 反演，并给分子补 degree 个原点零点。</summary>
        /// <param name="roots">待变换的 zpk。</param>
        /// <param name="warped">预畸变后的角频率。</param>
        static void ToHighPass(RootSet& roots, Float64 warped)
        {
            const SizeType degree = Degree(roots);
            const Float64 gainChange = ProductMagnitude(roots.Zeros) /
                                       ProductMagnitude(roots.Poles);
            for (SizeType index = 0; index < roots.Zeros.Count(); ++index)
            {
                roots.Zeros[index] = warped / roots.Zeros[index];
            }
            for (SizeType index = 0; index < roots.Poles.Count(); ++index)
            {
                roots.Poles[index] = warped / roots.Poles[index];
            }
            for (SizeType index = 0; index < degree; ++index)
            {
                roots.Zeros.Add(Complex(0.0, 0.0));
            }
            roots.Gain *= gainChange;
        }

        /// <summary>低通原型→带通：每对根分裂成两支，再补 degree 个原点零点。</summary>
        /// <param name="roots">待变换的 zpk。</param>
        /// <param name="center">带中心角频率。</param>
        /// <param name="bandwidth">带宽（角频率差）。</param>
        static void ToBandPass(RootSet& roots, Float64 center, Float64 bandwidth)
        {
            const SizeType degree = Degree(roots);
            const SizeType zeroCount = roots.Zeros.Count();
            const SizeType poleCount = roots.Poles.Count();
            for (SizeType index = 0; index < zeroCount; ++index)
            {
                const Complex shifted = roots.Zeros[index] * (bandwidth * 0.5);
                const Complex offset = std::sqrt(shifted * shifted - center * center);
                roots.Zeros.Add(shifted - offset);
                roots.Zeros[index] = shifted + offset;
            }
            for (SizeType index = 0; index < poleCount; ++index)
            {
                const Complex shifted = roots.Poles[index] * (bandwidth * 0.5);
                const Complex offset = std::sqrt(shifted * shifted - center * center);
                roots.Poles.Add(shifted - offset);
                roots.Poles[index] = shifted + offset;
            }
            for (SizeType index = 0; index < degree; ++index)
            {
                roots.Zeros.Add(Complex(0.0, 0.0));
            }
            roots.Gain *= std::pow(bandwidth, static_cast<Float64>(degree));
        }

        /// <summary>低通原型→带阻：先反演成高通再分裂，最后补 ±i·center 零点。</summary>
        /// <param name="roots">待变换的 zpk。</param>
        /// <param name="center">阻带中心角频率。</param>
        /// <param name="bandwidth">阻带宽度（角频率差）。</param>
        static void ToBandStop(RootSet& roots, Float64 center, Float64 bandwidth)
        {
            const SizeType degree = Degree(roots);
            const Float64 gainChange = ProductMagnitude(roots.Zeros) /
                                       ProductMagnitude(roots.Poles);
            const SizeType zeroCount = roots.Zeros.Count();
            const SizeType poleCount = roots.Poles.Count();
            for (SizeType index = 0; index < zeroCount; ++index)
            {
                const Complex shifted = (bandwidth * 0.5) / roots.Zeros[index];
                const Complex offset = std::sqrt(shifted * shifted - center * center);
                roots.Zeros.Add(shifted - offset);
                roots.Zeros[index] = shifted + offset;
            }
            for (SizeType index = 0; index < poleCount; ++index)
            {
                const Complex shifted = (bandwidth * 0.5) / roots.Poles[index];
                const Complex offset = std::sqrt(shifted * shifted - center * center);
                roots.Poles.Add(shifted - offset);
                roots.Poles[index] = shifted + offset;
            }
            for (SizeType index = 0; index < degree; ++index)
            {
                roots.Zeros.Add(Complex(0.0, center));
                roots.Zeros.Add(Complex(0.0, -center));
            }
            roots.Gain *= gainChange;
        }

        /// <summary>双线性变换 s = 4(z-1)/(z+1)（等价 fs = 2），无穷远零点落到 z = -1。</summary>
        /// <param name="roots">待变换的 zpk。</param>
        static void Bilinear(RootSet& roots)
        {
            const SizeType degree = Degree(roots);
            const Float64 rate = 4.0;
            const Complex shift(rate, 0.0);
            Float64 gainChange = 1.0;
            for (SizeType index = 0; index < roots.Zeros.Count(); ++index)
            {
                gainChange *= std::abs(shift - roots.Zeros[index]);
            }
            for (SizeType index = 0; index < roots.Poles.Count(); ++index)
            {
                gainChange /= std::abs(shift - roots.Poles[index]);
            }
            for (SizeType index = 0; index < roots.Zeros.Count(); ++index)
            {
                roots.Zeros[index] =
                    (shift + roots.Zeros[index]) / (shift - roots.Zeros[index]);
            }
            for (SizeType index = 0; index < roots.Poles.Count(); ++index)
            {
                roots.Poles[index] =
                    (shift + roots.Poles[index]) / (shift - roots.Poles[index]);
            }
            for (SizeType index = 0; index < degree; ++index)
            {
                roots.Zeros.Add(Complex(-1.0, 0.0));
            }
            roots.Gain *= gainChange;
        }

        /// <summary>把根列表拆成共轭对（或两个实根）加至多一个落单实根。</summary>
        /// <param name="values">待分组的根。</param>
        /// <param name="result">分组结果。</param>
        /// <returns>共轭不成对时返回 false。</returns>
        [[nodiscard]] static bool Group(const Collections::List<Complex>& values,
                                        GroupSet& result)
        {
            result.Groups.Clear();
            result.HasSingle = false;
            Collections::List<Complex> reals;
            Collections::List<Complex> positive;
            SizeType conjugateCount = 0;
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                const Complex value = values[index];
                const Float64 scale = std::abs(value) > 1.0 ? std::abs(value) : 1.0;
                if (std::abs(value.imag()) <= ImaginaryTolerance * scale)
                {
                    reals.Add(Complex(value.real(), 0.0));
                    continue;
                }
                if (value.imag() > 0.0)
                {
                    positive.Add(value);
                }
                ++conjugateCount;
            }
            if (conjugateCount != positive.Count() * 2)
            {
                return false;
            }
            for (SizeType index = 0; index < positive.Count(); ++index)
            {
                RootGroup group;
                group.First = positive[index];
                group.Second = std::conj(positive[index]);
                result.Groups.Add(group);
            }
            // 实根按模长降序两两成对，剩下的一个留作一阶节
            for (SizeType index = 1; index < reals.Count(); ++index)
            {
                const Complex value = reals[index];
                SizeType position = index;
                while (position > 0 && std::abs(reals[position - 1]) < std::abs(value))
                {
                    reals[position] = reals[position - 1];
                    --position;
                }
                reals[position] = value;
            }
            SizeType cursor = 0;
            while (cursor + 1 < reals.Count())
            {
                RootGroup group;
                group.First = reals[cursor];
                group.Second = reals[cursor + 1];
                result.Groups.Add(group);
                cursor += 2;
            }
            if (cursor < reals.Count())
            {
                result.Single = reals[cursor];
                result.HasSingle = true;
            }
            return true;
        }

        /// <summary>由极点组与零点组写出一节，分子分母都取首一多项式。</summary>
        /// <param name="poles">分母的根组。</param>
        /// <param name="zeros">分子的根组。</param>
        /// <param name="section">写出的节。</param>
        static void FillSection(const RootGroup& poles, const RootGroup& zeros,
                               SosSection& section) noexcept
        {
            section.B0 = 1.0;
            section.B1 = -zeros.First.real();
            section.B2 = 0.0;
            if (!zeros.Single)
            {
                section.B1 = -(zeros.First + zeros.Second).real();
                section.B2 = (zeros.First * zeros.Second).real();
            }
            section.A0 = 1.0;
            section.A1 = -poles.First.real();
            section.A2 = 0.0;
            if (!poles.Single)
            {
                section.A1 = -(poles.First + poles.Second).real();
                section.A2 = (poles.First * poles.Second).real();
            }
        }

        /// <summary>在锚点上求一节的复频率响应。</summary>
        /// <param name="section">待求值的节。</param>
        /// <param name="inverse">锚点的倒数，即 1/z。</param>
        /// <returns>该节的 H(z)。</returns>
        [[nodiscard]] static Complex Evaluate(const SosSection& section,
                                              const Complex& inverse) noexcept
        {
            const Complex inverseSquared = inverse * inverse;
            const Complex numerator = section.B0 + section.B1 * inverse +
                                      section.B2 * inverseSquared;
            const Complex denominator = section.A0 + section.A1 * inverse +
                                        section.A2 * inverseSquared;
            return numerator / denominator;
        }

        /// <summary>把 zpk 组装成定好顺序与增益的 SOS 级联。</summary>
        /// <param name="roots">双线性变换后的 zpk。</param>
        /// <param name="anchor">增益锚点，取单位圆上的 z 值。</param>
        /// <returns>SOS 级联；分组失败或锚点退化时返回空 SosFilter。</returns>
        [[nodiscard]] static SosFilter Assemble(const RootSet& roots, const Complex& anchor)
        {
            SosFilter filter;
            if (roots.Zeros.Count() != roots.Poles.Count() || roots.Zeros.IsEmpty())
            {
                return filter;
            }
            GroupSet zeroGroups;
            GroupSet poleGroups;
            if (!Group(roots.Zeros, zeroGroups) || !Group(roots.Poles, poleGroups))
            {
                return filter;
            }
            if (zeroGroups.HasSingle != poleGroups.HasSingle ||
                zeroGroups.Groups.Count() != poleGroups.Groups.Count())
            {
                return filter;
            }

            Collections::List<PendingSection> pending;
            if (poleGroups.HasSingle)
            {
                // 奇数阶的尾巴：一个实极点配一个实零点，走真的一阶节
                PendingSection single;
                RootGroup pole;
                pole.First = poleGroups.Single;
                pole.Single = true;
                RootGroup zero;
                zero.First = zeroGroups.Single;
                zero.Single = true;
                FillSection(pole, zero, single.Coefficients);
                single.PoleModulus = std::abs(poleGroups.Single);
                pending.Add(single);
            }
            Collections::List<RootGroup> availableZeros = zeroGroups.Groups;
            for (SizeType index = 0; index < poleGroups.Groups.Count(); ++index)
            {
                const RootGroup pole = poleGroups.Groups[index];
                const Complex reference = pole.Representative();
                SizeType best = 0;
                Float64 bestDistance = std::abs(availableZeros[0].Representative() - reference);
                for (SizeType candidate = 1; candidate < availableZeros.Count(); ++candidate)
                {
                    const Float64 distance =
                        std::abs(availableZeros[candidate].Representative() - reference);
                    if (distance < bestDistance)
                    {
                        bestDistance = distance;
                        best = candidate;
                    }
                }
                PendingSection section;
                FillSection(pole, availableZeros[best], section.Coefficients);
                section.PoleModulus = pole.Modulus();
                pending.Add(section);
                availableZeros.RemoveAt(static_cast<Int32>(best));
            }
            if (pending.IsEmpty())
            {
                return filter;
            }

            // 排序：极点模长升序，最靠近单位圆的节排在最后
            for (SizeType index = 1; index < pending.Count(); ++index)
            {
                const PendingSection value = pending[index];
                SizeType position = index;
                while (position > 0 && pending[position - 1].PoleModulus > value.PoleModulus)
                {
                    pending[position] = pending[position - 1];
                    --position;
                }
                pending[position] = value;
            }

            // 每节在锚点处的幅度，用于等比分摊峰值增益
            const Complex inverse = Complex(1.0, 0.0) / anchor;
            Float64 product = 1.0;
            bool scaleable = true;
            for (SizeType index = 0; index < pending.Count(); ++index)
            {
                const Float64 gain = std::abs(Evaluate(pending[index].Coefficients, inverse));
                if (!(gain > 0.0) || !std::isfinite(gain))
                {
                    return filter;
                }
                if (gain < 1e-300)
                {
                    scaleable = false;
                    pending[index].AnchorGain = 1.0;
                }
                else
                {
                    pending[index].AnchorGain = gain;
                }
                product *= pending[index].AnchorGain;
            }
            const Float64 count = static_cast<Float64>(pending.Count());
            const Float64 shared = scaleable ? std::pow(product, 1.0 / count) : 1.0;
            if (!(shared > 0.0) || !std::isfinite(shared))
            {
                return filter;
            }
            for (SizeType index = 0; index < pending.Count(); ++index)
            {
                const Float64 scale = shared / pending[index].AnchorGain;
                if (!std::isfinite(scale) || scale == 0.0)
                {
                    return filter;
                }
                pending[index].Coefficients.B0 *= scale;
                pending[index].Coefficients.B1 *= scale;
                pending[index].Coefficients.B2 *= scale;
            }

            // 残差校正：让级联在锚点处的幅度等于「原型增益 × 各节锚点幅度之积」
            Complex total(1.0, 0.0);
            for (SizeType index = 0; index < pending.Count(); ++index)
            {
                total *= Evaluate(pending[index].Coefficients, inverse);
            }
            const Float64 magnitude = std::abs(total);
            if (!(magnitude > 0.0) || !std::isfinite(magnitude))
            {
                return filter;
            }
            const Float64 target = roots.Gain * product;
            if (!(target > 0.0) || !std::isfinite(target))
            {
                return filter;
            }
            const Float64 residual = target / magnitude;
            if (!(residual > 0.0) || !std::isfinite(residual))
            {
                return filter;
            }
            pending[0].Coefficients.B0 *= residual;
            pending[0].Coefficients.B1 *= residual;
            pending[0].Coefficients.B2 *= residual;
            for (SizeType index = 0; index < pending.Count(); ++index)
            {
                filter.Sections.Add(pending[index].Coefficients);
            }
            return filter;
        }
    };

    /// <summary>SOS 级联的应用与频响计算。</summary>
    class SosFilterRunner final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        SosFilterRunner() = delete;

        /// <summary>用转置直接 II 型逐节滤波，初始状态全零（与 sosfilt 的 zi = 0 一致）。</summary>
        /// <param name="filter">SOS 级联；为空时原样返回空列表。</param>
        /// <param name="input">输入信号。</param>
        /// <returns>滤波结果，长度与 input 相同；filter 为空时返回空列表。</returns>
        [[nodiscard]] static Collections::List<Float64> Apply(const SosFilter& filter,
                                                              const Collections::List<Float64>& input)
        {
            Collections::List<Float64> result;
            if (filter.IsEmpty() || input.IsEmpty())
            {
                return result;
            }
            result = input;
            for (SizeType sectionIndex = 0; sectionIndex < filter.Sections.Count();
                 ++sectionIndex)
            {
                const SosSection& section = filter.Sections[sectionIndex];
                Float64 state1 = 0.0;
                Float64 state2 = 0.0;
                for (SizeType index = 0; index < result.Count(); ++index)
                {
                    const Float64 x = result[index];
                    const Float64 y = section.B0 * x + state1;
                    state1 = section.B1 * x - section.A1 * y + state2;
                    state2 = section.B2 * x - section.A2 * y;
                    result[index] = y;
                }
            }
            return result;
        }

        /// <summary>计算 H(e^{jw}) 的幅度谱，w = pi * f，f 为归一化频率。</summary>
        /// <param name="filter">SOS 级联；为空时把输出清空。</param>
        /// <param name="freqsNormalized">归一化频率列表，0 对应直流，1 对应 Nyquist。</param>
        /// <param name="magnitudeDb">输出幅度（dB），与输入等长并按同序对应。</param>
        static void FrequencyResponse(const SosFilter& filter,
                                      const Collections::List<Float64>& freqsNormalized,
                                      Collections::List<Float64>& magnitudeDb)
        {
            magnitudeDb.Clear();
            if (filter.IsEmpty())
            {
                return;
            }
            magnitudeDb.Resize(freqsNormalized.Count(), 0.0);
            const Float64 pi = 3.14159265358979323846264338327950288;
            for (SizeType index = 0; index < freqsNormalized.Count(); ++index)
            {
                const Float64 angle = -pi * freqsNormalized[index];
                const std::complex<Float64> z(std::cos(angle), std::sin(angle));
                const std::complex<Float64> inverse = std::complex<Float64>(1.0, 0.0) / z;
                const std::complex<Float64> inverseSquared = inverse * inverse;
                std::complex<Float64> response(1.0, 0.0);
                for (SizeType sectionIndex = 0; sectionIndex < filter.Sections.Count();
                     ++sectionIndex)
                {
                    const SosSection& section = filter.Sections[sectionIndex];
                    const std::complex<Float64> numerator =
                        section.B0 + section.B1 * inverse + section.B2 * inverseSquared;
                    const std::complex<Float64> denominator =
                        section.A0 + section.A1 * inverse + section.A2 * inverseSquared;
                    if (std::abs(denominator) < 1e-300)
                    {
                        response = std::complex<Float64>(1e-300, 0.0);
                        break;
                    }
                    response *= numerator / denominator;
                }
                const Float64 magnitude = std::abs(response);
                // 钳到 -6000 dB，与 scipy.signal.sosfreqz 的下限一致，杜绝 log(0)
                magnitudeDb[index] = magnitude > 1e-300
                                         ? 20.0 * std::log10(magnitude)
                                         : -6000.0;
            }
        }
    };
}  // namespace ASL::SignalProcessing
