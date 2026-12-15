#pragma once
#include <cmath>

namespace ASL::Mathematics
{
	class Integral
	{
	public:
		enum class IntegrationAlgorithm
		{
			CompoundTrapezoidal,
			CompoundSimpson,
			Romberg,
			GaussLegendre,
			TrapezoidalWithDerivative,
			SimpsonWith3OrderDerivative
		};
		template <class N, class Fx> static N Integrate(const Fx& f, N left, N right, IntegrationAlgorithm algorithm, size_t maximumIterationOrSamples = -1)
		{
			if (left > right)
			{
				N temp = left;
				left = right;
				right = temp;
			}
			if (left == right)
			{
				return static_cast<N>(0);
			}

			switch (algorithm)
			{
			case IntegrationAlgorithm::CompoundTrapezoidal:
			case IntegrationAlgorithm::CompoundSimpson:
				return Integrate(f, left, right, static_cast<N>(1) / maximumIterationOrSamples, algorithm);
				break;
			case IntegrationAlgorithm::Romberg:
				return Romberg(f, left, right, maximumIterationOrSamples);
				break;
			case IntegrationAlgorithm::GaussLegendre:
				return GaussLegendre(f, left, right, maximumIterationOrSamples);
				break;
			default:
				break;
			}
			return static_cast<N>(0);
		}
		template <class N, class Fx> static N Integrate(const Fx& f, N left, N right, N step, IntegrationAlgorithm algorithm, size_t maximumIteration = -1)
		{
			if (left > right)
			{
				N temp = left;
				left = right;
				right = temp;
			}
			if (left == right)
			{
				return static_cast<N>(0);
			}
			if (step < 0)
			{
				step = -step;
			}
			if (step == 0)
			{
				return static_cast<N>(0);
			}
			// 计算初始分段数
			N range = right - left;
			size_t divisionCount = static_cast<size_t>(range / step);

			// Simpson 算法要求分段数为偶数
			if ((algorithm == IntegrationAlgorithm::CompoundSimpson) && (divisionCount % 2 != 0))
			{
				// 调整为偶数，且不跨越最大迭代限制
				if (divisionCount < maximumIteration)
				{
					divisionCount++;
				}
				else
				{
					divisionCount--;
				}
			}

			// 重新计算精确步长
			step = (right - left) / static_cast<N>(divisionCount);

			switch (algorithm)
			{
			case IntegrationAlgorithm::CompoundTrapezoidal:
				return Trapezoidal(f, left, right, step, divisionCount);
				break;
			case IntegrationAlgorithm::CompoundSimpson:
				return Simpson(f, left, right, step, divisionCount);
				break;
			case IntegrationAlgorithm::Romberg:
				return Romberg(f, left, right, maximumIteration);
				break;
			case IntegrationAlgorithm::GaussLegendre:
				return GaussLegendre(f, left, right, maximumIteration);
				break;
			default:
				break;
			}
		}
		template <class N, class Fx, class DnFx> static N Integrate(const Fx& f, const DnFx& dnFx, N left, N right, N step, IntegrationAlgorithm algorithm, size_t maximumIteration = -1)
		{
			if (left > right)
			{
				N temp = left;
				left = right;
				right = temp;
			}
			if (left == right)
			{
				return static_cast<N>(0);
			}
			if (step < 0)
			{
				step = -step;
			}
			if (step == 0)
			{
				return static_cast<N>(0);
			}
			// 计算初始分段数
			N range = right - left;
			size_t divisionCount = static_cast<size_t>(range / step);

			if (algorithm == IntegrationAlgorithm::SimpsonWith3OrderDerivative)
			{
				// 调整为偶数，且不跨越最大迭代限制
				if (divisionCount < maximumIteration)
				{
					divisionCount++;
				}
				else
				{
					divisionCount--;
				}
			}
			// 重新计算精确步长
			step = (right - left) / static_cast<N>(divisionCount);

			switch (algorithm)
			{
			case IntegrationAlgorithm::TrapezoidalWithDerivative:
				return Trapezoidal(f, dnFx, left, right, step, divisionCount);
				break;
			case IntegrationAlgorithm::SimpsonWith3OrderDerivative:
				return Simpson(f, dnFx, left, right, step, divisionCount);
				break;
			default:
				return Integrate<N, Fx>(f, left, right, step, algorithm, maximumIteration);
				break;
			}
		}
	private:
		template <class N, class Fx> static N Trapezoidal(const Fx& f, N a, N b, N step, size_t divisionCount)
		{
			N sum = f(a) + f(b);

			for (size_t i = 1; i < divisionCount; i++)
			{
				sum += (f(a + i * step) * 2);
			}

			return static_cast<N>((sum * step) / 2);
		}
		template <class N, class Fx> static N Simpson(const Fx& f, N a, N b, N step, size_t divisionCount)
		{
			// Simpson 公式: (step / 3) * [f(a) + f(b) + 4*sum(f(奇数项)) + 2*sum(f(偶数项))]
			N sum = f(a) + f(b);
			N odd = 0;
			N even = 0;

			for (size_t i = 1; i < divisionCount; i++)
			{
				if (i % 2 != 0)
				{
					odd += f(a + i * step);
				}
				else
				{
					even += f(a + i * step);
				}
			}
			odd *= 4;
			even *= 2;
			sum += (odd + even);

			// 结果 = (sum * step) / 3
			return static_cast<N>((sum * step) / static_cast<N>(3));
		}
		template <class N, class Fx> static N Romberg(const Fx& f, N left, N right, size_t maximumIteration)
		{
			size_t maxSteps = (maximumIteration == -1) ? 20 : maximumIteration;

			N h = right - left;
			N* data = (N*)_alloca((maxSteps * maxSteps) * sizeof(N));
			N** rom = (N**)_alloca(maxSteps * sizeof(N*));

			for (size_t i = 0; i < maxSteps; i++)
			{
				rom[i] = data + i * maxSteps;
			}

			// 1. 初始梯形值 R(0,0)
			rom[0][0] = (f(left) + f(right)) * h / static_cast<N>(2);

			for (size_t i = 1; i < maxSteps; ++i)
			{
				// 2. 计算复合梯形公式 R(i, 0)
				// 每一层将区间数翻倍
				N sumFx = static_cast<N>(0);
				size_t numPoints = static_cast<size_t>(1) << (i - 1);
				N subStep = h / static_cast<N>(1 << i);

				for (size_t j = 1; j <= numPoints; ++j)
				{
					sumFx = sumFx + f(left + (static_cast<N>(2 * j - 1) * subStep));
				}

				rom[i][0] = (rom[i - 1][0] / static_cast<N>(2)) + (sumFx * subStep);
				N fourM = static_cast<N>(4);

				for (size_t j = 1; j <= i; ++j)
				{
					N denominator = fourM - static_cast<N>(1);
					rom[i][j] = rom[i][j - 1] + (rom[i][j - 1] - rom[i - 1][j - 1]) / denominator;
					fourM = fourM * static_cast<N>(4);
				}

				// 可选：如果前后两阶的变化量足够小，可以提前退出
				// if (IsConverged(rom[i][i], rom[i-1][i-1])) break;
			}

			return rom[maxSteps - 1][maxSteps - 1];
		}
		template <class N, class Fx> static N GaussLegendre(const Fx& f, N a, N b, size_t sampleCount)
		{
			if (a == b)
			{
				return static_cast<N>(0);
			}

			N sum = static_cast<N>(0);
			N radius = (b - a) / static_cast<N>(2);
			N center = (a + b) / static_cast<N>(2);

			// 针对 n 个采样点进行求和
			for (size_t i = 0; i < sampleCount; ++i)
			{
				N xi, wi;
				// 动态计算第 i 个节点和权重（在 [-1, 1] 区间）
				CalculateNodeAndWeight(i, sampleCount, xi, wi);

				// 变量代换映射到 [a, b]
				N x = center + radius * xi;
				sum = sum + wi * f(x);
			}

			return sum * radius;
		}
		template <class N> static void CalculateNodeAndWeight(size_t i, size_t n, N& x, N& w)
		{
			// 初始估计值 (Chebyshev 节点)
			const N pi = 3.14159265358979323846;
			N initialGuess = ::cos(pi * (i + 0.75) / (n + 0.5));
			x = static_cast<N>(initialGuess);

			N lastX;
			N p1, p2, p3, dp;

			// 牛顿迭代寻根
			for (size_t j = 0; j < 100; ++j)
			{
				p1 = static_cast<N>(1);
				p2 = static_cast<N>(0);

				// 递推计算 n 阶勒让德多项式的值
				for (size_t k = 0; k < n; ++k)
				{
					p3 = p2;
					p2 = p1;
					N kn = static_cast<N>(k);
					// 递推公式: (k+1)P_{k+1}(x) = (2k+1)xP_k(x) - kP_{k-1}(x)
					p1 = ((static_cast<N>(2) * kn + static_cast<N>(1)) * x * p2 - kn * p3) / (kn + static_cast<N>(1));
				}

				// p1 现在是 P_n(x)，计算其导数 dp
				// 导数公式: P'_n(x) = n(xP_n - P_{n-1}) / (x^2 - 1)
				dp = static_cast<N>(n) * (x * p1 - p2) / (x * x - static_cast<N>(1));

				lastX = x;
				x = lastX - p1 / dp; // 牛顿步

				// 判定收敛 (假设 N 实现了 !=)
				if (x == lastX)
				{
					break;
				}
			}

			// 计算权重: w_i = 2 / [(1 - x^2) * (P'_n(x))^2]
			w = static_cast<N>(2) / ((static_cast<N>(1) - x * x) * dp * dp);
		}
		template <class N, class Fx, class Dfx> static N Trapezoidal(const Fx& f, const Dfx& df, N a, N b, N step, size_t n)
		{
			N h = (b - a) / static_cast<N>(n);
			N sum = (f(a) + f(b)) / static_cast<N>(2);

			for (size_t i = 1; i < n; ++i)
			{
				sum = sum + f(a + static_cast<N>(i) * h);
			}

			N integral = sum * h;

			// 导数修正项: (h^2 / 12) * (f'(a) - f'(b))
			N correction = (h * h / static_cast<N>(12)) * (df(a) - df(b));

			return integral + correction;
		}
		template <class N, class Fx, class D3Fx> static N Simpson(const Fx& f, const D3Fx& df3, N a, N b, N step, size_t n)
		{
			// 1. 确保区间数为偶数
			if (n % 2 != 0)
			{
				n++;
			}

			N h = (b - a) / static_cast<N>(n);

			// 2. 标准复合 Simpson 累加
			N sumOdd = 0.0;
			N sumEven = 0.0;

			for (size_t i = 1; i < n; ++i)
			{
				N x = a + h * i;
				if (i % 2 != 0)
				{
					sumOdd = sumOdd + f(x);
				}
				else
				{
					sumEven = sumEven + f(x);
				}
			}

			N simpson = (h / 3.0 * (f(a) + f(b)) + 4.0 * sumOdd + 2.0 * sumEven);

			// 3. 三阶导数修正 (Euler-Maclaurin 修正项)
			// 修正量 = (h^4 / 180) * (f'''(a) - f'''(b))
			N h2 = h * h;
			N h4 = h2 * h2;
			N factor = h4 / 180;
			N correction = factor * (df3(a) - df3(b));

			return simpson + correction;
		}
	};
}
