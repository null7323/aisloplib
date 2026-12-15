#pragma once

// ============================================================================
//  ASL/Mathematics/Quadrature.h
//  一维数值积分：Newton-Cotes、Gauss-Legendre / Gauss-Laguerre / Gauss-Hermite、
//  Gauss-Kronrod G7K15（固定与自适应）、Romberg 外推、tanh-sinh 与双指数变换
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Numerical.h 覆盖数值微分、一维求根与常微分方程，Series.h 处理级数求和与收敛
//  加速，两者都没有「给定被积函数在区间上求定积分」的入口。而定积分恰恰是工程里
//  出现频率最高的一类数值问题（概率归一化、期望、通量、面积、连续叠加的换算量），
//  调用者只能自己拼梯形公式：拿不到误差估计，也不会处理端点奇点。本模块把这些算法
//  一次补齐，并把「是否收敛」做成一等公民。
//
//  算法与出处
//  --------------------------------------------------------------------------
//    Trapezoidal       复化梯形（Newton-Cotes 1 阶），附 Richardson 加密估计；
//    Simpson           复化 Simpson（3 点闭式，代数精度 3），附加密估计；
//    GaussLegendre     n 点 Gauss-Legendre，n 取 2/3/4/5/8/10/16/20/32；节点与
//                      权重按 17 位有效数字硬编码（Golub-Welsch 特征值法生成，
//                      逐点与 scipy.special.roots_legendre 比对通过）；
//    GaussLaguerre     求 ∫_0^inf e^-x x^alpha f(x) dx；
//    GaussHermite      求 ∫_-inf^inf e^-(x^2) f(x) dx；
//    GaussKronrod      单区间 G7K15（15 点 Kronrod 嵌入 7 点 Gauss），
//                      误差估计取 |K15 - G7|，与 QUADPACK qk15 同一套路；
//    Adaptive          同一套 G7K15 做全局自适应：用二叉堆按局部误差挑出最差
//                      子区间二分，直到总误差满足容差或深度用尽（QUADPACK qags
//                      的 error-budget 思路）；
//    Romberg           复化梯形 + 逐列 Richardson 外推，光滑被积函数上极快；
//    TanhSinh          tanh-sinh 双指数变换，专治端点奇点，例如 ∫_0^1 x^(-1/2) 与
//                      ∫_0^1 ln x；
//    DoubleExponential exp-sinh 双指数变换，gap 按纯指数衰减，奇点阶次不影响
//                      节点密度，适合两端奇点强度不同的被积函数。
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 所有数值一律 Float64，不做模板标量化：误差控制依赖机器精度常数，混入
//    float 只会让容差语义变模糊。被积函数才是模板参数；
//  * 节点与权重全部是 static constexpr 数组，不在运行期递推生成，保证同一阶数
//    永远给出同样的一批常数；
//  * 被积函数用模板形参 + std::invoke 接受任意可调用体（lambda、函数指针、函数
//    对象），不为传参构造 std::function，因而不产生堆分配；同时保留 std::function
//    重载，方便把已有函数当值传递；
//  * 无穷区间靠换元处理，且只由 Adaptive 与 GaussKronrod 承担：
//        (a, +inf)    x = a + (1 + t) / (1 - t),   t 从 -1 到 1
//        (-inf, b)    x = b - (1 + t) / (1 - t)
//        (-inf, inf)  x = t / (1 - t^2)
//    其余方法要求有限区间（Romberg、TanhSinh、双指数在数学上就只对有限区间定义）。
//
//  支持范围（有意为之的边界）
//  --------------------------------------------------------------------------
//  * Gauss-Legendre / Gauss-Laguerre / Gauss-Hermite 只支持 2、3、4、5、8、10、
//    16、20、32 这九个阶数；其它阶数返回 Evaluations 为 0、Converged 为 false
//    的失败结果，不抛异常；
//  * Gauss-Laguerre 的节点表按 alpha 等于 0 硬编码；alpha 不为 0 时仍然可用，
//    做法是把 x^alpha 并入被积函数后套用同一套节点，误差随 |alpha| 增大而变差；
//  * 端点奇点（1/sqrt(x)、ln x 之类）不要指望固定阶 Gauss 或 G7K15 自适应能
//    收敛，请改用 TanhSinh / DoubleExponential；
//  * 反转区间（a 大于 b）一律返回相反数；a 等于 b 一律返回 0 且求值次数为 0；
//  * 端点含 NaN 时直接返回失败结果；被积函数返回非有限值时 Value 为非有限值
//    且 Converged 为 false，不会把它当成合法积分值。
//
//  失败语义
//  --------------------------------------------------------------------------
//  本模块自身不抛异常（被积函数自己抛的会原样向上传播，因此没有加 noexcept）。
//  失败不用异常表示，而是写在 QuadratureResult 里：
//    Converged       误差达标 / 迭代完成时为 true；阶数不支持、区间非法、深度
//                    用尽、被积函数非有限时为 false；
//    Value           失败时仍填当前能给出的最好估计，绝不填 0 假装成功；
//    EstimatedError  最后一步的误差量级，Adaptive 里是各子区间误差之和；
//    Evaluations     真实调用被积函数的次数，用于判断代价。
//  这几个字段配合起来足以让调用者决定「接受 / 换方法 / 报错」。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Collections/StaticVector.h"

#include <cmath>
#include <functional>
#include <limits>
#include <type_traits>
#include <utility>

namespace ASL::Mathematics
{
    /// <summary>一维数值积分的结果。所有积分方法都返回这个结构体，用字段而不是异常来报告成败。</summary>
    struct QuadratureResult
    {
        /// <summary>积分的近似值。失败时仍然是最佳估计，而不是 0。</summary>
        Float64 Value = 0.0;

        /// <summary>误差估计，非负。固定阶规则本身给不出估计时留 0，具体含义见各方法说明。</summary>
        Float64 EstimatedError = 0.0;

        /// <summary>实际调用被积函数的次数。阶数不支持、区间非法或退化输入时为 0。</summary>
        Int32 Evaluations = 0;

        /// <summary>是否达成方法自己定义的成功条件。固定阶规则只表示计算正常完成，不代表精度达标。</summary>
        bool Converged = false;
    };

    /// <summary>硬编码节点表所属的正交多项式族。</summary>
    enum class QuadratureFamily
    {
        /// <summary>Gauss-Legendre：权重为 1，标准区间是 -1 到 1。</summary>
        Legendre = 0,

        /// <summary>Gauss-Laguerre：权重为 e^-x，标准区间是 0 到正无穷。</summary>
        Laguerre = 1,

        /// <summary>Gauss-Hermite：权重为 e^-(x^2)，标准区间是负无穷到正无穷。</summary>
        Hermite = 2
    };

    /// <summary>一条求积规则的只读视图：节点与权重各是一段连续内存，长度相同，节点按升序排列。 指针指向头文件里的 static constexpr 数组，生命周期与程序相同，调用者不得释放。</summary>
    struct QuadratureRule
    {
        /// <summary>节点（横坐标）数组首地址；规则不存在时为 nullptr。</summary>
        const Float64* Nodes = nullptr;

        /// <summary>与 <c>Nodes</c> 逐项对应的权重数组首地址；规则不存在时为 nullptr。</summary>
        const Float64* Weights = nullptr;

        /// <summary>节点个数，也就是权重个数；规则不存在时为 0。</summary>
        SizeType Count = 0;
    };

    /// <summary>一维数值积分的静态门面：所有成员都是 static，不持有状态，可安全并发调用。</summary>
    /// <remarks>每个积分方法都有两个重载：模板版接受任意可调用体（避免 std::function 的堆分配）， 另一个接受 std::function 常量引用。两者参数与语义完全一致，结果逐位相同。</remarks>
    class Quadrature final
    {
    public:
        // ====================================================================
        //  节点与权重表访问
        // ====================================================================

        /// <summary>判断某个阶数是否有硬编码的节点表，受支持的是 2、3、4、5、8、10、16、20、32。</summary>
        /// <param name="order">求积阶数，即节点个数。</param>
        /// <returns>该阶数可以直接使用返回 true，否则返回 false。</returns>
        [[nodiscard]] static bool IsSupportedOrder(SizeType order) noexcept
        {
            return order == 2 || order == 3 || order == 4 || order == 5 || order == 8 || order == 10
                || order == 16 || order == 20 || order == 32;
        }

        /// <summary>取出 <c>GaussLegendre</c>、<c>GaussLaguerre</c>、<c>GaussHermite</c> 真正使用的 节点与权重，便于调用者自行组合（多维张量积求积、常数核对等）。</summary>
        /// <param name="family">正交多项式族，决定节点落在哪个标准区间上。</param>
        /// <param name="order">求积阶数，仅支持 2、3、4、5、8、10、16、20、32。</param>
        /// <param name="rule">输出参数，成功时写入节点指针、权重指针与个数，失败时置为空规则。</param>
        /// <returns>阶数受支持时返回 true；否则返回 false 并把 <paramref name="rule"/> 置空。</returns>
        /// <remarks> Legendre 的节点落在 -1 到 1 之间，Laguerre 的节点全部大于 0，Hermite 的节点 关于 0 对称。三族的权重都是正数，节点和权重的个数都等于 <paramref name="order"/>。 </remarks>
        [[nodiscard]] static bool TryGetRule(QuadratureFamily family, SizeType order,
                                             QuadratureRule& rule) noexcept
        {
            switch (family)
            {
            case QuadratureFamily::Legendre:
                return LookupRule(LegendreRules, order, rule);
            case QuadratureFamily::Laguerre:
                return LookupRule(LaguerreRules, order, rule);
            case QuadratureFamily::Hermite:
                return LookupRule(HermiteRules, order, rule);
            default:
                rule = QuadratureRule{};
                return false;
            }
        }

        /// <summary>取出 <c>GaussKronrod</c> 与 <c>Adaptive</c> 使用的 15 点 Kronrod 规则。</summary>
        /// <returns>含 15 个节点及其 Kronrod 权重的只读视图，节点按升序排列。</returns>
        /// <remarks> 该规则对 22 次多项式精确。15 个节点里有 7 个同时是 7 点 Gauss-Legendre 节点， 这 7 个位置上的 Gauss 权重与 Kronrod 权重不同，请用 <c>GetGaussRuleOfKronrod</c> 取。 </remarks>
        [[nodiscard]] static QuadratureRule GetGaussKronrodRule() noexcept
        {
            QuadratureRule rule;
            rule.Nodes = KronrodNode15;
            rule.Weights = KronrodWeight15;
            rule.Count = 15;
            return rule;
        }

        /// <summary>取出 15 点 Kronrod 规则里 7 点 Gauss-Legendre 那一半的权重，其余位置填 0。</summary>
        /// <returns>与 <c>GetGaussKronrodRule</c> 的节点逐项对应的 Gauss 权重视图，长度同样是 15。</returns>
        /// <remarks>两个权重数组共用同一批节点，所以一次循环就能同时算出 Kronrod 值与 Gauss 值。</remarks>
        [[nodiscard]] static QuadratureRule GetGaussRuleOfKronrod() noexcept
        {
            QuadratureRule rule;
            rule.Nodes = KronrodNode15;
            rule.Weights = KronrodGaussWeight15;
            rule.Count = 15;
            return rule;
        }

        // ====================================================================
        //  Newton-Cotes
        // ====================================================================

        /// <summary>复化梯形公式：把区间等分成若干段，每段用梯形近似。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)。</param>
        /// <param name="a">积分下限，必须有限。</param>
        /// <param name="b">积分上限，必须有限；可以小于 <paramref name="a"/>，此时结果取相反数。</param>
        /// <param name="panels">子区间个数，至少为 1；传 0 按 1 处理。</param>
        /// <returns> Value 是加密到 2 倍段数后的梯形结果（比原始段数更准），EstimatedError 由 |T(2p) - T(p)| / 3 给出（梯形误差按步长平方展开，这是标准 Richardson 估计）， Evaluations 是 2p + 1；两个网格嵌套，因此没有重复求值。 </returns>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult Trapezoidal(TFunction&& function, Float64 a, Float64 b,
                                                          SizeType panels)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::Trapezoidal requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return TrapezoidalCore(evaluator, a, b, panels, evaluations);
        }

        /// <summary>复化梯形公式的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>积分值、Richardson 误差估计、求值次数与完成标志。</returns>
        [[nodiscard]] static QuadratureResult Trapezoidal(const std::function<Float64(Float64)>& function,
                                                          Float64 a, Float64 b, SizeType panels)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return TrapezoidalCore(evaluator, a, b, panels, evaluations);
        }

        /// <summary>复化 Simpson 公式：每两个子区间合成一个三点抛物线，代数精度为 3。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)。</param>
        /// <param name="a">积分下限，必须有限。</param>
        /// <param name="b">积分上限，必须有限；可以小于 <paramref name="a"/>，此时结果取相反数。</param>
        /// <param name="panels">子区间个数，必须为偶数；奇数会内部加 1，小于 2 会提升到 2。</param>
        /// <returns> Value 是加密到 2 倍段数后的 Simpson 结果，EstimatedError 由 |S(2p) - S(p)| / 15 给出 （Simpson 误差按步长四次方展开），Evaluations 是 2p + 1。 </returns>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult Simpson(TFunction&& function, Float64 a, Float64 b,
                                                      SizeType panels)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::Simpson requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return SimpsonCore(evaluator, a, b, panels, evaluations);
        }

        /// <summary>复化 Simpson 公式的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>积分值、Richardson 误差估计、求值次数与完成标志。</returns>
        [[nodiscard]] static QuadratureResult Simpson(const std::function<Float64(Float64)>& function,
                                                      Float64 a, Float64 b, SizeType panels)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return SimpsonCore(evaluator, a, b, panels, evaluations);
        }

        // ====================================================================
        //  Gauss 型规则
        // ====================================================================

        /// <summary>n 点 Gauss-Legendre 求积：对 2n - 1 次多项式精确，光滑被积函数上收敛极快。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)。</param>
        /// <param name="a">积分下限，必须有限。</param>
        /// <param name="b">积分上限，必须有限；可以小于 <paramref name="a"/>，此时结果取相反数。</param>
        /// <param name="nodes">节点个数，只支持 2、3、4、5、8、10、16、20、32。</param>
        /// <returns> 阶数受支持且两端有限时返回积分值与真实求值次数（正好等于 <paramref name="nodes"/>）， Converged 为 true；否则返回全零结果且 Converged 为 false。 EstimatedError 恒为 0：固定阶规则自身不产生误差估计，不要拿它判断精度。 </returns>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult GaussLegendre(TFunction&& function, Float64 a, Float64 b,
                                                            SizeType nodes)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::GaussLegendre requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return GaussLegendreCore(evaluator, a, b, nodes, evaluations);
        }

        /// <summary>n 点 Gauss-Legendre 求积的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>积分值、恒为 0 的误差估计、求值次数与完成标志。</returns>
        [[nodiscard]] static QuadratureResult GaussLegendre(const std::function<Float64(Float64)>& function,
                                                           Float64 a, Float64 b, SizeType nodes)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return GaussLegendreCore(evaluator, a, b, nodes, evaluations);
        }

        /// <summary>带权 Gauss-Laguerre 求积：计算 ∫_0^inf e^-x x^alpha f(x) dx。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)，只需在 0 到正无穷上有定义。</param>
        /// <param name="alpha">权重里的指数，须大于 -1 才有意义；等于 0 时精度最高。</param>
        /// <param name="nodes">节点个数，只支持 2、3、4、5、8、10、16、20、32。</param>
        /// <returns> 阶数受支持时返回积分值、真实求值次数（等于节点个数），Converged 为 true； 否则返回全零失败结果。EstimatedError 恒为 0。 </returns>
        /// <remarks> alpha 不为 0 时本实现不重新生成节点，而是把 x^alpha 并入被积函数后套用 alpha 为 0 的那套节点：数学上等价于对 g(x) = x^alpha f(x) 做 ∫_0^inf e^-x g(x) dx。 |alpha| 越大，g 越陡，精度越差。 </remarks>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult GaussLaguerre(TFunction&& function, Float64 alpha,
                                                            SizeType nodes)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::GaussLaguerre requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return GaussLaguerreCore(evaluator, alpha, nodes, evaluations);
        }

        /// <summary>带权 Gauss-Laguerre 求积的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>积分值、恒为 0 的误差估计、求值次数与完成标志。</returns>
        [[nodiscard]] static QuadratureResult GaussLaguerre(const std::function<Float64(Float64)>& function,
                                                            Float64 alpha, SizeType nodes)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return GaussLaguerreCore(evaluator, alpha, nodes, evaluations);
        }

        /// <summary>带权 Gauss-Hermite 求积：计算 ∫_-inf^inf e^-(x^2) f(x) dx。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)，只需在整条实轴上有定义。</param>
        /// <param name="nodes">节点个数，只支持 2、3、4、5、8、10、16、20、32。</param>
        /// <returns> 阶数受支持时返回积分值、真实求值次数（等于节点个数），Converged 为 true； 否则返回全零失败结果。EstimatedError 恒为 0。 </returns>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult GaussHermite(TFunction&& function, SizeType nodes)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::GaussHermite requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return GaussHermiteCore(evaluator, nodes, evaluations);
        }

        /// <summary>带权 Gauss-Hermite 求积的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>积分值、恒为 0 的误差估计、求值次数与完成标志。</returns>
        [[nodiscard]] static QuadratureResult GaussHermite(const std::function<Float64(Float64)>& function,
                                                           SizeType nodes)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return GaussHermiteCore(evaluator, nodes, evaluations);
        }

        /// <summary>单区间 G7K15 求积（15 点 Kronrod 嵌入 7 点 Gauss）。这是本模块的主力： 一次 15 个求值同时拿到两个精度不同的结果，两者之差就是误差估计。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)。</param>
        /// <param name="a">积分下限，可以是负无穷。</param>
        /// <param name="b">积分上限，可以是正无穷；可以小于 <paramref name="a"/>，此时结果取相反数。</param>
        /// <returns>Value 是 15 点 Kronrod 结果，EstimatedError 是 |K15 - G7|（QUADPACK 的误差估计方式）， Evaluations 为 15（无穷区间换元后仍是 15 个点）。 Converged 表示两端合法且所有函数值有限；单区间不做迭代加密，够不够准由调用者 按 EstimatedError 自行判断，需要自动加密请用 <c>Adaptive</c>。</returns>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult GaussKronrod(TFunction&& function, Float64 a, Float64 b)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::GaussKronrod requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return GaussKronrodCore(evaluator, a, b, evaluations);
        }

        /// <summary>单区间 G7K15 求积的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>Kronrod 值、|K15 - G7| 误差估计、求值次数与完成标志。</returns>
        [[nodiscard]] static QuadratureResult GaussKronrod(const std::function<Float64(Float64)>& function,
                                                           Float64 a, Float64 b)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return GaussKronrodCore(evaluator, a, b, evaluations);
        }

        // ====================================================================
        //  自适应
        // ====================================================================

        /// <summary>全局自适应 G7K15 积分：用最大堆按局部误差挑出最差的子区间二分，直到总误差达标、 深度用尽，或识别出靠加密也救不回来的分支（跳跃、端点奇点）。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)。</param>
        /// <param name="a">积分下限，取负无穷表示左端半无限或全无限区间。</param>
        /// <param name="b">积分上限，取正无穷表示右端半无限或全无限区间。</param>
        /// <param name="absoluteTolerance">绝对容差，必须非负；与相对容差折算值取较大者当门槛。</param>
        /// <param name="relativeTolerance">相对容差，必须非负；乘在当前积分值绝对值上。</param>
        /// <param name="maxDepth">单个子区间允许的最大二分深度，至少为 1；传 0 按 1 处理。</param>
        /// <returns>Value 是所有子区间 Kronrod 值之和（深度用尽时它仍是当前最好的估计）， EstimatedError 是各子区间 |K15 - G7| 之和，Evaluations 是真实调用次数， Converged 仅在总误差不大于 max(绝对容差, 相对容差 * |Value|) 时为 true。 遇到跳跃或端点奇点时会停止加密该分支、把它的误差留在总和里，因此典型结果是 大 EstimatedError 加 Converged 为 false，而不是一份虚假的收敛报告。</returns>
        /// <remarks>无穷区间的换元在内部完成，换元后的有限区间上才做自适应，所以 (-inf, inf)、(-inf, b)、(a, +inf) 与普通有限区间走同一条代码路径。 容差不能设到机器精度以下，否则一定不收敛（下限由舍入噪声决定）。</remarks>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult Adaptive(TFunction&& function, Float64 a, Float64 b,
                                                       Float64 absoluteTolerance = 1e-10,
                                                       Float64 relativeTolerance = 1e-10,
                                                       SizeType maxDepth = 50)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::Adaptive requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return AdaptiveDispatch(evaluator, a, b, absoluteTolerance, relativeTolerance, maxDepth,
                                    evaluations);
        }

        /// <summary>全局自适应 G7K15 积分的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>积分值、总误差估计、真实求值次数与收敛标志。</returns>
        [[nodiscard]] static QuadratureResult Adaptive(const std::function<Float64(Float64)>& function,
                                                       Float64 a, Float64 b,
                                                       Float64 absoluteTolerance = 1e-10,
                                                       Float64 relativeTolerance = 1e-10,
                                                       SizeType maxDepth = 50)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return AdaptiveDispatch(evaluator, a, b, absoluteTolerance, relativeTolerance, maxDepth,
                                    evaluations);
        }

        // ====================================================================
        //  Romberg 与双指数
        // ====================================================================

        /// <summary>Romberg 积分：从复化梯形出发，按 Romberg 表逐列做 Richardson 外推， 等效于把误差按步长的偶次幂逐项消掉。被积函数足够光滑时收敛极快。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)。</param>
        /// <param name="a">积分下限，必须有限。</param>
        /// <param name="b">积分上限，必须有限；可以小于 <paramref name="a"/>，此时结果取相反数。</param>
        /// <param name="maxIterations">最多的梯形加密层数，至少为 1；内部上限为 20 层。</param>
        /// <param name="tolerance">收敛容差，判据是相邻两个对角值之差不大于 tolerance * (1 + |对角值|)。</param>
        /// <returns>Value 是最后一个对角 Romberg 值，EstimatedError 是最后两个对角值之差， Evaluations 是 2 + (2^k - 1)（第 k 层新增 2^(k-1) 个点，端点只算一次）。</returns>
        /// <remarks>Romberg 要求被积函数在区间内足够光滑（高阶导数有界）。遇到跳跃或端点奇点时 它会退化成梯形公式且不收敛，此时应改用 <c>Adaptive</c> 或 <c>TanhSinh</c>。</remarks>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult Romberg(TFunction&& function, Float64 a, Float64 b,
                                                      SizeType maxIterations = 16,
                                                      Float64 tolerance = 1e-12)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::Romberg requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return RombergCore(evaluator, a, b, maxIterations, tolerance, evaluations);
        }

        /// <summary>Romberg 积分的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>积分值、误差估计、求值次数与收敛标志。</returns>
        [[nodiscard]] static QuadratureResult Romberg(const std::function<Float64(Float64)>& function,
                                                      Float64 a, Float64 b,
                                                      SizeType maxIterations = 16,
                                                      Float64 tolerance = 1e-12)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return RombergCore(evaluator, a, b, maxIterations, tolerance, evaluations);
        }

        /// <summary>tanh-sinh（双指数）积分：用 x = (a+b)/2 + (b-a)/2 * tanh((pi/2) sinh t) 把有限区间 映到整条实轴，节点在两端以双指数速度聚集，专门对付端点奇点。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)；允许在积分限处发散，例如 x^(-1/2) 或 ln x。</param>
        /// <param name="a">积分下限，必须有限。</param>
        /// <param name="b">积分上限，必须有限；可以小于 <paramref name="a"/>，此时结果取相反数。</param>
        /// <param name="tolerance">收敛容差，判据是相邻两层的差。</param>
        /// <param name="maxLevels">最多加密层数，每层步长减半，至少为 1。</param>
        /// <returns>Value 是最后一层的和，EstimatedError 是最后两层的差，Evaluations 是真实调用次数， Converged 表示最后两层的差已小于 tolerance * (1 + |Value|)。</returns>
        /// <remarks>端点只会被无限逼近、永不被取到，所以端点发散不会产生 inf 或 NaN。 被积函数在区间内部有奇点时 tanh-sinh 不适用（变换只在两端聚集节点）。</remarks>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult TanhSinh(TFunction&& function, Float64 a, Float64 b,
                                                       Float64 tolerance = 1e-12,
                                                       SizeType maxLevels = 10)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::TanhSinh requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return TanhSinhCore(evaluator, a, b, tolerance, maxLevels, evaluations);
        }

        /// <summary>tanh-sinh 积分的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>积分值、误差估计、求值次数与收敛标志。</returns>
        [[nodiscard]] static QuadratureResult TanhSinh(const std::function<Float64(Float64)>& function,
                                                       Float64 a, Float64 b,
                                                       Float64 tolerance = 1e-12,
                                                       SizeType maxLevels = 10)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return TanhSinhCore(evaluator, a, b, tolerance, maxLevels, evaluations);
        }

        /// <summary>双指数（exp-sinh）积分：节点按 x = 中点 ± 半宽 (1 - e^-u)、u = (pi/2) sinh t 聚集到两端，适合两端都有代数奇点且强度不同的被积函数。</summary>
        /// <typeparam name="TFunction">被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。</typeparam>
        /// <param name="function">被积函数 f(x)；允许在两端发散。</param>
        /// <param name="a">积分下限，必须有限。</param>
        /// <param name="b">积分上限，必须有限；可以小于 <paramref name="a"/>，此时结果取相反数。</param>
        /// <param name="tolerance">收敛容差，判据是相邻两层的差。</param>
        /// <param name="maxLevels">最多加密层数，每层步长减半，至少为 1。</param>
        /// <returns>Value 是最后一层的和，EstimatedError 是最后两层的差，Evaluations 是真实调用次数， Converged 表示最后两层的差已小于 tolerance * (1 + |Value|)。</returns>
        /// <remarks>与 <c>TanhSinh</c> 的分工：tanh-sinh 的节点到端点距离按 e^-u / cosh u 衰减，收敛更快但对奇点阶次敏感；exp-sinh 的距离只按 e^-u 衰减，阶次不影响节点密度，因此两端奇点强度不同（例如 x^(-0.9) 配 (1-x)^(-0.1)）时更稳。两个都试一遍通常能定论。</remarks>
        template <typename TFunction>
        [[nodiscard]] static QuadratureResult DoubleExponential(TFunction&& function, Float64 a, Float64 b,
                                                               Float64 tolerance = 1e-12,
                                                               SizeType maxLevels = 10)
        {
            static_assert(std::is_invocable_r_v<Float64, TFunction&, Float64>,
                          "Quadrature::DoubleExponential requires f(Float64) -> Float64.");
            Int32 evaluations = 0;
            CountingEvaluator<std::remove_reference_t<TFunction>> evaluator{function, evaluations};
            return DoubleExponentialCore(evaluator, a, b, tolerance, maxLevels, evaluations);
        }

        /// <summary>双指数积分的 std::function 重载，参数与结果含义同模板版。</summary>
        /// <returns>积分值、误差估计、求值次数与收敛标志。</returns>
        [[nodiscard]] static QuadratureResult DoubleExponential(const std::function<Float64(Float64)>& function,
                                                                Float64 a, Float64 b,
                                                                Float64 tolerance = 1e-12,
                                                                SizeType maxLevels = 10)
        {
            Int32 evaluations = 0;
            CountingEvaluator<const std::function<Float64(Float64)>> evaluator{function, evaluations};
            return DoubleExponentialCore(evaluator, a, b, tolerance, maxLevels, evaluations);
        }

    private:
        /// <summary>可作为「无穷」传入积分限的特殊值，与 QUADPACK 一致。</summary>
        static constexpr Float64 Infinity = std::numeric_limits<Float64>::infinity();

        /// <summary>包一层计数器：每次调用被积函数就把 Evaluations 加 1，用饱和加法防止溢出。 之所以包一层而不是在每个调用点手写自增，是为了让「求值次数」不可能漏记。</summary>
        template <typename TFunction>
        struct CountingEvaluator
        {
            /// <summary>被包装的可调用体引用，调用者保证生命周期覆盖整个积分过程。</summary>
            TFunction& Function;

            /// <summary>被积函数的调用计数的引用，由公开方法在自己的栈上持有。</summary>
            Int32& Evaluations;

            /// <summary>调用一次被积函数并记账。</summary>
            /// <param name="x">求值点。</param>
            /// <returns>被积函数在 x 处的值，原样转换为 Float64。</returns>
            [[nodiscard]] Float64 operator()(Float64 x)
            {
                if (Evaluations < std::numeric_limits<Int32>::max())
                {
                    ++Evaluations;
                }
                return static_cast<Float64>(std::invoke(Function, x));
            }
        };

        /// <summary>判断是否为有限数，同时排除 NaN。</summary>
        /// <param name="value">待检查的浮点数。</param>
        /// <returns>既不是 NaN 也不是正负无穷时返回 true。</returns>
        static bool IsFinite(Float64 value) noexcept
        {
            return std::isfinite(value) != 0;
        }

        /// <summary>返回 |value|。</summary>
        /// <param name="value">任意浮点数。</param>
        /// <returns>绝对值；NaN 原样返回 NaN。</returns>
        static Float64 Abs(Float64 value) noexcept
        {
            return value < 0.0 ? -value : value;
        }

        // ====================================================================
        //  节点与权重表
        //
        //  全部由 Golub-Welsch 特征值法在 60 位十进制精度下生成，四舍五入到 17 位
        //  有效数字，逐项与 scipy.special.roots_legendre / roots_laguerre /
        //  roots_hermite 比对通过。Kronrod 表由「让 15 点插值型规则对 16、18、20、
        //  22 次幂精确」的方程组解出，0 到 22 次幂的最大残差为 1.4e-61。
        // ====================================================================

        /// <summary>Gauss-Legendre 的 2 点节点（升序，落在 -1 到 1 之间）。</summary>
        static constexpr Float64 LegendreNode2[] = {
            -0.57735026918962576, 0.57735026918962576,
        };
        /// <summary>Gauss-Legendre 的 2 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LegendreWeight2[] = {
            1.0000000000000000, 1.0000000000000000,
        };
        /// <summary>Gauss-Legendre 的 3 点节点（升序，落在 -1 到 1 之间）。</summary>
        static constexpr Float64 LegendreNode3[] = {
            -0.77459666924148338, 0.0, 0.77459666924148338,
        };
        /// <summary>Gauss-Legendre 的 3 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LegendreWeight3[] = {
            0.55555555555555556, 0.88888888888888889, 0.55555555555555556,
        };
        /// <summary>Gauss-Legendre 的 4 点节点（升序，落在 -1 到 1 之间）。</summary>
        static constexpr Float64 LegendreNode4[] = {
            -0.86113631159405258, -0.33998104358485626, 0.33998104358485626, 0.86113631159405258,
        };
        /// <summary>Gauss-Legendre 的 4 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LegendreWeight4[] = {
            0.34785484513745386, 0.65214515486254614, 0.65214515486254614, 0.34785484513745386,
        };
        /// <summary>Gauss-Legendre 的 5 点节点（升序，落在 -1 到 1 之间）。</summary>
        static constexpr Float64 LegendreNode5[] = {
            -0.90617984593866399, -0.53846931010568309, 0.0, 0.53846931010568309, 0.90617984593866399,
        };
        /// <summary>Gauss-Legendre 的 5 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LegendreWeight5[] = {
            0.23692688505618909, 0.47862867049936647, 0.56888888888888889, 0.47862867049936647, 0.23692688505618909,
        };
        /// <summary>Gauss-Legendre 的 8 点节点（升序，落在 -1 到 1 之间）。</summary>
        static constexpr Float64 LegendreNode8[] = {
            -0.96028985649753623, -0.79666647741362674, -0.52553240991632899, -0.18343464249564980, 0.18343464249564980, 0.52553240991632899, 0.79666647741362674, 0.96028985649753623,
        };
        /// <summary>Gauss-Legendre 的 8 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LegendreWeight8[] = {
            0.10122853629037626, 0.22238103445337447, 0.31370664587788729, 0.36268378337836198, 0.36268378337836198, 0.31370664587788729, 0.22238103445337447, 0.10122853629037626,
        };
        /// <summary>Gauss-Legendre 的 10 点节点（升序，落在 -1 到 1 之间）。</summary>
        static constexpr Float64 LegendreNode10[] = {
            -0.97390652851717172, -0.86506336668898451, -0.67940956829902441, -0.43339539412924719, -0.14887433898163121, 0.14887433898163121, 0.43339539412924719, 0.67940956829902441, 0.86506336668898451, 0.97390652851717172,
        };
        /// <summary>Gauss-Legendre 的 10 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LegendreWeight10[] = {
            0.066671344308688138, 0.14945134915058059, 0.21908636251598204, 0.26926671930999636, 0.29552422471475287, 0.29552422471475287, 0.26926671930999636, 0.21908636251598204, 0.14945134915058059, 0.066671344308688138,
        };
        /// <summary>Gauss-Legendre 的 16 点节点（升序，落在 -1 到 1 之间）。</summary>
        static constexpr Float64 LegendreNode16[] = {
            -0.98940093499164993, -0.94457502307323258, -0.86563120238783174, -0.75540440835500303, -0.61787624440264375, -0.45801677765722739, -0.28160355077925891, -0.095012509837637440, 0.095012509837637440, 0.28160355077925891, 0.45801677765722739, 0.61787624440264375, 0.75540440835500303, 0.86563120238783174, 0.94457502307323258, 0.98940093499164993,
        };
        /// <summary>Gauss-Legendre 的 16 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LegendreWeight16[] = {
            0.027152459411754095, 0.062253523938647893, 0.095158511682492785, 0.12462897125553387, 0.14959598881657673, 0.16915651939500254, 0.18260341504492359, 0.18945061045506850, 0.18945061045506850, 0.18260341504492359, 0.16915651939500254, 0.14959598881657673, 0.12462897125553387, 0.095158511682492785, 0.062253523938647893, 0.027152459411754095,
        };
        /// <summary>Gauss-Legendre 的 20 点节点（升序，落在 -1 到 1 之间）。</summary>
        static constexpr Float64 LegendreNode20[] = {
            -0.99312859918509492, -0.96397192727791379, -0.91223442825132591, -0.83911697182221882, -0.74633190646015079, -0.63605368072651503, -0.51086700195082710, -0.37370608871541956, -0.22778585114164508, -0.076526521133497334, 0.076526521133497334, 0.22778585114164508, 0.37370608871541956, 0.51086700195082710, 0.63605368072651503, 0.74633190646015079, 0.83911697182221882, 0.91223442825132591, 0.96397192727791379, 0.99312859918509492,
        };
        /// <summary>Gauss-Legendre 的 20 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LegendreWeight20[] = {
            0.017614007139152118, 0.040601429800386941, 0.062672048334109064, 0.083276741576704749, 0.10193011981724044, 0.11819453196151842, 0.13168863844917663, 0.14209610931838205, 0.14917298647260375, 0.15275338713072585, 0.15275338713072585, 0.14917298647260375, 0.14209610931838205, 0.13168863844917663, 0.11819453196151842, 0.10193011981724044, 0.083276741576704749, 0.062672048334109064, 0.040601429800386941, 0.017614007139152118,
        };
        /// <summary>Gauss-Legendre 的 32 点节点（升序，落在 -1 到 1 之间）。</summary>
        static constexpr Float64 LegendreNode32[] = {
            -0.99726386184948156, -0.98561151154526834, -0.96476225558750643, -0.93490607593773969, -0.89632115576605212, -0.84936761373256997, -0.79448379596794241, -0.73218211874028968, -0.66304426693021520, -0.58771575724076233, -0.50689990893222939, -0.42135127613063535, -0.33186860228212765, -0.23928736225213707, -0.14447196158279649, -0.048307665687738316, 0.048307665687738316, 0.14447196158279649, 0.23928736225213707, 0.33186860228212765,
            0.42135127613063535, 0.50689990893222939, 0.58771575724076233, 0.66304426693021520, 0.73218211874028968, 0.79448379596794241, 0.84936761373256997, 0.89632115576605212, 0.93490607593773969, 0.96476225558750643, 0.98561151154526834, 0.99726386184948156,
        };
        /// <summary>Gauss-Legendre 的 32 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LegendreWeight32[] = {
            0.0070186100094700966, 0.016274394730905671, 0.025392065309262059, 0.034273862913021433, 0.042835898022226681, 0.050998059262376176, 0.058684093478535547, 0.065822222776361847, 0.072345794108848506, 0.078193895787070306, 0.083311924226946755, 0.087652093004403811, 0.091173878695763885, 0.093844399080804566, 0.095638720079274859, 0.096540088514727801, 0.096540088514727801, 0.095638720079274859, 0.093844399080804566, 0.091173878695763885,
            0.087652093004403811, 0.083311924226946755, 0.078193895787070306, 0.072345794108848506, 0.065822222776361847, 0.058684093478535547, 0.050998059262376176, 0.042835898022226681, 0.034273862913021433, 0.025392065309262059, 0.016274394730905671, 0.0070186100094700966,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 2 点节点，升序且全部大于 0。</summary>
        static constexpr Float64 LaguerreNode2[] = {
            0.58578643762690495, 3.4142135623730950,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 2 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LaguerreWeight2[] = {
            0.85355339059327376, 0.14644660940672624,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 3 点节点，升序且全部大于 0。</summary>
        static constexpr Float64 LaguerreNode3[] = {
            0.41577455678347908, 2.2942803602790417, 6.2899450829374792,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 3 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LaguerreWeight3[] = {
            0.71109300992917302, 0.27851773356924085, 0.010389256501586136,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 4 点节点，升序且全部大于 0。</summary>
        static constexpr Float64 LaguerreNode4[] = {
            0.32254768961939231, 1.7457611011583466, 4.5366202969211280, 9.3950709123011331,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 4 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LaguerreWeight4[] = {
            0.60315410434163360, 0.35741869243779969, 0.038887908515005384, 0.00053929470556132745,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 5 点节点，升序且全部大于 0。</summary>
        static constexpr Float64 LaguerreNode5[] = {
            0.26356031971814091, 1.4134030591065168, 3.5964257710407221, 7.0858100058588376, 12.640800844275783,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 5 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LaguerreWeight5[] = {
            0.52175561058280865, 0.39866681108317593, 0.075942449681707595, 0.0036117586799220485, 2.3369972385776228e-5,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 8 点节点，升序且全部大于 0。</summary>
        static constexpr Float64 LaguerreNode8[] = {
            0.17027963230510100, 0.90370177679937991, 2.2510866298661307, 4.2667001702876588, 7.0459054023934657, 10.758516010180995, 15.740678641278005, 22.863131736889264,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 8 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LaguerreWeight8[] = {
            0.36918858934163753, 0.41878678081434296, 0.17579498663717181, 0.033343492261215652, 0.0027945362352256725, 9.0765087733582131e-5, 8.4857467162725315e-7, 1.0480011748715104e-9,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 10 点节点，升序且全部大于 0。</summary>
        static constexpr Float64 LaguerreNode10[] = {
            0.13779347054049243, 0.72945454950317050, 1.8083429017403160, 3.4014336978548995, 5.5524961400638036, 8.3301527467644967, 11.843785837900066, 16.279257831378102, 21.996585811980762, 29.920697012273892,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 10 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LaguerreWeight10[] = {
            0.30844111576502014, 0.40111992915527355, 0.21806828761180942, 0.062087456098677747, 0.0095015169751811006, 0.00075300838858753878, 2.8259233495995656e-5, 4.2493139849626864e-7, 1.8395648239796308e-9, 9.9118272196090086e-13,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 16 点节点，升序且全部大于 0。</summary>
        static constexpr Float64 LaguerreNode16[] = {
            0.087649410478927840, 0.46269632891508083, 1.1410577748312269, 2.1292836450983806, 3.4370866338932066, 5.0780186145497679, 7.0703385350482341, 9.4383143363919388, 12.214223368866159, 15.441527368781617, 19.180156856753135, 23.515905693991909, 28.578729742882140, 34.583398702286626, 41.940452647688333, 51.701160339543318,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 16 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LaguerreWeight16[] = {
            0.20615171495780099, 0.33105785495088417, 0.26579577764421415, 0.13629693429637754, 0.047328928694125219, 0.011299900080339453, 0.0018490709435263109, 0.00020427191530827846, 1.4844586873981299e-5, 6.8283193308711996e-7, 1.8810248410796732e-8, 2.8623502429738816e-10, 2.1270790332241030e-12, 6.2979670025178678e-15, 5.0504737000355128e-18, 4.1614623703728552e-22,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 20 点节点，升序且全部大于 0。</summary>
        static constexpr Float64 LaguerreNode20[] = {
            0.070539889691988753, 0.37212681800161144, 0.91658210248327356, 1.7073065310283439, 2.7491992553094321, 4.0489253138508869, 5.6151749708616165, 7.4590174536710633, 9.5943928695810968, 12.038802546964316, 14.814293442630740, 17.948895520519376, 21.478788240285011, 25.451702793186906, 29.932554631700612, 35.013434240479000, 40.833057056728571, 47.619994047346502, 55.810795750063899, 66.524416525615754,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 20 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LaguerreWeight20[] = {
            0.16874680185111386, 0.29125436200606828, 0.26668610286700129, 0.16600245326950684, 0.074826064668792371, 0.024964417309283221, 0.0062025508445722368, 0.0011449623864769082, 0.00015574177302781197, 1.5401440865224916e-5, 1.0864863665179824e-6, 5.3301209095567148e-8, 1.7579811790505820e-9, 3.7255024025123209e-11, 4.7675292515781905e-13, 3.3728442433624384e-15, 1.1550143395003988e-17, 1.5395221405823436e-20, 5.2864427255691578e-24, 1.6564566124990233e-28,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 32 点节点，升序且全部大于 0。</summary>
        static constexpr Float64 LaguerreNode32[] = {
            0.044489365833267018, 0.23452610951961854, 0.57688462930188643, 1.0724487538178176, 1.7224087764446454, 2.5283367064257949, 3.4922132730219945, 4.6164567697497674, 5.9039585041742439, 7.3581267331862411, 8.9829409242125961, 10.783018632539972, 12.763697986742725, 14.931139755522557, 17.292454336715315, 19.855860940336055, 22.630889013196774, 25.628636022459248, 28.862101816323475, 32.346629153964737,
            36.100494805751974, 40.145719771539442, 44.509207995754938, 49.224394987308639, 54.333721333396907, 59.892509162134018, 65.975377287935053, 72.687628090662709, 80.187446977913523, 88.735340417892399, 98.829542868283973, 111.75139809793770,
        };
        /// <summary>Gauss-Laguerre（alpha 为 0）的 32 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 LaguerreWeight32[] = {
            0.10921834195238497, 0.21044310793881323, 0.23521322966984801, 0.19590333597288104, 0.12998378628607176, 0.070578623865717442, 0.031760912509175070, 0.011918214834838557, 0.0037388162946115248, 0.00098080330661495513, 0.00021486491880136419, 3.9203419679879472e-5, 5.9345416128686329e-6, 7.4164045786675522e-7, 7.6045678791207815e-8, 6.3506022266258067e-9, 4.2813829710409289e-10, 2.3058994918913361e-11, 9.7993792887270941e-13, 3.2378016577292665e-14,
            8.1718234434207194e-16, 1.5421338333938234e-17, 2.1197922901636186e-19, 2.0544296737880454e-21, 1.3469825866373952e-23, 5.6612941303973594e-26, 1.4185605454630369e-28, 1.9133754944542243e-31, 1.1922487600982224e-34, 2.6715112192401370e-38, 1.3386169421062563e-42, 4.5105361938989742e-48,
        };
        /// <summary>Gauss-Hermite 的 2 点节点，升序且关于 0 对称。</summary>
        static constexpr Float64 HermiteNode2[] = {
            -0.70710678118654752, 0.70710678118654752,
        };
        /// <summary>Gauss-Hermite 的 2 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 HermiteWeight2[] = {
            0.88622692545275801, 0.88622692545275801,
        };
        /// <summary>Gauss-Hermite 的 3 点节点，升序且关于 0 对称。</summary>
        static constexpr Float64 HermiteNode3[] = {
            -1.2247448713915890, 0.0, 1.2247448713915890,
        };
        /// <summary>Gauss-Hermite 的 3 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 HermiteWeight3[] = {
            0.29540897515091934, 1.1816359006036774, 0.29540897515091934,
        };
        /// <summary>Gauss-Hermite 的 4 点节点，升序且关于 0 对称。</summary>
        static constexpr Float64 HermiteNode4[] = {
            -1.6506801238857846, -0.52464762327529032, 0.52464762327529032, 1.6506801238857846,
        };
        /// <summary>Gauss-Hermite 的 4 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 HermiteWeight4[] = {
            0.081312835447245177, 0.80491409000551284, 0.80491409000551284, 0.081312835447245177,
        };
        /// <summary>Gauss-Hermite 的 5 点节点，升序且关于 0 对称。</summary>
        static constexpr Float64 HermiteNode5[] = {
            -2.0201828704560856, -0.95857246461381851, 0.0, 0.95857246461381851, 2.0201828704560856,
        };
        /// <summary>Gauss-Hermite 的 5 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 HermiteWeight5[] = {
            0.019953242059045913, 0.39361932315224116, 0.94530872048294188, 0.39361932315224116, 0.019953242059045913,
        };
        /// <summary>Gauss-Hermite 的 8 点节点，升序且关于 0 对称。</summary>
        static constexpr Float64 HermiteNode8[] = {
            -2.9306374202572440, -1.9816567566958429, -1.1571937124467802, -0.38118699020732212, 0.38118699020732212, 1.1571937124467802, 1.9816567566958429, 2.9306374202572440,
        };
        /// <summary>Gauss-Hermite 的 8 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 HermiteWeight8[] = {
            0.00019960407221136762, 0.017077983007413475, 0.20780232581489188, 0.66114701255824129, 0.66114701255824129, 0.20780232581489188, 0.017077983007413475, 0.00019960407221136762,
        };
        /// <summary>Gauss-Hermite 的 10 点节点，升序且关于 0 对称。</summary>
        static constexpr Float64 HermiteNode10[] = {
            -3.4361591188377376, -2.5327316742327898, -1.7566836492998818, -1.0366108297895137, -0.34290132722370461, 0.34290132722370461, 1.0366108297895137, 1.7566836492998818, 2.5327316742327898, 3.4361591188377376,
        };
        /// <summary>Gauss-Hermite 的 10 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 HermiteWeight10[] = {
            7.6404328552326206e-6, 0.0013436457467812327, 0.033874394455481063, 0.24013861108231469, 0.61086263373532580, 0.61086263373532580, 0.24013861108231469, 0.033874394455481063, 0.0013436457467812327, 7.6404328552326206e-6,
        };
        /// <summary>Gauss-Hermite 的 16 点节点，升序且关于 0 对称。</summary>
        static constexpr Float64 HermiteNode16[] = {
            -4.6887389393058184, -3.8694479048601227, -3.1769991619799560, -2.5462021578474814, -1.9517879909162540, -1.3802585391988808, -0.82295144914465589, -0.27348104613815245, 0.27348104613815245, 0.82295144914465589, 1.3802585391988808, 1.9517879909162540, 2.5462021578474814, 3.1769991619799560, 3.8694479048601227, 4.6887389393058184,
        };
        /// <summary>Gauss-Hermite 的 16 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 HermiteWeight16[] = {
            2.6548074740111822e-10, 2.3209808448652107e-7, 2.7118600925378815e-5, 0.00093228400862418053, 0.012880311535509974, 0.083810041398985829, 0.28064745852853368, 0.50792947901661374, 0.50792947901661374, 0.28064745852853368, 0.083810041398985829, 0.012880311535509974, 0.00093228400862418053, 2.7118600925378815e-5, 2.3209808448652107e-7, 2.6548074740111822e-10,
        };
        /// <summary>Gauss-Hermite 的 20 点节点，升序且关于 0 对称。</summary>
        static constexpr Float64 HermiteNode20[] = {
            -5.3874808900112329, -4.6036824495507443, -3.9447640401156252, -3.3478545673832163, -2.7888060584281305, -2.2549740020892755, -1.7385377121165862, -1.2340762153953230, -0.73747372854539436, -0.24534070830090125, 0.24534070830090125, 0.73747372854539436, 1.2340762153953230, 1.7385377121165862, 2.2549740020892755, 2.7888060584281305, 3.3478545673832163, 3.9447640401156252, 4.6036824495507443, 5.3874808900112329,
        };
        /// <summary>Gauss-Hermite 的 20 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 HermiteWeight20[] = {
            2.2293936455341513e-13, 4.3993409922731806e-10, 1.0860693707692817e-7, 7.8025564785320637e-6, 0.00022833863601635397, 0.0032437733422378618, 0.024810520887463611, 0.10901720602002332, 0.28667550536283413, 0.46224366960061009, 0.46224366960061009, 0.28667550536283413, 0.10901720602002332, 0.024810520887463611, 0.0032437733422378618, 0.00022833863601635397, 7.8025564785320637e-6, 1.0860693707692817e-7, 4.3993409922731806e-10, 2.2293936455341513e-13,
        };
        /// <summary>Gauss-Hermite 的 32 点节点，升序且关于 0 对称。</summary>
        static constexpr Float64 HermiteNode32[] = {
            -7.1258139098307276, -6.4094981492696604, -5.8122259495159138, -5.2755509865158801, -4.7771645035025964, -4.3055479533511984, -3.8537554854714446, -3.4171674928185707, -2.9924908250023742, -2.5772495377323175, -2.1694991836061122, -1.7676541094632016, -1.3703764109528718, -0.97650046358968284, -0.58497876543593245, -0.19484074156939933, 0.19484074156939933, 0.58497876543593245, 0.97650046358968284, 1.3703764109528718,
            1.7676541094632016, 2.1694991836061122, 2.5772495377323175, 2.9924908250023742, 3.4171674928185707, 3.8537554854714446, 4.3055479533511984, 4.7771645035025964, 5.2755509865158801, 5.8122259495159138, 6.4094981492696604, 7.1258139098307276,
        };
        /// <summary>Gauss-Hermite 的 32 点权重，与同名节点表逐项对应。</summary>
        static constexpr Float64 HermiteWeight32[] = {
            7.3106764273841624e-23, 9.2317365365182922e-19, 1.1973440170928487e-15, 4.2150102113264476e-13, 5.9332914633966386e-11, 4.0988321647708966e-9, 1.5741677925455940e-7, 3.6505851295623761e-6, 5.4165840618199826e-5, 0.00053626836552797205, 0.0036548903266544281, 0.017553428831573430, 0.060458130955912614, 0.15126973407664248, 0.27745814230252990, 0.37523835259280239, 0.37523835259280239, 0.27745814230252990, 0.15126973407664248, 0.060458130955912614,
            0.017553428831573430, 0.0036548903266544281, 0.00053626836552797205, 5.4165840618199826e-5, 3.6505851295623761e-6, 1.5741677925455940e-7, 4.0988321647708966e-9, 5.9332914633966386e-11, 4.2150102113264476e-13, 1.1973440170928487e-15, 9.2317365365182922e-19, 7.3106764273841624e-23,
        };
        /// <summary>G7K15 的 15 个 Kronrod 节点（升序）。其中 7 个同时是 7 点 Gauss 节点。</summary>
        static constexpr Float64 KronrodNode15[] = {
            -0.99145537112081264, -0.94910791234275852, -0.86486442335976907, -0.74153118559939444, -0.58608723546769113, -0.40584515137739717, -0.20778495500789847, 0.0, 0.20778495500789847, 0.40584515137739717, 0.58608723546769113, 0.74153118559939444, 0.86486442335976907, 0.94910791234275852, 0.99145537112081264,
        };
        /// <summary>15 个 Kronrod 权重，与 <c>KronrodNode15</c> 逐项对应，全部为正。</summary>
        static constexpr Float64 KronrodWeight15[] = {
            0.022935322010529225, 0.063092092629978553, 0.10479001032225018, 0.14065325971552592, 0.16900472663926790, 0.19035057806478541, 0.20443294007529889, 0.20948214108472783, 0.20443294007529889, 0.19035057806478541, 0.16900472663926790, 0.14065325971552592, 0.10479001032225018, 0.063092092629978553, 0.022935322010529225,
        };
        /// <summary>与 <c>KronrodNode15</c> 对齐的 7 点 Gauss 权重，非 Gauss 节点的位置填 0。</summary>
        static constexpr Float64 KronrodGaussWeight15[] = {
            0.0, 0.12948496616886969, 0.0, 0.27970539148927667, 0.0, 0.38183005050511894, 0.0, 0.41795918367346939, 0.0, 0.38183005050511894, 0.0, 0.27970539148927667, 0.0, 0.12948496616886969, 0.0,
        };

    private:

        /// <summary>参数预检：端点不能是 NaN；退化区间直接给出 0；要求有限时端点不能是无穷。</summary>
        /// <param name="a">积分下限。</param>
        /// <param name="b">积分上限。</param>
        /// <param name="guard">输出参数：被拦截时写入调用者应当原样返回的结果。</param>
        /// <param name="requireFinite">是否要求两端有限；走无穷换元的调用者传 false。</param>
        /// <returns>两端合法且区间非退化时返回 true，此时 <paramref name="guard"/> 不被使用。</returns>
        static bool BeginInterval(Float64 a, Float64 b, QuadratureResult& guard, bool requireFinite) noexcept
        {
            if (std::isnan(a) || std::isnan(b)) { guard = QuadratureResult{}; return false; }
            if (requireFinite && (!IsFinite(a) || !IsFinite(b))) { guard = QuadratureResult{}; return false; }
            if (a == b)
            {
                // 退化区间：积分值为 0，且一次被积函数都不必求值。
                guard = QuadratureResult{};
                guard.Converged = true;
                return false;
            }
            return true;
        }

        // ---- 区间换元：所有无穷区间都在这里折成 (-1, 1) ----------------------

        template <typename TFunction>
        /// <summary>类型 <c>LinearMap</c>：职责与用法见下列公开成员。</summary>
        struct LinearMap
        {
            /// <summary>字段 <c>Function</c>：保存所属类型的状态。</summary>
            TFunction& Function;
            /// <summary>字段 <c>Origin</c>：保存所属类型的状态。</summary>
            Float64 Origin;
            /// <summary>字段 <c>Scale</c>：保存所属类型的状态。</summary>
            Float64 Scale;

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Float64 operator()(Float64 t) { return Function(Origin + Scale * t) * Scale; }
        };

        // (a, +inf)：x = a + (1 + t) / (1 - t)，雅可比 2 / (1 - t)^2。
        template <typename TFunction>
        /// <summary>类型 <c>RightInfinityMap</c>：职责与用法见下列公开成员。</summary>
        struct RightInfinityMap
        {
            /// <summary>字段 <c>Function</c>：保存所属类型的状态。</summary>
            TFunction& Function;
            /// <summary>字段 <c>Lower</c>：保存所属类型的状态。</summary>
            Float64 Lower;

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Float64 operator()(Float64 t)
            {
                const Float64 gap = 1.0 - t;
                return Function(Lower + (1.0 + t) / gap) * (2.0 / (gap * gap));
            }
        };

        // (-inf, b)：x = b - (1 + t) / (1 - t)，与右半无限镜像。
        template <typename TFunction>
        /// <summary>类型 <c>LeftInfinityMap</c>：职责与用法见下列公开成员。</summary>
        struct LeftInfinityMap
        {
            /// <summary>字段 <c>Function</c>：保存所属类型的状态。</summary>
            TFunction& Function;
            /// <summary>字段 <c>Upper</c>：保存所属类型的状态。</summary>
            Float64 Upper;

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Float64 operator()(Float64 t)
            {
                const Float64 gap = 1.0 - t;
                return Function(Upper - (1.0 + t) / gap) * (2.0 / (gap * gap));
            }
        };

        // (-inf, inf)：x = t / (1 - t^2)，雅可比 (1 + t^2) / (1 - t^2)^2。
        template <typename TFunction>
        /// <summary>类型 <c>BothInfinityMap</c>：职责与用法见下列公开成员。</summary>
        struct BothInfinityMap
        {
            /// <summary>字段 <c>Function</c>：保存所属类型的状态。</summary>
            TFunction& Function;

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Float64 operator()(Float64 t)
            {
                const Float64 denominator = 1.0 - t * t;
                return Function(t / denominator) * ((1.0 + t * t) / (denominator * denominator));
            }
        };

        // ---- G7K15 ----------------------------------------------------------

        /// <summary>在 [-1, 1] 上算一次 G7K15；返回 false 表示出现了 inf 或 NaN。</summary>
        template <typename TEvaluator>
        static bool EvaluateKronrodOnUnitInterval(TEvaluator& evaluator, Float64& kronrod, Float64& gauss)
        {
            Float64 kronrodSum = 0.0;
            Float64 gaussSum = 0.0;
            bool finite = true;
            for (SizeType index = 0; index < 15; ++index)
            {
                const Float64 value = evaluator(KronrodNode15[index]);
                finite = finite && IsFinite(value);
                kronrodSum += KronrodWeight15[index] * value;
                gaussSum += KronrodGaussWeight15[index] * value;
            }
            kronrod = kronrodSum;
            gauss = gaussSum;
            return finite;
        }

        /// <summary>按端点是否为无穷选择换元，再在 [-1, 1] 上做一次 G7K15。</summary>
        template <typename TEvaluator>
        static QuadratureResult GaussKronrodCore(TEvaluator& evaluator, Float64 a, Float64 b,
                                                 Int32& evaluations)
        {
            if (std::isnan(a) || std::isnan(b)) { return QuadratureResult{}; }
            if (a == b)
            {
                QuadratureResult degenerate;
                degenerate.Converged = true;
                return degenerate;
            }
            Float64 kronrod = 0.0;
            Float64 gauss = 0.0;
            bool finite = true;
            if (IsFinite(a) && IsFinite(b))
            {
                LinearMap<TEvaluator> mapped{evaluator, 0.5 * (a + b), 0.5 * (b - a)};
                finite = EvaluateKronrodOnUnitInterval(mapped, kronrod, gauss);
            }
            else if (IsFinite(a) && b > 0.0)
            {
                RightInfinityMap<TEvaluator> mapped{evaluator, a};
                finite = EvaluateKronrodOnUnitInterval(mapped, kronrod, gauss);
            }
            else if (a < 0.0 && IsFinite(b))
            {
                LeftInfinityMap<TEvaluator> mapped{evaluator, b};
                finite = EvaluateKronrodOnUnitInterval(mapped, kronrod, gauss);
            }
            else if (a < 0.0 && b > 0.0)
            {
                BothInfinityMap<TEvaluator> mapped{evaluator};
                finite = EvaluateKronrodOnUnitInterval(mapped, kronrod, gauss);
            }
            else
            {
                // a = +inf 或 b = -inf：区间为空，没有可积的量。
                return QuadratureResult{};
            }

            QuadratureResult result;
            result.Value = kronrod;
            result.EstimatedError = finite ? Abs(kronrod - gauss) : std::numeric_limits<Float64>::infinity();
            result.Evaluations = evaluations;
            result.Converged = finite;
            return result;
        }

        // ---- 自适应 G7K15 ----------------------------------------------------

        /// <summary>自适应积分里一个子区间的记账单元：端点、Kronrod 值、误差估计与二分深度。</summary>
        struct AdaptivePanel
        {
            /// <summary>字段 <c>Low</c>：保存所属类型的状态。</summary>
            Float64 Low = 0.0;
            /// <summary>字段 <c>High</c>：保存所属类型的状态。</summary>
            Float64 High = 0.0;
            /// <summary>字段 <c>Kronrod</c>：保存所属类型的状态。</summary>
            Float64 Kronrod = 0.0;
            /// <summary>字段 <c>Error</c>：保存所属类型的状态。</summary>
            Float64 Error = 0.0;
            /// <summary>字段 <c>Depth</c>：保存所属类型的状态。</summary>
            Int32 Depth = 0;
        };

        // 最大堆：误差最大的排在下标 0，每次二分总先处理最差的子区间。
        static bool PanelLess(const AdaptivePanel& left, const AdaptivePanel& right) noexcept
        {
            return left.Error < right.Error;
        }

        static void HeapPush(Collections::SmallVector<AdaptivePanel, 32>& heap, const AdaptivePanel& panel)
        {
            heap.PushBack(panel);
            SizeType index = heap.Count() - 1;
            while (index > 0)
            {
                const SizeType parent = (index - 1) / 2;
                if (!PanelLess(heap[parent], heap[index])) { break; }
                const AdaptivePanel temporary = heap[parent];
                heap[parent] = heap[index];
                heap[index] = temporary;
                index = parent;
            }
        }

        static AdaptivePanel HeapPop(Collections::SmallVector<AdaptivePanel, 32>& heap)
        {
            const AdaptivePanel top = heap[0];
            heap[0] = heap[heap.Count() - 1];
            heap.PopBack();
            const SizeType count = heap.Count();
            SizeType index = 0;
            while (true)
            {
                const SizeType left = 2 * index + 1;
                if (left >= count) { break; }
                const SizeType right = left + 1;
                const SizeType largest = (right < count && PanelLess(heap[left], heap[right])) ? right : left;
                if (!PanelLess(heap[index], heap[largest])) { break; }
                const AdaptivePanel temporary = heap[index];
                heap[index] = heap[largest];
                heap[largest] = temporary;
                index = largest;
            }
            return top;
        }

        /// <summary>在 [-1, 1] 上对一个子区间做 G7K15，写入 Kronrod 值与误差估计。</summary>
        template <typename TEvaluator>
        static bool RefinePanel(TEvaluator& evaluator, AdaptivePanel& panel)
        {
            const Float64 centre = 0.5 * (panel.Low + panel.High);
            const Float64 halfWidth = 0.5 * (panel.High - panel.Low);
            Float64 kronrodSum = 0.0;
            Float64 gaussSum = 0.0;
            bool finite = true;
            for (SizeType index = 0; index < 15; ++index)
            {
                const Float64 value = evaluator(centre + halfWidth * KronrodNode15[index]);
                finite = finite && IsFinite(value);
                kronrodSum += KronrodWeight15[index] * value;
                gaussSum += KronrodGaussWeight15[index] * value;
            }
            panel.Kronrod = kronrodSum * halfWidth;
            panel.Error = finite ? Abs((kronrodSum - gaussSum) * halfWidth)
                                 : std::numeric_limits<Float64>::infinity();
            return finite;
        }

        /// <summary>把整个积分过程当成一次堆驱动的二分，并如实报告失败原因。</summary>
        template <typename TEvaluator>
        static QuadratureResult AdaptiveCore(TEvaluator& evaluator, Float64 absoluteTolerance,
                                             Float64 relativeTolerance, SizeType maxDepth,
                                             Int32& evaluations)
        {
            AdaptivePanel root;
            root.Low = -1.0;
            root.High = 1.0;
            if (!RefinePanel(evaluator, root))
            {
                QuadratureResult poisoned;
                poisoned.Value = root.Kronrod;
                poisoned.EstimatedError = std::numeric_limits<Float64>::infinity();
                poisoned.Evaluations = evaluations;
                return poisoned;
            }

            const SizeType depthLimit = maxDepth < 1 ? 1 : maxDepth;
            Collections::SmallVector<AdaptivePanel, 32> heap;
            HeapPush(heap, root);
            Float64 total = root.Kronrod;
            Float64 totalError = root.Error;
            bool stalled = false;

            while (heap.Count() > 0)
            {
                const Float64 scale = Abs(total);
                const Float64 threshold = absoluteTolerance > relativeTolerance * scale
                                        ? absoluteTolerance
                                        : relativeTolerance * scale;
                if (totalError <= threshold) { break; }

                const AdaptivePanel worst = HeapPop(heap);
                const Float64 middle = 0.5 * (worst.Low + worst.High);
                const bool splittable = middle > worst.Low && middle < worst.High;
                if (worst.Depth >= static_cast<Int32>(depthLimit) || !splittable)
                {
                    // 深度用尽或浮点已经分不开：误差无法再降，留在总和里如实报告。
                    stalled = true;
                    break;
                }

                AdaptivePanel left;
                left.Low = worst.Low;
                left.High = middle;
                left.Depth = worst.Depth + 1;
                AdaptivePanel right;
                right.Low = middle;
                right.High = worst.High;
                right.Depth = worst.Depth + 1;
                if (!RefinePanel(evaluator, left) || !RefinePanel(evaluator, right))
                {
                    QuadratureResult poisoned;
                    poisoned.Value = total;
                    poisoned.EstimatedError = std::numeric_limits<Float64>::infinity();
                    poisoned.Evaluations = evaluations;
                    return poisoned;
                }

                // 注意：不能因为「这次二分没有降低局部误差」就放弃。振荡被积函数的
                // 局部误差估计本来就不单调，那样会让可积函数被误判为不收敛。唯一
                // 的提前终止条件是深度用尽或浮点已经分不开（上面两处）。
                total += (left.Kronrod + right.Kronrod) - worst.Kronrod;
                totalError += (left.Error + right.Error) - worst.Error;
                HeapPush(heap, left);
                HeapPush(heap, right);
            }

            const Float64 scale = Abs(total);
            const Float64 threshold = absoluteTolerance > relativeTolerance * scale ? absoluteTolerance
                                                                                  : relativeTolerance * scale;
            QuadratureResult result;
            result.Value = total;
            result.EstimatedError = totalError;
            result.Evaluations = evaluations;
            result.Converged = !stalled && totalError <= threshold && IsFinite(total);
            return result;
        }

        /// <summary>处理反转区间与无穷端点，然后交给 <c>AdaptiveCore</c>。</summary>
        template <typename TEvaluator>
        static QuadratureResult AdaptiveDispatch(TEvaluator& evaluator, Float64 a, Float64 b,
                                                 Float64 absoluteTolerance, Float64 relativeTolerance,
                                                 SizeType maxDepth, Int32& evaluations)
        {
            QuadratureResult guard;
            if (!BeginInterval(a, b, guard, false)) { return guard; }
            if (!(absoluteTolerance >= 0.0) || !(relativeTolerance >= 0.0)) { return QuadratureResult{}; }

            if (IsFinite(a) && IsFinite(b))
            {
                const Float64 low = a < b ? a : b;
                const Float64 high = a < b ? b : a;
                LinearMap<TEvaluator> mapped{evaluator, 0.5 * (low + high), 0.5 * (high - low)};
                QuadratureResult result =
                    AdaptiveCore(mapped, absoluteTolerance, relativeTolerance, maxDepth, evaluations);
                if (a > b) { result.Value = -result.Value; }
                return result;
            }
            if (IsFinite(a) && b > 0.0)
            {
                RightInfinityMap<TEvaluator> mapped{evaluator, a};
                return AdaptiveCore(mapped, absoluteTolerance, relativeTolerance, maxDepth, evaluations);
            }
            if (a < 0.0 && IsFinite(b))
            {
                LeftInfinityMap<TEvaluator> mapped{evaluator, b};
                return AdaptiveCore(mapped, absoluteTolerance, relativeTolerance, maxDepth, evaluations);
            }
            if (a < 0.0 && b > 0.0)
            {
                BothInfinityMap<TEvaluator> mapped{evaluator};
                return AdaptiveCore(mapped, absoluteTolerance, relativeTolerance, maxDepth, evaluations);
            }
            return QuadratureResult{};
        }

        // ---- 复化 Newton-Cotes ----------------------------------------------

        /// <summary>子区间个数的上限，防止一次调用跑出天文数字的循环。</summary>
        static SizeType ClampPanels(SizeType panels) noexcept
        {
            constexpr SizeType limit = SizeType(1) << 24;
            if (panels < 1) { return 1; }
            return panels > limit ? limit : panels;
        }

        /// <summary>一次算出 T(p) 与 T(2p)，用 |T(2p) - T(p)| / 3 做误差估计。</summary>
        template <typename TEvaluator>
        static QuadratureResult TrapezoidalCore(TEvaluator& evaluator, Float64 a, Float64 b,
                                                SizeType panels, Int32& evaluations)
        {
            QuadratureResult guard;
            if (!BeginInterval(a, b, guard, true)) { return guard; }
            const SizeType count = ClampPanels(panels);
            const Float64 step = (b - a) / static_cast<Float64>(count);
            Float64 coarse = 0.5 * (evaluator(a) + evaluator(b));
            for (SizeType index = 1; index < count; ++index)
            {
                coarse += evaluator(a + static_cast<Float64>(index) * step);
            }
            Float64 middle = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                middle += evaluator(a + (static_cast<Float64>(index) + 0.5) * step);
            }
            const Float64 coarseValue = coarse * step;
            const Float64 fineValue = 0.5 * coarseValue + 0.5 * step * middle;

            QuadratureResult result;
            result.Value = fineValue;
            result.EstimatedError = Abs(fineValue - coarseValue) / 3.0;
            result.Evaluations = evaluations;
            result.Converged = IsFinite(fineValue) && IsFinite(coarseValue);
            return result;
        }

        /// <summary>一次算出 S(p) 与 S(2p)，用 |S(2p) - S(p)| / 15 做误差估计。</summary>
        template <typename TEvaluator>
        static QuadratureResult SimpsonCore(TEvaluator& evaluator, Float64 a, Float64 b, SizeType panels,
                                            Int32& evaluations)
        {
            QuadratureResult guard;
            if (!BeginInterval(a, b, guard, true)) { return guard; }
            SizeType count = ClampPanels(panels < 2 ? 2 : panels);
            if ((count % 2) != 0) { ++count; }
            const Float64 step = (b - a) / static_cast<Float64>(count);
            const Float64 ends = evaluator(a) + evaluator(b);
            Float64 odd = 0.0;
            Float64 even = 0.0;
            for (SizeType index = 1; index < count; ++index)
            {
                const Float64 value = evaluator(a + static_cast<Float64>(index) * step);
                if ((index % 2) != 0) { odd += value; }
                else { even += value; }
            }
            const Float64 coarseValue = step / 3.0 * (ends + 4.0 * odd + 2.0 * even);
            Float64 midpoints = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                midpoints += evaluator(a + (static_cast<Float64>(index) + 0.5) * step);
            }
            // S(2p) 的点集是 S(p) 的中点加上原有网点：权重 4 归中点、2 归原点。
            const Float64 fineValue = step / 6.0 * (ends + 4.0 * midpoints + 2.0 * odd + 2.0 * even);

            QuadratureResult result;
            result.Value = fineValue;
            result.EstimatedError = Abs(fineValue - coarseValue) / 15.0;
            result.Evaluations = evaluations;
            result.Converged = IsFinite(fineValue) && IsFinite(coarseValue);
            return result;
        }

        // ---- 固定阶 Gauss 规则：阶数到表的映射 -------------------------------

        // 一行就是一条规则。三个族共用同一段查找代码，省掉三份重复的 switch。
        /// <summary>类型 <c>RuleEntry</c>：职责与用法见下列公开成员。</summary>
        struct RuleEntry
        {
            /// <summary>字段 <c>Order</c>：保存所属类型的状态。</summary>
            SizeType Order;
            /// <summary>字段 <c>Nodes</c>：保存所属类型的状态。</summary>
            const Float64* Nodes;
            /// <summary>字段 <c>Weights</c>：保存所属类型的状态。</summary>
            const Float64* Weights;
        };

        static constexpr RuleEntry LegendreRules[] = {
            {2, LegendreNode2, LegendreWeight2},     {3, LegendreNode3, LegendreWeight3},
            {4, LegendreNode4, LegendreWeight4},     {5, LegendreNode5, LegendreWeight5},
            {8, LegendreNode8, LegendreWeight8},     {10, LegendreNode10, LegendreWeight10},
            {16, LegendreNode16, LegendreWeight16},  {20, LegendreNode20, LegendreWeight20},
            {32, LegendreNode32, LegendreWeight32},
        };

        static constexpr RuleEntry LaguerreRules[] = {
            {2, LaguerreNode2, LaguerreWeight2},     {3, LaguerreNode3, LaguerreWeight3},
            {4, LaguerreNode4, LaguerreWeight4},     {5, LaguerreNode5, LaguerreWeight5},
            {8, LaguerreNode8, LaguerreWeight8},     {10, LaguerreNode10, LaguerreWeight10},
            {16, LaguerreNode16, LaguerreWeight16},  {20, LaguerreNode20, LaguerreWeight20},
            {32, LaguerreNode32, LaguerreWeight32},
        };

        static constexpr RuleEntry HermiteRules[] = {
            {2, HermiteNode2, HermiteWeight2},       {3, HermiteNode3, HermiteWeight3},
            {4, HermiteNode4, HermiteWeight4},       {5, HermiteNode5, HermiteWeight5},
            {8, HermiteNode8, HermiteWeight8},       {10, HermiteNode10, HermiteWeight10},
            {16, HermiteNode16, HermiteWeight16},    {20, HermiteNode20, HermiteWeight20},
            {32, HermiteNode32, HermiteWeight32},
        };

        /// <summary>在规则表里按阶数线性查找（表只有 9 项，线性扫描比二分更快）。</summary>
        template <SizeType Count>
        static bool LookupRule(const RuleEntry (&entries)[Count], SizeType order,
                               QuadratureRule& rule) noexcept
        {
            for (SizeType index = 0; index < Count; ++index)
            {
                if (entries[index].Order != order) { continue; }
                rule.Nodes = entries[index].Nodes;
                rule.Weights = entries[index].Weights;
                rule.Count = order;
                return true;
            }
            rule = QuadratureRule{};
            return false;
        }

        // ---- 固定阶 Gauss 规则：求和 ----------------------------------------

        /// <summary>n 点 Gauss-Legendre：[-1, 1] 的规则经线性换元搬到 [a, b]。</summary>
        template <typename TEvaluator>
        static QuadratureResult GaussLegendreCore(TEvaluator& evaluator, Float64 a, Float64 b,
                                                  SizeType order, Int32& evaluations)
        {
            QuadratureRule rule;
            QuadratureResult guard;
            if (!LookupRule(LegendreRules, order, rule) || !BeginInterval(a, b, guard, true)) { return guard; }
            const Float64 origin = 0.5 * (a + b);
            const Float64 scale = 0.5 * (b - a);
            Float64 sum = 0.0;
            for (SizeType index = 0; index < rule.Count; ++index)
            {
                sum += rule.Weights[index] * evaluator(origin + scale * rule.Nodes[index]);
            }
            guard.Value = sum * scale;
            guard.Evaluations = evaluations;
            guard.Converged = IsFinite(guard.Value);
            return guard;
        }

        /// <summary>n 点 Gauss-Laguerre：alpha 不为 0 时把 x^alpha 并进被积函数。</summary>
        template <typename TEvaluator>
        static QuadratureResult GaussLaguerreCore(TEvaluator& evaluator, Float64 alpha, SizeType order,
                                                  Int32& evaluations)
        {
            QuadratureRule rule;
            if (!LookupRule(LaguerreRules, order, rule) || !(alpha > -1.0)) { return QuadratureResult{}; }
            Float64 sum = 0.0;
            for (SizeType index = 0; index < rule.Count; ++index)
            {
                const Float64 point = rule.Nodes[index];
                Float64 value = evaluator(point);
                if (alpha != 0.0) { value *= std::pow(point, alpha); }
                sum += rule.Weights[index] * value;
            }
            QuadratureResult result;
            result.Value = sum;
            result.Evaluations = evaluations;
            result.Converged = IsFinite(sum);
            return result;
        }

        /// <summary>n 点 Gauss-Hermite：权重已经把 e^-(x^2) 含进去了。</summary>
        template <typename TEvaluator>
        static QuadratureResult GaussHermiteCore(TEvaluator& evaluator, SizeType order, Int32& evaluations)
        {
            QuadratureRule rule;
            if (!LookupRule(HermiteRules, order, rule)) { return QuadratureResult{}; }
            Float64 sum = 0.0;
            for (SizeType index = 0; index < rule.Count; ++index)
            {
                sum += rule.Weights[index] * evaluator(rule.Nodes[index]);
            }
            QuadratureResult result;
            result.Value = sum;
            result.Evaluations = evaluations;
            result.Converged = IsFinite(sum);
            return result;
        }

        // ---- Romberg --------------------------------------------------------

        /// <summary>复化梯形逐层加密，每层做一列 Richardson 外推。</summary>
        template <typename TEvaluator>
        static QuadratureResult RombergCore(TEvaluator& evaluator, Float64 a, Float64 b,
                                            SizeType maxIterations, Float64 tolerance, Int32& evaluations)
        {
            QuadratureResult guard;
            if (!BeginInterval(a, b, guard, true)) { return guard; }
            constexpr SizeType maxRows = 20;
            bool negate = false;
            if (a > b)
            {
                const Float64 swap = a;
                a = b;
                b = swap;
                negate = true;
            }
            const SizeType rows = maxIterations < 1 ? 1 : (maxIterations > maxRows ? maxRows : maxIterations);
            const Float64 target = tolerance > 0.0 ? tolerance : 0.0;

            Float64 table[maxRows][maxRows] = {};
            const Float64 width = b - a;
            table[0][0] = 0.5 * width * (evaluator(a) + evaluator(b));
            Float64 value = table[0][0];
            Float64 error = std::numeric_limits<Float64>::infinity();
            bool converged = rows == 1;
            for (SizeType row = 1; row < rows && !converged; ++row)
            {
                // 第 row 层步长 width / 2^row，新增点全部落在上一层区间的中点上。
                const Float64 step = std::ldexp(width, -static_cast<int>(row));
                const SizeType newPoints = SizeType(1) << (row - 1);
                Float64 sum = 0.0;
                for (SizeType index = 0; index < newPoints; ++index)
                {
                    sum += evaluator(a + (static_cast<Float64>(index) + 0.5) * 2.0 * step);
                }
                table[row][0] = 0.5 * table[row - 1][0] + step * sum;
                Float64 power = 1.0;
                for (SizeType column = 1; column <= row; ++column)
                {
                    power *= 4.0;
                    table[row][column] = table[row][column - 1]
                                       + (table[row][column - 1] - table[row - 1][column - 1]) / (power - 1.0);
                }
                value = table[row][row];
                error = Abs(value - table[row - 1][row - 1]);
                converged = IsFinite(value) && error <= target * (1.0 + Abs(value));
            }

            QuadratureResult result;
            result.Value = negate ? -value : value;
            result.EstimatedError = error;
            result.Evaluations = evaluations;
            result.Converged = converged && IsFinite(value);
            return result;
        }

        // ---- 双指数变换 ------------------------------------------------------

        /// <summary>
        /// 双指数变换的公共骨架：步长逐层减半，靠相邻两层的差判定收敛。
        /// </summary>
        /// <remarks>
        /// 变换由 <typeparamref name="TTransform"/> 提供两个静态函数：
        /// <c>CentreWeight(halfWidth)</c> 给出 t 为 0 处的权重系数，
        /// <c>GapAndWeight(t, halfWidth, weight)</c> 给出 t 处的「节点到最近端点的距离」
        /// 与未乘步长的权重。
        /// 这里刻意用「到端点的距离」而不是「到中点的偏移」：双精度下 tanh(u) 在
        /// u 超过 19 之后恒等于 1，用偏移算出的节点会全部并到同一个浮点数上，
        /// x^(-1/2) 这种端点奇点因此在 1e-8 处卡住。gap 不含减法抵消，能一直
        /// 走到非规格化数，于是节点保持互不相同。
        /// 终止条件同样不用「权重小于 eps * 当前和」：端点奇异时 w 趋 0 而 f 趋无穷，
        /// 被丢掉的尾部恰好是贡献最大的一段；改为「gap 已经不再变化」。
        /// </remarks>
        template <typename TEvaluator, typename TTransform>
        static QuadratureResult ExponentialCore(TEvaluator& evaluator, Float64 a, Float64 b,
                                                Float64 tolerance, SizeType maxLevels,
                                                Int32& evaluations)
        {
            QuadratureResult guard;
            if (!BeginInterval(a, b, guard, true)) { return guard; }
            const Float64 target = tolerance > 0.0 ? tolerance : 0.0;
            const Float64 origin = 0.5 * (a + b);
            const Float64 halfWidth = 0.5 * (b - a);
            const SizeType levels = maxLevels < 1 ? 1 : (maxLevels > 16 ? 16 : maxLevels);

            Float64 previous = 0.0;
            Float64 value = 0.0;
            Float64 error = std::numeric_limits<Float64>::infinity();
            bool converged = false;
            for (SizeType level = 1; level <= levels; ++level)
            {
                const Float64 step = std::ldexp(1.0, -static_cast<int>(level));
                Float64 sum = step * TTransform::CentreWeight(halfWidth) * evaluator(origin);
                Float64 previousGap = halfWidth;
                for (SizeType index = 1;; ++index)
                {
                    Float64 weight = 0.0;
                    const Float64 gap =
                        TTransform::GapAndWeight(static_cast<Float64>(index) * step, halfWidth, weight);
                    // 三重终止：gap 不再缩小（变换饱和）、gap 已到区间半宽的 1e-280
                    // （再往里 f 的奇点会让乘积溢出）、或权重彻底下溢。
                    if (!(gap < previousGap) || !(gap > halfWidth * 1e-280) || !(weight > 0.0)) { break; }
                    previousGap = gap;
                    const Float64 upper = b - gap;
                    const Float64 lower = a + gap;
                    // 两个端点必须各自判定合法性：b - gap 在 gap 小于 ulp(b) 时会舍入回 b，
                    // 而 a + gap 那一刻仍然精确可表示。若绑在一起检查，上端点的舍入会
                    // 连带截断下端点的奇异尾部（x^(-1/2) 会丢掉 2 sqrt(ulp) 的贡献）。
                    const bool upperUsable = upper < b && upper > a;
                    const bool lowerUsable = lower > a && lower < b;
                    if (!upperUsable && !lowerUsable) { break; }
                    Float64 contribution = 0.0;
                    if (upperUsable) { contribution += evaluator(upper); }
                    if (lowerUsable) { contribution += evaluator(lower); }
                    sum += step * weight * contribution;
                }
                value = sum;
                if (level > 1)
                {
                    error = Abs(value - previous);
                    if (error <= target * (1.0 + Abs(value)))
                    {
                        converged = true;
                        break;
                    }
                }
                previous = value;
            }

            QuadratureResult result;
            result.Value = value;
            result.EstimatedError = IsFinite(error) ? error
                                                    : Abs(value) * std::numeric_limits<Float64>::epsilon();
            result.Evaluations = evaluations;
            result.Converged = converged && IsFinite(value);
            return result;
        }

        /// <summary>
        /// tanh-sinh：节点 x = 中点 ± 半宽 tanh(u)，u = (pi/2) sinh t，
        /// gap = 半宽 (1 - tanh u) = 半宽 e^-u / cosh u，权重 = 半宽 (pi/2) cosh t / cosh^2 u。
        /// </summary>
        /// <remarks>gap 用 e^-u / cosh u 计算，避免 u 稍大时 1 - tanh u 被舍入成 0。</remarks>
        struct TanhSinhTransform
        {
            /// <summary>函数 <c>CentreWeight</c>：按参数完成对应操作。</summary>
            /// <param name="halfWidth">输入参数 <c>halfWidth</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static Float64 CentreWeight(Float64 halfWidth) noexcept
            {
                return halfWidth * 1.5707963267948966192313216916398;
            }

            /// <summary>函数 <c>GapAndWeight</c>：按参数完成对应操作。</summary>
            /// <param name="t">输入参数 <c>t</c>。</param>
            /// <param name="halfWidth">输入参数 <c>halfWidth</c>。</param>
            /// <param name="weight">输入参数 <c>weight</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static Float64 GapAndWeight(Float64 t, Float64 halfWidth, Float64& weight) noexcept
            {
                const Float64 sinhT = std::sinh(t);
                if (!(sinhT < 700.0)) { weight = 0.0; return 0.0; }
                const Float64 argument = 1.5707963267948966192313216916398 * sinhT;
                const Float64 hyperbolic = std::cosh(argument);
                if (!std::isfinite(hyperbolic)) { weight = 0.0; return 0.0; }
                weight = halfWidth * 1.5707963267948966192313216916398 * std::cosh(t)
                       / (hyperbolic * hyperbolic);
                return halfWidth * std::exp(-argument) / hyperbolic;
            }
        };

        /// <summary>
        /// exp-sinh：节点 x = 中点 ± 半宽 (1 - e^-u)，u = (pi/2) sinh t，
        /// gap = 半宽 e^-u，权重 = 半宽 (pi/2) cosh t e^-u。
        /// </summary>
        /// <remarks>
        /// 与 tanh-sinh 的分工：exp-sinh 的 gap 按纯指数衰减，奇点阶次不影响节点密度，
        /// 所以两端奇点强度不同（x^-0.9 (1-x)^-0.1）时它比 tanh-sinh 稳；
        /// tanh-sinh 的 gap 多除一个 cosh u，收敛更快但对阶次更敏感。
        /// </remarks>
        struct ExpSinhTransform
        {
            /// <summary>函数 <c>CentreWeight</c>：按参数完成对应操作。</summary>
            /// <param name="halfWidth">输入参数 <c>halfWidth</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static Float64 CentreWeight(Float64 halfWidth) noexcept
            {
                return halfWidth * 1.5707963267948966192313216916398;
            }

            /// <summary>函数 <c>GapAndWeight</c>：按参数完成对应操作。</summary>
            /// <param name="t">输入参数 <c>t</c>。</param>
            /// <param name="halfWidth">输入参数 <c>halfWidth</c>。</param>
            /// <param name="weight">输入参数 <c>weight</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static Float64 GapAndWeight(Float64 t, Float64 halfWidth, Float64& weight) noexcept
            {
                const Float64 sinhT = std::sinh(t);
                if (!(sinhT < 700.0)) { weight = 0.0; return 0.0; }
                const Float64 argument = 1.5707963267948966192313216916398 * sinhT;
                const Float64 decaying = std::exp(-argument);
                if (!(decaying > 0.0) || !std::isfinite(decaying)) { weight = 0.0; return 0.0; }
                weight = halfWidth * 1.5707963267948966192313216916398 * std::cosh(t) * decaying;
                return halfWidth * decaying;
            }
        };

        /// <summary>tanh-sinh 积分的实现，骨架在 <c>ExponentialCore</c>。</summary>
        template <typename TEvaluator>
        static QuadratureResult TanhSinhCore(TEvaluator& evaluator, Float64 a, Float64 b, Float64 tolerance,
                                             SizeType maxLevels, Int32& evaluations)
        {
            return ExponentialCore<TEvaluator, TanhSinhTransform>(evaluator, a, b, tolerance, maxLevels,
                                                                  evaluations);
        }

        /// <summary>exp-sinh 积分的实现，骨架在 <c>ExponentialCore</c>。</summary>
        template <typename TEvaluator>
        static QuadratureResult DoubleExponentialCore(TEvaluator& evaluator, Float64 a, Float64 b,
                                                      Float64 tolerance, SizeType maxLevels,
                                                      Int32& evaluations)
        {
            return ExponentialCore<TEvaluator, ExpSinhTransform>(evaluator, a, b, tolerance, maxLevels,
                                                                 evaluations);
        }
    };
}  // namespace ASL::Mathematics
