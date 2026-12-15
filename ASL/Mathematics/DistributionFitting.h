#pragma once

/// <summary>
/// ASL/Mathematics/DistributionFitting.h
/// 常见分布的最大似然拟合（Maximum Likelihood Estimation, MLE）。
///
/// 设计要点
/// ----------------------------------------------------------------------------
/// * 解析式全部来自教科书（Casella &amp; Berger, Statistical Inference；
///   Bishop, Pattern Recognition and Machine Learning），不做数值优化；
/// * 所有拟合函数先校验输入（非空、有限、取值域），只在局部 Parameters 上
///   构造结果，全部成功后才 move 到 result —— 失败时 result 保持原样；
/// * 均值和方差用 Welford 单遍算法，避免 "E[x^2] - E[x]^2" 的大数相减；
/// * 正态/对数正态报告的是标准差 sigma，而不是方差 sigma^2；
/// * 参数命名：mu、sigma、lambda、min、max、p、muLog、sigmaLog。
/// </summary>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

#include <cmath>

namespace ASL::Mathematics
{
    namespace Implementation
    {
        /// <summary>
        /// 判断一个双精度值是否为有限数（既不是 NaN，也不是 +/-Inf）。
        /// 所有分布都拒绝 NaN/Inf：它们会让似然无定义，且比较运算全部失效。
        /// </summary>
        /// <param name="value">待检查的样本值。</param>
        /// <returns>有限返回 true，NaN 或无穷返回 false。</returns>
        [[nodiscard]] inline bool IsFinite(Float64 value) noexcept
        {
            return std::isfinite(value);
        }

        /// <summary>
        /// 公共前置校验：样本必须非空，且每个元素都是有限数。
        /// 空样本无法定义任何似然函数；NaN/Inf 会让均值和取值域判断失真。
        /// </summary>
        /// <param name="samples">输入样本。</param>
        /// <returns>通过返回 true，否则返回 false。</returns>
        [[nodiscard]] inline bool ValidateBase(const Collections::List<Float64>& samples) noexcept
        {
            if (samples.Count() == 0)
            {
                return false;
            }
            for (SizeType i = 0; i < samples.Count(); ++i)
            {
                if (!IsFinite(samples[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>
        /// Welford 单遍算法：一次扫描同时得到均值和有偏方差（除以 n）。
        ///
        /// 递推（n 从 1 开始）：
        ///   delta = x_n - mean_{n-1}
        ///   mean_n = mean_{n-1} + delta / n
        ///   M2_n   = M2_{n-1} + delta * (x_n - mean_n)
        /// 最终 variance = M2_n / n。
        ///
        /// 为什么用 Welford：朴素写法 E[x^2] - E[x]^2 在样本整体偏移很大时
        /// （例如 1e9 + {0,1,2,3,4}）是两个约 1e18 的数相减，双精度尾数
        /// 只剩约 1e2 的绝对精度，相对误差被放大几百倍；Welford 只累加
        /// 量级为 O(样本离散度) 的 delta 乘积，不发生大数相减，故对 1e9
        /// 量级样本仍能把方差算准到 1e-3 以内。
        ///
        /// 为什么除以 n 而不是 n-1：这里求的是 MLE。正态似然
        /// L(mu, sigma^2) = (2*pi*sigma^2)^(-n/2) * exp(-sum((x_i-mu)^2)/(2*sigma^2))
        /// 对 sigma^2 求导并令其为零，得到 sigma^2_hat = (1/n)*sum((x_i-mu_hat)^2)。
        /// 除以 n-1 得到的是无偏样本方差，但那不是 MLE（它是为修正 E[s^2]=sigma^2
        /// 而人为引入的 Bessel 校正）。MLE 是有偏的：E[sigma^2_hat] = ((n-1)/n)*sigma^2，
        /// 但改用 n-1 会把似然最大点挪走，所以拟合必须除以 n。
        /// </summary>
        /// <param name="samples">输入样本（调用方已保证非空且有限）。</param>
        /// <param name="mean">输出：样本均值。</param>
        /// <param name="variance">输出：有偏方差（除以 n）。</param>
        inline void WelfordMeanVariance(const Collections::List<Float64>& samples,
                                        Float64& mean, Float64& variance) noexcept
        {
            mean = 0.0;
            Float64 m2 = 0.0;
            SizeType n = 0;
            for (SizeType i = 0; i < samples.Count(); ++i)
            {
                const Float64 x = samples[i];
                ++n;
                const Float64 delta = x - mean;
                mean += delta / static_cast<Float64>(n);
                const Float64 deltaFromNewMean = x - mean;
                m2 += delta * deltaFromNewMean;
            }
            variance = m2 / static_cast<Float64>(n);
        }
    }  // namespace Implementation

    /// <summary>
    /// 常见连续/离散分布的最大似然拟合器。
    /// 全部为 static 方法；失败时绝不写入 result。
    /// </summary>
    class DistributionFitting final
    {
    public:
        /// <summary>单个拟合参数：名称 + 数值。</summary>
        struct Parameter final
        {
            /// <summary>参数名，如 "mu"、"sigma"。</summary>
            String Name;
            /// <summary>参数的拟合数值。</summary>
            Float64 Value;
        };

        /// <summary>参数列表。</summary>
        using Parameters = Collections::List<Parameter>;

        /// <summary>
        /// 拟合正态分布 N(mu, sigma^2)。
        ///
        /// MLE：mu_hat = (1/n) * sum(x_i)；
        ///       sigma^2_hat = (1/n) * sum((x_i - mu_hat)^2)；
        ///       sigma_hat = sqrt(sigma^2_hat)。
        /// 除以 n（有偏）而非 n-1 的理由见 Implementation::WelfordMeanVariance：
        /// 似然最大点本身带有 (n-1)/n 的偏差，Bessel 校正会改变 MLE。
        /// 报告的参数名是 "mu" 与 "sigma"；注意 sigma 是标准差，不是方差。
        /// </summary>
        /// <param name="samples">输入样本，必须非空且全为有限数；无取值域限制。</param>
        /// <param name="result">成功时写入 {{"mu", mu_hat}, {"sigma", sigma_hat}}；失败时不修改。</param>
        /// <returns>成功返回 true，校验失败返回 false。</returns>
        [[nodiscard]] static bool FitNormal(const Collections::List<Float64>& samples, Parameters& result)
        {
            if (!Implementation::ValidateBase(samples))
            {
                return false;
            }

            Float64 mu = 0.0;
            Float64 variance = 0.0;
            Implementation::WelfordMeanVariance(samples, mu, variance);
            const Float64 sigma = std::sqrt(variance);

            Parameters local;
            local.Add(Parameter{String("mu"), mu});
            local.Add(Parameter{String("sigma"), sigma});
            result = std::move(local);
            return true;
        }

        /// <summary>
        /// 拟合指数分布 Exponential(lambda)。
        ///
        /// 取值域：pdf f(x) = lambda * exp(-lambda * x) 要求 x >= 0 且 lambda > 0，
        /// 因此样本必须非负；含负数时似然直接为零，拟合无意义，返回 false。
        /// log-likelihood：n*ln(lambda) - lambda*sum(x_i)；
        /// 令导数为零得 lambda_hat = n / sum(x_i) = 1 / x_bar。
        /// 全零样本时 x_bar = 0，MLE 发散到无穷（无有限解），返回 false。
        /// </summary>
        /// <param name="samples">输入样本，必须非空、有限且全部 >= 0。</param>
        /// <param name="result">成功时写入 {{"lambda", lambda_hat}}；失败时不修改。</param>
        /// <returns>成功返回 true，校验失败或均值退化返回 false。</returns>
        [[nodiscard]] static bool FitExponential(const Collections::List<Float64>& samples, Parameters& result)
        {
            if (!Implementation::ValidateBase(samples))
            {
                return false;
            }

            Float64 sum = 0.0;
            for (SizeType i = 0; i < samples.Count(); ++i)
            {
                const Float64 x = samples[i];
                if (x < 0.0)
                {
                    return false;
                }
                sum += x;
            }
            if (sum == 0.0)
            {
                return false;
            }

            const Float64 lambda = static_cast<Float64>(samples.Count()) / sum;
            Parameters local;
            local.Add(Parameter{String("lambda"), lambda});
            result = std::move(local);
            return true;
        }

        /// <summary>
        /// 拟合泊松分布 Poisson(lambda)。
        ///
        /// 取值域：pmf P(X=x) = e^(-lambda) * lambda^x / x! 只在
        /// x 属于 {0, 1, 2, ...} 上有定义，因此样本必须是非负整数；
        /// 出现负数或小数（如 1.5）时返回 false。
        /// log-likelihood：-n*lambda + (sum x_i)*ln(lambda) - sum(ln(x_i!))；
        /// 令导数为零得 lambda_hat = x_bar = (1/n) * sum(x_i)。
        /// </summary>
        /// <param name="samples">输入样本，必须非空、有限且全部为非负整数。</param>
        /// <param name="result">成功时写入 {{"lambda", lambda_hat}}；失败时不修改。</param>
        /// <returns>成功返回 true，校验失败返回 false。</returns>
        [[nodiscard]] static bool FitPoisson(const Collections::List<Float64>& samples, Parameters& result)
        {
            if (!Implementation::ValidateBase(samples))
            {
                return false;
            }

            Float64 sum = 0.0;
            for (SizeType i = 0; i < samples.Count(); ++i)
            {
                const Float64 x = samples[i];
                if (x < 0.0 || std::floor(x) != x)
                {
                    return false;
                }
                sum += x;
            }

            const Float64 lambda = sum / static_cast<Float64>(samples.Count());
            Parameters local;
            local.Add(Parameter{String("lambda"), lambda});
            result = std::move(local);
            return true;
        }

        /// <summary>
        /// 拟合连续均匀分布 Uniform[a, b]。
        ///
        /// 取值域：a &lt;= x &lt;= b，似然 L = (b-a)^(-n) * 1{a &lt;= min x, max x &lt;= b}。
        /// 在约束 a &lt;= min x 与 b &gt;= max x 下，让 b-a 最小即使似然最大，
        /// 故 MLE 为 a_hat = min(x_i)，b_hat = max(x_i)。
        /// 样本全部相同时 min == max（退化区间），仍然返回 true。
        /// </summary>
        /// <param name="samples">输入样本，必须非空且全为有限数。</param>
        /// <param name="result">成功时写入 {{"min", a_hat}, {"max", b_hat}}；失败时不修改。</param>
        /// <returns>成功返回 true，校验失败返回 false。</returns>
        [[nodiscard]] static bool FitUniform(const Collections::List<Float64>& samples, Parameters& result)
        {
            if (!Implementation::ValidateBase(samples))
            {
                return false;
            }

            Float64 minimum = samples[0];
            Float64 maximum = samples[0];
            for (SizeType i = 1; i < samples.Count(); ++i)
            {
                const Float64 x = samples[i];
                if (x < minimum)
                {
                    minimum = x;
                }
                if (x > maximum)
                {
                    maximum = x;
                }
            }

            Parameters local;
            local.Add(Parameter{String("min"), minimum});
            local.Add(Parameter{String("max"), maximum});
            result = std::move(local);
            return true;
        }

        /// <summary>
        /// 拟合伯努利分布 Bernoulli(p)。
        ///
        /// 取值域：pmf P(X=x) = p^x * (1-p)^(1-x) 只在 x 属于 {0, 1} 上定义，
        /// 因此样本必须只含 0 或 1；出现 2 或 0.5 等值返回 false。
        /// log-likelihood：k*ln(p) + (n-k)*ln(1-p)，其中 k 是样本中 1 的个数；
        /// 令导数为零得 p_hat = k / n。
        /// </summary>
        /// <param name="samples">输入样本，必须非空、有限且全部为 0 或 1。</param>
        /// <param name="result">成功时写入 {{"p", p_hat}}；失败时不修改。</param>
        /// <returns>成功返回 true，校验失败返回 false。</returns>
        [[nodiscard]] static bool FitBernoulli(const Collections::List<Float64>& samples, Parameters& result)
        {
            if (!Implementation::ValidateBase(samples))
            {
                return false;
            }

            Float64 ones = 0.0;
            for (SizeType i = 0; i < samples.Count(); ++i)
            {
                const Float64 x = samples[i];
                if (x != 0.0 && x != 1.0)
                {
                    return false;
                }
                ones += x;
            }

            const Float64 p = ones / static_cast<Float64>(samples.Count());
            Parameters local;
            local.Add(Parameter{String("p"), p});
            result = std::move(local);
            return true;
        }

        /// <summary>
        /// 拟合对数正态分布 LogNormal(muLog, sigmaLog^2)。
        ///
        /// 取值域：X = exp(Y)，Y ~ N(mu, sigma^2)，故 x &gt; 0；
        /// 出现 0 或负数时 ln 无定义，返回 false。
        /// 由 MLE 的不变性（invariance property）：对 X 做单调变换 Y = ln(X) 后，
        /// 在 Y 上按正态拟合即可得到 X 的参数估计。先逐样本取 ln，再复用
        /// Welford 求 mu_hat 与有偏方差（除以 n，理由同 FitNormal）。
        /// 报告名称 "muLog"（对数均值）与 "sigmaLog"（对数标准差，非方差）。
        /// </summary>
        /// <param name="samples">输入样本，必须非空、有限且全部 &gt; 0。</param>
        /// <param name="result">成功时写入 {{"muLog", mu_hat}, {"sigmaLog", sigma_hat}}；失败时不修改。</param>
        /// <returns>成功返回 true，校验失败返回 false。</returns>
        [[nodiscard]] static bool FitLogNormal(const Collections::List<Float64>& samples, Parameters& result)
        {
            if (!Implementation::ValidateBase(samples))
            {
                return false;
            }

            Collections::List<Float64> logSamples;
            logSamples.Reserve(samples.Count());
            for (SizeType i = 0; i < samples.Count(); ++i)
            {
                const Float64 x = samples[i];
                if (x <= 0.0)
                {
                    return false;
                }
                logSamples.Add(std::log(x));
            }

            Float64 muLog = 0.0;
            Float64 varianceLog = 0.0;
            Implementation::WelfordMeanVariance(logSamples, muLog, varianceLog);
            const Float64 sigmaLog = std::sqrt(varianceLog);

            Parameters local;
            local.Add(Parameter{String("muLog"), muLog});
            local.Add(Parameter{String("sigmaLog"), sigmaLog});
            result = std::move(local);
            return true;
        }

        /// <summary>
        /// 按名称在参数列表中查找对应的数值。
        /// 名称精确匹配（区分大小写）；未找到时不修改 value 并返回 false。
        /// </summary>
        /// <param name="parameters">待查找的参数列表。</param>
        /// <param name="name">要查找的参数名。</param>
        /// <param name="value">找到时写入对应数值，未找到时保持原样。</param>
        /// <returns>找到返回 true，否则返回 false。</returns>
        [[nodiscard]] static bool GetParameter(const Parameters& parameters, const StringView& name, Float64& value)
        {
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                if (parameters[i].Name.View() == name)
                {
                    value = parameters[i].Value;
                    return true;
                }
            }
            return false;
        }
    };
}  // namespace ASL::Mathematics
