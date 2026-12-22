# ASL API 参考 · Algorithms

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 197 |
| 类型 / 别名 | 301 |
| 方法 / 函数 | 1229 |
| 字段 | 206 |
| 枚举值 | 19 |
| 符号总数 | 1755 |
| 已文档化 | 1755 |

## 头文件

- `ASL/Algorithms/AbsentValue.h`
- `ASL/Algorithms/AdaptiveHeapSort.h`
- `ASL/Algorithms/AdvancedStringAlgorithms.h`
- `ASL/Algorithms/Algorithm.h`
- `ASL/Algorithms/Algorithms.h`
- `ASL/Algorithms/ApproximateSearch.h`
- `ASL/Algorithms/ArticulationAndBridges.h`
- `ASL/Algorithms/AssignmentProblem.h`
- `ASL/Algorithms/AvlTreeOrderedSet.h`
- `ASL/Algorithms/BTreeMap.h`
- `ASL/Algorithms/BallTree.h`
- `ASL/Algorithms/BinaryLifting.h`
- `ASL/Algorithms/BinaryTrie.h`
- `ASL/Algorithms/BipartiteMatching.h`
- `ASL/Algorithms/BurrowsWheeler.h`
- `ASL/Algorithms/CartesianTree.h`
- `ASL/Algorithms/CentroidDecomposition.h`
- `ASL/Algorithms/ChebyshevPolynomial.h`
- `ASL/Algorithms/CombinationNext.h`
- `ASL/Algorithms/CombinatorialOptimization.h`
- `ASL/Algorithms/ConsistentHashing.h`
- `ASL/Algorithms/ContinuedFraction.h`
- `ASL/Algorithms/ConvexHullTrick.h`
- `ASL/Algorithms/DifferenceArray.h`
- `ASL/Algorithms/DifferenceConstraints.h`
- `ASL/Algorithms/DinicMaxFlow.h`
- `ASL/Algorithms/DisjointSparseTable.h`
- `ASL/Algorithms/DominatorTree.h`
- `ASL/Algorithms/DoubleArrayTrie.h`
- `ASL/Algorithms/DuplicateDetect.h`
- `ASL/Algorithms/DynamicConnectivity.h`
- `ASL/Algorithms/EulerianPath.h`
- `ASL/Algorithms/ExactCover.h`
- `ASL/Algorithms/FastWalshHadamard.h`
- `ASL/Algorithms/FmIndex.h`
- `ASL/Algorithms/FractalTreeIndex.h`
- `ASL/Algorithms/GcdLcm.h`
- `ASL/Algorithms/GlobalMinCut.h`
- `ASL/Algorithms/GomoryHuTree.h`
- `ASL/Algorithms/GraphAlgorithms.h`
- `ASL/Algorithms/GraphColoring.h`
- `ASL/Algorithms/GraphKernels.h`
- `ASL/Algorithms/GraphTheory.h`
- `ASL/Algorithms/GrayCode.h`
- `ASL/Algorithms/Hashing.h`
- `ASL/Algorithms/HeavyLightDecomposition.h`
- `ASL/Algorithms/HilbertCurve.h`
- `ASL/Algorithms/HyperLogLogLite.h`
- `ASL/Algorithms/IntPower.h`
- `ASL/Algorithms/IntervalUnion.h`
- `ASL/Algorithms/IntroSortLite.h`
- `ASL/Algorithms/IsPrime.h`
- `ASL/Algorithms/KShortestPaths.h`
- `ASL/Algorithms/KthSmallest.h`
- `ASL/Algorithms/LevenshteinAutomaton.h`
- `ASL/Algorithms/LiChaoTree.h`
- `ASL/Algorithms/LinearBasis.h`
- `ASL/Algorithms/LinearSorts.h`
- `ASL/Algorithms/LinkCutTree.h`
- `ASL/Algorithms/LocalitySensitive.h`
- `ASL/Algorithms/LongestRun.h`
- `ASL/Algorithms/LyndonFactorization.h`
- `ASL/Algorithms/Manacher.h`
- `ASL/Algorithms/MaxProductSubarray.h`
- `ASL/Algorithms/MaxSubarraySum.h`
- `ASL/Algorithms/MaximalClique.h`
- `ASL/Algorithms/MaximumClique.h`
- `ASL/Algorithms/MaximumIndependentSet.h`
- `ASL/Algorithms/MedianStream.h`
- `ASL/Algorithms/MergeSortTree.h`
- `ASL/Algorithms/MergeSorted.h`
- `ASL/Algorithms/MerkleTree.h`
- `ASL/Algorithms/MetricIndex.h`
- `ASL/Algorithms/MinCostMaxFlow.h`
- `ASL/Algorithms/MinHash.h`
- `ASL/Algorithms/MinMaxPair.h`
- `ASL/Algorithms/MinimumArborescence.h`
- `ASL/Algorithms/MinimumMeanCycle.h`
- `ASL/Algorithms/MiscAlgorithms.h`
- `ASL/Algorithms/MisraGries.h`
- `ASL/Algorithms/MoAlgorithm.h`
- `ASL/Algorithms/ModularExponent.h`
- `ASL/Algorithms/Monotonic.h`
- `ASL/Algorithms/MortonCode.h`
- `ASL/Algorithms/MoveToFront.h`
- `ASL/Algorithms/MovingAverage.h`
- `ASL/Algorithms/NextPermutation.h`
- `ASL/Algorithms/Octree.h`
- `ASL/Algorithms/OrderStatisticTree.h`
- `ASL/Algorithms/PalindromeCount.h`
- `ASL/Algorithms/PeakElement.h`
- `ASL/Algorithms/PolynomialAlgorithms.h`
- `ASL/Algorithms/PolynomialInterpolation.h`
- `ASL/Algorithms/PrefixXor.h`
- `ASL/Algorithms/RadixSort.h`
- `ASL/Algorithms/RadixSortLsd.h`
- `ASL/Algorithms/RadixTree.h`
- `ASL/Algorithms/RangeStructures.h`
- `ASL/Algorithms/RangeSum.h`
- `ASL/Algorithms/RendezvousHashing.h`
- `ASL/Algorithms/ReservoirSampling.h`
- `ASL/Algorithms/RotateRight.h`
- `ASL/Algorithms/Search.h`
- `ASL/Algorithms/SearchTrees.h`
- `ASL/Algorithms/SegmentTree.h`
- `ASL/Algorithms/SegmentTree2D.h`
- `ASL/Algorithms/SegmentTreeBeats.h`
- `ASL/Algorithms/SequenceAlgorithms.h`
- `ASL/Algorithms/SimplexNoise.h`
- `ASL/Algorithms/SingleNumber.h`
- `ASL/Algorithms/Sort.h`
- `ASL/Algorithms/SortedInsertPosition.h`
- `ASL/Algorithms/Sorting.h`
- `ASL/Algorithms/SpaceFilling.h`
- `ASL/Algorithms/SparseTable.h`
- `ASL/Algorithms/SpatialIndex.h`
- `ASL/Algorithms/StableMatching.h`
- `ASL/Algorithms/StockProfit.h`
- `ASL/Algorithms/StreamingSketches.h`
- `ASL/Algorithms/StringMatching.h`
- `ASL/Algorithms/StronglyConnectedComponents.h`
- `ASL/Algorithms/SubsetSumBits.h`
- `ASL/Algorithms/SubsetTransform.h`
- `ASL/Algorithms/SuffixArray.h`
- `ASL/Algorithms/SuffixAutomaton.h`
- `ASL/Algorithms/SuffixTree.h`
- `ASL/Algorithms/TernarySearchTree.h`
- `ASL/Algorithms/ThreeSumCount.h`
- `ASL/Algorithms/TimSortLite.h`
- `ASL/Algorithms/TopKHeap.h`
- `ASL/Algorithms/TravelingSalesman.h`
- `ASL/Algorithms/TreapMap.h`
- `ASL/Algorithms/TreeIsomorphism.h`
- `ASL/Algorithms/TrieAndKeyValue.h`
- `ASL/Algorithms/UnionFind.h`
- `ASL/Algorithms/UniqueInPlace.h`
- `ASL/Algorithms/ZAlgorithm.h`
- `ASL/Algorithms/ZOrderMorton.h`
- `ASL/Algorithms/ZobristHash.h`
- `Extension/Algorithms/ArraySweepClassics.h`
- `Extension/Algorithms/ArrayTwoPointer.h`
- `Extension/Algorithms/BacktrackingClassics.h`
- `Extension/Algorithms/BinPacking.h`
- `Extension/Algorithms/BinarySearchClassics.h`
- `Extension/Algorithms/BinaryTreeClassics.h`
- `Extension/Algorithms/BitClassics.h`
- `Extension/Algorithms/BitonicSort.h`
- `Extension/Algorithms/CandyDistribution.h`
- `Extension/Algorithms/ConsecutiveSequence.h`
- `Extension/Algorithms/DpClassicsII.h`
- `Extension/Algorithms/DynamicProgrammingClassics.h`
- `Extension/Algorithms/EggDropping.h`
- `Extension/Algorithms/FlowShopScheduling.h`
- `Extension/Algorithms/GameOfLife.h`
- `Extension/Algorithms/GameTheoryClassics.h`
- `Extension/Algorithms/GasStation.h`
- `Extension/Algorithms/GreedyIntervalClassics.h`
- `Extension/Algorithms/GridComponentClassics.h`
- `Extension/Algorithms/GridPathClassics.h`
- `Extension/Algorithms/GridSearchClassics.h`
- `Extension/Algorithms/HashPrefixClassics.h`
- `Extension/Algorithms/HeapProblemClassics.h`
- `Extension/Algorithms/ImpartialGames.h`
- `Extension/Algorithms/IntervalScheduling.h`
- `Extension/Algorithms/IntervalSweepClassics.h`
- `Extension/Algorithms/JobSequencing.h`
- `Extension/Algorithms/JumpGame.h`
- `Extension/Algorithms/KnightTour.h`
- `Extension/Algorithms/MajorityElement.h`
- `Extension/Algorithms/MathClassics.h`
- `Extension/Algorithms/MatrixAndIntervalClassics.h`
- `Extension/Algorithms/MatrixChain.h`
- `Extension/Algorithms/MatrixDpClassics.h`
- `Extension/Algorithms/MatrixSearchClassics.h`
- `Extension/Algorithms/MaxSubarray.h`
- `Extension/Algorithms/MazeGenerator.h`
- `Extension/Algorithms/MonotonicStackClassics.h`
- `Extension/Algorithms/MonotonicWindowClassics.h`
- `Extension/Algorithms/PolylineSimplification.h`
- `Extension/Algorithms/RainWater.h`
- `Extension/Algorithms/RectangleClassics.h`
- `Extension/Algorithms/SlidingPuzzle.h`
- `Extension/Algorithms/SlidingWindowClassics.h`
- `Extension/Algorithms/SlidingWindowClassicsII.h`
- `Extension/Algorithms/StackGreedyClassics.h`
- `Extension/Algorithms/StackListClassics.h`
- `Extension/Algorithms/StockTrading.h`
- `Extension/Algorithms/StringClassics.h`
- `Extension/Algorithms/StringDpClassics.h`
- `Extension/Algorithms/StringGreedyClassics.h`
- `Extension/Algorithms/StringParseClassics.h`
- `Extension/Algorithms/SubarrayClassics.h`
- `Extension/Algorithms/TaskScheduling.h`
- `Extension/Algorithms/TicTacToeSolver.h`
- `Extension/Algorithms/TopologicalSortClassics.h`
- `Extension/Algorithms/UnionFindClassics.h`
- `Extension/Algorithms/WaterJug.h`

## ASL/Algorithms/AbsentValue.h

#### `AbsentValue`（类型）

```cpp
class AbsentValue final {
```

缺失整数查找工具。

#### `AbsentValue::AbsentValue`（方法）

```cpp
AbsentValue()
```

静态类，禁止实例化。

#### `AbsentValue::Find`（方法）

```cpp
static bool Find(const UInt32* numbers, SizeType count, UInt32& missing) noexcept
```

查找 0..count 排序/乱序集合中缺失的值。

- 参数 `numbers`：包含 count 个元素的值数组。
- 参数 `count`：数组长度。
- 参数 `missing`：输出缺失值。
- 返回：参数合法返回 true；空集合缺失 0。
## ASL/Algorithms/AdvancedStringAlgorithms.h

#### `LyndonPart`（类型）

```cpp
struct LyndonPart {
```

一个 Lyndon 词的区间。

#### `LyndonPart::Start`（字段）

```cpp
SizeType Start
```

起始下标。

#### `LyndonPart::Length`（字段）

```cpp
SizeType Length
```

长度。

#### `LyndonFactorization`（类型）

```cpp
class LyndonFactorization final {
```

Lyndon 分解（Duval 算法）。

#### `LyndonFactorization::LyndonFactorization`（方法）

```cpp
LyndonFactorization()
```

构造 `LyndonFactorization`：按参数初始化实例。

#### `LyndonFactorization::Decompose`（方法）

```cpp
static std::vector<LyndonPart> Decompose(const char* data, SizeType size)
```

对字符序列做 Lyndon 分解。

- 参数 `data`：字符起始。
- 参数 `size`：字符数。
- 返回：按出现顺序的区间列表。
#### `BurrowsWheeler`（类型）

```cpp
class BurrowsWheeler final {
```

BWT 变换器。

#### `BurrowsWheeler::BurrowsWheeler`（方法）

```cpp
BurrowsWheeler()
```

构造 `BurrowsWheeler`：按参数初始化实例。

#### `BurrowsWheeler::Transform`（方法）

```cpp
static std::vector<char> Transform(const std::vector<char>& text)
```

BWT 正变换。

- 参数 `text`：原文（不含哨兵）。
- 返回：变换结果；含哨兵的 BWT 串。
#### `BurrowsWheeler::Inverse`（方法）

```cpp
static std::vector<char> Inverse(const std::vector<char>& transformed)
```

BWT 逆变换（LF 映射，O(n + 256)）。

- 参数 `transformed`：BWT 串（含哨兵 $）。
- 返回：原文（不含哨兵）；失败返回空。
- 说明：原实现用「反复把 L 列前置到每行再排序」重建 BWT 矩阵。每行 `insert(begin)` 是 O(n) 内存搬移，排序比较又是 O(n)，实测 n=20/50/100 分别是 0.011/0.063/0.262 ms——接近 O(n³)。 LF 映射只需三步：统计字符起始位置 C[c]、每行同字符的 0-based 出现序号、LF[i] = C[L[i]] + rank(L[i], i)。从哨兵行回溯 n−1 步 即得到原文。与定义式实现做了随机串对拍，输出逐字节一致。
#### `StringMatching`（类型）

```cpp
class StringMatching final {
```

单模式字符串匹配。

#### `StringMatching::StringMatching`（方法）

```cpp
StringMatching()
```

构造 `StringMatching`：按参数初始化实例。

#### `StringMatching::PrefixFunction`（方法）

```cpp
static void PrefixFunction(StringView pattern, SizeType* output) noexcept
```

计算 KMP 前缀函数 pi（pi[i] 为 p[0..i] 的最长真前后缀长度）。

- 参数 `pattern`：模式串。
- 参数 `output`：输出数组（容量 >= 模式长度）。
- 说明：单独暴露是因为"最短回文""字符串周期"等问题都要用它， 没必要各自再写一遍边界容易错的递推。
#### `StringMatching::KmpSearch`（方法）

```cpp
static Int32 KmpSearch(StringView text, StringView pattern) noexcept
```

KMP 首次匹配位置。

- 参数 `text`：主串。
- 参数 `pattern`：模式串。
- 返回：首次出现下标；未命中 -1。
#### `StringMatching::RabinKarpSearch`（方法）

```cpp
static Int32 RabinKarpSearch(StringView text, StringView pattern) noexcept
```

Rabin-Karp 首次匹配位置（滚动哈希 + 精确校验）。

#### `StringMatching::BoyerMooreHorspoolSearch`（方法）

```cpp
static Int32 BoyerMooreHorspoolSearch(StringView text, StringView pattern) noexcept
```

Boyer-Moore-Horspool 首次匹配位置。

#### `ApproximateMatch`（类型）

```cpp
struct ApproximateMatch final {
```

一次近似命中：模式与某处文本后缀的编辑距离不超过上限。

#### `ApproximateMatch::End`（字段）

```cpp
SizeType End
```

匹配的结束字符下标（含）。

#### `ApproximateMatch::Distance`（字段）

```cpp
SizeType Distance
```

模式与该处文本后缀的最小编辑距离。

#### `ApproximateSearch`（类型）

```cpp
class ApproximateSearch final {
```

在文本中查找与模式编辑距离不超过上限的全部位置。

- 说明：无状态工具类。命中按结束位置升序，每个结束位置只有一个最小距离。 若调用方需要固定长度窗口的相似度，应自行用 `Text::StringSimilarity::Levenshtein` 逐窗计算。
#### `ApproximateSearch::FindAll`（方法）

```cpp
static SizeType FindAll(const String& text, const String& pattern, SizeType maxErrors, Collections::List<ApproximateMatch>& results, String& error)
```

查找全部近似命中。

- 参数 `text`：文本。
- 参数 `pattern`：模式，不能为空。
- 参数 `maxErrors`：允许的最大编辑距离。
- 参数 `results`：输出容器，调用前清空。
- 参数 `error`：失败原因；成功时清空。
- 返回：成功返回命中数。
- 说明：空模式会在每个位置"命中"距离 0，对调用方几乎总是意外结果，因此拒绝。 maxErrors 大于模式长度时语义不变，只是允许更多插入/删除。
#### `ApproximateSearch::FindBest`（方法）

```cpp
static bool FindBest(const String& text, const String& pattern, SizeType maxErrors, ApproximateMatch& best, String& error)
```

查找最佳（编辑距离最小）的近似命中。

- 参数 `text`：文本。
- 参数 `pattern`：模式。
- 参数 `maxErrors`：允许的最大编辑距离。
- 参数 `best`：输出最佳命中；无命中时保持默认值。
- 参数 `error`：失败原因。
- 返回：找到返回 true。
- 说明：距离相同时取最早结束的位置，使结果对同一输入确定，不会因扫描顺序变化 而漂移。
#### `MoveToFront`（类型）

```cpp
class MoveToFront final {
```

Move-To-Front 编解码器。

#### `MoveToFront::MoveToFront`（方法）

```cpp
MoveToFront()
```

构造 `MoveToFront`：按参数初始化实例。

#### `MoveToFront::Encode`（方法）

```cpp
static std::vector<UInt8> Encode(const std::vector<UInt8>& data)
```

编码。

- 参数 `data`：字节序列。
- 返回：MTF 索引序列（每项 0..255）。
#### `MoveToFront::Decode`（方法）

```cpp
static std::vector<UInt8> Decode(const std::vector<UInt8>& codes)
```

解码。

- 参数 `codes`：MTF 索引序列。
- 返回：恢复的字节序列。
## ASL/Algorithms/Algorithm.h

#### `Sequence`（类型）

```cpp
class Sequence {
```

类型 `Sequence`：职责与用法见下列公开成员。

#### `Sequence::MinElement`（方法）

```cpp
static inline const T& MinElement(const T& a, const T& b, Compare compare = Compare())
```

提供 `MinElement` 相关的功能；具体语义见实现。

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::MaxElement`（方法）

```cpp
static inline const T& MaxElement(const T& a, const T& b, Compare compare = Compare())
```

提供 `MaxElement` 相关的功能；具体语义见实现。

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::CompareThreeWay`（方法）

```cpp
static inline int CompareThreeWay(const T& a, const T& b, Compare compare = Compare())
```

三向比较：一次调用同时得出 < / == / >

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::AllOf`（方法）

```cpp
static inline bool AllOf(Iterator first, Iterator last, UnaryPredicate predicate)
```

提供 `AllOf` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::AnyOf`（方法）

```cpp
static inline bool AnyOf(Iterator first, Iterator last, UnaryPredicate predicate)
```

提供 `AnyOf` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::NoneOf`（方法）

```cpp
static inline bool NoneOf(Iterator first, Iterator last, UnaryPredicate predicate)
```

提供 `NoneOf` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::ForEach`（方法）

```cpp
static UnaryFunction ForEach(Iterator first, Iterator last, UnaryFunction function)
```

提供 `ForEach` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Find`（方法）

```cpp
static inline Iterator Find(Iterator first, Iterator last, const T& value)
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Sequence::FindIf`（方法）

```cpp
static inline Iterator FindIf(Iterator first, Iterator last, UnaryPredicate predicate)
```

提供 `FindIf` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Sequence::Count`（方法）

```cpp
static inline SizeType Count(Iterator first, Iterator last, const T& value)
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `Sequence::CountIf`（方法）

```cpp
static inline SizeType CountIf(Iterator first, Iterator last, UnaryPredicate predicate)
```

返回 `CountIf` 表示的计数或容量；空对象返回 0。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `Sequence::Accumulate`（方法）

```cpp
static inline T Accumulate(Iterator first, Iterator last, T initial)
```

提供 `Accumulate` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `initial`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Accumulate`（方法）

```cpp
static inline T Accumulate(Iterator first, Iterator last, T initial, BinaryOperation operation)
```

提供 `Accumulate` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `initial`：其类型与用途由方法签名决定。
- 参数 `operation`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Copy`（方法）

```cpp
static OutputIterator Copy(InputIterator first, InputIterator last, OutputIterator destination)
```

提供 `Copy` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Transform`（方法）

```cpp
static OutputIterator Transform(InputIterator first, InputIterator last, OutputIterator destination, UnaryOperation operation)
```

函数 `Transform`：按参数完成对应操作。

- 参数 `first`：输入参数 `first`。
- 参数 `last`：输入参数 `last`。
- 参数 `destination`：输入参数 `destination`。
- 参数 `operation`：输入参数 `operation`。
- 返回：操作结果。
#### `Sequence::Fill`（方法）

```cpp
static void Fill(Iterator first, Iterator last, const T& value)
```

提供 `Fill` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Generate`（方法）

```cpp
static void Generate(Iterator first, Iterator last, Generator generator)
```

构造并返回 `Generate` 描述的新实例或结果。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `generator`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Equal`（方法）

```cpp
static inline bool Equal(Iterator1 first1, Iterator1 last1, Iterator2 first2)
```

提供 `Equal` 相关的功能；具体语义见实现。

- 参数 `first1`：其类型与用途由方法签名决定。
- 参数 `last1`：其类型与用途由方法签名决定。
- 参数 `first2`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::BinarySearch`（方法）

```cpp
static inline bool BinarySearch(Iterator first, Iterator last, const T& value, Iterator& found, Compare compare = Compare())
```

在已排序区间内二分查找；找到返回 true 并写入位置

#### `Sequence::LowerBound`（方法）

```cpp
static inline Iterator LowerBound(Iterator first, Iterator last, const T& value, Compare compare = Compare())
```

第一个“不小于 value”的位置

#### `Sequence::UpperBound`（方法）

```cpp
static inline Iterator UpperBound(Iterator first, Iterator last, const T& value, Compare compare = Compare())
```

第一个“大于 value”的位置

#### `Sequence::IsSorted`（方法）

```cpp
static inline bool IsSorted(Iterator first, Iterator last, Compare compare = Compare())
```

区间是否已按 compare 排序

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Reverse`（方法）

```cpp
static void Reverse(Iterator first, Iterator last)
```

按实现定义的顺序重排当前对象的内容。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::SwapRanges`（方法）

```cpp
static Iterator2 SwapRanges(Iterator1 first1, Iterator1 last1, Iterator2 first2)
```

提供 `SwapRanges` 相关的功能；具体语义见实现。

- 参数 `first1`：其类型与用途由方法签名决定。
- 参数 `last1`：其类型与用途由方法签名决定。
- 参数 `first2`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Rotate`（方法）

```cpp
static void Rotate(Iterator first, Iterator middle, Iterator last)
```

原地旋转：把 [first, middle) 移到 [middle, last) 之后（Juggling 算法）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `middle`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Partition`（方法）

```cpp
static Iterator Partition(Iterator first, Iterator last, UnaryPredicate predicate)
```

按谓词分区，返回第二组的起点

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Unique`（方法）

```cpp
static Iterator Unique(Iterator first, Iterator last, Compare compare = Compare())
```

删除相邻重复元素（必须先排序），返回新的逻辑结尾

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::RemoveIf`（方法）

```cpp
static Iterator RemoveIf(Iterator first, Iterator last, UnaryPredicate predicate)
```

把满足谓词的元素移到末尾，返回新的逻辑结尾（稳定）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::Shuffle`（方法）

```cpp
static void Shuffle(Iterator first, Iterator last, RandomGenerator generator)
```

就地洗牌（Fisher-Yates），generator(SizeType) → [0, n)

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `generator`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::MakeHeap`（方法）

```cpp
static void MakeHeap(Iterator first, Iterator last, Compare compare = Compare())
```

在 [first, last) 上建堆（Floyd 自底向上，O(n)）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::PopHeap`（方法）

```cpp
static void PopHeap(Iterator first, Iterator last, Compare compare = Compare())
```

弹出堆顶（把最大 / 最小元素换到末尾）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sequence::PushHeap`（方法）

```cpp
static void PushHeap(Iterator first, Iterator last, Compare compare = Compare())
```

向堆中压入一个元素（[first, last) 的前 last-1 个已构成堆）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Algorithms/Algorithms.h

#### `AnagramFast`（类型）

```cpp
class AnagramFast final {
```

ASCII 字节变位词判定与滑动匹配工具。

#### `AnagramFast::AnagramFast`（方法）

```cpp
AnagramFast()
```

静态类，禁止实例化。

#### `AnagramFast::IsAnagram`（方法）

```cpp
static bool IsAnagram(StringView left, StringView right) noexcept
```

判断两个字节串是否互为变位词（长度相同且各字节计数相同）。

- 参数 `left`：第一个串。
- 参数 `right`：第二个串。
- 返回：互为变位词返回 true；两个空串返回 true。
#### `AnagramFast::CountAnagramOccurrences`（方法）

```cpp
static SizeType CountAnagramOccurrences(StringView text, StringView pattern) noexcept
```

统计模式串的变位词在文本中出现的次数（含重叠）。

- 参数 `text`：待搜索文本。
- 参数 `pattern`：模式串；空模式返回 0。
- 返回：变位词窗口数量；窗口不足时返回 0。
#### `AnagramFast::IsPalindromePermutation`（方法）

```cpp
static bool IsPalindromePermutation(StringView text) noexcept
```

判断字节串的字符能否重排成回文（至多一个字节出现奇数次）。

- 参数 `text`：输入字节串。
- 返回：可以重排为回文返回 true。
#### `BinarySearchFast`（类型）

```cpp
class BinarySearchFast final {
```

有序连续区间的二分/指数搜索工具。

#### `BinarySearchFast::Range`（类型）

```cpp
struct Range {
```

等值或插入位置区间。

#### `BinarySearchFast::Range::Begin`（字段）

```cpp
SizeType Begin
```

第一个不小于目标值的下标。

#### `BinarySearchFast::Range::End`（字段）

```cpp
SizeType End
```

第一个大于目标值的下标（半开区间末端）。

#### `BinarySearchFast::Range::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

区间是否为空。

- 返回：Begin >= End 时返回 true。
#### `BinarySearchFast::Range::Count`（方法）

```cpp
SizeType Count() const noexcept
```

区间内元素个数。

- 返回：End - Begin。
#### `BinarySearchFast::BinarySearchFast`（方法）

```cpp
BinarySearchFast()
```

静态类，禁止实例化。

#### `BinarySearchFast::LowerBound`（方法）

```cpp
static SizeType LowerBound(const T* data, SizeType count, const T& value, TComparison comparison)
```

查找第一个满足 !comparison(data[i], value) 的下标。

- 参数 `data`：有序数组首指针。
- 参数 `count`：元素个数（须按 comparison 非递减排列）。
- 参数 `value`：目标值。
- 参数 `comparison`：元素与目标的比较器，返回 element < value。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：下界下标，范围 [0, count]。
#### `BinarySearchFast::UpperBound`（方法）

```cpp
static SizeType UpperBound(const T* data, SizeType count, const T& value, TComparison comparison)
```

查找第一个满足 comparison(value, data[i]) 的下标。

- 参数 `data`：有序数组首指针。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 参数 `comparison`：目标与元素的比较器，返回 value < element。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：上界下标，范围 [0, count]。
#### `BinarySearchFast::EqualRange`（方法）

```cpp
static Range EqualRange(const T* data, SizeType count, const T& value, TComparison comparison)
```

用同一比较器求等值元素的半开下标区间。

- 参数 `data`：有序数组首指针。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：元素与目标的比较器，返回 element < value。
- 返回：等值范围；不存在时 Begin == End。
#### `BinarySearchFast::Contains`（方法）

```cpp
static bool Contains(const T* data, SizeType count, const T& value, TComparison comparison)
```

判断有序数组中是否存在等值元素。

- 参数 `data`：有序数组首指针。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：元素与目标的比较器。
- 返回：存在返回 true。
#### `BinarySearchFast::GallopingLowerBound`（方法）

```cpp
static SizeType GallopingLowerBound(const T* data, SizeType count, const T& value, TComparison comparison)
```

指数（galloping）下界搜索：从前端按 1,2,4,... 扩张后折半。

- 参数 `data`：有序数组首指针。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：元素与目标的比较器。
- 返回：下界下标，与 LowerBound 完全一致。
#### `BinarySearchFast::Rank`（方法）

```cpp
static SizeType Rank(const T* data, SizeType count, const T& value, TComparison comparison)
```

统计严格小于目标值的元素个数（在有序数组中等价于下界）。

- 参数 `data`：有序数组首指针。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：元素与目标的比较器。
- 返回：小于目标值的元素数。
#### `BitonicSearchFast`（类型）

```cpp
class BitonicSearchFast final {
```

双调（山形）序列峰顶定位与查找工具。

#### `BitonicSearchFast::BitonicSearchFast`（方法）

```cpp
BitonicSearchFast()
```

静态类，禁止实例化。

#### `BitonicSearchFast::FindPeak`（方法）

```cpp
static SizeType FindPeak(const Int32* data, SizeType count) noexcept
```

求双调序列最大元素下标（并列时取较早者）。

- 参数 `data`：先增后减序列。
- 参数 `count`：元素个数。
- 返回：峰顶下标；空序列或空指针返回 0。
#### `BitonicSearchFast::IsBitonic`（方法）

```cpp
static bool IsBitonic(const Int32* data, SizeType count) noexcept
```

判断序列是否先严格递增后严格递减（允许单侧）。

- 参数 `data`：序列。
- 参数 `count`：元素个数。
- 返回：符合双调返回 true。
#### `BitonicSearchFast::Contains`（方法）

```cpp
static bool Contains(const Int32* data, SizeType count, Int32 target) noexcept
```

在双调序列中查找目标值。

- 参数 `data`：先增后减序列。
- 参数 `count`：元素个数。
- 参数 `target`：目标值。
- 返回：找到返回 true。
#### `BitReverseFast`（类型）

```cpp
class BitReverseFast final {
```

位序翻转工具。

#### `BitReverseFast::BitReverseFast`（方法）

```cpp
BitReverseFast()
```

静态类，禁止实例化。

#### `BitReverseFast::Reverse8`（方法）

```cpp
static UInt8 Reverse8(UInt8 value) noexcept
```

翻转 8 位整数的位顺序。

- 参数 `value`：输入字节。
- 返回：位反转结果。
#### `BitReverseFast::Reverse16`（方法）

```cpp
static UInt16 Reverse16(UInt16 value) noexcept
```

翻转 16 位整数的位顺序。

- 参数 `value`：输入值。
- 返回：位反转结果。
#### `BitReverseFast::Reverse32`（方法）

```cpp
static UInt32 Reverse32(UInt32 value) noexcept
```

翻转 32 位整数的位顺序。

- 参数 `value`：输入值。
- 返回：位反转结果。
#### `BitReverseFast::Reverse64`（方法）

```cpp
static UInt64 Reverse64(UInt64 value) noexcept
```

翻转 64 位整数的位顺序。

- 参数 `value`：输入值。
- 返回：位反转结果。
#### `BitReverseFast::ReverseBitsInPlace`（方法）

```cpp
static void ReverseBitsInPlace(UInt8* data, SizeType length) noexcept
```

原地反转字节序列的整个位序（字节倒序且每字节位翻转）。

- 参数 `data`：字节数组。
- 参数 `length`：字节数。
#### `HullPoint`（类型）

```cpp
struct HullPoint {
```

二维整数点。

#### `HullPoint::X`（字段）

```cpp
Int32 X
```

X 坐标。

#### `HullPoint::Y`（字段）

```cpp
Int32 Y
```

Y 坐标。

#### `ConvexHullFast`（类型）

```cpp
class ConvexHullFast final {
```

Andrew 单调链凸包与几何查询工具。

#### `ConvexHullFast::ConvexHullFast`（方法）

```cpp
ConvexHullFast()
```

静态类，禁止实例化。

#### `ConvexHullFast::Cross`（方法）

```cpp
static Int64 Cross(const HullPoint& a, const HullPoint& b, const HullPoint& c) noexcept
```

计算三点叉积 (b-a)×(c-a)。

- 参数 `a`：基点。
- 参数 `b`：第二点。
- 参数 `c`：第三点。
- 返回：64 位有符号叉积；正数表示左转。
#### `ConvexHullFast::Build`（方法）

```cpp
static SizeType Build(const HullPoint* points, SizeType count, HullPoint* scratch, HullPoint* output)
```

构造逆时针凸包顶点（不含重复的首点）。

- 参数 `points`：输入点数组。
- 参数 `count`：输入点数。
- 参数 `scratch`：长度至少 count 的排序工作区。
- 参数 `output`：输出凸包数组，容量至少 count。
- 返回：凸包顶点数；参数非法返回 0。
#### `ConvexHullFast::DoubleArea`（方法）

```cpp
static UInt64 DoubleArea(const HullPoint* hull, SizeType count) noexcept
```

用鞋带公式计算凸包面积的两倍。

- 参数 `hull`：逆时针凸包顶点。
- 参数 `count`：顶点数。
- 返回：面积绝对值 × 2；顶点不足 3 返回 0。
#### `ConvexHullFast::Contains`（方法）

```cpp
static bool Contains(const HullPoint* hull, SizeType count, const HullPoint& point) noexcept
```

判断点是否位于逆时针凸包内或边上。

- 参数 `hull`：逆时针凸包顶点。
- 参数 `count`：顶点数。
- 参数 `point`：待检查点。
- 返回：在包内或边上返回 true；参数非法返回 false。
#### `CountingSortFast`（类型）

```cpp
class CountingSortFast final {
```

小范围整数键的稳定计数排序工具。

#### `CountingSortFast::CountingSortFast`（方法）

```cpp
CountingSortFast()
```

静态类，禁止实例化。

#### `CountingSortFast::Histogram`（方法）

```cpp
static SizeType Histogram(const T* data, SizeType length, SizeType maxKey, UInt32* counts) noexcept
```

统计各键值出现次数（键值必须不大于 maxKey）。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `maxKey`：最大键值。
- 参数 `counts`：长度至少为 maxKey+1 的计数数组，调用前覆盖清零。
- 类型参数 `T`：无符号整数键类型。
- 返回：实际统计元素数；参数非法返回 0。
#### `CountingSortFast::Sort`（方法）

```cpp
static SizeType Sort(const T* data, SizeType length, SizeType maxKey, T* output, UInt32* counts) noexcept
```

按键值升序稳定排序到独立输出缓冲。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `maxKey`：最大键值。
- 参数 `output`：输出数组，不得与输入重叠。
- 参数 `counts`：长度至少为 maxKey+1 的计数数组。
- 类型参数 `T`：无符号整数键类型。
- 返回：写出元素数；键值越界或参数非法返回 0。
#### `CountingSortFast::SortBytes`（方法）

```cpp
static SizeType SortBytes(const UInt8* data, SizeType length, UInt8* output) noexcept
```

字节数组计数排序便捷入口（内部使用 256 项计数）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `output`：输出数组，不得与输入重叠。
- 返回：写出字节数；空输入返回 0。
#### `EditDistanceFast`（类型）

```cpp
class EditDistanceFast final {
```

Levenshtein 编辑距离与阈值带查询。

#### `EditDistanceFast::EditDistanceFast`（方法）

```cpp
EditDistanceFast()
```

静态类，禁止实例化。

#### `EditDistanceFast::Levenshtein`（方法）

```cpp
static SizeType Levenshtein(StringView left, StringView right)
```

计算完整 Levenshtein 编辑距离（插入/删除/替换各计 1）。

- 参数 `left`：字符串 A。
- 参数 `right`：字符串 B。
- 返回：最小编辑次数。
#### `EditDistanceFast::WithinDistance`（方法）

```cpp
static bool WithinDistance(StringView left, StringView right, SizeType maxDistance, SizeType* distance = nullptr)
```

判断编辑距离是否不超过阈值，并可选返回精确距离。

- 参数 `left`：字符串 A。
- 参数 `right`：字符串 B。
- 参数 `maxDistance`：允许的最大编辑距离。
- 参数 `distance`：可选：在距离 ≤ maxDistance 时写入精确值，否则保持不变。
- 返回：距离 ≤ maxDistance 返回 true，否则 false。
#### `HeapSortFast`（类型）

```cpp
class HeapSortFast final {
```

原地堆排序与最大堆检查工具。

#### `HeapSortFast::HeapSortFast`（方法）

```cpp
HeapSortFast()
```

静态类，禁止实例化。

#### `HeapSortFast::Sort`（方法）

```cpp
static void Sort(T* data, SizeType count)
```

原地按升序排序（最大堆提取到尾部）。

- 参数 `data`：数组首地址。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较与移动的类型。
#### `HeapSortFast::SortDescending`（方法）

```cpp
static void SortDescending(T* data, SizeType count)
```

原地按降序排序（最小堆提取到尾部）。

- 参数 `data`：数组首地址。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较与移动的类型。
#### `HeapSortFast::IsMaxHeap`（方法）

```cpp
static bool IsMaxHeap(const T* data, SizeType count) noexcept
```

检查数组是否满足最大堆性质。

- 参数 `data`：数组首地址。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较的类型。
- 返回：所有父节点都不小于子节点返回 true；空数组返回 true。
#### `HistogramFast`（类型）

```cpp
class HistogramFast final {
```

256 桶字节直方图统计工具。

#### `HistogramFast::HistogramFast`（方法）

```cpp
HistogramFast()
```

静态类，禁止实例化。

#### `HistogramFast::Build`（方法）

```cpp
static void Build(const UInt8* data, SizeType count, SizeType* histogram) noexcept
```

统计字节数组出现次数，覆盖写入 256 项计数。

- 参数 `data`：字节数组首指针（可为空，此时 count 须为 0）。
- 参数 `count`：字节数。
- 参数 `histogram`：调用方提供的 256 项计数数组。
#### `HistogramFast::Build`（方法）

```cpp
static void Build(StringView text, SizeType* histogram) noexcept
```

统计字符串字节的出现次数。

- 参数 `text`：输入文本。
- 参数 `histogram`：调用方提供的 256 项计数数组。
#### `HistogramFast::Prefix`（方法）

```cpp
static void Prefix(const SizeType* histogram, SizeType* prefix) noexcept
```

计算包含式前缀和：prefix[i] 为字节 0..i 的总数。

- 参数 `histogram`：256 项计数数组。
- 参数 `prefix`：256 项前缀输出数组。
#### `HistogramFast::Mode`（方法）

```cpp
static UInt8 Mode(const SizeType* histogram, SizeType* outCount = nullptr) noexcept
```

求出现次数最多的字节（并列取较小值）。

- 参数 `histogram`：256 项计数数组。
- 参数 `outCount`：可选：写入该字节的出现次数。
- 返回：众数字节；所有计数为 0 时返回 0。
#### `HistogramFast::CountRange`（方法）

```cpp
static SizeType CountRange(const SizeType* prefix, UInt8 low, UInt8 high) noexcept
```

统计值落在闭区间 [low, high] 的字节数，使用前缀数组 O(1) 查询。

- 参数 `prefix`：Prefix 产生的 256 项前缀数组。
- 参数 `low`：下界字节（含）。
- 参数 `high`：上界字节（含）。
- 返回：区间计数；low > high 或空指针返回 0。
#### `HistogramFast::DistinctCount`（方法）

```cpp
static SizeType DistinctCount(const SizeType* histogram) noexcept
```

统计出现次数非零的字节种类数。

- 参数 `histogram`：256 项计数数组。
- 返回：不同字节值个数。
#### `HistogramFast::EntropyBits`（方法）

```cpp
static double EntropyBits(const SizeType* histogram, SizeType total) noexcept
```

按直方图计算以 2 为底的香农熵（单位 bit/字节）。

- 参数 `histogram`：256 项计数数组。
- 参数 `total`：字节总数（通常为 Prefix 的最后一项）。
- 返回：熵值；total 为 0 返回 0。
#### `InversionCountFast`（类型）

```cpp
class InversionCountFast final {
```

逆序对计数与相邻交换距离计算工具。

#### `InversionCountFast::InversionCountFast`（方法）

```cpp
InversionCountFast()
```

静态类，禁止实例化。

#### `InversionCountFast::Count`（方法）

```cpp
static bool Count(const T* data, SizeType count, T* workspace, UInt64& inversions)
```

统计逆序对数量（i<j 且 data[i]>data[j]）。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `workspace`：长度至少为 count 的外部工作区。
- 参数 `inversions`：成功时写入逆序对数量。
- 类型参数 `T`：支持小于比较与拷贝赋值的类型。
- 返回：成功返回 true；count>1 且空指针时返回 false 且不改输出。
#### `InversionCountFast::CountNaive`（方法）

```cpp
static UInt64 CountNaive(const T* data, SizeType count) noexcept
```

以小规模朴素比较统计逆序对（用于小数组或对拍）。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较的类型。
- 返回：逆序对数量；空指针或不足两个元素返回 0。
#### `KadaneFast`（类型）

```cpp
class KadaneFast final {
```

最大与最小连续子段和计算工具。

#### `KadaneFast::KadaneFast`（方法）

```cpp
KadaneFast()
```

静态类，禁止实例化。

#### `KadaneFast::MaxSum`（方法）

```cpp
static T MaxSum(const T* data, SizeType count)
```

计算最大连续子段和。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持加法与大于比较的有符号数值类型。
- 返回：最大子段和；空序列或空指针返回 T{}。
#### `KadaneFast::MaxRange`（方法）

```cpp
static T MaxRange(const T* data, SizeType count, SizeType& begin, SizeType& end)
```

计算最大连续子段和并输出区间 [begin, end)。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 参数 `begin`：成功时写入起始下标。
- 参数 `end`：成功时写入结束下标（不含）。
- 类型参数 `T`：支持加法与大于比较的有符号数值类型。
- 返回：最大子段和；空序列返回 T{} 且区间为 [0,0)。
#### `KadaneFast::MinSum`（方法）

```cpp
static T MinSum(const T* data, SizeType count)
```

计算最小连续子段和。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持加法与小于比较的有符号数值类型。
- 返回：最小子段和；空序列或空指针返回 T{}。
#### `KadaneFast::MinRange`（方法）

```cpp
static T MinRange(const T* data, SizeType count, SizeType& begin, SizeType& end)
```

计算最小连续子段和并输出区间 [begin, end)。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 参数 `begin`：成功时写入起始下标。
- 参数 `end`：成功时写入结束下标（不含）。
- 类型参数 `T`：支持加法与小于比较的有符号数值类型。
- 返回：最小子段和；空序列返回 T{} 且区间为 [0,0)。
#### `LcsFast`（类型）

```cpp
class LcsFast final {
```

位并行最长公共子序列长度计算。

#### `LcsFast::LcsFast`（方法）

```cpp
LcsFast()
```

静态类，禁止实例化。

#### `LcsFast::Length`（方法）

```cpp
static SizeType Length(StringView left, StringView right)
```

计算两个字符串的最长公共子序列长度。

- 参数 `left`：字符串 A（作为位图列）。
- 参数 `right`：字符串 B（作为扫描行）。
- 返回：LCS 长度；任一为空返回 0。
#### `LongestRunFast`（类型）

```cpp
class LongestRunFast final {
```

连续相同字节游程统计工具。

#### `LongestRunFast::LongestRunFast`（方法）

```cpp
LongestRunFast()
```

静态类，禁止实例化。

#### `LongestRunFast::LongestRun`（方法）

```cpp
static SizeType LongestRun(const UInt8* data, SizeType count, UInt8 value, SizeType* start = nullptr) noexcept
```

统计指定字节值的最长连续游程。

- 参数 `data`：字节数组；count 为 0 时可为空。
- 参数 `count`：字节数。
- 参数 `value`：要匹配的字节值。
- 参数 `start`：可选输出：最长游程起始下标。
- 返回：最长游程长度；无匹配返回 0。
#### `LongestRunFast::LongestEqualRun`（方法）

```cpp
static SizeType LongestEqualRun(const UInt8* data, SizeType count, SizeType& start, UInt8& value) noexcept
```

统计任意字节值的最长连续游程。

- 参数 `data`：字节数组。
- 参数 `count`：字节数。
- 参数 `start`：输出：最长游程起始下标（无数据为 0）。
- 参数 `value`：输出：最长游程的字节值（无数据为 0）。
- 返回：最长游程长度。
#### `LongestRunFast::CountRuns`（方法）

```cpp
static SizeType CountRuns(const UInt8* data, SizeType count) noexcept
```

统计字节数组中极大连续游程的段数。

- 参数 `data`：字节数组。
- 参数 `count`：字节数。
- 返回：游程段数；空输入返回 0。
#### `MajorityFast`（类型）

```cpp
class MajorityFast final {
```

Boyer-Moore 多数元素候选与确认工具。

#### `MajorityFast::MajorityFast`（方法）

```cpp
MajorityFast()
```

静态类，禁止实例化。

#### `MajorityFast::Candidate`（方法）

```cpp
static bool Candidate(const T* data, SizeType count, T& candidate)
```

通过投票得到多数候选（不保证真的过半）。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 参数 `candidate`：非空时写入候选值。
- 类型参数 `T`：支持相等比较与默认构造的类型。
- 返回：序列非空返回 true；空指针或空序列返回 false。
#### `MajorityFast::Count`（方法）

```cpp
static SizeType Count(const T* data, SizeType count, const T& value) noexcept
```

统计指定值在序列中出现次数。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 参数 `value`：待统计值。
- 类型参数 `T`：支持相等比较的类型。
- 返回：出现次数；空指针返回 0。
#### `MajorityFast::IsMajority`（方法）

```cpp
static bool IsMajority(const T* data, SizeType count, const T& value) noexcept
```

判断指定值是否严格超过元素总数的一半。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 参数 `value`：待判断值。
- 类型参数 `T`：支持相等比较的类型。
- 返回：出现次数大于 count/2 返回 true。
#### `MajorityFast::Find`（方法）

```cpp
static bool Find(const T* data, SizeType count, T& result, SizeType& frequency)
```

查找严格多数元素并返回其出现次数。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 参数 `result`：找到时写入多数元素。
- 参数 `frequency`：找到时写入出现次数。
- 类型参数 `T`：支持相等比较与默认构造的类型。
- 返回：存在严格多数返回 true；否则返回 false 且输出不变。
#### `MatrixMultiplyFast`（类型）

```cpp
class MatrixMultiplyFast final {
```

行主序整数矩阵基础运算工具。

#### `MatrixMultiplyFast::MatrixMultiplyFast`（方法）

```cpp
MatrixMultiplyFast()
```

静态类，禁止实例化。

#### `MatrixMultiplyFast::Multiply`（方法）

```cpp
static bool Multiply(const Int32* a, SizeType rowsA, SizeType colsA, const Int32* b, SizeType colsB, Int32* scratch, Int64* output) noexcept
```

计算 A(rowsA×colsA) × B(colsA×colsB)。

- 参数 `a`：左矩阵行主序数据。
- 参数 `rowsA`：左矩阵行数。
- 参数 `colsA`：左矩阵列数，也等于 B 行数。
- 参数 `b`：右矩阵行主序数据。
- 参数 `colsB`：右矩阵列数。
- 参数 `scratch`：B 转置工作区，长度 colsA×colsB。
- 参数 `output`：输出矩阵，长度 rowsA×colsB。
- 返回：成功返回 true；空指针或维度为 0 返回 false。
#### `MatrixMultiplyFast::Add`（方法）

```cpp
static bool Add(const Int64* a, const Int64* b, SizeType count, Int64* output) noexcept
```

逐元素相加两个 Int64 矩阵。

- 参数 `a`：左矩阵。
- 参数 `b`：右矩阵。
- 参数 `count`：元素总数。
- 参数 `output`：输出数组。
- 返回：成功返回 true；空指针返回 false，空长度返回 true。
#### `MatrixMultiplyFast::Trace`（方法）

```cpp
static bool Trace(const Int64* matrix, SizeType size, Int64& result) noexcept
```

计算 size×size 方阵的迹。

- 参数 `matrix`：方阵数据。
- 参数 `size`：边长。
- 参数 `result`：成功时写入主对角线之和。
- 返回：成功返回 true；空指针或 size 为 0 返回 false。
#### `MedianOfTwoSortedFast`（类型）

```cpp
class MedianOfTwoSortedFast final {
```

两条升序 Int32 数组的中位数与顺序统计工具。

#### `MedianOfTwoSortedFast::MedianOfTwoSortedFast`（方法）

```cpp
MedianOfTwoSortedFast()
```

静态类，禁止实例化。

#### `MedianOfTwoSortedFast::FindMedian`（方法）

```cpp
static bool FindMedian(const Int32* left, SizeType leftCount, const Int32* right, SizeType rightCount, double& result) noexcept
```

计算两个升序数组中位数。

- 参数 `left`：第一条升序数组。
- 参数 `leftCount`：左数组长度。
- 参数 `right`：第二条升序数组。
- 参数 `rightCount`：右数组长度。
- 参数 `result`：成功时写入中位数。
- 返回：至少有一个元素且指针有效返回 true。
#### `MedianOfTwoSortedFast::Kth`（方法）

```cpp
static bool Kth(const Int32* left, SizeType leftCount, const Int32* right, SizeType rightCount, SizeType k, Int32& result) noexcept
```

查找合并后第 k 小元素（0 基）。

- 参数 `left`：第一条升序数组。
- 参数 `leftCount`：左数组长度。
- 参数 `right`：第二条升序数组。
- 参数 `rightCount`：右数组长度。
- 参数 `k`：0 基序号，必须小于两数组长度之和。
- 参数 `result`：成功时写入第 k 小元素。
- 返回：参数合法返回 true。
#### `MergeKFast`（类型）

```cpp
class MergeKFast final {
```

k 路有序 UInt32 数组归并工具。

#### `MergeKFast::MergeKFast`（方法）

```cpp
MergeKFast()
```

静态类，禁止实例化。

#### `MergeKFast::TotalLength`（方法）

```cpp
static SizeType TotalLength(const SizeType* lengths, SizeType streamCount) noexcept
```

统计 k 条输入数组的元素总数。

- 参数 `lengths`：长度数组。
- 参数 `streamCount`：流个数。
- 返回：元素总数；空指针返回 0。
#### `MergeKFast::Merge`（方法）

```cpp
static SizeType Merge( const UInt32* const* streams, const SizeType* lengths, SizeType streamCount, UInt32* output, SizeType outputCapacity, UInt32* heapValues, SizeType* heapStreams, SizeType* heapPositions, SizeType heapCapacity) noexcept
```

把 k 条升序 UInt32 数组归并到输出缓冲。

- 参数 `streams`：升序数组指针数组。
- 参数 `lengths`：每条流的长度。
- 参数 `streamCount`：流个数。
- 参数 `output`：输出数组。
- 参数 `outputCapacity`：输出容量。
- 参数 `heapValues`：堆值数组，容量至少 streamCount。
- 参数 `heapStreams`：堆元素所属流下标数组。
- 参数 `heapPositions`：堆元素在流内的下标数组。
- 参数 `heapCapacity`：三个堆数组的长度。
- 返回：实际写出元素数；参数非法返回 0。
#### `MonotonicSearchFast`（类型）

```cpp
class MonotonicSearchFast final {
```

单调、旋转有序序列的定位与查找工具。

#### `MonotonicSearchFast::MonotonicSearchFast`（方法）

```cpp
MonotonicSearchFast()
```

静态类，禁止实例化。

#### `MonotonicSearchFast::IsNonDecreasing`（方法）

```cpp
static bool IsNonDecreasing(const T* data, SizeType count) noexcept
```

判断序列是否非降有序。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较的类型。
- 返回：任一相邻逆序都不存在返回 true；空或单元素返回 true。
#### `MonotonicSearchFast::RotationPoint`（方法）

```cpp
static SizeType RotationPoint(const T* data, SizeType count) noexcept
```

在无重复旋转升序数组中查找最小元素下标（旋转点）。

- 参数 `data`：旋转后的升序数组。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较且无重复的类型。
- 返回：最小元素下标；空数组返回 0。
#### `MonotonicSearchFast::ContainsRotated`（方法）

```cpp
static bool ContainsRotated(const T* data, SizeType count, const T& value) noexcept
```

在无重复旋转升序数组中二分查找目标值。

- 参数 `data`：旋转后的升序数组。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 类型参数 `T`：支持小于与相等比较且无重复的类型。
- 返回：找到返回 true；空指针或未找到返回 false。
#### `MonotonicSearchFast::LongestNonDecreasingRun`（方法）

```cpp
static SizeType LongestNonDecreasingRun(const T* data, SizeType count) noexcept
```

计算最长连续非降子段长度。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较的类型。
- 返回：最长连续非降段长度；空序列返回 0。
#### `MonotonicSearchFast::LongestStrictlyIncreasingRun`（方法）

```cpp
static SizeType LongestStrictlyIncreasingRun(const T* data, SizeType count) noexcept
```

计算最长连续严格递增子段长度。

- 参数 `data`：序列首地址。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较的类型。
- 返回：最长连续严格递增段长度；空序列返回 0。
#### `NextGreaterFast`（类型）

```cpp
class NextGreaterFast final {
```

基于单调栈的相邻更大/更小元素定位。

#### `NextGreaterFast::NextGreaterFast`（方法）

```cpp
NextGreaterFast()
```

静态类，禁止实例化。

#### `NextGreaterFast::NextGreater`（方法）

```cpp
static void NextGreater(const T* data, SizeType count, SizeType* output)
```

对每个位置求右侧第一个严格更大的元素下标。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组（长度至少 count）；无解写 InvalidIndex。
#### `NextGreaterFast::NextGreaterOrEqual`（方法）

```cpp
static void NextGreaterOrEqual(const T* data, SizeType count, SizeType* output)
```

对每个位置求右侧第一个大于等于的元素下标。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组；无解写 InvalidIndex。
#### `NextGreaterFast::NextSmaller`（方法）

```cpp
static void NextSmaller(const T* data, SizeType count, SizeType* output)
```

对每个位置求右侧第一个严格更小的元素下标。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组；无解写 InvalidIndex。
#### `NextGreaterFast::NextSmallerOrEqual`（方法）

```cpp
static void NextSmallerOrEqual(const T* data, SizeType count, SizeType* output)
```

对每个位置求右侧第一个小于等于的元素下标。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组；无解写 InvalidIndex。
#### `NextPermutationFast`（类型）

```cpp
class NextPermutationFast final {
```

数组字典序排列推进与端点判断工具。

#### `NextPermutationFast::NextPermutationFast`（方法）

```cpp
NextPermutationFast()
```

静态类，禁止实例化。

#### `NextPermutationFast::NextPermutation`（方法）

```cpp
static bool NextPermutation(T* data, SizeType count) noexcept
```

把序列推进到字典序下一个排列。

- 参数 `data`：当前排列数组。
- 参数 `count`：元素个数。
- 类型参数 `T`：可交换且支持小于比较的类型。
- 返回：存在下一个排列返回 true；已是最后一个排列时反转为首个并返回 false。
#### `NextPermutationFast::PreviousPermutation`（方法）

```cpp
static bool PreviousPermutation(T* data, SizeType count) noexcept
```

把序列回退到字典序上一个排列。

- 参数 `data`：当前排列数组。
- 参数 `count`：元素个数。
- 类型参数 `T`：可交换且支持小于比较的类型。
- 返回：存在上一个排列返回 true；已是首个排列时反转为末尾并返回 false。
#### `NextPermutationFast::IsFirst`（方法）

```cpp
static bool IsFirst(const T* data, SizeType count) noexcept
```

判断序列是否处于字典序最小排列（非降序，允许重复）。

- 参数 `data`：序列数组。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较的类型。
- 返回：非降序返回 true；空指针或空序列返回 true。
#### `NextPermutationFast::IsLast`（方法）

```cpp
static bool IsLast(const T* data, SizeType count) noexcept
```

判断序列是否处于字典序最大排列（非升序，允许重复）。

- 参数 `data`：序列数组。
- 参数 `count`：元素个数。
- 类型参数 `T`：支持小于比较的类型。
- 返回：非升序返回 true；空指针或空序列返回 true。
#### `PairSumFast`（类型）

```cpp
class PairSumFast final {
```

升序数组双指针配对求和工具。

#### `PairSumFast::PairSumFast`（方法）

```cpp
PairSumFast()
```

静态类，禁止实例化。

#### `PairSumFast::HasPairWithSum`（方法）

```cpp
static bool HasPairWithSum(const T* data, SizeType count, const T& target)
```

判断是否存在两个不同下标元素之和等于目标值。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `target`：目标和。
- 类型参数 `T`：支持加法与小于比较的类型。
- 返回：存在返回 true；数组为空或不足两个元素返回 false。
#### `PairSumFast::CountPairsWithSum`（方法）

```cpp
static SizeType CountPairsWithSum(const T* data, SizeType count, const T& target)
```

统计和等于目标值的不同下标对数。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `target`：目标和。
- 类型参数 `T`：支持加法、小于与相等比较的类型。
- 返回：满足 i<j 且 data[i]+data[j]==target 的对数。
#### `PairSumFast::CountPairsLessThan`（方法）

```cpp
static SizeType CountPairsLessThan(const T* data, SizeType count, const T& limit)
```

统计和严格小于上界的下标对数。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `limit`：严格上界。
- 类型参数 `T`：支持加法与小于比较的类型。
- 返回：满足 i<j 且 data[i]+data[j]<limit 的对数。
#### `PartitionFast`（类型）

```cpp
class PartitionFast final {
```

原地数组划分与第 k 小选择算法。

#### `PartitionFast::PartitionFast`（方法）

```cpp
PartitionFast()
```

静态类，禁止实例化。

#### `PartitionFast::ThreeWay`（方法）

```cpp
static SizeType ThreeWay(T* data, SizeType count, const T& pivot, TComparison comparison, SizeType& lessEnd, SizeType& greaterBegin)
```

荷兰国旗三路划分：小于主元、等于主元、大于主元。

- 参数 `data`：可写数组。
- 参数 `count`：元素个数。
- 参数 `pivot`：主元值（按值传入，避免原地搬移影响比较）。
- 参数 `comparison`：严格弱序比较器。
- 参数 `lessEnd`：输出：小于主元区间的结束下标（等于区起点）。
- 参数 `greaterBegin`：输出：大于主元区间的起始下标（等于区终点）。
- 类型参数 `T`：元素类型，须可移动赋值与拷贝。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：等于主元的元素个数。
#### `PartitionFast::NthElement`（方法）

```cpp
static void NthElement(T* data, SizeType count, SizeType nth, TComparison comparison)
```

将数组重排，使下标 nth 处元素等于整体排序后的该位置元素。

- 参数 `data`：可写数组。
- 参数 `count`：元素个数。
- 参数 `nth`：目标下标，须小于 count。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型，须可移动赋值与拷贝。
- 类型参数 `TComparison`：严格弱序比较器。
#### `PrefixFunctionFast`（类型）

```cpp
class PrefixFunctionFast final {
```

KMP 前缀函数计算与线性模式匹配。

#### `PrefixFunctionFast::PrefixFunctionFast`（方法）

```cpp
PrefixFunctionFast()
```

静态类，禁止实例化。

#### `PrefixFunctionFast::Compute`（方法）

```cpp
static void Compute(const char* data, SizeType length, SizeType* pi) noexcept
```

计算字节串的前缀函数（最长相等真前后缀长度）。

- 参数 `data`：字节数组。
- 参数 `length`：字节数。
- 参数 `pi`：输出数组，长度至少 length。
#### `PrefixFunctionFast::FindAll`（方法）

```cpp
static SizeType FindAll(StringView text, StringView pattern, Collections::List<SizeType>& positions)
```

查找模式在文本中的全部起始位置（允许重叠）。

- 参数 `text`：文本。
- 参数 `pattern`：模式；空模式不产生匹配。
- 参数 `positions`：输出位置列表（先清空）。
- 返回：匹配次数。
#### `PrefixFunctionFast::LongestBorder`（方法）

```cpp
static SizeType LongestBorder(StringView text)
```

返回串的最长相等真前后缀长度。

- 参数 `text`：文本。
- 返回：最长 border 长度；空串返回 0。
#### `PrefixSumFast`（类型）

```cpp
class PrefixSumFast final {
```

连续数组前缀和计算工具。

#### `PrefixSumFast::PrefixSumFast`（方法）

```cpp
PrefixSumFast()
```

静态类，禁止实例化。

#### `PrefixSumFast::Inclusive`（方法）

```cpp
static void Inclusive(const T* input, SizeType count, T* output) noexcept
```

计算包含式前缀和（out[i] = sum(in[0..i])）。

- 参数 `input`：输入数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组，至少容纳 count 个元素（可与 input 相同）。
- 类型参数 `T`：整数类型。
#### `PrefixSumFast::Exclusive`（方法）

```cpp
static void Exclusive(const T* input, SizeType count, T* output) noexcept
```

计算排除式前缀和（out[0]=0，out[i+1] 为前 i+1 项和）。

- 参数 `input`：输入数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组，至少容纳 count+1 个元素（不可与 input 同址）。
- 类型参数 `T`：整数类型。
#### `PrefixSumFast::InclusiveInPlace`（方法）

```cpp
static void InclusiveInPlace(T* data, SizeType count) noexcept
```

原地把数组变为包含式前缀和。

- 参数 `data`：待变换数组（就地修改）。
- 参数 `count`：元素个数。
- 类型参数 `T`：整数类型。
#### `PrefixSumFast::RangeSum`（方法）

```cpp
static T RangeSum(const T* exclusivePrefix, SizeType begin, SizeType end) noexcept
```

用排除式前缀和查询半开区间 [begin, end) 的元素和。

- 参数 `exclusivePrefix`：长度为 count+1 的排除式前缀和数组。
- 参数 `begin`：区间起点（含），须不大于 end。
- 参数 `end`：区间终点（不含）。
- 类型参数 `T`：整数类型。
- 返回：区间元素之和；benign 顺序下等于 prefix[end] - prefix[begin]。
#### `RotateFast`（类型）

```cpp
class RotateFast final {
```

数组原地旋转与反转工具。

#### `RotateFast::RotateFast`（方法）

```cpp
RotateFast()
```

静态类，禁止实例化。

#### `RotateFast::Reverse`（方法）

```cpp
static void Reverse(T* data, SizeType count) noexcept
```

原地反转数组。

- 参数 `data`：数组首地址。
- 参数 `count`：元素个数。
- 类型参数 `T`：可交换元素类型。
#### `RotateFast::RotateLeft`（方法）

```cpp
static void RotateLeft(T* data, SizeType count, SizeType shift) noexcept
```

原地把数组左循环移动 shift 个位置。

- 参数 `data`：数组首地址。
- 参数 `count`：元素个数。
- 参数 `shift`：左移位数，超出时按 count 取模。
- 类型参数 `T`：可交换元素类型。
#### `RotateFast::RotateRight`（方法）

```cpp
static void RotateRight(T* data, SizeType count, SizeType shift) noexcept
```

原地把数组右循环移动 shift 个位置。

- 参数 `data`：数组首地址。
- 参数 `count`：元素个数。
- 参数 `shift`：右移位数，超出时按 count 取模。
- 类型参数 `T`：可交换元素类型。
#### `RotateFast::Rotate`（方法）

```cpp
static void Rotate(T* data, SizeType count, long long offset) noexcept
```

原地把数组循环移动若干位（正数右移，负数左移）。

- 参数 `data`：数组首地址。
- 参数 `count`：元素个数。
- 参数 `offset`：有符号位移量。
- 类型参数 `T`：可交换元素类型。
#### `SieveFast`（类型）

```cpp
class SieveFast final {
```

素数筛与试除判定工具。

#### `SieveFast::SieveFast`（方法）

```cpp
SieveFast()
```

静态类，禁止实例化。

#### `SieveFast::PrimesUpTo`（方法）

```cpp
static SizeType PrimesUpTo(SizeType limit, Collections::List<SizeType>& primes)
```

筛出所有不超过 limit 的素数（升序）。

- 参数 `limit`：上界（含）。
- 参数 `primes`：输出列表（调用前清空）。
- 返回：写入的素数个数。
#### `SieveFast::IsPrime`（方法）

```cpp
static bool IsPrime(SizeType value) noexcept
```

用试除法判断单个整数是否为素数。

- 参数 `value`：待判定整数。
- 返回：value 为不小于 2 的素数返回 true。
#### `SlidingWindowFast`（类型）

```cpp
class SlidingWindowFast final {
```

定长滑动窗口最大/最小/总和计算。

#### `SlidingWindowFast::SlidingWindowFast`（方法）

```cpp
SlidingWindowFast()
```

静态类，禁止实例化。

#### `SlidingWindowFast::Max`（方法）

```cpp
static Collections::List<Int64> Max(const Int64* data, SizeType count, SizeType window)
```

计算每个窗口的最大值。

- 参数 `data`：输入数据数组。
- 参数 `count`：元素个数。
- 参数 `window`：窗口长度；0 或大于 count 时返回空列表。
- 返回：长度 count-window+1 的最大值列表。
#### `SlidingWindowFast::Min`（方法）

```cpp
static Collections::List<Int64> Min(const Int64* data, SizeType count, SizeType window)
```

计算每个窗口的最小值。

- 参数 `data`：输入数据数组。
- 参数 `count`：元素个数。
- 参数 `window`：窗口长度；0 或大于 count 时返回空列表。
- 返回：长度 count-window+1 的最小值列表。
#### `SlidingWindowFast::Sum`（方法）

```cpp
static Collections::List<Int64> Sum(const Int64* data, SizeType count, SizeType window)
```

计算每个窗口的元素总和。

- 参数 `data`：输入数据数组。
- 参数 `count`：元素个数。
- 参数 `window`：窗口长度；0 或大于 count 时返回空列表。
- 返回：长度 count-window+1 的窗口和列表。
#### `SortedSetOpsFast`（类型）

```cpp
class SortedSetOpsFast final {
```

有序数组去重与集合运算。

#### `SortedSetOpsFast::SortedSetOpsFast`（方法）

```cpp
SortedSetOpsFast()
```

静态类，禁止实例化。

#### `SortedSetOpsFast::UniqueInPlace`（方法）

```cpp
static SizeType UniqueInPlace(T* data, SizeType count, TComparison comparison)
```

原地去除已排序数组中的相邻重复元素。

- 参数 `data`：已按比较器排序的可写数组。
- 参数 `count`：原始元素个数。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：去重后的元素个数（前缀有效）。
#### `SortedSetOpsFast::Merge`（方法）

```cpp
static SizeType Merge(const T* left, SizeType leftCount, const T* right, SizeType rightCount, T* output, TComparison comparison)
```

归并两个有序数组（保留重复）。

- 参数 `left`：左有序数组。
- 参数 `leftCount`：左数组长度。
- 参数 `right`：右有序数组。
- 参数 `rightCount`：右数组长度。
- 参数 `output`：输出缓冲，容量至少 leftCount+rightCount。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：输出元素个数。
#### `SortedSetOpsFast::Union`（方法）

```cpp
static SizeType Union(const T* left, SizeType leftCount, const T* right, SizeType rightCount, T* output, TComparison comparison)
```

求两个有序数组的并集（去重）。

- 参数 `left`：左有序数组。
- 参数 `leftCount`：左数组长度。
- 参数 `right`：右有序数组。
- 参数 `rightCount`：右数组长度。
- 参数 `output`：输出缓冲，容量至少 leftCount+rightCount。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：并集元素个数。
#### `SortedSetOpsFast::Intersect`（方法）

```cpp
static SizeType Intersect(const T* left, SizeType leftCount, const T* right, SizeType rightCount, T* output, TComparison comparison)
```

求两个有序数组的交集（每个值只出现一次）。

- 参数 `left`：左有序数组。
- 参数 `leftCount`：左数组长度。
- 参数 `right`：右有序数组。
- 参数 `rightCount`：右数组长度。
- 参数 `output`：输出缓冲，容量至少 min(leftCount, rightCount)。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：交集元素个数。
#### `SortedSetOpsFast::Difference`（方法）

```cpp
static SizeType Difference(const T* left, SizeType leftCount, const T* right, SizeType rightCount, T* output, TComparison comparison)
```

求差集 left \ right（保留 left 中不属于 right 的元素，去重）。

- 参数 `left`：左有序数组。
- 参数 `leftCount`：左数组长度。
- 参数 `right`：右有序数组。
- 参数 `rightCount`：右数组长度。
- 参数 `output`：输出缓冲，容量至少 leftCount。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：差集元素个数。
#### `SubsequenceFast`（类型）

```cpp
class SubsequenceFast final {
```

子序列判定、计数与最长递增长度工具。

#### `SubsequenceFast::SubsequenceFast`（方法）

```cpp
SubsequenceFast()
```

静态类，禁止实例化。

#### `SubsequenceFast::IsSubsequence`（方法）

```cpp
static bool IsSubsequence(StringView pattern, StringView text) noexcept
```

判断 pattern 是否为 text 的字节子序列。

- 参数 `pattern`：模式视图。
- 参数 `text`：文本视图。
- 返回：空模式恒返回 true。
#### `SubsequenceFast::CountSubsequence`（方法）

```cpp
static UInt64 CountSubsequence(StringView pattern, StringView text, UInt64* dp) noexcept
```

统计 pattern 在 text 中的不同子序列索引方案数（饱和到 UInt64 上限）。

- 参数 `pattern`：模式视图。
- 参数 `text`：文本视图。
- 参数 `dp`：长度至少 pattern.Length()+1 的 UInt64 数组。
- 返回：方案数；空模式返回 1，空指针返回 0。
#### `SubsequenceFast::NextSubsequenceIndex`（方法）

```cpp
static bool NextSubsequenceIndex(StringView pattern, StringView text, SizeType from, SizeType& end) noexcept
```

查找从 from 起最早完成模式匹配的结束下标。

- 参数 `pattern`：模式视图。
- 参数 `text`：文本视图。
- 参数 `from`：起始文本下标，超过长度按末尾处理。
- 参数 `end`：成功时写入匹配结束下标。
- 返回：找到返回 true；空模式在 from 处立即匹配成功。
#### `SubsequenceFast::LongestIncreasingLength`（方法）

```cpp
static SizeType LongestIncreasingLength(const Int32* data, SizeType count, Int32* tails) noexcept
```

计算最长严格递增子序列长度（耐心排序）。

- 参数 `data`：Int32 数组。
- 参数 `count`：元素个数。
- 参数 `tails`：长度至少 count 的工作数组。
- 返回：LIS 长度；空数组返回 0。
#### `TopKFast`（类型）

```cpp
class TopKFast final {
```

从数组中选择最大的 or 最小的 k 个元素。

#### `TopKFast::TopKFast`（方法）

```cpp
TopKFast()
```

静态类，禁止实例化。

#### `TopKFast::Largest`（方法）

```cpp
static SizeType Largest(const T* data, SizeType count, SizeType k, T* output, TComparison comparison)
```

选出最大的 k 个元素并按降序写入输出。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `k`：需要选出的个数；0 返回 0，大于 count 按 count 处理。
- 参数 `output`：输出缓冲，容量至少 min(k, count)。
- 参数 `comparison`：升序比较器。
- 类型参数 `T`：元素类型，须可拷贝赋值。
- 类型参数 `TComparison`：升序比较器（a 小于 b 返回 true）。
- 返回：实际写出元素个数。
#### `TopKFast::Smallest`（方法）

```cpp
static SizeType Smallest(const T* data, SizeType count, SizeType k, T* output, TComparison comparison)
```

选出最小的 k 个元素并按升序写入输出。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `k`：需要选出的个数；0 返回 0，大于 count 按 count 处理。
- 参数 `output`：输出缓冲，容量至少 min(k, count)。
- 参数 `comparison`：升序比较器。
- 类型参数 `T`：元素类型，须可拷贝赋值。
- 类型参数 `TComparison`：升序比较器（a 小于 b 返回 true）。
- 返回：实际写出元素个数。
#### `TransposeFast`（类型）

```cpp
class TransposeFast final {
```

行主序矩阵转置、旋转与翻转工具。

#### `TransposeFast::TransposeFast`（方法）

```cpp
TransposeFast()
```

静态类，禁止实例化。

#### `TransposeFast::Transpose`（方法）

```cpp
static bool Transpose(const T* source, T* destination, SizeType rows, SizeType cols)
```

把 rows×cols 行主序矩阵转置为 cols×rows。

- 参数 `source`：源矩阵。
- 参数 `destination`：目标矩阵，不得与源重叠。
- 参数 `rows`：源行数。
- 参数 `cols`：源列数。
- 类型参数 `T`：可拷贝赋值元素类型。
- 返回：完成返回 true；空指针返回 false，空矩阵直接返回 true。
#### `TransposeFast::Rotate90Clockwise`（方法）

```cpp
static bool Rotate90Clockwise(const T* source, T* destination, SizeType size)
```

顺时针旋转 size×size 方阵 90 度。

- 参数 `source`：源方阵。
- 参数 `destination`：目标方阵，不得与源重叠。
- 参数 `size`：方阵边长。
- 类型参数 `T`：可拷贝赋值元素类型。
- 返回：完成返回 true；空指针返回 false，空矩阵返回 true。
#### `TransposeFast::Rotate90CounterClockwise`（方法）

```cpp
static bool Rotate90CounterClockwise(const T* source, T* destination, SizeType size)
```

逆时针旋转 size×size 方阵 90 度。

- 参数 `source`：源方阵。
- 参数 `destination`：目标方阵，不得与源重叠。
- 参数 `size`：方阵边长。
- 类型参数 `T`：可拷贝赋值元素类型。
- 返回：完成返回 true；空指针返回 false，空矩阵返回 true。
#### `TransposeFast::FlipHorizontal`（方法）

```cpp
static bool FlipHorizontal(const T* source, T* destination, SizeType rows, SizeType cols)
```

水平翻转 rows×cols 矩阵（每行左右镜像）。

- 参数 `source`：源矩阵。
- 参数 `destination`：目标矩阵，不得与源重叠。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 类型参数 `T`：可拷贝赋值元素类型。
- 返回：完成返回 true；空指针返回 false。
#### `TransposeFast::FlipVertical`（方法）

```cpp
static bool FlipVertical(const T* source, T* destination, SizeType rows, SizeType cols)
```

垂直翻转 rows×cols 矩阵（行顺序上下颠倒）。

- 参数 `source`：源矩阵。
- 参数 `destination`：目标矩阵，不得与源重叠。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 类型参数 `T`：可拷贝赋值元素类型。
- 返回：完成返回 true；空指针返回 false。
#### `ZFunctionFast`（类型）

```cpp
class ZFunctionFast final {
```

Z 函数计算与基于 Z 盒的线性模式搜索。

#### `ZFunctionFast::ZFunctionFast`（方法）

```cpp
ZFunctionFast()
```

静态类，禁止实例化。

#### `ZFunctionFast::ZArray`（方法）

```cpp
static void ZArray(const char* data, SizeType length, SizeType* z) noexcept
```

计算字节串的 Z 数组。

- 参数 `data`：字节数组。
- 参数 `length`：字节数。
- 参数 `z`：输出数组，长度至少 length；z[0] 为 length。
#### `ZFunctionFast::Search`（方法）

```cpp
static SizeType Search(StringView text, StringView pattern, Collections::List<SizeType>& positions)
```

线性时间查找模式在文本中的全部起始位置。

- 参数 `text`：文本。
- 参数 `pattern`：模式；空模式不产生匹配。
- 参数 `positions`：输出位置列表（先清空）。
- 返回：匹配次数。
## ASL/Algorithms/AssignmentProblem.h

#### `AssignmentMask`（类型）

```cpp
struct AssignmentMask final {
```

逐格禁忌掩码：标记哪些 (行, 列) 组合允许参与指派。

- 说明：行主序存储，1 表示允许、0 表示禁忌。默认构造（Rows / Columns 均为 0） 表示「不使用掩码」，此时全部组合都允许；一旦启用，形状必须与成本矩阵 完全一致，否则求解直接失败。
#### `AssignmentMask::Rows`（字段）

```cpp
SizeType Rows
```

掩码行数；0 表示不使用掩码。

#### `AssignmentMask::Columns`（字段）

```cpp
SizeType Columns
```

掩码列数；0 表示不使用掩码。

#### `AssignmentMask::Allowed`（字段）

```cpp
Collections::List<Byte> Allowed
```

行主序标志位，1 = 允许、0 = 禁忌，长度应为 Rows * Columns。

#### `AssignmentMask::AllTrue`（方法）

```cpp
static AssignmentMask AllTrue(SizeType rows, SizeType columns)
```

构造一个「全部允许」的掩码。

- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 返回：所有格子都允许的掩码。
#### `AssignmentMask::SetAllowed`（方法）

```cpp
bool SetAllowed(SizeType row, SizeType column, bool allowed)
```

设置某一格是否允许参与指派。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 参数 `allowed`：true 表示允许，false 表示禁忌。
- 返回：下标有效并写入成功返回 true；越界或标志位缺失返回 false。
#### `AssignmentMask::IsAllowed`（方法）

```cpp
bool IsAllowed(SizeType row, SizeType column) const noexcept
```

查询某一格是否允许参与指派。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：允许返回 true；越界或标志位缺失按禁忌处理，返回 false。
#### `AssignmentOptions`（类型）

```cpp
struct AssignmentOptions final {
```

指派求解选项：方向、矩形策略、浮点容差与禁忌掩码。

#### `AssignmentOptions::Maximize`（字段）

```cpp
bool Maximize = false
```

是否求最大收益。为 true 时内部对成本取负再最小化；返回的 TotalCost 仍是原矩阵上选中元素之和（即最大化的目标值）。

#### `AssignmentOptions::AllowPartialAssignment`（字段）

```cpp
bool AllowPartialAssignment = true
```

行数多于列数时是否允许部分指派。为 true 时最多 columns 行被指派， 其余行在 RowToColumn 中记为 AssignmentResult::Unassigned； 为 false 时这种形状直接报错。

#### `AssignmentOptions::Epsilon`（字段）

```cpp
Float64 Epsilon = 1.0e-12
```

浮点成本的绝对容差（默认 1e-12），只在浮点路径生效；整数路径恒按 0 处理，即严格比较。取值必须是有限非负数，否则报错。

#### `AssignmentOptions::Forbidden`（字段）

```cpp
AssignmentMask Forbidden
```

禁忌指派掩码。Rows / Columns 均为 0 表示全部允许；否则形状必须与 成本矩阵一致，且被禁的格子不参与最优解。

#### `AssignmentResult`（类型）

```cpp
struct AssignmentResult final {
```

一次指派求解的结果。

#### `AssignmentResult::Success`（字段）

```cpp
bool Success = false
```

求解是否成功。

#### `AssignmentResult::Error`（字段）

```cpp
String Error
```

失败原因；成功时为空字符串。

#### `AssignmentResult::RowToColumn`（字段）

```cpp
Collections::List<SizeType> RowToColumn
```

行到列的映射，长度等于成本矩阵行数。元素是原矩阵列下标；该行未参与 指派时为哨兵 Unassigned。行数不多于列数时每行都能拿到列。

#### `AssignmentResult::TotalCost`（字段）

```cpp
Float64 TotalCost = 0.0
```

原矩阵上选中元素之和（最大化时是最大收益，同样是元素本身之和）。 浮点路径有约 n·epsilon 的舍入误差；整数路径取精确值时读 TotalCostInteger（该字段只是把同一个整数折成 double）。

#### `AssignmentResult::TotalCostInteger`（字段）

```cpp
Int64 TotalCostInteger
```

整数成本时的精确总和（Int64 累加，零浮点）；浮点成本恒为 0。

#### `AssignmentResult::TotalCostExact`（字段）

```cpp
bool TotalCostExact = false
```

TotalCostInteger 是否有效，即输入成本是否为整数类型。

#### `AssignmentResult::Size`（字段）

```cpp
SizeType Size
```

求解时使用的方阵边长，等于 max(行数, 列数)。

#### `AssignmentResult::RowCount`（字段）

```cpp
SizeType RowCount
```

原始成本矩阵的行数。

#### `AssignmentResult::ColumnCount`（字段）

```cpp
SizeType ColumnCount
```

原始成本矩阵的列数。

#### `AssignmentResult::AssignedCount`（字段）

```cpp
SizeType AssignedCount
```

实际被指派的行数，等于选中格子数（不含哨兵行）。

#### `AssignmentProblem`（类型）

```cpp
class AssignmentProblem final {
```

最小费用（或最大收益）指派求解器：匈牙利算法，O(n³)。

- 说明：无状态工具类。Solve 系列是最小化方向，SolveMaximize 系列是最大化方向 （会把 options.Maximize 强制置为 true）。矩形矩阵按「补零到方阵」求解， 原矩阵下标在 RowToColumn 中原样保留，哑行哑列不会出现在结果里。
#### `AssignmentProblem::Solve`（方法）

```cpp
static bool Solve(const Mathematics::Matrix<T>& cost, AssignmentResult& result, String& error)
```

最小化方向求解方阵或矩形成本矩阵。

- 参数 `cost`：行主序成本矩阵。
- 参数 `result`：输出结果；失败时只保证 Error 与形状字段有意义。
- 参数 `error`：失败原因；成功时清空。
- 类型参数 `T`：成本元素类型（整数或浮点）。
- 返回：成功返回 true。
- 说明：等价于传入默认构造的 AssignmentOptions。
#### `AssignmentProblem::Solve`（方法）

```cpp
static bool Solve(const Mathematics::Matrix<T>& cost, const AssignmentOptions& options, AssignmentResult& result, String& error)
```

带选项的最小化方向求解。

- 参数 `cost`：行主序成本矩阵。
- 参数 `options`：求解选项（方向、矩形策略、容差、禁忌掩码）。
- 参数 `result`：输出结果。
- 参数 `error`：失败原因；成功时清空。
- 类型参数 `T`：成本元素类型（整数或浮点）。
- 返回：成功返回 true。
#### `AssignmentProblem::Solve`（方法）

```cpp
static bool Solve(const T* cost, SizeType rows, SizeType columns, AssignmentResult& result, String& error)
```

最小化方向求解行主序扁平数组。

- 参数 `cost`：行主序成本，长度至少 rows * columns；不能为空指针。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `result`：输出结果。
- 参数 `error`：失败原因；成功时清空。
- 类型参数 `T`：成本元素类型（整数或浮点）。
- 返回：成功返回 true。
#### `AssignmentProblem::Solve`（方法）

```cpp
static bool Solve(const T* cost, SizeType rows, SizeType columns, const AssignmentOptions& options, AssignmentResult& result, String& error)
```

带选项的最小化方向求解行主序扁平数组。

- 参数 `cost`：行主序成本，长度至少 rows * columns；不能为空指针。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `options`：求解选项。
- 参数 `result`：输出结果。
- 参数 `error`：失败原因；成功时清空。
- 类型参数 `T`：成本元素类型（整数或浮点）。
- 返回：成功返回 true。
#### `AssignmentProblem::SolveMaximize`（方法）

```cpp
static bool SolveMaximize(const Mathematics::Matrix<T>& cost, AssignmentResult& result, String& error)
```

最大化方向求解方阵或矩形成本矩阵。

- 参数 `cost`：行主序成本矩阵。
- 参数 `result`：输出结果；TotalCost 是选中元素之和（即最大收益）。
- 参数 `error`：失败原因；成功时清空。
- 类型参数 `T`：成本（收益）元素类型（整数或浮点）。
- 返回：成功返回 true。
#### `AssignmentProblem::SolveMaximize`（方法）

```cpp
static bool SolveMaximize(const Mathematics::Matrix<T>& cost, const AssignmentOptions& options, AssignmentResult& result, String& error)
```

带选项的最大化方向求解方阵或矩形成本矩阵。

- 参数 `cost`：行主序成本矩阵。
- 参数 `options`：求解选项；其中 Maximize 会被强制置为 true。
- 参数 `result`：输出结果。
- 参数 `error`：失败原因；成功时清空。
- 类型参数 `T`：成本（收益）元素类型（整数或浮点）。
- 返回：成功返回 true。
#### `AssignmentProblem::SolveMaximize`（方法）

```cpp
static bool SolveMaximize(const T* cost, SizeType rows, SizeType columns, AssignmentResult& result, String& error)
```

最大化方向求解行主序扁平数组。

- 参数 `cost`：行主序成本，长度至少 rows * columns；不能为空指针。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `result`：输出结果。
- 参数 `error`：失败原因；成功时清空。
- 类型参数 `T`：成本（收益）元素类型（整数或浮点）。
- 返回：成功返回 true。
#### `AssignmentProblem::SolveMaximize`（方法）

```cpp
static bool SolveMaximize(const T* cost, SizeType rows, SizeType columns, const AssignmentOptions& options, AssignmentResult& result, String& error)
```

带选项的最大化方向求解行主序扁平数组。

- 参数 `cost`：行主序成本，长度至少 rows * columns；不能为空指针。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `options`：求解选项；其中 Maximize 会被强制置为 true。
- 参数 `result`：输出结果。
- 参数 `error`：失败原因；成功时清空。
- 类型参数 `T`：成本（收益）元素类型（整数或浮点）。
- 返回：成功返回 true。
## ASL/Algorithms/CentroidDecomposition.h

#### `CentroidDecomposition`（类型）

```cpp
class CentroidDecomposition final {
```

重心分解内核。

#### `CentroidDecomposition::NoParent`（字段）

```cpp
static constexpr UInt32 NoParent = 0xFFFFFFFFu
```

无父节点标记。

#### `CentroidDecomposition::MaximumVertices`（字段）

```cpp
static constexpr SizeType MaximumVertices = 64
```

最大顶点数。

#### `CentroidDecomposition::MaximumEdges`（字段）

```cpp
static constexpr SizeType MaximumEdges = 128
```

最大边数。

#### `CentroidDecomposition::CentroidDecomposition`（方法）

```cpp
CentroidDecomposition()
```

构造 `CentroidDecomposition`：按参数初始化实例。

#### `CentroidDecomposition::Build`（方法）

```cpp
static bool Build(const UndirectedEdge* edges, SizeType edgeCount, UInt32 vertexCount, UInt32* parent, UInt32* depth) noexcept
```

构建重心树，返回是否成功。

## ASL/Algorithms/CombinationNext.h

#### `CombinationNext`（类型）

```cpp
class CombinationNext final {
```

等势组合位掩码递增工具。

#### `CombinationNext::CombinationNext`（方法）

```cpp
CombinationNext()
```

静态类，禁止实例化。

#### `CombinationNext::Next`（方法）

```cpp
static bool Next(UInt32 mask, UInt32& next)
```

用 Gosper 掩码求具有相同置位个数的下一个组合。

- 参数 `mask`：当前位掩码。
- 参数 `next`：输出下一个组合掩码。
- 返回：存在更高位的同势组合返回 true，否则返回 false。
## ASL/Algorithms/CombinatorialOptimization.h

#### `KnapsackResult`（类型）

```cpp
struct KnapsackResult final {
```

背包类问题（0/1、有界、无界）的求解结果。

#### `KnapsackResult::Value`（字段）

```cpp
Int64 Value
```

最优总价值。

- 说明：不存在可行解（每件物品都单独超重）时为 0，且 `Feasible` 为 false。 注意价值允许为负：此时「什么都不选」是更好的解，DP 的初值 0 已经涵盖。
#### `KnapsackResult::Counts`（字段）

```cpp
Collections::List<UInt32> Counts
```

每个物品被选中的件数。

- 说明：长度等于物品数。0/1 背包里取值只能是 0 或 1； 有界与无界背包里不超过各自的可用件数（无界背包实际上界由容量决定）。
#### `KnapsackResult::Weight`（字段）

```cpp
UInt64 Weight
```

选中物品的实际总重量（用于验证容量约束）。

#### `KnapsackResult::Feasible`（字段）

```cpp
bool Feasible = false
```

是否存在至少一种可行选择。

#### `SubsetSumResult`（类型）

```cpp
struct SubsetSumResult final {
```

子集和问题的求解结果。

#### `SubsetSumResult::Reachable`（字段）

```cpp
bool Reachable = false
```

是否存在一个子集，其和恰好等于目标值。

#### `SubsetSumResult::Taken`（字段）

```cpp
Collections::List<UInt8> Taken
```

每个元素是否被选中（仅在可回溯的入口里填充）。

#### `SubsetSumResult::Sum`（字段）

```cpp
UInt64 Sum
```

被选中元素的和（验证用；可达时必等于目标值）。

#### `CountResult`（类型）

```cpp
struct CountResult final {
```

子集和 / 零钱兑换的方案计数结果。

#### `CountResult::Count`（字段）

```cpp
UInt64 Count
```

方案数。

- 说明：溢出时置为 0，并把 `Overflow` 置为 true —— 见结构体说明。
#### `CountResult::Overflow`（字段）

```cpp
bool Overflow = false
```

方案数是否超出 UInt64 的可表示范围。

- 说明：为 true 时 `Count` 被置 0 而不是回绕后的垃圾值。 这里刻意不返回「部分和」，因为部分和既不是下界也不能参与比较， 拿它当方案数用只会引出更隐蔽的错误。
#### `CoinChangeResult`（类型）

```cpp
struct CoinChangeResult final {
```

最小硬币数与零钱兑换方案的结果。

#### `CoinChangeResult::CoinCount`（字段）

```cpp
UInt64 CoinCount
```

最小硬币数（不可达时为 `kUnreachable`）。

#### `CoinChangeResult::Used`（字段）

```cpp
Collections::List<UInt32> Used
```

每种硬币使用的枚数。

#### `CoinChangeResult::Reachable`（字段）

```cpp
bool Reachable = false
```

是否存在凑出目标的方案。

#### `CombinatorialOptimization`（类型）

```cpp
class CombinatorialOptimization final {
```

背包族、子集和与零钱兑换的精确整数求解器。

- 说明：全部函数静态、无状态、可并发调用。重量用 UInt64、价值用 Int64、 计数用 UInt64 并附溢出标志。 返回值语义统一为：`false` 表示**参数非法或规模超出可分配范围**， 此时输出对象被清空成默认值。参数合法但无可行解时返回 `true`， 输出的 `Feasible` / `Reachable` 为 false。 这两种「失败」必须区分开：前者是调用写错了，后者是问题本身无解， 混在一起会让调用方无法判断该修代码还是该改输入。
#### `CombinatorialOptimization::CombinatorialOptimization`（方法）

```cpp
CombinatorialOptimization()
```

禁止实例化。

#### `CombinatorialOptimization::ZeroOneKnapsack`（方法）

```cpp
static bool ZeroOneKnapsack(SizeType count, const Collections::List<UInt64>& weights, const Collections::List<Int64>& values, UInt64 capacity, KnapsackResult& result)
```

0/1 背包：每件物品最多选一次，求容量约束下的最大价值。

- 参数 `count`：物品数。
- 参数 `weights`：每件物品的重量（UInt64，非负）。
- 参数 `values`：每件物品的价值（Int64，允许为负）。
- 参数 `capacity`：总容量。
- 参数 `result`：输出：最优价值、每件选中件数、总重量。
- 返回：参数合法且规模可控返回 true。
- 说明：状态转移是经典的 `best[c] = max(best[c], best[c − wᵢ] + vᵢ)`， 容量维必须**从大到小**遍历：从小到大遍历会让同一件物品被重复选入， 那正是无界背包的状态转移，两者只差一个循环方向。 回溯靠并行的 `choice[c]` 表记录「把 best[c] 推到当前值的物品」， 然后从 `capacity` 开始按 `c ← c − w[choice[c]]` 往回走。 更新条件必须是严格大于，否则并列时 choice 会指向另一件物品， 回溯出的方案虽然不是更差，但 Weight 与 Counts 会和调用方预期不符。 有效容量会先截到「全部重量之和」：再多容量都用不上， 而截断这一步能让「容量 1e18、物品只有 3 件」这类输入照常工作。
#### `CombinatorialOptimization::ReconstructZeroOne`（方法）

```cpp
static bool ReconstructZeroOne( SizeType count, const Collections::List<UInt64>& weights, const Collections::List<Int64>& values, UInt64 limit, Collections::List<UInt32>& counts)
```

从 0/1 背包的最优值重建一件可行方案（每件至多一次）。

- 参数 `count`：物品数。
- 参数 `weights`：每件物品重量。
- 参数 `values`：每件物品价值。
- 参数 `limit`：有效容量。
- 参数 `counts`：输出：每件物品选中件数（0 或 1）。
- 返回：重建成功返回 true；所需内存超出预算时返回 false。
- 说明：**为什么不能用一维的 `choice[c]` 表回溯**：一维滚动表只保留「最终值」， 而 `choice[c]` 记的是「最后一次把 best[c] 推高的物品」。 第 i 件物品更新后，`choice[c]` 可能指向第 i 件，但 `best[c − w_i]` 又可能是**同一个 i** 在更早的迭代里写下的，于是回溯会把第 i 件 用两次。实测 `weights=[6,3,2]`、`values=[5,9,6]`、`limits=[0,2,2]`、 容量 9（有界背包展开成 4 个束）时，回溯出 4 个束、总价值 27， 而真实最优是 24 —— Counts 与 Value 互相矛盾。 正确做法是保留**逐物品的前缀表** `prefix[i][c]` = 只考虑前 i 件、 容量 c 的最优值，然后从 (count, limit) 反向走： 若 `prefix[i][c] != prefix[i−1][c]`，说明第 i 件被选中。 这样每一步都是精确判定，不存在「同一件被用两次」的可能。 代价是 O(count·limit) 的内存，因此这里加了预算守卫： 超过 `kMaxReconstructEntries` 就返回 false，让调用方知道 「值是对的，但方案没给出来」，而不是悄悄给出一个错误方案。
#### `CombinatorialOptimization::BoundedKnapsack`（方法）

```cpp
static bool BoundedKnapsack(SizeType count, const Collections::List<UInt64>& weights, const Collections::List<Int64>& values, const Collections::List<UInt64>& limits, UInt64 capacity, KnapsackResult& result)
```

有界背包：每件物品有独立件数上限。

- 参数 `count`：物品种类数。
- 参数 `weights`：每类物品单件重量。
- 参数 `values`：每类物品单件价值。
- 参数 `limits`：每类物品的可用件数。
- 参数 `capacity`：总容量。
- 参数 `result`：输出：最优价值与每类实际选中件数。
- 返回：参数合法且规模可控返回 true。
- 说明：用**二进制拆分**把「k 件同类物品」变成 O(log k) 个 0/1 物品 （1、2、4、…、余数），然后跑 0/1 背包。这比「三状态 DP」省一层循环， 也比逐件展开（k 件就是 k 个 0/1 物品）快得多。 拆分必须处理**余数**：把 k 写成 1+2+4+…+2^t + r，若漏掉 r， 可达件数就不再覆盖 0..k，会漏解。反过来，若把最后一段也当成 2 的幂（即凑到 2^(t+1)），则会超出上限，选出超过 k 件。 拆分后同类物品的「件数」通过一张虚拟物品 → 原物品的映射表还原， 因此 Counts 记录的是真实件数而不是包数。
#### `CombinatorialOptimization::UnboundedKnapsack`（方法）

```cpp
static bool UnboundedKnapsack(SizeType count, const Collections::List<UInt64>& weights, const Collections::List<Int64>& values, UInt64 capacity, KnapsackResult& result)
```

无界背包：每类物品可任取多件。

- 参数 `count`：物品种类数。
- 参数 `weights`：每类物品单件重量。
- 参数 `values`：每类物品单件价值。
- 参数 `capacity`：总容量。
- 参数 `result`：输出：最优价值与每类件数。
- 返回：参数合法且规模可控返回 true。
- 说明：与 0/1 背包的唯一差别是容量维**从小到大**遍历： `best[c]` 引用同一轮里已经更新过的 `best[c − wᵢ]`， 于是同一件物品可以被重复计入，正好对应「可以取多件」。 重量为 0 且价值为正的物品会被拒绝（返回 false）：它的最优解是 无穷多件，DP 会陷入「无限改进但其实每轮都只加一点」的循环， 更重要的是这种情况下问题本身没有有限最优解，必须让调用方知道。 重量为 0 且价值 ≤ 0 的物品无害（永远不会被选中），直接跳过。
#### `CombinatorialOptimization::SubsetSum`（方法）

```cpp
static bool SubsetSum(SizeType count, const Collections::List<UInt64>& values, UInt64 target, SubsetSumResult& result)
```

子集和：判定是否存在和恰好等于目标的子集，并给出一个方案。

- 参数 `count`：元素个数。
- 参数 `values`：元素值（UInt64）。
- 参数 `target`：目标和。
- 参数 `result`：输出：可达性、每个元素是否选中、实际和。
- 返回：参数合法且规模可控返回 true。
- 说明：用位并行（每 64 个状态压进一个 UInt64 字）做可达性推进： `bits |= bits << v`。这比逐元素逐容量循环快一个数量级， 因为一次移位就把 64 个状态一起推进了。 回溯时必须**从后往前**、并且从头重新推导每一位：位并行只记录了 「最终可达」，并不保留「由哪个元素推到」的信息。这里的做法是 再跑一遍「逐元素前缀可达性」（`prefix[i]` = 前 i 个元素能凑出的集合）， 然后从 target 反向下降：若 `target − vᵢ` 在前 i 个元素里可达， 就说明 vᵢ 必须被选中。这条推理成立的前提是每个元素只能选一次， 而元素值可以为 0 —— 值为 0 的元素永远可有可无，回溯时一律不选。
#### `CombinatorialOptimization::CountSubsetSum`（方法）

```cpp
static bool CountSubsetSum(SizeType count, const Collections::List<UInt64>& values, UInt64 target, CountResult& result)
```

子集和方案计数：有多少个不同的下标子集，其和恰好等于目标。

- 参数 `count`：元素个数。
- 参数 `values`：元素值。
- 参数 `target`：目标和。
- 参数 `result`：输出：方案数与溢出标志。
- 返回：参数合法且规模可控返回 true。
- 说明：与「判定可达」不同，计数必须**逐元素、容量从大到小**更新： 从小到大遍历会把「同一个元素用多次」的组合也算进来， 于是方案数被显著高估，而小规模例子里看起来又「差不多对」。 值为 0 的元素是计数的陷阱：它让每个已有方案「翻倍」 （选或不选都不改变和）。本实现按定义把下标子集视为不同方案， 因此 0 值元素确实会让计数乘 2 —— 这一点写进文档而不是偷偷跳过。
#### `CombinatorialOptimization::MinCoinCount`（方法）

```cpp
static bool MinCoinCount(SizeType coinCount, const Collections::List<UInt64>& coins, UInt64 amount, CoinChangeResult& result)
```

最小硬币数：凑出目标金额所需的最少硬币枚数。

- 参数 `coinCount`：硬币面额种类数。
- 参数 `coins`：每种硬币的面额（必须为正）。
- 参数 `amount`：目标金额。
- 参数 `result`：输出：最小枚数、每种硬币用了几枚、是否可达。
- 返回：参数合法且规模可控返回 true。
- 说明：这是**无界背包的价值取 1、重量取面额**的特例： 最小化枚数等价于在「恰好凑满」的约束下最小化件数。 面额为 0 的硬币必须拒绝（它可以无限次使用却毫无贡献， 会让「凑出任意金额都用 0 枚」这类荒谬结论混进来）。 转移时用 `kUnreachable` 表示「该金额还凑不出」， 并且在读取 `best[amount − coin]` 前先判它是否可达 —— 直接对 `kUnreachable` 做加法会回绕成一个很小的数， 于是「凑不出」被误判成「一枚就够」。
#### `CombinatorialOptimization::CoinChangeWays`（方法）

```cpp
static bool CoinChangeWays(SizeType coinCount, const Collections::List<UInt64>& coins, UInt64 amount, CountResult& result)
```

零钱兑换方案计数：用无限制供应的硬币凑出目标金额的方案数。

- 参数 `coinCount`：硬币面额种类数。
- 参数 `coins`：每种硬币的面额（必须为正）。
- 参数 `amount`：目标金额。
- 参数 `result`：输出：方案数与溢出标志。
- 返回：参数合法且规模可控返回 true。
- 说明：这是「组合数」而不是「排列数」：{1,1,2} 与 {1,2,1} 算同一种方案。 因此循环顺序必须是**硬币在外、金额在内**（且金额从小到大）。 反过来的循环顺序会把每种排列都各算一次 —— 小例子（只有一种硬币） 完全看不出来，两种写法答案相同；只有两种以上面额才会暴露， 且差距随面额数呈阶乘增长。
#### `CombinatorialOptimization::BoundedCoinChangeWays`（方法）

```cpp
static bool BoundedCoinChangeWays( SizeType coinCount, const Collections::List<UInt64>& coins, const Collections::List<UInt64>& limits, UInt64 amount, CountResult& result)
```

有界零钱兑换：每种硬币各有件数上限，求方案数。

- 参数 `coinCount`：硬币面额种类数。
- 参数 `coins`：每种硬币的面额。
- 参数 `limits`：每种硬币的可用件数。
- 参数 `amount`：目标金额。
- 参数 `result`：输出：方案数与溢出标志。
- 返回：参数合法且规模可控返回 true。
- 说明：问题是「第 c 种硬币最多用 k 枚」。朴素三重循环是 O(种类 · 件数 · 金额)，件数大时不可接受。 正确做法是**同余类前缀和**：固定硬币 c 后，把下标按 c 的同余类 分成若干条链（r, r+c, r+2c, …）， `new[t] = Σ_{j=0..k} old[t − j·c]` 正是该链上一个长度 k+1 的滑动窗口和，于是单枚硬币只需 O(金额)。 这里有**两个必须同时成立的细节**，缺一个就会出错： 窗口里的项必须来自 `old`（本轮硬币处理**之前**的快照）。 如果在推进中直接读被改写的 `ways[t−c]`，前缀和立刻失去意义。 写回 `ways[t]` 与读取 `old[t]` 必须用两张不同的数组 （或一次性快照），不能原地滚。 第一版就是原地滚的写法，400 组随机用例错了 17 组 （例如 coins=[2,1]、limits=[2,1]、amount=6：真值为 0 种方案，错答 1 种）。 也考虑过**二进制拆解**（把 k 枚折成 1、2、4、… 束各做一次 0/1 转移）， 但它不适用于**计数**：k=4 拆成 1+2+1 时两个「1 束」不可区分， 用 1 枚与用 2 枚的同一方案会被重复计入（实测 1500 组里错 463 组）。 拆解只对「最优值」类问题安全，对方案计数不安全。
## ASL/Algorithms/DifferenceArray.h

#### `DifferenceArray`（类型）

```cpp
class DifferenceArray final {
```

Int64 差分数组工具。

#### `DifferenceArray::DifferenceArray`（方法）

```cpp
DifferenceArray()
```

静态类，禁止实例化。

#### `DifferenceArray::Build`（方法）

```cpp
static void Build(const Int64* values, SizeType count, Int64* diff) noexcept
```

由原数组构建差分数组。

- 参数 `values`：原数组。
- 参数 `count`：元素个数。
- 参数 `diff`：输出差分数组（长度至少 count）。
#### `DifferenceArray::Apply`（方法）

```cpp
static void Apply(const Int64* diff, SizeType count, Int64* output) noexcept
```

由差分数组重建原数组。

- 参数 `diff`：差分数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组（长度至少 count，可与 diff 相同）。
#### `DifferenceArray::RangeAdd`（方法）

```cpp
static bool RangeAdd(Int64* diff, SizeType count, SizeType left, SizeType right, Int64 delta) noexcept
```

对区间 [left, right) 增加 delta。

- 参数 `diff`：差分数组。
- 参数 `count`：元素个数。
- 参数 `left`：起始下标（含）。
- 参数 `right`：结束下标（不含）。
- 参数 `delta`：增量。
- 返回：区间合法返回 true。
## ASL/Algorithms/DominatorTree.h

#### `DominatorTree`（类型）

```cpp
class DominatorTree final {
```

有向图的支配树与支配边界。

- 说明：顶点编号 0..`VertexCount()−1`，入口（root）必须显式给出。 本模块只处理**有向**图；无向图上的支配没有公认定义， 需要时应先给每条无向边补上双向弧再调用。 输入一律是「弧表」（等长的 from / to 两条数组）而不是邻接结构， 这样调用方可以从任意图表示（邻接矩阵、边流、控制流图）直接转换过来。 所有函数都没有静态可变状态，可以并发调用。
#### `DominatorTree::DominatorTree`（方法）

```cpp
DominatorTree()
```

禁止实例化。

#### `DominatorTree::BuildLengauerTarjan`（方法）

```cpp
static bool BuildLengauerTarjan(SizeType vertexCount, const Collections::List<SizeType>& from, const Collections::List<SizeType>& to, SizeType root, Collections::List<SizeType>& idom)
```

用 Lengauer–Tarjan 算法计算直接支配点。

- 参数 `vertexCount`：顶点数。
- 参数 `from`：弧尾数组。
- 参数 `to`：弧头数组，与 等长。
- 参数 `root`：入口顶点编号。
- 参数 `idom`：输出：长度 ； 入口指向自己，不可达点为 `kUnreachable`。
- 返回：成功返回 true；参数非法返回 false（输出被清空）。
- 说明：完整的三步流程，一步都不能省： **DFS 编号**：给每个可达顶点一个 dfn，同时记下 DFS 树上的父节点。 **半支配点**：按 dfn 从大到小处理，对 v 的每个前驱 w 求 `semi[v] = min(semi[v], semi[Eval(w)])`；把 v 挂进 `bucket[vertex[semi[v]]]`；然后 `Link(parent[v], v)`， 并给 `bucket[parent[v]]` 里所有点定下 idom。 **回填**：按 dfn 从小到大，凡 `idom[w] != vertex[semi[w]]` 的，改写成 `idom[idom[w]]`。 第 3 步是必须的：第 2 步给出的只是「可能是 idom 的候选」， 只有当候选恰好是半支配点本身时它才是最终答案，否则要沿 idom 链上溯一层。 漏掉这一步会让一部分点的 idom 停在某个**非直接**支配点上， 树看起来还成立（每个点都有父亲、都能走到入口），但支配边界全错。 `Eval`/`Link` 用路径压缩（不做按秩合并）。这是 LT 论文里 的简化版，复杂度退到 O((V+E)·log V)，但对本库的目标规模 （控制流图动辄上万点）已经足够，而且比带平衡的版本短得多、更容易写对。
#### `DominatorTree::BuildIterative`（方法）

```cpp
static bool BuildIterative(SizeType vertexCount, const Collections::List<SizeType>& from, const Collections::List<SizeType>& to, SizeType root, Collections::List<SizeType>& idom)
```

用迭代数据流（Cooper–Harvey–Kennedy）计算直接支配点。

- 参数 `vertexCount`：顶点数。
- 参数 `from`：弧尾数组。
- 参数 `to`：弧头数组。
- 参数 `root`：入口顶点编号。
- 参数 `idom`：输出：与 `BuildLengauerTarjan` 完全相同的约定。
- 返回：成功返回 true；参数非法返回 false（输出被清空）。
- 说明：算法：先 DFS 求逆后序（RPO），再在 RPO 上反复用 `idom[b] = 各可达前驱在树上的 LCA` 更新，直到不再变化。 为什么必须按 RPO 扫：idom[b] 只依赖在 RPO 中更早的节点， 因此单趟扫描就能定下大部分答案，实测收敛通常只需 2~3 轮。 若按编号顺序扫，长链状控制流图上可能退化到 O(V) 轮， 每轮又重新求 LCA，总代价直接掉到 O(V³)。 求 LCA 用「沿 idom 链上溯并比较 RPO 名次」的朴素法，每次 O(树高)。 注意比较的必须是 RPO 名次而不是深度：迭代过程中部分 idom 还是 过期的猜测，深度可能暂时是错的，但「祖先的 RPO 名次必然小于后代」 这条性质在任何中间状态下都成立 —— 它是收敛性的依据。
#### `DominatorTree::Dominates`（方法）

```cpp
static bool Dominates(const Collections::List<SizeType>& idom, SizeType dominator, SizeType vertex)
```

沿 idom 链判断 是否支配 。

- 参数 `idom`：idom 数组。
- 参数 `dominator`：候选支配点。
- 参数 `vertex`：被检查的顶点。
- 返回：支配返回 true。
- 说明：v 支配自己算作 true（支配是自反的偏序）。 不可达点**只**被自己支配 —— 这与「空集里任何命题都成立」的直觉相反， 但对调用方更实用：不会因为一个不可达点就把整条链判成「被入口支配」。
#### `DominatorTree::Depth`（方法）

```cpp
static SizeType Depth(const Collections::List<SizeType>& idom, SizeType vertex)
```

支配树的深度（入口为 0）。

- 参数 `idom`：idom 数组。
- 参数 `vertex`：顶点。
- 返回：深度；不可达点返回 `kUnreachable`。
- 说明：沿 idom 向上走到「父亲是自己」（即入口）为止 —— **不能**用 「parent != kUnreachable」当循环条件，因为入口的父亲是自己， 那样会死循环。这是本模块最容易写错的一处。
#### `DominatorTree::BuildChildren`（方法）

```cpp
static bool BuildChildren(const Collections::List<SizeType>& idom, Collections::List<Collections::List<SizeType>>& children)
```

把顶点按 idom 分组，得到支配树的孩子列表。

- 参数 `idom`：idom 数组。
- 参数 `children`：输出：长度 = idom.Count()，`children[v]` 是 v 的直接被支配点。
- 返回：成功返回 true。
- 说明：入口**不**进入任何人的孩子列表（它的 idom 是自己）； 不可达点也不进入 —— 它们不在树上。
#### `DominatorTree::BuildDominanceFrontier`（方法）

```cpp
static bool BuildDominanceFrontier( SizeType vertexCount, const Collections::List<SizeType>& from, const Collections::List<SizeType>& to, const Collections::List<SizeType>& idom, Collections::List<Collections::List<SizeType>>& frontier)
```

计算支配边界：`frontier[v]` = 「被 v 支配、但 v 并不严格支配其全部前驱」的点。

- 参数 `vertexCount`：顶点数。
- 参数 `from`：弧尾数组。
- 参数 `to`：弧头数组。
- 参数 `idom`：已经算好的 idom 数组。
- 参数 `frontier`：输出：长度 的列表数组，各自去重并升序。
- 返回：成功返回 true；参数非法返回 false。
- 说明：支配边界是 SSA 构造的核心：φ 函数恰好放在「定义点的支配边界」上。 标准算法对每个有多个前驱的点 b，沿每个前驱 p 的 idom 链往上走， 只要还没走到 `idom[b]` 就把 b 塞进 `frontier[当前点]`。 必须**边走边判**，一旦走到 `idom[b]` 就停。有个常见写法是 「先走到入口再统一判断」，那样会把 b 错误地塞进 idom 链上更高的祖先 —— 因为那些点严格支配 b 的所有前驱，b 根本不是它们的支配边界成员。 输出保证去重且升序：同一对 (v, b) 可能经多条路径被找到， 不过滤调用方就会拿到重复项；升序则让结果可以直接逐项比较。
#### `DominatorTree::Validate`（方法）

```cpp
static bool Validate(const Collections::List<SizeType>& idom, SizeType root, Collections::List<SizeType>& problem)
```

校验 idom 数组满足支配树的全部结构约束。

- 参数 `idom`：待检查的 idom 数组。
- 参数 `root`：入口编号。
- 参数 `problem`：输出：失败处的顶点编号（成功时清空）。
- 返回：合法返回 true。
- 说明：检查四件事，任何一条不成立都说明构建过程有缺陷： 入口的 idom 是它自己； 非入口点不能是自己的父亲（`idom[v] != v`）—— 那意味着树在这里断了； 可达点的父亲也必须可达，否则「不可达」会沿链传染； 沿 idom 链上溯必须在有限步内到达入口（无环、不卡在中间）。
## ASL/Algorithms/DoubleArrayTrie.h

#### `DoubleArrayTrie`（类型）

```cpp
class DoubleArrayTrie final {
```

双数组前缀树（字节键）。

#### `DoubleArrayTrie::DoubleArrayTrie`（方法）

```cpp
DoubleArrayTrie()
```

构造 `DoubleArrayTrie`：按参数初始化实例。

#### `DoubleArrayTrie::DoubleArrayTrie`（方法）

```cpp
explicit DoubleArrayTrie(const std::vector<std::string>& keys)
```

由键集合构建（内部排序去重）。

#### `DoubleArrayTrie::Build`（方法）

```cpp
void Build(const std::vector<std::string>& keys)
```

重建；重复调用会丢弃旧内容。

#### `DoubleArrayTrie::Size`（方法）

```cpp
SizeType Size() const noexcept
```

键数量（去重后）。

#### `DoubleArrayTrie::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

双数组实际状态数。

#### `DoubleArrayTrie::Contains`（方法）

```cpp
bool Contains(const std::string& key) const
```

键是否存在。

#### `DoubleArrayTrie::CommonPrefixSearch`（方法）

```cpp
std::vector<SizeType> CommonPrefixSearch( const std::string& key) const
```

键的每个「终态前缀」长度（按从短到长）。例如 "abcd" 在字典含 "a","abc" 时返回 {1,3}。

#### `DoubleArrayTrie::Enumerate`（方法）

```cpp
std::vector<std::string> Enumerate( const std::string& prefix, SizeType limit = 0) const
```

枚举以 prefix 开头的键（升序，limit==0 表示不限）。prefix 本身 不是字典中的路径时返回空表。

#### `DoubleArrayTrie::All`（方法）

```cpp
std::vector<std::string> All() const
```

全部键（升序）。

## ASL/Algorithms/DuplicateDetect.h

#### `DuplicateDetect`（类型）

```cpp
class DuplicateDetect final {
```

重复值检测工具。

#### `DuplicateDetect::DuplicateDetect`（方法）

```cpp
DuplicateDetect()
```

静态类，禁止实例化。

#### `DuplicateDetect::HasDuplicate`（方法）

```cpp
static bool HasDuplicate(const Int32* data, SizeType count) noexcept
```

判断数组中是否存在重复元素。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 返回：存在重复返回 true。
## ASL/Algorithms/DynamicConnectivity.h

#### `DynamicConnectivityOperation`（类型）

```cpp
struct DynamicConnectivityOperation final {
```

动态图操作。

#### `DynamicConnectivityOperation::Kind`（类型）

```cpp
enum class Kind : UInt8 {
```

操作种类。

#### `DynamicConnectivityOperation::Add`（枚举值）

```cpp
Add = 0
```

加边。

#### `DynamicConnectivityOperation::Remove`（枚举值）

```cpp
Remove = 1
```

删边。

#### `DynamicConnectivityOperation::Query`（枚举值）

```cpp
Query = 2
```

查询连通性。

#### `DynamicConnectivityOperation::Type`（字段）

```cpp
Kind Type = Kind::Query
```

种类。

#### `DynamicConnectivityOperation::A`（字段）

```cpp
UInt32 A
```

端点 A。

#### `DynamicConnectivityOperation::B`（字段）

```cpp
UInt32 B
```

端点 B。

#### `DynamicConnectivity`（类型）

```cpp
class DynamicConnectivity final {
```

离线动态连通性求解器。

#### `DynamicConnectivity::DynamicConnectivity`（方法）

```cpp
DynamicConnectivity()
```

构造 `DynamicConnectivity`：按参数初始化实例。

#### `DynamicConnectivity::Solve`（方法）

```cpp
static std::vector<UInt8> Solve( SizeType nodeCount, const std::vector<DynamicConnectivityOperation>& operations)
```

求解全部查询。

- 参数 `nodeCount`：顶点数。
- 参数 `operations`：按时间排列的操作。
- 返回：每条 Query 的 1/0 结果。
## ASL/Algorithms/EulerianPath.h

#### `EulerianKind`（类型）

```cpp
enum class EulerianKind : UInt8 {
```

欧拉路径类型。

#### `None`（枚举值）

```cpp
None = 0
```

不存在。

#### `Trail`（枚举值）

```cpp
Trail = 1
```

存在开放路径（起点与终点不同）。

#### `Circuit`（枚举值）

```cpp
Circuit = 2
```

存在回路（起点与终点相同）。

#### `EulerianPath`（类型）

```cpp
class EulerianPath final {
```

欧拉路径求解器。

#### `EulerianPath::EulerianPath`（方法）

```cpp
EulerianPath()
```

构造 `EulerianPath`：按参数初始化实例。

#### `EulerianPath::ClassifyUndirected`（方法）

```cpp
static EulerianKind ClassifyUndirected( const std::vector<std::vector<SizeType>>& adjacency)
```

判定无向图的欧拉类型。

- 参数 `adjacency`：对称邻接表，平行边重复出现。
- 返回：None / Trail / Circuit。
#### `EulerianPath::FindUndirected`（方法）

```cpp
static bool FindUndirected( const std::vector<std::vector<SizeType>>& adjacency, std::vector<SizeType>& path)
```

求无向图的一条欧拉路径。

- 参数 `adjacency`：对称邻接表，平行边重复出现。
- 参数 `path`：输出顶点序列。
- 返回：存在时返回 true。
#### `EulerianPath::ClassifyDirected`（方法）

```cpp
static EulerianKind ClassifyDirected( const std::vector<std::vector<SizeType>>& adjacency)
```

判定有向图的欧拉类型。

- 参数 `adjacency`：邻接表，adjacency[u] 为 u 的出边终点。
- 返回：None / Trail / Circuit。
#### `EulerianPath::FindDirected`（方法）

```cpp
static bool FindDirected( const std::vector<std::vector<SizeType>>& adjacency, std::vector<SizeType>& path)
```

求有向图的一条欧拉路径。

- 参数 `adjacency`：邻接表。
- 参数 `path`：输出顶点序列。
- 返回：存在时返回 true。
## ASL/Algorithms/ExactCover.h

#### `ExactCoverResult`（类型）

```cpp
struct ExactCoverResult final {
```

精确覆盖的求解结果：是否成功、选中的行、搜索代价与中止标志。

- 说明：无解时 Solved 为 false 且 SelectedRows 为空；被节点上限打断时额外把 Aborted 置为 true，此时 Solved 同样为 false（不返回部分解）。
#### `ExactCoverResult::Solved`（字段）

```cpp
bool Solved = false
```

是否求出了一个解；被节点上限中止时必为 false。

#### `ExactCoverResult::SelectedRows`（字段）

```cpp
Collections::List<Int32> SelectedRows
```

选中的行下标，按输入顺序（AddRow 的调用顺序）升序排列。

- 说明：空覆盖（没有主列需要覆盖）也会给出一个 Solved 为 true、本字段为空的 结果，因为「一行都不选」正是那个唯一解。未求解或失败时本字段为空。
#### `ExactCoverResult::NodesExplored`（字段）

```cpp
Int64 NodesExplored
```

记录本结果时的累计覆盖代价：摘除一个链表节点计 1。

- 说明：只在正向（CoverColumn）累加，回退不重复计量，因此它单调反映实际推进 量；Enumerate 返回的多个结果按发现顺序递增，可用来比较「解离搜索根 有多远」。
#### `ExactCoverResult::SearchSteps`（字段）

```cpp
Int64 SearchSteps
```

记录本结果时的累计搜索步数：进入搜索递归（搜索树结点）的次数。

#### `ExactCoverResult::Aborted`（字段）

```cpp
bool Aborted = false
```

是否因节点上限被打断；为 true 时 Solved 必为 false。

#### `ExactCover`（类型）

```cpp
class ExactCover final {
```

精确覆盖求解器：Algorithm X + Dancing Links，支持主列 / 次级列与节点上限。

- 说明：典型用法：构造时给出主列数 → 逐行调用 AddRow 声明该行覆盖哪些列 → 调用 Solve / SolveBest / Enumerate / CountSolutions。列号是 [0, ColumnCount()) 内的连续下标，行号就是 AddRow 的调用顺序。同一个对象 可以被反复求解（每次搜索前内部结构都会完全复位），但不可并发使用。
#### `ExactCover::DlxNode`（类型）

```cpp
struct DlxNode final {
```

DLX 节点：双向十字循环链表里的一格，全部用 arena 下标互连。

- 说明：对外公开是为了便于在调试器里查看链表状态与统计内存占用；字段由 ExactCover 自己维护，外部改动会破坏覆盖关系并使求解结果未定义。
#### `ExactCover::DlxNode::Left`（字段）

```cpp
Int32 Left
```

水平环上的左邻居下标。

#### `ExactCover::DlxNode::Right`（字段）

```cpp
Int32 Right
```

水平环上的右邻居下标。

#### `ExactCover::DlxNode::Up`（字段）

```cpp
Int32 Up
```

垂直环上的上邻居下标。

#### `ExactCover::DlxNode::Down`（字段）

```cpp
Int32 Down
```

垂直环上的下邻居下标。

#### `ExactCover::DlxNode::Column`（字段）

```cpp
Int32 Column
```

所属列头节点的下标；列头节点指向自己。

#### `ExactCover::DlxNode::Row`（字段）

```cpp
Int32 Row = -1
```

所在行号；列头与根节点为 -1。

#### `ExactCover::DlxNode::Size`（字段）

```cpp
Int32 Size
```

该列当前的节点个数；仅列头节点有效。

#### `ExactCover::DlxNode::Secondary`（字段）

```cpp
Int32 Secondary
```

是否次级列；仅列头节点有效，1 表示次级列。

#### `ExactCover::ExactCover`（方法）

```cpp
explicit ExactCover(Int32 columnCount)
```

构造一个只含主列的精确覆盖实例。

- 参数 `columnCount`：主列个数，主列号即 [0, columnCount)；负数按 0 处理。
- 说明：主列必须各被覆盖恰好一次；次级列（见 AddSecondaryColumn）只需至多一次。 构造之后只能通过 AddSecondaryColumn 继续增加次级列，主列数不再变化。
#### `ExactCover::AddSecondaryColumn`（方法）

```cpp
Int32 AddSecondaryColumn()
```

追加一个次级列（该列至多被覆盖一次，可以完全不被覆盖）。

- 返回：新列的下标，等于追加前的 ColumnCount()；此后 ColumnCount() 加一。
- 说明：次级列表达「互斥但不必填满」的约束：N 皇后里「某一列 / 某条斜线至多 一个皇后」、数独里「某行某数字只能出现一次」都属于这一类。搜索时只会 主动挑选主列；次级列不会被选为目标列，但一旦某行被选中，它的次级列 仍会被覆盖，从而把冲突行从候选集中摘掉。 请在引用该列号的 AddRow 之前调用（列号必须先存在，引用不存在的列会 返回 -1）。追加只是把新列头接到水平环尾部，所以即使在已有行之后再 追加，也不会破坏「主列在前、次级列在后」的顺序。
#### `ExactCover::AddRow`（方法）

```cpp
Int32 AddRow(const Collections::List<Int32>& columns)
```

追加一行，声明该行覆盖了哪些列。

- 参数 `columns`：该行覆盖的列号列表；列号必须互不相同且落在 [0, ColumnCount()) 内， 列表不可为空。
- 返回：成功返回该行的行号（从 0 开始，等于调用前的 RowCount()），非法输入返回 -1。
- 说明：列号越界、行内出现重复列、空行、或 arena 节点数即将越过 Int32 上限时， 不做任何修改并返回 -1（矩阵保持调用前的状态）。行内列号的先后顺序不 影响语义，但按升序传入更易读，也让垂直环的遍历顺序更好预测。
#### `ExactCover::AddRow`（方法）

```cpp
Int32 AddRow(std::initializer_list<Int32> columns)
```

用花括号列表追加一行，语义与接受 List 的重载完全相同。

- 参数 `columns`：该行覆盖的列号列表。
- 返回：成功返回行号，非法输入返回 -1。
#### `ExactCover::Solve`（方法）

```cpp
ExactCoverResult Solve()
```

求第一个解（列 / 行优先顺序见文件头的「确定性」小节）。

- 返回：Solved 为 true 时 SelectedRows 给出一个解；无解时 Solved 为 false； 触及节点上限时 Aborted 为 true 且 Solved 为 false。
#### `ExactCover::SolveBest`（方法）

```cpp
ExactCoverResult SolveBest(Int32 maxSolutions)
```

在前 maxSolutions 个解里挑行数最少的那个（并列时取最先找到的）。

- 参数 `maxSolutions`：最多枚举多少个解后停止；小于 1 时按 1 处理，即退化成 Solve。
- 返回：SelectedRows 为行数最少的那个解；无解时 Solved 为 false；触及节点上限时 Aborted 为 true 且 Solved 为 false。
- 说明：这是「在已枚举的解集合里取最小基数」，不是分支定界意义上的全局最优： 只有当 maxSolutions 大到覆盖全部解时，返回值才是真正的最小行数解。 代价随 maxSolutions 近似线性增长，请按实例规模取舍。
#### `ExactCover::Enumerate`（方法）

```cpp
Collections::List<ExactCoverResult> Enumerate(Int32 limit)
```

枚举至多 limit 个互不相同的解。

- 参数 `limit`：最多返回多少个解；小于 1 时不启动搜索，直接返回空表。
- 返回：解列表，顺序即搜索发现顺序，元素之间保证互不相同。
- 说明：DLX 的每个解集在搜索树上只对应一条路径，本身不会重复；这里仍然用 「行集合哈希 + 全量比较」的哈希表再筛一遍，避免任何结构缺陷把重复解 泄漏给调用方。哈希表的装载因子保持在 0.5 以下，均摊 O(1)。 若被节点上限打断，返回的是中止前已经找到的完整解（这些解本身都成立， 各自的 Aborted 仍为 false）；本次枚举是否完整请用 WasAborted() 判断。
#### `ExactCover::CountSolutions`（方法）

```cpp
Int64 CountSolutions(Int64 limit)
```

统计解的个数，不保留解的内容。

- 参数 `limit`：最多统计多少个解；小于等于 0 表示不设上限。
- 返回：解的个数；达到上限时返回 limit（即「至少有 limit 个」）。
- 说明：只计数不存储，因此解数很大的实例（8 皇后 92 个、13 皇后 73712 个） 不会产生与解数成正比的内存开销。被节点上限打断时返回已统计到的个数， 此时结果偏小，是否完整请用 WasAborted() 判断。
#### `ExactCover::SetNodeLimit`（方法）

```cpp
void SetNodeLimit(Int64 limit) noexcept
```

设置后续搜索允许摘除的节点数上限。

- 参数 `limit`：节点上限；小于等于 0 表示不设上限。
- 说明：上限在每次进入搜索递归时检查，超过后立即置 Aborted 并逐层回退，不会 把结构留在半覆盖状态。计数器在每次 Solve / SolveBest / Enumerate / CountSolutions 开始时清零，所以上限是「一次求解」的预算，可用来给 不可预期的实例加保险丝。
#### `ExactCover::NodeCount`（方法）

```cpp
Int64 NodeCount() const noexcept
```

取最近一次搜索的累计节点代价。

- 返回：上一次搜索摘除过的节点总数（与结果里的 NodesExplored 同源）；尚未搜索时为 0。
#### `ExactCover::ColumnCount`（方法）

```cpp
Int32 ColumnCount() const noexcept
```

列数（主列 + 次级列）。

- 返回：当前已声明的列总数。
#### `ExactCover::RowCount`（方法）

```cpp
Int32 RowCount() const noexcept
```

行数。

- 返回：已被接受的 AddRow 次数；被拒绝的行不计入。
#### `ExactCover::PrimaryColumnCount`（方法）

```cpp
Int32 PrimaryColumnCount() const noexcept
```

主列个数。

- 返回：构造时传入的列数；次级列不计入。
#### `ExactCover::WasAborted`（方法）

```cpp
bool WasAborted() const noexcept
```

最近一次搜索是否因节点上限被打断。

- 返回：被打断过返回 true；正常结束（无论有无解）返回 false。
#### `ExactCover::SearchStepCount`（方法）

```cpp
Int64 SearchStepCount() const noexcept
```

最近一次搜索进入了多少次递归（搜索树结点数）。

- 返回：累计步数；用它和 NodeCount() 可以粗估不同建模方式的开销。
#### `ExactCover::Nodes`（方法）

```cpp
const Collections::List<DlxNode>& Nodes() const noexcept
```

只读访问节点 arena，用于调试与内存占用统计。

- 返回：全部 DLX 节点的常量引用；下标即节点句柄。
#### `SudokuSolver`（类型）

```cpp
class SudokuSolver final {
```

数独求解器：把 9×9 数独建模成 324 主列 / 729 行的精确覆盖问题后交给 DLX。

- 说明：建模方式（Donald Knuth 提出的经典四约束编码）： * 格约束 CellColumn = r*9+c：每个格子恰好填一个数； * 行数约束 RowDigitColumn = 81 + r*9+d：第 r 行恰好出现一次数字 d； * 列数约束 ColDigitColumn = 162 + c*9+d：第 c 列恰好出现一次数字 d； * 宫约束 BoxDigitColumn = 243 + b*9+d：第 b 宫恰好出现一次数字 d。 每个候选「在第 r 行第 c 列填 d」对应一行，覆盖上述四列；四组约束都是 主列，所以一个解天然等价于一张合法且填满的数独盘面。 给定线索的处理：只保留与线索一致的候选行（线索格只留一个候选），因此 线索冲突（同行同数、同宫同数等）会直接表现为无解，不需要额外校验。 所有函数都不抛异常，非法输入返回 false / 0。
#### `SudokuSolver::Size`（字段）

```cpp
static constexpr Int32 Size = 9
```

盘面边长（9）。

#### `SudokuSolver::CellCount`（字段）

```cpp
static constexpr Int32 CellCount = 81
```

盘面格子总数（81），也是 `Solve` 要求的输入长度。

#### `SudokuSolver::ConstraintCount`（字段）

```cpp
static constexpr Int32 ConstraintCount = 324
```

精确覆盖问题的列数（4 组约束 × 81 个格 / 行 / 列 / 宫 = 324）。

#### `SudokuSolver::PatternCount`（字段）

```cpp
static constexpr Int32 PatternCount = 729
```

候选行总数（81 格 × 9 个数字 = 729）。

#### `SudokuSolver::Solve`（方法）

```cpp
static bool Solve(Collections::List<Int32>& grid)
```

求解一个 9×9 数独，成功时把答案写回 。

- 参数 `grid`：长度必须为 81 的盘面，行主序；0 表示空格，1..9 表示给定线索。
- 返回：求得解时返回 true 并把 81 个数写回 grid；无解或输入非法返回 false。
- 说明：输入非法（长度不是 81、线索值不在 0..9）时立刻返回 false，grid 保持 不变。无解时同样返回 false 且不修改 grid，调用方可以把原盘面留作诊断。 多解盘面返回其中任意一个解，具体哪一个由 ExactCover 的确定性顺序决定。
#### `SudokuSolver::CountSolutions`（方法）

```cpp
static Int32 CountSolutions(const Collections::List<Int32>& grid, Int32 limit)
```

统计盘面的解的个数，最多数到 个。

- 参数 `grid`：长度必须为 81 的盘面，0 表示空格，1..9 表示线索。
- 参数 `limit`：最多统计多少个解；小于 1 时按 1 处理（只判断「有没有解」）。
- 返回：解的个数；达到上限时返回 limit，输入非法或无解时返回 0。
- 说明：只计数不保留解，所以即使盘面极其松散（例如全空盘面）也能通过 limit 把开销封住。判断唯一性请传 limit = 2：返回 1 表示唯一解，返回 2 表示 至少有两个解。
#### `NQueens`（类型）

```cpp
class NQueens final {
```

N 皇后计数器：n×n 棋盘上摆放 n 个互不攻击的皇后的方案数。

- 说明：建模方式：**基于 ExactCover 的次级列**，不用直接回溯。理由是这样完全 复用 DLX 的 S 启发与 O(1) 覆盖 / 回退，不需要为每个 n 维护一套位掩码 状态机，也就不会出现「DLX 与专用回溯两份逻辑、两套 bug」： * 主列 n 个（列号 0..n-1）：第 r 行必须恰好放一个皇后； * 次级列 n 个（列号 n..2n-1）：第 c 列至多一个皇后； * 次级列 2n-1 个（列号 2n..4n-2）：主对角 r+c 至多一个皇后； * 次级列 2n-1 个（列号 4n-1..6n-3）：副对角 r-c+n-1 至多一个皇后。 每个候选落子 (r, c) 是一行，覆盖主列 r 与上述三个次级列。因为「每行 恰好一个」已经由主列保证，解的数量就是互不攻击的摆法数量，与 A000170 序列一致。次级列从不被主动选中，只在落子时被摘除，这正是「至多一次」 语义。
#### `NQueens::CountSolutions`（方法）

```cpp
static Int64 CountSolutions(Int32 n)
```

统计 n×n 棋盘的解数（OEIS A000170）。

- 参数 `n`：棋盘边长，可建模范围是 [1, 23169]；小于 1 或超过上界时返回 0。
- 返回：互不攻击的摆法数量；n 不可建模时返回 0。
- 说明：返回值用 Int64：n = 15 时解数已达 2279184，n = 27 时是 234907967154122528，都还在 Int64 范围内，但计算时间早已超出实用。 全部解都要枚举，耗时随 n 快速增长；只需判断「有没有解」的场景请改用 FindOne。 上界 23169 来自 arena 的下标类型：模型有 4·n² 个行节点加 6n-1 个列头， 必须全部落在 Int32 内，即 4·n² + 6n - 1 ≤ 2³¹-1；n = 23169 时约 2.15e9， 已经是极限。这个规模的内存需求（约 32 字节/节点）远超实际机器，所以 真实可用范围由内存而非这个常量决定；超过上界时按「不可建模」返回 0， 而不是给出错误的计数。
#### `NQueens::FindOne`（方法）

```cpp
static bool FindOne(Int32 n, Collections::List<Int32>& columns)
```

求一个 n 皇后的摆放方案。

- 参数 `n`：棋盘边长，可建模范围是 [1, 23169]。
- 参数 `columns`：输出参数：columns[行] = 该行皇后所在的列号（0 基）。成功时被调整为长度 n； 失败时内容保持不变。
- 返回：找到方案返回 true；n 不可建模（小于 1 或超过 23169）或无解时返回 false。
- 说明：n = 2 与 n = 3 无解（返回 false），n = 1 有唯一解。解的形态由 ExactCover 的确定性顺序决定，同一 n 每次调用都给出同一摆法。可建模上界的来历见 CountSolutions 的说明。
## ASL/Algorithms/FmIndex.h

#### `FmIndexStats`（类型）

```cpp
struct FmIndexStats final {
```

FM 索引的规模统计，用于核对采样率与空间开销。

#### `FmIndexStats::Length`（字段）

```cpp
SizeType Length
```

原文长度（不含哨兵）。

#### `FmIndexStats::AlphabetSize`（字段）

```cpp
SizeType AlphabetSize
```

实际用到的字母表大小，含哨兵；至多 257。

#### `FmIndexStats::SampleRate`（字段）

```cpp
SizeType SampleRate
```

后缀数组采样步长：越小定位越快、空间越大。

#### `FmIndexStats::SpaceBytes`（字段）

```cpp
SizeType SpaceBytes
```

常驻字节数估算（BWT 秩 + 前缀计数表 + 采样后缀数组）。

#### `FmIndex`（类型）

```cpp
class FmIndex final {
```

字节文本上的 FM 索引：支持子串计数与全位置定位，计数代价与文本长度无关。

- 说明：构造后索引只读，可安全地并发查询。原文不需要保留 —— 索引自身足以回答 计数与定位，也因此不提供「取回原文」的接口。
#### `FmIndex::DefaultSampleRate`（字段）

```cpp
static constexpr SizeType DefaultSampleRate = 32
```

默认后缀采样步长 32：定位平均走 16 步，空间 0.25 字节/字符。

#### `FmIndex::RankBlockSize`（字段）

```cpp
static constexpr SizeType RankBlockSize = 128
```

前缀计数表的块宽（位）；`Rank` 的块内扫描上界就是它。

#### `FmIndex::SentinelSymbol`（字段）

```cpp
static constexpr UInt16 SentinelSymbol
```

哨兵符号：严格小于一切真实字节的虚拟符号。

#### `FmIndex::MaxAlphabetSize`（字段）

```cpp
static constexpr SizeType MaxAlphabetSize = 257
```

字母表秩的上界：哨兵 + 256 个字节值。

#### `FmIndex::InvalidRank`（字段）

```cpp
static constexpr UInt32 InvalidRank = 0xFFFFFFFFu
```

未使用项的占位秩，保证「查表失败」不必走异常或 optional。

#### `FmIndex::FmIndex`（方法）

```cpp
FmIndex() noexcept
```

构造空索引。

#### `FmIndex::FmIndex`（方法）

```cpp
explicit FmIndex(StringView text)
```

构造并立即建索引。

- 参数 `text`：待索引文本；按字节处理，UTF-8 多字节序列会被当作字节序列。
#### `FmIndex::FmIndex`（方法）

```cpp
FmIndex(StringView text, SizeType sample)
```

构造并立即按指定采样步长建索引。

- 参数 `text`：待索引文本，长度可为 0。
- 参数 `sample`：后缀采样步长；取 0 时按 `DefaultSampleRate` 处理。
#### `FmIndex::Build`（方法）

```cpp
bool Build(StringView text, SizeType sample = DefaultSampleRate)
```

建索引（覆盖原有内容）。

- 参数 `text`：待索引文本，长度可为 0。
- 参数 `sample`：后缀采样步长；取 0 时按 `DefaultSampleRate` 处理。
- 返回：成功返回 true；文本内存不可读时返回 false 且索引被清空。
#### `FmIndex::Clear`（方法）

```cpp
void Clear() noexcept
```

清空索引（保留已分配容量）。

#### `FmIndex::Size`（方法）

```cpp
SizeType Size() const noexcept
```

原文长度（不含哨兵）；空索引返回 0。

- 返回：建索引时传入的文本字节数。
#### `FmIndex::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

索引是否为空（没有可检索的文本）。

- 返回：原文长度为 0 时返回 true。
#### `FmIndex::SampleRate`（方法）

```cpp
SizeType SampleRate() const noexcept
```

后缀数组采样步长。

- 返回：实际生效的步长值。
#### `FmIndex::Count`（方法）

```cpp
SizeType Count(StringView pattern) const
```

模式串在原文里的出现次数。

- 参数 `pattern`：模式串；按字节比较，空串表示「在全部位置出现」。
- 返回：出现次数；空索引、未命中或索引未建成时返回 0。
- 说明：计数是后向搜索的直接结果：把模式从右往左逐个字符地收窄区间， 一旦区间为空立即返回 0，因此代价是 O(|P|) 次 `Rank`，与文本长度无关。
#### `FmIndex::Locate`（方法）

```cpp
Collections::List<SizeType> Locate(StringView pattern) const
```

模式串在原文里的全部出现位置（升序）。

- 参数 `pattern`：模式串；按字节比较，空串返回 0..n-1。
- 返回：升序的位置列表；未命中、空索引时返回空列表。
- 说明：每个命中先沿 LF 映射走步到最近一个被采样的后缀，再用「采样位置 − 步数」 还原真实起点，因此无需保存完整后缀数组。
#### `FmIndex::Contains`（方法）

```cpp
bool Contains(StringView pattern) const
```

模式串是否出现（与 `Count(pattern) != 0` 等价，但不数次数）。

- 参数 `pattern`：模式串。
- 返回：至少出现一次返回 true。
#### `FmIndex::FindAll`（方法）

```cpp
Collections::List<SizeType> FindAll(StringView pattern) const
```

`Locate` 的同义词，便于与 `SuffixArrayIndex::FindAll` 对接。

- 参数 `pattern`：模式串。
- 返回：升序的位置列表。
#### `FmIndex::BwtSymbols`（方法）

```cpp
Collections::List<UInt32> BwtSymbols() const
```

BWT 的符号序列（含哨兵，便于与外部工具逐位对拍）。

- 返回：长度 n+1 的符号表，取值 0..256，其中 0 只出现一次（哨兵）。
#### `FmIndex::Stats`（方法）

```cpp
FmIndexStats Stats() const noexcept
```

索引的空间与规模统计。

- 返回：长度、字母表大小、采样步长与字节数估算。
## ASL/Algorithms/GcdLcm.h

#### `GcdLcm`（类型）

```cpp
class GcdLcm final {
```

最大公约数与最小公倍数工具。

#### `GcdLcm::GcdLcm`（方法）

```cpp
GcdLcm()
```

静态类，禁止实例化。

#### `GcdLcm::Gcd`（方法）

```cpp
static Int64 Gcd(Int64 left, Int64 right)
```

求两个有符号 64 位整数的最大公约数（结果非负）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：最大公约数；两数均为 0 时返回 0。
#### `GcdLcm::Lcm`（方法）

```cpp
static Int64 Lcm(Int64 left, Int64 right)
```

求两个有符号 64 位整数的最小公倍数（结果非负）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：最小公倍数；任一为 0 或结果超出 Int64 正值上限时返回 0。
## ASL/Algorithms/GraphAlgorithms.h

#### `kNoVertex`（字段）

```cpp
inline constexpr SizeType kNoVertex = InvalidIndex
```

表示"没有这个顶点"的哨兵编号：`ShortestPathResult::Previous` 用它标记无前驱，遍历内核用它标记无父节点。

- 说明：取值等于 `ASL::InvalidIndex`（`SizeType` 的最大值），因此与任何 合法顶点编号都不相同。调用方不应把该值当索引使用。
#### `Edge`（类型）

```cpp
struct Edge {
```

邻接表中的一条出边：目标顶点编号与边权。

- 说明：只记录"从当前顶点出发能看到什么"，不记录起点；起点由它所在的邻接表下标 隐含。这样每条有向边只存一份数据，无向边则在两个端点的表里各存一份。
#### `Edge::To`（字段）

```cpp
SizeType To
```

这条边指向的顶点编号。

#### `Edge::Weight`（字段）

```cpp
double Weight = 1.0
```

边的权重，默认 1.0；负值表示负权边，只有 Bellman-Ford / Floyd-Warshall 能处理。

#### `Graph`（类型）

```cpp
class Graph final {
```

邻接表图：顶点编号 0..VertexCount()-1，支持有向与无向两种模式，边权为 double。

- 说明：空间复杂度 O(V + E)：一个长度为 V 的外层表，每条有向弧在对应表里占一项。 无向图由 `AddUndirectedEdge` 同时写入两个方向，因此内部表示始终是 "有向弧的集合"，遍历算法不需要为无向图写第二套代码。 边权允许为负；是否接受负权由具体算法决定（Dijkstra / A* 会拒绝， Bellman-Ford / Floyd-Warshall 接受）。图本身不做校验。 顶点数在构造时固定，不支持动态增删顶点（图算法里这会让所有缓存的下标 失效，收益远小于风险）。需要换规模时新建一个 Graph 即可。
#### `Graph::Graph`（方法）

```cpp
explicit Graph(SizeType vertexCount, bool directed = true) : adjacency(vertexCount) , edgeRecords() , vertexCountValue(vertexCount) , directedValue(directed) , edgeCountValue(0) , negativeArcCount(0)
```

构造一个含 个孤立顶点的图。

- 参数 `vertexCount`：顶点个数，顶点编号为 [0, vertexCount)；允许为 0，此时是空图。
- 参数 `directed`：true 表示有向图（AddEdge 只加一条弧），false 表示无向图（只能用 AddUndirectedEdge 加边）。
- 说明：时间复杂度 O(vertexCount)，只做外层表的构造，不分配任何边存储。
#### `Graph::AddEdge`（方法）

```cpp
bool AddEdge(SizeType from, SizeType to, double weight = 1.0)
```

添加一条有向边；同 (from, to) 已存在时把权重更新为新值而不是丢弃。

- 参数 `from`：起点编号，须小于 VertexCount()。
- 参数 `to`：终点编号，须小于 VertexCount()。
- 参数 `weight`：边权，允许为负；默认 1.0。
- 返回：插入或更新成功返回 true；任一顶点越界返回 false 且不改变图。
- 说明：单次调用摊还 O(out-degree(from))：需要线性扫描起点表以判断重复边。 重复边的语义是"更新权重"而不是"并行边"，因为 Dijkstra / Kruskal 等 算法都假设同一对顶点之间只有一条边；保留两条会让结果依赖遍历顺序。 在无向图上调用本函数也是合法的，但只会写入一个方向，形成"半条"边； 正常的无向建图应使用 `AddUndirectedEdge`。
#### `Graph::AddUndirectedEdge`（方法）

```cpp
bool AddUndirectedEdge(SizeType a, SizeType b, double weight = 1.0)
```

添加一条无向边，等价于同时加入 a->b 与 b->a 两条弧。

- 参数 `a`：第一个端点编号，须小于 VertexCount()。
- 参数 `b`：第二个端点编号，须小于 VertexCount()。
- 参数 `weight`：边权，允许为负；默认 1.0。
- 返回：成功返回 true；图是有向图或端点越界时返回 false 且不改变图。
- 说明：无向图专用的入口。在有向图上调用直接失败，而不是"悄悄加两条弧"——那样 会让 IsDirected() 的语义和实际边集不一致，调用方很难发现建图错误。 a == b 时只写入一条自环（写两条会让邻接表出现两个完全相同的条目， 环检测和度统计都会重复计数）。时间复杂度 O(out-degree(a) + out-degree(b))。
#### `Graph::VertexCount`（方法）

```cpp
SizeType VertexCount() const noexcept
```

顶点个数（构造时确定，之后不变）。

- 返回：[0, VertexCount()) 是全部合法顶点编号。
#### `Graph::EdgeCount`（方法）

```cpp
SizeType EdgeCount() const noexcept
```

逻辑边数。

- 返回：有向图是弧的条数；无向图是"无序对"的条数（同一条无向边只算 1）。
#### `Graph::IsDirected`（方法）

```cpp
bool IsDirected() const noexcept
```

图是否按有向模式构造。

- 返回：构造参数 directed 的原值；不随加边操作改变。
#### `Graph::Neighbors`（方法）

```cpp
const Collections::List<Edge>& Neighbors(SizeType vertex) const
```

取某个顶点的出边表（无向图则是该顶点的全部关联边）。

- 参数 `vertex`：顶点编号；越界时返回一个静态空表而不是抛异常。
- 返回：只读引用，元素顺序等于加边顺序；引用在图被修改后仍然有效，但内容会变。
- 说明：返回引用而不是拷贝，是为了让遍历内核（BFS/DFS/Dijkstra）零拷贝地 迭代邻接表。越界返回静态空表可以让调用方省掉一次边界判断，代价是 无法区分"越界"与"孤立顶点"——两者都表现为空表。
#### `Graph::HasNegativeWeight`（方法）

```cpp
bool HasNegativeWeight() const noexcept
```

图中是否存在权重为负的弧。

- 返回：至少一条弧的权重小于 0 时返回 true。
- 说明：O(1)：加边 / 更新边权时增量维护负权弧计数，查询只读一个计数器。 Dijkstra 与 A* 用它做前置条件检查；无向图中的负权边必然构成负环， 因为同一条边可以来回走，Bellman-Ford 会据此报告负环。
#### `Graph::HasEdge`（方法）

```cpp
bool HasEdge(SizeType from, SizeType to) const
```

判断某条有向弧是否存在。

- 参数 `from`：起点编号，越界时返回 false。
- 参数 `to`：终点编号，越界时返回 false。
- 返回：存在 from->to 时返回 true。
- 说明：线性扫描起点表，O(out-degree(from))；无向图的两个方向都返回 true。
#### `Graph::EdgeWeight`（方法）

```cpp
double EdgeWeight(SizeType from, SizeType to) const
```

取一条弧的权重。

- 参数 `from`：起点编号。
- 参数 `to`：终点编号。
- 返回：存在时返回该权重；不存在或端点越界时返回 -1.0。
- 说明：哨兵 -1.0 与"合法权重 -1.0"不可区分，因此需要区分时请先调用 `HasEdge`。之所以不返回 NaN，是因为 NaN 参与比较时全部为 false， 会让 `weight < 0` 这类判断静默失效，比误判更难排查。
#### `Graph::Clear`（方法）

```cpp
void Clear()
```

删除全部边，保留顶点数。

- 说明：O(V + E)：清空每个顶点的邻接表并重置边数、负权弧计数。 顶点编号空间不变，因此可以复用同一个 Graph 反复建图，避免重新分配 外层表；这一点与 `UnionFind::Reset` 的复用思路一致。
#### `GraphTraversal`（类型）

```cpp
class GraphTraversal final {
```

图遍历与结构判定：BFS、DFS、连通分量、环检测。

- 说明：全部是静态函数，不持有状态。所有遍历都只沿出边前进；对无向图而言， `AddUndirectedEdge` 已经把每条边写成双向弧，所以行为与"沿边前进"一致。
#### `GraphTraversal::BreadthFirst`（方法）

```cpp
static Collections::List<SizeType> BreadthFirst(const Graph& graph, SizeType start, Collections::List<bool>* reachable = nullptr)
```

从 start 出发做广度优先搜索，返回访问顺序。

- 参数 `graph`：待遍历的图。
- 参数 `start`：起点编号；越界时返回空表。
- 参数 `reachable`：可选的输出参数：非空时被重设为长度 VertexCount() 的布尔表，标记每个顶点是否可达（含起点自身）。
- 返回：按出队顺序排列的顶点编号；每个顶点至多出现一次。
- 说明：时间复杂度 O(V + E)，空间 O(V)。用显式队列而不是递归，因此不受图深度 影响。多个连通分量时只遍历起点所在的那一个；其余顶点在 reachable 中 保持 false。访问顺序取决于邻接表的插入顺序，同一张图多次调用结果一致。
#### `GraphTraversal::DepthFirst`（方法）

```cpp
static Collections::List<SizeType> DepthFirst(const Graph& graph, SizeType start)
```

从 start 出发做递归式深度优先搜索，返回前序访问顺序。

- 参数 `graph`：待遍历的图。
- 参数 `start`：起点编号；越界时返回空表。
- 返回：按首次访问顺序（前序）排列的顶点编号。
- 说明：时间复杂度 O(V + E)，但栈深度最坏为 V。顶点数上万且形状接近一条链时 会消耗与 V 成正比的调用栈，可能触发栈溢出；这类输入请改用 `DepthFirstIterative`，两者返回的访问顺序完全相同。
#### `GraphTraversal::DepthFirstIterative`（方法）

```cpp
static Collections::List<SizeType> DepthFirstIterative(const Graph& graph, SizeType start)
```

用显式栈实现深度优先搜索，避免深图耗尽调用栈。

- 参数 `graph`：待遍历的图。
- 参数 `start`：起点编号；越界时返回空表。
- 返回：前序访问顺序，与 `DepthFirst` 逐项相同。
- 说明：时间复杂度 O(V + E)，辅助空间是堆上的 O(V) 而不是调用栈上的 O(V)。 实现要点：栈里存"顶点 + 下一条待检查出边的下标"，弹出前不标记完成， 这样每个顶点只入栈一次，顺序与递归版一致。若只把邻接点压栈再在弹出时 标记，会得到"逆序的层序"而不是真正的 DFS 前序。
#### `GraphTraversal::ConnectedComponents`（方法）

```cpp
static Collections::List<Collections::List<SizeType>> ConnectedComponents(const Graph& graph)
```

把图按边连通性划分成若干个连通分量。

- 参数 `graph`：待划分的图；有向图按"弱连通"处理，即忽略边的方向。
- 返回：每个分量一个顶点列表；分量之间按各自最小顶点编号升序排列。
- 说明：时间复杂度 O((V + E) * α(V))：复用 `UnionFind`，对每条边做一次 Union， 再按代表元分组，比 BFS 版本少一次显式遍历。孤立顶点自成一个分量， 因此返回表的分量个数对无向图等于连通分量数，空图返回空表。 有向图上的"强连通分量"请用 `GraphStructure::StronglyConnectedComponents`； 本函数对有向图给出的是弱连通划分。
#### `GraphTraversal::HasCycle`（方法）

```cpp
static bool HasCycle(const Graph& graph)
```

判断图中是否存在环。

- 参数 `graph`：待检测的图；有向与无向分别使用不同的判定规则。
- 返回：存在至少一个有向环（或含自环的无向环）时返回 true。
- 说明：时间复杂度 O(V + E)。有向图用三色标记：遇到指向"灰色"（在当前递归 路径上）顶点的弧即说明成环；指向黑色顶点只是交叉边，不算环。无向图用 父节点法：遇到已访问且不是父节点的邻居即成环，自环单独成立，因为 邻居等于自身而父节点不等于自身。 实现直接复用 `FindCycle`，保证两个 API 的判定结果永远一致。
#### `GraphTraversal::FindCycle`（方法）

```cpp
static Collections::List<SizeType> FindCycle(const Graph& graph)
```

找出一个具体的环。

- 参数 `graph`：待检测的图。
- 返回：顶点序列，首尾是同一个顶点（例如 0,1,2,0）；无环时返回空表。
- 说明：时间复杂度 O(V + E)。返回的相邻点对（含最后一对）都是图中真实存在的 边，可以直接用于展示或进一步校验。只返回一个环而不是全部环——枚举 所有环是指数级的，不适合放在通用接口里。 有向图采用迭代三色 DFS：一旦发现指向灰色顶点的弧，就沿 parent 链 从当前顶点回溯到那个灰色顶点，反转后补上首顶点得到环。无向图采用 迭代 DFS + 父节点跳过；由于图不接受并行边，跳过父节点不会漏掉环。
#### `ShortestPathResult`（类型）

```cpp
struct ShortestPathResult {
```

单源最短路径的结果：距离表、前驱表与源点。

- 说明：由 `ShortestPath` 的算法填充，也可以由调用方预先持有并重复使用 （填充时通过 Assign 复用缓冲区）。所有下标都是顶点编号，未做偏移， 因此 `Distances[v]` 就是"源点到 v 的最短距离"。
#### `ShortestPathResult::Distances`（字段）

```cpp
Collections::List<double> Distances
```

源点到每个顶点的距离；不可达为 +infinity。

#### `ShortestPathResult::Previous`（字段）

```cpp
Collections::List<SizeType> Previous
```

最短路径树上每个顶点的前驱；源点的前驱是自身，不可达或未确定为 kNoVertex。

#### `ShortestPathResult::Source`（字段）

```cpp
SizeType Source
```

本次计算的源点编号。

#### `ShortestPathResult::IsReachable`（方法）

```cpp
bool IsReachable(SizeType target) const noexcept
```

判断源点能否到达 target。

- 参数 `target`：目标顶点编号。
- 返回：target 在范围内且距离有限时返回 true；越界、不可达或结果尚未计算都返回 false。
- 说明：O(1)。用 std::isfinite 而不是与哨兵值比较，能同时挡住 +infinity 与 NaN。
#### `ShortestPathResult::PathTo`（方法）

```cpp
Collections::List<SizeType> PathTo(SizeType target) const
```

重建源点到 target 的完整顶点序列。

- 参数 `target`：目标顶点编号。
- 返回：从 Source 开始、以 target 结尾的顶点序列；不可达或越界时返回空表。
- 说明：O(路径长度)：沿 Previous 从 target 反向走到源点，再整体反转。循环带上 "步数不超过顶点数"的保护，即使 Previous 表被外部改写成长链也不会死循环。 源点到自身返回只含一个元素的表，而不是空表——空表专门表示"不可达"。
#### `ShortestPathResult::DistanceTo`（方法）

```cpp
double DistanceTo(SizeType target) const
```

取源点到 target 的距离。

- 参数 `target`：目标顶点编号。
- 返回：可达时返回距离；不可达或越界返回 +infinity。
- 说明：O(1)。与 `PathTo` 一致，不可达一律以无穷大表示，方便直接参与 min 运算。
#### `ShortestPath`（类型）

```cpp
class ShortestPath final {
```

最短路径算法集合：Dijkstra、Bellman-Ford、Floyd-Warshall、A*。

- 说明：四个算法覆盖不同的前置条件：Dijkstra / Floyd-Warshall 要求非负权， Bellman-Ford 允许负权并能报负环，A* 额外需要可采纳的启发式函数。 选错算法不会得到"稍有偏差"的结果，而是直接失败（返回 false 并写 error）， 因此调用方应当先判断图的权重符号再选入口。
#### `ShortestPath::Dijkstra`（方法）

```cpp
static bool Dijkstra(const Graph& graph, SizeType source, ShortestPathResult& out, String& error)
```

Dijkstra 单源最短路（二叉堆 + 懒删除）。

- 参数 `graph`：待计算的图；要求所有边权非负，否则直接失败。
- 参数 `source`：源点编号，越界时返回 false。
- 参数 `out`：结果输出；失败时内容未定义，调用方不应读取。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true；负权或源点越界返回 false。
- 说明：时间复杂度 O((V + E) log V)，空间 O(V)。负权检查是显式的前置条件， 不是"尽力而为"：Dijkstra 在负权图上会给出错误答案，因此宁可拒绝执行。 堆里保存 (距离, 顶点) 对，弹出时若距离大于当前最优值就丢弃（懒删除）， 避免为"减小键"维护额外的索引堆。同一顶点可能被压入多次，但每次压入 都对应一次真实的距离改进，总量受 E 约束。
#### `ShortestPath::BellmanFord`（方法）

```cpp
static bool BellmanFord(const Graph& graph, SizeType source, ShortestPathResult& out, String& error)
```

Bellman-Ford 单源最短路，支持负权并检测负环。

- 参数 `graph`：待计算的图；允许负权边，无向图的负权边必然被视为负环。
- 参数 `source`：源点编号，越界时返回 false。
- 参数 `out`：结果输出；检测到负环时内容未定义。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true；源点越界或存在从源点可达的负环时返回 false。
- 说明：时间复杂度 O(V * E)，空间 O(V)。对全部边做 V-1 轮松弛，第 V 轮若仍能 松弛说明存在负环。提前退出条件（某一轮没有任何更新）让常见输入的实际 轮数远小于 V。 不可达顶点保持 +infinity，且不参与松弛（infinity + w 仍是 infinity， 但显式跳过可以避免 -infinity 之类的病态输入干扰判断）。 负环只报告"存在"，不给出环上的顶点；需要定位环时可在失败后用 `GraphTraversal::FindCycle` 检查子图。
#### `ShortestPath::FloydWarshall`（方法）

```cpp
static Collections::List<Collections::List<double>> FloydWarshall(const Graph& graph)
```

Floyd-Warshall 全源最短路径。

- 参数 `graph`：待计算的图；允许负权，但存在负环时矩阵中的值不再有"最短"含义。
- 返回：V 行 V 列的距离矩阵，matrix[i][j] 为 i 到 j 的最短距离；不可达为 +infinity，对角线恒为 0。
- 说明：时间复杂度 O(V^3)，空间 O(V^2)。三重循环把 k 放在最外层，这是该算法 成立的前提；把 i 或 j 放外层会得到错误的中间状态。 不检测负环：负环会让 matrix[i][i] 变成负数，调用方可以扫描对角线 自行判断。空图返回空表；单顶点图返回 1x1 的零矩阵。 该接口没有失败路径，因此不提供 error 参数。
#### `ShortestPath::AStar`（方法）

```cpp
static bool AStar(const Graph& graph, SizeType source, SizeType target, Delegate<double(SizeType, SizeType)> heuristic, Collections::List<SizeType>& path, double& cost, String& error)
```

A* 单源单目标最短路径；启发式函数由调用方提供。

- 参数 `graph`：待计算的图；要求非负权，否则返回 false（A* 的正确性依赖非负权）。
- 参数 `source`：源点编号。
- 参数 `target`：目标顶点编号。
- 参数 `heuristic`：启发式估计：给定 (from, to) 返回 from 到 to 的距离下界；必须可采纳且一致，否则结果可能不是最优。
- 参数 `path`：输出参数：成功时是从 source 到 target 的完整顶点序列；失败时被清空。
- 参数 `cost`：输出参数：成功时是路径总权重；失败时为 +infinity。
- 参数 `error`：失败原因；成功时被清空。
- 返回：找到路径返回 true；参数越界、存在负权、启发式为空或目标不可达时返回 false。
- 说明：时间复杂度取决于启发式质量：h 恒为 0 时退化为 Dijkstra，O(E log V)； h 越接近真实距离，扩展的顶点越少。空间 O(V)。 可采纳性（h(n) 不超过 n 到目标的真实距离）与一致性 （h(n) 不超过 w(n, n') + h(n')）由调用方保证——本函数无法在事先 验证，只能在注释里声明契约。违反一致性时与 Dijkstra 共用"弹出即定稿" 的剪枝会错过更优路径，因此不要把随意的估计函数传进来。 目标不可达与"算法失败"用同一返回值区分不了，但 error 文本会说明， 且 cost 恒为 +infinity，调用方应先看返回值再看 error。
#### `GraphStructure`（类型）

```cpp
class GraphStructure final {
```

整体结构算法：最小生成树、拓扑排序、强连通分量、二分图判定。

- 说明：这些算法回答的是"图的整体形状"问题，输出通常是一组边、一个顶点顺序 或一个分组，而不是单点数值。除 `StronglyConnectedComponents` 与 `IsBipartite` 外都采用 bool 加 `String& error` 的失败语义。
#### `GraphStructure::MinimumSpanningTreeKruskal`（方法）

```cpp
static bool MinimumSpanningTreeKruskal(const Graph& graph, Collections::List<Edge>& edges, double& totalWeight, String& error)
```

Kruskal 最小生成树（并查集 + 按权排序），适用于无向图。

- 参数 `graph`：无向图；有向图直接返回 false。
- 参数 `edges`：输出参数：生成树的边，按权重升序排列。
- 参数 `totalWeight`：输出参数：生成树总权重；失败时为 0。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true；输入是有向图时返回 false。
- 说明：时间复杂度 O(E log E)（边排序主导），并查集部分为 O(E * α(V))。 空间 O(V + E)。必须复用 `UnionFind` 而不是自建标记数组： 按大小合并 + 路径压缩保证摊还近常数，且与库内其他调用点行为一致。 每条无向边只取一次（约定 from < to），因此不会把同一条边算两遍。 图不连通时不报错，而是返回最小生成森林：边数为 V - 分量数， 调用方可以比较 `edges.Count()` 与 `VertexCount() - 1` 判断连通性。
#### `GraphStructure::MinimumSpanningTreePrim`（方法）

```cpp
static bool MinimumSpanningTreePrim(const Graph& graph, SizeType start, Collections::List<Edge>& edges, double& totalWeight, String& error)
```

Prim 最小生成树（优先队列 + 已选标记），适用于无向图。

- 参数 `graph`：无向图；有向图直接返回 false。
- 参数 `start`：起始顶点；越界时返回 false。
- 参数 `edges`：输出参数：生成树的边，顺序等于"顶点被并入树"的顺序。
- 参数 `totalWeight`：输出参数：生成树总权重；失败时为 0。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true；有向图或起点越界返回 false。
- 说明：时间复杂度 O(E log V)，空间 O(V + E)。与 Kruskal 的结果权重相同 （最小生成树总权重唯一），但边集可能不同——权重相等时两者选择不同。 图不连通时只覆盖 start 所在的分量，返回该分量的生成树；需要覆盖全图 时应自行对每个未访问分量再调用一次。
#### `GraphStructure::TopologicalSort`（方法）

```cpp
static bool TopologicalSort(const Graph& graph, Collections::List<SizeType>& out, String& error)
```

Kahn 拓扑排序：按入度归零的顺序输出顶点。

- 参数 `graph`：有向图；无向图返回 false（无向边无法定义先后）。
- 参数 `out`：输出参数：长度为 VertexCount() 的拓扑序；失败时被清空。
- 参数 `error`：失败原因；有环时包含仍剩余的顶点数，成功时被清空。
- 返回：得到完整拓扑序返回 true；有向环或无向图返回 false。
- 说明：时间复杂度 O(V + E)，空间 O(V)。入度表通过对每条弧递增终点计数得到， 不假设图已按某种顺序加边。Kahn 而不是 DFS 后序，是因为它天然给出 "剩余顶点数"这一诊断信息，对定位有环输入更有用。 输出不唯一：同时入度为 0 的顶点按编号升序入队，因此同一张图的结果 是确定的，便于测试与复现。
#### `GraphStructure::StronglyConnectedComponents`（方法）

```cpp
static Collections::List<Collections::List<SizeType>> StronglyConnectedComponents(const Graph& graph)
```

Tarjan 强连通分量（迭代实现，避免深图递归爆栈）。

- 参数 `graph`：有向图；传入无向图时每个双向弧对会被视为一个长度 2 的强连通分量。
- 返回：每个分量一个顶点列表；分量顺序是 Tarjan 的完成顺序（近似逆拓扑序）。
- 说明：时间复杂度 O(V + E)，空间 O(V)。使用显式帧栈保存"当前顶点 + 下一条 待检查出边的下标"，并为每个顶点维护 dfn（发现序号）与 low（可回溯到 的最小 dfn）。当 low == dfn 时弹栈直到当前顶点，得到该分量。 之所以不用 Kosaraju：后者需要正反两遍 DFS 和一张转置图，常数与内存 都更大；Tarjan 一遍即可，且迭代写法同样只用一个栈。 该接口没有失败路径，因此不提供 error 参数。
#### `GraphStructure::IsBipartite`（方法）

```cpp
static bool IsBipartite(const Graph& graph, Collections::List<Int32>& colors)
```

判断图是否二分图，并输出一种二分着色。

- 参数 `graph`：待判定的图；有向边按无向处理（忽略方向）。
- 参数 `colors`：输出参数：长度 VertexCount() 的着色表，0/1 表示两侧，-1 表示该分量尚未着色。
- 返回：可以二着色返回 true；存在奇环返回 false。
- 说明：时间复杂度 O(V + E)，空间 O(V)。用 BFS 逐分量染色：起点的分量内 两两相邻的顶点必须异色，冲突即奇环。逐分量循环是必要的——不连通图 可能需要为每个分量独立选择起点颜色，否则孤立顶点会被误报为未着色。 冲突时返回 false，但 colors 保留冲突发生前的部分着色，便于调用方 定位问题；调用方不应把 false 时的 colors 当作有效划分。 该接口没有失败路径，因此不提供 error 参数。
#### `MaxFlow`（类型）

```cpp
class MaxFlow final {
```

最大流：Edmonds-Karp（BFS 找增广路的 Ford-Fulkerson 实现）。

- 说明：输入复用 `Graph` 的边权作为容量，不为流单独引入一种图类型： 容量与权重在"带容量的网络"里语义一致，复用同一套邻接表可以省掉一次 结构转换，也让建图代码只有一份。
#### `MaxFlow::EdmondsKarp`（方法）

```cpp
static double EdmondsKarp(const Graph& graph, SizeType source, SizeType sink, Collections::List<double>& flow)
```

计算从 source 到 sink 的最大流，并输出每条边的实际流量。

- 参数 `graph`：容量网络；边权即容量，非正值按 0（不可用）处理。
- 参数 `source`：源点编号。
- 参数 `sink`：汇点编号。
- 参数 `flow`：输出参数：第 i 项对应第 i 条加入的边（按 AddEdge / AddUndirectedEdge 的调用顺序）上的流量。
- 返回：最大流值；参数越界、source == sink 或图为空时返回 0.0。
- 说明：时间复杂度 O(V * E^2)：每轮 BFS 是 O(E)，增广轮数受 O(V * E) 约束。 空间 O(V^2)（残量矩阵），因此更适合稠密小图；上万个顶点时矩阵会 占用数百 MB，这类规模应改用 Dinic + 稀疏邻接表。 用矩阵而不是邻接表存残量，是为了让"反向弧"天然可寻址： residual[v][u] 就是 u->v 的反向残余容量，不需要为每条边配反向边对象。 代价是 O(V^2) 空间，以及 BFS 每步要扫描一整行。 无向图的每条边按"两个方向各有 capacity 的容量"处理，这与把无向边 视为两条反向有向边一致；此时 flow[i] 是该边在记录方向上的净流量， 可能为负。
## ASL/Algorithms/GraphKernels.h

#### `BreadthFirstOrder`（方法）

```cpp
Collections::List<SizeType> BreadthFirstOrder(SizeType count, SizeType start, const Neighbors& neighbors)
```

按插入顺序遍历出边，直接用结果列表作为 FIFO。

- 参数 `count`：顶点数。
- 参数 `start`：已校验的起点。
- 参数 `neighbors`：返回原图出边的回调。
- 返回：广度优先访问顺序。
#### `DepthFirstOrder`（方法）

```cpp
Collections::List<SizeType> DepthFirstOrder(SizeType count, SizeType start, const Neighbors& neighbors)
```

用每帧的边游标复现递归 DFS 的前序，只为实际深度分配栈。

- 参数 `count`：顶点数。
- 参数 `start`：已校验的起点。
- 参数 `neighbors`：返回可索引出边序列的回调。
- 返回：深度优先访问顺序。
#### `RunKahn`（方法）

```cpp
SizeType RunKahn(SizeType count, const Neighbors& neighbors, const Visit& visit)
```

以 FIFO 顺序处理入度归零的顶点，返回已处理的顶点数量。

- 参数 `count`：顶点数。
- 参数 `neighbors`：返回原图出边的回调。
- 参数 `visit`：每处理一个顶点时调用；可用于记录访问顺序。
- 返回：有环时小于 count；否则等于 count。
#### `VisitWeakComponents`（方法）

```cpp
void VisitWeakComponents(SizeType count, const Neighbors& neighbors, const Visit& visit)
```

忽略边方向，从原邻接表计算弱连通划分，无需反向邻接表。

- 参数 `count`：顶点数。
- 参数 `neighbors`：返回原图出边的回调。
- 参数 `visit`：按顶点升序接收 (顶点, 分量)；分量按最小成员编号升序编号。
#### `RunKruskal`（方法）

```cpp
void RunKruskal(SizeType count, std::vector<Edge>& candidates, const Choose& choose)
```

按权重和端点排序候选边，再输出 Kruskal 森林选中的边。

- 参数 `count`：顶点数。
- 参数 `candidates`：调用方按自身语义筛选的候选边；就地排序。
- 参数 `choose`：接收依次选中的边，用于填充各门面的返回类型。
#### `RunDijkstra`（方法）

```cpp
void RunDijkstra(SizeType source, const T& zero, Neighbors&& neighbors, Distances& distances, SetPrevious&& setPrevious)
```

在调用方提供的距离与前驱存储上执行 Dijkstra 松弛内核。

- 参数 `source`：已初始化为零距离的源点。
- 参数 `zero`：权重类型的加法单位元。
- 参数 `neighbors`：直接访问原图邻接表的回调，不构造或复制图表示。
- 参数 `distances`：调用方预初始化的距离数组。
- 参数 `setPrevious`：写入目标顶点前驱的回调。
- 类型参数 `T`：可比较且可相加的权重类型。
- 类型参数 `Neighbors`：按顶点返回可 range-for 的出边序列的函数类型。
- 类型参数 `Distances`：可按顶点编号读写的距离存储类型。
- 类型参数 `SetPrevious`：把改进路径的前驱写入调用方结果的回调类型。
- 说明：参数与错误语义由各公共门面负责。内核仅做非负权 Dijkstra 的优先队列松弛， 保留两门面各自的源点前驱哨兵和容器类型；邻接表按引用访问，因此没有建图或边拷贝。 整数上界是现有的不可达哨兵；达到或超出该值的路径不参与松弛。
## ASL/Algorithms/GraphTheory.h

#### `UndirectedEdge`（类型）

```cpp
struct UndirectedEdge final {
```

无向边。

#### `UndirectedEdge::U`（字段）

```cpp
UInt32 U
```

端点 A。

#### `UndirectedEdge::V`（字段）

```cpp
UInt32 V
```

端点 B。

#### `ArticulationBridgeResult`（类型）

```cpp
struct ArticulationBridgeResult final {
```

割点与桥分析结果。

#### `ArticulationBridgeResult::ArticulationCount`（字段）

```cpp
SizeType ArticulationCount
```

割点数量。

#### `ArticulationBridgeResult::BridgeCount`（字段）

```cpp
SizeType BridgeCount
```

桥数量。

#### `ArticulationAndBridges`（类型）

```cpp
class ArticulationAndBridges final {
```

Tarjan 割点与桥。

#### `ArticulationAndBridges::MaximumVertices`（字段）

```cpp
static constexpr SizeType MaximumVertices = 64
```

支持的最大顶点数。

#### `ArticulationAndBridges::ArticulationAndBridges`（方法）

```cpp
ArticulationAndBridges()
```

构造 `ArticulationAndBridges`：按参数初始化实例。

#### `ArticulationAndBridges::Analyze`（方法）

```cpp
static bool Analyze(const UndirectedEdge* edges, SizeType edgeCount, UInt32 vertexCount, ArticulationBridgeResult& result) noexcept
```

分析无向图，返回 (割点数, 桥数)。

#### `BipartiteMatching`（类型）

```cpp
class BipartiteMatching final {
```

二分图最大匹配（Kuhn）。

#### `BipartiteMatching::BipartiteMatching`（方法）

```cpp
BipartiteMatching()
```

构造 `BipartiteMatching`：按参数初始化实例。

#### `BipartiteMatching::MaximumMatching`（方法）

```cpp
static SizeType MaximumMatching(SizeType leftCount, SizeType rightCount, const SizeType* from, const SizeType* to, SizeType edgeCount)
```

求最大匹配数。

- 参数 `leftCount`：左侧点数。
- 参数 `rightCount`：右侧点数。
- 参数 `from`：边左端。
- 参数 `to`：边右端。
- 参数 `edgeCount`：边数。
- 返回：最大匹配数。
#### `StronglyConnectedComponents`（类型）

```cpp
class StronglyConnectedComponents final {
```

强连通分量计算器。

#### `StronglyConnectedComponents::StronglyConnectedComponents`（方法）

```cpp
StronglyConnectedComponents()
```

构造 `StronglyConnectedComponents`：按参数初始化实例。

#### `StronglyConnectedComponents::Tarjan`（方法）

```cpp
static std::vector<Int32> Tarjan(SizeType nodeCount, const SizeType* from, const SizeType* to, SizeType edgeCount)
```

用 Tarjan 求 SCC。

- 参数 `nodeCount`：节点数。
- 参数 `from`：边起点数组。
- 参数 `to`：边终点数组。
- 参数 `edgeCount`：边数。
- 返回：每节点所属分量编号。
#### `StronglyConnectedComponents::Kosaraju`（方法）

```cpp
static std::vector<Int32> Kosaraju(SizeType nodeCount, const SizeType* from, const SizeType* to, SizeType edgeCount)
```

用 Kosaraju 求 SCC。

- 参数 `nodeCount`：节点数。
- 参数 `from`：边起点数组。
- 参数 `to`：边终点数组。
- 参数 `edgeCount`：边数。
- 返回：每节点所属分量编号。
#### `StronglyConnectedComponents::CountComponents`（方法）

```cpp
static SizeType CountComponents(const std::vector<Int32>& component)
```

分量数量。

- 参数 `component`：分量编号数组。
- 返回：不同分量数。
#### `GlobalMinCut`（类型）

```cpp
class GlobalMinCut final {
```

全局最小割（Stoer-Wagner）。

#### `GlobalMinCut::GlobalMinCut`（方法）

```cpp
GlobalMinCut()
```

构造 `GlobalMinCut`：按参数初始化实例。

#### `GlobalMinCut::MinimumCut`（方法）

```cpp
static Int64 MinimumCut(SizeType nodeCount, const SizeType* from, const SizeType* to, const Int64* weight, SizeType edgeCount)
```

求全局最小割值。

- 参数 `nodeCount`：节点数。
- 参数 `from`：边端点 u。
- 参数 `to`：边端点 v。
- 参数 `weight`：边权。
- 参数 `edgeCount`：边数。
- 返回：最小割值；节点不足返回 0。
#### `MaximumIndependentSetResult`（类型）

```cpp
struct MaximumIndependentSetResult final {
```

最大独立集结果。

#### `MaximumIndependentSetResult::Size`（字段）

```cpp
SizeType Size
```

集合大小。

#### `MaximumIndependentSetResult::Vertices`（字段）

```cpp
std::vector<SizeType> Vertices
```

顶点列表（升序）。

#### `MaximumIndependentSet`（类型）

```cpp
class MaximumIndependentSet final {
```

最大独立集求解器。

#### `MaximumIndependentSet::MaximumIndependentSet`（方法）

```cpp
MaximumIndependentSet()
```

构造 `MaximumIndependentSet`：按参数初始化实例。

#### `MaximumIndependentSet::Solve`（方法）

```cpp
static MaximumIndependentSetResult Solve( const std::vector<std::vector<SizeType>>& adjacency)
```

求解；n==0 返回空，n>64 返回空（不支持）。

#### `CliqueSolver`（类型）

```cpp
class CliqueSolver final {
```

最大团求解器。

#### `CliqueSolver::CliqueSolver`（方法）

```cpp
CliqueSolver()
```

构造 `CliqueSolver`：按参数初始化实例。

#### `CliqueSolver::MaximumClique`（方法）

```cpp
static std::vector<UInt32> MaximumClique( const std::vector<std::vector<UInt32>>& adjacency)
```

求一个最大团。

- 参数 `adjacency`：无向图邻接表。
- 返回：最大团的顶点集合（升序）。
#### `CliqueSolver::MaximumCliqueSize`（方法）

```cpp
static UInt32 MaximumCliqueSize( const std::vector<std::vector<UInt32>>& adjacency)
```

最大团大小。

#### `MaximalClique`（类型）

```cpp
class MaximalClique final {
```

极大团枚举器。

#### `MaximalClique::MaximalClique`（方法）

```cpp
MaximalClique()
```

构造 `MaximalClique`：按参数初始化实例。

#### `MaximalClique::Run`（方法）

```cpp
static void Run(SizeType nodeCount, const SizeType* from, const SizeType* to, SizeType edgeCount, SizeType& maximumSize, SizeType& maximalCount)
```

计算最大团大小与极大团个数。

- 参数 `nodeCount`：节点数（<=64）。
- 参数 `from`：边起点。
- 参数 `to`：边终点。
- 参数 `edgeCount`：边数。
- 参数 `maximumSize`：输出最大团大小。
- 参数 `maximalCount`：输出极大团个数。
#### `GraphColoring`（类型）

```cpp
class GraphColoring final {
```

图着色算法。

#### `GraphColoring::GraphColoring`（方法）

```cpp
GraphColoring()
```

构造 `GraphColoring`：按参数初始化实例。

#### `GraphColoring::Dsatur`（方法）

```cpp
static std::vector<UInt32> Dsatur( const std::vector<std::vector<UInt32>>& adjacency)
```

DSATUR 贪心着色。

- 参数 `adjacency`：邻接表。
- 返回：每个顶点的颜色（0 起）。
#### `GraphColoring::IsValid`（方法）

```cpp
static bool IsValid( const std::vector<std::vector<UInt32>>& adjacency, const std::vector<UInt32>& colors, UInt32 colorCount = 0)
```

校验着色是否合法。

- 参数 `adjacency`：邻接表。
- 参数 `colors`：每个顶点的颜色。
- 参数 `colorCount`：允许的颜色数（0 表示不限制）。
- 返回：合法返回 true。
#### `GraphColoring::ChromaticNumber`（方法）

```cpp
static UInt32 ChromaticNumber( const std::vector<std::vector<UInt32>>& adjacency, UInt32 exactLimit = 22)
```

色数（小图精确，大图返回 DSATUR 上界）。

- 参数 `adjacency`：邻接表。
- 参数 `exactLimit`：精确搜索的顶点上限。
- 返回：色数或上界。
#### `ArborescenceEdge`（类型）

```cpp
struct ArborescenceEdge final {
```

有向边。

#### `ArborescenceEdge::From`（字段）

```cpp
UInt32 From
```

起点。

#### `ArborescenceEdge::To`（字段）

```cpp
UInt32 To
```

终点。

#### `ArborescenceEdge::Weight`（字段）

```cpp
Int64 Weight
```

权重。

#### `MinimumArborescence`（类型）

```cpp
class MinimumArborescence final {
```

最小树形图求解器。

#### `MinimumArborescence::MinimumArborescence`（方法）

```cpp
MinimumArborescence()
```

构造 `MinimumArborescence`：按参数初始化实例。

#### `MinimumArborescence::Solve`（方法）

```cpp
static bool Solve(SizeType nodeCount, const std::vector<ArborescenceEdge>& edges, SizeType root, Int64& totalWeight)
```

求以 root 为根的最小树形图总权；无解返回 false。

#### `MinimumMeanCycleResult`（类型）

```cpp
struct MinimumMeanCycleResult final {
```

最小平均环结果。

#### `MinimumMeanCycleResult::HasCycle`（字段）

```cpp
bool HasCycle = false
```

是否存在环。

#### `MinimumMeanCycleResult::Mean`（字段）

```cpp
double Mean = 0.0
```

最小平均权重。

#### `MinimumMeanCycle`（类型）

```cpp
class MinimumMeanCycle final {
```

Karp 最小平均环求解器。

#### `MinimumMeanCycle::MaximumVertices`（字段）

```cpp
static constexpr SizeType MaximumVertices = 256
```

支持的最大顶点数。

#### `MinimumMeanCycle::MinimumMeanCycle`（方法）

```cpp
MinimumMeanCycle()
```

构造 `MinimumMeanCycle`：按参数初始化实例。

#### `MinimumMeanCycle::Solve`（方法）

```cpp
static bool Solve( const std::vector<std::vector<double>>& weight, MinimumMeanCycleResult& result)
```

求最小平均环。

- 参数 `weight`：n×n 邻接矩阵，+inf 表示无边。
- 参数 `result`：输出结果。
- 返回：输入合法时返回 true。
#### `DinicMaxFlow`（类型）

```cpp
class DinicMaxFlow final {
```

Dinic 最大流。

#### `DinicMaxFlow::DinicMaxFlow`（方法）

```cpp
explicit DinicMaxFlow(SizeType nodeCount) : graph_(nodeCount < 1 ? 1 : nodeCount) , level_(nodeCount < 1 ? 1 : nodeCount) , iter_(nodeCount < 1 ? 1 : nodeCount)
```

构造网络。

- 参数 `nodeCount`：节点数。
#### `DinicMaxFlow::AddEdge`（方法）

```cpp
bool AddEdge(SizeType from, SizeType to, Int64 capacity)
```

加一条有向边（含反向边）。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `capacity`：容量。
- 返回：合法且容量非负返回 true。
#### `DinicMaxFlow::MaxFlow`（方法）

```cpp
Int64 MaxFlow(SizeType source, SizeType sink)
```

计算源到汇的最大流。

- 参数 `source`：源点。
- 参数 `sink`：汇点。
- 返回：最大流值；源汇非法返回 0。
#### `MinCostFlowSolver`（类型）

```cpp
class MinCostFlowSolver final {
```

最小费用流求解器。

#### `MinCostFlowSolver::MaximumVertices`（字段）

```cpp
static constexpr SizeType MaximumVertices = 32
```

最大顶点数。

#### `MinCostFlowSolver::MaximumEdges`（字段）

```cpp
static constexpr SizeType MaximumEdges = 128
```

最大边数。

#### `MinCostFlowSolver::CostEdge`（类型）

```cpp
struct CostEdge final {
```

有向费用边。

#### `MinCostFlowSolver::CostEdge::From`（字段）

```cpp
UInt32 From
```

起点。

#### `MinCostFlowSolver::CostEdge::To`（字段）

```cpp
UInt32 To
```

终点。

#### `MinCostFlowSolver::CostEdge::Capacity`（字段）

```cpp
Int64 Capacity
```

容量。

#### `MinCostFlowSolver::CostEdge::Cost`（字段）

```cpp
Int64 Cost
```

单位费用。

#### `MinCostFlowSolver::FlowResult`（类型）

```cpp
struct FlowResult final {
```

求解结果。

#### `MinCostFlowSolver::FlowResult::Flow`（字段）

```cpp
Int64 Flow
```

实际流量。

#### `MinCostFlowSolver::FlowResult::Cost`（字段）

```cpp
Int64 Cost
```

总费用。

#### `MinCostFlowSolver::MinCostFlowSolver`（方法）

```cpp
MinCostFlowSolver()
```

构造 `MinCostFlowSolver`：按参数初始化实例。

#### `MinCostFlowSolver::Solve`（方法）

```cpp
static bool Solve(const CostEdge* edges, SizeType edgeCount, UInt32 vertexCount, UInt32 source, UInt32 sink, Int64 limit, FlowResult& result) noexcept
```

求解 min-cost max-flow。

#### `GomoryHuTree`（类型）

```cpp
class GomoryHuTree final {
```

Gomory-Hu 树构造器。

#### `GomoryHuTree::GomoryHuTree`（方法）

```cpp
GomoryHuTree()
```

构造 `GomoryHuTree`：按参数初始化实例。

#### `GomoryHuTree::Build`（方法）

```cpp
static void Build(SizeType nodeCount, const SizeType* from, const SizeType* to, const Int64* weight, SizeType edgeCount, std::vector<SizeType>& parents, std::vector<Int64>& cuts)
```

构造 Gomory-Hu 树。

- 参数 `nodeCount`：节点数。
- 参数 `from`：边端点 u。
- 参数 `to`：边端点 v。
- 参数 `weight`：边权。
- 参数 `edgeCount`：边数。
- 参数 `parents`：输出：每点的父（parents[0] = NPos）。
- 参数 `cuts`：输出：每点与父的割值。
## ASL/Algorithms/Hashing.h

#### `RendezvousHashing`（类型）

```cpp
class RendezvousHashing final {
```

Rendezvous 哈希。

#### `RendezvousHashing::RendezvousHashing`（方法）

```cpp
RendezvousHashing()
```

构造 `RendezvousHashing`：按参数初始化实例。

#### `RendezvousHashing::Lookup`（方法）

```cpp
static bool Lookup(Int32 key, SizeType nodeCount, Int32& node) noexcept
```

为键选择节点。

- 参数 `key`：键。
- 参数 `nodeCount`：节点数（编号 1..nodeCount）。
- 参数 `node`：输出节点。
- 返回：节点数 >0 返回 true。
#### `ConsistentHashing`（类型）

```cpp
class ConsistentHashing final {
```

一致性哈希环。

#### `ConsistentHashing::ConsistentHashing`（方法）

```cpp
ConsistentHashing(SizeType nodeCount, SizeType vnodeCount, UInt32 ringSize = 360) : vnodeCount_(vnodeCount < 1 ? 1 : vnodeCount) , ringSize_(ringSize == 0 ? 360 : ringSize)
```

构造环。

- 参数 `nodeCount`：物理节点数（节点编号 1..nodeCount）。
- 参数 `vnodeCount`：每节点虚拟点数。
- 参数 `ringSize`：环大小。
#### `ConsistentHashing::Lookup`（方法）

```cpp
bool Lookup(Int32 key, Int32& node) const noexcept
```

查找键归属节点。

- 参数 `key`：键。
- 参数 `node`：输出节点编号。
- 返回：环非空返回 true。
#### `ConsistentHashing::PointCount`（方法）

```cpp
SizeType PointCount() const noexcept
```

虚拟点总数。

#### `ZobristHash`（类型）

```cpp
class ZobristHash final {
```

Zobrist 哈希键生成与异或组合。

#### `ZobristHash::ZobristHash`（方法）

```cpp
ZobristHash()
```

构造 `ZobristHash`：按参数初始化实例。

#### `ZobristHash::Mix`（方法）

```cpp
static UInt64 Mix(UInt64 value) noexcept
```

splitmix64 最终混合：把任意 64 位值雪崩到 64 位。

- 参数 `value`：输入值。
- 返回：混合后的值。
#### `ZobristHash::Key`（方法）

```cpp
static UInt64 Key(SizeType kind, SizeType cell, UInt64 seed) noexcept
```

为 (种类, 位置) 生成确定性 64 位键。

- 参数 `kind`：种类编号。
- 参数 `cell`：位置编号。
- 参数 `seed`：种子（不同棋盘/对局用不同种子）。
- 返回：键值。
#### `ZobristHash::Combine`（方法）

```cpp
static UInt64 Combine(UInt64 state, UInt64 key) noexcept
```

把键并入状态哈希（异或）。

- 参数 `state`：当前状态哈希。
- 参数 `key`：要加入的键。
- 返回：新状态哈希。
#### `ZobristHash::Remove`（方法）

```cpp
static UInt64 Remove(UInt64 state, UInt64 key) noexcept
```

从状态哈希移除键（异或，与 Combine 相同）。

- 参数 `state`：当前状态哈希。
- 参数 `key`：要移除的键。
- 返回：新状态哈希。
#### `MinHash`（类型）

```cpp
class MinHash final {
```

MinHash 签名与相似度。

#### `MinHash::MinHash`（方法）

```cpp
MinHash()
```

构造 `MinHash`：按参数初始化实例。

#### `MinHash::ExactIntersection`（方法）

```cpp
static SizeType ExactIntersection(const std::vector<Int64>& left, const std::vector<Int64>& right)
```

计算两个集合的精确交集大小。

- 参数 `left`：集合 A（去重后）。
- 参数 `right`：集合 B（去重后）。
- 返回：交集元素数。
#### `MinHash::ComputeSignature`（方法）

```cpp
static void ComputeSignature(const std::vector<Int64>& values, SizeType hashCount, std::vector<UInt32>& signature)
```

计算 MinHash 签名。

- 参数 `values`：集合（去重后）。
- 参数 `hashCount`：签名长度。
- 参数 `signature`：输出签名。
#### `MinHash::EstimateJaccard`（方法）

```cpp
static double EstimateJaccard(const std::vector<UInt32>& left, const std::vector<UInt32>& right)
```

由签名估计 Jaccard。

- 参数 `left`：签名 A。
- 参数 `right`：签名 B。
- 返回：估计相似度（0..1）。
#### `HyperLogLogLite`（类型）

```cpp
class HyperLogLogLite final {
```

HyperLogLog 基数估计器。

#### `HyperLogLogLite::HyperLogLogLite`（方法）

```cpp
explicit HyperLogLogLite(SizeType indexBits)
```

构造估计器。

- 参数 `indexBits`：索引位数（4..16）。
#### `HyperLogLogLite::Add`（方法）

```cpp
void Add(Int64 value)
```

加入一个元素。

- 参数 `value`：元素。
#### `HyperLogLogLite::Estimate`（方法）

```cpp
Int64 Estimate() const
```

估计基数。

- 返回：估计值（四舍五入）。
#### `HyperLogLogLite::RegisterCount`（方法）

```cpp
SizeType RegisterCount() const noexcept
```

寄存器个数。

## ASL/Algorithms/HeavyLightDecomposition.h

#### `HeavyLightDecomposition`（类型）

```cpp
class HeavyLightDecomposition final {
```

树链剖分（路径和 / 子树和 / 单点增量）。

#### `HeavyLightDecomposition::None`（字段）

```cpp
static constexpr UInt32 None = 0xFFFFFFFFu
```

无效节点哨兵。

#### `HeavyLightDecomposition::Build`（方法）

```cpp
bool Build(const UInt32* parent, const Int64* weights, SizeType count)
```

用父指针与节点权值构建。

- 参数 `parent`：父节点数组，根指向自己。
- 参数 `weights`：节点权值；为空表示全 0。
- 参数 `count`：节点数。
- 返回：输入合法返回 true。
#### `HeavyLightDecomposition::Count`（方法）

```cpp
SizeType Count() const noexcept
```

节点数；未构建返回 0。

#### `HeavyLightDecomposition::Depth`（方法）

```cpp
SizeType Depth(UInt32 node) const noexcept
```

节点深度（根为 0）。

#### `HeavyLightDecomposition::Update`（方法）

```cpp
bool Update(UInt32 node, Int64 delta) noexcept
```

节点权值增量更新。

- 参数 `node`：节点编号。
- 参数 `delta`：增量。
- 返回：节点合法返回 true。
#### `HeavyLightDecomposition::SubtreeSum`（方法）

```cpp
bool SubtreeSum(UInt32 node, Int64& sum) const noexcept
```

子树权值和。

- 参数 `node`：子树根。
- 参数 `sum`：输出和。
- 返回：节点合法返回 true。
#### `HeavyLightDecomposition::PathSum`（方法）

```cpp
bool PathSum(UInt32 a, UInt32 b, Int64& sum) const noexcept
```

树上路径权值和（含两端）。

- 参数 `a`：起点。
- 参数 `b`：终点。
- 参数 `sum`：输出和。
- 返回：两端合法且在同一棵树返回 true。
## ASL/Algorithms/IntPower.h

#### `IntPower`（类型）

```cpp
class IntPower final {
```

整数幂与溢出检测工具。

#### `IntPower::IntPower`（方法）

```cpp
IntPower()
```

静态类，禁止实例化。

#### `IntPower::Pow`（方法）

```cpp
static bool Pow(Int64 base, UInt32 exponent, Int64& result)
```

计算整数幂并检测 Int64 正值上限溢出。

- 参数 `base`：底数。
- 参数 `exponent`：非负指数。
- 参数 `result`：输出幂结果。
- 返回：未溢出返回 true；溢出返回 false 且不修改 result。
## ASL/Algorithms/IsPrime.h

#### `IsPrime`（类型）

```cpp
class IsPrime final {
```

试除法素性判定工具。

#### `IsPrime::IsPrime`（方法）

```cpp
IsPrime()
```

静态类，禁止实例化。

#### `IsPrime::Check`（方法）

```cpp
static bool Check(UInt32 value)
```

用试除法判定 32 位无符号整数是否为素数。

- 参数 `value`：待判定整数。
- 返回：是素数返回 true。
## ASL/Algorithms/KShortestPaths.h

#### `KShortestEdge`（类型）

```cpp
struct KShortestEdge final {
```

一条带权有向边。

#### `KShortestEdge::To`（字段）

```cpp
UInt32 To
```

终点。

#### `KShortestEdge::Weight`（字段）

```cpp
Float64 Weight = 0.0
```

非负权重。

#### `KShortestPath`（类型）

```cpp
struct KShortestPath final {
```

一条 K 短路结果。

#### `KShortestPath::Cost`（字段）

```cpp
Float64 Cost = 0.0
```

总代价。

#### `KShortestPath::Nodes`（字段）

```cpp
std::vector<UInt32> Nodes
```

节点序列（含起点与终点）。

#### `KShortestPaths`（类型）

```cpp
class KShortestPaths final {
```

Yen K 短路算法。

#### `KShortestPaths::KShortestPaths`（方法）

```cpp
KShortestPaths()
```

构造 `KShortestPaths`：按参数初始化实例。

#### `KShortestPaths::Compute`（方法）

```cpp
static std::vector<KShortestPath> Compute( const std::vector<std::vector<KShortestEdge>>& adjacency, UInt32 source, UInt32 target, UInt32 k)
```

计算 K 条最短无环路径。

- 参数 `adjacency`：邻接表。
- 参数 `source`：起点。
- 参数 `target`：终点。
- 参数 `k`：路径数。
- 返回：按代价升序的结果（可能少于 k，若不存在更多路径）。
## ASL/Algorithms/KthSmallest.h

#### `KthSmallest`（类型）

```cpp
class KthSmallest final {
```

第 K 小元素工具。

#### `KthSmallest::KthSmallest`（方法）

```cpp
KthSmallest()
```

静态类，禁止实例化。

#### `KthSmallest::Find`（方法）

```cpp
static bool Find(Int32* data, SizeType count, SizeType k, Int32& value)
```

返回数组升序排列后第 k 小的元素（1 起算），使用快速选择平均线性时间。

- 参数 `data`：输入数组，允许被重排。
- 参数 `count`：元素个数。
- 参数 `k`：序号（从 1 开始）。
- 参数 `value`：输出第 k 小的值。
- 返回：参数合法返回 true。
## ASL/Algorithms/LevenshteinAutomaton.h

#### `LevenshteinAutomaton`（类型）

```cpp
class LevenshteinAutomaton {
```

Levenshtein 自动机（编辑距离阈值匹配器）。

#### `LevenshteinAutomaton::LevenshteinAutomaton`（方法）

```cpp
explicit LevenshteinAutomaton(StringView pattern, Int32 maxDistance = 1)
```

构造自动机。

- 参数 `pattern`：模式串。
- 参数 `maxDistance`：最大编辑距离（负值按 0 处理）。
#### `LevenshteinAutomaton::Pattern`（方法）

```cpp
const String& Pattern() const noexcept
```

模式串。

- 返回：模式引用。
#### `LevenshteinAutomaton::MaxDistance`（方法）

```cpp
Int32 MaxDistance() const noexcept
```

最大编辑距离。

- 返回：阈值 k。
#### `LevenshteinAutomaton::MatchDistance`（方法）

```cpp
Int32 MatchDistance(StringView text) const
```

整串匹配时的编辑距离。

- 参数 `text`：候选文本。
- 返回：距离（0..k）；超过阈值返回 -1。
#### `LevenshteinAutomaton::Matches`（方法）

```cpp
bool Matches(StringView text) const
```

判断整串是否在编辑距离阈值内。

- 参数 `text`：候选文本。
- 返回：匹配返回 true。
#### `LevenshteinAutomaton::ContainsApprox`（方法）

```cpp
bool ContainsApprox(StringView text) const
```

判断文本的某个子串是否在编辑距离阈值内（近似包含）。

- 参数 `text`：候选文本。
- 返回：存在近似子串返回 true。
#### `LevenshteinAutomaton::Enumerate`（方法）

```cpp
Collections::List<String> Enumerate(Int32 maxResults) const
```

枚举全部在阈值内的字符串（字母表取模式中的不同字符）。

- 参数 `maxResults`：最多返回的条数（<= 0 返回空）。
- 返回：结果列表（含空串，若模式长度 <= k）。
## ASL/Algorithms/LinkCutTree.h

#### `LinkCutTree`（类型）

```cpp
class LinkCutTree final {
```

动态森林 Link-Cut Tree（Int64 路径和）。

#### `LinkCutTree::LinkCutTree`（方法）

```cpp
explicit LinkCutTree(SizeType count) : nodes_(count)
```

构造 count 个孤立节点。

- 参数 `count`：节点数。
#### `LinkCutTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

节点数。

- 返回：构造时的节点数量。
#### `LinkCutTree::SetValue`（方法）

```cpp
void SetValue(Int32 node, Int64 value)
```

设置点权。

- 参数 `node`：节点。
- 参数 `value`：新权值。
#### `LinkCutTree::Link`（方法）

```cpp
void Link(Int32 left, Int32 right)
```

连边（要求两点当前不连通）。

- 参数 `left`：端点。
- 参数 `right`：端点。
#### `LinkCutTree::Cut`（方法）

```cpp
bool Cut(Int32 left, Int32 right)
```

断边（仅当边存在）。

- 参数 `left`：端点。
- 参数 `right`：端点。
- 返回：真正断开返回 true。
#### `LinkCutTree::Connected`（方法）

```cpp
bool Connected(Int32 left, Int32 right)
```

两点是否连通。

- 参数 `left`：端点。
- 参数 `right`：端点。
- 返回：连通返回 true。
#### `LinkCutTree::PathSum`（方法）

```cpp
Int64 PathSum(Int32 left, Int32 right)
```

路径点权和。

- 参数 `left`：起点。
- 参数 `right`：终点。
- 返回：路径上所有节点 Value 之和；不连通返回 0。
## ASL/Algorithms/LocalitySensitive.h

#### `LshStats`（类型）

```cpp
struct LshStats final {
```

LSH 的结构统计，用于核对分带参数与实际桶分布。

#### `LshStats::Count`（字段）

```cpp
SizeType Count
```

索引里的元素个数。

#### `LshStats::Bands`（字段）

```cpp
SizeType Bands
```

band 个数 b。

#### `LshStats::Rows`（字段）

```cpp
SizeType Rows
```

每个 band 的行数 r。

#### `LshStats::BucketCount`（字段）

```cpp
SizeType BucketCount
```

非空桶的个数（b 个 band 合计）。

#### `LshStats::EntryCount`（字段）

```cpp
SizeType EntryCount
```

所有桶里元素引用的总条数；除以 Count 即平均每元素的键数。

#### `LshHit`（类型）

```cpp
struct LshHit final {
```

一次 LSH 查询的命中：元素下标与它命中的 band 编号。

#### `LshHit::Index`（字段）

```cpp
SizeType Index
```

元素下标。

#### `LshHit::Band`（字段）

```cpp
SizeType Band
```

命中的第一个 band 编号（用于诊断；去重后只保留最小值）。

#### `MinHashLsh`（类型）

```cpp
class MinHashLsh final {
```

分带式 MinHash LSH：把 k 位签名切成 b 个 band，任一 band 相同即为候选。

- 说明：理论召回率 `1 − (1 − J^r)^b`（J 为 Jaccard）在测试里被当作硬约束核对： 用真实集合算出精确 Jaccard，再用签名算出实际候选状态，两者必须一致 —— 也就是说「J 相同的两集合，其候选判定只取决于它们在多少个 band 上碰撞」。
#### `MinHashLsh::DefaultBands`（字段）

```cpp
static constexpr SizeType DefaultBands = 16
```

默认 band 数 16。

#### `MinHashLsh::DefaultRows`（字段）

```cpp
static constexpr SizeType DefaultRows = 4
```

默认每个 band 的行数 4（配合默认 band 数得 k = 64）。

#### `MinHashLsh::MinHashLsh`（方法）

```cpp
MinHashLsh() noexcept
```

构造空索引。

#### `MinHashLsh::MinHashLsh`（方法）

```cpp
explicit MinHashLsh(SizeType bands, SizeType rows) noexcept
```

按 band 参数构造空索引。

- 参数 `bands`：band 个数 b，必须大于 0。
- 参数 `rows`：每个 band 的行数 r，必须大于 0。
#### `MinHashLsh::Clear`（方法）

```cpp
void Clear() noexcept
```

清空索引（保留 band 参数）。

#### `MinHashLsh::Insert`（方法）

```cpp
bool Insert(SizeType index, const Mathematics::MinHash<UInt64>& signature)
```

把一条签名加入索引。

- 参数 `index`：元素下标（由调用方定义含义），同一下标只应加入一次。
- 参数 `signature`：MinHash 签名，长度必须不小于 b·r。
- 返回：加入成功返回 true；签名太短或 band 参数非法时返回 false。
- 说明：签名可以有**多于** b·r 个位置，多出来的部分不参与分带 —— 这样调用方可以复用一份 k = 128 的签名去跑不同的 (b, r) 组合。
#### `MinHashLsh::Query`（方法）

```cpp
Collections::List<SizeType> Query( const Mathematics::MinHash<UInt64>& signature) const
```

查询与给定签名可能相似的全部元素下标（升序、去重）。

- 参数 `signature`：查询签名，长度必须不小于 b·r。
- 返回：候选元素下标列表；空索引或签名太短时返回空列表。
#### `MinHashLsh::QueryDetailed`（方法）

```cpp
Collections::List<LshHit> QueryDetailed( const Mathematics::MinHash<UInt64>& signature) const
```

查询并同时报告命中细节（元素下标 + 首个命中 band）。

- 参数 `signature`：查询签名。
- 返回：按（下标升序）排列的命中列表。
#### `MinHashLsh::Bands`（方法）

```cpp
SizeType Bands() const noexcept
```

band 个数 b。

- 返回：构造时生效的 band 数。
#### `MinHashLsh::Rows`（方法）

```cpp
SizeType Rows() const noexcept
```

每个 band 的行数 r。

- 返回：构造时生效的行数。
#### `MinHashLsh::Count`（方法）

```cpp
SizeType Count() const noexcept
```

索引里的元素个数。

- 返回：已插入的元素条数。
#### `MinHashLsh::Stats`（方法）

```cpp
LshStats Stats() const
```

结构统计。

- 返回：元素数、band 参数、非空桶数与引用总数。
#### `MinHashLsh::CandidateProbability`（方法）

```cpp
static Float64 CandidateProbability(Float64 jaccard, SizeType bands, SizeType rows) noexcept
```

理论召回率 `1 − (1 − J^r)^b`。

- 参数 `jaccard`：Jaccard 相似度，取值 [0, 1]。
- 参数 `bands`：band 个数 b。
- 参数 `rows`：每个 band 的行数 r。
- 返回：成为候选的概率；参数非法时返回 0。
#### `SimHashLsh`（类型）

```cpp
class SimHashLsh final {
```

SIMD 风格的按位采样 LSH：把 64 位指纹切成若干组位。

- 说明：SimHash 的位不是独立哈希位置，所以不能套 MinHash 的分带公式。这里按 「每组取 r 个位位置、组间位置随机选取」的方式构造 band 键；候选判据是 至少一组位完全相同。相似度越高（汉明距离越小），碰撞概率越大。
#### `SimHashLsh::DefaultGroups`（字段）

```cpp
static constexpr SizeType DefaultGroups = 8
```

默认 8 组，每组 8 位（8 × 8 = 64）。

#### `SimHashLsh::DefaultBits`（字段）

```cpp
static constexpr SizeType DefaultBits = 8
```

默认每组 8 位。

#### `SimHashLsh::SimHashLsh`（方法）

```cpp
SimHashLsh() noexcept
```

构造空索引。

#### `SimHashLsh::SimHashLsh`（方法）

```cpp
explicit SimHashLsh(SizeType groups, SizeType bits) noexcept
```

按分组参数构造空索引。

- 参数 `groups`：组数，必须大于 0 且不超过 64。
- 参数 `bits`：每组位数，必须大于 0；groups × bits 不应超过 64。
#### `SimHashLsh::Clear`（方法）

```cpp
void Clear() noexcept
```

清空索引。

#### `SimHashLsh::Insert`（方法）

```cpp
void Insert(SizeType index, UInt64 fingerprint)
```

把一条 64 位指纹加入索引。

- 参数 `index`：元素下标。
- 参数 `fingerprint`：64 位指纹。
#### `SimHashLsh::Query`（方法）

```cpp
Collections::List<SizeType> Query(UInt64 fingerprint) const
```

查询与给定指纹在至少一组位上完全相同的元素（升序、去重）。

- 参数 `fingerprint`：64 位查询指纹。
- 返回：候选元素下标列表。
#### `SimHashLsh::Groups`（方法）

```cpp
SizeType Groups() const noexcept
```

组数。

- 返回：生效的组数。
#### `SimHashLsh::BitsPerGroup`（方法）

```cpp
SizeType BitsPerGroup() const noexcept
```

每组位数。

- 返回：生效的每组位数。
#### `SimHashLsh::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：已插入的指纹条数。
#### `SimHashLsh::CollisionProbability`（方法）

```cpp
static Float64 CollisionProbability(Float64 similarity, SizeType groups, SizeType bits) noexcept
```

一组位完全相同的概率上界（把位近似当作独立的简化模型）。

- 参数 `similarity`：SimHash 相似度，取值 [0, 1]（= 1 − 汉明距离/64）。
- 参数 `groups`：组数。
- 参数 `bits`：每组位数。
- 返回：至少一组相同的概率；参数非法时返回 0。
- 说明：SimHash 的位**不是**独立的，所以这只是个上界估计，不能当作精确召回率。 测试里只用它做「相似度越高、概率越大」的单调性检查，不用来断言具体数值。
## ASL/Algorithms/LongestRun.h

#### `LongestRun`（类型）

```cpp
class LongestRun final {
```

最长连续等值段工具。

#### `LongestRun::LongestRun`（方法）

```cpp
LongestRun()
```

静态类，禁止实例化。

#### `LongestRun::Length`（方法）

```cpp
static SizeType Length(const Int32* data, SizeType count)
```

计算数组中相邻元素值相同的最长连续段长度。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 返回：最长等值段长度；空数组返回 0。
## ASL/Algorithms/Manacher.h

#### `PalindromeResult`（类型）

```cpp
struct PalindromeResult final {
```

最长回文查询结果。

#### `PalindromeResult::Start`（字段）

```cpp
SizeType Start
```

回文起始下标。

#### `PalindromeResult::Length`（字段）

```cpp
SizeType Length
```

回文长度（字符数）。

#### `Manacher`（类型）

```cpp
class Manacher final {
```

Manacher 回文检测，无状态工具类。

#### `Manacher::Manacher`（方法）

```cpp
Manacher()
```

构造 `Manacher`：按参数初始化实例。

#### `Manacher::UnifiedRadii`（方法）

```cpp
static void UnifiedRadii(const String& text, Collections::List<SizeType>& radii)
```

在插入分隔符的统一串上计算 Manacher 半径。

- 参数 `text`：原串。
- 参数 `radii`：输出统一串半径，长度为 2n+1。
- 说明：统一串为 "#s0#s1#...#"，长度 2n+1。这样奇数与偶数回文都变成"奇数长度 回文"，只需一套镜像公式，避免分别处理奇偶时镜像索引 i<center 取到 尚未计算的位置。分隔符 '#' 可能与原串字符相同，但因为只在统一串内部 比较位置奇偶性，不影响还原正确性。
#### `Manacher::OddRadii`（方法）

```cpp
static void OddRadii(const String& text, Collections::List<SizeType>& radii)
```

计算奇数长度回文半径。

- 参数 `text`：输入文本。
- 参数 `radii`：输出半径数组，长度等于文本长度。
- 说明：统一串索引 2i+1 对应原串字符 i；统一半径 d 覆盖 d 个原串字符与 d-1 个分隔符，故原串半径 (d+1)/2。
#### `Manacher::EvenRadii`（方法）

```cpp
static void EvenRadii(const String& text, Collections::List<SizeType>& radii)
```

计算偶数长度回文半径（中心在字符缝隙）。

- 参数 `text`：输入文本。
- 参数 `radii`：输出半径数组，长度等于文本长度；radii[0] 恒为 0。
- 说明：统一串索引 2i 对应缝隙 i（左侧字符 i-1，右侧字符 i）；统一半径 d 覆盖 d-1 个位置，其中原串字符占 (d-1)/2 对，故原串半径 (d-1)/2。
#### `Manacher::Longest`（方法）

```cpp
static PalindromeResult Longest(const String& text)
```

求最长回文子串。

- 参数 `text`：输入文本。
- 返回：起点与长度；空串返回 0/0。
- 说明：奇数与偶数扫描各做一次，取长度较大者；长度相同取起点更早的， 保证同一输入的结果确定。
#### `Manacher::IsPalindrome`（方法）

```cpp
static bool IsPalindrome(const String& text)
```

判断整个字符串是否是回文。

- 参数 `text`：输入文本。
- 返回：是回文返回 true；空串视为回文。
#### `Manacher::CountAll`（方法）

```cpp
static UInt64 CountAll(const String& text)
```

统计所有回文子串的个数（相同内容出现在不同位置分别计数）。

- 参数 `text`：输入文本。
- 返回：回文子串总数，含单字符。
## ASL/Algorithms/MaxProductSubarray.h

#### `MaxProductSubarray`（类型）

```cpp
class MaxProductSubarray final {
```

最大连续子数组乘积计算。

#### `MaxProductSubarray::MaxProductSubarray`（方法）

```cpp
MaxProductSubarray()
```

静态类，禁止实例化。

#### `MaxProductSubarray::MaxProduct`（方法）

```cpp
static Int64 MaxProduct(const Int64* data, SizeType count) noexcept
```

返回非空数组的最大连续子数组乘积。

- 参数 `data`：整数数组。
- 参数 `count`：元素个数。
- 返回：最大乘积；空输入返回 0。
## ASL/Algorithms/MaxSubarraySum.h

#### `MaxSubarraySum`（类型）

```cpp
class MaxSubarraySum final {
```

最大子数组和工具。

#### `MaxSubarraySum::MaxSubarraySum`（方法）

```cpp
MaxSubarraySum()
```

静态类，禁止实例化。

#### `MaxSubarraySum::Compute`（方法）

```cpp
static bool Compute(const Int32* data, SizeType count, Int32& best)
```

用 Kadane 算法求非空连续子数组的最大和。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `best`：输出最大和。
- 返回：数组非空返回 true。
## ASL/Algorithms/MergeSorted.h

#### `MergeSorted`（类型）

```cpp
class MergeSorted final {
```

有序区间归并工具。

#### `MergeSorted::MergeSorted`（方法）

```cpp
MergeSorted()
```

静态类，禁止实例化。

#### `MergeSorted::Apply`（方法）

```cpp
static SizeType Apply(const Int32* a, SizeType countA, const Int32* b, SizeType countB, Int32* output)
```

将两个升序数组归并到输出缓冲区。

- 参数 `a`：第一个升序数组。
- 参数 `countA`：第一个数组长度。
- 参数 `b`：第二个升序数组。
- 参数 `countB`：第二个数组长度。
- 参数 `output`：输出缓冲区，容量至少为 countA + countB。
- 返回：输出元素个数。
## ASL/Algorithms/MerkleTree.h

#### `MerkleTreeDefaultHash`（类型）

```cpp
struct MerkleTreeDefaultHash final {
```

默认哈希器：把 StringView 交给 std::hash<std::string_view>，返回 UInt64。 调用方可传入自己的 THash 来替换任何具体哈希算法。

#### `MerkleTreeDefaultHash::operator`（方法）

```cpp
UInt64 operator()(StringView value) const noexcept
```

计算只读视图的 64 位哈希。

- 参数 `value`：待哈希的只读视图。
- 返回：UInt64 哈希值。
#### `MerkleTree`（类型）

```cpp
class MerkleTree final {
```

泛型默克尔树，支持包含证明的生成与校验。

- 类型参数 `THash`：可调用对象，签名满足 `UInt64 operator()(StringView) const`； 默认是 `MerkleTreeDefaultHash`。
#### `MerkleTree::HashType`（别名）

```cpp
using HashType = UInt64
```

哈希值类型，固定为 UInt64。

#### `MerkleTree::MerkleTree`（方法）

```cpp
explicit MerkleTree(THash hasher = THash{}) : hasher_(hasher)
```

构造空树，语义等同于以空叶列表调用 Build。

- 参数 `hasher`：哈希回调，须可默认构造或显式传入。
#### `MerkleTree::Build`（方法）

```cpp
void Build(const Collections::List<String>& leaves)
```

由叶子列表重建整棵树，覆盖旧内容；不抛异常。

- 参数 `leaves`：叶子文本列表；为空时根为 hasher("")。
#### `MerkleTree::Root`（方法）

```cpp
HashType Root() const
```

取当前树根哈希。

- 返回：根哈希；空树为 hasher("")。
#### `MerkleTree::LeafCount`（方法）

```cpp
SizeType LeafCount() const noexcept
```

取叶子数量。

- 返回：最近一次 Build 的叶子数。
#### `MerkleTree::Proof`（方法）

```cpp
Serialization::JsonValue Proof(SizeType index) const
```

生成第 index 个叶子的包含证明： {"index":n,"siblings":["<十进制哈希>", ...]}。 越界 index 不抛异常，返回带空 siblings 的合法对象。

- 参数 `index`：叶子下标。
- 返回：证明 JSON 对象。
#### `MerkleTree::Verify`（方法）

```cpp
bool Verify(const HashType& root, SizeType index, const String& leaf, const Serialization::JsonValue& proof) const
```

校验包含证明：自底向上逐层重组，index 的奇偶决定拼接顺序。 不抛异常；结构、类型、范围或数值错误一律返回 false。

- 参数 `root`：期望的根哈希。
- 参数 `index`：叶子下标。
- 参数 `leaf`：叶子文本。
- 参数 `proof`：由 `Proof` 产生的证明。
- 返回：证明有效且重组结果等于 root 时为 true。
## ASL/Algorithms/MetricIndex.h

#### `MetricHit`（类型）

```cpp
struct MetricHit final {
```

一条近邻命中：元素下标与到查询点的距离。

#### `MetricHit::Index`（字段）

```cpp
SizeType Index
```

元素在调用方容器里的下标。

#### `MetricHit::Distance`（字段）

```cpp
SizeType Distance
```

到查询点的距离（由调用方的距离函数给出）。

#### `MetricIndexStats`（类型）

```cpp
struct MetricIndexStats final {
```

度量空间索引的统计计数（用于验证剪枝确实发生）。

#### `MetricIndexStats::Count`（字段）

```cpp
SizeType Count
```

索引里元素个数。

#### `MetricIndexStats::NodeCount`（字段）

```cpp
SizeType NodeCount
```

结构节点数（BK/VP 一节点一元素，覆盖树按层计）。

#### `MetricIndexStats::Height`（字段）

```cpp
SizeType Height
```

树高（覆盖树的层数）。

#### `MetricIndexStats::DistanceCalls`（字段）

```cpp
mutable SizeType DistanceCalls
```

累计距离函数调用次数（查询剪枝效果的直接度量）。

#### `SortHits`（方法）

```cpp
inline void SortHits(Collections::List<MetricHit>& hits)
```

把命中按（距离升序，下标升序）排序 —— 与朴素实现逐位一致的前提。

#### `Trim`（方法）

```cpp
inline void Trim(Collections::List<MetricHit>& hits, SizeType k)
```

截断到前 k 个（调用前必须已排序）。

#### `BkTree`（类型）

```cpp
class BkTree final {
```

BK 树（Burkhard-Keller）：按到父节点的距离分层。

- 说明：每个节点持有（元素下标、到父节点的距离、以「子节点距离」为键的子节点表）。 查询半径 r 时，只需访问与当前节点距离落在 [d−r, d+r] 的子节点。
#### `BkTree::DistanceFunction`（别名）

```cpp
using DistanceFunction = std::function<SizeType(SizeType, SizeType)>
```

距离函数类型：输入两个元素下标，返回整数度量距离。

#### `BkTree::BkTree`（方法）

```cpp
explicit BkTree(DistanceFunction distance) : distanceFunction(std::move(distance))
```

构造空树。

- 参数 `distance`：距离函数；必须满足度量公理。
#### `BkTree::Insert`（方法）

```cpp
bool Insert(SizeType element)
```

插入一个元素。

- 参数 `element`：元素下标（由调用方定义含义）。
- 返回：成功插入返回 true；空距离函数或已存在同下标时返回 false。
- 说明：同一下标重复插入会被拒绝 —— 索引的命中结果按（距离，下标）排序， 下标必须唯一，否则排序不稳定、与朴素实现无法逐位比对。
#### `BkTree::SearchRange`（方法）

```cpp
Collections::List<MetricHit> SearchRange( SizeType center, SizeType radius) const
```

半径查询：返回所有距离 ≤ radius 的元素。

- 参数 `center`：查询中心（元素下标）。
- 参数 `radius`：半径（整数）。
- 返回：按（距离升序，下标升序）排序的命中列表。
#### `BkTree::Nearest`（方法）

```cpp
Collections::List<MetricHit> Nearest(SizeType center, SizeType k) const
```

最近邻查询。

- 参数 `center`：查询中心。
- 参数 `k`：返回个数；0 返回空列表。
- 返回：按（距离升序，下标升序）排序的前 k 个命中。
#### `BkTree::Stats`（方法）

```cpp
MetricIndexStats Stats() const
```

索引统计。

- 返回：元素数、节点数、树高与累计距离调用次数。
#### `BkTree::Clear`（方法）

```cpp
void Clear()
```

清空索引。

#### `BkTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

#### `BkTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

#### `VpTree`（类型）

```cpp
class VpTree final {
```

VP 树（vantage point tree）：按到优势点的距离中位数二分。

#### `VpTree::DistanceFunction`（别名）

```cpp
using DistanceFunction = std::function<SizeType(SizeType, SizeType)>
```

距离函数类型。

#### `VpTree::VpTree`（方法）

```cpp
explicit VpTree(DistanceFunction distance) : distanceFunction(std::move(distance))
```

构造空树。

- 参数 `distance`：距离函数；必须满足度量公理。
#### `VpTree::Build`（方法）

```cpp
bool Build(const Collections::List<SizeType>& elements)
```

批量建树（VP 树不适合逐点插入：中位数需要看到全部点）。

- 参数 `elements`：元素下标列表。
- 返回：成功返回 true；空距离函数或空列表返回 false。
#### `VpTree::SearchRange`（方法）

```cpp
Collections::List<MetricHit> SearchRange( SizeType center, SizeType radius) const
```

半径查询。

#### `VpTree::Nearest`（方法）

```cpp
Collections::List<MetricHit> Nearest(SizeType center, SizeType k) const
```

最近邻查询。

#### `VpTree::Stats`（方法）

```cpp
MetricIndexStats Stats() const
```

索引统计。

#### `VpTree::Clear`（方法）

```cpp
void Clear()
```

清空。

#### `VpTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

#### `VpTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

#### `CoverTree`（类型）

```cpp
class CoverTree final {
```

覆盖树（cover tree）：按 2 的幂分层，查询代价与内在维度相关。

- 说明：层 i 的节点两两距离 > 2^i（在 base = 2 时）。查询自顶向下只下降 d(q,p) − 2^i ≤ r 的分支。**每个元素在多个层里出现**（这是覆盖树的定义）， 因此 CollectRange 用「已访问元素集合」去重。
#### `CoverTree::DistanceFunction`（别名）

```cpp
using DistanceFunction = std::function<SizeType(SizeType, SizeType)>
```

距离函数类型。

#### `CoverTree::CoverTree`（方法）

```cpp
explicit CoverTree(DistanceFunction distance) : distanceFunction(std::move(distance))
```

构造空树。

- 参数 `distance`：距离函数；必须满足度量公理。
#### `CoverTree::Insert`（方法）

```cpp
bool Insert(SizeType element)
```

插入一个元素。

#### `CoverTree::SearchRange`（方法）

```cpp
Collections::List<MetricHit> SearchRange( SizeType center, SizeType radius) const
```

半径查询。

#### `CoverTree::Nearest`（方法）

```cpp
Collections::List<MetricHit> Nearest(SizeType center, SizeType k) const
```

最近邻查询。

#### `CoverTree::Stats`（方法）

```cpp
MetricIndexStats Stats() const
```

索引统计。

#### `CoverTree::Clear`（方法）

```cpp
void Clear()
```

清空。

#### `CoverTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

#### `CoverTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

#### `Insert`（方法）

```cpp
inline bool BkTree::Insert(SizeType element)
```

函数 `Insert`：按参数完成对应操作。

- 参数 `element`：输入参数 `element`。
- 返回：操作结果。
#### `CollectRange`（方法）

```cpp
inline void BkTree::CollectRange(SizeType node, SizeType center, SizeType radius, Collections::List<MetricHit>& hits) const
```

函数 `CollectRange`：按参数完成对应操作。

- 参数 `node`：输入参数 `node`。
- 参数 `center`：输入参数 `center`。
- 参数 `radius`：输入参数 `radius`。
- 参数 `hits`：输入参数 `hits`。
- 返回：操作结果。
#### `SearchRange`（方法）

```cpp
inline Collections::List<MetricHit> BkTree::SearchRange( SizeType center, SizeType radius) const
```

函数 `SearchRange`：按参数完成对应操作。

- 参数 `center`：输入参数 `center`。
- 参数 `radius`：输入参数 `radius`。
- 返回：操作结果。
#### `Nearest`（方法）

```cpp
inline Collections::List<MetricHit> BkTree::Nearest(SizeType center, SizeType k) const
```

函数 `Nearest`：按参数完成对应操作。

- 参数 `center`：输入参数 `center`。
- 参数 `k`：输入参数 `k`。
- 返回：操作结果。
#### `Stats`（方法）

```cpp
inline MetricIndexStats BkTree::Stats() const
```

函数 `Stats`：按参数完成对应操作。

- 返回：操作结果。
#### `Clear`（方法）

```cpp
inline void BkTree::Clear()
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `Build`（方法）

```cpp
inline bool VpTree::Build(const Collections::List<SizeType>& elements)
```

函数 `Build`：按参数完成对应操作。

- 参数 `elements`：输入参数 `elements`。
- 返回：操作结果。
#### `BuildSubtree`（方法）

```cpp
inline SizeType VpTree::BuildSubtree(Collections::List<SizeType>& elements, SizeType begin, SizeType end)
```

函数 `BuildSubtree`：按参数完成对应操作。

- 参数 `elements`：输入参数 `elements`。
- 参数 `begin`：输入参数 `begin`。
- 参数 `end`：输入参数 `end`。
- 返回：操作结果。
#### `CollectRange`（方法）

```cpp
inline void VpTree::CollectRange(SizeType node, SizeType center, SizeType radius, Collections::List<MetricHit>& hits) const
```

函数 `CollectRange`：按参数完成对应操作。

- 参数 `node`：输入参数 `node`。
- 参数 `center`：输入参数 `center`。
- 参数 `radius`：输入参数 `radius`。
- 参数 `hits`：输入参数 `hits`。
- 返回：操作结果。
#### `SearchRange`（方法）

```cpp
inline Collections::List<MetricHit> VpTree::SearchRange( SizeType center, SizeType radius) const
```

函数 `SearchRange`：按参数完成对应操作。

- 参数 `center`：输入参数 `center`。
- 参数 `radius`：输入参数 `radius`。
- 返回：操作结果。
#### `Nearest`（方法）

```cpp
inline Collections::List<MetricHit> VpTree::Nearest(SizeType center, SizeType k) const
```

函数 `Nearest`：按参数完成对应操作。

- 参数 `center`：输入参数 `center`。
- 参数 `k`：输入参数 `k`。
- 返回：操作结果。
#### `Stats`（方法）

```cpp
inline MetricIndexStats VpTree::Stats() const
```

函数 `Stats`：按参数完成对应操作。

- 返回：操作结果。
#### `Clear`（方法）

```cpp
inline void VpTree::Clear()
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `Insert`（方法）

```cpp
inline bool CoverTree::Insert(SizeType element)
```

函数 `Insert`：按参数完成对应操作。

- 参数 `element`：输入参数 `element`。
- 返回：操作结果。
#### `CollectRange`（方法）

```cpp
inline void CoverTree::CollectRange(SizeType node, SizeType center, SizeType radius, Collections::List<MetricHit>& hits, Collections::List<bool>& visited) const
```

函数 `CollectRange`：按参数完成对应操作。

- 参数 `node`：输入参数 `node`。
- 参数 `center`：输入参数 `center`。
- 参数 `radius`：输入参数 `radius`。
- 参数 `hits`：输入参数 `hits`。
- 参数 `visited`：输入参数 `visited`。
- 返回：操作结果。
#### `SearchRange`（方法）

```cpp
inline Collections::List<MetricHit> CoverTree::SearchRange( SizeType center, SizeType radius) const
```

函数 `SearchRange`：按参数完成对应操作。

- 参数 `center`：输入参数 `center`。
- 参数 `radius`：输入参数 `radius`。
- 返回：操作结果。
#### `Nearest`（方法）

```cpp
inline Collections::List<MetricHit> CoverTree::Nearest(SizeType center, SizeType k) const
```

函数 `Nearest`：按参数完成对应操作。

- 参数 `center`：输入参数 `center`。
- 参数 `k`：输入参数 `k`。
- 返回：操作结果。
#### `Stats`（方法）

```cpp
inline MetricIndexStats CoverTree::Stats() const
```

函数 `Stats`：按参数完成对应操作。

- 返回：操作结果。
#### `Clear`（方法）

```cpp
inline void CoverTree::Clear()
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Algorithms/MinMaxPair.h

#### `MinMaxPair`（类型）

```cpp
class MinMaxPair final {
```

一次遍历极值工具。

#### `MinMaxPair::MinMaxPair`（方法）

```cpp
MinMaxPair()
```

静态类，禁止实例化。

#### `MinMaxPair::Compute`（方法）

```cpp
static bool Compute(const Int32* data, SizeType count, Int32& minVal, Int32& maxVal)
```

一次遍历同时求出整数数组的最小值与最大值。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `minVal`：输出最小值。
- 参数 `maxVal`：输出最大值。
- 返回：数组非空返回 true。
## ASL/Algorithms/MiscAlgorithms.h

#### `DifferenceConstraint`（类型）

```cpp
struct DifferenceConstraint final {
```

一条差分约束 x_To - x_From ≤ Bound。

#### `DifferenceConstraint::From`（字段）

```cpp
SizeType From
```

被减变量。

#### `DifferenceConstraint::To`（字段）

```cpp
SizeType To
```

被约束变量。

#### `DifferenceConstraint::Bound`（字段）

```cpp
double Bound = 0.0
```

上界。

#### `DifferenceConstraintsResult`（类型）

```cpp
struct DifferenceConstraintsResult final {
```

求解结果。

#### `DifferenceConstraintsResult::Feasible`（字段）

```cpp
bool Feasible = false
```

是否可行。

#### `DifferenceConstraintsResult::Values`（字段）

```cpp
std::vector<double> Values
```

一组可行解（Feasible 为 true 时有效）。

#### `DifferenceConstraints`（类型）

```cpp
class DifferenceConstraints final {
```

差分约束求解器。

#### `DifferenceConstraints::MaximumVariables`（字段）

```cpp
static constexpr SizeType MaximumVariables = 4096
```

支持的最大变量数。

#### `DifferenceConstraints::DifferenceConstraints`（方法）

```cpp
DifferenceConstraints()
```

构造 `DifferenceConstraints`：按参数初始化实例。

#### `DifferenceConstraints::Solve`（方法）

```cpp
static bool Solve( SizeType variables, const std::vector<DifferenceConstraint>& constraints, DifferenceConstraintsResult& result)
```

求解差分约束。

- 参数 `variables`：变量数量。
- 参数 `constraints`：约束列表。
- 参数 `result`：输出结果。
- 返回：输入合法时返回 true（不可行时 Feasible=false）。
#### `BallTree`（类型）

```cpp
class BallTree final {
```

一维 Ball Tree。

#### `BallTree::Insert`（方法）

```cpp
void Insert(Int64 value)
```

追加一个值。

- 参数 `value`：值。
#### `BallTree::Nearest`（方法）

```cpp
bool Nearest(Int64 query, Int64& output)
```

最近邻查询。

- 参数 `query`：查询点。
- 参数 `output`：最近值。
- 返回：非空返回 true。
#### `BallTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

## ASL/Algorithms/ModularExponent.h

#### `ModularExponent`（类型）

```cpp
class ModularExponent final {
```

模乘与模幂工具。

#### `ModularExponent::ModularExponent`（方法）

```cpp
ModularExponent()
```

静态类，禁止实例化。

#### `ModularExponent::MulMod`（方法）

```cpp
static UInt64 MulMod(UInt64 a, UInt64 b, UInt64 modulus) noexcept
```

模乘 (a * b) mod modulus，避免中间溢出。

- 参数 `a`：乘数。
- 参数 `b`：乘数。
- 参数 `modulus`：模数；0 返回 0。
- 返回：模乘结果。
#### `ModularExponent::PowMod`（方法）

```cpp
static UInt64 PowMod(UInt64 base, UInt64 exponent, UInt64 modulus) noexcept
```

模幂 base^exponent mod modulus。

- 参数 `base`：底数。
- 参数 `exponent`：指数。
- 参数 `modulus`：模数；0 或 1 返回 0。
- 返回：模幂结果。
## ASL/Algorithms/Monotonic.h

#### `Monotonic`（类型）

```cpp
class Monotonic final {
```

单调栈 / 单调队列算法（全部静态，无状态）。

#### `Monotonic::Monotonic`（方法）

```cpp
Monotonic()
```

构造 `Monotonic`：按参数初始化实例。

#### `Monotonic::SlidingMinimum`（方法）

```cpp
static SizeType SlidingMinimum(Collections::Span<const T> input, SizeType window, Collections::Span<T> output, Collections::Span<SizeType> work, Compare compare = Compare())
```

零分配计算所有窗口最小值；返回写入的元素个数。

- 参数 `input`：输入序列。
- 参数 `window`：窗口长度。
- 参数 `output`：结果缓冲，至少需要 input.Count() - window + 1 项。
- 参数 `work`：下标工作缓冲，至少需要 input.Count() 项。
- 参数 `compare`：严格弱序比较器。
- 返回：写入个数；参数非法或缓冲不足返回 0。
#### `Monotonic::SlidingMaximum`（方法）

```cpp
static SizeType SlidingMaximum(Collections::Span<const T> input, SizeType window, Collections::Span<T> output, Collections::Span<SizeType> work, Compare compare = Compare())
```

零分配计算所有窗口最大值；返回写入的元素个数。

#### `Monotonic::SlidingMinimum`（方法）

```cpp
static Collections::List<T> SlidingMinimum( Collections::Span<const T> input, SizeType window, Compare compare = Compare())
```

便利重载：返回所有窗口最小值（内部分配一次工作缓冲）。

#### `Monotonic::SlidingMaximum`（方法）

```cpp
static Collections::List<T> SlidingMaximum( Collections::Span<const T> input, SizeType window, Compare compare = Compare())
```

便利重载：返回所有窗口最大值（内部分配一次工作缓冲）。

#### `Monotonic::NextGreater`（方法）

```cpp
static SizeType NextGreater(Collections::Span<const T> input, Collections::Span<SizeType> output, Collections::Span<SizeType> work, Compare compare = Compare())
```

零分配：output[i] = 右侧第一个严格大于 input[i] 的下标。

#### `Monotonic::NextSmaller`（方法）

```cpp
static SizeType NextSmaller(Collections::Span<const T> input, Collections::Span<SizeType> output, Collections::Span<SizeType> work, Compare compare = Compare())
```

零分配：output[i] = 右侧第一个严格小于 input[i] 的下标。

#### `Monotonic::NextGreater`（方法）

```cpp
static Collections::List<SizeType> NextGreater( Collections::Span<const T> input, Compare compare = Compare())
```

便利重载：右侧第一个严格更大元素的下标列表。

#### `Monotonic::NextSmaller`（方法）

```cpp
static Collections::List<SizeType> NextSmaller( Collections::Span<const T> input, Compare compare = Compare())
```

便利重载：右侧第一个严格更小元素的下标列表。

#### `Monotonic::LongestIncreasingSubsequenceLength`（方法）

```cpp
static SizeType LongestIncreasingSubsequenceLength( Collections::Span<const T> input, Collections::Span<T> tails, Compare compare = Compare())
```

零分配：最长严格递增子序列长度；tails/work 至少 input.Count() 项。

#### `Monotonic::LongestIncreasingSubsequenceLength`（方法）

```cpp
static SizeType LongestIncreasingSubsequenceLength( Collections::Span<const T> input, Compare compare = Compare())
```

便利重载：最长严格递增子序列长度。

#### `Monotonic::LongestIncreasingSubsequence`（方法）

```cpp
static Collections::List<T> LongestIncreasingSubsequence( Collections::Span<const T> input, Compare compare = Compare())
```

重建一个最长严格递增子序列（按值）。

#### `Monotonic::LargestRectangleInHistogram`（方法）

```cpp
static UInt64 LargestRectangleInHistogram( Collections::Span<const T> input, Collections::Span<SizeType> work, Compare compare = Compare())
```

零分配：柱状图最大矩形面积；work 至少 input.Count() + 1 项。

#### `Monotonic::LargestRectangleInHistogram`（方法）

```cpp
static UInt64 LargestRectangleInHistogram( Collections::Span<const T> input, Compare compare = Compare())
```

便利重载：柱状图最大矩形面积。

## ASL/Algorithms/MovingAverage.h

#### `MovingAverage`（类型）

```cpp
class MovingAverage final {
```

定长滑动窗口均值工具。

#### `MovingAverage::MovingAverage`（方法）

```cpp
MovingAverage()
```

静态类，禁止实例化。

#### `MovingAverage::Apply`（方法）

```cpp
static SizeType Apply(const Int32* data, SizeType count, SizeType window, Int32* output)
```

计算整数数组每个定长窗口的整数均值（向零截断）。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `window`：窗口宽度。
- 参数 `output`：输出数组，长度至少为 count - window + 1。
- 返回：输出元素个数；参数非法返回 0。
## ASL/Algorithms/NextPermutation.h

#### `NextPermutation`（类型）

```cpp
class NextPermutation final {
```

下一个字典序排列工具。

#### `NextPermutation::NextPermutation`（方法）

```cpp
NextPermutation()
```

静态类，禁止实例化。

#### `NextPermutation::Apply`（方法）

```cpp
static bool Apply(Int32* data, SizeType count)
```

将数组原地变换为下一个字典序更大的排列。

- 参数 `data`：排列数组，允许被改写。
- 参数 `count`：元素个数。
- 返回：存在下一个排列返回 true；已是最大排列时恢复升序并返回 false。
## ASL/Algorithms/Octree.h

#### `OctreeHit`（类型）

```cpp
struct OctreeHit final {
```

八叉树查询命中：用户下标与到查询点的距离平方。

#### `OctreeHit::UserIndex`（字段）

```cpp
SizeType UserIndex
```

插入时提供的用户下标。

#### `OctreeHit::DistanceSquared`（字段）

```cpp
Float32 DistanceSquared = 0.0f
```

到查询点的距离平方，单位为坐标单位的平方。

#### `Octree`（类型）

```cpp
class Octree final {
```

容量驱动的三维八叉树，支持范围查询与最近邻。

- 说明：树在插入过程中增量分裂，节点超过 `capacity` 且未达 `maxDepth` 时 把已有点和新点一起按八分重新分配。根节点包围盒固定，插入落在盒外的点会被 拒绝——这样查询剪枝才有确定的空间边界。
#### `Octree::Octree`（方法）

```cpp
explicit Octree(const Numerics::Vector3& rootCenter, const Numerics::Vector3& rootHalfSize, SizeType nodeCapacity = 8, SizeType maximumDepth = 12) : center_(rootCenter) , halfSize_(rootHalfSize) , capacity_(nodeCapacity < 1 ? 1 : nodeCapacity) , maxDepth_(maximumDepth < 1 ? 1 : maximumDepth)
```

构造八叉树。

- 参数 `rootCenter`：根盒中心。
- 参数 `rootHalfSize`：根盒三个轴的半边长，必须为正。
- 参数 `nodeCapacity`：单节点容量，至少 1。
- 参数 `maximumDepth`：最大深度，至少 1。
#### `Octree::Insert`（方法）

```cpp
bool Insert(const Numerics::Vector3& point, SizeType userIndex)
```

插入一个点。

- 参数 `point`：三维坐标。
- 参数 `userIndex`：调用方下标，查询结果中原样返回。
- 返回：坐标合法且落在根盒内返回 true。
- 说明：同一 再次插入会更新坐标并把点移到正确节点， 不会出现同一个用户下标命中两次。
#### `Octree::RangeSphere`（方法）

```cpp
SizeType RangeSphere(const Numerics::Vector3& query, Float32 radius, Collections::List<SizeType>& indices) const
```

球形范围查询。

- 参数 `query`：球心。
- 参数 `radius`：半径，必须非负且有限。
- 参数 `indices`：输出命中下标。
- 返回：命中数量。
#### `Octree::RangeBox`（方法）

```cpp
SizeType RangeBox(const Numerics::Vector3& low, const Numerics::Vector3& high, Collections::List<SizeType>& indices) const
```

轴对齐包围盒查询。

- 参数 `low`：盒下界。
- 参数 `high`：盒上界。
- 参数 `indices`：输出命中下标。
- 返回：命中数量。
#### `Octree::Nearest`（方法）

```cpp
bool Nearest(const Numerics::Vector3& query, OctreeHit& hit) const
```

最近邻查询。

- 参数 `query`：查询点。
- 参数 `hit`：输出命中。
- 返回：树非空且参数合法返回 true。
#### `Octree::KNearest`（方法）

```cpp
bool KNearest(const Numerics::Vector3& query, SizeType count, Collections::List<OctreeHit>& hits) const
```

k 近邻查询，按距离平方升序。

- 参数 `query`：查询点。
- 参数 `count`：需要的近邻个数。
- 参数 `hits`：输出命中，按距离升序。
- 返回：至少找到一个近邻返回 true。
- 说明：先收集全部候选再排序，而不是维护有界堆：实现更简单且结果确定， 代价是查询时间为 O(n + n log n)。需要大规模高吞吐 KNN 时请用 KdTree。
#### `Octree::PointCount`（方法）

```cpp
SizeType PointCount() const noexcept
```

已插入点的数量（按用户下标上限计）。

- 返回：点数组长度。
## ASL/Algorithms/PalindromeCount.h

#### `PalindromeCount`（类型）

```cpp
class PalindromeCount final {
```

回文子串计数工具。

#### `PalindromeCount::PalindromeCount`（方法）

```cpp
PalindromeCount()
```

静态类，禁止实例化。

#### `PalindromeCount::Count`（方法）

```cpp
static SizeType Count(StringView text)
```

以中心扩展法统计字符串中所有回文子串数量（含单字符）。

- 参数 `text`：输入文本。
- 返回：回文子串总数。
## ASL/Algorithms/PeakElement.h

#### `PeakElement`（类型）

```cpp
class PeakElement final {
```

局部峰值定位工具。

#### `PeakElement::PeakElement`（方法）

```cpp
PeakElement()
```

静态类，禁止实例化。

#### `PeakElement::Find`（方法）

```cpp
static bool Find(const Int64* data, SizeType count, SizeType& index) noexcept
```

查找数组任一局部峰值下标。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 参数 `index`：输出峰值下标。
- 返回：数组非空返回 true。
## ASL/Algorithms/PolynomialAlgorithms.h

#### `ContinuedFractionResult`（类型）

```cpp
struct ContinuedFractionResult {
```

连分数项与收敛子。

#### `ContinuedFractionResult::Terms`（字段）

```cpp
std::vector<Int64> Terms
```

连分数项 [a0; a1, a2, ...]。

#### `ContinuedFractionResult::ConvergentNumerators`（字段）

```cpp
std::vector<Int64> ConvergentNumerators
```

各阶收敛子的分子。

#### `ContinuedFractionResult::ConvergentDenominators`（字段）

```cpp
std::vector<Int64> ConvergentDenominators
```

各阶收敛子的分母。

#### `ContinuedFraction`（类型）

```cpp
class ContinuedFraction final {
```

连分数展开（整数精确）。

#### `ContinuedFraction::Expand`（方法）

```cpp
static ContinuedFractionResult Expand(Int64 numerator, Int64 denominator)
```

展开 p/q 为连分数并计算收敛子。

- 参数 `numerator`：分子。
- 参数 `denominator`：分母（非 0）。
- 返回：连分数项与收敛子。
#### `ChebyshevPolynomial`（类型）

```cpp
class ChebyshevPolynomial final {
```

切比雪夫多项式工具。

#### `ChebyshevPolynomial::ChebyshevPolynomial`（方法）

```cpp
ChebyshevPolynomial()
```

构造 `ChebyshevPolynomial`：按参数初始化实例。

#### `ChebyshevPolynomial::Coefficients`（方法）

```cpp
static std::vector<Int64> Coefficients(Int32 degree)
```

生成 T_n 的系数数组（第 k 项为 x^k 系数）。

- 参数 `degree`：次数。
- 返回：长度 n+1 的系数。
#### `ChebyshevPolynomial::Evaluate`（方法）

```cpp
static double Evaluate(Int32 degree, double x) noexcept
```

三项递推求 T_n(x)。

- 参数 `degree`：次数。
- 参数 `x`：自变量。
- 返回：T_n(x)。
#### `ChebyshevPolynomial::Roots`（方法）

```cpp
static std::vector<double> Roots(Int32 degree)
```

切比雪夫节点 cos((2k+1)π/(2n))。

- 参数 `degree`：次数（>0）。
- 返回：节点数组。
#### `Rational`（类型）

```cpp
struct Rational {
```

精确有理数。

#### `Rational::Numerator`（字段）

```cpp
Int64 Numerator
```

分子。

#### `Rational::Denominator`（字段）

```cpp
Int64 Denominator = 1
```

分母（恒正）。

#### `Rational::Rational`（方法）

```cpp
Rational(Int64 n = 0, Int64 d = 1)
```

构造并约分。

- 参数 `n`：分子。
- 参数 `d`：分母。
#### `Rational::ToDouble`（方法）

```cpp
double ToDouble() const noexcept
```

转 double。

#### `PolynomialInterpolation`（类型）

```cpp
class PolynomialInterpolation final {
```

Lagrange 插值（精确有理数）。

#### `PolynomialInterpolation::AddPoint`（方法）

```cpp
bool AddPoint(Int64 x, Int64 y)
```

加入插值点。

- 参数 `x`：自变量。
- 参数 `y`：函数值。
- 返回：x 不重复返回 true。
#### `PolynomialInterpolation::Evaluate`（方法）

```cpp
Rational Evaluate(Int64 x) const
```

求插值多项式在 x 处的值。

- 参数 `x`：查询点。
- 返回：精确有理数结果。
#### `PolynomialInterpolation::Count`（方法）

```cpp
SizeType Count() const noexcept
```

点数。

#### `LinearBasis`（类型）

```cpp
class LinearBasis final {
```

UInt64 异或线性基。

#### `LinearBasis::LinearBasis`（方法）

```cpp
LinearBasis()
```

构造 `LinearBasis`：按参数初始化实例。

#### `LinearBasis::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `LinearBasis::Insert`（方法）

```cpp
void Insert(UInt64 value) noexcept
```

插入一个值。

#### `LinearBasis::Rank`（方法）

```cpp
SizeType Rank() const noexcept
```

秩（线性无关的基向量个数）。

#### `LinearBasis::Represents`（方法）

```cpp
bool Represents(UInt64 value) const noexcept
```

value 是否能由已插入的向量异或得到。

#### `LinearBasis::MaximumXor`（方法）

```cpp
UInt64 MaximumXor(UInt64 seed = 0) const noexcept
```

seed 与任意子集异或后的最大值。

#### `LinearBasis::KthSmallest`（方法）

```cpp
bool KthSmallest(UInt64 index, UInt64& value) const noexcept
```

第 index 小的可表示值（0 起）；越界返回 false。

#### `LinearBasis::Vectors`（方法）

```cpp
const std::array<UInt64, 64>& Vectors() const noexcept
```

全部基向量（下标为最高位；0 表示该位无基）。

#### `ConvexHullTrick`（类型）

```cpp
class ConvexHullTrick final {
```

凸包优化：静态直线集最大值查询。

#### `ConvexHullTrick::AddLine`（方法）

```cpp
bool AddLine(Int64 m, Int64 b)
```

按斜率递增插入直线。

- 参数 `m`：斜率。
- 参数 `b`：截距。
- 返回：斜率非递减或溢出返回 false。
#### `ConvexHullTrick::Query`（方法）

```cpp
bool Query(Int64 x, Int64& output) const
```

查询 x 处的最大值。

- 参数 `x`：查询点。
- 参数 `output`：最大值。
- 返回：非空返回 true。
#### `ConvexHullTrick::Count`（方法）

```cpp
SizeType Count() const noexcept
```

直线数量（凸壳大小）。

#### `LiChaoTree`（类型）

```cpp
class LiChaoTree final {
```

李超树：离散定义域上的直线集合，查询单点最大值。

- 类型参数 `T`：坐标与取值类型，需支持加减乘与比较。
#### `LiChaoTree::Build`（方法）

```cpp
bool Build(Iterator first, Iterator last)
```

用升序离散点建树。

- 参数 `first`：首点。
- 参数 `last`：尾后点。
- 类型参数 `Iterator`：随机访问迭代器类型。
- 返回：点数 >= 1 返回 true。
#### `LiChaoTree::AddLine`（方法）

```cpp
void AddLine(T k, T b)
```

插入一条直线 y = k*x + b。

- 参数 `k`：斜率。
- 参数 `b`：截距。
#### `LiChaoTree::Query`（方法）

```cpp
bool Query(T x, T& output) const
```

查询点 x 处所有已插入直线的最大值。

- 参数 `x`：横坐标，必须等于某个离散点。
- 参数 `output`：最大值。
- 返回：找到该点且有直线返回 true。
#### `LiChaoTree::Empty`（方法）

```cpp
bool Empty() const
```

是否尚未插入任何直线。

- 返回：无直线返回 true。
#### `LiChaoTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

离散点数量。

- 返回：定义域大小。
#### `FastWalshHadamard`（类型）

```cpp
class FastWalshHadamard final {
```

沃尔什–哈达玛变换与按位卷积。

#### `FastWalshHadamard::FastWalshHadamard`（方法）

```cpp
FastWalshHadamard()
```

构造 `FastWalshHadamard`：按参数初始化实例。

#### `FastWalshHadamard::Transform`（方法）

```cpp
static void Transform(std::vector<Int64>& values, bool inverse = false)
```

就地 FWHT（XOR 变换）；inverse 为 true 时除以 n。

#### `FastWalshHadamard::XorConvolution`（方法）

```cpp
static std::vector<Int64> XorConvolution( const std::vector<Int64>& left, const std::vector<Int64>& right)
```

XOR 卷积：c[k] = Σ_{i^j=k} a[i]·b[j]。

#### `FastWalshHadamard::AndConvolution`（方法）

```cpp
static std::vector<Int64> AndConvolution( const std::vector<Int64>& left, const std::vector<Int64>& right)
```

AND 卷积：c[k] = Σ_{i&j=k} a[i]·b[j]。

#### `FastWalshHadamard::OrConvolution`（方法）

```cpp
static std::vector<Int64> OrConvolution( const std::vector<Int64>& left, const std::vector<Int64>& right)
```

OR 卷积：c[k] = Σ_{i|j=k} a[i]·b[j]。

## ASL/Algorithms/PrefixXor.h

#### `PrefixXor`（类型）

```cpp
class PrefixXor final {
```

前缀异或工具。

#### `PrefixXor::PrefixXor`（方法）

```cpp
PrefixXor()
```

静态类，禁止实例化。

#### `PrefixXor::Compute`（方法）

```cpp
static SizeType Compute(const UInt32* data, SizeType count, UInt32* output)
```

计算无符号 32 位数组的前缀异或序列。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出缓冲区，长度至少为 count。
- 返回：输出元素个数。
## ASL/Algorithms/RangeStructures.h

#### `IntervalUnion`（类型）

```cpp
class IntervalUnion final {
```

闭整数区间并集。

#### `IntervalUnion::Add`（方法）

```cpp
void Add(Int64 lo, Int64 hi)
```

添加一个闭区间并合并。

- 参数 `lo`：下界（含）。
- 参数 `hi`：上界（含）。
#### `IntervalUnion::Contains`（方法）

```cpp
bool Contains(Int64 point) const
```

判断某整数点是否被覆盖。

- 参数 `point`：整数点。
- 返回：被覆盖返回 true。
#### `IntervalUnion::Coverage`（方法）

```cpp
Int64 Coverage() const
```

覆盖的整数点总数。

- 返回：所有区间长度之和。
#### `IntervalUnion::RangeCount`（方法）

```cpp
SizeType RangeCount() const noexcept
```

合并后区间段数。

- 返回：不重叠区间个数。
#### `IntervalUnion::Clear`（方法）

```cpp
void Clear()
```

清空并集。

#### `DisjointSparseTable`（类型）

```cpp
class DisjointSparseTable final {
```

不相交稀疏表：静态区间最值。

- 类型参数 `T`：元素类型。
- 类型参数 `TCompare`：极值比较器，默认 std::less（取最小）。
#### `DisjointSparseTable::Build`（方法）

```cpp
void Build(Iterator first, Iterator last)
```

从一段元素构建。

- 参数 `first`：首元素。
- 参数 `last`：尾后元素。
- 类型参数 `Iterator`：随机访问迭代器类型。
#### `DisjointSparseTable::Query`（方法）

```cpp
bool Query(SizeType left, SizeType right, T& output) const
```

查询闭区间 [left,right] 的最值。

- 参数 `left`：左端（含）。
- 参数 `right`：右端（含）。
- 参数 `output`：最值。
- 返回：参数合法返回 true。
#### `DisjointSparseTable::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：数组长度。
#### `MinimumOp`（类型）

```cpp
struct MinimumOp {
```

最小值幂等操作。

#### `MinimumOp::operator`（方法）

```cpp
T operator()(const T& left, const T& right) const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `MaximumOp`（类型）

```cpp
struct MaximumOp {
```

最大值幂等操作。

#### `MaximumOp::operator`（方法）

```cpp
T operator()(const T& left, const T& right) const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `GreatestCommonDivisorOp`（类型）

```cpp
struct GreatestCommonDivisorOp {
```

最大公约数幂等操作（整数）。

#### `GreatestCommonDivisorOp::operator`（方法）

```cpp
T operator()(const T& left, const T& right) const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `SparseTable`（类型）

```cpp
class SparseTable final {
```

静态区间聚合表。

- 类型参数 `T`：元素类型。
- 类型参数 `Combine`：幂等二元操作，默认取最小值。
#### `SparseTable::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `SparseTable::CombineType`（别名）

```cpp
using CombineType = Combine
```

别名 `CombineType`：等价于声明中的目标类型。

#### `SparseTable::SparseTable`（方法）

```cpp
SparseTable()
```

构造 `SparseTable`：按参数初始化实例。

#### `SparseTable::SparseTable`（方法）

```cpp
SparseTable(Iterator first, SizeType count, Combine combine = Combine()) : operation(std::move(combine))
```

构造 `SparseTable`：按参数初始化实例。

- 参数 `first`：输入参数 `first`。
- 参数 `count`：输入参数 `count`。
- 参数 `combine`：输入参数 `combine`。
#### `SparseTable::Build`（方法）

```cpp
void Build(Iterator first, SizeType count)
```

从迭代器建立索引（会覆盖旧内容）。

#### `SparseTable::Count`（方法）

```cpp
SizeType Count() const noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `SparseTable::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `SparseTable::Query`（方法）

```cpp
T Query(SizeType left, SizeType right) const
```

查询半开区间 [left, right)，O(1)。空区间抛异常。

#### `SparseTable::TryQuery`（方法）

```cpp
bool TryQuery(SizeType left, SizeType right, T& output) const
```

无异常查询；区间为空或越界到空时返回 false。

#### `SparseTable::Clear`（方法）

```cpp
void Clear() noexcept
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `MergeSortTree`（类型）

```cpp
class MergeSortTree final {
```

归并排序树（静态区间计数）。

#### `MergeSortTree::MergeSortTree`（方法）

```cpp
explicit MergeSortTree(const std::vector<Int64>& values)
```

从数组建树。

- 参数 `values`：源数组。
#### `MergeSortTree::CountLE`（方法）

```cpp
SizeType CountLE(SizeType l, SizeType r, Int64 value) const
```

区间内 <= value 的元素个数。

- 参数 `l`：左端（含）。
- 参数 `r`：右端（含）。
- 参数 `value`：上界。
- 返回：个数。
#### `MergeSortTree::CountRange`（方法）

```cpp
SizeType CountRange(SizeType l, SizeType r, Int64 lo, Int64 hi) const
```

区间内 [lo,hi] 的元素个数。

- 参数 `l`：左端。
- 参数 `r`：右端。
- 参数 `lo`：下界。
- 参数 `hi`：上界。
- 返回：个数。
#### `MergeSortTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

#### `SegmentTree2D`（类型）

```cpp
class SegmentTree2D final {
```

二维线段树（点更新 + 矩形和）。

#### `SegmentTree2D::SegmentTree2D`（方法）

```cpp
SegmentTree2D(SizeType rows, SizeType cols) : rows_(rows < 1 ? 1 : rows) , cols_(cols < 1 ? 1 : cols) , outer_(rows_ * 4 + 4, std::vector<Int64>(cols_ * 4 + 4, 0))
```

构造二维树。

- 参数 `rows`：行数。
- 参数 `cols`：列数。
#### `SegmentTree2D::Add`（方法）

```cpp
bool Add(SizeType row, SizeType col, Int64 delta)
```

点更新。

- 参数 `row`：行。
- 参数 `col`：列。
- 参数 `delta`：增量。
- 返回：合法返回 true。
#### `SegmentTree2D::Query`（方法）

```cpp
Int64 Query(SizeType r1, SizeType c1, SizeType r2, SizeType c2) const
```

矩形和查询。

- 参数 `r1`：行左端（含）。
- 参数 `c1`：列左端（含）。
- 参数 `r2`：行右端（含）。
- 参数 `c2`：列右端（含）。
- 返回：区域内元素和；空区域返回 0。
#### `MoAlgorithm`（类型）

```cpp
class MoAlgorithm final {
```

莫队：离线区间不同元素个数。

#### `MoAlgorithm::Build`（方法）

```cpp
void Build(Iterator first, Iterator last)
```

用一段非负整数构建。

- 参数 `first`：首元素。
- 参数 `last`：尾后元素。
- 类型参数 `Iterator`：随机访问迭代器类型。
#### `MoAlgorithm::AddQuery`（方法）

```cpp
SizeType AddQuery(SizeType left, SizeType right)
```

添加一个查询（闭区间）。

- 参数 `left`：左端（含）。
- 参数 `right`：右端（含）。
- 返回：查询下标；区间非法返回 InvalidIndex。
#### `MoAlgorithm::Run`（方法）

```cpp
void Run()
```

执行全部查询（离线排序 + 双指针平移）。

#### `MoAlgorithm::Answer`（方法）

```cpp
SizeType Answer(SizeType index) const
```

读取某查询的答案。

- 参数 `index`：查询下标。
- 返回：不同元素个数；未运行或越界返回 0。
#### `MoAlgorithm::QueryCount`（方法）

```cpp
SizeType QueryCount() const noexcept
```

查询数量。

- 返回：已添加的查询个数。
#### `BinaryLifting`（类型）

```cpp
class BinaryLifting final {
```

树上倍增表。

#### `BinaryLifting::None`（字段）

```cpp
static constexpr UInt32 None = 0xFFFFFFFFu
```

无效节点 / 查询失败哨兵。

#### `BinaryLifting::Build`（方法）

```cpp
bool Build(const UInt32* parent, SizeType count)
```

用父指针数组构建倍增表。

- 参数 `parent`：父节点数组，根指向自己。
- 参数 `count`：节点数。
- 返回：输入合法返回 true；否则清空状态并返回 false。
#### `BinaryLifting::Count`（方法）

```cpp
SizeType Count() const noexcept
```

节点数；未构建返回 0。

#### `BinaryLifting::Depth`（方法）

```cpp
SizeType Depth(UInt32 node) const noexcept
```

节点深度（根为 0）。

- 参数 `node`：节点编号。
- 返回：深度；越界返回 `Unreachable`。
#### `BinaryLifting::KthAncestor`（方法）

```cpp
UInt32 KthAncestor(UInt32 node, SizeType steps) const noexcept
```

第 k 个祖先（k 可为 0，返回自身）。

- 参数 `node`：起点。
- 参数 `steps`：向上步数。
- 返回：祖先编号；越界或步数超过深度返回 `None`。
#### `BinaryLifting::Lca`（方法）

```cpp
UInt32 Lca(UInt32 a, UInt32 b) const noexcept
```

最近公共祖先。

- 参数 `a`：第一个节点。
- 参数 `b`：第二个节点。
- 返回：LCA；越界或不在同一棵树返回 `None`。
#### `BinaryLifting::Distance`（方法）

```cpp
SizeType Distance(UInt32 a, UInt32 b) const noexcept
```

两个节点的树上距离（边数）。

- 参数 `a`：第一个节点。
- 参数 `b`：第二个节点。
- 返回：边数；不在同一棵树返回 `Unreachable`。
## ASL/Algorithms/RangeSum.h

#### `RangeSum`（类型）

```cpp
class RangeSum final {
```

前缀和构建与区间求和工具。

#### `RangeSum::RangeSum`（方法）

```cpp
RangeSum()
```

静态类，禁止实例化。

#### `RangeSum::Build`（方法）

```cpp
static SizeType Build(const Int32* data, SizeType count, Int64* prefix)
```

构建长度为 count + 1 的前缀和数组，prefix[0] = 0。

- 参数 `data`：输入数组，可为空指针当 count 为 0。
- 参数 `count`：元素个数。
- 参数 `prefix`：输出前缀和缓冲区，长度至少为 count + 1。
- 返回：写出的前缀数组长度；参数非法返回 0。
#### `RangeSum::Query`（方法）

```cpp
static bool Query(const Int64* prefix, SizeType prefixCount, SizeType left, SizeType right, Int64& sum)
```

查询半开区间 [left, right) 的元素和。

- 参数 `prefix`：前缀和数组。
- 参数 `prefixCount`：前缀和数组长度。
- 参数 `left`：区间起点（含）。
- 参数 `right`：区间终点（不含）。
- 参数 `sum`：输出区间和。
- 返回：区间合法返回 true。
## ASL/Algorithms/RotateRight.h

#### `RotateRight`（类型）

```cpp
class RotateRight final {
```

区间右旋工具。

#### `RotateRight::RotateRight`（方法）

```cpp
RotateRight()
```

静态类，禁止实例化。

#### `RotateRight::Apply`（方法）

```cpp
static SizeType Apply(Int32* data, SizeType count, SizeType shift)
```

将整数区间循环右移指定位数，原地反转三次完成。

- 参数 `data`：待旋转数组。
- 参数 `count`：元素个数。
- 参数 `shift`：右移位数，按 count 取模。
- 返回：规范化的实际右移位数；空区间返回 0。
## ASL/Algorithms/Search.h

#### `Searching`（类型）

```cpp
class Searching {
```

类型 `Searching`：职责与用法见下列公开成员。

#### `Searching::BuildPrefixTable`（方法）

```cpp
static void BuildPrefixTable(Iterator patternFirst, SizeType patternLength, Collections::List<SizeType>& table)
```

构建 KMP 的部分匹配表：table[i] = pattern[0..i] 的最长真前后缀长度

- 参数 `patternFirst`：其类型与用途由方法签名决定。
- 参数 `patternLength`：其类型与用途由方法签名决定。
- 参数 `table`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Searching::KmpSearch`（方法）

```cpp
static inline SizeType KmpSearch(Iterator textFirst, SizeType textLength, Iterator patternFirst, SizeType patternLength)
```

KMP 搜索：返回首个匹配的起始下标，未找到返回 InvalidIndex

#### `Searching::BuildShiftTable`（方法）

```cpp
static void BuildShiftTable(Iterator patternFirst, SizeType patternLength, SizeType* shiftTable, SizeType alphabetSize = 256)
```

构建跳转表：对字节 / 字符值域 [0, 256) 记录“可安全跳过的距离”

- 参数 `patternFirst`：其类型与用途由方法签名决定。
- 参数 `patternLength`：其类型与用途由方法签名决定。
- 参数 `shiftTable`：其类型与用途由方法签名决定。
- 参数 `alphabetSize`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Searching::BoyerMooreHorspoolSearch`（方法）

```cpp
static inline SizeType BoyerMooreHorspoolSearch(Iterator textFirst, SizeType textLength, Iterator patternFirst, SizeType patternLength)
```

Horspool 搜索：返回首个匹配的起始下标

#### `Searching::RabinKarpSearch`（方法）

```cpp
static inline SizeType RabinKarpSearch(Iterator textFirst, SizeType textLength, Iterator patternFirst, SizeType patternLength, SizeType base = 257)
```

滚动哈希搜索：命中后仍会做一次完整比对，避免哈希碰撞导致误报

#### `Searching::NaiveSearch`（方法）

```cpp
static inline SizeType NaiveSearch(Iterator textFirst, SizeType textLength, Iterator patternFirst, SizeType patternLength)
```

朴素搜索：模式很短时启动开销最小

#### `Searching::Search`（方法）

```cpp
static inline SizeType Search(Iterator textFirst, SizeType textLength, Iterator patternFirst, SizeType patternLength)
```

默认搜索入口：短模式用朴素，长模式用 Horspool

#### `Searching::CountOccurrences`（方法）

```cpp
static inline SizeType CountOccurrences(Iterator textFirst, SizeType textLength, Iterator patternFirst, SizeType patternLength)
```

统计模式串出现次数（允许重叠）

## ASL/Algorithms/SearchTrees.h

#### `BinaryTrie`（类型）

```cpp
class BinaryTrie final {
```

二进制字典树：最大异或查询。

#### `BinaryTrie::BinaryTrie`（方法）

```cpp
BinaryTrie()
```

构造空 trie（含根节点）。

#### `BinaryTrie::Clear`（方法）

```cpp
void Clear()
```

清空所有元素。

#### `BinaryTrie::Insert`（方法）

```cpp
void Insert(UInt32 value)
```

插入一个非负整数（重复插入不会增加 Size，但语义上仍是集合）。

- 参数 `value`：待插入值。
#### `BinaryTrie::MaxXor`（方法）

```cpp
bool MaxXor(UInt32 value, UInt32& output) const
```

查询集合中与 value 异或的最大值。

- 参数 `value`：查询值。
- 参数 `output`：最大异或结果。
- 返回：集合非空返回 true。
#### `BinaryTrie::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素个数（含重复插入计数）。

- 返回：插入次数。
#### `BinaryTrie::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：无元素返回 true。
#### `LargestRectangleResult`（类型）

```cpp
struct LargestRectangleResult final {
```

最大矩形结果：面积与闭区间边界。

#### `LargestRectangleResult::Area`（字段）

```cpp
UInt64 Area
```

最大矩形面积。

#### `LargestRectangleResult::Left`（字段）

```cpp
SizeType Left
```

矩形左边界下标（含）。

#### `LargestRectangleResult::Right`（字段）

```cpp
SizeType Right
```

矩形右边界下标（含）。

#### `CartesianTree`（类型）

```cpp
class CartesianTree final {
```

基于单调栈的笛卡尔树应用：柱状图最大矩形。

#### `CartesianTree::CartesianTree`（方法）

```cpp
CartesianTree()
```

构造 `CartesianTree`：按参数初始化实例。

#### `CartesianTree::LargestRectangle`（方法）

```cpp
static LargestRectangleResult LargestRectangle(Iterator first, Iterator last)
```

从一段高度求最大矩形。

- 参数 `first`：首元素。
- 参数 `last`：尾后元素。
- 类型参数 `Iterator`：随机访问迭代器类型，元素可转为 Int64。
- 返回：最大矩形面积与区间。
#### `CartesianTree::LargestRectangle`（方法）

```cpp
static LargestRectangleResult LargestRectangle( const Collections::List<Int64>& heights)
```

从 List 高度求最大矩形。

- 参数 `heights`：高度列表。
- 返回：最大矩形面积与区间。
#### `TreapMap`（类型）

```cpp
class TreapMap final {
```

Treap（键集合）。

#### `TreapMap::TreapMap`（方法）

```cpp
TreapMap()
```

构造空树。

#### `TreapMap::Insert`（方法）

```cpp
void Insert(Int64 key)
```

插入键。

- 参数 `key`：键。
#### `TreapMap::Contains`（方法）

```cpp
bool Contains(Int64 key) const noexcept
```

查找键。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `TreapMap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

#### `OrderStatisticTree`（类型）

```cpp
class OrderStatisticTree final {
```

顺序统计树（Fenwick 实现，支持重复值）。

#### `OrderStatisticTree::OrderStatisticTree`（方法）

```cpp
explicit OrderStatisticTree(SizeType domain) : domain_(domain < 1 ? 1 : domain) , tree_(domain_ < 1 ? 1 : domain_ + 1, 0)
```

构造空树。

- 参数 `domain`：值域 [0, domain)。
#### `OrderStatisticTree::Insert`（方法）

```cpp
bool Insert(SizeType value)
```

插入一个值。

- 参数 `value`：值。
- 返回：合法返回 true。
#### `OrderStatisticTree::Erase`（方法）

```cpp
bool Erase(SizeType value)
```

删除一个值。

- 参数 `value`：值。
- 返回：存在返回 true。
#### `OrderStatisticTree::Rank`（方法）

```cpp
SizeType Rank(SizeType value) const
```

rank(x)：<= value 的元素个数。

- 参数 `value`：值；越界视为 domain-1。
- 返回：个数。
#### `OrderStatisticTree::Kth`（方法）

```cpp
bool Kth(SizeType k, SizeType& output) const
```

第 k 小（0 起）。

- 参数 `k`：次序。
- 参数 `output`：输出值。
- 返回：存在返回 true。
#### `OrderStatisticTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素总数。

#### `BTreeMap`（类型）

```cpp
class BTreeMap final {
```

B 树有序集合。

#### `BTreeMap::BTreeMap`（方法）

```cpp
explicit BTreeMap(SizeType order = 4) : order_(order < 3 ? 3 : order)
```

构造 B 树。

- 参数 `order`：阶（>=3）。
#### `BTreeMap::Insert`（方法）

```cpp
void Insert(Int64 key)
```

插入键。

- 参数 `key`：键。
#### `BTreeMap::Contains`（方法）

```cpp
bool Contains(Int64 key) const noexcept
```

查找键。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `BTreeMap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

#### `TernarySearchTree`（类型）

```cpp
class TernarySearchTree final {
```

三叉搜索树（字符串集合）。

#### `TernarySearchTree::TernarySearchTree`（方法）

```cpp
TernarySearchTree()
```

构造空树。

#### `TernarySearchTree::Insert`（方法）

```cpp
void Insert(StringView key)
```

插入一个键。

- 参数 `key`：键。
#### `TernarySearchTree::Contains`（方法）

```cpp
bool Contains(StringView key) const noexcept
```

查找键。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `TernarySearchTree::PrefixCount`（方法）

```cpp
SizeType PrefixCount(StringView prefix) const noexcept
```

统计以 prefix 开头的键数。

- 参数 `prefix`：前缀。
- 返回：数量。
#### `TernarySearchTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键数量。

#### `RadixTree`（类型）

```cpp
class RadixTree final {
```

基数树（压缩前缀树）。

#### `RadixTree::RadixTree`（方法）

```cpp
RadixTree()
```

构造空树。

#### `RadixTree::Insert`（方法）

```cpp
void Insert(StringView key)
```

插入键。

- 参数 `key`：键。
#### `RadixTree::Contains`（方法）

```cpp
bool Contains(StringView key) const noexcept
```

查找键。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `RadixTree::LongestPrefix`（方法）

```cpp
SizeType LongestPrefix(StringView key) const noexcept
```

与已存键的最长公共前缀长度。

- 参数 `key`：查询键。
- 返回：最长匹配长度。
#### `RadixTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键数量。

#### `AvlTreeOrderedSet`（类型）

```cpp
class AvlTreeOrderedSet final {
```

AVL 有序集合。

#### `AvlTreeOrderedSet::AvlTreeOrderedSet`（方法）

```cpp
AvlTreeOrderedSet()
```

构造空树。

#### `AvlTreeOrderedSet::Insert`（方法）

```cpp
void Insert(Int64 key)
```

插入。

- 参数 `key`：键。
#### `AvlTreeOrderedSet::Contains`（方法）

```cpp
bool Contains(Int64 key) const noexcept
```

查找。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `AvlTreeOrderedSet::Remove`（方法）

```cpp
bool Remove(Int64 key)
```

删除。

- 参数 `key`：键。
- 返回：删除成功返回 true。
#### `AvlTreeOrderedSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

#### `AvlTreeOrderedSet::Height`（方法）

```cpp
Int32 Height() const noexcept
```

树高。

#### `FractalTreeIndex`（类型）

```cpp
class FractalTreeIndex final {
```

分形树索引（简化版）。

#### `FractalTreeIndex::FractalTreeIndex`（方法）

```cpp
explicit FractalTreeIndex(SizeType fanout = 4) : fanout_(fanout < 2 ? 2 : fanout)
```

构造索引。

- 参数 `fanout`：扇出。
#### `FractalTreeIndex::Insert`（方法）

```cpp
void Insert(Int64 key)
```

插入键。

- 参数 `key`：键。
#### `FractalTreeIndex::Contains`（方法）

```cpp
bool Contains(Int64 key) const noexcept
```

查找键。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `FractalTreeIndex::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数（去重）。

#### `FractalTreeIndex::LevelCount`（方法）

```cpp
SizeType LevelCount() const noexcept
```

层数。

## ASL/Algorithms/SegmentTree.h

#### `SegmentTree`（类型）

```cpp
class SegmentTree final {
```

区间加 + 区间和/最小/最大 的懒标记线段树。

#### `SegmentTree::SegmentTree`（方法）

```cpp
SegmentTree(const Int64* values, SizeType count) : size_(count)
```

从数组建树。

#### `SegmentTree::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素个数。

#### `SegmentTree::AddRange`（方法）

```cpp
void AddRange(SizeType left, SizeType right, Int64 delta) noexcept
```

[left, right] 闭区间加 delta。

#### `SegmentTree::RangeSum`（方法）

```cpp
Int64 RangeSum(SizeType left, SizeType right) noexcept
```

[left, right] 区间和。

#### `SegmentTree::RangeMinimum`（方法）

```cpp
Int64 RangeMinimum(SizeType left, SizeType right) noexcept
```

[left, right] 区间最小值（空返回 0）。

#### `SegmentTree::RangeMaximum`（方法）

```cpp
Int64 RangeMaximum(SizeType left, SizeType right) noexcept
```

[left, right] 区间最大值（空返回 0）。

#### `SegmentTreeAssign`（类型）

```cpp
class SegmentTreeAssign final {
```

区间赋值 + 区间和 的线段树。

#### `SegmentTreeAssign::SegmentTreeAssign`（方法）

```cpp
explicit SegmentTreeAssign(SizeType count, Int64 initialValue = 0) : size_(count)
```

构造长度为 count、初值为 initialValue 的序列。

#### `SegmentTreeAssign::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素个数。

#### `SegmentTreeAssign::AssignRange`（方法）

```cpp
void AssignRange(SizeType left, SizeType right, Int64 value) noexcept
```

[left, right] 闭区间赋值为 value。

#### `SegmentTreeAssign::RangeSum`（方法）

```cpp
Int64 RangeSum(SizeType left, SizeType right) noexcept
```

[left, right] 区间和。

## ASL/Algorithms/SegmentTreeBeats.h

#### `SegmentTreeBeats`（类型）

```cpp
class SegmentTreeBeats final {
```

区间取 min / 取 max + 区间聚合查询。

#### `SegmentTreeBeats::SegmentTreeBeats`（方法）

```cpp
SegmentTreeBeats()
```

构造 `SegmentTreeBeats`：按参数初始化实例。

#### `SegmentTreeBeats::SegmentTreeBeats`（方法）

```cpp
explicit SegmentTreeBeats(SizeType size)
```

构造 size 个 0。

#### `SegmentTreeBeats::Build`（方法）

```cpp
void Build(const std::vector<Int64>& values)
```

按 values 重建整棵树。

#### `SegmentTreeBeats::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素个数。

#### `SegmentTreeBeats::Assign`（方法）

```cpp
void Assign(SizeType index, Int64 value)
```

单点赋值；越界忽略。

#### `SegmentTreeBeats::RangeChmin`（方法）

```cpp
void RangeChmin(SizeType left, SizeType right, Int64 value)
```

把 [left, right] 内大于 value 的数改成 value。

#### `SegmentTreeBeats::RangeChmax`（方法）

```cpp
void RangeChmax(SizeType left, SizeType right, Int64 value)
```

把 [left, right] 内小于 value 的数改成 value。

#### `SegmentTreeBeats::RangeSum`（方法）

```cpp
Int64 RangeSum(SizeType left, SizeType right)
```

区间和；空树或非法区间返回 0。

#### `SegmentTreeBeats::RangeMax`（方法）

```cpp
Int64 RangeMax(SizeType left, SizeType right)
```

区间最大值；空树或非法区间返回 Int64 最小值。

#### `SegmentTreeBeats::RangeMin`（方法）

```cpp
Int64 RangeMin(SizeType left, SizeType right)
```

区间最小值；空树或非法区间返回 Int64 最大值。

#### `SegmentTreeBeats::Materialize`（方法）

```cpp
std::vector<Int64> Materialize()
```

导出当前数组（O(n)）。

## ASL/Algorithms/SequenceAlgorithms.h

#### `MaximumSubarrayResult`（类型）

```cpp
struct MaximumSubarrayResult final {
```

最大子段和的结果：和值、起止下标（含）与是否存在。

#### `MaximumSubarrayResult::Found`（字段）

```cpp
bool Found = false
```

输入非空时返回 true。

#### `MaximumSubarrayResult::Start`（字段）

```cpp
SizeType Start
```

子段起始下标（0 基）。

#### `MaximumSubarrayResult::End`（字段）

```cpp
SizeType End
```

子段结束下标（含）。

#### `MaximumSubarrayResult::Sum`（字段）

```cpp
Int64 Sum
```

子段元素之和。

#### `EditStep`（类型）

```cpp
struct EditStep final {
```

编辑脚本中的一步操作。

#### `EditStep::Kind`（类型）

```cpp
enum class Kind : UInt8 {
```

操作种类。

#### `EditStep::Keep`（枚举值）

```cpp
Keep
```

两侧字符相同，保留。

#### `EditStep::Insert`（枚举值）

```cpp
Insert
```

从右侧插入一个字符。

#### `EditStep::Delete`（枚举值）

```cpp
Delete
```

从左侧删除一个字符。

#### `EditStep::Operation`（字段）

```cpp
Kind Operation = Kind::Keep
```

本步操作。

#### `EditStep::LeftIndex`（字段）

```cpp
SizeType LeftIndex
```

左侧字符串中的下标；Insert 时指向插入位置。

#### `EditStep::RightIndex`（字段）

```cpp
SizeType RightIndex
```

右侧字符串中的下标；Delete 时指向删除位置。

#### `EditStep::Value`（字段）

```cpp
char Value = '\0'
```

涉及的字符（Insert 为右侧字符，Delete 为左侧字符）。

#### `WindowResult`（类型）

```cpp
struct WindowResult final {
```

最小覆盖窗口的结果：是否找到、起点与长度。

#### `WindowResult::Found`（字段）

```cpp
bool Found = false
```

找到覆盖窗口时为 true。

#### `WindowResult::Start`（字段）

```cpp
SizeType Start
```

窗口起始下标。

#### `WindowResult::Length`（字段）

```cpp
SizeType Length
```

窗口长度（字符数）。

#### `SequenceAlgorithms`（类型）

```cpp
class SequenceAlgorithms final {
```

常用序列算法的静态入口。

#### `SequenceAlgorithms::SequenceAlgorithms`（方法）

```cpp
SequenceAlgorithms()
```

静态工具类：禁止构造。

#### `SequenceAlgorithms::MaximumSubarray`（方法）

```cpp
static MaximumSubarrayResult MaximumSubarray( const Int32* values, SizeType count) noexcept
```

最大子段和（Kadane，O(n)）：返回和最大的连续区间。

- 参数 `values`：元素数组；允许全为负数。
- 参数 `count`：元素个数；0 表示空输入。
- 返回：和值、起止下标；空输入时 `Found` 为 false。
#### `SequenceAlgorithms::MaximumSubarray`（方法）

```cpp
static MaximumSubarrayResult MaximumSubarray( const Collections::List<Int32>& values)
```

最大子段和（列表重载）。

- 参数 `values`：输入列表。
- 返回：和值、起止下标；空列表时 `Found` 为 false。
#### `SequenceAlgorithms::Diff`（方法）

```cpp
static Collections::List<EditStep> Diff(StringView left, StringView right)
```

基于最长公共子序列的最短编辑脚本（只产生 Keep/Insert/Delete）。

- 参数 `left`：原始序列。
- 参数 `right`：目标序列。
- 返回：按从左到右顺序排列的编辑步骤。
#### `SequenceAlgorithms::ShortestCommonSupersequence`（方法）

```cpp
static String ShortestCommonSupersequence(StringView left, StringView right)
```

最短公共超序列：同时以 left 与 right 为子序列的最短字符串。

- 参数 `left`：第一个序列。
- 参数 `right`：第二个序列。
- 返回：最短公共超序列；任一为空时返回另一个的副本。
#### `SequenceAlgorithms::LongestPalindromicSubsequenceLength`（方法）

```cpp
static SizeType LongestPalindromicSubsequenceLength( StringView text)
```

最长回文子序列长度（不要求连续）。

- 参数 `text`：输入文本。
- 返回：最长回文子序列的字符数；空串返回 0。
#### `SequenceAlgorithms::LongestPalindromicSubsequence`（方法）

```cpp
static String LongestPalindromicSubsequence(StringView text)
```

最长回文子序列本身（字典序不保证唯一，返回一种最优解）。

- 参数 `text`：输入文本。
- 返回：最长回文子序列；空串返回空串。
#### `SequenceAlgorithms::LongestBitonicSubsequenceLength`（方法）

```cpp
static SizeType LongestBitonicSubsequenceLength( const Int32* values, SizeType count)
```

最长双调子序列长度（先严格递增后严格递减）。

- 参数 `values`：元素数组。
- 参数 `count`：元素个数。
- 返回：最长双调子序列长度；空输入返回 0。
#### `SequenceAlgorithms::LongestBitonicSubsequenceLength`（方法）

```cpp
static SizeType LongestBitonicSubsequenceLength( const Collections::List<Int32>& values)
```

最长双调子序列长度（列表重载）。

- 参数 `values`：输入列表。
- 返回：最长双调子序列长度；空列表返回 0。
#### `SequenceAlgorithms::MinimumWindowSubstring`（方法）

```cpp
static WindowResult MinimumWindowSubstring(StringView source, StringView required)
```

最小覆盖窗口：包含 required 全部字符（含重复次数）的最短连续区间。

- 参数 `source`：被搜索的文本。
- 参数 `required`：需要覆盖的字符集合（按 ASCII 统计）。
- 返回：窗口位置与长度；不存在时 `Found` 为 false。
## ASL/Algorithms/SimplexNoise.h

#### `SimplexNoise`（类型）

```cpp
class SimplexNoise final {
```

Simplex 噪声生成器。

#### `SimplexNoise::SimplexNoise`（方法）

```cpp
explicit SimplexNoise(UInt64 seed = 0) noexcept
```

用种子构造。

- 参数 `seed`：洗牌种子；相同种子结果相同。
#### `SimplexNoise::Noise2`（方法）

```cpp
float Noise2(float x, float y) const noexcept
```

二维噪声。

- 参数 `x`：X 坐标。
- 参数 `y`：Y 坐标。
- 返回：约 -1..1 的值。
#### `SimplexNoise::Noise3`（方法）

```cpp
float Noise3(float x, float y, float z) const noexcept
```

三维噪声。

- 参数 `x`：X 坐标。
- 参数 `y`：Y 坐标。
- 参数 `z`：Z 坐标。
- 返回：约 -1..1 的值。
#### `SimplexNoise::Fractal2`（方法）

```cpp
float Fractal2(float x, float y, Int32 octaves, float lacunarity = 2.0f, float gain = 0.5f) const noexcept
```

二维分形叠加。

- 参数 `x`：X 坐标。
- 参数 `y`：Y 坐标。
- 参数 `octaves`：层数（1..16，超出按边界截断）。
- 参数 `lacunarity`：每层频率倍数。
- 参数 `gain`：每层振幅倍数。
- 返回：约 -1..1 的值。
#### `SimplexNoise::Fractal3`（方法）

```cpp
float Fractal3(float x, float y, float z, Int32 octaves, float lacunarity = 2.0f, float gain = 0.5f) const noexcept
```

三维分形叠加。

- 参数 `x`：X 坐标。
- 参数 `y`：Y 坐标。
- 参数 `z`：Z 坐标。
- 参数 `octaves`：层数（1..16，超出按边界截断）。
- 参数 `lacunarity`：每层频率倍数。
- 参数 `gain`：每层振幅倍数。
- 返回：约 -1..1 的值。
## ASL/Algorithms/SingleNumber.h

#### `SingleNumber`（类型）

```cpp
class SingleNumber final {
```

唯一奇数次元素查找。

#### `SingleNumber::SingleNumber`（方法）

```cpp
SingleNumber()
```

静态类，禁止实例化。

#### `SingleNumber::Find`（方法）

```cpp
static bool Find(const UInt32* data, SizeType count, UInt32& result) noexcept
```

在其余元素成对出现的数组里找唯一元素。

- 参数 `data`：元素数组。
- 参数 `count`：元素个数（应为奇数）。
- 参数 `result`：输出唯一元素。
- 返回：参数合法且 count 为奇数返回 true。
## ASL/Algorithms/Sort.h

#### `InsertionSort`（方法）

```cpp
inline void InsertionSort(Iterator first, Iterator last, Compare compare)
```

插入排序：小区间最快，且对近乎有序输入是 O(n)

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MedianOfThree`（方法）

```cpp
inline Iterator MedianOfThree(Iterator first, Iterator middle, Iterator lastMinusOne, Compare compare)
```

三数取中：把 first / middle / last-1 的中位数放到 middle

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `middle`：其类型与用途由方法签名决定。
- 参数 `lastMinusOne`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortHeapRange`（方法）

```cpp
inline void SortHeapRange(Iterator first, Iterator last, Compare compare)
```

反复弹堆，把堆序转成完全有序

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HeapSortRange`（方法）

```cpp
inline void HeapSortRange(Iterator first, Iterator last, Compare compare)
```

堆排序：作为快速排序的兜底

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IntroSortRange`（方法）

```cpp
inline void IntroSortRange(Iterator first, Iterator last, Compare compare, int depthLimit)
```

内省排序：三路划分的快速排序 + 深度限制 基准通过**交换**放到 first，全程留在数组里（不 move 到局部变量再搬回）。 旧版本是 `pivot = move(*pivotPosition); swap(*pivotPosition, *first);`， 对 int 这类"move 就是 copy"的类型看不出问题，但对 std::string 这种 搬走就空的类型会让基准值只存在于局部变量里、最后被丢弃，导致数据损坏。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 参数 `depthLimit`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PdqInsertionThreshold`（字段）

```cpp
constexpr Pointer PdqInsertionThreshold = 24
```

小于等于它就改用插入排序

#### `PdqNintherThreshold`（字段）

```cpp
constexpr Pointer PdqNintherThreshold = 128
```

大于它才用九数取中（ninther）

#### `PdqPartialSortBudget`（字段）

```cpp
constexpr SizeType PdqPartialSortBudget = 8
```

"尝试插入排序收尾"允许的搬移次数，超了就交回快排

#### `SortThree`（方法）

```cpp
inline void SortThree(Iterator a, Iterator b, Iterator c, Compare compare)
```

把 a / b / c 三个位置上的元素排成 a <= b <= c（三次比较、最多两次交换）

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `c`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TryPartialInsertionSort`（方法）

```cpp
inline bool TryPartialInsertionSort(Iterator first, Iterator last, Compare compare)
```

试着用插入排序把区间排完；搬移次数超过预算就放弃。 放弃时必须把手里那个元素放回数组，否则它只剩在局部变量里， 区间就不再是原数据的一个排列了（参考实现这里是直接 return 的）。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PartitionRight`（方法）

```cpp
inline Iterator PartitionRight(Iterator first, Iterator last, Compare compare, bool& alreadyPartitioned)
```

以 *first 为基准二分区间：[first+1, pivot) 全部 < 基准，[pivot, last) 全部 >= 基准。 两个扫描都**不做边界检查**，靠两个天然哨兵： * 左扫描（找第一个 >= 基准）由 `*(last-1) >= 基准` 兜底（见 SelectPivotToFirst）； * 右扫描（找第一个 < 基准）由 `*first`（基准自己）兜底；左扫描只要动过一步， 它停下的位置就是"< 基准"的元素，天然成为右扫描的终止点。 只有左扫描一步没走时才需要显式的 `left < last` 保护。 于是每个元素每轮扫描只花 1 次比较，而不是"边界检查 + 比较"。 判据用 `a < 基准` / `!(a < 基准)`：等于基准的元素会被右扫描一路跳过， 因此"全相同"输入一次交换都不做就能判定 alreadyPartitioned （这是 pdqsort 对重复键接近 O(n) 的来源）。 基准全程留在数组里（只交换、不搬进局部变量），move-only 类型也安全。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 参数 `alreadyPartitioned`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SelectPivotToFirst`（方法）

```cpp
inline void SelectPivotToFirst(Iterator first, SizeType length, Compare compare)
```

把基准搬到 first。 大区间用 9 个**均匀分布**的取样点取中位。中位数是"真实存在元素的值"， 所以区间里至少有 4 个元素 >= 基准、4 个 <= 基准 —— 分区的左扫描 必然能在区间内停下，不需要额外哨兵，也不花钱做边界检查。 为什么不用参考实现的 ninther（三段各取三数、再取三个中位数）：ninther 的三个簇 都靠两端，遇到 organ-pipe（0,1,2,…,n/2,…,2,1,0）会一路取到接近最小值的基准， 分区极度不平衡。均匀取样在 organ-pipe 上落在 n/4 附近，不会退化。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BreakPatterns`（方法）

```cpp
inline void BreakPatterns(Iterator first, Iterator last)
```

伪随机扰动：打散 killer 序列（比如精心构造的"中位数永远最坏"的输入）。 只动中间几个位置，代价是常数级，且用固定种子的 splitmix64 保证可复现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PartitionEqual`（方法）

```cpp
inline void PartitionEqual(Iterator first, Iterator last, Compare compare, Iterator& equalBegin, Iterator& equalEnd)
```

三路划分：把区间按 *first 分成 <、==、> 三段。 返回后 [equalBegin, equalEnd) 全部等于基准、已经就位，两边需要继续排。

#### `PdqSortLoop`（方法）

```cpp
inline void PdqSortLoop(Iterator first, Iterator last, Compare compare, int badAllowed)
```

PDQsort 主循环：每层只递归较小的一侧，剩下的一侧用循环处理， 因此栈深度是 O(log n) 而不是 O(n)。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 参数 `badAllowed`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MaxInsertion`（字段）

```cpp
constexpr SizeType MaxInsertion = 20
```

Rust 的 MAX_INSERTION

#### `ShortestMedianOfMedians`（字段）

```cpp
constexpr SizeType ShortestMedianOfMedians = 50
```

进入 median-of-medians 取基准的最短长度（Rust 的 SHORTEST_MEDIAN_OF_MEDIANS）

#### `ShortestShifting`（字段）

```cpp
constexpr SizeType ShortestShifting = 50
```

"只挪几个逆序对"允许的最短长度（Rust 的 SHORTEST_SHIFTING）

#### `MaxSteps`（字段）

```cpp
constexpr int MaxSteps = 5
```

partial_insertion_sort 最多处理几个逆序对（Rust 的 MAX_STEPS）

#### `ShiftTail`（方法）

```cpp
inline void ShiftTail(Iterator first, SizeType length, Compare compare)
```

把末尾元素插回前面的有序段（前置段已有序） 这里就写标准插入，不玩"空洞 + 下标错位"的写法： 照着参考实现的 `while i >= 2 && tmp < v[i-2]` 直接搬过来， 长度 2 的段会走到"把 v[1] 写回 v[0]、原 v[0] 凭空消失"， 元素就这么被吞掉了（bench 的校验和发现的）。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShiftHead`（方法）

```cpp
inline void ShiftHead(Iterator first, SizeType length, Compare compare)
```

把开头元素插回后面的有序段（后置段已有序）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PartialInsertionSort`（方法）

```cpp
inline bool PartialInsertionSort(Iterator first, SizeType length, Compare compare)
```

试着只处理少数几个逆序对就收工；完全有序返回 true

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BreakPatterns`（方法）

```cpp
inline void BreakPatterns(Iterator first, SizeType length)
```

扰动：把中间三个位置和随机位置交换，打散 killer 序列。 用 Rust 的 xorshift32（种子就是长度，所以完全可复现）。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChoosePivot`（方法）

```cpp
inline void ChoosePivot(Iterator first, SizeType length, Compare compare, SizeType& pivotIndex, bool& likelySorted)
```

取基准：返回下标与"是否可能已经有序"。 length >= 50 时取三处（1/4、1/2、3/4）各自"相邻三数"的中位数， 再对这三个中位数取中位数——比单点 ninther 稳，也比 9 点均分便宜。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `compare`：其类型与用途由方法签名决定。
- 参数 `pivotIndex`：其类型与用途由方法签名决定。
- 参数 `likelySorted`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PartitionEqual`（方法）

```cpp
inline SizeType PartitionEqual(Iterator first, SizeType length, SizeType pivotIndex, Compare compare)
```

[0, result) 全部等于基准，返回等值区长度。 基准 = *(first + pivotIndex)，结束时它落在等值区最右端。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `pivotIndex`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PartitionWith`（方法）

```cpp
inline SizeType PartitionWith(Iterator first, SizeType length, Compare compare, bool& wasPartitioned, PivotAccessor pivotOf)
```

分区（基准已经搬到 0 号位）。 [0, mid) < 基准，[mid] == 基准，(mid, length) >= 基准。 pivotOf() 给出基准的引用——可拷贝类型传副本，比较走寄存器。

#### `Partition`（方法）

```cpp
inline SizeType Partition(Iterator first, SizeType length, SizeType pivotIndex, Compare compare, bool& wasPartitioned)
```

执行 `Partition` 定义的操作；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `pivotIndex`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 参数 `wasPartitioned`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Recurse`（方法）

```cpp
inline void Recurse(Iterator first, SizeType length, Compare compare, const typename std::iterator_traits<Iterator>::value_type* pred, int limit)
```

主递归（Rust 的 recurse）：只递归较短一侧，长的一侧继续循环

#### `SortRange`（方法）

```cpp
inline void SortRange(Iterator first, SizeType length, Compare compare)
```

按实现定义的顺序重排当前对象的内容。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimMinMerge`（字段）

```cpp
constexpr SizeType TimMinMerge = 32
```

自然段短于它时用二分插入排序补齐（与 CPython / Java 一致）

#### `TimMaxRuns`（字段）

```cpp
constexpr SizeType TimMaxRuns = 128
```

归并栈的最大深度：段长至少翻倍增长，log2(2^64 / 32) + 2 也远小于它

#### `TimMinRunLength`（方法）

```cpp
inline SizeType TimMinRunLength(SizeType length) noexcept
```

计算本次的 minRun，让段数接近 2 的幂（归并树更均衡）

- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimCountRunAndMakeAscending`（方法）

```cpp
inline SizeType TimCountRunAndMakeAscending(Iterator first, SizeType length, Compare compare)
```

找出一段自然有序段：严格递减的就地反转（相等元素不反转，才能保持稳定）。 返回段长，至少为 1。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimBinarySort`（方法）

```cpp
inline void TimBinarySort(Iterator first, SizeType length, SizeType start, Compare compare)
```

二分插入排序：[0, start) 已有序，把 [start, length) 逐个插进去。 用 upper_bound 语义定位，相等时插在后面 —— 这是 TimSort 稳定性的前提。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `start`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimGallopLeft`（方法）

```cpp
inline SizeType TimGallopLeft(const ValueType& key, Iterator base, SizeType length, SizeType hint, Compare compare)
```

galloping 搜索：在 [0, length) 里找 key 的最左插入点（第一个 !(a[i] < key)）， 从 hint 出发先指数扩张再二分。compare(a, b) 为 true 表示 a < b。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `base`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `hint`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimGallopRight`（方法）

```cpp
inline SizeType TimGallopRight(const ValueType& key, Iterator base, SizeType length, SizeType hint, Compare compare)
```

galloping 搜索：在 [0, length) 里找 key 的最右插入点（第一个 key < a[i]）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `base`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `hint`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimMergeLo`（方法）

```cpp
inline void TimMergeLo(Iterator base1, SizeType len1, Iterator base2, SizeType len2, ValueType* temp, Compare compare)
```

正向归并：左段搬进临时区，右段留在原地（要求 len1 <= len2） 这里刻意**不做**“连取 N 次就切 galloping”的那套自适应逻辑： 内层循环每元素要额外维护两个连击计数，实测在 1M 随机数据上把归并拖慢 将近一倍，而重复键多的时候收益抵不过这笔开销。边界上的 gallop （TimMergeAt 里的 cut1 / cut2）已经能吃掉“整段都能跳过”的大头。

#### `TimMergeHi`（方法）

```cpp
inline void TimMergeHi(Iterator base1, SizeType len1, Iterator base2, SizeType len2, ValueType* temp, Compare compare)
```

反向归并：右段搬进临时区，从后往前填（要求 len2 <= len1）

#### `TimMergeAt`（方法）

```cpp
inline void TimMergeAt(Iterator* bases, SizeType* lengths, SizeType& runCount, SizeType index, ValueType* temp, Compare compare)
```

合并第 index 与 index+1 两段：先用 gallop 把不可能越界的部分剔除， 再按长短选择正向/反向归并。

#### `TimSortRange`（方法）

```cpp
inline void TimSortRange(Iterator first, SizeType length, Compare compare, ValueType* temp)
```

TimSort 主体。temp 至少要能放 length/2 + 1 个元素。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `compare`：其类型与用途由方法签名决定。
- 参数 `temp`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MergeSortRange`（方法）

```cpp
inline void MergeSortRange(Iterator first, SizeType length, ValueType* buffer, Compare compare)
```

旧实现：自底向上归并，额外空间 n/2

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `buffer`：目标缓冲区。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sorting`（类型）

```cpp
class Sorting {
```

类型 `Sorting`：职责与用法见下列公开成员。

#### `Sorting::Sort`（方法）

```cpp
static void Sort(Iterator first, Iterator last, Compare compare = Compare())
```

通用排序（不稳定） 默认 PDQsort（pattern-defeating quicksort）；定义 ASL_SORT_USE_INTROSORT=1 可以退回旧的内省排序，定义 ASL_SORT_USE_RUST_PDQ=1 则改用 Rust 参考形式。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sorting::StableSort`（方法）

```cpp
static void StableSort(Iterator first, Iterator last, Compare compare = Compare())
```

稳定排序 默认 TimSort；定义 ASL_SORT_USE_MERGE_SORT=1 可以退回旧的自底向上归并。 第三个模板参数是临时缓冲的分配器，默认 Memory::DefaultAllocator<ValueType>。 分配器是**编译期**参数，要换就得显式写出来（和容器一致，不传对象）： StableSort<int*, ASL::Less<int>, ArenaAllocator<int>>(v.Begin(), v.End());

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sorting::PartialSort`（方法）

```cpp
static void PartialSort(Iterator first, Iterator middle, Iterator last, Compare compare = Compare())
```

部分排序：保证 [first, middle) 是整个区间中最小的若干个（内部已排序）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `middle`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sorting::NthElement`（方法）

```cpp
static void NthElement(Iterator first, Iterator nth, Iterator last, Compare compare = Compare())
```

把第 n 小（0 基）的元素放到第 n 个位置，且前面的都不大于它

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `nth`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Algorithms/SortedInsertPosition.h

#### `SortedInsertPosition`（类型）

```cpp
class SortedInsertPosition final {
```

有序数组插入位置工具。

#### `SortedInsertPosition::SortedInsertPosition`（方法）

```cpp
SortedInsertPosition()
```

静态类，禁止实例化。

#### `SortedInsertPosition::Find`（方法）

```cpp
static SizeType Find(const Int32* data, SizeType count, Int32 value)
```

在升序数组中二分查找第一个大于等于给定值的位置。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `value`：待插入值。
- 返回：插入下标，范围为 [0, count]。
## ASL/Algorithms/Sorting.h

#### `RadixSortLsd`（类型）

```cpp
class RadixSortLsd final {
```

LSD 基数排序。

#### `RadixSortLsd::RadixSortLsd`（方法）

```cpp
RadixSortLsd()
```

构造 `RadixSortLsd`：按参数初始化实例。

#### `RadixSortLsd::Sort`（方法）

```cpp
static void Sort(Int64* values, SizeType count) noexcept
```

原地排序。

- 参数 `values`：整数序列。
- 参数 `count`：元素数。
#### `RadixSorting`（类型）

```cpp
class RadixSorting final {
```

LSD 基数排序（整数键）。

#### `RadixSorting::RadixSorting`（方法）

```cpp
RadixSorting()
```

构造 `RadixSorting`：按参数初始化实例。

#### `RadixSorting::Sort`（方法）

```cpp
static void Sort(Iterator first, Iterator last)
```

升序排序整数区间。

- 参数 `first`：起始迭代器（随机访问）。
- 参数 `last`：结束迭代器。
#### `AdaptiveHeapSort`（类型）

```cpp
class AdaptiveHeapSort final {
```

自适应堆排序。

#### `AdaptiveHeapSort::AdaptiveHeapSort`（方法）

```cpp
AdaptiveHeapSort()
```

构造 `AdaptiveHeapSort`：按参数初始化实例。

#### `AdaptiveHeapSort::Sort`（方法）

```cpp
static void Sort(Int64* values, SizeType count) noexcept
```

排序。

- 参数 `values`：序列。
- 参数 `count`：元素数。
#### `TimSortLite`（类型）

```cpp
class TimSortLite final {
```

TimSort 简化版。

#### `TimSortLite::TimSortLite`（方法）

```cpp
TimSortLite()
```

构造 `TimSortLite`：按参数初始化实例。

#### `TimSortLite::Sort`（方法）

```cpp
static void Sort(Int64* values, SizeType count)
```

排序。

- 参数 `values`：序列。
- 参数 `count`：元素数。
#### `IntroSortLite`（类型）

```cpp
class IntroSortLite final {
```

Introsort 简化版。

#### `IntroSortLite::IntroSortLite`（方法）

```cpp
IntroSortLite()
```

构造 `IntroSortLite`：按参数初始化实例。

#### `IntroSortLite::Sort`（方法）

```cpp
static void Sort(Int64* values, SizeType count) noexcept
```

排序。

- 参数 `values`：序列。
- 参数 `count`：元素数。
#### `LinearSorts`（类型）

```cpp
class LinearSorts final {
```

非比较排序。

#### `LinearSorts::LinearSorts`（方法）

```cpp
LinearSorts()
```

构造 `LinearSorts`：按参数初始化实例。

#### `LinearSorts::CountingSort`（方法）

```cpp
static bool CountingSort(const Int32* values, SizeType count, Int32* output, Int32 minimum, Int32 maximum)
```

稳定计数排序。

- 参数 `values`：输入数组。
- 参数 `count`：元素数。
- 参数 `output`：输出数组（容量 >= count）。
- 参数 `minimum`：值域下界（含）。
- 参数 `maximum`：值域上界（含）。
- 返回：参数合法返回 true。
#### `LinearSorts::BucketSort`（方法）

```cpp
static bool BucketSort(const Int32* values, SizeType count, Int32* output, SizeType bucketCount)
```

桶排序（桶内用 std::sort）。

- 参数 `values`：输入数组。
- 参数 `count`：元素数。
- 参数 `output`：输出数组（容量 >= count）。
- 参数 `bucketCount`：桶数（>= 1）。
- 返回：参数合法返回 true。
## ASL/Algorithms/SpaceFilling.h

#### `GrayCode`（类型）

```cpp
class GrayCode final {
```

格雷码编解码，无状态工具类。

#### `GrayCode::GrayCode`（方法）

```cpp
GrayCode()
```

构造 `GrayCode`：按参数初始化实例。

#### `GrayCode::Encode`（方法）

```cpp
static UInt32 Encode(UInt32 value) noexcept
```

二进制编码为格雷码。

- 参数 `value`：二进制值。
- 返回：格雷码。
#### `GrayCode::Decode`（方法）

```cpp
static UInt32 Decode(UInt32 gray) noexcept
```

格雷码解码为二进制。

- 参数 `gray`：格雷码。
- 返回：二进制值。
#### `GrayCode::HammingDistance`（方法）

```cpp
static UInt32 HammingDistance(UInt32 a, UInt32 b) noexcept
```

统计两值海明距离（用于相邻性断言）。

- 参数 `a`：值 a。
- 参数 `b`：值 b。
- 返回：不同位数。
#### `ZOrderMorton`（类型）

```cpp
class ZOrderMorton final {
```

Morton 码（Z-order）编解码，无状态工具类。

#### `ZOrderMorton::ZOrderMorton`（方法）

```cpp
ZOrderMorton()
```

构造 `ZOrderMorton`：按参数初始化实例。

#### `ZOrderMorton::Encode`（方法）

```cpp
static UInt64 Encode(UInt32 x, UInt32 y) noexcept
```

把二维坐标编码成 Morton 码。

- 参数 `x`：横坐标。
- 参数 `y`：纵坐标。
- 返回：64 位 Morton 码。
#### `ZOrderMorton::Decode`（方法）

```cpp
static void Decode(UInt64 code, UInt32& x, UInt32& y) noexcept
```

把 Morton 码解码成二维坐标。

- 参数 `code`：Morton 码。
- 参数 `x`：输出横坐标。
- 参数 `y`：输出纵坐标。
#### `MortonCode`（类型）

```cpp
class MortonCode final {
```

Morton（Z 序）编解码器。

#### `MortonCode::MortonCode`（方法）

```cpp
MortonCode()
```

构造 `MortonCode`：按参数初始化实例。

#### `MortonCode::Encode2`（方法）

```cpp
static UInt64 Encode2(UInt32 x, UInt32 y) noexcept
```

2D 编码。

- 参数 `x`：x 坐标（低 16 位）。
- 参数 `y`：y 坐标（低 16 位）。
- 返回：32 位 Morton 码。
#### `MortonCode::Decode2X`（方法）

```cpp
static UInt32 Decode2X(UInt64 code) noexcept
```

解出 2D 的 x。

- 参数 `code`：Morton 码。
- 返回：x 坐标。
#### `MortonCode::Decode2Y`（方法）

```cpp
static UInt32 Decode2Y(UInt64 code) noexcept
```

解出 2D 的 y。

- 参数 `code`：Morton 码。
- 返回：y 坐标。
#### `MortonCode::Encode3`（方法）

```cpp
static UInt64 Encode3(UInt32 x, UInt32 y, UInt32 z) noexcept
```

3D 编码。

- 参数 `x`：x 坐标。
- 参数 `y`：y 坐标。
- 参数 `z`：z 坐标。
- 返回：48 位 Morton 码。
#### `HilbertCurve`（类型）

```cpp
class HilbertCurve final {
```

希尔伯特曲线编解码，无状态工具类。

#### `HilbertCurve::HilbertCurve`（方法）

```cpp
HilbertCurve()
```

构造 `HilbertCurve`：按参数初始化实例。

#### `HilbertCurve::Encode`（方法）

```cpp
static UInt64 Encode(UInt32 x, UInt32 y, UInt32 order) noexcept
```

把坐标编码成希尔伯特曲线距离。

- 参数 `x`：横坐标（0..2^order-1）。
- 参数 `y`：纵坐标（0..2^order-1）。
- 参数 `order`：阶数（0..31）。
- 返回：曲线距离 d。
#### `HilbertCurve::Decode`（方法）

```cpp
static void Decode(UInt64 d, UInt32 order, UInt32& x, UInt32& y) noexcept
```

把曲线距离解码成坐标。

- 参数 `d`：曲线距离。
- 参数 `order`：阶数（0..31）。
- 参数 `x`：输出横坐标。
- 参数 `y`：输出纵坐标。
## ASL/Algorithms/SpatialIndex.h

#### `IsFinite`（方法）

```cpp
inline bool IsFinite(Float64 value) noexcept
```

判断坐标是否可参与空间比较（排除 NaN 与正负无穷）。

- 参数 `value`：待检查的坐标分量。
- 返回：有限数值返回 true，NaN 或正负无穷返回 false。
#### `Midpoint`（方法）

```cpp
inline Float64 Midpoint(Float64 low, Float64 high) noexcept
```

安全中点：直接相加会溢出时改用折半求和。

- 参数 `low`：区间下界。
- 参数 `high`：区间上界。
- 返回：近似中点；两个入参均为有限值时结果有限。
#### `SpatialQueryStats`（类型）

```cpp
struct SpatialQueryStats final {
```

一次空间查询的开销计数器，用来判断索引是否真的在剪枝。

- 说明：三个索引对两个计数器的定义保持一致：`NodesVisited` 统计「包围盒 参与过剪枝判定」的索引节点个数（被整体剪掉的子树不再计入其内部节点）； `PointsCompared` 统计真正算过距离或做过区域包含判定的数据元素个数，例如 R 树里是叶子条目数、四叉树里是叶子中的点数。 对 n 个点的最近邻查询，正常工作的 k-d 树应给出 O(log n) 量级的 NodesVisited；若它与 n 同阶，说明结构已退化成线性扫描。
#### `SpatialQueryStats::NodesVisited`（字段）

```cpp
Int64 NodesVisited
```

被访问（其包围盒参与过剪枝判定）的索引节点个数。

#### `SpatialQueryStats::PointsCompared`（字段）

```cpp
Int64 PointsCompared
```

真正参与比较的数据点或叶子条目个数。

#### `SpatialQueryStats::Reset`（方法）

```cpp
void Reset() noexcept
```

把两个计数器清零，便于复用同一个统计对象。

#### `SpatialQueryStats::Accumulate`（方法）

```cpp
void Accumulate(const SpatialQueryStats& other) noexcept
```

累加另一个统计对象（多个子查询合并统计时使用）。

- 参数 `other`：被累加的统计对象。
#### `BoundingBox`（类型）

```cpp
struct BoundingBox final {
```

轴对齐包围盒（AABB）：闭区域 [MinX, MaxX] × [MinY, MaxY]。

- 说明：四个分量全部有限且 MinX 不大于 MaxX、MinY 不大于 MaxY 时称为「非空盒」。反序的盒子（Min 大于 Max）在语义上是空盒：Contains 返回 false、 Intersects 返回 false、Area 返回 0、SquaredDistanceTo 返回正无穷。面积为 0 的退化盒（水平/垂直线段或单点）是合法输入，查询按**闭集**语义 处理 —— 落在边界上的点算作包含，相接的两个盒子算作相交。
#### `BoundingBox::MinX`（字段）

```cpp
Float64 MinX = 0.0
```

左边界（X 最小值）。

#### `BoundingBox::MinY`（字段）

```cpp
Float64 MinY = 0.0
```

下边界（Y 最小值）。

#### `BoundingBox::MaxX`（字段）

```cpp
Float64 MaxX = 0.0
```

右边界（X 最大值）。

#### `BoundingBox::MaxY`（字段）

```cpp
Float64 MaxY = 0.0
```

上边界（Y 最大值）。

#### `BoundingBox::Empty`（方法）

```cpp
static BoundingBox Empty() noexcept
```

构造「规范化」空盒（MinX/MinY 为 +inf，MaxX/MaxY 为 -inf）。

- 返回：与任意点做 Include 之后恰好等于该点本身的空盒。
#### `BoundingBox::FromCenter`（方法）

```cpp
static BoundingBox FromCenter(Float64 centerX, Float64 centerY, Float64 halfWidth, Float64 halfHeight) noexcept
```

由中心点与半宽半高构造包围盒。

- 参数 `centerX`：中心横坐标。
- 参数 `centerY`：中心纵坐标。
- 参数 `halfWidth`：横向半宽，负值按绝对值处理。
- 参数 `halfHeight`：纵向半高，负值按绝对值处理。
- 返回：以该点为中心、边长为两倍半宽半高的包围盒。
#### `BoundingBox::Union`（方法）

```cpp
static BoundingBox Union(const BoundingBox& first, const BoundingBox& second) noexcept
```

逐分量取并集（最小外接矩形）。

- 参数 `first`：第一个包围盒。
- 参数 `second`：第二个包围盒。
- 返回：同时覆盖两个入参的最小包围盒。
- 说明：入参为空盒时结果等于另一个入参；两个都是空盒时结果仍是空盒。
#### `BoundingBox::Width`（方法）

```cpp
Float64 Width() const noexcept
```

横向跨度（MaxX 减 MinX）。

- 返回：宽度；空盒返回负值。
#### `BoundingBox::Height`（方法）

```cpp
Float64 Height() const noexcept
```

纵向跨度（MaxY 减 MinY）。

- 返回：高度；空盒返回负值。
#### `BoundingBox::CenterX`（方法）

```cpp
Float64 CenterX() const noexcept
```

中心点横坐标。

- 返回：MinX 与 MaxX 的中点（大坐标下不会溢出）。
#### `BoundingBox::CenterY`（方法）

```cpp
Float64 CenterY() const noexcept
```

中心点纵坐标。

- 返回：MinY 与 MaxY 的中点（大坐标下不会溢出）。
#### `BoundingBox::IsFinite`（方法）

```cpp
bool IsFinite() const noexcept
```

判断四个分量是否全为有限值。

- 返回：不含 NaN 与正负无穷时返回 true。
#### `BoundingBox::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断是否是反序（空）盒。

- 返回：MinX 大于 MaxX 或 MinY 大于 MaxY 时返回 true。
#### `BoundingBox::Contains`（方法）

```cpp
bool Contains(Float64 x, Float64 y) const noexcept
```

判断点是否落在闭盒内（边界算包含）。

- 参数 `x`：点的横坐标。
- 参数 `y`：点的纵坐标。
- 返回：点在盒内（含边界）返回 true；空盒恒返回 false。
- 说明：坐标为 NaN 时全部比较为 false，因此返回 false，行为确定。
#### `BoundingBox::Contains`（方法）

```cpp
bool Contains(const BoundingBox& other) const noexcept
```

判断另一个包围盒是否被本盒完全包含。

- 参数 `other`：被检查的包围盒。
- 返回：other 完全落在本盒内（含边界）返回 true。
- 说明：空盒被任何盒子包含（含空盒本身），即 other 为空时恒返回 true。
#### `BoundingBox::Intersects`（方法）

```cpp
bool Intersects(const BoundingBox& other) const noexcept
```

判断两个闭盒是否有公共部分（仅边界相接也算相交）。

- 参数 `other`：另一个包围盒。
- 返回：存在公共点返回 true；任一为空盒返回 false。
#### `BoundingBox::SquaredDistanceTo`（方法）

```cpp
Float64 SquaredDistanceTo(Float64 x, Float64 y) const noexcept
```

计算点到本盒的最短平方距离（点在盒内时为 0）。

- 参数 `x`：点的横坐标。
- 参数 `y`：点的纵坐标。
- 返回：平方距离；空盒返回正无穷。
- 说明：只有减乘运算、不做开方，可直接当作剪枝下界使用。
#### `BoundingBox::Area`（方法）

```cpp
Float64 Area() const noexcept
```

计算盒的面积（宽乘高）。

- 返回：面积；空盒或退化盒返回 0。
#### `BoundingBox::Expand`（方法）

```cpp
void Expand(float margin)
```

按给定边距向四周扩张（负值收缩）。

- 参数 `margin`：外扩边距；NaN 或无穷时不做任何修改。
- 说明：收缩过度会产生空盒而不是报错；对空盒调用不产生任何效果。
#### `BoundingBox::Include`（方法）

```cpp
void Include(Float64 x, Float64 y) noexcept
```

把一个点并入本盒（就地扩张）。

- 参数 `x`：点的横坐标。
- 参数 `y`：点的纵坐标。
- 说明：坐标含 NaN/无穷时不并入，行为确定；对空盒调用后恰好等于该点本身。
#### `BoundingBox::Include`（方法）

```cpp
void Include(const BoundingBox& other) noexcept
```

把另一个包围盒并入本盒（就地扩张）。

- 参数 `other`：被并入的包围盒。
- 说明：other 为空盒时本盒保持不变，因此可以在循环里安全累加。
#### `KdTree`（类型）

```cpp
class KdTree final {
```

二维 k-d 树：中位数分裂，支持最近邻、k 近邻、半径与矩形查询。

- 说明：构建是经典的「每层取当前区间中位数 + nth_element 原地划分」：每层对全部 区间做一次 O(长度) 的扫描与划分，共 O(log n) 层，因此总代价 O(n log n)，不会出现「每层重新排序」的 O(n log²n)。分裂轴取当前区间包围盒较长的一边（相等时取 X 轴），并列时再按 (另一轴, 载荷下标) 决定顺序，因此同一输入必然生成同一棵树，查询结果顺序也是确定的。每个节点缓存子树包围盒，查询据此剪枝。点不重复存储：每个点恰好属于一个节点（存其载荷下标）。
#### `KdTree::KdTree`（方法）

```cpp
KdTree() noexcept
```

构造空树（尚未装载任何点）。

#### `KdTree::Build`（方法）

```cpp
void Build(const Collections::List<Mathematics::Point2<Float64>>& points)
```

清空并重新构建索引；输入中非有限的点会被丢弃。

- 参数 `points`：待索引的点集，载荷下标即元素在该 List 中的下标。
- 说明：复杂度 O(n log n)。坐标含 NaN 或正负无穷的点不进入索引，其下标也不会出现在任何查询结果里；重复点、共线点无需特殊处理。 构建使用递归，深度为 O(log n)，n 到 1e7 量级也不会栈溢出。
#### `KdTree::NearestNeighbor`（方法）

```cpp
Int32 NearestNeighbor(Float64 x, Float64 y, Float64& outDistanceSquared) const
```

最近邻查询。

- 参数 `x`：查询点横坐标。
- 参数 `y`：查询点纵坐标。
- 参数 `outDistanceSquared`：输出：最近点的平方距离；无结果时置为正无穷。
- 返回：最近点的载荷下标；空树或查询点含 NaN/无穷时返回 -1。
- 说明：距离并列时取载荷下标较小者，因此结果与遍历顺序无关。
#### `KdTree::NearestNeighbor`（方法）

```cpp
Int32 NearestNeighbor(Float64 x, Float64 y, Float64& outDistanceSquared, SpatialQueryStats& stats) const
```

带开销统计的最近邻查询。

- 参数 `x`：查询点横坐标。
- 参数 `y`：查询点纵坐标。
- 参数 `outDistanceSquared`：输出：最近点的平方距离；无结果时置为正无穷。
- 参数 `stats`：输出：本次查询访问的节点数与比较的点数。
- 返回：最近点的载荷下标；空树或查询点含 NaN/无穷时返回 -1。
#### `KdTree::KNearestNeighbors`（方法）

```cpp
Collections::List<Int32> KNearestNeighbors(Float64 x, Float64 y, Int32 count) const
```

k 近邻查询。

- 参数 `x`：查询点横坐标。
- 参数 `y`：查询点纵坐标。
- 参数 `count`：想要返回的个数；小于等于 0 时返回空列表。
- 返回：按平方距离升序排列的载荷下标；点数不足时返回全部点。
- 说明：距离并列时按载荷下标升序，顺序完全确定。
#### `KdTree::KNearestNeighbors`（方法）

```cpp
Collections::List<Int32> KNearestNeighbors(Float64 x, Float64 y, Int32 count, SpatialQueryStats& stats) const
```

带开销统计的 k 近邻查询。

- 参数 `x`：查询点横坐标。
- 参数 `y`：查询点纵坐标。
- 参数 `count`：想要返回的个数；小于等于 0 时返回空列表。
- 参数 `stats`：输出：本次查询访问的节点数与比较的点数。
- 返回：按平方距离升序排列的载荷下标；空树或查询点非法时返回空列表。
#### `KdTree::RadiusSearch`（方法）

```cpp
Collections::List<Int32> RadiusSearch(Float64 x, Float64 y, Float64 radius) const
```

半径查询（闭圆盘，距离等于半径算命中）。

- 参数 `x`：圆心横坐标。
- 参数 `y`：圆心纵坐标。
- 参数 `radius`：半径；为负或为 NaN 时返回空列表。
- 返回：圆盘内全部点的载荷下标，按树的前序遍历顺序排列。
- 说明：顺序取决于树结构，对同一输入与同一查询完全确定，但没有按距离排序。
#### `KdTree::RadiusSearch`（方法）

```cpp
Collections::List<Int32> RadiusSearch(Float64 x, Float64 y, Float64 radius, SpatialQueryStats& stats) const
```

带开销统计的半径查询。

- 参数 `x`：圆心横坐标。
- 参数 `y`：圆心纵坐标。
- 参数 `radius`：半径；为负或为 NaN 时返回空列表。
- 参数 `stats`：输出：本次查询访问的节点数与比较的点数。
- 返回：圆盘内全部点的载荷下标；顺序确定但未按距离排序。
#### `KdTree::RangeSearch`（方法）

```cpp
Collections::List<Int32> RangeSearch(const BoundingBox& box) const
```

矩形区域查询（闭区域，边界上的点算命中）。

- 参数 `box`：查询包围盒；为空盒或含 NaN/无穷时返回空列表。
- 返回：落在盒内的全部点的载荷下标，按树的前序遍历顺序排列。
#### `KdTree::RangeSearch`（方法）

```cpp
Collections::List<Int32> RangeSearch(const BoundingBox& box, SpatialQueryStats& stats) const
```

带开销统计的矩形区域查询。

- 参数 `box`：查询包围盒；为空盒或含 NaN/无穷时返回空列表。
- 参数 `stats`：输出：本次查询访问的节点数与比较的点数。
- 返回：落在盒内的全部点的载荷下标；顺序确定但未排序。
#### `KdTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已索引的点数（不含 Build 时因非有限坐标被丢弃的点）。

- 返回：点个数。
#### `KdTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断索引是否为空。

- 返回：没有任何已索引点时返回 true。
#### `KdTree::Bounds`（方法）

```cpp
BoundingBox Bounds() const noexcept
```

整棵树的最小外接矩形。

- 返回：覆盖全部已索引点的包围盒；空树返回 BoundingBox::Empty()。
#### `KdTree::Clear`（方法）

```cpp
void Clear() noexcept
```

释放索引内容并回到空树状态（保留已分配的容量）。

#### `RTree`（类型）

```cpp
class RTree final {
```

R 树：包围盒集合的重叠查询，Build 使用 STR（Sort-Tile-Recursive）批量装载。

- 说明：装载：`Build` 采用 STR —— 先按包围盒中心 X 排序、切成 S 个竖直薄片（S 为分组数目的上取整平方根），每片内再按中心 Y 排序，然后按 MaxEntriesPerNode 顺序分组；上层对子节点包围盒的中心重复同样过程，直到只剩一个根节点。总代价 O(n log n)，节点填充率通常优于逐个插入。 分裂：节点溢出时执行 Guttman 的**二次分裂** —— 先选出「死区面积最大」的一对条目作种子，再反复挑出「两组扩张面积差最大」的条目分给扩张较小的一 组，并强制满足 MinEntriesPerNode 的最小填充。批量装载不会产生溢出节点，所以二次分裂由 `Insert`（STR 之外额外提供的增量插入）触发，沿父链向上传播，必要时长高根节点。 查询自顶向下剪枝：与查询盒不相交的子树整体跳过，所以 `SpatialQueryStats::NodesVisited` 远小于节点总数。
#### `RTree::RTree`（方法）

```cpp
RTree() noexcept
```

构造空树，使用默认容量 16 与默认最小填充 8。

#### `RTree::RTree`（方法）

```cpp
RTree(Int32 maxEntriesPerNode, Int32 minEntriesPerNode) noexcept
```

构造空树并指定节点容量与最小填充。

- 参数 `maxEntriesPerNode`：每个节点最多容纳的条目数，小于 2 时按 2 处理。
- 参数 `minEntriesPerNode`：每个节点至少容纳的条目数，会被夹到 [1, 容量/2]。
#### `RTree::Configure`（方法）

```cpp
void Configure(Int32 maxEntriesPerNode, Int32 minEntriesPerNode) noexcept
```

设置节点容量与最小填充，自下一次 Build 或 Insert 起生效。

- 参数 `maxEntriesPerNode`：每个节点最多容纳的条目数，小于 2 时按 2 处理。
- 参数 `minEntriesPerNode`：每个节点至少容纳的条目数，会被夹到 [1, 容量/2]。
#### `RTree::MaxEntriesPerNode`（方法）

```cpp
Int32 MaxEntriesPerNode() const noexcept
```

当前配置的节点容量。

- 返回：每个节点最多容纳的条目数。
#### `RTree::MinEntriesPerNode`（方法）

```cpp
Int32 MinEntriesPerNode() const noexcept
```

当前配置的最小填充。

- 返回：每个节点至少容纳的条目数。
#### `RTree::Build`（方法）

```cpp
void Build(const Collections::List<BoundingBox>& boxes)
```

用 STR 批量装载重建整棵树；非法包围盒会被丢弃。

- 参数 `boxes`：待索引的包围盒列表；返回的载荷是条目在**过滤后**条目数组中的下标（合法盒按其原顺序排列）。
- 说明：复杂度 O(n log n)。含 NaN/无穷的分量与反序（Min 大于 Max）的盒子会被跳过，其下标永远不会出现在查询结果里；面积为 0 的退化盒是合法输入。由于采用顺序切块，最后一个节点可能只有 1 个条目（低于最小填充），这不影响查询正确性。
#### `RTree::Insert`（方法）

```cpp
bool Insert(const BoundingBox& box)
```

增量插入一个包围盒（STR 之外的扩展路径，触发二次分裂）。

- 参数 `box`：待插入的包围盒；含 NaN/无穷或反序时被拒绝。
- 返回：插入成功返回 true；包围盒非法返回 false 且不改变树。
- 说明：期望代价 O(log n) 的叶子选择加上 O(容量²) 的分裂运算。可与 Build 混用： Build 之后继续 Insert 会在需要时逐层分裂并长高根节点。批量建库仍推荐 Build，插入路径主要用于在线追加。
#### `RTree::Search`（方法）

```cpp
Collections::List<Int32> Search(const BoundingBox& query) const
```

矩形重叠查询（闭区域，仅边界相接也算命中）。

- 参数 `query`：查询包围盒；为空盒或含 NaN/无穷时返回空列表。
- 返回：与查询盒相交的条目载荷下标，按树的前序遍历顺序排列。
#### `RTree::Search`（方法）

```cpp
Collections::List<Int32> Search(const BoundingBox& query, SpatialQueryStats& stats) const
```

带开销统计的矩形重叠查询。

- 参数 `query`：查询包围盒；为空盒或含 NaN/无穷时返回空列表。
- 参数 `stats`：输出：本次查询访问的节点数与比较的叶子条目数。
- 返回：与查询盒相交的条目载荷下标；顺序确定但未排序。
#### `RTree::SearchPoint`（方法）

```cpp
Collections::List<Int32> SearchPoint(Float64 x, Float64 y) const
```

点查询：返回所有包含该点的包围盒。

- 参数 `x`：查询点横坐标。
- 参数 `y`：查询点纵坐标。
- 返回：包含该点的条目载荷下标；坐标含 NaN/无穷时返回空列表。
#### `RTree::SearchPoint`（方法）

```cpp
Collections::List<Int32> SearchPoint(Float64 x, Float64 y, SpatialQueryStats& stats) const
```

带开销统计的点查询。

- 参数 `x`：查询点横坐标。
- 参数 `y`：查询点纵坐标。
- 参数 `stats`：输出：本次查询访问的节点数与比较的叶子条目数。
- 返回：包含该点的条目载荷下标；顺序确定但未排序。
#### `RTree::Depth`（方法）

```cpp
Int32 Depth() const noexcept
```

树的深度（根所在层号）。

- 返回：空树或只有一个叶子根时返回 0，向上每长高一层加 1。
#### `RTree::NodeCount`（方法）

```cpp
Int32 NodeCount() const noexcept
```

节点总数（叶子与内部节点之和）。

- 返回：节点个数；空树为 0。
#### `RTree::RootBounds`（方法）

```cpp
BoundingBox RootBounds() const noexcept
```

根节点的最小外接矩形。

- 返回：覆盖全部条目的包围盒；空树返回 BoundingBox::Empty()。
#### `RTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已索引的条目个数（不含 Build 时被丢弃的非法包围盒）。

- 返回：条目个数。
#### `RTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断索引是否为空。

- 返回：没有任何条目时返回 true。
#### `RTree::Clear`（方法）

```cpp
void Clear() noexcept
```

清空索引并回到空树状态（保留容量配置）。

#### `Quadtree`（类型）

```cpp
class Quadtree final {
```

指针式四叉树：把固定范围内的点云按容量递归细分，支持矩形与圆形查询。

- 说明：分裂：叶子的点数超过 `capacity` 且层号小于 `maxDepth` 时拆成四个象限子节点，并把原点下推到所属象限（下推会继续触发必要的分裂）。 **深度耗尽策略**：到达 maxDepth 的叶子不再细分，成为「溢出桶」—— 新点仍被保存（数据不丢），但 `Insert` 返回 false，该叶子的查询退化为 线性扫描。`OverflowCount` 报告这类叶子中**全部**点的个数（含下推到该叶子后才超容的点），是「有多少点只能靠线性扫描找到」的度量。 点必须落在构造时给定的范围内：范围外的点与非有限坐标的点被直接拒绝、不存储，`Insert` 返回 false 且 `Count` 不变。 退化范围（零宽或零高）是合法的：所有点共享同一条下沉路径，深度上限照常生效，不会无限递归。
#### `Quadtree::Quadtree`（方法）

```cpp
explicit Quadtree(const BoundingBox& bounds, Int32 capacity = 8, Int32 maxDepth = 12)
```

构造四叉树并指定覆盖范围、叶子容量与最大深度。

- 参数 `bounds`：根覆盖矩形；反序输入会被自动规范化成有序矩形。
- 参数 `capacity`：叶子容量，点数达到它之后的下一次插入触发分裂；小于 1 按 1 处理。
- 参数 `maxDepth`：最大层号，根为 0；负值按 0 处理。
- 说明：bounds 含 NaN/无穷时进入「不可用」状态：所有 Insert 返回 false、所有查询返回空列表、Count 恒为 0，且可通过 BoundsValid 检测。这种状态是确定的，不会抛异常。
#### `Quadtree::Insert`（方法）

```cpp
bool Insert(Float64 x, Float64 y, Int32 payload)
```

插入一个点。

- 参数 `x`：点横坐标。
- 参数 `y`：点纵坐标。
- 参数 `payload`：调用方载荷，会原样出现在查询结果里。
- 返回：完整插入返回 true。返回 false 有两种情况，用调用前后的 Count 区分： 坐标非有限或落在根范围外时**未存储**（Count 不变）；目标叶子已达最大深度且超容时**已存入溢出桶**（Count 加 1）。
#### `Quadtree::Query`（方法）

```cpp
Collections::List<Int32> Query(const BoundingBox& box) const
```

矩形查询（闭区域，边界上的点算命中）。

- 参数 `box`：查询包围盒；为空盒或含 NaN/无穷时返回空列表。
- 返回：落在盒内的载荷列表，按象限 0 到 3 的深度优先顺序排列。
#### `Quadtree::Query`（方法）

```cpp
Collections::List<Int32> Query(const BoundingBox& box, SpatialQueryStats& stats) const
```

带开销统计的矩形查询。

- 参数 `box`：查询包围盒；为空盒或含 NaN/无穷时返回空列表。
- 参数 `stats`：输出：本次查询访问的节点数与比较的点数。
- 返回：落在盒内的载荷列表；顺序确定但未排序。
#### `Quadtree::QueryCircle`（方法）

```cpp
Collections::List<Int32> QueryCircle(Float64 centerX, Float64 centerY, Float64 radius) const
```

圆形查询（闭圆盘，距离等于半径算命中）。

- 参数 `centerX`：圆心横坐标。
- 参数 `centerY`：圆心纵坐标。
- 参数 `radius`：半径；为负或为 NaN 时返回空列表。
- 返回：圆盘内的载荷列表，按象限 0 到 3 的深度优先顺序排列。
#### `Quadtree::QueryCircle`（方法）

```cpp
Collections::List<Int32> QueryCircle(Float64 centerX, Float64 centerY, Float64 radius, SpatialQueryStats& stats) const
```

带开销统计的圆形查询。

- 参数 `centerX`：圆心横坐标。
- 参数 `centerY`：圆心纵坐标。
- 参数 `radius`：半径；为负或为 NaN 时返回空列表。
- 参数 `stats`：输出：本次查询访问的节点数与比较的点数。
- 返回：圆盘内的载荷列表；顺序确定但未排序。
#### `Quadtree::Depth`（方法）

```cpp
Int32 Depth() const noexcept
```

树中出现的最大层号。

- 返回：最大节点层号，根为 0；没有分裂过时返回 0。
#### `Quadtree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已保存的点数（含溢出桶中的点）。

- 返回：点个数。
#### `Quadtree::OverflowCount`（方法）

```cpp
SizeType OverflowCount() const noexcept
```

溢出桶中的点数（「只能靠线性扫描找到」的点数）。

- 返回：处于「已达最大深度且超容」叶子中的**全部**点个数；O(节点数) 遍历。
#### `Quadtree::Capacity`（方法）

```cpp
Int32 Capacity() const noexcept
```

叶子容量配置。

- 返回：点数达到该值之后的下一次插入触发分裂。
#### `Quadtree::MaxDepth`（方法）

```cpp
Int32 MaxDepth() const noexcept
```

最大深度配置。

- 返回：到达该层号后不再细分。
#### `Quadtree::BoundsValid`（方法）

```cpp
bool BoundsValid() const noexcept
```

判断根范围是否可用（构造时给了非有限值时为 false）。

- 返回：可用返回 true；不可用时插入与查询一律失败。
#### `Quadtree::Bounds`（方法）

```cpp
BoundingBox Bounds() const noexcept
```

根覆盖矩形。

- 返回：构造时给定的（已规范化的）矩形。
#### `Quadtree::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有点并回到只有根节点的状态（保留范围与配置）。

## ASL/Algorithms/StableMatching.h

#### `MatchingResult`（类型）

```cpp
struct MatchingResult final {
```

稳定匹配的结果：配对表与稳定性。

#### `MatchingResult::Partner`（字段）

```cpp
Collections::List<SizeType> Partner
```

左侧每个元素的配对对象下标。

- 说明：下标 `i` 对应右侧元素 `Partner[i]`； 若 `Partner[i] >= RightCount()`（用 `kUnmatched`）表示未配对。
#### `MatchingResult::ReversePartner`（字段）

```cpp
Collections::List<SizeType> ReversePartner
```

右侧每个元素的配对对象下标。

#### `MatchingResult::Valid`（字段）

```cpp
bool Valid = false
```

所有偏好表是否合法（长度一致、下标在范围内、无自环）。

#### `MatchingResult::Stable`（字段）

```cpp
bool Stable = false
```

匹配是否稳定（不存在阻塞对）。

- 说明：稳定匹配算法理论上必然产出稳定解，这个字段是用来**自检**的： 若它为 false，说明算法本身有 bug，而不是输入有问题。 测试正是靠它把「算法写错」与「输入非法」区分开。
#### `MatchingResult::PairCount`（字段）

```cpp
SizeType PairCount
```

配对数。

#### `StableMatching`（类型）

```cpp
class StableMatching final {
```

稳定匹配算法：Gale–Shapley、医院/住院医师、稳定室友。

- 说明：全部函数静态、无状态。偏好表用「行优先的扁平数组 + 每行长度」表示， 这样调用方可以直接从二维数据铺平传进来，不必构造嵌套容器。
#### `StableMatching::StableMatching`（方法）

```cpp
StableMatching()
```

禁止实例化。

#### `StableMatching::GaleShapley`（方法）

```cpp
static bool GaleShapley(SizeType leftCount, SizeType rightCount, const Collections::List<SizeType>& leftPreferences, const Collections::List<SizeType>& rightPreferences, MatchingResult& result)
```

用 Gale–Shapley（延迟接受）求稳定匹配， 方为提出方。

- 参数 `leftCount`：左侧元素个数（提出方）。
- 参数 `rightCount`：右侧元素个数（接受方）。
- 参数 `leftPreferences`：左侧偏好表，行优先扁平数组，共 `leftCount·rightCount` 项。 第 i 行是第 i 个左侧元素从最喜欢到最不喜欢的右侧下标排列。
- 参数 `rightPreferences`：右侧偏好表，行优先扁平数组，共 `rightCount·leftCount` 项。
- 参数 `result`：输出：配对表。
- 返回：参数合法返回 true。
- 说明：算法本体只有一段： 每个左侧元素按自己的偏好序依次向右侧元素「求爱」； 右侧元素若空闲就接受，否则只在「新对象比现任更喜欢」时换人， 被换下的那位回到队列继续求爱； 队列空则结束。 两个实现要点： 每个左侧元素只需要记住「已经求爱到第几个」，不必删改偏好表 —— 这保证了 O(leftCount·rightCount) 的总求爱次数，也避免了 在原地修改输入时引入的别名问题。 右侧元素比较两名候选时，必须**查自己偏好表里的名次** 而不是比较下标。用下标比较是这类实现最常见的错误： 它会让「更喜欢」变成「编号更小」，算法从此不再稳定， 但输出看起来依然是一个完整匹配。
#### `StableMatching::IsStableMarriage`（方法）

```cpp
static bool IsStableMarriage(SizeType leftCount, SizeType rightCount, const Collections::List<SizeType>& leftPreferences, const Collections::List<SizeType>& rightPreferences, const Collections::List<SizeType>& partner)
```

检查一个婚姻匹配是否稳定（不存在阻塞对）。

- 参数 `leftCount`：左侧人数。
- 参数 `rightCount`：右侧人数。
- 参数 `leftPreferences`：左侧偏好表。
- 参数 `rightPreferences`：右侧偏好表。
- 参数 `partner`：待检查的配对表。
- 返回：稳定返回 true。
- 说明：定义：不存在一对 (l, r) 使得 l 更喜欢 r 甚于自己的现任（或 l 单身）， **且** r 更喜欢 l 甚于自己的现任（或 r 单身）。 这里直接按**成对枚举**判定，O(n²·查找名次)，而不是复用 GS 的中间状态。 独立判据的价值在于：它是测试里唯一能真正判定「算法对不对」的东西， 若它和算法共享实现，错误就会互相掩盖。
#### `StableMatching::HospitalResidents`（方法）

```cpp
static bool HospitalResidents( SizeType applicantCount, SizeType hospitalCount, const Collections::List<SizeType>& capacities, const Collections::List<SizeType>& applicantPreferences, const Collections::List<SizeType>& hospitalPreferences, Collections::List<SizeType>& assigned)
```

医院/住院医师版本：每个申请者配给一所医院，医院有配额。

- 参数 `applicantCount`：申请者人数。
- 参数 `hospitalCount`：医院数。
- 参数 `capacities`：每所医院的配额。
- 参数 `applicantPreferences`：申请者的偏好表，`applicantCount·hospitalCount` 项。
- 参数 `hospitalPreferences`：医院的偏好表，`hospitalCount·applicantCount` 项。
- 参数 `assigned`：输出：每个申请者分到的医院，未匹配为 `kUnmatched`。
- 返回：参数合法返回 true。
- 说明：实现方式是**把配额展开成槽位**：一所容量为 c 的医院变成 c 个槽位， 所有槽位共享同一条偏好序。然后对槽位跑标准 GS。 这里有一个容易写错的地方：展开后必须保证「同一所医院的槽位 对同一申请者的名次完全相同」，否则会出现「医院的第 1 个槽位 比第 2 个槽位更想要某人」这种不存在的偏好差异。本实现直接复用 同一行偏好表，从结构上杜绝了这个问题。 另一个细节：申请者被某所医院的某个槽位拒绝后，可能该医院的 **另一个**槽位还空着。因此不能「一所医院只尝试一次」， 而要按槽位粒度推进。展开成槽位恰好天然满足这一点。
#### `StableMatching::StableRoommates`（方法）

```cpp
static bool StableRoommates(SizeType count, const Collections::List<SizeType>& preferences, Collections::List<SizeType>& partner)
```

判定并构造稳定室友配对（任意关系的稳定匹配）。

- 参数 `count`：人数，必须为偶数。
- 参数 `preferences`：偏好表，`count·(count−1)` 项；第 i 行是「除自己之外」的 `count−1` 个人从最喜欢到最不喜欢。
- 参数 `partner`：输出：长度 ，配对或 `kUnmatched`。
- 返回：存在稳定配对返回 true；不存在返回 false 且输出为空。
- 说明：与稳定婚姻的关键区别是**可能无解**。经典无解例子是 4 人： 每人把「除自己外最不喜欢的那个」排在最后，且偏好循环对称 —— 无论怎么配都有一对互为次优。 本实现用回溯搜索构造稳定配对：每次取「当前偏好最高的未配对人」， 尝试与其偏好序里的人配对，一旦产生的配对导致某个已配对的人 与其新对象构成阻塞对就剪掉。复杂度是指数最坏，但只用于 小规模判定（人数 <= 12）；更大规模应上 Irving 算法。 搜索而不是 Irving 的理由：Irving 的实现里有大量「指针相位」 的状态要保持一致，写错时输出仍是合法匹配、只是不稳定 —— 这种错误极难在测试里定位。回溯版慢但每一步都可解释， 配合结尾的 `IsStableRoommates` 独立校验，正确性有保障。 若将来需要处理大规模输入，应当**新增** Irving 而不是替换它。 人数为奇数直接返回 false：无法两两配对。
#### `StableMatching::IsStableRoommates`（方法）

```cpp
static bool IsStableRoommates(SizeType count, const Collections::List<SizeType>& preferences, const Collections::List<SizeType>& partner)
```

检查室友配对是否稳定。

- 参数 `count`：人数。
- 参数 `preferences`：偏好表。
- 参数 `partner`：配对表。
- 返回：稳定返回 true。
- 说明：定义与婚姻版一致，只是没有两侧之分：不存在一对 (a, b) 都想离开现任而彼此结合。 注意**互为现任**的那一对不算阻塞对，这是「严格更喜欢」的含义。
#### `StableMatching::PreferenceRank`（方法）

```cpp
static SizeType PreferenceRank(SizeType count, const Collections::List<SizeType>& preferences, SizeType person, SizeType other)
```

逆序扫描偏好表，返回某人对另一人的名次（越界返回一个大值）。

- 参数 `count`：人数。
- 参数 `preferences`：偏好表。
- 参数 `person`：查询者。
- 参数 `other`：被查者。
- 返回：名次，越小越喜欢；不在表里返回 `kUnmatched`。
## ASL/Algorithms/StockProfit.h

#### `StockProfit`（类型）

```cpp
class StockProfit final {
```

单次交易最大利润计算。

#### `StockProfit::StockProfit`（方法）

```cpp
StockProfit()
```

静态类，禁止实例化。

#### `StockProfit::MaxProfit`（方法）

```cpp
static Int64 MaxProfit(const Int64* prices, SizeType count) noexcept
```

计算先买后卖的最大利润（允许不交易为 0）。

- 参数 `prices`：价格序列。
- 参数 `count`：元素个数。
- 返回：最大利润；不足两天返回 0。
## ASL/Algorithms/StreamingSketches.h

#### `ReservoirSampling`（类型）

```cpp
class ReservoirSampling final {
```

蓄水池抽样器。

#### `ReservoirSampling::ReservoirSampling`（方法）

```cpp
ReservoirSampling(SizeType capacity, UInt64 seed) : capacity_(capacity) , state_(seed)
```

构造抽样器。

- 参数 `capacity`：样本容量。
- 参数 `seed`：随机种子。
#### `ReservoirSampling::Add`（方法）

```cpp
void Add(Int64 value)
```

喂入一个元素。

- 参数 `value`：值。
#### `ReservoirSampling::Samples`（方法）

```cpp
const std::vector<Int64>& Samples() const noexcept
```

取样本。

#### `ReservoirSampling::Count`（方法）

```cpp
SizeType Count() const noexcept
```

样本数。

#### `ReservoirSampling::Seen`（方法）

```cpp
SizeType Seen() const noexcept
```

已见元素数。

#### `MisraGries`（类型）

```cpp
class MisraGries final {
```

Misra-Gries 频次摘要：用固定容量的计数器集合，以可控误差识别高频元素。

- 类型参数 `T`：元素类型，需可拷贝、可哈希且支持相等比较。
- 说明：设 N = Seen()，k = Capacity()，f(x) 为元素 x 在流中的真实频次，三条误差性质为： 1) 下界性：对任意 x 都有 Estimate(x) <= f(x)；估计从不高估，未出现在候选中的 元素估计值为 0。 2) 有界误差：当 x 出现在候选中时，f(x) - floor(N/(k+1)) <= Estimate(x)， 即被减掉的计数不超过 N/(k+1) 次批量递减的份额。 3) 召回性：若 f(x) > N/(k+1)，则 x 必在 Candidates() 中。 注意方向：反向不成立——f(x) <= N/(k+1) 的低频元素可能在批量递减时被 全部抹掉而不出现在候选中；严格说，被剔除的元素满足 f(x) <= N/(k+1)， 这正是召回保证只对"超过阈值"的元素成立的原因。 复杂度：Add 在未满时为哈希均摊 O(1)，计数器满时为 O(k)；Estimate 为 O(1)； Candidates 为 O(k log k)。空间恒为 O(k)。
#### `MisraGries::MisraGries`（方法）

```cpp
explicit MisraGries(SizeType capacity) : capacity_(capacity)
```

按容量构造摘要。

- 参数 `capacity`：最多同时跟踪的元素数；0 表示只计数不保留。
#### `MisraGries::Add`（方法）

```cpp
void Add(const T& item)
```

喂入一个元素并更新摘要状态。

- 参数 `item`：待喂入的元素（拷贝）。
#### `MisraGries::Estimate`（方法）

```cpp
SizeType Estimate(const T& item) const
```

查询元素的频次下界估计。

- 参数 `item`：待查询元素。
- 返回：当前计数器值；未被跟踪时返回 0，且结果不超过真实频次。
#### `MisraGries::Candidates`（方法）

```cpp
Collections::List<ASL::Pair<T, SizeType>> Candidates() const
```

取出当前所有候选元素及其频次下界。

- 返回：按计数降序排列的 (元素, 下界) 列表；同计数项顺序不确定。
#### `MisraGries::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回跟踪容量。

- 返回：构造时传入的 capacity。
#### `MisraGries::Seen`（方法）

```cpp
UInt64 Seen() const noexcept
```

返回累计喂入的元素总数。

- 返回：自构造或上次 Clear 以来 Add 的调用次数（含被丢弃的元素）。
#### `MisraGries::Clear`（方法）

```cpp
void Clear() noexcept
```

重置摘要：清空全部计数器并把 Seen() 归零。

- 说明：容量保持不变；Clear 之后可直接继续 Add。
#### `MedianStream`（类型）

```cpp
class MedianStream final {
```

可增量删除的数据流中位数。

#### `MedianStream::MedianStream`（方法）

```cpp
MedianStream()
```

构造 `MedianStream`：按参数初始化实例。

#### `MedianStream::Add`（方法）

```cpp
void Add(Int64 value)
```

加入一个值。

#### `MedianStream::Remove`（方法）

```cpp
bool Remove(Int64 value)
```

删除一个值；不存在返回 false。

#### `MedianStream::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素个数。

#### `MedianStream::Empty`（方法）

```cpp
bool Empty() const noexcept
```

是否为空。

#### `MedianStream::Median`（方法）

```cpp
bool Median(Float64& value)
```

取中位数；空返回 false。

#### `MedianStream::Clear`（方法）

```cpp
void Clear()
```

清空。

## ASL/Algorithms/SubsetSumBits.h

#### `SubsetSumBits`（类型）

```cpp
class SubsetSumBits final {
```

子集和位图 DP。

#### `SubsetSumBits::SubsetSumBits`（方法）

```cpp
SubsetSumBits()
```

静态类，禁止实例化。

#### `SubsetSumBits::RequiredWords`（方法）

```cpp
static SizeType RequiredWords(SizeType target) noexcept
```

返回覆盖 0..target 所需的 UInt64 字数。

- 参数 `target`：目标和。
- 返回：字数（至少 1）。
#### `SubsetSumBits::Compute`（方法）

```cpp
static void Compute(const UInt32* values, SizeType count, SizeType target, UInt64* bits) noexcept
```

计算可达子集和位图。

- 参数 `values`：物品重量数组。
- 参数 `count`：物品个数。
- 参数 `target`：目标和。
- 参数 `bits`：工作区，长度至少 RequiredWords(target)。
#### `SubsetSumBits::IsReachable`（方法）

```cpp
static bool IsReachable(const UInt64* bits, SizeType target) noexcept
```

判断子集和位图中目标是否可达。

- 参数 `bits`：已计算的位图。
- 参数 `target`：目标和。
- 返回：可达返回 true。
## ASL/Algorithms/SubsetTransform.h

#### `SubsetTransform`（类型）

```cpp
class SubsetTransform final {
```

布尔格（子集格）上的快速 zeta / Möbius 变换与三种卷积。

- 说明：全部函数都是静态的、无状态的，作用在调用方给的 `List` 上。 变换本身是**原地**的（in-place），卷积则把结果写进独立的输出列表。 复杂度一律按「位宽 n」表述： zeta / Möbius（四个方向）：时间 O(n·2ⁿ)，额外空间 O(1) 子集卷积：时间 O(n²·2ⁿ)，额外空间 O(n·2ⁿ) OR / AND 卷积：时间 O(n·2ⁿ)，额外空间 O(2ⁿ)
#### `SubsetTransform::MaxBits`（字段）

```cpp
static constexpr SizeType MaxBits = 24
```

支持的位宽上限（元素个数上限为 2^24）。

- 说明：取 24 而不是「随便大一点」的理由：zeta 变换本身是 O(n·2ⁿ)， bits = 24 时约 4 亿次累加，已经是单线程能忍受的上限；再大只会 让调用方在 OOM 或超时里二选一。子集卷积更严格，见 `MaxConvolutionBits`。
#### `SubsetTransform::MaxConvolutionBits`（字段）

```cpp
static constexpr SizeType MaxConvolutionBits = 16
```

子集卷积支持的位宽上限。

- 说明：子集卷积要为每个「集合大小层」各存一份长度为 2^bits 的累加器， 共 (bits + 1) 层 —— bits = 16 时是 17 × 65536 ≈ 110 万个累加槽， 正好还是一块能装进 L2/L3 的规模；再大一倍内存就翻倍。
#### `SubsetTransform::SubsetTransform`（方法）

```cpp
SubsetTransform()
```

禁止实例化。

#### `SubsetTransform::TrySize`（方法）

```cpp
static bool TrySize(SizeType bits, SizeType& count) noexcept
```

把位宽换算成元素个数 2^bits。

- 参数 `bits`：位宽。
- 参数 `count`：输出：元素个数。
- 返回：位宽在允许范围内（不超过 `MaxBits`）返回 true。
- 说明：越界时必须返回 false 而不是让移位溢出：`SizeType(1) << 64` 在 C++ 里是**未定义行为**，`<< 70` 更糟 —— 实际得到什么完全 取决于编译器和寄存器宽度，可能是个看似合理的小数字，让上层在 「缓冲区明明够长」的错觉里跑出错误结果。
#### `SubsetTransform::Size`（方法）

```cpp
static SizeType Size(SizeType bits) noexcept
```

位宽对应的元素个数 2^bits；越界时返回 0。

- 参数 `bits`：位宽。
- 返回：2^bits，位宽超过 `MaxBits` 时为 0。
#### `SubsetTransform::ZetaTransform`（方法）

```cpp
static bool ZetaTransform(Collections::List<T>& values, SizeType bits)
```

子集 zeta 变换（原地）：把 `g` 变成 `f[S] = Σ_{T ⊆ S} g[T]`。

- 参数 `values`：长度至少为 2^bits 的数组，作为输入并接收输出。
- 参数 `bits`：位宽。
- 类型参数 `T`：元素类型；必须是算术类型，且支持 `+=`。
- 返回：成功返回 true；位宽越界或缓冲区过短返回 false（且不修改内容）。
- 说明：这就是布尔格上的**高维前缀和**：对每一位 b，把所有「含 b」的位置加上 它「去掉 b」的对应位置。bits 轮之后，位置 S 上累积的正是所有子集之和。 循环写成「按位分块」（外层走位、内层走连续区间）而不是朴素的 `for S: for T ⊆ S`，因为后者是 O(3ⁿ)，而且内层访问跨度过大会把 缓存全部打掉。分块写法内层连续访问 2^b 个元素，天然对缓存友好。
#### `SubsetTransform::SupersetZetaTransform`（方法）

```cpp
static bool SupersetZetaTransform(Collections::List<T>& values, SizeType bits)
```

超集 zeta 变换（原地）：把 `g` 变成 `f[S] = Σ_{T ⊇ S} g[T]`。

- 参数 `values`：长度至少为 2^bits 的数组。
- 参数 `bits`：位宽。
- 类型参数 `T`：元素类型；必须是算术类型。
- 返回：成功返回 true；否则 false 且不修改内容。
- 说明：与子集方向的唯一区别是累加方向反了：位置 S 去加「补上 b」的位置。 注意方向不能靠「把输入反转」来偷懒 —— 子集格与超集格是**互为对偶** 的两个偏序，反转掩码确实能互换它们，但那样会打乱调用方拿到的下标语义。
#### `SubsetTransform::MobiusTransform`（方法）

```cpp
static bool MobiusTransform(Collections::List<T>& values, SizeType bits)
```

子集 Möbius 变换（原地）：`ZetaTransform` 的逆。

- 参数 `values`：长度至少为 2^bits 的数组。
- 参数 `bits`：位宽。
- 类型参数 `T`：元素类型；必须是算术类型，且支持 `-=`。
- 返回：成功返回 true；否则 false 且不修改内容。
- 说明：展开形式是 `g[S] = Σ_{T ⊆ S} (−1)^{|S|−|T|} f[T]`，但实现上 不需要真的去数「集合并集的大小差」：只要把 zeta 变换的加法全部换成 减法，按同样的顺序再做一遍，两级操作就互相抵消。 无符号类型也是对的 —— 减法的回绕等价于模 2^k 运算，而 zeta/Möbius 是整系数线性变换，模运算下同样互逆。前提是调用方接受「结果按模解释」。
#### `SubsetTransform::SupersetMobiusTransform`（方法）

```cpp
static bool SupersetMobiusTransform(Collections::List<T>& values, SizeType bits)
```

超集 Möbius 变换（原地）：`SupersetZetaTransform` 的逆。

- 参数 `values`：长度至少为 2^bits 的数组。
- 参数 `bits`：位宽。
- 类型参数 `T`：元素类型；必须是算术类型。
- 返回：成功返回 true；否则 false 且不修改内容。
#### `SubsetTransform::SubsetConvolution`（方法）

```cpp
static bool SubsetConvolution(const Collections::List<TValue>& left, const Collections::List<TValue>& right, SizeType bits, Collections::List<TAccumulate>& result)
```

子集卷积：`result[S] = Σ_{T ⊆ S} left[T] · right[S ∖ T]`。

- 参数 `left`：第一个因子，长度至少为 2^bits。
- 参数 `right`：第二个因子，长度至少为 2^bits。
- 参数 `bits`：位宽，不超过 `MaxConvolutionBits`。
- 参数 `result`：输出：被重设成 2^bits 个元素，值为卷积结果。
- 类型参数 `TValue`：输入元素类型。
- 类型参数 `TAccumulate`：累加器类型，必须能容纳乘积之和。
- 返回：成功返回 true；参数非法返回 false（此时 被清空）。
- 说明：朴素做法是对每个 S 枚举它的所有子集，总代价 Σ_S 2^{|S|} = 3ⁿ。 这里用的是「按大小分层」的经典技巧： 把 `left` 拆成 bits + 1 层：第 k 层只保留大小为 k 的位置 为原值、其余置 0，记作 `L[k]`；`right` 同理。 对每一层做**子集 zeta 变换**。 逐点相乘并累加层号：`P[k][S] = Σ_{j=0}^{k} L[j][S]·R[k−j][S]`。 对每个 `P[k]` 做**子集 Möbius 变换**，取 `result[S] = P[|S|][S]`。 之所以要「按大小分层」，是因为如果直接对未分层的数组做 zeta 再逐点乘， 得到的 `Σ_{T⊆S} a[T]b[S∖T]` 里会混进 `T ∪ U ⊊ S` 的项 —— 那些项并不满足「T 与 U 恰好划分 S」，是纯粹的假贡献。层号（集合大小） 恰好是区分「真划分」与「假贡献」的唯一不变量：真划分必然有 `|T| + |U| = |S|`。 要与输入类型分开指定，因为中间量 （乘积之和）通常远大于单个输入；用 Int64 或 BigInt 都比 Int32 稳。
#### `SubsetTransform::OrConvolution`（方法）

```cpp
static bool OrConvolution(const Collections::List<TValue>& left, const Collections::List<TValue>& right, SizeType bits, Collections::List<TAccumulate>& result)
```

OR 卷积：`result[S] = Σ_{T ∨ U = S} left[T] · right[U]`。

- 参数 `left`：第一个因子，长度至少为 2^bits。
- 参数 `right`：第二个因子，长度至少为 2^bits。
- 参数 `bits`：位宽。
- 参数 `result`：输出：被重设成 2^bits 个元素。
- 类型参数 `TValue`：输入元素类型。
- 类型参数 `TAccumulate`：累加器类型。
- 返回：成功返回 true；参数非法返回 false（此时输出被清空）。
- 说明：推导只用一条恒等式：两个子集 zeta 的**逐点乘积**等于 `Z_a[S]·Z_b[S] = Σ_{T⊆S,U⊆S} a[T]b[U] = Σ_{T∨U ⊆ S} a[T]b[U]` （因为 `T ⊆ S 且 U ⊆ S` 与 `T ∨ U ⊆ S` 等价）。也就是说这个 乘积**本身就是 OR 卷积结果的子集 zeta 变换**，于是还原必须用 **子集 Möbius**。 方向弄反是最常见的错误，后果是整组输出错位而不是数值略偏。 更麻烦的是，输入全为 0 或全为 1 时两种写法会给出相同答案， 所以测试必须用**随机**输入才抓得住。
#### `SubsetTransform::AndConvolution`（方法）

```cpp
static bool AndConvolution(const Collections::List<TValue>& left, const Collections::List<TValue>& right, SizeType bits, Collections::List<TAccumulate>& result)
```

AND 卷积：`result[S] = Σ_{T ∧ U = S} left[T] · right[U]`。

- 参数 `left`：第一个因子，长度至少为 2^bits。
- 参数 `right`：第二个因子，长度至少为 2^bits。
- 参数 `bits`：位宽。
- 参数 `result`：输出：被重设成 2^bits 个元素。
- 类型参数 `TValue`：输入元素类型。
- 类型参数 `TAccumulate`：累加器类型。
- 返回：成功返回 true；参数非法返回 false（此时输出被清空）。
- 说明：OR 卷积的对偶：把「子集 zeta」换成「超集 zeta」，还原换成 **超集 Möbius**。依据是 `Σ_{T⊇S,U⊇S} a[T]b[U] = Σ_{T∧U ⊇ S} a[T]b[U]` （因为 `T ⊇ S 且 U ⊇ S` 与 `T ∧ U ⊇ S` 等价）。 注意这里与 OR 版**恰好奇偶互换**：OR 用「子集 zeta + 子集 Möbius」， AND 用「超集 zeta + 超集 Möbius」。写反任何一个都会让整组输出错位。
#### `SubsetTransform::CountSubsets`（方法）

```cpp
static bool CountSubsets(SizeType bits, Collections::List<UInt64>& result)
```

统计每个掩码的「子集个数」，即 `2^{popcount}`。

- 参数 `bits`：位宽。
- 参数 `result`：输出：长度 2^bits，`result[S] = 2^{|S|}`。
- 返回：成功返回 true。
- 说明：这是 zeta 变换最直接的用途：把「每个非空子集贡献 1」这个指示函数 做一次子集 zeta，就得到每个集合的子集个数。用来说明变换本身 在做什么，也方便调用方自检。
#### `SubsetTransform::CountSupersets`（方法）

```cpp
static bool CountSupersets(SizeType bits, Collections::List<UInt64>& result)
```

统计每个掩码的「超集个数」，即 `2^{bits − popcount}`。

- 参数 `bits`：位宽。
- 参数 `result`：输出：长度 2^bits。
- 返回：成功返回 true。
#### `SubsetTransform::PopCount`（方法）

```cpp
static SizeType PopCount(SizeType mask) noexcept
```

掩码中 1 的个数。

- 参数 `mask`：掩码。
- 返回：popcount。
- 说明：这里不用 `std::popcount` 是为了让头文件在 C++20 之前的方言下 也能编过（本库的其他头同样如此），而且这个循环的长度是常数级的。
## ASL/Algorithms/SuffixArray.h

#### `SuffixArrayIndex`（类型）

```cpp
class SuffixArrayIndex final {
```

后缀数组与最长公共前缀索引。

#### `SuffixArrayIndex::SuffixArrayIndex`（方法）

```cpp
SuffixArrayIndex()
```

构造 `SuffixArrayIndex`：按参数初始化实例。

#### `SuffixArrayIndex::SuffixArrayIndex`（方法）

```cpp
explicit SuffixArrayIndex(StringView text) : content(text.Data(), text.Length())
```

为一段文本建立索引。

- 参数 `text`：文本（按字节处理，内部保存副本）。
#### `SuffixArrayIndex::SuffixArrayIndex`（方法）

```cpp
explicit SuffixArrayIndex(const String& text) : content(text)
```

为一段文本建立索引（String 重载）。

#### `SuffixArrayIndex::Suffixes`（方法）

```cpp
const Collections::List<SizeType>& Suffixes() const noexcept
```

后缀数组：sa[i] 是第 i 小后缀的起始下标。

#### `SuffixArrayIndex::Lcp`（方法）

```cpp
const Collections::List<SizeType>& Lcp() const noexcept
```

lcp[i] = LCP(sa[i], sa[i+1])；最后一项恒为 0。

#### `SuffixArrayIndex::Length`（方法）

```cpp
SizeType Length() const noexcept
```

文本长度。

#### `SuffixArrayIndex::Find`（方法）

```cpp
SizeType Find(StringView pattern) const
```

最左匹配位置（与 std::string::find 语义一致）；找不到返回 InvalidIndex。

- 说明：后缀数组中匹配构成一个连续区间，这里在区间内取最小文本下标。
#### `SuffixArrayIndex::FindAll`（方法）

```cpp
Collections::List<SizeType> FindAll(StringView pattern) const
```

全部匹配位置（按后缀数组顺序，即字典序）。

#### `SuffixArrayIndex::Contains`（方法）

```cpp
bool Contains(StringView pattern) const
```

是否包含该模式串（只做一次二分，不扫描全部匹配）。

#### `SuffixArrayIndex::AdjacentLcp`（方法）

```cpp
SizeType AdjacentLcp(SizeType suffixRank) const noexcept
```

两个相邻后缀的最长公共前缀长度（越界返回 0）。

#### `SuffixArrayIndex::Clear`（方法）

```cpp
void Clear() noexcept
```

清空索引。

#### `SuffixArrayIndex::BuildSuffixes`（方法）

```cpp
static Collections::List<SizeType> BuildSuffixes(StringView text)
```

仅构造后缀数组（不需要索引对象时使用）。

## ASL/Algorithms/SuffixAutomaton.h

#### `SuffixAutomaton`（类型）

```cpp
class SuffixAutomaton final {
```

后缀自动机：回答本质不同子串、子串出现次数、字典序第 k 小子串、两串最长公共子串等计数问题。

- 说明：一个状态对应一类 endpos 相同的子串：该状态代表长度在 (len[link] , len] 区间内的全部后缀，它们的出现次数都等于该状态的 endpos 集合大小。 所有查询都在自动机上直接完成，只在需要还原子串文本时才读文本副本。 空文本构建后只有一个初始状态（StateCount() == 1）。
#### `SuffixAutomaton::SuffixAutomaton`（方法）

```cpp
SuffixAutomaton()
```

构造一个尚未构建任何文本的空自动机。

- 说明：此时 StateCount() 为 0，所有查询返回"没有结果"。
#### `SuffixAutomaton::SuffixAutomaton`（方法）

```cpp
explicit SuffixAutomaton(const String& text)
```

用一段文本构造并立即构建自动机。

- 参数 `text`：待索引的文本，内部保存副本。
#### `SuffixAutomaton::Build`（方法）

```cpp
void Build(const String& text)
```

用一段文本（重新）构建自动机，覆盖原有内容。

- 参数 `text`：待索引的文本；内部保存副本，之后修改源串不影响本对象。
- 说明：空文本、单字符、全相同字符、内嵌 NUL 字节都按普通字节数据处理。 重复构建会先释放旧索引，峰值内存不会累加。
#### `SuffixAutomaton::Reset`（方法）

```cpp
void Reset() noexcept
```

清空自动机并释放全部缓冲区。

- 说明：调用后 StateCount() 与 Length() 均为 0，对象可复用。
#### `SuffixAutomaton::Length`（方法）

```cpp
SizeType Length() const noexcept
```

文本长度（即自动机所索引的字符串长度）。

- 返回：构建时传入的文本的字节数；未构建时为 0。
#### `SuffixAutomaton::StateCount`（方法）

```cpp
SizeType StateCount() const noexcept
```

状态个数，含初始状态。

- 返回：状态数；空文本构建后为 1，从未构建时为 0，恒不超过 2n-1（n ≥ 1）。
#### `SuffixAutomaton::DistinctSubstringCount`（方法）

```cpp
SizeType DistinctSubstringCount() const noexcept
```

本质不同（非空）子串的总数。

- 返回：不同子串个数；每个状态贡献 len[v] - len[link[v]] 个。
- 说明：结果可达 n²/2 量级（例：n = 100000 的 26 字母随机串有 4999757681 个不同子串）， 已超出 Int32 上限 2147483647，因此内部用 UInt64 累加（本平台的 SizeType 为 64 位， 可完整返回）。全相同字符串的 n(n+1)/2 = 5000050000 是"出现次数总和"，不是这个值。 复杂度 O(状态数)。
#### `SuffixAutomaton::SubstringLengthHistogram`（方法）

```cpp
Collections::List<SizeType> SubstringLengthHistogram() const
```

本质不同子串按长度的分布：第 L 项是长度恰为 L 的不同子串个数。

- 返回：长度为 Length() + 1 的列表，下标 L 对应长度 L；下标 0 恒为 0（空串不计）。
- 说明：用差分实现：状态 v 覆盖长度区间 [len[link[v]] + 1, len[v]]，区间整体加一。 同时校验了 `DistinctSubstringCount()` 与该列表之和一致。复杂度 O(n + 状态数)。
#### `SuffixAutomaton::CountOccurrences`（方法）

```cpp
SizeType CountOccurrences(StringView pattern) const noexcept
```

统计某个模式串在文本中的出现次数（允许重叠）。

- 参数 `pattern`：模式串；空模式不视为子串出现，直接返回 0。
- 返回：出现次数（重叠也算，例如 `"aaa"` 中 `"aa"` 出现 2 次）；不存在返回 0。
- 说明：沿转移走完模式串，落到状态 v 后答案就是 v 的 endpos 集合大小。 复杂度 O(|pattern| · log 出度)，出度 ≤ 256，二分最多 8 步。
#### `SuffixAutomaton::LongestRepeatedSubstringLength`（方法）

```cpp
SizeType LongestRepeatedSubstringLength() const noexcept
```

最长重复子串的长度（出现至少 2 次的最长子串）。

- 返回：长度；没有重复子串（n ≤ 1）时返回 0。
- 说明：同一状态内所有子串 endpos 相同，故答案就是 endpos ≥ 2 的状态里最大的 len。O(状态数)。
#### `SuffixAutomaton::LongestCommonSubstring`（方法）

```cpp
String LongestCommonSubstring(const String& other) const
```

本自动机的文本与另一段文本的最长公共子串。

- 参数 `other`：另一段文本。
- 返回：最长公共子串的副本；没有公共非空子串时返回空串。
- 说明：把 other 从初始状态开始逐字符喂进自动机：失配就沿后缀链接回退（等价于丢弃前缀）， 单趟 O(|other|)，不需要构造第二棵自动机或拼接后缀数组。 长度相同时返回 other 中最早结束的那一段。
#### `SuffixAutomaton::TryKthDistinctSubstring`（方法）

```cpp
bool TryKthDistinctSubstring(SizeType k, String& out) const
```

取按字典序排列后的第 k 个（1 起）本质不同子串。

- 参数 `k`：名次，从 1 开始；1 表示字典序最小的不同子串。
- 参数 `out`：输出参数：命中时写入子串内容，失败时置空。
- 返回：k 在 [1, DistinctSubstringCount()] 内返回 true，否则返回 false。
- 说明：一次反向路径计数 DP 得到 f(v) = 从 v 出发能拼出的非空不同字符串数， 然后在每个状态内按 unsigned char 升序（即 String 的字节字典序）逐个转移 试减"1 + f(目标)"大小的块。空串不计入名次。每次调用 O(状态数 + 转移数 + 答案长度)。
#### `SuffixAutomaton::ShortestSubstringWithOccurrencesAtLeast`（方法）

```cpp
SizeType ShortestSubstringWithOccurrencesAtLeast(SizeType k) const noexcept
```

出现次数不少于 k 次的最短子串长度。

- 参数 `k`：要求的最小出现次数；0 视为 1。
- 返回：最短长度；没有任何子串出现 k 次（k > Length()）时返回 0。
- 说明：状态 v 里最短的子串长度是 len[link[v]] + 1，而这些子串的出现次数都等于 v 的 endpos 集合大小，所以只需在所有 endpos ≥ k 的状态上取最小候选。O(状态数)。
#### `SuffixAutomaton::CollectSubstringsWithOccurrencesAtLeast`（方法）

```cpp
SizeType CollectSubstringsWithOccurrencesAtLeast( SizeType minimumOccurrences, Collections::List<String>& results, SizeType maxLength = InvalidIndex, SizeType maxResults = InvalidIndex) const
```

收集全部出现次数不少于 k 次的本质不同子串。

- 参数 `minimumOccurrences`：要求的最小出现次数（重叠计数）。
- 参数 `results`：输出容器：先清空再写入。
- 参数 `maxLength`：只收集长度不超过该值的子串；InvalidIndex 表示不限长度。
- 参数 `maxResults`：最多收集多少个；InvalidIndex 表示不限个数。
- 返回：实际写入 results 的子串个数（触及 maxResults 时即该上限）。
- 说明：不同子串的总数可达 n²/2 量级（n = 100000 时约 5×10^9），枚举本身不可能亚线性， 因此默认上限是 "不限"，调用方通常应传 maxResults 防止爆内存。 顺序：按状态下标升序、状态内长度升序——确定但不保证字典序； 需要字典序请用 `TryKthDistinctSubstring`（第 k 个）。 复杂度 O(输出量 + 状态数)。
## ASL/Algorithms/SuffixTree.h

#### `SuffixTree`（类型）

```cpp
class SuffixTree {
```

压缩后缀树：支持子串查找、出现次数、最长重复子串与不同子串计数。

#### `SuffixTree::SuffixTree`（方法）

```cpp
SuffixTree()
```

构造空树。

#### `SuffixTree::SuffixTree`（方法）

```cpp
explicit SuffixTree(StringView text)
```

构造并立即构建指定文本的后缀树。

- 参数 `text`：文本（长度 0 时得到空树）。
#### `SuffixTree::Build`（方法）

```cpp
void Build(StringView text)
```

清空并重建后缀树。

- 参数 `text`：文本。
#### `SuffixTree::Clear`（方法）

```cpp
void Clear()
```

清空文本与节点。

#### `SuffixTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空树。

- 返回：无文本时 true。
#### `SuffixTree::Text`（方法）

```cpp
const String& Text() const noexcept
```

被索引的文本。

- 返回：文本引用。
#### `SuffixTree::Size`（方法）

```cpp
Int32 Size() const noexcept
```

文本长度。

- 返回：字符数。
#### `SuffixTree::NodeCount`（方法）

```cpp
Int32 NodeCount() const noexcept
```

节点数（含根）。

- 返回：节点数。
#### `SuffixTree::EdgeCount`（方法）

```cpp
Int32 EdgeCount() const noexcept
```

边数（= 节点数 - 1，空树为 0）。

- 返回：边数。
#### `SuffixTree::Contains`（方法）

```cpp
bool Contains(StringView pattern) const
```

判断文本是否包含指定模式。

- 参数 `pattern`：模式串。
- 返回：包含（或模式为空）返回 true。
#### `SuffixTree::CountOccurrences`（方法）

```cpp
Int32 CountOccurrences(StringView pattern) const
```

统计模式在文本中的出现次数（允许重叠）。

- 参数 `pattern`：模式串。
- 返回：出现次数；未找到返回 0。
#### `SuffixTree::LongestRepeatedSubstring`（方法）

```cpp
Int32 LongestRepeatedSubstring(String& out) const
```

求最长重复子串（至少出现两次的最长子串）。

- 参数 `out`：输出子串；无重复时清空。
- 返回：子串长度；无重复返回 0。
#### `SuffixTree::DistinctSubstrings`（方法）

```cpp
Int32 DistinctSubstrings() const
```

统计文本中不同子串的个数（不含空串）。

- 返回：不同子串数。
## ASL/Algorithms/ThreeSumCount.h

#### `ThreeSumCount`（类型）

```cpp
class ThreeSumCount final {
```

有序数组三数组合计数。

#### `ThreeSumCount::ThreeSumCount`（方法）

```cpp
ThreeSumCount()
```

静态类，禁止实例化。

#### `ThreeSumCount::CountLess`（方法）

```cpp
static SizeType CountLess(const Int64* sorted, SizeType count, Int64 limit) noexcept
```

统计 i<j<k 且三者之和小于阈值的组合数。

- 参数 `sorted`：升序数组。
- 参数 `count`：元素个数。
- 参数 `limit`：严格上界（和须小于该值）。
- 返回：组合数量。
#### `ThreeSumCount::CountEqual`（方法）

```cpp
static SizeType CountEqual(const Int64* sorted, SizeType count, Int64 target) noexcept
```

统计三数之和恰好等于目标的组合数。

- 参数 `sorted`：升序数组。
- 参数 `count`：元素个数。
- 参数 `target`：目标和。
- 返回：组合数量。
## ASL/Algorithms/TopKHeap.h

#### `TopKHeap`（类型）

```cpp
class TopKHeap final {
```

流式 Top-K 保留器：堆顶为当前最差元素，新元素只需与堆顶比较。

- 类型参数 `T`：元素类型，需可拷贝。
- 类型参数 `TCompare`：优先关系；compare(a, b) 为 true 表示 a 比 b 更优先。
#### `TopKHeap::TopKHeap`（方法）

```cpp
explicit TopKHeap(SizeType capacity) : capacity_(capacity)
```

按容量构造，并预分配 k 个槽位，避免后续 Push 扩容。

- 参数 `capacity`：保留的最大元素数；0 表示不保留但仍计数。
#### `TopKHeap::Push`（方法）

```cpp
bool Push(const T& value)
```

喂入一个元素（拷贝）。

- 参数 `value`：待喂入的元素。
- 返回：该元素是否进入了当前 TopK（未满时一律视为入选）。
#### `TopKHeap::Push`（方法）

```cpp
bool Push(T&& value)
```

喂入一个元素（移动）。

- 参数 `value`：待喂入的元素，入选时被移入堆。
- 返回：该元素是否进入了当前 TopK（未满时一律视为入选）。
#### `TopKHeap::Items`（方法）

```cpp
Collections::List<T> Items() const
```

取出当前结果，按「最优先」在前排列（默认 std::less 时从大到小）。

- 返回：排序后的结果副本；容量为 0 时为空。
#### `TopKHeap::TryKth`（方法）

```cpp
bool TryKth(UInt32 rank, T& out) const
```

查询第 k 名（1 基），不改变内部状态。

- 参数 `rank`：名次，从 1 开始。
- 参数 `out`：命中时写入该名次的元素；未命中不改动。
- 返回：rank 在 [1, Count()] 内返回 true，否则返回 false。
#### `TopKHeap::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量（保留上限）。

- 返回：构造时传入的 capacity。
#### `TopKHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前保留的元素个数（不会超过 Capacity）。

- 返回：堆内元素个数。
#### `TopKHeap::Seen`（方法）

```cpp
UInt64 Seen() const noexcept
```

累计喂入的元素个数（含被丢弃的）。

- 返回：自构造或上次 Clear 以来 Push 的调用次数。
#### `TopKHeap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

当前是否没有保留任何元素。

- 返回：Count() == 0 时返回 true。
#### `TopKHeap::Clear`（方法）

```cpp
void Clear() noexcept
```

清空结果，并把 Seen 计数归零；容量保持不变。

## ASL/Algorithms/TravelingSalesman.h

#### `TravelingSalesmanResult`（类型）

```cpp
struct TravelingSalesmanResult final {
```

TSP 求解结果。

#### `TravelingSalesmanResult::Found`（字段）

```cpp
bool Found = false
```

是否找到可行路径。

#### `TravelingSalesmanResult::Cost`（字段）

```cpp
double Cost = 0.0
```

路径总代价。

#### `TravelingSalesmanResult::Tour`（字段）

```cpp
std::vector<SizeType> Tour
```

访问序列，起点与终点均为 0。

#### `TravelingSalesman`（类型）

```cpp
class TravelingSalesman final {
```

旅行商问题求解器。

#### `TravelingSalesman::MaximumCities`（字段）

```cpp
static constexpr SizeType MaximumCities = 16
```

精确解支持的最大城市数。

#### `TravelingSalesman::TravelingSalesman`（方法）

```cpp
TravelingSalesman()
```

构造 `TravelingSalesman`：按参数初始化实例。

#### `TravelingSalesman::Solve`（方法）

```cpp
static bool Solve( const std::vector<std::vector<double>>& distance, TravelingSalesmanResult& result)
```

用 Held-Karp 精确求解。

- 参数 `distance`：n×n 距离矩阵，有限非负。
- 参数 `result`：输出结果。
- 返回：输入合法时返回 true（无可行路径时 Found=false）。
#### `TravelingSalesman::SolveNearestNeighbor`（方法）

```cpp
static bool SolveNearestNeighbor( const std::vector<std::vector<double>>& distance, TravelingSalesmanResult& result)
```

用最近邻构造一条启发式路径。

- 参数 `distance`：n×n 距离矩阵，有限非负。
- 参数 `result`：输出结果。
- 返回：输入合法时返回 true（无可行路径时 Found=false）。
## ASL/Algorithms/TreeIsomorphism.h

#### `TreeIsomorphism`（类型）

```cpp
class TreeIsomorphism final {
```

树同构工具。

#### `TreeIsomorphism::TreeIsomorphism`（方法）

```cpp
TreeIsomorphism()
```

构造 `TreeIsomorphism`：按参数初始化实例。

#### `TreeIsomorphism::IsTree`（方法）

```cpp
static bool IsTree( const std::vector<std::vector<SizeType>>& adjacency)
```

邻接表是否表示一棵树（连通、无自环、边数 n−1）。

#### `TreeIsomorphism::Centers`（方法）

```cpp
static std::vector<SizeType> Centers( const std::vector<std::vector<SizeType>>& adjacency)
```

树的中心（1 或 2 个，升序）；非法输入返回空表。

#### `TreeIsomorphism::RootedCanonical`（方法）

```cpp
static std::string RootedCanonical( const std::vector<std::vector<SizeType>>& adjacency, SizeType root)
```

以 root 为根的有根树规范形；非法输入返回空串。

#### `TreeIsomorphism::Canonical`（方法）

```cpp
static std::string Canonical( const std::vector<std::vector<SizeType>>& adjacency)
```

无根树规范形；非法输入返回空串。

#### `TreeIsomorphism::Isomorphic`（方法）

```cpp
static bool Isomorphic( const std::vector<std::vector<SizeType>>& left, const std::vector<std::vector<SizeType>>& right)
```

两棵无根树是否同构。

## ASL/Algorithms/TrieAndKeyValue.h

#### `TrieLite`（类型）

```cpp
class TrieLite final {
```

前缀树（26 小写字母）。

#### `TrieLite::Insert`（方法）

```cpp
void Insert(StringView word)
```

插入单词。

#### `TrieLite::Contains`（方法）

```cpp
bool Contains(StringView word) const noexcept
```

是否包含完整单词。

#### `TrieLite::CountWithPrefix`（方法）

```cpp
SizeType CountWithPrefix(StringView prefix) const noexcept
```

以 prefix 开头的单词数。

#### `TimestampedKeyValue`（类型）

```cpp
class TimestampedKeyValue final {
```

带时间戳的键值存储。

#### `TimestampedKeyValue::Put`（方法）

```cpp
void Put(Int32 key, Int32 value, Int32 time)
```

写入 (key,value)@time。

#### `TimestampedKeyValue::Get`（方法）

```cpp
Int32 Get(Int32 key, Int32 query) const noexcept
```

取 time<=query 的最后值；未找到返回 -1。

#### `RandomizedSetLite`（类型）

```cpp
class RandomizedSetLite final {
```

随机集合（确定性 LCG，便于对拍）。

#### `RandomizedSetLite::RandomizedSetLite`（方法）

```cpp
explicit RandomizedSetLite(UInt64 seed) : state_(seed)
```

构造。

- 参数 `seed`：随机种子。
#### `RandomizedSetLite::Insert`（方法）

```cpp
bool Insert(Int32 value)
```

插入（幂等）。

#### `RandomizedSetLite::Remove`（方法）

```cpp
bool Remove(Int32 value)
```

删除。

#### `RandomizedSetLite::Contains`（方法）

```cpp
bool Contains(Int32 value) const
```

是否包含。

#### `RandomizedSetLite::GetRandom`（方法）

```cpp
Int32 GetRandom()
```

确定性随机取元素；空集合返回 -1。

#### `RandomizedSetLite::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

#### `SortedSetLite`（类型）

```cpp
class SortedSetLite final {
```

有序集合（vector + lower_bound）。

#### `SortedSetLite::Add`（方法）

```cpp
void Add(Int32 value)
```

插入（幂等）。

#### `SortedSetLite::Contains`（方法）

```cpp
bool Contains(Int32 value) const noexcept
```

是否包含。

#### `SortedSetLite::LowerBound`（方法）

```cpp
Int32 LowerBound(Int32 value) const noexcept
```

第一个 >= value 的元素；无返回 -1。

#### `SortedSetLite::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

## ASL/Algorithms/UnionFind.h

#### `UnionFind`（类型）

```cpp
class UnionFind final {
```

并查集（Disjoint Set Union）：按大小合并 + 路径压缩，摊还 O(α(n))。

- 说明：集合用有根树表示，根即代表元。构造后每个元素自成一棵单节点树； Union 把一棵树的根挂到另一棵树的根下，Find 负责把访问路径压平。
#### `UnionFind::UnionFind`（方法）

```cpp
explicit UnionFind(SizeType count) : parents(count) , sizes(count, static_cast<SizeType>(1)) , componentCount(count)
```

构造一个包含 个单元素集合的并查集。

- 参数 `count`：元素个数，元素编号为 [0, count)。
- 说明：count 为 0 时得到空并查集，后续所有查询都会因越界而抛出。
#### `UnionFind::Find`（方法）

```cpp
SizeType Find(SizeType element)
```

查找元素所在集合的代表元，并对查找路径做压缩。

- 参数 `element`：元素编号，必须小于 Count()。
- 返回：该集合的根节点编号。
- 说明：采用两趟迭代：第一趟只读地走到根，第二趟把路径上所有节点的 parent 直接改成根。相比递归写法不会消耗 O(深度) 的栈帧，因此面对长链也 不会爆栈；同时首次 Find 就把整条路径压平，后续访问接近 O(1)。
- 异常 `Runtime::ArgumentOutOfRangeException`：element 越界。
#### `UnionFind::Union`（方法）

```cpp
bool Union(SizeType a, SizeType b)
```

合并两个元素所在的集合。

- 参数 `a`：第一个元素编号。
- 参数 `b`：第二个元素编号。
- 返回：两个集合原本不同、发生合并时返回 true；已同集合返回 false。
- 说明：按集合大小合并：把较小的树根挂到较大树根下，使树高保持 O(log n)。 若不做这一步，仅靠路径压缩在某些合并顺序下仍会退化成链。a == b 时 两个根相同，自然返回 false，无需特殊分支。
- 异常 `Runtime::ArgumentOutOfRangeException`：a 或 b 越界。
#### `UnionFind::Connected`（方法）

```cpp
bool Connected(SizeType a, SizeType b)
```

判断两个元素是否属于同一集合。

- 参数 `a`：第一个元素编号。
- 参数 `b`：第二个元素编号。
- 返回：同集合返回 true，否则返回 false。
- 说明：比较两个代表元即可；顺带触发路径压缩，后续查询更快。
- 异常 `Runtime::ArgumentOutOfRangeException`：a 或 b 越界。
#### `UnionFind::ComponentSize`（方法）

```cpp
SizeType ComponentSize(SizeType element)
```

获取元素所在集合的元素个数。

- 参数 `element`：元素编号，必须小于 Count()。
- 返回：该集合的大小（含 element 自身）。
- 说明：只有根节点保存有效的大小，所以先 Find 再读 sizes。
- 异常 `Runtime::ArgumentOutOfRangeException`：element 越界。
#### `UnionFind::ComponentCount`（方法）

```cpp
SizeType ComponentCount() const noexcept
```

获取当前连通分量（集合）的数量。

- 返回：互不相交的集合个数；初始等于 Count()，每次成功 Union 减一。
- 说明：用计数器增量维护，避免每次遍历统计，查询为 O(1)。
#### `UnionFind::Count`（方法）

```cpp
SizeType Count() const noexcept
```

获取元素总数。

- 返回：构造时传入的 count。
#### `UnionFind::Reset`（方法）

```cpp
void Reset() noexcept
```

把并查集恢复为"每个元素各成一个集合"的初始状态。

- 说明：不释放缓冲区，只重写 parent / size 并重置计数，适合在循环中复用 同一个对象（例如对多张图的边集反复跑 Kruskal），避免反复分配。
## ASL/Algorithms/UniqueInPlace.h

#### `UniqueInPlace`（类型）

```cpp
class UniqueInPlace final {
```

有序数组原地去重工具。

#### `UniqueInPlace::UniqueInPlace`（方法）

```cpp
UniqueInPlace()
```

静态类，禁止实例化。

#### `UniqueInPlace::Apply`（方法）

```cpp
static SizeType Apply(Int32* data, SizeType count)
```

对升序数组原地去重，返回去重后的长度。

- 参数 `data`：已排序数组，允许被改写。
- 参数 `count`：元素个数。
- 返回：去重后的元素个数。
## ASL/Algorithms/ZAlgorithm.h

#### `ZAlgorithm`（类型）

```cpp
class ZAlgorithm final {
```

Z-function 与派生查询，无状态工具类。

#### `ZAlgorithm::ZAlgorithm`（方法）

```cpp
ZAlgorithm()
```

构造 `ZAlgorithm`：按参数初始化实例。

#### `ZAlgorithm::Compute`（方法）

```cpp
static void Compute(const String& text, Collections::List<SizeType>& z)
```

计算 Z 数组。

- 参数 `text`：输入文本。
- 参数 `z`：输出容器，长度等于 。
- 说明：维护当前最右 Z-box [left, right)：当 i 在框内时，Z[i] 至少是 min(Z[i-left], right-i)，之后从框右端继续暴力扩展，因此每个字符 至多被比较一次。
#### `ZAlgorithm::FindAll`（方法）

```cpp
static SizeType FindAll(const String& text, const String& pattern, Collections::List<SizeType>& positions, String& error)
```

查找模式在文本中的全部出现位置。

- 参数 `text`：文本。
- 参数 `pattern`：模式，不能为空。
- 参数 `positions`：输出起始位置容器。
- 参数 `error`：失败原因；成功时清空。
- 返回：命中数量。
- 说明：构造 "pattern + 分隔符 + text" 的 Z 数组，分隔符必须是输入中不会出现的字节； 这里动态选择一个不在两个串中出现的字节，避免把 ASCII 控制字符写死成哨兵。
#### `ZAlgorithm::LongestCommonPrefix`（方法）

```cpp
static SizeType LongestCommonPrefix(const String& first, const String& second)
```

求两个字符串的最长公共前缀长度。

- 参数 `first`：第一个串。
- 参数 `second`：第二个串。
- 返回：公共前缀长度。
#### `ZAlgorithm::FindPeriods`（方法）

```cpp
static void FindPeriods(const String& text, Collections::List<SizeType>& periods)
```

求字符串的所有周期长度（正整数 p 使 s[i] == s[i+p]）。

- 参数 `text`：输入串。
- 参数 `periods`：输出周期长度，升序。
- 说明：由 Z 数组可判定 p 是周期当且仅当 Z[p] >= n-p：即 s[0..n-p-1] 与 s[p..n-1] 完全重合。错误写法 Z[n-p] >= p 只比较首尾两小段—— "bbbcdcdddad" 的 Z[1] = 2 会误判周期 10，而 s[0] != s[10]。
#### `ZAlgorithm::IsPeriodic`（方法）

```cpp
static bool IsPeriodic(const String& text)
```

判断字符串是否是某个更短串的重复。

- 参数 `text`：输入串。
- 返回：存在小于长度的周期返回 true。
#### `ZAlgorithm::ShortestPeriod`（方法）

```cpp
static SizeType ShortestPeriod(const String& text)
```

求最短周期长度。

- 参数 `text`：输入串。
- 返回：最短周期；无周期时返回串长。
## Extension/Algorithms/ArraySweepClassics.h

#### `ArraySweepClassics`（类型）

```cpp
class ArraySweepClassics final {
```

数组扫描经典问题求解器。

#### `ArraySweepClassics::ArraySweepClassics`（方法）

```cpp
ArraySweepClassics()
```

静态工具类：禁止构造。

#### `ArraySweepClassics::ShortestUnsortedSubarray`（方法）

```cpp
static SizeType ShortestUnsortedSubarray(const Int32* values, SizeType count)
```

最短无序连续子数组长度。

#### `ArraySweepClassics::MaxChunksToSorted`（方法）

```cpp
static SizeType MaxChunksToSorted(const Int32* permutation, SizeType count)
```

0..n-1 排列最多可分块数。

#### `ArraySweepClassics::CarPooling`（方法）

```cpp
static bool CarPooling(const Int32* trips, SizeType count, Int32 capacity)
```

拼车容量校验。

- 返回：任何时刻不超载返回 true。
#### `ArraySweepClassics::MinRefuelStops`（方法）

```cpp
static Int64 MinRefuelStops(const Int32* stations, SizeType count, Int32 startFuel, Int32 target)
```

最少加油次数。

- 返回：最少次数；无法到达返回 -1。
## Extension/Algorithms/ArrayTwoPointer.h

#### `ArrayTwoPointer`（类型）

```cpp
class ArrayTwoPointer final {
```

数组双指针算法。

#### `ArrayTwoPointer::ArrayTwoPointer`（方法）

```cpp
ArrayTwoPointer()
```

静态工具类：禁止构造。

#### `ArrayTwoPointer::CountThreeSum`（方法）

```cpp
static SizeType CountThreeSum(const Int32* values, SizeType count)
```

和为 0 的不重复三元组个数。

#### `ArrayTwoPointer::MaxWaterArea`（方法）

```cpp
static Int64 MaxWaterArea(const Int32* heights, SizeType count) noexcept
```

盛水容器最大面积。

#### `ArrayTwoPointer::SortColors`（方法）

```cpp
static void SortColors(Int32* values, SizeType count) noexcept
```

颜色分类（0/1/2 原地排序）。

#### `ArrayTwoPointer::MoveZeroes`（方法）

```cpp
static void MoveZeroes(Int32* values, SizeType count) noexcept
```

把所有 0 移到末尾，保持非零相对顺序。

#### `ArrayTwoPointer::MergeSortedInPlace`（方法）

```cpp
static void MergeSortedInPlace(Int32* first, SizeType firstCount, const Int32* second, SizeType secondCount) noexcept
```

原地合并两个有序数组（第一个数组尾部预留空间）。

- 参数 `first`：数组 1（容量 >= m+n）。
- 参数 `firstCount`：数组 1 有效元素数 m。
- 参数 `second`：数组 2。
- 参数 `secondCount`：数组 2 元素数 n。
#### `ArrayTwoPointer::RotateRight`（方法）

```cpp
static void RotateRight(Int32* values, SizeType count, SizeType positions) noexcept
```

右旋 k 位（三次反转，O(1) 空间）。

## Extension/Algorithms/BacktrackingClassics.h

#### `BacktrackingClassics`（类型）

```cpp
class BacktrackingClassics final {
```

回溯类经典问题。

#### `BacktrackingClassics::BacktrackingClassics`（方法）

```cpp
BacktrackingClassics()
```

静态工具类：禁止构造。

#### `BacktrackingClassics::CountDistinctPermutations`（方法）

```cpp
static SizeType CountDistinctPermutations(StringView text)
```

去重全排列个数。

#### `BacktrackingClassics::CountCombinationSums`（方法）

```cpp
static Int64 CountCombinationSums(const Int32* values, SizeType count, Int32 target)
```

和为 target 的组合个数（元素可重复使用）。

#### `BacktrackingClassics::CountDistinctSubsets`（方法）

```cpp
static Int64 CountDistinctSubsets(const Int32* values, SizeType count)
```

不同子集个数（含空集）。

#### `BacktrackingClassics::CountNQueens`（方法）

```cpp
static SizeType CountNQueens(SizeType n)
```

N 皇后方案数。

#### `BacktrackingClassics::CountValidParentheses`（方法）

```cpp
static Int64 CountValidParentheses(SizeType pairs)
```

n 对括号的合法序列个数（Catalan 数）。

#### `BacktrackingClassics::WordSearchExists`（方法）

```cpp
static bool WordSearchExists(const char* cells, SizeType rows, SizeType columns, StringView word)
```

网格中是否存在一条路径拼出 word。

- 参数 `cells`：行主序字符网格。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `word`：目标词。
## Extension/Algorithms/BinPacking.h

#### `BinPacking`（类型）

```cpp
class BinPacking final {
```

一维装箱算法集。

#### `BinPacking::Invalid`（字段）

```cpp
static constexpr UInt32 Invalid = 0xFFFFFFFFu
```

非法输入/超出精确解规模的返回值。

#### `BinPacking::MaxExactItems`（字段）

```cpp
static constexpr UInt32 MaxExactItems = 12
```

精确最优支持的最大非零物品数。

#### `BinPacking::FirstFitDecreasing`（方法）

```cpp
static UInt32 FirstFitDecreasing(const UInt32* items, SizeType count, UInt32 capacity)
```

首次适应递减（First Fit Decreasing）。

- 参数 `items`：物品重量数组。
- 参数 `count`：物品个数。
- 参数 `capacity`：每个箱子的容量。
- 返回：使用的箱子数；非法返回 `Invalid`。
#### `BinPacking::BestFitDecreasing`（方法）

```cpp
static UInt32 BestFitDecreasing(const UInt32* items, SizeType count, UInt32 capacity)
```

最佳适应递减（Best Fit Decreasing）。

- 参数 `items`：物品重量数组。
- 参数 `count`：物品个数。
- 参数 `capacity`：每个箱子的容量。
- 返回：使用的箱子数；非法返回 `Invalid`。
#### `BinPacking::LowerBound`（方法）

```cpp
static UInt32 LowerBound(const UInt32* items, SizeType count, UInt32 capacity)
```

装箱数下界：总重量下界与"超过半容量物品数"取最大。

- 参数 `items`：物品重量数组。
- 参数 `count`：物品个数。
- 参数 `capacity`：每个箱子的容量。
- 返回：下界；非法返回 `Invalid`。
#### `BinPacking::Optimal`（方法）

```cpp
static UInt32 Optimal(const UInt32* items, SizeType count, UInt32 capacity)
```

小规模精确最优（子集 DP）。

- 参数 `items`：物品重量数组。
- 参数 `count`：物品个数。
- 参数 `capacity`：每个箱子的容量。
- 返回：最少箱子数；非法或非零物品超过 12 返回 `Invalid`。
## Extension/Algorithms/BinarySearchClassics.h

#### `BinarySearchClassics`（类型）

```cpp
class BinarySearchClassics final {
```

二分与选择算法。

#### `BinarySearchClassics::BinarySearchClassics`（方法）

```cpp
BinarySearchClassics()
```

静态工具类：禁止构造。

#### `BinarySearchClassics::SearchRotated`（方法）

```cpp
static Int32 SearchRotated(const Int32* values, SizeType count, Int32 target) noexcept
```

在旋转有序数组中搜索目标下标（无则 -1）。

#### `BinarySearchClassics::LowerBound`（方法）

```cpp
static SizeType LowerBound(const Int32* values, SizeType count, Int32 target) noexcept
```

第一个大于等于 target 的下标（无则 count）。

#### `BinarySearchClassics::UpperBoundIndex`（方法）

```cpp
static Int32 UpperBoundIndex(const Int32* values, SizeType count, Int32 target) noexcept
```

最后一个小于等于 target 的下标（无则 -1）。

#### `BinarySearchClassics::QuickSelect`（方法）

```cpp
static Int32 QuickSelect(Int32* values, SizeType count, SizeType k)
```

第 k 大元素（k 从 1 起）。

#### `BinarySearchClassics::SpiralOrder`（方法）

```cpp
static SizeType SpiralOrder(const Int32* cells, SizeType rows, SizeType columns, Int32* output) noexcept
```

螺旋顺序输出矩阵元素。

- 参数 `cells`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `output`：输出（容量 >= rows*columns）。
- 返回：输出元素数。
#### `BinarySearchClassics::Rotate90`（方法）

```cpp
static void Rotate90(const Int32* cells, SizeType size, Int32* output) noexcept
```

矩阵顺时针旋转 90 度。

- 参数 `cells`：n*n 行主序。
- 参数 `size`：阶数。
- 参数 `output`：输出 n*n。
## Extension/Algorithms/BinaryTreeClassics.h

#### `BinaryTreeClassics`（类型）

```cpp
class BinaryTreeClassics final {
```

二叉树算法集（层序扁平数组表示）。

#### `BinaryTreeClassics::NullValue`（字段）

```cpp
static constexpr Int32 NullValue = -999999
```

空节点哨兵值。

#### `BinaryTreeClassics::BinaryTreeClassics`（方法）

```cpp
BinaryTreeClassics()
```

静态工具类：禁止构造。

#### `BinaryTreeClassics::Left`（方法）

```cpp
static Int32 Left(const Int32* tree, SizeType size, SizeType index) noexcept
```

取左孩子值（越界/空返回哨兵）。

#### `BinaryTreeClassics::Right`（方法）

```cpp
static Int32 Right(const Int32* tree, SizeType size, SizeType index) noexcept
```

取右孩子值。

#### `BinaryTreeClassics::IsSameTree`（方法）

```cpp
static bool IsSameTree(const Int32* first, SizeType firstSize, const Int32* second, SizeType secondSize, SizeType index = 0) noexcept
```

两棵树是否相同。

#### `BinaryTreeClassics::IsSymmetric`（方法）

```cpp
static bool IsSymmetric(const Int32* tree, SizeType size) noexcept
```

树是否镜像对称。

#### `BinaryTreeClassics::IsValidBst`（方法）

```cpp
static bool IsValidBst(const Int32* tree, SizeType size) noexcept
```

是否为合法 BST（严格不等，无重复）。

#### `BinaryTreeClassics::LowestCommonAncestor`（方法）

```cpp
static Int32 LowestCommonAncestor(const Int32* tree, SizeType size, Int32 first, Int32 second) noexcept
```

最近公共祖先的值；不存在返回 NullValue。

#### `BinaryTreeClassics::KthSmallest`（方法）

```cpp
static Int32 KthSmallest(const Int32* tree, SizeType size, SizeType k) noexcept
```

中序第 k 小（k 从 1 起）；越界返回 NullValue。

#### `BinaryTreeClassics::HasPathSum`（方法）

```cpp
static bool HasPathSum(const Int32* tree, SizeType size, Int32 target) noexcept
```

是否存在根到叶路径其和等于 target。

#### `BinaryTreeClassics::LevelOrder`（方法）

```cpp
static SizeType LevelOrder(const Int32* tree, SizeType size, Int32* output, SizeType capacity) noexcept
```

层序遍历（跳过空节点）。

- 参数 `tree`：树。
- 参数 `size`：数组长度。
- 参数 `output`：输出数组。
- 参数 `capacity`：输出容量。
- 返回：输出节点数。
#### `BinaryTreeClassics::MaxDepth`（方法）

```cpp
static SizeType MaxDepth(const Int32* tree, SizeType size) noexcept
```

最大深度（空树 0）。

## Extension/Algorithms/BitClassics.h

#### `BitClassics`（类型）

```cpp
class BitClassics final {
```

位运算经典技巧。

#### `BitClassics::BitClassics`（方法）

```cpp
BitClassics()
```

静态工具类：禁止构造。

#### `BitClassics::SingleNumbers`（方法）

```cpp
static void SingleNumbers(const Int32* numbers, SizeType count, Int32& first, Int32& second) noexcept
```

找出只出现一次的两个数（其余均出现两次）。

- 参数 `numbers`：整数数组。
- 参数 `count`：元素数。
- 参数 `first`：输出较小的。
- 参数 `second`：输出较大的。
#### `BitClassics::IsPowerOfThree`（方法）

```cpp
static bool IsPowerOfThree(Int32 value) noexcept
```

是否为 3 的幂。

- 参数 `value`：值。
- 返回：是返回 true。
#### `BitClassics::RangeBitwiseAnd`（方法）

```cpp
static Int32 RangeBitwiseAnd(Int32 left, Int32 right) noexcept
```

[left, right] 内所有数的按位与。

- 参数 `left`：左端。
- 参数 `right`：右端。
- 返回：按位与结果。
#### `BitClassics::MissingNumber`（方法）

```cpp
static Int32 MissingNumber(const Int32* numbers, SizeType count) noexcept
```

求 [0,n] 中缺失的那个数。

- 参数 `numbers`：长度为 n 的数组，元素取自 0..n。
- 参数 `count`：数组长度 n。
- 返回：缺失数；非法输入返回 -1。
## Extension/Algorithms/BitonicSort.h

#### `BitonicSort`（类型）

```cpp
class BitonicSort final {
```

双调排序网络。

- 类型参数 `T`：元素类型（可复制）。
- 类型参数 `Compare`：严格弱序比较器。
#### `BitonicSort::IsPowerOfTwo`（方法）

```cpp
static bool IsPowerOfTwo(SizeType count) noexcept
```

判断长度是否为 2 的幂（0 不是）。

- 参数 `count`：长度。
- 返回：是 2 的幂返回 true。
#### `BitonicSort::SortPowerOfTwo`（方法）

```cpp
static bool SortPowerOfTwo(T* data, SizeType count, Compare compare = Compare{})
```

就地排序长度为 2 的幂的数组。

- 参数 `data`：数组。
- 参数 `count`：长度，必须是 2 的幂。
- 参数 `compare`：比较器。
- 返回：长度合法返回 true；否则不改动数据并返回 false。
#### `BitonicSort::Sort`（方法）

```cpp
static void Sort(T* data, SizeType count, Compare compare = Compare{})
```

排序任意长度数组（一次填充到 2 的幂）。

- 参数 `data`：数组。
- 参数 `count`：长度；0 时直接返回。
- 参数 `compare`：比较器。
## Extension/Algorithms/CandyDistribution.h

#### `CandyDistribution`（类型）

```cpp
class CandyDistribution final {
```

分发糖果求解器。

#### `CandyDistribution::MinimumCandies`（方法）

```cpp
static Int64 MinimumCandies(const Int64* ratings, SizeType count)
```

评分约束下的最少糖果总数。

- 参数 `ratings`：每个孩子的评分。
- 参数 `count`：孩子个数。
- 返回：最少糖果总数；输入为空或非法返回 0。
#### `CandyDistribution::BuildDistribution`（方法）

```cpp
static Int64 BuildDistribution(const Int64* ratings, SizeType count, UInt32* candies)
```

输出每个孩子的糖果数，并返回总数。

- 参数 `ratings`：每个孩子的评分。
- 参数 `count`：孩子个数。
- 参数 `candies`：输出数组，至少 `count` 项。
- 返回：糖果总数；输入非法或输出为空返回 0 且不写内容。
## Extension/Algorithms/ConsecutiveSequence.h

#### `ConsecutiveSequence`（类型）

```cpp
class ConsecutiveSequence final {
```

最长连续序列。

#### `ConsecutiveSequence::ConsecutiveSequence`（方法）

```cpp
ConsecutiveSequence()
```

静态工具类：禁止构造。

#### `ConsecutiveSequence::Longest`（方法）

```cpp
static SizeType Longest(const Int32* values, SizeType count) noexcept
```

求最长连续整数段长度。

- 参数 `values`：整数数组。
- 参数 `count`：元素数。
- 返回：长度。
## Extension/Algorithms/DpClassicsII.h

#### `DpClassicsII`（类型）

```cpp
class DpClassicsII final {
```

动态规划进阶。

#### `DpClassicsII::DpClassicsII`（方法）

```cpp
DpClassicsII()
```

静态工具类：禁止构造。

#### `DpClassicsII::CountGroups`（方法）

```cpp
static Int64 CountGroups(const char* const* strings, SizeType stringCount, SizeType maxZeros, SizeType maxOnes)
```

统计最多用 maxZeros 个 0 与 maxOnes 个 1 的字符串数。

- 参数 `strings`：01 字符串数组。
- 参数 `stringCount`：字符串数。
- 参数 `maxZeros`：0 的容量。
- 参数 `maxOnes`：1 的容量。
- 返回：方案数。
#### `DpClassicsII::CountTargetSums`（方法）

```cpp
static Int64 CountTargetSums(const Int32* values, SizeType count, Int32 target)
```

目标和方案数（给每个数加 + 或 -，和为 target）。

- 参数 `values`：数值数组。
- 参数 `count`：元素数。
- 参数 `target`：目标和（可负）。
- 返回：方案数。
#### `DpClassicsII::LastStoneWeightII`（方法）

```cpp
static Int32 LastStoneWeightII(const Int32* stones, SizeType count) noexcept
```

最后一块石头的最小剩余重量（子集和）。

- 参数 `stones`：石头重量。
- 参数 `count`：石头数。
- 返回：最小剩余重量。
#### `DpClassicsII::BurstBalloons`（方法）

```cpp
static Int64 BurstBalloons(const Int32* values, SizeType count) noexcept
```

戳气球最大得分（区间 DP）。

- 参数 `values`：气球分值。
- 参数 `count`：气球数。
- 返回：最大得分。
## Extension/Algorithms/DynamicProgrammingClassics.h

#### `DynamicProgrammingClassics`（类型）

```cpp
class DynamicProgrammingClassics final {
```

动态规划经典题。

#### `DynamicProgrammingClassics::DynamicProgrammingClassics`（方法）

```cpp
DynamicProgrammingClassics()
```

静态工具类：禁止构造。

#### `DynamicProgrammingClassics::LISLength`（方法）

```cpp
static SizeType LISLength(const Int32* values, SizeType count) noexcept
```

最长严格递增子序列长度。

#### `DynamicProgrammingClassics::LISCount`（方法）

```cpp
static Int64 LISCount(const Int32* values, SizeType count) noexcept
```

最长严格递增子序列的个数。

#### `DynamicProgrammingClassics::LCSLength`（方法）

```cpp
static SizeType LCSLength(StringView first, StringView second)
```

最长公共子序列长度。

#### `DynamicProgrammingClassics::EditDistance`（方法）

```cpp
static SizeType EditDistance(StringView first, StringView second)
```

Levenshtein 编辑距离。

#### `DynamicProgrammingClassics::MatrixChainCost`（方法）

```cpp
static Int64 MatrixChainCost(const SizeType* dimensions, SizeType count) noexcept
```

矩阵链乘法的最小标量乘法次数。

- 参数 `dimensions`：维度数组（n 个矩阵有 n+1 个维度）。
- 参数 `count`：矩阵个数。
#### `DynamicProgrammingClassics::StoneMergeCost`（方法）

```cpp
static Int64 StoneMergeCost(const Int32* stones, SizeType count) noexcept
```

相邻石子合并的最小代价。

- 参数 `stones`：石子堆大小数组。
- 参数 `count`：堆数。
## Extension/Algorithms/EggDropping.h

#### `EggDropping`（类型）

```cpp
class EggDropping final {
```

鸡蛋掉落求解器。

#### `EggDropping::Invalid`（字段）

```cpp
static constexpr UInt32 Invalid = 0xFFFFFFFFu
```

无解时返回的试验次数哨兵。

#### `EggDropping::MaxFloors`（方法）

```cpp
static UInt64 MaxFloors(UInt32 eggs, UInt32 trials) noexcept
```

给定蛋数与试验次数可覆盖的最大楼层数。

- 参数 `eggs`：鸡蛋数。
- 参数 `trials`：试验次数。
- 返回：`Σ_{i=1..min(eggs,trials)} C(trials, i)`，溢出时饱和。
#### `EggDropping::MinTrials`（方法）

```cpp
static UInt32 MinTrials(UInt32 floors, UInt32 eggs) noexcept
```

确定临界楼层所需的最少试验次数。

- 参数 `floors`：楼层数。
- 参数 `eggs`：鸡蛋数。
- 返回：最少试验次数；`eggs == 0` 且 `floors > 0` 返回 `Invalid`。
## Extension/Algorithms/FlowShopScheduling.h

#### `FlowShopTask`（类型）

```cpp
struct FlowShopTask final {
```

两机流水作业任务：Id 用于回查，加工时间按非负处理。

#### `FlowShopTask::First`（字段）

```cpp
Int64 First
```

机器 1 的加工时间。

#### `FlowShopTask::Second`（字段）

```cpp
Int64 Second
```

机器 2 的加工时间。

#### `FlowShopTask::Id`（字段）

```cpp
SizeType Id
```

调用方标识，仅用于相同加工时间时的稳定排序。

#### `FlowShopPlan`（类型）

```cpp
struct FlowShopPlan final {
```

流水作业计划：任务顺序与总完工时间。

#### `FlowShopPlan::Order`（字段）

```cpp
Collections::List<SizeType> Order
```

任务下标顺序（按 Johnson 规则）。

#### `FlowShopPlan::Makespan`（字段）

```cpp
Int64 Makespan
```

总完工时间（makespan）。

#### `FlowShopScheduling`（类型）

```cpp
class FlowShopScheduling final {
```

两机流水作业调度算法。

#### `FlowShopScheduling::FlowShopScheduling`（方法）

```cpp
FlowShopScheduling()
```

静态工具类：禁止构造。

#### `FlowShopScheduling::JohnsonOrder`（方法）

```cpp
static SizeType JohnsonOrder(const FlowShopTask* tasks, SizeType count, SizeType* order, SizeType capacity) noexcept
```

Johnson 规则：生成最短总完工时间的任务顺序。

- 参数 `tasks`：任务数组；First/Second 为负时按 0 处理。
- 参数 `count`：任务个数。
- 参数 `order`：输出原始下标，长度至少为 count。
- 参数 `capacity`：order 可写入的个数。
- 返回：写入的顺序长度；输入非法或容量不足时返回 0。
#### `FlowShopScheduling::Makespan`（方法）

```cpp
static bool Makespan(const FlowShopTask* tasks, SizeType taskCount, const SizeType* order, SizeType count, Int64& makespan) noexcept
```

按给定顺序计算两台机器的完工时间。

- 参数 `tasks`：任务数组。
- 参数 `taskCount`：任务数组长度。
- 参数 `order`：任务下标顺序（0 基数组下标）。
- 参数 `count`：顺序长度。
- 参数 `makespan`：输出总完工时间。
- 返回：顺序全部有效时返回 true；任一下标越界返回 false。
#### `FlowShopScheduling::OptimalPlan`（方法）

```cpp
static FlowShopPlan OptimalPlan(const FlowShopTask* tasks, SizeType count)
```

直接返回 Johnson 规则下的最优计划（含顺序与 makespan）。

- 参数 `tasks`：任务数组。
- 参数 `count`：任务个数。
- 返回：任务下标顺序与总完工时间；空输入返回空计划。
## Extension/Algorithms/GameOfLife.h

#### `GameOfLife`（类型）

```cpp
class GameOfLife final {
```

Conway 生命游戏引擎。

#### `GameOfLife::GameOfLife`（方法）

```cpp
GameOfLife(UInt32 width, UInt32 height, bool toroidal = false) : width_(width) , height_(height) , toroidal_(toroidal) , cells_(static_cast<SizeType>(width) * height, 0)
```

构造棋盘。

- 参数 `width`：宽。
- 参数 `height`：高。
- 参数 `toroidal`：是否使用环面边界。
#### `GameOfLife::Clear`（方法）

```cpp
void Clear()
```

清空所有细胞并重置代数。

#### `GameOfLife::Set`（方法）

```cpp
void Set(UInt32 x, UInt32 y, bool alive)
```

设置一个格子的状态（越界忽略）。

- 参数 `x`：列。
- 参数 `y`：行。
- 参数 `alive`：是否存活。
#### `GameOfLife::Alive`（方法）

```cpp
bool Alive(UInt32 x, UInt32 y) const noexcept
```

查询一个格子的状态（越界为 false）。

#### `GameOfLife::Step`（方法）

```cpp
void Step()
```

推进一步。

#### `GameOfLife::StepN`（方法）

```cpp
void StepN(UInt32 steps)
```

连续步进若干代。

- 参数 `steps`：步数。
#### `GameOfLife::Population`（方法）

```cpp
UInt32 Population() const noexcept
```

当前存活细胞数。

#### `GameOfLife::Width`（方法）

```cpp
UInt32 Width() const noexcept
```

宽度。

#### `GameOfLife::Height`（方法）

```cpp
UInt32 Height() const noexcept
```

高度。

#### `GameOfLife::Toroidal`（方法）

```cpp
bool Toroidal() const noexcept
```

是否环面边界。

#### `GameOfLife::Generation`（方法）

```cpp
UInt32 Generation() const noexcept
```

已步进代数。

## Extension/Algorithms/GameTheoryClassics.h

#### `GameTheoryClassics`（类型）

```cpp
class GameTheoryClassics final {
```

博弈经典问题求解器。

#### `GameTheoryClassics::GameTheoryClassics`（方法）

```cpp
GameTheoryClassics()
```

静态工具类：禁止构造。

#### `GameTheoryClassics::NimWins`（方法）

```cpp
static bool NimWins(const UInt64* piles, SizeType count) noexcept
```

Nim 游戏先手是否必胜。

- 参数 `piles`：每堆石子数。
- 参数 `count`：堆数。
- 返回：先手必胜返回 true；输入为空或非法返回 false。
#### `GameTheoryClassics::StoneGameFirstWins`（方法）

```cpp
static bool StoneGameFirstWins(const Int64* piles, SizeType count)
```

石子游戏先手是否不输。

- 参数 `piles`：每堆石子数（偶数堆）。
- 参数 `count`：堆数。
- 返回：先手差值 >= 0 返回 true；输入为空或非法返回 false。
## Extension/Algorithms/GasStation.h

#### `GasStation`（类型）

```cpp
class GasStation final {
```

加油站环行求解器。

#### `GasStation::InvalidFuel`（字段）

```cpp
static constexpr Int64 InvalidFuel = -1
```

输入非法时的初始燃料哨兵。

#### `GasStation::CanCompleteCircuit`（方法）

```cpp
static SizeType CanCompleteCircuit(const Int64* gas, const Int64* cost, SizeType count) noexcept
```

找出能绕环路一周的起点。

- 参数 `gas`：各站加油量。
- 参数 `cost`：各站到下一站的耗油量。
- 参数 `count`：站数。
- 返回：可行起点下标；不可行或输入非法返回 `Unreachable`。
#### `GasStation::MinimumInitialFuel`（方法）

```cpp
static Int64 MinimumInitialFuel(const Int64* gas, const Int64* cost, SizeType count) noexcept
```

从 0 号站出发绕行一周所需的最少初始燃料。

- 参数 `gas`：各站加油量。
- 参数 `cost`：各站到下一站的耗油量。
- 参数 `count`：站数。
- 返回：最大前缀亏空；空输入返回 0，输入非法返回 `InvalidFuel`。
## Extension/Algorithms/GreedyIntervalClassics.h

#### `GreedyIntervalClassics`（类型）

```cpp
class GreedyIntervalClassics final {
```

贪心区间算法。

#### `GreedyIntervalClassics::GreedyIntervalClassics`（方法）

```cpp
GreedyIntervalClassics()
```

静态工具类：禁止构造。

#### `GreedyIntervalClassics::ReconstructQueue`（方法）

```cpp
static void ReconstructQueue(const Int32* people, SizeType count, Int32* output)
```

重建队列 (h,k)。

- 参数 `people`：输入 (h,k) 对，扁平存储。
- 参数 `count`：人数。
- 参数 `output`：输出 (h,k) 对。
#### `GreedyIntervalClassics::EraseOverlapIntervals`（方法）

```cpp
static SizeType EraseOverlapIntervals(const Int32* intervals, SizeType count) noexcept
```

为消除重叠需移除的最少区间数。

- 参数 `intervals`：扁平 [start,end] 对。
- 参数 `count`：区间数。
- 返回：最少移除数。
#### `GreedyIntervalClassics::MinArrowsToBurstBalloons`（方法）

```cpp
static SizeType MinArrowsToBurstBalloons(const Int32* points, SizeType count) noexcept
```

戳破所有气球所需的最少箭数。

- 参数 `points`：扁平 [start,end] 对。
- 参数 `count`：气球数。
- 返回：最少箭数。
#### `GreedyIntervalClassics::BoatsToSavePeople`（方法）

```cpp
static SizeType BoatsToSavePeople(const Int32* people, SizeType count, Int32 limit) noexcept
```

所需最少船数（每船最多两人）。

- 参数 `people`：人体重数组。
- 参数 `count`：人数。
- 参数 `limit`：每船重量上限。
- 返回：船数。
## Extension/Algorithms/GridComponentClassics.h

#### `GridComponentClassics`（类型）

```cpp
class GridComponentClassics final {
```

网格连通经典问题求解器。

#### `GridComponentClassics::GridComponentClassics`（方法）

```cpp
GridComponentClassics()
```

静态工具类：禁止构造。

#### `GridComponentClassics::RottingOranges`（方法）

```cpp
static Int32 RottingOranges(const Int32* grid, SizeType rows, SizeType cols)
```

腐烂橘子扩散时间。

- 参数 `grid`：0 空 / 1 新鲜 / 2 腐烂。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：全部腐烂所需分钟；不可能返回 -1。
#### `GridComponentClassics::ShortestBridge`（方法）

```cpp
static Int32 ShortestBridge(const Int32* grid, SizeType rows, SizeType cols)
```

连接两座岛的最少填海格数。

- 参数 `grid`：0 水 / 1 陆。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：最少填海数；非法或岛数不为 2 返回 -1。
#### `GridComponentClassics::PacificAtlantic`（方法）

```cpp
static SizeType PacificAtlantic(const Int32* heights, SizeType rows, SizeType cols)
```

同时流向太平洋与大西洋的格子数。

- 参数 `heights`：高度数组。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：格子数；空输入返回 0。
#### `GridComponentClassics::MaxIslandArea`（方法）

```cpp
static SizeType MaxIslandArea(const Int32* grid, SizeType rows, SizeType cols)
```

最大四连通岛屿面积。

- 参数 `grid`：0 水 / 1 陆。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：最大面积；空输入或全水返回 0。
## Extension/Algorithms/GridPathClassics.h

#### `GridPathClassics`（类型）

```cpp
class GridPathClassics final {
```

网格与图路径算法。

#### `GridPathClassics::GridPathClassics`（方法）

```cpp
GridPathClassics()
```

静态工具类：禁止构造。

#### `GridPathClassics::GridShortestPath`（方法）

```cpp
static Int32 GridShortestPath(const Int32* cells, SizeType rows, SizeType columns) noexcept
```

网格最短路径（左上到右下，0 通路 1 障碍）。

#### `GridPathClassics::IslandPerimeter`（方法）

```cpp
static Int32 IslandPerimeter(const Int32* cells, SizeType rows, SizeType columns) noexcept
```

岛屿周长（1 陆地 0 水）。

#### `GridPathClassics::WidestPath`（方法）

```cpp
static Int32 WidestPath(const Int32* edges, SizeType edgeCount, SizeType nodeCount, SizeType source, SizeType target) noexcept
```

最大瓶颈路径：最大化路径上最小的边权（无则返回 -1）。

- 参数 `edges`：扁平三元组 (u, v, weight)。
- 参数 `edgeCount`：边数。
- 参数 `nodeCount`：节点数。
- 参数 `source`：起点。
- 参数 `target`：终点。
#### `GridPathClassics::CountWordsWithPrefix`（方法）

```cpp
static SizeType CountWordsWithPrefix(const char* const* words, SizeType wordCount, StringView prefix) noexcept
```

统计以 prefix 开头的词数（线性扫描）。

## Extension/Algorithms/GridSearchClassics.h

#### `GridSearchClassics`（类型）

```cpp
class GridSearchClassics final {
```

网格与隐式图搜索。

#### `GridSearchClassics::GridSearchClassics`（方法）

```cpp
GridSearchClassics()
```

静态工具类：禁止构造。

#### `GridSearchClassics::WordLadderLength`（方法）

```cpp
static Int32 WordLadderLength(StringView beginWord, StringView endWord, const char* const* words, SizeType wordCount)
```

单词接龙最短步数。

- 参数 `beginWord`：起点。
- 参数 `endWord`：终点。
- 参数 `words`：词典数组。
- 参数 `wordCount`：词典大小。
- 返回：步数；不可达返回 -1。
#### `GridSearchClassics::CountIslands`（方法）

```cpp
static SizeType CountIslands(const Int32* grid, SizeType rows, SizeType columns) noexcept
```

岛屿数量。

- 参数 `grid`：行主序 0/1 网格。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 返回：岛屿数。
#### `GridSearchClassics::CountSurroundedRegions`（方法）

```cpp
static SizeType CountSurroundedRegions(const Int32* grid, SizeType rows, SizeType columns) noexcept
```

统计被围绕（不与边界相连）的 O 数量。

- 参数 `grid`：行主序，1=O、0=X。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 返回：被围绕的 O 数。
## Extension/Algorithms/HashPrefixClassics.h

#### `HashPrefixClassics`（类型）

```cpp
class HashPrefixClassics final {
```

哈希与前缀和算法。

#### `HashPrefixClassics::HashPrefixClassics`（方法）

```cpp
HashPrefixClassics()
```

静态工具类：禁止构造。

#### `HashPrefixClassics::TwoSumIndices`（方法）

```cpp
static Int32 TwoSumIndices(const Int32* values, SizeType count, Int32 target)
```

两数之和：返回 (小下标*100 + 大下标)，无解返回 -1。

#### `HashPrefixClassics::CountSubarraysWithSum`（方法）

```cpp
static Int64 CountSubarraysWithSum(const Int32* values, SizeType count, Int32 target)
```

和为 target 的连续子数组个数。

#### `HashPrefixClassics::LongestBalancedSubstring`（方法）

```cpp
static SizeType LongestBalancedSubstring(StringView text)
```

最长均衡子串长度（0 与 1 数量相等）。

#### `HashPrefixClassics::CountFourSumZero`（方法）

```cpp
static Int64 CountFourSumZero(const Int32* first, const Int32* second, const Int32* third, const Int32* fourth, SizeType count)
```

四数相加为 0 的组合数。

## Extension/Algorithms/HeapProblemClassics.h

#### `HeapProblemClassics`（类型）

```cpp
class HeapProblemClassics final {
```

堆与贪心类问题。

#### `HeapProblemClassics::HeapProblemClassics`（方法）

```cpp
HeapProblemClassics()
```

静态工具类：禁止构造。

#### `HeapProblemClassics::KthLargestStream`（方法）

```cpp
static SizeType KthLargestStream(SizeType k, const Int32* initial, SizeType initialCount, const Int32* adds, SizeType addCount, Int32* output)
```

数据流第 k 大：每次追加后输出当前第 k 大。

- 参数 `k`：名次（1 起）。
- 参数 `initial`：初始数组。
- 参数 `initialCount`：初始长度。
- 参数 `adds`：追加序列。
- 参数 `addCount`：追加个数。
- 参数 `output`：输出（容量 >= addCount）。
- 返回：输出个数。
#### `HeapProblemClassics::KClosestPoints`（方法）

```cpp
static SizeType KClosestPoints(const Int32* points, SizeType count, SizeType k, Int64* output)
```

距离原点最近的 k 个点的距离平方（升序）。

- 参数 `points`：扁平 (x, y) 数组。
- 参数 `count`：点数。
- 参数 `k`：取几个。
- 参数 `output`：输出（容量 >= min(k,count)）。
- 返回：输出个数。
#### `HeapProblemClassics::TaskSchedulerMinIntervals`（方法）

```cpp
static SizeType TaskSchedulerMinIntervals(const char* tasks, SizeType count, SizeType cooldown) noexcept
```

任务调度最短时间（同种任务间隔至少 cooldown）。

- 参数 `tasks`：任务标识数组。
- 参数 `count`：任务数。
- 参数 `cooldown`：冷却间隔。
- 返回：最短时间。
#### `HeapProblemClassics::CanReorganizeString`（方法）

```cpp
static bool CanReorganizeString(const char* text, SizeType count) noexcept
```

能否重排使相邻字符不同。

#### `HeapProblemClassics::MinMeetingRooms`（方法）

```cpp
static SizeType MinMeetingRooms(const Int32* intervals, SizeType count)
```

最少会议室数量（区间重叠的最大层数）。

- 参数 `intervals`：扁平 [start, end] 对。
- 参数 `count`：区间数。
- 返回：会议室数。
#### `MedianFinder`（类型）

```cpp
class MedianFinder final {
```

数据流中位数（双堆，返回 2 倍中位数以避免浮点）。

#### `MedianFinder::Add`（方法）

```cpp
void Add(Int32 value)
```

加入一个数。

#### `MedianFinder::DoubledMedian`（方法）

```cpp
Int64 DoubledMedian() const noexcept
```

2 倍中位数（偶数个时为中间两数之和）。

#### `MedianFinder::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素数。

## Extension/Algorithms/ImpartialGames.h

#### `ImpartialGames`（类型）

```cpp
class ImpartialGames final {
```

无偏组合游戏工具集。

#### `ImpartialGames::NimXor`（方法）

```cpp
static UInt32 NimXor(const UInt32* heaps, SizeType count) noexcept
```

Nim 的异或和。

- 参数 `heaps`：各堆石子数。
- 参数 `count`：堆数。
- 返回：异或和；空指针返回 0。
#### `ImpartialGames::NimWinning`（方法）

```cpp
static bool NimWinning(const UInt32* heaps, SizeType count) noexcept
```

Nim 当前局面是否为必胜态。

- 返回：异或和非 0 返回 true。
#### `ImpartialGames::NimBestMove`（方法）

```cpp
static bool NimBestMove(const UInt32* heaps, SizeType count, UInt32& heapIndex, UInt32& newSize) noexcept
```

给出一个 Nim 必胜着法。

- 参数 `heaps`：各堆石子数。
- 参数 `count`：堆数。
- 参数 `heapIndex`：输出被操作的堆下标。
- 参数 `newSize`：输出操作后的石子数。
- 返回：存在必胜着法返回 true。
#### `ImpartialGames::SubtractionGameWinning`（方法）

```cpp
static bool SubtractionGameWinning(const UInt32* moves, SizeType count, UInt32 stones)
```

减法游戏是否先手必胜。

- 参数 `moves`：允许取走的石子数（正数）。
- 参数 `count`：取法个数。
- 参数 `stones`：初始石子数。
- 返回：必胜返回 true；非法输入返回 false。
#### `ImpartialGames::SubtractionGameGrundy`（方法）

```cpp
static UInt32 SubtractionGameGrundy(const UInt32* moves, SizeType count, UInt32 stones)
```

减法游戏单个局面的 Grundy 数（SG 值）。

- 参数 `moves`：允许取走的石子数（正数）。
- 参数 `count`：取法个数。
- 参数 `stones`：石子数。
- 返回：mex 值；非法输入返回 0。
## Extension/Algorithms/IntervalScheduling.h

#### `Interval`（类型）

```cpp
struct Interval final {
```

半开区间 `[Start, End)`。

#### `Interval::Start`（字段）

```cpp
Int64 Start
```

起点（含）。

#### `Interval::End`（字段）

```cpp
Int64 End
```

终点（不含）。

#### `IntervalScheduling`（类型）

```cpp
class IntervalScheduling final {
```

区间调度算法集。

#### `IntervalScheduling::MaxNonOverlapping`（方法）

```cpp
static SizeType MaxNonOverlapping(const Interval* intervals, SizeType count, SizeType* selected, SizeType capacity)
```

选出最多互不重叠的区间（按结束时间贪心）。

- 参数 `intervals`：区间数组。
- 参数 `count`：区间个数。
- 参数 `selected`：输出被选中的原始下标；可为空。
- 参数 `capacity`：`selected` 可写入的个数。
- 返回：最多可选区间数；空区间不参与。
#### `IntervalScheduling::WeightedMaxValue`（方法）

```cpp
static Int64 WeightedMaxValue(const Interval* intervals, const Int64* weights, SizeType count)
```

加权区间调度的最大总收益（可选区间互不重叠）。

- 参数 `intervals`：区间数组。
- 参数 `weights`：与区间一一对应的权重（可为负）。
- 参数 `count`：区间个数。
- 返回：最大总收益；空区间被忽略，全空时返回 0。
#### `IntervalScheduling::MinMeetingRooms`（方法）

```cpp
static UInt32 MinMeetingRooms(const Interval* intervals, SizeType count)
```

求同时进行的最多区间数（会议室数量）。

- 参数 `intervals`：区间数组。
- 参数 `count`：区间个数。
- 返回：最大并发数；空区间不参与。
#### `IntervalScheduling::StabCount`（方法）

```cpp
static UInt32 StabCount(const Interval* intervals, SizeType count, Int64 point) noexcept
```

统计某个时刻被多少区间覆盖（半开区间）。

- 参数 `intervals`：区间数组。
- 参数 `count`：区间个数。
- 参数 `point`：被查询的时刻。
- 返回：满足 `Start <= point < End` 的区间数。
## Extension/Algorithms/IntervalSweepClassics.h

#### `IntervalSweepClassics`（类型）

```cpp
class IntervalSweepClassics final {
```

区间扫描经典问题求解器。

#### `IntervalSweepClassics::IntervalSweepClassics`（方法）

```cpp
IntervalSweepClassics()
```

静态工具类：禁止构造。

#### `IntervalSweepClassics::MinMeetingRooms`（方法）

```cpp
static SizeType MinMeetingRooms(const Int32* intervals, SizeType count)
```

最少会议室数量。

- 参数 `intervals`：扁平区间数组，每两个 Int32 一个区间。
- 参数 `count`：区间个数。
- 返回：同时占用的最大会议室数；输入非法返回 0。
#### `IntervalSweepClassics::RemoveCoveredIntervals`（方法）

```cpp
static SizeType RemoveCoveredIntervals(const Int32* intervals, SizeType count)
```

移除被其他区间完整覆盖的区间后的数量。

- 参数 `intervals`：扁平区间数组。
- 参数 `count`：区间个数。
- 返回：剩余区间数；输入非法返回 0。
#### `IntervalSweepClassics::IntervalIntersections`（方法）

```cpp
static SizeType IntervalIntersections(const Int32* first, SizeType firstCount, const Int32* second, SizeType secondCount, Int32* output, SizeType capacity)
```

两个有序区间列表的交集。

- 参数 `first`：第一个区间列表（已按起点升序，扁平存储）。
- 参数 `firstCount`：第一个列表的区间数。
- 参数 `second`：第二个区间列表（已按起点升序，扁平存储）。
- 参数 `secondCount`：第二个列表的区间数。
- 参数 `output`：输出缓冲，每两个 Int32 一个区间；可为空。
- 参数 `capacity`：输出缓冲可容纳的 Int32 个数。
- 返回：实际写入的区间数。
#### `IntervalSweepClassics::VideoStitching`（方法）

```cpp
static Int64 VideoStitching(const Int32* clips, SizeType count, Int32 time)
```

覆盖 [0, time] 所需的最少片段数。

- 参数 `clips`：扁平片段数组，每两个 Int32 一个 [start, end]。
- 参数 `count`：片段个数。
- 参数 `time`：目标终点。
- 返回：最少片段数；无法覆盖返回 -1；time 小于等于 0 返回 0。
## Extension/Algorithms/JobSequencing.h

#### `Job`（类型）

```cpp
struct Job final {
```

单位时间作业：截止期（1 起）与收益。

#### `Job::Deadline`（字段）

```cpp
UInt64 Deadline
```

截止期；作业须排在不晚于该编号的槽位。0 表示不可按时完成。

#### `Job::Profit`（字段）

```cpp
Int64 Profit
```

完成后的收益，允许为负。

#### `ScheduledJob`（类型）

```cpp
struct ScheduledJob final {
```

排程中的一格：原始作业下标与所占槽位（1 起）。

#### `ScheduledJob::Job`（字段）

```cpp
UInt32 Job
```

原始作业下标。

#### `ScheduledJob::Slot`（字段）

```cpp
UInt32 Slot
```

槽位编号，从 1 开始。

#### `JobSequencing`（类型）

```cpp
class JobSequencing final {
```

单位时间作业调度求解器。

#### `JobSequencing::InvalidJob`（字段）

```cpp
static constexpr UInt32 InvalidJob = 0xFFFFFFFFu
```

内部槽位表的空槽哨兵。

#### `JobSequencing::MaximumProfit`（方法）

```cpp
static Int64 MaximumProfit(const Job* jobs, SizeType count)
```

按时作业的最大总收益。

- 参数 `jobs`：作业数组。
- 参数 `count`：作业个数。
- 返回：最大总收益；负收益与截止期为 0 的作业不参与。
#### `JobSequencing::BuildSchedule`（方法）

```cpp
static bool BuildSchedule(const Job* jobs, SizeType count, ScheduledJob* schedule, SizeType capacity, SizeType& scheduledCount, Int64& totalProfit)
```

构造最大收益排程。

- 参数 `jobs`：作业数组。
- 参数 `count`：作业个数。
- 参数 `schedule`：输出排程，按槽位升序排列。
- 参数 `capacity`：`schedule` 可写入的格数。
- 参数 `scheduledCount`：输出实际排入的作业数。
- 参数 `totalProfit`：输出排程总收益。
- 返回：成功返回 true；缓冲区不足返回 false 且计数为 0。
#### `JobSequencing::MinimumLateJobs`（方法）

```cpp
static SizeType MinimumLateJobs(const Job* jobs, SizeType count)
```

最少逾期作业数（Moore–Hodgson，单位加工时间）。

- 参数 `jobs`：作业数组。
- 参数 `count`：作业个数。
- 返回：无论怎样排程都必然逾期的作业数下界（且可达到）。
#### `JobSequencing::IsFeasible`（方法）

```cpp
static bool IsFeasible(const Job* jobs, SizeType count)
```

全部作业能否都按时完成（单位加工时间的 EDF 判据）。

- 参数 `jobs`：作业数组。
- 参数 `count`：作业个数。
- 返回：可行返回 true。
## Extension/Algorithms/JumpGame.h

#### `JumpGame`（类型）

```cpp
class JumpGame final {
```

跳跃游戏求解器。

#### `JumpGame::CanReach`（方法）

```cpp
static bool CanReach(const UInt32* steps, SizeType count) noexcept
```

判断能否从下标 0 跳到最后一个下标。

- 参数 `steps`：每个位置的最大跳跃格数。
- 参数 `count`：位置个数。
- 返回：可达返回 true。
#### `JumpGame::MinimumJumps`（方法）

```cpp
static SizeType MinimumJumps(const UInt32* steps, SizeType count) noexcept
```

从下标 0 到最后一个下标的最少跳跃次数。

- 参数 `steps`：每个位置的最大跳跃格数。
- 参数 `count`：位置个数。
- 返回：最少跳跃次数；不可达返回 `Unreachable`。
#### `JumpGame::CountPaths`（方法）

```cpp
static bool CountPaths(const UInt32* steps, SizeType count, UInt64& ways)
```

从下标 0 到最后一个下标的不同跳跃路径数。

- 参数 `steps`：每个位置的最大跳跃格数。
- 参数 `count`：位置个数。
- 参数 `ways`：输出路径数；失败时无效。
- 返回：路径数未溢出返回 true；溢出或输入非法返回 false。
#### `JumpGame::MinimumCost`（方法）

```cpp
static Int64 MinimumCost(const Int64* costs, SizeType count, SizeType maxStep) noexcept
```

带落点代价、单次最多跳 `maxStep` 格的最小总代价。

- 参数 `costs`：每个位置的落点代价（起点与终点都计入）。
- 参数 `count`：位置个数。
- 参数 `maxStep`：单次最多跳过的格数。
- 返回：最小总代价；不可达返回 `UnreachableCost`。
## Extension/Algorithms/KnightTour.h

#### `KnightTour`（类型）

```cpp
class KnightTour final {
```

骑士巡游求解器。

#### `KnightTour::MaxCells`（字段）

```cpp
static constexpr UInt32 MaxCells = 64
```

支持的最大格子数。

#### `KnightTour::FindTour`（方法）

```cpp
static bool FindTour(UInt32 width, UInt32 height, UInt32 startX, UInt32 startY, UInt32* path, SizeType capacity)
```

求一条覆盖全盘的骑士路径。

- 参数 `width`：棋盘宽。
- 参数 `height`：棋盘高。
- 参数 `startX`：起点列。
- 参数 `startY`：起点行。
- 参数 `path`：输出格子下标（行优先），可为空。
- 参数 `capacity`：`path` 可写入的个数。
- 返回：找到完整巡游返回 true。
## Extension/Algorithms/MajorityElement.h

#### `MajorityElement`（类型）

```cpp
class MajorityElement final {
```

多数元素（投票法）求解器。

#### `MajorityElement::CountOccurrences`（方法）

```cpp
static SizeType CountOccurrences(const Int64* data, SizeType count, Int64 value) noexcept
```

统计某个值在数组中的出现次数。

- 参数 `data`：元素数组。
- 参数 `count`：元素个数。
- 参数 `value`：要统计的值。
- 返回：出现次数；空输入返回 0。
#### `MajorityElement::FindMajority`（方法）

```cpp
static bool FindMajority(const Int64* data, SizeType count, Int64& value) noexcept
```

查找出现次数严格超过一半的元素。

- 参数 `data`：元素数组。
- 参数 `count`：元素个数。
- 参数 `value`：输出多数元素；失败时保持不变。
- 返回：存在严格过半元素返回 true。
#### `MajorityElement::FindMajorityThird`（方法）

```cpp
static UInt32 FindMajorityThird(const Int64* data, SizeType count, Int64* values) noexcept
```

查找所有出现次数严格超过三分之一的元素。

- 参数 `data`：元素数组。
- 参数 `count`：元素个数。
- 参数 `values`：输出缓冲区，至少容纳 2 个元素；按升序写入。
- 返回：写入的元素个数（0..2）；失败返回 0。
## Extension/Algorithms/MathClassics.h

#### `MathClassics`（类型）

```cpp
class MathClassics final {
```

数学类经典算法。

#### `MathClassics::MathClassics`（方法）

```cpp
MathClassics()
```

静态工具类：禁止构造。

#### `MathClassics::ReverseInteger`（方法）

```cpp
static Int32 ReverseInteger(Int32 value) noexcept
```

反转整数；溢出返回 0。

#### `MathClassics::ColumnName`（方法）

```cpp
static String ColumnName(Int32 number)
```

列号转 Excel 列名（1 -> A）。

#### `MathClassics::ColumnNumber`（方法）

```cpp
static Int32 ColumnNumber(StringView name) noexcept
```

Excel 列名转列号（A -> 1）。

#### `MathClassics::TrailingZeroes`（方法）

```cpp
static Int32 TrailingZeroes(Int32 n) noexcept
```

n! 末尾零的个数。

#### `MathClassics::IsHappy`（方法）

```cpp
static bool IsHappy(Int32 n) noexcept
```

是否快乐数。

#### `MathClassics::IntegerSqrt`（方法）

```cpp
static Int32 IntegerSqrt(Int32 n) noexcept
```

整数平方根（向下取整）。

#### `MathClassics::CountPrimes`（方法）

```cpp
static SizeType CountPrimes(Int32 n)
```

小于 n 的质数个数。

## Extension/Algorithms/MatrixAndIntervalClassics.h

#### `MatrixAndIntervalClassics`（类型）

```cpp
class MatrixAndIntervalClassics final {
```

矩阵与区间经典问题求解器。

#### `MatrixAndIntervalClassics::MatrixAndIntervalClassics`（方法）

```cpp
MatrixAndIntervalClassics()
```

静态工具类：禁止构造。

#### `MatrixAndIntervalClassics::SetMatrixZeroes`（方法）

```cpp
static void SetMatrixZeroes(Int64* matrix, SizeType rows, SizeType cols)
```

把含 0 的行与列整体置零（原地）。

- 参数 `matrix`：行优先展平的矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
#### `MatrixAndIntervalClassics::PascalRow`（方法）

```cpp
static SizeType PascalRow(UInt32 row, UInt64* output, SizeType capacity)
```

杨辉三角第 row 行（0 起）。

- 参数 `row`：行号。
- 参数 `output`：输出数组，至少 row+1 项。
- 参数 `capacity`：输出容量。
- 返回：写入的元素个数；参数非法返回 0。
#### `MatrixAndIntervalClassics::MergeIntervals`（方法）

```cpp
static SizeType MergeIntervals(const Int64* intervals, SizeType count, Int64* output, SizeType capacity)
```

按起点排序并合并重叠区间。

- 参数 `intervals`：(start,end) 扁平数组。
- 参数 `count`：区间数。
- 参数 `output`：输出 (start,end) 扁平数组。
- 参数 `capacity`：输出可容纳的区间数（不是元素数）。
- 返回：合并后的区间数；参数非法返回 0。
#### `MatrixAndIntervalClassics::InsertInterval`（方法）

```cpp
static SizeType InsertInterval(const Int64* intervals, SizeType count, Int64 start, Int64 end, Int64* output, SizeType capacity)
```

插入一个区间并合并。

- 参数 `intervals`：(start,end) 扁平数组。
- 参数 `count`：区间数。
- 参数 `start`：新区间起点。
- 参数 `end`：新区间终点。
- 参数 `output`：输出 (start,end) 扁平数组。
- 参数 `capacity`：输出可容纳的区间数（>= count+1）。
- 返回：合并后的区间数；参数非法返回 0。
## Extension/Algorithms/MatrixChain.h

#### `MatrixChain`（类型）

```cpp
class MatrixChain final {
```

矩阵链乘法求解器。

#### `MatrixChain::MinCost`（方法）

```cpp
static UInt64 MinCost(const UInt64* dims, SizeType count)
```

最小标量乘法次数。

- 参数 `dims`：维度数组，长度 `矩阵数 + 1`。
- 参数 `count`：维度数组长度。
- 返回：最小代价；`dims` 非法返回 `Invalid`。
#### `MatrixChain::MinCostChain`（方法）

```cpp
static bool MinCostChain(const UInt64* dims, SizeType count, UInt64* split, SizeType splitCapacity, UInt64& cost)
```

求最小代价并输出最优分裂点表。

- 参数 `dims`：维度数组，长度 `矩阵数 + 1`。
- 参数 `count`：维度数组长度。
- 参数 `split`：分裂点输出，容量至少 `n × n`。
- 参数 `splitCapacity`：分裂点缓冲容量。
- 参数 `cost`：输出最小代价。
- 返回：成功返回 true。
## Extension/Algorithms/MatrixDpClassics.h

#### `MatrixDpClassics`（类型）

```cpp
class MatrixDpClassics final {
```

矩阵 DP 与相关一维 DP。

#### `MatrixDpClassics::MatrixDpClassics`（方法）

```cpp
MatrixDpClassics()
```

静态工具类：禁止构造。

#### `MatrixDpClassics::MaximalSquare`（方法）

```cpp
static SizeType MaximalSquare(const Int32* cells, SizeType rows, SizeType columns) noexcept
```

最大正方形边长。

#### `MatrixDpClassics::LargestPlusSign`（方法）

```cpp
static SizeType LargestPlusSign(const Int32* cells, SizeType rows, SizeType columns) noexcept
```

最大加号臂长（中心到四方向最近 0 的距离最小值 - 1）。

#### `MatrixDpClassics::LongestValidParentheses`（方法）

```cpp
static SizeType LongestValidParentheses(StringView text) noexcept
```

最长有效括号子串长度。

#### `MatrixDpClassics::CountBinarySubstrings`（方法）

```cpp
static Int64 CountBinarySubstrings(StringView text) noexcept
```

计数特殊二进制子串（0/1 数量相等且各自连续）。

## Extension/Algorithms/MatrixSearchClassics.h

#### `MatrixSearchClassics`（类型）

```cpp
class MatrixSearchClassics final {
```

有序矩阵搜索。

#### `MatrixSearchClassics::MatrixSearchClassics`（方法）

```cpp
MatrixSearchClassics()
```

静态工具类：禁止构造。

#### `MatrixSearchClassics::SearchSortedMatrix`（方法）

```cpp
static bool SearchSortedMatrix(const Int32* matrix, SizeType rows, SizeType cols, Int32 target) noexcept
```

在行列非递减矩阵中查找目标值（右上角阶梯扫描）。

#### `MatrixSearchClassics::KthSmallest`（方法）

```cpp
static bool KthSmallest(const Int32* matrix, SizeType rows, SizeType cols, SizeType k, Int32& value) noexcept
```

行列非递减矩阵中第 k 小元素（k 从 1 起）。

- 返回：k 合法且矩阵非空返回 true。
#### `MatrixSearchClassics::CountNegatives`（方法）

```cpp
static SizeType CountNegatives(const Int32* matrix, SizeType rows, SizeType cols) noexcept
```

行列非递增矩阵中的负数个数（右上角阶梯扫描）。

## Extension/Algorithms/MaxSubarray.h

#### `SubarraySpan`（类型）

```cpp
struct SubarraySpan final {
```

连续子数组 `[Begin, End)` 及其元素和。

#### `SubarraySpan::Begin`（字段）

```cpp
SizeType Begin
```

起点（含）。

#### `SubarraySpan::End`（字段）

```cpp
SizeType End
```

终点（不含）。

#### `SubarraySpan::Sum`（字段）

```cpp
Int64 Sum
```

子数组元素之和。

#### `SubarraySpan::Found`（字段）

```cpp
bool Found = false
```

输入非空时为 true；空输入时下标与和均为 0。

#### `MaxSubarray`（类型）

```cpp
class MaxSubarray final {
```

连续子数组和的极值求解器。

#### `MaxSubarray::MaximumSum`（方法）

```cpp
static SubarraySpan MaximumSum(const Int64* data, SizeType count) noexcept
```

非空连续子数组的最大和及其位置。

- 参数 `data`：元素数组。
- 参数 `count`：元素个数。
- 返回：并列最优时取起点最小、其次终点最小的子段。
#### `MaxSubarray::MaximumSumAllowEmpty`（方法）

```cpp
static Int64 MaximumSumAllowEmpty(const Int64* data, SizeType count) noexcept
```

允许空子数组时的最大和。

- 参数 `data`：元素数组。
- 参数 `count`：元素个数。
- 返回：最大非空子段和与 0 的较大者。
#### `MaxSubarray::MinimumSum`（方法）

```cpp
static SubarraySpan MinimumSum(const Int64* data, SizeType count) noexcept
```

非空连续子数组的最小和及其位置。

- 参数 `data`：元素数组。
- 参数 `count`：元素个数。
- 返回：并列最优时取起点最小、其次终点最小的子段。
#### `MaxSubarray::MaximumCircularSum`（方法）

```cpp
static Int64 MaximumCircularSum(const Int64* data, SizeType count) noexcept
```

环形数组上的非空连续子数组最大和。

- 参数 `data`：元素数组。
- 参数 `count`：元素个数。
- 返回：允许跨越首尾的最大子段和；全负时取最大单元素。
#### `MaxSubarray::MaximumSumWithOneDeletion`（方法）

```cpp
static Int64 MaximumSumWithOneDeletion(const Int64* data, SizeType count) noexcept
```

至多删除一个元素后的非空子数组最大和。

- 参数 `data`：元素数组。
- 参数 `count`：元素个数。
- 返回：删除后的最大和；空输入返回 0。
## Extension/Algorithms/MazeGenerator.h

#### `MazeGenerator`（类型）

```cpp
class MazeGenerator final {
```

完美迷宫生成器与求解器。

#### `MazeGenerator::MazeGenerator`（方法）

```cpp
MazeGenerator(UInt32 width, UInt32 height, UInt64 seed) : width_(width) , height_(height) , seed_(seed) , state_(seed)
```

构造指定尺寸与种子的迷宫。

- 参数 `width`：宽度（列数）。
- 参数 `height`：高度（行数）。
- 参数 `seed`：随机种子。
#### `MazeGenerator::Generate`（方法）

```cpp
void Generate()
```

用当前种子重新生成迷宫（重复调用结果一致）。

#### `MazeGenerator::Width`（方法）

```cpp
UInt32 Width() const noexcept
```

宽度（列数）。

#### `MazeGenerator::Height`（方法）

```cpp
UInt32 Height() const noexcept
```

高度（行数）。

#### `MazeGenerator::CellCount`（方法）

```cpp
SizeType CellCount() const noexcept
```

格子总数（未生成时为声明尺寸的乘积）。

#### `MazeGenerator::IsOpenRight`（方法）

```cpp
bool IsOpenRight(UInt32 x, UInt32 y) const noexcept
```

右侧是否可通。

- 参数 `x`：列。
- 参数 `y`：行。
- 返回：可通返回 true；越界或边界墙返回 false。
#### `MazeGenerator::IsOpenDown`（方法）

```cpp
bool IsOpenDown(UInt32 x, UInt32 y) const noexcept
```

下方是否可通。

- 参数 `x`：列。
- 参数 `y`：行。
- 返回：可通返回 true；越界或边界墙返回 false。
#### `MazeGenerator::Solve`（方法）

```cpp
SizeType Solve(UInt32 startX, UInt32 startY, UInt32 goalX, UInt32 goalY, UInt32* path, SizeType capacity) const
```

求两格之间的最短路径（BFS）。

- 参数 `startX`：起点列。
- 参数 `startY`：起点行。
- 参数 `goalX`：终点列。
- 参数 `goalY`：终点行。
- 参数 `path`：输出格子下标（行优先），从起点开始；可为空。
- 参数 `capacity`：`path` 可写入的个数。
- 返回：路径格子数（含起终点）；不可达或坐标越界返回 0。
## Extension/Algorithms/MonotonicStackClassics.h

#### `MinStackLite`（类型）

```cpp
class MinStackLite final {
```

最小栈。

#### `MinStackLite::Push`（方法）

```cpp
void Push(Int32 value)
```

压栈。

#### `MinStackLite::Pop`（方法）

```cpp
void Pop()
```

弹栈（空栈无操作）。

#### `MinStackLite::Top`（方法）

```cpp
Int32 Top() const noexcept
```

栈顶；空栈返回 -1。

#### `MinStackLite::Minimum`（方法）

```cpp
Int32 Minimum() const noexcept
```

最小值；空栈返回 -1。

#### `MinStackLite::Empty`（方法）

```cpp
bool Empty() const noexcept
```

是否为空。

#### `MonotonicStackClassics`（类型）

```cpp
class MonotonicStackClassics final {
```

单调栈与括号算法。

#### `MonotonicStackClassics::MonotonicStackClassics`（方法）

```cpp
MonotonicStackClassics()
```

静态工具类：禁止构造。

#### `MonotonicStackClassics::DailyTemperatures`（方法）

```cpp
static void DailyTemperatures(const Int32* temperatures, SizeType count, Int32* output) noexcept
```

每日温度：到下一个更高温的天数（无则 0）。

- 参数 `temperatures`：温度数组。
- 参数 `count`：天数。
- 参数 `output`：输出数组（容量 >= count）。
#### `MonotonicStackClassics::NextGreaterCircular`（方法）

```cpp
static void NextGreaterCircular(const Int32* values, SizeType count, Int32* output) noexcept
```

循环数组中的下一个更大元素（无则 -1）。

#### `MonotonicStackClassics::DecodeString`（方法）

```cpp
static String DecodeString(StringView text)
```

字符串解码（k[encoded] 展开）。

- 参数 `text`：编码串。
- 返回：解码结果。
#### `MonotonicStackClassics::ScoreOfParentheses`（方法）

```cpp
static Int64 ScoreOfParentheses(StringView text) noexcept
```

括号分数：()=1，(A)=2A，AB=A+B。

## Extension/Algorithms/MonotonicWindowClassics.h

#### `MonotonicWindowClassics`（类型）

```cpp
class MonotonicWindowClassics final {
```

滑动窗口进阶问题。

#### `MonotonicWindowClassics::MonotonicWindowClassics`（方法）

```cpp
MonotonicWindowClassics()
```

静态工具类：禁止构造。

#### `MonotonicWindowClassics::ShortestSubarraySumAtLeastK`（方法）

```cpp
static Int32 ShortestSubarraySumAtLeastK(const Int32* values, SizeType count, Int64 target)
```

和 >= target 的最短非空子数组长度（元素可负）。

- 参数 `values`：整数数组。
- 参数 `count`：长度。
- 参数 `target`：目标和。
- 返回：最短长度；无解返回 -1。
#### `MonotonicWindowClassics::LongestSubarrayAbsDiffLimit`（方法）

```cpp
static SizeType LongestSubarrayAbsDiffLimit(const Int32* values, SizeType count, Int64 limit)
```

任意两元素差 <= limit 的最长子数组长度。

#### `MonotonicWindowClassics::LongestRepeatingCharReplacement`（方法）

```cpp
static SizeType LongestRepeatingCharReplacement(StringView text, SizeType k)
```

最多替换 k 个字符后，最长同字符子串长度。

#### `MonotonicWindowClassics::MaxConsecutiveOnesIII`（方法）

```cpp
static SizeType MaxConsecutiveOnesIII(const Int32* values, SizeType count, SizeType flips)
```

最多翻转 flips 个 0 后的最长全 1 子数组长度。

## Extension/Algorithms/PolylineSimplification.h

#### `SimplificationPoint`（类型）

```cpp
struct SimplificationPoint final {
```

二维点。

#### `SimplificationPoint::X`（字段）

```cpp
double X = 0.0
```

横坐标。

#### `SimplificationPoint::Y`（字段）

```cpp
double Y = 0.0
```

纵坐标。

#### `PolylineSimplification`（类型）

```cpp
class PolylineSimplification final {
```

折线简化。

#### `PolylineSimplification::RamerDouglasPeucker`（方法）

```cpp
static SizeType RamerDouglasPeucker(const SimplificationPoint* points, SizeType count, double tolerance, bool* keep)
```

Ramer–Douglas–Peucker 简化。

- 参数 `points`：折线点序列。
- 参数 `count`：点数。
- 参数 `tolerance`：最大允许偏差。
- 参数 `keep`：输出保留标记，长度至少 `count`。
- 返回：保留点数。
## Extension/Algorithms/RainWater.h

#### `RainWater`（类型）

```cpp
class RainWater final {
```

接雨水与最大容器求解器。

#### `RainWater::BuildProfile`（方法）

```cpp
static Int64 BuildProfile(const Int64* heights, SizeType count, Int64* water) noexcept
```

计算逐柱积水量，并返回总积水量。

- 参数 `heights`：柱高数组，负值按 0 处理。
- 参数 `count`：柱数。
- 参数 `water`：输出逐柱水量，至少 `count` 项。
- 返回：总积水量；输入非法返回 0 且不写输出。
#### `RainWater::TotalTrapped`（方法）

```cpp
static Int64 TotalTrapped(const Int64* heights, SizeType count) noexcept
```

计算总积水量（不输出逐柱水量）。

- 参数 `heights`：柱高数组，负值按 0 处理。
- 参数 `count`：柱数。
- 返回：总积水量；输入非法或柱数不足 2 返回 0。
#### `RainWater::ContainerWithMostWater`（方法）

```cpp
static Int64 ContainerWithMostWater(const Int64* heights, SizeType count) noexcept
```

两根柱子与 x 轴围成的最大容器面积。

- 参数 `heights`：柱高数组，负值按 0 处理。
- 参数 `count`：柱数。
- 返回：最大面积；柱数不足 2 或输入非法返回 0。
## Extension/Algorithms/RectangleClassics.h

#### `RectangleClassics`（类型）

```cpp
class RectangleClassics final {
```

矩形算法。

#### `RectangleClassics::RectangleClassics`（方法）

```cpp
RectangleClassics()
```

静态工具类：禁止构造。

#### `RectangleClassics::LargestRectangleInHistogram`（方法）

```cpp
static Int64 LargestRectangleInHistogram(const Int32* heights, SizeType count) noexcept
```

柱状图最大矩形面积。

- 参数 `heights`：柱高。
- 参数 `count`：柱数。
- 返回：最大面积。
#### `RectangleClassics::MaximalRectangleInBinaryMatrix`（方法）

```cpp
static Int64 MaximalRectangleInBinaryMatrix(const Int32* matrix, SizeType rows, SizeType columns) noexcept
```

二进制矩阵最大矩形面积。

- 参数 `matrix`：行主序 0/1 矩阵。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 返回：最大面积。
## Extension/Algorithms/SlidingPuzzle.h

#### `SlidingPuzzleStatus`（类型）

```cpp
enum class SlidingPuzzleStatus : UInt8 {
```

8 数码求解状态码。

#### `Solved`（枚举值）

```cpp
Solved = 0
```

已求出最短解。

#### `InvalidInput`（枚举值）

```cpp
InvalidInput = 1
```

输入不是 0..8 的排列。

#### `Unsolvable`（枚举值）

```cpp
Unsolvable = 2
```

目标不可达（逆序对奇偶不符）。

#### `SearchLimit`（枚举值）

```cpp
SearchLimit = 3
```

超过搜索节点上限。

#### `SlidingPuzzleStatusName`（方法）

```cpp
inline const char* SlidingPuzzleStatusName(SlidingPuzzleStatus status) noexcept
```

取状态码名称。

- 参数 `status`：状态码。
- 返回：静态字符串。
#### `SlidingPuzzle`（类型）

```cpp
class SlidingPuzzle final {
```

3×3 滑块求解器。

#### `SlidingPuzzle::Solve`（方法）

```cpp
static SlidingPuzzleStatus Solve(const UInt8* start, const UInt8* goal, UInt8* moves, SizeType capacity, SizeType& moveCount)
```

求从起点到终点的最短空格移动序列。

- 参数 `start`：起点棋盘（9 字节，0..8 的排列）。
- 参数 `goal`：终点棋盘（同上）。
- 参数 `moves`：输出移动序列，可为空。
- 参数 `capacity`：`moves` 可写入的步数。
- 参数 `moveCount`：输出完整最短步数。
- 返回：状态码。
#### `SlidingPuzzle::IsSolvable`（方法）

```cpp
static bool IsSolvable(const UInt8* start, const UInt8* goal) noexcept
```

判断两个合法棋盘之间是否可达。

- 参数 `start`：起点。
- 参数 `goal`：终点。
- 返回：可达返回 true；输入非法也返回 false。
## Extension/Algorithms/SlidingWindowClassics.h

#### `SlidingWindowClassics`（类型）

```cpp
class SlidingWindowClassics final {
```

滑动窗口算法集。

#### `SlidingWindowClassics::SlidingWindowClassics`（方法）

```cpp
SlidingWindowClassics()
```

静态工具类：禁止构造。

#### `SlidingWindowClassics::LongestUniqueSubstring`（方法）

```cpp
static SizeType LongestUniqueSubstring(StringView text) noexcept
```

最长无重复字符子串长度。

#### `SlidingWindowClassics::MinimumWindowSubstring`（方法）

```cpp
static Int32 MinimumWindowSubstring(StringView text, StringView pattern) noexcept
```

最小覆盖子串长度（无解 -1）。

#### `SlidingWindowClassics::FindAnagramIndices`（方法）

```cpp
static SizeType FindAnagramIndices(StringView text, StringView pattern, SizeType* output) noexcept
```

字母异位词起始下标。

- 参数 `text`：文本。
- 参数 `pattern`：模式。
- 参数 `output`：输出（容量 >= 文本长度）。
- 返回：匹配数。
#### `SlidingWindowClassics::LongestWithKDistinct`（方法）

```cpp
static SizeType LongestWithKDistinct(StringView text, SizeType k) noexcept
```

最多 k 个不同字符的最长子串长度。

#### `SlidingWindowClassics::FruitBaskets`（方法）

```cpp
static SizeType FruitBaskets(const Int32* fruits, SizeType count) noexcept
```

水果篮：最多两种元素的最长连续子数组长度。

## Extension/Algorithms/SlidingWindowClassicsII.h

#### `SlidingWindowClassicsII`（类型）

```cpp
class SlidingWindowClassicsII final {
```

滑动窗口经典问题求解器。

#### `SlidingWindowClassicsII::SlidingWindowClassicsII`（方法）

```cpp
SlidingWindowClassicsII()
```

静态工具类：禁止构造。

#### `SlidingWindowClassicsII::LongestUniqueSubstring`（方法）

```cpp
static SizeType LongestUniqueSubstring(StringView text) noexcept
```

最长无重复字节子串长度。

- 参数 `text`：输入文本。
- 返回：最长长度；空串返回 0。
#### `SlidingWindowClassicsII::ContainsPermutation`（方法）

```cpp
static bool ContainsPermutation(StringView text, StringView pattern) noexcept
```

pattern 的任一排列是否作为连续子串出现。

- 参数 `text`：主串。
- 参数 `pattern`：模式串（按排列匹配）。
- 返回：存在返回 true；空 pattern 返回 true。
#### `SlidingWindowClassicsII::LongestOnesWithKFlips`（方法）

```cpp
static SizeType LongestOnesWithKFlips(const Int32* bits, SizeType count, SizeType k) noexcept
```

至多把 k 个 0 改成 1 时的最长全 1 子段。

- 参数 `bits`：0/1 数组。
- 参数 `count`：长度。
- 参数 `k`：可翻转的 0 的个数。
- 返回：最长长度；空输入返回 0。
## Extension/Algorithms/StackGreedyClassics.h

#### `StackGreedyClassics`（类型）

```cpp
class StackGreedyClassics final {
```

栈贪心经典问题求解器。

#### `StackGreedyClassics::StackGreedyClassics`（方法）

```cpp
StackGreedyClassics()
```

静态工具类：禁止构造。

#### `StackGreedyClassics::AsteroidCollision`（方法）

```cpp
static SizeType AsteroidCollision(const Int32* asteroids, SizeType count, Int32* output, SizeType capacity)
```

小行星碰撞后的剩余序列。

- 参数 `asteroids`：小行星数组。
- 参数 `count`：个数。
- 参数 `output`：输出数组，容量至少 count。
- 参数 `capacity`：输出容量。
- 返回：剩余个数；参数非法返回 0。
#### `StackGreedyClassics::RemoveKDigits`（方法）

```cpp
static SizeType RemoveKDigits(StringView number, SizeType k, char* output, SizeType capacity)
```

删除 k 位数字后能得到的最小数字。

- 参数 `number`：十进制数字串。
- 参数 `k`：要删除的位数。
- 参数 `output`：输出缓冲，容量至少输入长度。
- 参数 `capacity`：输出容量。
- 返回：写入长度；参数非法返回 0。
## Extension/Algorithms/StackListClassics.h

#### `StackListClassics`（类型）

```cpp
class StackListClassics final {
```

栈与链表经典算法。

#### `StackListClassics::StackListClassics`（方法）

```cpp
StackListClassics()
```

静态工具类：禁止构造。

#### `StackListClassics::EvaluateRpn`（方法）

```cpp
static Int64 EvaluateRpn(const char* const* tokens, SizeType count) noexcept
```

逆波兰式求值。

- 参数 `tokens`：token 数组（数字或 +-*/）。
- 参数 `count`：token 数。
- 返回：结果；非法返回 0。
#### `StackListClassics::AddTwoNumbers`（方法）

```cpp
static SizeType AddTwoNumbers(const Int32* left, SizeType leftCount, const Int32* right, SizeType rightCount, Int32* output) noexcept
```

两数相加（低位在前的数组）。

- 参数 `left`：数 a。
- 参数 `leftCount`：a 位数。
- 参数 `right`：数 b。
- 参数 `rightCount`：b 位数。
- 参数 `output`：结果数组（容量 >= max+1）。
- 返回：结果位数。
#### `StackListClassics::MergeKSortedLists`（方法）

```cpp
static SizeType MergeKSortedLists(const SizeType* lengths, SizeType listCount, const Int32* values, Int32* output) noexcept
```

合并 K 个有序链表。

- 参数 `lengths`：每条链长度。
- 参数 `listCount`：链数。
- 参数 `values`：所有链的值（按链顺序拼接）。
- 参数 `output`：输出（容量 >= 总值数）。
- 返回：合并后元素数。
## Extension/Algorithms/StockTrading.h

#### `StockTrading`（类型）

```cpp
class StockTrading final {
```

股票买卖最大收益求解器。

#### `StockTrading::MaxProfitOneTransaction`（方法）

```cpp
static Int64 MaxProfitOneTransaction(const Int64* prices, SizeType count) noexcept
```

只允许一次买卖的最大收益。

- 参数 `prices`：每日价格。
- 参数 `count`：天数。
- 返回：最大收益；无法盈利返回 0。
#### `StockTrading::MaxProfitUnlimited`（方法）

```cpp
static Int64 MaxProfitUnlimited(const Int64* prices, SizeType count) noexcept
```

允许任意多次买卖（同一时刻最多持一股）的最大收益。

- 参数 `prices`：每日价格。
- 参数 `count`：天数。
- 返回：所有上涨日差价之和。
#### `StockTrading::MaxProfitAtMostK`（方法）

```cpp
static Int64 MaxProfitAtMostK(const Int64* prices, SizeType count, SizeType maxTransactions)
```

至多 k 次买卖的最大收益。

- 参数 `prices`：每日价格。
- 参数 `count`：天数。
- 参数 `maxTransactions`：交易次数上限。
- 返回：最大收益；`k == 0` 或不足两天返回 0。
#### `StockTrading::MaxProfitWithCooldown`（方法）

```cpp
static Int64 MaxProfitWithCooldown(const Int64* prices, SizeType count) noexcept
```

带一天冷却期的最大收益。

- 参数 `prices`：每日价格。
- 参数 `count`：天数。
- 返回：卖出后次日不能买入的最大收益。
#### `StockTrading::MaxProfitWithFee`（方法）

```cpp
static Int64 MaxProfitWithFee(const Int64* prices, SizeType count, Int64 fee) noexcept
```

每笔卖出收取固定手续费时的最大收益。

- 参数 `prices`：每日价格。
- 参数 `count`：天数。
- 参数 `fee`：每笔卖出的手续费，约定不小于 0。
- 返回：扣除手续费后的最大收益。
## Extension/Algorithms/StringClassics.h

#### `StringClassics`（类型）

```cpp
class StringClassics final {
```

经典字符串算法。

#### `StringClassics::StringClassics`（方法）

```cpp
StringClassics()
```

静态工具类：禁止构造。

#### `StringClassics::IsValidParentheses`（方法）

```cpp
static bool IsValidParentheses(StringView text)
```

括号是否合法。

- 参数 `text`：只含 ()[]{} 的文本。
- 返回：合法返回 true。
#### `StringClassics::LongestPalindromeLength`（方法）

```cpp
static SizeType LongestPalindromeLength(StringView text)
```

最长回文子串长度。

- 参数 `text`：文本。
- 返回：长度。
#### `StringClassics::LongestUniqueSubstringLength`（方法）

```cpp
static SizeType LongestUniqueSubstringLength(StringView text) noexcept
```

无重复字符最长子串长度。

- 参数 `text`：文本。
- 返回：长度。
#### `StringClassics::MinimumWindowSubstringLength`（方法）

```cpp
static Int32 MinimumWindowSubstringLength(StringView text, StringView pattern)
```

最小覆盖子串长度。

- 参数 `text`：源串。
- 参数 `pattern`：目标字符集（可重复，表示计数）。
- 返回：长度；无解返回 -1。
## Extension/Algorithms/StringDpClassics.h

#### `StringDpClassics`（类型）

```cpp
class StringDpClassics final {
```

字符串进阶算法。

#### `StringDpClassics::StringDpClassics`（方法）

```cpp
StringDpClassics()
```

静态工具类：禁止构造。

#### `StringDpClassics::CountAnagramGroups`（方法）

```cpp
static SizeType CountAnagramGroups(const char* const* words, SizeType count)
```

字母异位词分组数。

- 参数 `words`：词数组。
- 参数 `count`：词数。
- 返回：不同分组数。
#### `StringDpClassics::CanBreakWords`（方法）

```cpp
static bool CanBreakWords(StringView text, const char* const* words, SizeType wordCount)
```

能否用字典拆出整串。

- 参数 `text`：文本。
- 参数 `words`：字典。
- 参数 `wordCount`：词数。
- 返回：可拆分返回 true。
#### `StringDpClassics::CountPalindromePartitions`（方法）

```cpp
static Int64 CountPalindromePartitions(StringView text)
```

回文分割方案数。

#### `StringDpClassics::LongestRepeatedSubstring`（方法）

```cpp
static SizeType LongestRepeatedSubstring(StringView text)
```

最长重复子串长度。

#### `StringDpClassics::MinPalindromeCuts`（方法）

```cpp
static SizeType MinPalindromeCuts(StringView text)
```

分割为全回文子串的最少切分次数。

## Extension/Algorithms/StringGreedyClassics.h

#### `StringGreedyClassics`（类型）

```cpp
class StringGreedyClassics final {
```

字符串贪心经典问题求解器。

#### `StringGreedyClassics::StringGreedyClassics`（方法）

```cpp
StringGreedyClassics()
```

静态工具类：禁止构造。

#### `StringGreedyClassics::PartitionLabels`（方法）

```cpp
static SizeType PartitionLabels(StringView text) noexcept
```

划分字母区间：同一字母只出现在一个段内。

#### `StringGreedyClassics::MinimumWindowSubsequence`（方法）

```cpp
static Int32 MinimumWindowSubsequence(StringView source, StringView pattern) noexcept
```

最小窗口子序列长度。

#### `StringGreedyClassics::LongestRepeatingCharacterReplacement`（方法）

```cpp
static SizeType LongestRepeatingCharacterReplacement(StringView text, SizeType k) noexcept
```

最多替换 k 个字符后的最长重复字符窗口。

#### `StringGreedyClassics::ValidParenthesisString`（方法）

```cpp
static bool ValidParenthesisString(StringView text) noexcept
```

含通配符的括号串是否有效。

## Extension/Algorithms/StringParseClassics.h

#### `StringParseClassics`（类型）

```cpp
class StringParseClassics final {
```

字符串解析与变换问题。

#### `StringParseClassics::StringParseClassics`（方法）

```cpp
StringParseClassics()
```

静态工具类：禁止构造。

#### `StringParseClassics::ParseInteger`（方法）

```cpp
static Int32 ParseInteger(StringView text, bool* ok = nullptr) noexcept
```

按 atoi 规则解析整数（越界钳制）。

- 参数 `text`：输入串。
- 参数 `ok`：解析是否至少读到一个数字（可为 nullptr）。
#### `StringParseClassics::CountAndSay`（方法）

```cpp
static String CountAndSay(SizeType n)
```

外观数列第 n 项（n 从 1 起）。

#### `StringParseClassics::MultiplyStrings`（方法）

```cpp
static String MultiplyStrings(StringView first, StringView second)
```

两个非负整数字符串相乘。

#### `StringParseClassics::ShortestPalindromeLength`（方法）

```cpp
static SizeType ShortestPalindromeLength(StringView text)
```

在字符串前补字符使其成为回文，返回最短回文长度。

#### `StringParseClassics::CompressLength`（方法）

```cpp
static SizeType CompressLength(StringView text) noexcept
```

游程压缩后的长度（压缩不变短则返回原长）。

## Extension/Algorithms/SubarrayClassics.h

#### `SubarrayClassics`（类型）

```cpp
class SubarrayClassics final {
```

子数组经典算法集合。

#### `SubarrayClassics::SubarrayClassics`（方法）

```cpp
SubarrayClassics()
```

静态工具类：禁止构造。

#### `SubarrayClassics::MaximumProduct`（方法）

```cpp
static Int64 MaximumProduct(const Int32* values, SizeType count) noexcept
```

最大乘积连续子数组（允许负负得正）。

- 参数 `values`：元素数组。
- 参数 `count`：元素个数；0 或空指针返回 0。
- 返回：最大连续乘积；结果按 `Int64` 计算，可能溢出。
#### `SubarrayClassics::LongestTurbulentLength`（方法）

```cpp
static SizeType LongestTurbulentLength(const Int32* values, SizeType count) noexcept
```

最长湍流子数组长度（相邻比较符号交替）。

- 参数 `values`：元素数组。
- 参数 `count`：元素个数；0 或空指针返回 0。
- 返回：最长湍流子数组长度。
#### `SubarrayClassics::MaximumSumCircular`（方法）

```cpp
static Int64 MaximumSumCircular(const Int32* values, SizeType count) noexcept
```

环形数组的最大子段和（不能取空段）。

- 参数 `values`：元素数组。
- 参数 `count`：元素个数；0 或空指针返回 0。
- 返回：最大环形子段和；结果按 `Int64` 计算，可能溢出。
## Extension/Algorithms/TaskScheduling.h

#### `TaskScheduling`（类型）

```cpp
class TaskScheduling final {
```

带冷却间隔的任务调度求解器。

#### `TaskScheduling::MinimumLength`（方法）

```cpp
static SizeType MinimumLength(const Int32* tasks, SizeType count, SizeType cooldown) noexcept
```

排完全部任务所需的最短总长度。

- 参数 `tasks`：任务编号数组。
- 参数 `count`：任务个数。
- 参数 `cooldown`：相同任务之间至少间隔的时间片数。
- 返回：最短总长度；空输入或非法输入返回 0。
#### `TaskScheduling::MinimumIdle`（方法）

```cpp
static SizeType MinimumIdle(const Int32* tasks, SizeType count, SizeType cooldown) noexcept
```

排完全部任务所需插入的最少空闲时间片数。

- 参数 `tasks`：任务编号数组。
- 参数 `count`：任务个数。
- 参数 `cooldown`：相同任务之间至少间隔的时间片数。
- 返回：最少空位数；空输入或非法输入返回 0。
## Extension/Algorithms/TicTacToeSolver.h

#### `TicTacToeSolver`（类型）

```cpp
class TicTacToeSolver final {
```

井字棋完全信息求解器。

#### `TicTacToeSolver::InvalidScore`（字段）

```cpp
static constexpr Int32 InvalidScore = -2
```

非法局面的分值。

#### `TicTacToeSolver::DrawScore`（字段）

```cpp
static constexpr Int32 DrawScore
```

和棋分值。

#### `TicTacToeSolver::InvalidMove`（字段）

```cpp
static constexpr Int32 InvalidMove = -1
```

非法/无需着法时的着法下标。

#### `TicTacToeSolver::IsValid`（方法）

```cpp
static bool IsValid(const char* board) noexcept
```

校验局面是否合法。

- 参数 `board`：长度 9 的棋盘。
- 返回：合法返回 true。
#### `TicTacToeSolver::Score`（方法）

```cpp
static Int32 Score(const char* board, char player) noexcept
```

计算轮到某玩家时的理论分值。

- 参数 `board`：长度 9 的棋盘（调用方保证以 `\0` 结尾更安全）。
- 参数 `player`：`'X'` 或 `'O'`。
- 返回：+1 / 0 / -1；非法返回 `InvalidScore`。
#### `TicTacToeSolver::BestMove`（方法）

```cpp
static Int32 BestMove(const char* board, char player, Int32& score) noexcept
```

求最佳着法与该着法下的分值。

- 参数 `board`：长度 9 的棋盘。
- 参数 `player`：轮到走的玩家。
- 参数 `score`：输出该玩家的理论分值。
- 返回：最优着法下标；终局或非法返回 -1。
#### `TicTacToeSolver::BestMove`（方法）

```cpp
static Int32 BestMove(const char* board, char player) noexcept
```

求最佳着法（丢弃分值）。

- 参数 `board`：长度 9 的棋盘。
- 参数 `player`：轮到走的玩家。
- 返回：最优着法下标；终局或非法返回 -1。
## Extension/Algorithms/TopologicalSortClassics.h

#### `TopologicalSortClassics`（类型）

```cpp
class TopologicalSortClassics final {
```

拓扑排序（课程表 II）。

#### `TopologicalSortClassics::TopologicalSortClassics`（方法）

```cpp
TopologicalSortClassics()
```

静态工具类：禁止构造。

#### `TopologicalSortClassics::CountCourses`（方法）

```cpp
static Int32 CountCourses(SizeType courseCount, const SizeType* from, const SizeType* to, SizeType edgeCount, SizeType* order = nullptr)
```

求可完成的课程数。

- 参数 `courseCount`：课程数。
- 参数 `from`：先修课数组。
- 参数 `to`：后续课数组。
- 参数 `edgeCount`：边数。
- 参数 `order`：输出拓扑序（容量 >= courseCount）。
- 返回：可完成数；有环返回 -1。
## Extension/Algorithms/UnionFindClassics.h

#### `UnionFindClassics`（类型）

```cpp
class UnionFindClassics final {
```

并查集经典问题求解器。

#### `UnionFindClassics::CountProvinces`（方法）

```cpp
static SizeType CountProvinces(const Int32* adjacency, SizeType count)
```

统计邻接矩阵中的连通分量（省份）个数。

- 参数 `adjacency`：`count × count` 邻接矩阵，非零表示相连。
- 参数 `count`：节点数。
- 返回：连通分量个数；空输入或指针为空返回 0。
#### `UnionFindClassics::RedundantConnection`（方法）

```cpp
static SizeType RedundantConnection(const Int32* edges, SizeType edgeCount)
```

按顺序找第一条使两端已连通的边。

- 参数 `edges`：扁平的 `(u, v)` 对。
- 参数 `edgeCount`：边数。
- 返回：成环边的下标；无成环边或输入非法返回 `Unreachable`。
#### `UnionFindClassics::CountComponents`（方法）

```cpp
static SizeType CountComponents(const Int32* edges, SizeType edgeCount, SizeType nodeCount)
```

统计 `[0, nodeCount)` 上的连通分量数。

- 参数 `edges`：扁平的 `(u, v)` 对。
- 参数 `edgeCount`：边数。
- 参数 `nodeCount`：节点数。
- 返回：连通分量数；输入非法返回 0。
## Extension/Algorithms/WaterJug.h

#### `WaterJugOperation`（类型）

```cpp
enum class WaterJugOperation : UInt8 {
```

水壶问题的单步操作。

#### `FillA`（枚举值）

```cpp
FillA = 0
```

把 A 壶装满。

#### `FillB`（枚举值）

```cpp
FillB = 1
```

把 B 壶装满。

#### `EmptyA`（枚举值）

```cpp
EmptyA = 2
```

倒空 A 壶。

#### `EmptyB`（枚举值）

```cpp
EmptyB = 3
```

倒空 B 壶。

#### `PourAToB`（枚举值）

```cpp
PourAToB = 4
```

把 A 倒入 B（直到 A 空或 B 满）。

#### `PourBToA`（枚举值）

```cpp
PourBToA = 5
```

把 B 倒入 A（直到 B 空或 A 满）。

#### `WaterJugStep`（类型）

```cpp
struct WaterJugStep final {
```

一步操作及其执行后的状态。

#### `WaterJugStep::Operation`（字段）

```cpp
WaterJugOperation Operation = WaterJugOperation::FillA
```

本步操作。

#### `WaterJugStep::A`（字段）

```cpp
UInt32 A
```

执行后 A 壶的水量。

#### `WaterJugStep::B`（字段）

```cpp
UInt32 B
```

执行后 B 壶的水量。

#### `WaterJug`（类型）

```cpp
class WaterJug final {
```

两壶量水求解器。

#### `WaterJug::Invalid`（字段）

```cpp
static constexpr UInt32 Invalid = 0xFFFFFFFFu
```

不可达或搜索被放弃时返回的步数哨兵。

#### `WaterJug::MaxStates`（字段）

```cpp
static constexpr UInt32 MaxStates = 2000000u
```

状态数上限，超过则放弃 BFS。

#### `WaterJug::CanMeasure`（方法）

```cpp
static bool CanMeasure(UInt32 capacityA, UInt32 capacityB, UInt32 target) noexcept
```

判断目标水量是否可量出（数论判据，O(log min(A,B))）。

- 参数 `capacityA`：A 壶容量。
- 参数 `capacityB`：B 壶容量。
- 参数 `target`：目标水量。
- 返回：可量出返回 true。
#### `WaterJug::MinSteps`（方法）

```cpp
static UInt32 MinSteps(UInt32 capacityA, UInt32 capacityB, UInt32 target)
```

求量出目标水量的最少操作步数。

- 参数 `capacityA`：A 壶容量。
- 参数 `capacityB`：B 壶容量。
- 参数 `target`：目标水量。
- 返回：最少步数；不可达或超出状态上限返回 `Invalid`。
#### `WaterJug::Solve`（方法）

```cpp
static bool Solve(UInt32 capacityA, UInt32 capacityB, UInt32 target, WaterJugStep* steps, SizeType capacity, SizeType& count)
```

求量出目标水量的一条最短操作序列。

- 参数 `capacityA`：A 壶容量。
- 参数 `capacityB`：B 壶容量。
- 参数 `target`：目标水量。
- 参数 `steps`：输出缓冲，容量不足时只写前 `capacity` 步。
- 参数 `capacity`：输出缓冲可容纳的步数。
- 参数 `count`：输出实际写入的步数。
- 返回：可达返回 true。