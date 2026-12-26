# ASL API 参考 · MachineLearning

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 30 |
| 类型 / 别名 | 83 |
| 方法 / 函数 | 291 |
| 字段 | 106 |
| 枚举值 | 31 |
| 符号总数 | 511 |
| 已文档化 | 511 |

## 头文件

- `ASL/MachineLearning/AnomalyDetection.h`
- `ASL/MachineLearning/Attention.h`
- `ASL/MachineLearning/Bandits.h`
- `ASL/MachineLearning/BytePairEncoder.h`
- `ASL/MachineLearning/Classification.h`
- `ASL/MachineLearning/Clustering.h`
- `ASL/MachineLearning/DbScan.h`
- `ASL/MachineLearning/Decomposition.h`
- `ASL/MachineLearning/Ensembles.h`
- `ASL/MachineLearning/FeatureSelection.h`
- `ASL/MachineLearning/GaussianMixture.h`
- `ASL/MachineLearning/GradientOptimizers.h`
- `ASL/MachineLearning/HnswIndex.h`
- `ASL/MachineLearning/LearningRateSchedulers.h`
- `ASL/MachineLearning/LinearDiscriminantAnalysis.h`
- `ASL/MachineLearning/LinearModels.h`
- `ASL/MachineLearning/LossFunctions.h`
- `ASL/MachineLearning/MachineLearning.h`
- `ASL/MachineLearning/Metrics.h`
- `ASL/MachineLearning/MlDataView.h`
- `ASL/MachineLearning/NeuralNetwork.h`
- `ASL/MachineLearning/Pipeline.h`
- `ASL/MachineLearning/SpectralClustering.h`
- `ASL/MachineLearning/SupportVectorMachines.h`
- `ASL/MachineLearning/TensorPerfKernels.h`
- `ASL/MachineLearning/TokenSampler.h`
- `ASL/MachineLearning/TransformerBlock.h`
- `ASL/MachineLearning/TransformerDecoder.h`
- `ASL/MachineLearning/Transforms.h`
- `ASL/MachineLearning/WordPieceTokenizer.h`

## ASL/MachineLearning/AnomalyDetection.h

#### `SquaredDistance`（方法）

```cpp
inline Float64 SquaredDistance(const MlDataView::Row& first, const MlDataView::Row& second) noexcept
```

平方欧氏距离。

- 参数 `first`：向量 A。
- 参数 `second`：向量 B。
- 返回：距离平方。
#### `RequireRow`（方法）

```cpp
inline void RequireRow(const MlDataView::Row& row, SizeType dimension, bool fitted, const char* typeName)
```

校验维度一致性。

- 参数 `row`：待检查行。
- 参数 `dimension`：期望维度。
- 参数 `fitted`：是否已训练。
- 参数 `typeName`：类型名。
#### `ZScoreOptions`（类型）

```cpp
struct ZScoreOptions {
```

z-score 检测器参数。

#### `ZScoreOptions::Threshold`（字段）

```cpp
Float64 Threshold = 3.0
```

判定异常的绝对 z 值阈值。

#### `ZScoreAnomalyDetector`（类型）

```cpp
class ZScoreAnomalyDetector final {
```

逐特征 z-score 异常检测器。

#### `ZScoreAnomalyDetector::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const ZScoreOptions& options = ZScoreOptions())
```

拟合各特征的均值与总体标准差。

- 参数 `data`：训练数据（标签被忽略）。
- 参数 `options`：参数。
#### `ZScoreAnomalyDetector::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `ZScoreAnomalyDetector::Mean`（方法）

```cpp
const MlDataView::Row& Mean() const noexcept
```

各特征均值。

- 返回：均值向量。
#### `ZScoreAnomalyDetector::StandardDeviation`（方法）

```cpp
const MlDataView::Row& StandardDeviation() const noexcept
```

各特征标准差。

- 返回：标准差向量。
#### `ZScoreAnomalyDetector::Threshold`（方法）

```cpp
Float64 Threshold() const noexcept
```

当前异常阈值。

- 返回：阈值。
#### `ZScoreAnomalyDetector::Score`（方法）

```cpp
Float64 Score(const MlDataView::Row& row) const
```

异常分数：各特征绝对 z 值的最大值。

- 参数 `row`：特征向量。
- 返回：越大越异常。
#### `ZScoreAnomalyDetector::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

按当前阈值判定 1=异常 / 0=正常。

- 参数 `row`：特征向量。
- 返回：1 或 0。
#### `LofOptions`（类型）

```cpp
struct LofOptions {
```

LOF 参数。

#### `LofOptions::Neighbors`（字段）

```cpp
SizeType Neighbors = 5
```

近邻数 k，自动夹到 [1, n-1]。

#### `LocalOutlierFactor`（类型）

```cpp
class LocalOutlierFactor final {
```

局部离群因子（Local Outlier Factor）检测器。

#### `LocalOutlierFactor::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const LofOptions& options = LofOptions())
```

拟合训练集的距离、密度与 LOF。

- 参数 `data`：训练数据（标签被忽略）。
- 参数 `options`：参数。
#### `LocalOutlierFactor::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `LocalOutlierFactor::NeighborCount`（方法）

```cpp
SizeType NeighborCount() const noexcept
```

实际近邻数。

- 返回：k。
#### `LocalOutlierFactor::Count`（方法）

```cpp
SizeType Count() const noexcept
```

训练样本数。

- 返回：样本数。
#### `LocalOutlierFactor::TrainingScore`（方法）

```cpp
Float64 TrainingScore(SizeType index) const
```

训练集中某点的 LOF。

- 参数 `index`：样本下标。
- 返回：LOF 分数。
#### `LocalOutlierFactor::TrainingScores`（方法）

```cpp
MlDataView::Row TrainingScores() const
```

训练集 LOF 分数向量。

- 返回：分数向量。
#### `LocalOutlierFactor::Score`（方法）

```cpp
Float64 Score(const MlDataView::Row& row) const
```

新样本相对训练集的 LOF 分数。

- 参数 `row`：特征向量。
- 返回：越大越异常。
#### `LocalOutlierFactor::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row, Float64 threshold = 1.5) const
```

按阈值判定 1=异常 / 0=正常。

- 参数 `row`：特征向量。
- 参数 `threshold`：LOF 阈值。
- 返回：1 或 0。
#### `IsolationForestOptions`（类型）

```cpp
struct IsolationForestOptions {
```

孤立森林参数。

#### `IsolationForestOptions::TreeCount`（字段）

```cpp
SizeType TreeCount = 32
```

树的数量。

#### `IsolationForestOptions::SampleSize`（字段）

```cpp
SizeType SampleSize
```

每棵树的子采样大小，0 表示全量。

#### `IsolationForestOptions::MaxDepth`（字段）

```cpp
SizeType MaxDepth
```

最大树深，0 表示 ceil(log2(SampleSize))。

#### `IsolationForestOptions::Seed`（字段）

```cpp
UInt32 Seed = 42
```

随机种子。

#### `IsolationForest`（类型）

```cpp
class IsolationForest final {
```

孤立森林异常检测器。

#### `IsolationForest::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const IsolationForestOptions& options = IsolationForestOptions())
```

训练孤立森林。

- 参数 `data`：训练数据（标签被忽略）。
- 参数 `options`：参数。
#### `IsolationForest::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `IsolationForest::TreeCount`（方法）

```cpp
SizeType TreeCount() const noexcept
```

树的数量。

- 返回：树数。
#### `IsolationForest::SampleSize`（方法）

```cpp
SizeType SampleSize() const noexcept
```

子采样大小。

- 返回：每棵树的样本数。
#### `IsolationForest::AveragePathLength`（方法）

```cpp
Float64 AveragePathLength(const MlDataView::Row& row) const
```

森林平均路径长度。

- 参数 `row`：特征向量。
- 返回：平均路径长度。
#### `IsolationForest::Score`（方法）

```cpp
Float64 Score(const MlDataView::Row& row) const
```

异常分数 2^(-E[h] / c(psi))，越接近 1 越异常。

- 参数 `row`：特征向量。
- 返回：(0,1) 分数。
#### `IsolationForest::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row, Float64 threshold = 0.6) const
```

按阈值判定 1=异常 / 0=正常。

- 参数 `row`：特征向量。
- 参数 `threshold`：异常分数阈值。
- 返回：1 或 0。
## ASL/MachineLearning/Attention.h

#### `Attention`（类型）

```cpp
class Attention final {
```

Transformer 注意力机制：缩放点积注意力、因果（掩码）版本与多头注意力。 所有方法均为无状态静态方法，输出形状与元素值完全由输入决定。

#### `Attention::ScaledDotProduct`（方法）

```cpp
static Mathematics::Matrix<Float64> ScaledDotProduct( const Mathematics::Matrix<Float64>& Q, const Mathematics::Matrix<Float64>& K, const Mathematics::Matrix<Float64>& V)
```

缩放点积注意力：Attention(Q,K,V) = softmax(QK^T / sqrt(d_k)) V。

- 参数 `Q`：查询矩阵 [n,dK]。
- 参数 `K`：键矩阵 [m,dK]。
- 参数 `V`：值矩阵 [m,dV]。
- 返回：注意力输出 [n,dV]；输入非法时为空矩阵。
- 说明：Q: [n,dK]，K: [m,dK]，V: [m,dV]，输出 [n,dV]。 缩放因子 sqrt(d_k) 依据 Vaswani 2017 §3.2；softmax 按行做且先减行最大值。 维度不匹配时返回空矩阵。
#### `Attention::CausalScaledDotProduct`（方法）

```cpp
static Mathematics::Matrix<Float64> CausalScaledDotProduct( const Mathematics::Matrix<Float64>& Q, const Mathematics::Matrix<Float64>& K, const Mathematics::Matrix<Float64>& V)
```

带因果掩码的缩放点积注意力（自回归）：位置 i 只能看 <= i 的位置。

- 参数 `Q`：查询矩阵 [n,dK]。
- 参数 `K`：键矩阵 [m,dK]。
- 参数 `V`：值矩阵 [m,dV]。
- 返回：因果注意力输出 [n,dV]；输入非法时为空矩阵。
- 说明：掩码通过把 j > i 的分数置为 -1e30 实现（见类级注释第 3 条）。 该定义直接按"列下标 > 行下标"施加，对 n == m 的自注意力即为标准因果掩码； 当 n != m 时仍按同一规则屏蔽，便于调用方自行对齐。 维度不匹配时返回空矩阵。
#### `Attention::ScaledDotProductInto`（方法）

```cpp
static bool ScaledDotProductInto( const Mathematics::Matrix<Float64>& Q, const Mathematics::Matrix<Float64>& K, const Mathematics::Matrix<Float64>& V, Float64* output, Float64* scores, SizeType scoreFloats)
```

零分配缩放点积注意力：输出与分数缓冲由调用方提供。

- 返回：维度合法且缓冲足够时返回 true，否则 false 且不写输出。
- 说明：ScaledDotProduct 每次调用分配 n×m 的 scores 与 n×dV 的输出；批量推理 时这两次分配会占相当比例。本重载把两者都交给调用方，内部只做计算。 分数缓冲需 n×m 个 Float64（用 RequiredScoreScratch 查询）。 点积用 4 路部分和累加，打破单累加器的依赖链。
#### `Attention::RequiredScoreScratch`（方法）

```cpp
static constexpr SizeType RequiredScoreScratch(SizeType queries, SizeType keys) noexcept
```

ScaledDotProductInto 所需的分数缓冲元素数（n×m）。

#### `Attention::MultiHead`（类型）

```cpp
struct MultiHead final {
```

多头注意力的配置（Vaswani 2017 §3.2.2）。

#### `Attention::MultiHead::Heads`（字段）

```cpp
UInt32 Heads = 8
```

头数 h，默认 8（原文 base 模型取值）。

#### `Attention::MultiHead::ModelDim`（字段）

```cpp
UInt32 ModelDim = 64
```

模型维度 d_model，默认 64；必须能被 Heads 整除。

#### `Attention::MultiHead::HeadDim`（方法）

```cpp
constexpr UInt32 HeadDim() const noexcept
```

每头维度 d_k = d_v = d_model / h。

- 返回：每头维度；调用方应先保证 Heads != 0。
#### `Attention::MultiHeadAttention`（方法）

```cpp
static Mathematics::Matrix<Float64> MultiHeadAttention( const Mathematics::Matrix<Float64>& X, const MultiHead& config, UInt32 seed = 42)
```

多头注意力：X[n,d_model] 经 W^Q/W^K/W^V 投影，按头切开分别做注意力， 拼接后经 W^O 投影，返回 [n,ModelDim]。

- 参数 `X`：输入序列 [n,ModelDim]。
- 参数 `config`：多头配置。
- 参数 `seed`：确定性 PRNG 种子。
- 返回：多头注意力输出 [n,ModelDim]；配置非法时为空矩阵。
- 说明：权重均为 [ModelDim,ModelDim]，由 std::mt19937_64(seed) 与 std::normal_distribution(0, 0.02) 按 W^Q、W^K、W^V、W^O 顺序确定性生成， 因此相同 seed 逐元素一致。小标准差符合常见 Transformer 初始化实践， 避免初始点积过大把 softmax 推入饱和区。 非法配置（Heads == 0、ModelDim % Heads != 0、HeadDim == 0、 X 列数 != ModelDim、空矩阵）返回空矩阵。
## ASL/MachineLearning/Bandits.h

#### `BanditPolicy`（类型）

```cpp
enum class BanditPolicy : UInt8 {
```

老虎机策略。

#### `EpsilonGreedy`（枚举值）

```cpp
EpsilonGreedy = 0
```

枚举值 `EpsilonGreedy`。

#### `Ucb1`（枚举值）

```cpp
Ucb1 = 1
```

枚举值 `Ucb1`。

#### `ThompsonSampling`（枚举值）

```cpp
ThompsonSampling = 2
```

枚举值 `ThompsonSampling`。

#### `BanditOptions`（类型）

```cpp
struct BanditOptions final {
```

策略参数。

#### `BanditOptions::Epsilon`（字段）

```cpp
Float64 Epsilon = 0.1
```

ε-greedy 的探索概率（0..1）。

#### `BanditOptions::ExplorationConstant`（字段）

```cpp
Float64 ExplorationConstant = 1.4142135623730951
```

UCB1 的探索系数。

#### `BanditArmStatistics`（类型）

```cpp
struct BanditArmStatistics final {
```

单臂统计。

#### `BanditArmStatistics::Pulls`（字段）

```cpp
SizeType Pulls
```

被选择的次数。

#### `BanditArmStatistics::TotalReward`（字段）

```cpp
Float64 TotalReward = 0.0
```

累计奖励。

#### `BanditArmStatistics::Mean`（方法）

```cpp
Float64 Mean() const noexcept
```

经验均值（未拉过为 0）。

#### `MultiArmedBandit`（类型）

```cpp
class MultiArmedBandit final {
```

多臂老虎机智能体。

#### `MultiArmedBandit::MultiArmedBandit`（方法）

```cpp
MultiArmedBandit(SizeType armCount, BanditPolicy policy, BanditOptions options = BanditOptions{}, UInt64 seed = 0x9E3779B97F4A7C15ull) : policy_(policy), options_(options), random_(seed)
```

构造；armCount 为 0 时对象仍可安全调用。

#### `MultiArmedBandit::ArmCount`（方法）

```cpp
SizeType ArmCount() const noexcept
```

臂数。

#### `MultiArmedBandit::TotalPulls`（方法）

```cpp
SizeType TotalPulls() const noexcept
```

总拉杆数。

#### `MultiArmedBandit::Policy`（方法）

```cpp
BanditPolicy Policy() const noexcept
```

策略。

#### `MultiArmedBandit::Statistics`（方法）

```cpp
BanditArmStatistics Statistics(SizeType arm) const
```

单臂统计；越界返回空统计的引用安全副本。

#### `MultiArmedBandit::SelectArm`（方法）

```cpp
SizeType SelectArm()
```

选择下一个臂。

#### `MultiArmedBandit::Update`（方法）

```cpp
void Update(SizeType arm, Float64 reward) noexcept
```

更新被选臂的统计；非法奖励被忽略。

#### `MultiArmedBandit::Statistics`（方法）

```cpp
const std::vector<BanditArmStatistics>& Statistics() const noexcept
```

全部单臂统计。

## ASL/MachineLearning/BytePairEncoder.h

#### `BytePairEncoder`（类型）

```cpp
class BytePairEncoder final {
```

字节级 BPE 编解码器。

#### `BytePairEncoder::BytePairEncoder`（方法）

```cpp
BytePairEncoder()
```

构造 `BytePairEncoder`：按参数初始化实例。

#### `BytePairEncoder::Train`（方法）

```cpp
static BytePairEncoder Train( const std::vector<std::vector<UInt32>>& corpus, UInt32 mergeCount)
```

从语料学习合并规则。

- 参数 `corpus`：语料（每项是一串字节/已有 token）。
- 参数 `mergeCount`：目标合并数。
- 返回：训练好的编码器。
#### `BytePairEncoder::MergeCount`（方法）

```cpp
UInt32 MergeCount() const noexcept
```

合并规则数。

#### `BytePairEncoder::VocabularySize`（方法）

```cpp
UInt32 VocabularySize() const noexcept
```

词表大小（256 + 合并数）。

#### `BytePairEncoder::Encode`（方法）

```cpp
std::vector<UInt32> Encode( const std::vector<UInt32>& symbols) const
```

编码一串 token。

- 参数 `symbols`：输入 token。
- 返回：合并后的 token。
#### `BytePairEncoder::Encode`（方法）

```cpp
std::vector<UInt32> Encode(StringView text) const
```

编码一段文本（按字节）。

#### `BytePairEncoder::DecodeToSymbols`（方法）

```cpp
std::vector<UInt32> DecodeToSymbols( const std::vector<UInt32>& ids) const
```

把 token 展开成字节。

- 参数 `ids`：token。
- 返回：字节序列；未知 ID 被跳过。
#### `BytePairEncoder::Decode`（方法）

```cpp
String Decode(const std::vector<UInt32>& ids) const
```

解码为字节串。

- 参数 `ids`：token。
- 返回：原始字节（可含 NUL）。
## ASL/MachineLearning/Classification.h

#### `KNearestNeighborsModel`（类型）

```cpp
class KNearestNeighborsModel final {
```

K 近邻分类器。

#### `KNearestNeighborsModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data)
```

保存训练样本。

- 参数 `data`：训练数据。
#### `KNearestNeighborsModel::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row, SizeType neighbors = 3) const
```

多数投票预测标签。

- 参数 `row`：待预测样本。
- 参数 `neighbors`：近邻数，夹到 [1, 训练样本数]。
- 返回：预测标签。
#### `GaussianNaiveBayesModel`（类型）

```cpp
class GaussianNaiveBayesModel final {
```

高斯朴素贝叶斯分类器。

#### `GaussianNaiveBayesModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data)
```

拟合每类的高斯参数与先验。

- 参数 `data`：训练数据。
#### `GaussianNaiveBayesModel::ClassCount`（方法）

```cpp
SizeType ClassCount() const noexcept
```

类别数量。

- 返回：类数。
#### `GaussianNaiveBayesModel::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

预测类别。

- 参数 `row`：特征向量。
- 返回：类别标签。
#### `DecisionTreeOptions`（类型）

```cpp
struct DecisionTreeOptions {
```

决策树参数。

#### `DecisionTreeOptions::MaxDepth`（字段）

```cpp
SizeType MaxDepth = 4
```

最大深度（根节点为 0）。

#### `DecisionTreeOptions::MinSamplesSplit`（字段）

```cpp
SizeType MinSamplesSplit = 2
```

节点至少多少样本才继续分裂。

#### `DecisionTreeClassifier`（类型）

```cpp
class DecisionTreeClassifier final {
```

CART 分类树（Gini 不纯度）。

#### `DecisionTreeClassifier::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const DecisionTreeOptions& options = DecisionTreeOptions())
```

训练 CART 分类树。

- 参数 `data`：训练数据。
- 参数 `options`：参数。
#### `DecisionTreeClassifier::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

预测类别。

- 参数 `row`：特征向量。
- 返回：类别标签。
#### `DecisionTreeClassifier::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

节点总数。

- 返回：节点数。
#### `DecisionTreeClassifier::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

树的最大深度。

- 返回：深度。
## ASL/MachineLearning/Clustering.h

#### `KMeansOptions`（类型）

```cpp
struct KMeansOptions {
```

KMeans 训练参数。

#### `KMeansOptions::ClusterCount`（字段）

```cpp
SizeType ClusterCount = 3
```

簇数（会被夹到 [1, 样本数]）。

#### `KMeansOptions::MaxIterations`（字段）

```cpp
SizeType MaxIterations = 100
```

最大迭代轮数。

#### `KMeansOptions::Seed`（字段）

```cpp
UInt32 Seed = 42
```

随机种子。

#### `KMeansOptions::UseKMeansPlusPlus`（字段）

```cpp
bool UseKMeansPlusPlus = true
```

为 true 用 KMeans++ 初始化，否则均匀随机挑样本。

#### `KMeansModel`（类型）

```cpp
class KMeansModel final {
```

K 均值聚类模型。

#### `KMeansModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const KMeansOptions& options = KMeansOptions())
```

训练 KMeans。

- 参数 `data`：数据表（标签被忽略）。
- 参数 `options`：训练参数。
#### `KMeansModel::ClusterCount`（方法）

```cpp
SizeType ClusterCount() const noexcept
```

簇数。

- 返回：簇数。
#### `KMeansModel::Centroids`（方法）

```cpp
const Collections::List<MlDataView::Row>& Centroids() const noexcept
```

簇中心。

- 返回：中心列表。
#### `KMeansModel::Labels`（方法）

```cpp
const Collections::List<SizeType>& Labels() const noexcept
```

训练样本的簇编号。

- 返回：编号列表。
#### `KMeansModel::Inertia`（方法）

```cpp
Float64 Inertia() const noexcept
```

簇内平方和。

- 返回：inertia。
#### `KMeansModel::Iterations`（方法）

```cpp
SizeType Iterations() const noexcept
```

实际迭代轮数。

- 返回：轮数。
#### `KMeansModel::Predict`（方法）

```cpp
SizeType Predict(const MlDataView::Row& row) const
```

为新样本分配最近簇。

- 参数 `row`：特征向量。
- 返回：簇编号。
## ASL/MachineLearning/DbScan.h

#### `DbScanOptions`（类型）

```cpp
struct DbScanOptions {
```

DBSCAN 参数。

#### `DbScanOptions::Epsilon`（字段）

```cpp
Float64 Epsilon = 1.0
```

邻域半径（欧氏距离）。

#### `DbScanOptions::MinPoints`（字段）

```cpp
SizeType MinPoints = 5
```

核心点阈值（邻域内样本数下限，**含自身**）。

#### `DbScanModel`（类型）

```cpp
class DbScanModel final {
```

DBSCAN 聚类模型。

#### `DbScanModel::DbScanModel`（方法）

```cpp
DbScanModel()
```

构造空模型（Fit 后可用）。

#### `DbScanModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const DbScanOptions& options = DbScanOptions())
```

执行 DBSCAN 聚类。

- 参数 `data`：样本表。
- 参数 `options`：参数（Epsilon / MinPoints）。
#### `DbScanModel::Labels`（方法）

```cpp
const Collections::List<SizeType>& Labels() const noexcept
```

每个样本的簇编号（噪声 = NoiseLabel）。

- 返回：标签列表。
#### `DbScanModel::ClusterCount`（方法）

```cpp
SizeType ClusterCount() const noexcept
```

发现的簇数。

- 返回：簇数。
#### `DbScanModel::CoreCount`（方法）

```cpp
SizeType CoreCount() const noexcept
```

核心点数量。

- 返回：数量。
#### `DbScanModel::IsNoise`（方法）

```cpp
bool IsNoise(SizeType row) const
```

样本是否为噪声（不属于任何簇）。

- 参数 `row`：样本行号。
- 返回：是噪声返回 true。
## ASL/MachineLearning/Decomposition.h

#### `PcaModel`（类型）

```cpp
class PcaModel final {
```

主成分分析模型。

#### `PcaModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, SizeType componentCount = 2, SizeType iterations = 200)
```

拟合 PCA。

- 参数 `data`：数据表（标签忽略）。
- 参数 `componentCount`：主成分数，夹到 [1, 特征数]。
- 参数 `iterations`：每个成分的幂迭代次数。
#### `PcaModel::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已拟合时 true。
#### `PcaModel::Components`（方法）

```cpp
const Collections::List<MlDataView::Row>& Components() const noexcept
```

主成分方向。

- 返回：方向列表。
#### `PcaModel::ExplainedVariance`（方法）

```cpp
const MlDataView::Row& ExplainedVariance() const noexcept
```

各主成分解释的方差。

- 返回：特征值向量。
#### `PcaModel::Mean`（方法）

```cpp
const MlDataView::Row& Mean() const noexcept
```

训练集均值。

- 返回：均值向量。
#### `PcaModel::Transform`（方法）

```cpp
MlDataView::Row Transform(const MlDataView::Row& row) const
```

投影到主成分空间。

- 参数 `row`：原始特征。
- 返回：主成分得分。
#### `PcaModel::InverseTransform`（方法）

```cpp
MlDataView::Row InverseTransform(const MlDataView::Row& scores) const
```

用前 k 个主成分重建原特征。

- 参数 `scores`：主成分得分。
- 返回：重建的（中心化前的）特征。
## ASL/MachineLearning/Ensembles.h

#### `UniqueSorted`（方法）

```cpp
inline std::vector<Float64> UniqueSorted(const MlDataView& data, SizeType feature)
```

取出某特征列排序去重后的值。

- 参数 `data`：数据表。
- 参数 `feature`：列下标。
- 返回：升序唯一值。
#### `Project`（方法）

```cpp
inline MlDataView::Row Project(const MlDataView::Row& row, const std::vector<SizeType>& columns)
```

把一行按给定列下标投影。

- 参数 `row`：原始行。
- 参数 `columns`：列下标。
- 返回：投影后的行。
#### `MakeBag`（方法）

```cpp
inline MlDataView MakeBag(const MlDataView& data, const std::vector<SizeType>& indices, const std::vector<SizeType>& columns)
```

由投影列构造子表（可重复采样）。

- 参数 `data`：原始表。
- 参数 `indices`：行下标（可重复）。
- 参数 `columns`：投影列下标。
- 返回：子表。
#### `MajorityVote`（方法）

```cpp
inline Float64 MajorityVote(const Collections::List<Float64>& votes)
```

多数投票；票数相同时取数值更小的标签。

- 参数 `votes`：标签序列。
- 返回：多数标签。
#### `RandomForestOptions`（类型）

```cpp
struct RandomForestOptions {
```

随机森林训练参数。

#### `RandomForestOptions::TreeCount`（字段）

```cpp
SizeType TreeCount = 12
```

树的数量。

#### `RandomForestOptions::MaxFeatures`（字段）

```cpp
SizeType MaxFeatures
```

每棵树考虑的特征数；0 表示 floor(sqrt(d))。

#### `RandomForestOptions::BootstrapCount`（字段）

```cpp
SizeType BootstrapCount
```

自助采样行数；0 表示与训练集行数相同。

#### `RandomForestOptions::DecisionTreeOptions`（方法）

```cpp
DecisionTreeOptions Tree = DecisionTreeOptions()
```

单棵 CART 树的参数。

#### `RandomForestOptions::Seed`（字段）

```cpp
UInt32 Seed = 42
```

随机种子。

#### `RandomForestClassifier`（类型）

```cpp
class RandomForestClassifier final {
```

随机森林分类器（Bagging + 随机特征子空间）。

#### `RandomForestClassifier::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const RandomForestOptions& options = RandomForestOptions())
```

训练随机森林。

- 参数 `data`：训练数据。
- 参数 `options`：训练参数。
#### `RandomForestClassifier::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `RandomForestClassifier::TreeCount`（方法）

```cpp
SizeType TreeCount() const noexcept
```

树的数量。

- 返回：树数。
#### `RandomForestClassifier::OutOfBagAccuracy`（方法）

```cpp
Float64 OutOfBagAccuracy() const noexcept
```

out-of-bag 准确率；无可用样本时为 0。

- 返回：[0,1] 准确率。
#### `RandomForestClassifier::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

多数投票预测类别。

- 参数 `row`：特征向量。
- 返回：类别标签。
#### `RandomForestClassifier::Predict`（方法）

```cpp
MlDataView::Row Predict(const MlDataView& data) const
```

预测整表。

- 参数 `data`：数据表。
- 返回：标签向量。
#### `RandomForestClassifier::PredictConfidence`（方法）

```cpp
Float64 PredictConfidence(const MlDataView::Row& row) const
```

预测类别所获票数占比，可作为置信度参考。

- 参数 `row`：特征向量。
- 返回：[0,1] 占比。
#### `AdaBoostOptions`（类型）

```cpp
struct AdaBoostOptions {
```

AdaBoost 训练参数。

#### `AdaBoostOptions::Iterations`（字段）

```cpp
SizeType Iterations = 50
```

最大弱学习器数量。

#### `AdaBoostClassifier`（类型）

```cpp
class AdaBoostClassifier final {
```

离散 AdaBoost.M1 二分类器（决策树桩弱学习器）。

#### `AdaBoostClassifier::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const AdaBoostOptions& options = AdaBoostOptions())
```

训练 AdaBoost 二分类器。

- 参数 `data`：训练数据；标签必须恰好两类。
- 参数 `options`：训练参数。
#### `AdaBoostClassifier::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `AdaBoostClassifier::EstimatorCount`（方法）

```cpp
SizeType EstimatorCount() const noexcept
```

实际训练的弱学习器数量。

- 返回：数量。
#### `AdaBoostClassifier::Alphas`（方法）

```cpp
const MlDataView::Row& Alphas() const noexcept
```

弱学习器权重 alpha。

- 返回：权重列表。
#### `AdaBoostClassifier::TrainingAccuracy`（方法）

```cpp
Float64 TrainingAccuracy() const noexcept
```

训练集准确率。

- 返回：[0,1] 准确率。
#### `AdaBoostClassifier::PredictScore`（方法）

```cpp
Float64 PredictScore(const MlDataView::Row& row) const
```

加权投票得分（>=0 判为正类）。

- 参数 `row`：特征向量。
- 返回：决策值。
#### `AdaBoostClassifier::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

预测类别（返回训练时的原始标签）。

- 参数 `row`：特征向量。
- 返回：类别标签。
#### `AdaBoostClassifier::Predict`（方法）

```cpp
MlDataView::Row Predict(const MlDataView& data) const
```

预测整表。

- 参数 `data`：数据表。
- 返回：标签向量。
#### `GradientBoostingOptions`（类型）

```cpp
struct GradientBoostingOptions {
```

梯度提升回归参数。

#### `GradientBoostingOptions::Estimators`（字段）

```cpp
SizeType Estimators = 50
```

加法阶段数。

#### `GradientBoostingOptions::LearningRate`（字段）

```cpp
Float64 LearningRate = 0.1
```

收缩率（学习率）。

#### `GradientBoostingOptions::MinSamplesLeaf`（字段）

```cpp
SizeType MinSamplesLeaf = 1
```

叶子最少样本数。

#### `GradientBoostingRegressor`（类型）

```cpp
class GradientBoostingRegressor final {
```

平方损失梯度提升回归器（弱学习器为回归树桩）。

#### `GradientBoostingRegressor::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const GradientBoostingOptions& options = GradientBoostingOptions())
```

训练梯度提升回归器。

- 参数 `data`：训练数据，标签为实数。
- 参数 `options`：训练参数。
#### `GradientBoostingRegressor::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `GradientBoostingRegressor::EstimatorCount`（方法）

```cpp
SizeType EstimatorCount() const noexcept
```

实际训练的加法阶段数。

- 返回：数量。
#### `GradientBoostingRegressor::BaseValue`（方法）

```cpp
Float64 BaseValue() const noexcept
```

初始常数（标签均值）。

- 返回：基线值。
#### `GradientBoostingRegressor::TrainingLoss`（方法）

```cpp
Float64 TrainingLoss() const noexcept
```

训练集均方误差。

- 返回：MSE。
#### `GradientBoostingRegressor::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

预测单个样本。

- 参数 `row`：特征向量。
- 返回：预测值。
#### `GradientBoostingRegressor::Predict`（方法）

```cpp
MlDataView::Row Predict(const MlDataView& data) const
```

预测整表。

- 参数 `data`：数据表。
- 返回：预测值向量。
## ASL/MachineLearning/FeatureSelection.h

#### `Project`（方法）

```cpp
inline MlDataView::Row Project( const MlDataView::Row& row, const Collections::List<SizeType>& selected)
```

把一行按选中的列投影。

- 参数 `row`：原始行。
- 参数 `selected`：列下标。
- 返回：投影行。
#### `ProjectData`（方法）

```cpp
inline MlDataView ProjectData( const MlDataView& data, const Collections::List<SizeType>& selected)
```

把整表按选中的列投影（保留标签）。

- 参数 `data`：原始表。
- 参数 `selected`：列下标。
- 返回：投影表。
#### `TopK`（方法）

```cpp
inline Collections::List<SizeType> TopK( const MlDataView::Row& scores, SizeType k)
```

按 |score| 降序取前 k 个列下标，平票按列号升序。

- 参数 `scores`：每列分数。
- 参数 `k`：选取数量。
- 返回：列下标列表（按下标升序排列，便于顺序稳定）。
#### `RequireRow`（方法）

```cpp
inline void RequireRow(bool fitted, const MlDataView::Row& row, SizeType dimension, const char* typeName)
```

检查 Transform 前是否已 Fit。

- 参数 `fitted`：是否已训练。
- 参数 `row`：待投影行。
- 参数 `dimension`：期望维度。
- 参数 `typeName`：类型名。
#### `RequireData`（方法）

```cpp
inline void RequireData(bool fitted, const MlDataView& data, SizeType dimension, const char* typeName)
```

检查整表 Transform 前是否已 Fit（允许空表）。

- 参数 `fitted`：是否已训练。
- 参数 `data`：待投影表。
- 参数 `dimension`：期望维度。
- 参数 `typeName`：类型名。
#### `VarianceThresholdSelector`（类型）

```cpp
class VarianceThresholdSelector final {
```

方差阈值特征选择器。

#### `VarianceThresholdSelector::Fit`（方法）

```cpp
void Fit(const MlDataView& data, Float64 threshold = 0.0)
```

拟合各列方差并筛掉不高于阈值的列。

- 参数 `data`：训练数据（标签被忽略）。
- 参数 `threshold`：方差阈值，严格大于该值才保留。
#### `VarianceThresholdSelector::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `VarianceThresholdSelector::Variances`（方法）

```cpp
const MlDataView::Row& Variances() const noexcept
```

每列的总体方差。

- 返回：方差向量。
#### `VarianceThresholdSelector::SelectedFeatures`（方法）

```cpp
const Collections::List<SizeType>& SelectedFeatures() const noexcept
```

被保留的列下标。

- 返回：列下标列表。
#### `VarianceThresholdSelector::SelectedCount`（方法）

```cpp
SizeType SelectedCount() const noexcept
```

被保留的列数。

- 返回：列数。
#### `VarianceThresholdSelector::Transform`（方法）

```cpp
MlDataView::Row Transform(const MlDataView::Row& row) const
```

投影单行。

- 参数 `row`：原始行。
- 返回：投影行。
#### `VarianceThresholdSelector::Transform`（方法）

```cpp
MlDataView Transform(const MlDataView& data) const
```

投影整表（保留标签）。

- 参数 `data`：原始表。
- 返回：投影表。
#### `AnovaFSelector`（类型）

```cpp
class AnovaFSelector final {
```

ANOVA F 值特征选择器（分类任务）。

#### `AnovaFSelector::Fit`（方法）

```cpp
void Fit(const MlDataView& data)
```

按标签分组，计算每列的单因素方差分析 F 值。

- 参数 `data`：训练数据，标签为类别编号。
#### `AnovaFSelector::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `AnovaFSelector::Scores`（方法）

```cpp
const MlDataView::Row& Scores() const noexcept
```

每列的 F 统计量。

- 返回：分数向量。
#### `AnovaFSelector::SelectedFeatures`（方法）

```cpp
const Collections::List<SizeType>& SelectedFeatures() const noexcept
```

当前选中的列下标。

- 返回：列下标列表。
#### `AnovaFSelector::SelectK`（方法）

```cpp
const Collections::List<SizeType>& SelectK(SizeType k)
```

按 F 值选取前 k 列。

- 参数 `k`：列数，自动夹到 [0, 原始维度]。
- 返回：选中的列下标。
#### `AnovaFSelector::Transform`（方法）

```cpp
MlDataView::Row Transform(const MlDataView::Row& row) const
```

按当前选择投影单行。

- 参数 `row`：原始行。
- 返回：投影行。
#### `AnovaFSelector::Transform`（方法）

```cpp
MlDataView Transform(const MlDataView& data) const
```

按当前选择投影整表（保留标签）。

- 参数 `data`：原始表。
- 返回：投影表。
#### `CorrelationFeatureSelector`（类型）

```cpp
class CorrelationFeatureSelector final {
```

Pearson 相关系数特征选择器（回归任务）。

#### `CorrelationFeatureSelector::Fit`（方法）

```cpp
void Fit(const MlDataView& data)
```

计算每列与标签的 Pearson 相关系数。

- 参数 `data`：训练数据，标签为实数。
#### `CorrelationFeatureSelector::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `CorrelationFeatureSelector::Scores`（方法）

```cpp
const MlDataView::Row& Scores() const noexcept
```

每列与标签的相关系数。

- 返回：相关系数向量。
#### `CorrelationFeatureSelector::SelectedFeatures`（方法）

```cpp
const Collections::List<SizeType>& SelectedFeatures() const noexcept
```

当前选中的列下标。

- 返回：列下标列表。
#### `CorrelationFeatureSelector::SelectK`（方法）

```cpp
const Collections::List<SizeType>& SelectK(SizeType k)
```

按 |相关系数| 选取前 k 列。

- 参数 `k`：列数，自动夹到 [0, 原始维度]。
- 返回：选中的列下标。
#### `CorrelationFeatureSelector::Transform`（方法）

```cpp
MlDataView::Row Transform(const MlDataView::Row& row) const
```

按当前选择投影单行。

- 参数 `row`：原始行。
- 返回：投影行。
#### `CorrelationFeatureSelector::Transform`（方法）

```cpp
MlDataView Transform(const MlDataView& data) const
```

按当前选择投影整表（保留标签）。

- 参数 `data`：原始表。
- 返回：投影表。
## ASL/MachineLearning/GaussianMixture.h

#### `GaussianComponent`（类型）

```cpp
struct GaussianComponent final {
```

一维高斯组件。

#### `GaussianComponent::Weight`（字段）

```cpp
Float64 Weight = 0.0
```

混合权重。

#### `GaussianComponent::Mean`（字段）

```cpp
Float64 Mean = 0.0
```

均值。

#### `GaussianComponent::Variance`（字段）

```cpp
Float64 Variance = 0.0
```

方差。

#### `GaussianMixture`（类型）

```cpp
class GaussianMixture final {
```

一维高斯混合模型。

#### `GaussianMixture::GaussianMixture`（方法）

```cpp
GaussianMixture(SizeType componentCount, SizeType maximumIterations = 200, Float64 tolerance = 1e-7) : componentCount_(componentCount), maximumIterations_(maximumIterations), tolerance_((tolerance > 0.0) ? tolerance : 1e-7)
```

构造；k 非法时 Fit 会失败。

#### `GaussianMixture::Fit`（方法）

```cpp
bool Fit(const std::vector<Float64>& data)
```

拟合数据。

#### `GaussianMixture::Fitted`（方法）

```cpp
bool Fitted() const noexcept
```

是否已拟合。

#### `GaussianMixture::Components`（方法）

```cpp
const std::vector<GaussianComponent>& Components() const noexcept
```

组件参数。

#### `GaussianMixture::LogLikelihood`（方法）

```cpp
Float64 LogLikelihood( const std::vector<Float64>& data) const
```

数据对数似然。

#### `GaussianMixture::Predict`（方法）

```cpp
SizeType Predict(Float64 value) const noexcept
```

硬分类：返回后验最大的组件。

## ASL/MachineLearning/GradientOptimizers.h

#### `GradientOptimizerKind`（类型）

```cpp
enum class GradientOptimizerKind : UInt8 {
```

优化器种类。

#### `Sgd`（枚举值）

```cpp
Sgd = 0
```

随机梯度下降。

#### `Momentum`（枚举值）

```cpp
Momentum = 1
```

动量 SGD。

#### `RmsProp`（枚举值）

```cpp
RmsProp = 2
```

RMSProp。

#### `Adam`（枚举值）

```cpp
Adam = 3
```

Adam。

#### `AdamW`（枚举值）

```cpp
AdamW = 4
```

AdamW（解耦权重衰减）。

#### `GradientOptimizerOptions`（类型）

```cpp
struct GradientOptimizerOptions final {
```

优化器超参数。

#### `GradientOptimizerOptions::LearningRate`（字段）

```cpp
Float64 LearningRate = 0.001
```

学习率。

#### `GradientOptimizerOptions::Beta1`（字段）

```cpp
Float64 Beta1 = 0.9
```

一阶矩/动量系数。

#### `GradientOptimizerOptions::Beta2`（字段）

```cpp
Float64 Beta2 = 0.999
```

二阶矩系数。

#### `GradientOptimizerOptions::Epsilon`（字段）

```cpp
Float64 Epsilon = 1.0e-8
```

数值稳定项。

#### `GradientOptimizerOptions::WeightDecay`（字段）

```cpp
Float64 WeightDecay = 0.0
```

权重衰减（AdamW 解耦）。

#### `GradientOptimizerOptions::Momentum`（字段）

```cpp
Float64 Momentum = 0.9
```

动量系数（Momentum SGD）。

#### `GradientOptimizerOptions::ClipNorm`（字段）

```cpp
Float64 ClipNorm = 0.0
```

全局梯度范数上限；0 表示不裁剪。

#### `GradientOptimizer`（类型）

```cpp
class GradientOptimizer final {
```

连续参数数组的一阶优化器。

#### `GradientOptimizer::GradientOptimizer`（方法）

```cpp
explicit GradientOptimizer(SizeType parameterCount, GradientOptimizerKind kind = GradientOptimizerKind::Adam, const GradientOptimizerOptions& options = {}) : kind_(kind), options_(options), parameterCount_(parameterCount)
```

构造优化器。

- 参数 `parameterCount`：参数个数。
- 参数 `kind`：优化器种类。
- 参数 `options`：超参数。
#### `GradientOptimizer::ParameterCount`（方法）

```cpp
SizeType ParameterCount() const noexcept
```

参数个数。

#### `GradientOptimizer::StepCount`（方法）

```cpp
UInt64 StepCount() const noexcept
```

已执行步数。

#### `GradientOptimizer::Step`（方法）

```cpp
void Step(Float64* parameters, const Float64* gradients)
```

执行一次更新（原地修改参数）。

- 参数 `parameters`：参数数组。
- 参数 `gradients`：梯度数组。
## ASL/MachineLearning/HnswIndex.h

#### `HnswIndex`（类型）

```cpp
class HnswIndex final {
```

HNSW 索引。

#### `HnswIndex::HnswIndex`（方法）

```cpp
HnswIndex(SizeType dimensions, SizeType maxConnections = 16, SizeType efConstruction = 200, UInt64 seed = 0x484E5357ull) : dimensions_(dimensions), maxConnections_(std::max<SizeType>(maxConnections, 2)), maxConnections0_(std::max<SizeType>(maxConnections, 2) * 2), efConstruction_(std::max<SizeTyp...
```

构造；maxConnections 建议 8..32。

#### `HnswIndex::SetEfSearch`（方法）

```cpp
void SetEfSearch(SizeType efSearch) noexcept
```

设置查询束宽（越大越准、越慢）。

#### `HnswIndex::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素数。

#### `HnswIndex::Dimensions`（方法）

```cpp
SizeType Dimensions() const noexcept
```

维度。

#### `HnswIndex::Add`（方法）

```cpp
bool Add(const std::vector<Float64>& values)
```

加入一个向量。

#### `HnswIndex::Search`（方法）

```cpp
std::vector<SizeType> Search( const std::vector<Float64>& query, SizeType k) const
```

查询最近的 k 个 ID（按距离升序）。

## ASL/MachineLearning/LearningRateSchedulers.h

#### `ScheduleKind`（类型）

```cpp
enum class ScheduleKind : UInt8 {
```

调度类型。

#### `Constant`（枚举值）

```cpp
Constant = 0
```

常量。

#### `Step`（枚举值）

```cpp
Step = 1
```

阶梯衰减。

#### `Exponential`（枚举值）

```cpp
Exponential = 2
```

指数衰减。

#### `Cosine`（枚举值）

```cpp
Cosine = 3
```

余弦衰减。

#### `LinearWarmup`（枚举值）

```cpp
LinearWarmup = 4
```

线性预热。

#### `CosineWithWarmup`（枚举值）

```cpp
CosineWithWarmup = 5
```

预热 + 余弦。

#### `LearningRateSchedulers`（类型）

```cpp
class LearningRateSchedulers final {
```

学习率调度器。

#### `LearningRateSchedulers::TotalSteps`（字段）

```cpp
static constexpr UInt64 TotalSteps = 1000
```

余弦总步数。

#### `LearningRateSchedulers::LearningRateSchedulers`（方法）

```cpp
LearningRateSchedulers()
```

构造 `LearningRateSchedulers`：按参数初始化实例。

#### `LearningRateSchedulers::Get`（方法）

```cpp
static Float64 Get(ScheduleKind kind, UInt64 step, Float64 base, Float64 minimum, UInt32 stepSize, Float64 gamma, UInt64 warmup) noexcept
```

返回第 step 步的学习率。

## ASL/MachineLearning/LinearDiscriminantAnalysis.h

#### `LinearDiscriminantAnalysisModel`（类型）

```cpp
class LinearDiscriminantAnalysisModel final {
```

Fisher 线性判别分析模型。Fit 学习判别子空间，Transform 投影， Predict 在投影空间内做最近质心分类。

#### `LinearDiscriminantAnalysisModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, UInt32 components)
```

拟合 Fisher LDA。label 为类别编号（0,1,2,… 的 Float64）， components 必须满足 1 ≤ components < 类别数 且 ≤ 特征维数。

- 参数 `data`：带标签的训练表。
- 参数 `components`：保留的判别维数。
#### `LinearDiscriminantAnalysisModel::Transform`（方法）

```cpp
Collections::List<Float64> Transform(const MlDataView::Row& row) const
```

把样本投影到前 ComponentCount() 个判别向量，返回投影坐标。

- 参数 `row`：待投影样本（维度须与训练数据一致）。
- 返回：长度为 ComponentCount() 的坐标。
#### `LinearDiscriminantAnalysisModel::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

最近质心分类：投影后取距离最近的类别质心，返回其标签值。

- 参数 `row`：待分类样本。
- 返回：预测类别编号（Float64）。
#### `LinearDiscriminantAnalysisModel::ComponentCount`（方法）

```cpp
UInt32 ComponentCount() const noexcept
```

已学习的判别维数。

- 返回：components。
#### `LinearDiscriminantAnalysisModel::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已成功 Fit。

- 返回：已拟合时 true。
## ASL/MachineLearning/LinearModels.h

#### `ToVector`（方法）

```cpp
inline std::vector<Float64> ToVector(const MlDataView::Row& row)
```

把 ASL 行拷成 std::vector（数值内循环用）。

- 参数 `row`：行。
- 返回：向量。
#### `Solve`（方法）

```cpp
inline bool Solve(std::vector<std::vector<Float64>>& matrix, std::vector<Float64>& right)
```

部分主元高斯消元；奇异矩阵返回 false。

- 参数 `matrix`：系数矩阵（会被修改）。
- 参数 `right`：右端向量（会被修改成解）。
- 返回：求解成功时 true。
#### `Sigmoid`（方法）

```cpp
inline Float64 Sigmoid(Float64 value) noexcept
```

数值稳定的 sigmoid。

- 参数 `value`：线性得分。
- 返回：(0,1) 区间概率。
#### `LinearModelOptions`（类型）

```cpp
struct LinearModelOptions {
```

线性回归训练参数。

#### `LinearModelOptions::LearningRate`（字段）

```cpp
Float64 LearningRate = 0.01
```

批量梯度下降的学习率。

#### `LinearModelOptions::Epochs`（字段）

```cpp
SizeType Epochs = 1000
```

梯度下降轮数。

#### `LinearModelOptions::L2`（字段）

```cpp
Float64 L2 = 0.0
```

L2 正则强度（岭回归；不惩罚截距）。

#### `LinearModelOptions::UseGradientDescent`（字段）

```cpp
bool UseGradientDescent = false
```

为 false 时用正规方程求精确解，为 true 时用梯度下降。

#### `LinearModelOptions::FitIntercept`（字段）

```cpp
bool FitIntercept = true
```

是否拟合截距项。

#### `LinearRegressionModel`（类型）

```cpp
class LinearRegressionModel final {
```

线性回归 / 岭回归模型。

#### `LinearRegressionModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const LinearModelOptions& options = LinearModelOptions())
```

用正规方程或批量梯度下降训练。

- 参数 `data`：训练数据。
- 参数 `options`：训练参数。
#### `LinearRegressionModel::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `LinearRegressionModel::Weights`（方法）

```cpp
const MlDataView::Row& Weights() const noexcept
```

权重向量。

- 返回：权重。
#### `LinearRegressionModel::Bias`（方法）

```cpp
Float64 Bias() const noexcept
```

截距。

- 返回：截距。
#### `LinearRegressionModel::TrainingLoss`（方法）

```cpp
Float64 TrainingLoss() const noexcept
```

训练集均方误差。

- 返回：MSE。
#### `LinearRegressionModel::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

预测单个样本。

- 参数 `row`：特征向量。
- 返回：预测值。
#### `LinearRegressionModel::Predict`（方法）

```cpp
MlDataView::Row Predict(const MlDataView& data) const
```

预测整表。

- 参数 `data`：数据表。
- 返回：预测值向量。
#### `LogisticModelOptions`（类型）

```cpp
struct LogisticModelOptions {
```

逻辑回归训练参数。

#### `LogisticModelOptions::LearningRate`（字段）

```cpp
Float64 LearningRate = 0.1
```

学习率。

#### `LogisticModelOptions::Epochs`（字段）

```cpp
SizeType Epochs = 2000
```

迭代轮数。

#### `LogisticModelOptions::L2`（字段）

```cpp
Float64 L2 = 0.0001
```

L2 正则强度。

#### `LogisticRegressionModel`（类型）

```cpp
class LogisticRegressionModel final {
```

二元逻辑回归分类器（标签 0 / 1）。

#### `LogisticRegressionModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const LogisticModelOptions& options = LogisticModelOptions())
```

批量梯度下降训练。

- 参数 `data`：训练数据；标签必须是 0 或 1。
- 参数 `options`：训练参数。
#### `LogisticRegressionModel::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `LogisticRegressionModel::Weights`（方法）

```cpp
const MlDataView::Row& Weights() const noexcept
```

权重向量。

- 返回：权重。
#### `LogisticRegressionModel::Bias`（方法）

```cpp
Float64 Bias() const noexcept
```

截距。

- 返回：截距。
#### `LogisticRegressionModel::TrainingLoss`（方法）

```cpp
Float64 TrainingLoss() const noexcept
```

训练损失。

- 返回：平均交叉熵 + L2 惩罚。
#### `LogisticRegressionModel::PredictProbability`（方法）

```cpp
Float64 PredictProbability(const MlDataView::Row& row) const
```

预测正类概率。

- 参数 `row`：特征向量。
- 返回：(0,1) 概率。
#### `LogisticRegressionModel::PredictLabel`（方法）

```cpp
Float64 PredictLabel(const MlDataView::Row& row, Float64 threshold = 0.5) const
```

按阈值输出 0 / 1 标签。

- 参数 `row`：特征向量。
- 参数 `threshold`：判定阈值。
- 返回：0 或 1。
## ASL/MachineLearning/LossFunctions.h

#### `LossKind`（类型）

```cpp
enum class LossKind : UInt8 {
```

损失类型。

#### `MeanSquaredError`（枚举值）

```cpp
MeanSquaredError = 0
```

均方误差。

#### `MeanAbsoluteError`（枚举值）

```cpp
MeanAbsoluteError = 1
```

平均绝对误差。

#### `Huber`（枚举值）

```cpp
Huber = 2
```

Huber 损失。

#### `BinaryCrossEntropy`（枚举值）

```cpp
BinaryCrossEntropy = 3
```

二元交叉熵。

#### `LossFunctions`（类型）

```cpp
class LossFunctions final {
```

损失函数内核。

#### `LossFunctions::LossFunctions`（方法）

```cpp
LossFunctions()
```

构造 `LossFunctions`：按参数初始化实例。

#### `LossFunctions::Evaluate`（方法）

```cpp
static Float64 Evaluate(LossKind kind, const Float64* prediction, const Float64* target, SizeType count, Float64 delta = 1.0, Float64 epsilon = 1e-7) noexcept
```

损失值。

#### `LossFunctions::Gradient`（方法）

```cpp
static void Gradient(LossKind kind, const Float64* prediction, const Float64* target, Float64* output, SizeType count, Float64 delta = 1.0, Float64 epsilon = 1e-7) noexcept
```

逐元素解析梯度（已除以样本数）。

#### `LossFunctions::CrossEntropyFromLogits`（方法）

```cpp
static Float64 CrossEntropyFromLogits(const Float64* logits, const SizeType* labels, Float64* gradient, SizeType samples, SizeType classes) noexcept
```

多分类交叉熵（logits + 类别下标），返回损失并写入梯度。

## ASL/MachineLearning/Metrics.h

#### `ConfusionMatrix`（类型）

```cpp
struct ConfusionMatrix {
```

二分类混淆矩阵。

#### `ConfusionMatrix::TruePositive`（字段）

```cpp
UInt64 TruePositive
```

真正例。

#### `ConfusionMatrix::FalsePositive`（字段）

```cpp
UInt64 FalsePositive
```

假正例。

#### `ConfusionMatrix::TrueNegative`（字段）

```cpp
UInt64 TrueNegative
```

真负例。

#### `ConfusionMatrix::FalseNegative`（字段）

```cpp
UInt64 FalseNegative
```

假负例。

#### `RegressionMetrics`（类型）

```cpp
struct RegressionMetrics {
```

回归评估指标。

#### `RegressionMetrics::MeanSquaredError`（字段）

```cpp
Float64 MeanSquaredError = 0.0
```

均方误差。

#### `RegressionMetrics::RootMeanSquaredError`（字段）

```cpp
Float64 RootMeanSquaredError = 0.0
```

均方根误差。

#### `RegressionMetrics::MeanAbsoluteError`（字段）

```cpp
Float64 MeanAbsoluteError = 0.0
```

平均绝对误差。

#### `RegressionMetrics::RSquared`（字段）

```cpp
Float64 RSquared = 0.0
```

决定系数 R²。

#### `BinaryClassificationMetrics`（类型）

```cpp
struct BinaryClassificationMetrics {
```

二分类评估指标。

#### `BinaryClassificationMetrics::Accuracy`（字段）

```cpp
Float64 Accuracy = 0.0
```

准确率。

#### `BinaryClassificationMetrics::Precision`（字段）

```cpp
Float64 Precision = 0.0
```

精确率。

#### `BinaryClassificationMetrics::Recall`（字段）

```cpp
Float64 Recall = 0.0
```

召回率。

#### `BinaryClassificationMetrics::F1Score`（字段）

```cpp
Float64 F1Score = 0.0
```

F1 分数。

#### `BinaryClassificationMetrics::AreaUnderRocCurve`（字段）

```cpp
Float64 AreaUnderRocCurve = 0.0
```

ROC 曲线下面积。

#### `BinaryClassificationMetrics::Confusion`（字段）

```cpp
ConfusionMatrix Confusion
```

阈值下的混淆矩阵。

#### `ClusteringMetrics`（类型）

```cpp
struct ClusteringMetrics {
```

聚类评估指标。

#### `ClusteringMetrics::Inertia`（字段）

```cpp
Float64 Inertia = 0.0
```

簇内平方和。

#### `ClusteringMetrics::Silhouette`（字段）

```cpp
Float64 Silhouette = 0.0
```

平均轮廓系数，范围约 [-1,1]。

#### `ModelMetrics`（类型）

```cpp
class ModelMetrics final {
```

评估指标门面。

#### `ModelMetrics::Regression`（方法）

```cpp
static RegressionMetrics Regression(const MlDataView::Row& actual, const MlDataView::Row& predicted)
```

计算回归指标。

- 参数 `actual`：真实值。
- 参数 `predicted`：预测值。
- 返回：指标。
#### `ModelMetrics::BinaryClassification`（方法）

```cpp
static BinaryClassificationMetrics BinaryClassification( const MlDataView::Row& actualLabels, const MlDataView::Row& scores, Float64 threshold = 0.5)
```

计算二分类指标（score 为正类概率 / 决策分数）。

- 参数 `actualLabels`：真实标签（正数视为正类）。
- 参数 `scores`：模型分数。
- 参数 `threshold`：判定阈值。
- 返回：指标。
#### `ModelMetrics::Clustering`（方法）

```cpp
static ClusteringMetrics Clustering( const MlDataView& data, const Collections::List<SizeType>& labels, const Collections::List<MlDataView::Row>& centroids)
```

计算聚类指标。

- 参数 `data`：数据表。
- 参数 `labels`：每个样本的簇编号。
- 参数 `centroids`：簇中心。
- 返回：指标。
#### `ModelMetrics::Accuracy`（方法）

```cpp
static Float64 Accuracy(const MlDataView::Row& actual, const MlDataView::Row& predicted)
```

分类准确率（标签完全相等的比例）。

- 参数 `actual`：真实标签。
- 参数 `predicted`：预测标签。
- 返回：[0,1] 准确率。
#### `CrossValidation`（类型）

```cpp
class CrossValidation final {
```

k 折交叉验证辅助。

#### `CrossValidation::MeanScore`（方法）

```cpp
static Float64 MeanScore(const MlDataView& data, SizeType folds, UInt32 seed, Trainer&& trainer, Scorer&& scorer)
```

返回 k 折评分的平均值。

- 参数 `data`：完整数据。
- 参数 `folds`：折数，至少 2。
- 参数 `seed`：随机种子。
- 参数 `trainer`：接收训练表、返回模型的回调。
- 参数 `scorer`：接收模型与验证表、返回分数的回调。
- 返回：平均分。
## ASL/MachineLearning/MlDataView.h

#### `MlDataView`（类型）

```cpp
class MlDataView final {
```

监督学习数据表：特征矩阵 + 标签列。

#### `MlDataView::Row`（别名）

```cpp
using Row = Collections::List<Float64>
```

一行特征。

#### `MlDataView::MlDataView`（方法）

```cpp
MlDataView()
```

构造空表。

#### `MlDataView::Add`（方法）

```cpp
void Add(const Row& features, Float64 label)
```

追加一行（List 版本）。

- 参数 `features`：特征向量。
- 参数 `label`：标签。
#### `MlDataView::Add`（方法）

```cpp
void Add(std::initializer_list<Float64> features, Float64 label)
```

追加一行（初始化列表版本）。

- 参数 `features`：特征向量。
- 参数 `label`：标签。
#### `MlDataView::Count`（方法）

```cpp
SizeType Count() const noexcept
```

行数。

- 返回：行数。
#### `MlDataView::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空表。

- 返回：为空时 true。
#### `MlDataView::FeatureCount`（方法）

```cpp
SizeType FeatureCount() const noexcept
```

特征维度。

- 返回：列数。
#### `MlDataView::Features`（方法）

```cpp
const Row& Features(SizeType row) const
```

读取某行特征。

- 参数 `row`：行下标。
- 返回：特征向量。
#### `MlDataView::At`（方法）

```cpp
Float64 At(SizeType row, SizeType column) const
```

读取某个特征值。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：特征值。
#### `MlDataView::Label`（方法）

```cpp
Float64 Label(SizeType row) const
```

读取某行标签。

- 参数 `row`：行下标。
- 返回：标签。
#### `MlDataView::Labels`（方法）

```cpp
const Collections::List<Float64>& Labels() const noexcept
```

全部标签（只读）。

- 返回：标签列。
#### `MlDataView::GetColumn`（方法）

```cpp
Row GetColumn(SizeType column) const
```

取出某一列的全部值。

- 参数 `column`：列下标。
- 返回：列向量。
#### `MlDataView::SetFeatureNames`（方法）

```cpp
void SetFeatureNames(const Collections::List<String>& names)
```

设置特征名（数量应等于 FeatureCount()）。

- 参数 `names`：列名。
#### `MlDataView::FeatureNames`（方法）

```cpp
const Collections::List<String>& FeatureNames() const noexcept
```

读取特征名。

- 返回：列名列表。
#### `MlDataView::Shuffled`（方法）

```cpp
MlDataView Shuffled(UInt32 seed) const
```

Fisher-Yates 洗牌（确定性，同 seed 同结果）。

- 参数 `seed`：随机种子。
- 返回：洗牌后的新表。
#### `MlDataView::Split`（方法）

```cpp
void Split(Float64 testFraction, MlDataView& training, MlDataView& testing, UInt32 seed = 42) const
```

按比例划分训练集 / 测试集（先洗牌）。

- 参数 `testFraction`：测试集比例，自动夹到 [0,1]。
- 参数 `training`：训练集输出。
- 参数 `testing`：测试集输出。
- 参数 `seed`：随机种子。
#### `MlDataView::CrossValidationFold`（方法）

```cpp
void CrossValidationFold(SizeType folds, SizeType foldIndex, MlDataView& training, MlDataView& testing, UInt32 seed = 42) const
```

取 k 折交叉验证中的第 foldIndex 折（fold 为测试集）。

- 参数 `folds`：折数，至少 2。
- 参数 `foldIndex`：折下标 [0, folds)。
- 参数 `training`：训练集输出。
- 参数 `testing`：验证集输出。
- 参数 `seed`：随机种子。
#### `MlDataView::Filter`（方法）

```cpp
MlDataView Filter(Predicate predicate) const
```

按标签谓词筛选行。

- 参数 `predicate`：接收 (features, label) 的谓词。
- 返回：新表。
#### `MlDataView::Describe`（方法）

```cpp
String Describe() const
```

简短的 schema 描述。

- 返回："rows x features (labeled)" 形式文本。
## ASL/MachineLearning/NeuralNetwork.h

#### `ActivationKind`（类型）

```cpp
enum class ActivationKind : UInt8 {
```

激活函数种类。

#### `Relu`（枚举值）

```cpp
Relu = 0
```

ReLU（隐藏层默认）。

#### `LeakyRelu`（枚举值）

```cpp
LeakyRelu = 1
```

LeakyReLU（负斜率 0.01）。

#### `Tanh`（枚举值）

```cpp
Tanh = 2
```

Tanh。

#### `Sigmoid`（枚举值）

```cpp
Sigmoid = 3
```

Sigmoid。

#### `OptimizerKind`（类型）

```cpp
enum class OptimizerKind : UInt8 {
```

优化器种类。

#### `Sgd`（枚举值）

```cpp
Sgd = 0
```

朴素 SGD。

#### `Momentum`（枚举值）

```cpp
Momentum = 1
```

带动量的 SGD。

#### `Adam`（枚举值）

```cpp
Adam = 2
```

Adam（β₁=0.9，β₂=0.999）。

#### `NeuralTaskKind`（类型）

```cpp
enum class NeuralTaskKind : UInt8 {
```

任务种类。

#### `Regression`（枚举值）

```cpp
Regression = 0
```

回归（MSE 损失，输出 1 维线性）。

#### `Classification`（枚举值）

```cpp
Classification = 1
```

多分类（交叉熵 + softmax，输出 = 类别数）。

#### `NeuralNetworkOptions`（类型）

```cpp
struct NeuralNetworkOptions {
```

神经网络训练参数。

#### `NeuralNetworkOptions::HiddenLayers`（字段）

```cpp
Collections::List<SizeType> HiddenLayers
```

隐藏层尺寸（每项一层；空 = 线性模型）。

#### `NeuralNetworkOptions::Activation`（字段）

```cpp
ActivationKind Activation = ActivationKind::Relu
```

隐藏层激活函数。

#### `NeuralNetworkOptions::Task`（字段）

```cpp
NeuralTaskKind Task = NeuralTaskKind::Regression
```

任务种类。

#### `NeuralNetworkOptions::ClassCount`（字段）

```cpp
SizeType ClassCount = 2
```

分类任务的类别数（Regression 时忽略）。

#### `NeuralNetworkOptions::Epochs`（字段）

```cpp
UInt32 Epochs = 200
```

训练轮数上限。

#### `NeuralNetworkOptions::BatchSize`（字段）

```cpp
UInt32 BatchSize = 32
```

mini-batch 大小（0 = 全批）。

#### `NeuralNetworkOptions::Optimizer`（字段）

```cpp
OptimizerKind Optimizer = OptimizerKind::Adam
```

优化器种类。

#### `NeuralNetworkOptions::LearningRate`（字段）

```cpp
Float64 LearningRate = 0.01
```

学习率。

#### `NeuralNetworkOptions::Momentum`（字段）

```cpp
Float64 Momentum = 0.9
```

动量系数（Momentum 优化器）。

#### `NeuralNetworkOptions::L2`（字段）

```cpp
Float64 L2 = 0.0
```

L2 正则强度（每批按 (1-L2) 收缩权重）。

#### `NeuralNetworkOptions::Patience`（字段）

```cpp
UInt32 Patience = 10
```

早停耐心（监控损失连续无改善轮数；0 = 关闭）。

#### `NeuralNetworkOptions::Seed`（字段）

```cpp
UInt32 Seed = 42
```

随机种子（可复现）。

#### `NeuralNetworkOptions::NormalizeInputs`（字段）

```cpp
bool NormalizeInputs = true
```

是否对输入做标准化（用训练集统计量）。

#### `NeuralNetworkModel`（类型）

```cpp
class NeuralNetworkModel final {
```

全连接神经网络模型。

#### `NeuralNetworkModel::NeuralNetworkModel`（方法）

```cpp
NeuralNetworkModel()
```

构造空模型（Fit 时初始化）。

#### `NeuralNetworkModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const MlDataView& validation = MlDataView(), const NeuralNetworkOptions& options = NeuralNetworkOptions())
```

训练（mini-batch 反向传播 + 早停）。

- 参数 `data`：训练数据。
- 参数 `validation`：可选验证集（早停依据；空 = 用训练集）。
- 参数 `options`：训练参数。
#### `NeuralNetworkModel::Predict`（方法）

```cpp
Collections::List<Float64> Predict(const MlDataView::Row& features) const
```

预测（回归输出 1 维；分类输出各类概率）。

- 参数 `features`：特征向量。
- 返回：输出向量。
#### `NeuralNetworkModel::PredictInto`（方法）

```cpp
bool PredictInto(const MlDataView::Row& features, Float64* output, SizeType capacity, Float64* scratch, SizeType scratchFloats) const
```

零分配推理：把输出写进调用方缓冲区。

- 返回：缓冲区足够时返回 true，否则返回 false 且不写输出。
- 说明：Predict 每次调用会为每层分配 pre/activated 两个 vector，再拷进 List 返回；批量推理时这些分配会占大头（实测 2 万样本约 4 倍差距）。 本重载用两块 maxWidth 宽的 scratch 交替复用，输出直接写进 output。 取舍：调用方要自己准备 scratch（2×maxWidth 个 Float64），换来 单样本推理零分配；不确定宽度时先用 RequiredScratch() 查询。
#### `NeuralNetworkModel::RequiredScratch`（方法）

```cpp
SizeType RequiredScratch() const noexcept
```

PredictInto 所需的 scratch 元素数（2×最宽层）。

#### `NeuralNetworkModel::LayerCount`（方法）

```cpp
SizeType LayerCount() const noexcept
```

层数（含输出层）。

- 返回：层数。
#### `NeuralNetworkModel::Serialize`（方法）

```cpp
std::vector<Byte> Serialize() const
```

序列化为字节流。只包含**推理所需**的状态：拓扑、权重、偏置、 输入标准化统计量、任务与激活类型。

- 返回：字节流；未训练时为空。
- 说明：不含优化器矩估计与损失历史：加载后可以继续推理，但要继续训练时 优化器会从零开始（这是有意的取舍——矩估计是训练瞬态，存了会 让格式随优化器实现细节变化）。 字节序固定为小端，跨平台可交换。
#### `NeuralNetworkModel::Deserialize`（方法）

```cpp
static bool Deserialize(const Byte* data, SizeType length, NeuralNetworkModel& model, String* error = nullptr)
```

从字节流恢复模型。

- 参数 `data`：字节流。
- 参数 `length`：字节数。
- 参数 `model`：输出模型（成功时被整体替换）。
- 参数 `error`：失败原因。
- 返回：成功返回 true。
#### `NeuralNetworkModel::PredictLabel`（方法）

```cpp
Float64 PredictLabel(const MlDataView::Row& features) const
```

分类预测标签（回归返回预测值）。

- 参数 `features`：特征向量。
- 返回：标签。
#### `NeuralNetworkModel::LossHistory`（方法）

```cpp
const Collections::List<Float64>& LossHistory() const noexcept
```

训练损失历史。

- 返回：每轮平均训练损失。
#### `NeuralNetworkModel::EpochsRun`（方法）

```cpp
UInt32 EpochsRun() const noexcept
```

实际训练轮数（早停后小于 Epochs）。

- 返回：轮数。
#### `NeuralNetworkModel::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练返回 true。
#### `GridSearch`（类型）

```cpp
class GridSearch final {
```

网格搜索：对"参数提供者"枚举组合，返回得分最高的配置。

- 类型参数 `TModel`：模型类型（须有 Fit/Predict 能力与默认构造）。
- 说明：由于各模型参数类型不同，GridSearch 用回调解耦：调用方提供 `trial(index) → 是否继续` 的枚举骨架与评分逻辑，本类只负责 组合枚举（笛卡尔积）与最优索引追踪。
#### `GridSearch::GridSearch`（方法）

```cpp
GridSearch()
```

构造 `GridSearch`：按参数初始化实例。

#### `GridSearch::Search`（方法）

```cpp
static std::pair<Collections::List<SizeType>, Float64> Search( const Collections::List<Collections::List<T>>& candidates, const std::function<Float64(const Collections::List<SizeType>&)>& score)
```

对若干候选值列表做笛卡尔积枚举，逐组合回调评分。

- 参数 `candidates`：每个超参数的候选值列表。
- 参数 `score`：评分回调：入参是各超参数的当前下标组合；返回分数（越大越好）。
- 类型参数 `T`：候选值类型。
- 返回：最优组合的下标（长度 = candidates.Count()）与最优分数。
## ASL/MachineLearning/Pipeline.h

#### `Pipeline`（类型）

```cpp
class Pipeline final {
```

类型安全的流水线：先用一个变换器预处理特征，再用一个估计器拟合与预测。

- 说明：为什么用类模板而不是类型擦除/虚继承：ASL 的约定是"零隐藏开销"，模板让 Transform / Predict 全部内联并可静态展开，避免虚表分派与堆分配。 为什么只接一个变换器：ASL 现有变换器统一暴露 Fit + Transform(Row)， 串联多个变换器可由调用方自行嵌套 Pipeline；此处提供最小且无歧义的骨架。
#### `Pipeline::Pipeline`（方法）

```cpp
explicit Pipeline(TTransformer transformer, TEstimator estimator) : transformer_(std::move(transformer)), estimator_(std::move(estimator))
```

用 move 保存变换器与估计器，避免对可能较重的模型做拷贝。

- 参数 `transformer`：预处理变换器。
- 参数 `estimator`：末端估计器。
#### `Pipeline::Fit`（方法）

```cpp
void Fit(const MlDataView& data)
```

拟合流水线：拟合变换器 → 变换整表 → 用估计器自身的默认 options 拟合模型。

- 参数 `data`：训练数据。
- 说明：为什么不提供"默认 options 对象"：现有估计器把 options 类型写在 Fit 的默认实参里 （如 LinearModelOptions），并没有 OptionsType 别名；此处直接转调 estimator_.Fit( transformed)，让估计器自己提供默认值，从而不必臆造一个不存在的类型。
#### `Pipeline::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const TOptions& options)
```

拟合流水线，并把调用方指定的 options 原样交给估计器。

- 参数 `data`：训练数据。
- 参数 `options`：传给估计器的训练参数。
- 类型参数 `TOptions`：估计器 Fit 接受的 options 类型（自动推导）。
- 说明：为什么把 options 做成函数模板参数：不同估计器的 options 类型各异 （LinearModelOptions / LogisticModelOptions …），用模板推导即可兼容全部估计器， 无需在 Pipeline 上绑定某个具体 options 类型。
#### `Pipeline::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

预测单行：先变换特征，再交给估计器预测。

- 参数 `row`：原始特征行。
- 返回：预测值。
#### `Pipeline::Predict`（方法）

```cpp
MlDataView::Row Predict(const MlDataView& data) const
```

预测整表：复用单行 Predict，保证训练与推理的变换路径完全一致。

- 参数 `data`：待预测数据表（标签被忽略）。
- 返回：与行数等长的预测值向量。
#### `Pipeline::Transformer`（方法）

```cpp
const TTransformer& Transformer() const noexcept
```

只读访问内部变换器（便于检查拟合出的统计量）。

- 返回：变换器常量引用。
#### `Pipeline::Estimator`（方法）

```cpp
const TEstimator& Estimator() const noexcept
```

只读访问内部估计器（便于检查权重、损失等）。

- 返回：估计器常量引用。
#### `Pipeline::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

变换器与估计器是否都已成功拟合。

- 返回：已拟合时 true。
#### `MakePipeline`（方法）

```cpp
Pipeline<TTransformer, TEstimator> MakePipeline( TTransformer transformer, TEstimator estimator)
```

便捷工厂：从变换器与估计器构造 Pipeline，模板参数由实参自动推导。

- 参数 `transformer`：预处理变换器。
- 参数 `estimator`：末端估计器。
- 类型参数 `TTransformer`：变换器类型（推导）。
- 类型参数 `TEstimator`：估计器类型（推导）。
- 类型参数 `TOptions`：仅用于兼容显式模板实参，默认 void。
- 返回：构造好的 Pipeline。
- 说明：为什么保留第三个 TOptions 模板形参（默认 void）：满足"显式写出 options 类型"的调用点 MakePipeline<T,E,O>(...) 的源码兼容；由于 options 已在 Fit 处按值推导，这里无需 真正使用它，默认 void 即可。
## ASL/MachineLearning/SpectralClustering.h

#### `SpectralClusteringOptions`（类型）

```cpp
struct SpectralClusteringOptions {
```

谱聚类训练参数。

#### `SpectralClusteringOptions::ClusterCount`（字段）

```cpp
SizeType ClusterCount = 2
```

簇数（会被夹到 [1, 样本数]）。

#### `SpectralClusteringOptions::Gamma`（字段）

```cpp
Float64 Gamma = 1.0
```

RBF 亲和的缩放系数：W_ij = exp(-gamma * ‖x_i - x_j‖²)。 gamma 越大亲和衰减越快、图越稀疏；应按数据尺度调节。

#### `SpectralClusteringOptions::KMeansIterations`（字段）

```cpp
SizeType KMeansIterations = 100
```

KMeans（嵌入空间）最大迭代轮数。

#### `SpectralClusteringOptions::Seed`（字段）

```cpp
UInt32 Seed = 42
```

KMeans 随机种子。

#### `SpectralClusteringOptions::JacobiMaxSweeps`（字段）

```cpp
SizeType JacobiMaxSweeps = 100
```

Jacobi 特征分解最大扫描次数。

#### `SpectralClusteringModel`（类型）

```cpp
class SpectralClusteringModel final {
```

谱聚类模型。

#### `SpectralClusteringModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const SpectralClusteringOptions& options = SpectralClusteringOptions())
```

训练谱聚类。

- 参数 `data`：数据表（标签被忽略）。
- 参数 `options`：训练参数。
#### `SpectralClusteringModel::ClusterCount`（方法）

```cpp
SizeType ClusterCount() const noexcept
```

簇数。

#### `SpectralClusteringModel::Labels`（方法）

```cpp
const Collections::List<SizeType>& Labels() const noexcept
```

训练样本的簇编号（0..k-1）。

#### `SpectralClusteringModel::EigenValues`（方法）

```cpp
const Collections::List<Float64>& EigenValues() const noexcept
```

归一化拉普拉斯的特征值（升序，长度 = 样本数）。

- 说明：谱聚类质量诊断：最小的 k 个特征值应明显小于其余 （谱隙越大簇结构越清晰）；λ₁ 应接近 0（图连通时必为 0）。
#### `SpectralClusteringModel::Predict`（方法）

```cpp
SizeType Predict(const MlDataView::Row& row) const
```

为新样本分配簇（样本外扩展）。

- 参数 `row`：特征向量。
- 返回：簇编号。
- 说明：采用最近亲和策略：取 RBF 亲和最大的训练样本的簇编号 （亲和即 RBF 核权重，与核方法的最近邻语义一致）。远离训练分布的 样本亲和趋近 0，但最近邻的相对大小仍有意义；若需要更稳健的 样本外扩展，应把新样本并入数据后重新 Fit。
## ASL/MachineLearning/SupportVectorMachines.h

#### `KernelKind`（类型）

```cpp
enum class KernelKind {
```

核函数种类。

#### `Linear`（枚举值）

```cpp
Linear
```

线性核 K(x,y) = x·y。

#### `Polynomial`（枚举值）

```cpp
Polynomial
```

多项式核 K(x,y) = (gamma·x·y + coef0)^degree。

#### `Rbf`（枚举值）

```cpp
Rbf
```

高斯径向基核 K(x,y) = exp(-gamma·||x-y||²)。

#### `Sigmoid`（枚举值）

```cpp
Sigmoid
```

Sigmoid 核 K(x,y) = tanh(gamma·x·y + coef0)。

#### `KernelOptions`（类型）

```cpp
struct KernelOptions {
```

核函数超参数。

#### `KernelOptions::Kind`（字段）

```cpp
KernelKind Kind = KernelKind::Rbf
```

核种类。

#### `KernelOptions::Gamma`（字段）

```cpp
Float64 Gamma = 0.5
```

gamma 系数（RBF 默认 0.5）。

#### `KernelOptions::Coef0`（字段）

```cpp
Float64 Coef0 = 1.0
```

常数项 coef0（多项式 / Sigmoid）。

#### `KernelOptions::Degree`（字段）

```cpp
Float64 Degree = 3.0
```

多项式次数。

#### `Dot`（方法）

```cpp
inline Float64 Dot(const MlDataView::Row& first, const MlDataView::Row& second) noexcept
```

向量点积。

- 参数 `first`：向量 A。
- 参数 `second`：向量 B。
- 返回：点积。
#### `SquaredDistance`（方法）

```cpp
inline Float64 SquaredDistance(const MlDataView::Row& first, const MlDataView::Row& second) noexcept
```

平方欧氏距离。

- 参数 `first`：向量 A。
- 参数 `second`：向量 B。
- 返回：距离平方。
#### `ResolveBinaryLabels`（方法）

```cpp
inline void ResolveBinaryLabels(const MlDataView& data, Float64& negative, Float64& positive)
```

把训练标签校验为恰好两类，并输出原始标签值。

- 参数 `data`：训练数据。
- 参数 `negative`：较小标签输出。
- 参数 `positive`：较大标签输出。
#### `Kernels`（类型）

```cpp
class Kernels final {
```

核函数静态门面。

#### `Kernels::Compute`（方法）

```cpp
static Float64 Compute(const KernelOptions& options, const MlDataView::Row& first, const MlDataView::Row& second)
```

计算两个特征向量的核值。

- 参数 `options`：核超参数。
- 参数 `first`：向量 A。
- 参数 `second`：向量 B。
- 返回：核值。
#### `SvmOptions`（类型）

```cpp
struct SvmOptions {
```

C-SVC 训练参数。

#### `SvmOptions::C`（字段）

```cpp
Float64 C = 1.0
```

软间隔惩罚系数 C，必须为正。

#### `SvmOptions::Tolerance`（字段）

```cpp
Float64 Tolerance = 1e-3
```

KKT 违反容差。

#### `SvmOptions::MaxIterations`（字段）

```cpp
SizeType MaxIterations = 500
```

最大外围迭代轮数。

#### `SvmOptions::KernelOptions`（方法）

```cpp
KernelOptions Kernel = KernelOptions()
```

核函数超参数。

#### `SvmOptions::Seed`（字段）

```cpp
UInt32 Seed = 42
```

SMO 第二个变量的选择种子。

#### `SupportVectorMachineModel`（类型）

```cpp
class SupportVectorMachineModel final {
```

核支持向量机二分类器（简化 SMO）。

#### `SupportVectorMachineModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const SvmOptions& options = SvmOptions())
```

用简化 SMO 求解二分类软间隔对偶问题。

- 参数 `data`：训练数据；标签必须恰好两类。
- 参数 `options`：训练参数。
#### `SupportVectorMachineModel::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `SupportVectorMachineModel::SupportVectorCount`（方法）

```cpp
SizeType SupportVectorCount() const noexcept
```

支持向量个数。

- 返回：个数。
#### `SupportVectorMachineModel::Coefficients`（方法）

```cpp
const Collections::List<Float64>& Coefficients() const noexcept
```

对偶系数（alpha_i * y_i）。

- 返回：系数列表。
#### `SupportVectorMachineModel::Bias`（方法）

```cpp
Float64 Bias() const noexcept
```

决策函数偏置。

- 返回：偏置。
#### `SupportVectorMachineModel::Iterations`（方法）

```cpp
SizeType Iterations() const noexcept
```

SMO 实际迭代轮数。

- 返回：迭代轮数。
#### `SupportVectorMachineModel::TrainingAccuracy`（方法）

```cpp
Float64 TrainingAccuracy() const noexcept
```

训练集分类准确率。

- 返回：[0,1] 准确率。
#### `SupportVectorMachineModel::NegativeLabel`（方法）

```cpp
Float64 NegativeLabel() const noexcept
```

负类原始标签。

- 返回：标签值。
#### `SupportVectorMachineModel::PositiveLabel`（方法）

```cpp
Float64 PositiveLabel() const noexcept
```

正类原始标签。

- 返回：标签值。
#### `SupportVectorMachineModel::PredictScore`（方法）

```cpp
Float64 PredictScore(const MlDataView::Row& row) const
```

决策函数值（>=0 判为正类）。

- 参数 `row`：特征向量。
- 返回：决策值。
#### `SupportVectorMachineModel::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

预测类别（返回训练时的原始标签）。

- 参数 `row`：特征向量。
- 返回：类别标签。
#### `SupportVectorMachineModel::Predict`（方法）

```cpp
MlDataView::Row Predict(const MlDataView& data) const
```

预测整表。

- 参数 `data`：数据表。
- 返回：标签向量。
#### `LinearSvmOptions`（类型）

```cpp
struct LinearSvmOptions {
```

Pegasos 线性 SVM 训练参数。

#### `LinearSvmOptions::Regularization`（字段）

```cpp
Float64 Regularization = 0.01
```

L2 正则强度 lambda，必须为正。

#### `LinearSvmOptions::Epochs`（字段）

```cpp
SizeType Epochs = 200
```

迭代轮数。

#### `LinearSvmOptions::Shuffle`（字段）

```cpp
bool Shuffle = true
```

是否每轮打乱样本顺序。

#### `LinearSvmOptions::Seed`（字段）

```cpp
UInt32 Seed = 42
```

随机种子。

#### `LinearSvmModel`（类型）

```cpp
class LinearSvmModel final {
```

Pegasos 原始形式线性 SVM（二分类，hinge loss + L2）。

#### `LinearSvmModel::Fit`（方法）

```cpp
void Fit(const MlDataView& data, const LinearSvmOptions& options = LinearSvmOptions())
```

用 Pegasos 随机梯度下降训练线性 SVM。

- 参数 `data`：训练数据；标签必须恰好两类。
- 参数 `options`：训练参数。
#### `LinearSvmModel::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已训练时 true。
#### `LinearSvmModel::Weights`（方法）

```cpp
const MlDataView::Row& Weights() const noexcept
```

权重向量。

- 返回：权重。
#### `LinearSvmModel::Bias`（方法）

```cpp
Float64 Bias() const noexcept
```

截距。

- 返回：截距。
#### `LinearSvmModel::TrainingAccuracy`（方法）

```cpp
Float64 TrainingAccuracy() const noexcept
```

训练集分类准确率。

- 返回：[0,1] 准确率。
#### `LinearSvmModel::PredictScore`（方法）

```cpp
Float64 PredictScore(const MlDataView::Row& row) const
```

决策函数值（>=0 判为正类）。

- 参数 `row`：特征向量。
- 返回：决策值。
#### `LinearSvmModel::Predict`（方法）

```cpp
Float64 Predict(const MlDataView::Row& row) const
```

预测类别（返回训练时的原始标签）。

- 参数 `row`：特征向量。
- 返回：类别标签。
#### `LinearSvmModel::Predict`（方法）

```cpp
MlDataView::Row Predict(const MlDataView& data) const
```

预测整表。

- 参数 `data`：数据表。
- 返回：标签向量。
## ASL/MachineLearning/TensorPerfKernels.h

#### `TensorPerfKernels`（类型）

```cpp
class TensorPerfKernels final {
```

张量分块与近似数值内核。

#### `TensorPerfKernels::TensorPerfKernels`（方法）

```cpp
TensorPerfKernels()
```

静态类，禁止实例化。

#### `TensorPerfKernels::TensorPerfKernelsBlockedMatMul4`（方法）

```cpp
static void TensorPerfKernelsBlockedMatMul4(const double* a, const double* b, double* out, SizeType n) noexcept
```

4x4 分块矩阵乘加（寄存器累加 + AVX2 4 路，对比朴素三重循环）。

- 参数 `a`：左矩阵（row-major，维度 n×n）。
- 参数 `b`：右矩阵（row-major，维度 n×n）。
- 参数 `out`：结果矩阵（row-major，维度 n×n）。
- 参数 `n`：矩阵阶数（4 的倍数）。
- 返回：无。
#### `TensorPerfKernels::TensorPerfKernelsApproxInvSqrt`（方法）

```cpp
static double TensorPerfKernelsApproxInvSqrt(double x) noexcept
```

快速倒数平方根（指数折半初值 + 一次 Newton 迭代，相对误差约 1e-3）。

- 参数 `x`：正实数。
- 返回：1 / sqrt(x) 的近似值；x 非正返回 0。
#### `TensorPerfKernels::TensorPerfKernelsSlidingSum`（方法）

```cpp
static void TensorPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
## ASL/MachineLearning/TokenSampler.h

#### `TokenSamplingOptions`（类型）

```cpp
struct TokenSamplingOptions final {
```

采样参数。

#### `TokenSamplingOptions::Temperature`（字段）

```cpp
Float64 Temperature = 1.0
```

温度；≤0 表示贪心。

#### `TokenSamplingOptions::TopK`（字段）

```cpp
UInt32 TopK
```

top-k；0 表示不截断。

#### `TokenSamplingOptions::TopP`（字段）

```cpp
Float64 TopP = 1.0
```

top-p；≤0 或 ≥1 表示不截断。

#### `TokenSampler`（类型）

```cpp
class TokenSampler final {
```

确定性 token 采样器。

#### `TokenSampler::TokenSampler`（方法）

```cpp
explicit TokenSampler(UInt64 seed = 0x123456789ABCDEFull) noexcept : state_(seed)
```

构造采样器。

- 参数 `seed`：随机种子。
#### `TokenSampler::NextUniform`（方法）

```cpp
Float64 NextUniform() noexcept
```

下一个 [0,1) 均匀数。

#### `TokenSampler::Sample`（方法）

```cpp
UInt32 Sample(const Float64* logits, SizeType count, const TokenSamplingOptions& options)
```

按 logits 采样一个 token。

- 参数 `logits`：logits 数组。
- 参数 `count`：token 数。
- 参数 `options`：采样参数。
- 返回：token 下标。
## ASL/MachineLearning/TransformerBlock.h

#### `TransformerBlock`（类型）

```cpp
class TransformerBlock final {
```

Transformer 编码器块：多头自注意力子层 + 位置前馈子层，各带残差与 LayerNorm。 无状态前向（权重在构造时确定），所有 Forward* 方法为 const。

#### `TransformerBlock::Config`（类型）

```cpp
struct Config final {
```

编码器块配置（Vaswani 2017 §3.1 / §3.1.3）。

#### `TransformerBlock::Config::ModelDim`（字段）

```cpp
UInt32 ModelDim = 64
```

模型维度 d_model；必须能被 Heads 整除，默认 64。

#### `TransformerBlock::Config::Heads`（字段）

```cpp
UInt32 Heads = 8
```

注意力头数 h，默认 8（base 模型取值）。

#### `TransformerBlock::Config::FfnDim`（字段）

```cpp
UInt32 FfnDim = 256
```

前馈隐藏维 d_ff，默认 4*ModelDim。

#### `TransformerBlock::Config::Epsilon`（字段）

```cpp
Float64 Epsilon = 1e-5
```

LayerNorm 的防除零项，必须 > 0 且有限，默认 1e-5。

#### `TransformerBlock::TransformerBlock`（方法）

```cpp
explicit TransformerBlock(const Config& config, UInt32 seed = 42) : blockConfig(config) , blockSeed(seed) , valid(false)
```

构造编码器块并按固定 seed 初始化全部权重（含 FFN 的 W1/W2/b1/b2 与 LayerNorm 的 gamma/beta）。

- 参数 `config`：编码器块配置。
- 参数 `seed`：确定性 PRNG 种子，默认 42。
- 说明：为什么 gamma 初始化为 1、beta 初始化为 0：这是 LayerNorm 的恒等起点 （标准化后不引入任何缩放/平移），既符合常见实践，也让"归一化后每行 均值≈0、方差≈1"这一数学性质可直接成立、便于对拍验证。 W1 用 He 缩放 sqrt(2/d_model)（其后接 ReLU），W2 用 Xavier 缩放 sqrt(1/d_ff)，b1/b2 取 0；缩放避免初始激活爆炸。 多头注意力的 W^Q/W^K/W^V/W^O 由 Attention::MultiHeadAttention 内部 以同一 seed 生成，因此整块权重完全由 seed 决定。 Config 非法时不初始化权重，仅把 valid 置 false，所有方法随后返回空矩阵。
#### `TransformerBlock::LayerNorm`（方法）

```cpp
Mathematics::Matrix<Float64> LayerNorm( const Mathematics::Matrix<Float64>& input) const
```

按行（per-token）LayerNorm：gamma*(x-mean)/sqrt(var+eps)+beta。

- 参数 `input`：输入矩阵 [n,ModelDim]。
- 返回：归一化输出 [n,ModelDim]；配置非法或列数不符时为空矩阵。
- 说明：依据 Vaswani 2017 §3.1.2。逐行在特征维上算均值与有偏方差（除以列数， 而非列数-1）。方差用离差平方 E[(x-mean)^2] 计算，避免对大数输入发生 灾难性抵消。输入列数必须等于 ModelDim，否则返回空矩阵。 由于 gamma=1、beta=0 是恒等起点，输出行满足均值≈0、有偏方差≈1。
#### `TransformerBlock::FeedForward`（方法）

```cpp
Mathematics::Matrix<Float64> FeedForward( const Mathematics::Matrix<Float64>& input) const
```

位置前馈网络 FFN(x)=max(0,x W1+b1) W2+b2（ReLU）。

- 参数 `input`：输入矩阵 [n,ModelDim]。
- 返回：输出矩阵 [n,ModelDim]；配置非法或列数不符时为空矩阵。
- 说明：依据 Vaswani 2017 §3.1.3。W1 为 [ModelDim,FfnDim]、b1 为 [1,FfnDim]、 W2 为 [FfnDim,ModelDim]、b2 为 [1,ModelDim]。偏置按行广播（Matrix 的 operator+ 要求形状完全相同，故在 Implementation 中手动逐行相加）。 ReLU 提供非线性；无 dropout 以保证确定性。
#### `TransformerBlock::Forward`（方法）

```cpp
Mathematics::Matrix<Float64> Forward( const Mathematics::Matrix<Float64>& input) const
```

单个编码器块前向：x = LayerNorm(x+MHA(x)); out = LayerNorm(x+FFN(x))。

- 参数 `input`：输入序列 [n,ModelDim]。
- 返回：编码器输出 [n,ModelDim]；任一子层失败时为空矩阵。
- 说明：依据 Vaswani 2017 §3.1 的"Post-LN"子层连接顺序：每个子层输出先与输入 做残差相加，再做 LayerNorm。残差用 Matrix 自带的逐元素 operator+（见 Matrix.h：operator+ 对同形状矩阵逐元素相加），无需另行实现。 多头注意力由 Attention::MultiHeadAttention 以本块的 seed 计算， 因此同 seed 下整块输出逐元素可复现。不使用 dropout。
#### `TransformerBlock::ForwardStacked`（方法）

```cpp
Mathematics::Matrix<Float64> ForwardStacked( const Mathematics::Matrix<Float64>& input, UInt32 layers) const
```

多层堆叠：把同一个编码器块连续应用 layers 次。

- 参数 `input`：输入序列 [n,ModelDim]。
- 参数 `layers`：堆叠层数。
- 返回：堆叠输出 [n,ModelDim]；配置非法或任一层失败时为空矩阵。
- 说明：选择"同一套权重复用 L 次（weight tying / 参数共享）"而非每层独立权重： 本类只有一个权重集，堆叠时反复调用 Forward 即可，参数量不随层数增长， 实现简单且确定性明确。若需每层独立权重，应构造 L 个独立 TransformerBlock 并串联，这属于调用方的编排职责。 layers==0 时返回输入本身（恒等映射）。
#### `TransformerBlock::ParameterCount`（方法）

```cpp
UInt32 ParameterCount() const noexcept
```

返回可训练参数总量；配置非法时返回 0。

- 返回：参数个数（UInt32）。
- 说明：计数口径：多头注意力 4*d_model^2（W^Q/W^K/W^V/W^O，由 Attention 内部生成） + FFN 的 d_model*d_ff + d_ff + d_ff*d_model + d_model + LayerNorm 的 gamma(d_model) + beta(d_model)。
## ASL/MachineLearning/TransformerDecoder.h

#### `TransformerDecoder`（类型）

```cpp
class TransformerDecoder final {
```

Transformer 解码器块：因果多头自注意力子层 +（可选）交叉注意力子层 + 位置前馈子层，三层均为"残差 + LayerNorm"的 Post-LN 结构（§3.1）。 权重在构造时由 seed 一次性决定，所有公开前向方法均为 const 且无状态。

#### `TransformerDecoder::Config`（类型）

```cpp
struct Config final {
```

解码器块配置（Vaswani 2017 §3.1 / §3.1.2 / §3.1.3）。

#### `TransformerDecoder::Config::ModelDim`（字段）

```cpp
UInt32 ModelDim = 64
```

模型维度 d_model；必须能被 Heads 整除，默认 64。

#### `TransformerDecoder::Config::Heads`（字段）

```cpp
UInt32 Heads = 8
```

注意力头数 h，默认 8（base 模型取值）。

#### `TransformerDecoder::Config::FfnDim`（字段）

```cpp
UInt32 FfnDim = 256
```

前馈隐藏维 d_ff，默认 256（约 4*d_model）。

#### `TransformerDecoder::Config::Epsilon`（字段）

```cpp
Float64 Epsilon = 1e-5
```

LayerNorm 防除零项，必须 > 0 且有限，默认 1e-5。

#### `TransformerDecoder::Config::UseCrossAttention`（字段）

```cpp
bool UseCrossAttention = true
```

是否启用交叉注意力子层；false 时跳过该子层，用于纯自回归语言解码。

#### `TransformerDecoder::TransformerDecoder`（方法）

```cpp
explicit TransformerDecoder(const Config& config, UInt32 seed = 42) : decoderConfig(config) , valid(false) , block(TransformerBlock::Config{ config.ModelDim, config.Heads, config.FfnDim, config.Epsilon}, seed)
```

构造解码器块并以固定 seed 初始化全部权重（自注意力与交叉注意力各四块 [ModelDim,ModelDim] 投影矩阵；FFN 与 LayerNorm 由内部 TransformerBlock 生成）。

- 参数 `config`：解码器块配置。
- 参数 `seed`：确定性 PRNG 种子，默认 42。
- 说明：为什么八块投影矩阵用同一个 engine 依序生成：顺序固定本身即可复现性的一部分， 且保证 self 与 cross 的 W^Q/W^K/W^V/W^O 互不相等，两个子层学到不同的投影。 标准差取 0.02 与 Attention::MultiHeadAttention 一致，避免初始 softmax 饱和。 Config 非法时不初始化权重、valid 置 false，之后所有方法返回空矩阵。
#### `TransformerDecoder::Forward`（方法）

```cpp
Mathematics::Matrix<Float64> Forward( const Mathematics::Matrix<Float64>& target, const Mathematics::Matrix<Float64>& source) const
```

完整解码器块前向：因果自注意力 →（可选）交叉注意力 → FFN， 每个子层后接残差与 LayerNorm（Vaswani 2017 §3.1）。

- 参数 `target`：目标序列 [n,ModelDim]。
- 参数 `source`：源序列 [m,ModelDim]，交叉注意力的 K/V 来源。
- 返回：解码输出 [n,ModelDim]；输入非法时为空矩阵。
- 说明：输出 [target.RowCount, ModelDim]。source 列数必须等于 ModelDim； UseCrossAttention=false 时忽略 source。任一步维度非法返回空矩阵。
#### `TransformerDecoder::Forward`（方法）

```cpp
Mathematics::Matrix<Float64> Forward( const Mathematics::Matrix<Float64>& target) const
```

无源序列的纯自回归解码：等价于以空 source 调用双参数 Forward。

- 参数 `target`：目标序列 [n,ModelDim]。
- 返回：解码输出 [n,ModelDim]；不适用或输入非法时为空矩阵。
- 说明：当 UseCrossAttention=true 时交叉注意力必须有 K/V，空 source 会导致 维度检查失败并返回空矩阵；故本重载仅在 UseCrossAttention=false 时可用 （即"UseCrossAttention 为 false 或 source 为空"的契约）。
#### `TransformerDecoder::Step`（方法）

```cpp
Mathematics::Matrix<Float64> Step( const Mathematics::Matrix<Float64>& prefix, const Mathematics::Matrix<Float64>& newToken, const Mathematics::Matrix<Float64>& source) const
```

单步增量解码：已生成前缀 + 一个新 token（1 行），返回 1 行输出。

- 参数 `prefix`：已生成前缀 [p,ModelDim]，可为空。
- 参数 `newToken`：新 token [1,ModelDim]。
- 参数 `source`：源序列 [m,ModelDim]，UseCrossAttention=false 时忽略。
- 返回：单步输出 [1,ModelDim]；输入非法时为空矩阵。
- 说明：为什么拼接后复用整段前向而不是做 KV 缓存：因果注意力保证第 i 行只依赖 j<=i 的键/值，前缀表示在追加新 token 后保持不变，因此拼接法与 Forward(prefix+newToken, source) 的最后一行逐元素严格相等；KV 缓存若与 全序列投影/归一化口径不一致则会产生偏差，这里以正确性优先，不做缓存优化。 prefix 允许为空（表示从第一个 token 开始）；newToken 必须为 1 行且列数为 ModelDim。Step 的返回形状恒为 [1,ModelDim]。
#### `TransformerDecoder::ParameterCount`（方法）

```cpp
UInt32 ParameterCount() const noexcept
```

返回参与计算的可训练参数总量；配置非法时返回 0。

- 返回：参数个数（UInt32）。
- 说明：计数口径（依据 Vaswani 2017 §3.1 的块结构）： 自注意力 4*d_model^2 +（启用时）交叉注意力 4*d_model^2 + FFN 的 d_model*d_ff + d_ff + d_ff*d_model + d_model + LayerNorm 的 gamma(d_model) + beta(d_model)。 复用的内部 TransformerBlock 构造时会额外生成一套其自身未使用的注意力 投影权重（4*d_model^2），本解码器从不调用其 Forward，故不计入有效参数量； 三处 LayerNorm 共用 TransformerBlock 的一对恒等 gamma/beta（gamma=1,beta=0）， 故只计一对而非三对。
#### `TransformerDecoder::IsCausalMaskCorrect`（方法）

```cpp
static bool IsCausalMaskCorrect( const Mathematics::Matrix<Float64>& attentionWeights)
```

检查注意力权重矩阵是否为合法因果掩码：上三角（列下标 > 行下标）必须全为 0。

- 参数 `attentionWeights`：注意力权重矩阵 [n,m]。
- 返回：上三角全为 0 时 true，否则 false。
- 说明：因果性要求位置 i 对 j>i 的注意力权重严格为 0（Vaswani 2017 §3.1）。 掩码经稳定 softmax 后被屏蔽位置指数下溢为 0，故用容差 1e-12 判定即可； 空矩阵不含任何有效权重，返回 false。检查覆盖任意 [n,m] 形状。
## ASL/MachineLearning/Transforms.h

#### `MinMaxNormalizer`（类型）

```cpp
class MinMaxNormalizer final {
```

把每列线性缩放到 [0,1]。

#### `MinMaxNormalizer::Fit`（方法）

```cpp
void Fit(const MlDataView& data)
```

从数据表统计每列的最小/最大值。

- 参数 `data`：训练数据。
#### `MinMaxNormalizer::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已拟合时 true。
#### `MinMaxNormalizer::Minimum`（方法）

```cpp
const MlDataView::Row& Minimum() const noexcept
```

每列最小值。

- 返回：最小值向量。
#### `MinMaxNormalizer::Maximum`（方法）

```cpp
const MlDataView::Row& Maximum() const noexcept
```

每列最大值。

- 返回：最大值向量。
#### `MinMaxNormalizer::Transform`（方法）

```cpp
MlDataView::Row Transform(const MlDataView::Row& row) const
```

变换单行。

- 参数 `row`：原始特征。
- 返回：缩放后的特征。
#### `MinMaxNormalizer::Transform`（方法）

```cpp
MlDataView Transform(const MlDataView& data) const
```

变换整表（保留标签）。

- 参数 `data`：数据表。
- 返回：新表。
#### `MeanVarianceNormalizer`（类型）

```cpp
class MeanVarianceNormalizer final {
```

标准化（z-score）：每列减去均值、除以总体标准差。

#### `MeanVarianceNormalizer::Fit`（方法）

```cpp
void Fit(const MlDataView& data)
```

从数据表统计每列均值与总体标准差（忽略 NaN）。

- 参数 `data`：训练数据。
#### `MeanVarianceNormalizer::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已拟合时 true。
#### `MeanVarianceNormalizer::Mean`（方法）

```cpp
const MlDataView::Row& Mean() const noexcept
```

每列均值。

- 返回：均值向量。
#### `MeanVarianceNormalizer::StandardDeviation`（方法）

```cpp
const MlDataView::Row& StandardDeviation() const noexcept
```

每列总体标准差。

- 返回：标准差向量。
#### `MeanVarianceNormalizer::Transform`（方法）

```cpp
MlDataView::Row Transform(const MlDataView::Row& row) const
```

变换单行。

- 参数 `row`：原始特征。
- 返回：标准化后的特征。
#### `MeanVarianceNormalizer::Transform`（方法）

```cpp
MlDataView Transform(const MlDataView& data) const
```

变换整表（保留标签）。

- 参数 `data`：数据表。
- 返回：新表。
#### `MissingValueImputer`（类型）

```cpp
class MissingValueImputer final {
```

用列均值填补缺失值（NaN）。

#### `MissingValueImputer::Fit`（方法）

```cpp
void Fit(const MlDataView& data)
```

统计每列均值。

- 参数 `data`：训练数据。
#### `MissingValueImputer::Transform`（方法）

```cpp
MlDataView::Row Transform(const MlDataView::Row& row) const
```

把 NaN 换成对应列的均值。

- 参数 `row`：原始特征。
- 返回：填补后的特征。
#### `OneHotEncoder`（类型）

```cpp
class OneHotEncoder final {
```

离散类别 → one-hot 向量（类别按升序编号）。

#### `OneHotEncoder::Fit`（方法）

```cpp
void Fit(const MlDataView::Row& column)
```

从一列数值中学习类别集合。

- 参数 `column`：类别列。
#### `OneHotEncoder::CategoryCount`（方法）

```cpp
SizeType CategoryCount() const noexcept
```

类别数量。

- 返回：类别数。
#### `OneHotEncoder::Encode`（方法）

```cpp
MlDataView::Row Encode(Float64 value) const
```

把一个类别值编码成 one-hot 向量；未知类别返回全 0。

- 参数 `value`：类别值。
- 返回：长度等于类别数的向量。
#### `OneHotEncoder::TransformColumn`（方法）

```cpp
MlDataView TransformColumn(const MlDataView& data, SizeType column) const
```

把表中某一列展开成若干 one-hot 列。

- 参数 `data`：数据表。
- 参数 `column`：要展开的列下标。
- 返回：新表（其它列原样保留）。
#### `PolynomialFeatures`（类型）

```cpp
class PolynomialFeatures final {
```

二次多项式特征展开（含常数项、平方项、交叉项）。

#### `PolynomialFeatures::Expand`（方法）

```cpp
static MlDataView::Row Expand(const MlDataView::Row& row, SizeType degree = 2)
```

展开一行特征。

- 参数 `row`：原始特征。
- 参数 `degree`：1 = 常数 + 线性项；2（默认）再加平方与交叉项。
- 返回：展开后的特征。
## ASL/MachineLearning/WordPieceTokenizer.h

#### `WordPieceTokenizer`（类型）

```cpp
class WordPieceTokenizer final {
```

WordPiece 分词器。

#### `WordPieceTokenizer::UnknownId`（字段）

```cpp
static constexpr UInt32 UnknownId
```

[UNK] 的固定 id。

#### `WordPieceTokenizer::WordPieceTokenizer`（方法）

```cpp
WordPieceTokenizer()
```

构造 `WordPieceTokenizer`：按参数初始化实例。

#### `WordPieceTokenizer::BuildVocabulary`（方法）

```cpp
static bool BuildVocabulary( const Collections::List<U8String>& pieces, Collections::Dictionary<U8String, UInt32>& vocabulary) noexcept
```

由有序 piece 列表构建词表（下标即 id）。

#### `WordPieceTokenizer::Encode`（方法）

```cpp
static bool Encode(U8StringView word, const Collections::Dictionary<U8String, UInt32>& vocabulary, Collections::List<UInt32>& ids) noexcept
```

贪心最长匹配编码。

#### `WordPieceTokenizer::Decode`（方法）

```cpp
static bool Decode(const Collections::List<UInt32>& ids, const Collections::List<U8String>& pieces, U8String& output) noexcept
```

把 id 序列解码成字符串（按 piece 拼接）。
