#pragma once

// ============================================================================
//  ASL/MachineLearning/MachineLearning.h
//  统计机器学习门类汇总头
//
//  目录
//  --------------------------------------------------------------------------
//    MlDataView.h        —— 内存数据表（特征矩阵 + 标签）、洗牌、
//                           TrainTestSplit / CrossValidationFold / Filter / GetColumn
//    Transforms.h        —— Fit → Transform 特征预处理：
//                           MinMaxNormalizer / MeanVarianceNormalizer /
//                           MissingValueImputer / OneHotEncoder / PolynomialFeatures
//    LinearModels.h      —— LinearRegressionModel（正规方程 / 梯度下降 + L2）、
//                           LogisticRegressionModel（批量梯度下降）
//    Pipeline.h          —— 类型安全的变换器链 + 末端估计器（EstimatorChain / sklearn Pipeline）
//    Clustering.h        —— KMeansModel（KMeans++ 初始化、空簇处理）
//    SpectralClustering.h —— SpectralClusteringModel（NJW 归一化谱聚类，
//                           非凸簇：环形/月牙形等连通结构可分）
//    Classification.h    —— KNearestNeighborsModel / GaussianNaiveBayesModel /
//                           DecisionTreeClassifier（CART + Gini）
//    Decomposition.h     —— PcaModel（幂迭代 + 紧缩，Transform / InverseTransform）
//    Metrics.h           —— 回归 / 二分类 / 聚类指标、混淆矩阵、AUC、
//                           CrossValidation::MeanScore
//    SupportVectorMachines.h —— 四种核函数、C-SVC（简化 SMO）、
//                           Pegasos 线性 SVM
//    Ensembles.h         —— 随机森林（含 OOB 评估）、AdaBoost.M1、
//                           梯度提升回归树桩
//    AnomalyDetection.h  —— z-score / LOF / 孤立森林三种异常检测
//    FeatureSelection.h  —— 方差阈值 / ANOVA F 值 / Pearson 相关筛选
//
//  与 ML.NET 的关系
//  --------------------------------------------------------------------------
//    借鉴其概念分层（IDataView / IEstimator.Fit→ITransformer.Transform /
//    Trainer.Fit / Evaluate 指标 / CrossValidate），但不造空壳 catalog：
//    这里每个类型都有真实计算，且全部是 header-only、无外部依赖的统计学习
//    算法。命名空间统一 ASL::MachineLearning，不带目录前缀层级。
//
//  数据类型约定
//  --------------------------------------------------------------------------
//    特征与标签都用 Float64：分类标签 0/1/2…，回归任意实数，聚类可填 0。
//    所有需要随机数的算法（洗牌、KMeans++、SMO、森林、孤立森林）都接受 seed，
//    结果可复现。
//    实现复杂度：正规方程 O(d³)、核 SVM O(n²) 空间、KNN 惰性 O(n·d)、
//    决策树 O(d·n² log n)、轮廓系数 O(n²·d)，适合中小规模表格数据。
// ============================================================================

#include "MlDataView.h"
#include "Transforms.h"
#include "LinearModels.h"
#include "Pipeline.h"
#include "Clustering.h"
#include "SpectralClustering.h"
#include "Classification.h"
#include "Decomposition.h"
#include "LinearDiscriminantAnalysis.h"
#include "Attention.h"
#include "TransformerBlock.h"
#include "TransformerDecoder.h"
#include "Metrics.h"
#include "SupportVectorMachines.h"
#include "Ensembles.h"
#include "AnomalyDetection.h"
#include "FeatureSelection.h"
#include "GradientOptimizers.h"
#include "BytePairEncoder.h"
#include "TokenSampler.h"
#include "LossFunctions.h"
#include "WordPieceTokenizer.h"
#include "LearningRateSchedulers.h"
#include "Bandits.h"
#include "HnswIndex.h"
#include "GaussianMixture.h"
#include "TensorPerfKernels.h"
