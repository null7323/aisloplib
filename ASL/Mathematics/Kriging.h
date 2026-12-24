#pragma once

// ============================================================================
//  ASL/Mathematics/Kriging.h
//  克里金插值（普通克里金）与高斯过程回归：空间协方差模型 + 变差函数拟合
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Mathematics 下已有的「由散点恢复曲面」能力都不是地统计意义的插值：
//    * Interpolation（分段线性 / Newton / 自然三次样条）只处理一维节点序列，
//      二维情形要先三角化再做分段线性 —— 那是纯几何插值，没有噪声模型，
//      也给不出预测方差，无法回答「这个预测值有多可信」；
//    * Spline 是曲线，Matrix / MatrixDecomposition 是通用线性代数，
//      KalmanFilter 是状态递推，NonlinearLeastSquares 是参数拟合 ——
//      它们各自是本文件的零件，但没有一个把「空间协方差 → 克里金方程 →
//      预测方差」这条链串起来；
//    * 普通克里金要解的是鞍点系统 [Γ 1; 1ᵀ 0]（左上角 Γ 半正定、右下角是
//      零块），Cholesky 对它必然失败。本文件用 MatrixDecomposition&lt;Float64&gt;
//      的 TryLu（部分主元 LU，失败返回 false、不抛异常）解这个不定系统，
//      并缓存分解结果供每个预测点复用；奇异（如两个样本落在同一坐标）由 LU
//      的缩放主元判据抓住，Build 返回 false 并写 LastError，绝不返回 NaN。
//  高斯过程回归是同一套数学的非空间（一维输入）视角：把变差函数 γ(h) 换成
//  平稳协方差 C(h) = σ²·(1 - γ(h)/Sill)，克里金方程组就退化成标准的
//  (K + jitter·I)·α = y 与后验均值 kᵀ·α、后验方差 C(0) - kᵀ·K⁻¹·k。
//
//  变差函数模型（半方差 γ(h)，h 为距离，u = h / Range）
//  --------------------------------------------------------------------------
//    模型          部分基台之外的形状                        有界
//    Nugget        γ(h &gt; 0) = Nugget（纯块金，Sill/Range 不用） 是
//    Spherical     Nugget + c·(1.5u - 0.5u³)，u ≥ 1 取 Sill      是
//    Exponential   Nugget + c·(1 - exp(-3u))                     是
//    Gaussian      Nugget + c·(1 - exp(-3u²))                    是
//    Cubic         Nugget + c·(7u² - 8.75u³ + 3.5u⁵ - 0.75u⁷)    是
//    Linear        Nugget + c·u（无基台）                         否
//    Power         Nugget + c·u^ω，ω ∈ (0, 2)（无基台）           否
//  其中 c = Sill - Nugget（偏基台），Sill 为基台。Spherical / Exponential /
//  Gaussian / Cubic 用「实用变程」约定：γ(Range) = 0.95·Sill（球状模型是
//  严格到达，其余按 3/Range 的系数到达 95%）。
//
//  零距离约定（两处，别混）
//  --------------------------------------------------------------------------
//    * Variogram::Evaluate 按任务约定 h = 0 返回 Nugget；
//    * Variogram::Semivariance 是克里金/GP 内部实际使用的版本，h = 0 返回 0，
//      即半方差的数学定义 γ(0) = 0。只有这个约定能让克里金矩阵的对角线为 0，
//      从而保证「样本点处预测值等于观测值、预测方差为 0」这条精确插值性质；
//      若对角线取 Nugget，则在样本点处的预测方差会等于 Nugget。
//
//  支持范围
//  --------------------------------------------------------------------------
//    * 二维平面上的各向同性 / 几何各向异性（AnisotropyRatio + Angle）稳定模型；
//    * 普通克里金（未知常数均值）与零均值高斯过程；没有泛克里金（趋势项）、
//      协同克里金、指示克里金、块克里金（block kriging）；
//    * Linear / Power 没有基台，因而不存在平稳协方差：可以用它们做克里金
//      （条件负定仍然成立，ω ∈ (0,2)），但 GaussianProcess::Build 会拒绝它们；
//    * 样本量 n 的构建代价 O(n³)、单点预测 O(n²)、留一交叉验证 O(n⁴)；
//      没有邻居搜索、没有稀疏近似，n 超过几千时请自行分块；
//    * 只处理 Float64；不支持复数、误差方差场（heteroscedastic nugget）、
//      参数上下界以外的约束拟合。
//
//  失败语义
//  --------------------------------------------------------------------------
//    * 全部 public 接口不抛异常，失败一律返回 false / Valid = false，并在
//      LastError（或返回值本身）里写清原因；
//    * 变差函数 Evaluate 对任意距离都返回有限值（负距离与 NaN 按 0 处理），
//      参数退化（Range ≤ 0、Sill &lt; Nugget）按注释里的约定折衷，不报错；
//    * 克里金矩阵奇异（重复样本坐标、参数不构成条件负定函数）由 LU 判据
//      或前置的重复点检测抓住 → Build 返回 false，Predict 返回 Valid = false，
//      绝不产生 NaN 或「看起来像答案」的数值。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Matrix.h"
#include "MatrixDecomposition.h"
#include "NonlinearLeastSquares.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

namespace ASL::Mathematics
{
    // ========================================================================
    //  KrigingSample —— 二维空间样本
    // ========================================================================
    /// <summary>
    /// 二维空间样本点：平面坐标 (X, Y) 与观测值 Value。
    /// </summary>
    /// <remarks>
    /// 坐标系没有规定单位与原点：只要距离与 VariogramParameters::Range 用同一
    /// 个长度单位即可（米、经纬度差、像素都行）。之所以不复用 GeoSpatial.h 的
    /// <c>GeoPoint</c>：那是经纬度（度）语义的点，自带「纬度 ±90、经度 ±180」
    /// 的取值域与球面距离，而克里金需要的是任意平面坐标外加一个观测值字段，
    /// 把 Value 硬塞进经纬度结构反而会让单位语义混乱。变差函数只看到
    /// Variogram::Distance 算出的平面距离，需要球面距离时请先投影成平面坐标。
    /// </remarks>
    struct KrigingSample final
    {
        /// <summary>平面坐标 X（与 Range 同一长度单位）。</summary>
        Float64 X = 0.0;
        /// <summary>平面坐标 Y（与 Range 同一长度单位）。</summary>
        Float64 Y = 0.0;
        /// <summary>该位置的观测值（无量纲，克里金对它是线性的）。</summary>
        Float64 Value = 0.0;
    };

    // ========================================================================
    //  VariogramModel / VariogramParameters
    // ========================================================================
    /// <summary>
    /// 半方差模型族。编号顺序与常见地统计软件（GSLIB / gstat）大体一致，
    /// 便于日志与配置表里按整数落库。
    /// </summary>
    enum class VariogramModel : UInt8
    {
        /// <summary>纯块金：γ(h &gt; 0) = Nugget，γ(0) = 0；Sill / Range 不参与计算。</summary>
        Nugget = 0,
        /// <summary>球状模型：γ = c0 + c·(1.5u - 0.5u³)，u ≥ 1 后恒等于基台；u = h/Range。</summary>
        Spherical = 1,
        /// <summary>指数模型：γ = c0 + c·(1 - exp(-3u))，按实用变程约定在 h = Range 处达到 95% 基台。</summary>
        Exponential = 2,
        /// <summary>高斯模型：γ = c0 + c·(1 - exp(-3u²))，原点附近二阶光滑，生成的曲面最平滑。</summary>
        Gaussian = 3,
        /// <summary>三次模型：γ = c0 + c·(7u² - 8.75u³ + 3.5u⁵ - 0.75u⁷)，u ≥ 1 后恒等于基台。</summary>
        Cubic = 4,
        /// <summary>幂模型：γ = c0 + c·u^ω，ω ∈ (0, 2) 由 Power 给出，无基台（内在平稳）。</summary>
        Power = 5,
        /// <summary>线性模型：γ = c0 + c·u，无基台；Sill 只表示 h = Range 处的半方差增量。</summary>
        Linear = 6
    };

    /// <summary>
    /// 半方差模型的参数集合。Nugget / Sill / Range / Power 参与形状计算，
    /// AnisotropyRatio 与 Angle 只影响 Variogram::Distance 算出的点间距离。
    /// </summary>
    struct VariogramParameters final
    {
        /// <summary>块金常数 c0（h → 0⁺ 时的半方差跃变，必须 ≥ 0）。</summary>
        Float64 Nugget = 0.0;
        /// <summary>基台（h → ∞ 时的半方差渐近值）；要求 ≥ Nugget，否则偏基台按 0 处理。</summary>
        Float64 Sill = 1.0;
        /// <summary>变程（长度单位，必须 &gt; 0）；模型在 h = Range 附近的形状依赖它。</summary>
        Float64 Range = 1.0;
        /// <summary>幂模型的指数 ω（仅 Power 使用，有效范围 (0, 2)，越界会被夹到边界）。</summary>
        Float64 Power = 1.0;
        /// <summary>
        /// 几何各向异性比 = 主变程 / 副变程（默认 1.0 表示各向同性）。
        /// 大于 1 表示沿 Angle 方向的相关性更强，副轴方向的距离会被乘以该比值。
        /// </summary>
        Float64 AnisotropyRatio = 1.0;
        /// <summary>主变程方向的旋转角（单位：度，逆时针为正，默认 0 表示沿 X 轴）。</summary>
        Float64 Angle = 0.0;
    };

    // ========================================================================
    //  内部工具
    // ========================================================================
    namespace KrigingDetail
    {
        /// <summary>角度转弧度的系数（π / 180）。</summary>
        inline constexpr Float64 DegreesToRadians = 0.017453292519943295;

        /// <summary>重复样本坐标的判定容差（相对于样本包围盒的尺度）。</summary>
        inline constexpr Float64 DuplicateTolerance = 1e-12;

        /// <summary>幂模型指数的有效区间下界。</summary>
        inline constexpr Float64 PowerLowerBound = 1e-3;

        /// <summary>幂模型指数的有效区间上界（ω &lt; 2 才是条件负定的）。</summary>
        inline constexpr Float64 PowerUpperBound = 2.0;

        /// <summary>把幂指数夹进 (0, 2] 的有效区间；非有限值退回 1（线性）。</summary>
        /// <param name="power">用户给的 ω。</param>
        /// <returns>夹取后的 ω。</returns>
        [[nodiscard]] inline Float64 ClampPower(Float64 power) noexcept
        {
            if (!std::isfinite(power)) { return 1.0; }
            if (power < PowerLowerBound) { return PowerLowerBound; }
            if (power > PowerUpperBound) { return PowerUpperBound; }
            return power;
        }

        /// <summary>模型是否依赖 Range（Nugget 模型不用变程）。</summary>
        /// <param name="model">模型类型。</param>
        /// <returns>需要 Range 时返回 true。</returns>
        [[nodiscard]] inline bool UsesRange(VariogramModel model) noexcept
        {
            return model != VariogramModel::Nugget;
        }

        /// <summary>
        /// 半方差闭式求值（h = 0 时返回块金；克里金内部请改用原点取 0 的版本）。
        /// </summary>
        /// <param name="model">模型类型。</param>
        /// <param name="params">模型参数。</param>
        /// <param name="distance">距离 h，非正或 NaN 一律按 0 处理。</param>
        /// <returns>半方差 γ(h)。</returns>
        /// <remarks>
        /// 退化约定：Range ≤ 0 时除原点外一律返回 Sill（相当于变程为 0 的阶跃模
        /// 型），这样不会出现除零；Sill &lt; Nugget 时偏基台按 0 处理，模型退化成
        /// 纯块金，而不是返回一个负的增量。
        /// </remarks>
        [[nodiscard]] inline Float64 ModelSemivariance(VariogramModel model,
                                                       const VariogramParameters& params,
                                                       Float64 distance) noexcept
        {
            const Float64 nugget = params.Nugget;
            const Float64 partialSill = params.Sill > params.Nugget ? params.Sill - params.Nugget : 0.0;
            if (!(distance > 0.0)) { return nugget; }
            const Float64 range = params.Range;
            if (!(range > 0.0)) { return nugget + partialSill; }
            const Float64 u = distance / range;
            switch (model)
            {
            case VariogramModel::Nugget:
                return nugget;
            case VariogramModel::Spherical:
                if (u >= 1.0) { return nugget + partialSill; }
                return nugget + partialSill * (1.5 * u - 0.5 * u * u * u);
            case VariogramModel::Exponential:
                return nugget + partialSill * (1.0 - std::exp(-3.0 * u));
            case VariogramModel::Gaussian:
                return nugget + partialSill * (1.0 - std::exp(-3.0 * u * u));
            case VariogramModel::Cubic:
                if (u >= 1.0) { return nugget + partialSill; }
                return nugget + partialSill * (7.0 * u * u - 8.75 * u * u * u
                                               + 3.5 * u * u * u * u * u
                                               - 0.75 * u * u * u * u * u * u * u);
            case VariogramModel::Power:
                return nugget + partialSill * std::pow(u, ClampPower(params.Power));
            case VariogramModel::Linear:
                return nugget + partialSill * u;
            }
            return nugget + partialSill;
        }

        /// <summary>参数是否可用于克里金：全部有限、块金非负、变程为正。</summary>
        /// <param name="model">模型类型。</param>
        /// <param name="params">模型参数。</param>
        /// <returns>可用于构建协方差矩阵时返回 true。</returns>
        [[nodiscard]] inline bool IsUsableParameters(VariogramModel model,
                                                    const VariogramParameters& params) noexcept
        {
            if (!std::isfinite(params.Nugget) || !std::isfinite(params.Sill) ||
                !std::isfinite(params.Range) || !std::isfinite(params.Power) ||
                !std::isfinite(params.AnisotropyRatio) || !std::isfinite(params.Angle))
            {
                return false;
            }
            if (!(params.Nugget >= 0.0) || !(params.Sill >= 0.0)) { return false; }
            if (UsesRange(model) && !(params.Range > 0.0)) { return false; }
            if (!(params.AnisotropyRatio > 0.0)) { return false; }
            if (model == VariogramModel::Power && !(params.Power > 0.0)) { return false; }
            return true;
        }

        /// <summary>用 snprintf 拼一条带两个下标的诊断消息（避免手写整数格式化）。</summary>
        /// <param name="prefix">前缀文字。</param>
        /// <param name="first">第一个下标。</param>
        /// <param name="second">第二个下标。</param>
        /// <returns>诊断消息。</returns>
        [[nodiscard]] inline String IndexMessage(const char* prefix, SizeType first, SizeType second)
        {
            char buffer[192] = {};
            std::snprintf(buffer, sizeof(buffer), "%s (indices %zu and %zu)", prefix, first, second);
            return String(buffer);
        }

        /// <summary>LU 分解的 log|det|：主元乘积取绝对值的对数（对称正定时等于 log det）。</summary>
        /// <param name="decomposition">已经成功的 LU 分解。</param>
        /// <returns>log|det(A)|。</returns>
        [[nodiscard]] inline Float64 LogAbsDeterminant(const LuResult<Float64>& decomposition) noexcept
        {
            Float64 sum = 0.0;
            const SizeType n = decomposition.Upper.RowCount();
            for (SizeType i = 0; i < n; ++i)
            {
                const Float64 pivot = std::fabs(decomposition.Upper(i, i));
                sum += std::log(pivot > 0.0 ? pivot : std::numeric_limits<Float64>::min());
            }
            return sum;
        }

        /// <summary>把半方差换成平稳协方差形状：C(h) = Sill - γ(h)（h = 0 时等于 Sill）。</summary>
        /// <param name="model">模型类型。</param>
        /// <param name="params">模型参数。</param>
        /// <param name="distance">距离 h。</param>
        /// <returns>协方差 C(h)，满足 C(0) = Sill。</returns>
        [[nodiscard]] inline Float64 ModelCovariance(VariogramModel model,
                                                     const VariogramParameters& params,
                                                     Float64 distance) noexcept
        {
            if (!(distance > 0.0)) { return params.Sill; }
            return params.Sill - ModelSemivariance(model, params, distance);
        }
    }  // namespace KrigingDetail

    // ========================================================================
    //  Variogram —— 半方差求值与诊断
    // ========================================================================
    /// <summary>
    /// 半方差函数 γ(h)：闭式求值、各向异性距离、参数合法性检查。
    /// 纯静态门面，没有状态。
    /// </summary>
    class Variogram final
    {
    public:
        /// <summary>构造 <c>Variogram</c>：按参数初始化实例。</summary>
        Variogram() = delete;

        /// <summary>
        /// 闭式半方差 γ(h)。distance = 0 时返回 Nugget，distance &gt; 0 时按模型
        /// 给出 Nugget 与 Sill 之间的插值，超出变程后对有界模型返回 Sill。
        /// </summary>
        /// <param name="model">模型类型。</param>
        /// <param name="params">模型参数（Nugget、Sill、Range、Power）。</param>
        /// <param name="distance">点间距离，必须 ≥ 0；负值与 NaN 一律按 0 处理。</param>
        /// <returns>半方差 γ(h)；对任何输入都返回有限值。</returns>
        /// <remarks>
        /// 注意与 <c>Semivariance</c> 的区别：本函数按任务约定在 h = 0 处返回
        /// Nugget，而克里金矩阵与高斯过程使用 <c>Semivariance</c>（h = 0 返回 0），
        /// 只有后者能保证精确插值。Nugget = 0 时两者完全相同。
        /// </remarks>
        [[nodiscard]] static Float64 Evaluate(VariogramModel model, const VariogramParameters& params,
                                              Float64 distance) noexcept
        {
            return KrigingDetail::ModelSemivariance(model, params, distance);
        }

        /// <summary>
        /// 克里金 / 高斯过程实际使用的半方差：与 <c>Evaluate</c> 逐点相同，只有
        /// h = 0 处返回 0（半方差的数学定义 γ(0) = 0）。
        /// </summary>
        /// <param name="model">模型类型。</param>
        /// <param name="params">模型参数。</param>
        /// <param name="distance">点间距离，负值与 NaN 一律按 0 处理。</param>
        /// <returns>半方差 γ(h)，且 γ(0) = 0。</returns>
        [[nodiscard]] static Float64 Semivariance(VariogramModel model, const VariogramParameters& params,
                                                  Float64 distance) noexcept
        {
            if (!(distance > 0.0)) { return 0.0; }
            return KrigingDetail::ModelSemivariance(model, params, distance);
        }

        /// <summary>模型的英文名字（用于日志与报错）。</summary>
        /// <param name="model">模型类型。</param>
        /// <returns>七个模型之一的名字：Nugget / Spherical / Exponential / Gaussian / Cubic / Power / Linear。</returns>
        [[nodiscard]] static String ModelName(VariogramModel model)
        {
            switch (model)
            {
            case VariogramModel::Nugget: return String("Nugget");
            case VariogramModel::Spherical: return String("Spherical");
            case VariogramModel::Exponential: return String("Exponential");
            case VariogramModel::Gaussian: return String("Gaussian");
            case VariogramModel::Cubic: return String("Cubic");
            case VariogramModel::Power: return String("Power");
            case VariogramModel::Linear: return String("Linear");
            }
            return String("Unknown");
        }

        /// <summary>
        /// 几何各向异性距离：把位移矢量旋到主变程坐标系，副轴分量乘 AnisotropyRatio，
        /// 再取欧氏长度。各向同性（Ratio = 1、Angle = 0）时退化为普通欧氏距离。
        /// </summary>
        /// <param name="x1">起点 X。</param>
        /// <param name="y1">起点 Y。</param>
        /// <param name="x2">终点 X。</param>
        /// <param name="y2">终点 Y。</param>
        /// <param name="params">参数（只用到 AnisotropyRatio 与 Angle；非法值按各向同性处理）。</param>
        /// <returns>各向异性变换后的距离。</returns>
        /// <remarks>
        /// 变换为 h = sqrt(d轴² + (ratio·d副)²)，d轴 / d副 是位移在 Angle 方向与其
        /// 垂直方向上的投影。ratio = 主变程/副变程，因此副轴方向的半方差增长更快，
        /// 等价于沿副轴的相关性更短。
        /// </remarks>
        [[nodiscard]] static Float64 Distance(Float64 x1, Float64 y1, Float64 x2, Float64 y2,
                                              const VariogramParameters& params) noexcept
        {
            const Float64 dx = x2 - x1;
            const Float64 dy = y2 - y1;
            Float64 major = dx;
            Float64 minor = dy;
            const Float64 angle = std::isfinite(params.Angle) ? params.Angle : 0.0;
            if (angle != 0.0)
            {
                const Float64 radians = angle * KrigingDetail::DegreesToRadians;
                const Float64 cosine = std::cos(radians);
                const Float64 sine = std::sin(radians);
                major = dx * cosine + dy * sine;
                minor = -dx * sine + dy * cosine;
            }
            const bool anisotropic = std::isfinite(params.AnisotropyRatio) &&
                                     params.AnisotropyRatio > 0.0 && params.AnisotropyRatio != 1.0;
            if (!anisotropic) { return std::sqrt(major * major + minor * minor); }
            const Float64 scaled = minor * params.AnisotropyRatio;
            return std::sqrt(major * major + scaled * scaled);
        }

        /// <summary>参数是否足以构建克里金系统：全部有限、块金非负、变程为正。</summary>
        /// <param name="model">模型类型。</param>
        /// <param name="params">待检查的参数。</param>
        /// <returns>合法返回 true；Nugget 模型不要求 Range 为正。</returns>
        [[nodiscard]] static bool IsValid(VariogramModel model, const VariogramParameters& params) noexcept
        {
            return KrigingDetail::IsUsableParameters(model, params);
        }

        /// <summary>
        /// 平稳协方差 C(h) = Sill - γ(h)，满足 C(0) = Sill。
        /// 高斯过程用它把变差函数翻译成核函数；对无基台的 Linear / Power 模型
        /// 这个量不是半正定核，调用方应自行避免。
        /// </summary>
        /// <param name="model">模型类型。</param>
        /// <param name="params">模型参数。</param>
        /// <param name="distance">距离 h。</param>
        /// <returns>协方差 C(h)。</returns>
        [[nodiscard]] static Float64 Covariance(VariogramModel model, const VariogramParameters& params,
                                                Float64 distance) noexcept
        {
            return KrigingDetail::ModelCovariance(model, params, distance);
        }
    };

    // ========================================================================
    //  VariogramFitter —— 实验变差函数与参数拟合
    // ========================================================================
    /// <summary>
    /// 实验（经验）变差函数估计与参数拟合：Matheron 估计量分箱 + 加权最小二乘
    /// 拟合（走 LevenbergMarquardt，雅可比用中心差分数值导数）。
    /// </summary>
    class VariogramFitter final
    {
    public:
        /// <summary>构造 <c>VariogramFitter</c>：按参数初始化实例。</summary>
        VariogramFitter() = delete;

        /// <summary>
        /// 二维空间样本。这里只是给 <c>KrigingSample</c> 起的别名，两个类共用同一
        /// 个结构体，因此 OrdinaryKriging::SetSamples 可以直接接收本类的样本表。
        /// </summary>
        using Sample = KrigingSample;

        /// <summary>
        /// 一个距离分箱的 Matheron 半方差估计。
        /// </summary>
        struct EmpiricalBin final
        {
            /// <summary>箱中心距离（与输入样本的坐标同一长度单位）。</summary>
            Float64 Distance = 0.0;
            /// <summary>Matheron 估计量：本箱内所有点对的 (zᵢ - zⱼ)²/2 的平均值。</summary>
            Float64 Semivariance = 0.0;
            /// <summary>落入本箱的点对个数；为 0 的箱不会被返回，也是加权最小二乘的权重。</summary>
            SizeType PairCount = 0;
        };

        /// <summary>
        /// 实验变差函数（Matheron 估计量）。把所有 i &lt; j 的点对按距离分箱，
        /// 每箱返回 (zᵢ - zⱼ)²/2 的均值与点对数。
        /// </summary>
        /// <param name="samples">样本表；少于 2 个点时返回空列表。</param>
        /// <param name="binCount">箱数，非正值按 12 处理。</param>
        /// <param name="maxDistance">
        /// 最大分箱距离；非正或非有限时自动取「最远点对距离的一半」（地统计惯例：
        /// 超过半最大距离的点对方向信息不足）。距离 &gt; maxDistance 的点对被丢弃。
        /// </param>
        /// <returns>按距离升序排列的非空箱；空箱不返回。距离为 0 的重复点对被跳过。</returns>
        [[nodiscard]] static Collections::List<EmpiricalBin> EmpiricalVariogram(
            const Collections::List<Sample>& samples, Int32 binCount, Float64 maxDistance)
        {
            Collections::List<EmpiricalBin> bins;
            const SizeType count = samples.Count();
            if (count < 2) { return bins; }
            const SizeType resolvableBins = binCount > 0 ? static_cast<SizeType>(binCount) : 12;

            Float64 span = 0.0;
            Float64 maximumPairDistance = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (!std::isfinite(samples[i].X) || !std::isfinite(samples[i].Y) ||
                    !std::isfinite(samples[i].Value))
                {
                    continue;
                }
                for (SizeType j = i + 1; j < count; ++j)
                {
                    const Float64 dx = samples[j].X - samples[i].X;
                    const Float64 dy = samples[j].Y - samples[i].Y;
                    const Float64 distance = std::sqrt(dx * dx + dy * dy);
                    if (!std::isfinite(distance)) { continue; }
                    if (distance > maximumPairDistance) { maximumPairDistance = distance; }
                }
                const Float64 x = samples[i].X;
                const Float64 y = samples[i].Y;
                if (std::fabs(x) > span) { span = std::fabs(x); }
                if (std::fabs(y) > span) { span = std::fabs(y); }
            }
            Float64 support = maxDistance;
            if (!(support > 0.0) || !std::isfinite(support)) { support = 0.5 * maximumPairDistance; }
            if (!(support > 0.0)) { return bins; }

            const Float64 binWidth = support / static_cast<Float64>(resolvableBins);
            std::vector<Float64> sums(resolvableBins, 0.0);
            std::vector<SizeType> counters(resolvableBins, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                if (!std::isfinite(samples[i].X) || !std::isfinite(samples[i].Y) ||
                    !std::isfinite(samples[i].Value))
                {
                    continue;
                }
                for (SizeType j = i + 1; j < count; ++j)
                {
                    if (!std::isfinite(samples[j].X) || !std::isfinite(samples[j].Y) ||
                        !std::isfinite(samples[j].Value))
                    {
                        continue;
                    }
                    const Float64 dx = samples[j].X - samples[i].X;
                    const Float64 dy = samples[j].Y - samples[i].Y;
                    const Float64 distance = std::sqrt(dx * dx + dy * dy);
                    if (!(distance > 0.0) || !(distance <= support)) { continue; }
                    SizeType bin = static_cast<SizeType>(distance / binWidth);
                    if (bin >= resolvableBins) { bin = resolvableBins - 1; }
                    const Float64 difference = samples[j].Value - samples[i].Value;
                    sums[bin] += 0.5 * difference * difference;
                    ++counters[bin];
                }
            }
            for (SizeType bin = 0; bin < resolvableBins; ++bin)
            {
                if (counters[bin] == 0) { continue; }
                EmpiricalBin entry;
                entry.Distance = (static_cast<Float64>(bin) + 0.5) * binWidth;
                entry.Semivariance = sums[bin] / static_cast<Float64>(counters[bin]);
                entry.PairCount = counters[bin];
                bins.Add(entry);
            }
            return bins;
        }

        /// <summary>
        /// 用加权最小二乘拟合半方差模型参数。权重取每个箱的点对数（PairCount），
        /// 残差为 sqrt(w)·(γ模型(d) - γ实验(d))，由 LevenbergMarquardt 求解。
        /// </summary>
        /// <param name="bins">实验变差函数（EmpiricalVariogram 的输出，可含空箱）。</param>
        /// <param name="model">要拟合的模型类型。</param>
        /// <param name="params">
        /// 入参提供初值与各向异性字段（AnisotropyRatio / Angle 原样保留）；
        /// 拟合成功时 Nugget / Sill / Range / Power 被结果覆盖，失败时保持不变。
        /// </param>
        /// <returns>LM 收敛且参数有限返回 true；非收敛、有效箱不足时返回 false。</returns>
        /// <remarks>
        /// 参数化：拟合的是 (ln 基台, 块金占基台的比例, ln 变程[, ω/2])，四项都经
        /// 逻辑函数压进由数据决定的搜索盒 —— 基台落在 [1e-6, 10]×max γ，块金比例落在
        /// (0, 1)，变程落在 [1e-3, 1e4]×最大箱距，因此搜索过程不会跑到
        /// 「变程 = 1e12」这种数值上等价于纯块金的病态解，也不会出现 Sill &lt; Nugget。
        /// 纯白噪声数据（实验曲线平直、没有空间结构）会正确地收敛到「块金 = 基台」
        /// 的纯块金模型，而不是发散。
        /// Nugget 模型没有形状参数，直接取加权平均并把 Sill 设成同一个值。
        /// 经验箱少于参数个数时返回 false —— 欠定问题不给「看起来像答案」的解。
        /// </remarks>
        [[nodiscard]] static bool Fit(const Collections::List<EmpiricalBin>& bins, VariogramModel model,
                                      VariogramParameters& params)
        {
            FitData data;
            if (!Prepare(bins, data)) { return false; }
            if (model == VariogramModel::Nugget)
            {
                const Float64 mean = data.WeightedMean();
                if (!std::isfinite(mean)) { return false; }
                params.Nugget = mean;
                params.Sill = mean;
                return true;
            }
            const SizeType parameterCount = model == VariogramModel::Power ? 4 : 3;
            if (data.Distance.size() < parameterCount) { return false; }

            // 数据决定的搜索盒：基台、块金比例、变程都只在盒内变动。
            const FitBox box = FitBox::FromData(data);
            const Float64 maximum = box.SillMaximum;

            VariogramParameters best = params;
            Float64 bestCost = std::numeric_limits<Float64>::max();
            bool converged = false;
            // 三个起点：数据外推的块金、偏块金的大变程、块金占主导的保守初值。
            const Float64 nuggetGuess = data.NuggetGuess();
            const Float64 rangeGuess = data.RangeGuess();
            Collections::List<Float64> starts;
            starts.Add(box.EncodeFraction(nuggetGuess / maximum));
            starts.Add(box.EncodeFraction(1e-3));
            starts.Add(box.EncodeFraction(0.9));
            for (SizeType index = 0; index < starts.Count(); ++index)
            {
                Collections::List<Float64> initial;
                initial.Add(0.0);                                     // ln 基台：盒中心
                initial.Add(starts[index]);                           // 块金占基台的比例
                const Float64 rangeSeed = index == 1
                                              ? std::min(rangeGuess * 4.0, box.RangeMaximum)
                                              : rangeGuess;
                initial.Add(box.EncodeRange(rangeSeed));
                if (model == VariogramModel::Power)
                {
                    const Float64 omega = KrigingDetail::ClampPower(
                        std::isfinite(params.Power) && params.Power > 0.0 ? params.Power : 1.0);
                    const Float64 ratio = std::min(std::max(omega / KrigingDetail::PowerUpperBound, 1e-4),
                                                   1.0 - 1e-4);
                    initial.Add(std::log(ratio / (1.0 - ratio)));
                }
                VariogramParameters candidate = params;
                const Collections::List<Float64> seed = initial;
                const auto residual = [&data, model, box](const Collections::List<Float64>& theta,
                                                          Collections::List<Float64>& values)
                {
                    const VariogramParameters translation = box.Decode(theta, model);
                    values.Clear();
                    values.Reserve(data.Distance.size());
                    for (SizeType k = 0; k < data.Distance.size(); ++k)
                    {
                        const Float64 predicted = KrigingDetail::ModelSemivariance(model, translation,
                                                                                   data.Distance[k]);
                        values.Add(data.Weight[k] * (predicted - data.Semivariance[k]));
                    }
                };
                Collections::List<Float64> theta = seed;
                const NonlinearFitResult result = LevenbergMarquardt::Solve(theta, residual, nullptr, 400,
                                                                            1e-10, 1e-13);
                if (!result.Converged || !std::isfinite(result.FinalCost)) { continue; }
                if (converged && !(result.FinalCost < bestCost)) { continue; }
                const VariogramParameters translated = box.Decode(theta, model);
                if (!KrigingDetail::IsUsableParameters(model, translated)) { continue; }
                converged = true;
                bestCost = result.FinalCost;
                candidate.Nugget = translated.Nugget;
                candidate.Sill = translated.Sill;
                candidate.Range = translated.Range;
                candidate.Power = translated.Power;
                best = candidate;
            }
            if (!converged) { return false; }
            params = best;
            return true;
        }

        /// <summary>实验变差函数的加权总平方误差 Σ w·(γ模型 - γ实验)²（诊断用）。</summary>
        /// <param name="bins">实验变差函数。</param>
        /// <param name="model">模型类型。</param>
        /// <param name="params">模型参数。</param>
        /// <returns>加权平方误差；没有有效箱时返回 0。</returns>
        [[nodiscard]] static Float64 WeightedResidualSum(const Collections::List<EmpiricalBin>& bins,
                                                         VariogramModel model,
                                                         const VariogramParameters& params) noexcept
        {
            Float64 sum = 0.0;
            for (SizeType i = 0; i < bins.Count(); ++i)
            {
                if (bins[i].PairCount == 0) { continue; }
                if (!(bins[i].Distance > 0.0) || !std::isfinite(bins[i].Semivariance)) { continue; }
                const Float64 predicted = KrigingDetail::ModelSemivariance(model, params, bins[i].Distance);
                const Float64 difference = predicted - bins[i].Semivariance;
                sum += static_cast<Float64>(bins[i].PairCount) * difference * difference;
            }
            return sum;
        }

    private:
        /// <summary>拟合用的紧凑数组（避免反复复制 List 的元数据）。</summary>
        struct FitData final
        {
            /// <summary>有效箱的中心距离。</summary>
            std::vector<Float64> Distance;
            /// <summary>有效箱的实验半方差。</summary>
            std::vector<Float64> Semivariance;
            /// <summary>残差权重 = sqrt(PairCount)。</summary>
            std::vector<Float64> Weight;

            /// <summary>加权平均半方差（Nugget 模型的闭式解）。</summary>
            /// <returns>Σ w²γ / Σ w²（w 已经是 sqrt(PairCount)，所以 w² = PairCount）。</returns>
            [[nodiscard]] Float64 WeightedMean() const noexcept
            {
                Float64 numerator = 0.0;
                Float64 denominator = 0.0;
                for (SizeType i = 0; i < Distance.size(); ++i)
                {
                    const Float64 weight = Weight[i] * Weight[i];
                    numerator += weight * Semivariance[i];
                    denominator += weight;
                }
                return denominator > 0.0 ? numerator / denominator : 0.0;
            }

            /// <summary>实验半方差的最大值（基台初值）。</summary>
            /// <returns>max γ。</returns>
            [[nodiscard]] Float64 Maximum() const noexcept
            {
                Float64 maximum = 0.0;
                for (SizeType i = 0; i < Semivariance.size(); ++i)
                {
                    if (Semivariance[i] > maximum) { maximum = Semivariance[i]; }
                }
                return maximum > 0.0 ? maximum : 1.0;
            }

            /// <summary>由实验曲线推变程初值：半方差首次达到 95% 基台的距离。</summary>
            /// <returns>变程初值（找不到时取最大箱距的 3/4）。</returns>
            [[nodiscard]] Float64 RangeGuess() const noexcept
            {
                const Float64 target = 0.95 * Maximum();
                for (SizeType i = 0; i < Distance.size(); ++i)
                {
                    if (Semivariance[i] >= target) { return std::max(Distance[i], 1e-9); }
                }
                const Float64 furthest = Distance.empty() ? 1.0 : Distance.back();
                return std::max(0.75 * furthest, 1e-9);
            }

            /// <summary>由最短两个箱线性外推到 h = 0 得到块金初值。</summary>
            /// <returns>夹在 [0, 0.9·基台] 里的块金初值。</returns>
            [[nodiscard]] Float64 NuggetGuess() const noexcept
            {
                const Float64 ceiling = 0.9 * Maximum();
                if (Distance.size() < 2) { return 0.0; }
                const Float64 span = Distance[1] - Distance[0];
                if (!(span > 0.0)) { return 0.0; }
                const Float64 slope = (Semivariance[1] - Semivariance[0]) / span;
                Float64 intercept = Semivariance[0] - slope * Distance[0];
                if (!std::isfinite(intercept) || intercept < 0.0) { intercept = 0.0; }
                if (intercept > ceiling) { intercept = ceiling; }
                return intercept;
            }
        };

        /// <summary>过滤有效箱并填充紧凑数组。</summary>
        /// <param name="bins">输入箱。</param>
        /// <param name="data">输出数组。</param>
        /// <returns>至少有一个可用箱时返回 true。</returns>
        [[nodiscard]] static bool Prepare(const Collections::List<EmpiricalBin>& bins, FitData& data)
        {
            for (SizeType i = 0; i < bins.Count(); ++i)
            {
                if (bins[i].PairCount == 0) { continue; }
                if (!(bins[i].Distance > 0.0) || !std::isfinite(bins[i].Distance)) { continue; }
                if (!std::isfinite(bins[i].Semivariance)) { continue; }
                data.Distance.push_back(bins[i].Distance);
                data.Semivariance.push_back(bins[i].Semivariance);
                data.Weight.push_back(std::sqrt(static_cast<Float64>(bins[i].PairCount)));
            }
            return !data.Distance.empty();
        }

        /// <summary>
        /// 拟合搜索盒：把三个形状参数分别压进由数据决定的区间，
        /// 使得 LM 的搜索空间里只有物理上合理的模型。
        /// </summary>
        struct FitBox final
        {
            /// <summary>基台下界（= 1e-6 × max γ）。</summary>
            Float64 SillMinimum = 1e-6;
            /// <summary>基台上界（= 10 × max γ）。</summary>
            Float64 SillMaximum = 1.0;
            /// <summary>变程下界（= 1e-3 × 最大箱距）。</summary>
            Float64 RangeMinimum = 1e-3;
            /// <summary>变程上界（= 1e4 × 最大箱距）。</summary>
            Float64 RangeMaximum = 1e4;

            /// <summary>由实验曲线构造搜索盒。</summary>
            /// <param name="data">有效箱数组。</param>
            /// <returns>搜索盒。</returns>
            [[nodiscard]] static FitBox FromData(const FitData& data) noexcept
            {
                FitBox box;
                const Float64 maximum = data.Maximum();
                box.SillMinimum = std::max(1e-12, 1e-6 * maximum);
                box.SillMaximum = std::max(box.SillMinimum * 10.0, 10.0 * maximum);
                const Float64 furthest = data.Distance.empty() ? 1.0 : data.Distance.back();
                box.RangeMinimum = std::max(furthest * 1e-3, std::numeric_limits<Float64>::min() * 1e3);
                box.RangeMaximum = std::max(box.RangeMinimum * 10.0, furthest * 1e4);
                return box;
            }

            /// <summary>把 (0, 1) 内的比例编码成无约束实数（logit）。</summary>
            /// <param name="fraction">比例，越界会被夹进 [1e-4, 1-1e-4]。</param>
            /// <returns>无约束实数。</returns>
            [[nodiscard]] static Float64 EncodeFraction(Float64 fraction) noexcept
            {
                const Float64 clamped = std::min(std::max(fraction, 1e-4), 1.0 - 1e-4);
                return std::log(clamped / (1.0 - clamped));
            }

            /// <summary>把变程对数缩放成无约束实数（盒中心是 0）。</summary>
            /// <param name="range">变程，越界会被夹进盒内。</param>
            /// <returns>无约束实数，范围约 [-1, 1]。</returns>
            [[nodiscard]] Float64 EncodeRange(Float64 range) const noexcept
            {
                const Float64 clamped = std::min(std::max(range, RangeMinimum), RangeMaximum);
                const Float64 middle = std::sqrt(RangeMinimum * RangeMaximum);
                return std::log(clamped / middle) / std::log(RangeMaximum / middle);
            }

            /// <summary>把无约束变量翻译回模型参数。</summary>
            /// <param name="theta">(ln 基台, logit(块金比例), 变程编码[, logit(ω/2)])。</param>
            /// <param name="model">模型类型。</param>
            /// <returns>可直接求值的参数；各向异性字段为默认值。</returns>
            [[nodiscard]] VariogramParameters Decode(const Collections::List<Float64>& theta,
                                                    VariogramModel model) const noexcept
            {
                VariogramParameters decoded;
                const auto squashed = [](Float64 value) noexcept
                {
                    if (!std::isfinite(value)) { return 0.0; }
                    if (value < -50.0) { return -50.0; }
                    if (value > 50.0) { return 50.0; }
                    return value;
                };
                const auto logistic = [](Float64 value) noexcept
                {
                    return 1.0 / (1.0 + std::exp(-value));
                };
                // 基台：log 空间线性插值。
                const Float64 sillMiddle = std::sqrt(SillMinimum * SillMaximum);
                const Float64 sillSpan = std::log(SillMaximum / SillMinimum);
                const Float64 sillRaw = theta.Count() > 0 ? squashed(theta[0]) : 0.0;
                const Float64 sill = sillMiddle * std::exp(std::min(std::max(sillRaw, -0.5), 0.5) * sillSpan);
                decoded.Sill = std::isfinite(sill) ? sill : sillMiddle;
                // 块金比例：logit 逆变换，天然落在 (0, 1)。
                const Float64 fractionRaw = theta.Count() > 1 ? squashed(theta[1]) : EncodeFraction(0.1);
                Float64 fraction = logistic(fractionRaw);
                if (!std::isfinite(fraction)) { fraction = 0.1; }
                fraction = std::min(std::max(fraction, 1e-12), 1.0 - 1e-12);
                decoded.Nugget = decoded.Sill * fraction;
                // 变程：盒内对数线性。
                const Float64 rangeMiddle = std::sqrt(RangeMinimum * RangeMaximum);
                const Float64 rangeSpan = std::log(RangeMaximum / rangeMiddle);
                const Float64 rangeRaw = theta.Count() > 2 ? squashed(theta[2]) : 0.0;
                const Float64 range = rangeMiddle *
                                      std::exp(std::min(std::max(rangeRaw, -1.0), 1.0) * rangeSpan);
                decoded.Range = std::isfinite(range) ? range : rangeMiddle;
                if (model == VariogramModel::Power)
                {
                    const Float64 omegaRaw = theta.Count() > 3 ? squashed(theta[3]) : 0.0;
                    decoded.Power = KrigingDetail::ClampPower(
                        KrigingDetail::PowerUpperBound * logistic(omegaRaw));
                }
                return decoded;
            }
        };
    };

    // ========================================================================
    //  OrdinaryKriging —— 普通克里金
    // ========================================================================
    /// <summary>
    /// 普通克里金（Ordinary Kriging）：未知常数均值下的最优线性无偏预测。
    ///
    /// 线性系统为鞍点形式 [Γ 1; 1ᵀ 0]·[λ; μ] = [γ(x₀, xᵢ); 1]，其中
    /// Γᵢⱼ = γ(|xᵢ - xⱼ|)（对角线取 0）、右上角的 1 是均值约束。由于右下角是零块，
    /// 矩阵对称但不定，Cholesky 必然失败，因此这里用 MatrixDecomposition&lt;Float64&gt;
    /// 的部分主元 LU（TryLu / SolveLu）求解，并把分解结果缓存下来给每个预测点复用。
    /// </summary>
    class OrdinaryKriging final
    {
    public:
        /// <summary>样本类型别名（与 VariogramFitter::Sample 是同一个结构体）。</summary>
        using Sample = KrigingSample;

        /// <summary>构建所需的样本数上限没有限制，但 ≥ 1 个样本是硬性要求。</summary>
        static constexpr SizeType MinimumSamples = 1;

        /// <summary>一次空间预测的结果。</summary>
        struct Prediction final
        {
            /// <summary>克里金估计值 Σλᵢ·zᵢ。</summary>
            Float64 Value = 0.0;
            /// <summary>克里金方差 σ² = μ + Σλᵢ·γ(x₀, xᵢ)；样本点处为 0，远离样本时趋于基台。</summary>
            Float64 Variance = 0.0;
            /// <summary>结果是否可用；系统未构建、参数退化或解出现非有限值时返回 false。</summary>
            bool Valid = false;
        };

        /// <summary>构造 <c>OrdinaryKriging</c>：按参数初始化实例。</summary>
        OrdinaryKriging() = default;

        /// <summary>设置样本表并作废已构建的系统。</summary>
        /// <param name="samples">样本表；坐标与观测值必须有限，否则 Build 会失败。</param>
        void SetSamples(const Collections::List<Sample>& samples)
        {
            samplesValue = samples;
            built = false;
            lastError = String();
        }

        /// <summary>设置变差函数模型与参数，并作废已构建的系统。</summary>
        /// <param name="model">模型类型。</param>
        /// <param name="params">模型参数（含各向异性比与旋转角）。</param>
        void SetVariogram(VariogramModel model, const VariogramParameters& params)
        {
            variogramModel = model;
            variogramParameters = params;
            variogramConfigured = true;
            built = false;
            lastError = String();
        }

        /// <summary>
        /// 组装并分解克里金矩阵 [Γ 1; 1ᵀ 0]。重复样本坐标、参数非条件负定或 LU 判据
        /// 认为奇异时返回 false，并把原因写进 LastError。
        /// </summary>
        /// <returns>分解成功（可以开始预测）返回 true。</returns>
        [[nodiscard]] bool Build()
        {
            built = false;
            lastError = String();
            const SizeType count = samplesValue.Count();
            if (count < MinimumSamples)
            {
                lastError = String("no samples: at least one sample is required");
                return false;
            }
            if (!variogramConfigured)
            {
                lastError = String("variogram not configured: call SetVariogram first");
                return false;
            }
            if (!KrigingDetail::IsUsableParameters(variogramModel, variogramParameters))
            {
                lastError = String("invalid variogram parameters (need finite, Nugget >= 0, Range > 0)");
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (!std::isfinite(samplesValue[i].X) || !std::isfinite(samplesValue[i].Y) ||
                    !std::isfinite(samplesValue[i].Value))
                {
                    lastError = KrigingDetail::IndexMessage("sample is not finite", i, i);
                    return false;
                }
            }
            if (!CheckDuplicates())
            {
                return false;
            }

            const SizeType order = count + 1;
            Matrix<Float64> system(order, order, 0.0);
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = i + 1; j < count; ++j)
                {
                    const Float64 distance = Variogram::Distance(
                        samplesValue[i].X, samplesValue[i].Y, samplesValue[j].X, samplesValue[j].Y,
                        variogramParameters);
                    const Float64 semivariance = Variogram::Semivariance(variogramModel, variogramParameters,
                                                                         distance);
                    if (!std::isfinite(semivariance))
                    {
                        lastError = String("variogram produced a non-finite value");
                        return false;
                    }
                    system(i, j) = semivariance;
                    system(j, i) = semivariance;
                }
                // 对角线保持 0（γ(0) = 0），这是精确插值性质的来源。
                system(i, count) = 1.0;
                system(count, i) = 1.0;
            }
            system(count, count) = 0.0;

            LuResult<Float64> decomposition;
            if (!MatrixDecomposition<Float64>::TryLu(system, decomposition))
            {
                lastError = String("singular kriging matrix (duplicate or numerically collinear samples)");
                return false;
            }
            krigingSystem = std::move(system);
            lu = std::move(decomposition);
            built = true;
            return true;
        }

        /// <summary>当前样本个数。</summary>
        /// <returns>SetSamples 传入的样本数。</returns>
        [[nodiscard]] SizeType SampleCount() const noexcept { return samplesValue.Count(); }

        /// <summary>系统是否已经成功构建。</summary>
        /// <returns>Build 成功且此后没有改过样本或变差函数时返回 true。</returns>
        [[nodiscard]] bool IsBuilt() const noexcept { return built; }

        /// <summary>最近一次 Build / Predict 的失败原因（英文，便于日志检索）。</summary>
        /// <returns>错误消息的只读引用；成功时为空串。</returns>
        [[nodiscard]] const String& LastError() const noexcept { return lastError; }

        /// <summary>
        /// 在 (x, y) 处做普通克里金预测，给出估计值与克里金方差。
        /// </summary>
        /// <param name="x">目标点 X 坐标。</param>
        /// <param name="y">目标点 Y 坐标。</param>
        /// <returns>
        /// Value = Σλᵢzᵢ、Variance = μ + Σλᵢγ(x₀,xᵢ)；未构建、坐标非有限或解非有限时
        /// Valid = false（Value/Variance 保持 0）。
        /// </returns>
        /// <remarks>
        /// 目标点与某个样本重合时 λ 退化为该样本的单位向量、μ = 0，因此 Value 精确
        /// 等于该样本的观测值、Variance 精确为 0（精确插值）。数值上略负的方差会被
        /// 夹到 0；显著为负说明参数不是条件负定函数（例如 Nugget 远大于 Sill），
        /// 此时返回 Valid = false 而不是给一个负方差。
        /// </remarks>
        [[nodiscard]] Prediction Predict(Float64 x, Float64 y) const
        {
            Prediction prediction;
            if (!built || !lu.Success || !std::isfinite(x) || !std::isfinite(y))
            {
                return prediction;
            }
            const SizeType count = samplesValue.Count();
            // empirical[i] 保存 γ(x₀, xᵢ)：解算前先留一份，因为 Solve 会把右端覆盖成 λ。
            Collections::List<Float64> empirical;
            empirical.Resize(count + 1);
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 distance = Variogram::Distance(x, y, samplesValue[i].X, samplesValue[i].Y,
                                                             variogramParameters);
                const Float64 semivariance = Variogram::Semivariance(variogramModel, variogramParameters,
                                                                     distance);
                if (!std::isfinite(semivariance)) { return prediction; }
                empirical[i] = semivariance;
            }
            empirical[count] = 1.0;
            Collections::List<Float64> weights = empirical;
            if (!Solve(weights)) { return prediction; }

            Float64 value = 0.0;
            Float64 weightedSemivariance = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                value += weights[i] * samplesValue[i].Value;
                weightedSemivariance += weights[i] * empirical[i];
            }
            // 克里金方差 σ² = μ + Σλᵢγ(x₀,xᵢ)，μ 是解向量最后那个拉格朗日分量。
            const Float64 lagrange = weights[count];
            Float64 variance = lagrange + weightedSemivariance;
            if (!std::isfinite(value) || !std::isfinite(variance)) { return prediction; }
            if (variance < 0.0)
            {
                // 舍入量级以下的负方差夹到 0；更负说明模型不是条件负定函数。
                const Float64 ceiling = variogramParameters.Sill;
                const Float64 allowance = 1e-9 * std::fabs(ceiling > 0.0 ? ceiling : 1.0);
                if (variance < -allowance) { return prediction; }
                variance = 0.0;
            }
            prediction.Value = value;
            prediction.Variance = variance;
            prediction.Valid = true;
            return prediction;
        }

        /// <summary>
        /// 批量预测：对目标表中的每个 (X, Y) 调用 Predict，逐项返回结果。
        /// </summary>
        /// <param name="targets">目标点表（只用到 X、Y，Value 被忽略）。</param>
        /// <returns>与 targets 等长的预测表，顺序一一对应。</returns>
        [[nodiscard]] Collections::List<Prediction> PredictMany(
            const Collections::List<Sample>& targets) const
        {
            Collections::List<Prediction> predictions;
            predictions.Reserve(targets.Count());
            const SizeType targetsCount = targets.Count();
            for (SizeType i = 0; i < targetsCount; ++i)
            {
                predictions.Add(Predict(targets[i].X, targets[i].Y));
            }
            return predictions;
        }

        /// <summary>
        /// 留一交叉验证：依次把每个样本当作验证点，用其余样本重建克里金系统并预测它，
        /// 统计 RMSE 与平均误差（预测 - 观测，无偏时接近 0）。
        /// </summary>
        /// <param name="samples">参与交叉验证的样本表（通常就是建模用的那批点）。</param>
        /// <param name="rmse">输出：√(Σeᵢ²/m)。</param>
        /// <param name="meanError">输出：Σeᵢ/m，正的系统性高估 / 负的系统性低估。</param>
        /// <returns>至少完成 2 折且变差函数已配置时返回 true。</returns>
        /// <remarks>
        /// 每一折都重新组装并分解 n 阶系统，总计 O(n⁴)，因此适合几百个点以内的数据集；
        /// 重复坐标导致奇异的折会被跳过，跳过过多使有效折不足 2 时返回 false。
        /// </remarks>
        [[nodiscard]] bool CrossValidate(const Collections::List<Sample>& samples, Float64& rmse,
                                        Float64& meanError) const
        {
            rmse = 0.0;
            meanError = 0.0;
            if (!variogramConfigured) { return false; }
            if (!KrigingDetail::IsUsableParameters(variogramModel, variogramParameters)) { return false; }
            const SizeType count = samples.Count();
            if (count < 3) { return false; }

            Float64 sum = 0.0;
            Float64 squareSum = 0.0;
            SizeType completed = 0;
            Collections::List<Sample> training;
            for (SizeType leave = 0; leave < count; ++leave)
            {
                training.Clear();
                training.Reserve(count - 1);
                for (SizeType i = 0; i < count; ++i)
                {
                    if (i != leave) { training.Add(samples[i]); }
                }
                OrdinaryKriging fold;
                fold.SetSamples(training);
                fold.SetVariogram(variogramModel, variogramParameters);
                if (!fold.Build()) { continue; }
                const Prediction prediction = fold.Predict(samples[leave].X, samples[leave].Y);
                if (!prediction.Valid) { continue; }
                const Float64 error = prediction.Value - samples[leave].Value;
                if (!std::isfinite(error)) { continue; }
                sum += error;
                squareSum += error * error;
                ++completed;
            }
            if (completed < 2) { return false; }
            const Float64 scale = static_cast<Float64>(completed);
            rmse = std::sqrt(squareSum / scale);
            meanError = sum / scale;
            return std::isfinite(rmse) && std::isfinite(meanError);
        }

    private:
        /// <summary>用缓存的 LU 分解解 A·λ = rhs（λ 与 rhs 都含最后的拉格朗日分量）。</summary>
        /// <param name="right">右端向量；成功时被解覆盖。</param>
        /// <returns>求解成功返回 true。</returns>
        [[nodiscard]] bool Solve(Collections::List<Float64>& right) const
        {
            if (!built || !lu.Success) { return false; }
            if (right.Count() != lu.Upper.RowCount()) { return false; }
            const Collections::List<Float64> solution = MatrixDecomposition<Float64>::SolveLu(lu, right);
            if (solution.Count() != right.Count()) { return false; }
            for (SizeType i = 0; i < solution.Count(); ++i)
            {
                if (!std::isfinite(solution[i])) { return false; }
            }
            right = solution;
            return true;
        }

        /// <summary>检测重复（或数值上不可区分）的样本坐标。</summary>
        /// <returns>没有重复时返回 true；发现重复时写 LastError 并返回 false。</returns>
        [[nodiscard]] bool CheckDuplicates()
        {
            const SizeType count = samplesValue.Count();
            Float64 extent = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                extent = std::max(extent, std::fabs(samplesValue[i].X));
                extent = std::max(extent, std::fabs(samplesValue[i].Y));
            }
            const Float64 tolerance = KrigingDetail::DuplicateTolerance * std::max(1.0, extent);
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = i + 1; j < count; ++j)
                {
                    const Float64 dx = samplesValue[i].X - samplesValue[j].X;
                    const Float64 dy = samplesValue[i].Y - samplesValue[j].Y;
                    if (std::fabs(dx) <= tolerance && std::fabs(dy) <= tolerance)
                    {
                        lastError = KrigingDetail::IndexMessage(
                            "duplicate sample locations make the kriging matrix singular", i, j);
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>样本表。</summary>
        Collections::List<Sample> samplesValue;
        /// <summary>克里金矩阵 [Γ 1; 1ᵀ 0]（保留以便诊断，预测时用 lu）。</summary>
        Matrix<Float64> krigingSystem;
        /// <summary>缓存的 LU 分解。</summary>
        LuResult<Float64> lu;
        /// <summary>当前模型类型。</summary>
        VariogramModel variogramModel = VariogramModel::Spherical;
        /// <summary>当前模型参数。</summary>
        VariogramParameters variogramParameters;
        /// <summary>是否已经 SetVariogram。</summary>
        bool variogramConfigured = false;
        /// <summary>Build 是否成功。</summary>
        bool built = false;
        /// <summary>最近一次失败原因。</summary>
        String lastError;
    };

    // ========================================================================
    //  GaussianProcess —— 一维输入的高斯过程回归
    // ========================================================================
    /// <summary>
    /// 一维输入的高斯过程回归：与普通克里金同一套数学的零均值视角。
    ///
    /// 核函数由变差函数形状给出：C(h) = σ²·(1 - γ(h)/Sill)，即
    /// k(x, x') = signalVariance·(Sill - γ(|x - x'|))/Sill，因此
    /// k(x, x) = signalVariance。后验（无观测噪声，只有数值抖动）为
    /// mean(x) = kᵀ·(K + jitter·I)⁻¹·y，var(x) = C(0) - kᵀ·(K + jitter·I)⁻¹·k。
    /// 线性系统同样走 TryLu（LU 对 jitter = 0 的病态情形也会明确失败，而不是给 NaN）。
    /// </summary>
    class GaussianProcess final
    {
    public:
        /// <summary>推荐的抖动量（相对于 signalVariance）：1e-8。</summary>
        static constexpr Float64 RecommendedRelativeJitter = 1e-8;

        /// <summary>高斯核（解析上几乎秩亏）建议的抖动量（相对于 signalVariance）：1e-6。</summary>
        static constexpr Float64 GaussianRelativeJitter = 1e-6;

        /// <summary>一次后验预测的结果。</summary>
        struct GpPrediction final
        {
            /// <summary>后验均值 kᵀ·(K + jitter·I)⁻¹·y。</summary>
            Float64 Mean = 0.0;
            /// <summary>后验方差 C(0) - kᵀ·(K + jitter·I)⁻¹·k；远离训练点时趋于 signalVariance。</summary>
            Float64 Variance = 0.0;
            /// <summary>结果是否可用；未 Build、输入非有限或解非有限时为 false。</summary>
            bool Valid = false;
        };

        /// <summary>对数边际似然曲线上的一个采样点。</summary>
        struct HyperparameterPoint final
        {
            /// <summary>本点使用的变程（其余参数沿用 SetKernel 的值）。</summary>
            Float64 Range = 0.0;
            /// <summary>对数边际似然 log p(y | θ)。</summary>
            Float64 LogMarginalLikelihood = 0.0;
            /// <summary>本点的分解是否成功；奇异或参数非法时为 false。</summary>
            bool Valid = false;
        };

        /// <summary>构造 <c>GaussianProcess</c>：按参数初始化实例。</summary>
        GaussianProcess() = default;

        /// <summary>设置训练数据（一维输入、标量输出），并作废已构建的状态。</summary>
        /// <param name="x">训练输入，允许非等距、无需排序。</param>
        /// <param name="y">训练输出，长度必须与 x 相同。</param>
        void SetTrainingData(const Collections::List<Float64>& x, const Collections::List<Float64>& y)
        {
            inputs = x;
            outputs = y;
            built = false;
            lastError = String();
        }

        /// <summary>设置核函数形状与信号方差，并作废已构建的状态。</summary>
        /// <param name="model">变差函数模型（Nugget / Spherical / Exponential / Gaussian / Cubic）。</param>
        /// <param name="params">
        /// 形状参数；只有 Range 与 Nugget/Sill 的比值影响核，Sill 必须 &gt; 0。
        /// </param>
        /// <param name="signalVariance">
        /// 先验边际方差 σ² = C(0)，必须 &gt; 0；推荐取拟合出的偏基台 (Sill - Nugget)。
        /// </param>
        void SetKernel(VariogramModel model, const VariogramParameters& params, Float64 signalVariance)
        {
            variogramModel = model;
            variogramParameters = params;
            signalVarianceValue = signalVariance;
            kernelConfigured = true;
            built = false;
            lastError = String();
        }

        /// <summary>
        /// 组装 (K + jitter·I) 并做 LU 分解，同时缓存 α = (K + jitter·I)⁻¹·y。
        /// </summary>
        /// <param name="jitter">
        /// 加到对角线的绝对量（长度尺度是方差，即与 signalVariance 同单位）。推荐
        /// 1e-8·signalVariance（见 RecommendedRelativeJitter）；高斯核因为 K 解析上
        /// 接近秩亏，推荐 1e-6·signalVariance。传 0 表示不加抖动，此时重复输入或
        /// 病态核会由 LU 判据报告失败。
        /// </param>
        /// <returns>分解成功返回 true；未配置核、数据非法、模型无平稳协方差时返回 false。</returns>
        /// <remarks>
        /// Linear / Power 模型没有基台、不存在平稳协方差，本函数直接拒绝（返回 false
        /// 并写 LastError），而不是给出一个非正定的「核」。
        /// </remarks>
        [[nodiscard]] bool Build(Float64 jitter)
        {
            built = false;
            lastError = String();
            if (!kernelConfigured)
            {
                lastError = String("kernel not configured: call SetKernel first");
                return false;
            }
            if (variogramModel == VariogramModel::Linear || variogramModel == VariogramModel::Power)
            {
                lastError = String("Linear/Power variograms have no stationary covariance; use Spherical/"
                                   "Exponential/Gaussian/Cubic/Nugget for GaussianProcess");
                return false;
            }
            if (!KrigingDetail::IsUsableParameters(variogramModel, variogramParameters))
            {
                lastError = String("invalid kernel parameters");
                return false;
            }
            if (!(variogramParameters.Sill > 0.0))
            {
                lastError = String("kernel requires Sill > 0 to normalize the correlation");
                return false;
            }
            if (!(signalVarianceValue > 0.0) || !std::isfinite(signalVarianceValue))
            {
                lastError = String("signal variance must be a positive finite number");
                return false;
            }
            if (inputs.Count() != outputs.Count() || inputs.Count() == 0)
            {
                lastError = String("training data is empty or x/y lengths differ");
                return false;
            }
            const SizeType count = inputs.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                if (!std::isfinite(inputs[i]) || !std::isfinite(outputs[i]))
                {
                    lastError = KrigingDetail::IndexMessage("training sample is not finite", i, i);
                    return false;
                }
            }
            const Float64 diagonalShift = (jitter > 0.0 && std::isfinite(jitter)) ? jitter : 0.0;
            Matrix<Float64> matrix(count, count, 0.0);
            for (SizeType i = 0; i < count; ++i)
            {
                matrix(i, i) = Covariance(0.0) + diagonalShift;
                for (SizeType j = i + 1; j < count; ++j)
                {
                    const Float64 distance = std::fabs(inputs[i] - inputs[j]);
                    const Float64 value = Covariance(distance);
                    if (!std::isfinite(value))
                    {
                        lastError = String("kernel produced a non-finite value");
                        return false;
                    }
                    matrix(i, j) = value;
                    matrix(j, i) = value;
                }
            }
            LuResult<Float64> decomposition;
            if (!MatrixDecomposition<Float64>::TryLu(matrix, decomposition))
            {
                lastError = String("singular kernel matrix: increase jitter or remove duplicate inputs");
                return false;
            }
            Collections::List<Float64> right;
            right.Resize(count);
            for (SizeType i = 0; i < count; ++i) { right[i] = outputs[i]; }
            const Collections::List<Float64> alpha = MatrixDecomposition<Float64>::SolveLu(decomposition, right);
            if (alpha.Count() != count)
            {
                lastError = String("solving the kernel matrix returned a wrong-sized vector");
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (!std::isfinite(alpha[i]))
                {
                    lastError = String("kernel solve produced a non-finite coefficient");
                    return false;
                }
            }
            kernelMatrix = std::move(matrix);
            lu = std::move(decomposition);
            coefficients = alpha;
            built = true;
            return true;
        }

        /// <summary>
        /// 在 x 处做后验预测。训练点上的后验方差不为 0（抖动会留下一个微量正值），
        /// 这是与克里金不同的地方：高斯过程把抖动当作数值噪声。
        /// </summary>
        /// <param name="x">查询输入（可为训练点之外的任意实数）。</param>
        /// <returns>Mean / Variance / Valid；未 Build 或输入非有限时 Valid = false。</returns>
        [[nodiscard]] GpPrediction Predict(Float64 x) const
        {
            GpPrediction prediction;
            if (!built || !std::isfinite(x)) { return prediction; }
            const SizeType count = inputs.Count();
            Collections::List<Float64> cross;
            cross.Resize(count);
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 distance = std::fabs(x - inputs[i]);
                cross[i] = Covariance(distance);
            }
            Float64 mean = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (!std::isfinite(cross[i])) { return prediction; }
                mean += cross[i] * coefficients[i];
            }
            Collections::List<Float64> solveRight = cross;
            if (!Solve(solveRight)) { return prediction; }
            Float64 explained = 0.0;
            for (SizeType i = 0; i < count; ++i) { explained += cross[i] * solveRight[i]; }
            Float64 variance = Covariance(0.0) - explained;
            const Float64 ceiling = Covariance(0.0);
            if (!std::isfinite(variance)) { return prediction; }
            if (variance < 0.0)
            {
                // 抖动量级以下的负方差纯粹来自舍入；更负说明核不是半正定的。
                if (variance > -1e-9 * std::fabs(ceiling)) { variance = 0.0; }
                else { return prediction; }
            }
            if (!std::isfinite(mean)) { return prediction; }
            prediction.Mean = mean;
            prediction.Variance = variance;
            prediction.Valid = true;
            return prediction;
        }

        /// <summary>
        /// 沿变程方向的对数边际似然曲线：在 [minimumRange, maximumRange] 上按对数等距
        /// 取 pointCount 个候选 Range，其余参数（Nugget、Sill、signalVariance）沿用
        /// SetKernel 的值，逐点计算 log p(y | θ) = -½·(n·log 2π + log|K| + yᵀK⁻¹y)。
        /// </summary>
        /// <param name="pointCount">候选点个数，小于 2 按 2 处理。</param>
        /// <param name="minimumRange">最小候选变程，必须 &gt; 0。</param>
        /// <param name="maximumRange">最大候选变程，必须 &gt; minimumRange。</param>
        /// <param name="jitter">同 Build 的抖动量；非正或非有限按 0 处理。</param>
        /// <returns>按 Range 升序排列的曲线；参数非法时返回空表。</returns>
        /// <remarks>
        /// 这是「超参数搜索」的入口：曲线最高点对应的 Range 就是最大边际似然估计。
        /// signalVariance 固定在 SetKernel 给的值上（这样才能在同一个尺度上比较不同
        /// Range 的似然）；若想同时搜索 σ²，请对若干个 σ² 重复调用再比较。每个候选点
        /// 都要做一次 O(n³) 的 LU，因此总代价是 pointCount·O(n³)。
        /// </remarks>
        [[nodiscard]] Collections::List<HyperparameterPoint> LogMarginalLikelihoodCurve(
            Int32 pointCount, Float64 minimumRange, Float64 maximumRange, Float64 jitter) const
        {
            Collections::List<HyperparameterPoint> curve;
            if (!kernelConfigured) { return curve; }
            if (variogramModel == VariogramModel::Linear || variogramModel == VariogramModel::Power)
            {
                return curve;
            }
            if (!(minimumRange > 0.0) || !(maximumRange > minimumRange) ||
                !std::isfinite(minimumRange) || !std::isfinite(maximumRange))
            {
                return curve;
            }
            if (!KrigingDetail::IsUsableParameters(variogramModel, variogramParameters) ||
                !(variogramParameters.Sill > 0.0) || !(signalVarianceValue > 0.0))
            {
                return curve;
            }
            const SizeType count = inputs.Count();
            if (count == 0 || count != outputs.Count()) { return curve; }
            const SizeType points = pointCount > 1 ? static_cast<SizeType>(pointCount) : 2;
            const Float64 diagonalShift = (jitter > 0.0 && std::isfinite(jitter)) ? jitter : 0.0;
            const Float64 log = std::log(minimumRange);
            const Float64 logSpan = std::log(maximumRange) - log;
            const Float64 normalization = static_cast<Float64>(count) * std::log(2.0 * 3.14159265358979323846);

            for (SizeType point = 0; point < points; ++point)
            {
                HyperparameterPoint entry;
                const Float64 fraction = points > 1 ? static_cast<Float64>(point) /
                                                          static_cast<Float64>(points - 1)
                                                    : 0.0;
                entry.Range = std::exp(log + logSpan * fraction);
                VariogramParameters candidate = variogramParameters;
                candidate.Range = entry.Range;
                Matrix<Float64> matrix(count, count, 0.0);
                bool usable = true;
                for (SizeType i = 0; i < count && usable; ++i)
                {
                    matrix(i, i) = KrigingDetail::ModelCovariance(variogramModel, candidate, 0.0) *
                                       (signalVarianceValue / candidate.Sill) + diagonalShift;
                    for (SizeType j = i + 1; j < count; ++j)
                    {
                        const Float64 distance = std::fabs(inputs[i] - inputs[j]);
                        const Float64 value = KrigingDetail::ModelCovariance(variogramModel, candidate,
                                                                             distance) *
                                              (signalVarianceValue / candidate.Sill);
                        if (!std::isfinite(value))
                        {
                            usable = false;
                            break;
                        }
                        matrix(i, j) = value;
                        matrix(j, i) = value;
                    }
                }
                if (!usable || !std::isfinite(matrix(0, 0)))
                {
                    curve.Add(entry);
                    continue;
                }
                LuResult<Float64> decomposition;
                if (!MatrixDecomposition<Float64>::TryLu(matrix, decomposition))
                {
                    curve.Add(entry);
                    continue;
                }
                Collections::List<Float64> right;
                right.Resize(count);
                for (SizeType i = 0; i < count; ++i) { right[i] = outputs[i]; }
                const Collections::List<Float64> alpha = MatrixDecomposition<Float64>::SolveLu(decomposition,
                                                                                              right);
                if (alpha.Count() != count)
                {
                    curve.Add(entry);
                    continue;
                }
                Float64 quadratic = 0.0;
                for (SizeType i = 0; i < count; ++i) { quadratic += outputs[i] * alpha[i]; }
                const Float64 logDeterminant = KrigingDetail::LogAbsDeterminant(decomposition);
                const Float64 likelihood = -0.5 * (normalization + logDeterminant + quadratic);
                if (!std::isfinite(likelihood) || !std::isfinite(quadratic))
                {
                    curve.Add(entry);
                    continue;
                }
                entry.LogMarginalLikelihood = likelihood;
                entry.Valid = true;
                curve.Add(entry);
            }
            return curve;
        }

        /// <summary>训练点个数。</summary>
        /// <returns>SetTrainingData 传入的 x 长度。</returns>
        [[nodiscard]] SizeType TrainingCount() const noexcept { return inputs.Count(); }

        /// <summary>核矩阵是否已经成功分解。</summary>
        /// <returns>Build 成功且此后没有改过数据或核时返回 true。</returns>
        [[nodiscard]] bool IsBuilt() const noexcept { return built; }

        /// <summary>最近一次失败的英文原因（便于日志检索）；成功时为空串。</summary>
        /// <returns>错误消息的只读引用。</returns>
        [[nodiscard]] const String& LastError() const noexcept { return lastError; }

    private:
        /// <summary>核函数：C(h) = signalVariance·(Sill - γ(h))/Sill，且 C(0) = signalVariance。</summary>
        /// <param name="distance">两输入的绝对差 |x - x'|。</param>
        /// <returns>协方差值。</returns>
        [[nodiscard]] Float64 Covariance(Float64 distance) const noexcept
        {
            if (!(distance > 0.0)) { return signalVarianceValue; }
            const Float64 semivariance = KrigingDetail::ModelSemivariance(variogramModel,
                                                                         variogramParameters, distance);
            return signalVarianceValue * (1.0 - semivariance / variogramParameters.Sill);
        }

        /// <summary>用缓存的 LU 分解解 (K + jitter·I)·v = right。</summary>
        /// <param name="right">右端向量；成功时被解覆盖。</param>
        /// <returns>求解成功且解有限时返回 true。</returns>
        [[nodiscard]] bool Solve(Collections::List<Float64>& right) const
        {
            if (!built || !lu.Success) { return false; }
            if (right.Count() != lu.Upper.RowCount()) { return false; }
            const Collections::List<Float64> solution = MatrixDecomposition<Float64>::SolveLu(lu, right);
            if (solution.Count() != right.Count()) { return false; }
            for (SizeType i = 0; i < solution.Count(); ++i)
            {
                if (!std::isfinite(solution[i])) { return false; }
            }
            right = solution;
            return true;
        }

        /// <summary>训练输入。</summary>
        Collections::List<Float64> inputs;
        /// <summary>训练输出。</summary>
        Collections::List<Float64> outputs;
        /// <summary>缓存的 α = (K + jitter·I)⁻¹·y。</summary>
        Collections::List<Float64> coefficients;
        /// <summary>核矩阵（保留以便诊断）。</summary>
        Matrix<Float64> kernelMatrix;
        /// <summary>缓存的 LU 分解。</summary>
        LuResult<Float64> lu;
        /// <summary>当前核对应的模型类型。</summary>
        VariogramModel variogramModel = VariogramModel::Gaussian;
        /// <summary>当前核参数。</summary>
        VariogramParameters variogramParameters;
        /// <summary>先验边际方差 σ²。</summary>
        Float64 signalVarianceValue = 1.0;
        /// <summary>是否已经 SetKernel。</summary>
        bool kernelConfigured = false;
        /// <summary>Build 是否成功。</summary>
        bool built = false;
        /// <summary>最近一次失败原因。</summary>
        String lastError;
    };
}  // namespace ASL::Mathematics
