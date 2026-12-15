#pragma once

// ============================================================================
//  ASL/Mathematics/Mathematics.h
//  Mathematics 门类汇总头 —— 数值、统计、图论与几何
//
//  为什么单独提供
//  --------------------------------------------------------------------------
//  ASL/ASL.h 一次包含全部模块（编译期开销较大）。生产代码若只用某个门类，
//  直接包含本头即可，预处理规模与前端解析时间都显著下降。实测（clang -O2）：
//      两个全量汇总头   556078 行 / 约 12.3 秒前端
//      按需 7 个具体头  139717 行 / 约 1.9 秒前端   （约 6.6x）
//  本头只覆盖下列模块，不包含平台绑定、Drawing / Media 等可选模块。
//
//  内容
//  --------------------------------------------------------------------------
//  BigInt / BigFloat / Fourier / Matrix / Numerical / Statistics / 图算法 /
//  计算几何 / 多项式 / 时间序列等。约 38 个头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"
#include "../Collections/List.h"

#include "BigFloat.h"
#include "BigInt.h"
#include "BigIntCore.h"
#include "BoundaryValue.h"
#include "Combinatorics.h"
#include "ComputationalGeometry.h"
#include "ConsistentHash.h"
#include "Distributions.h"
#include "Dual.h"
#include "Float.h"
#include "Fourier.h"
#include "GeoSpatial.h"
#include "GraphAdvanced.h"
#include "GraphAlgorithms.h"
#include "GraphShortestPaths.h"
#include "Int128.h"
#include "Integer.h"
#include "Interpolation.h"
#include "Interval.h"
#include "IntervalSet.h"
#include "MarkovChain.h"
#include "Matrix.h"
#include "MatrixDecomposition.h"
#include "MinHash.h"
#include "MonteCarlo.h"
#include "NumberTheory.h"
#include "IntegerExpansion.h"
#include "Numerical.h"
#include "Optimization.h"
#include "Polynomial.h"
#include "Rational.h"
#include "Sampling.h"
#include "ScalarTraits.h"
#include "Series.h"
#include "Sketches.h"
#include "SparseLinearSystems.h"
#include "SpecialFunctions.h"
#include "SpecialMatrices.h"
#include "StatisticalInference.h"
#include "Statistics.h"
#include "StreamingStatistics.h"
#include "SturmLiouville.h"
#include "DdSketch.h"
#include "TimeSeries.h"
#include "RationalApproximation.h"
#include "HiddenMarkovModel.h"
#include "DistributionFitting.h"
#include "HyperLogLogSketch.h"
#include "TDigest.h"
#include "ReservoirSampler.h"
#include "SimHash.h"
#include "CountMinSketch.h"
#include "BerlekampMassey.h"
#include "IntegerLattice.h"
#include "ModularArithmetic.h"
#include "CountSketch.h"
#include "ImpartialGames.h"
#include "MatrixProfile.h"
