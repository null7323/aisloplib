#pragma once

// ============================================================================
//  ASL/Mathematics/MarkovChain.h
//  MarkovChain<T> —— 有限状态离散时间马尔可夫链
//
//  内容
//  --------------------------------------------------------------------------
//    MarkovChain<T>
//      * 构造时校验"行随机"（元素非负、每行和为 1，容差随 T 而定）；
//      * Step / Propagate        —— π·P 单步与多步转移；
//      * Stationary              —— 解 (Pᵀ − I, 末行换成全 1)π = eₙ，
//                                   得到唯一平稳分布（周期链也可解）；
//      * StationaryByIteration   —— 幂迭代，给大链/浮点用，返回迭代次数；
//      * AbsorbingStates         —— 自环概率为 1 的吸收态；
//      * ExpectedHittingTimes    —— 解 (I − Q)h = 1，得到首次到达目标的期望步数。
//
//  泛型
//  --------------------------------------------------------------------------
//  转移概率的类型由 T 决定，经 ScalarTraits 取零/一/容差，因此：
//    * MarkovChain<Rational<Int64>> 能给出**精确**的平稳分布（如 [1/2, 1/2]）
//      与精确的期望命中时间，全程无舍入；
//    * MarkovChain<BigFloat> 用高精度做长链幂迭代；
//    * MarkovChain<Float64> 是默认的工程用法。
//  需要解线性方程组的接口（Stationary / ExpectedHittingTimes）只对
//  DivisionScalar 开放；Step / Propagate / AbsorbingStates 对任何数值 T 都成立。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "Matrix.h"
#include "ScalarTraits.h"

#include <vector>

namespace ASL::Mathematics
{
    /// <summary>有限状态离散时间马尔可夫链（行随机转移矩阵）。</summary>
    /// <typeparam name="T">概率类型。</typeparam>
    template <typename T = Float64>
    class MarkovChain final
    {
        static_assert(ScalarTraits<T>::IsNumeric,
                      "MarkovChain requires a numeric probability type.");

    public:
        /// <summary>一行转移概率。</summary>
        using Row = Collections::List<T>;

    private:
        /// <summary>转移矩阵（行随机）。</summary>
        std::vector<std::vector<T>> transition_;

        /// <summary>行和与 1 的允许偏差。</summary>
        /// <returns>容差。</returns>
        [[nodiscard]] static T Tolerance()
        {
            // 精确类型容差为 0（有理数/整数不允许 0.999999 这种行和）
            if constexpr (ScalarTraits<T>::IsExact)
            {
                return ScalarTraits<T>::Zero();
            }
            else
            {
                return ScalarTraits<T>::FromDouble(1e-9);
            }
        }

        /// <summary>校验行随机性。</summary>
        /// <param name="transition">候选转移矩阵。</param>
        void Validate(const std::vector<std::vector<T>>& transition) const
        {
            const T one = ScalarTraits<T>::One();
            const T zero = ScalarTraits<T>::Zero();
            const T tolerance = Tolerance();
            const SizeType transitionSize = transition.size();
            for (SizeType row = 0; row < transitionSize; ++row)
            {
                T sum = zero;
                for (SizeType column = 0; column < transition[row].size(); ++column)
                {
                    const T& value = transition[row][column];
                    if (value < zero)
                    {
                        Runtime::ThrowHelpers::ThrowArgument(
                            "transition probabilities must be non-negative",
                            "transition");
                    }
                    sum += value;
                }
                const T deviation = ScalarTraits<T>::Abs(sum - one);
                if (deviation > tolerance)
                {
                    Runtime::ThrowHelpers::ThrowArgument(
                        "each transition row must sum to 1", "transition");
                }
            }
        }

        /// <summary>要求下标合法。</summary>
        /// <param name="state">状态下标。</param>
        void RequireState(SizeType state) const
        {
            if (state >= transition_.size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("state");
            }
        }

    public:
        /// <summary>构造空链（0 个状态）。</summary>
        MarkovChain() = default;

        /// <summary>由行随机转移矩阵构造。</summary>
        /// <param name="transition">转移矩阵，必须是非空方阵且每行和为 1。</param>
        explicit MarkovChain(const Collections::List<Row>& transition)
        {
            if (transition.Count() == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("transition");
            }
            const SizeType states = transition.Count();
            transition_.assign(states, std::vector<T>(states, ScalarTraits<T>::Zero()));
            for (SizeType row = 0; row < states; ++row)
            {
                if (transition[row].Count() != states)
                {
                    Runtime::ThrowHelpers::ThrowArgument(
                        "transition must be a square matrix", "transition");
                }
                for (SizeType column = 0; column < states; ++column)
                {
                    transition_[row][column] = transition[row][column];
                }
            }
            Validate(transition_);
        }

        /// <summary>构造"每个状态等概率转移到任意状态"的链。</summary>
        /// <param name="states">状态数（至少 1）。</param>
        /// <returns>均匀链。</returns>
        [[nodiscard]] static MarkovChain Uniform(SizeType states)
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "MarkovChain::Uniform needs a scalar closed under division.");
            if (states == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("states");
            }
            const T probability = ScalarTraits<T>::One() / ScalarTraits<T>::FromSize(states);
            Collections::List<Row> rows;
            for (SizeType row = 0; row < states; ++row)
            {
                Row values;
                for (SizeType column = 0; column < states; ++column) { values.Add(probability); }
                rows.Add(values);
            }
            return MarkovChain(rows);
        }

        /// <summary>状态数。</summary>
        /// <returns>状态数。</returns>
        [[nodiscard]] SizeType StateCount() const noexcept { return transition_.size(); }

        /// <summary>某一行转移概率的副本。</summary>
        /// <param name="state">状态下标。</param>
        /// <returns>该行概率。</returns>
        [[nodiscard]] Row RowAt(SizeType state) const
        {
            RequireState(state);
            Row result;
            for (const T& value : transition_[state]) { result.Add(value); }
            return result;
        }

        /// <summary>单步转移概率 P[i][j]。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>转移概率。</returns>
        [[nodiscard]] T TransitionAt(SizeType from, SizeType to) const
        {
            RequireState(from);
            RequireState(to);
            return transition_[from][to];
        }

        /// <summary>是否满足行随机（非负 + 行和为 1）。</summary>
        /// <returns>满足时 true。</returns>
        [[nodiscard]] bool IsStochastic() const
        {
            if (transition_.empty()) { return false; }
            try
            {
                Validate(transition_);
                return true;
            }
            catch (...)
            {
                return false;
            }
        }

        /// <summary>转成稠密矩阵（便于与 Matrix / 线性代数组合）。</summary>
        /// <returns>n×n 转移矩阵。</returns>
        [[nodiscard]] Matrix<T> ToMatrix() const
        {
            Matrix<T> result(transition_.size(), transition_.size());
            const SizeType transition_Size = transition_.size();
            for (SizeType row = 0; row < transition_Size; ++row)
            {
                for (SizeType column = 0; column < transition_.size(); ++column)
                {
                    result(row, column) = transition_[row][column];
                }
            }
            return result;
        }

        /// <summary>单步转移 π·P。</summary>
        /// <param name="distribution">当前分布，长度必须等于状态数。</param>
        /// <returns>下一步分布。</returns>
        [[nodiscard]] Row Step(const Row& distribution) const
        {
            if (distribution.Count() != transition_.size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("distribution");
            }
            const SizeType states = transition_.size();
            Row result;
            for (SizeType column = 0; column < states; ++column)
            {
                T total = ScalarTraits<T>::Zero();
                for (SizeType row = 0; row < states; ++row)
                {
                    total += distribution[row] * transition_[row][column];
                }
                result.Add(total);
            }
            return result;
        }

        /// <summary>连续转移 steps 次，返回每一步的分布（含初始分布）。</summary>
        /// <param name="initial">初始分布。</param>
        /// <param name="steps">步数。</param>
        /// <returns>长度为 steps+1 的分布序列。</returns>
        [[nodiscard]] Collections::List<Row> Propagate(const Row& initial,
                                                       SizeType steps) const
        {
            Collections::List<Row> result;
            Row current = initial;
            result.Add(current);
            for (SizeType step = 0; step < steps; ++step)
            {
                current = Step(current);
                result.Add(current);
            }
            return result;
        }

        /// <summary>
        /// 平稳分布：解 (Pᵀ − I)π = 0 且 Σπ = 1。把最后一行替换为全 1、
        /// 右端项取 eₙ 即可得到唯一解（周期链也适用）。
        /// </summary>
        /// <returns>平稳分布。</returns>
        [[nodiscard]] Row Stationary() const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "Stationary needs a scalar closed under division "
                          "(float, BigFloat, Rational or Decimal).");
            const SizeType states = transition_.size();
            if (states == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("empty Markov chain");
            }
            Matrix<T> system(states, states);
            Matrix<T> right(states, 1);
            for (SizeType row = 0; row < states; ++row)
            {
                for (SizeType column = 0; column < states; ++column)
                {
                    // Pᵀ − I
                    T value = transition_[column][row];
                    if (row == column)
                    {
                        value -= ScalarTraits<T>::One();
                    }
                    system(row, column) = value;
                }
                right(row, 0) = ScalarTraits<T>::Zero();
            }
            for (SizeType column = 0; column < states; ++column)
            {
                system(states - 1, column) = ScalarTraits<T>::One();
            }
            right(states - 1, 0) = ScalarTraits<T>::One();

            Matrix<T> solution;
            if (!system.TrySolve(right, solution))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "stationary distribution is not unique");
            }
            Row result;
            T total = ScalarTraits<T>::Zero();
            for (SizeType state = 0; state < states; ++state)
            {
                result.Add(solution(state, 0));
                total += solution(state, 0);
            }
            // 浮点消元的尾部误差：归一化回去；精确类型 total 必为 1
            if (!ScalarTraits<T>::IsZero(total) &&
                total != ScalarTraits<T>::One())
            {
                for (SizeType state = 0; state < states; ++state)
                {
                    result[state] = result[state] / total;
                }
            }
            return result;
        }

        /// <summary>
        /// 幂迭代近似平稳分布（适合状态数大、只需要浮点近似的情况）。
        /// </summary>
        /// <param name="initial">初始分布。</param>
        /// <param name="iterations">实际迭代次数输出。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="tolerance">相邻两轮的最大分量差。</param>
        /// <returns>近似平稳分布。</returns>
        [[nodiscard]] Row StationaryByIteration(const Row& initial, SizeType& iterations,
                                                SizeType maxIterations = 10000,
                                                T tolerance = ScalarTraits<T>::FromDouble(1e-12)) const
        {
            if (initial.Count() != transition_.size() || maxIterations == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("initial/maxIterations");
            }
            Row current = initial;
            iterations = 0;
            for (SizeType step = 0; step < maxIterations; ++step)
            {
                Row next = Step(current);
                T difference = ScalarTraits<T>::Zero();
                for (SizeType state = 0; state < next.Count(); ++state)
                {
                    const T delta = ScalarTraits<T>::Abs(next[state] - current[state]);
                    if (delta > difference) { difference = delta; }
                }
                current = next;
                iterations = step + 1;
                if (difference <= tolerance) { break; }
            }
            return current;
        }

        /// <summary>吸收态（自环概率恰为 1）的下标。</summary>
        /// <returns>吸收态列表。</returns>
        [[nodiscard]] Collections::List<SizeType> AbsorbingStates() const
        {
            Collections::List<SizeType> result;
            const SizeType transition_Size = transition_.size();
            for (SizeType state = 0; state < transition_Size; ++state)
            {
                if (transition_[state][state] == ScalarTraits<T>::One())
                {
                    result.Add(state);
                }
            }
            return result;
        }

        /// <summary>
        /// 期望首次命中时间：从每个状态出发首次到达 <paramref name="target"/>
        /// 的期望步数（解 (I − Q)h = 1，target 自身为 0）。
        /// 目标不可达时该分量为 +∞（浮点）或抛异常（精确类型无法表示）。
        /// </summary>
        /// <param name="target">目标状态。</param>
        /// <returns>长度为状态数的期望步数。</returns>
        [[nodiscard]] Row ExpectedHittingTimes(SizeType target) const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "ExpectedHittingTimes needs a scalar closed under division.");
            RequireState(target);
            const SizeType states = transition_.size();
            Row result;
            for (SizeType state = 0; state < states; ++state)
            {
                result.Add(ScalarTraits<T>::Zero());
            }
            if (states == 1) { return result; }

            // 把除 target 外的状态排成 0..m-1
            std::vector<SizeType> transientStates;
            for (SizeType state = 0; state < states; ++state)
            {
                if (state != target) { transientStates.push_back(state); }
            }
            const SizeType m = transientStates.size();
            Matrix<T> system(m, m);
            Matrix<T> right(m, 1);
            for (SizeType row = 0; row < m; ++row)
            {
                const SizeType from = transientStates[row];
                for (SizeType column = 0; column < m; ++column)
                {
                    const SizeType to = transientStates[column];
                    T value = ScalarTraits<T>::Zero() - transition_[from][to];
                    if (row == column) { value += ScalarTraits<T>::One(); }
                    system(row, column) = value;
                }
                right(row, 0) = ScalarTraits<T>::One();
            }
            Matrix<T> solution;
            if (!system.TrySolve(right, solution))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "hitting times are infinite or not unique");
            }
            for (SizeType row = 0; row < m; ++row)
            {
                result[transientStates[row]] = solution(row, 0);
            }
            return result;
        }
    };
}
