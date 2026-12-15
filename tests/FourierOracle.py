# -*- coding: utf-8 -*-
"""
ASL Fourier（DFT / FFT / Bluestein / 实数 FFT / 卷积 / 窗）的外部差分预言机。

用法（在项目根目录执行）::

    python tests/FourierOracle.py                # 生成 build/FourierOracleTests.cpp
    clang++ -std=c++20 -O2 -I. build/FourierOracleTests.cpp -o build/FourierOracle.exe
    ./build/FourierOracle.exe

期望值来自**纯 Python 的复数 DFT 定义式**（cmath，O(n^2)），与 C++ 的
迭代 FFT / Bluestein 实现互为独立实现，不是"自己和自己比"。

覆盖范围:
  * 长度 1..64 全覆盖 + 若干质数/2 的幂/2^k±1（1..512 采样）；
  * 复数 FFT（2 的幂走基 2，其余走 Bluestein）与 DFT 逐分量比对；
  * 实数输入的 RealFft（N/2+1 个非冗余频点）；
  * 逆变换往返误差、Parseval 能量守恒；
  * FFT 卷积与朴素卷积比对；
  * Hann / Hamming / Blackman / Blackman-Harris 窗系数；
  * double 与 float 两种标量（float 用较宽容差）。
"""

from __future__ import annotations

import cmath
import math
import os
import random
import sys

TWO_PI = 2.0 * math.pi


def dft(values):
    """直接按定义式计算 DFT：X[k] = sum x[j] * exp(-2πi jk/n)。"""
    n = len(values)
    return [sum(values[j] * cmath.exp(-1j * TWO_PI * j * k / n) for j in range(n))
            for k in range(n)]


def converge(a, b):
    return math.hypot(a.real - b.real, a.imag - b.imag)


# ---------------------------------------------------------------------------
# 用例生成
# ---------------------------------------------------------------------------
def complex_cases():
    rng = random.Random(20261105)
    lengths = list(range(1, 65))
    lengths += [67, 71, 73, 79, 83, 89, 97, 101, 127, 128, 129, 191, 256,
                257, 383, 512]
    cases = []
    for n in lengths:
        values = [complex(rng.uniform(-1, 1), rng.uniform(-1, 1)) for _ in range(n)]
        cases.append((n, values, dft(values)))
    return cases


def real_cases():
    rng = random.Random(0xF0A1)
    lengths = [2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 16, 17, 18, 30, 32, 33,
               50, 64, 100, 127, 128, 256]
    cases = []
    for n in lengths:
        values = [rng.uniform(-1, 1) for _ in range(n)]
        spectrum = dft([complex(v, 0.0) for v in values])
        cases.append((n, values, spectrum[: n // 2 + 1]))
    return cases


def convolution_cases():
    rng = random.Random(0xC0DE)
    pairs = [(3, 2), (5, 5), (8, 7), (16, 9), (17, 3), (31, 31), (64, 5), (100, 37)]
    cases = []
    for na, nb in pairs:
        a = [rng.uniform(-1, 1) for _ in range(na)]
        b = [rng.uniform(-1, 1) for _ in range(nb)]
        expected = [sum(a[i] * b[j - i] for i in range(na) if 0 <= j - i < nb)
                    for j in range(na + nb - 1)]
        cases.append((na, nb, a, b, expected))
    return cases


def window_cases():
    n = 9
    two_pi = TWO_PI
    denom = n - 1
    def cosine(a0, a1, a2):
        return [a0 - a1 * math.cos(two_pi * i / denom)
                + a2 * math.cos(2.0 * two_pi * i / denom) for i in range(n)]
    hann = cosine(0.5, 0.5, 0.0)
    hamming = cosine(0.54, 0.46, 0.0)
    blackman = cosine(0.42, 0.5, 0.08)
    blackman_harris = [
        0.35875 - 0.48829 * math.cos(two_pi * i / denom)
        + 0.14128 * math.cos(2.0 * two_pi * i / denom)
        - 0.01168 * math.cos(3.0 * two_pi * i / denom) for i in range(n)]
    return n, hann, hamming, blackman, blackman_harris


# ---------------------------------------------------------------------------
# C++ 源生成
# ---------------------------------------------------------------------------
def array(name, values):
    return 'static const double %s[] = {%s};' % (
        name, ','.join(repr(float(v)) for v in values))


def array_complex_parts(prefix, values):
    return [array(prefix + 'Re', [v.real for v in values]),
            array(prefix + 'Im', [v.imag for v in values])]


CPP = r'''// 由 tests/FourierOracle.py 生成，请勿手工编辑
#include "../ASL/Mathematics/Fourier.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace ASL;
using namespace ASL::Mathematics;

struct ComplexCase {
    int n; const double* re; const double* im;
    const double* expectedRe; const double* expectedIm;
};
struct RealCase {
    int n; const double* input;
    const double* expectedRe; const double* expectedIm;
};
struct ConvCase {
    int na; int nb; const double* a; const double* b; const double* expected;
};

__BLOBS__

/// 逐分量比较；返回最大绝对误差
template <typename T>
static double CompareComplex(const T* gotRe, const T* gotIm,
                             const double* expectedRe, const double* expectedIm, int n)
{
    double worst = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double dr = static_cast<double>(gotRe[i]) - expectedRe[i];
        const double di = static_cast<double>(gotIm[i]) - expectedIm[i];
        const double error = std::sqrt(dr * dr + di * di);
        if (error > worst) { worst = error; }
    }
    return worst;
}

/// 运行全部用例，返回 (失败数, 最大误差)
template <typename T>
static void RunAll(int& failures, double& worstError, double tolerance)
{
    // 1) 复数 FFT / Bluestein
    for (const ComplexCase& c : kComplexCases)
    {
        Collections::List<ComplexValue<T>> input(static_cast<Size>(c.n));
        for (int i = 0; i < c.n; ++i)
        {
            input[i] = ComplexValue<T>(static_cast<T>(c.re[i]), static_cast<T>(c.im[i]));
        }
        const bool powerOfTwo = (c.n & (c.n - 1)) == 0;
        const auto spectrum = powerOfTwo
            ? Fourier::Fft(input.Data(), static_cast<Size>(c.n))
            : Fourier::FftAny(input.Data(), static_cast<Size>(c.n));

        Collections::List<T> gotRe(static_cast<Size>(c.n));
        Collections::List<T> gotIm(static_cast<Size>(c.n));
        for (int i = 0; i < c.n; ++i)
        {
            gotRe[i] = spectrum[static_cast<Size>(i)].Real;
            gotIm[i] = spectrum[static_cast<Size>(i)].Imaginary;
        }
        const double error = CompareComplex(gotRe.Data(), gotIm.Data(),
                                            c.expectedRe, c.expectedIm, c.n);
        if (error > worstError) { worstError = error; }
        if (!(error <= tolerance)) { ++failures; }

        // 逆变换往返（任意长度用 InverseAny）
        const auto restored = powerOfTwo
            ? Fourier::Inverse(spectrum.Data(), static_cast<Size>(c.n))
            : Fourier::InverseAny(spectrum.Data(), static_cast<Size>(c.n));
        double roundTrip = 0.0;
        for (int i = 0; i < c.n; ++i)
        {
            const double dr = static_cast<double>(restored[static_cast<Size>(i)].Real) - c.re[i];
            const double di = static_cast<double>(restored[static_cast<Size>(i)].Imaginary) - c.im[i];
            roundTrip = std::max(roundTrip, std::sqrt(dr * dr + di * di));
        }
        if (!(roundTrip <= tolerance * 8)) { ++failures; }

        // Parseval：sum|x|^2 == (1/n) sum|X|^2
        double timeEnergy = 0.0;
        double freqEnergy = 0.0;
        for (int i = 0; i < c.n; ++i)
        {
            timeEnergy += c.re[i] * c.re[i] + c.im[i] * c.im[i];
            freqEnergy += static_cast<double>(spectrum[static_cast<Size>(i)].Real)
                            * static_cast<double>(spectrum[static_cast<Size>(i)].Real)
                        + static_cast<double>(spectrum[static_cast<Size>(i)].Imaginary)
                            * static_cast<double>(spectrum[static_cast<Size>(i)].Imaginary);
        }
        const double scale = timeEnergy > 0 ? timeEnergy : 1.0;
        if (!(std::fabs(timeEnergy - freqEnergy / c.n) <= tolerance * scale * 16)) { ++failures; }
    }

    // 2) 实数 FFT
    for (const RealCase& c : kRealCases)
    {
        Collections::List<T> input(static_cast<Size>(c.n));
        for (int i = 0; i < c.n; ++i) { input[i] = static_cast<T>(c.input[i]); }
        const auto spectrum = Fourier::RealFft(input.Data(), static_cast<Size>(c.n));
        const int bins = c.n / 2 + 1;
        if (spectrum.Count() != static_cast<Size>(bins)) { ++failures; continue; }
        Collections::List<T> gotRe(static_cast<Size>(bins));
        Collections::List<T> gotIm(static_cast<Size>(bins));
        for (int i = 0; i < bins; ++i)
        {
            gotRe[i] = spectrum[static_cast<Size>(i)].Real;
            gotIm[i] = spectrum[static_cast<Size>(i)].Imaginary;
        }
        const double error = CompareComplex(gotRe.Data(), gotIm.Data(),
                                            c.expectedRe, c.expectedIm, bins);
        if (error > worstError) { worstError = error; }
        if (!(error <= tolerance)) { ++failures; }
    }

    // 3) FFT 卷积
    for (const ConvCase& c : kConvCases)
    {
        Collections::List<T> a(static_cast<Size>(c.na));
        Collections::List<T> b(static_cast<Size>(c.nb));
        for (int i = 0; i < c.na; ++i) { a[i] = static_cast<T>(c.a[i]); }
        for (int i = 0; i < c.nb; ++i) { b[i] = static_cast<T>(c.b[i]); }
        const auto result = Fourier::Convolve(a.Data(), static_cast<Size>(c.na),
                                              b.Data(), static_cast<Size>(c.nb));
        const int expectedLength = c.na + c.nb - 1;
        if (result.Count() != static_cast<Size>(expectedLength)) { ++failures; continue; }
        double error = 0.0;
        for (int i = 0; i < expectedLength; ++i)
        {
            error = std::max(error,
                             std::fabs(static_cast<double>(result[static_cast<Size>(i)]) - c.expected[i]));
        }
        if (error > worstError) { worstError = error; }
        if (!(error <= tolerance * 4)) { ++failures; }
    }

    // 4) 窗函数
    {
        const auto hann = Fourier::HannWindow<T>(static_cast<Size>(kWindowN));
        const auto hamming = Fourier::HammingWindow<T>(static_cast<Size>(kWindowN));
        const auto blackman = Fourier::BlackmanWindow<T>(static_cast<Size>(kWindowN));
        const auto bh = Fourier::BlackmanHarrisWindow<T>(static_cast<Size>(kWindowN));
        for (int i = 0; i < kWindowN; ++i)
        {
            const Size index = static_cast<Size>(i);
            if (std::fabs(static_cast<double>(hann[index]) - kHann[i]) > tolerance) { ++failures; }
            if (std::fabs(static_cast<double>(hamming[index]) - kHamming[i]) > tolerance) { ++failures; }
            if (std::fabs(static_cast<double>(blackman[index]) - kBlackman[i]) > tolerance) { ++failures; }
            if (std::fabs(static_cast<double>(bh[index]) - kBlackmanHarris[i]) > tolerance) { ++failures; }
        }
    }

    // 5) FftPlan 复用结果与一次性调用一致
    {
        FftPlan<T> plan(64);
        Collections::List<ComplexValue<T>> data(64);
        for (Size i = 0; i < 64; ++i)
        {
            data[i] = ComplexValue<T>(std::cos(static_cast<T>(i) * static_cast<T>(0.37)),
                                      std::sin(static_cast<T>(i) * static_cast<T>(0.11)));
        }
        Collections::List<ComplexValue<T>> copy(64);
        for (Size i = 0; i < 64; ++i) { copy[i] = data[i]; }
        plan.Forward(data.Data());
        const auto reference = Fourier::Fft(copy.Data(), 64);
        double error = 0.0;
        for (Size i = 0; i < 64; ++i)
        {
            error = std::max(error, std::fabs(static_cast<double>(data[i].Real)
                                              - static_cast<double>(reference[i].Real)));
            error = std::max(error, std::fabs(static_cast<double>(data[i].Imaginary)
                                              - static_cast<double>(reference[i].Imaginary)));
        }
        if (error > worstError) { worstError = error; }
        if (!(error <= tolerance)) { ++failures; }
    }
}

int main()
{
    int failures = 0;
    double worstError = 0.0;
    RunAll<double>(failures, worstError, 1e-9);
    const double doubleWorst = worstError;
    worstError = 0.0;
    RunAll<float>(failures, worstError, 2e-4);

    std::printf("FourierOracle: complex=%d real=%d conv=%d windows=%d\n",
                (int)(sizeof(kComplexCases) / sizeof(kComplexCases[0])),
                (int)(sizeof(kRealCases) / sizeof(kRealCases[0])),
                (int)(sizeof(kConvCases) / sizeof(kConvCases[0])), kWindowN);
    std::printf("worst double error=%.3e, worst float error=%.3e, failures=%d\n",
                doubleWorst, worstError, failures);
    return failures ? 1 : 0;
}
'''


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.dirname(here)
    output = os.path.join(root, 'build', 'FourierOracleTests.cpp')

    complex_cases_list = complex_cases()
    real_list = real_cases()
    conv_list = convolution_cases()
    window_n, hann, hamming, blackman, blackman_harris = window_cases()

    blobs = []
    rows = []
    for index, (n, values, expected) in enumerate(complex_cases_list):
        blobs.extend(array_complex_parts('kC%dIn' % index, values))
        blobs.extend(array_complex_parts('kC%dOut' % index, expected))
        rows.append('    { %d, kC%dInRe, kC%dInIm, kC%dOutRe, kC%dOutIm },'
                    % (n, index, index, index, index))
    blobs.append('static const ComplexCase kComplexCases[] = {\n' + '\n'.join(rows) + '\n};')

    rows = []
    for index, (n, values, expected) in enumerate(real_list):
        blobs.append(array('kR%dIn' % index, values))
        blobs.extend(array_complex_parts('kR%dOut' % index, expected))
        rows.append('    { %d, kR%dIn, kR%dOutRe, kR%dOutIm },' % (n, index, index, index))
    blobs.append('static const RealCase kRealCases[] = {\n' + '\n'.join(rows) + '\n};')

    rows = []
    for index, (na, nb, a, b, expected) in enumerate(conv_list):
        blobs.append(array('kA%d' % index, a))
        blobs.append(array('kB%d' % index, b))
        blobs.append(array('kConv%d' % index, expected))
        rows.append('    { %d, %d, kA%d, kB%d, kConv%d },' % (na, nb, index, index, index))
    blobs.append('static const ConvCase kConvCases[] = {\n' + '\n'.join(rows) + '\n};')

    blobs.append('static const int kWindowN = %d;' % window_n)
    for name, values in [('kHann', hann), ('kHamming', hamming),
                         ('kBlackman', blackman), ('kBlackmanHarris', blackman_harris)]:
        blobs.append(array(name, values))

    source = CPP.replace('__BLOBS__', '\n'.join(blobs))
    with open(output, 'w', encoding='utf-8') as stream:
        stream.write(source)

    print('generated complex=%d real=%d conv=%d window=%d -> %s'
          % (len(complex_cases_list), len(real_list), len(conv_list), window_n, output))
    print('compile: clang++ -std=c++20 -O2 -I. build/FourierOracleTests.cpp '
          '-o build/FourierOracle.exe')
    print('run:     ./build/FourierOracle.exe')
    return 0


if __name__ == '__main__':
    sys.exit(main())
