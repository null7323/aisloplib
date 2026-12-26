#pragma once

// ============================================================================
//  ASL/SignalProcessing/SignalProcessing.h
//  信号处理门类汇总头
//
//  与 Mathematics 的分工
//  --------------------------------------------------------------------------
//    Mathematics/Fourier.h    —— 通用复数 FFT / DFT（数学变换本身）；
//    Mathematics/TimeSeries.h —— 统计意义上的时序预测与分解；
//    本门类                   —— 面向「信号」的工程链路：加窗 → 滤波 →
//                                重采样 → 谱分析 / 小波变换。
//
//  内容
//  --------------------------------------------------------------------------
//    * Windows.h     —— Hann / Hamming / Blackman / Blackman-Harris /
//                       FlatTop / Bartlett / Kaiser / Gaussian / 矩形窗
//    * Filters.h     —— 加窗 sinc FIR 设计、卷积、滑动均值、中值滤波、
//                       RBJ 双二阶 IIR（低通/高通/带通/陷波/峰值均衡）
//    * Resampling.h  —— 最近邻 / 线性 / Catmull-Rom 重采样与采样率转换
//    * Transforms.h  —— Goertzel、正交 DCT-II/III、幅度谱、STFT、
//                       正交 Haar 单层 / 多层小波与逆变换
//    * WaveletDenoising.h —— VisuShrink 小波阈值去噪（软/硬阈值 + MAD 噪声估计）
// ============================================================================

#include "Filters.h"
#include "Resampling.h"
#include "Transforms.h"
#include "Windows.h"
#include "DaubechiesWavelet.h"
#include "WaveletDenoising.h"
#include "WaveletPacket.h"
#include "DspPerfKernels.h"
