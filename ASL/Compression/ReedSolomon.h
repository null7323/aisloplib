#pragma once

// ============================================================================
//  ASL/Compression/ReedSolomon.h
//  GF(2^8) 上的系统化 Reed–Solomon 纠删码（缩短码，≤ 255 字节码字）
//
//  背景
//  --------------------------------------------------------------------------
//  存储与传输里常见的「少量字节被翻转/擦除」需要前向纠错：发送方附加
//  parity 字节，接收方在不知道错误位置的情况下恢复原文。Reed–Solomon 在
//  GF(2^8) 上把数据视为多项式系数，parity = data·x^p mod g(x)，其中
//      g(x) = (x + α^0)(x + α^1)…(x + α^(p-1))，α = 2，本原多项式 0x11D。
//  因此合法码字在 α^0..α^(p-1) 处的取值（ syndrome ）全为 0。
//
//  解码流程
//  --------------------------------------------------------------------------
//  1) 计算 syndrome；全 0 说明无错；
//  2) Berlekamp–Massey 求错误定位多项式 Λ(x)；
//  3) Chien 搜索找 Λ 的根，得到错误位置；
//  4) 用前 v 个 syndrome 解 Vandermonde 线性方程组，得到错误幅值；
//  5) 修正后重算 syndrome，全 0 才算成功，否则判定不可纠正。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * parity 必须是 2..64 的偶数，可纠正 ⌊parity/2⌋ 个字节错误；
//  * data.size() + parity <= 255（缩短码），超长 Encode 返回 false；
//  * Decode 的返回值表示「输入合法且流程完成」，是否纠正成功看
//    ReedSolomonResult.Success；不可纠正时 Uncorrectable = true 且 data 为空；
//  * 错误数超过纠错能力时可能被检测为不可纠正，也可能落到另一个合法码字
//    （这是任何有界距离码的固有性质），本实现只保证不越界、不谎报成功。
//
//  取舍
//  --------------------------------------------------------------------------
//  幅值求解用 O(t³) 的高斯消元而不是 Forney 公式：t ≤ 32，差异可忽略，
//  而 Vandermonde 方程与 syndrome 定义直接对应，更不容易在偏移量（b=0）
//  与下标方向上出错。GF 表为函数内静态对象，仅初始化一次。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>

namespace ASL::Compression
{
    namespace ReedSolomonDetail
    {
        /// <summary>GF(256) 的指数/对数表（本原多项式 0x11D，α = 2）。</summary>
        struct GaloisTables final
        {
            std::array<UInt8, 512> Exponential{};
            std::array<UInt8, 256> Logarithm{};

            /// <summary>构造 <c>GaloisTables</c>：按参数初始化实例。</summary>
            GaloisTables() noexcept
            {
                UInt32 value = 1;
                for (SizeType index = 0; index < 255; ++index)
                {
                    Exponential[index] = static_cast<UInt8>(value);
                    Logarithm[value] = static_cast<UInt8>(index);
                    value <<= 1;
                    if ((value & 0x100u) != 0)
                    {
                        value ^= 0x11Du;
                    }
                }
                for (SizeType index = 255; index < Exponential.size(); ++index)
                {
                    Exponential[index] = Exponential[index - 255];
                }
                Logarithm[0] = 0;  // 0 的对数未定义，查表前会先判零
            }
        };

        /// <summary>取全局 GF 表。</summary>
        inline const GaloisTables& Tables() noexcept
        {
            static const GaloisTables tables;
            return tables;
        }

        /// <summary>GF(256) 乘法。</summary>
        [[nodiscard]] inline UInt8 Multiply(UInt8 left, UInt8 right) noexcept
        {
            if (left == 0 || right == 0)
            {
                return 0;
            }
            const GaloisTables& tables = Tables();
            return tables.Exponential[static_cast<SizeType>(tables.Logarithm[left])
                                       + tables.Logarithm[right]];
        }

        /// <summary>GF(256) 乘法逆元；0 无逆元，返回 0。</summary>
        [[nodiscard]] inline UInt8 Inverse(UInt8 value) noexcept
        {
            if (value == 0)
            {
                return 0;
            }
            const GaloisTables& tables = Tables();
            return tables.Exponential[255 - tables.Logarithm[value]];
        }

        /// <summary>α^exponent，α = 2。</summary>
        [[nodiscard]] inline UInt8 Power(UInt8 base, UInt64 exponent) noexcept
        {
            if (base == 0)
            {
                return (exponent == 0) ? 1 : 0;
            }
            if (exponent == 0)
            {
                return 1;
            }
            const GaloisTables& tables = Tables();
            const UInt64 index = (static_cast<UInt64>(tables.Logarithm[base])
                                  * exponent) % 255;
            return tables.Exponential[index];
        }

        /// <summary>按降幂系数求多项式在 point 处的值（Horner）。</summary>
        [[nodiscard]] inline UInt8 Evaluate(
            const std::vector<UInt8>& coefficients, UInt8 point) noexcept
        {
            UInt8 value = 0;
            for (const UInt8 coefficient : coefficients)
            {
                value = static_cast<UInt8>(Multiply(value, point) ^ coefficient);
            }
            return value;
        }

        /// <summary>按升幂系数求多项式在 point 处的值。</summary>
        [[nodiscard]] inline UInt8 EvaluateAscending(
            const std::vector<UInt8>& coefficients, UInt8 point) noexcept
        {
            UInt8 value = 0;
            for (SizeType index = coefficients.size(); index > 0; --index)
            {
                value = static_cast<UInt8>(Multiply(value, point)
                                           ^ coefficients[index - 1]);
            }
            return value;
        }
    }  // namespace ReedSolomonDetail

    /// <summary>Reed–Solomon 解码结果。</summary>
    struct ReedSolomonResult final
    {
        /// <summary>是否成功纠正（或本来就无错）。</summary>
        bool Success = false;
        /// <summary>纠正的字节数。</summary>
        SizeType CorrectedErrors = 0;
        /// <summary>是否检测到不可纠正的错误。</summary>
        bool Uncorrectable = false;
    };

    /// <summary>系统化 Reed–Solomon 编解码器（GF(256)）。</summary>
    class ReedSolomon final
    {
    public:
        /// <summary>构造 <c>ReedSolomon</c>：按参数初始化实例。</summary>
        ReedSolomon() = default;

        /// <summary>按 parity 字节数初始化；非法参数使对象无效。</summary>
        explicit ReedSolomon(SizeType parityBytes)
        {
            static_cast<void>(Initialize(parityBytes));
        }

        /// <summary>
        /// 初始化：parity 必须是 2..64 的偶数。生成多项式
        /// g(x) = ∏(x + α^i), i = 0..parity-1。
        /// </summary>
        [[nodiscard]] bool Initialize(SizeType parityBytes)
        {
            valid_ = false;
            parity_ = 0;
            generator_.clear();
            if (parityBytes < 2 || parityBytes > 64 || (parityBytes % 2) != 0)
            {
                return false;
            }
            parity_ = parityBytes;
            generator_.assign(parity_ + 1, 0);
            generator_[0] = 1;
            SizeType degree = 0;
            for (SizeType root = 0; root < parity_; ++root)
            {
                const UInt8 alpha = ReedSolomonDetail::Power(
                    2, static_cast<UInt64>(root));
                // 乘以 (x + alpha)：系数按降幂存放，从高次向低次滚动。
                for (SizeType position = degree + 1; position > 0; --position)
                {
                    generator_[position] = static_cast<UInt8>(
                        generator_[position]
                        ^ ReedSolomonDetail::Multiply(generator_[position - 1],
                                                      alpha));
                }
                ++degree;
            }
            valid_ = true;
            return true;
        }

        /// <summary>对象是否可用。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return valid_; }

        /// <summary>parity 字节数。</summary>
        [[nodiscard]] SizeType ParityBytes() const noexcept { return parity_; }

        /// <summary>可纠正的字节错误上限（parity / 2）。</summary>
        [[nodiscard]] SizeType MaxCorrectableErrors() const noexcept
        {
            return parity_ / 2;
        }

        /// <summary>生成多项式系数（降幂，长度 parity+1，首项为 1）。</summary>
        [[nodiscard]] const std::vector<UInt8>& Generator() const noexcept
        {
            return generator_;
        }

        /// <summary>
        /// 系统化编码：输出 = data 后接 parity，长度 data.size() + parity。
        /// 超长（&gt; 255）或无效对象返回 false。
        /// </summary>
        [[nodiscard]] bool Encode(const std::vector<UInt8>& data,
                                  std::vector<UInt8>& codeword) const
        {
            codeword.clear();
            if (!valid_ || data.size() + parity_ > 255)
            {
                return false;
            }
            std::vector<UInt8> work(data);
            work.resize(data.size() + parity_, 0);
            const SizeType dataSize = data.size();
            for (SizeType index = 0; index < dataSize; ++index)
            {
                const UInt8 coefficient = work[index];
                if (coefficient == 0)
                {
                    continue;
                }
                for (SizeType position = 0; position <= parity_; ++position)
                {
                    work[index + position] = static_cast<UInt8>(
                        work[index + position]
                        ^ ReedSolomonDetail::Multiply(generator_[position],
                                                      coefficient));
                }
            }
            codeword = data;
            codeword.insert(codeword.end(),
                            work.begin() + static_cast<std::ptrdiff_t>(data.size()),
                            work.end());
            return true;
        }

        /// <summary>
        /// 解码：输入完整码字（data + parity）。返回 false 表示输入非法
        /// （空、超长、短于 parity）；否则 result.Success 表示是否恢复成功。
        /// </summary>
        [[nodiscard]] bool Decode(const std::vector<UInt8>& received,
                                  std::vector<UInt8>& data,
                                  ReedSolomonResult& result) const
        {
            result = ReedSolomonResult{};
            data.clear();
            if (!valid_ || received.empty() || received.size() > 255
                || received.size() < parity_)
            {
                return false;
            }
            const SizeType length = received.size();

            std::vector<UInt8> syndromes(parity_, 0);
            bool hasError = false;
            for (SizeType index = 0; index < parity_; ++index)
            {
                syndromes[index] = ReedSolomonDetail::Evaluate(
                    received, ReedSolomonDetail::Power(
                                  2, static_cast<UInt64>(index)));
                hasError = hasError || syndromes[index] != 0;
            }
            if (!hasError)
            {
                data.assign(received.begin(),
                            received.end()
                                - static_cast<std::ptrdiff_t>(parity_));
                result.Success = true;
                return true;
            }

            std::vector<UInt8> locator = BerlekampMassey(syndromes);
            const SizeType locatorDegree = locator.empty() ? 0 : locator.size() - 1;
            if (locatorDegree == 0 || locatorDegree > parity_ / 2)
            {
                result.Uncorrectable = true;
                return true;
            }

            // Chien 搜索：位置指数 p 对应码字下标 length-1-p。
            std::vector<SizeType> positions;
            positions.reserve(locatorDegree);
            for (SizeType exponent = 0; exponent < length; ++exponent)
            {
                const UInt8 point = ReedSolomonDetail::Power(
                    2, (255 - exponent % 255) % 255);
                if (ReedSolomonDetail::EvaluateAscending(locator, point) == 0)
                {
                    positions.push_back(exponent);
                }
            }
            if (positions.size() != locatorDegree)
            {
                result.Uncorrectable = true;
                return true;
            }

            // 用前 v 个 syndrome 解 Vandermonde 方程组求幅值。
            const SizeType count = positions.size();
            std::vector<std::vector<UInt8>> matrix(
                count, std::vector<UInt8>(count + 1, 0));
            for (SizeType row = 0; row < count; ++row)
            {
                for (SizeType column = 0; column < count; ++column)
                {
                    const UInt64 exponent =
                        (static_cast<UInt64>(positions[column]) * row) % 255;
                    matrix[row][column] = ReedSolomonDetail::Power(2, exponent);
                }
                matrix[row][count] = syndromes[row];
            }
            for (SizeType column = 0; column < count; ++column)
            {
                SizeType pivot = column;
                while (pivot < count && matrix[pivot][column] == 0)
                {
                    ++pivot;
                }
                if (pivot == count)
                {
                    result.Uncorrectable = true;
                    return true;
                }
                std::swap(matrix[pivot], matrix[column]);
                const UInt8 scale = ReedSolomonDetail::Inverse(
                    matrix[column][column]);
                for (SizeType entry = column; entry <= count; ++entry)
                {
                    matrix[column][entry] = ReedSolomonDetail::Multiply(
                        matrix[column][entry], scale);
                }
                for (SizeType row = 0; row < count; ++row)
                {
                    if (row == column || matrix[row][column] == 0)
                    {
                        continue;
                    }
                    const UInt8 factor = matrix[row][column];
                    for (SizeType entry = column; entry <= count; ++entry)
                    {
                        matrix[row][entry] = static_cast<UInt8>(
                            matrix[row][entry]
                            ^ ReedSolomonDetail::Multiply(factor,
                                                          matrix[column][entry]));
                    }
                }
            }

            std::vector<UInt8> corrected(received);
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType position = length - 1 - positions[index];
                corrected[position] = static_cast<UInt8>(
                    corrected[position] ^ matrix[index][count]);
            }

            for (SizeType index = 0; index < parity_; ++index)
            {
                if (ReedSolomonDetail::Evaluate(
                        corrected, ReedSolomonDetail::Power(
                                       2, static_cast<UInt64>(index))) != 0)
                {
                    result.Uncorrectable = true;
                    return true;
                }
            }

            data.assign(corrected.begin(),
                        corrected.end()
                            - static_cast<std::ptrdiff_t>(parity_));
            result.Success = true;
            result.CorrectedErrors = count;
            return true;
        }

    private:
        /// <summary>Berlekamp–Massey：由 syndrome 求错误定位多项式（升幂）。</summary>
        [[nodiscard]] static std::vector<UInt8> BerlekampMassey(
            const std::vector<UInt8>& syndromes)
        {
            std::vector<UInt8> current(1, 1);
            std::vector<UInt8> previous(1, 1);
            SizeType degree = 0;
            SizeType shift = 1;
            UInt8 lastDiscrepancy = 1;

            const SizeType syndromesSize = syndromes.size();
            for (SizeType step = 0; step < syndromesSize; ++step)
            {
                UInt8 discrepancy = syndromes[step];
                for (SizeType index = 1;
                     index <= degree && index < current.size(); ++index)
                {
                    discrepancy = static_cast<UInt8>(
                        discrepancy
                        ^ ReedSolomonDetail::Multiply(current[index],
                                                      syndromes[step - index]));
                }
                if (discrepancy == 0)
                {
                    ++shift;
                    continue;
                }
                const std::vector<UInt8> saved = current;
                const UInt8 coefficient = ReedSolomonDetail::Multiply(
                    discrepancy, ReedSolomonDetail::Inverse(lastDiscrepancy));
                const SizeType required = previous.size() + shift;
                if (current.size() < required)
                {
                    current.resize(required, 0);
                }
                for (SizeType index = 0; index < previous.size(); ++index)
                {
                    current[index + shift] = static_cast<UInt8>(
                        current[index + shift]
                        ^ ReedSolomonDetail::Multiply(coefficient,
                                                      previous[index]));
                }
                if (2 * degree <= step)
                {
                    degree = step + 1 - degree;
                    previous = saved;
                    lastDiscrepancy = discrepancy;
                    shift = 1;
                }
                else
                {
                    ++shift;
                }
            }

            if (current.size() < degree + 1)
            {
                current.resize(degree + 1, 0);
            }
            else
            {
                current.resize(degree + 1);
            }
            while (current.size() > 1 && current.back() == 0)
            {
                current.pop_back();
            }
            return current;
        }

        std::vector<UInt8> generator_;
        SizeType parity_ = 0;
        bool valid_ = false;
    };
}  // namespace ASL::Compression
