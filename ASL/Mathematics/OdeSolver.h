#pragma once

// ============================================================================
//  ASL/Mathematics/OdeSolver.h
//  常微分方程初值问题（IVP）y' = f(t, y) 的多方法求解器
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  * 显式定步长：ClassicRungeKutta4（经典 RK4，四阶）。
//  * 显式自适应：RungeKuttaFehlberg45（RKF45）、DormandPrince45（DOPRI5，
//    FSAL + 四次稠密输出）、BogackiShampine32（RK23，FSAL）。
//  * 隐式：ImplicitEuler（一阶，L-稳定）、TrapezoidalRule（二阶，A-稳定）、
//    BackwardDifferentiation2（BDF2，二阶，L-稳定）。
//  * 稠密输出：DOPRI5 用 Shampine 四次连续延拓（与 scipy RK45 同系数），
//    RK23 用三次连续延拓，其余方法用三次 Hermite（端点值与端点导数）。
//  * 事件检测：SolveWithEvents 在稠密插值上做二分 + 割线加密，支持终止事件。
//  * 工具：IntegrateToFixedGrid（强制输出网格）、CheckConvergenceOrder
//    （等比加密测观测阶）。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 右端函数契约为 void operator()(Float64 t, const Float64* y, Float64* dydt)，
//     由概念 OdeRightHandSide 约束；收 List<Float64> / SmallVector 的写法经
//     OdeListAdapter / OdeVectorAdapter 适配（MakeOdeListFunction 等工厂）。
//  2. 求解器为普通类而非 noexcept：用户提供的 f 可能抛异常，异常按原样向外传播。
//  3. 步长控制器为 Gustafsson PI 控制器：factor = safety·err^(-0.7/(q+1))·
//     prevErr^(+0.4/(q+1))，q 为误差估计对应阶数（DOPRI5/RKF45 取 5，RK23 取 3）。
//  4. 误差范数默认取按分量缩放后的均方根（与 scipy 一致），OdeOptions::UseMaximumNorm
//     可切换为最大范数。
//  5. 雅可比用中心差分数值求导（步长 cbrt(eps)·max(|y_j|,1)），线性方程用
//     Mathematics::Matrix&lt;Float64&gt; 的 TrySolve 求解，不另写高斯消元。
//  6. 所有失败都通过 OdeResult::Success = false + OdeResult::Error 报告：
//     f 返回 NaN/Inf、步长下溢、步数超限、牛顿迭代不收敛、线性求解奇异。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/StaticVector.h"
#include "../Core/Types.h"
#include "../String.h"

#include "Matrix.h"

#include <cmath>
#include <concepts>
#include <cstdio>
#include <limits>
#include <type_traits>
#include <utility>

namespace ASL::Mathematics
{
    /// <summary>
    /// 常微分方程求解器的公共选项：误差容限、步长上下限、步数上限、牛顿迭代参数。
    /// 显式方法用 RelativeTolerance / AbsoluteTolerance 做自适应控制，
    /// 隐式方法用同一组容限驱动步长加倍（Richardson）误差估计。
    /// </summary>
    struct OdeOptions
    {
        /// <summary>相对误差容限；每个分量的标度为 AbsoluteTolerance + RelativeTolerance·|y|。</summary>
        Float64 RelativeTolerance = 1e-8;

        /// <summary>绝对误差容限；状态分量接近 0 时它决定标度，必须为正。</summary>
        Float64 AbsoluteTolerance = 1e-10;

        /// <summary>初始步长（含符号由区间方向决定，此处只取绝对值）；0 表示按 Hairer 经验公式自动选取。</summary>
        Float64 InitialStep = 0.0;

        /// <summary>允许的最小步长绝对值；0 表示按 16·eps·max(|t0|,|t1|,1) 自动选取。</summary>
        Float64 MinimumStep = 0.0;

        /// <summary>允许的最大步长绝对值；0 表示不超过整个积分区间长度。</summary>
        Float64 MaximumStep = 0.0;

        /// <summary>固定步长绝对值；大于 0 时关闭自适应控制（步长会被均匀化以便测收敛阶）。</summary>
        Float64 FixedStep = 0.0;

        /// <summary>接受与拒绝步骤总数上限，超过即失败，防止 f 病态时无限循环。</summary>
        SizeType MaximumSteps = 1000000;

        /// <summary>隐式方法每步牛顿迭代的最大次数，超过即视为本步失败。</summary>
        SizeType MaximumNewtonIterations = 20;

        /// <summary>隐式方法牛顿迭代的收敛阈值（相对状态量级的最大残差分量的上界）。</summary>
        Float64 NewtonTolerance = 1e-10;

        /// <summary>PI 控制器安全系数，正常取值 0.8 至 0.9。</summary>
        Float64 SafetyFactor = 0.9;

        /// <summary>单次步长缩小倍率的下限，防止控制器过度悲观。</summary>
        Float64 MinimumFactor = 0.2;

        /// <summary>单次步长放大倍率的上限，防止控制器过度乐观。</summary>
        Float64 MaximumFactor = 10.0;

        /// <summary>是否记录稠密输出系数；关闭后 OdeSolution::InterpolateAt 退化为线性插值。</summary>
        bool StoreDenseOutput = true;

        /// <summary>误差范数是否取最大范数；false 表示取按分量缩放后的均方根（与 scipy 一致）。</summary>
        bool UseMaximumNorm = false;

        /// <summary>数值雅可比的相对差分步长；0 表示 cbrt(eps) ≈ 6.06e-6。</summary>
        Float64 JacobianStep = 0.0;

        /// <summary>事件时刻的定位容差（相对 max(1,|t|)）；SolveWithEvents 用它决定二分终止。</summary>
        Float64 EventTimeTolerance = 1e-12;
    };

    /// <summary>单个已接受步骤的观察者载荷；State 指针只在回调期间有效。</summary>
    struct OdeStepInfo
    {
        /// <summary>本步结束时刻。</summary>
        Float64 Time = 0.0;

        /// <summary>本步结束状态，长度为 Dimension，仅回调期间有效。</summary>
        const Float64* State = nullptr;

        /// <summary>状态维数。</summary>
        SizeType Dimension = 0;

        /// <summary>本步实际步长（含符号：向后积分时为负）。</summary>
        Float64 StepSize = 0.0;

        /// <summary>已接受步的序号（从 0 开始）。</summary>
        UInt64 AcceptedStep = 0;

        /// <summary>本步的稠密输出段指针；未开启稠密输出时为 nullptr，仅回调期间有效。</summary>
        const class OdeDenseSegment* Interpolation = nullptr;
    };

    /// <summary>空观察者：满足步骤回调契约但什么都不做，用作默认模板实参。</summary>
    struct NullOdeObserver
    {
        /// <summary>忽略一次已接受步骤。</summary>
        /// <param name="info">步骤信息。</param>
        void operator()(const OdeStepInfo& info) const noexcept
        {
            static_cast<void>(info);
        }
    };

    /// <summary>
    /// 初值问题的求解结果：时间序列、对应状态、步数与函数求值计数、成败标志。
    /// Times 与 States 等长且同步，States[k] 的维数等于初始状态的维数。
    /// </summary>
    struct OdeResult
    {
        /// <summary>输出时间序列（含 t0 与终点，单调按积分方向排列）。</summary>
        Collections::List<Float64> Times;

        /// <summary>与 Times 一一对应的状态序列。</summary>
        Collections::List<Collections::List<Float64>> States;

        /// <summary>最后一个被接受步骤的步长（含符号）。</summary>
        Float64 LastStep = 0.0;

        /// <summary>被接受的步数。</summary>
        UInt64 AcceptedSteps = 0;

        /// <summary>被拒绝（误差超限或牛顿失败）的步数。</summary>
        UInt64 RejectedSteps = 0;

        /// <summary>右端函数 f 的调用次数（含拒绝步骤与雅可比求导的调用）。</summary>
        UInt64 FunctionEvals = 0;

        /// <summary>是否成功；false 时 Error 给出原因且结果可能只含部分轨迹。</summary>
        bool Success = false;

        /// <summary>失败原因（中文可读文本）；成功时为空串。</summary>
        String Error;

        /// <summary>状态维数（由首个状态推出，无状态时为 0）。</summary>
        /// <returns>状态向量维数。</returns>
        [[nodiscard]] SizeType Dimension() const noexcept
        {
            return States.Count() == 0 ? 0 : States[0].Count();
        }

        /// <summary>是否没有任何采样点。</summary>
        /// <returns>Times 为空时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Times.Count() == 0;
        }

        /// <summary>终点状态（拷贝；无采样点时返回空列表）。</summary>
        /// <returns>最后一个采样点的状态。</returns>
        [[nodiscard]] Collections::List<Float64> FinalState() const
        {
            if (States.Count() == 0)
            {
                return Collections::List<Float64>();
            }
            return States[States.Count() - 1];
        }
    };

    /// <summary>
    /// 一步的稠密输出段：在归一化变量 s = (time - T0) / Step 上给出
    /// y(s) = Start + Step · Σ_{k=1..Degree} Coefficients[k-1] · s^k。
    /// 该形式同时容纳 DOPRI5 的四次延拓、RK23 的三次延拓与 Hermite 三次插值。
    /// </summary>
    class OdeDenseSegment
    {
    public:
        /// <summary>本段起始时刻。</summary>
        Float64 T0 = 0.0;

        /// <summary>本段步长（含符号）；为 0 时该段不可用于插值。</summary>
        Float64 Step = 0.0;

        /// <summary>本段起始状态 y(T0)。</summary>
        Collections::List<Float64> Start;

        /// <summary>系数表，行主序存储：Coefficients[power · Dimension + component]，power 从 1 开始。</summary>
        Collections::List<Float64> Coefficients;

        /// <summary>系数行数（幂次个数）：4 表示四次多项式，3 表示三次多项式。</summary>
        SizeType Degree = 0;

        /// <summary>本段是否可用于插值。</summary>
        /// <returns>Step 非 0、Degree 非 0 且 Start 非空时返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return Step != 0.0 && Degree != 0 && Start.Count() != 0 &&
                   Coefficients.Count() == Degree * Start.Count();
        }

        /// <summary>状态维数。</summary>
        /// <returns>Start 的元素个数。</returns>
        [[nodiscard]] SizeType Dimension() const noexcept { return Start.Count(); }

        /// <summary>本段结束时刻（T0 + Step）。</summary>
        /// <returns>结束时刻。</returns>
        [[nodiscard]] Float64 EndTime() const noexcept { return T0 + Step; }

        /// <summary>判断时刻是否落在本段闭区间内（自动处理向后积分）。</summary>
        /// <param name="time">待判定的时刻。</param>
        /// <returns>落在 [T0, T0+Step] 或 [T0+Step, T0] 内时返回 true。</returns>
        [[nodiscard]] bool Contains(Float64 time) const noexcept
        {
            if (Step > 0.0)
            {
                return time >= T0 && time <= T0 + Step;
            }
            if (Step < 0.0)
            {
                return time <= T0 && time >= T0 + Step;
            }
            return time == T0;
        }

        /// <summary>在本段内求值。</summary>
        /// <param name="time">时刻，必须落在 Contains(time) 为真的范围内。</param>
        /// <param name="state">输出：状态向量（会被 Resize 到 Dimension()）。</param>
        /// <returns>时刻越界或段非法时返回 false，此时 state 不被修改。</returns>
        [[nodiscard]] bool Evaluate(Float64 time, Collections::List<Float64>& state) const
        {
            if (!IsValid() || !Contains(time))
            {
                return false;
            }
            const SizeType dimension = Start.Count();
            const Float64 s = (time - T0) / Step;
            state.Resize(dimension);
            for (SizeType component = 0; component < dimension; ++component)
            {
                Float64 total = 0.0;
                Float64 power = 1.0;
                for (SizeType row = 0; row < Degree; ++row)
                {
                    power *= s;
                    total += Coefficients[row * dimension + component] * power;
                }
                state[component] = Start[component] + Step * total;
            }
            return true;
        }

        /// <summary>在本段内求单个分量。</summary>
        /// <param name="component">分量下标，必须小于 Dimension()。</param>
        /// <param name="time">时刻，必须落在 Contains(time) 为真的范围内。</param>
        /// <returns>分量值；越界或段非法时返回 quiet_NaN。</returns>
        [[nodiscard]] Float64 EvaluateComponent(SizeType component, Float64 time) const
        {
            if (!IsValid() || component >= Start.Count() || !Contains(time))
            {
                return std::numeric_limits<Float64>::quiet_NaN();
            }
            const Float64 s = (time - T0) / Step;
            const SizeType dimension = Start.Count();
            Float64 total = 0.0;
            Float64 power = 1.0;
            for (SizeType row = 0; row < Degree; ++row)
            {
                power *= s;
                total += Coefficients[row * dimension + component] * power;
            }
            return Start[component] + Step * total;
        }
    };

    /// <summary>
    /// 解 + 稠密输出段：OdeResult 给出采样点，Segments 允许在步内任意时刻求值。
    /// DormandPrince45 的 Solve 会把结果写入其内部的 OdeSolution。
    /// </summary>
    class OdeSolution
    {
    public:
        /// <summary>采样点结果（时间、状态、计数、成败）。</summary>
        OdeResult Result;

        /// <summary>按时间升序排列的稠密输出段；关闭稠密输出时为空。</summary>
        Collections::List<OdeDenseSegment> Segments;

        /// <summary>查找覆盖给定时刻的段。</summary>
        /// <param name="time">查询时刻。</param>
        /// <returns>命中段的下标；未命中返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType FindSegment(Float64 time) const noexcept
        {
            SizeType low = 0;
            SizeType high = Segments.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (Segments[middle].Contains(time))
                {
                    return middle;
                }
                if (Segments[middle].T0 < time)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return InvalidIndex;
        }

        /// <summary>在任意时刻求值：优先用稠密段，无稠密段时退化为采样点线性插值。</summary>
        /// <param name="time">时刻，应落在 [t0, t1]（向后积分时为 [t1, t0]）内。</param>
        /// <param name="state">输出：状态向量。</param>
        /// <returns>区间外或无任何数据时返回 false。</returns>
        [[nodiscard]] bool InterpolateAt(Float64 time, Collections::List<Float64>& state) const
        {
            const SizeType index = FindSegment(time);
            if (index != InvalidIndex)
            {
                return Segments[index].Evaluate(time, state);
            }
            return InterpolateLinear(time, state);
        }

        /// <summary>在任意时刻求值（返回新列表的重载）。</summary>
        /// <param name="time">时刻。</param>
        /// <returns>状态向量；失败时返回空列表。</returns>
        [[nodiscard]] Collections::List<Float64> InterpolateAt(Float64 time) const
        {
            Collections::List<Float64> state;
            if (!InterpolateAt(time, state))
            {
                return Collections::List<Float64>();
            }
            return state;
        }

        /// <summary>在任意时刻求单个分量。</summary>
        /// <param name="component">分量下标。</param>
        /// <param name="time">时刻。</param>
        /// <returns>分量值；失败时返回 quiet_NaN。</returns>
        [[nodiscard]] Float64 InterpolateComponent(SizeType component, Float64 time) const
        {
            const SizeType index = FindSegment(time);
            if (index != InvalidIndex)
            {
                return Segments[index].EvaluateComponent(component, time);
            }
            Collections::List<Float64> state;
            if (!InterpolateLinear(time, state) || component >= state.Count())
            {
                return std::numeric_limits<Float64>::quiet_NaN();
            }
            return state[component];
        }

    private:
        /// <summary>稠密段缺失时的线性插值回退。</summary>
        /// <param name="time">时刻。</param>
        /// <param name="state">输出：状态向量。</param>
        /// <returns>时刻落在采样区间内且数据合法时返回 true。</returns>
        [[nodiscard]] bool InterpolateLinear(Float64 time, Collections::List<Float64>& state) const
        {
            const SizeType count = Result.Times.Count();
            if (count == 0 || Result.States.Count() != count)
            {
                return false;
            }
            const Float64 first = Result.Times[0];
            const Float64 last = Result.Times[count - 1];
            const Float64 lower = first < last ? first : last;
            const Float64 upper = first < last ? last : first;
            if (time < lower || time > upper)
            {
                return false;
            }
            SizeType index = 0;
            while (index + 2 < count && (first < last ? Result.Times[index + 1] < time
                                                     : Result.Times[index + 1] > time))
            {
                ++index;
            }
            const Float64 leftTime = Result.Times[index];
            const Float64 rightTime = Result.Times[index + 1];
            const Float64 width = rightTime - leftTime;
            const Float64 weight = width == 0.0 ? 0.0 : (time - leftTime) / width;
            const SizeType dimension = Result.States[index].Count();
            state.Resize(dimension);
            for (SizeType component = 0; component < dimension; ++component)
            {
                const Float64 leftValue = Result.States[index][component];
                const Float64 rightValue = Result.States[index + 1][component];
                state[component] = leftValue + (rightValue - leftValue) * weight;
            }
            return true;
        }
    };

    /// <summary>求解方法标识；供 SolveOde / CheckConvergenceOrder 在运行时选择算法。</summary>
    enum class OdeMethod : Int32
    {
        /// <summary>经典四阶定步长 Runge-Kutta。</summary>
        ClassicRungeKutta4 = 0,

        /// <summary>Fehlberg 4(5) 自适应（无 FSAL）。</summary>
        RungeKuttaFehlberg45 = 1,

        /// <summary>Dormand-Prince 5(4) 自适应（FSAL + 四次稠密输出）。</summary>
        DormandPrince45 = 2,

        /// <summary>Bogacki-Shampine 3(2) 自适应（FSAL）。</summary>
        BogackiShampine32 = 3,

        /// <summary>隐式欧拉（一阶，L-稳定）。</summary>
        ImplicitEuler = 4,

        /// <summary>梯形公式（二阶，A-稳定）。</summary>
        TrapezoidalRule = 5,

        /// <summary>二阶后向差分（BDF2，二阶，L-稳定）。</summary>
        BackwardDifferentiation2 = 6,
    };

    /// <summary>方法标识的可读名称。</summary>
    /// <param name="method">方法标识。</param>
    /// <returns>静态字符串，永不为空。</returns>
    [[nodiscard]] inline const char* OdeMethodName(OdeMethod method) noexcept
    {
        switch (method)
        {
        case OdeMethod::ClassicRungeKutta4: return "RK4";
        case OdeMethod::RungeKuttaFehlberg45: return "RKF45";
        case OdeMethod::DormandPrince45: return "DOPRI5";
        case OdeMethod::BogackiShampine32: return "RK23";
        case OdeMethod::ImplicitEuler: return "ImplicitEuler";
        case OdeMethod::TrapezoidalRule: return "Trapezoidal";
        case OdeMethod::BackwardDifferentiation2: return "BDF2";
        }
        return "unknown";
    }

    /// <summary>事件记录：事件发生的时刻、状态、穿越方向与是否为终止事件。</summary>
    struct OdeEvent
    {
        /// <summary>事件时刻（在稠密插值上定位到 EventTimeTolerance 以内）。</summary>
        Float64 Time = 0.0;

        /// <summary>事件时刻的状态。</summary>
        Collections::List<Float64> State;

        /// <summary>穿越方向：+1 表示事件函数由负变正，-1 表示由正变负。</summary>
        Int32 Direction = 0;

        /// <summary>该事件是否被标记为终止事件。</summary>
        bool Terminal = false;
    };

    /// <summary>带事件检测的求解结果：解 + 事件列表 + 是否提前终止。</summary>
    struct OdeEventResult
    {
        /// <summary>解；终止事件时最后一个采样点被替换为事件时刻与事件状态。</summary>
        OdeResult Result;

        /// <summary>按时间升序排列的事件记录。</summary>
        Collections::List<OdeEvent> Events;

        /// <summary>是否因终止事件提前结束积分。</summary>
        bool Terminated = false;

        /// <summary>是否至少检测到一个事件。</summary>
        /// <returns>Events 非空时返回 true。</returns>
        [[nodiscard]] bool HasEvent() const noexcept { return Events.Count() != 0; }
    };

    /// <summary>收敛阶研究的测量结果：各级步长、对应误差、观测阶与最小二乘拟合阶。</summary>
    struct OdeOrderStudy
    {
        /// <summary>被检验的方法。</summary>
        OdeMethod Method = OdeMethod::ClassicRungeKutta4;

        /// <summary>各级使用的步长（随级数递减）。</summary>
        Collections::List<Float64> StepSizes;

        /// <summary>各级终点状态的绝对误差（与 exactFinal 的最大分量差）。</summary>
        Collections::List<Float64> Errors;

        /// <summary>相邻两级之间的观测阶 log(e_k / e_{k+1}) / log(h_k / h_{k+1})。</summary>
        Collections::List<Float64> ObservedOrders;

        /// <summary>对 (log h, log e) 做最小二乘拟合得到的阶（斜率的相反数）。</summary>
        Float64 LeastSquaresOrder = 0.0;

        /// <summary>是否所有级别都成功积分且误差为正、可用于拟合。</summary>
        bool Success = false;

        /// <summary>失败原因；成功时为空串。</summary>
        String Error;
    };

    /// <summary>右端函数契约：可由 f(t, y, dydt) 调用的可调用对象。</summary>
    /// <typeparam name="TFunction">待检验的可调用类型。</typeparam>
    template <typename TFunction>
    concept OdeRightHandSide = requires(TFunction& function, Float64 time, const Float64* state,
                                        Float64* derivative)
    {
        function(time, state, derivative);
    };

    /// <summary>
    /// 适配器：把收 <c>List&lt;Float64&gt;</c> 的右端函数包装成指针契约。
    /// 每次调用把指针内容拷进内部缓冲；缓冲按维数预留，调用期不再分配。
    /// </summary>
    /// <typeparam name="TListFunction">可调用类型，签名为 void operator()(Float64, const List&lt;Float64&gt;&amp;, List&lt;Float64&gt;&amp;)。</typeparam>
    template <typename TListFunction>
    class OdeListAdapter
    {
    public:
        /// <summary>被包装的列表式右端函数。</summary>
        TListFunction Function;

        /// <summary>构造 0 维适配器；使用前必须调用 ResetDimension。</summary>
        OdeListAdapter() = default;

        /// <summary>用列表式函数与状态维数构造适配器。</summary>
        /// <param name="function">被包装的列表式右端函数。</param>
        /// <param name="dimension">状态维数，必须大于 0。</param>
        OdeListAdapter(TListFunction function, SizeType dimension)
            : Function(std::move(function))
        {
            ResetDimension(dimension);
        }

        /// <summary>重新绑定状态维数并预留内部缓冲。</summary>
        /// <param name="dimension">状态维数；0 表示清空缓冲。</param>
        void ResetDimension(SizeType dimension)
        {
            state.Resize(dimension);
            derivative.Resize(dimension);
        }

        /// <summary>按指针契约调用被包装的函数。</summary>
        /// <param name="time">当前时刻。</param>
        /// <param name="input">当前状态数组，长度为维数。</param>
        /// <param name="output">输出：导数数组，长度为维数。</param>
        void operator()(Float64 time, const Float64* input, Float64* output)
        {
            const SizeType dimension = state.Count();
            for (SizeType component = 0; component < dimension; ++component)
            {
                state[component] = input[component];
            }
            Function(time, state, derivative);
            for (SizeType component = 0; component < dimension; ++component)
            {
                output[component] = derivative[component];
            }
        }

    private:
        /// <summary>状态拷贝缓冲。</summary>
        Collections::List<Float64> state;
        /// <summary>导数输出缓冲。</summary>
        Collections::List<Float64> derivative;
    };

    /// <summary>
    /// 适配器：把收 <c>SmallVector&lt;Float64, N&gt;</c> 的右端函数包装成指针契约。
    /// </summary>
    /// <typeparam name="TVectorFunction">可调用类型，签名为 void operator()(Float64, const SmallVector&lt;Float64, N&gt;&amp;, SmallVector&lt;Float64, N&gt;&amp;)。</typeparam>
    /// <typeparam name="N">SmallVector 的内联容量。</typeparam>
    template <typename TVectorFunction, SizeType N>
    class OdeSmallVectorAdapter
    {
    public:
        /// <summary>被包装的 SmallVector 式右端函数。</summary>
        TVectorFunction Function;

        /// <summary>构造 0 维适配器；使用前必须调用 ResetDimension。</summary>
        OdeSmallVectorAdapter() = default;

        /// <summary>用 SmallVector 式函数与状态维数构造适配器。</summary>
        /// <param name="function">被包装的函数。</param>
        /// <param name="dimension">状态维数，必须不大于 N，超出部分被截断。</param>
        OdeSmallVectorAdapter(TVectorFunction function, SizeType dimension)
            : Function(std::move(function))
        {
            ResetDimension(dimension);
        }

        /// <summary>重新绑定状态维数。</summary>
        /// <param name="dimension">状态维数；超过 N 时按 N 截断。</param>
        void ResetDimension(SizeType dimension)
        {
            currentDimension = dimension < N ? dimension : N;
            state.Resize(currentDimension);
            derivative.Resize(currentDimension);
        }

        /// <summary>按指针契约调用被包装的函数。</summary>
        /// <param name="time">当前时刻。</param>
        /// <param name="input">当前状态数组，长度为维数。</param>
        /// <param name="output">输出：导数数组，长度为维数。</param>
        void operator()(Float64 time, const Float64* input, Float64* output)
        {
            for (SizeType component = 0; component < currentDimension; ++component)
            {
                state[component] = input[component];
            }
            Function(time, state, derivative);
            for (SizeType component = 0; component < currentDimension; ++component)
            {
                output[component] = derivative[component];
            }
        }

    private:
        /// <summary>当前状态维数。</summary>
        SizeType currentDimension = 0;
        /// <summary>状态拷贝缓冲。</summary>
        Collections::SmallVector<Float64, N> state;
        /// <summary>导数输出缓冲。</summary>
        Collections::SmallVector<Float64, N> derivative;
    };

    /// <summary>构造收 <c>List&lt;Float64&gt;</c> 的右端函数的指针契约适配器。</summary>
    /// <typeparam name="TListFunction">列表式右端函数类型。</typeparam>
    /// <param name="function">被包装的列表式右端函数。</param>
    /// <param name="dimension">状态维数。</param>
    /// <returns>可直接传给求解器的适配器对象。</returns>
    template <typename TListFunction>
    [[nodiscard]] OdeListAdapter<std::decay_t<TListFunction>> MakeOdeListFunction(
        TListFunction&& function, SizeType dimension)
    {
        return OdeListAdapter<std::decay_t<TListFunction>>(std::forward<TListFunction>(function),
                                                          dimension);
    }

    /// <summary>构造收 <c>SmallVector&lt;Float64, N&gt;</c> 的右端函数的指针契约适配器。</summary>
    /// <typeparam name="N">SmallVector 的内联容量。</typeparam>
    /// <typeparam name="TVectorFunction">SmallVector 式右端函数类型。</typeparam>
    /// <param name="function">被包装的函数。</param>
    /// <param name="dimension">状态维数，必须不大于 N。</param>
    /// <returns>可直接传给求解器的适配器对象。</returns>
    template <SizeType N, typename TVectorFunction>
    [[nodiscard]] OdeSmallVectorAdapter<std::decay_t<TVectorFunction>, N> MakeOdeSmallVectorFunction(
        TVectorFunction&& function, SizeType dimension)
    {
        return OdeSmallVectorAdapter<std::decay_t<TVectorFunction>, N>(
            std::forward<TVectorFunction>(function), dimension);
    }

    namespace Implementation
    {
        /// <summary>浮点值是否为有限值（排除 NaN 与正负无穷）。</summary>
        /// <param name="value">待检查的值。</param>
        /// <returns>有限值返回 true。</returns>
        [[nodiscard]] inline bool OdeIsFinite(Float64 value) noexcept
        {
            return std::isfinite(value);
        }

        /// <summary>把 ASCII 前缀与一个浮点量拼成错误消息。</summary>
        /// <param name="prefix">前缀文本（UTF-8，不含格式符）。</param>
        /// <param name="value">追加到末尾的浮点量，按 %.6g 打印。</param>
        /// <returns>拼接后的字符串。</returns>
        [[nodiscard]] inline String OdeErrorWithValue(const char* prefix, Float64 value)
        {
            char buffer[256];
            const int written = std::snprintf(buffer, sizeof(buffer), "%s%.6g", prefix, value);
            if (written <= 0)
            {
                return String(prefix);
            }
            const SizeType length = static_cast<SizeType>(written) < sizeof(buffer)
                                        ? static_cast<SizeType>(written)
                                        : sizeof(buffer) - 1;
            return String(buffer, length);
        }

        /// <summary>把 ASCII 前缀与一个无符号整数拼成错误消息。</summary>
        /// <param name="prefix">前缀文本。</param>
        /// <param name="value">追加到末尾的整数。</param>
        /// <returns>拼接后的字符串。</returns>
        [[nodiscard]] inline String OdeErrorWithCount(const char* prefix, UInt64 value)
        {
            char buffer[256];
            const int written = std::snprintf(buffer, sizeof(buffer), "%s%llu", prefix,
                                              static_cast<unsigned long long>(value));
            if (written <= 0)
            {
                return String(prefix);
            }
            const SizeType length = static_cast<SizeType>(written) < sizeof(buffer)
                                        ? static_cast<SizeType>(written)
                                        : sizeof(buffer) - 1;
            return String(buffer, length);
        }

        /// <summary>
        /// 带计数的右端函数调用器：统一处理指针契约与容器契约（收 List 的写法），
        /// 并累计调用次数供 OdeResult::FunctionEvals 报告。
        /// </summary>
        /// <typeparam name="TFunction">右端函数类型。</typeparam>
        template <typename TFunction>
        class OdeEvaluator
        {
        public:
            /// <summary>绑定右端函数。</summary>
            /// <param name="function">右端函数引用，生命周期必须覆盖本对象。</param>
            explicit OdeEvaluator(TFunction& function) noexcept
                : functionReference(function)
            {}

            /// <summary>调用 f 并累计计数。</summary>
            /// <param name="time">当前时刻。</param>
            /// <param name="state">状态数组，长度为 dimension。</param>
            /// <param name="derivative">输出：导数数组，长度为 dimension。</param>
            /// <param name="dimension">状态维数。</param>
            void operator()(Float64 time, const Float64* state, Float64* derivative, SizeType dimension)
            {
                if constexpr (requires { functionReference(time, state, derivative); })
                {
                    static_cast<void>(dimension);
                    functionReference(time, state, derivative);
                }
                else
                {
                    listState.Resize(dimension);
                    listDerivative.Resize(dimension);
                    for (SizeType component = 0; component < dimension; ++component)
                    {
                        listState[component] = state[component];
                    }
                    functionReference(time, listState, listDerivative);
                    for (SizeType component = 0; component < dimension; ++component)
                    {
                        derivative[component] = listDerivative[component];
                    }
                }
                ++evaluations;
            }

            /// <summary>累计的调用次数。</summary>
            /// <returns>f 被调用的总次数。</returns>
            [[nodiscard]] UInt64 Count() const noexcept { return evaluations; }

        private:
            /// <summary>右端函数引用。</summary>
            TFunction& functionReference;
            /// <summary>调用次数。</summary>
            UInt64 evaluations = 0;
            /// <summary>容器契约用的状态缓冲。</summary>
            Collections::List<Float64> listState;
            /// <summary>容器契约用的导数缓冲。</summary>
            Collections::List<Float64> listDerivative;
        };

        /// <summary>计算按分量缩放的误差范数（默认均方根，可切最大范数）。</summary>
        /// <param name="error">误差向量，长度为 dimension。</param>
        /// <param name="scale">标度向量，长度为 dimension，元素必须为正。</param>
        /// <param name="dimension">向量长度。</param>
        /// <param name="maximumNorm">true 表示取最大范数。</param>
        /// <returns>缩放后的范数；含非有限元素时返回正无穷。</returns>
        [[nodiscard]] inline Float64 OdeScaledNorm(const Float64* error, const Float64* scale,
                                                   SizeType dimension, bool maximumNorm) noexcept
        {
            Float64 worst = 0.0;
            Float64 sum = 0.0;
            for (SizeType component = 0; component < dimension; ++component)
            {
                const Float64 ratio = error[component] / scale[component];
                if (!OdeIsFinite(ratio))
                {
                    return std::numeric_limits<Float64>::infinity();
                }
                const Float64 magnitude = ratio < 0.0 ? -ratio : ratio;
                if (magnitude > worst)
                {
                    worst = magnitude;
                }
                sum += ratio * ratio;
            }
            if (maximumNorm)
            {
                return worst;
            }
            return dimension == 0 ? 0.0 : std::sqrt(sum / static_cast<Float64>(dimension));
        }

        /// <summary>用两端值与两端导数构造三次 Hermite 稠密输出段。</summary>
        /// <param name="t0">段起始时刻。</param>
        /// <param name="step">段步长（含符号）。</param>
        /// <param name="start">段起始状态，长度为 dimension。</param>
        /// <param name="end">段结束状态，长度为 dimension。</param>
        /// <param name="startDerivative">段起始导数 f(t0, start)。</param>
        /// <param name="endDerivative">段结束导数 f(t0+step, end)。</param>
        /// <param name="dimension">状态维数。</param>
        /// <param name="segment">输出：三次 Hermite 段（Degree = 3）。</param>
        inline void OdeBuildHermiteSegment(Float64 t0, Float64 step, const Float64* start,
                                           const Float64* end, const Float64* startDerivative,
                                           const Float64* endDerivative, SizeType dimension,
                                           OdeDenseSegment& segment)
        {
            segment.T0 = t0;
            segment.Step = step;
            segment.Degree = 3;
            segment.Start.Resize(dimension);
            segment.Coefficients.Resize(3 * dimension);
            for (SizeType component = 0; component < dimension; ++component)
            {
                segment.Start[component] = start[component];
                const Float64 difference = end[component] - start[component];
                const Float64 slope = step == 0.0 ? 0.0 : difference / step;
                segment.Coefficients[0 * dimension + component] = startDerivative[component];
                segment.Coefficients[1 * dimension + component] =
                    3.0 * slope - 2.0 * startDerivative[component] - endDerivative[component];
                segment.Coefficients[2 * dimension + component] =
                    -2.0 * slope + startDerivative[component] + endDerivative[component];
            }
        }

        /// <summary>
        /// 用连续延拓权重构造稠密输出段：系数由各 RK 级导数的线性组合给出，
        /// Degree 等于权重矩阵的行数（DOPRI5 为 4，RK23 为 3）。
        /// </summary>
        /// <param name="t0">段起始时刻。</param>
        /// <param name="step">段步长（含符号）。</param>
        /// <param name="start">段起始状态，长度为 dimension。</param>
        /// <param name="stages">级导数数组，按级主序展开。</param>
        /// <param name="stageCount">级数（含 FSAL 的末端导数）。</param>
        /// <param name="weights">延拓系数矩阵，行主序，尺寸为 degree × stageCount。</param>
        /// <param name="degree">延拓多项式的系数行数。</param>
        /// <param name="dimension">状态维数。</param>
        /// <param name="segment">输出：稠密输出段。</param>
        inline void OdeBuildContinuationSegment(Float64 t0, Float64 step, const Float64* start,
                                                const Float64* stages, SizeType stageCount,
                                                const Float64* weights, SizeType degree,
                                                SizeType dimension, OdeDenseSegment& segment)
        {
            segment.T0 = t0;
            segment.Step = step;
            segment.Degree = degree;
            segment.Start.Resize(dimension);
            segment.Coefficients.Resize(degree * dimension);
            for (SizeType component = 0; component < dimension; ++component)
            {
                segment.Start[component] = start[component];
                for (SizeType power = 0; power < degree; ++power)
                {
                    Float64 total = 0.0;
                    for (SizeType stage = 0; stage < stageCount; ++stage)
                    {
                        total += stages[stage * dimension + component] *
                                 weights[power * stageCount + stage];
                    }
                    segment.Coefficients[power * dimension + component] = total;
                }
            }
        }

        /// <summary>显式 Runge-Kutta 表：级系数、主公式权重、误差权重、稠密输出权重。</summary>
        struct OdeRkTableau
        {
            /// <summary>级数（不含 FSAL 追加的末端导数）。</summary>
            SizeType Stages = 0;

            /// <summary>严格下三角系数 A，行主序，尺寸为 Stages × Stages（零填充）。</summary>
            const Float64* A = nullptr;

            /// <summary>主公式权重 b，长度 Stages。</summary>
            const Float64* B = nullptr;

            /// <summary>级时刻系数 c，长度 Stages；c[0] 必须为 0。</summary>
            const Float64* C = nullptr;

            /// <summary>误差权重，长度 Stages 或 Stages+1（FSAL 时含末端导数）。</summary>
            const Float64* E = nullptr;

            /// <summary>误差估计对应阶数 q，用于步长控制器指数 -1/(q+1)。</summary>
            SizeType ErrorOrder = 1;

            /// <summary>是否需要 FSAL 级：接受步后把 f(t+h, y_new) 复用为下一步的第一级。</summary>
            bool Fsal = false;

            /// <summary>连续延拓权重矩阵，行主序，尺寸为 DenseDegree × (Stages+1)；空表示无专用延拓。</summary>
            const Float64* DenseWeights = nullptr;

            /// <summary>连续延拓的系数行数；0 表示该表没有专用延拓（退化为三次 Hermite）。</summary>
            SizeType DenseDegree = 0;
        };

        // --------------------------------------------------------------------
        //  Butcher 表（系数与 Hairer《Solving ODEs I》及 scipy 的 RK45/RK23 一致）
        // --------------------------------------------------------------------

        /// <summary>DOPRI5 的 6 级系数 A（零填充的 6×6）。</summary>
        inline constexpr Float64 Dopri5A[36] =
        {
            0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
            1.0 / 5.0, 0.0, 0.0, 0.0, 0.0, 0.0,
            3.0 / 40.0, 9.0 / 40.0, 0.0, 0.0, 0.0, 0.0,
            44.0 / 45.0, -56.0 / 15.0, 32.0 / 9.0, 0.0, 0.0, 0.0,
            19372.0 / 6561.0, -25360.0 / 2187.0, 64448.0 / 6561.0, -212.0 / 729.0, 0.0, 0.0,
            9017.0 / 3168.0, -355.0 / 33.0, 46732.0 / 5247.0, 49.0 / 176.0, -5103.0 / 18656.0, 0.0,
        };

        /// <summary>DOPRI5 的主公式权重 b。</summary>
        inline constexpr Float64 Dopri5B[6] =
        {
            35.0 / 384.0, 0.0, 500.0 / 1113.0, 125.0 / 192.0, -2187.0 / 6784.0, 11.0 / 84.0,
        };

        /// <summary>DOPRI5 的级时刻系数 c。</summary>
        inline constexpr Float64 Dopri5C[6] =
        {
            0.0, 1.0 / 5.0, 3.0 / 10.0, 4.0 / 5.0, 8.0 / 9.0, 1.0,
        };

        /// <summary>DOPRI5 的误差权重（含 FSAL 末端导数，长度 7）。</summary>
        inline constexpr Float64 Dopri5E[7] =
        {
            -71.0 / 57600.0, 0.0, 71.0 / 16695.0, -71.0 / 1920.0, 17253.0 / 339200.0,
            -22.0 / 525.0, 1.0 / 40.0,
        };

        /// <summary>DOPRI5 的四次连续延拓权重 P（7 级 × 4 行，行主序）。</summary>
        inline constexpr Float64 Dopri5P[28] =
        {
            1.0, -8048581381.0 / 2820520608.0, 8663915743.0 / 2820520608.0,
            -12715105075.0 / 11282082432.0,
            0.0, 0.0, 0.0, 0.0,
            0.0, 131558114200.0 / 32700410799.0, -68118460800.0 / 10900136933.0,
            87487479700.0 / 32700410799.0,
            0.0, -1754552775.0 / 470086768.0, 14199869525.0 / 1410260304.0,
            -10690763975.0 / 1880347072.0,
            0.0, 127303824393.0 / 49829197408.0, -318862633887.0 / 49829197408.0,
            701980252875.0 / 199316789632.0,
            0.0, -282668133.0 / 205662961.0, 2019193451.0 / 616988883.0,
            -1453857185.0 / 822651844.0,
            0.0, 40617522.0 / 29380423.0, -110615467.0 / 29380423.0,
            69997945.0 / 29380423.0,
        };

        /// <summary>RK23（Bogacki-Shampine 3(2)）的 3 级系数 A（零填充的 3×3）。</summary>
        inline constexpr Float64 Bs23A[9] =
        {
            0.0, 0.0, 0.0,
            1.0 / 2.0, 0.0, 0.0,
            0.0, 3.0 / 4.0, 0.0,
        };

        /// <summary>RK23 的主公式权重 b。</summary>
        inline constexpr Float64 Bs23B[3] = { 2.0 / 9.0, 1.0 / 3.0, 4.0 / 9.0 };

        /// <summary>RK23 的级时刻系数 c。</summary>
        inline constexpr Float64 Bs23C[3] = { 0.0, 1.0 / 2.0, 3.0 / 4.0 };

        /// <summary>RK23 的误差权重（含 FSAL 末端导数，长度 4）。</summary>
        inline constexpr Float64 Bs23E[4] =
        {
            5.0 / 72.0, -1.0 / 12.0, -1.0 / 9.0, 1.0 / 8.0,
        };

        /// <summary>RK23 的三次连续延拓权重 P（4 级 × 3 行，行主序）。</summary>
        inline constexpr Float64 Bs23P[12] =
        {
            1.0, -4.0 / 3.0, 5.0 / 9.0,
            0.0, 1.0, -2.0 / 3.0,
            0.0, 4.0 / 3.0, -8.0 / 9.0,
            0.0, -1.0, 1.0,
        };

        /// <summary>RKF45（Fehlberg 4(5)）的 6 级系数 A（零填充的 6×6）。</summary>
        inline constexpr Float64 Rkf45A[36] =
        {
            0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
            1.0 / 4.0, 0.0, 0.0, 0.0, 0.0, 0.0,
            3.0 / 32.0, 9.0 / 32.0, 0.0, 0.0, 0.0, 0.0,
            1932.0 / 2197.0, -7200.0 / 2197.0, 7296.0 / 2197.0, 0.0, 0.0, 0.0,
            439.0 / 216.0, -8.0, 3680.0 / 513.0, -845.0 / 4104.0, 0.0, 0.0,
            -8.0 / 27.0, 2.0, -3544.0 / 2565.0, 1859.0 / 4104.0, -11.0 / 40.0, 0.0,
        };

        /// <summary>RKF45 的五阶主公式权重 b。</summary>
        inline constexpr Float64 Rkf45B[6] =
        {
            16.0 / 135.0, 0.0, 6656.0 / 12825.0, 28561.0 / 56430.0, -9.0 / 50.0, 2.0 / 55.0,
        };

        /// <summary>RKF45 的级时刻系数 c。</summary>
        inline constexpr Float64 Rkf45C[6] =
        {
            0.0, 1.0 / 4.0, 3.0 / 8.0, 12.0 / 13.0, 1.0, 1.0 / 2.0,
        };

        /// <summary>RKF45 的误差权重 b - b*（无 FSAL，长度 6）。</summary>
        inline constexpr Float64 Rkf45E[6] =
        {
            16.0 / 135.0 - 25.0 / 216.0,
            0.0,
            6656.0 / 12825.0 - 1408.0 / 2565.0,
            28561.0 / 56430.0 - 2197.0 / 4104.0,
            -9.0 / 50.0 + 1.0 / 5.0,
            2.0 / 55.0,
        };

        /// <summary>经典 RK4 的 4 级系数 A（零填充的 4×4）。</summary>
        inline constexpr Float64 Rk4A[16] =
        {
            0.0, 0.0, 0.0, 0.0,
            0.5, 0.0, 0.0, 0.0,
            0.0, 0.5, 0.0, 0.0,
            0.0, 0.0, 1.0, 0.0,
        };

        /// <summary>经典 RK4 的主公式权重 b。</summary>
        inline constexpr Float64 Rk4B[4] = { 1.0 / 6.0, 1.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 };

        /// <summary>经典 RK4 的级时刻系数 c。</summary>
        inline constexpr Float64 Rk4C[4] = { 0.0, 0.5, 0.5, 1.0 };

        /// <summary>经典 RK4 的占位误差权重：全零，驱动器据此改用固定步长。</summary>
        inline constexpr Float64 Rk4E[4] = { 0.0, 0.0, 0.0, 0.0 };

        /// <summary>DOPRI5 的 Butcher 表描述（FSAL + 四次延拓）。</summary>
        /// <returns>指向静态表数据的描述结构。</returns>
        [[nodiscard]] inline OdeRkTableau Dopri5Tableau() noexcept
        {
            OdeRkTableau tableau;
            tableau.Stages = 6;
            tableau.A = Dopri5A;
            tableau.B = Dopri5B;
            tableau.C = Dopri5C;
            tableau.E = Dopri5E;
            tableau.ErrorOrder = 4;
            tableau.Fsal = true;
            tableau.DenseWeights = Dopri5P;
            tableau.DenseDegree = 4;
            return tableau;
        }

        /// <summary>RK23 的 Butcher 表描述（FSAL + 三次延拓）。</summary>
        /// <returns>指向静态表数据的描述结构。</returns>
        [[nodiscard]] inline OdeRkTableau BogackiShampineTableau() noexcept
        {
            OdeRkTableau tableau;
            tableau.Stages = 3;
            tableau.A = Bs23A;
            tableau.B = Bs23B;
            tableau.C = Bs23C;
            tableau.E = Bs23E;
            tableau.ErrorOrder = 2;
            tableau.Fsal = true;
            tableau.DenseWeights = Bs23P;
            tableau.DenseDegree = 3;
            return tableau;
        }

        /// <summary>RKF45 的 Butcher 表描述（无 FSAL，仅有 Hermite 稠密输出）。</summary>
        /// <returns>指向静态表数据的描述结构。</returns>
        [[nodiscard]] inline OdeRkTableau FehlbergTableau() noexcept
        {
            OdeRkTableau tableau;
            tableau.Stages = 6;
            tableau.A = Rkf45A;
            tableau.B = Rkf45B;
            tableau.C = Rkf45C;
            tableau.E = Rkf45E;
            tableau.ErrorOrder = 4;
            tableau.Fsal = false;
            tableau.DenseWeights = nullptr;
            tableau.DenseDegree = 0;
            return tableau;
        }

        /// <summary>经典 RK4 的 Butcher 表描述（无嵌入式误差估计，只用于定步长）。</summary>
        /// <returns>指向静态表数据的描述结构。</returns>
        [[nodiscard]] inline OdeRkTableau ClassicRk4Tableau() noexcept
        {
            OdeRkTableau tableau;
            tableau.Stages = 4;
            tableau.A = Rk4A;
            tableau.B = Rk4B;
            tableau.C = Rk4C;
            tableau.E = Rk4E;
            tableau.ErrorOrder = 4;
            tableau.Fsal = false;
            tableau.DenseWeights = nullptr;
            tableau.DenseDegree = 0;
            return tableau;
        }

        /// <summary>区间长度与方向：Span 为 |t1-t0|，Direction 为 +1 或 -1。</summary>
        struct OdeInterval
        {
            /// <summary>区间长度（非负）。</summary>
            Float64 Span = 0.0;
            /// <summary>积分方向：t1 大于等于 t0 时为 +1，否则为 -1。</summary>
            Float64 Direction = 1.0;
            /// <summary>区间是否为零长度。</summary>
            bool Empty = true;
        };

        /// <summary>把 t0、t1 归一化成区间描述。</summary>
        /// <param name="t0">起始时刻。</param>
        /// <param name="t1">结束时刻。</param>
        /// <returns>区间描述；t0 与 t1 相等时 Empty 为 true。</returns>
        [[nodiscard]] inline OdeInterval MakeOdeInterval(Float64 t0, Float64 t1) noexcept
        {
            OdeInterval interval;
            if (t1 == t0)
            {
                interval.Span = 0.0;
                interval.Direction = 1.0;
                interval.Empty = true;
                return interval;
            }
            interval.Direction = t1 > t0 ? 1.0 : -1.0;
            interval.Span = t1 > t0 ? (t1 - t0) : (t0 - t1);
            interval.Empty = false;
            return interval;
        }

        /// <summary>校验公共选项，把非法值报告为错误消息。</summary>
        /// <param name="options">待校验的选项。</param>
        /// <param name="message">输出：错误消息；合法时为空。</param>
        /// <returns>选项合法时返回 true。</returns>
        [[nodiscard]] inline bool ValidateOdeOptions(const OdeOptions& options, String& message)
        {
            if (!(options.RelativeTolerance > 0.0) || !OdeIsFinite(options.RelativeTolerance))
            {
                message = String("RelativeTolerance must be a positive finite number.");
                return false;
            }
            if (!(options.AbsoluteTolerance > 0.0) || !OdeIsFinite(options.AbsoluteTolerance))
            {
                message = String("AbsoluteTolerance must be a positive finite number.");
                return false;
            }
            if (!(options.SafetyFactor > 0.0) || options.SafetyFactor > 1.0)
            {
                message = String("SafetyFactor must lie in (0, 1].");
                return false;
            }
            if (!(options.MinimumFactor > 0.0) || options.MaximumFactor < options.MinimumFactor)
            {
                message = String("MinimumFactor/MaximumFactor must satisfy 0 < min <= max.");
                return false;
            }
            if (options.MaximumSteps == 0)
            {
                message = String("MaximumSteps must be at least 1.");
                return false;
            }
            if (options.MinimumStep < 0.0 || options.MaximumStep < 0.0 || options.FixedStep < 0.0)
            {
                message = String("MinimumStep, MaximumStep and FixedStep are magnitudes, so they must be non-negative.");
                return false;
            }
            return true;
        }

        /// <summary>校验初始状态：非空且所有分量有限。</summary>
        /// <param name="initial">初始状态。</param>
        /// <param name="message">输出：错误消息。</param>
        /// <returns>合法时返回 true。</returns>
        [[nodiscard]] inline bool ValidateOdeInitialState(const Collections::List<Float64>& initial,
                                                          String& message)
        {
            if (initial.Count() == 0)
            {
                message = String("Initial state must have at least one component.");
                return false;
            }
            for (SizeType component = 0; component < initial.Count(); ++component)
            {
                if (!OdeIsFinite(initial[component]))
                {
                    message = String("Initial state contains NaN or infinite components.");
                    return false;
                }
            }
            return true;
        }

        /// <summary>按 Hairer 的经验公式选初始步长（与 scipy 的 select_initial_step 同思路）。</summary>
        /// <param name="evaluator">右端函数调用器（会额外消耗一次 f 求值）。</param>
        /// <param name="t0">起始时刻。</param>
        /// <param name="state">起始状态，长度为 dimension。</param>
        /// <param name="derivative">起始导数 f(t0, state)。</param>
        /// <param name="dimension">状态维数。</param>
        /// <param name="interval">区间描述。</param>
        /// <param name="order">误差估计阶数 q。</param>
        /// <param name="options">求解选项，提供容限与安全系数。</param>
        /// <returns>建议的初始步长绝对值；无法给出正步长时返回 0。</returns>
        template <typename TFunction>
        [[nodiscard]] Float64 OdeSelectInitialStep(OdeEvaluator<TFunction>& evaluator, Float64 t0,
                                                   const Float64* state, const Float64* derivative,
                                                   SizeType dimension, const OdeInterval& interval,
                                                   SizeType order, const OdeOptions& options)
        {
            const Float64 scaleFloor = options.AbsoluteTolerance;
            Float64 stateNorm = 0.0;
            Float64 derivativeNorm = 0.0;
            for (SizeType component = 0; component < dimension; ++component)
            {
                const Float64 magnitude = state[component] < 0.0 ? -state[component] : state[component];
                const Float64 scale = scaleFloor + options.RelativeTolerance * magnitude;
                stateNorm += (state[component] / scale) * (state[component] / scale);
                derivativeNorm += (derivative[component] / scale) * (derivative[component] / scale);
            }
            stateNorm = std::sqrt(stateNorm / static_cast<Float64>(dimension));
            derivativeNorm = std::sqrt(derivativeNorm / static_cast<Float64>(dimension));

            Float64 candidate = 0.0;
            if (stateNorm < 1e-5 || derivativeNorm < 1e-5)
            {
                candidate = 1e-6;
            }
            else
            {
                candidate = 0.01 * stateNorm / derivativeNorm;
            }
            if (!(candidate > 1e-6)) { candidate = 1e-6; }
            if (candidate > 100.0 * interval.Span) { candidate = 100.0 * interval.Span; }
            if (candidate > interval.Span) { candidate = interval.Span; }

            Collections::List<Float64> shifted(dimension);
            Collections::List<Float64> shiftedDerivative(dimension);
            for (SizeType component = 0; component < dimension; ++component)
            {
                shifted[component] = state[component] +
                                     candidate * interval.Direction * derivative[component];
            }
            evaluator(t0 + candidate * interval.Direction, shifted.Data(), shiftedDerivative.Data(),
                      dimension);

            Float64 secondNorm = 0.0;
            for (SizeType component = 0; component < dimension; ++component)
            {
                const Float64 magnitude = shifted[component] < 0.0 ? -shifted[component]
                                                                  : shifted[component];
                const Float64 scale = scaleFloor + options.RelativeTolerance * magnitude;
                const Float64 difference = shiftedDerivative[component] - derivative[component];
                secondNorm += (difference / scale) * (difference / scale);
            }
            secondNorm = std::sqrt(secondNorm / static_cast<Float64>(dimension));

            const Float64 denominator = derivativeNorm > secondNorm ? derivativeNorm : secondNorm;
            Float64 step = candidate;
            if (denominator > 1e-16 && OdeIsFinite(denominator))
            {
                const Float64 tolerance = options.AbsoluteTolerance +
                                          options.RelativeTolerance * stateNorm;
                const Float64 ratio = denominator / tolerance;
                const Float64 upper = std::pow(ratio, 1.0 / static_cast<Float64>(order + 1)) /
                                      options.SafetyFactor;
                if (upper > 1e-6 && OdeIsFinite(upper) && upper * 100.0 < step)
                {
                    step = upper * 100.0;
                }
            }
            if (step > interval.Span) { step = interval.Span; }
            return step > 0.0 && OdeIsFinite(step) ? step : 0.0;
        }

        /// <summary>把 void 观察者适配成返回 false 的步骤钩子（永不请求停止）。</summary>
        /// <typeparam name="TObserver">观察者类型。</typeparam>
        template <typename TObserver>
        class OdeObserverHook
        {
        public:
            /// <summary>绑定观察者。</summary>
            /// <param name="observer">观察者引用，生命周期必须覆盖本对象。</param>
            explicit OdeObserverHook(TObserver& observer) noexcept
                : target(observer)
            {}

            /// <summary>转发一次步骤通知，永不请求停止。</summary>
            /// <param name="info">步骤信息。</param>
            /// <returns>恒为 false。</returns>
            bool operator()(const OdeStepInfo& info)
            {
                target(info);
                return false;
            }

        private:
            /// <summary>被包装的观察者。</summary>
            TObserver& target;
        };

    }  // namespace Implementation

    // ========================================================================
    //  显式 Runge-Kutta 的 Butcher 表 + 求解驱动
    //
    //  为什么单独补这一块：本文件此前只有选项、结果、稠密插值段、适配器与求值器，
    //  没有任何把「f + 初值 + 区间」变成轨迹的入口，所以模块实际上不可用。
    //  这里补四个显式嵌入对（RK4 无嵌入误差估计、RKF45、Dormand-Prince 5(4)、
    //  Bogacki-Shampine 3(2)），并提供自适应与定步长两种驱动。
    // ========================================================================

    /// <summary>显式 Runge-Kutta 的 Butcher 表（含嵌入对）。</summary>
    /// <typeparam name="R">阶数信息由实例携带，模板参数保留以便后续扩展。</typeparam>
    /// <remarks>
    /// 只支持显式方法：<c>A</c> 严格下三角（第 i 行只用前 i 个阶段），
    /// 因此 <c>a[i][j]</c> 在 <c>j &gt;= i</c> 处恒为 0 且不参与计算。
    /// 阶数与嵌入阶数分别用于步长控制中的指数 <c>1/(p+1)</c>。
    /// </remarks>
    template <Int32 R>
    struct OdeButcherTableau
    {
        /// <summary>阶段数。</summary>
        Int32 Stages = 0;
        /// <summary>主方法的阶。</summary>
        Int32 Order = 0;
        /// <summary>嵌入（误差估计）方法的阶；0 表示没有嵌入对，必须定步长。</summary>
        Int32 EmbeddedOrder = 0;
        /// <summary>是否为 FSAL（首末阶段相同，最后一步的 k 可复用为下一步的 k1）。</summary>
        bool FirstSameAsLast = false;
        /// <summary>阶段系数：<c>a[i][j]</c>，下标按行主序存放在 <c>Coefficients</c> 里。</summary>
        const Float64* Coefficients = nullptr;
        /// <summary>节点 <c>c[i]</c>。</summary>
        const Float64* Nodes = nullptr;
        /// <summary>主权重 <c>b[i]</c>。</summary>
        const Float64* Weights = nullptr;
        /// <summary>嵌入权重 <c>bhat[i]</c>；<c>EmbeddedOrder == 0</c> 时可为 nullptr。</summary>
        const Float64* ErrorWeights = nullptr;

        /// <summary>取阶段系数 <c>a[i][j]</c>。</summary>
        /// <param name="stage">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>系数；越界返回 0。</returns>
        [[nodiscard]] Float64 A(Int32 stage, Int32 column) const noexcept
        {
            if (stage < 0 || stage >= Stages || column < 0 || column >= stage) { return 0.0; }
            return Coefficients[stage * Stages + column];
        }
    };

    /// <summary>常微分方程初值问题的求解驱动（静态门面）。</summary>
    /// <remarks>
    /// 只实现显式方法。隐式方法（ImplicitEuler / Trapezoidal / BDF2）在
    /// <c>OdeMethod</c> 里有枚举值但没有驱动，调用会返回 <c>Success=false</c>
    /// 并在 <c>Error</c> 中说明，而不是给出错误的结果。
    /// </remarks>
    class OdeSolver final
    {
    private:
        /// <summary>RK4 的 Butcher 表（无嵌入对）。</summary>
        struct Rk4Table
        {
            /// <summary>字段 <c>N</c>：保存所属类型的状态。</summary>
            static constexpr Int32 N = 4;
            /// <summary>字段 <c>C</c>：保存所属类型的状态。</summary>
            static const Float64 C[N];
            /// <summary>字段 <c>B</c>：保存所属类型的状态。</summary>
            static const Float64 B[N];
            /// <summary>字段 <c>M</c>：保存所属类型的状态。</summary>
            static const Float64 M[N * N];
        };

        /// <summary>RKF45 的 Butcher 表。</summary>
        struct Rkf45Table
        {
            /// <summary>字段 <c>N</c>：保存所属类型的状态。</summary>
            static constexpr Int32 N = 6;
            /// <summary>字段 <c>C</c>：保存所属类型的状态。</summary>
            static const Float64 C[N];
            /// <summary>字段 <c>B</c>：保存所属类型的状态。</summary>
            static const Float64 B[N];
            /// <summary>字段 <c>E</c>：保存所属类型的状态。</summary>
            static const Float64 E[N];
            /// <summary>字段 <c>M</c>：保存所属类型的状态。</summary>
            static const Float64 M[N * N];
        };

        /// <summary>Dormand-Prince 5(4) 的 Butcher 表。</summary>
        struct Dopri5Table
        {
            /// <summary>字段 <c>N</c>：保存所属类型的状态。</summary>
            static constexpr Int32 N = 7;
            /// <summary>字段 <c>C</c>：保存所属类型的状态。</summary>
            static const Float64 C[N];
            /// <summary>字段 <c>B</c>：保存所属类型的状态。</summary>
            static const Float64 B[N];
            /// <summary>字段 <c>E</c>：保存所属类型的状态。</summary>
            static const Float64 E[N];
            /// <summary>字段 <c>M</c>：保存所属类型的状态。</summary>
            static const Float64 M[N * N];
        };

        /// <summary>Bogacki-Shampine 3(2) 的 Butcher 表。</summary>
        struct Bs32Table
        {
            /// <summary>字段 <c>N</c>：保存所属类型的状态。</summary>
            static constexpr Int32 N = 4;
            /// <summary>字段 <c>C</c>：保存所属类型的状态。</summary>
            static const Float64 C[N];
            /// <summary>字段 <c>B</c>：保存所属类型的状态。</summary>
            static const Float64 B[N];
            /// <summary>字段 <c>E</c>：保存所属类型的状态。</summary>
            static const Float64 E[N];
            /// <summary>字段 <c>M</c>：保存所属类型的状态。</summary>
            static const Float64 M[N * N];
        };

        /// <summary>按方法名选择表，返回表项数量；不支持的组合返回 0。</summary>
        /// <param name="method">方法。</param>
        /// <param name="stages">输出：阶段数。</param>
        /// <param name="order">输出：主阶。</param>
        /// <param name="embedded">输出：嵌入阶（0 表示没有误差估计）。</param>
        /// <param name="fsal">输出：是否 FSAL。</param>
        /// <param name="c">输出：节点表指针。</param>
        /// <param name="b">输出：主权重指针。</param>
        /// <param name="e">输出：嵌入误差权重指针，可为 nullptr。</param>
        /// <param name="m">输出：阶段系数矩阵（行主序，列数为 stages）。</param>
        /// <returns>可用时返回阶段数，否则返回 0。</returns>
        static Int32 SelectTable(OdeMethod method, Int32& stages, Int32& order, Int32& embedded,
                                 bool& fsal, const Float64*& c, const Float64*& b,
                                 const Float64*& e, const Float64*& m) noexcept
        {
            switch (method)
            {
            case OdeMethod::ClassicRungeKutta4:
                stages = Rk4Table::N; order = 4; embedded = 0; fsal = false;
                c = Rk4Table::C; b = Rk4Table::B; e = nullptr; m = Rk4Table::M;
                return Rk4Table::N;
            case OdeMethod::RungeKuttaFehlberg45:
                stages = Rkf45Table::N; order = 5; embedded = 4; fsal = false;
                c = Rkf45Table::C; b = Rkf45Table::B; e = Rkf45Table::E; m = Rkf45Table::M;
                return Rkf45Table::N;
            case OdeMethod::DormandPrince45:
                stages = Dopri5Table::N; order = 5; embedded = 4; fsal = true;
                c = Dopri5Table::C; b = Dopri5Table::B; e = Dopri5Table::E; m = Dopri5Table::M;
                return Dopri5Table::N;
            case OdeMethod::BogackiShampine32:
                stages = Bs32Table::N; order = 3; embedded = 2; fsal = true;
                c = Bs32Table::C; b = Bs32Table::B; e = Bs32Table::E; m = Bs32Table::M;
                return Bs32Table::N;
            default:
                return 0;
            }
        }

        /// <summary>按容差与状态范数计算允许的局部误差上界。</summary>
        /// <param name="options">选项。</param>
        /// <param name="state">当前状态。</param>
        /// <param name="dimension">维数。</param>
        /// <returns>标量容差；分量取 <c>atol + rtol·|y_i|</c>，再用最大范数或 RMS 合并。</returns>
        static Float64 ToleratedError(const OdeOptions& options, const Float64* state,
                                      SizeType dimension) noexcept
        {
            Float64 accumulated = 0.0;
            Float64 largest = 0.0;
            for (SizeType i = 0; i < dimension; ++i)
            {
                const Float64 scale = std::fabs(state[i]);
                const Float64 tolerance =
                    options.AbsoluteTolerance + options.RelativeTolerance * scale;
                const Float64 ratio = tolerance > 0.0 ? tolerance : options.AbsoluteTolerance;
                accumulated += ratio * ratio;
                if (ratio > largest) { largest = ratio; }
            }
            if (dimension == 0) { return options.AbsoluteTolerance; }
            if (options.UseMaximumNorm) { return largest; }
            return std::sqrt(accumulated / static_cast<Float64>(dimension));
        }

        /// <summary>单步显式 Runge-Kutta（含嵌入误差估计）。</summary>
        /// <param name="evaluate">右端函数适配器。</param>
        /// <param name="c">节点表。</param>
        /// <param name="b">主权重。</param>
        /// <param name="e">误差权重；为 nullptr 时不估计误差。</param>
        /// <param name="m">阶段系数矩阵。</param>
        /// <param name="stages">阶段数。</param>
        /// <param name="time">当前时刻。</param>
        /// <param name="step">步长。</param>
        /// <param name="state">当前状态（只读）。</param>
        /// <param name="next">输出：主方法给出的下一状态。</param>
        /// <param name="errorNorm">输出：按容差归一化后的误差范数；无嵌入对时为 0。</param>
        /// <param name="dimension">维数。</param>
        /// <param name="options">选项。</param>
        /// <param name="stagesBuffer">复用的阶段导数缓冲，长度至少 <c>stages*dimension</c>。</param>
        /// <param name="trial">复用的状态缓冲，长度至少 <c>dimension</c>。</param>
        template <typename TEvaluator>
        static void TakeStep(TEvaluator& evaluate, const Float64* c, const Float64* b,
                             const Float64* e, const Float64* m, Int32 stages, Float64 time,
                             Float64 step, const Float64* state, Float64* next,
                             Float64& errorNorm, SizeType dimension, const OdeOptions& options,
                             Float64* stagesBuffer, Float64* trial) noexcept
        {
            for (Int32 stage = 0; stage < stages; ++stage)
            {
                for (SizeType i = 0; i < dimension; ++i) { trial[i] = state[i]; }
                for (Int32 previous = 0; previous < stage; ++previous)
                {
                    const Float64 coefficient = m[static_cast<SizeType>(stage * stages + previous)];
                    if (coefficient == 0.0) { continue; }
                    const Float64 weight = step * coefficient;
                    const Float64* derivative = stagesBuffer + static_cast<SizeType>(previous) * dimension;
                    for (SizeType i = 0; i < dimension; ++i) { trial[i] += weight * derivative[i]; }
                }
                evaluate(time + c[stage] * step, trial,
                         stagesBuffer + static_cast<SizeType>(stage) * dimension, dimension);
            }

            for (SizeType i = 0; i < dimension; ++i) { next[i] = state[i]; }
            for (Int32 stage = 0; stage < stages; ++stage)
            {
                const Float64 weight = step * b[stage];
                if (weight == 0.0) { continue; }
                const Float64* derivative = stagesBuffer + static_cast<SizeType>(stage) * dimension;
                for (SizeType i = 0; i < dimension; ++i) { next[i] += weight * derivative[i]; }
            }

            errorNorm = 0.0;
            if (e == nullptr || dimension == 0) { return; }

            const Float64 tolerance = ToleratedError(options, state, dimension);
            if (!(tolerance > 0.0)) { return; }
            Float64 accumulated = 0.0;
            for (SizeType i = 0; i < dimension; ++i)
            {
                Float64 delta = 0.0;
                for (Int32 stage = 0; stage < stages; ++stage)
                {
                    const Float64 weight = e[stage];
                    if (weight == 0.0) { continue; }
                    delta += weight * stagesBuffer[static_cast<SizeType>(stage) * dimension + i];
                }
                const Float64 normalized = step * delta / tolerance;
                accumulated += normalized * normalized;
            }
            errorNorm = options.UseMaximumNorm
                ? std::sqrt(accumulated)
                : std::sqrt(accumulated / static_cast<Float64>(dimension));
        }

    public:
        /// <summary>用自适应步长积分一个初值问题。</summary>
        /// <typeparam name="TSystem">右端函数类型，签名可以是 <c>(Float64, const Float64*, Float64*)</c>
        /// 或 <c>(Float64, List&lt;Float64&gt;&amp;, List&lt;Float64&gt;&amp;)</c>。</typeparam>
        /// <param name="function">右端函数，按引用传入，生命周期需覆盖本次调用。</param>
        /// <param name="initialState">初值。</param>
        /// <param name="startTime">起始时刻。</param>
        /// <param name="endTime">终止时刻；允许小于起始时刻（反向积分）。</param>
        /// <param name="options">求解选项。</param>
        /// <param name="method">方法；只支持显式方法。</param>
        /// <returns>轨迹与统计；失败时 <c>Success=false</c> 并在 <c>Error</c> 中说明。</returns>
        /// <remarks>
        /// 步长控制用最朴素的初等控制器：<c>factor = SafetyFactor·err^(-1/(p+1))</c>，
        /// 夹在 <c>[MinimumFactor, MaximumFactor]</c> 之间。没有 PI 记忆项，
        /// 因此在刚性边缘问题上会比带 PI 的实现多拒绝几步，但行为可预测。
        /// </remarks>
        template <typename TSystem>
        [[nodiscard]] static OdeResult Integrate(TSystem& function,
                                                  const Collections::List<Float64>& initialState,
                                                  Float64 startTime, Float64 endTime,
                                                  OdeOptions options = OdeOptions(),
                                                  OdeMethod method = OdeMethod::DormandPrince45)
        {
            OdeResult result;
            const SizeType dimension = initialState.Count();
            if (dimension == 0)
            {
                result.Error = String("OdeSolver::Integrate: initialState is empty.");
                return result;
            }
            for (SizeType i = 0; i < dimension; ++i)
            {
                if (!std::isfinite(initialState[i]))
                {
                    result.Error = String("OdeSolver::Integrate: initialState contains NaN or infinity.");
                    return result;
                }
            }
            if (!std::isfinite(startTime) || !std::isfinite(endTime))
            {
                result.Error = String("OdeSolver::Integrate: interval endpoints must be finite.");
                return result;
            }
            if (startTime == endTime)
            {
                result.Times.Add(startTime);
                result.States.Add(initialState);
                result.Success = true;
                return result;
            }
            if (!(options.RelativeTolerance > 0.0) || !(options.AbsoluteTolerance > 0.0))
            {
                result.Error = String("OdeSolver::Integrate: tolerances must be positive.");
                return result;
            }
            if (options.MaximumSteps == 0)
            {
                result.Error = String("OdeSolver::Integrate: MaximumSteps is zero.");
                return result;
            }

            Int32 stages = 0;
            Int32 order = 0;
            Int32 embedded = 0;
            bool fsal = false;
            const Float64* c = nullptr;
            const Float64* b = nullptr;
            const Float64* e = nullptr;
            const Float64* m = nullptr;
            if (SelectTable(method, stages, order, embedded, fsal, c, b, e, m) == 0)
            {
                result.Error = String("OdeSolver::Integrate: method is not an explicit Runge-Kutta pair.");
                return result;
            }

            Implementation::OdeEvaluator<TSystem> evaluate(function);
            const Float64 direction = endTime > startTime ? 1.0 : -1.0;
            const Float64 span = std::fabs(endTime - startTime);

            Collections::List<Float64> state = initialState;
            Collections::List<Float64> next;
            next.Resize(dimension, 0.0);
            Collections::List<Float64> stagesBuffer;
            stagesBuffer.Resize(static_cast<SizeType>(stages) * dimension, 0.0);
            Collections::List<Float64> trial;
            trial.Resize(dimension, 0.0);

            Float64 time = startTime;
            Float64 step = options.FixedStep > 0.0
                ? options.FixedStep
                : (options.InitialStep > 0.0 ? options.InitialStep : span * 1e-3);
            if (!(step > 0.0) || !std::isfinite(step)) { step = span * 1e-3; }
            if (!(step > 0.0)) { step = span; }
            const Float64 minimumStep = options.MinimumStep > 0.0 ? options.MinimumStep : span * 1e-14;
            const Float64 maximumStep = options.MaximumStep > 0.0 ? options.MaximumStep : span;

            result.Times.Add(time);
            result.States.Add(state);

            UInt64 evaluationsBefore = 0;
            while (std::fabs(time - endTime) > 0.0)
            {
                if (result.AcceptedSteps + result.RejectedSteps >= options.MaximumSteps)
                {
                    result.Error = String("OdeSolver::Integrate: MaximumSteps reached.");
                    result.LastStep = step;
                    result.FunctionEvals = evaluate.Count() - evaluationsBefore;
                    return result;
                }

                const Float64 remaining = std::fabs(endTime - time);
                Float64 trialStep = step;
                if (trialStep > remaining) { trialStep = remaining; }
                if (trialStep > maximumStep) { trialStep = maximumStep; }
                if (trialStep < minimumStep && remaining > minimumStep)
                {
                    result.Error = String("OdeSolver::Integrate: step size underflow.");
                    result.LastStep = trialStep;
                    result.FunctionEvals = evaluate.Count() - evaluationsBefore;
                    return result;
                }

                Float64 errorNorm = 0.0;
                TakeStep(evaluate, c, b, e, m, stages, time, direction * trialStep,
                         state.Data(), next.Data(), errorNorm, dimension, options,
                         stagesBuffer.Data(), trial.Data());

                if (!std::isfinite(errorNorm))
                {
                    // f 返回了非有限值：拒绝这一步并缩小步长重试。
                    errorNorm = 1e9;
                }

                const bool accept = (e == nullptr) || (errorNorm <= 1.0);
                if (accept)
                {
                    const Float64 previousTime = time;
                    time += direction * trialStep;
                    for (SizeType i = 0; i < dimension; ++i) { state[i] = next[i]; }
                    ++result.AcceptedSteps;
                    result.Times.Add(time);
                    result.States.Add(state);

                    (void)previousTime;

                    if (e == nullptr)
                    {
                        step = trialStep;
                    }
                    else
                    {
                        const Float64 exponent = 1.0 / static_cast<Float64>(embedded + 1);
                        Float64 factor = options.MaximumFactor;
                        if (errorNorm > 0.0)
                        {
                            factor = options.SafetyFactor * std::pow(errorNorm, -exponent);
                        }
                        if (factor < options.MinimumFactor) { factor = options.MinimumFactor; }
                        if (factor > options.MaximumFactor) { factor = options.MaximumFactor; }
                        step = trialStep * factor;
                        if (!(step > 0.0) || !std::isfinite(step)) { step = trialStep; }
                    }
                    (void)fsal;
                    (void)order;
                }
                else
                {
                    ++result.RejectedSteps;
                    const Float64 exponent = 1.0 / static_cast<Float64>(embedded + 1);
                    Float64 factor = options.SafetyFactor * std::pow(errorNorm, -exponent);
                    if (factor < options.MinimumFactor) { factor = options.MinimumFactor; }
                    if (factor > 0.5) { factor = 0.5; }
                    step = trialStep * factor;
                    if (!(step >= minimumStep))
                    {
                        result.Error = String("OdeSolver::Integrate: step size underflow after rejection.");
                        result.LastStep = step;
                        result.FunctionEvals = evaluate.Count() - evaluationsBefore;
                        return result;
                    }
                }
            }

            result.LastStep = step;
            result.FunctionEvals = evaluate.Count() - evaluationsBefore;
            result.Success = true;
            return result;
        }

        /// <summary>用固定步长积分（无误差控制，用于阶数验证与可重现对照）。</summary>
        /// <typeparam name="TSystem">右端函数类型。</typeparam>
        /// <param name="function">右端函数。</param>
        /// <param name="initialState">初值。</param>
        /// <param name="startTime">起始时刻。</param>
        /// <param name="endTime">终止时刻。</param>
        /// <param name="step">固定步长，必须为正；最后一步会截断到终点。</param>
        /// <param name="method">方法；只支持显式方法。</param>
        /// <returns>轨迹与统计。</returns>
        template <typename TSystem>
        [[nodiscard]] static OdeResult IntegrateFixed(TSystem& function,
                                                       const Collections::List<Float64>& initialState,
                                                       Float64 startTime, Float64 endTime,
                                                       Float64 step,
                                                       OdeMethod method = OdeMethod::ClassicRungeKutta4)
        {
            OdeResult result;
            const SizeType dimension = initialState.Count();
            if (dimension == 0)
            {
                result.Error = String("OdeSolver::IntegrateFixed: initialState is empty.");
                return result;
            }
            if (!(step > 0.0) || !std::isfinite(step))
            {
                result.Error = String("OdeSolver::IntegrateFixed: step must be positive and finite.");
                return result;
            }
            if (startTime == endTime)
            {
                result.Times.Add(startTime);
                result.States.Add(initialState);
                result.Success = true;
                return result;
            }

            Int32 stages = 0;
            Int32 order = 0;
            Int32 embedded = 0;
            bool fsal = false;
            const Float64* c = nullptr;
            const Float64* b = nullptr;
            const Float64* e = nullptr;
            const Float64* m = nullptr;
            if (SelectTable(method, stages, order, embedded, fsal, c, b, e, m) == 0)
            {
                result.Error = String("OdeSolver::IntegrateFixed: method is not an explicit Runge-Kutta pair.");
                return result;
            }

            OdeOptions options;
            Implementation::OdeEvaluator<TSystem> evaluate(function);
            const Float64 direction = endTime > startTime ? 1.0 : -1.0;

            Collections::List<Float64> state = initialState;
            Collections::List<Float64> next;
            next.Resize(dimension, 0.0);
            Collections::List<Float64> stagesBuffer;
            stagesBuffer.Resize(static_cast<SizeType>(stages) * dimension, 0.0);
            Collections::List<Float64> trial;
            trial.Resize(dimension, 0.0);

            Float64 time = startTime;
            result.Times.Add(time);
            result.States.Add(state);

            const SizeType guard = 10000000;
            while (std::fabs(time - endTime) > 1e-12 * (1.0 + std::fabs(endTime)))
            {
                if (result.AcceptedSteps >= guard)
                {
                    result.Error = String("OdeSolver::IntegrateFixed: step count cap reached.");
                    return result;
                }
                const Float64 remaining = std::fabs(endTime - time);
                Float64 take = step;
                if (take > remaining) { take = remaining; }
                Float64 errorNorm = 0.0;
                TakeStep(evaluate, c, b, e, m, stages, time, direction * take,
                         state.Data(), next.Data(), errorNorm, dimension, options,
                         stagesBuffer.Data(), trial.Data());
                time += direction * take;
                for (SizeType i = 0; i < dimension; ++i) { state[i] = next[i]; }
                ++result.AcceptedSteps;
                result.Times.Add(time);
                result.States.Add(state);
            }

            result.LastStep = step;
            result.FunctionEvals = evaluate.Count();
            result.Success = true;
            return result;
        }

        /// <summary>估计某个方法在给定问题上的观测收敛阶。</summary>
        /// <typeparam name="TSystem">右端函数类型。</typeparam>
        /// <param name="function">右端函数。</param>
        /// <param name="initialState">初值。</param>
        /// <param name="startTime">起始时刻。</param>
        /// <param name="endTime">终止时刻。</param>
        /// <param name="reference">终点处的解析解（或高精度参考解）。</param>
        /// <param name="initialStep">最大的一档步长；后续依次减半。</param>
        /// <param name="levels">档数，至少 3。</param>
        /// <param name="method">方法。</param>
        /// <returns>每一档的步长与误差，以及由相邻两档算出的观测阶。</returns>
        /// <remarks>观测阶由 <c>log2(e_{k}/e_{k+1})</c> 给出，是判断实现是否真的达到标称阶的硬指标。</remarks>
        template <typename TSystem>
        [[nodiscard]] static OdeOrderStudy EstimateOrder(TSystem& function,
                                                          const Collections::List<Float64>& initialState,
                                                          Float64 startTime, Float64 endTime,
                                                          const Collections::List<Float64>& reference,
                                                          Float64 initialStep, Int32 levels,
                                                          OdeMethod method = OdeMethod::ClassicRungeKutta4)
        {
            OdeOrderStudy study;
            study.Method = method;
            if (levels < 2 || !(initialStep > 0.0)) { return study; }

            Collections::List<Float64> steps;
            Collections::List<Float64> errors;
            Float64 step = initialStep;
            for (Int32 level = 0; level < levels; ++level)
            {
                const OdeResult trajectory =
                    IntegrateFixed(function, initialState, startTime, endTime, step, method);
                if (!trajectory.Success)
                {
                    study.Error = trajectory.Error;
                    return study;
                }
                Float64 worst = 0.0;
                const Collections::List<Float64>& finalState = trajectory.States[trajectory.States.Count() - 1];
                const SizeType count = finalState.Count() < reference.Count()
                    ? finalState.Count() : reference.Count();
                for (SizeType i = 0; i < count; ++i)
                {
                    const Float64 delta = std::fabs(finalState[i] - reference[i]);
                    if (delta > worst) { worst = delta; }
                }
                steps.Add(step);
                errors.Add(worst);
                step *= 0.5;
            }

            study.StepSizes = steps;
            study.Errors = errors;
            for (SizeType i = 0; i + 1 < errors.Count(); ++i)
            {
                const Float64 coarse = errors[i];
                const Float64 fine = errors[i + 1];
                Float64 observed = 0.0;
                if (coarse > 0.0 && fine > 0.0)
                {
                    observed = std::log(coarse / fine) / std::log(2.0);
                }
                study.ObservedOrders.Add(observed);
            }

            // 最小二乘拟合 (log h, log e) 的斜率，斜率取负即观测阶。
            // 之前这里从未给 LeastSquaresOrder 赋值，字段永远是 0.0——
            // 文档承诺了它，实现却没有算，属于「声明了但没接上」。
            if (steps.Count() >= 2)
            {
                Float64 meanLogStep = 0.0;
                Float64 meanLogError = 0.0;
                SizeType usable = 0;
                for (SizeType i = 0; i < steps.Count(); ++i)
                {
                    if (steps[i] > 0.0 && errors[i] > 0.0)
                    {
                        meanLogStep += std::log(steps[i]);
                        meanLogError += std::log(errors[i]);
                        ++usable;
                    }
                }
                if (usable >= 2)
                {
                    meanLogStep /= static_cast<Float64>(usable);
                    meanLogError /= static_cast<Float64>(usable);
                    Float64 covariance = 0.0;
                    Float64 variance = 0.0;
                    for (SizeType i = 0; i < steps.Count(); ++i)
                    {
                        if (!(steps[i] > 0.0) || !(errors[i] > 0.0)) { continue; }
                        const Float64 dx = std::log(steps[i]) - meanLogStep;
                        covariance += dx * (std::log(errors[i]) - meanLogError);
                        variance += dx * dx;
                    }
                    // 斜率 = cov(log h, log e) / var(log h)。步长越大误差越大，斜率为正，
                    // 斜率本身就是观测阶，不需要再取相反数（此前取反导致恒为负值）。
                    if (variance > 0.0) { study.LeastSquaresOrder = covariance / variance; }
                }
            }
            study.Success = true;
            return study;
        }
    };

    /// <summary>字段 <c>C</c>：保存所属类型的状态。</summary>
    inline const Float64 OdeSolver::Rk4Table::C[OdeSolver::Rk4Table::N] = { 0.0, 0.5, 0.5, 1.0 };
    /// <summary>Rk4Table 的主方法权重（用于组合各阶段斜率得到高阶解）。</summary>
    inline const Float64 OdeSolver::Rk4Table::B[OdeSolver::Rk4Table::N] = {
        1.0 / 6.0, 1.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 };
    /// <summary>Rk4Table 的Butcher 表系数矩阵（各阶段斜率的线性组合）。</summary>
    inline const Float64 OdeSolver::Rk4Table::M[OdeSolver::Rk4Table::N * OdeSolver::Rk4Table::N] = {
        0.0, 0.0, 0.0, 0.0,
        0.5, 0.0, 0.0, 0.0,
        0.0, 0.5, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0 };

    /// <summary>Rkf45Table 的节点系数（各阶段的时间步分数）。</summary>
    inline const Float64 OdeSolver::Rkf45Table::C[OdeSolver::Rkf45Table::N] = {
        0.0, 1.0 / 4.0, 3.0 / 8.0, 12.0 / 13.0, 1.0, 1.0 / 2.0 };
    /// <summary>Rkf45Table 的主方法权重（用于组合各阶段斜率得到高阶解）。</summary>
    inline const Float64 OdeSolver::Rkf45Table::B[OdeSolver::Rkf45Table::N] = {
        16.0 / 135.0, 0.0, 6656.0 / 12825.0, 28561.0 / 56430.0, -9.0 / 50.0, 2.0 / 55.0 };
    /// <summary>Rkf45Table 的误差估计权重（高低阶解之差，用于自适应步长）。</summary>
    inline const Float64 OdeSolver::Rkf45Table::E[OdeSolver::Rkf45Table::N] = {
        16.0 / 135.0 - 25.0 / 216.0, 0.0,
        6656.0 / 12825.0 - 1408.0 / 2565.0,
        28561.0 / 56430.0 - 2197.0 / 4104.0,
        -9.0 / 50.0 + 1.0 / 5.0, 2.0 / 55.0 };
    /// <summary>Rkf45Table 的Butcher 表系数矩阵（各阶段斜率的线性组合）。</summary>
    inline const Float64 OdeSolver::Rkf45Table::M[OdeSolver::Rkf45Table::N * OdeSolver::Rkf45Table::N] = {
        0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
        1.0 / 4.0, 0.0, 0.0, 0.0, 0.0, 0.0,
        3.0 / 32.0, 9.0 / 32.0, 0.0, 0.0, 0.0, 0.0,
        1932.0 / 2197.0, -7200.0 / 2197.0, 7296.0 / 2197.0, 0.0, 0.0, 0.0,
        439.0 / 216.0, -8.0, 3680.0 / 513.0, -845.0 / 4104.0, 0.0, 0.0,
        -8.0 / 27.0, 2.0, -3544.0 / 2565.0, 1859.0 / 4104.0, -11.0 / 40.0, 0.0 };

    /// <summary>Dopri5Table 的节点系数（各阶段的时间步分数）。</summary>
    inline const Float64 OdeSolver::Dopri5Table::C[OdeSolver::Dopri5Table::N] = {
        0.0, 1.0 / 5.0, 3.0 / 10.0, 4.0 / 5.0, 8.0 / 9.0, 1.0, 1.0 };
    /// <summary>Dopri5Table 的主方法权重（用于组合各阶段斜率得到高阶解）。</summary>
    inline const Float64 OdeSolver::Dopri5Table::B[OdeSolver::Dopri5Table::N] = {
        35.0 / 384.0, 0.0, 500.0 / 1113.0, 125.0 / 192.0, -2187.0 / 6784.0, 11.0 / 84.0, 0.0 };
    /// <summary>Dopri5Table 的误差估计权重（高低阶解之差，用于自适应步长）。</summary>
    inline const Float64 OdeSolver::Dopri5Table::E[OdeSolver::Dopri5Table::N] = {
        35.0 / 384.0 - 5179.0 / 57600.0, 0.0,
        500.0 / 1113.0 - 7571.0 / 16695.0,
        125.0 / 192.0 - 393.0 / 640.0,
        -2187.0 / 6784.0 + 92097.0 / 339200.0,
        11.0 / 84.0 - 187.0 / 2100.0, -1.0 / 40.0 };
    /// <summary>Dopri5Table 的Butcher 表系数矩阵（各阶段斜率的线性组合）。</summary>
    inline const Float64 OdeSolver::Dopri5Table::M[OdeSolver::Dopri5Table::N * OdeSolver::Dopri5Table::N] = {
        0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
        1.0 / 5.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
        3.0 / 40.0, 9.0 / 40.0, 0.0, 0.0, 0.0, 0.0, 0.0,
        44.0 / 45.0, -56.0 / 15.0, 32.0 / 9.0, 0.0, 0.0, 0.0, 0.0,
        19372.0 / 6561.0, -25360.0 / 2187.0, 64448.0 / 6561.0, -212.0 / 729.0, 0.0, 0.0, 0.0,
        9017.0 / 3168.0, -355.0 / 33.0, 46732.0 / 5247.0, 49.0 / 176.0, -5103.0 / 18656.0, 0.0, 0.0,
        35.0 / 384.0, 0.0, 500.0 / 1113.0, 125.0 / 192.0, -2187.0 / 6784.0, 11.0 / 84.0, 0.0 };

    /// <summary>Bs32Table 的节点系数（各阶段的时间步分数）。</summary>
    inline const Float64 OdeSolver::Bs32Table::C[OdeSolver::Bs32Table::N] = {
        0.0, 1.0 / 2.0, 3.0 / 4.0, 1.0 };
    /// <summary>Bs32Table 的主方法权重（用于组合各阶段斜率得到高阶解）。</summary>
    inline const Float64 OdeSolver::Bs32Table::B[OdeSolver::Bs32Table::N] = {
        2.0 / 9.0, 1.0 / 3.0, 4.0 / 9.0, 0.0 };
    /// <summary>Bs32Table 的误差估计权重（高低阶解之差，用于自适应步长）。</summary>
    inline const Float64 OdeSolver::Bs32Table::E[OdeSolver::Bs32Table::N] = {
        2.0 / 9.0 - 7.0 / 24.0, 1.0 / 3.0 - 1.0 / 4.0, 4.0 / 9.0 - 1.0 / 3.0, -1.0 / 8.0 };
    /// <summary>Bs32Table 的Butcher 表系数矩阵（各阶段斜率的线性组合）。</summary>
    inline const Float64 OdeSolver::Bs32Table::M[OdeSolver::Bs32Table::N * OdeSolver::Bs32Table::N] = {
        0.0, 0.0, 0.0, 0.0,
        1.0 / 2.0, 0.0, 0.0, 0.0,
        0.0, 3.0 / 4.0, 0.0, 0.0,
        2.0 / 9.0, 1.0 / 3.0, 4.0 / 9.0, 0.0 };

}  // namespace ASL::Mathematics
