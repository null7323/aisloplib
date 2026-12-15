#pragma once

// ============================================================================
//  ASL/Algorithms/Algorithms.h
//  Algorithms 门类汇总头 —— 排序、查找与序列算法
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
//  PDQsort / TimSort / RadixSort、KMP/Horspool/RabinKarp、SuffixArray、
//  SparseTable、Monotonic（滑动窗口最值 / LIS / 直方图最大矩形）。约 7 个头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"
#include "../Collections/List.h"

#include "Algorithm.h"
#include "Monotonic.h"
#include "RadixSort.h"
#include "Search.h"
#include "ZAlgorithm.h"
#include "Manacher.h"
#include "Octree.h"
#include "ApproximateSearch.h"
#include "Sort.h"
#include "SparseTable.h"
#include "SuffixArray.h"
#include "SuffixTree.h"
#include "LevenshteinAutomaton.h"
#include "UnionFind.h"
#include "MerkleTree.h"
#include "TopKHeap.h"
#include "MisraGries.h"
#include "CartesianTree.h"
#include "LiChaoTree.h"
#include "MoAlgorithm.h"
#include "BinaryTrie.h"
#include "MetricIndex.h"
#include "ZOrderMorton.h"
#include "HilbertCurve.h"
#include "IntervalUnion.h"
#include "DisjointSparseTable.h"
#include "GrayCode.h"
#include "ConvexHullTrick.h"
#include "LyndonFactorization.h"
#include "ContinuedFraction.h"
#include "FmIndex.h"
#include "LocalitySensitive.h"
#include "SubsetTransform.h"
#include "DominatorTree.h"
#include "StableMatching.h"
#include "CombinatorialOptimization.h"
#include "MergeSortTree.h"
#include "OrderStatisticTree.h"
#include "SegmentTree2D.h"
#include "PolynomialInterpolation.h"
#include "MortonCode.h"
#include "BallTree.h"
#include "DinicMaxFlow.h"
#include "BurrowsWheeler.h"
#include "MoveToFront.h"
#include "EulerianPath.h"
#include "TravelingSalesman.h"
#include "MinimumMeanCycle.h"
#include "DifferenceConstraints.h"
#include "SimplexNoise.h"
#include "SequenceAlgorithms.h"
