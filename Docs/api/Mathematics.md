# ASL API 参考 · Mathematics

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 93 |
| 类型 / 别名 | 386 |
| 方法 / 函数 | 2152 |
| 字段 | 655 |
| 枚举值 | 54 |
| 符号总数 | 3247 |
| 已文档化 | 3247 |

## 头文件

- `ASL/Mathematics/ApproxCosLite.h`
- `ASL/Mathematics/ApproxLog10Lite.h`
- `ASL/Mathematics/ApproxSinLite.h`
- `ASL/Mathematics/ApproxTanh.h`
- `ASL/Mathematics/AutoDiff.h`
- `ASL/Mathematics/BerlekampMassey.h`
- `ASL/Mathematics/BigFloat.h`
- `ASL/Mathematics/BigInt.h`
- `ASL/Mathematics/BigIntCore.h`
- `ASL/Mathematics/BigModOps.h`
- `ASL/Mathematics/BoundaryValue.h`
- `ASL/Mathematics/CoinProblem.h`
- `ASL/Mathematics/Combinatorics.h`
- `ASL/Mathematics/ComputationalGeometry.h`
- `ASL/Mathematics/ConsistentHash.h`
- `ASL/Mathematics/ConstrainedOptimization.h`
- `ASL/Mathematics/CountMinSketch.h`
- `ASL/Mathematics/DdSketch.h`
- `ASL/Mathematics/DistributionFitting.h`
- `ASL/Mathematics/Distributions.h`
- `ASL/Mathematics/Dual.h`
- `ASL/Mathematics/EmpiricalDistribution.h`
- `ASL/Mathematics/Fourier.h`
- `ASL/Mathematics/GeoSpatial.h`
- `ASL/Mathematics/GraphAdvanced.h`
- `ASL/Mathematics/GraphAlgorithms.h`
- `ASL/Mathematics/GraphShortestPaths.h`
- `ASL/Mathematics/HiddenMarkovModel.h`
- `ASL/Mathematics/HyperLogLogSketch.h`
- `ASL/Mathematics/Int128.h`
- `ASL/Mathematics/IntegerExpansion.h`
- `ASL/Mathematics/IntegerLattice.h`
- `ASL/Mathematics/Interpolation.h`
- `ASL/Mathematics/Interval.h`
- `ASL/Mathematics/IntervalSet.h`
- `ASL/Mathematics/KahanSum.h`
- `ASL/Mathematics/KalmanFilter.h`
- `ASL/Mathematics/Kriging.h`
- `ASL/Mathematics/LagrangeInterpolation.h`
- `ASL/Mathematics/LinearAlgebraLite.h`
- `ASL/Mathematics/LinearProgramming.h`
- `ASL/Mathematics/MarkovChain.h`
- `ASL/Mathematics/MathKernelPerfKernels.h`
- `ASL/Mathematics/Mathematics.h`
- `ASL/Mathematics/Matrix.h`
- `ASL/Mathematics/MatrixDecomposition.h`
- `ASL/Mathematics/MatrixDiagExtract.h`
- `ASL/Mathematics/MatrixFunctions.h`
- `ASL/Mathematics/MatrixRowDot.h`
- `ASL/Mathematics/MatrixScaleInPlace.h`
- `ASL/Mathematics/MatrixTraceLite.h`
- `ASL/Mathematics/MinHash.h`
- `ASL/Mathematics/ModularArithmetic.h`
- `ASL/Mathematics/ModularPolynomial.h`
- `ASL/Mathematics/NetworkFlow.h`
- `ASL/Mathematics/NonlinearLeastSquares.h`
- `ASL/Mathematics/NumberTheory.h`
- `ASL/Mathematics/NumericTypes.h`
- `ASL/Mathematics/Numerical.h`
- `ASL/Mathematics/NumericalAlgebra.h`
- `ASL/Mathematics/OdeSolver.h`
- `ASL/Mathematics/Optimization.h`
- `ASL/Mathematics/OptimizationMethods.h`
- `ASL/Mathematics/Polynomial.h`
- `ASL/Mathematics/Quadrature.h`
- `ASL/Mathematics/Rational.h`
- `ASL/Mathematics/RationalApproximation.h`
- `ASL/Mathematics/RobustStatistics.h`
- `ASL/Mathematics/Sampling.h`
- `ASL/Mathematics/SamplingAndSketches.h`
- `ASL/Mathematics/SatSolving.h`
- `ASL/Mathematics/ScalarTraits.h`
- `ASL/Mathematics/SequentialMonteCarlo.h`
- `ASL/Mathematics/Series.h`
- `ASL/Mathematics/SimHash.h`
- `ASL/Mathematics/SimplexLinearProgram.h`
- `ASL/Mathematics/SinCosTableLookup.h`
- `ASL/Mathematics/Sketches.h`
- `ASL/Mathematics/SparseEigen.h`
- `ASL/Mathematics/SparseLinearSystems.h`
- `ASL/Mathematics/SparseRecovery.h`
- `ASL/Mathematics/SpecialFunctions.h`
- `ASL/Mathematics/SpecialMatrices.h`
- `ASL/Mathematics/Spline.h`
- `ASL/Mathematics/StatisticalInference.h`
- `ASL/Mathematics/Statistics.h`
- `ASL/Mathematics/StreamingStatistics.h`
- `ASL/Mathematics/SturmLiouville.h`
- `ASL/Mathematics/Symbolic.h`
- `ASL/Mathematics/TDigest.h`
- `ASL/Mathematics/TensorDecomposition.h`
- `ASL/Mathematics/TimeSeries.h`
- `ASL/Mathematics/Triangulation.h`

## ASL/Mathematics/ApproxCosLite.h

#### `ApproxCosLite`（类型）

```cpp
class ApproxCosLite final {
```

余弦近似。

#### `ApproxCosLite::ApproxCosLite`（方法）

```cpp
ApproxCosLite()
```

静态类，禁止实例化。

#### `ApproxCosLite::Compute`（方法）

```cpp
static double Compute(double x) noexcept
```

余弦近似（允许约 1e-3 量级精度损失，适合批量图形/统计计算）。

- 参数 `x`：输入弧度或实数。
- 返回：近似结果。
#### `ApproxCosLite::Scaled`（方法）

```cpp
static double Scaled(double x, double scale) noexcept
```

对输入先缩放再计算近似值。

- 参数 `x`：输入值。
- 参数 `scale`：缩放系数。
- 返回：近似结果。
#### `ApproxCosLite::Clamped`（方法）

```cpp
static double Clamped(double x, double lower, double upper) noexcept
```

计算后将结果钳位到指定区间。

- 参数 `x`：输入值。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：钳位后的近似值。
#### `ApproxCosLite::WithinError`（方法）

```cpp
static bool WithinError(double x, double expected, double tolerance) noexcept
```

判定近似结果与参考值的误差是否在容差内。

- 参数 `x`：输入值。
- 参数 `expected`：参考值。
- 参数 `tolerance`：容差。
- 返回：误差可接受返回 true。
## ASL/Mathematics/ApproxLog10Lite.h

#### `ApproxLog10Lite`（类型）

```cpp
class ApproxLog10Lite final {
```

常用对数近似。

#### `ApproxLog10Lite::ApproxLog10Lite`（方法）

```cpp
ApproxLog10Lite()
```

静态类，禁止实例化。

#### `ApproxLog10Lite::Compute`（方法）

```cpp
static double Compute(double x) noexcept
```

常用对数近似（允许约 1e-3 量级精度损失，适合批量图形/统计计算）。

- 参数 `x`：输入弧度或实数。
- 返回：近似结果。
#### `ApproxLog10Lite::Scaled`（方法）

```cpp
static double Scaled(double x, double scale) noexcept
```

对输入先缩放再计算近似值。

- 参数 `x`：输入值。
- 参数 `scale`：缩放系数。
- 返回：近似结果。
#### `ApproxLog10Lite::Clamped`（方法）

```cpp
static double Clamped(double x, double lower, double upper) noexcept
```

计算后将结果钳位到指定区间。

- 参数 `x`：输入值。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：钳位后的近似值。
#### `ApproxLog10Lite::WithinError`（方法）

```cpp
static bool WithinError(double x, double expected, double tolerance) noexcept
```

判定近似结果与参考值的误差是否在容差内。

- 参数 `x`：输入值。
- 参数 `expected`：参考值。
- 参数 `tolerance`：容差。
- 返回：误差可接受返回 true。
## ASL/Mathematics/ApproxSinLite.h

#### `ApproxSinLite`（类型）

```cpp
class ApproxSinLite final {
```

正弦近似。

#### `ApproxSinLite::ApproxSinLite`（方法）

```cpp
ApproxSinLite()
```

静态类，禁止实例化。

#### `ApproxSinLite::Compute`（方法）

```cpp
static double Compute(double x) noexcept
```

正弦近似（允许约 1e-3 量级精度损失，适合批量图形/统计计算）。

- 参数 `x`：输入弧度或实数。
- 返回：近似结果。
#### `ApproxSinLite::Scaled`（方法）

```cpp
static double Scaled(double x, double scale) noexcept
```

对输入先缩放再计算近似值。

- 参数 `x`：输入值。
- 参数 `scale`：缩放系数。
- 返回：近似结果。
#### `ApproxSinLite::Clamped`（方法）

```cpp
static double Clamped(double x, double lower, double upper) noexcept
```

计算后将结果钳位到指定区间。

- 参数 `x`：输入值。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：钳位后的近似值。
#### `ApproxSinLite::WithinError`（方法）

```cpp
static bool WithinError(double x, double expected, double tolerance) noexcept
```

判定近似结果与参考值的误差是否在容差内。

- 参数 `x`：输入值。
- 参数 `expected`：参考值。
- 参数 `tolerance`：容差。
- 返回：误差可接受返回 true。
## ASL/Mathematics/ApproxTanh.h

#### `ApproxTanh`（类型）

```cpp
class ApproxTanh final {
```

双曲正切近似。

#### `ApproxTanh::ApproxTanh`（方法）

```cpp
ApproxTanh()
```

静态类，禁止实例化。

#### `ApproxTanh::Compute`（方法）

```cpp
static double Compute(double x) noexcept
```

双曲正切近似（允许约 1e-3 量级精度损失，适合批量图形/统计计算）。

- 参数 `x`：输入弧度或实数。
- 返回：近似结果。
#### `ApproxTanh::Scaled`（方法）

```cpp
static double Scaled(double x, double scale) noexcept
```

对输入先缩放再计算近似值。

- 参数 `x`：输入值。
- 参数 `scale`：缩放系数。
- 返回：近似结果。
#### `ApproxTanh::Clamped`（方法）

```cpp
static double Clamped(double x, double lower, double upper) noexcept
```

计算后将结果钳位到指定区间。

- 参数 `x`：输入值。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：钳位后的近似值。
#### `ApproxTanh::WithinError`（方法）

```cpp
static bool WithinError(double x, double expected, double tolerance) noexcept
```

判定近似结果与参考值的误差是否在容差内。

- 参数 `x`：输入值。
- 参数 `expected`：参考值。
- 参数 `tolerance`：容差。
- 返回：误差可接受返回 true。
## ASL/Mathematics/AutoDiff.h

#### `ReverseTape`（类型）

```cpp
class ReverseTape final {
```

反向模式计算带。

#### `ReverseTape::Node`（类型）

```cpp
struct Node {
```

tape 节点（值 + 对两个父节点的局部导数）。

#### `ReverseTape::Node::Value`（字段）

```cpp
double Value = 0.0
```

节点值。

#### `ReverseTape::Node::ParentA`（字段）

```cpp
Int32 ParentA = -1
```

父节点 A 下标（叶节点为 -1）。

#### `ReverseTape::Node::ParentB`（字段）

```cpp
Int32 ParentB = -1
```

父节点 B 下标（一元运算为 -1）。

#### `ReverseTape::Node::PartialA`（字段）

```cpp
double PartialA = 0.0
```

d(value)/d(parentA)。

#### `ReverseTape::Node::PartialB`（字段）

```cpp
double PartialB = 0.0
```

d(value)/d(parentB)。

#### `ReverseTape::ReverseTape`（方法）

```cpp
ReverseTape()
```

按实现定义的顺序重排当前对象的内容。

#### `ReverseTape::Reset`（方法）

```cpp
void Reset() noexcept
```

重置（清空图与梯度）。

#### `ReverseTape::AddInput`（方法）

```cpp
Int32 AddInput(double value)
```

追加输入叶节点。

- 参数 `value`：初值。
- 返回：节点下标。
#### `ReverseTape::AddConstant`（方法）

```cpp
Int32 AddConstant(double value)
```

追加常量叶节点（梯度恒 0）。

- 参数 `value`：常量值。
- 返回：节点下标。
#### `ReverseTape::Value`（方法）

```cpp
double Value(Int32 index) const
```

节点值。

- 参数 `index`：节点下标。
- 返回：值。
#### `ReverseTape::Gradient`（方法）

```cpp
double Gradient(Int32 index) const
```

反向传播后某节点的梯度。

- 参数 `index`：节点下标。
- 返回：梯度。
#### `ReverseTape::Backpropagate`（方法）

```cpp
void Backpropagate(Int32 rootIndex = -1)
```

反向传播：从 rootIndex（默认最后节点）回扫累加梯度。

- 参数 `rootIndex`：输出节点下标（-1 = 最后一个节点）。
#### `ReverseTape::Add`（方法）

```cpp
Int32 Add(Int32 a, Int32 b)
```

加法。

- 参数 `a`：左操作数下标。
- 参数 `b`：右操作数下标。
- 返回：结果节点下标。
#### `ReverseTape::Subtract`（方法）

```cpp
Int32 Subtract(Int32 a, Int32 b)
```

减法。

- 参数 `a`：左操作数下标。
- 参数 `b`：右操作数下标。
- 返回：结果节点下标。
#### `ReverseTape::Multiply`（方法）

```cpp
Int32 Multiply(Int32 a, Int32 b)
```

乘法。

- 参数 `a`：左操作数下标。
- 参数 `b`：右操作数下标。
- 返回：结果节点下标。
#### `ReverseTape::Divide`（方法）

```cpp
Int32 Divide(Int32 a, Int32 b)
```

除法。

- 参数 `a`：分子下标。
- 参数 `b`：分母下标。
- 返回：结果节点下标。
#### `ReverseTape::Negate`（方法）

```cpp
Int32 Negate(Int32 a)
```

取负。

- 参数 `a`：操作数下标。
- 返回：结果节点下标。
#### `ReverseTape::PushConstant`（方法）

```cpp
Int32 PushConstant(double value)
```

压入常量并返回下标。

- 参数 `value`：常量值。
- 返回：节点下标。
#### `ReverseTape::Sin`（方法）

```cpp
Int32 Sin(Int32 a)
```

sin。

- 参数 `a`：操作数下标。
- 返回：结果节点下标。
#### `ReverseTape::Cos`（方法）

```cpp
Int32 Cos(Int32 a)
```

cos。

- 参数 `a`：操作数下标。
- 返回：结果节点下标。
#### `ReverseTape::Exp`（方法）

```cpp
Int32 Exp(Int32 a)
```

exp。

- 参数 `a`：操作数下标。
- 返回：结果节点下标。
#### `ReverseTape::Log`（方法）

```cpp
Int32 Log(Int32 a)
```

log（自然对数）。

- 参数 `a`：操作数下标。
- 返回：结果节点下标。
#### `ReverseTape::Sqrt`（方法）

```cpp
Int32 Sqrt(Int32 a)
```

sqrt。

- 参数 `a`：操作数下标。
- 返回：结果节点下标。
#### `ReverseTape::Power`（方法）

```cpp
Int32 Power(Int32 a, double exponent)
```

幂（x^p，p 为常量）。

- 参数 `a`：底数下标。
- 参数 `exponent`：常量指数。
- 返回：结果节点下标。
#### `ReverseVar`（类型）

```cpp
class ReverseVar final {
```

带梯度的变量句柄（指向所属 tape 的节点）。

#### `ReverseVar::ReverseVar`（方法）

```cpp
ReverseVar(ReverseTape& tape, double value) : tape(&tape) , index(tape.AddInput(value))
```

成员 `ReverseVar`（在 tape 上创建输入节点）。

- 参数 `tape`：所属计算带。
- 参数 `value`：初值。
#### `ReverseVar::Value`（方法）

```cpp
double Value() const
```

节点值。

- 返回：值。
#### `ReverseVar::Gradient`（方法）

```cpp
double Gradient() const
```

反向传播后本变量的梯度。

- 返回：梯度。
#### `ReverseVar::Index`（方法）

```cpp
Int32 Index() const noexcept
```

节点下标。

- 返回：下标。
#### `ReverseVar::ReverseVar`（方法）

```cpp
ReverseVar(ReverseTape& tape, Int32 nodeIndex) : tape(&tape) , index(nodeIndex)
```

按已有节点构造句柄（运算符内部使用）。

- 参数 `tape`：所属 tape。
- 参数 `nodeIndex`：节点下标。
#### `ReverseVar::Tape`（方法）

```cpp
ReverseTape& Tape() const noexcept
```

所属 tape。

- 返回：tape 指针。
#### `operator`（方法）

```cpp
inline ReverseVar operator+(const ReverseVar& left, const ReverseVar& right)
```

加法。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果句柄。
#### `operator`（方法）

```cpp
inline ReverseVar operator-(const ReverseVar& left, const ReverseVar& right)
```

减法。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果句柄。
#### `operator`（方法）

```cpp
inline ReverseVar operator*(const ReverseVar& left, const ReverseVar& right)
```

乘法。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果句柄。
#### `operator`（方法）

```cpp
inline ReverseVar operator/(const ReverseVar& left, const ReverseVar& right)
```

除法。

- 参数 `left`：分子。
- 参数 `right`：分母。
- 返回：结果句柄。
#### `sin`（方法）

```cpp
inline ReverseVar sin(const ReverseVar& var)
```

sin。

- 参数 `var`：操作数。
- 返回：结果句柄。
#### `cos`（方法）

```cpp
inline ReverseVar cos(const ReverseVar& var)
```

cos。

- 参数 `var`：操作数。
- 返回：结果句柄。
#### `exp`（方法）

```cpp
inline ReverseVar exp(const ReverseVar& var)
```

exp。

- 参数 `var`：操作数。
- 返回：结果句柄。
#### `log`（方法）

```cpp
inline ReverseVar log(const ReverseVar& var)
```

log。

- 参数 `var`：操作数。
- 返回：结果句柄。
#### `sqrt`（方法）

```cpp
inline ReverseVar sqrt(const ReverseVar& var)
```

sqrt。

- 参数 `var`：操作数。
- 返回：结果句柄。
## ASL/Mathematics/BerlekampMassey.h

#### `BerlekampMassey`（类型）

```cpp
class BerlekampMassey final {
```

Berlekamp-Massey 最短线性递推（素数域 1e9+7）。

#### `BerlekampMassey::BerlekampMassey`（方法）

```cpp
BerlekampMassey()
```

构造 `BerlekampMassey`：按参数初始化实例。

#### `BerlekampMassey::Fit`（方法）

```cpp
static bool Fit(const Collections::List<Int64>& sequence, Collections::List<Int64>& coefficients, String& error)
```

由输出序列求最短线性递推系数。

- 参数 `sequence`：输出序列（至少 2 项）。
- 参数 `coefficients`：输出系数 C[0..L]，C[0]=1；满足 s[n]=-ΣC[i]s[n-i]。
- 参数 `error`：错误信息；成功时清空。
- 返回：成功返回 true。
#### `BerlekampMassey::Predict`（方法）

```cpp
static bool Predict(const Collections::List<Int64>& coefficients, const Collections::List<Int64>& known, SizeType target, Int64& output)
```

用递推系数预测序列第 target 项。

- 参数 `coefficients`：递推系数 C（由 Fit 得到）。
- 参数 `known`：已知初始项。
- 参数 `target`：目标下标（0 基）。
- 参数 `output`：预测值（模域代表元）。
- 返回：系数合法返回 true。
## ASL/Mathematics/BigFloat.h

#### `DefaultFloatPrecision`（字段）

```cpp
inline constexpr SizeType DefaultFloatPrecision = 256
```

默认精度（比特）

#### `BigFloat`（类型）

```cpp
class BigFloat final {
```

类型 `BigFloat`：职责与用法见下列公开成员。

#### `BigFloat::BigFloat`（方法）

```cpp
BigFloat() : mantissa() , exponent(0) , negative(false) , precision(DefaultFloatPrecision)
```

提供 `BigFloat` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::BigFloat`（方法）

```cpp
explicit BigFloat(SizeType precisionBits) : mantissa() , exponent(0) , negative(false) , precision(precisionBits == 0 ? DefaultFloatPrecision : precisionBits)
```

提供 `BigFloat` 相关的功能；具体语义见实现。

- 参数 `precisionBits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::BigFloat`（方法）

```cpp
BigFloat(int value) : mantissa() , exponent(0) , negative(value < 0) , precision(DefaultFloatPrecision)
```

提供 `BigFloat` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::BigFloat`（方法）

```cpp
BigFloat(Int64 value) : mantissa() , exponent(0) , negative(value < 0) , precision(DefaultFloatPrecision)
```

提供 `BigFloat` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::BigFloat`（方法）

```cpp
BigFloat(double value) : mantissa() , exponent(0) , negative(std::signbit(value)) , precision(DefaultFloatPrecision)
```

提供 `BigFloat` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::BigFloat`（方法）

```cpp
explicit BigFloat(const BigInt& value) : mantissa(value.Abs()) , exponent(0) , negative(value.Sign() < 0) , precision(DefaultFloatPrecision)
```

提供 `BigFloat` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::BigFloat`（方法）

```cpp
explicit BigFloat(const char* text) : mantissa() , exponent(0) , negative(false) , precision(DefaultFloatPrecision)
```

由十进制 / 科学计数法字符串构造（如 "3.14159"、"-1.25e10"）

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Parse`（方法）

```cpp
static bool Parse(const char* text, BigFloat& out)
```

解析十进制字符串；支持 可选符号、小数点、e/E 指数

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `out`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Parse`（方法）

```cpp
static BigFloat Parse(const char* text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Precision`（方法）

```cpp
SizeType Precision() const noexcept
```

提供 `Precision` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::SetPrecision`（方法）

```cpp
void SetPrecision(SizeType bits)
```

调整精度（会立即按新精度裁剪尾数）

- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Exponent`（方法）

```cpp
Int64 Exponent() const noexcept
```

提供 `Exponent` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Mantissa`（方法）

```cpp
const BigInt& Mantissa() const noexcept
```

提供 `Mantissa` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Sign`（方法）

```cpp
int Sign() const noexcept
```

提供 `Sign` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

判断 `IsZero` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BigFloat::BinaryExponent`（方法）

```cpp
Int64 BinaryExponent() const noexcept
```

floor(log2(|value|))，零返回 0

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BigFloat::Abs`（方法）

```cpp
BigFloat Abs() const
```

提供 `Abs` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Negate`（方法）

```cpp
BigFloat Negate() const
```

提供 `Negate` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::operator`（方法）

```cpp
BigFloat operator-() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `BigFloat::Add`（方法）

```cpp
BigFloat Add(const BigFloat& other) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Subtract`（方法）

```cpp
BigFloat Subtract(const BigFloat& other) const
```

提供 `Subtract` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Multiply`（方法）

```cpp
BigFloat Multiply(const BigFloat& other) const
```

提供 `Multiply` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Divide`（方法）

```cpp
BigFloat Divide(const BigFloat& other) const
```

除法；除零返回 0

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::operator`（方法）

```cpp
BigFloat operator+(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
BigFloat operator-(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
BigFloat operator*(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
BigFloat operator/(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
BigFloat& operator+=(const BigFloat& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
BigFloat& operator-=(const BigFloat& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
BigFloat& operator*=(const BigFloat& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
BigFloat& operator/=(const BigFloat& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::SquareRoot`（方法）

```cpp
BigFloat SquareRoot() const
```

平方根（牛顿迭代的整数版，精确到当前精度）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Power`（方法）

```cpp
BigFloat Power(UInt32 exponentValue) const
```

整数次幂（快速幂）

- 参数 `exponentValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Floor`（方法）

```cpp
BigInt Floor() const
```

向下取整为 BigInt

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::ToDouble`（方法）

```cpp
double ToDouble() const
```

转为 double（超出范围时返回 ±inf）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::Compare`（方法）

```cpp
static int Compare(const BigFloat& lhs, const BigFloat& rhs)
```

提供 `Compare` 相关的功能；具体语义见实现。

- 参数 `lhs`：其类型与用途由方法签名决定。
- 参数 `rhs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::operator`（方法）

```cpp
bool operator==(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
bool operator!=(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
bool operator<(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
bool operator<=(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
bool operator>(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::operator`（方法）

```cpp
bool operator>=(const BigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigFloat::ToString`（方法）

```cpp
String ToString(SizeType decimalDigits = 0) const
```

十进制表示。decimalDigits == 0 时按精度自动决定有效位数。 量级过大 / 过小时自动切换为科学计数法（d.dddd e±n）。 十进制文本。 decimalDigits == 0 表示按当前精度自动选择位数； 小数部分末尾的 0 会被裁掉（0.5 输出 "0.5"）。

- 参数 `decimalDigits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigFloat::ToStdString`（方法）

```cpp
std::string ToStdString(SizeType decimalDigits = 0) const
```

提供 `ToStdString` 相关的功能；具体语义见实现。

- 参数 `decimalDigits`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FixedBigFloat`（类型）

```cpp
class FixedBigFloat {
```

类型 `FixedBigFloat`：职责与用法见下列公开成员。

#### `FixedBigFloat::PrecisionBits`（字段）

```cpp
static constexpr SizeType PrecisionBits = Bits
```

保存 `PrecisionBits` 的状态；类型与取值范围见声明。

#### `FixedBigFloat::FixedBigFloat`（方法）

```cpp
FixedBigFloat() : value(Bits)
```

提供 `FixedBigFloat` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::FixedBigFloat`（方法）

```cpp
FixedBigFloat(int number) : value(number)
```

提供 `FixedBigFloat` 相关的功能；具体语义见实现。

- 参数 `number`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::FixedBigFloat`（方法）

```cpp
FixedBigFloat(Int64 number) : value(number)
```

提供 `FixedBigFloat` 相关的功能；具体语义见实现。

- 参数 `number`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::FixedBigFloat`（方法）

```cpp
FixedBigFloat(double number) : value(number)
```

提供 `FixedBigFloat` 相关的功能；具体语义见实现。

- 参数 `number`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::FixedBigFloat`（方法）

```cpp
explicit FixedBigFloat(const BigInt& number) : value(number)
```

提供 `FixedBigFloat` 相关的功能；具体语义见实现。

- 参数 `number`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::FixedBigFloat`（方法）

```cpp
explicit FixedBigFloat(const char* text) : value(Bits)
```

提供 `FixedBigFloat` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::FixedBigFloat`（方法）

```cpp
explicit FixedBigFloat(const BigFloat& other) : value(other)
```

提供 `FixedBigFloat` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::AsBigFloat`（方法）

```cpp
const BigFloat& AsBigFloat() const noexcept
```

提供 `AsBigFloat` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::Precision`（方法）

```cpp
static constexpr SizeType Precision() noexcept
```

提供 `Precision` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::Sign`（方法）

```cpp
int Sign() const noexcept
```

提供 `Sign` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

判断 `IsZero` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FixedBigFloat::Abs`（方法）

```cpp
BigFloat Abs() const
```

提供 `Abs` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::Negate`（方法）

```cpp
BigFloat Negate() const
```

提供 `Negate` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::SquareRoot`（方法）

```cpp
BigFloat SquareRoot() const
```

提供 `SquareRoot` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::Floor`（方法）

```cpp
BigInt Floor() const
```

提供 `Floor` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedBigFloat::ToDouble`（方法）

```cpp
double ToDouble() const
```

提供 `ToDouble` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FixedBigFloat::operator`（方法）

```cpp
FixedBigFloat operator+(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
FixedBigFloat operator-(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
FixedBigFloat operator*(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
FixedBigFloat operator/(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
FixedBigFloat operator-() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
bool operator==(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
bool operator!=(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
bool operator<(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
bool operator<=(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
bool operator>(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::operator`（方法）

```cpp
bool operator>=(const FixedBigFloat& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigFloat::ToString`（方法）

```cpp
String ToString(SizeType decimalDigits = 0) const
```

十进制文本。 decimalDigits == 0 表示按当前精度自动选择位数； 小数部分末尾的 0 会被裁掉（0.5 输出 "0.5"）。

- 参数 `decimalDigits`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FixedBigFloat::ToStdString`（方法）

```cpp
std::string ToStdString(SizeType decimalDigits = 0) const
```

提供 `ToStdString` 相关的功能；具体语义见实现。

- 参数 `decimalDigits`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Float128`（别名）

```cpp
using Float128 = FixedBigFloat<128>
```

别名 `Float128`：等价于声明中的目标类型。

#### `Float256`（别名）

```cpp
using Float256 = FixedBigFloat<256>
```

别名 `Float256`：等价于声明中的目标类型。

#### `Float512`（别名）

```cpp
using Float512 = FixedBigFloat<512>
```

别名 `Float512`：等价于声明中的目标类型。

## ASL/Mathematics/BigInt.h

#### `BigInt`（类型）

```cpp
class BigInt final {
```

类型 `BigInt`：职责与用法见下列公开成员。

#### `BigInt::Limb`（别名）

```cpp
using Limb = Implementation::Limb
```

别名 `Limb`：等价于声明中的目标类型。

#### `BigInt::DoubleLimb`（别名）

```cpp
using DoubleLimb = Implementation::DoubleLimb
```

别名 `DoubleLimb`：等价于声明中的目标类型。

#### `BigInt::BigInt`（方法）

```cpp
BigInt() noexcept : magnitude() , negative(false)
```

默认构造为零：空幅值、负号为 false，这是零的唯一表示。

#### `BigInt::BigInt`（方法）

```cpp
BigInt(int value) : magnitude() , negative(value < 0)
```

由 32 位有符号整数构造，按符号/幅值存储。

- 参数 `value`：任意 `int`；最小负值 `-2147483648` 的绝对值用无符号取反计算，不会溢出。
#### `BigInt::BigInt`（方法）

```cpp
BigInt(unsigned int value) : magnitude() , negative(false)
```

由 32 位无符号整数构造，结果恒非负。

- 参数 `value`：任意 `unsigned int`，按原值存储。
#### `BigInt::BigInt`（方法）

```cpp
BigInt(Int64 value) : magnitude() , negative(value < 0)
```

由 64 位有符号整数构造。

- 参数 `value`：任意 `Int64`；最小负值 `-2^63` 取绝对值时按无符号运算，安全表示。
#### `BigInt::BigInt`（方法）

```cpp
BigInt(UInt64 value) : magnitude() , negative(false)
```

由 64 位无符号整数构造，结果恒非负。

- 参数 `value`：任意 `UInt64`，按原值存储。
#### `BigInt::BigInt`（方法）

```cpp
explicit BigInt(const char* text) : magnitude() , negative(false)
```

由十进制字符串构造（可带 '+' / '-'）

- 参数 `text`：以 NUL 结尾的十进制文本；为 null 或格式非法时按 `Parse` 规则置零。
#### `BigInt::BigInt`（方法）

```cpp
explicit BigInt(const String& text) : magnitude() , negative(false)
```

由十进制字符串构造，语义同 `BigInt(const char*)`。

- 参数 `text`：十进制文本，可带前导符号；不保证 NUL 结尾，内部会先拷贝。
#### `BigInt::Parse`（方法）

```cpp
static bool Parse(const char* text, BigInt& out)
```

解析十进制字符串；失败返回 false（out 被置零）

- 参数 `text`：以 NUL 结尾的文本，可为 null（返回 false）；可选前导 '+'/'-'，其余必须全为数字，不接受空白。
- 参数 `out`：输出：成功时写入解析值，失败或 null 时置零。
- 返回：解析成功为 true；null、空串或含非数字字符为 false。
#### `BigInt::Parse`（方法）

```cpp
static bool Parse(const String& text, BigInt& out)
```

解析 `String` 中的十进制文本，语义同 C 字符串重载。

- 参数 `text`：待解析文本；内部先拷入带 NUL 的连续缓冲，不要求 NUL 结尾。
- 参数 `out`：输出：成功时写入解析值，失败时置零。
- 返回：解析成功为 true，格式非法为 false。
#### `BigInt::Parse`（方法）

```cpp
static BigInt Parse(const char* text)
```

解析十进制文本并返回结果；失败时返回零而不报错。

- 参数 `text`：以 NUL 结尾的十进制文本，可为 null。
- 返回：解析出的整数；null、空串或非法字符时返回 0。
#### `BigInt::Zero`（方法）

```cpp
static BigInt Zero()
```

返回零值常量（空幅值、负号为 false）。

- 返回：新建的零值实例。
#### `BigInt::One`（方法）

```cpp
static BigInt One()
```

返回正一常量。

- 返回：幅值为 1、符号非负的实例。
#### `BigInt::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

判断幅值是否为空，即数值是否为零。

- 返回：值为零时 true；负号对结果无影响。
#### `BigInt::IsOne`（方法）

```cpp
bool IsOne() const noexcept
```

判断是否恰为正一。

- 返回：仅当非负且幅值为单 limb 的 1 时为 true，`-1` 返回 false。
#### `BigInt::IsEven`（方法）

```cpp
bool IsEven() const noexcept
```

判断最低有效位是否为 0；零按偶数处理。

- 返回：幅值为空或最低 limb 为偶数时 true，不受符号影响。
#### `BigInt::IsOdd`（方法）

```cpp
bool IsOdd() const noexcept
```

判断是否为奇数，等价于 `!IsEven()`。

- 返回：幅值最低位为 1 时 true；零返回 false。
#### `BigInt::Sign`（方法）

```cpp
int Sign() const noexcept
```

返回数值符号。

- 返回：零返回 0，负数为 -1，正数为 1。
#### `BigInt::BitLength`（方法）

```cpp
SizeType BitLength() const noexcept
```

有效比特数（不含符号）

- 返回：幅值的最高置位加一；零返回 0，负数与同幅值正数结果相同。
#### `BigInt::LimbCount`（方法）

```cpp
SizeType LimbCount() const noexcept
```

底层 limb 数（诊断 / 性能分析用）

- 返回：幅值占用的 limb 数量；零返回 0。
#### `BigInt::GetBit`（方法）

```cpp
bool GetBit(SizeType index) const noexcept
```

读取幅值中指定位置的比特（按绝对值，不含符号）。

- 参数 `index`：从 0 起的比特序号；越界返回 false。
- 返回：该位为 1 时 true；负数按幅值取位，与补码位不同。
#### `BigInt::SetBit`（方法）

```cpp
void SetBit(SizeType index, bool value)
```

设置或清除幅值中指定位置的比特，必要时扩容并规整化。

- 参数 `index`：从 0 起的比特序号；中间未使用的位补 0。
- 参数 `value`：true 置 1、false 清 0；清到全零时负号被清除。
#### `BigInt::IsPowerOfTwo`（方法）

```cpp
bool IsPowerOfTwo() const noexcept
```

是否为 2 的幂

- 返回：仅当值为正且幅值恰有一个置位时 true；零与负数返回 false。
#### `BigInt::Abs`（方法）

```cpp
BigInt Abs() const
```

取绝对值：清除负号，幅值保持不变。

- 返回：非负副本；零仍为零。
#### `BigInt::Negate`（方法）

```cpp
BigInt Negate() const
```

取相反数：仅对非零值翻转符号。

- 返回：符号取反的副本；零取反仍为零。
#### `BigInt::operator`（方法）

```cpp
BigInt operator-() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator+() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `BigInt::~`（方法）

```cpp
BigInt operator~() const
```

按位取反（补码语义：~x == -x - 1）

#### `BigInt::Add`（方法）

```cpp
BigInt Add(const BigInt& other) const
```

按符号/幅值规则相加：同号做幅值加法，异号转化为幅值相减。

- 参数 `other`：加数。
- 返回：两数之和；无溢出概念，结果精度随幅值增长。
#### `BigInt::Subtract`（方法）

```cpp
BigInt Subtract(const BigInt& other) const
```

减去给定值，等价于加上其相反数。

- 参数 `other`：减数。
- 返回：本值减 `other` 的差。
#### `BigInt::Multiply`（方法）

```cpp
BigInt Multiply(const BigInt& other) const
```

相乘：幅值相乘、符号按异或确定，任一操作数为零则返回零。

- 参数 `other`：乘数。
- 返回：精确乘积，不受机器字长限制。
#### `BigInt::Divide`（方法）

```cpp
BigInt Divide(const BigInt& other) const
```

除法（向零截断）；除零返回 0

- 参数 `other`：除数；为零时不抛异常，直接返回零。
- 返回：商的绝对值按幅值相除、小数部分截断，符号为两数符号异或。
#### `BigInt::Modulo`（方法）

```cpp
BigInt Modulo(const BigInt& other) const
```

取模（符号跟随被除数，与 C# / C++ 一致）

- 参数 `other`：除数；为零时不抛异常，返回零。
- 返回：余数满足 `被除数 = 商 × 除数 + 余数`，符号同被除数且绝对值小于除数。
#### `BigInt::DivRem`（方法）

```cpp
static void DivRem(const BigInt& dividend, const BigInt& divisor, BigInt& quotient, BigInt& remainder)
```

一次除法同时得到商与余数，避免分别调用 `Divide` 和 `Modulo` 各算一遍。

- 参数 `dividend`：被除数。
- 参数 `divisor`：除数；为零时两个输出均置零。
- 参数 `quotient`：输出：向零截断的商，符号为两数符号异或。
- 参数 `remainder`：输出：余数，符号跟随被除数。
#### `BigInt::operator`（方法）

```cpp
BigInt operator+(const BigInt& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator-(const BigInt& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator*(const BigInt& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator/(const BigInt& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator%(const BigInt& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt& operator+=(const BigInt& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt& operator-=(const BigInt& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt& operator*=(const BigInt& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt& operator/=(const BigInt& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt& operator%=(const BigInt& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt& operator++()
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt& operator--()
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator++(int)
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator--(int)
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `BigInt::Compare`（方法）

```cpp
static int Compare(const BigInt& lhs, const BigInt& rhs) noexcept
```

按数值比较（先比符号，同号再比幅值），与补码宽度无关。

- 参数 `lhs`：左操作数。
- 参数 `rhs`：右操作数。
- 返回：`lhs` 小于/等于/大于 `rhs` 时分别返回 -1/0/1。
#### `BigInt::operator`（方法）

```cpp
bool operator==(const BigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
bool operator!=(const BigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
bool operator<(const BigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
bool operator<=(const BigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
bool operator>(const BigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
bool operator>=(const BigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator<<(SizeType bits) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `bits`：输入参数 `bits`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator>>(SizeType bits) const
```

算术右移：负数向负无穷方向取整（与 .NET BigInteger 一致）

#### `BigInt::operator`（方法）

```cpp
BigInt operator&(const BigInt& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator|(const BigInt& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt operator^(const BigInt& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt& operator<<=(SizeType bits)
```

函数 `operator`：按参数完成对应操作。

- 参数 `bits`：输入参数 `bits`。
- 返回：操作结果。
#### `BigInt::operator`（方法）

```cpp
BigInt& operator>>=(SizeType bits)
```

函数 `operator`：按参数完成对应操作。

- 参数 `bits`：输入参数 `bits`。
- 返回：操作结果。
#### `BigInt::Power`（方法）

```cpp
static BigInt Power(const BigInt& base, UInt32 exponent)
```

幂：base ^ exponent（exponent 必须非负）

- 参数 `base`：底数，可为负数；负底数配奇指数时结果为负。
- 参数 `exponent`：无符号指数；为 0 时返回 1。
- 返回：精确幂；采用快速幂，只需 O(log exponent) 次大整数乘法。
#### `BigInt::ModPower`（方法）

```cpp
static BigInt ModPower(const BigInt& base, const BigInt& exponent, const BigInt& modulus)
```

模幂：(base ^ exponent) mod modulus —— RSA 的核心运算

- 参数 `base`：底数，先对模数取模。
- 参数 `exponent`：非负指数；传负数会导致算术右移无法收敛。
- 参数 `modulus`：模数；为零或一时返回 0。
- 返回：位于 `[0, |modulus|)` 的模幂结果，全程对模数取模避免中间值膨胀。
#### `BigInt::GreatestCommonDivisor`（方法）

```cpp
static BigInt GreatestCommonDivisor(const BigInt& a, const BigInt& b)
```

最大公约数（欧几里得）

- 参数 `a`：第一个整数，内部取绝对值。
- 参数 `b`：第二个整数，内部取绝对值。
- 返回：非负的最大公约数；两数均为零时返回 0。
#### `BigInt::ExtendedGcd`（方法）

```cpp
static BigInt ExtendedGcd(const BigInt& a, const BigInt& b, BigInt& x, BigInt& y)
```

扩展欧几里得：返回 gcd(a, b) 与系数 x, y 使 a·x + b·y = gcd

- 参数 `a`：第一个整数，可正可负。
- 参数 `b`：第二个整数，可正可负。
- 参数 `x`：输出：贝祖系数 x。
- 参数 `y`：输出：贝祖系数 y。
- 返回：最大公约数；`a` 为零时直接置 `x=0, y=1` 并返回 `b`。
#### `BigInt::TryModularInverse`（方法）

```cpp
static bool TryModularInverse(const BigInt& value, const BigInt& modulus, BigInt& inverse)
```

模逆元：a^{-1} mod modulus；不存在时返回 false

- 参数 `value`：待求逆的整数，先对模数取模。
- 参数 `modulus`：模数，应为大于 1 的正整数；为零或互质性不满足时失败。
- 参数 `inverse`：输出：位于 `[0, modulus)` 的逆元，仅成功时有效。
- 返回：当 `gcd(value mod modulus, modulus) == 1` 时为 true，否则为 false。
#### `BigInt::TrySquareRoot`（方法）

```cpp
static bool TrySquareRoot(const BigInt& value, BigInt& result)
```

整数平方根；负数返回 false

- 参数 `value`：被开方数，须非负。
- 参数 `result`：输出：向下取整的平方根 `⌊√value⌋`，失败时不保证有效。
- 返回：非负时 true 并写出结果，负数时 false。
- 说明：牛顿迭代，所需除法次数随比特数增长；零与一直接返回。
#### `BigInt::IsProbablePrime`（方法）

```cpp
bool IsProbablePrime(int rounds = 24) const
```

Miller-Rabin 素性检测（对任意大小均使用固定基，实用强度 2^-128）

- 参数 `rounds`：检测轮数，默认 24；每轮换一个固定 witness，轮数越大误判率越低。
- 返回：大于 1 且通过全部轮次时 true（仍可能是伪素数）；小于 2 或查出合数因子时 false。
#### `BigInt::Factorial`（方法）

```cpp
static BigInt Factorial(UInt32 n)
```

阶乘

- 参数 `n`：非负整数；0 与 1 的阶乘均为 1。
- 返回：`n!` 的精确值；幅值随 n 迅速增长，受可用内存限制。
#### `BigInt::ToString`（方法）

```cpp
String ToString() const
```

十进制字符串

- 返回：十进制文本，负数带前导 '-'，零写作 "0"。
#### `BigInt::ToStdString`（方法）

```cpp
std::string ToStdString() const
```

把十进制表示转换为标准库字符串，便于与 STL 代码互操作。

- 返回：与 `ToString` 内容相同的 `std::string`。
#### `BigInt::ToHexString`（方法）

```cpp
String ToHexString() const
```

十六进制字符串（每 limb 固定 8/16 位，便于密码学调试）

- 返回：大写十六进制文本，高位补 0 被省略；零写作 "0"，负数带前导 '-'。
#### `BigInt::TryToInt64`（方法）

```cpp
bool TryToInt64(Int64& result) const
```

尝试转为 Int64；溢出返回 false

- 参数 `result`：输出：值在 `[-2^63, 2^63-1]` 内时写入对应整数，失败时不变。
- 返回：幅值可由 64 位无符号表示且符号在目标范围内时为 true，否则为 false。
#### `BigInt::ToUInt64Truncated`（方法）

```cpp
UInt64 ToUInt64Truncated() const
```

转为 UInt64（截断到低 64 位）

- 返回：幅值的低 64 位；负数为该值的二进制取反加一，溢出被静默截断。
#### `BigInt::GetHash`（方法）

```cpp
SizeType GetHash() const
```

基于幅值 limb 字节计算哈希，供 `Hash` 特化使用。

- 返回：幅值字节流的哈希值；符号不参与，因此 `+x` 与 `-x` 哈希相同。
#### `FixedBigInt`（类型）

```cpp
class FixedBigInt {
```

类型 `FixedBigInt`：职责与用法见下列公开成员。

#### `FixedBigInt::Limb`（别名）

```cpp
using Limb = Implementation::Limb
```

别名 `Limb`：等价于声明中的目标类型。

#### `FixedBigInt::DoubleLimb`（别名）

```cpp
using DoubleLimb = Implementation::DoubleLimb
```

别名 `DoubleLimb`：等价于声明中的目标类型。

#### `FixedBigInt::BitWidth`（字段）

```cpp
static constexpr SizeType BitWidth = Bits
```

模板参数给定的二进制宽度；所有算术在模 2^Bits 上进行。

#### `FixedBigInt::FixedBigInt`（方法）

```cpp
FixedBigInt() noexcept
```

默认构造为定宽零值，所有 limb 清零。

#### `FixedBigInt::FixedBigInt`（方法）

```cpp
FixedBigInt(int value) noexcept
```

由 32 位有符号整数构造，结果按模 2^Bits 回绕。

- 参数 `value`：任意 `int`；超出可表示范围时高位被截断。
#### `FixedBigInt::FixedBigInt`（方法）

```cpp
FixedBigInt(UInt64 value) noexcept
```

由 64 位无符号整数构造，结果按模 2^Bits 回绕。

- 参数 `value`：任意 `UInt64`；Bits 小于 64 时高位被截断。
#### `FixedBigInt::FromBigInt`（方法）

```cpp
static FixedBigInt FromBigInt(const BigInt& value)
```

由 BigInt 转换（超出 Bits 的部分截断，等价于模 2^Bits）

- 参数 `value`：任意精度整数，零直接得到定宽零值。
- 返回：保留低 `Bits` 位的定宽值，高位按补码回绕丢弃。
#### `FixedBigInt::ToBigInt`（方法）

```cpp
BigInt ToBigInt() const
```

转为动态 BigInt

- 返回：数值相等的动态整数，按最高位还原符号；零返回 0。
- 说明：当前实现经十进制字符串中转，故转换路径上会多一次格式化与解析开销。
#### `FixedBigInt::IsNegative`（方法）

```cpp
bool IsNegative() const noexcept
```

判断最高位（符号位）是否为 1。

- 返回：按补码表示为负数时 true，否则 false。
#### `FixedBigInt::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

判断所有 limb 是否全为零。

- 返回：定宽值为零时 true，否则 false。
#### `FixedBigInt::Sign`（方法）

```cpp
int Sign() const noexcept
```

返回定宽值的符号。

- 返回：零返回 0，最高位为 1 返回 -1，其余返回 1。
#### `FixedBigInt::Data`（方法）

```cpp
const Limb* Data() const noexcept
```

读取底层小端 limb 数组的只读视图。

- 返回：指向内部数组的指针，元素个数由 `LimbCount` 给出，内容为补码表示。
#### `FixedBigInt::Data`（方法）

```cpp
Limb* Data() noexcept
```

提供底层小端 limb 数组的可写访问。

- 返回：指向内部数组的指针；直接修改后须自行维持补码不变式。
#### `FixedBigInt::GetBit`（方法）

```cpp
bool GetBit(SizeType index) const noexcept
```

读取补码表示中指定位置的比特。

- 参数 `index`：从 0 起的比特序号；大于等于 `Bits` 时按符号位返回。
- 返回：该位为 1 时 true；负数的高位按符号扩展返回 true。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator+(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator-() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator-(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator*(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator/(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator%(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator<<(SizeType bits) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `bits`：输入参数 `bits`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator>>(SizeType bits) const noexcept
```

算术右移（符号位填充）

#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator&(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator|(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt operator^(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::~`（方法）

```cpp
FixedBigInt operator~() const noexcept
```

函数 `~`：按参数完成对应操作。

- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt& operator+=(const FixedBigInt& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt& operator-=(const FixedBigInt& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt& operator*=(const FixedBigInt& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt& operator/=(const FixedBigInt& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt& operator%=(const FixedBigInt& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt& operator<<=(SizeType bits) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `bits`：输入参数 `bits`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
FixedBigInt& operator>>=(SizeType bits) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `bits`：输入参数 `bits`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
bool operator==(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
bool operator!=(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
bool operator<(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
bool operator<=(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
bool operator>(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::operator`（方法）

```cpp
bool operator>=(const FixedBigInt& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FixedBigInt::ToString`（方法）

```cpp
String ToString() const
```

先转为动态 `BigInt` 再输出十进制，按最高位还原数值符号。

- 返回：带符号十进制文本，零写作 "0"。
#### `FixedBigInt::ToHexString`（方法）

```cpp
String ToHexString() const
```

按底层补码 limb 输出大写十六进制，不附加负号。

- 返回：十六进制文本，前导零被省略；零写作 "0"，负数呈现为补码形式。
#### `Int128Fixed`（别名）

```cpp
using Int128Fixed = FixedBigInt<128>
```

别名 `Int128Fixed`：等价于声明中的目标类型。

#### `Int256Fixed`（别名）

```cpp
using Int256Fixed = FixedBigInt<256>
```

别名 `Int256Fixed`：等价于声明中的目标类型。

#### `Int512Fixed`（别名）

```cpp
using Int512Fixed = FixedBigInt<512>
```

别名 `Int512Fixed`：等价于声明中的目标类型。

#### `BigInteger`（别名）

```cpp
using BigInteger = BigInt
```

别名 `BigInteger`：等价于声明中的目标类型。

#### `Hash`（类型）

```cpp
struct Hash<ASL::Mathematics::BigInt> {
```

类型 `Hash`：职责与用法见下列公开成员。

#### `Hash::operator`（方法）

```cpp
SizeType operator()(const ASL::Mathematics::BigInt& value) const noexcept
```

哈希函子，转发到 `BigInt::GetHash`。

- 参数 `value`：待哈希的整数。
- 返回：由幅值字节计算的哈希值；正负同幅值得到相同哈希。
## ASL/Mathematics/BigIntCore.h

#### `Limb`（别名）

```cpp
using Limb = UInt64
```

别名 `Limb`：等价于声明中的目标类型。

#### `DoubleLimb`（别名）

```cpp
using DoubleLimb = UInt128
```

别名 `DoubleLimb`：等价于声明中的目标类型。

#### `LimbBits`（字段）

```cpp
inline constexpr SizeType LimbBits = 64
```

保存 `LimbBits` 的状态；类型与取值范围见声明。

#### `Limb`（别名）

```cpp
using Limb = UInt32
```

别名 `Limb`：等价于声明中的目标类型。

#### `DoubleLimb`（别名）

```cpp
using DoubleLimb = UInt64
```

别名 `DoubleLimb`：等价于声明中的目标类型。

#### `LimbBits`（字段）

```cpp
inline constexpr SizeType LimbBits = 32
```

保存 `LimbBits` 的状态；类型与取值范围见声明。

#### `sizeof`（方法）

```cpp
inline constexpr SizeType LimbBytes = sizeof(Limb)
```

保存 `LimbBytes` 的状态；类型与取值范围见声明。

#### `LimbList`（别名）

```cpp
using LimbList = Collections::List<Limb>
```

别名 `LimbList`：等价于声明中的目标类型。

#### `LimbSpan`（别名）

```cpp
using LimbSpan = Collections::Span<const Limb>
```

别名 `LimbSpan`：等价于声明中的目标类型。

#### `DecimalChunkBase`（字段）

```cpp
inline constexpr Limb DecimalChunkBase = 1000000000
```

十进制分块基数：每块 9 位，保证 10^9 能放进任意 limb

#### `DecimalChunkDigits`（字段）

```cpp
inline constexpr int DecimalChunkDigits = 9
```

保存 `DecimalChunkDigits` 的状态；类型与取值范围见声明。

#### `LimbMath`（类型）

```cpp
struct LimbMath {
```

类型 `LimbMath`：职责与用法见下列公开成员。

#### `LimbMath::Multiply`（方法）

```cpp
static void Multiply(Limb a, Limb b, Limb& high, Limb& low) noexcept
```

a * b -> (high, low)

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 参数 `low`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LimbMath::Divide`（方法）

```cpp
static Limb Divide(Limb high, Limb low, Limb divisor, Limb& remainder) noexcept
```

(high, low) / divisor -> 商；remainder 为余数。要求 high < divisor

- 参数 `high`：其类型与用途由方法签名决定。
- 参数 `low`：其类型与用途由方法签名决定。
- 参数 `divisor`：其类型与用途由方法签名决定。
- 参数 `remainder`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigIntCore`（类型）

```cpp
struct BigIntCore {
```

类型 `BigIntCore`：职责与用法见下列公开成员。

#### `BigIntCore::Trim`（方法）

```cpp
static void Trim(LimbList& value) noexcept
```

去掉高位零 limb，保持表示的唯一性

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigIntCore::Compare`（方法）

```cpp
static int Compare(LimbSpan a, LimbSpan b) noexcept
```

比较绝对值：返回 -1 / 0 / 1

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigIntCore::IsZero`（方法）

```cpp
static bool IsZero(LimbSpan value) noexcept
```

判断 `IsZero` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BigIntCore::BitLength`（方法）

```cpp
static SizeType BitLength(LimbSpan value) noexcept
```

有效比特数（0 返回 0）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BigIntCore::GetBit`（方法）

```cpp
static bool GetBit(LimbSpan value, SizeType index) noexcept
```

获取 `GetBit` 对应的值；只读，不改变对象状态。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::SetBit`（方法）

```cpp
static void SetBit(LimbList& value, SizeType index, bool bit) noexcept
```

设置某一位（会按需扩容）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `bit`：位索引或位掩码。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::Add`（方法）

```cpp
static void Add(LimbList& out, LimbSpan a, LimbSpan b)
```

out = a + b（out 不可与 a / b 为同一对象）

- 参数 `out`：其类型与用途由方法签名决定。
- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::Subtract`（方法）

```cpp
static void Subtract(LimbList& out, LimbSpan a, LimbSpan b)
```

out = a - b，要求 a >= b

- 参数 `out`：其类型与用途由方法签名决定。
- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::AddAt`（方法）

```cpp
static void AddAt(LimbList& target, SizeType offset, LimbSpan addend)
```

target += addend << (offset 个 limb)

- 参数 `target`：其类型与用途由方法签名决定。
- 参数 `offset`：相对起始位置的偏移量。
- 参数 `addend`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::SubtractAt`（方法）

```cpp
static void SubtractAt(LimbList& target, SizeType offset, LimbSpan subtrahend)
```

target -= subtrahend << (offset 个 limb)，调用方保证不会下溢

- 参数 `target`：其类型与用途由方法签名决定。
- 参数 `offset`：相对起始位置的偏移量。
- 参数 `subtrahend`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::MultiplyAddSmall`（方法）

```cpp
static void MultiplyAddSmall(LimbList& value, Limb factor, Limb addend)
```

乘以一个小因子并加上一个小的加数：value = value * factor + addend

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `factor`：其类型与用途由方法签名决定。
- 参数 `addend`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::MultiplySchool`（方法）

```cpp
static void MultiplySchool(LimbList& out, LimbSpan a, LimbSpan b)
```

小数学校法（基线）：O(n·m)

- 参数 `out`：其类型与用途由方法签名决定。
- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::MultiplyFixed`（方法）

```cpp
static SizeType MultiplyFixed(Limb* out, SizeType outCapacity, LimbSpan a, LimbSpan b) noexcept
```

固定缓冲区乘法：结果写入调用方提供的 out（容量 outCapacity 个 limb）， 超出部分直接截断（用于 FixedBigInt 的“定宽回绕”语义），全程无堆分配。 返回实际写入的有效 limb 数。

- 参数 `out`：其类型与用途由方法签名决定。
- 参数 `outCapacity`：其类型与用途由方法签名决定。
- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::MultiplySubtract`（方法）

```cpp
static bool MultiplySubtract(Limb* window, LimbSpan value, Limb multiplier) noexcept
```

window[0 .. n] -= multiplier × value[0 .. n-1] 返回 true 表示结果为负（调用方需回补除数）

- 参数 `window`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `multiplier`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::MultiplyAddBack`（方法）

```cpp
static void MultiplyAddBack(Limb* window, LimbSpan value) noexcept
```

window[0 .. n] += value[0 .. n-1]（回补除数）

- 参数 `window`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::EstimateQuotient`（方法）

```cpp
static Limb EstimateQuotient(Limb* const un, const Limb* const vn, SizeType n, SizeType index) noexcept
```

估商 + 修正（Knuth D3 的高精度形式）。 前置条件：un[index .. index+n] 与 vn 都已归一化，且 un[index+n] <= vn[n-1]（Knuth 的不变式）。 关键点：当 un[index+n] == vn[n-1] 时，两位除法的商恰好等于基数 b， 直接塞进一个 limb 会静默丢最高位（这就是曾经 `(p-1)² mod p` 出错的 根因）。Knuth 要求此时钳制到 b-1 并把“多出来的一个除数”退回到余数， 也就是 Hacker's Delight 里 `if (qhat >= b)` 那一支。这里全程用 DoubleLimb 承载商与余数，钳制后才缩回 Limb。

#### `BigIntCore::DivideCore`（方法）

```cpp
static void DivideCore(Limb* quotient, Limb* remainder, Limb* unScratch, Limb* vnScratch, LimbSpan dividend, LimbSpan divisor) noexcept
```

除法核心：调用方预先分配四块缓冲区 quotient —— 长度 >= m+1 remainder —— 长度 >= n unScratch —— 长度 >= m+n+1 vnScratch —— 长度 >= n 前置条件：divisor 非空且 dividend > divisor（严格大于）

#### `BigIntCore::DivideFixed`（方法）

```cpp
static void DivideFixed(Limb* quotient, SizeType quotientCapacity, Limb* remainder, SizeType remainderCapacity, LimbSpan a, LimbSpan b) noexcept
```

固定缓冲区除法：被除数 a、除数 b，商写入 quotient、余数写入 remainder； 容量不足时静默截断。全程无堆分配（上限 512 个 limb）。

#### `BigIntCore::KaratsubaThreshold`（字段）

```cpp
static constexpr SizeType KaratsubaThreshold = 32
```

Karatsuba 阈值：低于此规模时，学校法的常数开销更小

#### `BigIntCore::Multiply`（方法）

```cpp
static void Multiply(LimbList& out, LimbSpan a, LimbSpan b)
```

乘法入口：自动在“学校法”与“Karatsuba”之间切换

- 参数 `out`：其类型与用途由方法签名决定。
- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::Divide`（方法）

```cpp
static void Divide(LimbList& out, LimbList& remainderOut, LimbSpan dividend, LimbSpan divisor)
```

out = dividend / divisor，remainderOut = dividend % divisor（divisor 必须非 0）

- 参数 `out`：其类型与用途由方法签名决定。
- 参数 `remainderOut`：其类型与用途由方法签名决定。
- 参数 `dividend`：其类型与用途由方法签名决定。
- 参数 `divisor`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::ShiftLeftBitsInPlace`（方法）

```cpp
static void ShiftLeftBitsInPlace(Limb* data, SizeType count, SizeType bits) noexcept
```

在已分配的 limb 数组内左移 bits 位（高位溢出丢弃）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BigIntCore::ShiftRightBitsInPlace`（方法）

```cpp
static void ShiftRightBitsInPlace(Limb* data, SizeType count, SizeType bits) noexcept
```

提供 `ShiftRightBitsInPlace` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigIntCore::ShiftLeft`（方法）

```cpp
static void ShiftLeft(LimbList& value, SizeType bits)
```

value <<= bits（会自动扩容）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigIntCore::ShiftRight`（方法）

```cpp
static void ShiftRight(LimbList& value, SizeType bits)
```

value >>= bits（低位丢弃）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigIntCore::FromUInt64`（方法）

```cpp
static void FromUInt64(LimbList& out, UInt64 value)
```

从输入构造或解析出 `FromUInt64` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `out`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigIntCore::ToUInt64`（方法）

```cpp
static bool ToUInt64(LimbSpan value, UInt64& result)
```

尝试转为 UInt64；放不下时返回 false

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigIntCore::ToDecimal`（方法）

```cpp
static void ToDecimal(LimbSpan value, Collections::List<char>& out)
```

生成十进制表示（不含符号），字符写入 out（高位在前）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `out`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BigIntCore::FromDecimal`（方法）

```cpp
static void FromDecimal(const char* text, SizeType length, LimbList& out)
```

解析十进制字符串（可含前导 '+'/'-'，由调用方处理符号）

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `out`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Mathematics/BigModOps.h

#### `BigModOps`（类型）

```cpp
class BigModOps final {
```

64 位安全模运算工具（加法倍增乘法）。

#### `BigModOps::BigModOps`（方法）

```cpp
BigModOps()
```

静态类，禁止实例化。

#### `BigModOps::AddMod`（方法）

```cpp
static UInt64 AddMod(UInt64 a, UInt64 b, UInt64 mod) noexcept
```

模加，避免溢出。

- 参数 `a`：加数。
- 参数 `b`：加数。
- 参数 `mod`：模数。
- 返回：结果，mod 为 0 返回 0。
#### `BigModOps::MulMod`（方法）

```cpp
static UInt64 MulMod(UInt64 a, UInt64 b, UInt64 mod) noexcept
```

二进制倍增模乘，避免中间溢出。

- 参数 `a`：因数。
- 参数 `b`：因数。
- 参数 `mod`：模数。
- 返回：结果，mod 为 0 返回 0。
#### `BigModOps::PowMod`（方法）

```cpp
static UInt64 PowMod(UInt64 base, UInt64 exp, UInt64 mod) noexcept
```

模幂运算。

- 参数 `base`：底数。
- 参数 `exp`：指数。
- 参数 `mod`：模数。
- 返回：结果，mod 为 1 返回 0，mod 为 0 返回 0。
#### `BigModOps::HammingDistance`（方法）

```cpp
static SizeType HammingDistance(UInt64 left, UInt64 right) noexcept
```

两个 64 位字的汉明距离（SWAR 位计数）。

- 参数 `left`：左侧字。
- 参数 `right`：右侧字。
- 返回：不同位的个数。
#### `BigModOps::JaccardBits`（方法）

```cpp
static double JaccardBits(UInt64 left, UInt64 right) noexcept
```

两个位集的 Jaccard 相似度（交集除以并集）。

- 参数 `left`：左侧位集。
- 参数 `right`：右侧位集。
- 返回：0 到 1 的相似度。
#### `BigModOps::BoundedLevenshteinLite`（方法）

```cpp
static SizeType BoundedLevenshteinLite(const char* first, SizeType firstLength, const char* second, SizeType secondLength, SizeType limit) noexcept
```

带上限截断的编辑距离（第二串不超过 64 字符，超过上限返回 limit + 1）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度，须不大于 64。
- 参数 `limit`：距离上限。
- 返回：编辑距离；超过上限或未支持长度返回 limit + 1。
#### `BigModOps::ApproxSimilarity`（方法）

```cpp
static double ApproxSimilarity(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

基于字节直方图的近似相似度（允许精度损失，线性时间）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：0 到 1 的相似度。
#### `BigModOps::CommonPrefixLength`（方法）

```cpp
static SizeType CommonPrefixLength(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

公共前缀长度（每次比较 8 字节块的快速路径）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：公共前缀字符数。
## ASL/Mathematics/BoundaryValue.h

#### `BvpPoint`（类型）

```cpp
struct BvpPoint {
```

边值问题解轨迹上的一个采样点。

- 类型参数 `T`：标量类型（浮点）。
#### `BvpPoint::X`（字段）

```cpp
T X
```

自变量 x。

#### `BvpPoint::Y`（字段）

```cpp
T Y
```

解值 y(x)。

#### `BvpPoint::Slope`（字段）

```cpp
T Slope
```

一阶导数 y'(x)。

#### `BvpSolution`（类型）

```cpp
struct BvpSolution {
```

边值问题的求解结果。

- 类型参数 `T`：标量类型（浮点）。
#### `BvpSolution::Points`（字段）

```cpp
Collections::List<BvpPoint<T>> Points
```

轨迹采样点（含首尾，共 steps+1 个）。

#### `BvpSolution::Iterations`（字段）

```cpp
SizeType Iterations
```

割线法实际迭代次数。

#### `BvpSolution::T`（方法）

```cpp
T Residual = T(0)
```

最终残差 |y(b; s) - yb|。

#### `BvpSolution::Converged`（字段）

```cpp
bool Converged = false
```

是否在给定容差内收敛。

#### `BvpSolution::T`（方法）

```cpp
T InitialSlope = T(0)
```

求得的初值斜率 y'(a)（收敛时才有意义）。

#### `BvpRk4Step`（方法）

```cpp
inline void BvpRk4Step(TFunction& function, T x, T& y, T& z, T step)
```

对 y'=z, z'=f(x,y,z) 做一步经典 RK4。

#### `BvpIntegrateEndpoint`（方法）

```cpp
inline void BvpIntegrateEndpoint(TFunction& function, T a, T ya, T slope, T b, SizeType steps, T& endY)
```

用给定初值斜率积分到 b，只回传终点值（打靶迭代用）。

#### `BvpIntegrateTrajectory`（方法）

```cpp
inline Collections::List<BvpPoint<T>> BvpIntegrateTrajectory( TFunction& function, T a, T ya, T slope, T b, SizeType steps)
```

用收敛斜率积分并保留完整轨迹。

#### `BvpSolveTridiagonal`（方法）

```cpp
inline bool BvpSolveTridiagonal(const T* lower, const T* diagonal, const T* upper, const T* rightHandSide, T* solution, SizeType count)
```

追赶法（Thomas 算法）解三对角方程组。lower/diagonal/upper/rhs 长度均为 count， lower[0] 与 upper[count-1] 不参与计算。

- 返回：主元是否全程非退化（false 表示矩阵近似奇异，结果不可用）。
#### `SolveBvpShooting`（方法）

```cpp
BvpSolution<T> SolveBvpShooting( TFunction&& function, T a, T ya, T b, T yb, SizeType steps, T slopeGuess1, T slopeGuess2, SizeType maxIterations = 100, T tolerance = T(1e-10))
```

用打靶法求解二阶两点边值问题 y''=f(x,y,y')。

- 参数 `function`：右端函数 f(x, y, slope)。
- 参数 `a`：左端点。
- 参数 `ya`：左端边界值 y(a)。
- 参数 `b`：右端点，必须大于 a。
- 参数 `yb`：右端边界值 y(b)。
- 参数 `steps`：积分步数（至少 2）。
- 参数 `slopeGuess1`：初值斜率的首个猜测。
- 参数 `slopeGuess2`：初值斜率的第二个猜测（应与首个不同）。
- 参数 `maxIterations`：割线法最大迭代次数。
- 参数 `tolerance`：残差收敛容差（绝对值）。
- 类型参数 `TFunction`：右端函数 f(x, y, y') -> y''。
- 类型参数 `T`：标量类型（浮点）。
- 返回：求解结果，含轨迹、迭代次数、残差与收敛标志。
- 说明：割线法不保证全局收敛：若两个猜测都远离真斜率，可能收敛到错误的根或不收敛。 调用方应检查 `Converged` 与 `Residual`，必要时换一组猜测。 对非线性很强的问题，可减小步长（增大 steps）以稳定积分。
#### `SolveBvpFiniteDifference`（方法）

```cpp
BvpSolution<T> SolveBvpFiniteDifference( TFunction&& function, T a, T ya, T b, T yb, SizeType steps, SizeType maxIterations = 50, T tolerance = T(1e-12))
```

用有限差分法求解二阶两点边值问题 y''=f(x,y,y')。

- 参数 `function`：右端函数 f(x, y, slope)。
- 参数 `a`：左端点。
- 参数 `ya`：左端边界值 y(a)。
- 参数 `b`：右端点，必须大于 a。
- 参数 `yb`：右端边界值 y(b)。
- 参数 `steps`：网格区间数（至少 2，节点数 steps+1）。
- 参数 `maxIterations`：Newton 迭代最大次数。
- 参数 `tolerance`：收敛容差：一次 Newton 更新 max|Δy| 的绝对值上限。
- 类型参数 `TFunction`：右端函数 f(x, y, y') -> y''。
- 类型参数 `T`：标量类型（浮点）。
- 返回：求解结果，含轨迹、迭代次数、残差与收敛标志。
- 说明：与打靶法互补：不需要初值斜率猜测，也不沿积分路径放大误差， 适用于打靶法难收敛的强非线性/刚性边值问题。离散为中心差分 （截断误差 O(h²)），Newton 迭代的雅可比是三对角的，用追赶法求解； df/dy 与 df/dy' 由中心差分数值求导得到，调用方只需提供 f。 对角占优时追赶法稳定；若主元退化（如 fy 为大负值破坏占优）则 返回 Converged=false。收敛判定依赖初值（线性插值）足够接近真解； 多解问题（如 y''=2y³ 的 ±1/x 双分支）边界值通常已定出分支。
## ASL/Mathematics/CoinProblem.h

#### `CoinProblem`（类型）

```cpp
class CoinProblem final {
```

硬币问题与线性丢番图。

#### `CoinProblem::Invalid`（字段）

```cpp
static constexpr UInt32 Invalid = 0xFFFFFFFFu
```

无解/无定义时返回的 UInt32 哨兵。

#### `CoinProblem::InvalidFrobenius`（字段）

```cpp
static constexpr UInt64 InvalidFrobenius = 0xFFFFFFFFFFFFFFFFull
```

Frobenius 数无定义时返回的 UInt64 哨兵。

#### `CoinProblem::ExtendedGcd`（方法）

```cpp
static Int64 ExtendedGcd(Int64 a, Int64 b, Int64& x, Int64& y) noexcept
```

扩展欧几里得：返回 gcd 并给出 `a·x + b·y = gcd`。

- 参数 `a`：整数（可负）。
- 参数 `b`：整数（可负）。
- 参数 `x`：输出系数。
- 参数 `y`：输出系数。
- 返回：非负 gcd；`a == b == 0` 时为 0。
#### `CoinProblem::SolveLinear`（方法）

```cpp
static bool SolveLinear(Int64 a, Int64 b, Int64 c, Int64& x, Int64& y) noexcept
```

求 `a·x + b·y = c` 的一组整数解。

- 参数 `a`：系数。
- 参数 `b`：系数。
- 参数 `c`：右端常数。
- 参数 `x`：输出解。
- 参数 `y`：输出解。
- 返回：有整数解返回 true。
#### `CoinProblem::IsRepresentable`（方法）

```cpp
static bool IsRepresentable(const UInt32* coins, SizeType count, UInt32 amount)
```

判断金额能否由不限量的面额表示。

- 参数 `coins`：面额数组（0 被忽略）。
- 参数 `count`：面额个数。
- 参数 `amount`：目标金额。
- 返回：可表示返回 true；非法输入返回 false。
#### `CoinProblem::FrobeniusNumber`（方法）

```cpp
static UInt64 FrobeniusNumber(UInt32 a, UInt32 b) noexcept
```

两枚互素硬币的 Frobenius 数 `ab - a - b`。

- 参数 `a`：第一枚面额（正）。
- 参数 `b`：第二枚面额（正）。
- 返回：最大不可表示金额；非互素/非法返回 `InvalidFrobenius`。
#### `CoinProblem::LargestNonRepresentable`（方法）

```cpp
static UInt32 LargestNonRepresentable(const UInt32* coins, SizeType count, UInt32 limit)
```

在 `[0, limit]` 内找最大不可表示金额。

- 参数 `coins`：面额数组（0 被忽略）。
- 参数 `count`：面额个数。
- 参数 `limit`：搜索上界（含）。
- 返回：最大不可表示金额；gcd 非 1 或全部可表示返回 `Invalid`。
## ASL/Mathematics/Combinatorics.h

#### `Combinatorics`（类型）

```cpp
class Combinatorics final {
```

组合枚举与计数静态门面。

#### `Combinatorics::NextPermutation`（方法）

```cpp
static bool NextPermutation(Collections::List<UInt32>& sequence)
```

把序列变成下一个字典序排列；已是最大排列时回到最小并返回 false。

- 参数 `sequence`：待推进的序列（原地修改）。
- 返回：推进成功时 true。
#### `Combinatorics::Permutations`（方法）

```cpp
static Collections::List<Collections::List<UInt32>> Permutations( Collections::List<UInt32> values)
```

全部字典序排列（重复元素只出现一次）。

- 参数 `values`：元素集合。
- 返回：排列列表；空输入返回一个空排列。
#### `Combinatorics::NextCombination`（方法）

```cpp
static bool NextCombination(Collections::List<UInt32>& combination, UInt32 n)
```

推进到下一个 k 组合（元素来自 0..n−1）。

- 参数 `combination`：当前组合（升序，原地修改）。
- 参数 `n`：元素总数。
- 返回：还有下一个时 true；已是最后一个时返回 false 并保持不变。
#### `Combinatorics::Combinations`（方法）

```cpp
static Collections::List<Collections::List<UInt32>> Combinations( UInt32 n, UInt32 k)
```

枚举全部 k 组合（按字典序）。

- 参数 `n`：元素总数。
- 参数 `k`：选取个数。
- 返回：组合列表；k>n 时返回空列表。
#### `Combinatorics::Subsets`（方法）

```cpp
static Collections::List<Collections::List<UInt32>> Subsets(UInt32 n)
```

枚举幂集（2^n 个子集，按大小再按字典序）。

- 参数 `n`：元素总数，建议不超过 20。
- 返回：子集列表（每个子集升序）。
#### `Combinatorics::CartesianProduct`（方法）

```cpp
static Collections::List<Collections::List<UInt32>> CartesianProduct( const Collections::List<Collections::List<UInt32>>& dimensions)
```

多维笛卡尔积。

- 参数 `dimensions`：每一维的取值列表。
- 返回：所有组合（按第一维最慢变化）。
#### `Combinatorics::StirlingSecondKind`（方法）

```cpp
static UInt64 StirlingSecondKind(UInt32 n, UInt32 k)
```

第二类 Stirling 数 S(n,k)：把 n 个元素分成 k 个非空子集。

- 参数 `n`：元素数。
- 参数 `k`：子集数。
- 返回：S(n,k)。
#### `Combinatorics::BellNumber`（方法）

```cpp
static UInt64 BellNumber(UInt32 n)
```

Bell 数 B(n)：n 个元素的集合划分数。

- 参数 `n`：元素数。
- 返回：B(n)。
#### `Combinatorics::Derangement`（方法）

```cpp
static UInt64 Derangement(UInt32 n)
```

错排数 !n：n 个元素全部不在原位的排列数。

- 参数 `n`：元素数。
- 返回：!n。
#### `Combinatorics::IntegerPartitions`（方法）

```cpp
static Collections::List<Collections::List<UInt32>> IntegerPartitions(UInt32 n)
```

整数 n 的全部划分（每项非增）。

- 参数 `n`：待划分整数。
- 返回：划分列表。
#### `Combinatorics::Multinomial`（方法）

```cpp
static UInt64 Multinomial(const Collections::List<UInt32>& counts)
```

多项式系数 (Σcᵢ)! / ∏cᵢ!。

- 参数 `counts`：各组数量。
- 返回：多项式系数。
#### `Combinatorics::ExtractBits`（方法）

```cpp
static UInt64 ExtractBits(UInt64 value, SizeType offset, SizeType width) noexcept
```

从 64 位字中提取任意位段；width 为 0 返回 0。

- 参数 `value`：源字。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：提取的位段值。
#### `Combinatorics::InsertBits`（方法）

```cpp
static UInt64 InsertBits(UInt64 target, UInt64 field, SizeType offset, SizeType width) noexcept
```

把位段写入目标字的指定位置（先清零再写入）。

- 参数 `target`：目标字。
- 参数 `field`：待写入位段。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：更新后的字。
#### `Combinatorics::BitLength`（方法）

```cpp
static SizeType BitLength(UInt64 value) noexcept
```

整数最高置位位置加一（0 返回 0）。

- 参数 `value`：输入无符号整数。
- 返回：有效二进制位数。
#### `Combinatorics::RoundUpPow2`（方法）

```cpp
static UInt64 RoundUpPow2(UInt64 value) noexcept
```

向上取整到 2 的幂（不超过 2 的 63 次方）。

- 参数 `value`：输入整数。
- 返回：不小于输入的最小 2 的幂。
#### `Combinatorics::AlignDown`（方法）

```cpp
static UInt64 AlignDown(UInt64 value, UInt64 alignment) noexcept
```

按 2 的幂对齐向下取整；alignment 非 2 的幂时退化为加法取模。

- 参数 `value`：输入值。
- 参数 `alignment`：对齐粒度。
- 返回：对齐后的值。
#### `PermutationRank`（类型）

```cpp
class PermutationRank final {
```

排列字典序编号。

#### `PermutationRank::MaxLength`（字段）

```cpp
static constexpr UInt32 MaxLength = 20
```

支持的最大排列长度。

#### `PermutationRank::Factorial`（方法）

```cpp
static UInt64 Factorial(UInt32 n) noexcept
```

阶乘；n > 20 返回 0。

- 参数 `n`：非负整数。
- 返回：n! 或 0。
#### `PermutationRank::Rank`（方法）

```cpp
static bool Rank(const UInt32* permutation, UInt32 count, UInt64& rank) noexcept
```

求排列的字典序名次。

- 参数 `permutation`：长度 `count` 的排列。
- 参数 `count`：排列长度。
- 参数 `rank`：输出名次。
- 返回：成功返回 true。
#### `PermutationRank::Unrank`（方法）

```cpp
static bool Unrank(UInt64 rank, UInt32 count, UInt32* permutation) noexcept
```

按字典序名次还原排列。

- 参数 `rank`：名次，须小于 `count!`。
- 参数 `count`：排列长度。
- 参数 `permutation`：输出排列。
- 返回：成功返回 true。
#### `PermutationRank::PrefixSum`（方法）

```cpp
static void PrefixSum(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀和扫描：output[i] 为 data[0..i] 之和。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值；length 为 0 时不动作。
#### `PermutationRank::DiffArray`（方法）

```cpp
static void DiffArray(const Int32* data, SizeType length, Int32* output) noexcept
```

一阶差分：output[0] = data[0]，其余为 data[i] - data[i-1]。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `PermutationRank::RunningMax`（方法）

```cpp
static void RunningMax(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最大值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `PermutationRank::RunningMin`（方法）

```cpp
static void RunningMin(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最小值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `PermutationRank::RangeSumPrefix`（方法）

```cpp
static Int32 RangeSumPrefix(const Int32* prefix, SizeType length, SizeType from, SizeType to) noexcept
```

由前缀和数组求闭区间 [from, to] 的元素和。

- 参数 `prefix`：前缀和数组。
- 参数 `length`：数组长度。
- 参数 `from`：起始下标。
- 参数 `to`：结束下标（含）。
- 返回：区间和；参数越界返回 0。
#### `Josephus`（类型）

```cpp
class Josephus final {
```

约瑟夫环求解器。

#### `Josephus::Survivor`（方法）

```cpp
static UInt64 Survivor(UInt64 n, UInt64 k) noexcept
```

1 起始的幸存者编号。

- 参数 `n`：总人数。
- 参数 `k`：报数步长。
- 返回：幸存者编号（1..n）；非法输入返回 0。
#### `Josephus::SurvivorZero`（方法）

```cpp
static UInt64 SurvivorZero(UInt64 n, UInt64 k) noexcept
```

0 起始的幸存者编号。

- 参数 `n`：总人数。
- 参数 `k`：报数步长。
- 返回：幸存者编号（0..n-1）；非法输入返回 0。
#### `Josephus::EliminationOrder`（方法）

```cpp
static bool EliminationOrder(UInt32 n, UInt32 k, UInt32* order, SizeType capacity) noexcept
```

输出完整淘汰顺序（0 起始原始编号）。

- 参数 `n`：总人数。
- 参数 `k`：报数步长（≥ 1）。
- 参数 `order`：输出缓冲，长度至少 `n`。
- 参数 `capacity`：输出缓冲容量。
- 返回：成功返回 true。
#### `Josephus::Xorshift64`（方法）

```cpp
static UInt64 Xorshift64(UInt64& state) noexcept
```

xorshift64* 伪随机步进（统计近似，非密码学安全）。

- 参数 `state`：原地更新的状态。
- 返回：64 位伪随机数。
#### `Josephus::Pcg32`（方法）

```cpp
static UInt32 Pcg32(UInt64& state) noexcept
```

PCG 风格 32 位伪随机步进（线性同余 + 位移输出）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `Josephus::Lcg32`（方法）

```cpp
static UInt32 Lcg32(UInt32& state) noexcept
```

快速 32 位线性同余伪随机步进（低位均匀性较弱）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `Josephus::ApproxUniform01`（方法）

```cpp
static double ApproxUniform01(UInt64& state) noexcept
```

把 xorshift64* 输出映射到 [0, 1) 区间（精度损失约 2 的 -53 次方）。

- 参数 `state`：原地更新的状态。
- 返回：近似均匀随机浮点数。
#### `Josephus::ApproxRandBelow`（方法）

```cpp
static UInt32 ApproxRandBelow(UInt64& state, UInt32 bound) noexcept
```

取模缩放到 [0, bound)（存在取模偏置，适合非严格均匀场景）。

- 参数 `state`：原地更新的状态。
- 参数 `bound`：上界，须大于 0。
- 返回：近似均匀的下标。
#### `PartitionNumbers`（类型）

```cpp
class PartitionNumbers final {
```

整数划分计数。

#### `PartitionNumbers::MaxCounted`（字段）

```cpp
static constexpr UInt32 MaxCounted = 300
```

支持的最大 n（p(300) 远小于 2^63）。

#### `PartitionNumbers::PartitionCount`（方法）

```cpp
static bool PartitionCount(UInt32 n, UInt64& result)
```

无序划分总数 p(n)。

- 参数 `n`：待划分的整数。
- 参数 `result`：输出 p(n)。
- 返回：n 在支持范围内返回 true。
#### `PartitionNumbers::DistinctPartitionCount`（方法）

```cpp
static bool DistinctPartitionCount(UInt32 n, UInt64& result)
```

各部分互不相同的划分数。

- 参数 `n`：待划分的整数。
- 参数 `result`：输出计数。
- 返回：n 在支持范围内返回 true。
#### `PartitionNumbers::PartitionsIntoExactly`（方法）

```cpp
static bool PartitionsIntoExactly(UInt32 n, UInt32 parts, UInt64& result)
```

恰好分成 k 个正整数部分的方案数。

- 参数 `n`：待划分的整数。
- 参数 `parts`：部分个数 k。
- 参数 `result`：输出计数。
- 返回：n 在支持范围内返回 true（k 任意）。
#### `PartitionNumbers::Compositions`（方法）

```cpp
static bool Compositions(UInt32 n, UInt64& result)
```

有序分拆数（顺序不同算不同）。

- 参数 `n`：整数。
- 参数 `result`：输出 1（n=0）或 2^(n-1)。
- 返回：n ≤ 64 返回 true。
#### `PartitionNumbers::FixedFromDouble`（方法）

```cpp
static Int32 FixedFromDouble(double value) noexcept
```

把浮点数转为 Q16.16 定点数（截断，损失小数精度）。

- 参数 `value`：浮点值。
- 返回：定点表示。
#### `PartitionNumbers::FixedToDouble`（方法）

```cpp
static double FixedToDouble(Int32 value) noexcept
```

把 Q16.16 定点数转为浮点数。

- 参数 `value`：定点表示。
- 返回：浮点值。
#### `PartitionNumbers::FixedMul`（方法）

```cpp
static Int32 FixedMul(Int32 left, Int32 right) noexcept
```

Q16.16 定点乘法（64 位中间量，末端四舍五入）。

- 参数 `left`：左侧定点数。
- 参数 `right`：右侧定点数。
- 返回：乘积定点数。
#### `PartitionNumbers::FixedDiv`（方法）

```cpp
static Int32 FixedDiv(Int32 left, Int32 right) noexcept
```

Q16.16 定点除法；除数为 0 返回 0。

- 参数 `left`：被除数。
- 参数 `right`：除数。
- 返回：商的定点数。
#### `PartitionNumbers::FixedSqrt`（方法）

```cpp
static Int32 FixedSqrt(Int32 value) noexcept
```

Q16.16 定点平方根近似（整数牛顿迭代，损失低位精度）。

- 参数 `value`：非负定点数。
- 返回：平方根定点数；负数返回 0。
#### `ImpartialGames`（类型）

```cpp
class ImpartialGames final {
```

无偏组合博弈工具。

#### `ImpartialGames::ImpartialGames`（方法）

```cpp
ImpartialGames()
```

构造 `ImpartialGames`：按参数初始化实例。

#### `ImpartialGames::GrundySubtraction`（方法）

```cpp
static std::vector<SizeType> GrundySubtraction( SizeType stones, const std::vector<SizeType>& allowed)
```

单堆减法游戏：每次可取 allowed 中任意数量，返回 0..stones 的 SG 表。

#### `ImpartialGames::NimWinning`（方法）

```cpp
static bool NimWinning( const std::vector<SizeType>& piles) noexcept
```

多堆 Nim：异或非 0 先手必胜。

#### `ImpartialGames::NimWinningMove`（方法）

```cpp
static bool NimWinningMove( const std::vector<SizeType>& piles, SizeType& pileIndex, SizeType& newSize) noexcept
```

找一步把 Nim 异或变为 0 的走法；成功返回 true 并给出堆下标与新数量。

#### `ImpartialGames::WythoffLosing`（方法）

```cpp
static bool WythoffLosing(UInt64 left, UInt64 right) noexcept
```

Wythoff 游戏：两堆石子，可取任意一堆的任意个，或两堆同时取相同个数。 返回是否为必败局面。判定为 a == ⌊d·φ⌋（d = b−a，a ≤ b）； 由于使用浮点 φ，输入建议不超过 2^31（更大值可能落在浮点边界）。

## ASL/Mathematics/ComputationalGeometry.h

#### `Point2`（类型）

```cpp
struct Point2 {
```

平面点（坐标类型可参数化）。

- 类型参数 `T`：坐标类型。
#### `Point2::Zero`（方法）

```cpp
T X = ScalarTraits<T>::Zero()
```

横坐标。

#### `Point2::Zero`（方法）

```cpp
T Y = ScalarTraits<T>::Zero()
```

纵坐标。

#### `PlanarPoint`（别名）

```cpp
using PlanarPoint = Point2<Float64>
```

Float64 平面点（最常用实例的短别名）。

#### `Circle2`（类型）

```cpp
struct Circle2 {
```

平面圆。

- 类型参数 `T`：坐标类型。
#### `Circle2::Center`（字段）

```cpp
Point2<T> Center
```

圆心。

#### `Circle2::Zero`（方法）

```cpp
T Radius = ScalarTraits<T>::Zero()
```

半径。

#### `PlanarCircle`（别名）

```cpp
using PlanarCircle = Circle2<Float64>
```

Float64 平面圆（最常用实例的短别名）。

#### `PointOrientation`（类型）

```cpp
enum class PointOrientation : UInt8 {
```

三点的方位关系。

#### `Collinear`（枚举值）

```cpp
Collinear
```

共线。

#### `Clockwise`（枚举值）

```cpp
Clockwise
```

顺时针。

#### `CounterClockwise`（枚举值）

```cpp
CounterClockwise
```

逆时针。

#### `ClosestPairResultT`（类型）

```cpp
struct ClosestPairResultT {
```

最近点对结果。

- 类型参数 `T`：坐标类型。
#### `ClosestPairResultT::First`（字段）

```cpp
Point2<T> First
```

第一个点。

#### `ClosestPairResultT::Second`（字段）

```cpp
Point2<T> Second
```

第二个点。

#### `ClosestPairResultT::Zero`（方法）

```cpp
T Distance = ScalarTraits<T>::Zero()
```

两点距离。

#### `ClosestPairResultT::Found`（字段）

```cpp
bool Found = false
```

点数不足 2 时为 false。

#### `ClosestPairResult`（别名）

```cpp
using ClosestPairResult = ClosestPairResultT<Float64>
```

Float64 最近点对结果（短别名）。

#### `ComputationalGeometry`（类型）

```cpp
class ComputationalGeometry final {
```

二维计算几何静态门面。

- 类型参数 `T`：坐标类型。
#### `ComputationalGeometry::Cross`（方法）

```cpp
static T Cross(const Point2<T>& a, const Point2<T>& b, const Point2<T>& c) noexcept
```

叉积 (b−a)×(c−a)（等于三角形有向面积的两倍）。

- 参数 `a`：点 A。
- 参数 `b`：点 B。
- 参数 `c`：点 C。
- 返回：叉积。
#### `ComputationalGeometry::Orient`（方法）

```cpp
static PointOrientation Orient(const Point2<T>& a, const Point2<T>& b, const Point2<T>& c) noexcept
```

三点方位。

- 参数 `a`：点 A。
- 参数 `b`：点 B。
- 参数 `c`：点 C。
- 返回：方位枚举。
#### `ComputationalGeometry::SquaredDistance`（方法）

```cpp
static T SquaredDistance(const Point2<T>& a, const Point2<T>& b) noexcept
```

平方欧氏距离。

- 参数 `a`：点 A。
- 参数 `b`：点 B。
- 返回：距离平方。
#### `ComputationalGeometry::Distance`（方法）

```cpp
static T Distance(const Point2<T>& a, const Point2<T>& b) noexcept
```

欧氏距离。

- 参数 `a`：点 A。
- 参数 `b`：点 B。
- 返回：距离。
#### `ComputationalGeometry::IsOnSegment`（方法）

```cpp
static bool IsOnSegment(const Point2<T>& point, const Point2<T>& a, const Point2<T>& b) noexcept
```

点是否落在闭线段 ab 上（要求先判共线）。

- 参数 `point`：待判点。
- 参数 `a`：端点 A。
- 参数 `b`：端点 B。
- 返回：在线段上时 true。
#### `ComputationalGeometry::SegmentsIntersect`（方法）

```cpp
static bool SegmentsIntersect(const Point2<T>& a, const Point2<T>& b, const Point2<T>& c, const Point2<T>& d) noexcept
```

线段 ab 与 cd 是否相交（含端点接触）。

- 参数 `a`：线段 1 端点 A。
- 参数 `b`：线段 1 端点 B。
- 参数 `c`：线段 2 端点 C。
- 参数 `d`：线段 2 端点 D。
- 返回：相交时 true。
#### `ComputationalGeometry::PointToSegmentDistance`（方法）

```cpp
static T PointToSegmentDistance( const Point2<T>& point, const Point2<T>& a, const Point2<T>& b) noexcept
```

点到线段的最短距离。

- 参数 `point`：查询点。
- 参数 `a`：端点 A。
- 参数 `b`：端点 B。
- 返回：最短距离。
#### `ComputationalGeometry::SignedPolygonArea`（方法）

```cpp
static T SignedPolygonArea( const Collections::List<Point2<T>>& polygon) noexcept
```

多边形有向面积（鞋带公式，逆时针为正）。

- 参数 `polygon`：按顺序给出的顶点。
- 返回：有向面积。
#### `ComputationalGeometry::PolygonArea`（方法）

```cpp
static T PolygonArea( const Collections::List<Point2<T>>& polygon) noexcept
```

多边形面积（绝对值）。

- 参数 `polygon`：顶点序列。
- 返回：面积。
#### `ComputationalGeometry::Centroid`（方法）

```cpp
static Point2<T> Centroid( const Collections::List<Point2<T>>& polygon) noexcept
```

多边形面积加权重心；退化时返回顶点算术平均。

- 参数 `polygon`：顶点序列。
- 返回：重心。
#### `ComputationalGeometry::IsConvex`（方法）

```cpp
static bool IsConvex( const Collections::List<Point2<T>>& polygon) noexcept
```

多边形是否为严格凸（所有相邻叉积同号且无共线）。

- 参数 `polygon`：顶点序列。
- 返回：凸且顶点数 ≥3 时 true。
#### `ComputationalGeometry::Contains`（方法）

```cpp
static bool Contains( const Collections::List<Point2<T>>& polygon, const Point2<T>& point, bool includeBoundary = true)
```

点是否在多边形内（射线法，可选是否算边界）。

- 参数 `polygon`：顶点序列。
- 参数 `point`：查询点。
- 参数 `includeBoundary`：边界算作内部时 true。
- 返回：在内部时 true。
#### `ComputationalGeometry::ConvexHull`（方法）

```cpp
static Collections::List<Point2<T>> ConvexHull( const Collections::List<Point2<T>>& points, bool keepCollinear = false)
```

Andrew 单调链凸包（逆时针，不含闭合重复点）。

- 参数 `points`：输入点集（可含重复点）。
- 参数 `keepCollinear`：是否保留边上的共线点。
- 返回：凸包顶点。
#### `ComputationalGeometry::ClosestPair`（方法）

```cpp
static ClosestPairResultT<T> ClosestPair( const Collections::List<Point2<T>>& points)
```

最近点对（按 x 排序 + 剪枝）。

- 参数 `points`：输入点集。
- 返回：最近点对与距离；点数不足 2 时 Found=false。
#### `ComputationalGeometry::TryCircumcircle`（方法）

```cpp
static bool TryCircumcircle(const Point2<T>& a, const Point2<T>& b, const Point2<T>& c, Circle2<T>& circle) noexcept
```

三点外接圆；共线时返回 false。

- 参数 `a`：点 A。
- 参数 `b`：点 B。
- 参数 `c`：点 C。
- 参数 `circle`：外接圆输出。
- 返回：存在外接圆时 true。
## ASL/Mathematics/ConsistentHash.h

#### `ConsistentHashKey`（类型）

```cpp
struct ConsistentHashKey {
```

一致性哈希环的默认键哈希器。

- 类型参数 `T`：键类型。
#### `ConsistentHashKey::operator`（方法）

```cpp
UInt64 operator()(const T& value) const noexcept
```

计算键的 64 位哈希。

- 参数 `value`：键。
- 返回：哈希值。
#### `ConsistentHashRing`（类型）

```cpp
class ConsistentHashRing final {
```

带虚拟节点的一致性哈希环。

- 类型参数 `TNode`：节点类型，需要可拷贝且支持 == 比较。
- 类型参数 `TKeyHash`：键哈希函数对象。
#### `ConsistentHashRing::ConsistentHashRing`（方法）

```cpp
explicit ConsistentHashRing(SizeType replicas = 128) : replicas_(replicas)
```

按每个节点的虚拟节点数构造。

- 参数 `replicas`：虚拟节点数，至少 1。
#### `ConsistentHashRing::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

真实节点个数。

- 返回：节点数。
#### `ConsistentHashRing::VirtualNodeCount`（方法）

```cpp
SizeType VirtualNodeCount() const noexcept
```

环上虚拟节点总数。

- 返回：虚拟节点数。
#### `ConsistentHashRing::Replicas`（方法）

```cpp
SizeType Replicas() const noexcept
```

每个节点的虚拟节点数。

- 返回：副本数。
#### `ConsistentHashRing::NodeAt`（方法）

```cpp
const TNode& NodeAt(SizeType index) const
```

读取真实节点。

- 参数 `index`：节点下标。
- 返回：节点值。
#### `ConsistentHashRing::AddNode`（方法）

```cpp
bool AddNode(const TNode& node)
```

新增节点（已存在时不做任何事）。

- 参数 `node`：节点值。
- 返回：确实新增时 true。
#### `ConsistentHashRing::RemoveNode`（方法）

```cpp
bool RemoveNode(const TNode& node)
```

移除节点。

- 参数 `node`：节点值。
- 返回：确实移除时 true。
#### `ConsistentHashRing::TryGetNode`（方法）

```cpp
bool TryGetNode(UInt64 hash, TNode& node) const
```

按已计算的哈希取节点。

- 参数 `hash`：键的 64 位哈希。
- 参数 `node`：节点输出。
- 返回：环非空时 true。
#### `ConsistentHashRing::TryGetNodeFor`（方法）

```cpp
bool TryGetNodeFor(const TKey& key, TNode& node) const
```

按键值取节点。

- 参数 `key`：键。
- 参数 `node`：节点输出。
- 类型参数 `TKey`：键类型。
- 返回：环非空时 true。
#### `ConsistentHashRing::GetNodeIndex`（方法）

```cpp
SizeType GetNodeIndex(UInt64 hash) const
```

按已计算的哈希取节点下标；环空时抛异常。

- 参数 `hash`：键的 64 位哈希。
- 返回：节点下标。
#### `ConsistentHashRing::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有节点。

## ASL/Mathematics/ConstrainedOptimization.h

#### `ConstrainedOptimization`（类型）

```cpp
class ConstrainedOptimization final {
```

进阶无约束优化静态门面。

#### `ConstrainedOptimization::ConstrainedOptimization`（方法）

```cpp
ConstrainedOptimization()
```

构造 `ConstrainedOptimization`：按参数初始化实例。

#### `ConstrainedOptimization::ObjectiveFunction`（别名）

```cpp
using ObjectiveFunction = std::function<T(const Collections::List<T>&)>
```

目标函数类型。

#### `ConstrainedOptimization::GradientFunction`（别名）

```cpp
using GradientFunction = std::function<void(const Collections::List<T>&, Collections::List<T>&)>
```

梯度函数类型（输出向量由调用方填充）。

#### `ConstrainedOptimization::HessianFunction`（别名）

```cpp
using HessianFunction = std::function<void(const Collections::List<T>&, Matrix<T>&)>
```

Hessian 函数类型（输出 n×n 矩阵）。

#### `ConstrainedOptimization::NumericalGradient`（方法）

```cpp
static void NumericalGradient(const ObjectiveFunction& objective, const Collections::List<T>& point, Collections::List<T>& gradient, T step = ScalarTraits<T>::Zero())
```

中心差分数值梯度。

- 参数 `objective`：目标函数。
- 参数 `point`：求值点。
- 参数 `gradient`：输出梯度（长度 = point 长度）。
- 参数 `step`：差分步长（0 = 自动 1e-6）。
#### `ConstrainedOptimization::ArmijoLineSearch`（方法）

```cpp
static T ArmijoLineSearch(const ObjectiveFunction& objective, const Collections::List<T>& point, T value, const Collections::List<T>& direction, T gradientDot, Collections::List<T>& steppedPoint)
```

Armijo 回溯线搜索：从 x 沿方向 p 找满足充分下降的首个步长。

- 参数 `objective`：目标函数。
- 参数 `point`：当前点。
- 参数 `value`：当前点函数值。
- 参数 `direction`：下降方向（长度同 point）。
- 参数 `gradientDot`：∇f·p（< 0）。
- 参数 `steppedPoint`：输出：x + α·p。
- 返回：步长 α；完全失败返回 0。
#### `ConstrainedOptimization::WolfeLineSearch`（方法）

```cpp
static T WolfeLineSearch(const ObjectiveFunction& objective, const GradientFunction& gradient, const Collections::List<T>& point, T value, const Collections::List<T>& direction, T gradientDot, Collections::List<T>& steppedPoint, T curvature = ScalarTraits<T>::FromDouble(0.9))
```

强 Wolfe 线搜索（Nocedal & Wright 算法 3.5/3.6）： 同时满足充分下降（Armijo）与曲率条件，避免近极点锯齿。

- 参数 `objective`：目标函数。
- 参数 `gradient`：梯度函数。
- 参数 `point`：当前点。
- 参数 `value`：当前点函数值。
- 参数 `direction`：下降方向。
- 参数 `gradientDot`：∇f·p（< 0）。
- 参数 `steppedPoint`：输出：x + α·p。
- 参数 `curvature`：曲率条件系数 c₂（CG 惯例 0.1，BFGS/牛顿 0.9）。
- 返回：步长 α；失败返回 0。
#### `ConstrainedOptimization::ConjugateGradientMinimize`（方法）

```cpp
static VectorMinimizationResult<T> ConjugateGradientMinimize( const ObjectiveFunction& objective, const GradientFunction& gradient, const Collections::List<T>& initialPoint, SizeType maxIterations = 2000, T tolerance = ScalarTraits<T>::FromDouble(1e-10))
```

非线性共轭梯度（FR/PR+ 混合：β 取 max(0, PR) 以保证下降性）。 二次目标（精确线搜索近似下）n 步内收敛。

- 参数 `objective`：目标函数。
- 参数 `gradient`：梯度函数（可传空 → 数值梯度）。
- 参数 `initialPoint`：初始点。
- 参数 `maxIterations`：迭代上限。
- 参数 `tolerance`：‖∇f‖∞ 收敛容差。
- 返回：极小化结果。
#### `ConstrainedOptimization::BfgsMinimize`（方法）

```cpp
static VectorMinimizationResult<T> BfgsMinimize( const ObjectiveFunction& objective, const GradientFunction& gradient, const Collections::List<T>& initialPoint, SizeType maxIterations = 1000, T tolerance = ScalarTraits<T>::FromDouble(1e-8))
```

BFGS 拟牛顿法（数值或解析梯度 + Armijo 回溯）。

- 参数 `objective`：目标函数。
- 参数 `gradient`：梯度函数（可传空 → 数值梯度）。
- 参数 `initialPoint`：初始点。
- 参数 `maxIterations`：迭代上限。
- 参数 `tolerance`：‖∇f‖∞ 收敛容差。
- 返回：极小化结果。
#### `ConstrainedOptimization::LbfgsMinimize`（方法）

```cpp
static VectorMinimizationResult<T> LbfgsMinimize( const ObjectiveFunction& objective, const GradientFunction& gradient, const Collections::List<T>& initialPoint, SizeType memoryLimit = 10, SizeType maxIterations = 1000, T tolerance = ScalarTraits<T>::FromDouble(1e-8))
```

L-BFGS：限定记忆的拟牛顿法。只保留最近 m 组 (s, y) 曲率对， 方向用 two-loop recursion 重建（Nocedal & Wright 算法 7.9）， 内存 O(m·n)，适合大维度问题。

- 参数 `objective`：目标函数。
- 参数 `gradient`：梯度函数（可传空 → 数值梯度）。
- 参数 `initialPoint`：初始点。
- 参数 `memoryLimit`：保留的 (s, y) 对数上限（典型 5..20）。
- 参数 `maxIterations`：迭代上限。
- 参数 `tolerance`：‖∇f‖∞ 收敛容差。
- 返回：极小化结果。
#### `ConstrainedOptimization::NewtonMinimize`（方法）

```cpp
static VectorMinimizationResult<T> NewtonMinimize( const ObjectiveFunction& objective, const GradientFunction& gradient, const HessianFunction& hessian, const Collections::List<T>& initialPoint, SizeType maxIterations = 200, T tolerance = ScalarTraits<T>::FromDouble(1e-10))
```

牛顿法：数值/解析 Hessian + 对称正定化（对角加 λI）+ 解 Newton 方程。

- 参数 `objective`：目标函数。
- 参数 `gradient`：梯度函数（可传空 → 数值梯度）。
- 参数 `hessian`：Hessian 函数（可传空 → 有限差分）。
- 参数 `initialPoint`：初始点。
- 参数 `maxIterations`：迭代上限。
- 参数 `tolerance`：‖∇f‖∞ 收敛容差。
- 返回：极小化结果。
## ASL/Mathematics/CountMinSketch.h

#### `FrequencySketch`（类型）

```cpp
class FrequencySketch final {
```

Count-Min Sketch：只高估不低估的近似频数统计（StringView / UInt64 键）。

- 说明：溢出策略：所有计数器做饱和加法，累加到 `UInt64` 上限后保持不变， 绝不回绕。回绕会让「最热」的计数器突然变成接近 0 的小值，直接破坏 「只高估」这一核心保证；宁可停在最大值上，让误差保持单向。
#### `FrequencySketch::FrequencySketch`（方法）

```cpp
explicit FrequencySketch(SizeType width = 2048, SizeType depth = 5) : counters_(ClampWidth(width) * ClampDepth(depth), 0ull) , width_(ClampWidth(width)) , depth_(ClampDepth(depth))
```

按结构参数构造（两个参数都会被钳制到合法范围，不抛异常）。

- 参数 `width`：每行计数器数，钳制到 [1, 1048576]。
- 参数 `depth`：行数（哈希函数个数），钳制到 [1, 32]。
#### `FrequencySketch::Add`（方法）

```cpp
void Add(StringView value, UInt64 count = 1)
```

增加字符串键的频数。

- 参数 `value`：键。
- 参数 `count`：增量，默认 1。
#### `FrequencySketch::Add`（方法）

```cpp
void Add(UInt64 value, UInt64 count = 1)
```

增加整数键的频数。

- 参数 `value`：键。
- 参数 `count`：增量，默认 1。
#### `FrequencySketch::Estimate`（方法）

```cpp
UInt64 Estimate(StringView value) const
```

估计字符串键的频数（只会高估，不会低估）。

- 参数 `value`：键。
- 返回：估计频数；未插入过的键返回一个非负的小值。
#### `FrequencySketch::Estimate`（方法）

```cpp
UInt64 Estimate(UInt64 value) const
```

估计整数键的频数（只会高估，不会低估）。

- 参数 `value`：键。
- 返回：估计频数；未插入过的键返回一个非负的小值。
#### `FrequencySketch::Merge`（方法）

```cpp
bool Merge(const FrequencySketch& other)
```

合并另一个结构参数相同的草图（逐格饱和相加）。

- 参数 `other`：另一个草图。
- 返回：宽度或深度不一致时返回 false，且不修改自身；否则返回 true。
#### `FrequencySketch::Width`（方法）

```cpp
SizeType Width() const noexcept
```

每行计数器数。

- 返回：宽度。
#### `FrequencySketch::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

行数（哈希函数个数）。

- 返回：深度。
#### `FrequencySketch::TotalCount`（方法）

```cpp
UInt64 TotalCount() const noexcept
```

累计加入的计数总量。

- 返回：总量（饱和到 UInt64 上限）。
#### `FrequencySketch::Reset`（方法）

```cpp
void Reset() noexcept
```

清空所有计数器与总量，保持宽度 / 深度不变。

## ASL/Mathematics/DdSketch.h

#### `DdSketch`（类型）

```cpp
class DdSketch final {
```

DDSketch：相对误差有界的流式分位数草图。

#### `DdSketch::DefaultRelativeAccuracy`（字段）

```cpp
static constexpr Float64 DefaultRelativeAccuracy = 0.01
```

默认相对精度 1%。

#### `DdSketch::DdSketch`（方法）

```cpp
explicit DdSketch(Float64 relativeAccuracy = DefaultRelativeAccuracy) : alpha(relativeAccuracy)
```

构造空草图。

- 参数 `relativeAccuracy`：相对精度 α，严格位于 (0,1)。
#### `DdSketch::RelativeAccuracy`（方法）

```cpp
Float64 RelativeAccuracy() const noexcept
```

相对精度 α。

#### `DdSketch::Count`（方法）

```cpp
UInt64 Count() const noexcept
```

样本总数（含权重）。

#### `DdSketch::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `DdSketch::BucketCount`（方法）

```cpp
SizeType BucketCount() const noexcept
```

当前占用的桶数（正负合计，不含 0 桶）。

#### `DdSketch::Add`（方法）

```cpp
void Add(Float64 value)
```

加入一个样本。

#### `DdSketch::Add`（方法）

```cpp
void Add(Float64 value, UInt64 weight)
```

加入带权重的样本。

- 参数 `value`：样本值；NaN / ±Inf 被忽略。
- 参数 `weight`：权重，0 表示忽略。
#### `DdSketch::Merge`（方法）

```cpp
bool Merge(const DdSketch& other)
```

合并另一个同精度草图。

- 返回：精度不一致时返回 false，且不修改自身。
#### `DdSketch::Quantile`（方法）

```cpp
Float64 Quantile(Float64 q) const
```

查询分位数；空草图抛 InvalidOperationException。

- 参数 `q`：分位数，必须在 [0,1]。
#### `DdSketch::TryQuantile`（方法）

```cpp
bool TryQuantile(Float64 q, Float64& result) const
```

查询分位数；空草图或 q 越界返回 false。

#### `DdSketch::Minimum`（方法）

```cpp
Float64 Minimum() const noexcept
```

最小值（无样本时为 0）。

#### `DdSketch::Maximum`（方法）

```cpp
Float64 Maximum() const noexcept
```

最大值（无样本时为 0）。

#### `DdSketch::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有桶但保留精度设置。

## ASL/Mathematics/DistributionFitting.h

#### `IsFinite`（方法）

```cpp
inline bool IsFinite(Float64 value) noexcept
```

判断一个双精度值是否为有限数（既不是 NaN，也不是 +/-Inf）。 所有分布都拒绝 NaN/Inf：它们会让似然无定义，且比较运算全部失效。

- 参数 `value`：待检查的样本值。
- 返回：有限返回 true，NaN 或无穷返回 false。
#### `ValidateBase`（方法）

```cpp
inline bool ValidateBase(const Collections::List<Float64>& samples) noexcept
```

公共前置校验：样本必须非空，且每个元素都是有限数。 空样本无法定义任何似然函数；NaN/Inf 会让均值和取值域判断失真。

- 参数 `samples`：输入样本。
- 返回：通过返回 true，否则返回 false。
#### `WelfordMeanVariance`（方法）

```cpp
inline void WelfordMeanVariance(const Collections::List<Float64>& samples, Float64& mean, Float64& variance) noexcept
```

Welford 单遍算法：一次扫描同时得到均值和有偏方差（除以 n）。 递推（n 从 1 开始）： delta = x_n - mean_{n-1} mean_n = mean_{n-1} + delta / n M2_n = M2_{n-1} + delta * (x_n - mean_n) 最终 variance = M2_n / n。 为什么用 Welford：朴素写法 E[x^2] - E[x]^2 在样本整体偏移很大时 （例如 1e9 + {0,1,2,3,4}）是两个约 1e18 的数相减，双精度尾数 只剩约 1e2 的绝对精度，相对误差被放大几百倍；Welford 只累加 量级为 O(样本离散度) 的 delta 乘积，不发生大数相减，故对 1e9 量级样本仍能把方差算准到 1e-3 以内。 为什么除以 n 而不是 n-1：这里求的是 MLE。正态似然 L(mu, sigma^2) = (2*pi*sigma^2)^(-n/2) * exp(-sum((x_i-mu)^2)/(2*sigma^2)) 对 sigma^2 求导并令其为零，得到 sigma^2_hat = (1/n)*sum((x_i-mu_hat)^2)。 除以 n-1 得到的是无偏样本方差，但那不是 MLE（它是为修正 E[s^2]=sigma^2 而人为引入的 Bessel 校正）。MLE 是有偏的：E[sigma^2_hat] = ((n-1)/n)*sigma^2， 但改用 n-1 会把似然最大点挪走，所以拟合必须除以 n。

- 参数 `samples`：输入样本（调用方已保证非空且有限）。
- 参数 `mean`：输出：样本均值。
- 参数 `variance`：输出：有偏方差（除以 n）。
#### `DistributionFitting`（类型）

```cpp
class DistributionFitting final {
```

常见连续/离散分布的最大似然拟合器。 全部为 static 方法；失败时绝不写入 result。

#### `DistributionFitting::Parameter`（类型）

```cpp
struct Parameter final {
```

单个拟合参数：名称 + 数值。

#### `DistributionFitting::Parameter::Name`（字段）

```cpp
String Name
```

参数名，如 "mu"、"sigma"。

#### `DistributionFitting::Parameter::Value`（字段）

```cpp
Float64 Value
```

参数的拟合数值。

#### `DistributionFitting::Parameters`（别名）

```cpp
using Parameters = Collections::List<Parameter>
```

参数列表。

#### `DistributionFitting::FitNormal`（方法）

```cpp
static bool FitNormal(const Collections::List<Float64>& samples, Parameters& result)
```

拟合正态分布 N(mu, sigma^2)。 MLE：mu_hat = (1/n) * sum(x_i)； sigma^2_hat = (1/n) * sum((x_i - mu_hat)^2)； sigma_hat = sqrt(sigma^2_hat)。 除以 n（有偏）而非 n-1 的理由见 Implementation::WelfordMeanVariance： 似然最大点本身带有 (n-1)/n 的偏差，Bessel 校正会改变 MLE。 报告的参数名是 "mu" 与 "sigma"；注意 sigma 是标准差，不是方差。

- 参数 `samples`：输入样本，必须非空且全为有限数；无取值域限制。
- 参数 `result`：成功时写入 {{"mu", mu_hat}, {"sigma", sigma_hat}}；失败时不修改。
- 返回：成功返回 true，校验失败返回 false。
#### `DistributionFitting::FitExponential`（方法）

```cpp
static bool FitExponential(const Collections::List<Float64>& samples, Parameters& result)
```

拟合指数分布 Exponential(lambda)。 取值域：pdf f(x) = lambda * exp(-lambda * x) 要求 x >= 0 且 lambda > 0， 因此样本必须非负；含负数时似然直接为零，拟合无意义，返回 false。 log-likelihood：n*ln(lambda) - lambda*sum(x_i)； 令导数为零得 lambda_hat = n / sum(x_i) = 1 / x_bar。 全零样本时 x_bar = 0，MLE 发散到无穷（无有限解），返回 false。

- 参数 `samples`：输入样本，必须非空、有限且全部 >= 0。
- 参数 `result`：成功时写入 {{"lambda", lambda_hat}}；失败时不修改。
- 返回：成功返回 true，校验失败或均值退化返回 false。
#### `DistributionFitting::FitPoisson`（方法）

```cpp
static bool FitPoisson(const Collections::List<Float64>& samples, Parameters& result)
```

拟合泊松分布 Poisson(lambda)。 取值域：pmf P(X=x) = e^(-lambda) * lambda^x / x! 只在 x 属于 {0, 1, 2, ...} 上有定义，因此样本必须是非负整数； 出现负数或小数（如 1.5）时返回 false。 log-likelihood：-n*lambda + (sum x_i)*ln(lambda) - sum(ln(x_i!))； 令导数为零得 lambda_hat = x_bar = (1/n) * sum(x_i)。

- 参数 `samples`：输入样本，必须非空、有限且全部为非负整数。
- 参数 `result`：成功时写入 {{"lambda", lambda_hat}}；失败时不修改。
- 返回：成功返回 true，校验失败返回 false。
#### `DistributionFitting::FitUniform`（方法）

```cpp
static bool FitUniform(const Collections::List<Float64>& samples, Parameters& result)
```

拟合连续均匀分布 Uniform[a, b]。 取值域：a <= x <= b，似然 L = (b-a)^(-n) * 1{a <= min x, max x <= b}。 在约束 a <= min x 与 b >= max x 下，让 b-a 最小即使似然最大， 故 MLE 为 a_hat = min(x_i)，b_hat = max(x_i)。 样本全部相同时 min == max（退化区间），仍然返回 true。

- 参数 `samples`：输入样本，必须非空且全为有限数。
- 参数 `result`：成功时写入 {{"min", a_hat}, {"max", b_hat}}；失败时不修改。
- 返回：成功返回 true，校验失败返回 false。
#### `DistributionFitting::FitBernoulli`（方法）

```cpp
static bool FitBernoulli(const Collections::List<Float64>& samples, Parameters& result)
```

拟合伯努利分布 Bernoulli(p)。 取值域：pmf P(X=x) = p^x * (1-p)^(1-x) 只在 x 属于 {0, 1} 上定义， 因此样本必须只含 0 或 1；出现 2 或 0.5 等值返回 false。 log-likelihood：k*ln(p) + (n-k)*ln(1-p)，其中 k 是样本中 1 的个数； 令导数为零得 p_hat = k / n。

- 参数 `samples`：输入样本，必须非空、有限且全部为 0 或 1。
- 参数 `result`：成功时写入 {{"p", p_hat}}；失败时不修改。
- 返回：成功返回 true，校验失败返回 false。
#### `DistributionFitting::FitLogNormal`（方法）

```cpp
static bool FitLogNormal(const Collections::List<Float64>& samples, Parameters& result)
```

拟合对数正态分布 LogNormal(muLog, sigmaLog^2)。 取值域：X = exp(Y)，Y ~ N(mu, sigma^2)，故 x > 0； 出现 0 或负数时 ln 无定义，返回 false。 由 MLE 的不变性（invariance property）：对 X 做单调变换 Y = ln(X) 后， 在 Y 上按正态拟合即可得到 X 的参数估计。先逐样本取 ln，再复用 Welford 求 mu_hat 与有偏方差（除以 n，理由同 FitNormal）。 报告名称 "muLog"（对数均值）与 "sigmaLog"（对数标准差，非方差）。

- 参数 `samples`：输入样本，必须非空、有限且全部 > 0。
- 参数 `result`：成功时写入 {{"muLog", mu_hat}, {"sigmaLog", sigma_hat}}；失败时不修改。
- 返回：成功返回 true，校验失败返回 false。
#### `DistributionFitting::GetParameter`（方法）

```cpp
static bool GetParameter(const Parameters& parameters, const StringView& name, Float64& value)
```

按名称在参数列表中查找对应的数值。 名称精确匹配（区分大小写）；未找到时不修改 value 并返回 false。

- 参数 `parameters`：待查找的参数列表。
- 参数 `name`：要查找的参数名。
- 参数 `value`：找到时写入对应数值，未找到时保持原样。
- 返回：找到返回 true，否则返回 false。
## ASL/Mathematics/Distributions.h

#### `SqrtTwoPi`（方法）

```cpp
T SqrtTwoPi() noexcept
```

√(2π)。

- 类型参数 `T`：标量类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StandardNormalQuantileApproximation`（方法）

```cpp
T StandardNormalQuantileApproximation(T probability) noexcept
```

标准正态分位数的 Acklam 有理逼近（未修正）。

- 参数 `probability`：概率 (0,1)。
- 类型参数 `T`：标量类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NormalDistribution`（类型）

```cpp
class NormalDistribution {
```

正态分布 N(mean, stddev²)。

- 类型参数 `T`：标量类型。
#### `NormalDistribution::NormalDistribution`（方法）

```cpp
explicit NormalDistribution(T mean = T(0), T standardDeviation = T(1)) : meanValue(mean) , standardDeviationValue(standardDeviation)
```

构造 N(mean, stddev²)。

- 参数 `mean`：均值。
- 参数 `standardDeviation`：标准差（必须为正）。
#### `NormalDistribution::Standard`（方法）

```cpp
static NormalDistribution Standard() noexcept
```

标准正态 N(0,1)。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NormalDistribution::Mean`（方法）

```cpp
T Mean() const noexcept
```

均值。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NormalDistribution::StandardDeviation`（方法）

```cpp
T StandardDeviation() const noexcept
```

标准差。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NormalDistribution::Variance`（方法）

```cpp
T Variance() const noexcept
```

方差。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NormalDistribution::Pdf`（方法）

```cpp
T Pdf(T x) const noexcept
```

概率密度。

- 参数 `x`：取值点。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NormalDistribution::Cdf`（方法）

```cpp
T Cdf(T x) const noexcept
```

累积分布函数。

- 参数 `x`：取值点。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NormalDistribution::Survival`（方法）

```cpp
T Survival(T x) const noexcept
```

生存函数（1 − Cdf）。

- 参数 `x`：取值点。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NormalDistribution::Quantile`（方法）

```cpp
T Quantile(T probability) const
```

分位数（CDF 的反函数）。

- 参数 `probability`：概率，取值 (0,1)。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NormalDistribution::Sample`（方法）

```cpp
T Sample(T uniform) const
```

用 [0,1) 均匀随机数做逆变换采样。

- 参数 `uniform`：均匀随机数，取值 (0,1)。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExponentialDistribution`（类型）

```cpp
class ExponentialDistribution {
```

指数分布 Exp(rate)。

- 类型参数 `T`：标量类型。
#### `ExponentialDistribution::ExponentialDistribution`（方法）

```cpp
explicit ExponentialDistribution(T rate = T(1)) : rateValue(rate)
```

构造 Exp(rate)。

- 参数 `rate`：速率 λ（必须为正）。
#### `ExponentialDistribution::Rate`（方法）

```cpp
T Rate() const noexcept
```

速率 λ。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExponentialDistribution::Mean`（方法）

```cpp
T Mean() const noexcept
```

均值 1/λ。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExponentialDistribution::Variance`（方法）

```cpp
T Variance() const noexcept
```

方差 1/λ²。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExponentialDistribution::Pdf`（方法）

```cpp
T Pdf(T x) const noexcept
```

概率密度。

- 参数 `x`：取值点。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExponentialDistribution::Cdf`（方法）

```cpp
T Cdf(T x) const noexcept
```

累积分布函数。

- 参数 `x`：取值点。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExponentialDistribution::Survival`（方法）

```cpp
T Survival(T x) const noexcept
```

生存函数。

- 参数 `x`：取值点。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExponentialDistribution::Quantile`（方法）

```cpp
T Quantile(T probability) const
```

分位数。

- 参数 `probability`：概率，取值 [0,1)。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniformDistribution`（类型）

```cpp
class UniformDistribution {
```

连续均匀分布 U(lower, upper)。

- 类型参数 `T`：标量类型。
#### `UniformDistribution::UniformDistribution`（方法）

```cpp
explicit UniformDistribution(T lower = T(0), T upper = T(1)) : lowerValue(lower) , upperValue(upper)
```

构造 U(lower, upper)。

- 参数 `lower`：下界。
- 参数 `upper`：上界（必须大于下界）。
#### `UniformDistribution::Lower`（方法）

```cpp
T Lower() const noexcept
```

下界。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniformDistribution::Upper`（方法）

```cpp
T Upper() const noexcept
```

上界。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniformDistribution::Mean`（方法）

```cpp
T Mean() const noexcept
```

均值 (a+b)/2。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniformDistribution::Variance`（方法）

```cpp
T Variance() const noexcept
```

方差 (b−a)²/12。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniformDistribution::Pdf`（方法）

```cpp
T Pdf(T x) const noexcept
```

概率密度。

- 参数 `x`：取值点。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniformDistribution::Cdf`（方法）

```cpp
T Cdf(T x) const noexcept
```

累积分布函数。

- 参数 `x`：取值点。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniformDistribution::Quantile`（方法）

```cpp
T Quantile(T probability) const
```

分位数。

- 参数 `probability`：概率，取值 [0,1]。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Mathematics/Dual.h

#### `Dual`（类型）

```cpp
struct Dual {
```

前向自动微分数：值 + 对种子变量的一阶导数。

- 类型参数 `T`：底层标量类型。
#### `Dual::Zero`（方法）

```cpp
T Value = ScalarTraits<T>::Zero()
```

函数值。

#### `Dual::Zero`（方法）

```cpp
T Derivative = ScalarTraits<T>::Zero()
```

对种子变量的导数。

#### `Dual::Dual`（方法）

```cpp
Dual()
```

构造常数（导数为零）。

#### `Dual::Dual`（方法）

```cpp
Dual(const T& value) // NOLINT(google-explicit-constructor)：需要参与算术 : Value(value) , Derivative(ScalarTraits<T>::Zero())
```

构造常数（导数为零）。

- 参数 `value`：函数值。
#### `Dual::Dual`（方法）

```cpp
Dual(const T& value, const T& derivative) : Value(value) , Derivative(derivative)
```

构造"值 + 导数"。

- 参数 `value`：函数值。
- 参数 `derivative`：导数值。
#### `Dual::operator`（方法）

```cpp
Dual operator+(const Dual& other) const
```

加法。

- 参数 `other`：另一个微分数。
- 返回：和。
#### `Dual::operator`（方法）

```cpp
Dual operator-(const Dual& other) const
```

减法。

- 参数 `other`：另一个微分数。
- 返回：差。
#### `Dual::operator`（方法）

```cpp
Dual operator*(const Dual& other) const
```

乘法（乘积法则）。

- 参数 `other`：另一个微分数。
- 返回：积。
#### `Dual::operator`（方法）

```cpp
Dual operator/(const Dual& other) const
```

除法（商法则）；除数为零时由底层类型决定行为。

- 参数 `other`：另一个微分数。
- 返回：商。
#### `Dual::operator`（方法）

```cpp
Dual operator-() const
```

取负。

- 返回：相反数。
#### `Dual::operator`（方法）

```cpp
Dual operator+() const noexcept
```

取正。

- 返回：自身。
#### `Dual::operator`（方法）

```cpp
Dual& operator+=(const Dual& other)
```

复合赋值加法。

- 参数 `other`：另一个微分数。
- 返回：自身引用。
#### `Dual::operator`（方法）

```cpp
Dual& operator-=(const Dual& other)
```

复合赋值减法。

- 参数 `other`：另一个微分数。
- 返回：自身引用。
#### `Dual::operator`（方法）

```cpp
Dual& operator*=(const Dual& other)
```

复合赋值乘法。

- 参数 `other`：另一个微分数。
- 返回：自身引用。
#### `Dual::operator`（方法）

```cpp
Dual& operator/=(const Dual& other)
```

复合赋值除法。

- 参数 `other`：另一个微分数。
- 返回：自身引用。
#### `Dual::operator`（方法）

```cpp
bool operator==(const Dual& other) const noexcept
```

相等比较（只看函数值）。

- 参数 `other`：另一个微分数。
- 返回：函数值相等时 true。
#### `Dual::operator`（方法）

```cpp
bool operator!=(const Dual& other) const noexcept
```

不等比较（只看函数值）。

- 参数 `other`：另一个微分数。
- 返回：函数值不等时 true。
#### `Dual::operator`（方法）

```cpp
bool operator<(const Dual& other) const noexcept
```

小于比较（只看函数值）。

- 参数 `other`：另一个微分数。
- 返回：函数值更小时 true。
#### `Dual::operator`（方法）

```cpp
bool operator<=(const Dual& other) const noexcept
```

小于等于比较（只看函数值）。

- 参数 `other`：另一个微分数。
- 返回：函数值不大于时 true。
#### `Dual::operator`（方法）

```cpp
bool operator>(const Dual& other) const noexcept
```

大于比较（只看函数值）。

- 参数 `other`：另一个微分数。
- 返回：函数值更大时 true。
#### `Dual::operator`（方法）

```cpp
bool operator>=(const Dual& other) const noexcept
```

大于等于比较（只看函数值）。

- 参数 `other`：另一个微分数。
- 返回：函数值不小于时 true。
#### `Sqrt`（方法）

```cpp
Dual<T> Sqrt(const Dual<T>& value)
```

平方根：d/dx √u = u' / (2√u)。

- 参数 `value`：被开方数。
- 返回：平方根及其导数。
#### `Abs`（方法）

```cpp
Dual<T> Abs(const Dual<T>& value)
```

绝对值：在零点处取右导数。

- 参数 `value`：源值。
- 返回：绝对值及其导数。
#### `Exp`（方法）

```cpp
Dual<T> Exp(const Dual<T>& value)
```

自然指数：d/dx eᵘ = u'·eᵘ（需要底层浮点）。

- 参数 `value`：指数。
- 返回：eᵘ 及其导数。
#### `Log`（方法）

```cpp
Dual<T> Log(const Dual<T>& value)
```

自然对数：d/dx ln u = u' / u（需要底层浮点）。

- 参数 `value`：真数。
- 返回：ln u 及其导数。
#### `Sin`（方法）

```cpp
Dual<T> Sin(const Dual<T>& value)
```

正弦：d/dx sin u = u'·cos u（需要底层浮点）。

- 参数 `value`：弧度。
- 返回：sin u 及其导数。
#### `Cos`（方法）

```cpp
Dual<T> Cos(const Dual<T>& value)
```

余弦：d/dx cos u = −u'·sin u（需要底层浮点）。

- 参数 `value`：弧度。
- 返回：cos u 及其导数。
#### `Power`（方法）

```cpp
Dual<T> Power(const Dual<T>& value, Int64 exponent)
```

整数次幂：d/dx uⁿ = n·uⁿ⁻¹·u'。

- 参数 `value`：底数。
- 参数 `exponent`：指数。
- 返回：uⁿ 及其导数。
#### `operator`（方法）

```cpp
Dual<T> operator*(const T& scalar, const Dual<T>& value)
```

标量左乘（3 * x）。

- 参数 `scalar`：标量。
- 参数 `value`：微分数。
- 返回：积。
#### `operator`（方法）

```cpp
Dual<T> operator*(const Dual<T>& value, const T& scalar)
```

标量右乘（x * 3）。

- 参数 `value`：微分数。
- 参数 `scalar`：标量。
- 返回：积。
#### `operator`（方法）

```cpp
Dual<T> operator+(const T& scalar, const Dual<T>& value)
```

标量加微分数。

- 参数 `scalar`：标量。
- 参数 `value`：微分数。
- 返回：和。
#### `operator`（方法）

```cpp
Dual<T> operator+(const Dual<T>& value, const T& scalar)
```

微分数加标量。

- 参数 `value`：微分数。
- 参数 `scalar`：标量。
- 返回：和。
#### `operator`（方法）

```cpp
Dual<T> operator-(const T& scalar, const Dual<T>& value)
```

标量减微分数。

- 参数 `scalar`：标量。
- 参数 `value`：微分数。
- 返回：差。
#### `operator`（方法）

```cpp
Dual<T> operator-(const Dual<T>& value, const T& scalar)
```

微分数减标量。

- 参数 `value`：微分数。
- 参数 `scalar`：标量。
- 返回：差。
#### `ScalarTraits`（类型）

```cpp
struct ScalarTraits<Dual<T>> {
```

Dual 的标量特征（可除、无无穷、按值比较）。

- 类型参数 `T`：底层标量类型。
#### `ScalarTraits::IsNumeric`（字段）

```cpp
static constexpr bool IsNumeric = true
```

是否为可参与数值算法的标量。

#### `ScalarTraits::IsExact`（字段）

```cpp
static constexpr bool IsExact = ScalarTraits<T>::IsExact
```

是否精确（前向微分本身不引入额外舍入，但底层多为浮点）。

#### `ScalarTraits::IsFloatingScalar`（字段）

```cpp
static constexpr bool IsFloatingScalar = false
```

是否具备浮点语义（无无穷，故为假）。

#### `ScalarTraits::SupportsDivision`（字段）

```cpp
static constexpr bool SupportsDivision = true
```

除法是否封闭。

#### `ScalarTraits::HasInfinity`（字段）

```cpp
static constexpr bool HasInfinity = false
```

是否存在可表示的无穷大。

#### `ScalarTraits::HasExactSqrt`（字段）

```cpp
static constexpr bool HasExactSqrt = ScalarTraits<T>::HasExactSqrt
```

是否有专门实现的平方根。

#### `ScalarTraits::Zero`（方法）

```cpp
static Dual<T> Zero()
```

零（导数为零）。

- 返回：Dual(0, 0)。
#### `ScalarTraits::One`（方法）

```cpp
static Dual<T> One()
```

一（导数为零）。

- 返回：Dual(1, 0)。
#### `ScalarTraits::FromInt`（方法）

```cpp
static Dual<T> FromInt(Int64 value)
```

由 64 位整数构造常数。

- 参数 `value`：源值。
- 返回：导数为零的 Dual。
#### `ScalarTraits::FromSize`（方法）

```cpp
static Dual<T> FromSize(SizeType value)
```

由无符号大小构造常数。

- 参数 `value`：源值。
- 返回：导数为零的 Dual。
#### `ScalarTraits::FromDouble`（方法）

```cpp
static Dual<T> FromDouble(double value)
```

由 double 构造常数。

- 参数 `value`：源值。
- 返回：导数为零的 Dual。
#### `ScalarTraits::ToDouble`（方法）

```cpp
static double ToDouble(const Dual<T>& value)
```

取函数值转 double。

- 参数 `value`：源值。
- 返回：近似 double 值。
#### `ScalarTraits::Abs`（方法）

```cpp
static Dual<T> Abs(const Dual<T>& value)
```

绝对值（导数据此取号）。

- 参数 `value`：源值。
- 返回：绝对值。
#### `ScalarTraits::Sqrt`（方法）

```cpp
static Dual<T> Sqrt(const Dual<T>& value)
```

平方根。

- 参数 `value`：源值。
- 返回：平方根。
#### `ScalarTraits::Epsilon`（方法）

```cpp
static Dual<T> Epsilon()
```

机器精度（导数部分的精度同底层）。

- 返回：eps。
#### `ScalarTraits::Infinity`（方法）

```cpp
static Dual<T> Infinity()
```

无穷大（不可表示，返回零占位）。

- 返回：零。
#### `ScalarTraits::IsZero`（方法）

```cpp
static bool IsZero(const Dual<T>& value)
```

是否为零（只看函数值）。

- 参数 `value`：源值。
- 返回：函数值为零时 true。
## ASL/Mathematics/EmpiricalDistribution.h

#### `Histogram1D`（类型）

```cpp
struct Histogram1D {
```

一维直方图的分箱结果。

#### `Histogram1D::Counts`（字段）

```cpp
Collections::List<SizeType> Counts
```

每个分箱的计数。

#### `Histogram1D::Edges`（字段）

```cpp
Collections::List<Float64> Edges
```

分箱边界，长度为 Counts.Count()+1，严格递增。

#### `Histogram1D::Outside`（字段）

```cpp
SizeType Outside
```

落在所有分箱之外的样本数（含 NaN）。

#### `Histogram1D::Total`（字段）

```cpp
SizeType Total
```

参与统计的样本总数。

#### `Histogram1D::Success`（字段）

```cpp
bool Success = false
```

是否计算成功。

#### `Histogram1D::Error`（字段）

```cpp
String Error
```

失败原因；成功时为空串。

#### `Histogram2D`（类型）

```cpp
struct Histogram2D {
```

二维直方图（联合分布）的分箱结果。

#### `Histogram2D::Counts`（字段）

```cpp
Collections::List<SizeType> Counts
```

按行优先展开的计数，下标为 row*ColumnBins+column。

#### `Histogram2D::XEdges`（字段）

```cpp
Collections::List<Float64> XEdges
```

X 方向的边界，长度为 RowBins+1。

#### `Histogram2D::YEdges`（字段）

```cpp
Collections::List<Float64> YEdges
```

Y 方向的边界，长度为 ColumnBins+1。

#### `Histogram2D::RowBins`（字段）

```cpp
SizeType RowBins
```

行分箱数（X 方向）。

#### `Histogram2D::ColumnBins`（字段）

```cpp
SizeType ColumnBins
```

列分箱数（Y 方向）。

#### `Histogram2D::Outside`（字段）

```cpp
SizeType Outside
```

任一座标落在范围外的样本数。

#### `Histogram2D::Total`（字段）

```cpp
SizeType Total
```

参与统计的样本总数。

#### `Histogram2D::Success`（字段）

```cpp
bool Success = false
```

是否计算成功。

#### `Histogram2D::Error`（字段）

```cpp
String Error
```

失败原因；成功时为空串。

#### `ContingencyResult`（类型）

```cpp
struct ContingencyResult {
```

列联表独立性检验的结果。

#### `ContingencyResult::ChiSquare`（字段）

```cpp
Float64 ChiSquare = 0.0
```

Pearson 卡方统计量 Σ (O−E)²/E。

#### `ContingencyResult::DegreesOfFreedom`（字段）

```cpp
SizeType DegreesOfFreedom
```

自由度 (rows−1)(columns−1)。

#### `ContingencyResult::PValue`（字段）

```cpp
Float64 PValue = 1.0
```

p 值（未做 Yates 校正）。

#### `ContingencyResult::CramersV`（字段）

```cpp
Float64 CramersV = 0.0
```

Cramér's V：把卡方归一化到 [0,1] 的关联强度。

#### `ContingencyResult::HasSmallExpected`（字段）

```cpp
bool HasSmallExpected = false
```

是否有期望频数小于 5 的格（此时卡方近似不可靠）。

#### `ContingencyResult::SmallExpectedCount`（字段）

```cpp
SizeType SmallExpectedCount
```

期望频数小于 5 的格子数。

#### `ContingencyResult::Success`（字段）

```cpp
bool Success = false
```

是否计算成功。

#### `ContingencyResult::Error`（字段）

```cpp
String Error
```

失败原因；成功时为空串。

#### `EmpiricalDistribution`（类型）

```cpp
class EmpiricalDistribution final {
```

经验分布：ECDF 查询、一维/二维直方图、列联表与独立性检验。

- 说明：ECDF 对象在构造时排序一次，之后每次查询 O(log n)。 直方图与列联表是无状态的静态方法。
#### `EmpiricalDistribution::EmpiricalDistribution`（方法）

```cpp
EmpiricalDistribution()
```

构造空的经验分布。

#### `EmpiricalDistribution::EmpiricalDistribution`（方法）

```cpp
explicit EmpiricalDistribution(const Collections::List<Float64>& samples)
```

用样本构造；内部排序一次。

- 参数 `samples`：观测样本；NaN 会被剔除并计数。
#### `EmpiricalDistribution::Fit`（方法）

```cpp
bool Fit(const Collections::List<Float64>& samples)
```

用样本（重新）拟合。

- 参数 `samples`：观测样本。
- 返回：至少有一个有限样本时返回 true。
#### `EmpiricalDistribution::Count`（方法）

```cpp
SizeType Count() const noexcept
```

样本数（有限值个数）。

- 返回：参与统计的样本数。
#### `EmpiricalDistribution::DroppedCount`（方法）

```cpp
SizeType DroppedCount() const noexcept
```

被剔除的非有限样本数。

- 返回：NaN / ±∞ 的个数。
#### `EmpiricalDistribution::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已拟合。

- 返回：有样本时返回 true。
#### `EmpiricalDistribution::LastError`（方法）

```cpp
const String& LastError() const noexcept
```

最近一次失败原因。

- 返回：错误描述；成功时为空串。
#### `EmpiricalDistribution::Cdf`（方法）

```cpp
Float64 Cdf(Float64 value) const
```

经验累积分布函数 F(x) = #{x_i ≤ x} / n。

- 参数 `value`：查询点。
- 返回：取值 [0,1]；未拟合时返回 0。
- 说明：用 side='right' 的语义：等于样本值的点也被计入。 与 numpy 的 `searchsorted(sorted, x, side="right") / n` 逐位一致。
#### `EmpiricalDistribution::Quantile`（方法）

```cpp
Float64 Quantile(Float64 probability) const
```

经验分位数（线性插值，与 numpy percentile 的默认口径一致）。

- 参数 `probability`：概率，取值 [0,1]。
- 返回：分位数；未拟合时返回 0。
- 说明：位置 = p·(n−1)，取 floor 与 ceil 两点线性插值。 这与 `np.percentile(data, 100*p)` 的默认（linear）插值完全一致。
#### `EmpiricalDistribution::Minimum`（方法）

```cpp
Float64 Minimum() const
```

样本最小值。

- 返回：最小值；未拟合时返回 0。
#### `EmpiricalDistribution::Maximum`（方法）

```cpp
Float64 Maximum() const
```

样本最大值。

- 返回：最大值；未拟合时返回 0。
#### `EmpiricalDistribution::Mean`（方法）

```cpp
Float64 Mean() const
```

样本均值。

- 返回：算术平均；未拟合时返回 0。
#### `EmpiricalDistribution::SortedAt`（方法）

```cpp
Float64 SortedAt(SizeType index) const
```

读排序后的第 index 个样本。

- 参数 `index`：下标。
- 返回：样本值；越界返回 0。
#### `EmpiricalDistribution::ComputeHistogram`（方法）

```cpp
static Histogram1D ComputeHistogram(const Collections::List<Float64>& samples, SizeType binCount)
```

一维直方图。

- 参数 `samples`：观测样本。
- 参数 `binCount`：等宽分箱数，至少 1。
- 返回：计数与边界；样本为空时 Success=false。
- 说明：分箱覆盖 [min, max]，最后一箱包含右端点（与 numpy histogram 一致）。 所有样本相等时（min == max）退化为单箱计数，其余箱为 0。
#### `EmpiricalDistribution::ComputeHistogram2D`（方法）

```cpp
static Histogram2D ComputeHistogram2D(const Collections::List<Float64>& xValues, const Collections::List<Float64>& yValues, SizeType rowBins, SizeType columnBins)
```

二维直方图（联合分布）。

- 参数 `xValues`：X 坐标。
- 参数 `yValues`：Y 坐标，长度必须与 xValues 一致。
- 参数 `rowBins`：X 方向分箱数。
- 参数 `columnBins`：Y 方向分箱数。
- 返回：按行优先展开的计数；长度不匹配时 Success=false。
#### `EmpiricalDistribution::ChiSquareIndependence`（方法）

```cpp
static ContingencyResult ChiSquareIndependence( const Collections::List<SizeType>& table, SizeType rows, SizeType columns)
```

对列联表做 Pearson 卡方独立性检验。

- 参数 `table`：按行优先展开的观测频数，长度须为 rows×columns。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 返回：卡方、自由度、p 值与 Cramér's V；退化输入时 Success=false。
- 说明：期望频数 E_ij = (row_i 的和 · column_j 的和) / 总数。 p 值用已有的 StatisticalInference::ChiSquarePValue，不重复实现。 明确不做 Yates 连续性校正（2×2 场合常用）：校正会改变统计量， 混在一起会让调用方无法判断拿到的是哪一个。需要校正请自行算 Σ(|O−E|−0.5)²/E 后调用 ChiSquarePValue。
#### `EmpiricalDistribution::Marginals`（方法）

```cpp
static bool Marginals(const Histogram2D& histogram, Collections::List<SizeType>& rowMarginal, Collections::List<SizeType>& columnMarginal)
```

把二维直方图的计数按行/列求和，得到边际分布。

- 参数 `histogram`：二维直方图。
- 参数 `rowMarginal`：输出：每个 X 分箱的总数。
- 参数 `columnMarginal`：输出：每个 Y 分箱的总数。
- 返回：成功返回 true。
#### `EmpiricalDistribution::KolmogorovSmirnovDistance`（方法）

```cpp
Float64 KolmogorovSmirnovDistance(TReferenceCdf&& referenceCdf) const
```

Kolmogorov–Smirnov 统计量：ECDF 与给定参考 CDF 的最大偏差。

- 参数 `referenceCdf`：参考分布的 CDF 回调，参数为 x，返回 F(x)。
- 返回：D = max_i max(i/n − F(x_i), F(x_i) − (i−1)/n)；未拟合时返回 0。
- 说明：用标准的两侧公式，在同一批样本点上同时考虑「阶跃前」与「阶跃后」两侧， 这是与 scipy.stats.kstest 对齐的定义。
## ASL/Mathematics/Fourier.h

#### `ComplexValue`（类型）

```cpp
struct ComplexValue {
```

模板复数，字段布局与 `ASL::Numerics::Complex` 一致 （`Real` / `Imaginary`），但标量类型可由调用方指定。

- 类型参数 `T`：标量类型，必须是 float / double / long double。
- 说明：与 .NET 的 `System.Numerics.Complex` 语义一致：正变换使用 `exp(-iθ)` 约定。这里刻意不依赖 `std::complex`， 以保证 MSVC 与 clang 的算术结果逐位一致。
#### `ComplexValue::Real`（字段）

```cpp
T Real
```

实部。

#### `ComplexValue::Imaginary`（字段）

```cpp
T Imaginary
```

虚部。

#### `ComplexValue::ComplexValue`（方法）

```cpp
constexpr ComplexValue() noexcept : Real(static_cast<T>(0)) , Imaginary(static_cast<T>(0))
```

构造零复数 (0, 0)。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ComplexValue::ComplexValue`（方法）

```cpp
constexpr ComplexValue(T real, T imaginary) noexcept : Real(real) , Imaginary(imaginary)
```

用实部与虚部构造。

- 参数 `real`：实部。
- 参数 `imaginary`：虚部。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ComplexValue::ComplexValue`（方法）

```cpp
constexpr explicit ComplexValue(const ComplexValue<U>& other) noexcept : Real(static_cast<T>(other.Real)) , Imaginary(static_cast<T>(other.Imaginary))
```

从另一种标量精度的复数转换（隐式收窄/放宽由调用方决定）。

- 参数 `other`：源复数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ComplexValue::Zero`（方法）

```cpp
static constexpr ComplexValue Zero() noexcept
```

返回 (0, 0)。

- 返回：零复数。
#### `ComplexValue::One`（方法）

```cpp
static constexpr ComplexValue One() noexcept
```

返回 (1, 0)。

- 返回：乘法单位元。
#### `ComplexValue::ImaginaryOne`（方法）

```cpp
static constexpr ComplexValue ImaginaryOne() noexcept
```

返回 (0, 1)。

- 返回：虚数单位。
#### `ComplexValue::FromPolar`（方法）

```cpp
static ComplexValue FromPolar(T magnitude, T phase) noexcept
```

由极坐标构造：`magnitude * (cos φ + i sin φ)`。

- 参数 `magnitude`：模长，应为非负。
- 参数 `phase`：相位（弧度）。
- 返回：对应的复数。
#### `ComplexValue::Magnitude`（方法）

```cpp
T Magnitude() const noexcept
```

计算模长 `sqrt(re² + im²)`。

- 返回：非负模长。
#### `ComplexValue::Phase`（方法）

```cpp
T Phase() const noexcept
```

计算相位（弧度，范围 (-π, π]）。

- 返回：相位角。
#### `ComplexValue::Conjugate`（方法）

```cpp
constexpr ComplexValue Conjugate() const noexcept
```

返回共轭复数 `(re, -im)`。

- 返回：共轭值。
#### `ComplexValue::Negate`（方法）

```cpp
constexpr ComplexValue Negate() const noexcept
```

返回相反数 `(-re, -im)`。

- 返回：相反数。
#### `ComplexValue::operator`（方法）

```cpp
constexpr ComplexValue operator+(const ComplexValue& other) const noexcept
```

复数加法。

- 参数 `other`：加数。
- 返回：和。
#### `ComplexValue::operator`（方法）

```cpp
constexpr ComplexValue operator-(const ComplexValue& other) const noexcept
```

复数减法。

- 参数 `other`：减数。
- 返回：差。
#### `ComplexValue::operator`（方法）

```cpp
constexpr ComplexValue operator*(const ComplexValue& other) const noexcept
```

复数乘法 `(a+bi)(c+di) = (ac-bd) + (ad+bc)i`。

- 参数 `other`：乘数。
- 返回：积。
#### `ComplexValue::operator`（方法）

```cpp
ComplexValue operator/(const ComplexValue& other) const noexcept
```

复数除法（分母用模平方展开，避免引入额外分支）。

- 参数 `other`：除数，模长不应为 0。
- 返回：商。
#### `ComplexValue::operator`（方法）

```cpp
constexpr ComplexValue operator*(T scalar) const noexcept
```

标量乘法。

- 参数 `scalar`：标量因子。
- 返回：缩放后的复数。
#### `ComplexValue::operator`（方法）

```cpp
constexpr ComplexValue operator/(T scalar) const noexcept
```

标量除法。

- 参数 `scalar`：标量除数，不应为 0。
- 返回：缩放后的复数。
#### `ComplexValue::operator`（方法）

```cpp
ComplexValue& operator+=(const ComplexValue& other) noexcept
```

原地累加。

- 参数 `other`：加数。
- 返回：自身引用。
#### `ComplexValue::operator`（方法）

```cpp
ComplexValue& operator-=(const ComplexValue& other) noexcept
```

原地累减。

- 参数 `other`：减数。
- 返回：自身引用。
#### `ComplexValue::operator`（方法）

```cpp
constexpr bool operator==(const ComplexValue& other) const noexcept
```

按位相等比较（不做容差）。

- 参数 `other`：比较对象。
- 返回：两个分量都相等时为 true。
#### `ComplexValue::operator`（方法）

```cpp
constexpr bool operator!=(const ComplexValue& other) const noexcept
```

按位不等比较。

- 参数 `other`：比较对象。
- 返回：任一分量不等时为 true。
#### `operator`（方法）

```cpp
constexpr ComplexValue<T> operator*(T scalar, const ComplexValue<T>& value) noexcept
```

标量在左的复数乘法，便于写 `2.0 * z`。

- 参数 `scalar`：标量因子。
- 参数 `value`：复数。
- 返回：缩放后的复数。
#### `FftPlan`（类型）

```cpp
class FftPlan {
```

预计算好的基 2 FFT 计划。构造时建立位反转表与旋转因子表， 之后每次 `Forward` / `Inverse` 只做纯粹的 蝶形运算，不分配内存、不调用三角函数——对固定长度反复变换（音频分帧、 卷积、Bluestein 子变换）能明显降低开销。

- 类型参数 `T`：标量类型。
- 说明：长度必须是 2 的幂且大于 0；不满足时构造函数抛 `ASL::Runtime::ArgumentException`。
#### `FftPlan::FftPlan`（方法）

```cpp
explicit FftPlan(SizeType size) : transformSize(size)
```

构造指定长度的计划。

- 参数 `size`：变换长度，必须是 2 的幂且 > 0。
- 返回：返回操作结果或计算值；失败条件见方法说明。
- 异常 `ASL::Runtime::ArgumentException`：为 0 或不是 2 的幂。
#### `FftPlan::SizeValue`（方法）

```cpp
SizeType SizeValue() const noexcept
```

变换长度。

- 返回：构造时传入的 2 的幂长度。
#### `FftPlan::Forward`（方法）

```cpp
void Forward(ComplexValue<T>* data) const noexcept
```

原地正变换（`exp(-2πi·kn/N)` 约定），不缩放。

- 参数 `data`：长度必须等于 `SizeValue` 的复数数组。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FftPlan::Inverse`（方法）

```cpp
void Inverse(ComplexValue<T>* data) const noexcept
```

原地逆变换（`exp(+2πi·kn/N)` 约定），结果除以 N。

- 参数 `data`：长度必须等于 `SizeValue` 的复数数组。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Fourier`（类型）

```cpp
class Fourier {
```

离散傅里叶变换门面。所有方法都是静态的；对固定长度反复变换时， 请直接使用 `FftPlan{T}` 以避免重复建表。

- 说明：索引约定：正变换 `X[k] = Σ x[j]·exp(-2πi·jk/N)`； 逆变换 `x[j] = (1/N)·Σ X[k]·exp(+2πi·jk/N)`。
#### `Fourier::IsPowerOfTwo`（方法）

```cpp
static bool IsPowerOfTwo(SizeType value) noexcept
```

判断是否为 2 的幂（0 返回 false）。

- 参数 `value`：待判断的长度。
- 返回：是 2 的幂时为 true。
#### `Fourier::NextPowerOfTwo`（方法）

```cpp
static SizeType NextPowerOfTwo(SizeType value)
```

返回不小于 的最小 2 的幂。

- 参数 `value`：下界。
- 返回：最小的 2 的幂； 为 0 时返回 1。
- 异常 `ASL::Runtime::OverflowException`：长度超出可表示范围。
#### `Fourier::Dft`（方法）

```cpp
static Collections::List<ComplexValue<T>> Dft( const ComplexValue<T>* input, SizeType length)
```

直接按定义式做 O(n²) 离散傅里叶变换（参考实现）。

- 参数 `input`：输入复数序列。
- 参数 `length`：序列长度，必须 > 0。
- 类型参数 `T`：标量类型。
- 返回：长度为 的频谱。
- 异常 `ASL::Runtime::ArgumentException`：为空或 为 0。
#### `Fourier::Dft`（方法）

```cpp
static Collections::List<ComplexValue<T>> Dft(const T* input, SizeType length)
```

对实数序列做 O(n²) 直接 DFT，虚部输入按 0 处理。

- 参数 `input`：实输入序列。
- 参数 `length`：序列长度，必须 > 0。
- 类型参数 `T`：标量类型。
- 返回：长度为 的频谱。
#### `Fourier::TryFftInPlace`（方法）

```cpp
static bool TryFftInPlace(ComplexValue<T>* data, SizeType length, bool inverse = false)
```

原地基 2 FFT；长度不是 2 的幂时返回 false 且不改动数据。

- 参数 `data`：输入输出缓冲区，长度由 指定。
- 参数 `length`：长度，必须是 2 的幂。
- 参数 `inverse`：为 true 时做逆变换（含 1/N 缩放）。
- 类型参数 `T`：标量类型。
- 返回：成功时为 true。
#### `Fourier::FftInPlace`（方法）

```cpp
static void FftInPlace(ComplexValue<T>* data, SizeType length, bool inverse = false)
```

原地基 2 FFT，长度非法时抛异常。

- 参数 `data`：输入输出缓冲区。
- 参数 `length`：长度，必须是 2 的幂。
- 参数 `inverse`：为 true 时做逆变换。
- 类型参数 `T`：标量类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
- 异常 `ASL::Runtime::ArgumentException`：长度为 0 或不是 2 的幂。
#### `Fourier::Fft`（方法）

```cpp
static Collections::List<ComplexValue<T>> Fft( const ComplexValue<T>* input, SizeType length)
```

基 2 FFT（复制输入，返回新序列）。

- 参数 `input`：输入复数序列。
- 参数 `length`：长度，必须是 2 的幂。
- 类型参数 `T`：标量类型。
- 返回：频谱。
- 异常 `ASL::Runtime::ArgumentException`：长度非法。
#### `Fourier::Fft`（方法）

```cpp
static Collections::List<ComplexValue<T>> Fft(const T* input, SizeType length)
```

对实数序列做基 2 FFT。

- 参数 `input`：实输入序列。
- 参数 `length`：长度，必须是 2 的幂。
- 类型参数 `T`：标量类型。
- 返回：频谱。
#### `Fourier::Inverse`（方法）

```cpp
static Collections::List<ComplexValue<T>> Inverse( const ComplexValue<T>* input, SizeType length)
```

逆变换（基 2）；长度必须是 2 的幂。

- 参数 `input`：频谱。
- 参数 `length`：长度。
- 类型参数 `T`：标量类型。
- 返回：时域序列，已按 1/N 缩放。
#### `Fourier::FftAny`（方法）

```cpp
static Collections::List<ComplexValue<T>> FftAny( const ComplexValue<T>* input, SizeType length)
```

任意长度的 FFT（Bluestein / chirp-z 算法），O(m log m)， 其中 m 是不小于 2N-1 的 2 的幂。质数长度也能用。

- 参数 `input`：输入复数序列。
- 参数 `length`：长度，必须 > 0。
- 类型参数 `T`：标量类型。
- 返回：频谱。
- 说明：长度本来就是 2 的幂时直接走 `Fft`，不会多绕一圈。
- 异常 `ASL::Runtime::ArgumentException`：输入为空。
#### `Fourier::FftAny`（方法）

```cpp
static Collections::List<ComplexValue<T>> FftAny(const T* input, SizeType length)
```

对实数序列做任意长度 FFT（内部走 Bluestein）。

- 参数 `input`：实输入序列。
- 参数 `length`：长度，必须 > 0。
- 类型参数 `T`：标量类型。
- 返回：频谱。
#### `Fourier::InverseAny`（方法）

```cpp
static Collections::List<ComplexValue<T>> InverseAny( const ComplexValue<T>* input, SizeType length)
```

任意长度逆变换：先共轭 → FftAny → 共轭 → 除以 N。

- 参数 `input`：频谱。
- 参数 `length`：长度，必须 > 0。
- 类型参数 `T`：标量类型。
- 返回：时域序列。
#### `Fourier::RealFft`（方法）

```cpp
static Collections::List<ComplexValue<T>> RealFft( const T* input, SizeType length)
```

实数输入的 FFT。偶数长度时利用共轭对称性只做 N/2 点复数 FFT， 返回 N/2+1 个非冗余频点（0..N/2）；奇数长度时退回完整 FFT， 同样只返回前 N/2+1 个频点。长度必须 ≥ 2。

- 参数 `input`：实输入序列。
- 参数 `length`：长度，必须 ≥ 2。
- 类型参数 `T`：标量类型。
- 返回：长度为 `N/2+1` 的频谱。
- 说明：偶数长度是本头文件里对实数信号最省算力的入口：相比把实部塞进复数再 调用 `Fft`，复杂乘法大约少一半。N/2 不是 2 的幂时会用 Bluestein 完成子变换，因此任意偶数长度都可用。
- 异常 `ASL::Runtime::ArgumentException`：长度小于 2。
#### `Fourier::Magnitude`（方法）

```cpp
static Collections::List<T> Magnitude( const ComplexValue<T>* spectrum, SizeType length)
```

取频谱的模长序列。

- 参数 `spectrum`：频谱。
- 参数 `length`：频谱长度。
- 类型参数 `T`：标量类型。
- 返回：模长序列。
#### `Fourier::Phase`（方法）

```cpp
static Collections::List<T> Phase( const ComplexValue<T>* spectrum, SizeType length)
```

取频谱的相位序列（弧度）。

- 参数 `spectrum`：频谱。
- 参数 `length`：频谱长度。
- 类型参数 `T`：标量类型。
- 返回：相位序列。
#### `Fourier::PowerSpectrum`（方法）

```cpp
static Collections::List<T> PowerSpectrum( const ComplexValue<T>* spectrum, SizeType length)
```

取功率谱 `|X[k]|²`。

- 参数 `spectrum`：频谱。
- 参数 `length`：频谱长度。
- 类型参数 `T`：标量类型。
- 返回：功率序列。
#### `Fourier::Frequencies`（方法）

```cpp
static Collections::List<T> Frequencies(SizeType length, T sampleRate)
```

生成频率轴（周期的每单位）。返回 N/2+1 个点，对应 `RealFft` 的输出。

- 参数 `length`：采样点数 N。
- 参数 `sampleRate`：采样率（Hz 或任意单位）。
- 类型参数 `T`：标量类型。
- 返回：长度为 N/2+1 的频率序列。
#### `Fourier::HannWindow`（方法）

```cpp
static Collections::List<T> HannWindow(SizeType length)
```

Hann 窗（升余弦），两端为 0。

- 参数 `length`：窗长。
- 类型参数 `T`：标量类型。
- 返回：窗系数序列。
#### `Fourier::HammingWindow`（方法）

```cpp
static Collections::List<T> HammingWindow(SizeType length)
```

Hamming 窗。

- 参数 `length`：窗长。
- 类型参数 `T`：标量类型。
- 返回：窗系数序列。
#### `Fourier::BlackmanWindow`（方法）

```cpp
static Collections::List<T> BlackmanWindow(SizeType length)
```

Blackman 窗。

- 参数 `length`：窗长。
- 类型参数 `T`：标量类型。
- 返回：窗系数序列。
#### `Fourier::BlackmanHarrisWindow`（方法）

```cpp
static Collections::List<T> BlackmanHarrisWindow(SizeType length)
```

Blackman-Harris 4 项窗（旁瓣更低，主瓣更宽）。

- 参数 `length`：窗长。
- 类型参数 `T`：标量类型。
- 返回：窗系数序列。
#### `Fourier::RectangularWindow`（方法）

```cpp
static Collections::List<T> RectangularWindow(SizeType length)
```

矩形窗（全 1），保留它是为了让窗函数接口完整。

- 参数 `length`：窗长。
- 类型参数 `T`：标量类型。
- 返回：全 1 序列。
#### `Fourier::Shift`（方法）

```cpp
static void Shift(ComplexValue<T>* data, SizeType length) noexcept
```

把零频分量搬到中心（等价于 `fftshift`），原地旋转 N/2。

- 参数 `data`：待旋转的序列。
- 参数 `length`：长度。
- 类型参数 `T`：标量类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Fourier::Convolve`（方法）

```cpp
static Collections::List<T> Convolve( const T* left, SizeType leftLength, const T* right, SizeType rightLength)
```

线性卷积，用 FFT 实现（零填充到不小于 na+nb-1 的 2 的幂）。

- 参数 `left`：第一个序列。
- 参数 `leftLength`：第一个序列长度。
- 参数 `right`：第二个序列。
- 参数 `rightLength`：第二个序列长度。
- 类型参数 `T`：标量类型。
- 返回：长度为 `na+nb-1` 的卷积结果。
- 异常 `ASL::Runtime::ArgumentException`：任一序列为空。
#### `Mathematics::ComplexValue`（别名）

```cpp
using Mathematics::ComplexValue
```

别名 `Mathematics::ComplexValue`：等价于声明中的目标类型。

#### `Mathematics::FftPlan`（别名）

```cpp
using Mathematics::FftPlan
```

别名 `Mathematics::FftPlan`：等价于声明中的目标类型。

#### `Mathematics::Fourier`（别名）

```cpp
using Mathematics::Fourier
```

别名 `Mathematics::Fourier`：等价于声明中的目标类型。

## ASL/Mathematics/GeoSpatial.h

#### `GeoPoint`（类型）

```cpp
struct GeoPoint {
```

经纬度点（单位：度；南纬/西经为负）。

#### `GeoPoint::Latitude`（字段）

```cpp
double Latitude = 0.0
```

纬度（-90..90）。

#### `GeoPoint::Longitude`（字段）

```cpp
double Longitude = 0.0
```

经度（-180..180）。

#### `GeoDistance`（类型）

```cpp
class GeoDistance final {
```

类型 `GeoDistance`：职责与用法见下列公开成员。

#### `GeoDistance::MeanRadiusMeters`（字段）

```cpp
static constexpr double MeanRadiusMeters = 6371008.8
```

默认地球平均半径（IUGG，米）。

#### `GeoDistance::GeoDistance`（方法）

```cpp
GeoDistance()
```

构造 `GeoDistance`：按参数初始化实例。

#### `GeoDistance::ToRadians`（方法）

```cpp
static double ToRadians(double degrees) noexcept
```

把角度从度转弧度。

- 参数 `degrees`：角度（度）。
- 返回：弧度。
#### `GeoDistance::ToDegrees`（方法）

```cpp
static double ToDegrees(double radians) noexcept
```

把角度从弧度转度。

- 参数 `radians`：弧度。
- 返回：度。
#### `GeoDistance::Haversine`（方法）

```cpp
static double Haversine(const GeoPoint& from, const GeoPoint& to, double radiusMeters = MeanRadiusMeters) noexcept
```

Haversine 大圆距离（球面模型）。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `radiusMeters`：球半径（米）；默认地球平均半径。
- 返回：两点间球面距离（米）。
#### `GeoDistance::SphericalLawOfCosines`（方法）

```cpp
static double SphericalLawOfCosines(const GeoPoint& from, const GeoPoint& to, double radiusMeters = MeanRadiusMeters) noexcept
```

球面余弦距离（数值上与 Haversine 等价，极小距离时精度较差）。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `radiusMeters`：球半径（米）。
- 返回：两点间球面距离（米）。
#### `GeoDistance::Equirectangular`（方法）

```cpp
static double Equirectangular(const GeoPoint& from, const GeoPoint& to, double radiusMeters = MeanRadiusMeters) noexcept
```

等距矩形近似距离（小范围粗筛用，O(1) 无超越函数）。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `radiusMeters`：球半径（米）。
- 返回：近似距离（米）。
#### `GeoDistance::CentralAngle`（方法）

```cpp
static double CentralAngle(const GeoPoint& from, const GeoPoint& to) noexcept
```

两点间大圆中心角（弧度）。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 返回：中心角。
#### `GeoVincenty`（类型）

```cpp
class GeoVincenty final {
```

类型 `GeoVincenty`：职责与用法见下列公开成员。

#### `GeoVincenty::SemiMajorAxis`（字段）

```cpp
static constexpr double SemiMajorAxis = 6378137.0
```

WGS-84 长半轴（米）。

#### `GeoVincenty::InverseFlattening`（字段）

```cpp
static constexpr double InverseFlattening = 298.257223563
```

WGS-84 扁率倒数。

#### `GeoVincenty::Flattening`（字段）

```cpp
static constexpr double Flattening = 1.0 / InverseFlattening
```

扁率。

#### `GeoVincenty::GeoVincenty`（方法）

```cpp
GeoVincenty()
```

构造 `GeoVincenty`：按参数初始化实例。

#### `GeoVincenty::Distance`（方法）

```cpp
static double Distance(const GeoPoint& from, const GeoPoint& to) noexcept
```

Vincenty 逆公式：椭球面上两点间的测地距离。

- 参数 `from`：起点（度）。
- 参数 `to`：终点（度）。
- 返回：测地距离（米）；迭代不收敛（近对跖点）时返回 -1。
#### `GeoBearing`（类型）

```cpp
class GeoBearing final {
```

类型 `GeoBearing`：职责与用法见下列公开成员。

#### `GeoBearing::GeoBearing`（方法）

```cpp
GeoBearing()
```

构造 `GeoBearing`：按参数初始化实例。

#### `GeoBearing::InitialBearing`（方法）

```cpp
static double InitialBearing(const GeoPoint& from, const GeoPoint& to) noexcept
```

从起点看终点的初始方位角（真北起顺时针，单位度）。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 返回：方位角（0..360）。
#### `GeoBearing::FinalBearing`（方法）

```cpp
static double FinalBearing(const GeoPoint& from, const GeoPoint& to) noexcept
```

终点看起点的最终方位角（度）。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 返回：方位角（0..360）。
#### `GeoBearing::Destination`（方法）

```cpp
static GeoPoint Destination(const GeoPoint& from, double bearingDegrees, double distanceMeters, double radiusMeters = GeoDistance::MeanRadiusMeters) noexcept
```

从起点沿给定方位角移动给定大圆距离后的目标点。

- 参数 `from`：起点。
- 参数 `bearingDegrees`：方位角（度）。
- 参数 `distanceMeters`：大圆距离（米）。
- 参数 `radiusMeters`：球半径（米）。
- 返回：目标点。
#### `GeoBearing::Midpoint`（方法）

```cpp
static GeoPoint Midpoint(const GeoPoint& from, const GeoPoint& to) noexcept
```

两点大圆路径的中点。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 返回：中点。
#### `GeoBearing::NormalizeDegrees`（方法）

```cpp
static double NormalizeDegrees(double degrees) noexcept
```

把方位角归一化到 0..360。

- 参数 `degrees`：任意角度（度）。
- 返回：归一化角度。
#### `GeoBearing::NormalizeLongitude`（方法）

```cpp
static double NormalizeLongitude(double degrees) noexcept
```

把经度归一化到 -180..180（跨日期变更线）。

- 参数 `degrees`：任意经度（度）。
- 返回：归一化经度。
#### `GeoBoundingBox`（类型）

```cpp
struct GeoBoundingBox {
```

经纬度包围盒。

#### `GeoBoundingBox::MinLatitude`（字段）

```cpp
double MinLatitude = 0.0
```

最小纬度。

#### `GeoBoundingBox::MinLongitude`（字段）

```cpp
double MinLongitude = 0.0
```

最小经度。

#### `GeoBoundingBox::MaxLatitude`（字段）

```cpp
double MaxLatitude = 0.0
```

最大纬度。

#### `GeoBoundingBox::MaxLongitude`（字段）

```cpp
double MaxLongitude = 0.0
```

最大经度。

#### `GeoBoundingBox::Contains`（方法）

```cpp
bool Contains(const GeoPoint& point) const noexcept
```

判断点是否落在包围盒内（含边界）。

- 参数 `point`：待测点。
- 返回：是否包含。
#### `GeoBBox`（类型）

```cpp
class GeoBBox final {
```

类型 `GeoBBox`：职责与用法见下列公开成员。

#### `GeoBBox::GeoBBox`（方法）

```cpp
GeoBBox()
```

构造 `GeoBBox`：按参数初始化实例。

#### `GeoBBox::OfRadius`（方法）

```cpp
static GeoBoundingBox OfRadius(const GeoPoint& center, double radiusMeters, double sphereRadius = GeoDistance::MeanRadiusMeters) noexcept
```

计算包含中心点给定球面距离的经纬度包围盒（索引粗筛用）。

- 参数 `center`：中心点。
- 参数 `radiusMeters`：半径（米）。
- 参数 `sphereRadius`：球半径（米）。
- 返回：包围盒；纬度方向钳制到 ±90。
#### `GeoBBox::ContainsWrapped`（方法）

```cpp
static bool ContainsWrapped(const GeoBoundingBox& box, const GeoPoint& point) noexcept
```

判断点是否落在包围盒内（自动处理跨日期变更线的展开区间）。

- 参数 `box`：包围盒。
- 参数 `point`：待测点。
- 返回：是否包含。
#### `GeoHash`（类型）

```cpp
class GeoHash final {
```

类型 `GeoHash`：职责与用法见下列公开成员。

#### `GeoHash::Alphabet`（字段）

```cpp
static constexpr const char* Alphabet = "0123456789bcdefghjkmnpqrstuvwxyz"
```

Geohash Base32 字母表（不含 a/i/l/o）。

#### `GeoHash::MaxPrecision`（字段）

```cpp
static constexpr SizeType MaxPrecision = 12
```

支持的最大精度（字符数）。

#### `GeoHash::GeoHash`（方法）

```cpp
GeoHash()
```

构造 `GeoHash`：按参数初始化实例。

#### `GeoHash::Encode`（方法）

```cpp
static String Encode(const GeoPoint& point, SizeType precision = 8)
```

把经纬度编码为 Geohash。

- 参数 `point`：经纬度点。
- 参数 `precision`：精度（1..12 字符；超出按 12 处理）。
- 返回：Geohash 文本；纬度出界返回空串。
#### `GeoHash::TryDecodeBox`（方法）

```cpp
static bool TryDecodeBox(const StringView& hash, GeoBoundingBox& box)
```

解码 Geohash 的包围盒。

- 参数 `hash`：Geohash 文本（大小写不敏感）。
- 参数 `box`：输出包围盒。
- 返回：是否为合法 Geohash。
#### `GeoHash::TryDecode`（方法）

```cpp
static bool TryDecode(const StringView& hash, GeoPoint& point)
```

解码 Geohash 为单元中心点。

- 参数 `hash`：Geohash 文本。
- 参数 `point`：输出中心点。
- 返回：是否为合法 Geohash。
#### `GeoHash::Neighbor`（方法）

```cpp
static String Neighbor(const StringView& hash, int latitudeStep, int longitudeStep)
```

取八邻域中某一方向的 Geohash（近似算法：中心点按单元尺寸平移后重新编码）。

- 参数 `hash`：原 Geohash。
- 参数 `latitudeStep`：纬度方向平移量（-1 / 0 / 1，以单元高度为单位）。
- 参数 `longitudeStep`：经度方向平移量（-1 / 0 / 1，以单元宽度为单位）。
- 返回：邻域 Geohash；越出极点返回空串。
#### `GeoMercator`（类型）

```cpp
class GeoMercator final {
```

类型 `GeoMercator`：职责与用法见下列公开成员。

#### `GeoMercator::Radius`（字段）

```cpp
static constexpr double Radius = 6378137.0
```

3857 使用的球半径（WGS-84 长半轴，米）。

#### `GeoMercator::MaxLatitude`（字段）

```cpp
static constexpr double MaxLatitude = 85.051128779806589
```

投影允许的最大纬度（度）。

#### `GeoMercator::GeoMercator`（方法）

```cpp
GeoMercator()
```

构造 `GeoMercator`：按参数初始化实例。

#### `GeoMercator::TryForward`（方法）

```cpp
static bool TryForward(const GeoPoint& point, double& x, double& y) noexcept
```

经纬度 → Web Mercator 平面坐标（米）。

- 参数 `point`：经纬度点。
- 参数 `x`：输出东向坐标（米）。
- 参数 `y`：输出北向坐标（米）。
- 返回：纬度超出 ±MaxLatitude 时 false。
#### `GeoMercator::Inverse`（方法）

```cpp
static GeoPoint Inverse(double x, double y) noexcept
```

Web Mercator 平面坐标 → 经纬度。

- 参数 `x`：东向坐标（米）。
- 参数 `y`：北向坐标（米）。
- 返回：经纬度点。
#### `GeoFormat`（类型）

```cpp
class GeoFormat final {
```

类型 `GeoFormat`：职责与用法见下列公开成员。

#### `GeoFormat::GeoFormat`（方法）

```cpp
GeoFormat()
```

构造 `GeoFormat`：按参数初始化实例。

#### `GeoFormat::FormatLatitude`（方法）

```cpp
static String FormatLatitude(double latitude, int seconds = 1)
```

纬度 → DMS 文本（如 "37°46'22.2\"N"）。

- 参数 `latitude`：纬度（度）。
- 参数 `seconds`：小数秒位数（0..6）。
- 返回：DMS 文本。
#### `GeoFormat::FormatLongitude`（方法）

```cpp
static String FormatLongitude(double longitude, int seconds = 1)
```

经度 → DMS 文本（如 "122°25'12.6\"W"）。

- 参数 `longitude`：经度（度）。
- 参数 `seconds`：小数秒位数（0..6）。
- 返回：DMS 文本。
#### `GeoFormat::TryParse`（方法）

```cpp
static bool TryParse(const StringView& text, double& value)
```

解析 "DD°MM'SS.sss"H 形式的 DMS 文本。

- 参数 `text`：DMS 文本。
- 参数 `value`：输出十进制度。
- 返回：格式非法时 false。
## ASL/Mathematics/GraphAdvanced.h

#### `BipartiteEdge`（类型）

```cpp
struct BipartiteEdge {
```

二分图的一条边。

#### `BipartiteEdge::Left`（字段）

```cpp
SizeType Left
```

左侧顶点。

#### `BipartiteEdge::Right`（字段）

```cpp
SizeType Right
```

右侧顶点。

#### `FlowNetwork`（类型）

```cpp
class FlowNetwork final {
```

Dinic 最大流网络。

#### `FlowNetwork::FlowNetwork`（方法）

```cpp
explicit FlowNetwork(SizeType vertexCount) : graph_(vertexCount), level_(vertexCount, -1), current_(vertexCount, 0)
```

按顶点数构造空网络。

- 参数 `vertexCount`：顶点数，至少 2。
#### `FlowNetwork::VertexCount`（方法）

```cpp
SizeType VertexCount() const noexcept
```

顶点数。

- 返回：顶点数。
#### `FlowNetwork::EdgeCount`（方法）

```cpp
SizeType EdgeCount() const noexcept
```

输入的有向边数。

- 返回：边数。
#### `FlowNetwork::AddEdge`（方法）

```cpp
void AddEdge(SizeType from, SizeType to, T capacity)
```

添加有向边（容量非负）。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `capacity`：容量。
#### `FlowNetwork::MaxFlow`（方法）

```cpp
T MaxFlow(SizeType source, SizeType sink)
```

求最大流（从当前残余网络继续增广）。

- 参数 `source`：源点。
- 参数 `sink`：汇点。
- 返回：累计最大流。
#### `FlowNetwork::ClearFlows`（方法）

```cpp
void ClearFlows() noexcept
```

复位所有流量（保留拓扑与容量）。

#### `FlowNetwork::FlowOn`（方法）

```cpp
T FlowOn(SizeType edgeIndex) const
```

查询某条输入边的流量。

- 参数 `edgeIndex`：AddEdge 返回顺序的下标。
- 返回：流量。
#### `FlowNetwork::MinCutResult`（类型）

```cpp
struct MinCutResult {
```

最小割结果。

#### `FlowNetwork::MinCutResult::Zero`（方法）

```cpp
T Capacity = ScalarTraits<T>::Zero()
```

割容量（等于最大流）。

#### `FlowNetwork::MinCutResult::SourceSide`（字段）

```cpp
Collections::List<SizeType> SourceSide
```

残量网络中源点可达的顶点（升序）。

#### `FlowNetwork::MinCut`（方法）

```cpp
MinCutResult MinCut(SizeType source, SizeType sink)
```

求最小割（先运行最大流，再按残量可达性划分）。

- 参数 `source`：源点。
- 参数 `sink`：汇点。
- 返回：割容量与源侧顶点。
#### `BipartiteMatcher`（类型）

```cpp
class BipartiteMatcher final {
```

二分图匹配与判定。

#### `BipartiteMatcher::MaximumMatching`（方法）

```cpp
static SizeType MaximumMatching(SizeType leftCount, SizeType rightCount, const Collections::List<BipartiteEdge>& edges, Collections::List<SizeType>& matchLeft)
```

二分图最大匹配（Kuhn 增广路）。

- 参数 `leftCount`：左侧顶点数。
- 参数 `rightCount`：右侧顶点数。
- 参数 `edges`：边列表。
- 参数 `matchLeft`：左侧匹配输出（未匹配为 -1）。
- 返回：匹配边数。
#### `BipartiteMatcher::IsBipartite`（方法）

```cpp
static bool IsBipartite( const Collections::List<Collections::List<SizeType>>& adjacency, Collections::List<Int32>& colors)
```

二分图判定（BFS 二着色）。

- 参数 `adjacency`：无向邻接表。
- 参数 `colors`：着色输出（0/1；非二分图时内容无意义）。
- 返回：是二分图时 true。
#### `StronglyConnectedComponents`（类型）

```cpp
class StronglyConnectedComponents final {
```

强连通分量（Kosaraju 两遍迭代 DFS）。

#### `StronglyConnectedComponents::Compute`（方法）

```cpp
static Collections::List<SizeType> Compute( const Collections::List<Collections::List<SizeType>>& adjacency)
```

计算每个顶点的强连通分量编号。

- 参数 `adjacency`：有向邻接表。
- 返回：分量编号（按发现顺序从 0 开始）。
#### `StronglyConnectedComponents::IsStronglyConnected`（方法）

```cpp
static bool IsStronglyConnected( const Collections::List<Collections::List<SizeType>>& adjacency)
```

是否强连通（空图与单点图视为 true）。

- 参数 `adjacency`：有向邻接表。
- 返回：强连通时 true。
## ASL/Mathematics/GraphAlgorithms.h

#### `WeightedGraph`（类型）

```cpp
class WeightedGraph final {
```

带权邻接表图。

#### `WeightedGraph::Edge`（类型）

```cpp
struct Edge {
```

有向边。

#### `WeightedGraph::Edge::From`（字段）

```cpp
SizeType From
```

起点。

#### `WeightedGraph::Edge::To`（字段）

```cpp
SizeType To
```

终点。

#### `WeightedGraph::Edge::One`（方法）

```cpp
T Weight = ScalarTraits<T>::One()
```

权重。

#### `WeightedGraph::ShortestPathResult`（类型）

```cpp
struct ShortestPathResult {
```

Dijkstra 结果。

#### `WeightedGraph::ShortestPathResult::Distances`（字段）

```cpp
Collections::List<T> Distances
```

每个顶点的最短距离，不可达为 +∞。

#### `WeightedGraph::ShortestPathResult::Previous`（字段）

```cpp
Collections::List<Int64> Previous
```

每个顶点在最短路径上的前驱，无前驱为 -1。

#### `WeightedGraph::SpanningTree`（类型）

```cpp
struct SpanningTree {
```

最小生成（森）林结果。

#### `WeightedGraph::SpanningTree::Edges`（字段）

```cpp
Collections::List<Edge> Edges
```

选中的边。

#### `WeightedGraph::SpanningTree::Zero`（方法）

```cpp
T Weight = ScalarTraits<T>::Zero()
```

选中边的权重之和。

#### `WeightedGraph::WeightedGraph`（方法）

```cpp
WeightedGraph()
```

构造空图。

#### `WeightedGraph::WeightedGraph`（方法）

```cpp
explicit WeightedGraph(SizeType vertexCount) : adjacency_(vertexCount)
```

按顶点数构造。

- 参数 `vertexCount`：初始顶点数。
#### `WeightedGraph::AddVertex`（方法）

```cpp
SizeType AddVertex()
```

追加一个顶点。

- 返回：新顶点下标。
#### `WeightedGraph::VertexCount`（方法）

```cpp
SizeType VertexCount() const noexcept
```

顶点数。

- 返回：顶点数。
#### `WeightedGraph::EdgeCount`（方法）

```cpp
SizeType EdgeCount() const noexcept
```

有向边数（AddUndirectedEdge 记 2 条）。

- 返回：边数。
#### `WeightedGraph::OutEdges`（方法）

```cpp
const std::vector<Edge>& OutEdges(SizeType vertex) const
```

读取某顶点的出边。

- 参数 `vertex`：顶点下标。
- 返回：出边列表。
#### `WeightedGraph::AddEdge`（方法）

```cpp
void AddEdge(SizeType from, SizeType to, T weight = ScalarTraits<T>::One())
```

添加有向边。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `weight`：权重。
#### `WeightedGraph::AddUndirectedEdge`（方法）

```cpp
void AddUndirectedEdge(SizeType first, SizeType second, T weight = ScalarTraits<T>::One())
```

添加无向边（两条有向边）。

- 参数 `first`：顶点 A。
- 参数 `second`：顶点 B。
- 参数 `weight`：权重。
#### `WeightedGraph::BreadthFirstSearch`（方法）

```cpp
Collections::List<SizeType> BreadthFirstSearch(SizeType start) const
```

广度优先遍历。

- 参数 `start`：起点。
- 返回：访问顺序。
#### `WeightedGraph::DepthFirstSearch`（方法）

```cpp
Collections::List<SizeType> DepthFirstSearch(SizeType start) const
```

深度优先遍历（迭代实现，避免深图递归栈溢出）。

- 参数 `start`：起点。
- 返回：访问顺序。
#### `WeightedGraph::ShortestPaths`（方法）

```cpp
ShortestPathResult ShortestPaths(SizeType start) const
```

Dijkstra 单源最短路（要求所有边权非负）。

- 参数 `start`：起点。
- 返回：距离与前驱数组。
#### `WeightedGraph::PathTo`（方法）

```cpp
Collections::List<SizeType> PathTo(const ShortestPathResult& result, SizeType target) const
```

由最短路结果还原 start → target 的顶点序列。

- 参数 `result`：最短路结果。
- 参数 `target`：目标顶点。
- 返回：顶点序列；不可达时为空。
#### `WeightedGraph::TopologicalOrder`（方法）

```cpp
Collections::List<SizeType> TopologicalOrder() const
```

Kahn 拓扑排序；存在环时抛 InvalidOperationException。

- 返回：拓扑序。
#### `WeightedGraph::IsAcyclic`（方法）

```cpp
bool IsAcyclic() const
```

是否为有向无环图。

- 返回：无环时 true。
#### `WeightedGraph::ConnectedComponents`（方法）

```cpp
Collections::List<SizeType> ConnectedComponents() const
```

把图当无向图，给出每个顶点的连通分量编号。

- 返回：分量编号列表（编号按首次发现顺序）。
#### `WeightedGraph::MinimumSpanningTree`（方法）

```cpp
SpanningTree MinimumSpanningTree() const
```

Kruskal 最小生成树；非连通图返回最小生成森林。

- 返回：选中的边与总权重。
## ASL/Mathematics/GraphShortestPaths.h

#### `WeightedEdge`（类型）

```cpp
struct WeightedEdge {
```

带权有向边。

#### `WeightedEdge::From`（字段）

```cpp
SizeType From
```

起点。

#### `WeightedEdge::To`（字段）

```cpp
SizeType To
```

终点。

#### `WeightedEdge::Zero`（方法）

```cpp
T Weight = ScalarTraits<T>::Zero()
```

权重（可为负）。

#### `WeightedArc`（类型）

```cpp
struct WeightedArc {
```

邻接表中的一条出边。

#### `WeightedArc::To`（字段）

```cpp
SizeType To
```

终点。

#### `WeightedArc::Zero`（方法）

```cpp
T Weight = ScalarTraits<T>::Zero()
```

权重（A* 通常要求非负）。

#### `PathTreeResult`（类型）

```cpp
struct PathTreeResult {
```

单源最短路结果。

#### `PathTreeResult::Distances`（字段）

```cpp
Collections::List<T> Distances
```

到各顶点的最短距离，不可达为 +∞。

#### `PathTreeResult::Previous`（字段）

```cpp
Collections::List<Int64> Previous
```

最短路前驱，无前驱为 -1。

#### `PathTreeResult::HasNegativeCycle`（字段）

```cpp
bool HasNegativeCycle = false
```

是否存在源点可达的负环。

#### `AllPairsResult`（类型）

```cpp
struct AllPairsResult {
```

全源最短路结果。

#### `AllPairsResult::Distances`（字段）

```cpp
Collections::List<Collections::List<T>> Distances
```

距离矩阵，不可达为 +∞。

#### `AllPairsResult::HasNegativeCycle`（字段）

```cpp
bool HasNegativeCycle = false
```

是否存在负环。

#### `AStarResult`（类型）

```cpp
struct AStarResult {
```

A* 搜索结果。

#### `AStarResult::Path`（字段）

```cpp
Collections::List<SizeType> Path
```

从起点到终点的顶点序列（含两端）。

#### `AStarResult::Zero`（方法）

```cpp
T Distance = ScalarTraits<T>::Zero()
```

路径代价。

#### `AStarResult::Found`（字段）

```cpp
bool Found = false
```

是否找到路径。

#### `AStarResult::Expanded`（字段）

```cpp
SizeType Expanded
```

展开的顶点数。

#### `GraphShortestPaths`（类型）

```cpp
class GraphShortestPaths final {
```

最短路算法静态门面。

#### `GraphShortestPaths::BellmanFord`（方法）

```cpp
static PathTreeResult<T> BellmanFord( SizeType vertexCount, const Collections::List<WeightedEdge<T>>& edges, SizeType source)
```

Bellman-Ford 单源最短路（允许负权）。

- 参数 `vertexCount`：顶点数。
- 参数 `edges`：有向边。
- 参数 `source`：源点。
- 返回：距离、前驱与负环标志。
#### `GraphShortestPaths::FloydWarshall`（方法）

```cpp
static AllPairsResult<T> FloydWarshall( SizeType vertexCount, const Collections::List<WeightedEdge<T>>& edges)
```

Floyd-Warshall 全源最短路（允许负权）。

- 参数 `vertexCount`：顶点数。
- 参数 `edges`：有向边。
- 返回：距离矩阵与负环标志。
#### `GraphShortestPaths::AStar`（方法）

```cpp
static AStarResult<T> AStar( const Collections::List<Collections::List<WeightedArc<T>>>& adjacency, SizeType source, SizeType target, Heuristic heuristic)
```

A* 最优路径搜索（启发函数需可采纳）。

- 参数 `adjacency`：邻接表。
- 参数 `source`：起点。
- 参数 `target`：终点。
- 参数 `heuristic`：h(v)：v 到 target 的代价下界。
- 类型参数 `Heuristic`：启发函数类型：T operator()(SizeType)。
- 返回：路径、代价与展开数。
## ASL/Mathematics/HiddenMarkovModel.h

#### `NegativeInfinity`（方法）

```cpp
inline Float64 NegativeInfinity() noexcept
```

log(0) = -∞。

- 说明：用真正的 IEEE -∞ 而不是有限哨兵，原因见文件头：有限哨兵会在 log-sum-exp 的 exp(x - m) 中产生 exp(0)=1，污染"不可能事件"的概率。
#### `SafeLog`（方法）

```cpp
inline Float64 SafeLog(Float64 probability) noexcept
```

数值安全的 log：p ≤ 0 时返回 -∞（Rabiner 1989 的 log 空间约定）。

- 参数 `probability`：线性概率。
- 返回：log(probability)，零概率映射到 -∞。
#### `LogAdd`（方法）

```cpp
inline Float64 LogAdd(Float64 a, Float64 b) noexcept
```

稳定的 log(exp(a) + exp(b))。

- 参数 `a`：第一项（log 空间）。
- 参数 `b`：第二项（log 空间）。
- 返回：两项之和的 log。
- 说明：提出较大者 m = max(a,b)：log(e^a + e^b) = m + log(1 + e^(low-m))。 low-m ≤ 0，指数永不溢出；log1p 在 low-m 极小（≪1）时比 log(1+x) 保留更多有效数字（Bishop Ch.13 的数值稳定性讨论）。 两个 -∞ 必须先短路，否则 (-∞)-(-∞) 会得到 NaN。
#### `LogSumExp`（方法）

```cpp
inline Float64 LogSumExp(const std::vector<Float64>& values) noexcept
```

对一整列 log 概率做 log-sum-exp（前向/后向递推的核心）。

- 参数 `values`：待求和的 log 概率。
- 返回：log(Σ exp(values[i]))；全为 -∞ 时返回 -∞。
#### `IsRowStochastic`（方法）

```cpp
inline bool IsRowStochastic(const std::vector<Float64>& row, Float64 tolerance) noexcept
```

校验一行概率是否非负、不超过 1 且行和 ≈ 1。

- 参数 `row`：线性概率行。
- 参数 `tolerance`：行和与 1 的允许偏差。
- 返回：合法时 true。
- 说明：容差 1e-6 覆盖十进制小数（如 0.1+0.2+0.7）的累加误差。
#### `HiddenMarkovModel`（类型）

```cpp
class HiddenMarkovModel final {
```

离散隐马尔可夫模型：给定 π、A、B，求解评估（Infer）、解码（Decode） 与学习（TrainOneStep）三大问题。所有内部概率均为 log 空间。

- 说明：状态编号 0..N-1，观测符号编号 0..M-1（UInt32）。 B[i][k] = P(观测 k | 状态 i)，即"行是状态、列是符号"。 不可拷贝性：本类持有模型参数，按值复制是良义的，故不禁止拷贝。
#### `HiddenMarkovModel::ViterbiResult`（类型）

```cpp
struct ViterbiResult final {
```

Viterbi 解码结果。

#### `HiddenMarkovModel::ViterbiResult::Path`（字段）

```cpp
Collections::List<UInt32> Path
```

最可能的状态路径，长度等于观测序列长度。

#### `HiddenMarkovModel::ViterbiResult::LogProbability`（字段）

```cpp
Float64 LogProbability = 0.0
```

该路径的 log 概率；序列为空时为 0；失败时为 -∞。

#### `HiddenMarkovModel::InferenceResult`（类型）

```cpp
struct InferenceResult final {
```

前向-后向推理结果。

#### `HiddenMarkovModel::InferenceResult::LogProbability`（字段）

```cpp
Float64 LogProbability = 0.0
```

log P(O|λ)；序列为空时为 0；失败时为 -∞。

#### `HiddenMarkovModel::InferenceResult::Gamma`（字段）

```cpp
Mathematics::Matrix<Float64> Gamma
```

平滑后的状态后验 γ[t][i]，形状 [T, N]。

#### `HiddenMarkovModel::HiddenMarkovModel`（方法）

```cpp
HiddenMarkovModel(const Collections::List<Float64>& initial, const Mathematics::Matrix<Float64>& transition, const Mathematics::Matrix<Float64>& emission)
```

由初始分布、转移矩阵、发射矩阵构造模型。

- 参数 `initial`：π[N]，行随机（和为 1）。
- 参数 `transition`：A[N][N]，行随机。
- 参数 `emission`：B[N][M]，行随机；行是状态、列是符号。
- 说明：校验失败不抛异常，而是进入"无效模型"状态（见文件头）： StateCount()==0、Decode/Infer 返回空结果、TrainOneStep() 返回 false。
#### `HiddenMarkovModel::Decode`（方法）

```cpp
ViterbiResult Decode(const Collections::List<UInt32>& observations) const
```

Viterbi 解码：求最可能的状态路径及其 log 概率。

- 参数 `observations`：观测序列。
- 返回：最可能路径与 log 概率；空序列返回空路径与 0；失败返回空路径与 -∞。
- 说明：δ_t(j) = max_i [ δ_{t-1}(i) + log A[i][j] ] + log B[j][o_t]， ψ_t(j) = argmax_i [ δ_{t-1}(i) + log A[i][j] ]。 用 max 而非 logsumexp 是 Viterbi 与前向算法的唯一结构差别 （Rabiner 1989, Problem 2）；log 单调保证 argmax 与线性空间一致。 全程为加法，-∞ 参与加法仍为 -∞，故不可能路径被自然淘汰。
#### `HiddenMarkovModel::Infer`（方法）

```cpp
InferenceResult Infer(const Collections::List<UInt32>& observations) const
```

前向-后向推理：P(O|λ) 的 log 概率与每时刻状态后验 γ。

- 参数 `observations`：观测序列。
- 返回：log P(O|λ) 与 [T, N] 的 γ 矩阵；空序列返回 0 与空矩阵；失败返回 -∞ 与空矩阵。
- 说明：前向与后向都由同一份 PosteriorWorkspace 计算，γ 归一化由构造保证， 每行 Σ_i γ[t][i] ≈ 1。log P(O) = logsumexp_i α[T-1][i]（Rabiner 1989, Problem 1）。log 空间使 200 步以上长序列也不会下溢。
#### `HiddenMarkovModel::TrainOneStep`（方法）

```cpp
bool TrainOneStep(const Collections::List<UInt32>& observations)
```

Baum-Welch 单步 EM 更新：用一条观测序列重估 π、A、B。

- 参数 `observations`：非空且合法的观测序列。
- 返回：更新成功返回 true；无效模型、空序列、越界符号或概率为 0 时返回 false。
- 说明：E 步复用 ComputePosteriors 得 γ 与 ξ： ξ_t(i,j) = exp(α_t(i) + log A[i][j] + log B[j][o_{t+1}] + β_{t+1}(j) - log P) （Bishop Ch.13, Eq. 13.36）。 M 步： π'_i = γ_0(i)； A'_ij = Σ_t ξ_t(i,j) / Σ_t γ_t(i)； B'_jk = Σ_{t:o_t=k} γ_t(j) / Σ_t γ_t(j)。 每个分母都是对应分子在全空间上的和，故更新后每行仍严格为随机分布 （分母为 0 的不可达状态保留原值）。EM 单调不降低 logP，收敛到局部驻点， 非凸目标不保证全局最优（见文件头）。
#### `HiddenMarkovModel::StateCount`（方法）

```cpp
SizeType StateCount() const noexcept
```

状态数；无效模型返回 0。

#### `HiddenMarkovModel::SymbolCount`（方法）

```cpp
SizeType SymbolCount() const noexcept
```

观测符号数；无效模型返回 0。

## ASL/Mathematics/HyperLogLogSketch.h

#### `Mix64`（方法）

```cpp
inline UInt64 Mix64(UInt64 value) noexcept
```

splitmix64 的雪崩终态（finalizer）：把相邻整数打散为近似独立均匀值。 混合是确定性的可逆双射，因此不会改变「等值元素落同一桶」的性质。

- 参数 `value`：待混合的 64 位整数。
- 返回：混合后的 64 位值，近似均匀分布。
#### `CountLeadingZeros`（方法）

```cpp
inline UInt8 CountLeadingZeros(UInt64 value, UInt8 width) noexcept
```

统计 value 的有效 width 位中从最高有效位起连续的零个数。 count 位之外的位应已被移位腾空；width 为 0 时返回 0。

- 参数 `value`：有效位已对齐到 UInt64 高端的输入值。
- 参数 `width`：有效位宽，取值为 64 - precision。
- 返回：前导零数量，范围 [0, width]。
#### `Fnv1a64`（方法）

```cpp
inline UInt64 Fnv1a64(const char* data, SizeType length) noexcept
```

逐字节 FNV-1a 64 位哈希，把字符串折叠成一个 UInt64。

- 参数 `data`：字节起始指针，length 为 0 时允许为 nullptr。
- 参数 `length`：字节数。
- 返回：FNV-1a 64 位哈希值。
#### `Alpha`（方法）

```cpp
inline Float64 Alpha(SizeType registerCount) noexcept
```

HyperLogLogSketch 的偏差修正系数 alpha：小 m 用 Flajolet 论文给出的分段常数， m >= 128 时用渐近式 0.7213 / (1 + 1.079 / m)。

- 参数 `registerCount`：寄存器数量 m = 2^p。
- 返回：alpha 修正系数。
#### `ClampPrecision`（方法）

```cpp
inline UInt32 ClampPrecision(UInt32 precision) noexcept
```

把精度钳制到论文推荐区间 [4,16]：过小误差过大，过大内存不划算。

- 参数 `precision`：请求精度。
- 返回：位于 [4,16] 的精度。
#### `HyperLogLogSketch`（类型）

```cpp
class HyperLogLogSketch final {
```

HyperLogLogSketch 基数估计器：以 O(2^p) 空间估计流中不同元素的数量。 寄存器只取最大值，故重复元素不影响估计（幂等），可对同一流反复插入。

#### `HyperLogLogSketch::HyperLogLogSketch`（方法）

```cpp
explicit HyperLogLogSketch(UInt32 precision = 12u) : registers_(static_cast<SizeType>(1) << HyperLogLogSketchDetail::ClampPrecision(precision), 0u) , precision_(HyperLogLogSketchDetail::ClampPrecision(precision))
```

构造空估计器。精度 p 决定寄存器数 2^p 与精度（标准误差约 1.04/sqrt(2^p)）。 区间外输入静默钳制到 [4,16]，避免非法构造打断流式管线。

- 参数 `precision`：精度 p，有效范围 [4,16]，默认 12。
#### `HyperLogLogSketch::Add`（方法）

```cpp
void Add(UInt64 value)
```

加入一个 64 位整数：先经 splitmix64 混合，再取高位分桶、低位算 ρ。

- 参数 `value`：待加入的整数，等值输入只会被计入一次。
#### `HyperLogLogSketch::Add`（方法）

```cpp
void Add(StringView value)
```

加入一个字符串：先按 FNV-1a 64 折叠为 UInt64，再走与 Add(UInt64) 相同的路径。

- 参数 `value`：待加入的 UTF-8 字符串视图，不拷贝内容。
#### `HyperLogLogSketch::Estimate`（方法）

```cpp
double Estimate() const noexcept
```

估计不同元素个数：alpha*m^2/sum(2^-register)， 小基数段（估计值 <= 2.5m 且存在空桶）改用线性计数修正以消除偏倚。 空估计器经线性计数修正后恰为 0。

- 返回：基数估计值；空估计器返回 0。
#### `HyperLogLogSketch::Precision`（方法）

```cpp
UInt32 Precision() const noexcept
```

返回已钳制到 [4,16] 的精度 p。

- 返回：精度 p。
#### `HyperLogLogSketch::Reset`（方法）

```cpp
void Reset() noexcept
```

清空所有寄存器，回到空估计器状态。

## ASL/Mathematics/Int128.h

#### `Int128Multiply64Portable`（方法）

```cpp
constexpr void Int128Multiply64Portable(UInt64 left, UInt64 right, UInt64& low, UInt64& high) noexcept
```

64×64 → 128 的纯 C++ 版本（编译期也能求值）

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `low`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128Multiply64`（方法）

```cpp
constexpr void Int128Multiply64(UInt64 left, UInt64 right, UInt64& low, UInt64& high) noexcept
```

64×64 → 128（低位写 low，高位写 high） 必须是 constexpr：MSVC 会拒绝"constexpr 函数体里调用非 constexpr 函数"， 哪怕那一段只在运行期执行（clang 只是没实例化就放过了，换到 MSVC 立刻 C3615）。 所以常量求值时走纯 C++ 拆分，运行期才用 intrinsic。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `low`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128DivideWordsByUInt64`（方法）

```cpp
inline void Int128DivideWordsByUInt64(UInt64& low, UInt64& high, UInt64 divisor, UInt64& remainder) noexcept
```

128 位除以 64 位：商写回 (low, high)，余数写 remainder。 为什么不用 `value / Ten19`：在原生后端那会调用 __udivti3 / __udivmodti4 （x86-64 没有 128 位除法指令），必须额外链接 compiler-rt。用两个 64 位字 自己算，走到哪里都不需要运行时库。 divisor == 0 时全部写 0（调用方负责先检查除零）。

#### `Int128DivideWords`（方法）

```cpp
inline bool Int128DivideWords(UInt64 dividendLow, UInt64 dividendHigh, UInt64 divisorLow, UInt64 divisorHigh, UInt64& quotientLow, UInt64& quotientHigh, UInt64& remainderLow, UInt64& remainderHigh) noexcept
```

128 位 ÷ 128 位（字级实现，两条后端共用）。 返回 false 表示除数为 0（调用方负责抛 DivideByZeroException）。 为什么连原生后端也走这里，而不是直接 `a / b`：x86-64 没有 128 位除法 指令，clang / cl.exe 会把 `/` 编译成对 __udivti3 的调用（`%` 又是 __umodti3，各算一遍）。实测 40 万次混合除法： `/` + `%`（__udivti3） 7.86 ms 本函数（Knuth 2-limb） 2.06 ms → 3.8x 顺带还省掉了 Windows 上必须链接 compiler-rt 的麻烦。

#### `Low`（字段）

```cpp
UInt64 Low
```

保存 `Low` 的状态；类型与取值范围见声明。

#### `High`（字段）

```cpp
UInt64 High
```

保存 `High` 的状态；类型与取值范围见声明。

#### `UInt128`（方法）

```cpp
constexpr UInt128() noexcept
```

提供 `UInt128` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UInt128`（方法）

```cpp
constexpr UInt128(UInt64 low, UInt64 high) noexcept : Low(low) , High(high)
```

提供 `UInt128` 相关的功能；具体语义见实现。

- 参数 `low`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UInt128`（方法）

```cpp
constexpr UInt128(UInt64 value) noexcept : Low(value) , High(0)
```

提供 `UInt128` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Zero`（方法）

```cpp
static constexpr UInt128 Zero() noexcept
```

提供 `Zero` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `One`（方法）

```cpp
static constexpr UInt128 One() noexcept
```

提供 `One` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MaxValue`（方法）

```cpp
static constexpr UInt128 MaxValue() noexcept
```

提供 `MaxValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsZero`（方法）

```cpp
constexpr bool IsZero() const noexcept
```

判断 `IsZero` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `UInt64`（方法）

```cpp
constexpr explicit operator UInt64() const noexcept
```

提供 `UInt64` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `bool`（方法）

```cpp
constexpr explicit operator bool() const noexcept
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `operator`（方法）

```cpp
friend constexpr bool operator==(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr bool operator!=(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr bool operator<(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr bool operator>(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr bool operator<=(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr bool operator>=(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr UInt128 operator+(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr UInt128 operator-(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr UInt128 operator-(UInt128 value) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr UInt128 operator*(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend UInt128 operator/(UInt128 left, UInt128 right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend UInt128 operator%(UInt128 left, UInt128 right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
UInt128& operator+=(UInt128 other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
UInt128& operator-=(UInt128 other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
UInt128& operator*=(UInt128 other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
UInt128& operator/=(UInt128 other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
UInt128& operator%=(UInt128 other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
UInt128& operator++() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `operator`（方法）

```cpp
UInt128& operator--() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `operator`（方法）

```cpp
UInt128 operator++(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
UInt128 operator--(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr UInt128 operator&(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr UInt128 operator|(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr UInt128 operator^(UInt128 left, UInt128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `~`（方法）

```cpp
friend constexpr UInt128 operator~(UInt128 value) noexcept
```

函数 `~`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr UInt128 operator<<(UInt128 value, SizeType bits) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `bits`：输入参数 `bits`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
friend constexpr UInt128 operator>>(UInt128 value, SizeType bits) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `bits`：输入参数 `bits`。
- 返回：操作结果。
#### `GetBit`（方法）

```cpp
constexpr bool GetBit(SizeType index) const noexcept
```

取第 index 位（0 是最低位）

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SetBit`（方法）

```cpp
void SetBit(SizeType index) noexcept
```

设置 `SetBit` 对应的值；校验与副作用见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DivideModulo`（方法）

```cpp
static void DivideModulo(UInt128 dividend, UInt128 divisor, UInt128& quotient, UInt128& remainder)
```

商与余数一次算出；除数为 0 抛 DivideByZeroException。

- 参数 `dividend`：其类型与用途由方法签名决定。
- 参数 `divisor`：其类型与用途由方法签名决定。
- 参数 `quotient`：其类型与用途由方法签名决定。
- 参数 `remainder`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128`（类型）

```cpp
struct Int128 {
```

类型 `Int128`：职责与用法见下列公开成员。

#### `Int128::Low`（字段）

```cpp
UInt64 Low
```

保存 `Low` 的状态；类型与取值范围见声明。

#### `Int128::High`（字段）

```cpp
UInt64 High
```

保存 `High` 的状态；类型与取值范围见声明。

#### `Int128::Int128`（方法）

```cpp
constexpr Int128() noexcept
```

提供 `Int128` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::Int128`（方法）

```cpp
constexpr Int128(UInt64 low, UInt64 high) noexcept : Low(low) , High(high)
```

提供 `Int128` 相关的功能；具体语义见实现。

- 参数 `low`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::Int128`（方法）

```cpp
constexpr Int128(Int64 value) noexcept : Low(static_cast<UInt64>(value)) , High(value < 0 ? ~0ull : 0ull)
```

从有符号 64 位构造（符号扩展）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::Zero`（方法）

```cpp
static constexpr Int128 Zero() noexcept
```

提供 `Zero` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::One`（方法）

```cpp
static constexpr Int128 One() noexcept
```

提供 `One` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::MaxValue`（方法）

```cpp
static constexpr Int128 MaxValue() noexcept
```

提供 `MaxValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::MinValue`（方法）

```cpp
static constexpr Int128 MinValue() noexcept
```

提供 `MinValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::IsNegative`（方法）

```cpp
constexpr bool IsNegative() const noexcept
```

判断 `IsNegative` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Int128::IsZero`（方法）

```cpp
constexpr bool IsZero() const noexcept
```

判断 `IsZero` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Int128::AsUInt128`（方法）

```cpp
constexpr UInt128 AsUInt128() const noexcept
```

提供 `AsUInt128` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::FromUInt128`（方法）

```cpp
static constexpr Int128 FromUInt128(UInt128 value) noexcept
```

从输入构造或解析出 `FromUInt128` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::Int64`（方法）

```cpp
constexpr explicit operator Int64() const noexcept
```

提供 `Int64` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::bool`（方法）

```cpp
constexpr explicit operator bool() const noexcept
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::operator`（方法）

```cpp
friend constexpr bool operator==(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr bool operator!=(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr bool operator<(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr bool operator>(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr bool operator<=(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr bool operator>=(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr Int128 operator+(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr Int128 operator-(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr Int128 operator-(Int128 value) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Int128::~`（方法）

```cpp
friend constexpr Int128 operator~(Int128 value) noexcept
```

函数 `~`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr Int128 operator*(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend Int128 operator/(Int128 left, Int128 right)
```

除法向零截断：先取绝对值再除（把二补码当无符号数除是错的）。 MinValue() / -1 会回绕成 MinValue()（.NET 抛 OverflowException，这里按 unchecked）。

#### `Int128::operator`（方法）

```cpp
friend Int128 operator%(Int128 left, Int128 right)
```

余数符号跟随被除数

#### `Int128::DivideModulo`（方法）

```cpp
static void DivideModulo(Int128 dividend, Int128 divisor, Int128& quotient, Int128& remainder)
```

商与余数一次算出（比分别算 / 和 % 少一次完整除法）

- 参数 `dividend`：其类型与用途由方法签名决定。
- 参数 `divisor`：其类型与用途由方法签名决定。
- 参数 `quotient`：其类型与用途由方法签名决定。
- 参数 `remainder`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128::operator`（方法）

```cpp
Int128& operator+=(Int128 other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
Int128& operator-=(Int128 other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
Int128& operator*=(Int128 other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
Int128& operator/=(Int128 other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
Int128& operator%=(Int128 other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
Int128& operator++() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
Int128& operator--() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
Int128 operator++(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
Int128 operator--(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr Int128 operator&(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr Int128 operator|(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr Int128 operator^(Int128 left, Int128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr Int128 operator<<(Int128 value, SizeType bits) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `bits`：输入参数 `bits`。
- 返回：操作结果。
#### `Int128::operator`（方法）

```cpp
friend constexpr Int128 operator>>(Int128 value, SizeType bits) noexcept
```

算术右移：左侧补符号位

#### `Int128LowWord`（方法）

```cpp
inline UInt64 Int128LowWord(UInt128 value) noexcept
```

执行 `Int128LowWord` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128HighWord`（方法）

```cpp
inline UInt64 Int128HighWord(UInt128 value) noexcept
```

执行 `Int128HighWord` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MakeUInt128`（方法）

```cpp
inline UInt128 MakeUInt128(UInt64 low, UInt64 high) noexcept
```

构造并返回 `MakeUInt128` 描述的新实例或结果。

- 参数 `low`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128IsNegative`（方法）

```cpp
inline bool Int128IsNegative(Int128 value) noexcept
```

执行 `Int128IsNegative` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MakeInt128FromUInt`（方法）

```cpp
inline Int128 MakeInt128FromUInt(UInt128 value) noexcept
```

构造并返回 `MakeInt128FromUInt` 描述的新实例或结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128ToUInt`（方法）

```cpp
inline UInt128 Int128ToUInt(Int128 value) noexcept
```

执行 `Int128ToUInt` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128Split`（方法）

```cpp
inline void Int128Split(UInt128 value, UInt64& low, UInt64& high) noexcept
```

去重后的"两个 64 位字"取法，方便所有门面函数写一份代码

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `low`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128Combine`（方法）

```cpp
inline UInt128 Int128Combine(UInt64 low, UInt64 high) noexcept
```

执行 `Int128Combine` 定义的操作；具体语义见实现。

- 参数 `low`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UInt128Zero`（方法）

```cpp
inline UInt128 UInt128Zero() noexcept
```

执行 `UInt128Zero` 定义的操作；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128Zero`（方法）

```cpp
inline Int128 Int128Zero() noexcept
```

执行 `Int128Zero` 定义的操作；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UInt128MaxValue`（方法）

```cpp
inline UInt128 UInt128MaxValue() noexcept
```

执行 `UInt128MaxValue` 定义的操作；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128MaxValue`（方法）

```cpp
inline Int128 Int128MaxValue() noexcept
```

执行 `Int128MaxValue` 定义的操作；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128MinValue`（方法）

```cpp
inline Int128 Int128MinValue() noexcept
```

执行 `Int128MinValue` 定义的操作；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToUInt128`（方法）

```cpp
inline UInt128 ToUInt128(Int128 value) noexcept
```

Int128 → UInt128（按位重解释，不改变位模式）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToInt128`（方法）

```cpp
inline Int128 ToInt128(UInt128 value) noexcept
```

UInt128 → Int128（按位重解释，不改变位模式）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsNegative`（方法）

```cpp
inline bool IsNegative(Int128 value) noexcept
```

判断 `IsNegative` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GetBit`（方法）

```cpp
inline bool GetBit(UInt128 value, SizeType index) noexcept
```

取第 index 位（0 是最低位；index >= 128 返回 false）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SetBit`（方法）

```cpp
inline void SetBit(UInt128& value, SizeType index) noexcept
```

置第 index 位（index >= 128 时忽略）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ShiftLeft`（方法）

```cpp
inline UInt128 ShiftLeft(UInt128 value, SizeType bits) noexcept
```

执行 `ShiftLeft` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShiftRight`（方法）

```cpp
inline UInt128 ShiftRight(UInt128 value, SizeType bits) noexcept
```

执行 `ShiftRight` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShiftRightArithmetic`（方法）

```cpp
inline Int128 ShiftRightArithmetic(Int128 value, SizeType bits) noexcept
```

执行 `ShiftRightArithmetic` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShiftLeft`（方法）

```cpp
inline Int128 ShiftLeft(Int128 value, SizeType bits) noexcept
```

执行 `ShiftLeft` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128FormatDecimal`（方法）

```cpp
inline SizeType Int128FormatDecimal(UInt128 value, char* buffer) noexcept
```

把十进制写进调用方缓冲区（**至少 40 字节**），返回长度；不分配。 手写而不是 snprintf("%019llu")：后者在 MSVC 上走格式化引擎， 比"除 10 取余"慢一个数量级，而这段代码在日志 / JSON 里是热路径。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `buffer`：目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToString`（方法）

```cpp
inline String ToString(UInt128 value)
```

无符号 128 位的十进制字符串

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TryFormat`（方法）

```cpp
inline bool TryFormat(UInt128 value, char* buffer, SizeType capacity, SizeType& written) noexcept
```

把十进制写进调用方缓冲区（不分配 String）。 容量不足时返回 false，`written` 给出**实际需要**的长度，便于调用方扩容重试。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 参数 `written`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToString`（方法）

```cpp
inline String ToString(Int128 value)
```

有符号 128 位的十进制字符串 负号直接写进缓冲区的第 0 字节，不再 `String("-") + ToString(...)`（那是两次分配）。 取负走无符号减法：`-(__int128)最小值` 在原生后端是有符号溢出（UB）。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TryFormat`（方法）

```cpp
inline bool TryFormat(Int128 value, char* buffer, SizeType capacity, SizeType& written) noexcept
```

尝试完成 `TryFormat` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 参数 `written`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ToHexString`（方法）

```cpp
inline String ToHexString(UInt128 value, SizeType minDigits = 1)
```

小写十六进制（不带 0x 前缀，最少 minDigits 位，最多 32 位）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `minDigits`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ToString`（方法）

```cpp
inline String ToString(UInt128 value, int radix)
```

任意 2 / 8 / 10 / 16 进制输出（小写，负号只在有符号版本出现）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `radix`：进制（2 到 36）。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `IsZero`（方法）

```cpp
inline bool IsZero(UInt128 value) noexcept
```

判断 `IsZero` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsZero`（方法）

```cpp
inline bool IsZero(Int128 value) noexcept
```

判断 `IsZero` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BitLength`（方法）

```cpp
inline SizeType BitLength(UInt128 value) noexcept
```

最高位的位置 + 1（0 表示值为 0）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CountLeadingZeros`（方法）

```cpp
inline SizeType CountLeadingZeros(UInt128 value) noexcept
```

前导零个数（值为 0 时返回 128，与 .NET 的 UInt128.LeadingZeroCount 一致）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CountTrailingZeros`（方法）

```cpp
inline SizeType CountTrailingZeros(UInt128 value) noexcept
```

尾随零个数（值为 0 时返回 128）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PopCount`（方法）

```cpp
inline SizeType PopCount(UInt128 value) noexcept
```

1 的个数

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RotateLeft`（方法）

```cpp
inline UInt128 RotateLeft(UInt128 value, SizeType bits) noexcept
```

执行 `RotateLeft` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RotateRight`（方法）

```cpp
inline UInt128 RotateRight(UInt128 value, SizeType bits) noexcept
```

执行 `RotateRight` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsPowerOfTwo`（方法）

```cpp
inline bool IsPowerOfTwo(UInt128 value) noexcept
```

判断 `IsPowerOfTwo` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsEven`（方法）

```cpp
inline bool IsEven(UInt128 value) noexcept
```

判断 `IsEven` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsEven`（方法）

```cpp
inline bool IsEven(Int128 value) noexcept
```

判断 `IsEven` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Min`（方法）

```cpp
inline UInt128 Min(UInt128 left, UInt128 right) noexcept
```

执行 `Min` 定义的操作；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Max`（方法）

```cpp
inline UInt128 Max(UInt128 left, UInt128 right) noexcept
```

执行 `Max` 定义的操作；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Clamp`（方法）

```cpp
inline UInt128 Clamp(UInt128 value, UInt128 minimum, UInt128 maximum) noexcept
```

执行 `Clamp` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `minimum`：其类型与用途由方法签名决定。
- 参数 `maximum`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Min`（方法）

```cpp
inline Int128 Min(Int128 left, Int128 right) noexcept
```

执行 `Min` 定义的操作；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Max`（方法）

```cpp
inline Int128 Max(Int128 left, Int128 right) noexcept
```

执行 `Max` 定义的操作；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Clamp`（方法）

```cpp
inline Int128 Clamp(Int128 value, Int128 minimum, Int128 maximum) noexcept
```

执行 `Clamp` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `minimum`：其类型与用途由方法签名决定。
- 参数 `maximum`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Abs`（方法）

```cpp
inline Int128 Abs(Int128 value) noexcept
```

绝对值。Int128MinValue() 取负仍是它自己（二补码回绕，.NET 此时抛 OverflowException；本库统一按 unchecked 处理）。 取负走**无符号减法**而不是 `-value`：原生后端的 `-(__int128)最小值` 是 有符号溢出，属于未定义行为，编译器有权把后面的比较优化成任意结果 （实测开了 -O2 之后 `Abs(MinValue) == MinValue` 就不成立了）。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DivRem`（方法）

```cpp
inline void DivRem(UInt128 dividend, UInt128 divisor, UInt128& quotient, UInt128& remainder)
```

商余一次算出。 两条后端**故意走不同实现**，因为各自最优： * 原生 __int128：`/` + `%` 会被编译器合并成一次 __udivmodti4（7.9 ms/40 万次）； 字级实现反而慢到 58 ms —— 128÷64 那条路只能移位 64 次，因为 x86-64 上 没有 C++ 能直接调用的 128÷64 intrinsic（divq 得靠编译器自己生成）。 * 可移植后端（MSVC）：有 `_udiv128` 一条指令，字级 Knuth 只要 2.1 ms。

- 参数 `dividend`：其类型与用途由方法签名决定。
- 参数 `divisor`：其类型与用途由方法签名决定。
- 参数 `quotient`：其类型与用途由方法签名决定。
- 参数 `remainder`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DivRem`（方法）

```cpp
inline void DivRem(Int128 dividend, Int128 divisor, Int128& quotient, Int128& remainder)
```

有符号版本：向零截断，余数符号跟随被除数。 取负一律走无符号减法，`Int128MinValue() / -1` 因此是回绕而不是 UB （.NET 此时抛 OverflowException）。

- 参数 `dividend`：其类型与用途由方法签名决定。
- 参数 `divisor`：其类型与用途由方法签名决定。
- 参数 `quotient`：其类型与用途由方法签名决定。
- 参数 `remainder`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128IsSpace`（方法）

```cpp
inline bool Int128IsSpace(CharT value) noexcept
```

注意这两个按 CharT 模板化：解析不该只认 char。Windows 上的宽字符 命令行（GetCommandLineW）、U16String 里的数字都需要直接可解析， 而数字与空白都是 ASCII，逐字符比较即可，不需要先转码。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Int128DigitValue`（方法）

```cpp
inline int Int128DigitValue(CharT value, bool hexadecimal) noexcept
```

执行 `Int128DigitValue` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `hexadecimal`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TryParse`（方法）

```cpp
inline bool TryParse(const CharT* text, UInt128& result) noexcept
```

解析无符号十进制 / 0x 十六进制；溢出或格式非法返回 false 溢出检测用"乘 10 之前先比上限"，不再格式化回去比对字符串—— 后者每个数字都要做一次 128 位除法，比解析本身还贵。 解析的底层版本：直接吃任意字符宽度的 C 字符串，不构造 String （解析热路径里省一次分配；宽字符输入也不需要先转码）

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TryParse`（方法）

```cpp
inline bool TryParse(const String& text, UInt128& result) noexcept
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TryParse`（方法）

```cpp
inline bool TryParse(const CharT* text, Int128& result) noexcept
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TryParse`（方法）

```cpp
inline bool TryParse(const String& text, Int128& result) noexcept
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ParseUInt128`（方法）

```cpp
inline UInt128 ParseUInt128(const String& text)
```

从输入构造或解析出 `ParseUInt128` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParseUInt128`（方法）

```cpp
inline UInt128 ParseUInt128(const CharT* text)
```

任意字符宽度的直接解析（不经过 String，也不转码）

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParseInt128`（方法）

```cpp
inline Int128 ParseInt128(const String& text)
```

从输入构造或解析出 `ParseInt128` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParseInt128`（方法）

```cpp
inline Int128 ParseInt128(const CharT* text)
```

从输入构造或解析出 `ParseInt128` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashOf`（方法）

```cpp
inline SizeType HashOf(UInt128 value) noexcept
```

两条后端都能用的哈希（splitmix64 混合两个 64 位字）。 哈希值要能塞进 size_t：32 位平台上取低 32 位即可。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashOf`（方法）

```cpp
inline SizeType HashOf(Int128 value) noexcept
```

执行 `HashOf` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `hash`（类型）

```cpp
struct hash<ASL::UInt128> {
```

类型 `hash`：职责与用法见下列公开成员。

#### `hash::operator`（方法）

```cpp
size_t operator()(const ASL::UInt128& value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `hash`（类型）

```cpp
struct hash<ASL::Int128> {
```

类型 `hash`：职责与用法见下列公开成员。

#### `hash::operator`（方法）

```cpp
size_t operator()(const ASL::Int128& value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Mathematics/IntegerExpansion.h

#### `IntegerExpansion`（类型）

```cpp
class IntegerExpansion final {
```

整数展开工具：把整数写成某种受限数字串，并可逆地还原。

- 说明：所有展开都是无状态静态函数，因而可以安全并发调用。 空表示（`IsEmpty()` 为真的列表）表示数值 0。
#### `IntegerExpansion::DefaultEgyptianLimit`（字段）

```cpp
static constexpr SizeType DefaultEgyptianLimit = 64
```

埃及分数贪心展开的默认步数上限。

#### `IntegerExpansion::IntegerExpansion`（方法）

```cpp
IntegerExpansion()
```

禁止实例化。

#### `IntegerExpansion::Zeckendorf`（方法）

```cpp
static Collections::List<UInt32> Zeckendorf(UInt64 value)
```

把正整数写成不相邻 Fibonacci 数之和的下标集合。

- 参数 `value`：待展开的非负整数。
- 返回：从大到小的 Fibonacci 下标（F_1 = 1, F_2 = 2, F_3 = 3, F_4 = 5 …）；0 返回空列表。
- 说明：下标从 1 开始，且 F_1 = 1、F_2 = 2（跳过重复的第二个 1）。 贪心正确性来自 F_{k+1} = F_k + F_{k-1}：任何「用 F_k 太贵」的余数 都严格小于 F_k，而两个相邻 F 之和又恰好等于下一个，因此贪心不会 产生相邻下标。唯一性由此保证。
#### `IntegerExpansion::TryZeckendorfValue`（方法）

```cpp
static bool TryZeckendorfValue(const Collections::List<UInt32>& indices, UInt64& value) noexcept
```

把 Zeckendorf 下标集合还原成整数。

- 参数 `indices`：从大到小的 Fibonacci 下标（F_1 = 1, F_2 = 2）。
- 返回：对应的整数；下标越界或给出相邻下标时返回 false 且 被清零。
- 说明：相邻下标在这里**拒绝**而不是「照算」：相邻组合不构成规范形式， 允许它会让同一个整数有两种表示，破坏 Zeckendorf 的唯一性。
#### `IntegerExpansion::TryFibonacci`（方法）

```cpp
static bool TryFibonacci(UInt32 index, UInt64& value) noexcept
```

第 index 个 Zeckendorf 权重（F_1 = 1, F_2 = 2）。

- 参数 `index`：下标，从 1 开始。
- 参数 `value`：输出：对应的 Fibonacci 数。
- 返回：下标有效且不溢出时返回 true。
#### `IntegerExpansion::EgyptianFractions`（方法）

```cpp
static Collections::List<UInt64> EgyptianFractions(UInt64 numerator, UInt64 denominator, SizeType limit = 0)
```

用贪心算法把 p/q 拆成互不相同的单位分数之和。

- 参数 `numerator`：分子，必须为正。
- 参数 `denominator`：分母，必须为正。
- 参数 `limit`：最多允许拆出多少项；取 0 时按 `DefaultEgyptianLimit`。
- 返回：从小到大排列的分母列表；参数非法或超限时返回空列表。
- 说明：每一步取 `ceil(q/p)` 作为下一个分母，这是 Fibonacci 证明过的贪心： 分裂后余下的分数 `< 1/(n·(n+1))`，故余数分子的「新分母」严格增大， 不会陷在同一个分母上。重复分母会被跳过（那样会破坏「互不相同」）。
#### `IntegerExpansion::TryEgyptianValue`（方法）

```cpp
static bool TryEgyptianValue(const Collections::List<UInt64>& denominators, UInt64& numerator, UInt64& denominator) noexcept
```

把单位分数分母列表还原成分数的分子与分母。

- 参数 `denominators`：互不相同的单位分数分母。
- 参数 `numerator`：输出：和的分子（已约分）。
- 参数 `denominator`：输出：和的分母（已约分）。
- 返回：还原成功返回 true；列表为空或分母为 0 / 重复 / 溢出时返回 false 且输出被清零。
- 说明：这里显式检查「分母互不相同」：埃及分数的定义要求如此， 而贪心输出恰好满足，所以往返必须逐位一致。
#### `IntegerExpansion::NonAdjacentForm`（方法）

```cpp
static Collections::List<Int32> NonAdjacentForm(UInt64 value)
```

把整数写成非相邻形式：±2^k 之和，且非零位互不相邻。

- 参数 `value`：非负整数。
- 返回：从低位到高位的数字串（−1 / 0 / +1）；0 返回空列表。
- 说明：标准做法：若当前最低位是 1 且余数的次低位也是 1，就把它写成 `+1·2^k + ...` 并让余数进位，于是每一位都变成 −1；否则直接取位。 结果里非零位一定不相邻，且非零位个数不超过普通二进制的一半加一。
#### `IntegerExpansion::TryNonAdjacentFormValue`（方法）

```cpp
static bool TryNonAdjacentFormValue(const Collections::List<Int32>& digits, UInt64& value) noexcept
```

把非相邻形式还原成整数。

- 参数 `digits`：从低位到高位的数字串（−1 / 0 / +1）。
- 参数 `value`：输出：还原的整数。
- 返回：成功返回 true；digit 越出 {−1, 0, 1}、出现相邻非零位或溢出时返回 false。
- 说明：相邻非零位被拒绝：那样同一个整数会有多种表示，NAF 的唯一性 （以及它省位数的结论）都建立在这个约束上。
#### `IntegerExpansion::NonAdjacentFormWeight`（方法）

```cpp
static SizeType NonAdjacentFormWeight( const Collections::List<Int32>& digits) noexcept
```

非零位数（NAF 的重量），用于衡量表示法的稀疏度。

- 参数 `digits`：NAF 数字串。
- 返回：非零位的个数。
#### `IntegerExpansion::BinaryWeight`（方法）

```cpp
static SizeType BinaryWeight(UInt64 value) noexcept
```

普通二进制表示里 1 的个数，供与 NAF 重量对比。

- 参数 `value`：非负整数。
- 返回：二进制 1 的个数。
#### `IntegerExpansion::FactorialBase`（方法）

```cpp
static Collections::List<UInt32> FactorialBase(UInt64 value)
```

把整数写成阶乘进制：第 i 位（从 0 起）的数字不超过 i + 1。

- 参数 `value`：待展开的非负整数。
- 返回：从低位到高位的数字串；0 返回空列表。
- 说明：权序列是 1!, 2!, 3! …（第 i 位的权是 (i+1)!），相邻权之比是 i+2， 因此第 i 位的数字落在 [0, i+1]。例如 4 = 2·2! 的第 1 位是 2， 3 = 1·1! + 1·2! 的第 0、1 位都是 1。把上界误写成 [0, i] 会让 4、9、10 这类数无法表示 —— 这正是 Lehmer 码必须用 [0, k] 的原因 （那里的位是从 1 数的）。
#### `IntegerExpansion::TryFactorialBaseValue`（方法）

```cpp
static bool TryFactorialBaseValue(const Collections::List<UInt32>& digits, UInt64& value) noexcept
```

把阶乘进制数字串还原成整数。

- 参数 `digits`：从低位到高位的数字串。
- 参数 `value`：输出：还原的整数。
- 返回：成功返回 true；第 i 位超过 i 或溢出时返回 false 且输出被清零。
#### `IntegerExpansion::BalancedTernary`（方法）

```cpp
static Collections::List<Int32> BalancedTernary(Int64 value)
```

把整数写成平衡三进制：数字取 −1 / 0 / +1，权为 3 的幂。

- 参数 `value`：任意有符号整数。
- 返回：从低位到高位的数字串；0 返回空列表。
- 说明：做法是反复「取模 3，把 2 记成 −1 并把商加一」： 这样每一步的余数都落到 {−1, 0, +1}，而权仍是 3 的幂。 平衡三进制的位数比二进制多约 58%，但它是**对称**的 —— 取负只需把每位取反，不需要补码那套特殊处理。
#### `IntegerExpansion::TryBalancedTernaryValue`（方法）

```cpp
static bool TryBalancedTernaryValue(const Collections::List<Int32>& digits, Int64& value) noexcept
```

把平衡三进制数字串还原成整数。

- 参数 `digits`：从低位到高位的数字串（−1 / 0 / +1）。
- 参数 `value`：输出：还原的整数。
- 返回：成功返回 true；数字越界或溢出时返回 false 且输出被清零。
## ASL/Mathematics/IntegerLattice.h

#### `IntegerMatrix`（类型）

```cpp
class IntegerMatrix final {
```

一个整数矩阵（行主序），元素为 BigInt。

- 说明：刻意不用 `Matrix<BigInt>`：那个类型带着浮点/整数两套消元的模板分派， 而标准形算法只需要「存、取、行列数」，自己定义反而更小更快。
#### `IntegerMatrix::IntegerMatrix`（方法）

```cpp
IntegerMatrix() noexcept
```

构造 0×0 空矩阵。

#### `IntegerMatrix::IntegerMatrix`（方法）

```cpp
IntegerMatrix(SizeType rows, SizeType columns)
```

构造 rows×columns 的全零矩阵。

- 参数 `rows`：行数。
- 参数 `columns`：列数。
#### `IntegerMatrix::Resize`（方法）

```cpp
void Resize(SizeType rows, SizeType columns)
```

重设尺寸并清零（覆盖原有内容）。

- 参数 `rows`：行数。
- 参数 `columns`：列数。
#### `IntegerMatrix::Rows`（方法）

```cpp
SizeType Rows() const noexcept
```

行数。

- 返回：行数。
#### `IntegerMatrix::Columns`（方法）

```cpp
SizeType Columns() const noexcept
```

列数。

- 返回：列数。
#### `IntegerMatrix::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素总数。

- 返回：行数 × 列数。
#### `IntegerMatrix::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空矩阵。

- 返回：任一维为 0 时返回 true。
#### `IntegerMatrix::At`（方法）

```cpp
const BigInt& At(SizeType row, SizeType column) const
```

读取元素。

- 参数 `row`：行号。
- 参数 `column`：列号。
- 返回：该位置元素的常量引用；越界返回一个静态零。
#### `IntegerMatrix::Set`（方法）

```cpp
void Set(SizeType row, SizeType column, const BigInt& value)
```

写入元素。

- 参数 `row`：行号。
- 参数 `column`：列号。
- 参数 `value`：新值；越界时静默忽略。
#### `IntegerMatrix::Zero`（方法）

```cpp
static const BigInt& Zero() noexcept
```

静态零：供 At 越界返回，避免每个调用点都造临时对象。

- 返回：值为 0 的 BigInt 引用。
#### `IntegerMatrix::Identity`（方法）

```cpp
static IntegerMatrix Identity(SizeType rows, SizeType columns)
```

生成 rows×columns 的单位阵（只对正方形是「单位」）。

- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 返回：主对角为 1、其余为 0 的矩阵。
#### `IntegerMatrix::IsZero`（方法）

```cpp
bool IsZero() const
```

是否为全零。

- 返回：所有元素都是 0 时返回 true。
#### `SmithResult`（类型）

```cpp
struct SmithResult final {
```

Smith 标准形的结果：S 与两个幺模因子。

#### `SmithResult::Diagonal`（字段）

```cpp
IntegerMatrix Diagonal
```

对角标准形 S（非对角元素全 0，对角满足 d_1 | d_2 | …）。

#### `SmithResult::Left`（字段）

```cpp
IntegerMatrix Left
```

左乘幺模矩阵 U，满足 U·A·V == S。

#### `SmithResult::Right`（字段）

```cpp
IntegerMatrix Right
```

右乘幺模矩阵 V，满足 U·A·V == S。

#### `SmithResult::Rank`（字段）

```cpp
SizeType Rank
```

秩（非零初等因子的个数）。

#### `SmithResult::Complete`（字段）

```cpp
bool Complete = true
```

消元是否正常收敛（防御性标志，正常输入恒为 true）。

#### `HermiteResult`（类型）

```cpp
struct HermiteResult final {
```

Hermite 标准形的结果：H 与左幺模因子。

#### `HermiteResult::Upper`（字段）

```cpp
IntegerMatrix Upper
```

上阶梯形 H（主元为正，主元上方严格小于主元）。

#### `HermiteResult::Transform`（字段）

```cpp
IntegerMatrix Transform
```

左乘幺模矩阵 U，满足 U·A == H。

#### `HermiteResult::PivotCount`（字段）

```cpp
SizeType PivotCount
```

主元个数（对整数矩阵而言等于秩）。

#### `HermiteResult::Complete`（字段）

```cpp
bool Complete = true
```

消元是否正常收敛（防御性标志，正常输入恒为 true）。

#### `LllResult`（类型）

```cpp
struct LllResult final {
```

LLL 归约的结果。

#### `LllResult::Basis`（字段）

```cpp
Collections::List<Collections::List<BigInt>> Basis
```

归约后的基（每行一个格向量）。

#### `LllResult::Norms`（字段）

```cpp
Collections::List<BigInt> Norms
```

归约后基向量的平方范数。

#### `LllResult::Swaps`（字段）

```cpp
SizeType Swaps
```

归约过程中执行的交换次数（衡量工作量与归约质量）。

#### `LllResult::Success`（字段）

```cpp
bool Success = true
```

输入是否为合法格基（各行等长且线性无关）。

- 说明：线性相关的输入不是格的基，GSO 会出现零正交向量，此时无法归约。这种情况下 `Basis` 留空并把本标志置为 false，而不是悄悄返回一份伪归约结果。
#### `IntegerLattice`（类型）

```cpp
class IntegerLattice final {
```

整数格算法：Smith / Hermite 标准形与 LLL 基归约。

- 说明：所有算法都是静态函数、无状态。数值全部走 `BigInt`，因此结果可被 「整数等式逐项成立」精确验证，不需要容差。
#### `IntegerLattice::DefaultDeltaNumerator`（字段）

```cpp
static constexpr Int64 DefaultDeltaNumerator = 3
```

LLL 的默认 Lovász 参数（分子/分母形式，避免浮点）。

- 说明：教科书用 δ = 3/4。这里用整数比 3:4 参与比较，比较式化为 `4·|b*_{k}|² ≥ (3 − 4·μ²)·|b*_{k−1}|²` 的等价整数形式。
#### `IntegerLattice::DefaultDeltaDenominator`（字段）

```cpp
static constexpr Int64 DefaultDeltaDenominator = 4
```

LLL 的默认 Lovász 参数分母。

#### `IntegerLattice::IntegerLattice`（方法）

```cpp
IntegerLattice()
```

禁止实例化。

#### `IntegerLattice::Abs`（方法）

```cpp
static BigInt Abs(const BigInt& value)
```

BigInt 的绝对值。

- 参数 `value`：输入。
- 返回：|value|。
#### `IntegerLattice::Gcd`（方法）

```cpp
static BigInt Gcd(BigInt left, BigInt right)
```

非负 BigInt 的最大公约数。

- 参数 `left`：非负整数。
- 参数 `right`：非负整数。
- 返回：gcd(left, right)；两者为 0 时返回 0。
#### `IntegerLattice::SquaredNorm`（方法）

```cpp
static BigInt SquaredNorm(const Collections::List<BigInt>& vector)
```

列向量（每行一个 BigInt），用于格向量的平方范数。

- 参数 `vector`：向量。
- 返回：Σ v_i²。
#### `IntegerLattice::Determinant`（方法）

```cpp
static BigInt Determinant(const IntegerMatrix& matrix)
```

精确计算整数方阵的行列式（Bareiss 无除法消元）。

- 参数 `matrix`：方阵；非方阵返回 0。
- 返回：行列式，精确整数。
- 说明：Bareiss 算法每一步都做**整除法**：`a_ij ← (a_ij·a_kk − a_ik·a_kj) / previous`， 其中 `previous` 是上一轮的主元。在整数环上这个除法必然整除，因此全程 不出现分数，也不会像分数消元那样让分子分母同时膨胀。这比 Leibniz 展开 的 O(n!) 好得多，也比浮点 LU 更可靠 —— 后者无法判定 `det == ±1`。
#### `IntegerLattice::SmithNormalForm`（方法）

```cpp
static SmithResult SmithNormalForm(const IntegerMatrix& input)
```

计算 Smith 标准形 S = U·A·V。

- 参数 `input`：输入整数矩阵。
- 返回：S、U、V 与秩；输入为空时返回空结果。
- 说明：算法是「反复用行/列初等变换把当前子矩阵的非零元压到 (k,k)，再用带余除法 把第 k 行第 k 列以外全部清成 0，若余数非零就换主元重来」。 每次操作都**同时**作用在 U（左）与 V（右）上，因此 U·A·V == S 恒成立； 测试就是拿这条等式当硬约束。
#### `IntegerLattice::HermiteNormalForm`（方法）

```cpp
static HermiteResult HermiteNormalForm(const IntegerMatrix& input)
```

计算 Hermite 标准形 H = U·A（列 Hermite 形则转置后调用）。

- 参数 `input`：输入整数矩阵。
- 返回：H、U 与主元个数；输入为空时返回空结果。
- 说明：行 Hermite 形：从左到右逐列造主元，主元为该列当前非零元的最大公约数 （用扩展欧几里得把 gcd 提到主元行），主元取正，主元上方元素归约到 `[0, 主元)` 区间。这三条合起来保证**同一个行格只有唯一一个 HNF**。
#### `IntegerLattice::Reduce`（方法）

```cpp
static LllResult Reduce(const Collections::List<Collections::List<BigInt>>& basis)
```

LLL 归约（整数实现，Lovász 参数 3/4）。

- 参数 `basis`：输入基，每行一个格向量；所有行必须等长。
- 返回：归约后的基、各向量平方范数与交换次数；输入非法时 `Success` 为 false。
- 说明：这是教科书式 LLL（显式 Gram–Schmidt），全程**不引入任何浮点**：正交化系数 与范数都写成「整数分子 + 正分母」的形式，尺寸归约与 Lovász 条件全部化归为 整数交叉相乘。因此结果可以用两条**整数命题**精确验证，不需要任何容差： 归约后的基与输入基生成同一个格（把输入基的每个向量用输出基整系数表出、 反之亦然），以及 Lovász 不等式逐项成立。 精确 GSO 的表示法：始终把第 i 个正交向量写成 `S_i / D_i`，其中 `S_i` 是整数向量、`D_i` 是正整数。消去第 j 个分量时 `S ← S·N_j − (D·⟨b_i,S_j⟩)·S_j`、`D ← D·N_j`，乘的是**当前 累积分母** D 而不是 S_j 自己的分母。漏掉这个因子会让第 3 个及以后向量的 b*_i 系统性算错 —— 而 |b*_k|² 与 |b*_{k−1}|² 一旦取自不同的累积分母， Lovász 比较就完全失去意义，归约会在错误的时机交换向量。 每轮都把前 k+1 个向量的 GSO 整体重算。这是本实现唯一「不优化」的地方， 但它保证分母口径绝对统一；一旦某次尺寸归约改动了向量，旧的 μ 与范数全部 作废，必须重算。
## ASL/Mathematics/Interpolation.h

#### `Power`（方法）

```cpp
inline T Power(const T& baseValue, SizeType exponent)
```

整数幂（重复平方，保持类型封闭，供法方程使用）。

- 参数 `baseValue`：底数。
- 参数 `exponent`：非负指数。
- 返回：base^exponent。
#### `RequireValid`（方法）

```cpp
inline void RequireValid(const Collections::List<T>& nodes, const Collections::List<T>& values, SizeType minimumPoints)
```

校验节点序列。

- 参数 `nodes`：横坐标。
- 参数 `values`：纵坐标。
- 参数 `minimumPoints`：最少节点数。
#### `FindSegment`（方法）

```cpp
inline SizeType FindSegment(const Collections::List<T>& nodes, T x) noexcept
```

二分查找 x 所在区间，返回左端点下标（夹到 [0, n-2]）。

- 参数 `nodes`：横坐标。
- 参数 `x`：查询点。
- 返回：区间左下标。
#### `Solve`（方法）

```cpp
inline bool Solve(std::vector<std::vector<T>>& matrix, std::vector<T>& right)
```

部分主元高斯消元（法方程求解）。

- 参数 `matrix`：系数矩阵（会被修改）。
- 参数 `right`：右端向量（会被改成解）。
- 返回：非奇异时 true。
#### `Interpolation`（类型）

```cpp
class Interpolation final {
```

插值算法门面。

#### `Interpolation::Linear`（方法）

```cpp
static T Linear(const Collections::List<T>& nodes, const Collections::List<T>& values, T x)
```

分段线性插值。

- 参数 `nodes`：严格递增的横坐标。
- 参数 `values`：纵坐标。
- 参数 `x`：查询点。
- 返回：插值结果；区间外按首/末段斜率线性外推。
#### `Interpolation::PolynomialLeastSquares`（方法）

```cpp
static Collections::List<T> PolynomialLeastSquares( const Collections::List<T>& nodes, const Collections::List<T>& values, SizeType degree)
```

最小二乘多项式拟合，返回升幂系数 a0 + a1·x + …。

- 参数 `nodes`：横坐标（不要求等距）。
- 参数 `values`：纵坐标。
- 参数 `degree`：多项式次数，必须小于样本数。
- 返回：系数列表。
#### `NewtonInterpolator`（类型）

```cpp
class NewtonInterpolator final {
```

Newton 差商多项式插值器。

#### `NewtonInterpolator::NewtonInterpolator`（方法）

```cpp
NewtonInterpolator()
```

构造空插值器。

#### `NewtonInterpolator::Fit`（方法）

```cpp
void Fit(const Collections::List<T>& nodes, const Collections::List<T>& values)
```

由节点构造差商表。

- 参数 `nodes`：横坐标。
- 参数 `values`：纵坐标。
#### `NewtonInterpolator::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已拟合时 true。
#### `NewtonInterpolator::PointCount`（方法）

```cpp
SizeType PointCount() const noexcept
```

节点数。

- 返回：节点数。
#### `NewtonInterpolator::Coefficients`（方法）

```cpp
const Collections::List<T>& Coefficients() const noexcept
```

差商系数（Newton 形式）。

- 返回：系数列表。
#### `NewtonInterpolator::Evaluate`（方法）

```cpp
T Evaluate(T x) const
```

按 Horner 形式的 Newton 多项式求值。

- 参数 `x`：查询点。
- 返回：插值结果。
#### `NaturalCubicSpline`（类型）

```cpp
class NaturalCubicSpline final {
```

自然三次样条插值器（端点二阶导为 0）。

#### `NaturalCubicSpline::NaturalCubicSpline`（方法）

```cpp
NaturalCubicSpline()
```

构造空样条。

#### `NaturalCubicSpline::Fit`（方法）

```cpp
void Fit(const Collections::List<T>& nodes, const Collections::List<T>& values)
```

用追赶法（Thomas 算法）解三对角方程求二阶导。

- 参数 `nodes`：横坐标。
- 参数 `values`：纵坐标。
#### `NaturalCubicSpline::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已拟合时 true。
#### `NaturalCubicSpline::KnotCount`（方法）

```cpp
SizeType KnotCount() const noexcept
```

节点数。

- 返回：节点数。
#### `NaturalCubicSpline::SecondDerivatives`（方法）

```cpp
const Collections::List<T>& SecondDerivatives() const noexcept
```

各节点二阶导（自然边界下首尾为 0）。

- 返回：二阶导列表。
#### `NaturalCubicSpline::Evaluate`（方法）

```cpp
T Evaluate(T x) const
```

求样条值；区间外按端点一阶导线性外推。

- 参数 `x`：查询点。
- 返回：插值结果。
## ASL/Mathematics/Interval.h

#### `IntervalBound`（类型）

```cpp
enum class IntervalBound : UInt8 {
```

区间端点的开闭性。

#### `Open`（枚举值）

```cpp
Open = 0
```

开端点（不含该值）。

#### `Closed`（枚举值）

```cpp
Closed = 1
```

闭端点（包含该值）。

#### `Interval`（类型）

```cpp
class Interval {
```

类型 `Interval`：职责与用法见下列公开成员。

#### `Interval::Interval`（方法）

```cpp
constexpr Interval() noexcept : lowerValue() , upperValue() , lowerBound(IntervalBound::Open) , upperBound(IntervalBound::Open) , empty(true)
```

构造空区间。

#### `Interval::Closed`（方法）

```cpp
static constexpr Interval Closed(T lower, T upper) noexcept
```

构造闭区间 [lower, upper]；lower > upper 时得到空区间。

- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：闭区间。
#### `Interval::Open`（方法）

```cpp
static constexpr Interval Open(T lower, T upper) noexcept
```

构造开区间 (lower, upper)；退化时得到空区间。

- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：开区间。
#### `Interval::ClosedOpen`（方法）

```cpp
static constexpr Interval ClosedOpen(T lower, T upper) noexcept
```

构造左闭右开区间 [lower, upper)（Boost.ICL 的默认口径）。

- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：半开区间。
#### `Interval::OpenClosed`（方法）

```cpp
static constexpr Interval OpenClosed(T lower, T upper) noexcept
```

构造左开右闭区间 (lower, upper]。

- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：半开区间。
#### `Interval::Degenerate`（方法）

```cpp
static constexpr Interval Degenerate(T value) noexcept
```

构造只含一个点的闭区间 [value, value]。

- 参数 `value`：点值。
- 返回：退化区间。
#### `Interval::Empty`（方法）

```cpp
static constexpr Interval Empty() noexcept
```

构造空区间。

- 返回：空区间。
#### `Interval::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

是否为空区间。

- 返回：为空时返回 true。
#### `Interval::Lower`（方法）

```cpp
constexpr T Lower() const noexcept
```

下界值。

- 返回：下界。
#### `Interval::Upper`（方法）

```cpp
constexpr T Upper() const noexcept
```

上界值。

- 返回：上界。
#### `Interval::IsLowerClosed`（方法）

```cpp
constexpr bool IsLowerClosed() const noexcept
```

下界是否为闭端点。

- 返回：闭端点时返回 true。
#### `Interval::IsUpperClosed`（方法）

```cpp
constexpr bool IsUpperClosed() const noexcept
```

上界是否为闭端点。

- 返回：闭端点时返回 true。
#### `Interval::IsDegenerate`（方法）

```cpp
constexpr bool IsDegenerate() const noexcept
```

是否只含一个点（闭端点且上下界相等）。

- 返回：是单点时返回 true。
#### `Interval::Contains`（方法）

```cpp
constexpr bool Contains(T value) const noexcept
```

判断 value 是否落在区间内（同时考虑端点开闭）。

- 参数 `value`：待判断值。
- 返回：包含时返回 true。
#### `Interval::Contains`（方法）

```cpp
constexpr bool Contains(const Interval& other) const noexcept
```

判断另一个区间是否完全被本区间包含（空区间视为任意区间的子集）。

- 参数 `other`：被判断区间。
- 返回：包含时返回 true。
#### `Interval::ContainsLowerEndpoint`（方法）

```cpp
constexpr bool ContainsLowerEndpoint(const Interval& other) const noexcept
```

比较两个区间的下界关系：本区间不晚于 other 的下界且包含其下界。

- 参数 `other`：被比较区间。
- 返回：满足时返回 true。
#### `Interval::ContainsUpperEndpoint`（方法）

```cpp
constexpr bool ContainsUpperEndpoint(const Interval& other) const noexcept
```

比较两个区间的上界关系：本区间不早于 other 的上界且包含其上界。

- 参数 `other`：被比较区间。
- 返回：满足时返回 true。
#### `Interval::Intersects`（方法）

```cpp
constexpr bool Intersects(const Interval& other) const noexcept
```

两个区间是否有公共点：下界最大值 < 上界最小值，或相等且两端都闭合。

- 参数 `other`：另一个区间。
- 返回：相交时返回 true。
#### `Interval::Intersection`（方法）

```cpp
constexpr Interval Intersection(const Interval& other) const noexcept
```

求交集；不相交时返回空区间。

- 参数 `other`：另一个区间。
- 返回：交集。
#### `Interval::Hull`（方法）

```cpp
constexpr Interval Hull(const Interval& other) const noexcept
```

求包含两个区间的最小区间（凸包）；空区间返回另一个区间。

- 参数 `other`：另一个区间。
- 返回：凸包。
#### `Interval::Width`（方法）

```cpp
constexpr T Width() const noexcept
```

区间宽度（空区间返回 0）。

- 返回：upper - lower。
#### `Interval::Midpoint`（方法）

```cpp
constexpr T Midpoint() const noexcept
```

区间中点（空区间返回默认值）。

- 返回：中点。
#### `Interval::Translate`（方法）

```cpp
constexpr Interval Translate(T offset) const noexcept
```

平移区间（闵可夫斯基加一个标量）。

- 参数 `offset`：偏移量。
- 返回：平移后的区间。
#### `Interval::operator`（方法）

```cpp
constexpr Interval operator+(const Interval& other) const noexcept
```

闵可夫斯基和：[a,b] + [c,d] = [a+c, b+d]（开闭性按「有开则开」）。

- 参数 `other`：另一个区间。
- 返回：和区间。
#### `Interval::operator`（方法）

```cpp
constexpr Interval operator-(const Interval& other) const noexcept
```

闵可夫斯基差：[a,b] - [c,d] = [a-d, b-c]。

- 参数 `other`：另一个区间。
- 返回：差区间。
#### `Interval::operator`（方法）

```cpp
constexpr bool operator==(const Interval& other) const noexcept
```

区间相等比较（两个空区间视为相等）。

- 参数 `other`：被比较区间。
- 返回：相等时返回 true。
#### `Interval::operator`（方法）

```cpp
constexpr bool operator!=(const Interval& other) const noexcept
```

区间不等比较。

- 参数 `other`：被比较区间。
- 返回：不等时返回 true。
## ASL/Mathematics/IntervalSet.h

#### `IntervalSet`（类型）

```cpp
class IntervalSet final {
```

半开区间集合 [Start, End)。

- 类型参数 `T`：端点类型。
#### `IntervalSet::Interval`（类型）

```cpp
struct Interval {
```

单个区间。

#### `IntervalSet::Interval::Start`（字段）

```cpp
T Start
```

下界（包含）。

#### `IntervalSet::Interval::End`（字段）

```cpp
T End
```

上界（不包含）。

#### `IntervalSet::IntervalSet`（方法）

```cpp
IntervalSet()
```

构造空集合。

#### `IntervalSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时 true。
#### `IntervalSet::IntervalCount`（方法）

```cpp
SizeType IntervalCount() const noexcept
```

规范区间个数。

- 返回：个数。
#### `IntervalSet::Intervals`（方法）

```cpp
const std::vector<Interval>& Intervals() const noexcept
```

规范区间序列（只读）。

- 返回：区间列表。
#### `IntervalSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空集合。

#### `IntervalSet::Add`（方法）

```cpp
void Add(T start, T end)
```

加入区间，自动合并重叠与相邻区间。

- 参数 `start`：下界（包含）。
- 参数 `end`：上界（不包含）。
#### `IntervalSet::Remove`（方法）

```cpp
void Remove(T start, T end)
```

移除区间，必要时把原区间切成两段。

- 参数 `start`：下界（包含）。
- 参数 `end`：上界（不包含）。
#### `IntervalSet::Contains`（方法）

```cpp
bool Contains(T value) const
```

点是否落在某个区间内。

- 参数 `value`：待查值。
- 返回：被覆盖时 true。
#### `IntervalSet::Contains`（方法）

```cpp
bool Contains(T start, T end) const
```

区间 [start, end) 是否被完整覆盖。

- 参数 `start`：下界。
- 参数 `end`：上界。
- 返回：完整覆盖时 true。
#### `IntervalSet::Overlaps`（方法）

```cpp
bool Overlaps(T start, T end) const
```

是否与 [start, end) 有交集。

- 参数 `start`：下界。
- 参数 `end`：上界。
- 返回：有交集时 true。
#### `IntervalSet::CoveredLength`（方法）

```cpp
T CoveredLength() const
```

所有区间的总长度（要求 T 为算术类型）。

- 返回：总长度。
#### `IntervalSet::Complement`（方法）

```cpp
IntervalSet Complement(T lower, T upper) const
```

取 [lower, upper) 内未被覆盖的部分。

- 参数 `lower`：补集下界。
- 参数 `upper`：补集上界。
- 返回：补集。
#### `IntervalSet::Union`（方法）

```cpp
static IntervalSet Union(const IntervalSet& first, const IntervalSet& second)
```

并集。

- 参数 `first`：集合 A。
- 参数 `second`：集合 B。
- 返回：并集。
#### `IntervalSet::Intersection`（方法）

```cpp
static IntervalSet Intersection(const IntervalSet& first, const IntervalSet& second)
```

交集。

- 参数 `first`：集合 A。
- 参数 `second`：集合 B。
- 返回：交集。
#### `IntervalSet::Difference`（方法）

```cpp
static IntervalSet Difference(const IntervalSet& first, const IntervalSet& second)
```

差集 first - second。

- 参数 `first`：被减集合。
- 参数 `second`：要移除的集合。
- 返回：差集。
## ASL/Mathematics/KahanSum.h

#### `KahanSum`（类型）

```cpp
class KahanSum final {
```

补偿求和：抵消浮点累加的舍入误差。

- 说明：Kahan 的经典形式在"加数大于累加和"时会丢补偿项， Neumaier 变体同时比较两者大小，因此对正负混合、量级悬殊的数据也稳定。
#### `KahanSum::KahanSum`（方法）

```cpp
KahanSum()
```

静态类，禁止实例化。

#### `KahanSum::Sum`（方法）

```cpp
static double Sum(const double* values, SizeType count) noexcept
```

对数组求和（高精度）。

- 参数 `values`：数据。
- 参数 `count`：元素个数。
- 返回：补偿后的和。
#### `KahanSum::Mean`（方法）

```cpp
static double Mean(const double* values, SizeType count) noexcept
```

对数组求均值（高精度）。

- 参数 `values`：数据。
- 参数 `count`：元素个数。
- 返回：均值；空数组返回 0。
#### `KahanSum::SumSquares`（方法）

```cpp
static double SumSquares(const double* values, SizeType count) noexcept
```

对数组求平方和（高精度）。

- 参数 `values`：数据。
- 参数 `count`：元素个数。
- 返回：平方和。
#### `KahanSum::NaiveSum`（方法）

```cpp
static double NaiveSum(const double* values, SizeType count) noexcept
```

朴素求和（作为对照）。

- 参数 `values`：数据。
- 参数 `count`：元素个数。
- 返回：直接累加结果。
## ASL/Mathematics/KalmanFilter.h

#### `AllFinite`（方法）

```cpp
inline bool AllFinite(const Matrix<T>& matrix) noexcept
```

判断矩阵所有元素是否都是有限值（拒绝 NaN 与正负无穷进入递推）。

- 参数 `matrix`：待检查矩阵。
- 返回：全部有限返回 true，空矩阵也返回 true。
#### `IsSymmetric`（方法）

```cpp
inline bool IsSymmetric(const Matrix<T>& matrix, T relativeTolerance) noexcept
```

按相对容差判断方阵是否对称。

- 参数 `matrix`：待检查方阵。
- 参数 `relativeTolerance`：相对容差；实际阈值是它乘以 max(1, 最大元素绝对值)。
- 返回：对称（在容差内）返回 true；非方阵返回 false。
- 说明：容差带 1 的下限，是为了让量级极小（例如 Q = 1e-12）的矩阵不会因为 绝对误差判据过严而被拒绝；对称性仅是模型合法性的必要条件， 这里不做精度承诺。
#### `Symmetrize`（方法）

```cpp
inline void Symmetrize(Matrix<T>& matrix) noexcept
```

就地对称化：上下三角取平均。

- 参数 `matrix`：待对称化的方阵。
- 说明：只用于数学上必然对称的结果（Joseph 形式、F·P·Fᵀ + Q）。舍入误差 造成的不对称在量级上与元素自身相当，取平均不会改变有效数字， 却能让后续的对称求逆看到真正的对称输入。
#### `TryInvertSymmetric`（方法）

```cpp
inline bool TryInvertSymmetric(const Matrix<T>& matrix, Matrix<T>& inverse)
```

按自身尺度归一化后求对称方阵的逆（相对奇异判据）。

- 参数 `matrix`：对称方阵（通常为新息协方差 S）。
- 参数 `inverse`：输出：逆矩阵；失败时不改写。
- 返回：可逆返回 true；奇异、非方阵、含非有限值返回 false。
- 说明：Matrix::TryInverse 的奇异判据是 eps·max(1, maxAbs)·n 的绝对下限， 会把"整体量级很小但良态"的矩阵误判为奇异。先除以 maxAbs 把判据 换成相对量，再按同样的因子还原结果的倒数，语义不变而鲁棒性更好。 求逆本身仍是部分主元高斯-约当消元（Matrix::TryInverse），不引入 新的算法路径。
#### `KalmanModel`（类型）

```cpp
struct KalmanModel final {
```

线性高斯状态空间模型：F、H、Q、R，可选初始协方差 P0 与控制输入 B。

- 类型参数 `T`：标量类型，须满足 FloatingScalar。
- 说明：聚合体，直接按成员名初始化： `KalmanModel<Float64> model{ .Transition = F, .Observation = H, .ProcessNoise = Q, .MeasurementNoise = R };` 维度约定：状态向量 x 为 n×1，观测向量 z 为 m×1，控制向量 u 为 k×1。 合法性只在 IsValid() 里集中判定；非法模型的所有尺寸访问器返回 0， 由滤波器的构造把它变成"无效滤波器"（StateSize()==0，Predict 返回 false）。
#### `KalmanModel::Transition`（字段）

```cpp
Matrix<T> Transition
```

状态转移矩阵 F（n×n）。

#### `KalmanModel::Observation`（字段）

```cpp
Matrix<T> Observation
```

观测矩阵 H（m×n）：z = H·x + 观测噪声。

#### `KalmanModel::ProcessNoise`（字段）

```cpp
Matrix<T> ProcessNoise
```

过程噪声协方差 Q（n×n，半正定）。

#### `KalmanModel::MeasurementNoise`（字段）

```cpp
Matrix<T> MeasurementNoise
```

观测噪声协方差 R（m×m，半正定；全零表示"无噪声观测"）。

#### `KalmanModel::InitialCovariance`（字段）

```cpp
Matrix<T> InitialCovariance
```

初始状态协方差 P0（n×n，可空；空表示单位阵）。

#### `KalmanModel::Control`（字段）

```cpp
Matrix<T> Control
```

控制输入矩阵 B（n×k，可空；空表示本模型没有控制输入）。

#### `KalmanModel::StateSize`（方法）

```cpp
SizeType StateSize() const noexcept
```

状态维数 n；模型非法或 F 非方阵时返回 0。

- 返回：状态向量长度。
#### `KalmanModel::ObservationSize`（方法）

```cpp
SizeType ObservationSize() const noexcept
```

观测维数 m；模型非法时返回 0。

- 返回：观测向量长度。
#### `KalmanModel::ControlSize`（方法）

```cpp
SizeType ControlSize() const noexcept
```

控制输入维数 k；模型非法或没有配置 B 时返回 0。

- 返回：控制向量长度。
#### `KalmanModel::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

模型是否可用于递推：方阵/形状匹配、元素有限、Q/R/P0 对称。

- 返回：合法返回 true。
- 说明：判定项（任一不满足即非法）： F 为 n×n 且 n ≥ 1；H 为 m×n 且 m ≥ 1；Q 为 n×n；R 为 m×m； P0 为空或 n×n；B 为空或 n×k（k ≥ 1）；上述矩阵元素全部有限； Q、R、P0 在 1e-6 相对容差内对称。 这里不检查半正定性：数值上"接近半正定"的输入只会在预测步放大， 由运行期的有限性检查兜底，构造期强行判定反而会拒绝合法的工程输入。
#### `CovarianceUpdateForm`（类型）

```cpp
enum class CovarianceUpdateForm : UInt8 {
```

协方差更新形式。

#### `Joseph`（枚举值）

```cpp
Joseph = 0
```

Joseph 形式 (I−KH)·P·(I−KH)ᵀ + K·R·Kᵀ，数值稳定，默认。

#### `Naive`（枚举值）

```cpp
Naive = 1
```

教科书形式 (I−KH)·P，仅用于对照与复现问题，R 接近奇异时会失去正定性。

#### `UpdateStatus`（类型）

```cpp
enum class UpdateStatus : UInt8 {
```

一次更新调用的结果分类。

#### `Updated`（枚举值）

```cpp
Updated = 0
```

观测已融合，状态与协方差已更新。

#### `NoMeasurement`（枚举值）

```cpp
NoMeasurement = 1
```

本步没有观测（传入 0×0 空矩阵），状态保持不变。

#### `SingularInnovation`（枚举值）

```cpp
SingularInnovation = 2
```

新息协方差 S 不可逆，状态与协方差保持不变（不抛异常）。

#### `InvalidInput`（枚举值）

```cpp
InvalidInput = 3
```

滤波器无效、观测维数不符或含非有限值，状态保持不变。

#### `KalmanUpdate`（类型）

```cpp
struct KalmanUpdate final {
```

一次 Update 的完整结果：状态分类、新息、新息协方差、增益与 χ² 统计量。

- 类型参数 `T`：标量类型，须满足 FloatingScalar。
#### `KalmanUpdate::Status`（字段）

```cpp
UpdateStatus Status = UpdateStatus::InvalidInput
```

结果分类；只有 Updated 表示状态被改写。

#### `KalmanUpdate::Innovation`（字段）

```cpp
Matrix<T> Innovation
```

新息 y = z − h(x)（m×1）；NoMeasurement 与 InvalidInput 时为空。

#### `KalmanUpdate::InnovationCovariance`（字段）

```cpp
Matrix<T> InnovationCovariance
```

新息协方差 S = H·P·Hᵀ + R（m×m）；NoMeasurement 与 InvalidInput 时为空。

#### `KalmanUpdate::Gain`（字段）

```cpp
Matrix<T> Gain
```

卡尔曼增益 K = P·Hᵀ·S⁻¹（n×m）；仅在 Updated 与 SingularInnovation 之外为空。

#### `KalmanUpdate::Zero`（方法）

```cpp
T NormalizedInnovationSquared = ScalarTraits<T>::Zero()
```

归一化新息平方 yᵀ·S⁻¹·y（自由度为 m 的 χ² 门限统计量）；未融合时为 0。

#### `KalmanUpdate::Form`（字段）

```cpp
CovarianceUpdateForm Form = CovarianceUpdateForm::Joseph
```

本次调用实际使用的协方差更新形式。

#### `KalmanUpdate::Succeeded`（方法）

```cpp
bool Succeeded() const noexcept
```

本次更新是否成功融合了观测。

- 返回：Status 为 Updated 时返回 true。
#### `ApplyMeasurementUpdate`（方法）

```cpp
bool ApplyMeasurementUpdate(Matrix<T>& state, Matrix<T>& covariance, const Matrix<T>& observationMatrix, const Matrix<T>& measurementNoise, const Matrix<T>& innovation, CovarianceUpdateForm form, KalmanUpdate<T>& report)
```

用已算好的新息完成卡尔曼校正：S = H·P·Hᵀ + R，K = P·Hᵀ·S⁻¹， x⁺ = x + K·y，P⁺ 按所选形式更新。

- 参数 `state`：先验状态（n×1），成功时就地改写为后验。
- 参数 `covariance`：先验协方差（n×n），成功时就地改写为后验。
- 参数 `observationMatrix`：观测矩阵 H（m×n）；EKF 传入线性化后的 Jacobian。
- 参数 `measurementNoise`：观测噪声 R（m×m）。
- 参数 `innovation`：新息 y = z − h(x)（m×1）；线性情形为 z − H·x。
- 参数 `form`：协方差更新形式。
- 参数 `report`：输出：本次校正的分类与中间量。
- 返回：融合成功返回 true；形状不符、S 奇异或结果非有限返回 false 且不改写 state / covariance。
- 说明：所有写入都发生在求逆成功之后，因此失败路径对调用方完全无副作用 （这正是"奇异 S 不得产生垃圾状态"的落地方式）。Joseph 形式的结果 做一次对称化；Naive 形式原样保留，以便差异可观测。
#### `KalmanFilter`（类型）

```cpp
class KalmanFilter final {
```

线性高斯卡尔曼滤波器：Predict 做时间更新，Update 做观测更新。

- 类型参数 `T`：标量类型，须满足 FloatingScalar。
- 说明：生命期语义：构造时固定 n、m 与初始状态/协方差；Reset() 把状态拨回 构造值并清空计数与上次结果。模型非法或初值形状不符时构造出的是 "无效滤波器"：StateSize()/ObservationSize() 为 0，Predict() 返回 false， Update() 返回 UpdateStatus::InvalidInput，不抛异常。
#### `KalmanFilter::KalmanFilter`（方法）

```cpp
KalmanFilter() noexcept
```

构造无效滤波器（尺寸 0）；所有操作安全返回失败。

#### `KalmanFilter::KalmanFilter`（方法）

```cpp
explicit KalmanFilter(const KalmanModel<T>& model)
```

用模型构造滤波器，初值为零向量，P0 取模型的 InitialCovariance（缺省单位阵）。

- 参数 `model`：线性高斯模型。
#### `KalmanFilter::KalmanFilter`（方法）

```cpp
KalmanFilter(const KalmanModel<T>& model, const Matrix<T>& initialState)
```

用模型与指定初值构造滤波器。

- 参数 `model`：线性高斯模型。
- 参数 `initialState`：初值 x0（n×1）；空矩阵表示零向量。
#### `KalmanFilter::KalmanFilter`（方法）

```cpp
KalmanFilter(const KalmanModel<T>& model, const Matrix<T>& initialState, const Matrix<T>& initialCovariance)
```

用模型、初值与显式初始协方差构造滤波器（覆盖模型里的 P0）。

- 参数 `model`：线性高斯模型。
- 参数 `initialState`：初值 x0（n×1）；空矩阵表示零向量。
- 参数 `initialCovariance`：初始协方差（n×n）；空矩阵表示取模型的 P0，再缺省为单位阵。
#### `KalmanFilter::Predict`（方法）

```cpp
bool Predict()
```

时间更新（无控制输入，等价于把 u 视为零向量）：x = F·x，P = F·P·Fᵀ + Q。

- 返回：成功返回 true；无效滤波器或结果非有限返回 false，状态保持不变。
#### `KalmanFilter::Predict`（方法）

```cpp
bool Predict(const Matrix<T>& control)
```

带控制输入的时间更新：x = F·x + B·u，P = F·P·Fᵀ + Q。

- 参数 `control`：控制向量 u（k×1），k 必须等于模型 Control 的列数。
- 返回：成功返回 true；未配置 B、维数不符、含非有限值或无效滤波器返回 false 且状态不变。
#### `KalmanFilter::Update`（方法）

```cpp
KalmanUpdate<T> Update(const Matrix<T>& measurement)
```

观测更新：融合一个观测量，失败时状态与协方差保持原值。

- 参数 `measurement`：观测向量 z（m×1）；传入 0×0 空矩阵表示本步没有观测。
- 返回：本次更新的分类、新息、新息协方差、增益与 χ² 统计量。
- 说明：新息 y = z − H·x，S = H·P·Hᵀ + R，K = P·Hᵀ·S⁻¹，x⁺ = x + K·y； 协方差按 UpdateForm() 指定的形式更新（默认 Joseph）。S 不可逆时 返回 SingularInnovation 且状态不变，绝不抛异常。
#### `KalmanFilter::Reset`（方法）

```cpp
void Reset() noexcept
```

把状态与协方差拨回构造时的值，并清空上次更新结果与全部计数器。

#### `KalmanFilter::SetUpdateForm`（方法）

```cpp
void SetUpdateForm(CovarianceUpdateForm form) noexcept
```

设置协方差更新形式（默认 Joseph；Naive 仅建议用于对照实验）。

- 参数 `form`：更新形式。
#### `KalmanFilter::UpdateForm`（方法）

```cpp
CovarianceUpdateForm UpdateForm() const noexcept
```

当前协方差更新形式。

- 返回：更新形式枚举值。
#### `KalmanFilter::PredictedMeasurement`（方法）

```cpp
Matrix<T> PredictedMeasurement() const
```

按当前状态计算的观测预测 H·x（m×1）；无效滤波器返回空矩阵。

- 返回：观测空间中的预测值。
#### `KalmanFilter::State`（方法）

```cpp
const Matrix<T>& State() const noexcept
```

当前状态估计 x（n×1）；无效滤波器返回空矩阵。

- 返回：状态向量引用。
#### `KalmanFilter::Covariance`（方法）

```cpp
const Matrix<T>& Covariance() const noexcept
```

当前状态协方差 P（n×n）；无效滤波器返回空矩阵。

- 返回：协方差矩阵引用。
#### `KalmanFilter::Innovation`（方法）

```cpp
const Matrix<T>& Innovation() const noexcept
```

最近一次更新的新息 y（m×1）；从未更新或本步无观测时为空。

- 返回：新息引用。
#### `KalmanFilter::InnovationCovariance`（方法）

```cpp
const Matrix<T>& InnovationCovariance() const noexcept
```

最近一次更新的新息协方差 S（m×m）；从未更新或本步无观测时为空。

- 返回：新息协方差引用。
#### `KalmanFilter::Gain`（方法）

```cpp
const Matrix<T>& Gain() const noexcept
```

最近一次成功更新的卡尔曼增益 K（n×m）；未融合时为空。

- 返回：增益矩阵引用。
#### `KalmanFilter::LastUpdate`（方法）

```cpp
const KalmanUpdate<T>& LastUpdate() const noexcept
```

最近一次更新的完整结果。

- 返回：结果结构体引用。
#### `KalmanFilter::StateSize`（方法）

```cpp
SizeType StateSize() const noexcept
```

状态维数 n；无效滤波器返回 0。

- 返回：状态向量长度。
#### `KalmanFilter::ObservationSize`（方法）

```cpp
SizeType ObservationSize() const noexcept
```

观测维数 m；无效滤波器返回 0。

- 返回：观测向量长度。
#### `KalmanFilter::ControlSize`（方法）

```cpp
SizeType ControlSize() const noexcept
```

控制输入维数 k；无效滤波器或未配置 B 时返回 0。

- 返回：控制向量长度。
#### `KalmanFilter::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

滤波器是否可用于递推（模型合法且初值形状正确）。

- 返回：可用返回 true。
#### `KalmanFilter::PredictCount`（方法）

```cpp
SizeType PredictCount() const noexcept
```

累计成功预测步数。

- 返回：Predict 返回 true 的次数（Reset 清零）。
#### `KalmanFilter::UpdateCount`（方法）

```cpp
SizeType UpdateCount() const noexcept
```

累计成功融合的观测数。

- 返回：Update 返回 Updated 的次数（Reset 清零）。
#### `KalmanFilter::SkipCount`（方法）

```cpp
SizeType SkipCount() const noexcept
```

累计"本步无观测"的跳过次数。

- 返回：Update 返回 NoMeasurement 的次数（Reset 清零）。
#### `KalmanFilter::SingularCount`（方法）

```cpp
SizeType SingularCount() const noexcept
```

累计因新息协方差奇异而拒绝的次数。

- 返回：Update 返回 SingularInnovation 的次数（Reset 清零）。
#### `ExtendedKalmanFilter`（类型）

```cpp
class ExtendedKalmanFilter final {
```

一阶扩展卡尔曼滤波器：复用 KalmanModel 的维数/噪声/控制，但状态转移 与观测映射由调用方提供的非线性函数给出，每步在当前估计处线性化。

- 类型参数 `T`：标量类型，须满足 FloatingScalar。
- 说明：模型里的 F 与 H 只用来确定 n 与 m，数值不参与计算（Jacobian 由回调在 每次线性化点重新给出）；Q、R、B 与线性滤波器语义相同。 预测：x⁻ = f(x, u)，P⁻ = F(x, u)·P·F(x, u)ᵀ + Q，其中 F 是 ∂f/∂x。 校正：H = ∂h/∂x 在当前先验（未调用 Predict 时为当前估计）处取值， y = z − h(x)，其余与线性滤波器完全相同（默认 Joseph 形式）。 回调必须返回约定形状，且不得抛出异常——本类不捕获回调抛出的任何异常， 让调用方的错误直接暴露；形状不符则按 InvalidInput / false 处理。
#### `ExtendedKalmanFilter::StateFunction`（别名）

```cpp
using StateFunction = std::function<Matrix<T>(const Matrix<T>&, const Matrix<T>&)>
```

状态转移函数 f(x, u)：输入状态 n×1 与控制 k×1（无控制时为空矩阵），返回 n×1。

#### `ExtendedKalmanFilter::MeasurementFunction`（别名）

```cpp
using MeasurementFunction = std::function<Matrix<T>(const Matrix<T>&)>
```

观测函数 h(x)：输入状态 n×1，返回 m×1。

#### `ExtendedKalmanFilter::StateJacobianFunction`（别名）

```cpp
using StateJacobianFunction = std::function<Matrix<T>(const Matrix<T>&, const Matrix<T>&)>
```

状态转移 Jacobian ∂f/∂x：输入同 StateFunction，返回 n×n。

#### `ExtendedKalmanFilter::MeasurementJacobianFunction`（别名）

```cpp
using MeasurementJacobianFunction = std::function<Matrix<T>(const Matrix<T>&)>
```

观测 Jacobian ∂h/∂x：输入状态 n×1，返回 m×n。

#### `ExtendedKalmanFilter::ExtendedKalmanFilter`（方法）

```cpp
ExtendedKalmanFilter() noexcept
```

构造无效滤波器（尺寸 0）；所有操作安全返回失败。

#### `ExtendedKalmanFilter::ExtendedKalmanFilter`（方法）

```cpp
ExtendedKalmanFilter(const KalmanModel<T>& model, const Matrix<T>& initialState, StateFunction transition, MeasurementFunction measurement, StateJacobianFunction transitionJacobian, MeasurementJacobianFunction measurementJacobian)
```

用模型、初值与四个回调构造扩展卡尔曼滤波器。

- 参数 `model`：模型（只用维数、Q、R、B；F 与 H 的数值不参与计算）。
- 参数 `initialState`：初值 x0（n×1），必须显式给出。
- 参数 `transition`：状态转移函数 f(x, u)。
- 参数 `measurement`：观测函数 h(x)。
- 参数 `transitionJacobian`：状态转移 Jacobian ∂f/∂x。
- 参数 `measurementJacobian`：观测 Jacobian ∂h/∂x。
#### `ExtendedKalmanFilter::ExtendedKalmanFilter`（方法）

```cpp
ExtendedKalmanFilter(const KalmanModel<T>& model, const Matrix<T>& initialState, const Matrix<T>& initialCovariance, StateFunction transition, MeasurementFunction measurement, StateJacobianFunction transitionJacobian, MeasurementJacobianFunction measurementJacobian)
```

用模型、初值、显式初始协方差与四个回调构造扩展卡尔曼滤波器。

- 参数 `model`：模型（只用维数、Q、R、B）。
- 参数 `initialState`：初值 x0（n×1），必须显式给出。
- 参数 `initialCovariance`：初始协方差（n×n）；空矩阵表示取模型的 P0，再缺省为单位阵。
- 参数 `transition`：状态转移函数 f(x, u)。
- 参数 `measurement`：观测函数 h(x)。
- 参数 `transitionJacobian`：状态转移 Jacobian ∂f/∂x。
- 参数 `measurementJacobian`：观测 Jacobian ∂h/∂x。
#### `ExtendedKalmanFilter::Predict`（方法）

```cpp
bool Predict()
```

时间更新（无控制输入，u 传空矩阵）：x = f(x)，P = F·P·Fᵀ + Q。

- 返回：成功返回 true；无效滤波器、回调形状不符或结果非有限返回 false，状态保持不变。
#### `ExtendedKalmanFilter::Predict`（方法）

```cpp
bool Predict(const Matrix<T>& control)
```

带控制输入的时间更新：x = f(x, u)，P = F·P·Fᵀ + Q。

- 参数 `control`：控制向量 u（k×1）；空矩阵表示无控制输入。
- 返回：成功返回 true；未配置 B 却给了非空控制、维数不符、回调越界或结果非有限返回 false。
#### `ExtendedKalmanFilter::Update`（方法）

```cpp
KalmanUpdate<T> Update(const Matrix<T>& measurement)
```

观测更新：在当前估计处线性化观测函数并融合一个观测量。

- 参数 `measurement`：观测向量 z（m×1）；传入 0×0 空矩阵表示本步没有观测。
- 返回：本次更新的分类、新息、新息协方差、增益与 χ² 统计量。
- 说明：新息用非线性预测 h(x) 而非 H·x 计算：y = z − h(x)； S = H·P·Hᵀ + R，K = P·Hᵀ·S⁻¹，x⁺ = x + K·y，P⁺ 按 UpdateForm()。 若连续两次 Update 之间没有 Predict，则在当前后验处重新线性化—— 这是一阶 EKF 的标准做法，不做迭代重线性化（IEKF）。
#### `ExtendedKalmanFilter::Reset`（方法）

```cpp
void Reset() noexcept
```

把状态与协方差拨回构造时的值，并清空上次更新结果与全部计数器。

#### `ExtendedKalmanFilter::SetUpdateForm`（方法）

```cpp
void SetUpdateForm(CovarianceUpdateForm form) noexcept
```

设置协方差更新形式（默认 Joseph）。

- 参数 `form`：更新形式。
#### `ExtendedKalmanFilter::UpdateForm`（方法）

```cpp
CovarianceUpdateForm UpdateForm() const noexcept
```

当前协方差更新形式。

- 返回：更新形式枚举值。
#### `ExtendedKalmanFilter::PredictedMeasurement`（方法）

```cpp
Matrix<T> PredictedMeasurement() const
```

按当前状态调用观测函数得到的预测 h(x)（m×1）；无效滤波器返回空矩阵。

- 返回：观测空间中的预测值。
#### `ExtendedKalmanFilter::State`（方法）

```cpp
const Matrix<T>& State() const noexcept
```

当前状态估计 x（n×1）；无效滤波器返回空矩阵。

- 返回：状态向量引用。
#### `ExtendedKalmanFilter::Covariance`（方法）

```cpp
const Matrix<T>& Covariance() const noexcept
```

当前状态协方差 P（n×n）；无效滤波器返回空矩阵。

- 返回：协方差矩阵引用。
#### `ExtendedKalmanFilter::Innovation`（方法）

```cpp
const Matrix<T>& Innovation() const noexcept
```

最近一次更新的新息 y = z − h(x)（m×1）；未融合时为空。

- 返回：新息引用。
#### `ExtendedKalmanFilter::InnovationCovariance`（方法）

```cpp
const Matrix<T>& InnovationCovariance() const noexcept
```

最近一次更新的新息协方差 S（m×m）；未融合时为空。

- 返回：新息协方差引用。
#### `ExtendedKalmanFilter::Gain`（方法）

```cpp
const Matrix<T>& Gain() const noexcept
```

最近一次成功更新的卡尔曼增益 K（n×m）；未融合时为空。

- 返回：增益矩阵引用。
#### `ExtendedKalmanFilter::LastUpdate`（方法）

```cpp
const KalmanUpdate<T>& LastUpdate() const noexcept
```

最近一次更新的完整结果。

- 返回：结果结构体引用。
#### `ExtendedKalmanFilter::StateSize`（方法）

```cpp
SizeType StateSize() const noexcept
```

状态维数 n；无效滤波器返回 0。

- 返回：状态向量长度。
#### `ExtendedKalmanFilter::ObservationSize`（方法）

```cpp
SizeType ObservationSize() const noexcept
```

观测维数 m；无效滤波器返回 0。

- 返回：观测向量长度。
#### `ExtendedKalmanFilter::ControlSize`（方法）

```cpp
SizeType ControlSize() const noexcept
```

控制输入维数 k；无效滤波器或未配置 B 时返回 0。

- 返回：控制向量长度。
#### `ExtendedKalmanFilter::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

滤波器是否可用于递推（模型合法、初值形状正确、四个回调齐全）。

- 返回：可用返回 true。
#### `ExtendedKalmanFilter::UpdateCount`（方法）

```cpp
SizeType UpdateCount() const noexcept
```

累计成功融合的观测数。

- 返回：Update 返回 Updated 的次数（Reset 清零）。
#### `ExtendedKalmanFilter::SkipCount`（方法）

```cpp
SizeType SkipCount() const noexcept
```

累计"本步无观测"的跳过次数。

- 返回：Update 返回 NoMeasurement 的次数（Reset 清零）。
#### `ExtendedKalmanFilter::SingularCount`（方法）

```cpp
SizeType SingularCount() const noexcept
```

累计因新息协方差奇异而拒绝的次数。

- 返回：Update 返回 SingularInnovation 的次数（Reset 清零）。
## ASL/Mathematics/Kriging.h

#### `KrigingSample`（类型）

```cpp
struct KrigingSample final {
```

二维空间样本点：平面坐标 (X, Y) 与观测值 Value。

- 说明：坐标系没有规定单位与原点：只要距离与 VariogramParameters::Range 用同一 个长度单位即可（米、经纬度差、像素都行）。之所以不复用 GeoSpatial.h 的 `GeoPoint`：那是经纬度（度）语义的点，自带「纬度 ±90、经度 ±180」 的取值域与球面距离，而克里金需要的是任意平面坐标外加一个观测值字段， 把 Value 硬塞进经纬度结构反而会让单位语义混乱。变差函数只看到 Variogram::Distance 算出的平面距离，需要球面距离时请先投影成平面坐标。
#### `KrigingSample::X`（字段）

```cpp
Float64 X = 0.0
```

平面坐标 X（与 Range 同一长度单位）。

#### `KrigingSample::Y`（字段）

```cpp
Float64 Y = 0.0
```

平面坐标 Y（与 Range 同一长度单位）。

#### `KrigingSample::Value`（字段）

```cpp
Float64 Value = 0.0
```

该位置的观测值（无量纲，克里金对它是线性的）。

#### `VariogramModel`（类型）

```cpp
enum class VariogramModel : UInt8 {
```

半方差模型族。编号顺序与常见地统计软件（GSLIB / gstat）大体一致， 便于日志与配置表里按整数落库。

#### `Nugget`（枚举值）

```cpp
Nugget = 0
```

纯块金：γ(h > 0) = Nugget，γ(0) = 0；Sill / Range 不参与计算。

#### `Spherical`（枚举值）

```cpp
Spherical = 1
```

球状模型：γ = c0 + c·(1.5u - 0.5u³)，u ≥ 1 后恒等于基台；u = h/Range。

#### `Exponential`（枚举值）

```cpp
Exponential = 2
```

指数模型：γ = c0 + c·(1 - exp(-3u))，按实用变程约定在 h = Range 处达到 95% 基台。

#### `Gaussian`（枚举值）

```cpp
Gaussian = 3
```

高斯模型：γ = c0 + c·(1 - exp(-3u²))，原点附近二阶光滑，生成的曲面最平滑。

#### `Cubic`（枚举值）

```cpp
Cubic = 4
```

三次模型：γ = c0 + c·(7u² - 8.75u³ + 3.5u⁵ - 0.75u⁷)，u ≥ 1 后恒等于基台。

#### `Power`（枚举值）

```cpp
Power = 5
```

幂模型：γ = c0 + c·u^ω，ω ∈ (0, 2) 由 Power 给出，无基台（内在平稳）。

#### `Linear`（枚举值）

```cpp
Linear = 6
```

线性模型：γ = c0 + c·u，无基台；Sill 只表示 h = Range 处的半方差增量。

#### `VariogramParameters`（类型）

```cpp
struct VariogramParameters final {
```

半方差模型的参数集合。Nugget / Sill / Range / Power 参与形状计算， AnisotropyRatio 与 Angle 只影响 Variogram::Distance 算出的点间距离。

#### `VariogramParameters::Nugget`（字段）

```cpp
Float64 Nugget = 0.0
```

块金常数 c0（h → 0⁺ 时的半方差跃变，必须 ≥ 0）。

#### `VariogramParameters::Sill`（字段）

```cpp
Float64 Sill = 1.0
```

基台（h → ∞ 时的半方差渐近值）；要求 ≥ Nugget，否则偏基台按 0 处理。

#### `VariogramParameters::Range`（字段）

```cpp
Float64 Range = 1.0
```

变程（长度单位，必须 > 0）；模型在 h = Range 附近的形状依赖它。

#### `VariogramParameters::Power`（字段）

```cpp
Float64 Power = 1.0
```

幂模型的指数 ω（仅 Power 使用，有效范围 (0, 2)，越界会被夹到边界）。

#### `VariogramParameters::AnisotropyRatio`（字段）

```cpp
Float64 AnisotropyRatio = 1.0
```

几何各向异性比 = 主变程 / 副变程（默认 1.0 表示各向同性）。 大于 1 表示沿 Angle 方向的相关性更强，副轴方向的距离会被乘以该比值。

#### `VariogramParameters::Angle`（字段）

```cpp
Float64 Angle = 0.0
```

主变程方向的旋转角（单位：度，逆时针为正，默认 0 表示沿 X 轴）。

#### `DegreesToRadians`（字段）

```cpp
inline constexpr Float64 DegreesToRadians = 0.017453292519943295
```

角度转弧度的系数（π / 180）。

#### `DuplicateTolerance`（字段）

```cpp
inline constexpr Float64 DuplicateTolerance = 1e-12
```

重复样本坐标的判定容差（相对于样本包围盒的尺度）。

#### `PowerLowerBound`（字段）

```cpp
inline constexpr Float64 PowerLowerBound = 1e-3
```

幂模型指数的有效区间下界。

#### `PowerUpperBound`（字段）

```cpp
inline constexpr Float64 PowerUpperBound = 2.0
```

幂模型指数的有效区间上界（ω < 2 才是条件负定的）。

#### `ClampPower`（方法）

```cpp
inline Float64 ClampPower(Float64 power) noexcept
```

把幂指数夹进 (0, 2] 的有效区间；非有限值退回 1（线性）。

- 参数 `power`：用户给的 ω。
- 返回：夹取后的 ω。
#### `UsesRange`（方法）

```cpp
inline bool UsesRange(VariogramModel model) noexcept
```

模型是否依赖 Range（Nugget 模型不用变程）。

- 参数 `model`：模型类型。
- 返回：需要 Range 时返回 true。
#### `ModelSemivariance`（方法）

```cpp
inline Float64 ModelSemivariance(VariogramModel model, const VariogramParameters& params, Float64 distance) noexcept
```

半方差闭式求值（h = 0 时返回块金；克里金内部请改用原点取 0 的版本）。

- 参数 `model`：模型类型。
- 参数 `params`：模型参数。
- 参数 `distance`：距离 h，非正或 NaN 一律按 0 处理。
- 返回：半方差 γ(h)。
- 说明：退化约定：Range ≤ 0 时除原点外一律返回 Sill（相当于变程为 0 的阶跃模 型），这样不会出现除零；Sill < Nugget 时偏基台按 0 处理，模型退化成 纯块金，而不是返回一个负的增量。
#### `IsUsableParameters`（方法）

```cpp
inline bool IsUsableParameters(VariogramModel model, const VariogramParameters& params) noexcept
```

参数是否可用于克里金：全部有限、块金非负、变程为正。

- 参数 `model`：模型类型。
- 参数 `params`：模型参数。
- 返回：可用于构建协方差矩阵时返回 true。
#### `IndexMessage`（方法）

```cpp
inline String IndexMessage(const char* prefix, SizeType first, SizeType second)
```

用 snprintf 拼一条带两个下标的诊断消息（避免手写整数格式化）。

- 参数 `prefix`：前缀文字。
- 参数 `first`：第一个下标。
- 参数 `second`：第二个下标。
- 返回：诊断消息。
#### `LogAbsDeterminant`（方法）

```cpp
inline Float64 LogAbsDeterminant(const LuResult<Float64>& decomposition) noexcept
```

LU 分解的 log|det|：主元乘积取绝对值的对数（对称正定时等于 log det）。

- 参数 `decomposition`：已经成功的 LU 分解。
- 返回：log|det(A)|。
#### `ModelCovariance`（方法）

```cpp
inline Float64 ModelCovariance(VariogramModel model, const VariogramParameters& params, Float64 distance) noexcept
```

把半方差换成平稳协方差形状：C(h) = Sill - γ(h)（h = 0 时等于 Sill）。

- 参数 `model`：模型类型。
- 参数 `params`：模型参数。
- 参数 `distance`：距离 h。
- 返回：协方差 C(h)，满足 C(0) = Sill。
#### `Variogram`（类型）

```cpp
class Variogram final {
```

半方差函数 γ(h)：闭式求值、各向异性距离、参数合法性检查。 纯静态门面，没有状态。

#### `Variogram::Variogram`（方法）

```cpp
Variogram()
```

构造 `Variogram`：按参数初始化实例。

#### `Variogram::Evaluate`（方法）

```cpp
static Float64 Evaluate(VariogramModel model, const VariogramParameters& params, Float64 distance) noexcept
```

闭式半方差 γ(h)。distance = 0 时返回 Nugget，distance > 0 时按模型 给出 Nugget 与 Sill 之间的插值，超出变程后对有界模型返回 Sill。

- 参数 `model`：模型类型。
- 参数 `params`：模型参数（Nugget、Sill、Range、Power）。
- 参数 `distance`：点间距离，必须 ≥ 0；负值与 NaN 一律按 0 处理。
- 返回：半方差 γ(h)；对任何输入都返回有限值。
- 说明：注意与 `Semivariance` 的区别：本函数按任务约定在 h = 0 处返回 Nugget，而克里金矩阵与高斯过程使用 `Semivariance`（h = 0 返回 0）， 只有后者能保证精确插值。Nugget = 0 时两者完全相同。
#### `Variogram::Semivariance`（方法）

```cpp
static Float64 Semivariance(VariogramModel model, const VariogramParameters& params, Float64 distance) noexcept
```

克里金 / 高斯过程实际使用的半方差：与 `Evaluate` 逐点相同，只有 h = 0 处返回 0（半方差的数学定义 γ(0) = 0）。

- 参数 `model`：模型类型。
- 参数 `params`：模型参数。
- 参数 `distance`：点间距离，负值与 NaN 一律按 0 处理。
- 返回：半方差 γ(h)，且 γ(0) = 0。
#### `Variogram::ModelName`（方法）

```cpp
static String ModelName(VariogramModel model)
```

模型的英文名字（用于日志与报错）。

- 参数 `model`：模型类型。
- 返回：七个模型之一的名字：Nugget / Spherical / Exponential / Gaussian / Cubic / Power / Linear。
#### `Variogram::Distance`（方法）

```cpp
static Float64 Distance(Float64 x1, Float64 y1, Float64 x2, Float64 y2, const VariogramParameters& params) noexcept
```

几何各向异性距离：把位移矢量旋到主变程坐标系，副轴分量乘 AnisotropyRatio， 再取欧氏长度。各向同性（Ratio = 1、Angle = 0）时退化为普通欧氏距离。

- 参数 `x1`：起点 X。
- 参数 `y1`：起点 Y。
- 参数 `x2`：终点 X。
- 参数 `y2`：终点 Y。
- 参数 `params`：参数（只用到 AnisotropyRatio 与 Angle；非法值按各向同性处理）。
- 返回：各向异性变换后的距离。
- 说明：变换为 h = sqrt(d轴² + (ratio·d副)²)，d轴 / d副 是位移在 Angle 方向与其 垂直方向上的投影。ratio = 主变程/副变程，因此副轴方向的半方差增长更快， 等价于沿副轴的相关性更短。
#### `Variogram::IsValid`（方法）

```cpp
static bool IsValid(VariogramModel model, const VariogramParameters& params) noexcept
```

参数是否足以构建克里金系统：全部有限、块金非负、变程为正。

- 参数 `model`：模型类型。
- 参数 `params`：待检查的参数。
- 返回：合法返回 true；Nugget 模型不要求 Range 为正。
#### `Variogram::Covariance`（方法）

```cpp
static Float64 Covariance(VariogramModel model, const VariogramParameters& params, Float64 distance) noexcept
```

平稳协方差 C(h) = Sill - γ(h)，满足 C(0) = Sill。 高斯过程用它把变差函数翻译成核函数；对无基台的 Linear / Power 模型 这个量不是半正定核，调用方应自行避免。

- 参数 `model`：模型类型。
- 参数 `params`：模型参数。
- 参数 `distance`：距离 h。
- 返回：协方差 C(h)。
#### `VariogramFitter`（类型）

```cpp
class VariogramFitter final {
```

实验（经验）变差函数估计与参数拟合：Matheron 估计量分箱 + 加权最小二乘 拟合（走 LevenbergMarquardt，雅可比用中心差分数值导数）。

#### `VariogramFitter::VariogramFitter`（方法）

```cpp
VariogramFitter()
```

构造 `VariogramFitter`：按参数初始化实例。

#### `VariogramFitter::Sample`（别名）

```cpp
using Sample = KrigingSample
```

二维空间样本。这里只是给 `KrigingSample` 起的别名，两个类共用同一 个结构体，因此 OrdinaryKriging::SetSamples 可以直接接收本类的样本表。

#### `VariogramFitter::EmpiricalBin`（类型）

```cpp
struct EmpiricalBin final {
```

一个距离分箱的 Matheron 半方差估计。

#### `VariogramFitter::EmpiricalBin::Distance`（字段）

```cpp
Float64 Distance = 0.0
```

箱中心距离（与输入样本的坐标同一长度单位）。

#### `VariogramFitter::EmpiricalBin::Semivariance`（字段）

```cpp
Float64 Semivariance = 0.0
```

Matheron 估计量：本箱内所有点对的 (zᵢ - zⱼ)²/2 的平均值。

#### `VariogramFitter::EmpiricalBin::PairCount`（字段）

```cpp
SizeType PairCount
```

落入本箱的点对个数；为 0 的箱不会被返回，也是加权最小二乘的权重。

#### `VariogramFitter::EmpiricalVariogram`（方法）

```cpp
static Collections::List<EmpiricalBin> EmpiricalVariogram( const Collections::List<Sample>& samples, Int32 binCount, Float64 maxDistance)
```

实验变差函数（Matheron 估计量）。把所有 i < j 的点对按距离分箱， 每箱返回 (zᵢ - zⱼ)²/2 的均值与点对数。

- 参数 `samples`：样本表；少于 2 个点时返回空列表。
- 参数 `binCount`：箱数，非正值按 12 处理。
- 参数 `maxDistance`：最大分箱距离；非正或非有限时自动取「最远点对距离的一半」（地统计惯例： 超过半最大距离的点对方向信息不足）。距离 > maxDistance 的点对被丢弃。
- 返回：按距离升序排列的非空箱；空箱不返回。距离为 0 的重复点对被跳过。
#### `VariogramFitter::Fit`（方法）

```cpp
static bool Fit(const Collections::List<EmpiricalBin>& bins, VariogramModel model, VariogramParameters& params)
```

用加权最小二乘拟合半方差模型参数。权重取每个箱的点对数（PairCount）， 残差为 sqrt(w)·(γ模型(d) - γ实验(d))，由 LevenbergMarquardt 求解。

- 参数 `bins`：实验变差函数（EmpiricalVariogram 的输出，可含空箱）。
- 参数 `model`：要拟合的模型类型。
- 参数 `params`：入参提供初值与各向异性字段（AnisotropyRatio / Angle 原样保留）； 拟合成功时 Nugget / Sill / Range / Power 被结果覆盖，失败时保持不变。
- 返回：LM 收敛且参数有限返回 true；非收敛、有效箱不足时返回 false。
- 说明：参数化：拟合的是 (ln 基台, 块金占基台的比例, ln 变程[, ω/2])，四项都经 逻辑函数压进由数据决定的搜索盒 —— 基台落在 [1e-6, 10]×max γ，块金比例落在 (0, 1)，变程落在 [1e-3, 1e4]×最大箱距，因此搜索过程不会跑到 「变程 = 1e12」这种数值上等价于纯块金的病态解，也不会出现 Sill < Nugget。 纯白噪声数据（实验曲线平直、没有空间结构）会正确地收敛到「块金 = 基台」 的纯块金模型，而不是发散。 Nugget 模型没有形状参数，直接取加权平均并把 Sill 设成同一个值。 经验箱少于参数个数时返回 false —— 欠定问题不给「看起来像答案」的解。
#### `VariogramFitter::WeightedResidualSum`（方法）

```cpp
static Float64 WeightedResidualSum(const Collections::List<EmpiricalBin>& bins, VariogramModel model, const VariogramParameters& params) noexcept
```

实验变差函数的加权总平方误差 Σ w·(γ模型 - γ实验)²（诊断用）。

- 参数 `bins`：实验变差函数。
- 参数 `model`：模型类型。
- 参数 `params`：模型参数。
- 返回：加权平方误差；没有有效箱时返回 0。
#### `OrdinaryKriging`（类型）

```cpp
class OrdinaryKriging final {
```

普通克里金（Ordinary Kriging）：未知常数均值下的最优线性无偏预测。 线性系统为鞍点形式 [Γ 1; 1ᵀ 0]·[λ; μ] = [γ(x₀, xᵢ); 1]，其中 Γᵢⱼ = γ(|xᵢ - xⱼ|)（对角线取 0）、右上角的 1 是均值约束。由于右下角是零块， 矩阵对称但不定，Cholesky 必然失败，因此这里用 MatrixDecomposition<Float64> 的部分主元 LU（TryLu / SolveLu）求解，并把分解结果缓存下来给每个预测点复用。

#### `OrdinaryKriging::Sample`（别名）

```cpp
using Sample = KrigingSample
```

样本类型别名（与 VariogramFitter::Sample 是同一个结构体）。

#### `OrdinaryKriging::MinimumSamples`（字段）

```cpp
static constexpr SizeType MinimumSamples = 1
```

构建所需的样本数上限没有限制，但 ≥ 1 个样本是硬性要求。

#### `OrdinaryKriging::Prediction`（类型）

```cpp
struct Prediction final {
```

一次空间预测的结果。

#### `OrdinaryKriging::Prediction::Value`（字段）

```cpp
Float64 Value = 0.0
```

克里金估计值 Σλᵢ·zᵢ。

#### `OrdinaryKriging::Prediction::Variance`（字段）

```cpp
Float64 Variance = 0.0
```

克里金方差 σ² = μ + Σλᵢ·γ(x₀, xᵢ)；样本点处为 0，远离样本时趋于基台。

#### `OrdinaryKriging::Prediction::Valid`（字段）

```cpp
bool Valid = false
```

结果是否可用；系统未构建、参数退化或解出现非有限值时返回 false。

#### `OrdinaryKriging::OrdinaryKriging`（方法）

```cpp
OrdinaryKriging()
```

构造 `OrdinaryKriging`：按参数初始化实例。

#### `OrdinaryKriging::SetSamples`（方法）

```cpp
void SetSamples(const Collections::List<Sample>& samples)
```

设置样本表并作废已构建的系统。

- 参数 `samples`：样本表；坐标与观测值必须有限，否则 Build 会失败。
#### `OrdinaryKriging::SetVariogram`（方法）

```cpp
void SetVariogram(VariogramModel model, const VariogramParameters& params)
```

设置变差函数模型与参数，并作废已构建的系统。

- 参数 `model`：模型类型。
- 参数 `params`：模型参数（含各向异性比与旋转角）。
#### `OrdinaryKriging::Build`（方法）

```cpp
bool Build()
```

组装并分解克里金矩阵 [Γ 1; 1ᵀ 0]。重复样本坐标、参数非条件负定或 LU 判据 认为奇异时返回 false，并把原因写进 LastError。

- 返回：分解成功（可以开始预测）返回 true。
#### `OrdinaryKriging::SampleCount`（方法）

```cpp
SizeType SampleCount() const noexcept
```

当前样本个数。

- 返回：SetSamples 传入的样本数。
#### `OrdinaryKriging::IsBuilt`（方法）

```cpp
bool IsBuilt() const noexcept
```

系统是否已经成功构建。

- 返回：Build 成功且此后没有改过样本或变差函数时返回 true。
#### `OrdinaryKriging::LastError`（方法）

```cpp
const String& LastError() const noexcept
```

最近一次 Build / Predict 的失败原因（英文，便于日志检索）。

- 返回：错误消息的只读引用；成功时为空串。
#### `OrdinaryKriging::Predict`（方法）

```cpp
Prediction Predict(Float64 x, Float64 y) const
```

在 (x, y) 处做普通克里金预测，给出估计值与克里金方差。

- 参数 `x`：目标点 X 坐标。
- 参数 `y`：目标点 Y 坐标。
- 返回：Value = Σλᵢzᵢ、Variance = μ + Σλᵢγ(x₀,xᵢ)；未构建、坐标非有限或解非有限时 Valid = false（Value/Variance 保持 0）。
- 说明：目标点与某个样本重合时 λ 退化为该样本的单位向量、μ = 0，因此 Value 精确 等于该样本的观测值、Variance 精确为 0（精确插值）。数值上略负的方差会被 夹到 0；显著为负说明参数不是条件负定函数（例如 Nugget 远大于 Sill）， 此时返回 Valid = false 而不是给一个负方差。
#### `OrdinaryKriging::PredictMany`（方法）

```cpp
Collections::List<Prediction> PredictMany( const Collections::List<Sample>& targets) const
```

批量预测：对目标表中的每个 (X, Y) 调用 Predict，逐项返回结果。

- 参数 `targets`：目标点表（只用到 X、Y，Value 被忽略）。
- 返回：与 targets 等长的预测表，顺序一一对应。
#### `OrdinaryKriging::CrossValidate`（方法）

```cpp
bool CrossValidate(const Collections::List<Sample>& samples, Float64& rmse, Float64& meanError) const
```

留一交叉验证：依次把每个样本当作验证点，用其余样本重建克里金系统并预测它， 统计 RMSE 与平均误差（预测 - 观测，无偏时接近 0）。

- 参数 `samples`：参与交叉验证的样本表（通常就是建模用的那批点）。
- 参数 `rmse`：输出：√(Σeᵢ²/m)。
- 参数 `meanError`：输出：Σeᵢ/m，正的系统性高估 / 负的系统性低估。
- 返回：至少完成 2 折且变差函数已配置时返回 true。
- 说明：每一折都重新组装并分解 n 阶系统，总计 O(n⁴)，因此适合几百个点以内的数据集； 重复坐标导致奇异的折会被跳过，跳过过多使有效折不足 2 时返回 false。
#### `GaussianProcess`（类型）

```cpp
class GaussianProcess final {
```

一维输入的高斯过程回归：与普通克里金同一套数学的零均值视角。 核函数由变差函数形状给出：C(h) = σ²·(1 - γ(h)/Sill)，即 k(x, x') = signalVariance·(Sill - γ(|x - x'|))/Sill，因此 k(x, x) = signalVariance。后验（无观测噪声，只有数值抖动）为 mean(x) = kᵀ·(K + jitter·I)⁻¹·y，var(x) = C(0) - kᵀ·(K + jitter·I)⁻¹·k。 线性系统同样走 TryLu（LU 对 jitter = 0 的病态情形也会明确失败，而不是给 NaN）。

#### `GaussianProcess::RecommendedRelativeJitter`（字段）

```cpp
static constexpr Float64 RecommendedRelativeJitter = 1e-8
```

推荐的抖动量（相对于 signalVariance）：1e-8。

#### `GaussianProcess::GaussianRelativeJitter`（字段）

```cpp
static constexpr Float64 GaussianRelativeJitter = 1e-6
```

高斯核（解析上几乎秩亏）建议的抖动量（相对于 signalVariance）：1e-6。

#### `GaussianProcess::GpPrediction`（类型）

```cpp
struct GpPrediction final {
```

一次后验预测的结果。

#### `GaussianProcess::GpPrediction::Mean`（字段）

```cpp
Float64 Mean = 0.0
```

后验均值 kᵀ·(K + jitter·I)⁻¹·y。

#### `GaussianProcess::GpPrediction::Variance`（字段）

```cpp
Float64 Variance = 0.0
```

后验方差 C(0) - kᵀ·(K + jitter·I)⁻¹·k；远离训练点时趋于 signalVariance。

#### `GaussianProcess::GpPrediction::Valid`（字段）

```cpp
bool Valid = false
```

结果是否可用；未 Build、输入非有限或解非有限时为 false。

#### `GaussianProcess::HyperparameterPoint`（类型）

```cpp
struct HyperparameterPoint final {
```

对数边际似然曲线上的一个采样点。

#### `GaussianProcess::HyperparameterPoint::Range`（字段）

```cpp
Float64 Range = 0.0
```

本点使用的变程（其余参数沿用 SetKernel 的值）。

#### `GaussianProcess::HyperparameterPoint::LogMarginalLikelihood`（字段）

```cpp
Float64 LogMarginalLikelihood = 0.0
```

对数边际似然 log p(y | θ)。

#### `GaussianProcess::HyperparameterPoint::Valid`（字段）

```cpp
bool Valid = false
```

本点的分解是否成功；奇异或参数非法时为 false。

#### `GaussianProcess::GaussianProcess`（方法）

```cpp
GaussianProcess()
```

构造 `GaussianProcess`：按参数初始化实例。

#### `GaussianProcess::SetTrainingData`（方法）

```cpp
void SetTrainingData(const Collections::List<Float64>& x, const Collections::List<Float64>& y)
```

设置训练数据（一维输入、标量输出），并作废已构建的状态。

- 参数 `x`：训练输入，允许非等距、无需排序。
- 参数 `y`：训练输出，长度必须与 x 相同。
#### `GaussianProcess::SetKernel`（方法）

```cpp
void SetKernel(VariogramModel model, const VariogramParameters& params, Float64 signalVariance)
```

设置核函数形状与信号方差，并作废已构建的状态。

- 参数 `model`：变差函数模型（Nugget / Spherical / Exponential / Gaussian / Cubic）。
- 参数 `params`：形状参数；只有 Range 与 Nugget/Sill 的比值影响核，Sill 必须 > 0。
- 参数 `signalVariance`：先验边际方差 σ² = C(0)，必须 > 0；推荐取拟合出的偏基台 (Sill - Nugget)。
#### `GaussianProcess::Build`（方法）

```cpp
bool Build(Float64 jitter)
```

组装 (K + jitter·I) 并做 LU 分解，同时缓存 α = (K + jitter·I)⁻¹·y。

- 参数 `jitter`：加到对角线的绝对量（长度尺度是方差，即与 signalVariance 同单位）。推荐 1e-8·signalVariance（见 RecommendedRelativeJitter）；高斯核因为 K 解析上 接近秩亏，推荐 1e-6·signalVariance。传 0 表示不加抖动，此时重复输入或 病态核会由 LU 判据报告失败。
- 返回：分解成功返回 true；未配置核、数据非法、模型无平稳协方差时返回 false。
- 说明：Linear / Power 模型没有基台、不存在平稳协方差，本函数直接拒绝（返回 false 并写 LastError），而不是给出一个非正定的「核」。
#### `GaussianProcess::Predict`（方法）

```cpp
GpPrediction Predict(Float64 x) const
```

在 x 处做后验预测。训练点上的后验方差不为 0（抖动会留下一个微量正值）， 这是与克里金不同的地方：高斯过程把抖动当作数值噪声。

- 参数 `x`：查询输入（可为训练点之外的任意实数）。
- 返回：Mean / Variance / Valid；未 Build 或输入非有限时 Valid = false。
#### `GaussianProcess::LogMarginalLikelihoodCurve`（方法）

```cpp
Collections::List<HyperparameterPoint> LogMarginalLikelihoodCurve( Int32 pointCount, Float64 minimumRange, Float64 maximumRange, Float64 jitter) const
```

沿变程方向的对数边际似然曲线：在 [minimumRange, maximumRange] 上按对数等距 取 pointCount 个候选 Range，其余参数（Nugget、Sill、signalVariance）沿用 SetKernel 的值，逐点计算 log p(y | θ) = -½·(n·log 2π + log|K| + yᵀK⁻¹y)。

- 参数 `pointCount`：候选点个数，小于 2 按 2 处理。
- 参数 `minimumRange`：最小候选变程，必须 > 0。
- 参数 `maximumRange`：最大候选变程，必须 > minimumRange。
- 参数 `jitter`：同 Build 的抖动量；非正或非有限按 0 处理。
- 返回：按 Range 升序排列的曲线；参数非法时返回空表。
- 说明：这是「超参数搜索」的入口：曲线最高点对应的 Range 就是最大边际似然估计。 signalVariance 固定在 SetKernel 给的值上（这样才能在同一个尺度上比较不同 Range 的似然）；若想同时搜索 σ²，请对若干个 σ² 重复调用再比较。每个候选点 都要做一次 O(n³) 的 LU，因此总代价是 pointCount·O(n³)。
#### `GaussianProcess::TrainingCount`（方法）

```cpp
SizeType TrainingCount() const noexcept
```

训练点个数。

- 返回：SetTrainingData 传入的 x 长度。
#### `GaussianProcess::IsBuilt`（方法）

```cpp
bool IsBuilt() const noexcept
```

核矩阵是否已经成功分解。

- 返回：Build 成功且此后没有改过数据或核时返回 true。
#### `GaussianProcess::LastError`（方法）

```cpp
const String& LastError() const noexcept
```

最近一次失败的英文原因（便于日志检索）；成功时为空串。

- 返回：错误消息的只读引用。
## ASL/Mathematics/LagrangeInterpolation.h

#### `LagrangeInterpolator`（类型）

```cpp
class LagrangeInterpolator final {
```

重心形式的 Lagrange 插值器。

- 类型参数 `T`：浮点类型（Float32 / Float64）。
#### `LagrangeInterpolator::LagrangeInterpolator`（方法）

```cpp
LagrangeInterpolator()
```

构造空插值器。

#### `LagrangeInterpolator::Fit`（方法）

```cpp
bool Fit(const Collections::List<T>& nodes, const Collections::List<T>& values, String& error)
```

用一组互异节点拟合插值多项式。

- 参数 `nodes`：横坐标。
- 参数 `values`：纵坐标，与 nodes 等长。
- 参数 `error`：失败原因；成功时清空。
- 返回：成功返回 true。
- 说明：按横坐标升序排序后再算权重：这让输入顺序不影响结果，也让 "x 恰好命中节点"的线性查找可以提前退出。
#### `LagrangeInterpolator::Evaluate`（方法）

```cpp
T Evaluate(const T& x) const noexcept
```

在一点求值。

- 参数 `x`：求值点，可落在节点区间之外（外推）。
- 返回：插值多项式在 x 处的值；未 Fit 返回 0。
- 说明：命中节点时直接返回原值：既避免除零，也保证插值条件 p(x_i)=y_i 精确成立，而不是"约等于"。
#### `LagrangeInterpolator::EvaluateBatch`（方法）

```cpp
SizeType EvaluateBatch(const Collections::List<T>& positions, Collections::List<T>& output) const
```

批量求值。

- 参数 `positions`：求值点。
- 参数 `output`：输出容器，调用前清空。
- 返回：输出个数。
#### `LagrangeInterpolator::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

节点数量。

- 返回：已拟合的节点数，未 Fit 返回 0。
#### `LagrangeInterpolator::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否可用。

- 返回：成功 Fit 后返回 true。
#### `LagrangeInterpolator::Clear`（方法）

```cpp
void Clear() noexcept
```

清空拟合状态。

## ASL/Mathematics/LinearAlgebraLite.h

#### `LinearAlgebraLite`（类型）

```cpp
class LinearAlgebraLite final {
```

小型线性代数工具集。

#### `LinearAlgebraLite::LinearAlgebraLite`（方法）

```cpp
LinearAlgebraLite()
```

构造 `LinearAlgebraLite`：按参数初始化实例。

#### `LinearAlgebraLite::Determinant2`（方法）

```cpp
static Int64 Determinant2(Int64 a, Int64 b, Int64 c, Int64 d) noexcept
```

2x2 行列式。

#### `LinearAlgebraLite::Determinant3`（方法）

```cpp
static Int64 Determinant3(const Int64* m) noexcept
```

3x3 行列式。

- 参数 `m`：行主序 9 元素。
- 返回：行列式。
#### `LinearAlgebraLite::Adjugate3`（方法）

```cpp
static void Adjugate3(const Int64* m, Int64* adj) noexcept
```

3x3 伴随矩阵（转置余子式）。

- 参数 `m`：输入。
- 参数 `adj`：输出 9 元素。
#### `LinearAlgebraLite::Rank`（方法）

```cpp
static SizeType Rank(const double* matrix, SizeType rows, SizeType cols) noexcept
```

高斯消元求秩（分数运算转 double 判定）。

- 参数 `matrix`：行主序 rows*cols。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：秩。
#### `LinearAlgebraLite::Eigen2x2`（方法）

```cpp
static void Eigen2x2(Int64 a, Int64 b, Int64 c, Int64 d, Int64& trace, Int64& determinant, Int64& discriminant) noexcept
```

2x2 特征值判据：返回迹、行列式与判别式。

- 参数 `a`：a。
- 参数 `b`：b。
- 参数 `c`：c。
- 参数 `d`：d。
- 参数 `trace`：输出迹。
- 参数 `determinant`：输出行列式。
- 参数 `discriminant`：输出判别式。
#### `LinearAlgebraLite::Lu3`（方法）

```cpp
static bool Lu3(const double* m, double* lower, double* upper) noexcept
```

3x3 LU 分解（Doolittle，L 单位下三角）。

- 参数 `m`：输入 9 元素。
- 参数 `lower`：输出 L。
- 参数 `upper`：输出 U。
- 返回：主元非零返回 true。
#### `LinearAlgebraLite::Qr3`（方法）

```cpp
static bool Qr3(const double* m, double* q, double* r) noexcept
```

3x3 QR 分解（Gram-Schmidt）。

- 参数 `m`：输入 9 元素。
- 参数 `q`：输出 Q。
- 参数 `r`：输出 R。
- 返回：列范数非零返回 true。
## ASL/Mathematics/LinearProgramming.h

#### `LpStatus`（类型）

```cpp
enum class LpStatus : UInt8 {
```

线性规划求解状态。

#### `Optimal`（枚举值）

```cpp
Optimal = 0
```

求得最优解。

#### `Infeasible`（枚举值）

```cpp
Infeasible = 1
```

可行域为空。

#### `Unbounded`（枚举值）

```cpp
Unbounded = 2
```

目标函数在可行域上无下界（min）/ 无上界（max）。

#### `IterationLimit`（枚举值）

```cpp
IterationLimit = 3
```

达到迭代上限仍未收敛。

#### `LpConstraint`（类型）

```cpp
enum class LpConstraint : UInt8 {
```

约束类型。

#### `LessOrEqual`（枚举值）

```cpp
LessOrEqual = 0
```

a'x <= b。

#### `GreaterOrEqual`（枚举值）

```cpp
GreaterOrEqual = 1
```

a'x >= b。

#### `Equal`（枚举值）

```cpp
Equal = 2
```

a'x = b。

#### `LpResult`（类型）

```cpp
struct LpResult {
```

线性规划求解结果。

#### `LpResult::Status`（字段）

```cpp
LpStatus Status = LpStatus::Optimal
```

求解状态。

#### `LpResult::ObjectiveValue`（字段）

```cpp
Float64 ObjectiveValue = 0.0
```

最优目标值（非 Optimal 时为 0）。

#### `LpResult::Solution`（字段）

```cpp
Collections::List<Float64> Solution
```

决策变量取值（长度 = 变量数；非 Optimal 时为空）。

#### `LpResult::Duals`（字段）

```cpp
Collections::List<Float64> Duals
```

约束的影子价格（长度 = 约束行数；仅 Optimal 时有效）。 = 约束行恒为 0；行翻转的约束已换算回原符号。

#### `LpResult::Iterations`（字段）

```cpp
UInt32 Iterations
```

单纯形旋转总次数（两阶段合计）。

#### `SimplexTableau`（类型）

```cpp
struct SimplexTableau final {
```

单纯形字典（dense tableau）。行 0..Rows-2 = 约束（末列为 RHS）， 最后一行 = reduced cost 行（d_j = c_j - z_j，最小化语义）。

#### `SimplexTableau::Rows`（字段）

```cpp
SizeType Rows
```

总行数（约束 + 目标行）。

#### `SimplexTableau::Columns`（字段）

```cpp
SizeType Columns
```

总列数（变量 + RHS）。

#### `SimplexTableau::Cells`（字段）

```cpp
std::vector<Float64> Cells
```

行主序单元（Rows * Columns）。

#### `SimplexTableau::Basis`（字段）

```cpp
std::vector<SizeType> Basis
```

每约束行的基变量索引（不含 RHS 列）。

#### `CellAt`（方法）

```cpp
inline Float64& CellAt(SimplexTableau& tableau, SizeType row, SizeType column) noexcept
```

单元访问。

#### `CellAt`（方法）

```cpp
inline const Float64& CellAt(const SimplexTableau& tableau, SizeType row, SizeType column) noexcept
```

单元访问（只读）。

#### `Pivot`（方法）

```cpp
inline void Pivot(SimplexTableau& tableau, SizeType pivotRow, SizeType pivotColumn)
```

把第 pivotRow 行按 pivotColumn 归一并清空其它行的该列。

- 参数 `tableau`：字典。
- 参数 `pivotRow`：离基行。
- 参数 `pivotColumn`：进基列。
#### `SetObjectiveRow`（方法）

```cpp
inline void SetObjectiveRow(SimplexTableau& tableau, const std::vector<Float64>& costs)
```

把目标行设为给定成本（d = c - c_B B^{-1} A，RHS 列 = c_B x_B）。

- 参数 `tableau`：字典。
- 参数 `costs`：每个变量的成本（长度 = Columns - 1；基外变量可为 0）。
#### `RunSimplexPivots`（方法）

```cpp
inline LpStatus RunSimplexPivots(SimplexTableau& tableau, UInt32 maxIterations, UInt32& iterationsUsed)
```

单纯形主循环：把当前目标行压到最优（Bland 规则）。

- 参数 `tableau`：字典（含目标行）。
- 参数 `maxIterations`：迭代上限。
- 参数 `iterationsUsed`：实际旋转次数。
- 返回：Optimal / Unbounded / IterationLimit。
#### `LinearProgram`（类型）

```cpp
class LinearProgram final {
```

线性规划静态门面。

#### `LinearProgram::LinearProgram`（方法）

```cpp
LinearProgram()
```

构造 `LinearProgram`：按参数初始化实例。

#### `LinearProgram::Solve`（方法）

```cpp
static LpResult Solve(SizeType variables, const Collections::List<Float64>& coefficients, const Collections::List<Float64>& bounds, const Collections::List<LpConstraint>& types, const Collections::List<Float64>& objective, bool maximize = false, UInt32 maxIterations = 10000)
```

通用形式求解：min/max c'x，每行一个约束（<= / >= / =）。 内部转换为标准型后跑两阶段单纯形（b < 0 的行自动整体翻转）。

- 参数 `variables`：决策变量数 n。
- 参数 `coefficients`：约束系数，行主序（rows * n）。
- 参数 `bounds`：约束右端 b（长度 rows）。
- 参数 `types`：约束类型（长度 rows）。
- 参数 `objective`：目标系数 c（长度 n）。
- 参数 `maximize`：true = max（内部取负转 min）。
- 参数 `maxIterations`：单纯形迭代上限。
- 返回：求解结果。
#### `LinearProgram::SolveStandardForm`（方法）

```cpp
static LpResult SolveStandardForm( SizeType variables, SizeType constraintRows, const Collections::List<Float64>& standardCoefficients, const Collections::List<Float64>& rightHandSide, const Collections::List<Float64>& costs, UInt32 maxIterations = 10000)
```

标准型求解：min c'x，Ax = b，x >= 0（b < 0 的行自动翻转）。

- 参数 `variables`：决策变量数 n。
- 参数 `constraintRows`：约束行数 m。
- 参数 `standardCoefficients`：A（m * n，行主序）。
- 参数 `rightHandSide`：b（长度 m）。
- 参数 `costs`：c（长度 n）。
- 参数 `maxIterations`：迭代上限。
- 返回：求解结果。
#### `LinearProgram::SolveMixedInteger`（方法）

```cpp
static LpResult SolveMixedInteger( SizeType variables, const Collections::List<Float64>& coefficients, const Collections::List<Float64>& bounds, const Collections::List<LpConstraint>& types, const Collections::List<Float64>& objective, const Collections::List<bool>& integerMask, bool maximize = f...
```

混合整数规划：integerMask[i] = true 的变量必须取整数值，其余变量 连续。算法与 SolveInteger 相同（LP 松弛 + 分支定界），分支只对 被标记的变量进行。

- 参数 `variables`：决策变量数 n。
- 参数 `coefficients`：约束系数，行主序（rows * n）。
- 参数 `bounds`：约束右端 b（长度 rows）。
- 参数 `types`：约束类型（长度 rows）。
- 参数 `objective`：目标系数 c（长度 n）。
- 参数 `integerMask`：长度 n；true = 该变量必须取整数值。
- 参数 `maximize`：true = max。
- 参数 `maxNodes`：分支节点上限。
- 返回：与 SolveInteger 相同的状态语义。
#### `LinearProgram::SolveInteger`（方法）

```cpp
static LpResult SolveInteger( SizeType variables, const Collections::List<Float64>& coefficients, const Collections::List<Float64>& bounds, const Collections::List<LpConstraint>& types, const Collections::List<Float64>& objective, bool maximize = false, UInt32 maxNodes = 5000)
```

纯整数规划：所有决策变量必须取整数值。LP 松弛 + 深度优先分支定界： 取松弛解中第一个非整数的整数变量 x_i（值 v），派生 x_i <= ⌊v⌋ 与 x_i >= ⌊v⌋+1 两个子问题；已找到整数可行解后按最优性剪枝 （松弛界不优于当前整数最优即剪掉）。

- 参数 `variables`：决策变量数 n。
- 参数 `coefficients`：约束系数，行主序（rows * n）。
- 参数 `bounds`：约束右端 b（长度 rows）。
- 参数 `types`：约束类型（长度 rows）。
- 参数 `objective`：目标系数 c（长度 n）。
- 参数 `maximize`：true = max。
- 参数 `maxNodes`：分支节点上限（防组合爆炸）。
- 返回：最优整数解；Status = Optimal（找到）/ Infeasible（无可行整数解）/ IterationLimit（节点超限，若已找到最优解仍在 Result 里）。
## ASL/Mathematics/MarkovChain.h

#### `MarkovChain`（类型）

```cpp
class MarkovChain final {
```

有限状态离散时间马尔可夫链（行随机转移矩阵）。

- 类型参数 `T`：概率类型。
#### `MarkovChain::Row`（别名）

```cpp
using Row = Collections::List<T>
```

一行转移概率。

#### `MarkovChain::MarkovChain`（方法）

```cpp
MarkovChain()
```

构造空链（0 个状态）。

#### `MarkovChain::MarkovChain`（方法）

```cpp
explicit MarkovChain(const Collections::List<Row>& transition)
```

由行随机转移矩阵构造。

- 参数 `transition`：转移矩阵，必须是非空方阵且每行和为 1。
#### `MarkovChain::Uniform`（方法）

```cpp
static MarkovChain Uniform(SizeType states)
```

构造"每个状态等概率转移到任意状态"的链。

- 参数 `states`：状态数（至少 1）。
- 返回：均匀链。
#### `MarkovChain::StateCount`（方法）

```cpp
SizeType StateCount() const noexcept
```

状态数。

- 返回：状态数。
#### `MarkovChain::RowAt`（方法）

```cpp
Row RowAt(SizeType state) const
```

某一行转移概率的副本。

- 参数 `state`：状态下标。
- 返回：该行概率。
#### `MarkovChain::TransitionAt`（方法）

```cpp
T TransitionAt(SizeType from, SizeType to) const
```

单步转移概率 P[i][j]。

- 参数 `from`：起始状态。
- 参数 `to`：目标状态。
- 返回：转移概率。
#### `MarkovChain::IsStochastic`（方法）

```cpp
bool IsStochastic() const
```

是否满足行随机（非负 + 行和为 1）。

- 返回：满足时 true。
#### `MarkovChain::ToMatrix`（方法）

```cpp
Matrix<T> ToMatrix() const
```

转成稠密矩阵（便于与 Matrix / 线性代数组合）。

- 返回：n×n 转移矩阵。
#### `MarkovChain::Step`（方法）

```cpp
Row Step(const Row& distribution) const
```

单步转移 π·P。

- 参数 `distribution`：当前分布，长度必须等于状态数。
- 返回：下一步分布。
#### `MarkovChain::Propagate`（方法）

```cpp
Collections::List<Row> Propagate(const Row& initial, SizeType steps) const
```

连续转移 steps 次，返回每一步的分布（含初始分布）。

- 参数 `initial`：初始分布。
- 参数 `steps`：步数。
- 返回：长度为 steps+1 的分布序列。
#### `MarkovChain::Stationary`（方法）

```cpp
Row Stationary() const
```

平稳分布：解 (Pᵀ − I)π = 0 且 Σπ = 1。把最后一行替换为全 1、 右端项取 eₙ 即可得到唯一解（周期链也适用）。

- 返回：平稳分布。
#### `MarkovChain::StationaryByIteration`（方法）

```cpp
Row StationaryByIteration(const Row& initial, SizeType& iterations, SizeType maxIterations = 10000, T tolerance = ScalarTraits<T>::FromDouble(1e-12)) const
```

幂迭代近似平稳分布（适合状态数大、只需要浮点近似的情况）。

- 参数 `initial`：初始分布。
- 参数 `iterations`：实际迭代次数输出。
- 参数 `maxIterations`：迭代上限。
- 参数 `tolerance`：相邻两轮的最大分量差。
- 返回：近似平稳分布。
#### `MarkovChain::AbsorbingStates`（方法）

```cpp
Collections::List<SizeType> AbsorbingStates() const
```

吸收态（自环概率恰为 1）的下标。

- 返回：吸收态列表。
#### `MarkovChain::ExpectedHittingTimes`（方法）

```cpp
Row ExpectedHittingTimes(SizeType target) const
```

期望首次命中时间：从每个状态出发首次到达 的期望步数（解 (I − Q)h = 1，target 自身为 0）。 目标不可达时该分量为 +∞（浮点）或抛异常（精确类型无法表示）。

- 参数 `target`：目标状态。
- 返回：长度为状态数的期望步数。
## ASL/Mathematics/MathKernelPerfKernels.h

#### `MathKernelPerfKernels`（类型）

```cpp
class MathKernelPerfKernels final {
```

多项式与近似数值内核。

#### `MathKernelPerfKernels::MathKernelPerfKernels`（方法）

```cpp
MathKernelPerfKernels()
```

静态类，禁止实例化。

#### `MathKernelPerfKernels::MathKernelPerfKernelsEvaluatePoly`（方法）

```cpp
static double MathKernelPerfKernelsEvaluatePoly(double x, const double* c) noexcept
```

7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。

- 参数 `x`：求值点。
- 参数 `c`：8 项系数数组（从常数项起）。
- 返回：多项式值。
#### `MathKernelPerfKernels::MathKernelPerfKernelsApproxInvSqrt`（方法）

```cpp
static double MathKernelPerfKernelsApproxInvSqrt(double x) noexcept
```

快速倒数平方根（指数折半初值 + 一次 Newton 迭代，相对误差约 1e-3）。

- 参数 `x`：正实数。
- 返回：1 / sqrt(x) 的近似值；x 非正返回 0。
#### `MathKernelPerfKernels::MathKernelPerfKernelsBlockedMatMul4`（方法）

```cpp
static void MathKernelPerfKernelsBlockedMatMul4(const double* a, const double* b, double* out, SizeType n) noexcept
```

4x4 分块矩阵乘加（寄存器累加 + AVX2 4 路，对比朴素三重循环）。

- 参数 `a`：左矩阵（row-major，维度 n×n）。
- 参数 `b`：右矩阵（row-major，维度 n×n）。
- 参数 `out`：结果矩阵（row-major，维度 n×n）。
- 参数 `n`：矩阵阶数（4 的倍数）。
- 返回：无。
## ASL/Mathematics/Mathematics.h

#### `ClampArray`（类型）

```cpp
class ClampArray final {
```

把数组元素夹紧到 [low, high]。

- 说明：单遍读写，改变与否用返回值报告，便于调用方决定是否重算依赖量 （例如图像处理中判断是否需要重新归一化）。
#### `ClampArray::ClampArray`（方法）

```cpp
ClampArray()
```

静态类，禁止实例化。

#### `ClampArray::Clamp`（方法）

```cpp
static SizeType Clamp(Int32* data, SizeType count, Int32 low, Int32 high) noexcept
```

就地夹紧 32 位整数数组。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 参数 `low`：下界。
- 参数 `high`：上界。
- 返回：被改写的元素个数。
#### `ClampArray::ClampDouble`（方法）

```cpp
static SizeType ClampDouble(double* data, SizeType count, double low, double high) noexcept
```

就地夹紧双精度数组。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 参数 `low`：下界。
- 参数 `high`：上界。
- 返回：被改写的元素个数。
#### `ClampArray::InRange`（方法）

```cpp
static bool InRange(const Int32* data, SizeType count, Int32 low, Int32 high) noexcept
```

判断数组是否全部落在区间内。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 参数 `low`：下界。
- 参数 `high`：上界。
- 返回：全部在区间内返回 true。
#### `DotProduct`（类型）

```cpp
class DotProduct final {
```

向量的点积与相关度量（4 路展开）。

- 说明：用 4 个独立累加器打断浮点加法的依赖链，剩下的尾部单独处理； 同时给出余弦相似度与 L2 距离，避免调用方重复扫描。
#### `DotProduct::DotProduct`（方法）

```cpp
DotProduct()
```

静态类，禁止实例化。

#### `DotProduct::Dot`（方法）

```cpp
static double Dot(const double* left, const double* right, SizeType count) noexcept
```

计算点积。

- 参数 `left`：左向量。
- 参数 `right`：右向量。
- 参数 `count`：维数。
- 返回：点积。
#### `DotProduct::SquaredDistance`（方法）

```cpp
static double SquaredDistance(const double* left, const double* right, SizeType count) noexcept
```

计算平方欧氏距离。

- 参数 `left`：左向量。
- 参数 `right`：右向量。
- 参数 `count`：维数。
- 返回：平方距离。
#### `DotProduct::Cosine`（方法）

```cpp
static double Cosine(const double* left, const double* right, SizeType count) noexcept
```

计算余弦相似度。

- 参数 `left`：左向量。
- 参数 `right`：右向量。
- 参数 `count`：维数。
- 返回：相似度；任一向量为零向量返回 0。
#### `ExpApprox`（类型）

```cpp
class ExpApprox final {
```

以 e 为底的指数近似。

- 说明：把 x 拆成 k*ln2 + r（|r| ≤ ln2/2），2^k 用指数位直接构造， e^r 用 6 阶泰勒多项式，相对误差约 1e-8；适合批量衰减/权重计算。
#### `ExpApprox::ExpApprox`（方法）

```cpp
ExpApprox()
```

静态类，禁止实例化。

#### `ExpApprox::E`（字段）

```cpp
static constexpr double E = 2.71828182845904523536
```

自然常数 e。

#### `ExpApprox::Exp`（方法）

```cpp
static double Exp(double x) noexcept
```

e^x 近似。

- 参数 `x`：指数。
- 返回：e^x；下溢返回 0，上溢返回极大值。
- 说明：使用 magic-number 就近取整（无分支）把 x 归一化到 |r| <= ln2/2， 再用 7 阶 Estrin 多项式并行求值，最后把整数指数直接加到 double 的 指数位域（一次整数加法替代乘法缩放）。相对误差约 2.6e-9。
#### `ExpApprox::Exp2`（方法）

```cpp
static double Exp2(double x) noexcept
```

2^x 近似。

- 参数 `x`：指数。
- 返回：2^x；溢出返回极大值，下溢返回 0。
- 说明：直接由 x 取整得到指数位与 |r| <= 1/2 的小数部分，免去与 ln2 的往返换算。
#### `ExpApprox::Log`（方法）

```cpp
static double Log(double x) noexcept
```

自然对数近似（相对误差约 1e-9）。

- 参数 `x`：正实数。
- 返回：ln(x)；x 不大于 0 时返回 -inf。
- 说明：位提取指数并在 [sqrt(0.5), sqrt(2)] 归一化，再用 atanh 级数 ln(m) = 2s(1 + s²/3 + s⁴/5 + …)；|s| 不超过 0.172，取到 s⁸/9 即可达约 1e-9。
#### `ExpApprox::Pow`（方法）

```cpp
static double Pow(double base, double exponent) noexcept
```

实数幂近似 base^exponent（相对误差约 1e-8 量级）。

- 参数 `base`：底数；应为正数。
- 参数 `exponent`：指数。
- 返回：base^exponent；底数为负返回 NaN，底数为 0 按指数返回 0 / 1 / +inf。
#### `ExpApprox::ExpNeg`（方法）

```cpp
static double ExpNeg(double x) noexcept
```

e^(-x) 近似（用于衰减因子）。

- 参数 `x`：正数。
- 返回：e^(-x)。
#### `ExpApprox::Tanh`（方法）

```cpp
static double Tanh(double x) noexcept
```

双曲正切近似。

- 参数 `x`：输入。
- 返回：tanh(x)。
#### `MatrixRowMax`（类型）

```cpp
class MatrixRowMax final {
```

行主序矩阵的行/列极值与索引。

- 说明：行方向连续访问，一次扫描同时记录最大值与首次出现位置； 列方向按跨行跳跃访问，适合需要列统计的小矩阵。
#### `MatrixRowMax::MatrixRowMax`（方法）

```cpp
MatrixRowMax()
```

静态类，禁止实例化。

#### `MatrixRowMax::RowMax`（方法）

```cpp
static SizeType RowMax(const Int32* matrix, SizeType rows, SizeType cols, Int32* rowMax, SizeType* rowIndex) noexcept
```

计算每行最大值与列下标。

- 参数 `matrix`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `rowMax`：输出每行最大值，长度 rows。
- 参数 `rowIndex`：输出每行最大值所在列，长度 rows。
- 返回：写入的行数。
#### `MatrixRowMax::ColumnMax`（方法）

```cpp
static SizeType ColumnMax(const Int32* matrix, SizeType rows, SizeType cols, Int32* columnMax) noexcept
```

计算每列最大值。

- 参数 `matrix`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `columnMax`：输出每列最大值，长度 cols。
- 返回：写入的列数。
#### `MatrixRowMax::GlobalMax`（方法）

```cpp
static Int32 GlobalMax(const Int32* matrix, SizeType rows, SizeType cols) noexcept
```

全矩阵最大值。

- 参数 `matrix`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：最大值；空矩阵返回 0。
#### `MatVecRow`（类型）

```cpp
class MatVecRow final {
```

行主序矩阵与向量相乘。

- 说明：外层遍历行、内层遍历列，连续访问矩阵内存；点积用 4 路累加， 避免每行一次的依赖链停顿，适合逐行扫描的稀疏/分块场景。
#### `MatVecRow::MatVecRow`（方法）

```cpp
MatVecRow()
```

静态类，禁止实例化。

#### `MatVecRow::Multiply`（方法）

```cpp
static SizeType Multiply(const double* matrix, SizeType rows, SizeType cols, const double* vector, double* output) noexcept
```

计算 y = A * x。

- 参数 `matrix`：行主序矩阵，长度 rows*cols。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `vector`：向量，长度 cols。
- 参数 `output`：输出，长度 rows。
- 返回：写入的行数。
#### `MatVecRow::RowSums`（方法）

```cpp
static SizeType RowSums(const double* matrix, SizeType rows, SizeType cols, double* output) noexcept
```

计算行和。

- 参数 `matrix`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `output`：输出行和，长度 rows。
- 返回：写入的行数。
#### `MatVecRow::MultiplyAdd`（方法）

```cpp
static SizeType MultiplyAdd(const double* matrix, SizeType rows, SizeType cols, const double* vector, double beta, double* output) noexcept
```

计算矩阵-向量乘并带回代：y = A*x + beta*y。

- 参数 `matrix`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `vector`：输入向量。
- 参数 `beta`：现有 y 的系数。
- 参数 `output`：输入输出向量，长度 rows。
- 返回：写入的行数。
#### `NormalizeVector`（类型）

```cpp
class NormalizeVector final {
```

向量归一化与缩放。

- 说明：先求平方和再开方（牛顿迭代，不依赖 cmath）；零向量直接返回 false， 避免产生 NaN 传播到后续几何计算。
#### `NormalizeVector::NormalizeVector`（方法）

```cpp
NormalizeVector()
```

静态类，禁止实例化。

#### `NormalizeVector::Length`（方法）

```cpp
static double Length(const double* values, SizeType count) noexcept
```

求向量长度。

- 参数 `values`：分量数组。
- 参数 `count`：维数。
- 返回：欧氏长度。
#### `NormalizeVector::Normalize`（方法）

```cpp
static bool Normalize(double* values, SizeType count) noexcept
```

就地归一化。

- 参数 `values`：分量数组（就地修改）。
- 参数 `count`：维数。
- 返回：归一化成功返回 true；零向量返回 false 且不修改。
#### `NormalizeVector::Scale`（方法）

```cpp
static SizeType Scale(double* values, SizeType count, double factor) noexcept
```

按比例缩放。

- 参数 `values`：分量数组。
- 参数 `count`：维数。
- 参数 `factor`：缩放因子。
- 返回：处理的元素个数。
#### `NormalizeVector::Direction`（方法）

```cpp
static bool Direction(const double* from, const double* to, SizeType count, double* output) noexcept
```

两点间单位方向向量。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `count`：维数。
- 参数 `output`：输出单位向量。
- 返回：两点重合返回 false（输出置零）。
#### `PolyEval`（类型）

```cpp
class PolyEval final {
```

多项式求值与导数（Horner 法）。

- 说明：系数按升幂给出（coeffs[0] 为常数项）；Horner 法只需 n 次乘加， 且每一步的中间值都可复用求出导数（同步 Horner）。
#### `PolyEval::PolyEval`（方法）

```cpp
PolyEval()
```

静态类，禁止实例化。

#### `PolyEval::Evaluate`（方法）

```cpp
static double Evaluate(const double* coefficients, SizeType count, double x) noexcept
```

求多项式在 x 处的值。

- 参数 `coefficients`：系数（升幂）。
- 参数 `count`：系数个数（次数 = count-1）。
- 参数 `x`：自变量。
- 返回：函数值；空系数返回 0。
#### `PolyEval::EvaluateWithDerivative`（方法）

```cpp
static double EvaluateWithDerivative(const double* coefficients, SizeType count, double x, double& derivative) noexcept
```

同时求值与导数。

- 参数 `coefficients`：系数（升幂）。
- 参数 `count`：系数个数。
- 参数 `x`：自变量。
- 参数 `derivative`：输出导数值。
- 返回：函数值。
#### `PolyEval::EvaluateInteger`（方法）

```cpp
static Int64 EvaluateInteger(const Int64* coefficients, SizeType count, Int64 x) noexcept
```

整数系数多项式求值（Int64 溢出按回绕处理）。

- 参数 `coefficients`：系数（升幂）。
- 参数 `count`：系数个数。
- 参数 `x`：自变量。
- 返回：函数值。
#### `PolyEval::Degree`（方法）

```cpp
static SizeType Degree(const double* coefficients, SizeType count) noexcept
```

求多项式的次数（末尾非零系数的最高次）。

- 参数 `coefficients`：系数（升幂）。
- 参数 `count`：系数个数。
- 返回：次数；全零返回 0。
#### `SqrtApprox`（类型）

```cpp
class SqrtApprox final {
```

浮点平方根近似（位技巧初值 + 牛顿迭代）。

- 说明：用 0x5FE6EB50C7B537A9 这类魔数给出倒数平方根的初值， 两次牛顿迭代即可到近 1e-6 相对误差；适合图形/物理的快速路径。
#### `SqrtApprox::SqrtApprox`（方法）

```cpp
SqrtApprox()
```

静态类，禁止实例化。

#### `SqrtApprox::InverseSqrt`（方法）

```cpp
static double InverseSqrt(double value, int iterations = 2) noexcept
```

快速倒数平方根。

- 参数 `value`：正数。
- 参数 `iterations`：牛顿迭代次数（建议 1-3）。
- 返回：1/sqrt(value)；非正数返回 0。
#### `SqrtApprox::Sqrt`（方法）

```cpp
static double Sqrt(double value, int iterations = 2) noexcept
```

快速平方根。

- 参数 `value`：非负数。
- 参数 `iterations`：牛顿迭代次数。
- 返回：sqrt(value)；负数返回 0。
#### `SqrtApprox::Length3`（方法）

```cpp
static double Length3(double x, double y, double z) noexcept
```

向量长度（3 维）。

- 参数 `x`：x 分量。
- 参数 `y`：y 分量。
- 参数 `z`：z 分量。
- 返回：向量长度。
#### `SqrtApprox::Distance2`（方法）

```cpp
static double Distance2(double x0, double y0, double x1, double y1) noexcept
```

两点距离（2 维）。

- 参数 `x0`：起点 x。
- 参数 `y0`：起点 y。
- 参数 `x1`：终点 x。
- 参数 `y1`：终点 y。
- 返回：欧氏距离。
## ASL/Mathematics/Matrix.h

#### `Matrix`（类型）

```cpp
class Matrix {
```

稠密矩阵（行主序，值语义）。

- 类型参数 `T`：元素类型；线性代数运算要求浮点类型。
#### `Matrix::ValueType`（别名）

```cpp
using ValueType = T
```

元素类型。

#### `Matrix::Matrix`（方法）

```cpp
Matrix() noexcept
```

构造 0×0 空矩阵。

#### `Matrix::Matrix`（方法）

```cpp
explicit Matrix(SizeType rows, SizeType columns) : rowCount(rows) , columnCount(columns) , elements(rows * columns)
```

构造 rows×columns 的零矩阵。

- 参数 `rows`：行数。
- 参数 `columns`：列数。
#### `Matrix::Matrix`（方法）

```cpp
Matrix(SizeType rows, SizeType columns, const T& fill) : rowCount(rows) , columnCount(columns) , elements(rows * columns, fill)
```

构造 rows×columns 并用同一个值填满。

- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `fill`：填充值。
#### `Matrix::FromRows`（方法）

```cpp
static Matrix FromRows(std::initializer_list<std::initializer_list<T>> rows)
```

由嵌套初始化列表构造（每一行长度必须一致）。

- 参数 `rows`：行列表。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::Zero`（方法）

```cpp
static Matrix Zero(SizeType rows, SizeType columns)
```

全零矩阵。

- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::Identity`（方法）

```cpp
static Matrix Identity(SizeType n)
```

n×n 单位矩阵。

- 参数 `n`：阶数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::RowCount`（方法）

```cpp
SizeType RowCount() const noexcept
```

行数。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::ColumnCount`（方法）

```cpp
SizeType ColumnCount() const noexcept
```

列数。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素总数（行 × 列）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空矩阵。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::IsSquare`（方法）

```cpp
bool IsSquare() const noexcept
```

是否为方阵。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::Data`（方法）

```cpp
T* Data() noexcept
```

行主序底层的可写指针。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::Data`（方法）

```cpp
const T* Data() const noexcept
```

行主序底层的只读指针。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::operator`（方法）

```cpp
T& operator()(SizeType row, SizeType column) noexcept
```

无检查的元素访问（热路径用）。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：元素引用。
#### `Matrix::operator`（方法）

```cpp
const T& operator()(SizeType row, SizeType column) const noexcept
```

无检查的元素访问（const）。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：元素引用。
#### `Matrix::At`（方法）

```cpp
T& At(SizeType row, SizeType column)
```

带检查的元素访问，越界抛 ArgumentOutOfRangeException。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：元素引用。
#### `Matrix::At`（方法）

```cpp
const T& At(SizeType row, SizeType column) const
```

带检查的元素访问（const）。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：元素引用。
#### `Matrix::Clear`（方法）

```cpp
void Clear() noexcept
```

清空为 0×0。

#### `Matrix::Reset`（方法）

```cpp
void Reset(SizeType rows, SizeType columns)
```

重新设为 rows×columns 的零矩阵。

- 参数 `rows`：行数。
- 参数 `columns`：列数。
#### `Matrix::operator`（方法）

```cpp
Matrix& operator+=(const Matrix& other)
```

逐元素相加（形状必须相同）。

- 参数 `other`：另一个矩阵。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::operator`（方法）

```cpp
Matrix& operator-=(const Matrix& other)
```

逐元素相减（形状必须相同）。

- 参数 `other`：另一个矩阵。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::operator`（方法）

```cpp
Matrix& operator*=(const T& scalar)
```

所有元素乘同一个标量。

- 参数 `scalar`：标量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::operator`（方法）

```cpp
Matrix& operator/=(const T& scalar)
```

所有元素除以同一个标量（浮点矩阵专用）。

- 参数 `scalar`：标量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::operator`（方法）

```cpp
Matrix operator+(const Matrix& other) const
```

逐元素加法。

- 参数 `other`：另一个矩阵。
- 返回：新矩阵。
#### `Matrix::operator`（方法）

```cpp
Matrix operator-(const Matrix& other) const
```

逐元素减法。

- 参数 `other`：另一个矩阵。
- 返回：新矩阵。
#### `Matrix::operator`（方法）

```cpp
Matrix operator*(const T& scalar) const
```

标量乘法。

- 参数 `scalar`：标量。
- 返回：新矩阵。
#### `Matrix::operator`（方法）

```cpp
Matrix operator/(const T& scalar) const
```

标量除法。

- 参数 `scalar`：标量。
- 返回：新矩阵。
#### `Matrix::operator`（方法）

```cpp
Matrix operator*(const Matrix& other) const
```

矩阵乘法（左列数必须等于右行数）。

- 参数 `other`：右矩阵。
- 返回：新矩阵。
#### `Matrix::Transpose`（方法）

```cpp
Matrix Transpose() const
```

转置。

- 返回：列数与行数互换的新矩阵。
#### `Matrix::Trace`（方法）

```cpp
T Trace() const
```

迹（对角线元素之和，要求方阵）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::MaxAbs`（方法）

```cpp
T MaxAbs() const noexcept
```

绝对值最大的元素（用于尺度/收敛判定）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::FrobeniusNorm`（方法）

```cpp
T FrobeniusNorm() const
```

Frobenius 范数（元素平方和开方）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::Determinant`（方法）

```cpp
T Determinant() const
```

行列式。可除标量走带部分主元的高斯消元； 整数环（int / long long / BigInt）走 Bareiss 无除法消元， 结果精确，不引入任何浮点误差。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::Rank`（方法）

```cpp
SizeType Rank() const
```

矩阵的秩。可除标量用相对容差消元；精确环用交叉相乘消元 （只做乘减，不做除法，因此不依赖 Bareiss 的整除前提）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::TryInverse`（方法）

```cpp
bool TryInverse(Matrix& result) const
```

求逆；奇异时返回 false 且不改写 。

- 参数 `result`：输出：逆矩阵。
- 返回：是否可逆。
#### `Matrix::Inverse`（方法）

```cpp
Matrix Inverse() const
```

求逆；奇异时抛 InvalidOperationException。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::TrySolve`（方法）

```cpp
bool TrySolve(const Matrix& rightHandSide, Matrix& result) const
```

解 A·x = b（b 为 n×1 列向量）；奇异时返回 false。

- 参数 `rightHandSide`：右端项，必须是 n×1。
- 参数 `result`：输出：解向量（n×1）。
- 返回：是否求解成功。
#### `Matrix::Solve`（方法）

```cpp
Matrix Solve(const Matrix& rightHandSide) const
```

解 A·x = b；奇异时抛 InvalidOperationException。

- 参数 `rightHandSide`：右端项，必须是 n×1。
- 返回：解向量。
#### `Matrix::ApproximatelyEquals`（方法）

```cpp
bool ApproximatelyEquals(const Matrix& other, const T& tolerance) const noexcept
```

按绝对容差逐元素比较。

- 参数 `other`：另一个矩阵。
- 参数 `tolerance`：允许的最大绝对误差。
- 返回：全部元素都在容差内时为 true。
#### `Matrix::operator`（方法）

```cpp
bool operator==(const Matrix& other) const noexcept
```

精确相等（逐元素 ==）。

- 参数 `other`：另一个矩阵。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Matrix::operator`（方法）

```cpp
bool operator!=(const Matrix& other) const noexcept
```

精确不等。

- 参数 `other`：另一个矩阵。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Mathematics/MatrixDecomposition.h

#### `LuResult`（类型）

```cpp
struct LuResult {
```

带主元的 LU 分解结果。

#### `LuResult::Lower`（字段）

```cpp
Matrix<T> Lower
```

单位下三角 L。

#### `LuResult::Upper`（字段）

```cpp
Matrix<T> Upper
```

上三角 U。

#### `LuResult::Pivots`（字段）

```cpp
Collections::List<SizeType> Pivots
```

行置换：结果满足 P·A = L·U，P 把原第 Pivots[i] 行放到第 i 行。

#### `LuResult::Zero`（方法）

```cpp
T Determinant = ScalarTraits<T>::Zero()
```

行列式（含置换符号）。

#### `LuResult::Success`（字段）

```cpp
bool Success = false
```

分解是否成功。

#### `CholeskyResult`（类型）

```cpp
struct CholeskyResult {
```

Cholesky 分解结果。

#### `CholeskyResult::Lower`（字段）

```cpp
Matrix<T> Lower
```

下三角 L，满足 L·Lᵀ = A。

#### `CholeskyResult::Success`（字段）

```cpp
bool Success = false
```

分解是否成功。

#### `QrResult`（类型）

```cpp
struct QrResult {
```

QR 分解结果。

#### `QrResult::Q`（字段）

```cpp
Matrix<T> Q
```

正交矩阵 Q（m×m）。

#### `QrResult::R`（字段）

```cpp
Matrix<T> R
```

上三角矩阵 R（m×n）。

#### `EigenResult`（类型）

```cpp
struct EigenResult {
```

对称矩阵特征分解结果。

#### `EigenResult::Vectors`（字段）

```cpp
Matrix<T> Vectors
```

特征向量矩阵，第 k 列对应 Values[k]。

#### `EigenResult::Values`（字段）

```cpp
Collections::List<T> Values
```

降序特征值。

#### `EigenResult::Sweeps`（字段）

```cpp
SizeType Sweeps
```

执行的旋转扫描轮数。

#### `MatrixDecomposition`（类型）

```cpp
class MatrixDecomposition final {
```

矩阵分解静态门面。

#### `MatrixDecomposition::TryLu`（方法）

```cpp
static bool TryLu(const Matrix<T>& matrix, LuResult<T>& result)
```

尝试部分主元 LU 分解。

- 参数 `matrix`：方阵。
- 参数 `result`：结果输出。
- 返回：非奇异时 true。
#### `MatrixDecomposition::LuDecompose`（方法）

```cpp
static LuResult<T> LuDecompose(const Matrix<T>& matrix)
```

部分主元 LU 分解；奇异时抛异常。

- 参数 `matrix`：方阵。
- 返回：分解结果。
#### `MatrixDecomposition::SolveLu`（方法）

```cpp
static Collections::List<T> SolveLu( const LuResult<T>& decomposition, const Collections::List<T>& right)
```

用 LU 结果解线性方程组 A·x = b。

- 参数 `decomposition`：LU 分解结果。
- 参数 `right`：右端向量。
- 返回：解向量。
#### `MatrixDecomposition::TryCholesky`（方法）

```cpp
static bool TryCholesky(const Matrix<T>& matrix, CholeskyResult<T>& result)
```

尝试 Cholesky 分解。

- 参数 `matrix`：对称矩阵。
- 参数 `result`：结果输出。
- 返回：正定时 true。
#### `MatrixDecomposition::Cholesky`（方法）

```cpp
static CholeskyResult<T> Cholesky(const Matrix<T>& matrix)
```

Cholesky 分解；非正定时抛异常。

- 参数 `matrix`：对称正定矩阵。
- 返回：分解结果。
#### `MatrixDecomposition::HouseholderQr`（方法）

```cpp
static QrResult<T> HouseholderQr(const Matrix<T>& matrix)
```

Householder 反射 QR 分解（要求行数 ≥ 列数）。

- 参数 `matrix`：m×n 矩阵，m ≥ n。
- 返回：Q（m×m）与 R（m×n）。
#### `MatrixDecomposition::JacobiEigen`（方法）

```cpp
static EigenResult<T> JacobiEigen(const Matrix<T>& matrix, SizeType maxSweeps = 100)
```

对称矩阵的 Jacobi 特征分解（全部特征值与特征向量）。

- 参数 `matrix`：实对称方阵。
- 参数 `maxSweeps`：最大扫描轮数。
- 返回：降序特征对。
## ASL/Mathematics/MatrixDiagExtract.h

#### `MatrixDiagExtract`（类型）

```cpp
class MatrixDiagExtract final {
```

主对角线提取工具。

#### `MatrixDiagExtract::MatrixDiagExtract`（方法）

```cpp
MatrixDiagExtract()
```

静态类，禁止实例化。

#### `MatrixDiagExtract::Extract`（方法）

```cpp
static void Extract(const double* data, SizeType rows, SizeType cols, double* output) noexcept
```

提取主对角线到输出数组（长度取 rows 与 cols 较小值）。

- 参数 `data`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `MatrixDiagExtract::ExtractRow`（方法）

```cpp
static void ExtractRow(const double* data, SizeType cols, SizeType row, double* output) noexcept
```

复制指定行到输出数组。

- 参数 `data`：行主序矩阵。
- 参数 `cols`：列数。
- 参数 `row`：行号。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `MatrixDiagExtract::ExtractCol`（方法）

```cpp
static void ExtractCol(const double* data, SizeType rows, SizeType cols, SizeType col, double* output) noexcept
```

复制指定列到输出数组。

- 参数 `data`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `col`：列号。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `MatrixDiagExtract::DiagonalLength`（方法）

```cpp
static SizeType DiagonalLength(SizeType rows, SizeType cols) noexcept
```

主对角线元素个数。

- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：对角线长度。
## ASL/Mathematics/MatrixFunctions.h

#### `MatrixFunctionResult`（类型）

```cpp
struct MatrixFunctionResult {
```

矩阵函数的结果载体：成功标志、错误说明与诊断量。

- 类型参数 `T`：标量类型，默认 Float64。
#### `MatrixFunctionResult::Value`（字段）

```cpp
Matrix<T> Value
```

函数值矩阵；失败时为空矩阵。

#### `MatrixFunctionResult::Success`（字段）

```cpp
bool Success = false
```

是否成功。

#### `MatrixFunctionResult::Error`（字段）

```cpp
String Error
```

失败原因（成功时为空串）。

#### `MatrixFunctionResult::Iterations`（字段）

```cpp
SizeType Iterations
```

expm 的缩放次数 s；其他函数为迭代/开方次数。

#### `MatrixFunctionResult::Overflow`（字段）

```cpp
bool Overflow = false
```

expm 专用：结果是否发生溢出（值为 ±inf 或 NaN）。

#### `MatrixFunctions`（类型）

```cpp
class MatrixFunctions final {
```

实方阵函数（指数 / 对数 / 平方根）的静态门面。

- 类型参数 `T`：标量类型，默认 Float64。
- 说明：全部接口为静态、纯函数式：不修改入参，不持有状态。失败通过返回值报告， 便于在无异常策略下使用。expm 的精度目标是与 scipy.linalg.expm 一致 （相对误差 1e-13 量级），sqrtm/logm 在主根定义下 1e-14 量级。
#### `MatrixFunctions::MatrixFunctions`（方法）

```cpp
MatrixFunctions()
```

构造 `MatrixFunctions`：按参数初始化实例。

#### `MatrixFunctions::Expm`（方法）

```cpp
static MatrixFunctionResult<T> Expm(const Matrix<T>& matrix)
```

计算矩阵指数 expm(A)。

- 参数 `matrix`：实方阵 A。
- 返回：结果结构体；失败时 Success = false 且 Value 为空。
- 说明：缩放平方 + [13/13] Padé。缩放次数取满足「缩放后矩阵的 A² 范数」落在 Padé 有效区间内的最小 s（Higham 2005 表 2.3 的 θ13 判据）。 只看 ||A|| 是不够的：A = [[0,1,0,0],[0,0,1,0],[0,0,0,1],[0,0,0,0]] 的 1-范数是 1（不缩放），但 A² 已经是 1 量级、A³ 也非零， 只有用 |||A||| = ||A|| + ||A²||/2 这类组合才能正确判s。 对 ||A|| = 0 直接返回单位阵。s ≤ 63，足够覆盖 exp(±700) 的范围。
#### `MatrixFunctions::Sqrtm`（方法）

```cpp
static MatrixFunctionResult<T> Sqrtm(const Matrix<T>& matrix)
```

计算矩阵主平方根 sqrtm(A)。

- 参数 `matrix`：实方阵 A。
- 返回：结果结构体；无实主平方根时 Success = false。
- 说明：三条路径，按精度从高到低： 1) 数值对称 —— JacobiEigen 对角化，A = V·Λ·Vᵀ，结果严格对称； 2) 实谱 —— 实特征分解 A = V·Λ·V⁻¹，适用于可对角化且特征值皆实的矩阵； 3) 2×2 复共轭块 —— 闭式求主根（复共轭对的平方根仍是实的 2×2 块）。 其他情形（n ≥ 3 且含复谱）明确失败：真正的实主平方根需要实 Schur 形式的块递推，本实现不假装支持。
#### `MatrixFunctions::Logm`（方法）

```cpp
static MatrixFunctionResult<T> Logm(const Matrix<T>& matrix)
```

计算矩阵主对数 logm(A)。

- 参数 `matrix`：实方阵 A，要求可逆。
- 返回：结果结构体；无实对数时 Success = false。
- 说明：与 sqrtm 同一路线：A = V·Λ·V⁻¹ ⇒ log A = V·diag(log λ)·V⁻¹。 只接受**正实**谱（负实特征值没有实对数；零特征值没有对数）。 对称输入走对角化，结果保持对称。
#### `MatrixFunctions::ExpmScaled`（方法）

```cpp
static MatrixFunctionResult<T> ExpmScaled(const Matrix<T>& matrix, Float64 time)
```

计算 expm(A·t)，连续时间状态转移矩阵的常用形式。

- 参数 `matrix`：实方阵 A（系统矩阵）。
- 参数 `time`：标量时间 t。
- 返回：结果结构体。
- 说明：直接把 A 的每个元素乘以 t 再走 Expm，比「先 expm 再逐元素求幂」更稳 （后者在 t 很大时会把中间误差指数放大）。t = 0 返回单位阵。
## ASL/Mathematics/MatrixRowDot.h

#### `MatrixRowDot`（类型）

```cpp
class MatrixRowDot final {
```

行点积工具。

#### `MatrixRowDot::MatrixRowDot`（方法）

```cpp
MatrixRowDot()
```

静态类，禁止实例化。

#### `MatrixRowDot::Compute`（方法）

```cpp
static double Compute(const double* data, SizeType cols, SizeType rowA, SizeType rowB) noexcept
```

计算两行逐元素点积。

- 参数 `data`：行主序矩阵。
- 参数 `cols`：列数。
- 参数 `rowA`：第一行。
- 参数 `rowB`：第二行。
- 返回：点积结果。
#### `MatrixRowDot::SelfDot`（方法）

```cpp
static double SelfDot(const double* data, SizeType cols, SizeType row) noexcept
```

计算某一行与自身的点积。

- 参数 `data`：行主序矩阵。
- 参数 `cols`：列数。
- 参数 `row`：行号。
- 返回：自点积。
#### `MatrixRowDot::DotVector`（方法）

```cpp
static double DotVector(const double* row, const double* vector, SizeType length) noexcept
```

行向量与独立向量点积。

- 参数 `row`：行向量。
- 参数 `vector`：独立向量。
- 参数 `length`：长度。
- 返回：点积。
#### `MatrixRowDot::Orthogonal`（方法）

```cpp
static bool Orthogonal(const double* data, SizeType cols, SizeType rowA, SizeType rowB) noexcept
```

判定两行是否近似正交（点积绝对值小于 1e-9）。

- 参数 `data`：行主序矩阵。
- 参数 `cols`：列数。
- 参数 `rowA`：第一行。
- 参数 `rowB`：第二行。
- 返回：正交返回 true。
## ASL/Mathematics/MatrixScaleInPlace.h

#### `MatrixScaleInPlace`（类型）

```cpp
class MatrixScaleInPlace final {
```

矩阵原地缩放工具。

#### `MatrixScaleInPlace::MatrixScaleInPlace`（方法）

```cpp
MatrixScaleInPlace()
```

静态类，禁止实例化。

#### `MatrixScaleInPlace::Apply`（方法）

```cpp
static void Apply(double* data, SizeType count, double factor) noexcept
```

原地按 factor 缩放矩阵全部元素。

- 参数 `data`：矩阵首地址。
- 参数 `count`：元素总数。
- 参数 `factor`：缩放系数。
- 返回：无返回值。
#### `MatrixScaleInPlace::ScaleRow`（方法）

```cpp
static void ScaleRow(double* data, SizeType cols, SizeType row, double factor) noexcept
```

原地缩放指定行。

- 参数 `data`：行主序矩阵。
- 参数 `cols`：列数。
- 参数 `row`：行号。
- 参数 `factor`：缩放系数。
- 返回：无返回值。
#### `MatrixScaleInPlace::Negate`（方法）

```cpp
static void Negate(double* data, SizeType count) noexcept
```

原地取反全部元素。

- 参数 `data`：矩阵首地址。
- 参数 `count`：元素总数。
- 返回：无返回值。
#### `MatrixScaleInPlace::Sum`（方法）

```cpp
static double Sum(const double* data, SizeType count) noexcept
```

计算矩阵元素总和。

- 参数 `data`：矩阵首地址。
- 参数 `count`：元素总数。
- 返回：元素总和。
## ASL/Mathematics/MatrixTraceLite.h

#### `MatrixTraceLite`（类型）

```cpp
class MatrixTraceLite final {
```

方阵迹工具。

#### `MatrixTraceLite::MatrixTraceLite`（方法）

```cpp
MatrixTraceLite()
```

静态类，禁止实例化。

#### `MatrixTraceLite::Compute`（方法）

```cpp
static double Compute(const double* data, SizeType rows, SizeType cols) noexcept
```

计算方阵主对角线元素之和；非方阵返回 0。

- 参数 `data`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：对角线之和。
#### `MatrixTraceLite::AntiDiagonal`（方法）

```cpp
static double AntiDiagonal(const double* data, SizeType n) noexcept
```

计算反对角线元素之和（n 阶方阵）。

- 参数 `data`：行主序矩阵。
- 参数 `n`：阶数。
- 返回：反对角线之和。
#### `MatrixTraceLite::IsSquare`（方法）

```cpp
static bool IsSquare(SizeType rows, SizeType cols) noexcept
```

判定行列数是否相等。

- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：方阵返回 true。
#### `MatrixTraceLite::MeanDiagonal`（方法）

```cpp
static double MeanDiagonal(const double* data, SizeType n) noexcept
```

主对角线均值；空矩阵返回 0。

- 参数 `data`：行主序矩阵。
- 参数 `n`：阶数。
- 返回：对角线均值。
## ASL/Mathematics/MinHash.h

#### `DeriveMinHash`（方法）

```cpp
inline UInt64 DeriveMinHash(UInt64 seededBase, UInt32 index) noexcept
```

由已混入 seed 的基值派生第 index 个 64 位 MinHash 值。 为什么用 i*GOLDEN：相邻 index 的乘积在模 2^64 下近似等距分布， 避免 i 的低位相关；Mix64 再消除乘法的线性结构，使 k 个哈希近似独立。 依据：Broder (1997) 要求哈希族 min-wise 独立；MMDS Ch.3 用 k 个 独立置换实现之，这里用整数域上的确定性混合替代随机置换。

- 参数 `seededBase`：已混入 seed 的 item 基哈希。
- 参数 `index`：哈希函数序号，范围 [0, k)。
- 返回：第 index 个哈希值，均匀分布于 UInt64 全域。
#### `MinHash`（类型）

```cpp
class MinHash final {
```

MinHash 摘要：以 O(k) 空间估计集合间的 Jaccard 相似度与包含度。 k 个位置各维护一个最小值；每个 item 都会更新全部 k 个位置， 因此「空」由内部标志判定，而不是把哨兵值 MAX 当作真实哈希 （理论上真实哈希也可能等于 MAX，用标志可避免误判为空）。 结构参数（k / seed）相同的实例才可互相 Merge 与比较。

- 类型参数 `T`：元素类型，必须由 ASL::Hash<T> 支持。库内已提供整数、浮点、指针、 std::string / string_view、const char* 等，以及可自行特化的扩展点。
#### `MinHash::MinHash`（方法）

```cpp
explicit MinHash(UInt32 numHashes = 128, UInt32 seed = 0x9E3779B9u) : minimums_(numHashes == 0u ? 1u : numHashes, std::numeric_limits<UInt64>::max()), seedMix_(ASL::Implementation::Mix64(static_cast<UInt64>(seed)))
```

构造空摘要。 k=0 没有估计意义且会导致除零，因此静默提升到 1； 这比抛异常更适合流式管线中的默认构造场景。 k 越大估计方差越小（标准差约 1/sqrt(k)），默认 128 给出约 9% 的 1σ。

- 参数 `numHashes`：哈希函数个数 k。
- 参数 `seed`：种子，决定整族哈希；同 item + 同 seed 必得同结果。
#### `MinHash::Add`（方法）

```cpp
void Add(const T& item)
```

加入一个元素：更新全部 k 个位置的最小值。 为什么重复加入同一元素结果不变：min 是幂等的， 这正是 MinHash 可用于集合（而非多重集）的原因，也是 Merge 可交换的前提。

- 参数 `item`：待加入元素。
#### `MinHash::Merge`（方法）

```cpp
void Merge(const MinHash& other)
```

逐位置取 min 合并另一摘要，等价于把 other 的全部元素依次 Add 到本摘要。 依据 MMDS Ch.3：min 操作可结合、可交换，因此适合 MapReduce 式分片预聚合。 若两者 k 不同，仅合并较短前缀（不同 k 的摘要在数学上不可比， 这里做防御性截断而不抛异常）；空 other 不改变本摘要。

- 参数 `other`：另一摘要，要求结构参数一致。
#### `MinHash::EstimateJaccard`（方法）

```cpp
Float64 EstimateJaccard(const MinHash& other) const
```

估计 Jaccard 相似度 |A∩B|/|A∪B|。 为什么是 count/k：每个位置相等的概率正是 J(A,B)（Broder 1997）， 故 k 个指示变量的平均值是 J 的无偏估计，标准差约 1/sqrt(k)。 任一集合为空时按定义返回 0（避免两空集全部「相等」得到 1 的假象）。

- 参数 `other`：另一摘要。
- 返回：[0,1] 内的 Jaccard 估计；空集返回 0。
#### `MinHash::EstimateContainment`（方法）

```cpp
Float64 EstimateContainment(const MinHash& other) const
```

估计本摘要对 other 的包含度 |A∩B|/|A|（A 为 *this）。 为什么用 count(相等)/count(minA<=minB)：minA<=minB 表示 A∪B 的 最小元素落在 A 中（概率 |A|/|A∪B|）；其中相等者落在 A∩B （概率 |A∩B|/|A∪B|）。两者相除消去 |A∪B| 得 |A∩B|/|A|。 若没有位置满足 minA<=minB（例如 B 真包含 A 且采样偏差），返回 0。

- 参数 `other`：另一摘要 B。
- 返回：[0,1] 内的包含度估计；空集返回 0。
#### `MinHash::HashCount`（方法）

```cpp
UInt32 HashCount() const noexcept
```

返回哈希函数个数 k。构造时 k=0 会被提升到 1，故恒 >= 1。

- 返回：位置数 k。
#### `MinHash::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否尚未加入任何元素。独立于哨兵值判定，避免哈希恰为 MAX 的误判。

- 返回：空摘要返回 true。
#### `MinHash::ValueAt`（方法）

```cpp
UInt64 ValueAt(SizeType index) const noexcept
```

读取第 index 个位置上的最小哈希值。

- 参数 `index`：位置下标，必须小于 `HashCount`。
- 返回：该位置的最小哈希值；越界时返回 0。
- 说明：分带式 LSH（见 `Algorithms/LocalitySensitive.h`）需要逐位置读取签名才能 计算每个 band 的键，所以这里必须有一个只读访问器 —— 否则调用方只能 通过 `EstimateJaccard` 拿到相似度，拿不到签名本身。 该函数只读，不改变摘要状态。
## ASL/Mathematics/ModularArithmetic.h

#### `ModularArithmetic`（类型）

```cpp
class ModularArithmetic final {
```

64 位范围内的模算术算法：符号、模平方根、离散对数、整数分解。

- 说明：所有函数都是静态的、无状态的，可并发调用。 模数一律要求落在 `[1, 2^64)`；模数为 0 时所有函数都返回失败， 而不是像某些实现那样静默地把模 0 当成模 2^64。
#### `ModularArithmetic::ModularArithmetic`（方法）

```cpp
ModularArithmetic()
```

禁止实例化。

#### `ModularArithmetic::MultiplyMod`（方法）

```cpp
static UInt64 MultiplyMod(UInt64 left, UInt64 right, UInt64 modulus) noexcept
```

模乘，用 128 位中间量避免溢出。

- 参数 `left`：左因子。
- 参数 `right`：右因子。
- 参数 `modulus`：模数，必须非零。
- 返回：left·right mod modulus；模数为 0 时返回 0。
- 说明：直接写 `left * right % modulus` 在 64 位下几乎必然溢出： 两个 10^18 相乘是 10^36，远超 1.8×10^19。 乘积用 `ASL::UInt128` 承接（来自 `Int128.h`）。这个别名在 clang / gcc 上是原生 `__int128`，在 MSVC 上是可移植结构体， 所以本函数在两条后端上都能编译 —— 直接写 `unsigned __int128` 会让整个头在 MSVC 上无法通过编译。 模数为 2 时两个 64 位因子各自先取模，乘积最大 1，仍在 64 位内； 但为了不给调用方留下「小模数就走快路径」的隐式分支，这里统一走 128 位。
#### `ModularArithmetic::PowerMod`（方法）

```cpp
static UInt64 PowerMod(UInt64 base, UInt64 exponent, UInt64 modulus) noexcept
```

模幂。

- 参数 `base`：底数（可大于模数）。
- 参数 `exponent`：指数。
- 参数 `modulus`：模数，必须非零。
- 返回：base^exponent mod modulus；模数为 0 时返回 0。
- 说明：指数为 0 时返回 `1 % modulus`：模数为 1 时是 0，其余是 1。 这一点很重要 —— 若一律返回 1，模 1 的运算会算出一个超出取值的答案。
#### `ModularArithmetic::Gcd`（方法）

```cpp
static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
```

最大公约数。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：gcd(left, right)；任一为 0 时返回另一个。
#### `ModularArithmetic::ExtendedGcd`（方法）

```cpp
static UInt64 ExtendedGcd(UInt64 a, UInt64 b, Int128& x, Int128& y) noexcept
```

扩展欧几里得，求 `a·x + b·y = gcd`。

- 参数 `a`：第一个数。
- 参数 `b`：第二个数。
- 参数 `x`：输出：a 的系数。
- 参数 `y`：输出：b 的系数。
- 返回：gcd(a, b)。
- 说明：系数用 `ASL::Int128` 承接：迭代过程中 |x|、|y| 可能超过 64 位有符号范围 （例如处理接近 2^64 的输入时），用 Int64 会静默回绕，回绕后的系数 代入验证仍然「看起来」成立，错误极难发现。 同样地，`Int128` 取自 `Int128.h`，在 MSVC 上是可移植结构体， 因此不需要写 `#if ASL_HAS_INT128` 分支。
#### `ModularArithmetic::LegendreSymbol`（方法）

```cpp
static int LegendreSymbol(UInt64 value, UInt64 prime) noexcept
```

Legendre 符号 (a / p)，要求 p 是奇素数。

- 参数 `value`：被判断的数。
- 参数 `prime`：奇素数模数。
- 返回：1（二次剩余）、−1（非剩余）或 0（a ≡ 0）。
- 说明：对素数模直接用欧拉判据 `a^{(p−1)/2} mod p`：这是**定义**， 因此不会因为算法细节出错。注意把结果由「模 p 的余数」翻译成 1 / −1 / 0 —— 直接返回 `p−1` 会让调用方拿到一个不是 −1 的数。 参数为偶素数 2 时按约定返回 0（Legendre 符号只对奇素数定义）。
#### `ModularArithmetic::JacobiSymbol`（方法）

```cpp
static int JacobiSymbol(UInt64 value, UInt64 modulus) noexcept
```

Jacobi 符号 (a / n)，n 为任意正奇数。

- 参数 `value`：被判断的数。
- 参数 `modulus`：正奇数模数。
- 返回：1、−1 或 0；参数非法（n 为偶数或 0）时返回 0。
- 说明：用二次互反律的迭代版本，O(log²n) 次基本运算，**不要求 n 是素数**。 这一点是它相对 Legendre 符号的全部价值：分解前的约简、二次筛法的 筛选步骤都必须在合数模上做。 三个要点，任何一个写错都会得到「看起来是 ±1」的错值： 消去因子 2 时，若当前 n ≡ 3 或 5 (mod 8) 则符号取反； 交换 a 与 n 时，若两者都 ≡ 3 (mod 4) 则符号取反； 结束时若 n == 1 返回累积符号，否则返回 0（说明 gcd > 1）。 返回 0 的情形是「a 与 n 不互素」，而不是「算不出来」。
#### `ModularArithmetic::ModularSqrt`（方法）

```cpp
static bool ModularSqrt(UInt64 value, UInt64 prime, UInt64& root) noexcept
```

求 `x² ≡ value (mod prime)` 的一个解（Tonelli–Shanks）。

- 参数 `value`：被开方的数。
- 参数 `prime`：奇素数模数。
- 参数 `root`：输出：一个平方根，落在 `[0, prime)`。
- 返回：存在解返回 true；value 不是二次剩余或 p 不是奇素数返回 false。
- 说明：三个分支，缺一不可： `value ≡ 0`：根就是 0； `prime ≡ 3 (mod 4)`：直接 `value^{(p+1)/4}`，一步到位； 其余情形走完整的 Tonelli–Shanks 循环。 只实现最后那个循环也能算前两种，但会慢一个数量级 —— 实际用到的素数里 (mod 4) 为 3 的占一半，跳过这个分支很亏。 返回的是**较小的那个根**（`min(r, p−r)`）。这不是数学上的必然， 而是为了可复现：否则同一个输入在不同实现间可能给出互补的两个根， 让「结果是否一致」这类断言变得毫无意义。
#### `ModularArithmetic::IntegerSqrt`（方法）

```cpp
static UInt64 IntegerSqrt(UInt64 value) noexcept
```

不大于 的最大整数平方根。

- 参数 `value`：非负数。
- 返回：floor(sqrt(value))，对全部 64 位输入精确。
- 说明：用牛顿迭代，但从**上方**逼近再逐步下降：初值取 2 的最高次幂， 保证初值 >= 真值，迭代单调下降，不会在两个值之间来回震荡 （浮点版 sqrt 转整数的常见毛病）。 中间量 `root + value / root` 可能达到 2^33 量级， 用 UInt64 承接不会溢出；但若写成 `(root + value/root) / 2` 的 展开形式 `root/2 + value/(2*root)`，两边的截断会引入偏差， 在平方数附近差 1。这里保持原样不做代数变形。
#### `ModularArithmetic::TryPerfectSquare`（方法）

```cpp
static bool TryPerfectSquare(UInt64 value, UInt64& root) noexcept
```

判断是否为完全平方数，并给出平方根。

- 参数 `value`：待判断的数。
- 参数 `root`：输出：若为完全平方数则给出平方根。
- 返回：是完全平方数返回 true。
#### `ModularArithmetic::DiscreteLog`（方法）

```cpp
static bool DiscreteLog(UInt64 generator, UInt64 target, UInt64 modulus, UInt64& exponent) noexcept
```

求 `generator^x ≡ target (mod modulus)` 的最小非负解（baby-step giant-step）。

- 参数 `generator`：底数。
- 参数 `target`：目标值。
- 参数 `modulus`：模数，必须大于 1。
- 参数 `exponent`：输出：最小的非负指数。
- 返回：有解返回 true；无解或参数非法返回 false。
- 说明：BSGS 把搜索空间切成 `m = ceil(sqrt(modulus))` 两块： 先存下 `generator^j`（j < m）的表，再枚举 `target · (generator^{−m})^i` 去表里查。相遇时 `x = i·m + j`。复杂度 O(sqrt(modulus)) 次模乘与一次查表。 两个实现细节决定了正确性： 只对**互素**的底数求逆。若 gcd(generator, modulus) != 1， generator 在模 modulus 下没有逆，整条推导不成立 —— 此时必须返回 false，而不是拿一个不存在的逆硬算。 命中多个 j 时取**最小**的 x。表里按 j 升序插入、遇到第一个 命中就返回，配合「i 从 0 开始」即可保证最小性。 表用扁平数组 + 线性探测的开放寻址，而不是 `Dictionary`： 这里的表大小已知且固定（sqrt(modulus) 量级），开放寻址没有指针追逐， 常数小得多，而 BSGS 的性能几乎完全由这张表决定。
#### `ModularArithmetic::IsPrime`（方法）

```cpp
static bool IsPrime(UInt64 candidate) noexcept
```

Miller–Rabin 确定性素数判定（64 位全域）。

- 参数 `candidate`：待判定数。
- 返回：是素数返回 true。
- 说明：用前 12 个素数作基。这组基对 `n < 3.3×10^24` 是**确定性**的， 因此对全部 64 位整数（上限约 1.8×10^19）不存在伪素数。 写成 2 的幂分解 + 平方探测的标准形式： `n−1 = d·2^s`，对每个基 a 检查 `a^d ≡ 1` 或存在 `r < s` 使 `a^{d·2^r} ≡ −1`。少检查一端的实现会把 一些合数判成素数（例如把 r 的范围写成 `r <= s` 就恒真）。
#### `ModularArithmetic::PollardRho`（方法）

```cpp
static bool PollardRho(UInt64 value, UInt64& factor) noexcept
```

Pollard rho（Brent 变体）求一个非平凡因子。

- 参数 `value`：待分解的合数，必须大于 1 且已知不是素数。
- 参数 `factor`：输出：一个非平凡因子 `1 < factor < value`。
- 返回：找到返回 true。
- 说明：Brent 变体相对原版 rho 的两处改进都在这里体现： 龟兔用「按 2 的幂重定基准」而不是每步都推进两者， 把 gcd 次数从每步一次降到每个倍周期一次； gcd 之前先累积一段乘积再一次性求 gcd —— 这是真正的加速点， 但如果累积太久，一旦中途出现与 n 共享因子的乘积就会「一次性 把所有因子都吃进去」，反而拿不到单个因子。所以累积长度 必须有限（这里取 128），这是本函数唯一需要权衡的常数。 多项式常数 c 从一个固定序列里取，遇到「c 选得不好导致立即退化」 就换下一个。用固定序列而不是随机数，是为了让失败可复现 —— 随机化会让偶发的慢路径变成不可重现的测试抖动。
#### `ModularArithmetic::Factorize`（方法）

```cpp
static bool Factorize(UInt64 value, Collections::List<UInt64>& factors)
```

把 完整分解成素因子（升序，含重数）。

- 参数 `value`：待分解的数。
- 参数 `factors`：输出：素因子列表，升序排列并保留重数。
- 返回：成功返回 true；value 为 0 或 1 时返回 false 且列表为空。
- 说明：先用小素数试除快速剥掉绝大多数因子，剩下的部分若仍是合数就交给 Pollard rho。这个「先试除再 rho」的组合很关键：rho 的常数不小， 对小因子反而是浪费；而试除对 10^18 量级的半素数完全无能为力。 两者互补才构成实用的分解器。 递归深度受素因子个数限制（64 位最多 63 个因子），不会爆栈。 结果最后排序：调用方拿到的大多是「按发现顺序」的乱序列表， 不排序会让任何「分解结果是否相同」的比对失去意义。
## ASL/Mathematics/ModularPolynomial.h

#### `ModularPolynomial`（类型）

```cpp
class ModularPolynomial final {
```

模 998244353 多项式运算。

#### `ModularPolynomial::Modulus`（字段）

```cpp
static constexpr UInt32 Modulus = 998244353u
```

模数。

#### `ModularPolynomial::PrimitiveRoot`（字段）

```cpp
static constexpr UInt32 PrimitiveRoot = 3u
```

原根。

#### `ModularPolynomial::Coefficients`（别名）

```cpp
using Coefficients = std::vector<UInt32>
```

系数序列。

#### `ModularPolynomial::ModularPolynomial`（方法）

```cpp
ModularPolynomial()
```

构造 `ModularPolynomial`：按参数初始化实例。

#### `ModularPolynomial::Trim`（方法）

```cpp
static void Trim(Coefficients& values)
```

去尾零。

#### `ModularPolynomial::Add`（方法）

```cpp
static Coefficients Add(const Coefficients& left, const Coefficients& right)
```

加法。

#### `ModularPolynomial::Subtract`（方法）

```cpp
static Coefficients Subtract(const Coefficients& left, const Coefficients& right)
```

减法。

#### `ModularPolynomial::MultiplyNaive`（方法）

```cpp
static Coefficients MultiplyNaive(const Coefficients& left, const Coefficients& right)
```

朴素乘法（小规模/对照）。

#### `ModularPolynomial::Multiply`（方法）

```cpp
static Coefficients Multiply(const Coefficients& left, const Coefficients& right)
```

NTT 乘法。

- 参数 `left`：左多项式。
- 参数 `right`：右多项式。
- 返回：乘积；超出 NTT 长度上限时返回空。
#### `ModularPolynomial::Derivative`（方法）

```cpp
static Coefficients Derivative(const Coefficients& values)
```

导数。

#### `ModularPolynomial::Evaluate`（方法）

```cpp
static UInt32 Evaluate(const Coefficients& values, UInt32 x)
```

Horner 求值。

## ASL/Mathematics/NetworkFlow.h

#### `MaxFlowResult`（类型）

```cpp
struct MaxFlowResult final {
```

类型 `MaxFlowResult`：职责与用法见下列公开成员。

#### `MaxFlowResult::Augmentations`（字段）

```cpp
UInt64 Augmentations
```

增广次数：一次成功推流记一次。

#### `MaxFlowResult::Phases`（字段）

```cpp
UInt64 Phases
```

阶段数。Dinic 记分层轮数，Edmonds-Karp 记 BFS 次数， Push-Relabel 记重标号次数，跨内核比较时没有意义。

#### `MinCostFlowResult`（类型）

```cpp
struct MinCostFlowResult final {
```

最小费用流结果。

- 类型参数 `T`：容量与费用类型。
#### `MinCostFlowResult::Iterations`（字段）

```cpp
UInt64 Iterations
```

最短路迭代次数（每次迭代推一条增广路）。

#### `MinCostFlowResult::Feasible`（字段）

```cpp
bool Feasible = false
```

是否可行：源点可达负环或未达到目标流量时为 false。

#### `BipartiteMatchingResult`（类型）

```cpp
struct BipartiteMatchingResult final {
```

二部图匹配结果。

#### `BipartiteMatchingResult::Size`（字段）

```cpp
Int32 Size
```

匹配边数。

#### `BipartiteMatchingResult::LeftMatch`（字段）

```cpp
Collections::List<Int32> LeftMatch
```

左侧每个顶点的匹配对象，未匹配为 -1。

#### `BipartiteMatchingResult::RightMatch`（字段）

```cpp
Collections::List<Int32> RightMatch
```

右侧每个顶点的匹配对象，未匹配为 -1。

#### `BipartiteMatchingResult::Augmentations`（字段）

```cpp
UInt64 Augmentations
```

成功翻转的增广路条数；两个实现都必须恰好等于 Size。

#### `BipartiteMatchingResult::Phases`（字段）

```cpp
UInt64 Phases
```

外层搜索次数：Hopcroft-Karp 为 BFS 分层轮数（O(√V)），Kuhn 为从空闲左点 发起的 DFS 次数（等于左侧顶点数）。比较两个实现的「找路开销」时看这个 字段，不要看 Augmentations —— 后者按定义恒等于匹配大小。

#### `GeneralMatchingResult`（类型）

```cpp
struct GeneralMatchingResult final {
```

一般图最大基数匹配结果。

#### `GeneralMatchingResult::Size`（字段）

```cpp
Int32 Size
```

匹配边数。

#### `GeneralMatchingResult::Match`（字段）

```cpp
Collections::List<Int32> Match
```

每个顶点的匹配对象，未匹配为 -1；长度等于顶点数。

#### `GeneralMatchingResult::Augmentations`（字段）

```cpp
UInt64 Augmentations
```

成功增广次数。

#### `GeneralMatchingResult::Contractions`（字段）

```cpp
UInt64 Contractions
```

花朵收缩次数（每次收缩记一次，用于观察算法工作量）。

#### `VertexCoverResult`（类型）

```cpp
struct VertexCoverResult final {
```

König 定理的分解结果：最小点覆盖与最大独立集。

#### `VertexCoverResult::Size`（字段）

```cpp
Int32 Size
```

最小点覆盖的大小，等于最大匹配数。

#### `VertexCoverResult::LeftCover`（字段）

```cpp
Collections::List<Int32> LeftCover
```

点覆盖里的左侧顶点（升序）。

#### `VertexCoverResult::RightCover`（字段）

```cpp
Collections::List<Int32> RightCover
```

点覆盖里的右侧顶点（升序）。

#### `VertexCoverResult::IndependentSet`（字段）

```cpp
Collections::List<Int32> IndependentSet
```

最大独立集，左侧顶点用原下标、右侧顶点用 `leftCount + j` 编号（升序）。

#### `VertexCoverResult::MatchingSize`（字段）

```cpp
Int32 MatchingSize
```

底层最大匹配的边数。

#### `FlowAudit`（类型）

```cpp
struct FlowAudit final {
```

流可行性审计结果。

#### `FlowAudit::CapacityOk`（字段）

```cpp
bool CapacityOk = true
```

容量约束是否满足：0 ≤ flow ≤ capacity。

#### `FlowAudit::ConservationOk`（字段）

```cpp
bool ConservationOk = true
```

非源非汇节点是否守恒。

#### `FlowAudit::TerminalOk`（字段）

```cpp
bool TerminalOk = true
```

源点净流出是否等于报告值、汇点净流入是否等于报告值。

#### `FlowAudit::Violations`（字段）

```cpp
Int32 Violations
```

违约条目数（容量/守恒/端点合计）。

#### `FlowAudit::ReportedValue`（字段）

```cpp
Float64 ReportedValue = 0.0
```

调用方声明的流值。

#### `FlowAudit::ComputedValue`（字段）

```cpp
Float64 ComputedValue = 0.0
```

按边流量重算出的源点净流出。

#### `FlowAudit::Passed`（方法）

```cpp
bool Passed() const noexcept
```

三项检查是否全部通过。

- 返回：全部通过返回 true。
#### `BipartiteArc`（类型）

```cpp
struct BipartiteArc final {
```

二部图的一条边：左侧下标 → 右侧下标。

#### `BipartiteArc::Left`（字段）

```cpp
Int32 Left
```

左侧顶点下标。

#### `BipartiteArc::Right`（字段）

```cpp
Int32 Right
```

右侧顶点下标。

#### `UndirectedArc`（类型）

```cpp
struct UndirectedArc final {
```

一般图的一条无向边。

#### `UndirectedArc::First`（字段）

```cpp
Int32 First
```

端点 A。

#### `UndirectedArc::Second`（字段）

```cpp
Int32 Second
```

端点 B。

#### `FlowGraph`（类型）

```cpp
class FlowGraph final {
```

有向残量网络：容量、单位流费用、流量与最小割。

- 类型参数 `T`：容量与费用类型（整数或浮点）。
- 说明：每条 AddEdge 建立一对残量弧：正向弧剩余容量 = 容量，反向弧剩余容量 = 0。 边编号（AddEdge 的返回值）在整个网络生命周期内稳定，可直接用于 FlowOn / ResidualCapacity / EdgeCapacity 查询。容量类型只支持算术类型， 负容量与 NaN / ±∞ 一律拒绝。
#### `FlowGraph::CutResult`（类型）

```cpp
struct CutResult final {
```

最小割结果。

#### `FlowGraph::CutResult::SourceSide`（字段）

```cpp
Collections::List<Int32> SourceSide
```

割的源侧顶点（升序，含源点、不含汇点）。

#### `FlowGraph::CutResult::Capacity`（字段）

```cpp
Float64 Capacity = 0.0
```

割容量，等于最大流值。

#### `FlowGraph::FlowGraph`（方法）

```cpp
FlowGraph()
```

构造空网络（0 个顶点、0 条边）。

#### `FlowGraph::FlowGraph`（方法）

```cpp
explicit FlowGraph(SizeType nodeCount)
```

按顶点数构造没有边的网络。

- 参数 `nodeCount`：初始顶点数，超过 MaxNodeCount 时按 MaxNodeCount 截断。
#### `FlowGraph::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

顶点数。

- 返回：当前网络的顶点数。
#### `FlowGraph::EdgeCount`（方法）

```cpp
SizeType EdgeCount() const noexcept
```

原边数（不含反向弧；AddUndirectedEdge 记 2 条）。

- 返回：边编号的取值范围。
#### `FlowGraph::TotalCapacity`（方法）

```cpp
T TotalCapacity() const noexcept
```

所有容量的累加值。

- 返回：容量总和，可作为浮点容差的量级参考。
#### `FlowGraph::Clear`（方法）

```cpp
void Clear() noexcept
```

清空网络（顶点、边、费用、流量全部丢弃）。

#### `FlowGraph::ClearFlows`（方法）

```cpp
void ClearFlows() noexcept
```

把所有弧的剩余容量复位成原始容量（即流量清零）。

#### `FlowGraph::ContainsEdge`（方法）

```cpp
bool ContainsEdge(SizeType edgeId) const noexcept
```

边编号是否由本网络签发。

- 参数 `edgeId`：边编号。
- 返回：在本网络范围内返回 true。
#### `FlowGraph::IsValidEdge`（方法）

```cpp
static constexpr bool IsValidEdge(SizeType edgeId) noexcept
```

判断边编号是否是有效编号（不校验是否属于本网络）。

- 参数 `edgeId`：边编号。
- 返回：不是 InvalidEdge 时返回 true。
#### `FlowGraph::AddEdge`（方法）

```cpp
SizeType AddEdge(SizeType from, SizeType to, const T& capacity)
```

添加有向边（费用为零）。

- 参数 `from`：起点，按需自动扩展顶点数。
- 参数 `to`：终点，按需自动扩展顶点数。
- 参数 `capacity`：容量，必须有限且非负。
- 返回：边编号；容量非法或下标越界时返回 InvalidEdge。
#### `FlowGraph::AddEdge`（方法）

```cpp
SizeType AddEdge(SizeType from, SizeType to, const T& capacity, const T& cost)
```

添加带费用的有向边。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `capacity`：容量，必须有限且非负。
- 参数 `cost`：单位流费用，必须有限；无符号类型只接受零。
- 返回：边编号；参数非法时返回 InvalidEdge。
#### `FlowGraph::TryAddEdge`（方法）

```cpp
bool TryAddEdge(SizeType from, SizeType to, const T& capacity, SizeType& edgeId)
```

以 bool 语义添加有向边（负容量在此返回 false）。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `capacity`：容量，必须有限且非负。
- 参数 `edgeId`：成功时写入边编号，失败写入 InvalidEdge。
- 返回：添加成功返回 true。
#### `FlowGraph::TryAddEdgeWithCost`（方法）

```cpp
bool TryAddEdgeWithCost(SizeType from, SizeType to, const T& capacity, const T& cost, SizeType& edgeId)
```

以 bool 语义添加带费用的有向边。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `capacity`：容量，必须有限且非负。
- 参数 `cost`：单位流费用，必须有限；无符号类型只接受零。
- 参数 `edgeId`：成功时写入边编号，失败写入 InvalidEdge。
- 返回：添加成功返回 true，参数非法返回 false。
#### `FlowGraph::TryAddEdgePair`（方法）

```cpp
bool TryAddEdgePair(SizeType first, SizeType second, const T& forwardCapacity, const T& backwardCapacity, SizeType& forwardEdge, SizeType& backwardEdge)
```

同时添加一对反向有向边（各自独立容量，用于双向网络）。

- 参数 `first`：第一个端点。
- 参数 `second`：第二个端点。
- 参数 `forwardCapacity`：first → second 的容量。
- 参数 `backwardCapacity`：second → first 的容量。
- 参数 `forwardEdge`：成功时写入 first → second 的边编号。
- 参数 `backwardEdge`：成功时写入 second → first 的边编号。
- 返回：两条边都添加成功返回 true；否则不改动网络并返回 false。
#### `FlowGraph::AddUndirectedEdge`（方法）

```cpp
SizeType AddUndirectedEdge(SizeType first, SizeType second, const T& capacity)
```

添加无向边：落地为一对容量相同的反向弧。

- 参数 `first`：端点 A。
- 参数 `second`：端点 B。
- 参数 `capacity`：两个方向的容量（各自独立，不共享）。
- 返回：A → B 那条边的编号；参数非法时返回 InvalidEdge。
#### `FlowGraph::EdgeFrom`（方法）

```cpp
SizeType EdgeFrom(SizeType edgeId) const noexcept
```

边的起点。

- 参数 `edgeId`：边编号。
- 返回：起点下标；编号无效时返回 InvalidEdge。
#### `FlowGraph::EdgeTo`（方法）

```cpp
SizeType EdgeTo(SizeType edgeId) const noexcept
```

边的终点。

- 参数 `edgeId`：边编号。
- 返回：终点下标；编号无效时返回 InvalidEdge。
#### `FlowGraph::EdgeCapacity`（方法）

```cpp
T EdgeCapacity(SizeType edgeId) const noexcept
```

边的原始容量。

- 参数 `edgeId`：边编号。
- 返回：容量；编号无效时返回零。
#### `FlowGraph::EdgeCost`（方法）

```cpp
T EdgeCost(SizeType edgeId) const noexcept
```

边的单位流费用。

- 参数 `edgeId`：边编号。
- 返回：费用；编号无效时返回零。
#### `FlowGraph::ResidualCapacity`（方法）

```cpp
T ResidualCapacity(SizeType edgeId) const noexcept
```

边的剩余容量。

- 参数 `edgeId`：边编号。
- 返回：剩余容量；编号无效时返回零。
#### `FlowGraph::FlowOn`（方法）

```cpp
T FlowOn(SizeType edgeId) const noexcept
```

边上的当前流量。

- 参数 `edgeId`：边编号。
- 返回：容量减去剩余容量；编号无效时返回零。
#### `FlowGraph::SetCost`（方法）

```cpp
bool SetCost(SizeType edgeId, const T& cost) noexcept
```

改写边的单位流费用（已存在的流不受影响）。

- 参数 `edgeId`：边编号。
- 参数 `cost`：新的单位流费用，必须有限。
- 返回：写入成功返回 true；编号无效或费用非法返回 false。
#### `FlowGraph::MaxFlow`（方法）

```cpp
MaxFlowResult<T> MaxFlow(SizeType source, SizeType sink)
```

用 Dinic 求最大流（会先清空旧流）。

- 参数 `source`：源点。
- 参数 `sink`：汇点。
- 返回：最大流值、增广次数与分层轮数。
#### `FlowGraph::MinCut`（方法）

```cpp
CutResult MinCut(SizeType source, SizeType sink)
```

求最小割：先跑 Dinic，再按残量可达性划分源侧。

- 参数 `source`：源点。
- 参数 `sink`：汇点。
- 返回：割容量（等于最大流）与源侧顶点列表。
#### `FlowGraph::ResidualReachable`（方法）

```cpp
Collections::List<Int32> ResidualReachable(SizeType source) const
```

残量网络中从 source 出发可达的顶点（升序），用于 König 分解。

- 参数 `source`：起点；越界时返回空表。
- 返回：可达顶点下标列表。
#### `Dinic`（类型）

```cpp
class Dinic final {
```

Dinic 最大流：分层图 + 迭代 DFS + 当前弧优化。

- 类型参数 `T`：容量类型。
- 说明：每轮 BFS 建层次图，再用显式栈上的 DFS 求阻塞流（递归换迭代以避免深图 爆栈）。当前弧数组让每条弧在单个阶段内只被检查常数次，因此复杂度为 O(V²E)，单位容量图上 O(E·√E)。浮点容量下「剩余容量 > 0」是精确比较， 但残量是加减出来的，微小正值会让增广次数略多于理论值。
#### `Dinic::Run`（方法）

```cpp
static MaxFlowResult<T> Run(FlowGraph<T>& network, SizeType source, SizeType sink)
```

求最大流。

- 参数 `network`：残量网络，调用后其流被改写为该最大流。
- 参数 `source`：源点，越界或等于汇点时直接返回零值结果。
- 参数 `sink`：汇点。
- 返回：最大流值、增广次数与分层轮数。
#### `EdmondsKarp`（类型）

```cpp
class EdmondsKarp final {
```

Edmonds-Karp 最大流：每次 BFS 找一条边数最少的增广路。

- 类型参数 `T`：容量类型。
- 说明：与 Dinic 共用同一张残量网络，专门用于交叉验证；复杂度 O(V·E²)。
#### `EdmondsKarp::Run`（方法）

```cpp
static MaxFlowResult<T> Run(FlowGraph<T>& network, SizeType source, SizeType sink)
```

求最大流（覆盖式写入：先清零再增广）。

- 参数 `network`：残量网络，调用后其流被改写为该最大流。
- 参数 `source`：源点；越界或等于汇点时返回零值结果。
- 参数 `sink`：汇点。
- 返回：最大流值、增广次数与 BFS 轮数。
#### `PushRelabel`（类型）

```cpp
class PushRelabel final {
```

最高标号预流推进 + gap 启发式。

- 类型参数 `T`：容量类型。
- 说明：源点标号固定为 n 且不再变化，汇点永不进入活跃集，其余顶点按「最高标号优先」 推进余量。某标号的计数归零时，把标号严格介于该值与 n 之间的顶点抬到 n+1 （gap 启发式），使被困的余量必须沿残量弧回推给源点。推进与重标号都严格单调， 故必然终止；结束时除源汇外余量全为 0，按残量反算的流自动守恒。 复杂度 O(V²·√E)（最坏 O(V³)），仅作交叉验证内核。
#### `PushRelabel::Run`（方法）

```cpp
static MaxFlowResult<T> Run(FlowGraph<T>& network, SizeType source, SizeType sink)
```

求最大流（覆盖式写入：先清零再预流推进）。

- 参数 `network`：残量网络，调用后其流被改写为该最大流。
- 参数 `source`：源点；越界或等于汇点时返回零值结果。
- 参数 `sink`：汇点。
- 返回：最大流值；Augmentations 记推进次数，Phases 记重标号次数。
#### `MaxFlow`（方法）

```cpp
MaxFlowResult<T> FlowGraph<T>::MaxFlow(SizeType source, SizeType sink)
```

用 Dinic 计算最大流（覆盖式写入，旧流会被清零）。

- 参数 `source`：源点。
- 参数 `sink`：汇点。
- 返回：最大流值、增广次数与分层轮数；源点越界或等于汇点时返回零值结果。
#### `MinCut`（方法）

```cpp
typename FlowGraph<T>::CutResult FlowGraph<T>::MinCut(SizeType source, SizeType sink)
```

最小割：先跑最大流，再取残量网络中源点可达的顶点集合。

- 参数 `source`：源点。
- 参数 `sink`：汇点。
- 返回：割容量（等于最大流）与源侧顶点列表；下标越界时返回空结果。
#### `ValidateFlow`（方法）

```cpp
FlowAudit<T> ValidateFlow(const FlowGraph<T>& network, SizeType source, SizeType sink, const T& reportedValue, double relativeTolerance = 1e-9)
```

审计一条流：容量约束、中间点守恒、源汇净流与报告值一致。

- 参数 `network`：已写入流量的残量网络。
- 参数 `source`：源点；与汇点相同或越界时跳过端点检查。
- 参数 `sink`：汇点。
- 参数 `reportedValue`：调用方声明的流值。
- 参数 `relativeTolerance`：相对容差，乘以 (1 + 容量总和) 得绝对容差。
- 返回：三项检查的通过情况、违约计数与按边流量重算出的流值。
#### `MinCostMaxFlow`（类型）

```cpp
class MinCostMaxFlow final {
```

最小费用流：逐次最短路 + Johnson 势（Dijkstra），允许负费用边。

- 类型参数 `T`：容量与费用类型。
- 说明：逐次最短路要求每轮的 reduced cost（cost + pot[u] - pot[v]）非负，否则 Dijkstra 失效。这里的做法是：推流前先用一次 Bellman-Ford 从源点算出初始 势（把负费用边一次处理掉，顺带检出负环），之后每轮按 pot[v] += dist[v] 累积。初始势给出的是「从源点出发到各点的真实最短距离」，因此第一轮起全部 reduced cost 就非负，负费用边可以出现在初始图里。 负环判据：Bellman-Ford 在第 V 轮仍能松弛，或存在从源点可达的负环 —— 此时 最小费用问题无下界，返回 Feasible = false 且不推任何流。 整数费用全程只用加减与比较，结果精确；浮点费用的势会累积 O(迭代 × eps) 的偏差，最优性只在容差内成立。容量为 0 的边、自环、并行边都允许。
#### `MinCostMaxFlow::Run`（方法）

```cpp
static MinCostFlowResult<T> Run(FlowGraph<T>& network, SizeType source, SizeType sink)
```

求最小费用最大流（一直增广到无路可走）。

- 参数 `network`：残量网络，调用后其流被改写为最小费用最大流。
- 参数 `source`：源点。
- 参数 `sink`：汇点。
- 返回：流量、费用、迭代次数与可行性。
#### `MinCostMaxFlow::RunForFlow`（方法）

```cpp
static MinCostFlowResult<T> RunForFlow(FlowGraph<T>& network, SizeType source, SizeType sink, const T& targetFlow)
```

求指定流量的最小费用流；送不到目标流量时 Feasible = false。

- 参数 `network`：残量网络，调用后其流被改写为最小费用流。
- 参数 `source`：源点。
- 参数 `sink`：汇点。
- 参数 `targetFlow`：目标流量，必须非负，超出可达上限时按最大流处理并判不可行。
- 返回：实际流量（可能小于目标）、费用、迭代次数与可行性。
#### `MinCostMaxFlow::HasNegativeCycle`（方法）

```cpp
static bool HasNegativeCycle(const FlowGraph<T>& network, SizeType source)
```

检测从源点可达的负环（存在则最小费用问题无界）。

- 参数 `network`：待检查的残量网络，只看原始容量。
- 参数 `source`：起点；越界时返回 false。
- 返回：存在源点可达的负环返回 true。
#### `HopcroftKarp`（类型）

```cpp
class HopcroftKarp final {
```

Hopcroft-Karp 二部匹配：O(E·√V)，按最短增广路分层批量增广。

- 说明：每轮 BFS 从所有空闲左点出发，只沿「未匹配边 → 匹配边」交替前进，标出最短 增广路长度；随后 DFS 一次性找出该长度的极大增广路集合。单位容量二部图上 轮数为 O(√V)，因此比逐条找路的 Kuhn 少一个量级。左右两侧顶点各自从 0 编号，不共享下标空间；越界的边直接忽略而不是报错。
#### `HopcroftKarp::Solve`（方法）

```cpp
static BipartiteMatchingResult Solve(const Collections::List<BipartiteArc>& edges, Int32 leftCount, Int32 rightCount)
```

求最大匹配。

- 参数 `edges`：边表，Left / Right 都是各自侧的下标。
- 参数 `leftCount`：左侧顶点数，负数按 0 处理。
- 参数 `rightCount`：右侧顶点数，负数按 0 处理。
- 返回：匹配大小、两侧的匹配数组、增广路总数与 BFS 轮数。
#### `HopcroftKarp::CollectAdjacency`（方法）

```cpp
static void CollectAdjacency(const Collections::List<BipartiteArc>& edges, Int32 leftCount, Int32 rightCount, std::vector<std::vector<Int32>>& adjacency)
```

把边表转成左到右的邻接表，越界边被丢弃。

- 参数 `edges`：边表。
- 参数 `leftCount`：左侧顶点数。
- 参数 `rightCount`：右侧顶点数。
- 参数 `adjacency`：输出：左侧邻接表。
#### `KuhnMatching`（类型）

```cpp
class KuhnMatching final {
```

Kuhn 二部匹配：逐个左点找一条增广路，O(V·E)。

- 说明：用于与 Hopcroft-Karp 交叉验证匹配大小。每次只为一个空闲左点找任意一条 增广路，找到即翻转；增广次数因此远多于 Hopcroft-Karp，但匹配大小必须 完全相同。右侧访问标记按轮清空，因此单轮内每个右点只尝试一次。
#### `KuhnMatching::Solve`（方法）

```cpp
static BipartiteMatchingResult Solve(const Collections::List<BipartiteArc>& edges, Int32 leftCount, Int32 rightCount)
```

求最大匹配。

- 参数 `edges`：边表。
- 参数 `leftCount`：左侧顶点数，负数按 0 处理。
- 参数 `rightCount`：右侧顶点数，负数按 0 处理。
- 返回：匹配大小、两侧的匹配数组；增广次数按单条增广路计。
#### `BipartiteCover`（类型）

```cpp
class BipartiteCover final {
```

由 König 定理导出二部图最小点覆盖与最大独立集。

- 说明：构造 s→左（容量 1）、左→右（容量 1，仅对存在的边）、右→t（容量 1）的单位 容量网络；最小割给出最大匹配。记残量网络中源点可达集合为 R，则最小点覆盖 为 (左 \ R) ∪ (右 ∩ R)，最大独立集取补集。独立集里右侧顶点用 `leftCount + j` 编号，避免与左侧下标冲突。
#### `BipartiteCover::Solve`（方法）

```cpp
static VertexCoverResult Solve(const Collections::List<BipartiteArc>& edges, Int32 leftCount, Int32 rightCount)
```

求最小点覆盖与最大独立集。

- 参数 `edges`：边表，越界边被忽略。
- 参数 `leftCount`：左侧顶点数，负数按 0 处理。
- 参数 `rightCount`：右侧顶点数，负数按 0 处理。
- 返回：覆盖大小、两侧覆盖顶点、独立集与底层匹配大小。
#### `ResidualReachable`（方法）

```cpp
Collections::List<Int32> FlowGraph<T>::ResidualReachable(SizeType source) const
```

残量网络中从 source 出发可达的顶点集合。

- 参数 `source`：起点；越界时返回空表。
- 返回：可达顶点下标（升序，含 source 自身）。
#### `BlossomMatching`（类型）

```cpp
class BlossomMatching final {
```

一般图最大基数匹配：Edmonds 开花算法（交替森林 + 收缩），O(V³)。

- 说明：非二部图里增广路可能穿过奇环（花）。本实现沿用「交替森林 + 最近公共祖先 + 收缩」的经典形式：BFS 从空闲根长交替树，遇到两个外点之间的边就找到一朵 花，用 LCA 定位基点，把花内顶点重新挂到基点下并压回队列；收缩后找到的增广 路靠改写过的父指针自然展开。每次搜索 O(E·V)（收缩时重扫全部顶点），外层至多 V 个根，总 O(V³)。自环与重复边被 base 判定自然吸收，不改变结果。 已用 networkx 在 n ≤ 40 的随机图与若干奇环图（C5 / C7 / 两个花相连 / Petersen） 上逐例比对匹配大小，0 处不符。
#### `BlossomMatching::Solve`（方法）

```cpp
static GeneralMatchingResult Solve(const Collections::List<UndirectedArc>& edges, Int32 nodeCount)
```

求一般图最大基数匹配。

- 参数 `edges`：无向边表；自环被忽略，重复边不影响结果。
- 参数 `nodeCount`：顶点数，负数按 0 处理。
- 返回：匹配大小、每个顶点的匹配对象（-1 表示未匹配）、增广次数与收缩次数。
#### `TransportationResult`（类型）

```cpp
struct TransportationResult final {
```

运输问题结果：每对供应-需求之间的最优调运量。

- 类型参数 `T`：数量与费用类型。
#### `TransportationResult::Feasible`（字段）

```cpp
bool Feasible = false
```

是否求得最优解：供需为负、费用非有限、无可行流或检出负环时为 false。

#### `TransportationResult::Shipment`（字段）

```cpp
Collections::List<T> Shipment
```

调运矩阵，行主序，长度 supplierCount * consumerCount； 第 i 行第 j 列是供应商 i 运给客户 j 的数量。

#### `TransportationProblem`（类型）

```cpp
class TransportationProblem final {
```

运输问题：在供应 / 需求约束下最小化线性运费。

- 类型参数 `T`：数量与费用类型。
- 说明：建模为最小费用流：源点 → 供应商 i（容量 supply[i]，费用 0）、供应商 i → 客户 j（容量 min(supply[i], demand[j])，费用 cost[i][j]）、客户 j → 汇点 （容量 demand[j]，费用 0），随后跑指定目标流量的最小费用流。 路线容量取两端容量之较小值：这是任何可行解都取不到更大的紧上界，既不会 切断最优解，也避免了用「类型最大值」冒充无穷所引入的溢出风险。 供需不平衡时不额外补虚拟供需点，而是把目标流量定为 min(总供应, 总需求)， 这样结果里能直接读出 UnmetDemand / UnusedSupply。 负数的供应 / 需求被拒绝（返回 Feasible = false），费用可以为负。
#### `TransportationProblem::Solve`（方法）

```cpp
static TransportationResult<T> Solve(const Collections::List<T>& supply, const Collections::List<T>& demand, const Collections::List<T>& cost)
```

求解运输问题。

- 参数 `supply`：各供应商的可供量，必须非负，长度即供应商数。
- 参数 `demand`：各客户的需求量，必须非负，长度即客户数。
- 参数 `cost`：行主序费用矩阵，长度必须不少于 supply.Count() * demand.Count()。
- 返回：可行性、总调运量、最小运费、调运矩阵与未满足量。
#### `AssignmentFlowResult`（类型）

```cpp
struct AssignmentFlowResult final {
```

网络流版指派结果，用于与 Algorithms/AssignmentProblem.h 交叉验证。

- 类型参数 `T`：费用类型。
#### `AssignmentFlowResult::Feasible`（字段）

```cpp
bool Feasible = false
```

是否求得最优解。

#### `AssignmentFlowResult::Assigned`（字段）

```cpp
SizeType Assigned
```

完成指派的格子数，等于 min(rows, columns)（无损可行时）。

#### `AssignmentFlowResult::RowToColumn`（字段）

```cpp
Collections::List<Int32> RowToColumn
```

行到列的指派，长度为 rows；该行未被指派时为 -1。

#### `AssignmentByFlow`（类型）

```cpp
class AssignmentByFlow final {
```

用最小费用流求解矩形指派问题（匈牙利算法的独立交叉验证路径）。

- 类型参数 `T`：费用类型。
- 说明：首选解请用 ASL::Algorithms::AssignmentProblem（精确、O(n³)、零浮点）。本类 只做独立实现以便互相校验：建 s→行（容量 1）、行→列（容量 1，费用即代价）、 列→t（容量 1）的网络，跑最小费用流。行的数量多于列时只指派 min(rows, columns) 个格子，多出来的行在 RowToColumn 里记为 -1，与 AssignmentProblem 的语义一致； 因此行多于列时两者都只覆盖「部分指派」，比较 TotalCost 时按 Assigned 对齐。 不允许禁用格子；需要禁忌掩码请走 AssignmentProblem 的 AssignmentMask。
#### `AssignmentByFlow::Solve`（方法）

```cpp
static AssignmentFlowResult<T> Solve(const T* cost, SizeType rows, SizeType columns)
```

求解指派问题（最小化）。

- 参数 `cost`：行主序费用矩阵，长度必须不少于 rows * columns。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 返回：可行性、指派数、最小总费用与行到列的映射。
## ASL/Mathematics/NonlinearLeastSquares.h

#### `NonlinearFitResult`（类型）

```cpp
struct NonlinearFitResult {
```

非线性最小二乘的拟合结果。Converged 为 false 时只有 Message 有意义， 其余数值字段反映最后一次尝试时的状态，供诊断使用。

#### `NonlinearFitResult::Converged`（字段）

```cpp
bool Converged = false
```

是否按梯度或步长准则收敛（达到迭代上限时为 false）。

#### `NonlinearFitResult::Iterations`（字段）

```cpp
Int32 Iterations
```

实际执行的 LM 迭代次数（被接受的步数；多项式直接解固定为 1）。

#### `NonlinearFitResult::FinalCost`（字段）

```cpp
Float64 FinalCost = 0.0
```

最终代价 ½·Σᵢ rᵢ²；稳健拟合时为加权目标 ½·Σᵢ wᵢ·rᵢ² （权重全部为 1 时两者重合）。

#### `NonlinearFitResult::GradientNorm`（字段）

```cpp
Float64 GradientNorm = 0.0
```

最终点处梯度的无穷范数 ‖Jᵀr‖∞（稳健拟合时为 ‖JᵀWr‖∞）。

#### `NonlinearFitResult::Message`（字段）

```cpp
String Message
```

状态说明：成功时为收敛原因，失败时为失败原因（英文，便于日志检索）。

#### `RobustLoss`（类型）

```cpp
enum class RobustLoss {
```

稳健拟合使用的损失函数类型。

#### `Huber`（枚举值）

```cpp
Huber
```

Huber 损失：标准化残差 |u| ≤ 1 时权重为 1，否则权重按 1/|u| 衰减。 对离群点是线性惩罚，因此不会被单个极端点彻底拖走，但也不会完全剔除它。

#### `TukeyBiweight`（枚举值）

```cpp
TukeyBiweight
```

Tukey 双权（biweight）：|u| < 1 时权重为 (1-u²)²，否则权重为 0。 红降（redescending）：超出阈值的残差对正规方程没有任何贡献，离群点被 完全剔除，效率在正态噪声下接近最小二乘。

#### `RobustFitResult`（类型）

```cpp
struct RobustFitResult {
```

稳健拟合结果：在 NonlinearFitResult 之上追加 IRLS 的权重与尺度诊断。

#### `RobustFitResult::Fit`（字段）

```cpp
NonlinearFitResult Fit
```

基础诊断（收敛、迭代数、稳健目标值、加权梯度范数、消息）。

#### `RobustFitResult::Weights`（字段）

```cpp
Collections::List<Float64> Weights
```

最终一轮 IRLS 的权重，长度等于残差个数；离群点接近 0。

#### `RobustFitResult::RobustScale`（字段）

```cpp
Float64 RobustScale = 0.0
```

最终残差的稳健尺度估计 σ̂ = 1.4826·median(|rᵢ|)（高斯噪声下无偏到 σ）。

#### `RobustFitResult::OutlierCount`（字段）

```cpp
Int32 OutlierCount
```

权重小于 0.5 的残差个数，即被判定为离群点的观测数。

#### `ResidualFunction`（别名）

```cpp
using ResidualFunction = std::function<void(const Collections::List<Float64>&, Collections::List<Float64>&)>
```

残差函数：给定参数写入残差向量（输出列表在调用前已被清空）。

#### `JacobianFunction`（别名）

```cpp
using JacobianFunction = std::function<void(const Collections::List<Float64>&, Matrix<Float64>&)>
```

雅可比函数：给定参数写入 m×n 矩阵，第 i 行第 j 列是 ∂rᵢ/∂θⱼ。

#### `ModelFunction`（别名）

```cpp
using ModelFunction = std::function<Float64(Float64, const Collections::List<Float64>&)>
```

一维模型：给定自变量 x 与参数向量返回预测值 ŷ。

#### `CubeRootEpsilon`（字段）

```cpp
inline constexpr Float64 CubeRootEpsilon = 6.0554544523933429e-06
```

中心差分的相对步长系数 ε^(1/3)。中心差分总误差约为 ε·|f|/h + h²·|f'''|/6，两项相等给出 h ≈ ε^(1/3)·|x|（双精度下 6.06e-6）。

#### `AllFinite`（方法）

```cpp
inline bool AllFinite(const Collections::List<Float64>& values) noexcept
```

判断浮点列表是否全部为有限数（拒绝 NaN 与 ±Inf）。

- 参数 `values`：待检查的列表。
- 返回：全部有限（含空表）返回 true。
#### `AllFiniteMatrix`（方法）

```cpp
inline bool AllFiniteMatrix(const Matrix<Float64>& matrix) noexcept
```

判断矩阵元素是否全部为有限数（拒绝 NaN 与 ±Inf）。

- 参数 `matrix`：待检查的矩阵。
- 返回：全部有限（含空矩阵）返回 true。
#### `Failure`（方法）

```cpp
inline NonlinearFitResult Failure(const char* message, Int32 iterations = 0, Float64 cost = 0.0, Float64 gradientNorm = 0.0)
```

构造失败结果。

- 参数 `message`：失败原因。
- 参数 `iterations`：已执行的迭代数。
- 参数 `cost`：当前代价。
- 参数 `gradientNorm`：当前梯度范数。
- 返回：Converged=false 的结果。
#### `Success`（方法）

```cpp
inline NonlinearFitResult Success(const char* message, Int32 iterations, Float64 cost, Float64 gradientNorm)
```

构造成功结果（Converged=true）。

- 参数 `message`：收敛原因。
- 参数 `iterations`：已执行的迭代数。
- 参数 `cost`：最终代价。
- 参数 `gradientNorm`：最终梯度范数。
- 返回：Converged=true 的结果。
#### `HalfSumOfSquares`（方法）

```cpp
inline Float64 HalfSumOfSquares(const Collections::List<Float64>& values) noexcept
```

计算 ½·Σᵢ vᵢ²。

- 参数 `values`：分量列表。
- 返回：平方和的一半。
#### `WeightedHalfSumOfSquares`（方法）

```cpp
inline Float64 WeightedHalfSumOfSquares(const Collections::List<Float64>& values, const Collections::List<Float64>& weights) noexcept
```

计算加权半平方和 ½·Σᵢ wᵢ·vᵢ²；权重表为空时按全 1 处理。

- 参数 `values`：分量列表。
- 参数 `weights`：权重列表（长度应与 values 相同，或为空）。
- 返回：加权半平方和。
#### `EvaluateResiduals`（方法）

```cpp
inline bool EvaluateResiduals(const ResidualFunction& residual, const Collections::List<Float64>& point, Collections::List<Float64>& values)
```

求值残差：先清空输出，再调用回调，最后校验「非空 + 全部有限」。 回调抛出异常会直接传播，本函数不做 try/catch（契约写在类注释里）。

- 参数 `residual`：残差回调。
- 参数 `point`：求值点（参数向量）。
- 参数 `values`：输出：残差向量。
- 返回：求值成功且全部有限返回 true。
#### `NumericJacobianCore`（方法）

```cpp
inline bool NumericJacobianCore(const ResidualFunction& residual, const Collections::List<Float64>& point, Matrix<Float64>& jacobian, Float64 relativeStep)
```

中心差分数值雅可比。第 j 列取 (r(θ + hⱼ·eⱼ) - r(θ - hⱼ·eⱼ)) / (2·hⱼ)。

- 参数 `residual`：残差回调。
- 参数 `point`：求值点。
- 参数 `jacobian`：输出：m×n 矩阵，m 由一次基准求值确定。
- 参数 `relativeStep`：相对步长系数；非正值表示使用 ε^(1/3)。
- 返回：全部求值成功且有限返回 true。
#### `WeightedNormalMatrix`（方法）

```cpp
inline Matrix<Float64> WeightedNormalMatrix(const Matrix<Float64>& jacobian, const Collections::List<Float64>& weights)
```

计算 JᵀWJ（权重为空或长度不匹配时 W = I）。只填上三角再对称复制， 保证结果严格对称（Cholesky 的对称性检查按 1e-10 绝对容差判定）。

- 参数 `jacobian`：雅可比矩阵（m×n）。
- 参数 `weights`：权重（长度 m 或为空）。
- 返回：n×n 的法方程矩阵。
#### `WeightedGradient`（方法）

```cpp
inline void WeightedGradient(const Matrix<Float64>& jacobian, const Collections::List<Float64>& residuals, const Collections::List<Float64>& weights, Collections::List<Float64>& gradient)
```

计算加权梯度 g = JᵀWr（权重为空时 W = I）。

- 参数 `jacobian`：雅可比矩阵（m×n）。
- 参数 `residuals`：残差向量（长度 m）。
- 参数 `weights`：权重（长度 m 或为空）。
- 参数 `gradient`：输出：长度 n 的梯度。
#### `InfinityNorm`（方法）

```cpp
inline Float64 InfinityNorm(const Collections::List<Float64>& values) noexcept
```

无穷范数 ‖v‖∞。

- 参数 `values`：分量列表。
- 返回：最大绝对值（空表返回 0）。
#### `RelativeGradientNorm`（方法）

```cpp
inline Float64 RelativeGradientNorm(const Matrix<Float64>& jacobian, const Collections::List<Float64>& residuals, const Collections::List<Float64>& weights, const Collections::List<Float64>& gradient)
```

尺度无关的梯度判据（对应 MINPACK 的 gtol）：取 max_i |g_i| / (‖J_i‖₂·‖r‖₂)，其中 J_i 是 J 的第 i 列。 分母是「单参数变化沿该列方向能把残差改变多少」的上界， 因此结果无量纲：残差整体放大或缩小一个常数不改变判据值。 分母为 0（该列全零或残差全零）时该分量视为已收敛。

- 参数 `jacobian`：雅可比矩阵（m×n）。
- 参数 `residuals`：残差向量（长度 m）。
- 参数 `weights`：权重（长度 m 或为空）。
- 参数 `gradient`：加权梯度 JᵀWr（长度 n）。
- 返回：最大相对梯度分量（有限值；空输入返回 0）。
#### `EuclideanNorm`（方法）

```cpp
inline Float64 EuclideanNorm(const Collections::List<Float64>& values) noexcept
```

欧几里得范数 ‖v‖₂。

- 参数 `values`：分量列表。
- 返回：2-范数（空表返回 0）。
#### `SolveDampedSystem`（方法）

```cpp
inline bool SolveDampedSystem(const Matrix<Float64>& normal, const Collections::List<Float64>& diagonal, Float64 lambda, const Collections::List<Float64>& gradient, Collections::List<Float64>& step)
```

解阻尼后的法方程 (JᵀJ + λ·diag)·δ = -g。 先试 Cholesky（阻尼项保证对称正定），非正定再退回带主元 LU， 两者都失败返回 false（调用方据此加大 λ）。

- 参数 `normal`：法方程矩阵 JᵀJ。
- 参数 `diagonal`：Marquardt 缩放向量（长度 n，逐元素为正）。
- 参数 `lambda`：阻尼因子 λ。
- 参数 `gradient`：梯度 Jᵀr。
- 参数 `step`：输出：步长 δ（长度 n）。
- 返回：求解成功且结果有限返回 true。
#### `ComputeRobustWeights`（方法）

```cpp
inline bool ComputeRobustWeights(const Collections::List<Float64>& residuals, RobustLoss loss, Float64 delta, Collections::List<Float64>& weights, Float64& scale, Int32& outlierCount)
```

由当前残差计算 IRLS 权重。阈值 c 取 max(huberDelta, σ̂)，其中 σ̂ = 1.4826·median(|rᵢ|)；这一步让早期「残差整体很大」的迭代不会把 全部权重打成 0，收敛到噪声量级后阈值固定为调用方给的 huberDelta。

- 参数 `residuals`：当前残差。
- 参数 `loss`：损失类型。
- 参数 `delta`：调用方给定的绝对阈值（必须为正）。
- 参数 `weights`：输出：长度等于残差个数的权重。
- 参数 `scale`：输出：稳健尺度 σ̂。
- 参数 `outlierCount`：输出：权重低于 0.5 的个数。
- 返回：成功返回 true；delta 非正或残差为空返回 false。
#### `SolverOptions`（类型）

```cpp
struct SolverOptions {
```

LM / IRLS 的全部可调参数，集中在一处便于逐项说明。

#### `SolverOptions::MaxIterations`（字段）

```cpp
Int32 MaxIterations = 200
```

迭代上限（被接受的步数）。

#### `SolverOptions::GradientTolerance`（字段）

```cpp
Float64 GradientTolerance = 1e-12
```

梯度准则：‖JᵀWr‖∞ 小于该值时判定收敛。

#### `SolverOptions::StepTolerance`（字段）

```cpp
Float64 StepTolerance = 1e-12
```

步长准则：‖δ‖₂ ≤ 该值·(‖θ‖₂ + 该值) 时判定收敛。

#### `SolverOptions::InitialLambda`（字段）

```cpp
Float64 InitialLambda = 1e-3
```

λ 初值（Marquardt 缩放下的相对量）。

#### `SolverOptions::LambdaIncrease`（字段）

```cpp
Float64 LambdaIncrease = 10.0
```

每次拒绝的 λ 放大倍数。

#### `SolverOptions::LambdaDecrease`（字段）

```cpp
Float64 LambdaDecrease = 10.0
```

每次接受的 λ 缩小倍数。

#### `SolverOptions::LambdaMinimum`（字段）

```cpp
Float64 LambdaMinimum = 1e-12
```

λ 下界。

#### `SolverOptions::LambdaMaximum`（字段）

```cpp
Float64 LambdaMaximum = 1e12
```

λ 上界；越过仍无法下降即判定停滞失败。

#### `SolverOptions::MaxDampingRetries`（字段）

```cpp
Int32 MaxDampingRetries = 64
```

同一步内最多重试的阻尼次数。

#### `SolverOptions::FiniteDifferenceStep`（字段）

```cpp
Float64 FiniteDifferenceStep = 0.0
```

数值雅可比的相对步长系数；非正值表示使用 ε^(1/3)。

#### `SolverOptions::RobustEnabled`（字段）

```cpp
bool RobustEnabled = false
```

是否启用 IRLS 重加权。

#### `SolverOptions::Loss`（字段）

```cpp
RobustLoss Loss = RobustLoss::TukeyBiweight
```

稳健损失类型（RobustEnabled 为 false 时忽略）。

#### `SolverOptions::RobustDelta`（字段）

```cpp
Float64 RobustDelta = 4.685
```

稳健阈值（残差单位，必须为正）。

#### `RobustDiagnostics`（类型）

```cpp
struct RobustDiagnostics {
```

稳健拟合的附加输出（由 SolveCore 在启用重加权时填写）。

#### `RobustDiagnostics::Weights`（字段）

```cpp
Collections::List<Float64> Weights
```

最终权重。

#### `RobustDiagnostics::Scale`（字段）

```cpp
Float64 Scale = 0.0
```

最终稳健尺度。

#### `RobustDiagnostics::OutlierCount`（字段）

```cpp
Int32 OutlierCount
```

离群点个数。

#### `SolveCore`（方法）

```cpp
inline NonlinearFitResult SolveCore(Collections::List<Float64>& parameters, const ResidualFunction& residual, const JacobianFunction& jacobian, const SolverOptions& options, RobustDiagnostics* diagnostics)
```

Levenberg-Marquardt 主循环（同时承担 IRLS 重加权）。 参数只在该函数返回 Converged=true 时写回，其余分支保证入参不变。

- 参数 `parameters`：入参为初值，成功时被最终参数覆盖。
- 参数 `residual`：残差回调。
- 参数 `jacobian`：解析雅可比回调；为空时用中心差分数值雅可比。
- 参数 `options`：求解选项。
- 参数 `diagnostics`：稳健诊断输出；为空表示不需要。
- 返回：拟合结果。
#### `FitDataModel`（方法）

```cpp
inline NonlinearFitResult FitDataModel(const Collections::List<Float64>& x, const Collections::List<Float64>& y, const ModelFunction& model, Collections::List<Float64>& parameters, const SolverOptions& options, RobustDiagnostics* diagnostics)
```

一维数据拟合：把 y - model(x; θ) 包装成残差函数后交给 SolveCore。 x、y 长度必须一致且非空，x 允许乱序（初值阶段会排序）。

- 参数 `x`：自变量样本。
- 参数 `y`：观测值样本。
- 参数 `model`：模型回调。
- 参数 `parameters`：入参初值，成功时写回最终参数。
- 参数 `options`：求解选项。
- 参数 `diagnostics`：稳健诊断输出，可为空。
- 返回：拟合结果。
#### `SortedIndices`（方法）

```cpp
inline std::vector<SizeType> SortedIndices(const Collections::List<Float64>& x)
```

按 x 升序返回下标序列（用 std::sort，稳定处理乱序输入）。

- 参数 `x`：自变量样本。
- 返回：升序下标。
#### `CrossingPoint`（方法）

```cpp
inline Float64 CrossingPoint(const std::vector<Float64>& sortedXs, const std::vector<Float64>& sortedYs, Float64 level, bool& found) noexcept
```

升序样本在给定水平上的首次穿越点（线性插值）。

- 参数 `sortedXs`：升序自变量。
- 参数 `sortedYs`：对应的观测值。
- 参数 `level`：目标水平。
- 参数 `found`：输出：是否找到穿越。
- 返回：穿越处的 x；未找到时返回 sortedXs 的中点。
#### `ExponentialGuess`（方法）

```cpp
inline bool ExponentialGuess(const Collections::List<Float64>& x, const Collections::List<Float64>& y, Collections::List<Float64>& guess)
```

指数模型 y = a·exp(b·x) + c 的初值：先假设 a > 0（此时 c 必须小于 min(y)，取 c = min(y) - 0.25·(max-min)），对 ln(y - c) 做关于 x 的 线性最小二乘得到 ln|a| 与 b；再用 a < 0（c 取 max(y) + 0.25·range） 做同一套计算，最后选对数域残差更小的那个假设。

- 参数 `x`：自变量样本。
- 参数 `y`：观测值样本。
- 参数 `guess`：输出：长度 3 的初值 [a, b, c]。
- 返回：成功构造初值返回 true。
#### `GaussianGuess`（方法）

```cpp
inline bool GaussianGuess(const Collections::List<Float64>& x, const Collections::List<Float64>& y, Collections::List<Float64>& guess)
```

高斯模型 y = offset + A·exp(-(x-μ)²/(2σ²)) 的初值： offset 取最小的 20% 样本均值，A = max(y) - offset，μ 取 「y - 半高」为权重的质心，σ 由半高全宽给出（σ = FWHM/2.3548）。

- 参数 `x`：自变量样本。
- 参数 `y`：观测值样本。
- 参数 `guess`：输出：长度 4 的初值 [A, μ, σ, offset]。
- 返回：成功构造初值返回 true。
#### `LogisticGuess`（方法）

```cpp
inline bool LogisticGuess(const Collections::List<Float64>& x, const Collections::List<Float64>& y, Collections::List<Float64>& guess)
```

Logistic 模型 y = lower + (upper-lower)/(1+exp(-k(x-x0))) 的初值： lower/upper 取按 x 排序后两端 20% 样本的均值（因此递减数据会自动得到 upper < lower），x0 取 50% 水平穿越点，k = 2·ln3/(x75 - x25)。

- 参数 `x`：自变量样本。
- 参数 `y`：观测值样本。
- 参数 `guess`：输出：长度 4 的初值 [lower, upper, x0, k]。
- 返回：成功构造初值返回 true。
#### `PowerGuess`（方法）

```cpp
inline bool PowerGuess(const Collections::List<Float64>& x, const Collections::List<Float64>& y, Collections::List<Float64>& guess)
```

幂模型 y = a·x^b 的初值：对 ln(y) = ln(a) + b·ln(x) 做线性最小二乘。 需要至少两个 x > 0 且 y > 0 的样本（负 y 无法取对数）。

- 参数 `x`：自变量样本。
- 参数 `y`：观测值样本。
- 参数 `guess`：输出：长度 2 的初值 [a, b]。
- 返回：成功构造初值返回 true。
#### `LevenbergMarquardt`（类型）

```cpp
class LevenbergMarquardt final {
```

Levenberg-Marquardt 非线性最小二乘求解器（纯静态门面，全部 Float64）。

#### `LevenbergMarquardt::LevenbergMarquardt`（方法）

```cpp
LevenbergMarquardt()
```

构造 `LevenbergMarquardt`：按参数初始化实例。

#### `LevenbergMarquardt::ResidualFunction`（别名）

```cpp
using ResidualFunction = NonlinearLeastSquaresDetail::ResidualFunction
```

残差函数类型：void(const List<Float64>&, List<Float64>&)。

#### `LevenbergMarquardt::JacobianFunction`（别名）

```cpp
using JacobianFunction = NonlinearLeastSquaresDetail::JacobianFunction
```

雅可比函数类型：void(const List<Float64>&, Matrix<Float64>&)。

#### `LevenbergMarquardt::DefaultInitialLambda`（字段）

```cpp
static constexpr Float64 DefaultInitialLambda = 1e-3
```

λ 的默认初值（Marquardt 缩放下的相对阻尼，量级取 1e-3）。

#### `LevenbergMarquardt::DefaultLambdaMinimum`（字段）

```cpp
static constexpr Float64 DefaultLambdaMinimum = 1e-12
```

λ 的默认下界。

#### `LevenbergMarquardt::DefaultLambdaMaximum`（字段）

```cpp
static constexpr Float64 DefaultLambdaMaximum = 1e12
```

λ 的默认上界；越过仍不能降低代价即判定停滞失败。

#### `LevenbergMarquardt::DefaultLambdaDecrease`（字段）

```cpp
static constexpr Float64 DefaultLambdaDecrease = 10.0
```

接受一步后 λ 的缩小倍数。

#### `LevenbergMarquardt::DefaultLambdaIncrease`（字段）

```cpp
static constexpr Float64 DefaultLambdaIncrease = 10.0
```

拒绝一步后 λ 的放大倍数。

#### `LevenbergMarquardt::Solve`（方法）

```cpp
static NonlinearFitResult Solve( Collections::List<Float64>& parameters, const std::function<void(const Collections::List<Float64>&, Collections::List<Float64>&)>& residual, const std::function<void(const Collections::List<Float64>&, Matrix<Float64>&)>& jacobian = nullptr, Int32 maxIterations = 2...
```

求解 min ½·Σᵢ rᵢ(θ)²。 迭代过程：用当前雅可比解阻尼法方程得到步长 δ，若代价下降则接受并把 λ 缩小 10 倍，否则把 λ 放大 10 倍并重解，直到 λ 越过上界（判定失败）。 雅可比为空时用中心差分数值雅可比。参数只在返回 Converged=true 时写回。

- 参数 `parameters`：入参为初值，收敛时被最终参数覆盖。
- 参数 `residual`：残差回调，签名 void(const List<Float64>&, List<Float64>&)。
- 参数 `jacobian`：解析雅可比回调；为空时用中心差分数值雅可比。
- 参数 `maxIterations`：迭代上限（被接受的步数）。
- 参数 `gradientTolerance`：梯度准则容差，作用在 ‖Jᵀr‖∞ 上。
- 参数 `stepTolerance`：步长准则容差，作用在 ‖δ‖₂ 上。
- 返回：拟合结果；失败返回 Converged=false 并带原因。
#### `LevenbergMarquardt::NumericJacobian`（方法）

```cpp
static bool NumericJacobian( const std::function<void(const Collections::List<Float64>&, Collections::List<Float64>&)>& residual, const Collections::List<Float64>& point, Matrix<Float64>& jacobian, Float64 relativeStep = 0.0)
```

中心差分数值雅可比：J(m×j) = (r(θ + hⱼ·eⱼ) - r(θ - hⱼ·eⱼ)) / (2·hⱼ)， 步长 hⱼ = ε^(1/3)·max(|θⱼ|, 10⁻³·max(1, ‖θ‖∞))。用 10⁻³·尺度做下限， 是为了让恰好为 0 的参数分量也得到一个足够大（压得住舍入噪声）、又足够小 （不放大二阶项）的差分步长。ε^(1/3) 来自中心差分总误差 ε·|r|/h + h²·|r'''|/6 的最优平衡。

- 参数 `residual`：残差回调。
- 参数 `point`：求值点。
- 参数 `jacobian`：输出：m×n 矩阵。
- 参数 `relativeStep`：相对步长系数；非正值表示使用 ε^(1/3)。
- 返回：求值成功且结果有限返回 true。
#### `LevenbergMarquardt::HalfSumOfSquares`（方法）

```cpp
static Float64 HalfSumOfSquares(const Collections::List<Float64>& residuals)
```

代价函数值 ½·Σᵢ rᵢ²（与结果里的 FinalCost 同一口径）。

- 参数 `residuals`：残差向量。
- 返回：半平方和。
#### `CurveFitter`（类型）

```cpp
class CurveFitter final {
```

一维数据（单自变量、单因变量）的曲线拟合便捷层。 每个拟合函数都自己生成初值（启发式写在各函数注释里），因此常规数据不需要 调用方手调；出参只在成功（Converged=true）时写回，失败时保持原值。 除 FitPolynomial 外全部走 Levenberg-Marquardt，雅可比用数值中心差分。

#### `CurveFitter::CurveFitter`（方法）

```cpp
CurveFitter()
```

构造 `CurveFitter`：按参数初始化实例。

#### `CurveFitter::FitExponential`（方法）

```cpp
static NonlinearFitResult FitExponential(const Collections::List<Float64>& x, const Collections::List<Float64>& y, Float64& a, Float64& b, Float64& c)
```

拟合 y = a·exp(b·x) + c。 初值启发式：先假设 a > 0（此时必有 c < min(y)，取 c = min(y) - 0.25·(max-min)），对 ln(y-c) 关于 x 做线性最小二乘得到 ln|a| 与 b；再假设 a < 0（c 取 max(y) + 0.25·(max-min)）做同样的 计算；最后选对数域残差更小的那组。

- 参数 `x`：自变量样本（允许乱序）。
- 参数 `y`：观测值样本，长度必须与 x 相同。
- 参数 `a`：输出：指数项幅度；入参被忽略。
- 参数 `b`：输出：指数增长率；入参被忽略。
- 参数 `c`：输出：垂直偏移（渐近线）；入参被忽略。
- 返回：拟合结果；失败时不修改 a、b、c。
#### `CurveFitter::FitGaussian`（方法）

```cpp
static NonlinearFitResult FitGaussian(const Collections::List<Float64>& x, const Collections::List<Float64>& y, Float64& amplitude, Float64& mean, Float64& sigma, Float64& offset)
```

拟合 y = offset + A·exp(-(x-μ)²/(2σ²))。 初值启发式：offset 取最小的 20% 样本均值；A = max(y) - offset； μ 取以 (y - 半高) 为权重的质心；σ 取半高全宽 / 2.3548（退化为 二阶矩估计，再退化为跨度/4）。

- 参数 `x`：自变量样本（允许乱序）。
- 参数 `y`：观测值样本，长度必须与 x 相同。
- 参数 `amplitude`：输出：峰高 A（相对 offset）。
- 参数 `mean`：输出：峰位 μ。
- 参数 `sigma`：输出：标准差 σ（必须为正）。
- 参数 `offset`：输出：基线。
- 返回：拟合结果；失败时不修改任何出参。
#### `CurveFitter::FitLogistic`（方法）

```cpp
static NonlinearFitResult FitLogistic(const Collections::List<Float64>& x, const Collections::List<Float64>& y, Float64& lower, Float64& upper, Float64& midpoint, Float64& steepness)
```

拟合 y = lower + (upper-lower)/(1+exp(-k·(x-x0)))。 初值启发式：按 x 排序后取两端 20% 样本的均值作为 lower（x→-∞ 端）与 upper（x→+∞ 端）——递减数据会自然得到 upper < lower；x0 取 50% 水平 穿越点；k = 2·ln3/(x75 - x25)。

- 参数 `x`：自变量样本（允许乱序）。
- 参数 `y`：观测值样本，长度必须与 x 相同。
- 参数 `lower`：输出：x→-∞ 时的平台值。
- 参数 `upper`：输出：x→+∞ 时的平台值。
- 参数 `midpoint`：输出：中点 x0。
- 参数 `steepness`：输出：陡度 k（正值；递减由 upper < lower 表达）。
- 返回：拟合结果；失败时不修改任何出参。
#### `CurveFitter::FitPower`（方法）

```cpp
static NonlinearFitResult FitPower(const Collections::List<Float64>& x, const Collections::List<Float64>& y, Float64& a, Float64& b)
```

拟合 y = a·x^b。 初值启发式：对 ln(y) = ln(a) + b·ln(x) 做线性最小二乘（只使用 x > 0 且 y > 0 的样本）。样本不足以取对数时直接返回失败。

- 参数 `x`：自变量样本，必须存在至少两个正值。
- 参数 `y`：观测值样本，必须存在至少两个正值。
- 参数 `a`：输出：比例系数 a。
- 参数 `b`：输出：指数 b。
- 返回：拟合结果；失败时不修改 a、b。
#### `CurveFitter::FitPolynomial`（方法）

```cpp
static NonlinearFitResult FitPolynomial(const Collections::List<Float64>& x, const Collections::List<Float64>& y, Collections::List<Float64>& coefficients, Int32 degree)
```

拟合 degree 阶多项式 y = Σⱼ cⱼ·xʲ。 注意：这是**线性**最小二乘问题（对系数线性），因此不走 LM，而是把 范德蒙矩阵交给 NumericalAlgebra::LeastSquares 一次解出（正规方程 + Cholesky），结果是解析最优解、不需要迭代。代价是条件数被平方： 单项式基在次数高、x 跨度大时条件数迅速恶化，拟合精度大致按 ε·κ(V)² 退化；对精度敏感时请先把 x 平移到 0 附近并缩放到 [-1, 1]。

- 参数 `x`：自变量样本。
- 参数 `y`：观测值样本，长度必须与 x 相同。
- 参数 `coefficients`：输出：长度 degree+1 的系数，下标 0 是常数项。
- 参数 `degree`：多项式次数（≥ 0）。
- 返回：拟合结果；Iterations 固定为 1（直接解），Converged=false 表示 次数非法、样本不足或范德蒙矩阵秩亏。
#### `CurveFitter::RSquared`（方法）

```cpp
static Float64 RSquared(const Collections::List<Float64>& y, const Collections::List<Float64>& predicted)
```

决定系数 R² = 1 - SSres/SStot，SStot 以 ȳ 为基准。

- 参数 `y`：观测值。
- 参数 `predicted`：模型预测值，长度须与 y 相同。
- 返回：R²（最优为 1）。长度为 0、长度不一致或含非有限值时返回 0； y 为常数（SStot = 0）时，残差全 0 返回 1，否则返回 0。
#### `CurveFitter::RootMeanSquareError`（方法）

```cpp
static Float64 RootMeanSquareError(const Collections::List<Float64>& y, const Collections::List<Float64>& predicted)
```

均方根误差 RMSE = sqrt(Σ(yᵢ - ŷᵢ)² / n)，分母是样本数 n（不是 n-p）。

- 参数 `y`：观测值。
- 参数 `predicted`：模型预测值，长度须与 y 相同。
- 返回：RMSE；长度为 0、长度不一致或含非有限值时返回 0。
#### `RobustFitter`（类型）

```cpp
class RobustFitter final {
```

稳健曲线拟合（IRLS + LM）。每轮迭代用当前残差重新计算权重、把残差与 雅可比的行同时乘以 sqrt(wᵢ)，再走一次普通 LM 步；因此离群点对正规方程的 贡献被压低（Huber）或彻底清零（Tukey 双权）。 阈值规则：本轮阈值 c = max(huberDelta, σ̂)，σ̂ = 1.4826·median(|rᵢ|)。 取 max 是为了让「初值还很不准、全部残差都很大」的早期迭代不把所有权重 打成 0；收敛到噪声量级后 σ̂ 远小于 huberDelta，阈值固定为调用方给的值。 若有效权重覆盖的残差不足以支撑参数个数（`n+1`），本轮退回全 1 权重。 huberDelta 的常用取值：Huber 取 1.345·σ，Tukey 双权取 4.685·σ（σ 为噪声 标准差，正态噪声下分别对应约 95% 与 99.9% 的渐近效率）。

#### `RobustFitter::RobustFitter`（方法）

```cpp
RobustFitter()
```

构造 `RobustFitter`：按参数初始化实例。

#### `RobustFitter::ResidualFunction`（别名）

```cpp
using ResidualFunction = NonlinearLeastSquaresDetail::ResidualFunction
```

残差函数类型（与 LevenbergMarquardt 相同）。

#### `RobustFitter::JacobianFunction`（别名）

```cpp
using JacobianFunction = NonlinearLeastSquaresDetail::JacobianFunction
```

雅可比函数类型（与 LevenbergMarquardt 相同）。

#### `RobustFitter::ModelFunction`（别名）

```cpp
using ModelFunction = NonlinearLeastSquaresDetail::ModelFunction
```

一维模型类型：Float64(Float64, const List<Float64>&)。

#### `RobustFitter::HuberConsistencyConstant`（字段）

```cpp
static constexpr Float64 HuberConsistencyConstant = 1.345
```

Huber 损失的惯用阈值系数（乘以噪声标准差）。

#### `RobustFitter::TukeyConsistencyConstant`（字段）

```cpp
static constexpr Float64 TukeyConsistencyConstant = 4.685
```

Tukey 双权的惯用阈值系数（乘以噪声标准差）。

#### `RobustFitter::FitRobust`（方法）

```cpp
static NonlinearFitResult FitRobust( Collections::List<Float64>& parameters, const std::function<void(const Collections::List<Float64>&, Collections::List<Float64>&)>& residual, const std::function<void(const Collections::List<Float64>&, Matrix<Float64>&)>& jacobian, Float64 huberDelta, RobustLos...
```

通用稳健拟合：每轮用当前残差做 IRLS 重加权，内部仍由 LM 负责步长。 FinalCost 报告的是加权目标 ½·Σ wᵢ·rᵢ²（用最终权重重算）， GradientNorm 是加权梯度的无穷范数。

- 参数 `parameters`：入参为初值，收敛时被最终参数覆盖。
- 参数 `residual`：残差回调。
- 参数 `jacobian`：解析雅可比；为空时用中心差分数值雅可比。
- 参数 `huberDelta`：残差单位的稳健阈值，必须为正。
- 参数 `loss`：损失类型（Huber 或 Tukey 双权）。
- 参数 `maxIterations`：迭代上限。
- 参数 `gradientTolerance`：梯度准则容差。
- 参数 `stepTolerance`：步长准则容差。
- 返回：拟合结果；失败返回 Converged=false 并带原因。
#### `RobustFitter::FitRobustDetailed`（方法）

```cpp
static RobustFitResult FitRobustDetailed( Collections::List<Float64>& parameters, const std::function<void(const Collections::List<Float64>&, Collections::List<Float64>&)>& residual, const std::function<void(const Collections::List<Float64>&, Matrix<Float64>&)>& jacobian, Float64 huberDelta, Robu...
```

通用稳健拟合的详细版：除基础诊断外还返回最终权重、稳健尺度与离群点计数， 便于调用方检查「哪些观测被降权了」。

- 参数 `parameters`：入参为初值，收敛时被最终参数覆盖。
- 参数 `residual`：残差回调。
- 参数 `jacobian`：解析雅可比；为空时用中心差分数值雅可比。
- 参数 `huberDelta`：残差单位的稳健阈值，必须为正。
- 参数 `loss`：损失类型。
- 参数 `maxIterations`：迭代上限。
- 参数 `gradientTolerance`：梯度准则容差。
- 参数 `stepTolerance`：步长准则容差。
- 返回：稳健拟合结果。
#### `RobustFitter::FitRobustCurve`（方法）

```cpp
static NonlinearFitResult FitRobustCurve( const Collections::List<Float64>& x, const Collections::List<Float64>& y, const std::function<Float64(Float64, const Collections::List<Float64>&)>& model, Collections::List<Float64>& parameters, Float64 huberDelta, RobustLoss loss = RobustLoss::TukeyBiwei...
```

一维数据的稳健拟合：把 y - model(x; θ) 包装成残差后走 IRLS + LM。 离群点会被自动降权，因此不需要像普通 LM 那样先剔除异常观测。

- 参数 `x`：自变量样本。
- 参数 `y`：观测值样本，长度必须与 x 相同。
- 参数 `model`：模型回调 Float64(Float64, const List<Float64>&)。
- 参数 `parameters`：入参为初值，收敛时被最终参数覆盖。
- 参数 `huberDelta`：残差单位的稳健阈值，必须为正。
- 参数 `loss`：损失类型。
- 参数 `maxIterations`：迭代上限。
- 参数 `gradientTolerance`：梯度准则容差。
- 参数 `stepTolerance`：步长准则容差。
- 返回：拟合结果；失败返回 Converged=false 并带原因。
#### `ModelSelector`（类型）

```cpp
class ModelSelector final {
```

模型选择的信息准则。都以残差平方和 RSS 与参数个数 k 为输入， 数值越小越好；不同样本集之间不可直接比较。

#### `ModelSelector::ModelSelector`（方法）

```cpp
ModelSelector()
```

构造 `ModelSelector`：按参数初始化实例。

#### `ModelSelector::AkaikeInformationCriterion`（方法）

```cpp
static Float64 AkaikeInformationCriterion(Float64 residualSumSquares, Int32 sampleCount, Int32 parameterCount)
```

AIC = n·ln(RSS/n) + 2k（省略了与模型无关的常数项 n + n·ln(2π)）。 第一项衡量拟合优度，第二项惩罚参数个数。

- 参数 `residualSumSquares`：残差平方和 RSS = Σ rᵢ²（≥ 0）。
- 参数 `sampleCount`：样本数 n（必须为正）。
- 参数 `parameterCount`：参数个数 k（必须 ≥ 0）。
- 返回：AIC；n ≤ 0、k < 0 或 RSS 非有限/为负时返回 NaN。
#### `ModelSelector::CorrectedAkaikeInformationCriterion`（方法）

```cpp
static Float64 CorrectedAkaikeInformationCriterion( Float64 residualSumSquares, Int32 sampleCount, Int32 parameterCount)
```

AICc = AIC + 2k(k+1)/(n-k-1)，小样本（n/k < 40）时必须用它， 因为它把 AIC 在小样本下偏向复杂模型的偏差修正回来。

- 参数 `residualSumSquares`：残差平方和 RSS（≥ 0）。
- 参数 `sampleCount`：样本数 n。
- 参数 `parameterCount`：参数个数 k。
- 返回：AICc；当 n ≤ k+1 时修正项无定义，返回 +∞（而不是 NaN）。 输入非法时返回 NaN。
#### `ModelSelector::BayesianInformationCriterion`（方法）

```cpp
static Float64 BayesianInformationCriterion(Float64 residualSumSquares, Int32 sampleCount, Int32 parameterCount)
```

BIC = n·ln(RSS/n) + k·ln(n)。对参数个数的惩罚比 AIC 重（ln n 而非 2）， 因此更偏向简单模型。

- 参数 `residualSumSquares`：残差平方和 RSS（≥ 0）。
- 参数 `sampleCount`：样本数 n（必须为正）。
- 参数 `parameterCount`：参数个数 k（必须 ≥ 0）。
- 返回：BIC；n ≤ 0、k < 0 或 RSS 非有限/为负时返回 NaN。
## ASL/Mathematics/NumberTheory.h

#### `CrtResult`（类型）

```cpp
struct CrtResult {
```

中国剩余定理结果。

#### `CrtResult::Value`（字段）

```cpp
UInt64 Value
```

最小非负解。

#### `CrtResult::Modulus`（字段）

```cpp
UInt64 Modulus
```

解的周期（模数之积）。

#### `CrtResult::HasSolution`（字段）

```cpp
bool HasSolution = false
```

是否存在解（互质且乘积不溢出）。

#### `NumberTheory`（类型）

```cpp
class NumberTheory final {
```

整数数论静态门面。

#### `NumberTheory::Gcd`（方法）

```cpp
static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
```

最大公约数（欧几里得算法）。

- 参数 `left`：整数 A。
- 参数 `right`：整数 B。
- 返回：gcd。
#### `NumberTheory::ExtendedGcd`（方法）

```cpp
static Int64 ExtendedGcd(Int64 a, Int64 b, Int64& x, Int64& y) noexcept
```

扩展欧几里得：求 x/y 使 a·x + b·y = gcd(a,b)。

- 参数 `a`：整数 A（非负）。
- 参数 `b`：整数 B（非负）。
- 参数 `x`：系数 x 输出。
- 参数 `y`：系数 y 输出。
- 返回：gcd(a,b)。
#### `NumberTheory::Lcm`（方法）

```cpp
static UInt64 Lcm(UInt64 left, UInt64 right)
```

最小公倍数（溢出时抛 OverflowException）。

- 参数 `left`：整数 A。
- 参数 `right`：整数 B。
- 返回：lcm。
#### `NumberTheory::IsCoprime`（方法）

```cpp
static bool IsCoprime(UInt64 left, UInt64 right) noexcept
```

两数是否互质。

- 参数 `left`：整数 A。
- 参数 `right`：整数 B。
- 返回：互质时 true。
#### `NumberTheory::ModMultiply`（方法）

```cpp
static UInt64 ModMultiply(UInt64 a, UInt64 b, UInt64 modulus) noexcept
```

模乘 (a·b) mod m，用加法倍增避免溢出。

- 参数 `a`：因数 A。
- 参数 `b`：因数 B。
- 参数 `modulus`：模数，必须大于 0。
- 返回：模积。
#### `NumberTheory::ModPow`（方法）

```cpp
static UInt64 ModPow(UInt64 base, UInt64 exponent, UInt64 modulus) noexcept
```

快速模幂 a^e mod m。

- 参数 `base`：底数。
- 参数 `exponent`：指数。
- 参数 `modulus`：模数，必须大于 0。
- 返回：模幂结果；模数为 1 时返回 0。
#### `NumberTheory::IsPrime`（方法）

```cpp
static bool IsPrime(UInt64 candidate) noexcept
```

确定性 Miller-Rabin 素性判定（64 位全域）。

- 参数 `candidate`：待判整数。
- 返回：为素数时 true。
#### `NumberTheory::NextPrime`（方法）

```cpp
static UInt64 NextPrime(UInt64 lowerBound)
```

不小于给定值的最小素数。

- 参数 `lowerBound`：下界。
- 返回：下一个素数；超出 64 位范围时抛 OverflowException。
#### `NumberTheory::Sieve`（方法）

```cpp
static Collections::List<UInt32> Sieve(UInt32 limit)
```

埃拉托斯特尼筛，返回不超过 limit 的全部素数。

- 参数 `limit`：上界（含）。
- 返回：升序素数列表。
#### `NumberTheory::PrimeFactors`（方法）

```cpp
static Collections::List<UInt64> PrimeFactors(UInt64 value)
```

质因数分解（试除法，结果含重数、升序）。

- 参数 `value`：待分解整数。
- 返回：质因数列表。
#### `NumberTheory::EulerPhi`（方法）

```cpp
static UInt64 EulerPhi(UInt64 value) noexcept
```

欧拉函数 φ(n)：[1,n] 中与 n 互质的整数个数。

- 参数 `value`：正整数。
- 返回：φ(n)。
#### `NumberTheory::TryModInverse`（方法）

```cpp
static bool TryModInverse(UInt64 a, UInt64 modulus, UInt64& inverse) noexcept
```

求 a 在模 m 下的乘法逆元。

- 参数 `a`：整数 a，需落在 Int64 范围。
- 参数 `modulus`：模数，至少 2。
- 参数 `inverse`：逆元输出。
- 返回：逆元存在时 true。
#### `NumberTheory::ChineseRemainder`（方法）

```cpp
static CrtResult ChineseRemainder( UInt64 remainder1, UInt64 modulus1, UInt64 remainder2, UInt64 modulus2) noexcept
```

中国剩余定理（两个互质模数）。

- 参数 `remainder1`：模 m1 的余数。
- 参数 `modulus1`：模数 m1，至少 2。
- 参数 `remainder2`：模 m2 的余数。
- 参数 `modulus2`：模数 m2，至少 2。
- 返回：解与周期；非互质或乘积溢出时 HasSolution=false。
#### `NumberTheory::Factorial`（方法）

```cpp
static UInt64 Factorial(UInt32 n)
```

阶乘 n!（溢出抛异常）。

- 参数 `n`：非负整数。
- 返回：n!。
#### `NumberTheory::Binomial`（方法）

```cpp
static UInt64 Binomial(UInt32 n, UInt32 k)
```

二项式系数 C(n,k)（溢出抛异常）。

- 参数 `n`：总数。
- 参数 `k`：选取数。
- 返回：C(n,k)；k>n 时为 0。
#### `NumberTheory::Catalan`（方法）

```cpp
static UInt64 Catalan(UInt32 n)
```

卡特兰数 C_n = C(2n,n)/(n+1)。

- 参数 `n`：序号。
- 返回：C_n。
#### `NumberTheory::Fibonacci`（方法）

```cpp
static UInt64 Fibonacci(UInt32 n)
```

斐波那契数 F(n)（F(0)=0, F(1)=1，溢出抛异常）。

- 参数 `n`：序号。
- 返回：F(n)。
#### `NumberTheory::HarmonicNumber`（方法）

```cpp
static Float64 HarmonicNumber(UInt32 n) noexcept
```

调和数 H(n) = 1 + 1/2 + … + 1/n。

- 参数 `n`：项数，0 时返回 0。
- 返回：调和数。
#### `NumberTheoryFunctions`（类型）

```cpp
class NumberTheoryFunctions final {
```

数论函数内核。

#### `NumberTheoryFunctions::NumberTheoryFunctions`（方法）

```cpp
NumberTheoryFunctions()
```

禁用构造：本类型只提供静态筛法，不需要实例。

#### `NumberTheoryFunctions::PhiSieve`（方法）

```cpp
static void PhiSieve(SizeType limit, UInt32* output) noexcept
```

欧拉 φ 筛（1..limit）。

#### `NumberTheoryFunctions::MobiusSieve`（方法）

```cpp
static void MobiusSieve(SizeType limit, Int32* output) noexcept
```

莫比乌斯 μ 线性筛（1..limit）。

#### `NumberTheoryFunctions::DivisorCount`（方法）

```cpp
static UInt32 DivisorCount(UInt32 value) noexcept
```

正整数的约数个数。

#### `NumberTheoryFunctions::DivisorSum`（方法）

```cpp
static UInt64 DivisorSum(UInt32 value) noexcept
```

正整数的约数和。

## ASL/Mathematics/NumericTypes.h

#### `IntegerTraits`（类型）

```cpp
struct IntegerTraits {
```

整型特性萃取：位宽、符号性、极值、对应无符号类型

#### `IntegerTraits::Type`（别名）

```cpp
using Type = T
```

别名 `Type`：等价于声明中的目标类型。

#### `IntegerTraits::UnsignedType`（别名）

```cpp
using UnsignedType = std::make_unsigned_t<T>
```

别名 `UnsignedType`：等价于声明中的目标类型。

#### `IntegerTraits::SignedType`（别名）

```cpp
using SignedType = std::make_signed_t<T>
```

别名 `SignedType`：等价于声明中的目标类型。

#### `IntegerTraits::IsSigned`（字段）

```cpp
static constexpr bool IsSigned = std::is_signed_v<T>
```

保存 `IsSigned` 的状态；类型与取值范围见声明。

#### `IntegerTraits::sizeof`（方法）

```cpp
static constexpr SizeType BitWidth = sizeof(T) * 8
```

保存 `BitWidth` 的状态；类型与取值范围见声明。

#### `IntegerTraits::lowest`（方法）

```cpp
static constexpr T Min = std::numeric_limits<T>::lowest()
```

保存 `Min` 的状态；类型与取值范围见声明。

#### `IntegerTraits::max`（方法）

```cpp
static constexpr T Max = std::numeric_limits<T>::max()
```

保存 `Max` 的状态；类型与取值范围见声明。

#### `FloatTraits`（类型）

```cpp
struct FloatTraits {
```

类型 `FloatTraits`：职责与用法见下列公开成员。

#### `FloatTraits::Type`（别名）

```cpp
using Type = T
```

别名 `Type`：等价于声明中的目标类型。

#### `FloatTraits::BitsType`（别名）

```cpp
using BitsType = std::conditional_t<sizeof(T) == 4, UInt32, UInt64>
```

别名 `BitsType`：等价于声明中的目标类型。

#### `FloatTraits::sizeof`（方法）

```cpp
static constexpr SizeType BitWidth = sizeof(T) * 8
```

保存 `BitWidth` 的状态；类型与取值范围见声明。

#### `FloatTraits::MantissaBits`（字段）

```cpp
static constexpr SizeType MantissaBits = std::numeric_limits<T>::digits - 1; // 显式尾数位
```

字段 `MantissaBits`：保存所属类型的状态。

#### `FloatTraits::ExponentBits`（字段）

```cpp
static constexpr SizeType ExponentBits = BitWidth - MantissaBits - 1
```

保存 `ExponentBits` 的状态；类型与取值范围见声明。

#### `FloatTraits::MaxExponent`（字段）

```cpp
static constexpr int MaxExponent = std::numeric_limits<T>::max_exponent
```

保存 `MaxExponent` 的状态；类型与取值范围见声明。

#### `FloatTraits::MinExponent`（字段）

```cpp
static constexpr int MinExponent = std::numeric_limits<T>::min_exponent
```

保存 `MinExponent` 的状态；类型与取值范围见声明。

#### `FloatTraits::DecimalDigits`（字段）

```cpp
static constexpr int DecimalDigits = std::numeric_limits<T>::max_digits10
```

保存 `DecimalDigits` 的状态；类型与取值范围见声明。

#### `FloatTraits::epsilon`（方法）

```cpp
static constexpr T Epsilon = std::numeric_limits<T>::epsilon()
```

保存 `Epsilon` 的状态；类型与取值范围见声明。

#### `FloatTraits::denorm_min`（方法）

```cpp
static constexpr T MinPositive = std::numeric_limits<T>::denorm_min()
```

保存 `MinPositive` 的状态；类型与取值范围见声明。

#### `FloatTraits::max`（方法）

```cpp
static constexpr T MaxValue = std::numeric_limits<T>::max()
```

保存 `MaxValue` 的状态；类型与取值范围见声明。

#### `FloatTraits::lowest`（方法）

```cpp
static constexpr T LowestValue = std::numeric_limits<T>::lowest()
```

保存 `LowestValue` 的状态；类型与取值范围见声明。

#### `FloatTraits::infinity`（方法）

```cpp
static constexpr T Infinity = std::numeric_limits<T>::infinity()
```

保存 `Infinity` 的状态；类型与取值范围见声明。

#### `FloatTraits::quiet_NaN`（方法）

```cpp
static constexpr T NaN = std::numeric_limits<T>::quiet_NaN()
```

保存 `NaN` 的状态；类型与取值范围见声明。

#### `FloatTraits::ToBits`（方法）

```cpp
static BitsType ToBits(T value) noexcept
```

把浮点数的位模式取出（用于位级比较与排序）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FloatTraits::FromBits`（方法）

```cpp
static T FromBits(BitsType bits) noexcept
```

由位模式还原浮点数

- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pi`（字段）

```cpp
inline constexpr double Pi = 3.14159265358979323846
```

保存 `Pi` 的状态；类型与取值范围见声明。

#### `TwoPi`（字段）

```cpp
inline constexpr double TwoPi = 6.28318530717958647692
```

保存 `TwoPi` 的状态；类型与取值范围见声明。

#### `HalfPi`（字段）

```cpp
inline constexpr double HalfPi = 1.57079632679489661923
```

保存 `HalfPi` 的状态；类型与取值范围见声明。

#### `E`（字段）

```cpp
inline constexpr double E = 2.71828182845904523536
```

保存 `E` 的状态；类型与取值范围见声明。

#### `GoldenRatio`（字段）

```cpp
inline constexpr double GoldenRatio = 1.61803398874989484820
```

保存 `GoldenRatio` 的状态；类型与取值范围见声明。

#### `Sqrt2`（字段）

```cpp
inline constexpr double Sqrt2 = 1.41421356237309504880
```

保存 `Sqrt2` 的状态；类型与取值范围见声明。

#### `Ln2`（字段）

```cpp
inline constexpr double Ln2 = 0.69314718055994530942
```

保存 `Ln2` 的状态；类型与取值范围见声明。

#### `Ln10`（字段）

```cpp
inline constexpr double Ln10 = 2.30258509299404568402
```

保存 `Ln10` 的状态；类型与取值范围见声明。

#### `DegToRad`（字段）

```cpp
inline constexpr double DegToRad = Pi / 180.0
```

保存 `DegToRad` 的状态；类型与取值范围见声明。

#### `RadToDeg`（字段）

```cpp
inline constexpr double RadToDeg = 180.0 / Pi
```

保存 `RadToDeg` 的状态；类型与取值范围见声明。

#### `FixedPointDecimal`（类型）

```cpp
class FixedPointDecimal final {
```

Q16.16 定点数运算（raw 为 Int64 存储的定点整数）。

#### `FixedPointDecimal::FixedPointDecimal`（方法）

```cpp
FixedPointDecimal()
```

构造 `FixedPointDecimal`：按参数初始化实例。

#### `FixedPointDecimal::Add`（方法）

```cpp
static Int64 Add(Int64 a, Int64 b) noexcept
```

加法。

- 参数 `a`：操作数 a。
- 参数 `b`：操作数 b。
- 返回：结果。
#### `FixedPointDecimal::Sub`（方法）

```cpp
static Int64 Sub(Int64 a, Int64 b) noexcept
```

减法。

- 参数 `a`：操作数 a。
- 参数 `b`：操作数 b。
- 返回：结果。
#### `FixedPointDecimal::Multiply`（方法）

```cpp
static Int64 Multiply(Int64 a, Int64 b) noexcept
```

乘法（向零截断）。

- 参数 `a`：操作数 a。
- 参数 `b`：操作数 b。
- 返回：结果。
#### `FixedPointDecimal::Divide`（方法）

```cpp
static Int64 Divide(Int64 a, Int64 b) noexcept
```

除法（向零截断）。

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 返回：结果；b=0 返回 0。
#### `FixedPointDecimal::ScaleFactor`（方法）

```cpp
static constexpr Int64 ScaleFactor() noexcept
```

缩放因子。

## ASL/Mathematics/Numerical.h

#### `Absolute`（方法）

```cpp
T Absolute(T value) noexcept
```

绝对值（浮点标量专用）。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pi`（方法）

```cpp
T Pi() noexcept
```

π 的当前精度值。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerivativeCentral`（方法）

```cpp
T DerivativeCentral(TFunction&& function, T x, T step = T(0))
```

中心差分：截断误差 O(h²)，舍入误差 O(eps/h)。

- 参数 `function`：被求导函数。
- 参数 `x`：求导点。
- 参数 `step`：步长；传 0 表示按机器精度自动选取。
- 返回：一阶导数的近似值。
#### `DerivativeForward`（方法）

```cpp
T DerivativeForward(TFunction&& function, T x, T step = T(0))
```

前向差分：截断误差 O(h)，适合只能向右取值的场景。

- 参数 `function`：被求导函数。
- 参数 `x`：求导点。
- 参数 `step`：步长；传 0 表示自动选取。
- 返回：一阶导数的近似值。
#### `DerivativeBackward`（方法）

```cpp
T DerivativeBackward(TFunction&& function, T x, T step = T(0))
```

后向差分：截断误差 O(h)。

- 参数 `function`：被求导函数。
- 参数 `x`：求导点。
- 参数 `step`：步长；传 0 表示自动选取。
- 返回：一阶导数的近似值。
#### `SecondDerivative`（方法）

```cpp
T SecondDerivative(TFunction&& function, T x, T step = T(0))
```

二阶中心差分：截断误差 O(h²)。

- 参数 `function`：被求导函数。
- 参数 `x`：求导点。
- 参数 `step`：步长；传 0 表示自动选取（按 eps^(1/4)）。
- 返回：二阶导数的近似值。
#### `RichardsonDerivative`（方法）

```cpp
T RichardsonDerivative(TFunction&& function, T x, SizeType levels = 5)
```

Richardson 外推：对中心差分做 Romberg 式加速， 把截断误差从 O(h²) 逐级消去到 O(h^(2k))。

- 参数 `function`：被求导函数。
- 参数 `x`：求导点。
- 参数 `levels`：外推层数（越大越精确，但受舍入误差限制）。
- 返回：一阶导数的近似值。
#### `Trapezoid`（方法）

```cpp
T Trapezoid(TFunction&& function, T lower, T upper, SizeType intervals)
```

复合梯形公式。

- 参数 `function`：被积函数。
- 参数 `lower`：积分下限。
- 参数 `upper`：积分上限。
- 参数 `intervals`：区间数（至少 1）。
- 返回：定积分近似值。
#### `Simpson`（方法）

```cpp
T Simpson(TFunction&& function, T lower, T upper, SizeType intervals)
```

复合 Simpson 公式（区间数为奇数时自动加一）。

- 参数 `function`：被积函数。
- 参数 `lower`：积分下限。
- 参数 `upper`：积分上限。
- 参数 `intervals`：区间数（至少 2）。
- 返回：定积分近似值。
#### `AdaptiveSimpsonStep`（方法）

```cpp
T AdaptiveSimpsonStep(TFunction& function, T lower, T upper, T fLower, T fMiddle, T fUpper, T whole, T tolerance, SizeType depth)
```

自适应 Simpson 的递归体。

- 参数 `function`：被积函数。
- 参数 `lower`：区间下限。
- 参数 `upper`：区间上限。
- 参数 `fLower`：下限处函数值。
- 参数 `fMiddle`：中点处函数值。
- 参数 `fUpper`：上限处函数值。
- 参数 `whole`：整段 Simpson 值。
- 参数 `tolerance`：本段允许误差。
- 参数 `depth`：剩余递归深度。
- 返回：定积分近似值。
#### `AdaptiveSimpson`（方法）

```cpp
T AdaptiveSimpson(TFunction&& function, T lower, T upper, T tolerance, SizeType maxDepth = 20)
```

自适应 Simpson 积分（按误差估计自动细分）。

- 参数 `function`：被积函数。
- 参数 `lower`：积分下限。
- 参数 `upper`：积分上限。
- 参数 `tolerance`：绝对误差容限。
- 参数 `maxDepth`：最大递归深度（缺省 20，约等于 100 万个子区间）。
- 返回：定积分近似值。
#### `LegendreNode`（方法）

```cpp
void LegendreNode(SizeType order, SizeType index, T& node, T& weight)
```

计算 n 阶 Legendre 多项式在 [0,1] 上的第 个正根与权重 （Newton 迭代求解 P_n(x)=0）。

- 参数 `order`：阶数 n。
- 参数 `index`：根的下标 0..(n-1)/2。
- 参数 `node`：输出：节点。
- 参数 `weight`：输出：权重。
#### `GaussLegendre`（方法）

```cpp
T GaussLegendre(TFunction&& function, T lower, T upper, SizeType order)
```

Gauss-Legendre 求积（任意阶，节点与权重现场用 Newton 法算出）。

- 参数 `function`：被积函数。
- 参数 `lower`：积分下限。
- 参数 `upper`：积分上限。
- 参数 `order`：求积阶数（1..32，阶数越高对被积函数光滑性要求越高）。
- 返回：定积分近似值。
#### `OdePoint`（类型）

```cpp
struct OdePoint {
```

轨迹上的一个采样点。

- 类型参数 `T`：标量类型。
#### `OdePoint::Time`（字段）

```cpp
T Time
```

自变量（时间）。

#### `OdePoint::Value`（字段）

```cpp
T Value
```

状态值。

#### `Euler`（方法）

```cpp
Collections::List<OdePoint<T>> Euler(TFunction&& function, T initialTime, T initialValue, T endTime, SizeType steps)
```

显式 Euler 法（一阶，仅用于教学/对照）。

- 参数 `function`：右端函数 f(t, y)。
- 参数 `initialTime`：起始时间 t0。
- 参数 `initialValue`：初值 y0。
- 参数 `endTime`：终点时间 t1。
- 参数 `steps`：步数（至少 1）。
- 返回：含 steps+1 个点的轨迹。
#### `RungeKutta4`（方法）

```cpp
Collections::List<OdePoint<T>> RungeKutta4(TFunction&& function, T initialTime, T initialValue, T endTime, SizeType steps)
```

经典四阶 Runge-Kutta 法。

- 参数 `function`：右端函数 f(t, y)。
- 参数 `initialTime`：起始时间 t0。
- 参数 `initialValue`：初值 y0。
- 参数 `endTime`：终点时间 t1。
- 参数 `steps`：步数（至少 1）。
- 返回：含 steps+1 个点的轨迹。
#### `DormandPrinceStep`（方法）

```cpp
T DormandPrinceStep(TFunction& function, T time, T value, T step, T& nextValue)
```

Dormand-Prince 5(4) 的单步推进。 返回 5 阶解与 4 阶解的差（用于自适应步长）。

- 参数 `function`：右端函数。
- 参数 `time`：当前时间。
- 参数 `value`：当前状态。
- 参数 `step`：步长。
- 参数 `nextValue`：输出：5 阶推进后的状态。
- 返回：局部误差估计。
#### `DormandPrince`（方法）

```cpp
Collections::List<OdePoint<T>> DormandPrince(TFunction&& function, T initialTime, T initialValue, T endTime, T tolerance, T initialStep = T(0), SizeType maxSteps = 100000)
```

自适应 Dormand-Prince 5(4) 法：按局部误差自动调整步长， 每步都保证 |误差| ≤ 。

- 参数 `function`：右端函数 f(t, y)。
- 参数 `initialTime`：起始时间 t0。
- 参数 `initialValue`：初值 y0。
- 参数 `endTime`：终点时间 t1。
- 参数 `tolerance`：每步允许的绝对局部误差。
- 参数 `initialStep`：初始步长；传 0 表示取区间长度的 1/100。
- 参数 `maxSteps`：步数上限，防止死循环（缺省 100000）。
- 返回：自适应采样出的轨迹（终点保证存在）。
#### `Bisection`（方法）

```cpp
T Bisection(TFunction&& function, T lower, T upper, T tolerance = T(1e-12), SizeType maxIterations = 200)
```

二分法（要求区间端点异号）。

- 参数 `function`：目标函数。
- 参数 `lower`：区间左端。
- 参数 `upper`：区间右端。
- 参数 `tolerance`：收敛容限（区间宽度）。
- 参数 `maxIterations`：最大迭代次数。
- 返回：根。
#### `Newton`（方法）

```cpp
T Newton(TFunction&& function, TDerivative&& derivative, T initial, T tolerance = T(1e-12), SizeType maxIterations = 100)
```

Newton 迭代求根（需要导数）。

- 参数 `function`：目标函数。
- 参数 `derivative`：导函数。
- 参数 `initial`：初始猜测。
- 参数 `tolerance`：收敛容限（|x_{n+1} − x_n|）。
- 参数 `maxIterations`：最大迭代次数。
- 返回：根。
## ASL/Mathematics/NumericalAlgebra.h

#### `PowerIterationResult`（类型）

```cpp
struct PowerIterationResult {
```

幂迭代结果。

#### `PowerIterationResult::Zero`（方法）

```cpp
T EigenValue = ScalarTraits<T>::Zero()
```

按模最大的特征值。

#### `PowerIterationResult::EigenVector`（字段）

```cpp
Matrix<T> EigenVector
```

对应特征向量（已归一化，2-范数）。

#### `PowerIterationResult::Iterations`（字段）

```cpp
SizeType Iterations
```

实际迭代次数。

#### `PowerIterationResult::Converged`（字段）

```cpp
bool Converged = false
```

是否在容差内收敛。

#### `SvdResult`（类型）

```cpp
struct SvdResult {
```

SVD 分解结果（经济型）。

#### `SvdResult::SingularValues`（字段）

```cpp
Collections::List<T> SingularValues
```

奇异值（降序，长度 k = min(m, n)）。

#### `SvdResult::U`（字段）

```cpp
Matrix<T> U
```

左奇异向量 m×k（列对应 SingularValues[k]）。

#### `SvdResult::V`（字段）

```cpp
Matrix<T> V
```

右奇异向量 n×k（A = U·Σ·Vᵀ）。

#### `SvdResult::Success`（字段）

```cpp
bool Success = false
```

分解是否成功。

#### `LeastSquaresResult`（类型）

```cpp
struct LeastSquaresResult {
```

最小二乘结果。

#### `LeastSquaresResult::Solution`（字段）

```cpp
Matrix<T> Solution
```

解 x（长度 = A 的列数）。

#### `LeastSquaresResult::Residuals`（字段）

```cpp
Matrix<T> Residuals
```

残差向量 b - A·x。

#### `LeastSquaresResult::Zero`（方法）

```cpp
T ResidualNorm = ScalarTraits<T>::Zero()
```

残差 2-范数 ‖b - A·x‖₂。

#### `LeastSquaresResult::Success`（字段）

```cpp
bool Success = false
```

求解是否成功（A 列满秩且 AᵀA 正定）。

#### `NumericalAlgebra`（类型）

```cpp
class NumericalAlgebra final {
```

数值代数静态门面。

#### `NumericalAlgebra::NumericalAlgebra`（方法）

```cpp
NumericalAlgebra()
```

构造 `NumericalAlgebra`：按参数初始化实例。

#### `NumericalAlgebra::EuclideanNorm`（方法）

```cpp
static T EuclideanNorm(const Collections::List<T>& values)
```

2-范数。

- 参数 `values`：分量。
- 返回：‖v‖₂。
#### `NumericalAlgebra::PowerIteration`（方法）

```cpp
static PowerIterationResult<T> PowerIteration(const Matrix<T>& matrix, SizeType maxIterations = 1000, double tolerance = 1e-12)
```

幂迭代：求按模最大的特征对。初值取全 1 向量； 收敛判据 = 相邻两次 Rayleigh 商之差小于容差。

- 参数 `matrix`：方阵（n×n）。
- 参数 `maxIterations`：迭代上限。
- 参数 `tolerance`：特征值变化容差（相对）。
- 返回：主特征对。
#### `NumericalAlgebra::QrAlgorithmEigen`（方法）

```cpp
static Collections::List<T> QrAlgorithmEigen(const Matrix<T>& matrix, SizeType maxSweeps = 500)
```

对称矩阵 shifted QR 全谱特征值（Wilkinson 位移）。 每步做隐式对称 QR：Hessenberg 化后 bull-head 结构使对称阵一步三对角化， 简化实现直接对全矩阵做带位移的正交相似迭代（n 小时足够）。

- 参数 `matrix`：对称方阵。
- 参数 `maxSweeps`：QR 步上限。
- 返回：降序特征值。
#### `NumericalAlgebra::JacobiSvd`（方法）

```cpp
static SvdResult<T> JacobiSvd(const Matrix<T>& matrix, SizeType maxSweeps = 60)
```

单边 Jacobi SVD：正交化 A 的列得到 A = U·Σ·Vᵀ。 适合小中型稠密矩阵（O(k·n²) 每扫描，数值稳定）。

- 参数 `matrix`：m×n 矩阵（m ≥ n 时最佳；m < n 转置处理）。
- 参数 `maxSweeps`：Jacobi 扫描上限。
- 返回：经济型分解。
#### `NumericalAlgebra::ConditionNumber`（方法）

```cpp
static T ConditionNumber(const Matrix<T>& matrix)
```

1-范数条件数 κ₁(A) = ‖A‖₁·‖A⁻¹‖₁（病态时返回无穷大标签值）。

- 参数 `matrix`：非奇异方阵。
- 返回：条件数；矩阵奇异返回 0（调用方应先判奇异性）。
#### `NumericalAlgebra::LeastSquares`（方法）

```cpp
static LeastSquaresResult<T> LeastSquares(const Matrix<T>& matrixA, const Matrix<T>& vectorB)
```

最小二乘 min ‖Ax - b‖₂（正规方程 AᵀA·x = Aᵀb + Cholesky）。

- 参数 `matrixA`：m×n 系数矩阵（m ≥ n）。
- 参数 `vectorB`：m×1 观测向量。
- 返回：解、残差与残差范数。
#### `NumericalAlgebra::IterativeRefinement`（方法）

```cpp
static Matrix<T> IterativeRefinement(const Matrix<T>& matrixA, const Matrix<T>& vectorB, const Matrix<T>& solution, SizeType rounds = 2)
```

迭代精化：以当前解出发做若干轮残差修正（提升病态问题的有效精度）。 A 为方阵时直接解 A·δ = r；长方阵（最小二乘解）时经正规方程 (AᵀA)·δ = Aᵀr 求 δ。

- 参数 `matrixA`：系数矩阵（方阵或 m>n 长方阵）。
- 参数 `vectorB`：右端项。
- 参数 `solution`：初始解（长度 = A 的列数）。
- 参数 `rounds`：精化轮数。
- 返回：精化后的解。
#### `NumericalAlgebra::Multiply`（方法）

```cpp
static Matrix<T> Multiply(const Matrix<T>& left, const Matrix<T>& right)
```

矩阵乘法（本地实现，避免依赖 Matrix::operator* 的具体命名）。

- 参数 `left`：左矩阵 m×k。
- 参数 `right`：右矩阵 k×n。
- 返回：m×n 乘积。
## ASL/Mathematics/OdeSolver.h

#### `OdeOptions`（类型）

```cpp
struct OdeOptions {
```

常微分方程求解器的公共选项：误差容限、步长上下限、步数上限、牛顿迭代参数。 显式方法用 RelativeTolerance / AbsoluteTolerance 做自适应控制， 隐式方法用同一组容限驱动步长加倍（Richardson）误差估计。

#### `OdeOptions::RelativeTolerance`（字段）

```cpp
Float64 RelativeTolerance = 1e-8
```

相对误差容限；每个分量的标度为 AbsoluteTolerance + RelativeTolerance·|y|。

#### `OdeOptions::AbsoluteTolerance`（字段）

```cpp
Float64 AbsoluteTolerance = 1e-10
```

绝对误差容限；状态分量接近 0 时它决定标度，必须为正。

#### `OdeOptions::InitialStep`（字段）

```cpp
Float64 InitialStep = 0.0
```

初始步长（含符号由区间方向决定，此处只取绝对值）；0 表示按 Hairer 经验公式自动选取。

#### `OdeOptions::MinimumStep`（字段）

```cpp
Float64 MinimumStep = 0.0
```

允许的最小步长绝对值；0 表示按 16·eps·max(|t0|,|t1|,1) 自动选取。

#### `OdeOptions::MaximumStep`（字段）

```cpp
Float64 MaximumStep = 0.0
```

允许的最大步长绝对值；0 表示不超过整个积分区间长度。

#### `OdeOptions::FixedStep`（字段）

```cpp
Float64 FixedStep = 0.0
```

固定步长绝对值；大于 0 时关闭自适应控制（步长会被均匀化以便测收敛阶）。

#### `OdeOptions::MaximumSteps`（字段）

```cpp
SizeType MaximumSteps = 1000000
```

接受与拒绝步骤总数上限，超过即失败，防止 f 病态时无限循环。

#### `OdeOptions::MaximumNewtonIterations`（字段）

```cpp
SizeType MaximumNewtonIterations = 20
```

隐式方法每步牛顿迭代的最大次数，超过即视为本步失败。

#### `OdeOptions::NewtonTolerance`（字段）

```cpp
Float64 NewtonTolerance = 1e-10
```

隐式方法牛顿迭代的收敛阈值（相对状态量级的最大残差分量的上界）。

#### `OdeOptions::SafetyFactor`（字段）

```cpp
Float64 SafetyFactor = 0.9
```

PI 控制器安全系数，正常取值 0.8 至 0.9。

#### `OdeOptions::MinimumFactor`（字段）

```cpp
Float64 MinimumFactor = 0.2
```

单次步长缩小倍率的下限，防止控制器过度悲观。

#### `OdeOptions::MaximumFactor`（字段）

```cpp
Float64 MaximumFactor = 10.0
```

单次步长放大倍率的上限，防止控制器过度乐观。

#### `OdeOptions::StoreDenseOutput`（字段）

```cpp
bool StoreDenseOutput = true
```

是否记录稠密输出系数；关闭后 OdeSolution::InterpolateAt 退化为线性插值。

#### `OdeOptions::UseMaximumNorm`（字段）

```cpp
bool UseMaximumNorm = false
```

误差范数是否取最大范数；false 表示取按分量缩放后的均方根（与 scipy 一致）。

#### `OdeOptions::JacobianStep`（字段）

```cpp
Float64 JacobianStep = 0.0
```

数值雅可比的相对差分步长；0 表示 cbrt(eps) ≈ 6.06e-6。

#### `OdeOptions::EventTimeTolerance`（字段）

```cpp
Float64 EventTimeTolerance = 1e-12
```

事件时刻的定位容差（相对 max(1,|t|)）；SolveWithEvents 用它决定二分终止。

#### `OdeStepInfo`（类型）

```cpp
struct OdeStepInfo {
```

单个已接受步骤的观察者载荷；State 指针只在回调期间有效。

#### `OdeStepInfo::Time`（字段）

```cpp
Float64 Time = 0.0
```

本步结束时刻。

#### `OdeStepInfo::State`（字段）

```cpp
const Float64* State = nullptr
```

本步结束状态，长度为 Dimension，仅回调期间有效。

#### `OdeStepInfo::Dimension`（字段）

```cpp
SizeType Dimension
```

状态维数。

#### `OdeStepInfo::StepSize`（字段）

```cpp
Float64 StepSize = 0.0
```

本步实际步长（含符号：向后积分时为负）。

#### `OdeStepInfo::AcceptedStep`（字段）

```cpp
UInt64 AcceptedStep
```

已接受步的序号（从 0 开始）。

#### `OdeStepInfo::Interpolation`（字段）

```cpp
const class OdeDenseSegment* Interpolation = nullptr
```

本步的稠密输出段指针；未开启稠密输出时为 nullptr，仅回调期间有效。

#### `NullOdeObserver`（类型）

```cpp
struct NullOdeObserver {
```

空观察者：满足步骤回调契约但什么都不做，用作默认模板实参。

#### `NullOdeObserver::operator`（方法）

```cpp
void operator()(const OdeStepInfo& info) const noexcept
```

忽略一次已接受步骤。

- 参数 `info`：步骤信息。
#### `OdeResult`（类型）

```cpp
struct OdeResult {
```

初值问题的求解结果：时间序列、对应状态、步数与函数求值计数、成败标志。 Times 与 States 等长且同步，States[k] 的维数等于初始状态的维数。

#### `OdeResult::Times`（字段）

```cpp
Collections::List<Float64> Times
```

输出时间序列（含 t0 与终点，单调按积分方向排列）。

#### `OdeResult::States`（字段）

```cpp
Collections::List<Collections::List<Float64>> States
```

与 Times 一一对应的状态序列。

#### `OdeResult::LastStep`（字段）

```cpp
Float64 LastStep = 0.0
```

最后一个被接受步骤的步长（含符号）。

#### `OdeResult::AcceptedSteps`（字段）

```cpp
UInt64 AcceptedSteps
```

被接受的步数。

#### `OdeResult::RejectedSteps`（字段）

```cpp
UInt64 RejectedSteps
```

被拒绝（误差超限或牛顿失败）的步数。

#### `OdeResult::FunctionEvals`（字段）

```cpp
UInt64 FunctionEvals
```

右端函数 f 的调用次数（含拒绝步骤与雅可比求导的调用）。

#### `OdeResult::Success`（字段）

```cpp
bool Success = false
```

是否成功；false 时 Error 给出原因且结果可能只含部分轨迹。

#### `OdeResult::Error`（字段）

```cpp
String Error
```

失败原因（中文可读文本）；成功时为空串。

#### `OdeResult::Dimension`（方法）

```cpp
SizeType Dimension() const noexcept
```

状态维数（由首个状态推出，无状态时为 0）。

- 返回：状态向量维数。
#### `OdeResult::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有任何采样点。

- 返回：Times 为空时返回 true。
#### `OdeResult::FinalState`（方法）

```cpp
Collections::List<Float64> FinalState() const
```

终点状态（拷贝；无采样点时返回空列表）。

- 返回：最后一个采样点的状态。
#### `OdeDenseSegment`（类型）

```cpp
class OdeDenseSegment {
```

一步的稠密输出段：在归一化变量 s = (time - T0) / Step 上给出 y(s) = Start + Step · Σ_{k=1..Degree} Coefficients[k-1] · s^k。 该形式同时容纳 DOPRI5 的四次延拓、RK23 的三次延拓与 Hermite 三次插值。

#### `OdeDenseSegment::T0`（字段）

```cpp
Float64 T0 = 0.0
```

本段起始时刻。

#### `OdeDenseSegment::Step`（字段）

```cpp
Float64 Step = 0.0
```

本段步长（含符号）；为 0 时该段不可用于插值。

#### `OdeDenseSegment::Start`（字段）

```cpp
Collections::List<Float64> Start
```

本段起始状态 y(T0)。

#### `OdeDenseSegment::Coefficients`（字段）

```cpp
Collections::List<Float64> Coefficients
```

系数表，行主序存储：Coefficients[power · Dimension + component]，power 从 1 开始。

#### `OdeDenseSegment::Degree`（字段）

```cpp
SizeType Degree
```

系数行数（幂次个数）：4 表示四次多项式，3 表示三次多项式。

#### `OdeDenseSegment::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

本段是否可用于插值。

- 返回：Step 非 0、Degree 非 0 且 Start 非空时返回 true。
#### `OdeDenseSegment::Dimension`（方法）

```cpp
SizeType Dimension() const noexcept
```

状态维数。

- 返回：Start 的元素个数。
#### `OdeDenseSegment::EndTime`（方法）

```cpp
Float64 EndTime() const noexcept
```

本段结束时刻（T0 + Step）。

- 返回：结束时刻。
#### `OdeDenseSegment::Contains`（方法）

```cpp
bool Contains(Float64 time) const noexcept
```

判断时刻是否落在本段闭区间内（自动处理向后积分）。

- 参数 `time`：待判定的时刻。
- 返回：落在 [T0, T0+Step] 或 [T0+Step, T0] 内时返回 true。
#### `OdeDenseSegment::Evaluate`（方法）

```cpp
bool Evaluate(Float64 time, Collections::List<Float64>& state) const
```

在本段内求值。

- 参数 `time`：时刻，必须落在 Contains(time) 为真的范围内。
- 参数 `state`：输出：状态向量（会被 Resize 到 Dimension()）。
- 返回：时刻越界或段非法时返回 false，此时 state 不被修改。
#### `OdeDenseSegment::EvaluateComponent`（方法）

```cpp
Float64 EvaluateComponent(SizeType component, Float64 time) const
```

在本段内求单个分量。

- 参数 `component`：分量下标，必须小于 Dimension()。
- 参数 `time`：时刻，必须落在 Contains(time) 为真的范围内。
- 返回：分量值；越界或段非法时返回 quiet_NaN。
#### `OdeSolution`（类型）

```cpp
class OdeSolution {
```

解 + 稠密输出段：OdeResult 给出采样点，Segments 允许在步内任意时刻求值。 DormandPrince45 的 Solve 会把结果写入其内部的 OdeSolution。

#### `OdeSolution::Result`（字段）

```cpp
OdeResult Result
```

采样点结果（时间、状态、计数、成败）。

#### `OdeSolution::Segments`（字段）

```cpp
Collections::List<OdeDenseSegment> Segments
```

按时间升序排列的稠密输出段；关闭稠密输出时为空。

#### `OdeSolution::FindSegment`（方法）

```cpp
SizeType FindSegment(Float64 time) const noexcept
```

查找覆盖给定时刻的段。

- 参数 `time`：查询时刻。
- 返回：命中段的下标；未命中返回 InvalidIndex。
#### `OdeSolution::InterpolateAt`（方法）

```cpp
bool InterpolateAt(Float64 time, Collections::List<Float64>& state) const
```

在任意时刻求值：优先用稠密段，无稠密段时退化为采样点线性插值。

- 参数 `time`：时刻，应落在 [t0, t1]（向后积分时为 [t1, t0]）内。
- 参数 `state`：输出：状态向量。
- 返回：区间外或无任何数据时返回 false。
#### `OdeSolution::InterpolateAt`（方法）

```cpp
Collections::List<Float64> InterpolateAt(Float64 time) const
```

在任意时刻求值（返回新列表的重载）。

- 参数 `time`：时刻。
- 返回：状态向量；失败时返回空列表。
#### `OdeSolution::InterpolateComponent`（方法）

```cpp
Float64 InterpolateComponent(SizeType component, Float64 time) const
```

在任意时刻求单个分量。

- 参数 `component`：分量下标。
- 参数 `time`：时刻。
- 返回：分量值；失败时返回 quiet_NaN。
#### `OdeMethod`（类型）

```cpp
enum class OdeMethod : Int32 {
```

求解方法标识；供 SolveOde / CheckConvergenceOrder 在运行时选择算法。

#### `ClassicRungeKutta4`（枚举值）

```cpp
ClassicRungeKutta4 = 0
```

经典四阶定步长 Runge-Kutta。

#### `RungeKuttaFehlberg45`（枚举值）

```cpp
RungeKuttaFehlberg45 = 1
```

Fehlberg 4(5) 自适应（无 FSAL）。

#### `DormandPrince45`（枚举值）

```cpp
DormandPrince45 = 2
```

Dormand-Prince 5(4) 自适应（FSAL + 四次稠密输出）。

#### `BogackiShampine32`（枚举值）

```cpp
BogackiShampine32 = 3
```

Bogacki-Shampine 3(2) 自适应（FSAL）。

#### `ImplicitEuler`（枚举值）

```cpp
ImplicitEuler = 4
```

隐式欧拉（一阶，L-稳定）。

#### `TrapezoidalRule`（枚举值）

```cpp
TrapezoidalRule = 5
```

梯形公式（二阶，A-稳定）。

#### `BackwardDifferentiation2`（枚举值）

```cpp
BackwardDifferentiation2 = 6
```

二阶后向差分（BDF2，二阶，L-稳定）。

#### `OdeMethodName`（方法）

```cpp
inline const char* OdeMethodName(OdeMethod method) noexcept
```

方法标识的可读名称。

- 参数 `method`：方法标识。
- 返回：静态字符串，永不为空。
#### `OdeEvent`（类型）

```cpp
struct OdeEvent {
```

事件记录：事件发生的时刻、状态、穿越方向与是否为终止事件。

#### `OdeEvent::Time`（字段）

```cpp
Float64 Time = 0.0
```

事件时刻（在稠密插值上定位到 EventTimeTolerance 以内）。

#### `OdeEvent::State`（字段）

```cpp
Collections::List<Float64> State
```

事件时刻的状态。

#### `OdeEvent::Direction`（字段）

```cpp
Int32 Direction
```

穿越方向：+1 表示事件函数由负变正，-1 表示由正变负。

#### `OdeEvent::Terminal`（字段）

```cpp
bool Terminal = false
```

该事件是否被标记为终止事件。

#### `OdeEventResult`（类型）

```cpp
struct OdeEventResult {
```

带事件检测的求解结果：解 + 事件列表 + 是否提前终止。

#### `OdeEventResult::Result`（字段）

```cpp
OdeResult Result
```

解；终止事件时最后一个采样点被替换为事件时刻与事件状态。

#### `OdeEventResult::Events`（字段）

```cpp
Collections::List<OdeEvent> Events
```

按时间升序排列的事件记录。

#### `OdeEventResult::Terminated`（字段）

```cpp
bool Terminated = false
```

是否因终止事件提前结束积分。

#### `OdeEventResult::HasEvent`（方法）

```cpp
bool HasEvent() const noexcept
```

是否至少检测到一个事件。

- 返回：Events 非空时返回 true。
#### `OdeOrderStudy`（类型）

```cpp
struct OdeOrderStudy {
```

收敛阶研究的测量结果：各级步长、对应误差、观测阶与最小二乘拟合阶。

#### `OdeOrderStudy::Method`（字段）

```cpp
OdeMethod Method = OdeMethod::ClassicRungeKutta4
```

被检验的方法。

#### `OdeOrderStudy::StepSizes`（字段）

```cpp
Collections::List<Float64> StepSizes
```

各级使用的步长（随级数递减）。

#### `OdeOrderStudy::Errors`（字段）

```cpp
Collections::List<Float64> Errors
```

各级终点状态的绝对误差（与 exactFinal 的最大分量差）。

#### `OdeOrderStudy::ObservedOrders`（字段）

```cpp
Collections::List<Float64> ObservedOrders
```

相邻两级之间的观测阶 log(e_k / e_{k+1}) / log(h_k / h_{k+1})。

#### `OdeOrderStudy::LeastSquaresOrder`（字段）

```cpp
Float64 LeastSquaresOrder = 0.0
```

对 (log h, log e) 做最小二乘拟合得到的阶（斜率的相反数）。

#### `OdeOrderStudy::Success`（字段）

```cpp
bool Success = false
```

是否所有级别都成功积分且误差为正、可用于拟合。

#### `OdeOrderStudy::Error`（字段）

```cpp
String Error
```

失败原因；成功时为空串。

#### `requires`（方法）

```cpp
concept OdeRightHandSide = requires(TFunction& function, Float64 time, const Float64* state, Float64* derivative) { function(time, state, derivative); }
```

右端函数契约：可由 f(t, y, dydt) 调用的可调用对象。

- 类型参数 `TFunction`：待检验的可调用类型。
#### `OdeListAdapter`（类型）

```cpp
class OdeListAdapter {
```

适配器：把收 `List<Float64>` 的右端函数包装成指针契约。 每次调用把指针内容拷进内部缓冲；缓冲按维数预留，调用期不再分配。

- 类型参数 `TListFunction`：可调用类型，签名为 void operator()(Float64, const List<Float64>&, List<Float64>&)。
#### `OdeListAdapter::Function`（字段）

```cpp
TListFunction Function
```

被包装的列表式右端函数。

#### `OdeListAdapter::OdeListAdapter`（方法）

```cpp
OdeListAdapter()
```

构造 0 维适配器；使用前必须调用 ResetDimension。

#### `OdeListAdapter::OdeListAdapter`（方法）

```cpp
OdeListAdapter(TListFunction function, SizeType dimension) : Function(std::move(function))
```

用列表式函数与状态维数构造适配器。

- 参数 `function`：被包装的列表式右端函数。
- 参数 `dimension`：状态维数，必须大于 0。
#### `OdeListAdapter::ResetDimension`（方法）

```cpp
void ResetDimension(SizeType dimension)
```

重新绑定状态维数并预留内部缓冲。

- 参数 `dimension`：状态维数；0 表示清空缓冲。
#### `OdeListAdapter::operator`（方法）

```cpp
void operator()(Float64 time, const Float64* input, Float64* output)
```

按指针契约调用被包装的函数。

- 参数 `time`：当前时刻。
- 参数 `input`：当前状态数组，长度为维数。
- 参数 `output`：输出：导数数组，长度为维数。
#### `OdeSmallVectorAdapter`（类型）

```cpp
class OdeSmallVectorAdapter {
```

适配器：把收 `SmallVector<Float64, N>` 的右端函数包装成指针契约。

- 类型参数 `TVectorFunction`：可调用类型，签名为 void operator()(Float64, const SmallVector<Float64, N>&, SmallVector<Float64, N>&)。
- 类型参数 `N`：SmallVector 的内联容量。
#### `OdeSmallVectorAdapter::Function`（字段）

```cpp
TVectorFunction Function
```

被包装的 SmallVector 式右端函数。

#### `OdeSmallVectorAdapter::OdeSmallVectorAdapter`（方法）

```cpp
OdeSmallVectorAdapter()
```

构造 0 维适配器；使用前必须调用 ResetDimension。

#### `OdeSmallVectorAdapter::OdeSmallVectorAdapter`（方法）

```cpp
OdeSmallVectorAdapter(TVectorFunction function, SizeType dimension) : Function(std::move(function))
```

用 SmallVector 式函数与状态维数构造适配器。

- 参数 `function`：被包装的函数。
- 参数 `dimension`：状态维数，必须不大于 N，超出部分被截断。
#### `OdeSmallVectorAdapter::ResetDimension`（方法）

```cpp
void ResetDimension(SizeType dimension)
```

重新绑定状态维数。

- 参数 `dimension`：状态维数；超过 N 时按 N 截断。
#### `OdeSmallVectorAdapter::operator`（方法）

```cpp
void operator()(Float64 time, const Float64* input, Float64* output)
```

按指针契约调用被包装的函数。

- 参数 `time`：当前时刻。
- 参数 `input`：当前状态数组，长度为维数。
- 参数 `output`：输出：导数数组，长度为维数。
#### `MakeOdeListFunction`（方法）

```cpp
OdeListAdapter<std::decay_t<TListFunction>> MakeOdeListFunction( TListFunction&& function, SizeType dimension)
```

构造收 `List<Float64>` 的右端函数的指针契约适配器。

- 参数 `function`：被包装的列表式右端函数。
- 参数 `dimension`：状态维数。
- 类型参数 `TListFunction`：列表式右端函数类型。
- 返回：可直接传给求解器的适配器对象。
#### `MakeOdeSmallVectorFunction`（方法）

```cpp
OdeSmallVectorAdapter<std::decay_t<TVectorFunction>, N> MakeOdeSmallVectorFunction( TVectorFunction&& function, SizeType dimension)
```

构造收 `SmallVector<Float64, N>` 的右端函数的指针契约适配器。

- 参数 `function`：被包装的函数。
- 参数 `dimension`：状态维数，必须不大于 N。
- 类型参数 `N`：SmallVector 的内联容量。
- 类型参数 `TVectorFunction`：SmallVector 式右端函数类型。
- 返回：可直接传给求解器的适配器对象。
#### `OdeIsFinite`（方法）

```cpp
inline bool OdeIsFinite(Float64 value) noexcept
```

浮点值是否为有限值（排除 NaN 与正负无穷）。

- 参数 `value`：待检查的值。
- 返回：有限值返回 true。
#### `OdeErrorWithValue`（方法）

```cpp
inline String OdeErrorWithValue(const char* prefix, Float64 value)
```

把 ASCII 前缀与一个浮点量拼成错误消息。

- 参数 `prefix`：前缀文本（UTF-8，不含格式符）。
- 参数 `value`：追加到末尾的浮点量，按 %.6g 打印。
- 返回：拼接后的字符串。
#### `OdeErrorWithCount`（方法）

```cpp
inline String OdeErrorWithCount(const char* prefix, UInt64 value)
```

把 ASCII 前缀与一个无符号整数拼成错误消息。

- 参数 `prefix`：前缀文本。
- 参数 `value`：追加到末尾的整数。
- 返回：拼接后的字符串。
#### `OdeEvaluator`（类型）

```cpp
class OdeEvaluator {
```

带计数的右端函数调用器：统一处理指针契约与容器契约（收 List 的写法）， 并累计调用次数供 OdeResult::FunctionEvals 报告。

- 类型参数 `TFunction`：右端函数类型。
#### `OdeEvaluator::OdeEvaluator`（方法）

```cpp
explicit OdeEvaluator(TFunction& function) noexcept : functionReference(function)
```

绑定右端函数。

- 参数 `function`：右端函数引用，生命周期必须覆盖本对象。
#### `OdeEvaluator::operator`（方法）

```cpp
void operator()(Float64 time, const Float64* state, Float64* derivative, SizeType dimension)
```

调用 f 并累计计数。

- 参数 `time`：当前时刻。
- 参数 `state`：状态数组，长度为 dimension。
- 参数 `derivative`：输出：导数数组，长度为 dimension。
- 参数 `dimension`：状态维数。
#### `OdeEvaluator::Count`（方法）

```cpp
UInt64 Count() const noexcept
```

累计的调用次数。

- 返回：f 被调用的总次数。
#### `OdeScaledNorm`（方法）

```cpp
inline Float64 OdeScaledNorm(const Float64* error, const Float64* scale, SizeType dimension, bool maximumNorm) noexcept
```

计算按分量缩放的误差范数（默认均方根，可切最大范数）。

- 参数 `error`：误差向量，长度为 dimension。
- 参数 `scale`：标度向量，长度为 dimension，元素必须为正。
- 参数 `dimension`：向量长度。
- 参数 `maximumNorm`：true 表示取最大范数。
- 返回：缩放后的范数；含非有限元素时返回正无穷。
#### `OdeBuildHermiteSegment`（方法）

```cpp
inline void OdeBuildHermiteSegment(Float64 t0, Float64 step, const Float64* start, const Float64* end, const Float64* startDerivative, const Float64* endDerivative, SizeType dimension, OdeDenseSegment& segment)
```

用两端值与两端导数构造三次 Hermite 稠密输出段。

- 参数 `t0`：段起始时刻。
- 参数 `step`：段步长（含符号）。
- 参数 `start`：段起始状态，长度为 dimension。
- 参数 `end`：段结束状态，长度为 dimension。
- 参数 `startDerivative`：段起始导数 f(t0, start)。
- 参数 `endDerivative`：段结束导数 f(t0+step, end)。
- 参数 `dimension`：状态维数。
- 参数 `segment`：输出：三次 Hermite 段（Degree = 3）。
#### `OdeBuildContinuationSegment`（方法）

```cpp
inline void OdeBuildContinuationSegment(Float64 t0, Float64 step, const Float64* start, const Float64* stages, SizeType stageCount, const Float64* weights, SizeType degree, SizeType dimension, OdeDenseSegment& segment)
```

用连续延拓权重构造稠密输出段：系数由各 RK 级导数的线性组合给出， Degree 等于权重矩阵的行数（DOPRI5 为 4，RK23 为 3）。

- 参数 `t0`：段起始时刻。
- 参数 `step`：段步长（含符号）。
- 参数 `start`：段起始状态，长度为 dimension。
- 参数 `stages`：级导数数组，按级主序展开。
- 参数 `stageCount`：级数（含 FSAL 的末端导数）。
- 参数 `weights`：延拓系数矩阵，行主序，尺寸为 degree × stageCount。
- 参数 `degree`：延拓多项式的系数行数。
- 参数 `dimension`：状态维数。
- 参数 `segment`：输出：稠密输出段。
#### `OdeRkTableau`（类型）

```cpp
struct OdeRkTableau {
```

显式 Runge-Kutta 表：级系数、主公式权重、误差权重、稠密输出权重。

#### `OdeRkTableau::Stages`（字段）

```cpp
SizeType Stages
```

级数（不含 FSAL 追加的末端导数）。

#### `OdeRkTableau::A`（字段）

```cpp
const Float64* A = nullptr
```

严格下三角系数 A，行主序，尺寸为 Stages × Stages（零填充）。

#### `OdeRkTableau::B`（字段）

```cpp
const Float64* B = nullptr
```

主公式权重 b，长度 Stages。

#### `OdeRkTableau::C`（字段）

```cpp
const Float64* C = nullptr
```

级时刻系数 c，长度 Stages；c[0] 必须为 0。

#### `OdeRkTableau::E`（字段）

```cpp
const Float64* E = nullptr
```

误差权重，长度 Stages 或 Stages+1（FSAL 时含末端导数）。

#### `OdeRkTableau::ErrorOrder`（字段）

```cpp
SizeType ErrorOrder = 1
```

误差估计对应阶数 q，用于步长控制器指数 -1/(q+1)。

#### `OdeRkTableau::Fsal`（字段）

```cpp
bool Fsal = false
```

是否需要 FSAL 级：接受步后把 f(t+h, y_new) 复用为下一步的第一级。

#### `OdeRkTableau::DenseWeights`（字段）

```cpp
const Float64* DenseWeights = nullptr
```

连续延拓权重矩阵，行主序，尺寸为 DenseDegree × (Stages+1)；空表示无专用延拓。

#### `OdeRkTableau::DenseDegree`（字段）

```cpp
SizeType DenseDegree
```

连续延拓的系数行数；0 表示该表没有专用延拓（退化为三次 Hermite）。

#### `Dopri5A`（字段）

```cpp
inline constexpr Float64 Dopri5A[36] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0 / 5.0, 0.0, 0.0, 0.0, 0.0, 0.0, 3.0 / 40.0, 9.0 / 40.0, 0.0, 0.0, 0.0, 0.0, 44.0 / 45.0, -56.0 / 15.0, 32.0 / 9.0, 0.0, 0.0, 0.0, 19372.0 / 6561.0, -25360.0 / 2187.0, 64448.0 / 6561.0, -212.0 / 729.0, 0.0, 0.0, 9017.0 / 31...
```

DOPRI5 的 6 级系数 A（零填充的 6×6）。

#### `Dopri5B`（字段）

```cpp
inline constexpr Float64 Dopri5B[6] = { 35.0 / 384.0, 0.0, 500.0 / 1113.0, 125.0 / 192.0, -2187.0 / 6784.0, 11.0 / 84.0, }
```

DOPRI5 的主公式权重 b。

#### `Dopri5C`（字段）

```cpp
inline constexpr Float64 Dopri5C[6] = { 0.0, 1.0 / 5.0, 3.0 / 10.0, 4.0 / 5.0, 8.0 / 9.0, 1.0, }
```

DOPRI5 的级时刻系数 c。

#### `Dopri5E`（字段）

```cpp
inline constexpr Float64 Dopri5E[7] = { -71.0 / 57600.0, 0.0, 71.0 / 16695.0, -71.0 / 1920.0, 17253.0 / 339200.0, -22.0 / 525.0, 1.0 / 40.0, }
```

DOPRI5 的误差权重（含 FSAL 末端导数，长度 7）。

#### `Dopri5P`（字段）

```cpp
inline constexpr Float64 Dopri5P[28] = { 1.0, -8048581381.0 / 2820520608.0, 8663915743.0 / 2820520608.0, -12715105075.0 / 11282082432.0, 0.0, 0.0, 0.0, 0.0, 0.0, 131558114200.0 / 32700410799.0, -68118460800.0 / 10900136933.0, 87487479700.0 / 32700410799.0, 0.0, -1754552775.0 / 470086768.0, 141998...
```

DOPRI5 的四次连续延拓权重 P（7 级 × 4 行，行主序）。

#### `Bs23A`（字段）

```cpp
inline constexpr Float64 Bs23A[9] = { 0.0, 0.0, 0.0, 1.0 / 2.0, 0.0, 0.0, 0.0, 3.0 / 4.0, 0.0, }
```

RK23（Bogacki-Shampine 3(2)）的 3 级系数 A（零填充的 3×3）。

#### `Bs23B`（字段）

```cpp
inline constexpr Float64 Bs23B[3] = { 2.0 / 9.0, 1.0 / 3.0, 4.0 / 9.0 }
```

RK23 的主公式权重 b。

#### `Bs23C`（字段）

```cpp
inline constexpr Float64 Bs23C[3] = { 0.0, 1.0 / 2.0, 3.0 / 4.0 }
```

RK23 的级时刻系数 c。

#### `Bs23E`（字段）

```cpp
inline constexpr Float64 Bs23E[4] = { 5.0 / 72.0, -1.0 / 12.0, -1.0 / 9.0, 1.0 / 8.0, }
```

RK23 的误差权重（含 FSAL 末端导数，长度 4）。

#### `Bs23P`（字段）

```cpp
inline constexpr Float64 Bs23P[12] = { 1.0, -4.0 / 3.0, 5.0 / 9.0, 0.0, 1.0, -2.0 / 3.0, 0.0, 4.0 / 3.0, -8.0 / 9.0, 0.0, -1.0, 1.0, }
```

RK23 的三次连续延拓权重 P（4 级 × 3 行，行主序）。

#### `Rkf45A`（字段）

```cpp
inline constexpr Float64 Rkf45A[36] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0 / 4.0, 0.0, 0.0, 0.0, 0.0, 0.0, 3.0 / 32.0, 9.0 / 32.0, 0.0, 0.0, 0.0, 0.0, 1932.0 / 2197.0, -7200.0 / 2197.0, 7296.0 / 2197.0, 0.0, 0.0, 0.0, 439.0 / 216.0, -8.0, 3680.0 / 513.0, -845.0 / 4104.0, 0.0, 0.0, -8.0 / 27.0, 2.0...
```

RKF45（Fehlberg 4(5)）的 6 级系数 A（零填充的 6×6）。

#### `Rkf45B`（字段）

```cpp
inline constexpr Float64 Rkf45B[6] = { 16.0 / 135.0, 0.0, 6656.0 / 12825.0, 28561.0 / 56430.0, -9.0 / 50.0, 2.0 / 55.0, }
```

RKF45 的五阶主公式权重 b。

#### `Rkf45C`（字段）

```cpp
inline constexpr Float64 Rkf45C[6] = { 0.0, 1.0 / 4.0, 3.0 / 8.0, 12.0 / 13.0, 1.0, 1.0 / 2.0, }
```

RKF45 的级时刻系数 c。

#### `Rkf45E`（字段）

```cpp
inline constexpr Float64 Rkf45E[6] = { 16.0 / 135.0 - 25.0 / 216.0, 0.0, 6656.0 / 12825.0 - 1408.0 / 2565.0, 28561.0 / 56430.0 - 2197.0 / 4104.0, -9.0 / 50.0 + 1.0 / 5.0, 2.0 / 55.0, }
```

RKF45 的误差权重 b - b*（无 FSAL，长度 6）。

#### `Rk4A`（字段）

```cpp
inline constexpr Float64 Rk4A[16] = { 0.0, 0.0, 0.0, 0.0, 0.5, 0.0, 0.0, 0.0, 0.0, 0.5, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, }
```

经典 RK4 的 4 级系数 A（零填充的 4×4）。

#### `Rk4B`（字段）

```cpp
inline constexpr Float64 Rk4B[4] = { 1.0 / 6.0, 1.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 }
```

经典 RK4 的主公式权重 b。

#### `Rk4C`（字段）

```cpp
inline constexpr Float64 Rk4C[4] = { 0.0, 0.5, 0.5, 1.0 }
```

经典 RK4 的级时刻系数 c。

#### `Rk4E`（字段）

```cpp
inline constexpr Float64 Rk4E[4] = { 0.0, 0.0, 0.0, 0.0 }
```

经典 RK4 的占位误差权重：全零，驱动器据此改用固定步长。

#### `Dopri5Tableau`（方法）

```cpp
inline OdeRkTableau Dopri5Tableau() noexcept
```

DOPRI5 的 Butcher 表描述（FSAL + 四次延拓）。

- 返回：指向静态表数据的描述结构。
#### `BogackiShampineTableau`（方法）

```cpp
inline OdeRkTableau BogackiShampineTableau() noexcept
```

RK23 的 Butcher 表描述（FSAL + 三次延拓）。

- 返回：指向静态表数据的描述结构。
#### `FehlbergTableau`（方法）

```cpp
inline OdeRkTableau FehlbergTableau() noexcept
```

RKF45 的 Butcher 表描述（无 FSAL，仅有 Hermite 稠密输出）。

- 返回：指向静态表数据的描述结构。
#### `ClassicRk4Tableau`（方法）

```cpp
inline OdeRkTableau ClassicRk4Tableau() noexcept
```

经典 RK4 的 Butcher 表描述（无嵌入式误差估计，只用于定步长）。

- 返回：指向静态表数据的描述结构。
#### `OdeInterval`（类型）

```cpp
struct OdeInterval {
```

区间长度与方向：Span 为 |t1-t0|，Direction 为 +1 或 -1。

#### `OdeInterval::Span`（字段）

```cpp
Float64 Span = 0.0
```

区间长度（非负）。

#### `OdeInterval::Direction`（字段）

```cpp
Float64 Direction = 1.0
```

积分方向：t1 大于等于 t0 时为 +1，否则为 -1。

#### `OdeInterval::Empty`（字段）

```cpp
bool Empty = true
```

区间是否为零长度。

#### `MakeOdeInterval`（方法）

```cpp
inline OdeInterval MakeOdeInterval(Float64 t0, Float64 t1) noexcept
```

把 t0、t1 归一化成区间描述。

- 参数 `t0`：起始时刻。
- 参数 `t1`：结束时刻。
- 返回：区间描述；t0 与 t1 相等时 Empty 为 true。
#### `ValidateOdeOptions`（方法）

```cpp
inline bool ValidateOdeOptions(const OdeOptions& options, String& message)
```

校验公共选项，把非法值报告为错误消息。

- 参数 `options`：待校验的选项。
- 参数 `message`：输出：错误消息；合法时为空。
- 返回：选项合法时返回 true。
#### `ValidateOdeInitialState`（方法）

```cpp
inline bool ValidateOdeInitialState(const Collections::List<Float64>& initial, String& message)
```

校验初始状态：非空且所有分量有限。

- 参数 `initial`：初始状态。
- 参数 `message`：输出：错误消息。
- 返回：合法时返回 true。
#### `OdeSelectInitialStep`（方法）

```cpp
Float64 OdeSelectInitialStep(OdeEvaluator<TFunction>& evaluator, Float64 t0, const Float64* state, const Float64* derivative, SizeType dimension, const OdeInterval& interval, SizeType order, const OdeOptions& options)
```

按 Hairer 的经验公式选初始步长（与 scipy 的 select_initial_step 同思路）。

- 参数 `evaluator`：右端函数调用器（会额外消耗一次 f 求值）。
- 参数 `t0`：起始时刻。
- 参数 `state`：起始状态，长度为 dimension。
- 参数 `derivative`：起始导数 f(t0, state)。
- 参数 `dimension`：状态维数。
- 参数 `interval`：区间描述。
- 参数 `order`：误差估计阶数 q。
- 参数 `options`：求解选项，提供容限与安全系数。
- 返回：建议的初始步长绝对值；无法给出正步长时返回 0。
#### `OdeObserverHook`（类型）

```cpp
class OdeObserverHook {
```

把 void 观察者适配成返回 false 的步骤钩子（永不请求停止）。

- 类型参数 `TObserver`：观察者类型。
#### `OdeObserverHook::OdeObserverHook`（方法）

```cpp
explicit OdeObserverHook(TObserver& observer) noexcept : target(observer)
```

绑定观察者。

- 参数 `observer`：观察者引用，生命周期必须覆盖本对象。
#### `OdeObserverHook::operator`（方法）

```cpp
bool operator()(const OdeStepInfo& info)
```

转发一次步骤通知，永不请求停止。

- 参数 `info`：步骤信息。
- 返回：恒为 false。
#### `OdeButcherTableau`（类型）

```cpp
struct OdeButcherTableau {
```

显式 Runge-Kutta 的 Butcher 表（含嵌入对）。

- 类型参数 `R`：阶数信息由实例携带，模板参数保留以便后续扩展。
- 说明：只支持显式方法：`A` 严格下三角（第 i 行只用前 i 个阶段）， 因此 `a[i][j]` 在 `j >= i` 处恒为 0 且不参与计算。 阶数与嵌入阶数分别用于步长控制中的指数 `1/(p+1)`。
#### `OdeButcherTableau::Stages`（字段）

```cpp
Int32 Stages
```

阶段数。

#### `OdeButcherTableau::Order`（字段）

```cpp
Int32 Order
```

主方法的阶。

#### `OdeButcherTableau::EmbeddedOrder`（字段）

```cpp
Int32 EmbeddedOrder
```

嵌入（误差估计）方法的阶；0 表示没有嵌入对，必须定步长。

#### `OdeButcherTableau::FirstSameAsLast`（字段）

```cpp
bool FirstSameAsLast = false
```

是否为 FSAL（首末阶段相同，最后一步的 k 可复用为下一步的 k1）。

#### `OdeButcherTableau::Coefficients`（字段）

```cpp
const Float64* Coefficients = nullptr
```

阶段系数：`a[i][j]`，下标按行主序存放在 `Coefficients` 里。

#### `OdeButcherTableau::Nodes`（字段）

```cpp
const Float64* Nodes = nullptr
```

节点 `c[i]`。

#### `OdeButcherTableau::Weights`（字段）

```cpp
const Float64* Weights = nullptr
```

主权重 `b[i]`。

#### `OdeButcherTableau::ErrorWeights`（字段）

```cpp
const Float64* ErrorWeights = nullptr
```

嵌入权重 `bhat[i]`；`EmbeddedOrder == 0` 时可为 nullptr。

#### `OdeButcherTableau::A`（方法）

```cpp
Float64 A(Int32 stage, Int32 column) const noexcept
```

取阶段系数 `a[i][j]`。

- 参数 `stage`：行下标。
- 参数 `column`：列下标。
- 返回：系数；越界返回 0。
#### `OdeSolver`（类型）

```cpp
class OdeSolver final {
```

常微分方程初值问题的求解驱动（静态门面）。

- 说明：只实现显式方法。隐式方法（ImplicitEuler / Trapezoidal / BDF2）在 `OdeMethod` 里有枚举值但没有驱动，调用会返回 `Success=false` 并在 `Error` 中说明，而不是给出错误的结果。
#### `OdeSolver::Integrate`（方法）

```cpp
static OdeResult Integrate(TSystem& function, const Collections::List<Float64>& initialState, Float64 startTime, Float64 endTime, OdeOptions options = OdeOptions(), OdeMethod method = OdeMethod::DormandPrince45)
```

用自适应步长积分一个初值问题。

- 参数 `function`：右端函数，按引用传入，生命周期需覆盖本次调用。
- 参数 `initialState`：初值。
- 参数 `startTime`：起始时刻。
- 参数 `endTime`：终止时刻；允许小于起始时刻（反向积分）。
- 参数 `options`：求解选项。
- 参数 `method`：方法；只支持显式方法。
- 类型参数 `TSystem`：右端函数类型，签名可以是 `(Float64, const Float64*, Float64*)` 或 `(Float64, List<Float64>&, List<Float64>&)`。
- 返回：轨迹与统计；失败时 `Success=false` 并在 `Error` 中说明。
- 说明：步长控制用最朴素的初等控制器：`factor = SafetyFactor·err^(-1/(p+1))`， 夹在 `[MinimumFactor, MaximumFactor]` 之间。没有 PI 记忆项， 因此在刚性边缘问题上会比带 PI 的实现多拒绝几步，但行为可预测。
#### `OdeSolver::IntegrateFixed`（方法）

```cpp
static OdeResult IntegrateFixed(TSystem& function, const Collections::List<Float64>& initialState, Float64 startTime, Float64 endTime, Float64 step, OdeMethod method = OdeMethod::ClassicRungeKutta4)
```

用固定步长积分（无误差控制，用于阶数验证与可重现对照）。

- 参数 `function`：右端函数。
- 参数 `initialState`：初值。
- 参数 `startTime`：起始时刻。
- 参数 `endTime`：终止时刻。
- 参数 `step`：固定步长，必须为正；最后一步会截断到终点。
- 参数 `method`：方法；只支持显式方法。
- 类型参数 `TSystem`：右端函数类型。
- 返回：轨迹与统计。
#### `OdeSolver::EstimateOrder`（方法）

```cpp
static OdeOrderStudy EstimateOrder(TSystem& function, const Collections::List<Float64>& initialState, Float64 startTime, Float64 endTime, const Collections::List<Float64>& reference, Float64 initialStep, Int32 levels, OdeMethod method = OdeMethod::ClassicRungeKutta4)
```

估计某个方法在给定问题上的观测收敛阶。

- 参数 `function`：右端函数。
- 参数 `initialState`：初值。
- 参数 `startTime`：起始时刻。
- 参数 `endTime`：终止时刻。
- 参数 `reference`：终点处的解析解（或高精度参考解）。
- 参数 `initialStep`：最大的一档步长；后续依次减半。
- 参数 `levels`：档数，至少 3。
- 参数 `method`：方法。
- 类型参数 `TSystem`：右端函数类型。
- 返回：每一档的步长与误差，以及由相邻两档算出的观测阶。
- 说明：观测阶由 `log2(e_{k}/e_{k+1})` 给出，是判断实现是否真的达到标称阶的硬指标。
#### `C`（字段）

```cpp
inline const Float64 OdeSolver::Rk4Table::C[OdeSolver::Rk4Table::N] = { 0.0, 0.5, 0.5, 1.0 }
```

字段 `C`：保存所属类型的状态。

#### `B`（字段）

```cpp
inline const Float64 OdeSolver::Rk4Table::B[OdeSolver::Rk4Table::N] = { 1.0 / 6.0, 1.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 }
```

Rk4Table 的主方法权重（用于组合各阶段斜率得到高阶解）。

#### `M`（字段）

```cpp
inline const Float64 OdeSolver::Rk4Table::M[OdeSolver::Rk4Table::N * OdeSolver::Rk4Table::N] = { 0.0, 0.0, 0.0, 0.0, 0.5, 0.0, 0.0, 0.0, 0.0, 0.5, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0 }
```

Rk4Table 的Butcher 表系数矩阵（各阶段斜率的线性组合）。

#### `C`（字段）

```cpp
inline const Float64 OdeSolver::Rkf45Table::C[OdeSolver::Rkf45Table::N] = { 0.0, 1.0 / 4.0, 3.0 / 8.0, 12.0 / 13.0, 1.0, 1.0 / 2.0 }
```

Rkf45Table 的节点系数（各阶段的时间步分数）。

#### `B`（字段）

```cpp
inline const Float64 OdeSolver::Rkf45Table::B[OdeSolver::Rkf45Table::N] = { 16.0 / 135.0, 0.0, 6656.0 / 12825.0, 28561.0 / 56430.0, -9.0 / 50.0, 2.0 / 55.0 }
```

Rkf45Table 的主方法权重（用于组合各阶段斜率得到高阶解）。

#### `E`（字段）

```cpp
inline const Float64 OdeSolver::Rkf45Table::E[OdeSolver::Rkf45Table::N] = { 16.0 / 135.0 - 25.0 / 216.0, 0.0, 6656.0 / 12825.0 - 1408.0 / 2565.0, 28561.0 / 56430.0 - 2197.0 / 4104.0, -9.0 / 50.0 + 1.0 / 5.0, 2.0 / 55.0 }
```

Rkf45Table 的误差估计权重（高低阶解之差，用于自适应步长）。

#### `M`（字段）

```cpp
inline const Float64 OdeSolver::Rkf45Table::M[OdeSolver::Rkf45Table::N * OdeSolver::Rkf45Table::N] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0 / 4.0, 0.0, 0.0, 0.0, 0.0, 0.0, 3.0 / 32.0, 9.0 / 32.0, 0.0, 0.0, 0.0, 0.0, 1932.0 / 2197.0, -7200.0 / 2197.0, 7296.0 / 2197.0, 0.0, 0.0, 0.0, 439.0 / 216.0, -8...
```

Rkf45Table 的Butcher 表系数矩阵（各阶段斜率的线性组合）。

#### `C`（字段）

```cpp
inline const Float64 OdeSolver::Dopri5Table::C[OdeSolver::Dopri5Table::N] = { 0.0, 1.0 / 5.0, 3.0 / 10.0, 4.0 / 5.0, 8.0 / 9.0, 1.0, 1.0 }
```

Dopri5Table 的节点系数（各阶段的时间步分数）。

#### `B`（字段）

```cpp
inline const Float64 OdeSolver::Dopri5Table::B[OdeSolver::Dopri5Table::N] = { 35.0 / 384.0, 0.0, 500.0 / 1113.0, 125.0 / 192.0, -2187.0 / 6784.0, 11.0 / 84.0, 0.0 }
```

Dopri5Table 的主方法权重（用于组合各阶段斜率得到高阶解）。

#### `E`（字段）

```cpp
inline const Float64 OdeSolver::Dopri5Table::E[OdeSolver::Dopri5Table::N] = { 35.0 / 384.0 - 5179.0 / 57600.0, 0.0, 500.0 / 1113.0 - 7571.0 / 16695.0, 125.0 / 192.0 - 393.0 / 640.0, -2187.0 / 6784.0 + 92097.0 / 339200.0, 11.0 / 84.0 - 187.0 / 2100.0, -1.0 / 40.0 }
```

Dopri5Table 的误差估计权重（高低阶解之差，用于自适应步长）。

#### `M`（字段）

```cpp
inline const Float64 OdeSolver::Dopri5Table::M[OdeSolver::Dopri5Table::N * OdeSolver::Dopri5Table::N] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0 / 5.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 3.0 / 40.0, 9.0 / 40.0, 0.0, 0.0, 0.0, 0.0, 0.0, 44.0 / 45.0, -56.0 / 15.0, 32.0 / 9.0, 0.0, 0.0, 0.0, 0.0, 19372.0...
```

Dopri5Table 的Butcher 表系数矩阵（各阶段斜率的线性组合）。

#### `C`（字段）

```cpp
inline const Float64 OdeSolver::Bs32Table::C[OdeSolver::Bs32Table::N] = { 0.0, 1.0 / 2.0, 3.0 / 4.0, 1.0 }
```

Bs32Table 的节点系数（各阶段的时间步分数）。

#### `B`（字段）

```cpp
inline const Float64 OdeSolver::Bs32Table::B[OdeSolver::Bs32Table::N] = { 2.0 / 9.0, 1.0 / 3.0, 4.0 / 9.0, 0.0 }
```

Bs32Table 的主方法权重（用于组合各阶段斜率得到高阶解）。

#### `E`（字段）

```cpp
inline const Float64 OdeSolver::Bs32Table::E[OdeSolver::Bs32Table::N] = { 2.0 / 9.0 - 7.0 / 24.0, 1.0 / 3.0 - 1.0 / 4.0, 4.0 / 9.0 - 1.0 / 3.0, -1.0 / 8.0 }
```

Bs32Table 的误差估计权重（高低阶解之差，用于自适应步长）。

#### `M`（字段）

```cpp
inline const Float64 OdeSolver::Bs32Table::M[OdeSolver::Bs32Table::N * OdeSolver::Bs32Table::N] = { 0.0, 0.0, 0.0, 0.0, 1.0 / 2.0, 0.0, 0.0, 0.0, 0.0, 3.0 / 4.0, 0.0, 0.0, 2.0 / 9.0, 1.0 / 3.0, 4.0 / 9.0, 0.0 }
```

Bs32Table 的Butcher 表系数矩阵（各阶段斜率的线性组合）。

## ASL/Mathematics/Optimization.h

#### `MinimizationResult`（类型）

```cpp
struct MinimizationResult {
```

一维极小化结果。

#### `MinimizationResult::Zero`（方法）

```cpp
T Position = ScalarTraits<T>::Zero()
```

极小点。

#### `MinimizationResult::Zero`（方法）

```cpp
T Value = ScalarTraits<T>::Zero()
```

极小值。

#### `MinimizationResult::Iterations`（字段）

```cpp
SizeType Iterations
```

实际迭代次数。

#### `MinimizationResult::Converged`（字段）

```cpp
bool Converged = false
```

是否按区间容差收敛。

#### `VectorMinimizationResult`（类型）

```cpp
struct VectorMinimizationResult {
```

多维极小化结果。

#### `VectorMinimizationResult::Point`（字段）

```cpp
Collections::List<T> Point
```

极小点。

#### `VectorMinimizationResult::Zero`（方法）

```cpp
T Value = ScalarTraits<T>::Zero()
```

极小值。

#### `VectorMinimizationResult::Iterations`（字段）

```cpp
SizeType Iterations
```

实际迭代次数。

#### `VectorMinimizationResult::Converged`（字段）

```cpp
bool Converged = false
```

是否按收敛判据停止。

#### `MakeList`（方法）

```cpp
inline Collections::List<T> MakeList( const std::vector<T>& values)
```

把 std::vector 转成 List 作为函数对象入参。

- 参数 `values`：输入向量。
- 返回：List 副本。
#### `Optimization`（类型）

```cpp
class Optimization final {
```

数值优化静态门面。

#### `Optimization::GoldenSectionMinimum`（方法）

```cpp
static MinimizationResult<T> GoldenSectionMinimum( Function objective, T left, T right, T tolerance = ScalarTraits<T>::FromDouble(1e-8), SizeType maxIterations = 200)
```

黄金分割法求单峰函数在区间内的极小值。

- 参数 `objective`：目标函数。
- 参数 `left`：区间左端。
- 参数 `right`：区间右端。
- 参数 `tolerance`：区间长度容差。
- 参数 `maxIterations`：最大迭代次数。
- 类型参数 `Function`：目标函数类型。
- 返回：极小化结果。
#### `Optimization::GradientDescent`（方法）

```cpp
static VectorMinimizationResult<T> GradientDescent( Function objective, Gradient gradient, const Collections::List<T>& initial, T learningRate = ScalarTraits<T>::FromDouble(0.01), SizeType maxIterations = 1000, T tolerance = ScalarTraits<T>::FromDouble(1e-10))
```

固定学习率的批量梯度下降。

- 参数 `objective`：目标函数。
- 参数 `gradient`：梯度函数。
- 参数 `initial`：初始点。
- 参数 `learningRate`：学习率。
- 参数 `maxIterations`：最大迭代次数。
- 参数 `tolerance`：梯度范数容差。
- 类型参数 `Function`：目标函数类型。
- 类型参数 `Gradient`：梯度函数类型。
- 返回：极小化结果。
#### `Optimization::NelderMead`（方法）

```cpp
static VectorMinimizationResult<T> NelderMead( Function objective, const Collections::List<T>& initial, T step = ScalarTraits<T>::One(), T tolerance = ScalarTraits<T>::FromDouble(1e-10), SizeType maxIterations = 2000)
```

Nelder-Mead 单纯形法（无导数多维极小化）。

- 参数 `objective`：目标函数。
- 参数 `initial`：初始点。
- 参数 `step`：初始单纯形边长。
- 参数 `tolerance`：单纯形直径容差。
- 参数 `maxIterations`：最大迭代次数。
- 类型参数 `Function`：目标函数类型。
- 返回：极小化结果。
## ASL/Mathematics/OptimizationMethods.h

#### `SecantMethod`（类型）

```cpp
class SecantMethod final {
```

割线法求根。

#### `SecantMethod::SecantMethod`（方法）

```cpp
SecantMethod()
```

构造 `SecantMethod`：按参数初始化实例。

#### `SecantMethod::Solve`（方法）

```cpp
static double Solve(double x0, double x1, double tolerance, double (*function)(double)) noexcept
```

求 f(x)=0 的根。

- 参数 `x0`：初始点 0。
- 参数 `x1`：初始点 1。
- 参数 `tolerance`：容差。
- 参数 `function`：函数指针。
- 返回：根的近似值。
#### `GaussNewtonFit`（类型）

```cpp
class GaussNewtonFit final {
```

线性最小二乘拟合。

#### `GaussNewtonFit::GaussNewtonFit`（方法）

```cpp
GaussNewtonFit()
```

构造 `GaussNewtonFit`：按参数初始化实例。

#### `GaussNewtonFit::FitLinear`（方法）

```cpp
static bool FitLinear(SizeType count, const double* xs, const double* ys, double& slope, double& intercept)
```

拟合 y = slope*x + intercept。

- 参数 `count`：点数。
- 参数 `xs`：x 数组。
- 参数 `ys`：y 数组。
- 参数 `slope`：输出斜率。
- 参数 `intercept`：输出截距。
- 返回：成功返回 true。
#### `GoldenSectionSearch`（类型）

```cpp
class GoldenSectionSearch final {
```

黄金分割搜索。

#### `GoldenSectionSearch::GoldenSectionSearch`（方法）

```cpp
GoldenSectionSearch()
```

构造 `GoldenSectionSearch`：按参数初始化实例。

#### `GoldenSectionSearch::Minimize`（方法）

```cpp
static double Minimize(double lo, double hi, double tolerance, double (*function)(double)) noexcept
```

求单峰函数极小点。

- 参数 `lo`：区间左端。
- 参数 `hi`：区间右端。
- 参数 `tolerance`：容差。
- 参数 `function`：函数指针。
- 返回：极小点 x。
#### `MullerMethod`（类型）

```cpp
class MullerMethod final {
```

Muller 法求根。

#### `MullerMethod::MullerMethod`（方法）

```cpp
MullerMethod()
```

构造 `MullerMethod`：按参数初始化实例。

#### `MullerMethod::Solve`（方法）

```cpp
static double Solve(double x0, double x1, double x2, double tolerance, double (*function)(double)) noexcept
```

求 f(x)=0 的实根。

- 参数 `x0`：点 0。
- 参数 `x1`：点 1。
- 参数 `x2`：点 2。
- 参数 `tolerance`：容差。
- 参数 `function`：函数指针。
- 返回：根近似值。
#### `ConjugateGradient`（类型）

```cpp
class ConjugateGradient final {
```

共轭梯度求解器。

#### `ConjugateGradient::ConjugateGradient`（方法）

```cpp
ConjugateGradient()
```

构造 `ConjugateGradient`：按参数初始化实例。

#### `ConjugateGradient::Solve`（方法）

```cpp
static bool Solve(SizeType n, const double* matrix, const double* rhs, double* solution)
```

求解 Ax=b。

- 参数 `n`：维数（1..3）。
- 参数 `matrix`：行主序矩阵（n*n）。
- 参数 `rhs`：右端向量。
- 参数 `solution`：输出解。
- 返回：成功返回 true。
#### `BrentMinimizer`（类型）

```cpp
class BrentMinimizer final {
```

Brent 极小化器。

#### `BrentMinimizer::BrentMinimizer`（方法）

```cpp
BrentMinimizer()
```

构造 `BrentMinimizer`：按参数初始化实例。

#### `BrentMinimizer::Minimize`（方法）

```cpp
static double Minimize(double lo, double hi, double tolerance, double (*function)(double)) noexcept
```

求极小点。

- 参数 `lo`：区间左端。
- 参数 `hi`：区间右端。
- 参数 `tolerance`：容差。
- 参数 `function`：函数指针。
- 返回：极小点 x。
#### `NelderMead`（类型）

```cpp
class NelderMead final {
```

Nelder-Mead 二维极小化。

#### `NelderMead::NelderMead`（方法）

```cpp
NelderMead()
```

构造 `NelderMead`：按参数初始化实例。

#### `NelderMead::Minimize`（方法）

```cpp
static void Minimize(double startX, double startY, double tolerance, double (*function)(double, double), double& outputX, double& outputY)
```

求二维函数极小点。

- 参数 `startX`：初始 x。
- 参数 `startY`：初始 y。
- 参数 `tolerance`：容差。
- 参数 `function`：二元函数指针。
- 参数 `outputX`：输出 x。
- 参数 `outputY`：输出 y。
## ASL/Mathematics/Polynomial.h

#### `PolynomialRoot`（类型）

```cpp
struct PolynomialRoot {
```

多项式复根。

#### `PolynomialRoot::Real`（字段）

```cpp
Float64 Real = 0.0
```

实部。

#### `PolynomialRoot::Imaginary`（字段）

```cpp
Float64 Imaginary = 0.0
```

虚部。

#### `Polynomial`（类型）

```cpp
class Polynomial final {
```

一元多项式（升幂存储）。系数类型须满足 ScalarTraits 约定。

- 类型参数 `T`：系数类型。
#### `Polynomial::ValueType`（别名）

```cpp
using ValueType = T
```

系数类型。

#### `Polynomial::Polynomial`（方法）

```cpp
Polynomial()
```

构造零多项式。

#### `Polynomial::Polynomial`（方法）

```cpp
explicit Polynomial(const Collections::List<T>& coefficients)
```

由升幂系数构造（自动裁剪末尾零）。

- 参数 `coefficients`：升幂系数。
#### `Polynomial::Polynomial`（方法）

```cpp
Polynomial(std::initializer_list<T> coefficients) : coefficients_(coefficients)
```

由升幂系数初始化列表构造。

- 参数 `coefficients`：升幂系数。
#### `Polynomial::FromRoots`（方法）

```cpp
static Polynomial FromRoots(const Collections::List<T>& roots)
```

由实根构造首一多项式 ∏(x − rᵢ)。

- 参数 `roots`：实根。
- 返回：首一多项式。
#### `Polynomial::Monomial`（方法）

```cpp
static Polynomial Monomial(T coefficient, SizeType degree)
```

构造单项式 coefficient·x^degree。

- 参数 `coefficient`：系数。
- 参数 `degree`：次数。
- 返回：单项式。
#### `Polynomial::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

是否为零多项式。

- 返回：为零时 true。
#### `Polynomial::Degree`（方法）

```cpp
SizeType Degree() const noexcept
```

次数；零多项式返回 0。

- 返回：次数。
#### `Polynomial::Coefficients`（方法）

```cpp
Collections::List<T> Coefficients() const
```

升幂系数的副本。

- 返回：系数列表。
#### `Polynomial::LeadingCoefficient`（方法）

```cpp
T LeadingCoefficient() const
```

首项系数；零多项式返回 0。

- 返回：首项系数。
#### `Polynomial::Evaluate`（方法）

```cpp
T Evaluate(const T& value) const
```

Horner 求值。

- 参数 `value`：自变量。
- 返回：函数值。
#### `Polynomial::Derivative`（方法）

```cpp
Polynomial Derivative() const
```

导函数。

- 返回：导数多项式。
#### `Polynomial::Integral`（方法）

```cpp
Polynomial Integral(T constant = ScalarTraits<T>::Zero()) const
```

不定积分（常数项可指定）；要求可除标量。

- 参数 `constant`：积分常数。
- 返回：原函数多项式。
#### `Polynomial::operator`（方法）

```cpp
Polynomial operator+(const Polynomial& other) const
```

加法。

- 参数 `other`：另一个多项式。
- 返回：和。
#### `Polynomial::operator`（方法）

```cpp
Polynomial operator-(const Polynomial& other) const
```

减法。

- 参数 `other`：另一个多项式。
- 返回：差。
#### `Polynomial::operator`（方法）

```cpp
Polynomial operator*(const Polynomial& other) const
```

乘法（卷积）。

- 参数 `other`：另一个多项式。
- 返回：积。
#### `Polynomial::operator`（方法）

```cpp
Polynomial operator*(const T& scalar) const
```

数乘。

- 参数 `scalar`：标量因子。
- 返回：积。
#### `Polynomial::Divide`（方法）

```cpp
void Divide(const Polynomial& divisor, Polynomial& quotient, Polynomial& remainder) const
```

长除法：this = quotient·divisor + remainder；要求可除标量。

- 参数 `divisor`：除数（非零）。
- 参数 `quotient`：商输出。
- 参数 `remainder`：余式输出。
#### `Polynomial::Roots`（方法）

```cpp
Collections::List<PolynomialRoot> Roots( Float64 tolerance = 1e-10, SizeType maxIterations = 200) const
```

Durand-Kerner 同时迭代求全部复根（内部用 double，返回近似根）。 要求可除标量。

- 参数 `tolerance`：迭代步长容差。
- 参数 `maxIterations`：最大迭代次数。
- 返回：根列表（顺序不保证）。
#### `RealPolynomial`（别名）

```cpp
using RealPolynomial = Polynomial<Float64>
```

Float64 系数多项式（最常用实例的短别名）。

## ASL/Mathematics/Quadrature.h

#### `QuadratureResult`（类型）

```cpp
struct QuadratureResult {
```

一维数值积分的结果。所有积分方法都返回这个结构体，用字段而不是异常来报告成败。

#### `QuadratureResult::Value`（字段）

```cpp
Float64 Value = 0.0
```

积分的近似值。失败时仍然是最佳估计，而不是 0。

#### `QuadratureResult::EstimatedError`（字段）

```cpp
Float64 EstimatedError = 0.0
```

误差估计，非负。固定阶规则本身给不出估计时留 0，具体含义见各方法说明。

#### `QuadratureResult::Evaluations`（字段）

```cpp
Int32 Evaluations
```

实际调用被积函数的次数。阶数不支持、区间非法或退化输入时为 0。

#### `QuadratureResult::Converged`（字段）

```cpp
bool Converged = false
```

是否达成方法自己定义的成功条件。固定阶规则只表示计算正常完成，不代表精度达标。

#### `QuadratureFamily`（类型）

```cpp
enum class QuadratureFamily {
```

硬编码节点表所属的正交多项式族。

#### `Legendre`（枚举值）

```cpp
Legendre = 0
```

Gauss-Legendre：权重为 1，标准区间是 -1 到 1。

#### `Laguerre`（枚举值）

```cpp
Laguerre = 1
```

Gauss-Laguerre：权重为 e^-x，标准区间是 0 到正无穷。

#### `Hermite`（枚举值）

```cpp
Hermite = 2
```

Gauss-Hermite：权重为 e^-(x^2)，标准区间是负无穷到正无穷。

#### `QuadratureRule`（类型）

```cpp
struct QuadratureRule {
```

一条求积规则的只读视图：节点与权重各是一段连续内存，长度相同，节点按升序排列。 指针指向头文件里的 static constexpr 数组，生命周期与程序相同，调用者不得释放。

#### `QuadratureRule::Nodes`（字段）

```cpp
const Float64* Nodes = nullptr
```

节点（横坐标）数组首地址；规则不存在时为 nullptr。

#### `QuadratureRule::Weights`（字段）

```cpp
const Float64* Weights = nullptr
```

与 `Nodes` 逐项对应的权重数组首地址；规则不存在时为 nullptr。

#### `QuadratureRule::Count`（字段）

```cpp
SizeType Count
```

节点个数，也就是权重个数；规则不存在时为 0。

#### `Quadrature`（类型）

```cpp
class Quadrature final {
```

一维数值积分的静态门面：所有成员都是 static，不持有状态，可安全并发调用。

- 说明：每个积分方法都有两个重载：模板版接受任意可调用体（避免 std::function 的堆分配）， 另一个接受 std::function 常量引用。两者参数与语义完全一致，结果逐位相同。
#### `Quadrature::IsSupportedOrder`（方法）

```cpp
static bool IsSupportedOrder(SizeType order) noexcept
```

判断某个阶数是否有硬编码的节点表，受支持的是 2、3、4、5、8、10、16、20、32。

- 参数 `order`：求积阶数，即节点个数。
- 返回：该阶数可以直接使用返回 true，否则返回 false。
#### `Quadrature::TryGetRule`（方法）

```cpp
static bool TryGetRule(QuadratureFamily family, SizeType order, QuadratureRule& rule) noexcept
```

取出 `GaussLegendre`、`GaussLaguerre`、`GaussHermite` 真正使用的 节点与权重，便于调用者自行组合（多维张量积求积、常数核对等）。

- 参数 `family`：正交多项式族，决定节点落在哪个标准区间上。
- 参数 `order`：求积阶数，仅支持 2、3、4、5、8、10、16、20、32。
- 参数 `rule`：输出参数，成功时写入节点指针、权重指针与个数，失败时置为空规则。
- 返回：阶数受支持时返回 true；否则返回 false 并把 置空。
- 说明：Legendre 的节点落在 -1 到 1 之间，Laguerre 的节点全部大于 0，Hermite 的节点 关于 0 对称。三族的权重都是正数，节点和权重的个数都等于 。
#### `Quadrature::GetGaussKronrodRule`（方法）

```cpp
static QuadratureRule GetGaussKronrodRule() noexcept
```

取出 `GaussKronrod` 与 `Adaptive` 使用的 15 点 Kronrod 规则。

- 返回：含 15 个节点及其 Kronrod 权重的只读视图，节点按升序排列。
- 说明：该规则对 22 次多项式精确。15 个节点里有 7 个同时是 7 点 Gauss-Legendre 节点， 这 7 个位置上的 Gauss 权重与 Kronrod 权重不同，请用 `GetGaussRuleOfKronrod` 取。
#### `Quadrature::GetGaussRuleOfKronrod`（方法）

```cpp
static QuadratureRule GetGaussRuleOfKronrod() noexcept
```

取出 15 点 Kronrod 规则里 7 点 Gauss-Legendre 那一半的权重，其余位置填 0。

- 返回：与 `GetGaussKronrodRule` 的节点逐项对应的 Gauss 权重视图，长度同样是 15。
- 说明：两个权重数组共用同一批节点，所以一次循环就能同时算出 Kronrod 值与 Gauss 值。
#### `Quadrature::Trapezoidal`（方法）

```cpp
static QuadratureResult Trapezoidal(TFunction&& function, Float64 a, Float64 b, SizeType panels)
```

复化梯形公式：把区间等分成若干段，每段用梯形近似。

- 参数 `function`：被积函数 f(x)。
- 参数 `a`：积分下限，必须有限。
- 参数 `b`：积分上限，必须有限；可以小于 ，此时结果取相反数。
- 参数 `panels`：子区间个数，至少为 1；传 0 按 1 处理。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：Value 是加密到 2 倍段数后的梯形结果（比原始段数更准），EstimatedError 由 |T(2p) - T(p)| / 3 给出（梯形误差按步长平方展开，这是标准 Richardson 估计）， Evaluations 是 2p + 1；两个网格嵌套，因此没有重复求值。
#### `Quadrature::Trapezoidal`（方法）

```cpp
static QuadratureResult Trapezoidal(const std::function<Float64(Float64)>& function, Float64 a, Float64 b, SizeType panels)
```

复化梯形公式的 std::function 重载，参数与结果含义同模板版。

- 返回：积分值、Richardson 误差估计、求值次数与完成标志。
#### `Quadrature::Simpson`（方法）

```cpp
static QuadratureResult Simpson(TFunction&& function, Float64 a, Float64 b, SizeType panels)
```

复化 Simpson 公式：每两个子区间合成一个三点抛物线，代数精度为 3。

- 参数 `function`：被积函数 f(x)。
- 参数 `a`：积分下限，必须有限。
- 参数 `b`：积分上限，必须有限；可以小于 ，此时结果取相反数。
- 参数 `panels`：子区间个数，必须为偶数；奇数会内部加 1，小于 2 会提升到 2。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：Value 是加密到 2 倍段数后的 Simpson 结果，EstimatedError 由 |S(2p) - S(p)| / 15 给出 （Simpson 误差按步长四次方展开），Evaluations 是 2p + 1。
#### `Quadrature::Simpson`（方法）

```cpp
static QuadratureResult Simpson(const std::function<Float64(Float64)>& function, Float64 a, Float64 b, SizeType panels)
```

复化 Simpson 公式的 std::function 重载，参数与结果含义同模板版。

- 返回：积分值、Richardson 误差估计、求值次数与完成标志。
#### `Quadrature::GaussLegendre`（方法）

```cpp
static QuadratureResult GaussLegendre(TFunction&& function, Float64 a, Float64 b, SizeType nodes)
```

n 点 Gauss-Legendre 求积：对 2n - 1 次多项式精确，光滑被积函数上收敛极快。

- 参数 `function`：被积函数 f(x)。
- 参数 `a`：积分下限，必须有限。
- 参数 `b`：积分上限，必须有限；可以小于 ，此时结果取相反数。
- 参数 `nodes`：节点个数，只支持 2、3、4、5、8、10、16、20、32。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：阶数受支持且两端有限时返回积分值与真实求值次数（正好等于 ）， Converged 为 true；否则返回全零结果且 Converged 为 false。 EstimatedError 恒为 0：固定阶规则自身不产生误差估计，不要拿它判断精度。
#### `Quadrature::GaussLegendre`（方法）

```cpp
static QuadratureResult GaussLegendre(const std::function<Float64(Float64)>& function, Float64 a, Float64 b, SizeType nodes)
```

n 点 Gauss-Legendre 求积的 std::function 重载，参数与结果含义同模板版。

- 返回：积分值、恒为 0 的误差估计、求值次数与完成标志。
#### `Quadrature::GaussLaguerre`（方法）

```cpp
static QuadratureResult GaussLaguerre(TFunction&& function, Float64 alpha, SizeType nodes)
```

带权 Gauss-Laguerre 求积：计算 ∫_0^inf e^-x x^alpha f(x) dx。

- 参数 `function`：被积函数 f(x)，只需在 0 到正无穷上有定义。
- 参数 `alpha`：权重里的指数，须大于 -1 才有意义；等于 0 时精度最高。
- 参数 `nodes`：节点个数，只支持 2、3、4、5、8、10、16、20、32。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：阶数受支持时返回积分值、真实求值次数（等于节点个数），Converged 为 true； 否则返回全零失败结果。EstimatedError 恒为 0。
- 说明：alpha 不为 0 时本实现不重新生成节点，而是把 x^alpha 并入被积函数后套用 alpha 为 0 的那套节点：数学上等价于对 g(x) = x^alpha f(x) 做 ∫_0^inf e^-x g(x) dx。 |alpha| 越大，g 越陡，精度越差。
#### `Quadrature::GaussLaguerre`（方法）

```cpp
static QuadratureResult GaussLaguerre(const std::function<Float64(Float64)>& function, Float64 alpha, SizeType nodes)
```

带权 Gauss-Laguerre 求积的 std::function 重载，参数与结果含义同模板版。

- 返回：积分值、恒为 0 的误差估计、求值次数与完成标志。
#### `Quadrature::GaussHermite`（方法）

```cpp
static QuadratureResult GaussHermite(TFunction&& function, SizeType nodes)
```

带权 Gauss-Hermite 求积：计算 ∫_-inf^inf e^-(x^2) f(x) dx。

- 参数 `function`：被积函数 f(x)，只需在整条实轴上有定义。
- 参数 `nodes`：节点个数，只支持 2、3、4、5、8、10、16、20、32。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：阶数受支持时返回积分值、真实求值次数（等于节点个数），Converged 为 true； 否则返回全零失败结果。EstimatedError 恒为 0。
#### `Quadrature::GaussHermite`（方法）

```cpp
static QuadratureResult GaussHermite(const std::function<Float64(Float64)>& function, SizeType nodes)
```

带权 Gauss-Hermite 求积的 std::function 重载，参数与结果含义同模板版。

- 返回：积分值、恒为 0 的误差估计、求值次数与完成标志。
#### `Quadrature::GaussKronrod`（方法）

```cpp
static QuadratureResult GaussKronrod(TFunction&& function, Float64 a, Float64 b)
```

单区间 G7K15 求积（15 点 Kronrod 嵌入 7 点 Gauss）。这是本模块的主力： 一次 15 个求值同时拿到两个精度不同的结果，两者之差就是误差估计。

- 参数 `function`：被积函数 f(x)。
- 参数 `a`：积分下限，可以是负无穷。
- 参数 `b`：积分上限，可以是正无穷；可以小于 ，此时结果取相反数。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：Value 是 15 点 Kronrod 结果，EstimatedError 是 |K15 - G7|（QUADPACK 的误差估计方式）， Evaluations 为 15（无穷区间换元后仍是 15 个点）。 Converged 表示两端合法且所有函数值有限；单区间不做迭代加密，够不够准由调用者 按 EstimatedError 自行判断，需要自动加密请用 `Adaptive`。
#### `Quadrature::GaussKronrod`（方法）

```cpp
static QuadratureResult GaussKronrod(const std::function<Float64(Float64)>& function, Float64 a, Float64 b)
```

单区间 G7K15 求积的 std::function 重载，参数与结果含义同模板版。

- 返回：Kronrod 值、|K15 - G7| 误差估计、求值次数与完成标志。
#### `Quadrature::Adaptive`（方法）

```cpp
static QuadratureResult Adaptive(TFunction&& function, Float64 a, Float64 b, Float64 absoluteTolerance = 1e-10, Float64 relativeTolerance = 1e-10, SizeType maxDepth = 50)
```

全局自适应 G7K15 积分：用最大堆按局部误差挑出最差的子区间二分，直到总误差达标、 深度用尽，或识别出靠加密也救不回来的分支（跳跃、端点奇点）。

- 参数 `function`：被积函数 f(x)。
- 参数 `a`：积分下限，取负无穷表示左端半无限或全无限区间。
- 参数 `b`：积分上限，取正无穷表示右端半无限或全无限区间。
- 参数 `absoluteTolerance`：绝对容差，必须非负；与相对容差折算值取较大者当门槛。
- 参数 `relativeTolerance`：相对容差，必须非负；乘在当前积分值绝对值上。
- 参数 `maxDepth`：单个子区间允许的最大二分深度，至少为 1；传 0 按 1 处理。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：Value 是所有子区间 Kronrod 值之和（深度用尽时它仍是当前最好的估计）， EstimatedError 是各子区间 |K15 - G7| 之和，Evaluations 是真实调用次数， Converged 仅在总误差不大于 max(绝对容差, 相对容差 * |Value|) 时为 true。 遇到跳跃或端点奇点时会停止加密该分支、把它的误差留在总和里，因此典型结果是 大 EstimatedError 加 Converged 为 false，而不是一份虚假的收敛报告。
- 说明：无穷区间的换元在内部完成，换元后的有限区间上才做自适应，所以 (-inf, inf)、(-inf, b)、(a, +inf) 与普通有限区间走同一条代码路径。 容差不能设到机器精度以下，否则一定不收敛（下限由舍入噪声决定）。
#### `Quadrature::Adaptive`（方法）

```cpp
static QuadratureResult Adaptive(const std::function<Float64(Float64)>& function, Float64 a, Float64 b, Float64 absoluteTolerance = 1e-10, Float64 relativeTolerance = 1e-10, SizeType maxDepth = 50)
```

全局自适应 G7K15 积分的 std::function 重载，参数与结果含义同模板版。

- 返回：积分值、总误差估计、真实求值次数与收敛标志。
#### `Quadrature::Romberg`（方法）

```cpp
static QuadratureResult Romberg(TFunction&& function, Float64 a, Float64 b, SizeType maxIterations = 16, Float64 tolerance = 1e-12)
```

Romberg 积分：从复化梯形出发，按 Romberg 表逐列做 Richardson 外推， 等效于把误差按步长的偶次幂逐项消掉。被积函数足够光滑时收敛极快。

- 参数 `function`：被积函数 f(x)。
- 参数 `a`：积分下限，必须有限。
- 参数 `b`：积分上限，必须有限；可以小于 ，此时结果取相反数。
- 参数 `maxIterations`：最多的梯形加密层数，至少为 1；内部上限为 20 层。
- 参数 `tolerance`：收敛容差，判据是相邻两个对角值之差不大于 tolerance * (1 + |对角值|)。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：Value 是最后一个对角 Romberg 值，EstimatedError 是最后两个对角值之差， Evaluations 是 2 + (2^k - 1)（第 k 层新增 2^(k-1) 个点，端点只算一次）。
- 说明：Romberg 要求被积函数在区间内足够光滑（高阶导数有界）。遇到跳跃或端点奇点时 它会退化成梯形公式且不收敛，此时应改用 `Adaptive` 或 `TanhSinh`。
#### `Quadrature::Romberg`（方法）

```cpp
static QuadratureResult Romberg(const std::function<Float64(Float64)>& function, Float64 a, Float64 b, SizeType maxIterations = 16, Float64 tolerance = 1e-12)
```

Romberg 积分的 std::function 重载，参数与结果含义同模板版。

- 返回：积分值、误差估计、求值次数与收敛标志。
#### `Quadrature::TanhSinh`（方法）

```cpp
static QuadratureResult TanhSinh(TFunction&& function, Float64 a, Float64 b, Float64 tolerance = 1e-12, SizeType maxLevels = 10)
```

tanh-sinh（双指数）积分：用 x = (a+b)/2 + (b-a)/2 * tanh((pi/2) sinh t) 把有限区间 映到整条实轴，节点在两端以双指数速度聚集，专门对付端点奇点。

- 参数 `function`：被积函数 f(x)；允许在积分限处发散，例如 x^(-1/2) 或 ln x。
- 参数 `a`：积分下限，必须有限。
- 参数 `b`：积分上限，必须有限；可以小于 ，此时结果取相反数。
- 参数 `tolerance`：收敛容差，判据是相邻两层的差。
- 参数 `maxLevels`：最多加密层数，每层步长减半，至少为 1。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：Value 是最后一层的和，EstimatedError 是最后两层的差，Evaluations 是真实调用次数， Converged 表示最后两层的差已小于 tolerance * (1 + |Value|)。
- 说明：端点只会被无限逼近、永不被取到，所以端点发散不会产生 inf 或 NaN。 被积函数在区间内部有奇点时 tanh-sinh 不适用（变换只在两端聚集节点）。
#### `Quadrature::TanhSinh`（方法）

```cpp
static QuadratureResult TanhSinh(const std::function<Float64(Float64)>& function, Float64 a, Float64 b, Float64 tolerance = 1e-12, SizeType maxLevels = 10)
```

tanh-sinh 积分的 std::function 重载，参数与结果含义同模板版。

- 返回：积分值、误差估计、求值次数与收敛标志。
#### `Quadrature::DoubleExponential`（方法）

```cpp
static QuadratureResult DoubleExponential(TFunction&& function, Float64 a, Float64 b, Float64 tolerance = 1e-12, SizeType maxLevels = 10)
```

双指数（exp-sinh）积分：节点按 x = 中点 ± 半宽 (1 - e^-u)、u = (pi/2) sinh t 聚集到两端，适合两端都有代数奇点且强度不同的被积函数。

- 参数 `function`：被积函数 f(x)；允许在两端发散。
- 参数 `a`：积分下限，必须有限。
- 参数 `b`：积分上限，必须有限；可以小于 ，此时结果取相反数。
- 参数 `tolerance`：收敛容差，判据是相邻两层的差。
- 参数 `maxLevels`：最多加密层数，每层步长减半，至少为 1。
- 类型参数 `TFunction`：被积函数类型，须能以 Float64 调用并返回可转换为 Float64 的值。
- 返回：Value 是最后一层的和，EstimatedError 是最后两层的差，Evaluations 是真实调用次数， Converged 表示最后两层的差已小于 tolerance * (1 + |Value|)。
- 说明：与 `TanhSinh` 的分工：tanh-sinh 的节点到端点距离按 e^-u / cosh u 衰减，收敛更快但对奇点阶次敏感；exp-sinh 的距离只按 e^-u 衰减，阶次不影响节点密度，因此两端奇点强度不同（例如 x^(-0.9) 配 (1-x)^(-0.1)）时更稳。两个都试一遍通常能定论。
#### `Quadrature::DoubleExponential`（方法）

```cpp
static QuadratureResult DoubleExponential(const std::function<Float64(Float64)>& function, Float64 a, Float64 b, Float64 tolerance = 1e-12, SizeType maxLevels = 10)
```

双指数积分的 std::function 重载，参数与结果含义同模板版。

- 返回：积分值、误差估计、求值次数与收敛标志。
## ASL/Mathematics/Rational.h

#### `Rational`（类型）

```cpp
class Rational {
```

类型 `Rational`：职责与用法见下列公开成员。

#### `Rational::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `Rational::UnsignedType`（别名）

```cpp
using UnsignedType = std::make_unsigned_t<T>
```

别名 `UnsignedType`：等价于声明中的目标类型。

#### `Rational::Rational`（方法）

```cpp
Rational(T numerator = 0, T denominator = 1) : numeratorValue(numerator) , denominatorValue(denominator)
```

构造有理数并立即规范化（分母默认 1，不能为 0）。

- 参数 `numerator`：分子。
- 参数 `denominator`：分母。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::Create`（方法）

```cpp
static Rational Create(T numerator, T denominator)
```

构造并立即规范化（与构造函数等价，便于泛型代码显式表达意图）。

- 参数 `numerator`：分子。
- 参数 `denominator`：分母。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::Numerator`（方法）

```cpp
T Numerator() const noexcept
```

分子（规范化后）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::Denominator`（方法）

```cpp
T Denominator() const noexcept
```

分母（规范化后，恒为正）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

是否为 0。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::IsInteger`（方法）

```cpp
bool IsInteger() const noexcept
```

是否为整数（分母为 1）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::Sign`（方法）

```cpp
Int32 Sign() const noexcept
```

符号：-1 / 0 / 1。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::ToDouble`（方法）

```cpp
double ToDouble() const noexcept
```

转成 double（可能损失精度）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::Abs`（方法）

```cpp
Rational Abs() const noexcept
```

取绝对值（对应 boost::abs）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::Reciprocal`（方法）

```cpp
Rational Reciprocal() const
```

倒数；0 的倒数抛 DivideByZeroException。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::Floor`（方法）

```cpp
T Floor() const noexcept
```

向下取整。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::Ceiling`（方法）

```cpp
T Ceiling() const noexcept
```

向上取整。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::Truncate`（方法）

```cpp
T Truncate() const noexcept
```

向零取整。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::ToString`（方法）

```cpp
String ToString() const
```

格式化成 "分子/分母"。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational operator-() const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational operator+() const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational operator+(const Rational& other) const
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational operator-(const Rational& other) const
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational operator*(const Rational& other) const
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational operator/(const Rational& other) const
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational& operator+=(const Rational& other)
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational& operator-=(const Rational& other)
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational& operator*=(const Rational& other)
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
Rational& operator/=(const Rational& other)
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
bool operator==(const Rational& other) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
bool operator!=(const Rational& other) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::CompareTo`（方法）

```cpp
Int32 CompareTo(const Rational& other) const noexcept
```

提供 `CompareTo` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
bool operator<(const Rational& other) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
bool operator>(const Rational& other) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
bool operator<=(const Rational& other) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rational::operator`（方法）

```cpp
bool operator>=(const Rational& other) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Abs`（方法）

```cpp
inline Rational<T> Abs(const Rational<T>& value) noexcept
```

Boost 风格的自由函数：取绝对值。

- 参数 `value`：待处理的有理数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hash`（类型）

```cpp
struct Hash<Mathematics::Rational<T>> {
```

Rational<T> 的哈希特化（规范化后可安全按分量组合）。

#### `Hash::operator`（方法）

```cpp
SizeType operator()(const Mathematics::Rational<T>& value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Mathematics/RationalApproximation.h

#### `RationalGcd`（方法）

```cpp
inline Int64 RationalGcd(Int64 a, Int64 b) noexcept
```

非负最大公约数，用于把结果化到最简；输入按绝对值参与计算。

- 参数 `a`：参数 `a`（可负）。
- 参数 `b`：参数 `b`（可负）。
- 返回：非负 gcd；gcd(0, 0) 定义为 0。
- 说明：用无符号幅度运算，因此不会在 Int64 最小值取负时触发 UB。
#### `RationalMulAdd`（方法）

```cpp
inline bool RationalMulAdd(Int64 factor, Int64 value, Int64 addend, Int64& result) noexcept
```

计算 `factor * value + addend`，先验后算；溢出返回 false 且不写 `result`。

- 参数 `factor`：乘数，要求 >= 0（连分数中只有 a0 可能为负，由调用方单独处理）。
- 参数 `value`：被乘数，可正可负（负 a0 会让所有 p_i 为负）。
- 参数 `addend`：加数。
- 参数 `result`：输出；仅在返回 true 时有效。
- 返回：是否未溢出。
- 说明：先按幅度做乘法检查，再用 `max - product` / `min - product` 做加法检查，全程不产生有符号溢出（UB）。
#### `RationalAdd`（方法）

```cpp
inline bool RationalAdd(Int64 a, Int64 b, Int64& result) noexcept
```

计算 `a + b`，先验后算；溢出返回 false 且不写 `result`。

- 参数 `a`：加数。
- 参数 `b`：加数。
- 参数 `result`：输出；仅在返回 true 时有效。
- 返回：是否未溢出。
#### `RationalApproximation`（类型）

```cpp
class RationalApproximation final {
```

连分数展开与最佳有理逼近的静态门面：全部函数无状态、不分配、header-only。

- 说明：结果始终是既约分数且分母为正。所有“装不下”的情况（Int64 溢出、 非有限输入、maxDenominator == 0）都返回 false，不抛异常也不截断。
#### `RationalApproximation::Fraction`（类型）

```cpp
struct Fraction final {
```

既约有理数；`Denominator` 恒为正。

#### `RationalApproximation::Fraction::Numerator`（字段）

```cpp
Int64 Numerator
```

分子，可正可负可零。

#### `RationalApproximation::Fraction::Denominator`（字段）

```cpp
Int64 Denominator = 1
```

分母，恒 > 0 且与分子互质。

#### `RationalApproximation::Expand`（方法）

```cpp
static SizeType Expand(Float64 value, Int32* terms, SizeType maxTerms)
```

计算 value 的正规简单连分数系数，最多写 `maxTerms` 项。

- 参数 `value`：有限实数；负数按 floor 展开（-0.75 → [-1, 4]）。
- 参数 `terms`：输出缓冲，长度至少 `maxTerms`；可为空（此时返回 0）。
- 参数 `maxTerms`：最多写入的项数。
- 返回：实际写入的项数（截断、提前终止或输入非法时小于 `maxTerms`）。
- 说明：提前终止的三种情形：余项恰为 0（value 是有理数，展开有限）、 下一项超出 Int32（terms 装不下，且必然连带 q_i 溢出）、 渐近分数分母溢出 Int64。第三种情况让本函数与 TryConvergent 对“展开到哪一项为止”保持一致。
#### `RationalApproximation::TryConvergent`（方法）

```cpp
static bool TryConvergent(Float64 value, SizeType index, Fraction& result)
```

取第 `index` 个渐近分数（index 从 0 开始，第 0 个是 a0/1）。

- 参数 `value`：有限实数。
- 参数 `index`：渐近分数序号，从 0 开始。
- 参数 `result`：输出；仅在返回 true 时有效。
- 返回：该序号存在且未溢出时为 true。
- 说明：与 Expand 使用同一套展开规则，因此 index 超过实际项数（例如 有理数的有限展开）时返回 false。递推 p_i = a_i*p_{i-1} + p_{i-2} 由 TAOCP 4.5.3 式 (3) 给出；中间量一旦超出 Int64 立即返回 false， 不做饱和处理——饱和出来的分子分母不再是最佳逼近。
#### `RationalApproximation::TryBestApproximation`（方法）

```cpp
static bool TryBestApproximation(Float64 value, UInt64 maxDenominator, Fraction& result)
```

求分母不超过 `maxDenominator`、与 value 绝对误差最小的有理数。

- 参数 `value`：有限实数（可为负）。
- 参数 `maxDenominator`：分母上限，必须 >= 1。
- 参数 `result`：输出；仅在返回 true 时有效。
- 返回：找到可表示的最优解时为 true。
- 说明：采用 Khinchin §1 定理 15 的结论：最优解只能是渐近分数或半收敛项， 于是沿展开走到分母即将超限处，再补试 k = floor((N - q0)/q1) 这一 个半收敛项，与最后一个渐近分数比较绝对误差即可。`maxDenominator == 0`、`maxDenominator` 超出 Int64 表示范围、非有限输入、 分子装不进 Int64 时返回 false。 误差用 long double 计算，避免两个候选分数很接近时被 double 舍入 误判（典型例子是 π 的 22/7 与 311/99）。
#### `RationalApproximation::TrySternBrocot`（方法）

```cpp
static bool TrySternBrocot(Float64 value, UInt64 maxDenominator, Fraction& result)
```

在 [0, +inf) 内用 Stern–Brocot 夹逼求分母不超过 `maxDenominator` 且最接近 value 的分数。

- 参数 `value`：有限且 >= 0 的实数。
- 参数 `maxDenominator`：分母上限，必须 >= 1。
- 参数 `result`：输出；仅在返回 true 时有效。
- 返回：找到解时为 true；负数、非有限输入、分母上限 0 或超出 Int64 范围、分子溢出均返回 false。
- 说明：两端取 0/1 与 1/0（+inf），每步用中位分数 (p1+p2)/(q1+q2) 与 value 比较并替换一端；当 (q1+q2) > N 时区间内已无分母 <= N 的分数 （TAOCP 4.5.3 图 10 的 Stern–Brocot 树性质），两端点中误差更小者 即最优。为避免 value 很大或很小时退化成 O(value) 或 O(N) 次单步， 这里按同一方向一次跳 k 步（仍是合法的 SB 路径，因为跳过的每一步 都在 value 的同一侧），k 的上界由分母约束与“不越过 value”共同决定。
## ASL/Mathematics/RobustStatistics.h

#### `ScaledMadConstant`（字段）

```cpp
inline constexpr Float64 ScaledMadConstant = 1.482602218505602
```

1/Φ⁻¹(0.75)：MAD 到正态标准差的一致性常数。 Φ⁻¹(0.75) = 0.6744897501960817，取倒数得 1.482602218505602。

#### `SnConstant`（字段）

```cpp
inline constexpr Float64 SnConstant = 1.1926
```

Sn 的一致性常数（Rousseeuw–Croux 1993 给出的 1.1926）。 这个常数没有简单的闭式，它由论文中的积分定义，表中给出 1.1926。

#### `QnConstant`（字段）

```cpp
inline constexpr Float64 QnConstant = 2.2219
```

Qn 的一致性常数（Rousseeuw–Croux 1993 表中给出的 2.2219）。 说明：statsmodels.robust.scale.qn_scale 用的是 1/(√2·Φ⁻¹(5/8)) = 2.219144465985076，比论文的取整值小 0.124%； 本模块采用论文的 2.2219，并在报告里给出两种常数的对拍结果。

#### `QnFiniteSampleFactor`（方法）

```cpp
inline Float64 QnFiniteSampleFactor(SizeType count) noexcept
```

Qn 的有限样本修正因子 dₙ（Rousseeuw–Croux 1993 表 1）。

- 参数 `count`：样本数 n，至少 2。
- 返回：n ≤ 9 时取论文表格值；n 更大时取 n/(n+1.4)（奇数）或 n/(n+3.8)（偶数）。
- 说明：论文的 Qn 定义是 `dn · 2.2219 · k阶成对差`。少了 dn，小样本下 Qn 会明显偏大 （n=3 时偏大 95%，n=8 时偏大 12%），而大样本下 dn→1 所以看不出来。 Sn 不需要这一步：1.1926 已是含有限样本效应的常数值。
#### `Missing`（方法）

```cpp
inline constexpr Float64 Missing() noexcept
```

NaN 的简写，避免处处写 std::numeric_limits。

- 返回：安静 NaN。
#### `CollectFinite`（方法）

```cpp
inline SizeType CollectFinite(const Collections::List<Float64>& values, Collections::List<Float64>& data)
```

把有限值挑出来放进 data（保持原顺序），返回挑出的个数。 NaN 与 ±Inf 被丢弃：排序类算法的比较器遇到 NaN 就不再是严格弱序， 那是未定义行为，必须在进入算法之前挡掉。

- 参数 `values`：原始序列。
- 参数 `data`：输出：仅含有限值的序列，先被清空。
- 返回：有限值个数。
#### `CollectFiniteIndexed`（方法）

```cpp
inline SizeType CollectFiniteIndexed(const Collections::List<Float64>& values, Collections::List<Float64>& data, Collections::List<SizeType>& outIndices)
```

挑出有限值，同时记住它们在**原始序列**里的下标。 OutlierDetector 依赖 outIndices 把结果映射回调用者的下标空间。

- 参数 `values`：原始序列。
- 参数 `data`：输出：仅含有限值的序列。
- 参数 `outIndices`：输出：每个有限值在原序列中的下标。
- 返回：有限值个数。
#### `MedianInPlace`（方法）

```cpp
inline Float64 MedianInPlace(Float64* buckets, SizeType count) noexcept
```

原地取中位数（会打乱 buckets 的内容），O(n)。 偶数个元素时取两个中间次序统计量的算术平均； 平均值写成 lower + 0.5·(upper − lower)，避免 lower + upper 上溢。

- 参数 `buckets`：可写缓冲区，长度至少 count。
- 参数 `count`：元素个数。
- 返回：中位数；count 为 0 时返回 NaN。
#### `QuantileOfSorted`（方法）

```cpp
inline Float64 QuantileOfSorted(const Float64* sorted, SizeType count, Float64 probability) noexcept
```

在**已排序**数组上取 Hyndman–Fan type 7 分位数。 位置 h = (n−1)·p，在 ⌊h⌋ 与 ⌈h⌉ 两个次序统计量之间按小数部分线性插值。 与 numpy.percentile(..., method="linear") 逐位一致（插值顺序见下）。

- 参数 `sorted`：升序数组。
- 参数 `count`：元素个数。
- 参数 `probability`：概率，先夹到 [0,1]。
- 返回：分位数；count 为 0 时返回 NaN。
#### `MeanOf`（方法）

```cpp
inline Float64 MeanOf(const Float64* data, SizeType count) noexcept
```

序列均值（调用方保证非空）。

- 参数 `data`：输入序列。
- 参数 `count`：元素个数。
- 返回：均值；count 为 0 时返回 NaN。
#### `SampleStandardDeviation`（方法）

```cpp
inline Float64 SampleStandardDeviation(const Float64* data, SizeType count) noexcept
```

样本标准差（n−1 分母，与 Statistics.h 默认口径一致）。 两遍法：先求均值再累加平方偏差，避免 Σx² − n·mean² 的抵消。

- 参数 `data`：输入序列。
- 参数 `count`：元素个数。
- 返回：标准差；count 小于 2 时返回 0。
#### `TrimCount`（方法）

```cpp
inline SizeType TrimCount(SizeType count, Float64 fraction) noexcept
```

截尾/缩尾用的单侧截断个数 k = ⌊fraction·n⌋，与 scipy.stats.trim_mean 的 int(proportiontocut * n) 完全一致（先夹到 [0, 0.5]）。

- 参数 `count`：样本数。
- 参数 `fraction`：单侧截断比例。
- 返回：单侧截断个数，最大不超过 count / 2。
#### `StudentTCdf`（方法）

```cpp
inline Float64 StudentTCdf(Float64 t, Float64 dof) noexcept
```

Student-t 的累积分布函数 F(t; dof)。 用 SpecialFunctions::RegularizedBetaI 的恒等式： t >= 0 时 F = 1 − ½·I_{ν/(ν+t²)}(ν/2, ½)； t < 0 时 F = ½·I_{ν/(ν+t²)}(ν/2, ½)。 直接对 ν/(ν+t²) 求正则化不完全 beta，没有 1−Φ 型的尾部相消。

- 参数 `t`：分位点。
- 参数 `dof`：自由度，必须为正。
- 返回：概率；dof 非正时返回 NaN。
#### `StudentTQuantile`（方法）

```cpp
inline Float64 StudentTQuantile(Float64 probability, Float64 dof) noexcept
```

Student-t 分位数 t_{p,ν}：在 StudentTCdf 上做**相对区间二分**。 做法：先把上界翻倍到 F(hi) >= p（t 分布关于 0 对称，正负对称求解）， 然后对 [0, hi] 反复取中点，直到 hi − lo 小于 1e-15·max(1, lo) 或 迭代 200 次。二分不需要导数、不会跑出边界，代价是每一步一次 不完全 beta 求值（约 1 微秒）。p 只取 Grubbs/ESD 需要的 1 − α/(2m) 一类值（0.9 以上），这是它最稳的区域。

- 参数 `probability`：概率 p，必须在 (0,1)。
- 参数 `dof`：自由度，必须为正。
- 返回：分位数；参数非法时返回 NaN，p 趋端时返回 ±Inf。
#### `GrubbsCritical`（方法）

```cpp
inline Float64 GrubbsCritical(SizeType count, Float64 alpha) noexcept
```

Grubbs 检验（双侧）的临界值。 由学生化极差的精确分布得到： G_crit = (n−1)/√n · √(t²/(n−2+t²))，t = t_{1−α/(2n), n−2}。 对 n=10/20/25/30/50/100、α=0.05 分别得到 2.290/2.709/2.822/ 2.908/3.128/3.384，与 Grubbs 原始表（以及 NIST 手册 1.3.5.2 的表）逐位吻合。

- 参数 `count`：样本数 n，至少 3。
- 参数 `alpha`：显著性水平，夹到 (0,1)。
- 返回：临界值；参数非法时返回 NaN。
#### `RobustLocation`（类型）

```cpp
struct RobustLocation {
```

稳健位置估计的结果。 位置、尺度、参与计算的点数、被判为离群的点数、迭代次数、是否收敛。

#### `RobustLocation::Missing`（方法）

```cpp
Float64 Center = RobustDetail::Missing()
```

位置估计（中心）。

#### `RobustLocation::Missing`（方法）

```cpp
Float64 Scale = RobustDetail::Missing()
```

与该位置配套的尺度估计（标准差口径）。

#### `RobustLocation::UsedCount`（字段）

```cpp
SizeType UsedCount
```

参与计算的有限值个数。

#### `RobustLocation::RejectedCount`（字段）

```cpp
SizeType RejectedCount
```

按最终权重被判为离群（权重小于 1 或为 0）的个数。

#### `RobustLocation::Iterations`（字段）

```cpp
Int32 Iterations
```

实际执行的迭代轮数。

#### `RobustLocation::Converged`（字段）

```cpp
bool Converged = false
```

迭代是否在容差内收敛（退化输入直接给精确解时也为 true）。

#### `OutlierReport`（类型）

```cpp
struct OutlierReport {
```

异常点检测报告。 下标始终指回**调用者传入序列**的下标（NaN / Inf 位置不会被报告）。

#### `OutlierReport::OutlierIndices`（字段）

```cpp
Collections::List<SizeType> OutlierIndices
```

被判为异常点的原始下标，按检测顺序排列。

#### `OutlierReport::Scores`（字段）

```cpp
Collections::List<Float64> Scores
```

与 OutlierIndices 一一对应的检验统计量。

#### `OutlierReport::Missing`（方法）

```cpp
Float64 Threshold = RobustDetail::Missing()
```

本次判定使用的阈值（或临界值）。

#### `OutlierReport::Method`（字段）

```cpp
String Method
```

方法标识，例如 "GeneralizedEsd"。

#### `InfluenceResult`（类型）

```cpp
struct InfluenceResult {
```

逐点删除（leave-one-out）影响的测量结果。 Values 给的是"删掉第 i 个观测后重新估计"的序列；MaxInfluence 是该序列 相对全样本估计的最大偏移，因此它直接反映单个观测能把估计拉多远。

#### `InfluenceResult::Values`（字段）

```cpp
Collections::List<Float64> Values
```

逐点删除后的均值序列（Values[i] 为删掉下标 i 之后的均值）。

#### `InfluenceResult::MaxInfluence`（字段）

```cpp
Float64 MaxInfluence = 0.0
```

均值被单点拉动的最大幅度 max|Values[i] − 全样本均值|。

#### `InfluenceResult::MaxInfluenceIndex`（字段）

```cpp
SizeType MaxInfluenceIndex
```

取到 MaxInfluence 的下标（无样本时为 0）。

#### `InfluenceResult::Missing`（方法）

```cpp
Float64 FullMean = RobustDetail::Missing()
```

全样本均值。

#### `InfluenceResult::Missing`（方法）

```cpp
Float64 FullMedian = RobustDetail::Missing()
```

全样本中位数。

#### `InfluenceResult::MedianValues`（字段）

```cpp
Collections::List<Float64> MedianValues
```

逐点删除后的中位数序列（与 Values 同长度、同下标含义）。

#### `InfluenceResult::MedianMaxInfluence`（字段）

```cpp
Float64 MedianMaxInfluence = 0.0
```

中位数被单点拉动的最大幅度 max|MedianValues[i] − 全样本中位数|。

#### `InfluenceResult::MedianMaxInfluenceIndex`（字段）

```cpp
SizeType MedianMaxInfluenceIndex
```

取到 MedianMaxInfluence 的下标（无样本时为 0）。

#### `RobustEstimator`（类型）

```cpp
class RobustEstimator final {
```

稳健位置与尺度估计静态门面。 为什么这些函数存在：均值与标准差的崩溃点是 0（一个观测即可任意拖动）， 中位数与 MAD 的崩溃点约 0.5，Sn/Qn 约 0.5 且效率远高于 MAD。 这里每个函数都标注它属于哪一档。

#### `RobustEstimator::Median`（方法）

```cpp
static Float64 Median(const Collections::List<Float64>& values)
```

中位数，O(n)（nth_element），偶数样本取两个中间值的算术平均。 口径说明：长度偶数时返回 (x_(n/2−1) + x_(n/2))/2 —— 这是 numpy.median、 statsmodels 与 Statistics.h::Median 的口径，不是"取下中位数"。 崩溃点 0.5：超过一半的观测变成任意大，中位数才会跑掉。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 返回：中位数；没有有限值时为 NaN。
#### `RobustEstimator::MedianAbsoluteDeviation`（方法）

```cpp
static Float64 MedianAbsoluteDeviation(const Collections::List<Float64>& values, Float64 center)
```

中位数绝对偏差 MAD = median(|x_i − center|)，不加缩放常数。 center 由调用者给出（通常传 Median(values)，但也可以传理论中心）。 崩溃点 0.5，但对正态分布的效率只有约 37%（相对标准差）。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `center`：中心位置。
- 返回：MAD；没有有限值或 center 非有限时为 NaN。
#### `RobustEstimator::ScaledMad`（方法）

```cpp
static Float64 ScaledMad(const Collections::List<Float64>& values, Float64 center)
```

缩放的 MAD = 1.4826 · median(|x_i − center|)。 常数来源：若 x ~ N(μ, σ²)，则 |x − μ| 的中位数等于 σ·Φ⁻¹(0.75) = 0.6744897501960817·σ，所以乘以它的倒数 1.482602218505602 之后， 缩放 MAD 是 σ 的一致估计。1.4826 是该倒数的四位小数写法。 statsmodels.robust.scale.mad 返回的正是这个量（它的 c 默认 Φ⁻¹(0.75)，然后再除，等价于乘 1.4826）。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `center`：中心位置。
- 返回：缩放 MAD；没有有限值时 NaN。
#### `RobustEstimator::Quantile`（方法）

```cpp
static Float64 Quantile(const Collections::List<Float64>& values, Float64 probability)
```

分位数，Hyndman–Fan type 7（= R 的 quantile(type=7)、 numpy.percentile(method="linear")、scipy 的默认口径）。 定义：排序后取 h = (n−1)·p，结果 = x_(⌊h⌋) + (h − ⌊h⌋)·(x_(⌊h⌋+1) − x_(⌊h⌋))； 端点 p=0 返回最小值、p=1 返回最大值。**不是** type 6（Excel PERCENTILE 的旧口径），也不是 type 8/9。全程复制一份再排序，不改动入参，O(n log n)。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `probability`：概率，夹到 [0,1]。
- 返回：分位数；没有有限值时为 NaN。
#### `RobustEstimator::TrimmedMean`（方法）

```cpp
static Float64 TrimmedMean(const Collections::List<Float64>& values, Float64 trimFraction)
```

截尾均值：排序后两端各去掉 k = ⌊trimFraction·n⌋ 个观测，对剩下的取均值。 与 scipy.stats.trim_mean(a, trimFraction) 逐位一致：scipy 也用 int(proportiontocut * n) 做向下取整的截断，并且要求比例落在 [0, 0.5]。 trimFraction = 0 时退化为普通均值；截断后若没有剩余元素（例如 n 为偶数且 trimFraction = 0.5）返回 NaN。崩溃点为 trimFraction。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `trimFraction`：单侧截断比例，夹到 [0,0.5]。
- 返回：截尾均值；没有有限值时为 NaN。
#### `RobustEstimator::WinsorizedMean`（方法）

```cpp
static Float64 WinsorizedMean(const Collections::List<Float64>& values, Float64 trimFraction)
```

缩尾均值：把两端各 k = ⌊trimFraction·n⌋ 个观测替换成最近的保留值 （小端替换为第 k+1 小的值，大端替换为第 n−k 小的值）再取均值。 与截尾均值的区别：缩尾保留样本量，所以方差/标准误仍然可算 （这是 Winsor 化在稳健检验里的用途）。k = 0 时等于普通均值； k 达到 n/2 时全部被替换，结果等于（偶数样本时）两个中间值的平均。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `trimFraction`：单侧替换比例，夹到 [0,0.5]。
- 返回：缩尾均值；没有有限值时为 NaN。
#### `RobustEstimator::InterquartileRange`（方法）

```cpp
static Float64 InterquartileRange(const Collections::List<Float64>& values)
```

四分位距 IQR = Q(0.75) − Q(0.25)，四分位数用 type 7 口径。 与 numpy.percentile(...,75) − numpy.percentile(...,25)、 scipy.stats.iqr(interpolation="linear") 一致。 IQR/1.349 也是 σ 的一致估计（效率低于 MAD 但不需要中位数）。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 返回：四分位距；没有有限值时为 NaN。
#### `RobustEstimator::HuberLocation`（方法）

```cpp
static RobustLocation HuberLocation(const Collections::List<Float64>& values, Float64 tuningConstant, Int32 maxIterations, Float64 tolerance)
```

Huber M 估计的位置（单调 ψ，迭代重加权最小二乘 IRLS）。 方程：Σ ψ((x_i − c)/s) = 0，ψ(z) = clip(z, −k, k)， 等价权重 w_i = 1（|r_i| ≤ k）或 k/|r_i|（否则）， 迭代式 c ← Σ w_i·x_i / Σ w_i。尺度 s 固定为样本的缩放 MAD （1.4826·median|x − median|），不参与迭代。 行为与 statsmodels.robust.norms.HuberT(t=k).weights 的权重函数一致。 k = 1.345 时在正态样本上相对均值的效率约 95%。 崩溃点：**不是 0.5**。因为 |r| 很大时 ψ 仍等于 ±k，离群点始终施加 常数拉力；污染比例 ε 满足 ε·k > (1−ε) 后方程无解，所以 崩溃点 = 1/(1+k) ≈ 0.4264（k=1.345）。任务书里"Huber 的崩溃点为 0" 指的是**位置与尺度联合**估计的 Huber 提案 2（那时尺度也被污染， 崩溃点确实是 0）；本函数固定尺度，量出来的崩溃点见报告。 若需要 0.5 的崩溃点，用 TukeyBiweightLocation（ψ 有拒绝点）。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `tuningConstant`：调节常数 k，非正时按 1.345 处理。
- 参数 `maxIterations`：最大迭代轮数，非正时直接返回初始中位数。
- 参数 `tolerance`：收敛容差，判据为 |Δc| ≤ tolerance·s（非正时按 1e-10）。
- 返回：位置/尺度/迭代信息；没有有限值时各字段为 NaN / 0 / false。
#### `RobustEstimator::TukeyBiweightLocation`（方法）

```cpp
static RobustLocation TukeyBiweightLocation(const Collections::List<Float64>& values, Float64 tuningConstant, Int32 maxIterations, Float64 tolerance)
```

Tukey 双权（bisquare）M 估计的位置。 ψ(z) = z·(1 − (z/c)²)²（|z| < c），否则 0； 权重 w_i = (1 − (r_i/c)²)²（|r_i| < c），否则 0。 尺度固定为缩放 MAD，迭代式与 Huber 相同。 为什么两个都存在：Huber 的 ψ 单调、凸，解唯一、对初值不敏感， 但对大残差只降到 ±k 的常数拉力，因此崩溃点是 1/(1+k) 而不是 0.5； 双权有**拒绝点** c（超过 c 的观测权重为 0），离群点完全不参与， 正因为这一点它的崩溃点是 0.5。代价是 ψ 非凸、可能有多解， 对初值敏感，必须有好的起点（这里用中位数 + MAD）。 c = 4.685 时在正态样本上效率约 95%。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `tuningConstant`：调节常数 c，非正时按 4.685 处理。
- 参数 `maxIterations`：最大迭代轮数，非正时直接返回初始中位数。
- 参数 `tolerance`：收敛容差，判据为 |Δc| ≤ tolerance·s（非正时按 1e-10）。
- 返回：位置/尺度/迭代信息；没有有限值时各字段为 NaN / 0 / false。
#### `RobustEstimator::SnScale`（方法）

```cpp
static RobustLocation SnScale(const Collections::List<Float64>& values)
```

Rousseeuw–Croux Sn 尺度估计：Sn = 1.1926 · med_i med_j |x_i − x_j|。 先对每个 i 求"到其余所有点（含自己，差为 0）的绝对距离的中位数"， 再对这些内层中位数取中位数，最后乘一致性常数 1.1926。 常数没有闭式，取论文表格值。崩溃点约 0.5，正态效率约 58% （远高于 MAD 的 37%）。内层中位数用 nth_element，总体 O(n²) 时间、 O(n) 额外内存（每个 i 一个长度 n 的行缓冲）。 返回结构里 Center 放样本中位数（配套位置），Scale 放 Sn。 未做小样本有限样本修正（n ≤ 9 时论文给出修正因子，这里不施加， 与 statsmodels 的 qn_scale 不加修正的做法一致）。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 返回：位置与尺度；没有有限值时各字段为 NaN。
#### `RobustEstimator::QnScale`（方法）

```cpp
static RobustLocation QnScale(const Collections::List<Float64>& values)
```

Rousseeuw–Croux Qn 尺度估计： Qn = 2.2219 · {|x_i − x_j| : i < j}_(k)， 其中 h = ⌊n/2⌋ + 1，k = C(h,2) = h(h−1)/2，()_(k) 表示第 k 个次序统计量。 统计量是成对距离的**高阶次序统计量**（k 远大于一半的对数）， 所以崩溃点约 0.5，正态效率约 82%（三者中最高）。代价是 O(n²) 时间与 O(n²) 内存：n = 2000 时需要约 16 MB 的差缓冲。 常数取论文的 2.2219（statsmodels 用 1/(√2·Φ⁻¹(5/8)) = 2.219144， 差 0.124%，见 QnConstant 的说明）。n < 2 时没有成对差，返回 0。 返回结构里 Center 放样本中位数，Scale 放 Qn。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 返回：位置与尺度；没有有限值时各字段为 NaN。
#### `OutlierDetector`（类型）

```cpp
class OutlierDetector final {
```

异常点检测静态门面。 七个方法按"对污染的抵抗力"从弱到强排列：ZScore（崩溃点 0，基线）→ IqrRule / ModifiedZScore / MadOutlier（崩溃点约 0.25~0.5 的阈值规则）→ Grubbs（单点检验，迭代会掩蔽）→ GeneralizedEsd（抗掩蔽）。 阈值类方法给出"多少个稳健尺度之外"，检验类方法给出"在显著性水平 α 下 能否拒绝"，两者不能混用。

#### `OutlierDetector::ZScore`（方法）

```cpp
static OutlierReport ZScore(const Collections::List<Float64>& values, Float64 threshold)
```

Z 分数：z_i = |x_i − 均值| / 样本标准差（n−1），z_i > threshold 判为异常。 这是**基线**，故意保留在这里做对照：它的两个参数（均值与标准差） 崩溃点都是 0。只要样本里有一个 1e6 量级的观测，标准差就被抬到同一 量级，其他点全被"压"进阈值之内 —— 也就是说不光漏检，还会因为 方差膨胀而**误判为没有异常**。请用 ModifiedZScore 或 ESD 代替。 标准差为 0（全部相同）时返回空报告。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `threshold`：阈值，通常 3。
- 返回：异常点报告，Method 为 "ZScore"。
#### `OutlierDetector::ModifiedZScore`（方法）

```cpp
static OutlierReport ModifiedZScore(const Collections::List<Float64>& values, Float64 threshold)
```

修正 Z 分数（Iglewicz–Hoaglin）：M_i = 0.6745·|x_i − 中位数| / MAD， M_i > threshold 判为异常，常用阈值 3.5。 0.6745 = Φ⁻¹(0.75)，所以 M_i 就是"样本点偏离中位数多少个缩放 MAD"。 崩溃点由中位数与 MAD 保证，约 0.5（但阈值规则的实际失效点更早， 因为 MAD 在同一批被污染样本上估计）。MAD = 0 时（超过一半的观测 完全相同）与中位数不同的点给出 +Inf 分数并被判为异常，完全相同的 点给出 0 分。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `threshold`：阈值，通常 3.5。
- 返回：异常点报告，Method 为 "ModifiedZScore"。
#### `OutlierDetector::IqrRule`（方法）

```cpp
static OutlierReport IqrRule(const Collections::List<Float64>& values, Float64 multiplier)
```

IQR 准则（Tukey 的箱线图围栏）：下围栏 Q1 − multiplier·IQR， 上围栏 Q3 + multiplier·IQR，越界即异常；multiplier 常取 1.5（离群） 或 3.0（极端离群）。 分数定义为"越界多少个 IQR"：上侧 (x − Q3)/IQR，下侧 (Q1 − x)/IQR， 围栏内为 0。IQR = 0 时围栏退化，此时不做判断并返回空报告 （否则会出现 0 除，或者把任何微小差异判成异常）。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `multiplier`：围栏倍数，非正时按 1.5 处理。
- 返回：异常点报告，Method 为 "IqrRule"。
#### `OutlierDetector::GrubbsTest`（方法）

```cpp
static OutlierReport GrubbsTest(const Collections::List<Float64>& values, Float64 alpha)
```

Grubbs 检验（双侧，迭代版）：每步在剩余样本上算 G = max|x_i − 均值| / 标准差(n−1)，与临界值 G_crit(剩余样本数, α) 比较，用一个就删一个，直到不再显著。 临界值用 t 分位数的闭式（见 RobustDetail::GrubbsCritical）， α = 0.05、n = 10/20/25/30/50/100 得 2.290/2.709/2.822/2.908/3.128/3.384， 与 Grubbs 原始表吻合。 **掩蔽（masking）问题**：G 的分母是含离群点的样本标准差。k 个同向 离群点会把标准差抬大约 √k 倍，于是任何一个都过不了临界值 —— 单点 检验在多个离群点同时存在时会**全漏**（这正是报告里三个种植离群点 只能找到一个的场景）。迭代版只缓解"删掉一个后其余就暴露"的情形， 不能解决掩蔽。要抗掩蔽请用 GeneralizedEsd。 Threshold 记录**第一步**（全样本）的临界值；后续步的临界值随 剩余样本数变化，不单独回传。样本少于 3 时返回空报告。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `alpha`：显著性水平，夹到 (0,1)。
- 返回：异常点报告，Method 为 "Grubbs"。
#### `OutlierDetector::GeneralizedEsd`（方法）

```cpp
static OutlierReport GeneralizedEsd(const Collections::List<Float64>& values, Float64 alpha, Int32 maxOutliers)
```

Rosner 的广义 ESD（generalized extreme Studentized deviate）检验， 用来在**指定最多 r 个**离群点的前提下同时找出它们。 算法：对 i = 1..r 依次在剩余样本上算 R_i = max|x_j − 均值| / 标准差(n−1)（样本数 n−i+1），删掉该点； 临界值 λ_i = (n−i)·t / √((n−i−1+t²)(n−i+1))， t = t_{1−α/(2(n−i+1)), n−i−1}（与 GrubbsCritical(n−i+1, α) 恒等）； 然后取**满足 R_i > λ_i 的最大 i**，前 i 个被删点就是结论。 取最大 i（而不是"第一个不显著就停"）正是它抗**掩蔽**的原因： 多个同向离群点会互相抬高标准差，使前几步的 R 值都偏低，但它们 被逐个删除后 R_i 会重新抬起，最大 i 规则会把这段"先低后高"接住。 报告中 Scores / OutlierIndices 只包含前 i 个，Threshold 填 λ_i。 已知代价：λ_i 单调下降、且 R_i 之间高度相关，"取最大 i"会放大 假阳性 —— 探针在 n = 20、α = 0.05、两万次重复下实测族系假阳性率 约 0.08（名义 0.05），n = 50 时约 0.052。需要严格控制假阳性时 把 alpha 调小。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `alpha`：显著性水平，夹到 (0,1)。
- 参数 `maxOutliers`：最多怀疑几个离群点；非正时按 n/2 处理，上限 n−2。
- 返回：异常点报告，Method 为 "GeneralizedEsd"。
#### `OutlierDetector::MadOutlier`（方法）

```cpp
static OutlierReport MadOutlier(const Collections::List<Float64>& values, Float64 threshold)
```

缩放 MAD 准则（"3.5 倍缩放 MAD"规则）：分数 = |x_i − 中位数| / ScaledMAD， 分数 > threshold 判为异常，threshold 常取 3.5。 与 ModifiedZScore 是**同一个统计量**：0.6745·|x−med|/MAD 与 |x−med|/(1.4826·MAD) 只差 0.6745 = 1/1.4826 这一层写法，两者数值完全 相同。这里保留两个入口是因为两个名字在实务里都常见（Iglewicz–Hoaglin 的 M 分数、以及"3.5 倍 MAD"规则），调用处按熟悉的写法选即可。 ScaledMAD = 0 时与 ModifiedZScore 的退化处理相同。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `threshold`：阈值，通常 3.5。
- 返回：异常点报告，Method 为 "MadOutlier"。
#### `InfluenceAnalysis`（类型）

```cpp
class InfluenceAnalysis final {
```

影响函数与崩溃点的静态门面。 影响函数回答"单个观测能把估计拉多远"，崩溃点回答"多少比例的观测 被任意污染之后估计才会跑掉"。均值的两个答案都是最坏档（无界影响、 崩溃点 0），中位数两个答案都是最好档（影响 ≤ 半个样本跨度、 崩溃点 0.5）；本类用逐点删除与实测污染把这两个差别量化出来。

#### `InfluenceAnalysis::LeaveOneOut`（方法）

```cpp
static InfluenceResult LeaveOneOut(const Collections::List<Float64>& values)
```

逐点删除（leave-one-out）影响：对每个下标 i，删掉第 i 个观测后 重算**均值**与**中位数**，同时给出各自的最大偏移。 Values[i] 与 MedianValues[i] 都是"删掉原始下标 i 之后"的估计； MaxInfluence = max_i |Values[i] − 全样本均值|， MedianMaxInfluence = max_i |MedianValues[i] − 全样本中位数|。 这两个数就是经验影响函数：均值的最大偏移可以做到 O(|x|)（单个 观测无界），中位数的最大偏移最多是半个样本跨度（有界）。 复杂度 O(n²)（每次删除都重新取中位数，nth_element）。 值为 NaN/Inf 的观测不参与计算，对应的 Values 项为 NaN。

- 参数 `values`：样本。
- 返回：逐点删除结果；空样本时各 List 为空、偏移为 0、均值/中位数为 NaN。
#### `InfluenceAnalysis::BreakdownEstimator`（类型）

```cpp
enum class BreakdownEstimator {
```

崩溃点的实测目标：把一个估计量暴露在污染样本上，看它什么时候跑掉。

- 说明：只用于 `InfluenceAnalysis` 内部的崩溃点实测，不是公开 API。
#### `InfluenceAnalysis::Mean`（枚举值）

```cpp
Mean
```

样本均值（理论崩溃点 0：一个观测即可任意拖动）。

#### `InfluenceAnalysis::Median`（枚举值）

```cpp
Median
```

样本中位数（理论崩溃点 0.5）。

#### `InfluenceAnalysis::Huber`（枚举值）

```cpp
Huber
```

Huber M 估计位置，**尺度固定**为干净样本的缩放 MAD （理论崩溃点 0.5：固定尺度下 ψ 有界，即使污染 49% 也无法把解拖远）。

#### `InfluenceAnalysis::Tukey`（枚举值）

```cpp
Tukey
```

Tukey 双权 M 估计位置，尺度固定为干净样本的缩放 MAD（理论崩溃点 0.5）。

#### `InfluenceAnalysis::HuberProposal2`（枚举值）

```cpp
HuberProposal2
```

Huber **提案 2**（位置与尺度同时用 M 估计迭代）。理论崩溃点 **0**： 尺度被污染后无界增长，位置随之被拖走。这是文献里"Huber 崩溃点为 0" 所指的那个估计量。

#### `InfluenceAnalysis::BreakdownPoint`（方法）

```cpp
static Float64 BreakdownPoint(const Collections::List<Float64>& values, bool useMedian, Int32 trials)
```

**实测**崩溃点（布尔入口，与任务书签名一致）： useMedian 为 true 测中位数，false 测均值。 实现转调 BreakdownEstimator 重载，便于统一比较各估计量。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `useMedian`：true 测中位数，false 测均值。
- 参数 `trials`：每个污染比例尝试的偏移数，非正时按 1 处理。
- 返回：最小的崩溃污染比例（0.01~0.50）；样本不足时为 NaN。
#### `InfluenceAnalysis::BreakdownPoint`（方法）

```cpp
static Float64 BreakdownPoint(const Collections::List<Float64>& values, BreakdownEstimator estimator, Float64 tuningConstant, Int32 trials)
```

**实测**崩溃点（估计量入口）：按比例把观测替换成极端值，返回估计 第一次移动超过一个干净尺度的那个污染比例。 实测协议（完全可复现，不用随机数）： 1. 取有限值，算干净估计 θ_0；干净尺度 S = 缩放MAD(1.4826·MAD)， 若 S = 0 则退化为 max(1, |θ_0|)，避免 0 除； 2. 污染比例网格 ε = 0.01、0.02 … 0.50（步长 0.01，分辨率 0.01， 所以返回值 0.01 的含义是"第一个格点就崩了"，即测不出大于 0 的 崩溃点）； 3. 每个 ε 取 k = ⌊ε·n + 0.5⌋ 个位置替换成 max(x) + 1e6 + t·(1+跨度)， t = 0..trials−1，起点为 ⌊t·n/trials⌋ 后连续绕回 —— 用确定的 偏移序列代替随机数，保证同一输入每次得到同一结果； 4. 任一 trial 满足 |θ_ε − θ_0| > 1.0·S 即判为崩溃，返回该 ε。 返回 0.5 有两种含义：恰在 50% 污染崩溃，或到 50% 都没崩 —— 两者 都说明估计撑到了理论极限。污染值取 1e6 量级而非"若干倍跨度"， 是为了让污染真的**无界**：跨度倍的污染在 1% 时只能把均值推动 O(跨度/n)，测不出均值的 0 崩溃点。 探针实测（n = 100 标准正态，trials = 20）： 均值 → 0.01（理论 0）；中位数 → 0.50（理论 0.5）； Huber(k=1.345) → 0.43（理论 1/(1+k) = 0.4264）； Tukey(c=4.685) → 0.50（理论 0.5，因为有拒绝点）。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `estimator`：要测的估计量。
- 参数 `tuningConstant`：Huber/Tukey 的调节常数，非正时用默认值（1.345 / 4.685）。
- 参数 `trials`：每个污染比例尝试的偏移数，非正时按 1 处理。
- 返回：最小的崩溃污染比例（0.01~0.50）；样本不足时为 NaN。
#### `InfluenceAnalysis::ContaminationDisplacement`（方法）

```cpp
static Float64 ContaminationDisplacement(const Collections::List<Float64>& values, Float64 fraction, BreakdownEstimator estimator, Float64 tuningConstant)
```

给定污染比例下估计量的**实际位移**（崩溃点表的每一行）。 固定用第 0 号偏移（起点下标 0、连续 k 个位置）替换成 max(x) + 1e6，返回 |θ_ε − θ_0|。fraction = 0 时返回 0。 这个函数是 BreakdownPoint 的"逐格读数"版本：前者给阈值， 后者给曲线，两者用的是同一套污染构造。

- 参数 `values`：样本（NaN/Inf 被忽略）。
- 参数 `fraction`：污染比例，夹到 [0,1]。
- 参数 `estimator`：要测的估计量。
- 参数 `tuningConstant`：Huber/Tukey 的调节常数，非正时用默认值。
- 返回：位移（与原始数据同量纲）；样本不足时为 NaN。
## ASL/Mathematics/Sampling.h

#### `ReservoirSampler`（类型）

```cpp
class ReservoirSampler final {
```

等概率蓄水池抽样（Algorithm R）。

- 类型参数 `T`：元素类型。
#### `ReservoirSampler::ReservoirSampler`（方法）

```cpp
explicit ReservoirSampler(SizeType capacity, UInt32 seed = 42) : capacity_(capacity), generator_(seed)
```

按容量与种子构造。

- 参数 `capacity`：样本容量，至少 1。
- 参数 `seed`：随机种子。
#### `ReservoirSampler::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量。

- 返回：容量。
#### `ReservoirSampler::Count`（方法）

```cpp
UInt64 Count() const noexcept
```

已见元素数。

- 返回：数量。
#### `ReservoirSampler::SampleCount`（方法）

```cpp
SizeType SampleCount() const noexcept
```

当前样本数。

- 返回：数量。
#### `ReservoirSampler::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

是否已装满。

- 返回：装满时 true。
#### `ReservoirSampler::Add`（方法）

```cpp
void Add(const T& item)
```

加入一个元素。

- 参数 `item`：元素。
#### `ReservoirSampler::Sample`（方法）

```cpp
Collections::List<T> Sample() const
```

取出当前样本副本。

- 返回：样本列表。
#### `ReservoirSampler::Clear`（方法）

```cpp
void Clear() noexcept
```

清空样本与计数。

#### `WeightedReservoirSampler`（类型）

```cpp
class WeightedReservoirSampler final {
```

按权重的无放回蓄水池抽样（A-ES / Efraimidis-Spirakis）。

- 类型参数 `T`：元素类型。
#### `WeightedReservoirSampler::WeightedReservoirSampler`（方法）

```cpp
explicit WeightedReservoirSampler(SizeType capacity, UInt32 seed = 42) : capacity_(capacity), generator_(seed), uniform_(0.0, 1.0)
```

按容量与种子构造。

- 参数 `capacity`：样本容量，至少 1。
- 参数 `seed`：随机种子。
#### `WeightedReservoirSampler::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量。

- 返回：容量。
#### `WeightedReservoirSampler::Count`（方法）

```cpp
UInt64 Count() const noexcept
```

已见元素数（含被忽略的非正权重）。

- 返回：数量。
#### `WeightedReservoirSampler::SampleCount`（方法）

```cpp
SizeType SampleCount() const noexcept
```

当前样本数。

- 返回：数量。
#### `WeightedReservoirSampler::Add`（方法）

```cpp
void Add(const T& item, Float64 weight)
```

加入带权重的元素；权重非正时忽略。

- 参数 `item`：元素。
- 参数 `weight`：正权重。
#### `WeightedReservoirSampler::Sample`（方法）

```cpp
Collections::List<T> Sample() const
```

按权重优先级降序取出样本。

- 返回：样本列表。
#### `WeightedReservoirSampler::Clear`（方法）

```cpp
void Clear() noexcept
```

清空样本与计数。

#### `TopKTracker`（类型）

```cpp
class TopKTracker final {
```

数据流 Top-K（按分数保留最大的 k 个）。

- 类型参数 `T`：元素类型。
#### `TopKTracker::TopKTracker`（方法）

```cpp
explicit TopKTracker(SizeType capacity) : capacity_(capacity)
```

按容量构造。

- 参数 `capacity`：保留个数，至少 1。
#### `TopKTracker::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量。

- 返回：容量。
#### `TopKTracker::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前保留个数。

- 返回：数量。
#### `TopKTracker::Add`（方法）

```cpp
void Add(const T& item, Float64 score)
```

加入一个带分数的元素。

- 参数 `item`：元素。
- 参数 `score`：分数。
#### `TopKTracker::Items`（方法）

```cpp
Collections::List<T> Items() const
```

按分数降序取出元素。

- 返回：元素列表。
#### `TopKTracker::Scores`（方法）

```cpp
Collections::List<Float64> Scores() const
```

按分数降序取出分数。

- 返回：分数列表。
#### `TopKTracker::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `WeightedPicker`（类型）

```cpp
class WeightedPicker final {
```

Vose alias 法加权有放回抽样（O(1) 每次取样）。

- 类型参数 `T`：元素类型。
#### `WeightedPicker::WeightedPicker`（方法）

```cpp
explicit WeightedPicker(UInt32 seed = 42) : generator_(seed), uniform_(0.0, 1.0)
```

按种子构造。

- 参数 `seed`：随机种子。
#### `WeightedPicker::Fit`（方法）

```cpp
void Fit(const Collections::List<T>& items, const Collections::List<Float64>& weights)
```

由元素与权重构造别名表。

- 参数 `items`：候选元素。
- 参数 `weights`：对应正权重。
#### `WeightedPicker::IsFitted`（方法）

```cpp
bool IsFitted() const noexcept
```

是否已完成 Fit。

- 返回：已拟合时 true。
#### `WeightedPicker::Count`（方法）

```cpp
SizeType Count() const noexcept
```

候选元素个数。

- 返回：数量。
#### `WeightedPicker::Next`（方法）

```cpp
const T& Next()
```

抽取一个元素。

- 返回：抽中的元素引用。
## ASL/Mathematics/SamplingAndSketches.h

#### `CountSketch`（类型）

```cpp
class CountSketch final {
```

CountSketch：有符号频率估计草图。

#### `CountSketch::CountSketch`（方法）

```cpp
CountSketch(SizeType width, SizeType depth) : width_(width < 2 ? 2 : width) , depth_(depth < 1 ? 1 : depth)
```

构造草图。

- 参数 `width`：列数，至少 2。
- 参数 `depth`：行数，至少 1。
#### `CountSketch::Update`（方法）

```cpp
void Update(UInt64 key, Int64 delta)
```

累加一次更新。

- 参数 `key`：键。
- 参数 `delta`：增量（可负）。
#### `CountSketch::Estimate`（方法）

```cpp
Int64 Estimate(UInt64 key) const
```

估计键的频率（各行中位数）。

- 参数 `key`：键。
- 返回：频率估计值。
#### `CountSketch::UpdateCount`（方法）

```cpp
UInt64 UpdateCount() const noexcept
```

更新次数。

- 返回：已执行的 Update 次数。
#### `CountSketch::Clear`（方法）

```cpp
void Clear()
```

清空草图。

#### `UniformReservoirSampler`（类型）

```cpp
class UniformReservoirSampler final {
```

等概率蓄水池抽样器（Algorithm R，splitmix64 驱动的确定性随机数）。

- 类型参数 `T`：元素类型，需可拷贝赋值。
- 说明：只保留 `capacity` 个样本，内存为 O(capacity)，可单遍处理任意长数据流。 除 `std::vector` 分配失败外，所有成员函数都不抛异常。
#### `UniformReservoirSampler::UniformReservoirSampler`（方法）

```cpp
explicit UniformReservoirSampler(SizeType capacity, UInt64 seed = DefaultSeed) : capacity_(capacity), state_(seed == 0 ? DefaultSeed : seed)
```

按容量与种子构造。

- 参数 `capacity`：样本容量；为 0 时不保留样本，仅继续计数。
- 参数 `seed`：随机种子；为 0 时替换为默认常量。
- 异常 `std::bad_alloc`：容量过大导致预分配失败时抛出。
#### `UniformReservoirSampler::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

样本容量。

- 返回：构造时给定的容量。
#### `UniformReservoirSampler::Seen`（方法）

```cpp
UInt64 Seen() const noexcept
```

已喂入元素总数，包含被丢弃的元素。

- 返回：计数。
#### `UniformReservoirSampler::SampleCount`（方法）

```cpp
SizeType SampleCount() const noexcept
```

当前样本数量。

- 返回：样本数量，不超过 `Capacity()`；容量为 0 时恒为 0。
#### `UniformReservoirSampler::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

样本是否为空。

- 返回：样本为空时 true。
#### `UniformReservoirSampler::Add`（方法）

```cpp
void Add(const T& value)
```

流式喂入一个元素。

- 参数 `value`：元素。
- 说明：前 capacity 个直接入槽；其后按 capacity/n 的概率替换随机槽位。不抛异常。
#### `UniformReservoirSampler::AddRange`（方法）

```cpp
void AddRange(const Collections::List<T>& values)
```

批量喂入元素，等价于按顺序逐个调用 `Add`。

- 参数 `values`：元素列表，允许为空。
#### `UniformReservoirSampler::Sample`（方法）

```cpp
Collections::List<T> Sample() const
```

取当前样本的副本。

- 返回：按槽位顺序排列的样本；不保证原始输入顺序。
#### `UniformReservoirSampler::Clear`（方法）

```cpp
void Clear() noexcept
```

清空样本与计数，可继续使用。

- 说明：随机数状态保持不变，因此清空后继续喂入不会重放构造以来的旧随机序列。
#### `MonteCarlo`（类型）

```cpp
class MonteCarlo final {
```

蒙特卡洛估计器。 固定 seed 构造后可反复调用；所有方法无副作用、可复现、线程安全。

#### `MonteCarlo::MonteCarlo`（方法）

```cpp
explicit MonteCarlo(UInt64 seed) noexcept : seedValue(seed)
```

用给定种子构造估计器。

- 参数 `seed`：随机种子；相同种子产生完全相同的采样序列。
#### `MonteCarlo::EstimatePi`（方法）

```cpp
Float64 EstimatePi(UInt64 samples) const
```

在 [-1,1]² 内均匀投点，用圆内频率估计 π。 为什么乘 4：单位圆面积 π 与正方形面积 4 之比为 π/4， 故 π ≈ 4·inside/total（Numerical Recipes Ch.7，几何概率示例）。 频率估计的标准误 ~ sqrt(p(1-p)/n)，n=1e6 时约 1.6e-3。

- 参数 `samples`：投点总数；0 时返回 0。
- 返回：π 的估计值。
#### `MonteCarlo::Integrate`（方法）

```cpp
Float64 Integrate(Float64 (*function)(Float64), Float64 a, Float64 b, UInt64 samples) const
```

均值法求定积分：∫[a,b] f(x)dx ≈ (b-a)/n · Σ f(x_i)，x_i 在 [a,b) 均匀。 为什么成立：令 U~U(a,b)，则 E[f(U)] = ∫f/(b-a)，样本均值依大数定律 收敛到它，乘区间宽度即得积分（Numerical Recipes Ch.7 Monte Carlo 积分）。 单次调用固定使用积分流，保证同参数结果一致。

- 参数 `function`：被积函数指针（不得为空）。
- 参数 `a`：积分下界。
- 参数 `b`：积分上界。
- 参数 `samples`：采样点数；0 时返回 0。
- 返回：定积分估计值。
#### `MonteCarlo::Estimate`（类型）

```cpp
struct Estimate final {
```

样本均值估计及其标准误。

#### `MonteCarlo::Estimate::Mean`（字段）

```cpp
Float64 Mean
```

算术平均。

#### `MonteCarlo::Estimate::StdError`（字段）

```cpp
Float64 StdError
```

标准误 σ/√n。

#### `MonteCarlo::EstimateMean`（方法）

```cpp
Estimate EstimateMean(const Collections::List<Float64>& samples) const
```

计算样本均值与标准误。 为什么用两遍法（先求均值再求离差平方和）而不是递推：本模块处理的是 现成的 Float64 样本，两遍法数值上更稳定，且与文档公式逐项对齐。 标准误 = sqrt(Σ(x-mean)²/(n-1)) / sqrt(n)：σ 用样本标准差（n-1 分母， 无偏方差），再除以 √n 得到均值估计的标准误（Numerical Recipes Ch.7）。

- 参数 `samples`：样本集合；空集合返回 {0,0}。
- 返回：均值与标准误。
#### `MatrixProfileResult`（类型）

```cpp
struct MatrixProfileResult final {
```

矩阵剖面结果。

#### `MatrixProfileResult::Profile`（字段）

```cpp
std::vector<Float64> Profile
```

每个窗口到最近邻居的 z-normalized 距离。

#### `MatrixProfileResult::Index`（字段）

```cpp
std::vector<SizeType> Index
```

最近邻居窗口下标（无邻居时为无效值）。

#### `MatrixProfileResult::Window`（字段）

```cpp
SizeType Window
```

窗口长度。

#### `MatrixProfile`（类型）

```cpp
class MatrixProfile final {
```

矩阵剖面计算。

#### `MatrixProfile::MatrixProfile`（方法）

```cpp
MatrixProfile()
```

构造 `MatrixProfile`：按参数初始化实例。

#### `MatrixProfile::Compute`（方法）

```cpp
static MatrixProfileResult Compute( const std::vector<Float64>& series, SizeType window, SizeType exclusionZone = 0)
```

计算矩阵剖面；参数非法返回空结果。

## ASL/Mathematics/SatSolving.h

#### `ASL::Collections::List`（别名）

```cpp
using ASL::Collections::List; using ASL::Collections::SmallVector
```

别名 `ASL::Collections::List`：等价于声明中的目标类型。

#### `Literal`（类型）

```cpp
class Literal final {
```

CNF 文字：变量下标（0 基）加符号位，内部压成 32 位码以便做观察表下标。

- 说明：变量下标上限为 MaxVariable，越界构造得到无效文字而不是断言失败。
#### `Literal::InvalidCode`（字段）

```cpp
static constexpr Int32 InvalidCode = -1
```

无效文字的内部码。

#### `Literal::Literal`（方法）

```cpp
Literal() noexcept
```

构造变量 0 的正文字。

#### `Literal::Literal`（方法）

```cpp
explicit Literal(Int32 variable, bool isNegative = false) noexcept : code_(MakeCode(variable, isNegative))
```

按变量下标与符号构造文字。

- 参数 `variable`：变量下标，0 基；负值或超过上限时得到无效文字。
- 参数 `isNegative`：true 表示负文字，即对变量取反。
#### `Literal::Variable`（方法）

```cpp
Int32 Variable() const noexcept
```

读取变量下标。

- 返回：0 基变量下标；无效文字返回 -1。
#### `Literal::IsNegative`（方法）

```cpp
bool IsNegative() const noexcept
```

判断是否为负文字。

- 返回：负文字返回 true；正文字与无效文字返回 false。
#### `Literal::Code`（方法）

```cpp
Int32 Code() const noexcept
```

读取内部文字码。

- 返回：正文字为偶数、负文字为奇数；无效文字为 -1。
#### `Literal::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断文字是否有效。

- 返回：变量下标在支持范围内时返回 true。
#### `Literal::Negated`（方法）

```cpp
Literal Negated() const noexcept
```

取反文字。

- 返回：符号相反的新文字；无效文字取反后仍是无效文字。
#### `Literal::FromCode`（方法）

```cpp
static Literal FromCode(Int32 code) noexcept
```

由内部文字码还原文字。

- 参数 `code`：文字码，通常是 Code 的返回值。
- 返回：对应文字；传入负码时得到无效文字。
#### `Literal::FromDimacs`（方法）

```cpp
static Literal FromDimacs(Int32 dimacs) noexcept
```

由 DIMACS 整数还原文字。

- 参数 `dimacs`：DIMACS 整数（1 基、带符号），例如 -3 表示第 3 个变量取反。
- 返回：对应文字；传入 0 或超出支持范围时得到无效文字。
#### `Literal::ToDimacs`（方法）

```cpp
Int32 ToDimacs() const noexcept
```

换算成 DIMACS 整数。

- 返回：正文字返回正变量号，负文字返回负变量号，无效文字返回 0。
#### `Literal::operator`（方法）

```cpp
bool operator==(const Literal& other) const noexcept
```

判断两个文字是否相同，即同变量同符号。

- 参数 `other`：参与比较的另一个文字。
- 返回：文字码相等时返回 true。
#### `Literal::operator`（方法）

```cpp
bool operator!=(const Literal& other) const noexcept
```

判断两个文字是否不同。

- 参数 `other`：参与比较的另一个文字。
- 返回：文字码不等时返回 true。
#### `Literal::operator`（方法）

```cpp
bool operator<(const Literal& other) const noexcept
```

按文字码排序，便于对文字数组做排序与去重。

- 参数 `other`：参与比较的另一个文字。
- 返回：本文字码更小时返回 true。
#### `Clause`（类型）

```cpp
class Clause final {
```

一个析取子句：文字序列，内联容量 8，超出后回退到堆。

- 说明：子句不化简：重复文字照原样保存，互补对（恒真子句）也不删除，以便原样回写。
#### `Clause::Storage`（别名）

```cpp
using Storage = SmallVector<Literal, 8>
```

子句的底层存储类型，内联 8 个文字。

#### `Clause::Clause`（方法）

```cpp
Clause() noexcept
```

构造空子句；空子句在任何赋值下都为假。

#### `Clause::Push`（方法）

```cpp
void Push(Literal literal)
```

在末尾追加一个文字。

- 参数 `literal`：待追加的文字，允许重复或与已有文字互补。
#### `Clause::Reserve`（方法）

```cpp
void Reserve(SizeType capacity)
```

预留文字容量，避免逐条追加时反复扩容。

- 参数 `capacity`：期望容纳的文字个数。
#### `Clause::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有文字，保留已分配容量。

#### `Clause::Count`（方法）

```cpp
SizeType Count() const noexcept
```

读取文字个数。

- 返回：子句长度；空子句返回 0。
#### `Clause::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断是否为空子句。

- 返回：不含任何文字时返回 true。
#### `Clause::IsUnit`（方法）

```cpp
bool IsUnit() const noexcept
```

判断是否为单元子句。

- 返回：恰好含一个文字时返回 true。
#### `Clause::IsBinary`（方法）

```cpp
bool IsBinary() const noexcept
```

判断是否为二元子句。

- 返回：恰好含两个文字时返回 true。
#### `Clause::operator`（方法）

```cpp
const Literal& operator[](SizeType index) const noexcept
```

按下标读取文字，不做越界检查。

- 参数 `index`：0 基下标，必须小于 Count。
- 返回：该位置文字的只读引用。
#### `Clause::Literals`（方法）

```cpp
const Storage& Literals() const noexcept
```

只读访问底层文字序列。

- 返回：文字序列的常引用，生命周期与本子句相同。
#### `Clause::Contains`（方法）

```cpp
bool Contains(Literal literal) const noexcept
```

判断子句是否包含某个文字。

- 参数 `literal`：待查找的文字。
- 返回：找到完全相同的文字时返回 true。
#### `Clause::IsTautology`（方法）

```cpp
bool IsTautology() const noexcept
```

判断子句是否为恒真子句。

- 返回：同时含有某变量及其否定时返回 true。
- 说明：对每个文字查找其否定，长度 k 时最坏 O(k 平方)。
#### `Clause::IsSatisfiedBy`（方法）

```cpp
bool IsSatisfiedBy(const List<bool>& assignment) const noexcept
```

在完整赋值下求值。

- 参数 `assignment`：按变量下标索引的赋值表；越界变量按 false 处理。
- 返回：任一文字为真时返回 true；空子句返回 false。
#### `CnfFormula`（类型）

```cpp
class CnfFormula final {
```

合取范式：子句列表加上变量计数，变量下标从 0 开始连续编号。

- 说明：AddClause 自动把变量计数抬到"最大引用变量加一"，因此可以只用它逐条喂公式；AddVariable 用于声明未被任何子句引用的变量（DIMACS 头的变量数由此保留）。容器不做化简。
#### `CnfFormula::CnfFormula`（方法）

```cpp
CnfFormula() noexcept
```

构造空公式：0 个变量、0 个子句。

#### `CnfFormula::AddVariable`（方法）

```cpp
Int32 AddVariable() noexcept
```

声明一个新变量。

- 返回：新变量下标，等于调用前的 VariableCount。
#### `CnfFormula::AddVariables`（方法）

```cpp
void AddVariables(SizeType count) noexcept
```

批量声明变量。

- 参数 `count`：追加的变量个数，0 表示不做事。
#### `CnfFormula::AddClause`（方法）

```cpp
void AddClause(const Clause& clause)
```

追加一个子句，并自动抬高变量计数。

- 参数 `clause`：待复制的子句，允许为空子句或恒真子句。
#### `CnfFormula::AddClause`（方法）

```cpp
void AddClause(std::initializer_list<Literal> literals)
```

用花括号列表追加一个子句，便于在代码里书写小公式。

- 参数 `literals`：文字初值列表；空列表表示加入一个空子句。
#### `CnfFormula::AddClause`（方法）

```cpp
void AddClause(const List<Literal>& literals)
```

用文字列表追加一个子句。

- 参数 `literals`：文字列表；空列表表示加入一个空子句。
#### `CnfFormula::VariableCount`（方法）

```cpp
SizeType VariableCount() const noexcept
```

变量个数。

- 返回：已声明或被引用的最大变量下标加一。
#### `CnfFormula::ClauseCount`（方法）

```cpp
SizeType ClauseCount() const noexcept
```

子句个数。

- 返回：子句条数，含空子句与恒真子句。
#### `CnfFormula::LiteralCount`（方法）

```cpp
SizeType LiteralCount() const noexcept
```

文字总数。

- 返回：所有子句长度之和。
#### `CnfFormula::Clauses`（方法）

```cpp
const List<Clause>& Clauses() const noexcept
```

只读访问全部子句。

- 返回：子句列表的常引用，可按下标遍历。
#### `CnfFormula::GetClause`（方法）

```cpp
const Clause& GetClause(SizeType index) const noexcept
```

按下标读取子句，不做越界检查。

- 参数 `index`：0 基子句下标，必须小于 ClauseCount。
- 返回：该子句的只读引用。
#### `CnfFormula::EmptyClauseCount`（方法）

```cpp
SizeType EmptyClauseCount() const noexcept
```

统计空子句条数。

- 返回：长度为 0 的子句条数。
#### `CnfFormula::UnitClauseCount`（方法）

```cpp
SizeType UnitClauseCount() const noexcept
```

统计单元子句条数。

- 返回：长度为 1 的子句条数。
#### `CnfFormula::HasEmptyClause`（方法）

```cpp
bool HasEmptyClause() const noexcept
```

判断是否存在空子句。

- 返回：任一条子句长度为 0 时返回 true，此时公式必然不可满足。
#### `CnfFormula::IsTriviallyUnsat`（方法）

```cpp
bool IsTriviallyUnsat() const noexcept
```

廉价地判断公式是否显式不可满足。

- 返回：存在空子句，或同一变量同时被正、负单元子句断言时返回 true。
- 说明：返回 false 不代表公式可满足，只说明没有发现平凡矛盾。
#### `CnfFormula::Evaluate`（方法）

```cpp
bool Evaluate(const List<bool>& assignment) const noexcept
```

在完整赋值下求值。

- 参数 `assignment`：按变量下标索引的赋值表；越界变量按 false 处理。
- 返回：所有子句都被满足时返回 true；含空子句时恒为 false。
#### `CnfFormula::Clear`（方法）

```cpp
void Clear() noexcept
```

清空子句并重置变量计数。

#### `CnfFormula::ToDimacsString`（方法）

```cpp
String ToDimacsString() const
```

导出 DIMACS 文本。

- 返回：以注释行与 p cnf 头开始的多行文本，每条子句以 0 结尾。
#### `CnfFormula::FromDimacs`（方法）

```cpp
static bool FromDimacs(StringView text, CnfFormula& formula)
```

解析 DIMACS 文本并覆盖目标公式。

- 参数 `text`：DIMACS 文本，可含注释行与 p cnf 头，子句以 0 结束。
- 参数 `formula`：输出参数；解析前清空，失败时保留已解析的前缀部分。
- 返回：语法正确时返回 true；出现非法字符、变量号越界或子句未闭合时返回 false。
- 说明：头部的子句数只当注释接受，实际子句数以解析结果为准；头部的变量数会被保留。
#### `SatRestartPolicy`（类型）

```cpp
enum class SatRestartPolicy : Int32 {
```

重启策略。

#### `None`（枚举值）

```cpp
None = 0
```

不重启，只适合很小的实例。

#### `Luby`（枚举值）

```cpp
Luby = 1
```

Luby 序列 1,1,2,1,1,2,4… 乘以单位长度，对未知难度分布最稳健。

#### `Geometric`（枚举值）

```cpp
Geometric = 2
```

几何增长 base、base 乘 factor、base 乘 factor 的平方…，适合冲突数很大的证明。

#### `SatSolverOptions`（类型）

```cpp
struct SatSolverOptions {
```

DPLL 与 CDCL 共用的可调参数；非法取值会被夹到最近的合法值。

#### `SatSolverOptions::VariableDecay`（字段）

```cpp
Float64 VariableDecay = 0.95
```

VSIDS 变量活跃度衰减系数，取值在 0 与 1 之间；每次冲突后增量除以它。

#### `SatSolverOptions::PhaseSaving`（字段）

```cpp
bool PhaseSaving = true
```

是否启用相位保存；关闭后每个决策都默认取负相位。

#### `SatSolverOptions::RestartPolicy`（字段）

```cpp
SatRestartPolicy RestartPolicy = SatRestartPolicy::Luby
```

重启策略；DPLL 不使用该字段。

#### `SatSolverOptions::LubyUnit`（字段）

```cpp
Int64 LubyUnit = 512
```

Luby 序列的时间单位，即每个单位允许的冲突数。

#### `SatSolverOptions::GeometricBase`（字段）

```cpp
Int64 GeometricBase = 100
```

几何重启的首个间隔，单位是冲突数。

#### `SatSolverOptions::GeometricFactor`（字段）

```cpp
Float64 GeometricFactor = 1.5
```

几何重启的增长因子；不大于 1 时按 1.5 处理。

#### `SatSolverOptions::ReduceDbFirst`（字段）

```cpp
Int64 ReduceDbFirst = 800
```

首次触发学习子句库缩减的规模阈值，最小按 100 处理。

#### `SatSolverOptions::ReduceDbGrowth`（字段）

```cpp
Float64 ReduceDbGrowth = 1.1
```

每次缩减后阈值乘以该因子；不大于 1 时按 1.1 处理。

#### `SatSolverOptions::ReduceDbKeepRatio`（字段）

```cpp
Float64 ReduceDbKeepRatio = 0.5
```

缩减时非 glue 子句的保留比例，取值在 0 与 1 之间，越界按 0.5 处理。

#### `SatSolverOptions::ConflictBudget`（字段）

```cpp
UInt64 ConflictBudget
```

冲突预算；超限即返回未知。0 表示不限制。

#### `SatSolverOptions::PropagationBudget`（字段）

```cpp
UInt64 PropagationBudget
```

传播预算，按被检查的文字数计；超限即返回未知。0 表示不限制。

#### `SatResult`（类型）

```cpp
struct SatResult {
```

一次求解的结论以及本次调用的工作量统计。

#### `SatResult::IsSatisfiable`（字段）

```cpp
bool IsSatisfiable = false
```

是否找到了满足赋值；为真时 Assignment 有效。

#### `SatResult::ProvedUnsat`（字段）

```cpp
bool ProvedUnsat = false
```

是否已证明不可满足；需结合 UnderAssumptions 理解其含义。

#### `SatResult::UnderAssumptions`（字段）

```cpp
bool UnderAssumptions = false
```

结论是否用到了假设集；为真时 UNSAT 只表示公式加假设不可满足。

#### `SatResult::Assignment`（字段）

```cpp
List<bool> Assignment
```

满足赋值，按变量下标索引，长度等于公式的变量个数。

#### `SatResult::Decisions`（字段）

```cpp
UInt64 Decisions
```

本次调用新增的决策数。

#### `SatResult::Propagations`（字段）

```cpp
UInt64 Propagations
```

本次调用新增的传播次数，即被检查过的文字个数。

#### `SatResult::Conflicts`（字段）

```cpp
UInt64 Conflicts
```

本次调用新增的冲突数。

#### `SatResult::Restarts`（字段）

```cpp
UInt64 Restarts
```

本次调用新增的重启次数；DPLL 恒为 0。

#### `SatResult::LearntClauses`（字段）

```cpp
UInt64 LearntClauses
```

本次调用新增的学习子句条数；DPLL 恒为 0。

#### `SatResult::Reductions`（字段）

```cpp
UInt64 Reductions
```

本次调用新增的学习子句库缩减次数。

#### `SatResult::Seconds`（字段）

```cpp
Float64 Seconds = 0.0
```

本次调用的实际耗时，单位秒。

#### `SatResult::IsDecided`（方法）

```cpp
bool IsDecided() const noexcept
```

判断是否已有确定结论。

- 返回：已判定可满足或不可满足时返回 true。
#### `SatResult::IsUnknown`（方法）

```cpp
bool IsUnknown() const noexcept
```

判断是否因预算耗尽而放弃。

- 返回：既无模型也未证明不可满足时返回 true。
#### `SatStatistics`（类型）

```cpp
struct SatStatistics {
```

求解器对象整个生命周期内的累计统计量快照。

#### `SatStatistics::Decisions`（字段）

```cpp
UInt64 Decisions
```

累计决策数。

#### `SatStatistics::Propagations`（字段）

```cpp
UInt64 Propagations
```

累计传播次数。

#### `SatStatistics::Conflicts`（字段）

```cpp
UInt64 Conflicts
```

累计冲突数。

#### `SatStatistics::Restarts`（字段）

```cpp
UInt64 Restarts
```

累计重启次数。

#### `SatStatistics::LearntClauses`（字段）

```cpp
UInt64 LearntClauses
```

学习子句库当前条数。

#### `SatStatistics::Reductions`（字段）

```cpp
UInt64 Reductions
```

累计缩减次数。

#### `SatStatistics::LastSolveSeconds`（字段）

```cpp
Float64 LastSolveSeconds = 0.0
```

最近一次求解的耗时，单位秒。

#### `ValueUnassigned`（字段）

```cpp
inline constexpr Int8 ValueUnassigned = -1
```

三值赋值中的"未赋值"。

#### `ValueFalse`（字段）

```cpp
inline constexpr Int8 ValueFalse
```

三值赋值中的"假"。

#### `ValueTrue`（字段）

```cpp
inline constexpr Int8 ValueTrue = 1
```

三值赋值中的"真"。

#### `ClauseRef`（别名）

```cpp
using ClauseRef = Int32
```

子句句柄，指向展平数组里的长度槽。

#### `NoClause`（字段）

```cpp
inline constexpr ClauseRef NoClause = -1
```

无效句柄；原因字段为它表示决策或公理赋值。

#### `SatKernel`（类型）

```cpp
class SatKernel final {
```

DPLL 与 CDCL 共用的传播内核：展平子句库、双观察文字、VSIDS 活跃度堆与冲突分析。

- 说明：子句在 arena_ 里展平为 [长度][LBD][文字…]，句柄就是长度槽的下标；watches_[p] 存放 "当 p 为真时需要检查"的子句。删除子句只把长度槽改成 -1，随后过滤观察表，并在废弃空间 过半时整体搬迁压缩。内核不含控制流：搜索循环与回溯策略由上层求解器决定。
#### `SatKernel::Watcher`（类型）

```cpp
struct Watcher {
```

观察表项：子句句柄加上另一侧观察文字，用于提前判定子句已满足。

#### `SatKernel::Watcher::Ref`（字段）

```cpp
ClauseRef Ref = NoClause
```

子句句柄。

#### `SatKernel::Watcher::Blocker`（字段）

```cpp
Int32 Blocker
```

另一侧被观察的文字码。

#### `SatKernel::OrderEntry`（类型）

```cpp
struct OrderEntry {
```

活跃度堆条目；同一变量可能有多条，取活跃度最大的那条。

#### `SatKernel::OrderEntry::Activity`（字段）

```cpp
Float64 Activity = 0.0
```

记录该条时的活跃度。

#### `SatKernel::OrderEntry::Variable`（字段）

```cpp
Int32 Variable = -1
```

变量下标。

#### `SatKernel::OrderLess`（类型）

```cpp
struct OrderLess {
```

让优先队列按活跃度取最大的比较器。

#### `SatKernel::OrderLess::operator`（方法）

```cpp
bool operator()(const OrderEntry& left, const OrderEntry& right) const noexcept
```

比较两个条目的活跃度。

- 参数 `left`：左条目。
- 参数 `right`：右条目。
- 返回：left 的活跃度严格更小时返回 true。
#### `SatKernel::LearntEntry`（类型）

```cpp
struct LearntEntry {
```

学习子句表项。

#### `SatKernel::LearntEntry::Ref`（字段）

```cpp
ClauseRef Ref = NoClause
```

子句句柄。

#### `SatKernel::LearntEntry::Lbd`（字段）

```cpp
Int32 Lbd
```

子句的 LBD，即覆盖的不同决策层数。

#### `SatKernel::Reset`（方法）

```cpp
void Reset(const SatSolverOptions& options)
```

重置为空内核并应用选项。

- 参数 `options`：求解选项。
#### `SatKernel::EnsureVars`（方法）

```cpp
void EnsureVars(SizeType variableCount)
```

把变量个数至少扩大到给定值，新增变量初始未赋值且活跃度为 0。

- 参数 `variableCount`：需要的变量个数。
#### `SatKernel::VariableCount`（方法）

```cpp
SizeType VariableCount() const noexcept
```

变量个数。

- 返回：已分配的变量数。
#### `SatKernel::LearntClauseCount`（方法）

```cpp
SizeType LearntClauseCount() const noexcept
```

学习子句条数。

- 返回：学习库当前条数。
#### `SatKernel::IsTriviallyUnsat`（方法）

```cpp
bool IsTriviallyUnsat() const noexcept
```

是否已在装载阶段发现不可满足。

- 返回：出现过空子句或矛盾单元子句时返回 true。
#### `SatKernel::TotalDecisions`（方法）

```cpp
UInt64 TotalDecisions() const noexcept
```

累计决策数。

- 返回：内核生命周期内的决策总数。
#### `SatKernel::TotalPropagations`（方法）

```cpp
UInt64 TotalPropagations() const noexcept
```

累计传播次数。

- 返回：被检查过的文字总数。
#### `SatKernel::TotalConflicts`（方法）

```cpp
UInt64 TotalConflicts() const noexcept
```

累计冲突数。

- 返回：内核生命周期内的冲突总数。
#### `SatKernel::DecisionLevel`（方法）

```cpp
Int32 DecisionLevel() const noexcept
```

当前决策层数。

- 返回：决策层数，第 0 层是不依赖任何决策的传播结果。
#### `SatKernel::NoteDecision`（方法）

```cpp
void NoteDecision() noexcept
```

记录一次决策。

#### `SatKernel::NoteConflict`（方法）

```cpp
void NoteConflict() noexcept
```

记录一次冲突并衰减变量活跃度增量。

#### `SatKernel::NewDecisionLevel`（方法）

```cpp
void NewDecisionLevel()
```

开一个新的决策层。

#### `SatKernel::DecisionCodeOfLevel`（方法）

```cpp
Int32 DecisionCodeOfLevel(Int32 level) const noexcept
```

取某层（1 基）的决策文字码。

- 参数 `level`：层号，范围是 1 到当前层数。
- 返回：该层第一个被赋真的文字码。
#### `SatKernel::ValueOfCode`（方法）

```cpp
Int8 ValueOfCode(Int32 code) const noexcept
```

按文字码求三值。

- 参数 `code`：文字码；负值视为未赋值。
- 返回：真返回 1、假返回 0、未赋值返回 -1。
#### `SatKernel::Enqueue`（方法）

```cpp
bool Enqueue(Literal literal, ClauseRef reason)
```

把某个文字赋真并入栈。

- 参数 `literal`：待赋真的文字。
- 参数 `reason`：原因子句句柄；决策与公理传 NoClause。
- 返回：赋值后一致返回 true；与现有赋值冲突返回 false。
#### `SatKernel::EnqueueCode`（方法）

```cpp
bool EnqueueCode(Int32 code, ClauseRef reason)
```

按文字码赋真并入栈。

- 参数 `code`：文字码。
- 参数 `reason`：原因子句句柄，无原因时传 NoClause。
- 返回：赋值后一致返回 true；与现有赋值冲突返回 false。
#### `SatKernel::CancelUntil`（方法）

```cpp
void CancelUntil(Int32 level)
```

回退到指定决策层，撤销其上的全部赋值并恢复相位。

- 参数 `level`：目标层数，0 表示只保留第 0 层的推论。
#### `SatKernel::AddProblemClause`（方法）

```cpp
bool AddProblemClause(const Clause& clause)
```

加入一条问题子句。

- 参数 `clause`：待加入的子句；重复文字去重、恒真子句丢弃、单元子句直接入栈。
- 返回：加入后仍有可能可满足时返回 true。
#### `SatKernel::Propagate`（方法）

```cpp
ClauseRef Propagate()
```

从传播队列头部做单元传播直到不动点。

- 返回：冲突子句句柄；没有冲突时返回 NoClause。
#### `SatKernel::PickBranchLiteral`（方法）

```cpp
bool PickBranchLiteral(Int32& code)
```

取活跃度最高的未赋值变量作为决策文字。

- 参数 `code`：输出参数：决策文字码，符号来自相位保存。
- 返回：还有未赋值变量时返回 true；全部已赋值返回 false。
#### `SatKernel::Analyze`（方法）

```cpp
void Analyze(ClauseRef conflict, std::vector<Int32>& learnt, Int32& backjumpLevel, Int32& lbd)
```

first-UIP 冲突分析，附带一层自包含极小化。

- 参数 `conflict`：冲突子句句柄。
- 参数 `learnt`：输出参数：学习子句文字码，第 0 项为断言文字。
- 参数 `backjumpLevel`：输出参数：应回跳到的决策层。
- 参数 `lbd`：输出参数：学习子句的 LBD。
- 说明：极小化只做一层检查：若某学习文字的其余原因文字都已出现在学习子句中，该文字可删除。 这比 MiniSat 的递归极小化弱，但绝对安全且开销恒定。
#### `SatKernel::AddLearntClause`（方法）

```cpp
ClauseRef AddLearntClause(const std::vector<Int32>& literals, Int32 lbd)
```

把学习子句写入子句库并挂上观察表。

- 参数 `literals`：学习子句文字码，第 0 项必须是断言文字。
- 参数 `lbd`：该子句的 LBD，用于后续缩减。
- 返回：新子句句柄，可直接用作断言文字的原因子句。
#### `SatKernel::ReduceDb`（方法）

```cpp
SizeType ReduceDb(Float64 keepRatio)
```

按 LBD 缩减学习子句库。

- 参数 `keepRatio`：非 glue 子句的保留比例，0.5 表示删掉一半候选。
- 返回：本次删除的子句条数。
- 说明：LBD 不大于 2 的 glue 子句、二元子句以及仍被当作原因使用的锁定子句永不删除； 其余按 LBD 降序与长度降序淘汰，删除后过滤观察表，废弃空间过半时整体搬迁压缩。
#### `SatKernel::Model`（方法）

```cpp
List<bool> Model() const
```

导出当前赋值。

- 返回：按变量下标索引的布尔列表；未赋值变量记为 false。
#### `DpllSolver`（类型）

```cpp
class DpllSolver final {
```

DPLL 求解器：双观察文字传播、VSIDS 变量活跃度、相位保存、严格时序回溯。

- 说明：决策栈每层记录一个（变量, 已试极性）对：先试一个极性，失败后试另一个，两个极性都失败 才弹出该层。因此这是完备的字典序树搜索，但没有任何学习与重启，在鸽巢类实例上会指数 爆炸；保留它作为对照实现，用来说明 CDCL 的收益。
#### `DpllSolver::DpllSolver`（方法）

```cpp
DpllSolver()
```

构造求解器并采用默认选项。

#### `DpllSolver::DpllSolver`（方法）

```cpp
explicit DpllSolver(const SatSolverOptions& options) : options_(options)
```

构造求解器并采用给定选项。

- 参数 `options`：求解选项。
#### `DpllSolver::SetOptions`（方法）

```cpp
void SetOptions(const SatSolverOptions& options) noexcept
```

替换求解选项。

- 参数 `options`：新的选项，仅影响后续求解。
#### `DpllSolver::Options`（方法）

```cpp
const SatSolverOptions& Options() const noexcept
```

读取当前求解选项。

- 返回：选项的常引用。
#### `DpllSolver::Load`（方法）

```cpp
void Load(const CnfFormula& formula)
```

加载整条公式，替换此前的全部内容。

- 参数 `formula`：待求解的公式；不做化简，原样读入。
#### `DpllSolver::AddClause`（方法）

```cpp
bool AddClause(const Clause& clause)
```

追加一条子句，保留此前的活跃度与相位。

- 参数 `clause`：待追加的子句。
- 返回：该子句被接受时返回 true；空子句或矛盾单元子句返回 false。
#### `DpllSolver::Assume`（方法）

```cpp
void Assume(Literal literal)
```

为下一次求解加入一条临时假设。

- 参数 `literal`：被假定为真的文字。
- 说明：假设只作用于紧接着的那一次 Solve，求解结束后自动清空。
#### `DpllSolver::ClearAssumptions`（方法）

```cpp
void ClearAssumptions()
```

清空假设集。

#### `DpllSolver::Assumptions`（方法）

```cpp
const List<Literal>& Assumptions() const noexcept
```

读取当前假设集。

- 返回：假设文字的常引用列表。
#### `DpllSolver::VariableCount`（方法）

```cpp
SizeType VariableCount() const noexcept
```

变量个数。

- 返回：已装载公式的变量个数，含未被引用的变量。
#### `DpllSolver::Statistics`（方法）

```cpp
SatStatistics Statistics() const
```

求解器累计统计量。

- 返回：决策、传播、冲突等累计计数快照。
#### `DpllSolver::Solve`（方法）

```cpp
SatResult Solve()
```

执行一次求解。

- 返回：结论与本次调用的工作量统计。
- 说明：每次调用都从第 0 层重新开始，但活跃度与相位从上次延续。
#### `CdclSolver`（类型）

```cpp
class CdclSolver final {
```

CDCL 求解器：first-UIP 冲突分析、非时序回跳、子句学习、重启与按 LBD 的学习库缩减。

- 说明：这是本文件的主要实现，能证明鸽巢 PHP(9,8) 不可满足。要点：变量活跃度采用 VSIDS 风格， 冲突分析时提高且增量按 VariableDecay 指数增长；相位保存让回溯后的决策沿上次符号； 重启按 Luby 或几何策略并保留学习库；学习库按 LBD 淘汰，glue 子句与锁定子句永不删除。 增量口径：AddClause 与 Assume 都不清空学习库，只有 Load 重置。
#### `CdclSolver::CdclSolver`（方法）

```cpp
CdclSolver()
```

构造求解器并采用默认选项。

#### `CdclSolver::CdclSolver`（方法）

```cpp
explicit CdclSolver(const SatSolverOptions& options) : options_(options)
```

构造求解器并采用给定选项。

- 参数 `options`：求解选项。
#### `CdclSolver::SetOptions`（方法）

```cpp
void SetOptions(const SatSolverOptions& options) noexcept
```

替换求解选项。

- 参数 `options`：新的选项，只影响后续求解。
#### `CdclSolver::Options`（方法）

```cpp
const SatSolverOptions& Options() const noexcept
```

读取当前求解选项。

- 返回：选项的常引用。
#### `CdclSolver::Load`（方法）

```cpp
void Load(const CnfFormula& formula)
```

加载整条公式，替换此前的全部内容。

- 参数 `formula`：待求解的公式。
- 说明：重置学习库、活跃度、计数器与假设集。
#### `CdclSolver::AddClause`（方法）

```cpp
bool AddClause(const Clause& clause)
```

追加一条子句，保留学习库与活跃度。

- 参数 `clause`：待追加的子句。
- 返回：该子句被接受时返回 true；空子句或矛盾单元子句返回 false。
#### `CdclSolver::Assume`（方法）

```cpp
void Assume(Literal literal)
```

为下一次求解加入一条临时假设。

- 参数 `literal`：被假定为真的文字。
- 说明：假设作用于紧接着的那一次 Solve，调用结束后自动清空。结论是公式加假设的可满足性； 本实现不提取假设子集，因此 UnderAssumptions 只表示结论用到了假设，不构成极小核。
#### `CdclSolver::ClearAssumptions`（方法）

```cpp
void ClearAssumptions()
```

清空假设集。

#### `CdclSolver::Assumptions`（方法）

```cpp
const List<Literal>& Assumptions() const noexcept
```

读取当前假设集。

- 返回：假设文字的常引用列表。
#### `CdclSolver::VariableCount`（方法）

```cpp
SizeType VariableCount() const noexcept
```

变量个数。

- 返回：已装载公式的变量个数。
#### `CdclSolver::LearntClauseCount`（方法）

```cpp
SizeType LearntClauseCount() const noexcept
```

学习子句库当前条数。

- 返回：尚未被缩减删除的学习子句条数。
#### `CdclSolver::Statistics`（方法）

```cpp
SatStatistics Statistics() const
```

求解器累计统计量。

- 返回：决策、传播、冲突、重启与学习库规模快照。
#### `CdclSolver::Solve`（方法）

```cpp
SatResult Solve()
```

执行一次求解。

- 返回：结论与本次调用的工作量统计。
- 说明：每次调用都从第 0 层重新开始，但保留上一次的学习子句与活跃度， 因此加点后重解是真正增量的，第二次调用通常显著更快。
#### `SolveSat`（方法）

```cpp
inline SatResult SolveSat(const CnfFormula& formula, const SatSolverOptions& options = SatSolverOptions())
```

用 CDCL 求解一条公式。

- 参数 `formula`：待求解的公式。
- 参数 `options`：求解选项。
- 返回：结论与工作量统计。
#### `SolveSatWithAssumptions`（方法）

```cpp
inline SatResult SolveSatWithAssumptions(const CnfFormula& formula, const List<Literal>& assumptions, const SatSolverOptions& options = SatSolverOptions())
```

用 CDCL 求解一条公式，并额外施加一组假设。

- 参数 `formula`：待求解的公式。
- 参数 `assumptions`：一次性假设文字列表。
- 参数 `options`：求解选项。
- 返回：结论与工作量统计；UnderAssumptions 标记结论用到了假设。
#### `ModelCountBruteForce`（方法）

```cpp
inline UInt64 ModelCountBruteForce(const CnfFormula& formula, UInt64 limit = 0)
```

穷举计数一条公式的模型个数，仅用于小规模标准答案比对。

- 参数 `formula`：待计数的公式。
- 参数 `limit`：计数上限，达到即提前停止；0 表示不限制。
- 返回：模型个数；被 limit 截断时等于该上限。
- 说明：复杂度是 2 的变量数次方乘以子句数，变量数超过 24 就应改用真正的模型计数器； 变量数超过 30 或公式含空子句时直接返回 0，不做枚举。
#### `IsTautology`（方法）

```cpp
inline bool IsTautology(const CnfFormula& formula)
```

判断一条公式是否为恒真式，即对所有赋值都为真。

- 参数 `formula`：待判定的公式。
- 返回：恒真时返回 true；不含任何子句的空公式也返回 true。
- 说明：合取式恒真当且仅当每个合取子句都恒真，而子句恒真当且仅当它同时含有某变量及其否定， 因此逐条检查互补文字既精确又不需要调用求解器。
#### `Implies`（方法）

```cpp
inline bool Implies(const CnfFormula& premise, const CnfFormula& conclusion)
```

判断公式 a 是否蕴含公式 b，即 a 为真时 b 必为真。

- 参数 `premise`：前提公式 a。
- 参数 `conclusion`：结论公式 b。
- 返回：a 蕴含 b 时返回 true。
- 说明：a 蕴含 b 等价于对 b 的每条子句 C 都有「a 且 C 的全部文字取反」不可满足， 因此逐条子句做一次单元取反求解即可，比整体取范式更省事也更容易保证正确。 变量空间按两式较大者对齐，未引用的高位变量保持自由。
#### `MakePigeonholeFormula`（方法）

```cpp
inline CnfFormula MakePigeonholeFormula(SizeType pigeons, SizeType holes)
```

构造鸽巢原理实例 PHP(pigeons, holes)：把 pigeons 只鸽子塞进 holes 个洞。

- 参数 `pigeons`：鸽子数。
- 参数 `holes`：洞数。
- 返回：CNF 公式；变量（鸽, 洞）按 pigeon 乘 holes 加 hole 编号。
- 说明：卫星式编码：每只鸽子至少占一个洞，且任意两只鸽子不能共享同一个洞。 鸽子数大于洞数时不可满足，相等时可满足。
## ASL/Mathematics/ScalarTraits.h

#### `ScalarTraits`（类型）

```cpp
struct ScalarTraits {
```

标量能力与构造工具。主模板覆盖内置算术类型； 大数、有理数与定点类型通过特化接入。

- 类型参数 `T`：标量类型。
#### `ScalarTraits::IsNumeric`（字段）

```cpp
static constexpr bool IsNumeric = std::is_arithmetic_v<T>
```

是否为可参与数值算法的标量。

#### `ScalarTraits::IsExact`（字段）

```cpp
static constexpr bool IsExact = std::is_integral_v<T>
```

是否为精确（无舍入）类型；整数为真，浮点为假。

#### `ScalarTraits::IsFloatingScalar`（字段）

```cpp
static constexpr bool IsFloatingScalar = std::is_floating_point_v<T>
```

是否具备浮点语义（有开方与无穷）。

#### `ScalarTraits::SupportsDivision`（字段）

```cpp
static constexpr bool SupportsDivision = std::is_floating_point_v<T>
```

除法是否封闭在本类型内。

#### `ScalarTraits::HasInfinity`（字段）

```cpp
static constexpr bool HasInfinity = true
```

是否存在可表示的"不可达"哨兵：浮点为 +∞，整数退化为 numeric_limits::max()（因此整数权重的最短路可用 max 表示不可达）。

#### `ScalarTraits::HasExactSqrt`（字段）

```cpp
static constexpr bool HasExactSqrt = std::is_floating_point_v<T>
```

是否有专门实现的平方根（否则经 double 中转）。

#### `ScalarTraits::Zero`（方法）

```cpp
static constexpr T Zero() noexcept
```

加法单位元。

- 返回：零。
#### `ScalarTraits::One`（方法）

```cpp
static constexpr T One() noexcept
```

乘法单位元。

- 返回：一。
#### `ScalarTraits::FromInt`（方法）

```cpp
static constexpr T FromInt(Int64 value) noexcept
```

由 64 位有符号整数构造。

- 参数 `value`：源值。
- 返回：同类型标量。
#### `ScalarTraits::FromSize`（方法）

```cpp
static constexpr T FromSize(SizeType value) noexcept
```

由无符号大小构造（用于把元素个数转成标量）。

- 参数 `value`：源值。
- 返回：同类型标量。
#### `ScalarTraits::FromDouble`（方法）

```cpp
static T FromDouble(double value) noexcept
```

由 double 构造（可能有损）。

- 参数 `value`：源值。
- 返回：同类型标量。
#### `ScalarTraits::ToDouble`（方法）

```cpp
static double ToDouble(const T& value) noexcept
```

转换为 double（可能有损）。

- 参数 `value`：源标量。
- 返回：近似 double 值。
#### `ScalarTraits::Abs`（方法）

```cpp
static T Abs(const T& value) noexcept
```

绝对值。

- 参数 `value`：源标量。
- 返回：绝对值。
#### `ScalarTraits::Sqrt`（方法）

```cpp
static T Sqrt(const T& value)
```

平方根；整数类型会截断。

- 参数 `value`：非负标量。
- 返回：平方根。
#### `ScalarTraits::Epsilon`（方法）

```cpp
static constexpr T Epsilon() noexcept
```

机器精度（整数类型为零）。

- 返回：可用于容差计算的极小值。
#### `ScalarTraits::Infinity`（方法）

```cpp
static constexpr T Infinity() noexcept
```

不可达哨兵：浮点为 +∞，整数为类型最大值。

- 返回：哨兵值。
#### `ScalarTraits::IsZero`（方法）

```cpp
static constexpr bool IsZero(const T& value) noexcept
```

是否为零。

- 参数 `value`：源标量。
- 返回：为零返回 true。
#### `ScalarTraits`（类型）

```cpp
struct ScalarTraits<BigInt> {
```

类型 `ScalarTraits`：职责与用法见下列公开成员。

#### `ScalarTraits::IsNumeric`（字段）

```cpp
static constexpr bool IsNumeric = true
```

是否为可参与数值算法的标量。

#### `ScalarTraits::IsExact`（字段）

```cpp
static constexpr bool IsExact = true
```

是否为精确类型。

#### `ScalarTraits::IsFloatingScalar`（字段）

```cpp
static constexpr bool IsFloatingScalar = false
```

是否具备浮点语义。

#### `ScalarTraits::SupportsDivision`（字段）

```cpp
static constexpr bool SupportsDivision = false
```

除法是否封闭（BigInt 整除截断，故为假）。

#### `ScalarTraits::HasInfinity`（字段）

```cpp
static constexpr bool HasInfinity = false
```

是否存在可表示的无穷大。

#### `ScalarTraits::HasExactSqrt`（字段）

```cpp
static constexpr bool HasExactSqrt = true
```

是否有专门实现的平方根（整数牛顿迭代）。

#### `ScalarTraits::Zero`（方法）

```cpp
static BigInt Zero()
```

零。

- 返回：BigInt(0)。
#### `ScalarTraits::One`（方法）

```cpp
static BigInt One()
```

一。

- 返回：BigInt(1)。
#### `ScalarTraits::FromInt`（方法）

```cpp
static BigInt FromInt(Int64 value)
```

由 64 位整数构造。

- 参数 `value`：源值。
- 返回：大整数。
#### `ScalarTraits::FromSize`（方法）

```cpp
static BigInt FromSize(SizeType value)
```

由无符号大小构造。

- 参数 `value`：源值。
- 返回：大整数。
#### `ScalarTraits::FromDouble`（方法）

```cpp
static BigInt FromDouble(double value)
```

由 double 构造（截断取整）。

- 参数 `value`：源值。
- 返回：大整数。
#### `ScalarTraits::ToDouble`（方法）

```cpp
static double ToDouble(const BigInt& value)
```

转换为 double（超出 64 位时经十进制串中转）。

- 参数 `value`：源值。
- 返回：近似 double 值。
#### `ScalarTraits::Abs`（方法）

```cpp
static BigInt Abs(const BigInt& value)
```

绝对值。

- 参数 `value`：源值。
- 返回：绝对值。
#### `ScalarTraits::Sqrt`（方法）

```cpp
static BigInt Sqrt(const BigInt& value)
```

整数平方根（牛顿迭代，向下取整）。

- 参数 `value`：非负整数。
- 返回：floor(sqrt(value))。
#### `ScalarTraits::Epsilon`（方法）

```cpp
static BigInt Epsilon()
```

机器精度（整数为零）。

- 返回：BigInt(0)。
#### `ScalarTraits::Infinity`（方法）

```cpp
static BigInt Infinity()
```

无穷大（不可表示，返回零占位）。

- 返回：BigInt(0)。
#### `ScalarTraits::IsZero`（方法）

```cpp
static bool IsZero(const BigInt& value)
```

是否为零。

- 参数 `value`：源值。
- 返回：为零返回 true。
#### `ScalarTraits`（类型）

```cpp
struct ScalarTraits<BigFloat> {
```

类型 `ScalarTraits`：职责与用法见下列公开成员。

#### `ScalarTraits::IsNumeric`（字段）

```cpp
static constexpr bool IsNumeric = true
```

是否为可参与数值算法的标量。

#### `ScalarTraits::IsExact`（字段）

```cpp
static constexpr bool IsExact = false
```

是否为精确类型。

#### `ScalarTraits::IsFloatingScalar`（字段）

```cpp
static constexpr bool IsFloatingScalar = false
```

是否具备浮点语义（无无穷，故为假）。

#### `ScalarTraits::SupportsDivision`（字段）

```cpp
static constexpr bool SupportsDivision = true
```

除法是否封闭。

#### `ScalarTraits::HasInfinity`（字段）

```cpp
static constexpr bool HasInfinity = false
```

是否存在可表示的无穷大。

#### `ScalarTraits::HasExactSqrt`（字段）

```cpp
static constexpr bool HasExactSqrt = true
```

是否有专门实现的平方根。

#### `ScalarTraits::Zero`（方法）

```cpp
static BigFloat Zero()
```

零。

- 返回：BigFloat(0)。
#### `ScalarTraits::One`（方法）

```cpp
static BigFloat One()
```

一。

- 返回：BigFloat(1)。
#### `ScalarTraits::FromInt`（方法）

```cpp
static BigFloat FromInt(Int64 value)
```

由 64 位整数构造。

- 参数 `value`：源值。
- 返回：大浮点。
#### `ScalarTraits::FromSize`（方法）

```cpp
static BigFloat FromSize(SizeType value)
```

由无符号大小构造。

- 参数 `value`：源值。
- 返回：大浮点。
#### `ScalarTraits::FromDouble`（方法）

```cpp
static BigFloat FromDouble(double value)
```

由 double 构造（精确表示 53 位尾数）。

- 参数 `value`：源值。
- 返回：大浮点。
#### `ScalarTraits::ToDouble`（方法）

```cpp
static double ToDouble(const BigFloat& value)
```

转换为 double。

- 参数 `value`：源值。
- 返回：近似 double 值。
#### `ScalarTraits::Abs`（方法）

```cpp
static BigFloat Abs(const BigFloat& value)
```

绝对值。

- 参数 `value`：源值。
- 返回：绝对值。
#### `ScalarTraits::Sqrt`（方法）

```cpp
static BigFloat Sqrt(const BigFloat& value)
```

平方根。

- 参数 `value`：非负值。
- 返回：平方根。
#### `ScalarTraits::Epsilon`（方法）

```cpp
static BigFloat Epsilon()
```

精度对应的机器精度（2^-p）。

- 返回：eps。
#### `ScalarTraits::Infinity`（方法）

```cpp
static BigFloat Infinity()
```

无穷大（不可表示，返回零占位）。

- 返回：BigFloat(0)。
#### `ScalarTraits::IsZero`（方法）

```cpp
static bool IsZero(const BigFloat& value)
```

是否为零。

- 参数 `value`：源值。
- 返回：为零返回 true。
#### `ScalarTraits`（类型）

```cpp
struct ScalarTraits<FixedBigInt<Bits>> {
```

类型 `ScalarTraits`：职责与用法见下列公开成员。

#### `ScalarTraits::IsNumeric`（字段）

```cpp
static constexpr bool IsNumeric = true
```

是否为可参与数值算法的标量。

#### `ScalarTraits::IsExact`（字段）

```cpp
static constexpr bool IsExact = true
```

是否为精确类型。

#### `ScalarTraits::IsFloatingScalar`（字段）

```cpp
static constexpr bool IsFloatingScalar = false
```

是否具备浮点语义。

#### `ScalarTraits::SupportsDivision`（字段）

```cpp
static constexpr bool SupportsDivision = false
```

除法是否封闭（回绕整除，故为假）。

#### `ScalarTraits::HasInfinity`（字段）

```cpp
static constexpr bool HasInfinity = false
```

是否存在可表示的无穷大。

#### `ScalarTraits::HasExactSqrt`（字段）

```cpp
static constexpr bool HasExactSqrt = false
```

是否有专门实现的平方根。

#### `ScalarTraits::Zero`（方法）

```cpp
static FixedBigInt<Bits> Zero()
```

零。

- 返回：FixedBigInt(0)。
#### `ScalarTraits::One`（方法）

```cpp
static FixedBigInt<Bits> One()
```

一。

- 返回：FixedBigInt(1)。
#### `ScalarTraits::FromInt`（方法）

```cpp
static FixedBigInt<Bits> FromInt(Int64 value)
```

由 64 位整数构造。

- 参数 `value`：源值。
- 返回：定长大整数。
#### `ScalarTraits::FromSize`（方法）

```cpp
static FixedBigInt<Bits> FromSize(SizeType value)
```

由无符号大小构造。

- 参数 `value`：源值。
- 返回：定长大整数。
#### `ScalarTraits::FromDouble`（方法）

```cpp
static FixedBigInt<Bits> FromDouble(double value)
```

由 double 构造（截断）。

- 参数 `value`：源值。
- 返回：定长大整数。
#### `ScalarTraits::ToDouble`（方法）

```cpp
static double ToDouble(const FixedBigInt<Bits>& value)
```

转换为 double。

- 参数 `value`：源值。
- 返回：近似 double 值。
#### `ScalarTraits::Abs`（方法）

```cpp
static FixedBigInt<Bits> Abs(const FixedBigInt<Bits>& value)
```

绝对值。

- 参数 `value`：源值。
- 返回：绝对值。
#### `ScalarTraits::Sqrt`（方法）

```cpp
static FixedBigInt<Bits> Sqrt(const FixedBigInt<Bits>& value)
```

平方根（经 double 中转）。

- 参数 `value`：非负值。
- 返回：平方根。
#### `ScalarTraits::Epsilon`（方法）

```cpp
static FixedBigInt<Bits> Epsilon()
```

机器精度（整数为零）。

- 返回：FixedBigInt(0)。
#### `ScalarTraits::Infinity`（方法）

```cpp
static FixedBigInt<Bits> Infinity()
```

无穷大（不可表示，返回零占位）。

- 返回：FixedBigInt(0)。
#### `ScalarTraits::IsZero`（方法）

```cpp
static bool IsZero(const FixedBigInt<Bits>& value)
```

是否为零。

- 参数 `value`：源值。
- 返回：为零返回 true。
#### `ScalarTraits`（类型）

```cpp
struct ScalarTraits<FixedBigFloat<Bits>> {
```

类型 `ScalarTraits`：职责与用法见下列公开成员。

#### `ScalarTraits::IsNumeric`（字段）

```cpp
static constexpr bool IsNumeric = true
```

是否为可参与数值算法的标量。

#### `ScalarTraits::IsExact`（字段）

```cpp
static constexpr bool IsExact = false
```

是否为精确类型。

#### `ScalarTraits::IsFloatingScalar`（字段）

```cpp
static constexpr bool IsFloatingScalar = false
```

是否具备浮点语义（无无穷，故为假）。

#### `ScalarTraits::SupportsDivision`（字段）

```cpp
static constexpr bool SupportsDivision = true
```

除法是否封闭。

#### `ScalarTraits::HasInfinity`（字段）

```cpp
static constexpr bool HasInfinity = false
```

是否存在可表示的无穷大。

#### `ScalarTraits::HasExactSqrt`（字段）

```cpp
static constexpr bool HasExactSqrt = true
```

是否有专门实现的平方根。

#### `ScalarTraits::Zero`（方法）

```cpp
static FixedBigFloat<Bits> Zero()
```

零。

- 返回：FixedBigFloat(0)。
#### `ScalarTraits::One`（方法）

```cpp
static FixedBigFloat<Bits> One()
```

一。

- 返回：FixedBigFloat(1)。
#### `ScalarTraits::FromInt`（方法）

```cpp
static FixedBigFloat<Bits> FromInt(Int64 value)
```

由 64 位整数构造。

- 参数 `value`：源值。
- 返回：定长浮点。
#### `ScalarTraits::FromSize`（方法）

```cpp
static FixedBigFloat<Bits> FromSize(SizeType value)
```

由无符号大小构造。

- 参数 `value`：源值。
- 返回：定长浮点。
#### `ScalarTraits::FromDouble`（方法）

```cpp
static FixedBigFloat<Bits> FromDouble(double value)
```

由 double 构造。

- 参数 `value`：源值。
- 返回：定长浮点。
#### `ScalarTraits::ToDouble`（方法）

```cpp
static double ToDouble(const FixedBigFloat<Bits>& value)
```

转换为 double。

- 参数 `value`：源值。
- 返回：近似 double 值。
#### `ScalarTraits::Abs`（方法）

```cpp
static FixedBigFloat<Bits> Abs(const FixedBigFloat<Bits>& value)
```

绝对值。

- 参数 `value`：源值。
- 返回：绝对值。
#### `ScalarTraits::Sqrt`（方法）

```cpp
static FixedBigFloat<Bits> Sqrt(const FixedBigFloat<Bits>& value)
```

平方根。

- 参数 `value`：非负值。
- 返回：平方根。
#### `ScalarTraits::Epsilon`（方法）

```cpp
static FixedBigFloat<Bits> Epsilon()
```

精度对应的机器精度（2^-Bits）。

- 返回：eps。
#### `ScalarTraits::Infinity`（方法）

```cpp
static FixedBigFloat<Bits> Infinity()
```

无穷大（不可表示，返回零占位）。

- 返回：FixedBigFloat(0)。
#### `ScalarTraits::IsZero`（方法）

```cpp
static bool IsZero(const FixedBigFloat<Bits>& value)
```

是否为零。

- 参数 `value`：源值。
- 返回：为零返回 true。
#### `ScalarTraits`（类型）

```cpp
struct ScalarTraits<Rational<T>> {
```

类型 `ScalarTraits`：职责与用法见下列公开成员。

#### `ScalarTraits::IsNumeric`（字段）

```cpp
static constexpr bool IsNumeric = true
```

是否为可参与数值算法的标量。

#### `ScalarTraits::IsExact`（字段）

```cpp
static constexpr bool IsExact = true
```

是否为精确类型。

#### `ScalarTraits::IsFloatingScalar`（字段）

```cpp
static constexpr bool IsFloatingScalar = false
```

是否具备浮点语义。

#### `ScalarTraits::SupportsDivision`（字段）

```cpp
static constexpr bool SupportsDivision = true
```

除法是否封闭。

#### `ScalarTraits::HasInfinity`（字段）

```cpp
static constexpr bool HasInfinity = false
```

是否存在可表示的无穷大。

#### `ScalarTraits::HasExactSqrt`（字段）

```cpp
static constexpr bool HasExactSqrt = false
```

是否有专门实现的平方根。

#### `ScalarTraits::Zero`（方法）

```cpp
static Rational<T> Zero()
```

零。

- 返回：0/1。
#### `ScalarTraits::One`（方法）

```cpp
static Rational<T> One()
```

一。

- 返回：1/1。
#### `ScalarTraits::FromInt`（方法）

```cpp
static Rational<T> FromInt(Int64 value)
```

由 64 位整数构造。

- 参数 `value`：源值。
- 返回：有理数。
#### `ScalarTraits::FromSize`（方法）

```cpp
static Rational<T> FromSize(SizeType value)
```

由无符号大小构造。

- 参数 `value`：源值。
- 返回：有理数。
#### `ScalarTraits::FromDouble`（方法）

```cpp
static Rational<T> FromDouble(double value)
```

由 double 构造（按 2^-20 近似，保持分母可控）。

- 参数 `value`：源值。
- 返回：有理数。
#### `ScalarTraits::ToDouble`（方法）

```cpp
static double ToDouble(const Rational<T>& value)
```

转换为 double。

- 参数 `value`：源值。
- 返回：近似 double 值。
#### `ScalarTraits::Abs`（方法）

```cpp
static Rational<T> Abs(const Rational<T>& value)
```

绝对值。

- 参数 `value`：源值。
- 返回：绝对值。
#### `ScalarTraits::Sqrt`（方法）

```cpp
static Rational<T> Sqrt(const Rational<T>& value)
```

平方根（经 double 中转）。

- 参数 `value`：非负值。
- 返回：近似平方根。
#### `ScalarTraits::Epsilon`（方法）

```cpp
static Rational<T> Epsilon()
```

机器精度（有理数为零）。

- 返回：0/1。
#### `ScalarTraits::Infinity`（方法）

```cpp
static Rational<T> Infinity()
```

无穷大（不可表示，返回零占位）。

- 返回：0/1。
#### `ScalarTraits::IsZero`（方法）

```cpp
static bool IsZero(const Rational<T>& value)
```

是否为零。

- 参数 `value`：源值。
- 返回：为零返回 true。
#### `ScalarTraits`（类型）

```cpp
struct ScalarTraits<Decimal> {
```

类型 `ScalarTraits`：职责与用法见下列公开成员。

#### `ScalarTraits::IsNumeric`（字段）

```cpp
static constexpr bool IsNumeric = true
```

是否为可参与数值算法的标量。

#### `ScalarTraits::IsExact`（字段）

```cpp
static constexpr bool IsExact = false
```

是否精确（除法有舍入，故为假）。

#### `ScalarTraits::IsFloatingScalar`（字段）

```cpp
static constexpr bool IsFloatingScalar = false
```

是否具备浮点语义。

#### `ScalarTraits::SupportsDivision`（字段）

```cpp
static constexpr bool SupportsDivision = true
```

除法是否封闭。

#### `ScalarTraits::HasInfinity`（字段）

```cpp
static constexpr bool HasInfinity = false
```

是否存在可表示的无穷大。

#### `ScalarTraits::HasExactSqrt`（字段）

```cpp
static constexpr bool HasExactSqrt = false
```

是否有专门实现的平方根。

#### `ScalarTraits::Zero`（方法）

```cpp
static Decimal Zero()
```

零。

- 返回：Decimal 零。
#### `ScalarTraits::One`（方法）

```cpp
static Decimal One()
```

一。

- 返回：Decimal 一。
#### `ScalarTraits::FromInt`（方法）

```cpp
static Decimal FromInt(Int64 value)
```

由 64 位整数构造。

- 参数 `value`：源值。
- 返回：定点数。
#### `ScalarTraits::FromSize`（方法）

```cpp
static Decimal FromSize(SizeType value)
```

由无符号大小构造。

- 参数 `value`：源值。
- 返回：定点数。
#### `ScalarTraits::FromDouble`（方法）

```cpp
static Decimal FromDouble(double value)
```

由 double 构造。

- 参数 `value`：源值。
- 返回：定点数。
#### `ScalarTraits::ToDouble`（方法）

```cpp
static double ToDouble(const Decimal& value)
```

转换为 double。

- 参数 `value`：源值。
- 返回：近似 double 值。
#### `ScalarTraits::Abs`（方法）

```cpp
static Decimal Abs(const Decimal& value)
```

绝对值。

- 参数 `value`：源值。
- 返回：绝对值。
#### `ScalarTraits::Sqrt`（方法）

```cpp
static Decimal Sqrt(const Decimal& value)
```

平方根（经 double 中转）。

- 参数 `value`：非负值。
- 返回：近似平方根。
#### `ScalarTraits::Epsilon`（方法）

```cpp
static Decimal Epsilon()
```

机器精度（10^-28）。

- 返回：eps。
#### `ScalarTraits::Infinity`（方法）

```cpp
static Decimal Infinity()
```

无穷大（不可表示，返回零占位）。

- 返回：Decimal 零。
#### `ScalarTraits::IsZero`（方法）

```cpp
static bool IsZero(const Decimal& value)
```

是否为零。

- 参数 `value`：源值。
- 返回：为零返回 true。
#### `NumericScalar`（字段）

```cpp
concept NumericScalar = ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::IsNumeric
```

可参与数值算法的标量。

- 类型参数 `T`：候选类型。
#### `DivisionScalar`（字段）

```cpp
concept DivisionScalar = NumericScalar<T> && ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::SupportsDivision
```

除法封闭在本类型内的标量（可做需要主元除法的消元）。

- 类型参数 `T`：候选类型。
#### `FloatingScalar`（字段）

```cpp
concept FloatingScalar = NumericScalar<T> && ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::IsFloatingScalar
```

具备浮点语义（开方 + 无穷）的标量。

- 类型参数 `T`：候选类型。
#### `InfiniteScalar`（字段）

```cpp
concept InfiniteScalar = NumericScalar<T> && ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::HasInfinity
```

存在可表示无穷大的标量（可用于"不可达"哨兵）。

- 类型参数 `T`：候选类型。
#### `ExactScalar`（字段）

```cpp
concept ExactScalar = NumericScalar<T> && ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::IsExact
```

精确标量（整数、大整数、有理数）。

- 类型参数 `T`：候选类型。
## ASL/Mathematics/SequentialMonteCarlo.h

#### `ResamplingScheme`（类型）

```cpp
enum class ResamplingScheme {
```

重采样策略。

#### `Multinomial`（枚举值）

```cpp
Multinomial
```

多项式重采样：按权重做 N 次独立抽样。

#### `Residual`（枚举值）

```cpp
Residual
```

残差重采样：整数部分确定性复制，余数部分多项式抽样（方差更小）。

#### `Systematic`（枚举值）

```cpp
Systematic
```

系统重采样：单个均匀随机数加等间隔偏移（方差最小，常用）。

#### `ParticleFilterOptions`（类型）

```cpp
struct ParticleFilterOptions {
```

粒子滤波的配置。

#### `ParticleFilterOptions::ParticleCount`（字段）

```cpp
Int32 ParticleCount = 1024
```

粒子数，至少 2。

#### `ParticleFilterOptions::Scheme`（字段）

```cpp
ResamplingScheme Scheme = ResamplingScheme::Systematic
```

重采样策略。

#### `ParticleFilterOptions::ResamplingThreshold`（字段）

```cpp
Float64 ResamplingThreshold = 0.5
```

有效样本数低于 该比例×粒子数 时重采样；1 表示每次更新都重采样。

#### `ParticleFilterOptions::MeasurementVariance`（字段）

```cpp
Float64 MeasurementVariance = 1.0
```

观测似然的方差；必须为正。用于把「预测观测与实测的差」转成权重。

#### `ParticleFilterOptions::ProcessNoise`（字段）

```cpp
Float64 ProcessNoise = 0.0
```

过程噪声标准差（加到每个状态分量的随机游走上）。

#### `ParticleFilterOptions::Seed`（字段）

```cpp
Int64 Seed = 20240607
```

随机种子；相同种子与相同调用序列产生相同结果。

#### `ParticleFilterReport`（类型）

```cpp
struct ParticleFilterReport {
```

一次滤波步骤之后的诊断量。

#### `ParticleFilterReport::EffectiveSampleSize`（字段）

```cpp
Float64 EffectiveSampleSize = 0.0
```

有效样本数 ESS = 1 / Σ w_i²，取值 [1, N]。

#### `ParticleFilterReport::Resampled`（字段）

```cpp
bool Resampled = false
```

本步是否执行了重采样。

#### `ParticleFilterReport::LogLikelihood`（字段）

```cpp
Float64 LogLikelihood = 0.0
```

本步累积的观测对数似然（按归一化权重加权）。

#### `ParticleFilterReport::MaxWeight`（字段）

```cpp
Float64 MaxWeight = 0.0
```

重采样前最大归一化权重，用于观察权退化。

#### `ParticleFilter`（类型）

```cpp
class ParticleFilter final {
```

自举粒子滤波（bootstrap / SIR）及其诊断。

- 说明：用法：构造时给状态维数与粒子数，随后交替调用 Predict 与 Update。 状态转移与观测模型都由调用方以回调给出，因此对模型形式没有限制。 权重退化是粒子滤波的固有问题：本模块**不**隐藏它，而是通过 ParticleFilterReport::EffectiveSampleSize 暴露出来，由调用方决定粒子数是否够。
#### `ParticleFilter::ParticleFilter`（方法）

```cpp
explicit ParticleFilter(SizeType stateDimension, const ParticleFilterOptions& options = ParticleFilterOptions()) : dimension_(stateDimension) , options_(options) , random_(options.Seed)
```

按状态维数、配置构造，并把粒子初始化在原点。

- 参数 `stateDimension`：状态维数，至少 1。
- 参数 `options`：配置。
#### `ParticleFilter::StateDimension`（方法）

```cpp
SizeType StateDimension() const noexcept
```

状态维数。

- 返回：构造时给定的维数。
#### `ParticleFilter::ParticleCount`（方法）

```cpp
SizeType ParticleCount() const noexcept
```

粒子数。

- 返回：实际使用的粒子数。
#### `ParticleFilter::LastError`（方法）

```cpp
const String& LastError() const noexcept
```

最近一次失败的原因；成功时为空串。

- 返回：错误描述。
#### `ParticleFilter::StateAt`（方法）

```cpp
Float64 StateAt(SizeType index, SizeType component) const
```

读第 index 个粒子的第 component 个状态分量。

- 参数 `index`：粒子下标。
- 参数 `component`：状态分量下标。
- 返回：状态值；越界返回 0。
#### `ParticleFilter::WeightAt`（方法）

```cpp
Float64 WeightAt(SizeType index) const
```

读第 index 个粒子的归一化权重。

- 参数 `index`：粒子下标。
- 返回：权重；越界返回 0。
#### `ParticleFilter::Initialize`（方法）

```cpp
bool Initialize(const Collections::List<Float64>& state)
```

把所有粒子放到同一个状态上，并把权重设为均匀。

- 参数 `state`：目标状态，长度必须等于状态维数。
- 返回：长度不匹配时返回 false 并记录错误。
#### `ParticleFilter::InitializeGaussian`（方法）

```cpp
bool InitializeGaussian(const Collections::List<Float64>& mean, Float64 standardDeviation)
```

用高斯散布在给定均值附近初始化，适合「初始状态不确定」的场合。

- 参数 `mean`：均值，长度必须等于状态维数。
- 参数 `standardDeviation`：每个分量的标准差；负值按 0 处理。
- 返回：长度不匹配时返回 false。
#### `ParticleFilter::Predict`（方法）

```cpp
bool Predict(TTransition&& transition)
```

一步状态转移：对每个粒子作用 transition，并叠加过程噪声。

- 参数 `transition`：回调：参数为（输入状态指针, 输出状态指针, 状态维数）。
- 返回：成功返回 true。
- 说明：过程噪声是各分量独立的零均值高斯，标准差取 options.ProcessNoise。 转移函数应写成纯函数（不修改输入缓冲区），它在粒子上逐个调用。
#### `ParticleFilter::Update`（方法）

```cpp
bool Update(TLikelihood&& likelihood, ParticleFilterReport* report = nullptr)
```

一步观测更新：按 likelihood 重新加权。

- 参数 `likelihood`：回调：参数为（状态指针, 状态维数），返回**非负**似然。
- 参数 `report`：输出诊断量；可为 nullptr。
- 返回：成功返回 true；所有似然都为 0 时返回 false（此时权重被重置为均匀）。
- 说明：似然直接用「预测观测的高斯密度」即可；本模块只负责乘权重与归一化， 不对似然的形状做任何假设。若全部似然为 0（观测落在所有粒子的支撑之外）， 说明粒子集已失效，本方法把权重重置为均匀并返回 false —— 静默保留 全零权重会让后续每一步都退化。
#### `ParticleFilter::PosteriorMean`（方法）

```cpp
bool PosteriorMean(Collections::List<Float64>& mean) const
```

按权重计算状态的后验均值。

- 参数 `mean`：输出，长度等于状态维数。
- 返回：成功返回 true；容器长度不足时返回 false。
#### `ParticleFilter::PosteriorVariance`（方法）

```cpp
bool PosteriorVariance(const Collections::List<Float64>& mean, Collections::List<Float64>& variance) const
```

按权重计算状态的后验协方差（对角元）。

- 参数 `mean`：后验均值，可先由 PosteriorMean 得到。
- 参数 `variance`：输出，长度等于状态维数。
- 返回：成功返回 true。
#### `ParticleFilter::Resample`（方法）

```cpp
bool Resample(ResamplingScheme scheme)
```

手动触发一次重采样。

- 参数 `scheme`：策略。
- 返回：始终返回 true。
#### `ParticleFilter::EffectiveSampleSize`（方法）

```cpp
Float64 EffectiveSampleSize() const
```

当前有效样本数 ESS = 1 / Σ w_i²。

- 返回：ESS，取值 [1, N]。
## ASL/Mathematics/Series.h

#### `SeriesResult`（类型）

```cpp
struct SeriesResult {
```

级数求和结果。

#### `SeriesResult::Zero`（方法）

```cpp
T Value = ScalarTraits<T>::Zero()
```

部分和。

#### `SeriesResult::Terms`（字段）

```cpp
SizeType Terms
```

实际累加的项数。

#### `SeriesResult::Converged`（字段）

```cpp
bool Converged = false
```

是否按容差收敛。

#### `SeriesResult::Zero`（方法）

```cpp
T LastTerm = ScalarTraits<T>::Zero()
```

最后一项。

#### `Series`（类型）

```cpp
class Series final {
```

级数与连分数静态门面。

#### `Series::Sum`（方法）

```cpp
static SeriesResult<T> Sum(Term term, T tolerance = ScalarTraits<T>::FromDouble(1e-12), SizeType maxTerms = 100000)
```

逐项求和。

- 参数 `term`：第 n 项（n 从 0 开始）。
- 参数 `tolerance`：相对收敛容差。
- 参数 `maxTerms`：最大项数。
- 类型参数 `Term`：项函数类型：T operator()(SizeType n)。
- 返回：求和结果。
#### `Series::AitkenDeltaSquared`（方法）

```cpp
static T AitkenDeltaSquared(T first, T second, T third) noexcept
```

Aitken Δ² 加速：由三个相邻部分和估计极限。

- 参数 `first`：s₀。
- 参数 `second`：s₁。
- 参数 `third`：s₂。
- 返回：加速后的值；分母为零时原样返回 s₂。
#### `Series::Richardson`（方法）

```cpp
static T Richardson(T coarse, T fine, T ratio) noexcept
```

Richardson 外推（一阶误差）。

- 参数 `coarse`：步长 h 的结果。
- 参数 `fine`：步长 h/ratio 的结果。
- 参数 `ratio`：步长比（h_coarse / h_fine），必须大于 1。
- 返回：外推值。
#### `Series::EulerTransform`（方法）

```cpp
static T EulerTransform( const Collections::List<T>& terms)
```

交错级数的 Euler 变换。

- 参数 `terms`：a₀, a₁, …（对应 a₀ − a₁ + a₂ − …）。
- 返回：变换后的和；空列表返回 0。
#### `Series::ContinuedFraction`（方法）

```cpp
static T ContinuedFraction( const Collections::List<T>& numerators, const Collections::List<T>& denominators, T tolerance = 1e-14, SizeType maxIterations = 1000)
```

修正 Lentz 算法求连分数 b₀ + a₁/(b₁ + a₂/(b₂ + …))。

- 参数 `numerators`：a₁, a₂, …。
- 参数 `denominators`：b₀, b₁, …（至少一个）。
- 参数 `tolerance`：收敛容差。
- 参数 `maxIterations`：最大迭代次数。
- 返回：连分数值。
## ASL/Mathematics/SimHash.h

#### `Fnv1a64OffsetBasis`（字段）

```cpp
inline constexpr UInt64 Fnv1a64OffsetBasis = 14695981039346656037ull
```

FNV-1a 64 的初始基值（2^40 + 2^8 + 0xb3 的十进制展开）。

#### `Fnv1a64Prime`（字段）

```cpp
inline constexpr UInt64 Fnv1a64Prime = 1099511628211ull
```

FNV-1a 64 的质数乘子（2^40 + 2^8 + 0xb3）。

#### `Fnv1a64`（方法）

```cpp
inline UInt64 Fnv1a64(const char* data, SizeType length) noexcept
```

逐字节计算 FNV-1a 64 特征哈希。 为什么选 FNV-1a：实现只有一次乘法和一次异或，无查表、无分支， 且不需要随机种子 —— 这正是「同一输入必得同一指纹」的前提。 为什么按字节而不是按字符：UTF-8 多字节序列的每个字节都 >= 0x80， 与 ASCII 空白永不混淆，因此中文等多字节文本无需解码也能稳定工作。

- 参数 `data`：字节起始地址，可为 nullptr（此时 length 必须为 0）。
- 参数 `length`：字节数。
- 返回：64 位特征哈希。
#### `IsAsciiWhitespace`（方法）

```cpp
constexpr bool IsAsciiWhitespace(char value) noexcept
```

判断字节是否为 ASCII 空白，用作分词分隔符。 只认 ASCII：UTF-8 多字节序列的首字节恒 >= 0xC0、续字节恒在 [0x80,0xBF]， 均不落在空白集合内，故多字节字符绝不会被误切。

- 参数 `value`：待判定的字节。
- 返回：是空白返回 true。
#### `SimHash`（类型）

```cpp
class SimHash final {
```

SimHash 指纹算法：把文本映射为 64 位整数，用汉明距离度量相似度。 全部接口为静态函数、无内部状态，因此天然线程安全且结果可复现。 该类型不可实例化（final + 私有构造函数由纯静态接口隐含）。

#### `SimHash::SimHash`（方法）

```cpp
SimHash()
```

构造 `SimHash`：按参数初始化实例。

#### `SimHash::Compute`（方法）

```cpp
static UInt64 Compute(StringView text)
```

对整段文本生成 64 位指纹：按 ASCII 空白切词，每个词取 FNV-1a 64 作特征， 权重取该词的字节长度（越长的词携带越多信息，故话语权更大； 与经典 TF 权重相比，词长权重无需统计全局词频，单遍流式即可计算）。 词序不影响结果（集合语义）；空文本或纯空白文本返回 0。

- 参数 `text`：UTF-8 文本，可含任意多字节字符。
- 返回：64 位指纹；无有效词时为 0。
#### `SimHash::Compute`（方法）

```cpp
static UInt64 Compute(const Collections::List<String>& tokens)
```

对调用方已分好的词表生成指纹。权重与 `Compute(StringView)` 一致（词的字节长度），因此把纯 ASCII 词以单空格拼接后走文本重载， 结果与本重载完全相同。空词项被跳过（不产生任何票）， 以便与文本重载的空词处理保持一致。

- 参数 `tokens`：词表，元素为 UTF-8 字符串。
- 返回：64 位指纹；词表为空或全为空串时为 0。
#### `SimHash::HammingDistance`（方法）

```cpp
static UInt32 HammingDistance(UInt64 left, UInt64 right) noexcept
```

两个指纹的汉明距离，即不同位的个数，范围 [0, 64]。 与 `Similarity` 相比，整数距离无浮点误差，适合作为判定阈值。

- 参数 `left`：指纹 A。
- 参数 `right`：指纹 B。
- 返回：不同位的个数，范围 [0, 64]。
#### `SimHash::Similarity`（方法）

```cpp
static double Similarity(UInt64 left, UInt64 right) noexcept
```

指纹相似度 = 1 - 汉明距离 / 64，范围 [0, 1]。 依据 Charikar (2002)：该值是余弦相似度 1 - θ/π 的估计， 因此可用于任何只需相对排序的场景（近邻检索、聚类）。 自反性：dist(x,x)=0，故相似度恒为 1.0。

- 参数 `left`：指纹 A。
- 参数 `right`：指纹 B。
- 返回：[0, 1] 内的相似度。
#### `SimHash::IsNearDuplicate`（方法）

```cpp
static bool IsNearDuplicate(UInt64 left, UInt64 right, UInt32 maxDistance = 3) noexcept
```

判定两段文本的指纹是否近似重复（汉明距离不超过阈值）。 默认阈值 3 是文献中的常用取值：64 位指纹下，不相关文本的距离 集中在 32 附近（标准差约 4），距离 <= 3 的偶然命中概率极低 （约 1e-6），因此误报率与漏报率都很小。

- 参数 `left`：指纹 A。
- 参数 `right`：指纹 B。
- 参数 `maxDistance`：允许的最大汉明距离，默认 3。
- 返回：距离不超过阈值返回 true。
## ASL/Mathematics/SimplexLinearProgram.h

#### `SimplexLinearProgram`（类型）

```cpp
class SimplexLinearProgram final {
```

Big-M 单纯形求解器。

#### `SimplexLinearProgram::SimplexLinearProgram`（方法）

```cpp
SimplexLinearProgram()
```

构造 `SimplexLinearProgram`：按参数初始化实例。

#### `SimplexLinearProgram::Solve`（方法）

```cpp
static double Solve(SizeType variableCount, SizeType constraintCount, const double* objective, const double* matrix, const double* bounds) noexcept
```

求解 max c^T x, s.t. Ax<=b, x>=0。

- 参数 `variableCount`：变量数。
- 参数 `constraintCount`：约束数。
- 参数 `objective`：目标系数（长度 >= variableCount）。
- 参数 `matrix`：约束矩阵（行主序 conCount*varCount）。
- 参数 `bounds`：右端（长度 >= constraintCount）。
- 返回：最优目标值。
## ASL/Mathematics/SinCosTableLookup.h

#### `SinCosTableLookup`（类型）

```cpp
class SinCosTableLookup final {
```

正弦/余弦的查表近似（256 项表 + 线性插值）。

- 说明：表覆盖四分之一周期，其它象限靠符号与对称性映射； 插值把最大绝对误差压到约 1e-6，开销只有一次乘加。
#### `SinCosTableLookup::SinCosTableLookup`（方法）

```cpp
SinCosTableLookup()
```

静态类，禁止实例化。

#### `SinCosTableLookup::Pi`（字段）

```cpp
static constexpr double Pi = 3.14159265358979323846
```

常量 π。

#### `SinCosTableLookup::TwoPi`（字段）

```cpp
static constexpr double TwoPi = 6.28318530717958647692
```

常量 2π。

#### `SinCosTableLookup::Sin`（方法）

```cpp
static double Sin(double radians) noexcept
```

正弦近似。

- 参数 `radians`：弧度。
- 返回：sin(radians) 的近似值。
#### `SinCosTableLookup::Cos`（方法）

```cpp
static double Cos(double radians) noexcept
```

余弦近似。

- 参数 `radians`：弧度。
- 返回：cos(radians) 的近似值。
#### `SinCosTableLookup::SinCos`（方法）

```cpp
static void SinCos(double radians, double& sine, double& cosine) noexcept
```

同时求正弦与余弦（只归一化一次）。

- 参数 `radians`：弧度。
- 参数 `sine`：输出正弦。
- 参数 `cosine`：输出余弦。
#### `SinCosTableLookup::FromDegrees`（方法）

```cpp
static double FromDegrees(double degrees) noexcept
```

角度转弧度。

- 参数 `degrees`：角度。
- 返回：弧度。
## ASL/Mathematics/Sketches.h

#### `Derive`（方法）

```cpp
inline void Derive(UInt64 seedHash, UInt64& first, UInt64& second) noexcept
```

由一次哈希派生两个独立的 64 位哈希（增强双重哈希用）。

- 参数 `seedHash`：主哈希。
- 参数 `first`：主哈希输出。
- 参数 `second`：步长哈希输出（保证为奇数）。
#### `LeadingZeros`（方法）

```cpp
inline UInt8 LeadingZeros(UInt64 value, UInt8 width) noexcept
```

计算 count 位二进制表示的前导零个数（count 必须 > 0）。

- 参数 `value`：输入值。
- 参数 `width`：有效位宽。
- 返回：前导零数量。
#### `BloomFilter`（类型）

```cpp
class BloomFilter final {
```

布隆过滤器：近似集合成员查询。

- 类型参数 `T`：元素类型。
- 类型参数 `THash`：哈希函数对象。
#### `BloomFilter::BloomFilter`（方法）

```cpp
explicit BloomFilter(SizeType expectedItems, Float64 falsePositiveRate = 0.01)
```

按期望插入量与误判率构造过滤器。

- 参数 `expectedItems`：期望插入的元素个数。
- 参数 `falsePositiveRate`：目标误判率，必须在 (0,1)。
#### `BloomFilter::WithParameters`（方法）

```cpp
static BloomFilter WithParameters(SizeType bitCount, SizeType hashCount)
```

直接按结构参数构造（用于精确控制位宽）。

- 参数 `bitCount`：总位数。
- 参数 `hashCount`：哈希函数个数。
- 返回：过滤器实例。
#### `BloomFilter::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

总位数。

- 返回：位数。
#### `BloomFilter::HashCount`（方法）

```cpp
SizeType HashCount() const noexcept
```

哈希函数个数。

- 返回：个数。
#### `BloomFilter::Insertions`（方法）

```cpp
UInt64 Insertions() const noexcept
```

累计插入次数（含重复元素）。

- 返回：次数。
#### `BloomFilter::SetBitCount`（方法）

```cpp
SizeType SetBitCount() const noexcept
```

当前已置位的位数。

- 返回：置位数。
#### `BloomFilter::Add`（方法）

```cpp
void Add(const T& value)
```

插入元素。

- 参数 `value`：元素。
#### `BloomFilter::MightContain`（方法）

```cpp
bool MightContain(const T& value) const
```

近似成员查询：false 表示一定没插入过，true 表示可能插入过。

- 参数 `value`：元素。
- 返回：可能存在时 true。
#### `BloomFilter::EstimatedFalsePositiveRate`（方法）

```cpp
Float64 EstimatedFalsePositiveRate() const noexcept
```

按当前累计插入量估计误判率。

- 返回：[0,1] 误判率。
#### `BloomFilter::FalsePositiveRateFor`（方法）

```cpp
Float64 FalsePositiveRateFor(UInt64 items) const noexcept
```

给定插入量下的理论误判率 (1 - e^(-kn/m))^k。

- 参数 `items`：插入量。
- 返回：[0,1] 误判率。
#### `BloomFilter::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有位与计数。

#### `BloomFilter::Merge`（方法）

```cpp
void Merge(const BloomFilter& other)
```

合并同结构参数的另一个过滤器（按位或）。

- 参数 `other`：另一个过滤器。
#### `CountMinSketch`（类型）

```cpp
class CountMinSketch final {
```

Count-Min Sketch：近似频数统计。

- 类型参数 `T`：元素类型。
- 类型参数 `THash`：哈希函数对象。
#### `CountMinSketch::CountMinSketch`（方法）

```cpp
explicit CountMinSketch(SizeType width, SizeType depth) : table_(depth, std::vector<UInt64>(width, 0ull)), width_(width), depth_(depth)
```

按结构参数构造。

- 参数 `width`：每行桶数。
- 参数 `depth`：行数。
#### `CountMinSketch::ForError`（方法）

```cpp
static CountMinSketch ForError(Float64 epsilon, Float64 delta)
```

按误差界构造：估计误差不超过 e·N / width，失败概率不超过 delta。

- 参数 `epsilon`：相对误差系数。
- 参数 `delta`：失败概率。
- 返回：草图实例。
#### `CountMinSketch::Width`（方法）

```cpp
SizeType Width() const noexcept
```

每行桶数。

- 返回：宽度。
#### `CountMinSketch::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

行数。

- 返回：深度。
#### `CountMinSketch::TotalCount`（方法）

```cpp
UInt64 TotalCount() const noexcept
```

累计加入的计数总量。

- 返回：总量。
#### `CountMinSketch::Add`（方法）

```cpp
void Add(const T& value, UInt64 count = 1)
```

增加元素频数（普通 Count-Min 更新）。

- 参数 `value`：元素。
- 参数 `count`：增量。
#### `CountMinSketch::AddConservative`（方法）

```cpp
void AddConservative(const T& value, UInt64 count = 1)
```

保守更新：只把计数器抬到需要的最小值，降低高估。

- 参数 `value`：元素。
- 参数 `count`：增量。
#### `CountMinSketch::Estimate`（方法）

```cpp
UInt64 Estimate(const T& value) const
```

估计元素频数（只会高估）。

- 参数 `value`：元素。
- 返回：估计频数。
#### `CountMinSketch::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有计数器。

#### `CountMinSketch::Merge`（方法）

```cpp
void Merge(const CountMinSketch& other)
```

合并同结构参数的草图（逐格相加）。

- 参数 `other`：另一个草图。
#### `HyperLogLog`（类型）

```cpp
class HyperLogLog final {
```

HyperLogLog 基数估计器。

#### `HyperLogLog::RegisterSize`（方法）

```cpp
static SizeType RegisterSize(UInt8 precision)
```

校验精度并返回寄存器个数。

- 参数 `precision`：寄存器指数 p。
- 返回：2^p。
#### `HyperLogLog::HyperLogLog`（方法）

```cpp
explicit HyperLogLog(UInt8 precision = 12) : registers_(RegisterSize(precision), 0), precision_(precision)
```

按精度构造。

- 参数 `precision`：寄存器指数 p，范围 [4,16]。
#### `HyperLogLog::Precision`（方法）

```cpp
UInt8 Precision() const noexcept
```

精度 p。

- 返回：精度。
#### `HyperLogLog::RegisterCount`（方法）

```cpp
SizeType RegisterCount() const noexcept
```

寄存器个数。

- 返回：2^p。
#### `HyperLogLog::NonZeroRegisters`（方法）

```cpp
SizeType NonZeroRegisters() const noexcept
```

非零寄存器个数（小基数线性计数用）。

- 返回：个数。
#### `HyperLogLog::AddHash`（方法）

```cpp
void AddHash(UInt64 hash) noexcept
```

加入一个 64 位哈希值。

- 参数 `hash`：已计算好的哈希。
#### `HyperLogLog::Add`（方法）

```cpp
void Add(const T& value)
```

加入任意可哈希元素。

- 参数 `value`：元素。
- 类型参数 `T`：元素类型。
- 说明：这里**必须**再叠一层 splitmix64：`ASL::Hash<T>` 是给哈希表用的轻量混合器， 只保证低位散布均匀；而 HyperLogLog 读的是「哈希最高位的前导零个数」， 需要位级独立的高质量混合。两层分工后，字典查找保持低延迟， 基数估计的质量由这一层负责（实测 1 万 / 2 万基数的误差仍在 ±10% 内）。
#### `HyperLogLog::Estimate`（方法）

```cpp
Float64 Estimate() const noexcept
```

估计不同元素个数（含小基数线性计数修正）。

- 返回：估计基数。
#### `HyperLogLog::Clear`（方法）

```cpp
void Clear() noexcept
```

清空寄存器。

#### `HyperLogLog::Merge`（方法）

```cpp
void Merge(const HyperLogLog& other)
```

合并同精度的估计器（逐寄存器取最大值）。

- 参数 `other`：另一个估计器。
## ASL/Mathematics/SparseEigen.h

#### `SparseEigenOptions`（类型）

```cpp
struct SparseEigenOptions {
```

稀疏迭代特征值求解的配置项。

#### `SparseEigenOptions::MaxIterations`（字段）

```cpp
Int32 MaxIterations = 300
```

外层重启轮数上限（不是 matvec 上限）；耗尽即返回 Converged 为 false。

#### `SparseEigenOptions::KrylovDimension`（字段）

```cpp
Int32 KrylovDimension = 30
```

Krylov 子空间的最大维数（Lanczos 的 m）；会被夹到 [count + 2, 阶数] 区间。

#### `SparseEigenOptions::Tolerance`（字段）

```cpp
Float64 Tolerance = 1e-10
```

相对残差容差；判据为 ‖Ax−λx‖ ≤ max(Tolerance·|λ|, 8·ε·‖A‖ 的无穷范数)。

#### `SparseEigenOptions::ComputeEigenvectors`（字段）

```cpp
bool ComputeEigenvectors = true
```

是否计算并返回特征向量；置 false 时 Eigenvectors 为空矩阵，只算特征值。

#### `SparseEigenOptions::RandomSeed`（字段）

```cpp
UInt64 RandomSeed = 20250808
```

随机初始向量的种子；同一种子给出确定的迭代轨迹，便于复现。

#### `SparseEigenOptions::UseFullReorthogonalization`（字段）

```cpp
bool UseFullReorthogonalization = true
```

是否做两遍重正交；true 稳定优先，false 省一半内积但聚集谱会丢正交性。

#### `SparseEigenResult`（类型）

```cpp
struct SparseEigenResult {
```

稀疏迭代特征值求解的结果与诊断信息。

#### `SparseEigenResult::Converged`（字段）

```cpp
bool Converged = false
```

是否所有目标特征对都满足残差容差；false 时其余字段只作诊断参考。

#### `SparseEigenResult::Iterations`（字段）

```cpp
Int32 Iterations
```

实际执行的外层重启轮数。

#### `SparseEigenResult::MatVecCount`（字段）

```cpp
Int32 MatVecCount
```

累计的矩阵–向量乘法次数（含内层位移求解与最终残差复核）。

#### `SparseEigenResult::ResidualNorm`（字段）

```cpp
Float64 ResidualNorm = 0.0
```

所有目标特征对中最大的实测残差 ‖Ax−λx‖₂（特征向量已归一，故即绝对残差）。

#### `SparseEigenResult::Eigenvalues`（字段）

```cpp
Collections::List<Float64> Eigenvalues
```

计算出的特征值；排序方式见各接口说明（升序 / 降序 / 按模降序）。

#### `SparseEigenResult::Eigenvectors`（字段）

```cpp
Matrix<Float64> Eigenvectors
```

特征向量矩阵，第 k 列对应 Eigenvalues 的第 k 项；未请求时为空矩阵。

#### `SparseEigenResult::HasComplexEigenvalues`（字段）

```cpp
bool HasComplexEigenvalues = false
```

是否出现复共轭特征值（只有 Arnoldi 会置位；此时特征值只给实部）。

#### `SparseEigenResult::Message`（字段）

```cpp
String Message
```

状态说明：成功时写收敛依据，失败时写失败原因。

#### `SpectralTarget`（类型）

```cpp
enum class SpectralTarget : UInt8 {
```

要抽取谱的哪一端。

#### `SmallestAlgebraic`（枚举值）

```cpp
SmallestAlgebraic
```

代数最小的特征值。

#### `LargestAlgebraic`（枚举值）

```cpp
LargestAlgebraic
```

代数最大的特征值。

#### `LargestMagnitude`（枚举值）

```cpp
LargestMagnitude
```

绝对值最大的特征值。

#### `RealEigenvalue`（类型）

```cpp
struct RealEigenvalue {
```

一个实数矩阵特征值（虚部为零即实特征值）。

#### `RealEigenvalue::Real`（字段）

```cpp
Float64 Real = 0.0
```

实部。

#### `RealEigenvalue::Imaginary`（字段）

```cpp
Float64 Imaginary = 0.0
```

虚部。

#### `RandomSource`（类型）

```cpp
class RandomSource final {
```

线性同余随机源：只为生成可复现的初始向量，不做统计用途。

#### `RandomSource::RandomSource`（方法）

```cpp
explicit RandomSource(UInt64 seed) noexcept
```

按种子初始化；算出的状态为 0 时换成固定非零常量，避免退化。

- 参数 `seed`：外部种子。
#### `RandomSource::NextBits`（方法）

```cpp
UInt64 NextBits() noexcept
```

推进一次状态并返回新的 64 位字。

- 返回：新的内部状态。
#### `RandomSource::NextUniform`（方法）

```cpp
Float64 NextUniform() noexcept
```

产生闭区间 [−1, 1] 上的伪随机实数。

- 返回：区间内的伪随机数。
#### `Dot`（方法）

```cpp
inline Float64 Dot(const std::vector<Float64>& left, const std::vector<Float64>& right) noexcept
```

两个等长实向量的内积。

- 参数 `left`：第一个向量。
- 参数 `right`：第二个向量。
- 返回：逐分量乘积之和。
#### `EuclideanNorm`（方法）

```cpp
inline Float64 EuclideanNorm(const std::vector<Float64>& values) noexcept
```

实向量的 2 范数。

- 参数 `values`：待求范数的向量。
- 返回：该向量的欧几里得范数。
#### `AddScaled`（方法）

```cpp
inline void AddScaled(Float64 alpha, const std::vector<Float64>& source, std::vector<Float64>& target) noexcept
```

就地执行 target ← target + alpha·source。

- 参数 `alpha`：标量系数。
- 参数 `source`：被加向量。
- 参数 `target`：目标向量，长度须与 source 相同。
#### `SubtractScaled`（方法）

```cpp
inline void SubtractScaled(Float64 alpha, const std::vector<Float64>& source, std::vector<Float64>& target) noexcept
```

就地执行 target ← target − alpha·source。

- 参数 `alpha`：标量系数。
- 参数 `source`：被减向量。
- 参数 `target`：目标向量，长度须与 source 相同。
#### `ToVector`（方法）

```cpp
inline std::vector<Float64> ToVector( const Collections::List<Float64>& values)
```

把 List 逐项拷贝成 std::vector。

- 参数 `values`：源列表。
- 返回：等长的标准向量。
#### `ToList`（方法）

```cpp
inline Collections::List<Float64> ToList( const std::vector<Float64>& values)
```

把 std::vector 逐项拷贝成 List。

- 参数 `values`：源向量。
- 返回：等长的列表。
#### `AppendInteger`（方法）

```cpp
inline void AppendInteger(String& text, Int64 value)
```

把整数按十进制追加到字符串尾部（避免依赖格式化头）。

- 参数 `text`：目标字符串。
- 参数 `value`：要追加的整数。
#### `AppendReal`（方法）

```cpp
inline void AppendReal(String& text, Float64 value)
```

把浮点数按 6 位有效数字的科学计数法追加到字符串尾部。

- 参数 `text`：目标字符串。
- 参数 `value`：要追加的浮点数；非有限值时写 "non-finite"。
#### `SpectralOperator`（类型）

```cpp
struct SpectralOperator {
```

稀疏矩阵上的谱算子：默认语义 y = A·v；Inverted 为 true 时改为解 (A − Shift·I)y = v。所有 matvec 次数在此累计，供结果诊断使用。

#### `SpectralOperator::Matrix`（字段）

```cpp
const SparseMatrix<Float64>* Matrix = nullptr
```

底层稀疏矩阵；生命周期由调用方保证。

#### `SpectralOperator::Shift`（字段）

```cpp
Float64 Shift = 0.0
```

位移 σ（仅在 Inverted 为 true 时参与运算）。

#### `SpectralOperator::Inverted`（字段）

```cpp
bool Inverted = false
```

为 true 时算子语义是 (A − σI) 的逆。

#### `SpectralOperator::MatVecCount`（字段）

```cpp
Int32 MatVecCount
```

累计的 matvec 次数（含内层求解）。

#### `SpectralOperator::InnerIterations`（字段）

```cpp
Int32 InnerIterations
```

内层迭代累计次数，仅用于诊断。

#### `SpectralOperator::InnerMaxIterations`（字段）

```cpp
Int32 InnerMaxIterations = 4000
```

内层求解的单次迭代上限。

#### `SpectralOperator::InnerTolerance`（字段）

```cpp
Float64 InnerTolerance = 1e-13
```

内层求解的相对残差容差。

#### `SpectralOperator::UsedNormalEquations`（字段）

```cpp
bool UsedNormalEquations = false
```

内层求解是否退化过（走过 CGLS 兜底）。

#### `SpectralOperator::Multiply`（方法）

```cpp
std::vector<Float64> Multiply(const std::vector<Float64>& v)
```

直接乘 y = A·v，并累加一次 matvec 计数。

- 参数 `v`：输入向量。
- 返回：乘积结果 A·v。
#### `SpectralOperator::Apply`（方法）

```cpp
std::vector<Float64> Apply(const std::vector<Float64>& v)
```

按 Inverted 分派做一次算子作用。

- 参数 `v`：输入向量。
- 返回：算子作用结果。
#### `SpectralOperator::ConjugateGradientShifted`（方法）

```cpp
bool ConjugateGradientShifted(const std::vector<Float64>& right, std::vector<Float64>& solution)
```

对 (A − σI) 做一次 Jacobi 预条件共轭梯度迭代。

- 参数 `right`：右端向量。
- 参数 `solution`：解向量输出。
- 返回：达到内层容差时 true；pᵀAp ≤ 0 或迭代耗尽时 false。
#### `SpectralOperator::NormalEquationSolve`（方法）

```cpp
bool NormalEquationSolve(const std::vector<Float64>& right, std::vector<Float64>& solution)
```

对正规方程 (A−σI)²x = (A−σI)b 做 CGLS，用于不定位移的兜底。

- 参数 `right`：右端向量。
- 参数 `solution`：解向量输出。
- 返回：总是返回 true（正规方程半正定，不会失败）。
#### `SpectralOperator::ShiftedDiagonal`（方法）

```cpp
std::vector<Float64> ShiftedDiagonal() const
```

(A − σI) 的对角元，长度等于矩阵阶数。

- 返回：各对角元组成的向量。
#### `Apply`（方法）

```cpp
inline std::vector<Float64> SpectralOperator::Apply( const std::vector<Float64>& v)
```

解 (A − σI)x = b：先试 CG，失败再走 CGLS。

- 参数 `v`：右端向量。
- 返回：解向量（兜底时只是最小二乘意义下的近似）。
#### `ConjugateGradientShifted`（方法）

```cpp
inline bool SpectralOperator::ConjugateGradientShifted( const std::vector<Float64>& right, std::vector<Float64>& solution)
```

CG 实现：要求 (A − σI) 正定，遇到不定方向立刻退出转到 CGLS。

- 参数 `right`：右端向量。
- 参数 `solution`：解向量输出。
- 返回：达到内层容差时 true。
#### `NormalEquationSolve`（方法）

```cpp
inline bool SpectralOperator::NormalEquationSolve(const std::vector<Float64>& right, std::vector<Float64>& solution)
```

CGLS：最小化 ‖(A − σI)x − b‖，等价于对正规方程做 CG。

- 参数 `right`：右端向量。
- 参数 `solution`：解向量输出。
- 返回：总是 true。
#### `KrylovOutcome`（类型）

```cpp
struct KrylovOutcome {
```

Krylov 过程的内部输出（Lanczos 与 Arnoldi 共用）。

#### `KrylovOutcome::Values`（字段）

```cpp
std::vector<Float64> Values
```

按目标顺序排好的特征值。

#### `KrylovOutcome::Vectors`（字段）

```cpp
std::vector<std::vector<Float64>> Vectors
```

与值一一对应的 Ritz 向量（每项长度 n、已归一）。

#### `KrylovOutcome::Estimates`（字段）

```cpp
std::vector<Float64> Estimates
```

每个目标特征对的残差估计。

#### `KrylovOutcome::ResidualNorm`（字段）

```cpp
Float64 ResidualNorm = 0.0
```

实测的最大残差。

#### `KrylovOutcome::Cycles`（字段）

```cpp
Int32 Cycles
```

外层重启轮数。

#### `KrylovOutcome::BasisSize`（字段）

```cpp
Int32 BasisSize
```

最后一轮使用的基底维数。

#### `KrylovOutcome::Converged`（字段）

```cpp
bool Converged = false
```

是否满足容差。

#### `KrylovOutcome::HasComplex`（字段）

```cpp
bool HasComplex = false
```

是否出现了复特征值。

#### `KrylovOutcome::Message`（字段）

```cpp
String Message
```

失败说明；空串表示无异常。

#### `TridiagonalMatrix`（方法）

```cpp
inline Matrix<Float64> TridiagonalMatrix(const std::vector<Float64>& alpha, const std::vector<Float64>& beta)
```

把按行主序存的三对角 α/β 装配成稠密对称三对角矩阵。

- 参数 `alpha`：对角元。
- 参数 `beta`：次对角元（长度可为 alpha.size() 或 alpha.size()−1）。
- 返回：alpha.size() 阶的稠密矩阵。
#### `SymmetricEigen`（方法）

```cpp
inline EigenResult<Float64> SymmetricEigen(const Matrix<Float64>& dense)
```

对稠密对称矩阵做 Jacobi 特征分解（转调 MatrixDecomposition）。

- 参数 `dense`：对称方阵。
- 返回：降序特征值与按列排列的特征向量。
#### `DenseRealEigenvalues`（方法）

```cpp
inline std::vector<RealEigenvalue> DenseRealEigenvalues( Matrix<Float64> input)
```

稠密方阵的实特征值：Householder 化上 Hessenberg + Francis 双位移 QR。 只返回特征值；复共轭对按 (Re, ±Im) 成对输出。

- 参数 `input`：输入矩阵，按值传入，内部被就地改写。
- 返回：特征值列表，顺序由 QR 迭代决定（不保证有序）。
#### `SolveDenseSystem`（方法）

```cpp
inline bool SolveDenseSystem(std::vector<Float64>& matrix, SizeType size, std::vector<Float64>& right)
```

用部分主元高斯消元解稠密线性方程组（就地改写，失败返回 false）。

- 参数 `matrix`：n×n 系数矩阵，行主序，会被改写。
- 参数 `size`：阶数。
- 参数 `right`：右端向量，返回时存放解。
- 返回：主元未退化时 true。
#### `RitzVectorForEigenvalue`（方法）

```cpp
inline bool RitzVectorForEigenvalue(const std::vector<Float64>& hessenberg, SizeType size, Float64 lambdaReal, Float64 lambdaImaginary, std::vector<Float64>& vector, std::vector<Float64>& imaginaryVector)
```

求稠密 Hessenberg 矩阵某个特征值对应的实 Ritz 向量（反迭代）： 实特征值解 (H − λI + δI)y = e first ；复共轭对解 ((H − aI)² + b²I)z = e first ，再取 u = (H − aI)z 作为实部向量。

- 参数 `hessenberg`：n×n 稠密投影矩阵（行主序，不修改入参）。
- 参数 `size`：阶数。
- 参数 `lambdaReal`：特征值实部。
- 参数 `lambdaImaginary`：特征值虚部。
- 参数 `vector`：实 Ritz 向量输出（长度 size、已归一）；复共轭对时为其实部。
- 参数 `imaginaryVector`：复共轭对的虚部向量输出；实特征值时保持为空。
- 返回：反迭代成功时 true。
#### `EstimateOperatorScale`（方法）

```cpp
inline Float64 EstimateOperatorScale(const SparseMatrix<Float64>& matrix)
```

估计 ‖A‖ ∞ 的量级（用 |A·1| 的最大分量做下界）。

- 参数 `matrix`：稀疏矩阵。
- 返回：不小于 0 的尺度量；全零矩阵返回 1，避免后续判据退化。
#### `FreshDirection`（方法）

```cpp
inline bool FreshDirection(const std::vector<std::vector<Float64>>& basis, SizeType count, SizeType length, RandomSource& source, std::vector<Float64>& target)
```

生成与已有基正交归一的随机方向；空间已满时返回 false。

- 参数 `basis`：已有正交基。
- 参数 `count`：已有基向量个数。
- 参数 `length`：向量长度。
- 参数 `source`：随机源。
- 参数 `target`：结果输出（长度 length）。
- 返回：找到独立方向时 true。
#### `OrderIndices`（方法）

```cpp
inline std::vector<SizeType> OrderIndices( const std::vector<Float64>& realParts, const std::vector<Float64>& imaginaryParts, SpectralTarget target)
```

按抽取目标对一组（可能复的）特征值下标排序。

- 参数 `realParts`：特征值实部。
- 参数 `imaginaryParts`：特征值虚部（Lanczos 全为 0）。
- 参数 `target`：抽取目标。
- 返回：排好序的下标序列（稳定排序）。
#### `BuildVectorMatrix`（方法）

```cpp
inline Matrix<Float64> BuildVectorMatrix( SizeType rows, const std::vector<std::vector<Float64>>& vectors)
```

把若干列向量装成 n 行的特征向量矩阵。

- 参数 `rows`：行数 n。
- 参数 `vectors`：每项一列。
- 返回：n × 列数的矩阵。
#### `RunLanczos`（方法）

```cpp
inline KrylovOutcome RunLanczos(SpectralOperator& operatorNode, Int32 count, const SparseEigenOptions& options, SpectralTarget target)
```

厚重启 Lanczos 主循环（对称矩阵）。每轮用真实 matvec 重算投影 PᵀAP，因此重启后投影矩阵与 A 严格自洽。

- 参数 `operatorNode`：谱算子（必须未反演，即 y = A·v）。
- 参数 `count`：要抽取的特征对个数。
- 参数 `options`：配置项。
- 参数 `target`：抽取目标。
- 返回：Krylov 过程的结果。
#### `RunArnoldi`（方法）

```cpp
inline KrylovOutcome RunArnoldi(SpectralOperator& operatorNode, Int32 count, const SparseEigenOptions& options)
```

厚重启 Arnoldi 主循环（非对称矩阵）。每轮建 Krylov 基、算投影 H = VᵀAV，用 DenseRealEigenvalues 求 H 的特征值，再以目标方向的 实 Ritz 向量做厚重启。

- 参数 `operatorNode`：谱算子（必须未反演）。
- 参数 `count`：要抽取的特征值个数。
- 参数 `options`：配置项。
- 返回：Krylov 过程的结果；复特征值只给实部。
#### `PackOutcome`（方法）

```cpp
inline SparseEigenResult PackOutcome(const KrylovOutcome& outcome, const SpectralOperator& operatorNode, const SparseEigenOptions& options, SizeType rows)
```

把 Krylov 结果打包成公开结果结构。

- 参数 `outcome`：Krylov 过程输出。
- 参数 `operatorNode`：谱算子（取 matvec 计数）。
- 参数 `options`：配置项（决定是否保留特征向量）。
- 参数 `rows`：矩阵阶数。
- 返回：公开结果。
#### `ValidateRequest`（方法）

```cpp
inline bool ValidateRequest(const SparseMatrix<Float64>& matrix, Int32 count, SparseEigenResult& result)
```

校验入参；不合法时把原因写进 result 并返回 false。

- 参数 `matrix`：输入矩阵。
- 参数 `count`：请求的特征值个数。
- 参数 `result`：失败时写入 Message。
- 返回：可以继续计算时 true。
#### `SparseEigen`（类型）

```cpp
class SparseEigen final {
```

稀疏矩阵迭代特征值求解的静态门面（全部接口不抛异常）。

#### `SparseEigen::LanczosSmallest`（方法）

```cpp
static SparseEigenResult LanczosSmallest(const SparseMatrix<Float64>& matrix, Int32 count, const SparseEigenOptions& options)
```

最小代数特征值（升序）。对 A 直接做厚重启 Lanczos，默认不走位移反演： 内层迭代解会向谱投影注入误差，对高相对精度反而更不利。 要求 A 对称（本文件不检测，请用 VerifyEigenpair 复核）。

- 参数 `matrix`：对称稀疏方阵。
- 参数 `count`：要返回的特征对个数，须在 1 到矩阵阶数之间。
- 参数 `options`：迭代上限、Krylov 维数、容差等配置。
- 返回：升序特征值及对应特征向量；失败时 Converged 为 false。
#### `SparseEigen::LanczosLargest`（方法）

```cpp
static SparseEigenResult LanczosLargest(const SparseMatrix<Float64>& matrix, Int32 count, const SparseEigenOptions& options)
```

最大代数特征值（降序）。同样直接对 A 做厚重启 Lanczos。 要求 A 对称（本文件不检测）。

- 参数 `matrix`：对称稀疏方阵。
- 参数 `count`：要返回的特征对个数，须在 1 到矩阵阶数之间。
- 参数 `options`：迭代上限、Krylov 维数、容差等配置。
- 返回：降序特征值及对应特征向量；失败时 Converged 为 false。
#### `SparseEigen::LanczosLargestMagnitude`（方法）

```cpp
static SparseEigenResult LanczosLargestMagnitude( const SparseMatrix<Float64>& matrix, Int32 count, const SparseEigenOptions& options)
```

模最大的特征值（按 |λ| 降序）。谱分布偏向负半轴时（例如平移过的 Laplacian）这才是「主特征值」，LanczosLargest 会取错端。 要求 A 对称（本文件不检测）。

- 参数 `matrix`：对称稀疏方阵。
- 参数 `count`：要返回的特征对个数，须在 1 到矩阵阶数之间。
- 参数 `options`：迭代上限、Krylov 维数、容差等配置。
- 返回：按 |λ| 降序的特征值及对应特征向量；失败时 Converged 为 false。
#### `SparseEigen::Arnoldi`（方法）

```cpp
static SparseEigenResult Arnoldi(const SparseMatrix<Float64>& matrix, Int32 count, const SparseEigenOptions& options)
```

非对称矩阵的 Arnoldi 迭代（厚重启 + Rayleigh–Ritz）。 特征值按 |λ| 降序；复共轭对只返回实部（两项都填 Re(λ)），并把 HasComplexEigenvalues 置 true。特征向量是该对对应的实部向量。

- 参数 `matrix`：任意稀疏方阵，不要求对称。
- 参数 `count`：要返回的特征值个数，须在 1 到矩阵阶数之间。
- 参数 `options`：迭代上限、Krylov 维数、容差等配置。
- 返回：按 |λ| 降序的实部特征值；失败时 Converged 为 false。
#### `SparseEigen::ShiftInvert`（方法）

```cpp
static SparseEigenResult ShiftInvert(const SparseMatrix<Float64>& matrix, Float64 shift, Int32 count, const SparseEigenOptions& options)
```

距 shift 最近的特征值。内部对 (A − σI) 做位移反演：先用 Jacobi 预条件 CG 解 (A − σI)x = b；CG 遇到 pᵀAp ≤ 0（σ 落在谱内部、矩阵 不定）时自动退化为正规方程的 CGLS。随后对 (A − σI) 的逆跑 Lanczos， 取模最大的 θ，再映射回 λ = σ + 1/θ。要求 A 对称（本文件不检测）。

- 参数 `matrix`：对称稀疏方阵。
- 参数 `shift`：位移 σ；在谱外收敛最快，落在谱内也能跑（走 CGLS）。
- 参数 `count`：要返回的特征对个数，须在 1 到矩阵阶数之间。
- 参数 `options`：迭代上限、Krylov 维数、容差等配置。
- 返回：按 |λ − σ| 升序的特征值；失败时 Converged 为 false。
#### `SparseEigen::VerifyEigenpair`（方法）

```cpp
static bool VerifyEigenpair(const SparseMatrix<Float64>& matrix, Float64 eigenvalue, const Collections::List<Float64>& eigenvector, Float64& residualNorm, Float64& orthogonalityError)
```

审计任意 (λ, v)：计算残差 ‖Av − λv‖ 与规范性误差 |vᵀv − 1|。 这是让调用方独立复核任何来源（本文件、外部求解器、手写向量）的入口。

- 参数 `matrix`：矩阵，不要求对称。
- 参数 `eigenvalue`：待检验的特征值。
- 参数 `eigenvector`：待检验的特征向量，长度必须等于矩阵阶数。
- 参数 `residualNorm`：输出：‖Av − λv‖ 的 2 范数除以 ‖v‖ 的 2 范数。
- 参数 `orthogonalityError`：输出：|vᵀv − 1|。
- 返回：维度合法且结果有限时 true；入参非法时 false（两个输出清零）。
#### `SparseEigen::LanczosTridiagonal`（方法）

```cpp
static Collections::List<Float64> LanczosTridiagonal( const SparseMatrix<Float64>& matrix, Int32 steps, UInt64 seed)
```

直接暴露 Lanczos 三对角化的 α/β：前 steps 步得到的对称三对角 T 满足 T(i,i) = α(i)、T(i+1,i) = T(i,i+1) = β(i)。返回长度为 2·(有效步数)−1 的列表，布局为 α(0), β(0), α(1), β(1), …, α(末)； 提前崩溃时列表更短。只做一轮（不重启），保证 T 严格三对角， 可直接与解析谱对比来审计 Lanczos 约化本身。

- 参数 `matrix`：对称稀疏方阵。
- 参数 `steps`：Lanczos 步数，须至少为 1。
- 参数 `seed`：初始向量的随机种子。
- 返回：α/β 交错序列；入参非法时返回空列表。
## ASL/Mathematics/SparseLinearSystems.h

#### `SparseEntry`（类型）

```cpp
struct SparseEntry {
```

CSR 三元组。

#### `SparseEntry::Row`（字段）

```cpp
SizeType Row
```

行下标。

#### `SparseEntry::Column`（字段）

```cpp
SizeType Column
```

列下标。

#### `SparseEntry::Zero`（方法）

```cpp
T Value = ScalarTraits<T>::Zero()
```

值。

#### `IterativeSolveResult`（类型）

```cpp
struct IterativeSolveResult {
```

迭代求解结果。

#### `IterativeSolveResult::Solution`（字段）

```cpp
Collections::List<T> Solution
```

解向量。

#### `IterativeSolveResult::Zero`（方法）

```cpp
T ResidualNorm = ScalarTraits<T>::Zero()
```

最终残差范数 ‖Ax−b‖₂。

#### `IterativeSolveResult::Iterations`（字段）

```cpp
SizeType Iterations
```

实际迭代次数。

#### `IterativeSolveResult::Converged`（字段）

```cpp
bool Converged = false
```

是否达到容差。

#### `SparseSolverKind`（类型）

```cpp
enum class SparseSolverKind : UInt8 {
```

迭代求解器种类。

#### `ConjugateGradient`（枚举值）

```cpp
ConjugateGradient
```

共轭梯度（要求对称正定）。

#### `Jacobi`（枚举值）

```cpp
Jacobi
```

Jacobi 迭代。

#### `GaussSeidel`（枚举值）

```cpp
GaussSeidel
```

Gauss-Seidel 迭代。

#### `SparseMatrix`（类型）

```cpp
class SparseMatrix final {
```

压缩稀疏行（CSR）矩阵。

#### `SparseMatrix::SparseMatrix`（方法）

```cpp
SparseMatrix()
```

构造空矩阵。

#### `SparseMatrix::FromDense`（方法）

```cpp
static SparseMatrix FromDense(const Matrix<T>& dense)
```

由稠密矩阵构造（零值跳过）。

- 参数 `dense`：稠密矩阵。
- 返回：CSR 矩阵。
#### `SparseMatrix::FromTriplets`（方法）

```cpp
static SparseMatrix FromTriplets( SizeType rows, SizeType columns, const Collections::List<SparseEntry<T>>& entries)
```

由三元组构造，重复坐标累加。

- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `entries`：非零三元组。
- 返回：CSR 矩阵。
#### `SparseMatrix::RowCount`（方法）

```cpp
SizeType RowCount() const noexcept
```

行数。

- 返回：行数。
#### `SparseMatrix::ColumnCount`（方法）

```cpp
SizeType ColumnCount() const noexcept
```

列数。

- 返回：列数。
#### `SparseMatrix::NonZeroCount`（方法）

```cpp
SizeType NonZeroCount() const noexcept
```

显式存储的非零元个数。

- 返回：非零元数。
#### `SparseMatrix::At`（方法）

```cpp
T At(SizeType row, SizeType column) const
```

读取元素（未存储时返回 0）。

- 参数 `row`：行。
- 参数 `column`：列。
- 返回：元素值。
#### `SparseMatrix::Diagonal`（方法）

```cpp
T Diagonal(SizeType row) const
```

对角线元素。

- 参数 `row`：行下标。
- 返回：A(row,row)。
#### `SparseMatrix::Multiply`（方法）

```cpp
Collections::List<T> Multiply( const Collections::List<T>& vector) const
```

矩阵乘向量 y = A·x。

- 参数 `vector`：输入向量。
- 返回：结果向量。
#### `SparseMatrix::OffDiagonalDot`（方法）

```cpp
T OffDiagonalDot(SizeType row, const std::vector<T>& vector) const
```

计算某行与向量的点积（不含对角项）。

- 参数 `row`：行。
- 参数 `vector`：向量。
- 返回：Σ_{j≠row} A(row,j)·x[j]。
#### `SparseLinearSystems`（类型）

```cpp
class SparseLinearSystems final {
```

稀疏迭代求解器静态门面。

#### `SparseLinearSystems::ConjugateGradient`（方法）

```cpp
static IterativeSolveResult<T> ConjugateGradient( const SparseMatrix<T>& matrix, const Collections::List<T>& right, T tolerance = ScalarTraits<T>::FromDouble(1e-10), SizeType maxIterations = 1000)
```

共轭梯度法（要求对称正定）。

- 参数 `matrix`：系数矩阵。
- 参数 `right`：右端向量。
- 参数 `tolerance`：相对残差容差。
- 参数 `maxIterations`：最大迭代次数。
- 返回：求解结果。
#### `SparseLinearSystems::Jacobi`（方法）

```cpp
static IterativeSolveResult<T> Jacobi( const SparseMatrix<T>& matrix, const Collections::List<T>& right, T tolerance = ScalarTraits<T>::FromDouble(1e-10), SizeType maxIterations = 1000)
```

Jacobi 迭代。

- 参数 `matrix`：系数矩阵。
- 参数 `right`：右端向量。
- 参数 `tolerance`：相对残差容差。
- 参数 `maxIterations`：最大迭代次数。
- 返回：求解结果。
#### `SparseLinearSystems::GaussSeidel`（方法）

```cpp
static IterativeSolveResult<T> GaussSeidel( const SparseMatrix<T>& matrix, const Collections::List<T>& right, T tolerance = ScalarTraits<T>::FromDouble(1e-10), SizeType maxIterations = 1000)
```

Gauss-Seidel 迭代（就地更新，使用最新分量）。

- 参数 `matrix`：系数矩阵。
- 参数 `right`：右端向量。
- 参数 `tolerance`：相对残差容差。
- 参数 `maxIterations`：最大迭代次数。
- 返回：求解结果。
#### `SparseLinearSystems::Solve`（方法）

```cpp
static IterativeSolveResult<T> Solve( const SparseMatrix<T>& matrix, const Collections::List<T>& right, SparseSolverKind kind, T tolerance = ScalarTraits<T>::FromDouble(1e-10), SizeType maxIterations = 1000)
```

按种类分派求解。

- 参数 `matrix`：系数矩阵。
- 参数 `right`：右端向量。
- 参数 `kind`：求解器种类。
- 参数 `tolerance`：相对残差容差。
- 参数 `maxIterations`：最大迭代次数。
- 返回：求解结果。
## ASL/Mathematics/SparseRecovery.h

#### `SparseRecoveryResult`（类型）

```cpp
struct SparseRecoveryResult {
```

稀疏恢复的结果（OMP / ISTA / FISTA 共用）。

#### `SparseRecoveryResult::Signal`（字段）

```cpp
Matrix<T> Signal
```

恢复出的信号（n×1 列向量）。

#### `SparseRecoveryResult::Support`（字段）

```cpp
Collections::List<SizeType> Support
```

支撑集（非零分量的下标，升序）。

#### `SparseRecoveryResult::Iterations`（字段）

```cpp
SizeType Iterations
```

迭代次数（OMP 是选取的原子数）。

#### `SparseRecoveryResult::Success`（字段）

```cpp
bool Success = false
```

是否成功。

#### `SparseRecoveryResult::Error`（字段）

```cpp
String Error
```

失败原因（成功时为空）。

#### `MatrixCompletionResult`（类型）

```cpp
struct MatrixCompletionResult {
```

矩阵补全的结果。

#### `MatrixCompletionResult::Completed`（字段）

```cpp
Matrix<T> Completed
```

补全后的矩阵（与输入同形状）。

#### `MatrixCompletionResult::Iterations`（字段）

```cpp
SizeType Iterations
```

迭代次数。

#### `MatrixCompletionResult::NumericalRank`（字段）

```cpp
SizeType NumericalRank
```

补全矩阵的数值秩（奇异值 > tolerance · 最大奇异值的个数）。

#### `MatrixCompletionResult::Success`（字段）

```cpp
bool Success = false
```

是否成功。

#### `MatrixCompletionResult::Error`（字段）

```cpp
String Error
```

失败原因（成功时为空）。

#### `OmpOptions`（类型）

```cpp
struct OmpOptions {
```

OMP 的参数。

#### `OmpOptions::Sparsity`（字段）

```cpp
SizeType Sparsity = 1
```

目标稀疏度 K（必须 ≥ 1 且 ≤ min(m, n)）。

#### `OmpOptions::Tolerance`（字段）

```cpp
Float64 Tolerance = 1e-10
```

相对残差低于此值时提前停止。

#### `OmpOptions::StagnationTolerance`（字段）

```cpp
Float64 StagnationTolerance = 1e-14
```

残差改善量低于此值时提前停止（避免在数值地板上下反复选原子）。

#### `IterativeShrinkageOptions`（类型）

```cpp
struct IterativeShrinkageOptions {
```

ISTA / FISTA 的参数。

#### `IterativeShrinkageOptions::Lambda`（字段）

```cpp
Float64 Lambda = 0.0
```

正则化强度 λ；≤ 0 表示按 0.01·‖Aᵀb‖∞ 自动确定。

#### `IterativeShrinkageOptions::MaximumIterations`（字段）

```cpp
SizeType MaximumIterations = 2000
```

最大迭代数。

#### `IterativeShrinkageOptions::Tolerance`（字段）

```cpp
Float64 Tolerance = 1e-10
```

相对参数变化低于此值时判为收敛。

#### `IterativeShrinkageOptions::Accelerated`（字段）

```cpp
bool Accelerated = true
```

是否使用 Nesterov 加速（FISTA）；false 表示纯 ISTA。

#### `IterativeShrinkageOptions::RestartThreshold`（字段）

```cpp
Float64 RestartThreshold = 1e-12
```

循环检测：动量法在 λ 很小时会周期性振荡，需要额外的回退判据。

#### `MatrixCompletionOptions`（类型）

```cpp
struct MatrixCompletionOptions {
```

矩阵补全的参数。

#### `MatrixCompletionOptions::Lambda`（字段）

```cpp
Float64 Lambda = 0.0
```

正则化强度 λ；≤ 0 表示按 0.01·(观测元素均方根) 自动确定。

#### `MatrixCompletionOptions::MaximumIterations`（字段）

```cpp
SizeType MaximumIterations = 500
```

最大迭代数。

#### `MatrixCompletionOptions::Tolerance`（字段）

```cpp
Float64 Tolerance = 1e-9
```

相对变化低于此值时判为收敛。

#### `MatrixCompletionOptions::RankTolerance`（字段）

```cpp
Float64 RankTolerance = 1e-9
```

判定数值秩时的相对奇异值阈值。

#### `SparseRecovery`（类型）

```cpp
class SparseRecovery final {
```

稀疏恢复的静态方法集合。

#### `SparseRecovery::SoftThreshold`（方法）

```cpp
static T SoftThreshold(T value, T threshold) noexcept
```

软阈值算子 S_λ(x)：|x| ≤ λ 时归零，否则朝零收缩 λ。

- 参数 `value`：输入值。
- 参数 `threshold`：阈值 λ（应 ≥ 0）。
- 返回：软阈值结果；这是 L1 范数的近端算子。
#### `SparseRecovery::OrthogonalMatchingPursuit`（方法）

```cpp
static SparseRecoveryResult<T> OrthogonalMatchingPursuit( const Matrix<T>& a, const Matrix<T>& b, const OmpOptions& options)
```

正交匹配追踪（Orthogonal Matching Pursuit）。

- 参数 `a`：测量矩阵 m×n（m 可以远小于 n）。
- 参数 `b`：观测向量 m×1。
- 参数 `options`：稀疏度与停止条件。
- 返回：恢复信号、支撑集、迭代数与相对残差。
- 说明：每步选出与残差相关性最大的列，然后在已选列上重解最小二乘 —— 「重解」这一步是「正交」的含义：残差始终与已选列张成的子空间正交， 因此同一个原子不会被选两次。
#### `SparseRecovery::IterativeShrinkage`（方法）

```cpp
static SparseRecoveryResult<T> IterativeShrinkage( const Matrix<T>& a, const Matrix<T>& b, const IterativeShrinkageOptions& options)
```

迭代软阈值（ISTA / FISTA）解 min ½‖Ax−b‖² + λ‖x‖₁。

- 参数 `a`：测量矩阵 m×n。
- 参数 `b`：观测向量 m×1。
- 参数 `options`：λ、迭代上限、是否加速。
- 返回：恢复信号与残差。
#### `SparseRecovery::CompleteMatrix`（方法）

```cpp
static MatrixCompletionResult<T> CompleteMatrix( const Matrix<T>& observed, const Matrix<T>& mask, const MatrixCompletionOptions& options)
```

低秩矩阵补全（奇异值软阈值 + 观测位置回填）。

- 参数 `observed`：观测矩阵；未观测位置的值会被忽略。
- 参数 `mask`：同形状的掩码，非零表示该位置已观测。
- 参数 `options`：λ、迭代上限、秩判定阈值。
- 返回：补全矩阵、迭代数、观测残差与数值秩。
#### `OrthogonalMatchingPursuit`（方法）

```cpp
SparseRecoveryResult<T> SparseRecovery<T>::OrthogonalMatchingPursuit( const Matrix<T>& a, const Matrix<T>& b, const OmpOptions& options)
```

函数 `OrthogonalMatchingPursuit`：按参数完成对应操作。

- 参数 `a`：输入参数 `a`。
- 参数 `b`：输入参数 `b`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `IterativeShrinkage`（方法）

```cpp
SparseRecoveryResult<T> SparseRecovery<T>::IterativeShrinkage( const Matrix<T>& a, const Matrix<T>& b, const IterativeShrinkageOptions& options)
```

函数 `IterativeShrinkage`：按参数完成对应操作。

- 参数 `a`：输入参数 `a`。
- 参数 `b`：输入参数 `b`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `CompleteMatrix`（方法）

```cpp
MatrixCompletionResult<T> SparseRecovery<T>::CompleteMatrix( const Matrix<T>& observed, const Matrix<T>& mask, const MatrixCompletionOptions& options)
```

函数 `CompleteMatrix`：按参数完成对应操作。

- 参数 `observed`：输入参数 `observed`。
- 参数 `mask`：输入参数 `mask`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
## ASL/Mathematics/SpecialFunctions.h

#### `SpecialFunctions`（类型）

```cpp
class SpecialFunctions final {
```

特殊函数静态门面。

#### `SpecialFunctions::Gamma`（方法）

```cpp
static Float64 Gamma(Float64 x) noexcept
```

Gamma 函数 Γ(x)。

- 参数 `x`：实参。
- 返回：Γ(x)；非正整数处返回 NaN。
#### `SpecialFunctions::LogGamma`（方法）

```cpp
static Float64 LogGamma(Float64 x) noexcept
```

LogGamma：log|Γ(x)|，大 x 不会先溢出成 inf。

- 参数 `x`：实参，必须为正。
- 返回：log Γ(x)。
#### `SpecialFunctions::Digamma`（方法）

```cpp
static Float64 Digamma(Float64 x) noexcept
```

Digamma：ψ(x) = d/dx log Γ(x)。

- 参数 `x`：实参。
- 返回：ψ(x)；非正整数处返回 NaN。
#### `SpecialFunctions::Beta`（方法）

```cpp
static Float64 Beta(Float64 a, Float64 b) noexcept
```

Beta 函数 B(a,b)。

- 参数 `a`：参数 a，必须为正。
- 参数 `b`：参数 b，必须为正。
- 返回：B(a,b)。
#### `SpecialFunctions::LogBeta`（方法）

```cpp
static Float64 LogBeta(Float64 a, Float64 b) noexcept
```

log B(a,b)。

- 参数 `a`：参数 a。
- 参数 `b`：参数 b。
- 返回：log B(a,b)。
#### `SpecialFunctions::Erf`（方法）

```cpp
static Float64 Erf(Float64 x) noexcept
```

误差函数 erf(x)。

- 参数 `x`：实参。
- 返回：erf(x)。
#### `SpecialFunctions::Erfc`（方法）

```cpp
static Float64 Erfc(Float64 x) noexcept
```

互补误差函数 erfc(x)。

- 参数 `x`：实参。
- 返回：erfc(x)。
#### `SpecialFunctions::NormalCdf`（方法）

```cpp
static Float64 NormalCdf(Float64 x) noexcept
```

标准正态分布累积分布函数 Φ(x)。

- 参数 `x`：实参。
- 返回：P(Z <= x)。
#### `SpecialFunctions::NormalQuantile`（方法）

```cpp
static Float64 NormalQuantile(Float64 probability) noexcept
```

标准正态分位数 Φ⁻¹(p)（Acklam 有理近似 + Halley 精修）。

- 参数 `probability`：概率 p，必须在 (0,1)。
- 返回：分位数；端点返回 ±∞，非法输入返回 NaN。
#### `SpecialFunctions::InverseErf`（方法）

```cpp
static Float64 InverseErf(Float64 probability) noexcept
```

反误差函数 erf⁻¹(p)。

- 参数 `probability`：概率 p，必须在 (-1,1)。
- 返回：erf⁻¹(p)。
#### `SpecialFunctions::RegularizedLowerGammaP`（方法）

```cpp
static Float64 RegularizedLowerGammaP(Float64 a, Float64 x) noexcept
```

正则化下不完全 gamma P(a,x) = γ(a,x)/Γ(a)。

- 参数 `a`：形状参数，必须为正。
- 参数 `x`：积分上限，必须非负。
- 返回：[0,1] 概率。
#### `SpecialFunctions::RegularizedBetaI`（方法）

```cpp
static Float64 RegularizedBetaI(Float64 a, Float64 b, Float64 x) noexcept
```

正则化不完全 beta I_x(a,b)。

- 参数 `a`：参数 a，必须为正。
- 参数 `b`：参数 b，必须为正。
- 参数 `x`：积分上限，必须在 [0,1]。
- 返回：[0,1] 概率。
#### `SpecialFunctions::Softplus`（方法）

```cpp
static Float64 Softplus(Float64 x) noexcept
```

softplus(x) = log(1 + e^x)，大 x 不溢出。

- 参数 `x`：实参。
- 返回：softplus(x)。
#### `SpecialFunctions::LogSumExp`（方法）

```cpp
static Float64 LogSumExp(Float64 a, Float64 b) noexcept
```

log(e^a + e^b)，避免分别取指数导致的溢出。

- 参数 `a`：第一个对数尺度值。
- 参数 `b`：第二个对数尺度值。
- 返回：log(e^a + e^b)。
## ASL/Mathematics/SpecialMatrices.h

#### `ToeplitzMatrix`（类型）

```cpp
class ToeplitzMatrix final {
```

Toeplitz 矩阵（常数对角线）：T(i,j) 只依赖 j−i。

- 类型参数 `T`：元素类型。
#### `ToeplitzMatrix::ToeplitzMatrix`（方法）

```cpp
ToeplitzMatrix()
```

构造空矩阵。

#### `ToeplitzMatrix::ToeplitzMatrix`（方法）

```cpp
ToeplitzMatrix(const Collections::List<T>& firstColumn, const Collections::List<T>& firstRow) : firstColumn_(firstColumn.Count()) , firstRow_(firstRow.Count())
```

由首列与首行构造（两者的首元素必须相等）。

- 参数 `firstColumn`：首列，长度 n。
- 参数 `firstRow`：首行，长度 n。
#### `ToeplitzMatrix::Symmetric`（方法）

```cpp
static ToeplitzMatrix Symmetric(const Collections::List<T>& diagonal)
```

由"对称 Toeplitz"构造（首行等于首列转置）。

- 参数 `diagonal`：从对角线开始向下的元素，长度 n。
- 返回：对称 Toeplitz 矩阵。
#### `ToeplitzMatrix::Size`（方法）

```cpp
SizeType Size() const noexcept
```

阶数。

- 返回：n。
#### `ToeplitzMatrix::At`（方法）

```cpp
T At(SizeType row, SizeType column) const
```

读取元素 T(i,j)。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：元素值。
#### `ToeplitzMatrix::Trace`（方法）

```cpp
T Trace() const
```

迹（对角线元素之和）。

- 返回：Σ T(i,i)。
#### `ToeplitzMatrix::ToDense`（方法）

```cpp
Matrix<T> ToDense() const
```

展开成稠密矩阵。

- 返回：n×n 矩阵。
#### `ToeplitzMatrix::Multiply`（方法）

```cpp
Collections::List<T> Multiply(const Collections::List<T>& vector) const
```

矩阵向量乘（O(n²)，不展开成稠密矩阵）。

- 参数 `vector`：长度 n 的向量。
- 返回：长度 n 的结果向量。
#### `CirculantMatrix`（类型）

```cpp
class CirculantMatrix final {
```

循环矩阵：第 i 行是首行的 i 次循环右移。

- 类型参数 `T`：元素类型。
#### `CirculantMatrix::CirculantMatrix`（方法）

```cpp
CirculantMatrix()
```

构造空矩阵。

#### `CirculantMatrix::CirculantMatrix`（方法）

```cpp
explicit CirculantMatrix(const Collections::List<T>& firstRow) : firstRow_(firstRow.Count())
```

由首行构造。

- 参数 `firstRow`：首行，长度 n。
#### `CirculantMatrix::Size`（方法）

```cpp
SizeType Size() const noexcept
```

阶数。

- 返回：n。
#### `CirculantMatrix::At`（方法）

```cpp
T At(SizeType row, SizeType column) const
```

读取元素 C(i,j) = c[(j − i) mod n]。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：元素值。
#### `CirculantMatrix::Trace`（方法）

```cpp
T Trace() const
```

迹：n·c₀。

- 返回：Σ C(i,i)。
#### `CirculantMatrix::ToDense`（方法）

```cpp
Matrix<T> ToDense() const
```

展开成稠密矩阵。

- 返回：n×n 矩阵。
#### `CirculantMatrix::Multiply`（方法）

```cpp
Collections::List<T> Multiply(const Collections::List<T>& vector) const
```

矩阵向量乘（循环卷积，O(n²)）。

- 参数 `vector`：长度 n 的向量。
- 返回：长度 n 的结果向量。
#### `VandermondeMatrix`（类型）

```cpp
class VandermondeMatrix final {
```

Vandermonde 矩阵：V(i,j) = xᵢʲ（j 从 0 起）。

- 类型参数 `T`：元素类型。
#### `VandermondeMatrix::VandermondeMatrix`（方法）

```cpp
VandermondeMatrix()
```

构造空矩阵。

#### `VandermondeMatrix::VandermondeMatrix`（方法）

```cpp
explicit VandermondeMatrix(const Collections::List<T>& nodes) : nodes_(nodes.Count())
```

由节点构造。

- 参数 `nodes`：节点 x₀..x_{n−1}（应互不相同，否则矩阵奇异）。
#### `VandermondeMatrix::Size`（方法）

```cpp
SizeType Size() const noexcept
```

阶数。

- 返回：n。
#### `VandermondeMatrix::At`（方法）

```cpp
T At(SizeType row, SizeType column) const
```

读取元素 V(i,j) = xᵢʲ。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：元素值。
#### `VandermondeMatrix::ToDense`（方法）

```cpp
Matrix<T> ToDense() const
```

展开成稠密矩阵。

- 返回：n×n 矩阵。
#### `VandermondeMatrix::Determinant`（方法）

```cpp
T Determinant() const
```

闭式行列式 ∏_{i<j}(xⱼ − xᵢ)。只用减法和乘法，因此对 int / BigInt / Rational 也是精确结果。

- 返回：行列式。
#### `VandermondeMatrix::Solve`（方法）

```cpp
Collections::List<T> Solve(const Collections::List<T>& values) const
```

解 V·c = values，返回升幂系数 c₀..c_{n−1}（即过点的插值多项式）。 用 Newton 差商 + 逐次乘 (x − xᵢ) 展开，O(n²)，要求可除标量。

- 参数 `values`：每个节点上的函数值。
- 返回：升幂系数。
#### `HilbertMatrix`（类型）

```cpp
class HilbertMatrix final {
```

Hilbert 矩阵：H(i,j) = 1/(i+j+1)，条件数随 n 指数增长。

- 类型参数 `T`：元素类型。
#### `HilbertMatrix::HilbertMatrix`（方法）

```cpp
HilbertMatrix()
```

构造空矩阵。

#### `HilbertMatrix::HilbertMatrix`（方法）

```cpp
explicit HilbertMatrix(SizeType order) : size_(order)
```

构造 n 阶 Hilbert 矩阵。

- 参数 `order`：阶数。
#### `HilbertMatrix::Size`（方法）

```cpp
SizeType Size() const noexcept
```

阶数。

- 返回：n。
#### `HilbertMatrix::At`（方法）

```cpp
T At(SizeType row, SizeType column) const
```

读取元素 H(i,j) = 1/(i+j+1)。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：元素值。
#### `HilbertMatrix::ToDense`（方法）

```cpp
Matrix<T> ToDense() const
```

展开成稠密矩阵。

- 返回：n×n 矩阵。
#### `HilbertMatrix::Trace`（方法）

```cpp
T Trace() const
```

迹。

- 返回：Σ 1/(2i+1)。
#### `HilbertMatrix::IsSymmetric`（方法）

```cpp
bool IsSymmetric() const noexcept
```

是否对称（Hilbert 矩阵恒对称）。

- 返回：恒为 true。
## ASL/Mathematics/Spline.h

#### `BezierCurve`（类型）

```cpp
class BezierCurve final {
```

任意阶 Bezier 曲线（二维点，de Casteljau 求值）。

#### `BezierCurve::ControlPoints`（字段）

```cpp
Collections::List<Numerics::Vector2> ControlPoints
```

控制点列表（至少 2 个）。

#### `BezierCurve::BezierCurve`（方法）

```cpp
BezierCurve()
```

提供 `BezierCurve` 相关的功能；具体语义见实现。

#### `BezierCurve::BezierCurve`（方法）

```cpp
explicit BezierCurve(const Collections::List<Numerics::Vector2>& points) : ControlPoints(points)
```

由控制点列表构造。

- 参数 `points`：控制点。
#### `BezierCurve::PointCount`（方法）

```cpp
SizeType PointCount() const noexcept
```

控制点数量（阶数 = 数量 - 1）。

- 返回：控制点数。
#### `BezierCurve::Evaluate`（方法）

```cpp
Numerics::Vector2 Evaluate(float t) const
```

在参数 t 处求值（de Casteljau）。

- 参数 `t`：参数 0..1。
- 返回：曲线点。
#### `BezierCurve::Tangent`（方法）

```cpp
Numerics::Vector2 Tangent(float t) const
```

一阶导数（导曲线在 t 处的值 × n）。

- 参数 `t`：参数 0..1。
- 返回：切向量。
#### `CatmullRomSpline`（类型）

```cpp
class CatmullRomSpline final {
```

均匀参数化 Catmull-Rom 样条（过控制点，端点重复首尾）。

#### `CatmullRomSpline::ControlPoints`（字段）

```cpp
Collections::List<Numerics::Vector2> ControlPoints
```

控制点列表（至少 2 个）。

#### `CatmullRomSpline::Tension`（字段）

```cpp
float Tension = 0.0f
```

张力系数（0 = 标准 Catmull-Rom）。

#### `CatmullRomSpline::CatmullRomSpline`（方法）

```cpp
CatmullRomSpline()
```

提供 `CatmullRomSpline` 相关的功能；具体语义见实现。

#### `CatmullRomSpline::CatmullRomSpline`（方法）

```cpp
explicit CatmullRomSpline(const Collections::List<Numerics::Vector2>& points) : ControlPoints(points)
```

由控制点构造。

- 参数 `points`：控制点（≥2）。
#### `CatmullRomSpline::SegmentCount`（方法）

```cpp
SizeType SegmentCount() const
```

段数（= 控制点数 - 1；端点重复）。

- 返回：段数。
#### `CatmullRomSpline::Evaluate`（方法）

```cpp
Numerics::Vector2 Evaluate(float t) const
```

在整体参数 t ∈ [0, 段数] 处求值。

- 参数 `t`：整体参数（整数部分 = 段下标）。
- 返回：曲线点。
## ASL/Mathematics/StatisticalInference.h

#### `TTestResult`（类型）

```cpp
struct TTestResult {
```

t 检验结果。

#### `TTestResult::Statistic`（字段）

```cpp
Float64 Statistic = 0.0
```

t 统计量。

#### `TTestResult::DegreesOfFreedom`（字段）

```cpp
Float64 DegreesOfFreedom = 0.0
```

自由度。

#### `TTestResult::TwoTailedPValue`（字段）

```cpp
Float64 TwoTailedPValue = 1.0
```

双尾 p 值。

#### `ConfidenceInterval`（类型）

```cpp
struct ConfidenceInterval {
```

置信区间。

#### `ConfidenceInterval::Lower`（字段）

```cpp
Float64 Lower = 0.0
```

下界。

#### `ConfidenceInterval::Upper`（字段）

```cpp
Float64 Upper = 0.0
```

上界。

#### `ConfidenceInterval::Center`（字段）

```cpp
Float64 Center = 0.0
```

点估计（样本均值）。

#### `RequirePair`（方法）

```cpp
inline void RequirePair(const Collections::List<Float64>& first, const Collections::List<Float64>& second, SizeType minimum)
```

校验两个样本非空且等长。

- 参数 `first`：样本 A。
- 参数 `second`：样本 B。
- 参数 `minimum`：最少样本数。
#### `Mean`（方法）

```cpp
inline Float64 Mean(const Collections::List<Float64>& values) noexcept
```

样本均值。

- 参数 `values`：样本。
- 返回：均值。
#### `SampleVariance`（方法）

```cpp
inline Float64 SampleVariance( const Collections::List<Float64>& values) noexcept
```

样本方差（n−1 分母）。

- 参数 `values`：样本。
- 返回：方差。
#### `TwoTailedPValue`（方法）

```cpp
inline Float64 TwoTailedPValue(Float64 statistic, Float64 degreesOfFreedom) noexcept
```

由 t 统计量与自由度算双尾 p 值。

- 参数 `statistic`：t 值。
- 参数 `degreesOfFreedom`：自由度。
- 返回：双尾 p 值。
#### `StatisticalInference`（类型）

```cpp
class StatisticalInference final {
```

统计推断静态门面。

#### `StatisticalInference::Covariance`（方法）

```cpp
static Float64 Covariance(const Collections::List<Float64>& first, const Collections::List<Float64>& second, bool sample = true)
```

协方差（默认样本口径）。

- 参数 `first`：变量 A。
- 参数 `second`：变量 B。
- 参数 `sample`：true 用 n−1，false 用 n。
- 返回：协方差。
#### `StatisticalInference::PearsonCorrelation`（方法）

```cpp
static Float64 PearsonCorrelation( const Collections::List<Float64>& first, const Collections::List<Float64>& second)
```

Pearson 积差相关系数。

- 参数 `first`：变量 A。
- 参数 `second`：变量 B。
- 返回：[-1,1] 相关系数；常量列为 0。
#### `StatisticalInference::Ranks`（方法）

```cpp
static Collections::List<Float64> Ranks( const Collections::List<Float64>& values)
```

带并列修正的平均秩（1-based）。

- 参数 `values`：样本。
- 返回：秩列表。
#### `StatisticalInference::SpearmanRankCorrelation`（方法）

```cpp
static Float64 SpearmanRankCorrelation( const Collections::List<Float64>& first, const Collections::List<Float64>& second)
```

Spearman 秩相关系数（含并列平均秩）。

- 参数 `first`：变量 A。
- 参数 `second`：变量 B。
- 返回：[-1,1] 秩相关。
#### `StatisticalInference::Quantile`（方法）

```cpp
static Float64 Quantile(const Collections::List<Float64>& values, Float64 probability)
```

R type 7 分位数（会复制并排序，不修改入参）。

- 参数 `values`：样本。
- 参数 `probability`：概率 p，自动夹到 [0,1]。
- 返回：分位数。
#### `StatisticalInference::Median`（方法）

```cpp
static Float64 Median(const Collections::List<Float64>& values)
```

中位数。

- 参数 `values`：样本。
- 返回：中位数。
#### `StatisticalInference::InterquartileRange`（方法）

```cpp
static Float64 InterquartileRange( const Collections::List<Float64>& values)
```

四分位距 IQR = Q3 − Q1。

- 参数 `values`：样本。
- 返回：四分位距。
#### `StatisticalInference::CovarianceMatrix`（方法）

```cpp
static Collections::List<Collections::List<Float64>> CovarianceMatrix( const Collections::List<Collections::List<Float64>>& columns)
```

协方差矩阵（外层为变量，内层为观测）。

- 参数 `columns`：列式数据，每列观测数必须一致。
- 返回：方阵，[i][j] 为第 i、j 列的样本协方差。
#### `StatisticalInference::CorrelationMatrix`（方法）

```cpp
static Collections::List<Collections::List<Float64>> CorrelationMatrix( const Collections::List<Collections::List<Float64>>& columns)
```

相关矩阵（对角线为 1，常量列为 0）。

- 参数 `columns`：列式数据。
- 返回：相关矩阵。
#### `StatisticalInference::OneSampleTTest`（方法）

```cpp
static TTestResult OneSampleTTest( const Collections::List<Float64>& sample, Float64 hypothesizedMean)
```

单样本 t 检验（双侧）。

- 参数 `sample`：样本。
- 参数 `hypothesizedMean`：假设的总体均值。
- 返回：t 统计量、自由度、双尾 p 值。
#### `StatisticalInference::WelchTTest`（方法）

```cpp
static TTestResult WelchTTest( const Collections::List<Float64>& first, const Collections::List<Float64>& second)
```

Welch 两样本 t 检验（不假设方差齐性）。

- 参数 `first`：样本 A。
- 参数 `second`：样本 B。
- 返回：t 统计量、Welch 自由度、双尾 p 值。
#### `StatisticalInference::ChiSquarePValue`（方法）

```cpp
static Float64 ChiSquarePValue(Float64 statistic, Float64 degreesOfFreedom) noexcept
```

卡方分布上尾概率 P(χ²_df > statistic)。

- 参数 `statistic`：卡方统计量，非负。
- 参数 `degreesOfFreedom`：自由度，正数。
- 返回：上尾 p 值。
#### `StatisticalInference::KolmogorovSmirnovStatistic`（方法）

```cpp
static Float64 KolmogorovSmirnovStatistic( const Collections::List<Float64>& first, const Collections::List<Float64>& second)
```

两样本 Kolmogorov–Smirnov 统计量（经验分布最大差）。

- 参数 `first`：样本 A。
- 参数 `second`：样本 B。
- 返回：[0,1] 的 D 统计量。
#### `StatisticalInference::BootstrapMeanInterval`（方法）

```cpp
static ConfidenceInterval BootstrapMeanInterval( const Collections::List<Float64>& sample, SizeType iterations = 2000, Float64 confidence = 0.95, UInt32 seed = 42)
```

百分位 Bootstrap 均值置信区间（有放回重采样）。

- 参数 `sample`：原始样本。
- 参数 `iterations`：重采样次数。
- 参数 `confidence`：置信水平，如 0.95。
- 参数 `seed`：随机种子。
- 返回：置信区间与样本均值。
#### `StatisticalInference::KernelDensityEstimate`（方法）

```cpp
static Float64 KernelDensityEstimate( const Collections::List<Float64>& sample, Float64 x, Float64 bandwidth = 1.0) noexcept
```

高斯核密度估计。

- 参数 `sample`：样本。
- 参数 `x`：求值点。
- 参数 `bandwidth`：带宽，必须为正。
- 返回：密度估计。
#### `StatisticalInference::ShannonEntropy`（方法）

```cpp
static Float64 ShannonEntropy( const Collections::List<Float64>& probabilities) noexcept
```

香农熵（自然对数，忽略非正概率）。

- 参数 `probabilities`：概率列表。
- 返回：熵（nat）。
## ASL/Mathematics/Statistics.h

#### `SortedCopy`（方法）

```cpp
Collections::List<T> SortedCopy(Collections::Span<const T> values)
```

把 Span 复制成可排序的 List。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：已排序的副本。
#### `RequireNotEmpty`（方法）

```cpp
inline void RequireNotEmpty(SizeType count, const char* operation)
```

要求序列非空。

- 参数 `count`：元素个数。
- 参数 `operation`：用于报错的操作名。
#### `Mean`（方法）

```cpp
T Mean(Collections::Span<const T> values)
```

算术平均值。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sum`（方法）

```cpp
T Sum(Collections::Span<const T> values)
```

求和。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MinValue`（方法）

```cpp
T MinValue(Collections::Span<const T> values)
```

最小值（空序列返回 quiet_NaN）。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MaxValue`（方法）

```cpp
T MaxValue(Collections::Span<const T> values)
```

最大值（空序列返回 quiet_NaN）。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range`（方法）

```cpp
T Range(Collections::Span<const T> values)
```

极差（最大值 − 最小值）。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Variance`（方法）

```cpp
T Variance(Collections::Span<const T> values, bool sample = true)
```

方差（默认样本口径，除以 n−1）。

- 参数 `values`：输入序列。
- 参数 `sample`：true 为样本方差，false 为总体方差。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StandardDeviation`（方法）

```cpp
T StandardDeviation(Collections::Span<const T> values, bool sample = true)
```

标准差（默认样本口径）。

- 参数 `values`：输入序列。
- 参数 `sample`：true 为样本标准差。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Median`（方法）

```cpp
T Median(Collections::Span<const T> values)
```

中位数（等价于 `Quantile(values, 0.5)`）。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Quantile`（方法）

```cpp
T Quantile(Collections::Span<const T> values, double quantile)
```

分位数（R type 7 / numpy 线性插值口径）。

- 参数 `values`：输入序列。
- 参数 `quantile`：分位点，取值 [0,1]。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Skewness`（方法）

```cpp
T Skewness(Collections::Span<const T> values)
```

偏度（调整/无偏口径，对应 Excel SKEW、scipy skew(bias=False)）。 需要至少 3 个样本。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Kurtosis`（方法）

```cpp
T Kurtosis(Collections::Span<const T> values)
```

超额峰度（调整/无偏口径，对应 Excel KURT、scipy kurtosis(fisher=True, bias=False)）。 需要至少 4 个样本。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Covariance`（方法）

```cpp
T Covariance(Collections::Span<const T> x, Collections::Span<const T> y, bool sample = true)
```

协方差（默认样本口径）。

- 参数 `x`：第一组观测。
- 参数 `y`：第二组观测。
- 参数 `sample`：true 为样本协方差。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Correlation`（方法）

```cpp
T Correlation(Collections::Span<const T> x, Collections::Span<const T> y)
```

Pearson 相关系数。

- 参数 `x`：第一组观测。
- 参数 `y`：第二组观测。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearFit`（类型）

```cpp
struct LinearFit {
```

一元线性回归结果。

- 类型参数 `T`：元素类型。
#### `LinearFit::Slope`（字段）

```cpp
T Slope
```

斜率。

#### `LinearFit::Intercept`（字段）

```cpp
T Intercept
```

截距。

#### `LinearFit::RSquared`（字段）

```cpp
T RSquared
```

决定系数 R²。

#### `LinearFit::Predict`（方法）

```cpp
T Predict(T x) const noexcept
```

在给定 x 处求预测值。

- 参数 `x`：自变量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearRegression`（方法）

```cpp
LinearFit<T> LinearRegression(Collections::Span<const T> x, Collections::Span<const T> y)
```

最小二乘一元线性回归 y = slope·x + intercept。

- 参数 `x`：自变量序列。
- 参数 `y`：因变量序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunningStatistics`（类型）

```cpp
class RunningStatistics {
```

流式统计量（单遍 Welford / Pébay 算法，支持合并）。

- 类型参数 `T`：元素类型。
#### `RunningStatistics::Count`（方法）

```cpp
SizeType Count() const noexcept
```

样本数。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunningStatistics::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunningStatistics::Mean`（方法）

```cpp
T Mean() const noexcept
```

均值（空时返回 NaN）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunningStatistics::Sum`（方法）

```cpp
T Sum() const noexcept
```

总和。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunningStatistics::MinValue`（方法）

```cpp
T MinValue() const noexcept
```

最小值（空时返回 NaN）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunningStatistics::MaxValue`（方法）

```cpp
T MaxValue() const noexcept
```

最大值（空时返回 NaN）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunningStatistics::Variance`（方法）

```cpp
T Variance(bool sample = true) const
```

方差（默认样本口径）。

- 参数 `sample`：true 为样本方差。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunningStatistics::StandardDeviation`（方法）

```cpp
T StandardDeviation(bool sample = true) const
```

标准差（默认样本口径）。

- 参数 `sample`：true 为样本标准差。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunningStatistics::Skewness`（方法）

```cpp
T Skewness() const
```

偏度（调整口径）。

- 返回：样本不足 3 个时返回 NaN。
#### `RunningStatistics::Kurtosis`（方法）

```cpp
T Kurtosis() const
```

超额峰度（调整口径）。

- 返回：样本不足 4 个时返回 NaN。
#### `RunningStatistics::Add`（方法）

```cpp
void Add(T value)
```

加入一个样本。

- 参数 `value`：样本值。
#### `RunningStatistics::AddRange`（方法）

```cpp
void AddRange(Collections::Span<const T> values)
```

批量加入样本。

- 参数 `values`：输入序列。
#### `RunningStatistics::Merge`（方法）

```cpp
void Merge(const RunningStatistics& other)
```

把另一个累加器合并进来（并行分块统计）。

- 参数 `other`：另一个累加器。
#### `RunningStatistics::Reset`（方法）

```cpp
void Reset() noexcept
```

清空。

#### `Mean`（方法）

```cpp
T Mean(const Collections::List<T>& values)
```

算术平均值（List 重载）。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Variance`（方法）

```cpp
T Variance(const Collections::List<T>& values, bool sample = true)
```

方差（List 重载）。

- 参数 `values`：输入序列。
- 参数 `sample`：true 为样本方差。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StandardDeviation`（方法）

```cpp
T StandardDeviation(const Collections::List<T>& values, bool sample = true)
```

标准差（List 重载）。

- 参数 `values`：输入序列。
- 参数 `sample`：true 为样本标准差。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Median`（方法）

```cpp
T Median(const Collections::List<T>& values)
```

中位数（List 重载）。

- 参数 `values`：输入序列。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Quantile`（方法）

```cpp
T Quantile(const Collections::List<T>& values, double quantile)
```

分位数（List 重载）。

- 参数 `values`：输入序列。
- 参数 `quantile`：分位点。
- 类型参数 `T`：元素类型。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Mathematics/StreamingStatistics.h

#### `ExponentialMovingAverage`（类型）

```cpp
class ExponentialMovingAverage final {
```

指数加权移动平均（EMA）。

#### `ExponentialMovingAverage::ExponentialMovingAverage`（方法）

```cpp
explicit ExponentialMovingAverage(T alpha) : alpha_(alpha)
```

按平滑系数构造。

- 参数 `alpha`：alpha，必须在 (0,1]。
#### `ExponentialMovingAverage::FromSpan`（方法）

```cpp
static ExponentialMovingAverage FromSpan(SizeType span)
```

按等效窗口跨度构造，alpha = 2 / (span + 1)。

- 参数 `span`：窗口跨度，至少 1。
- 返回：EMA 实例。
#### `ExponentialMovingAverage::Alpha`（方法）

```cpp
T Alpha() const noexcept
```

平滑系数。

- 返回：alpha。
#### `ExponentialMovingAverage::Count`（方法）

```cpp
UInt64 Count() const noexcept
```

已加入样本数。

- 返回：样本数。
#### `ExponentialMovingAverage::Value`（方法）

```cpp
T Value() const noexcept
```

当前 EMA 值（尚无样本时为 0）。

- 返回：EMA。
#### `ExponentialMovingAverage::Add`（方法）

```cpp
void Add(T sample) noexcept
```

加入一个样本。

- 参数 `sample`：样本值。
#### `ExponentialMovingAverage::Reset`（方法）

```cpp
void Reset() noexcept
```

重置状态。

#### `SlidingWindowStatistics`（类型）

```cpp
class SlidingWindowStatistics final {
```

固定容量滑动窗口统计（精确窗口语义）。

#### `SlidingWindowStatistics::SlidingWindowStatistics`（方法）

```cpp
explicit SlidingWindowStatistics(SizeType capacity) : buffer_(capacity, ScalarTraits<T>::Zero()), capacity_(capacity)
```

按容量构造。

- 参数 `capacity`：窗口容量，至少 1。
#### `SlidingWindowStatistics::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

窗口容量。

- 返回：容量。
#### `SlidingWindowStatistics::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前窗口内样本数。

- 返回：样本数。
#### `SlidingWindowStatistics::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

窗口是否已满。

- 返回：已满时 true。
#### `SlidingWindowStatistics::Sum`（方法）

```cpp
T Sum() const noexcept
```

窗口内求和。

- 返回：和。
#### `SlidingWindowStatistics::Add`（方法）

```cpp
void Add(T sample) noexcept
```

加入一个样本，超过容量时淘汰最旧样本。

- 参数 `sample`：样本值。
#### `SlidingWindowStatistics::Mean`（方法）

```cpp
T Mean() const noexcept
```

窗口内均值（空窗口为 0）。

- 返回：均值。
#### `SlidingWindowStatistics::Variance`（方法）

```cpp
T Variance() const noexcept
```

窗口内总体方差（空窗口为 0）。

- 返回：方差。
#### `SlidingWindowStatistics::StandardDeviation`（方法）

```cpp
T StandardDeviation() const noexcept
```

窗口内总体标准差。

- 返回：标准差。
#### `SlidingWindowStatistics::Minimum`（方法）

```cpp
T Minimum() const noexcept
```

窗口内最小值（空窗口为 0，O(N) 扫描）。

- 返回：最小值。
#### `SlidingWindowStatistics::Maximum`（方法）

```cpp
T Maximum() const noexcept
```

窗口内最大值（空窗口为 0，O(N) 扫描）。

- 返回：最大值。
#### `SlidingWindowStatistics::Clear`（方法）

```cpp
void Clear() noexcept
```

清空窗口。

#### `StreamingMoments`（类型）

```cpp
class StreamingMoments final {
```

Welford 在线均值 / 方差累加器，可合并两批统计。

#### `StreamingMoments::StreamingMoments`（方法）

```cpp
StreamingMoments()
```

构造空累加器。

#### `StreamingMoments::Count`（方法）

```cpp
UInt64 Count() const noexcept
```

样本数。

- 返回：样本数。
#### `StreamingMoments::Mean`（方法）

```cpp
T Mean() const noexcept
```

当前均值（无样本为 0）。

- 返回：均值。
#### `StreamingMoments::Minimum`（方法）

```cpp
T Minimum() const noexcept
```

最小值（无样本为 0）。

- 返回：最小值。
#### `StreamingMoments::Maximum`（方法）

```cpp
T Maximum() const noexcept
```

最大值（无样本为 0）。

- 返回：最大值。
#### `StreamingMoments::Variance`（方法）

```cpp
T Variance() const noexcept
```

样本方差（无偏，n-1 分母；样本不足 2 时为 0）。

- 返回：样本方差。
#### `StreamingMoments::PopulationVariance`（方法）

```cpp
T PopulationVariance() const noexcept
```

总体方差（n 分母）。

- 返回：总体方差。
#### `StreamingMoments::StandardDeviation`（方法）

```cpp
T StandardDeviation() const noexcept
```

样本标准差。

- 返回：标准差。
#### `StreamingMoments::Add`（方法）

```cpp
void Add(T sample) noexcept
```

加入一个样本。

- 参数 `sample`：样本值。
#### `StreamingMoments::Merge`（方法）

```cpp
void Merge(const StreamingMoments& other) noexcept
```

合并另一批统计（Chan 并行方差公式）。

- 参数 `other`：另一批统计。
#### `StreamingMoments::Clear`（方法）

```cpp
void Clear() noexcept
```

清空统计。

#### `P2QuantileEstimator`（类型）

```cpp
class P2QuantileEstimator final {
```

P² 单遍分位数估计器（五个标记点，O(1) 内存）。

#### `P2QuantileEstimator::P2QuantileEstimator`（方法）

```cpp
explicit P2QuantileEstimator(T quantile) : quantile_(quantile)
```

按目标分位数构造。

- 参数 `quantile`：分位数 p，必须在 (0,1)。
#### `P2QuantileEstimator::Quantile`（方法）

```cpp
T Quantile() const noexcept
```

目标分位数。

- 返回：p。
#### `P2QuantileEstimator::Count`（方法）

```cpp
UInt64 Count() const noexcept
```

已加入样本数。

- 返回：样本数。
#### `P2QuantileEstimator::IsReady`（方法）

```cpp
bool IsReady() const noexcept
```

五个标记点是否已完成初始化（样本数 >= 5）。

- 返回：已就绪时 true。
#### `P2QuantileEstimator::Add`（方法）

```cpp
void Add(T sample)
```

加入一个样本。

- 参数 `sample`：样本值。
#### `P2QuantileEstimator::Estimate`（方法）

```cpp
T Estimate() const
```

当前分位数估计值。

- 返回：估计分位数。
#### `P2QuantileEstimator::Clear`（方法）

```cpp
void Clear() noexcept
```

清空状态。

## ASL/Mathematics/SturmLiouville.h

#### `SturmSolution`（类型）

```cpp
struct SturmSolution {
```

Sturm–Liouville 问题的求解结果。

- 类型参数 `T`：标量类型（浮点）。
#### `SturmSolution::Grid`（字段）

```cpp
Collections::List<T> Grid
```

内部格点坐标（不含两端，共 GridPoints 个）。

#### `SturmSolution::EigenValues`（字段）

```cpp
Collections::List<T> EigenValues
```

最小的 EigenCount 个特征值（升序）。

#### `SturmSolution::EigenVectors`（字段）

```cpp
Matrix<T> EigenVectors
```

特征向量矩阵：第 j 列对应 EigenValues[j]，按最大分量归一化。

#### `SturmSolution::Sweeps`（字段）

```cpp
SizeType Sweeps
```

Jacobi 分解实际扫描轮数。

#### `SolveSturmLiouville`（方法）

```cpp
SturmSolution<T> SolveSturmLiouville( TP&& p, TQ&& q, TW&& w, T a, T b, SizeType gridPoints, SizeType eigenCount, SizeType maxSweeps = 100)
```

求解一维 Sturm–Liouville 特征值问题（Dirichlet 边界）。

- 参数 `p`：刚度系数 p(x)。
- 参数 `q`：势项 q(x)。
- 参数 `w`：权重 w(x)。
- 参数 `a`：左端点。
- 参数 `b`：右端点，须大于 a。
- 参数 `gridPoints`：内部格点数 N（端点另计，须 ≥ 2）。
- 参数 `eigenCount`：要求的最小特征值个数（1..N）。
- 参数 `maxSweeps`：Jacobi 最大扫描轮数。
- 类型参数 `TP`：p(x) 可调用对象（需 > 0）。
- 类型参数 `TQ`：q(x) 可调用对象。
- 类型参数 `TW`：w(x) 可调用对象（需 > 0）。
- 类型参数 `T`：标量类型（浮点）。
- 返回：特征值（升序）、特征向量与网格。
- 说明：`w=1` 时就是标准问题 `-y'' = λ y`；`[0, π]` 上解析谱为 `λₙ = n²`， `[0, L]` 上为 `λₙ = (nπ/L)²`。特征向量按最大绝对值分量归一化为 +1， 与解析解（如 sin(nπx/L)）直接比形状即可。
## ASL/Mathematics/Symbolic.h

#### `SymbolicGraph`（类型）

```cpp
class SymbolicGraph final {
```

符号表达式 DAG。

#### `SymbolicGraph::NodeId`（别名）

```cpp
using NodeId = UInt32
```

节点编号。

#### `SymbolicGraph::SymbolicWorkspace`（类型）

```cpp
struct SymbolicWorkspace final {
```

可复用的求值/梯度工作区（避免每次调用分配节点数组）。

#### `SymbolicGraph::SymbolicWorkspace::Values`（字段）

```cpp
std::vector<Float64> Values
```

节点值缓存。

#### `SymbolicGraph::SymbolicWorkspace::Adjoints`（字段）

```cpp
std::vector<Float64> Adjoints
```

反向梯度的伴随缓存。

#### `SymbolicGraph::SymbolicGraph`（方法）

```cpp
SymbolicGraph()
```

构造 `SymbolicGraph`：按参数初始化实例。

#### `SymbolicGraph::IsValid`（方法）

```cpp
bool IsValid(NodeId id) const noexcept
```

节点是否有效。

- 参数 `id`：节点编号。
- 返回：编号落在 DAG 内返回 true。
#### `SymbolicGraph::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

节点数。

- 返回：当前 DAG 的节点总数。
#### `SymbolicGraph::Constant`（方法）

```cpp
NodeId Constant(Float64 value)
```

常量。

- 参数 `value`：数值。
- 返回：常量节点。
#### `SymbolicGraph::Variable`（方法）

```cpp
NodeId Variable(UInt32 variable)
```

变量。

- 参数 `variable`：变量下标。
- 返回：变量节点。
#### `SymbolicGraph::Add`（方法）

```cpp
NodeId Add(NodeId left, NodeId right)
```

加法（含 x+0 化简与常量折叠）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果节点。
#### `SymbolicGraph::Subtract`（方法）

```cpp
NodeId Subtract(NodeId left, NodeId right)
```

减法（含 x-0、x-x 化简）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果节点。
#### `SymbolicGraph::Multiply`（方法）

```cpp
NodeId Multiply(NodeId left, NodeId right)
```

乘法（含 0/1/-1 化简与常量折叠）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果节点。
#### `SymbolicGraph::Divide`（方法）

```cpp
NodeId Divide(NodeId left, NodeId right)
```

除法（含 /1、0/x 化简）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果节点。
#### `SymbolicGraph::Power`（方法）

```cpp
NodeId Power(NodeId base, NodeId exponent)
```

乘方（含 ^0、^1 化简）。

- 参数 `base`：底数。
- 参数 `exponent`：指数。
- 返回：结果节点。
#### `SymbolicGraph::Negate`（方法）

```cpp
NodeId Negate(NodeId operand)
```

取负（含双重取负与常量折叠）。

- 参数 `operand`：操作数。
- 返回：结果节点。
#### `SymbolicGraph::Sin`（方法）

```cpp
NodeId Sin(NodeId operand)
```

正弦。

- 参数 `operand`：操作数。
- 返回：结果节点。
#### `SymbolicGraph::Cos`（方法）

```cpp
NodeId Cos(NodeId operand)
```

余弦。

- 参数 `operand`：操作数。
- 返回：结果节点。
#### `SymbolicGraph::Exp`（方法）

```cpp
NodeId Exp(NodeId operand)
```

指数。

- 参数 `operand`：操作数。
- 返回：结果节点。
#### `SymbolicGraph::Log`（方法）

```cpp
NodeId Log(NodeId operand)
```

自然对数。

- 参数 `operand`：操作数。
- 返回：结果节点。
#### `SymbolicGraph::Sqrt`（方法）

```cpp
NodeId Sqrt(NodeId operand)
```

平方根。

- 参数 `operand`：操作数。
- 返回：结果节点。
#### `SymbolicGraph::Differentiate`（方法）

```cpp
NodeId Differentiate(NodeId root, UInt32 variable)
```

符号求导。

- 参数 `root`：要求导的表达式。
- 参数 `variable`：变量下标。
- 返回：化简后的导数；输入无效时返回 InvalidNode。
#### `SymbolicGraph::Evaluate`（方法）

```cpp
Float64 Evaluate(NodeId root, const std::vector<Float64>& variables) const
```

求值。

- 参数 `root`：表达式根。
- 参数 `variables`：变量值表（缺失按 0 处理）。
- 返回：数值结果；根无效时返回 0。
#### `SymbolicGraph::Evaluate`（方法）

```cpp
Float64 Evaluate(NodeId root, const std::vector<Float64>& variables, SymbolicWorkspace& workspace) const
```

求值（复用工作区，适合热路径）。

- 参数 `root`：表达式根。
- 参数 `variables`：变量值表（缺失按 0 处理）。
- 参数 `workspace`：可复用的节点值缓存。
- 返回：数值结果；根无效时返回 0。
#### `SymbolicGraph::Gradient`（方法）

```cpp
bool Gradient(NodeId root, const std::vector<Float64>& variables, std::vector<Float64>& gradient) const
```

反向模式梯度：一次算出所有变量的偏导。

- 参数 `root`：表达式根。
- 参数 `variables`：变量值表。
- 参数 `gradient`：输出梯度（按最大变量下标 + 1 扩容）。
- 返回：成功返回 true；根无效返回 false。
#### `SymbolicGraph::Gradient`（方法）

```cpp
bool Gradient(NodeId root, const std::vector<Float64>& variables, std::vector<Float64>& gradient, SymbolicWorkspace& workspace) const
```

反向模式梯度（复用工作区）。

- 参数 `root`：表达式根。
- 参数 `variables`：变量值表。
- 参数 `gradient`：输出梯度。
- 参数 `workspace`：可复用的节点值与伴随缓存。
- 返回：成功返回 true；根无效返回 false。
#### `SymbolicGraph::ToString`（方法）

```cpp
String ToString(NodeId root) const
```

格式化为可读表达式。

- 参数 `root`：表达式根。
- 返回：中缀文本；根无效时返回空串。
## ASL/Mathematics/TDigest.h

#### `TDigest`（类型）

```cpp
class TDigest final {
```

t-digest：可合并的流式分位数估计器（Dunning 的简单版本，压缩式质心）。

- 说明：典型用法：`TDigest digest; digest.Add(x); digest.Quantile(0.99);`。 误差集中在质心宽度，compression 越大越精确、内存越大。
#### `TDigest::QuantileSnapshot`（类型）

```cpp
class QuantileSnapshot final {
```

用于反复查询的只读分位数快照；独立于源 digest 的后续修改。

- 说明：构建后每次查询 O(log m)，不分配内存。m 是快照的质心数。
#### `TDigest::QuantileSnapshot::QuantileSnapshot`（方法）

```cpp
QuantileSnapshot()
```

构造无样本的快照。

#### `TDigest::QuantileSnapshot::Quantile`（方法）

```cpp
double Quantile(double q) const noexcept
```

查询分位数；空快照返回 0。

- 参数 `q`：目标分位数；小于 0 或 NaN 返回最小值，大于 1 返回最大值。
- 返回：在相邻质心中心秩之间插值的估计值。
#### `TDigest::PrepareQuantiles`（方法）

```cpp
QuantileSnapshot PrepareQuantiles() const
```

为多个分位数生成可复用的快照，而不改变当前质心。

- 返回：持有质心中心秩及精确极值的快照；源对象销毁后仍可使用。
#### `TDigest::MinCompression`（字段）

```cpp
static constexpr double MinCompression = 20.0
```

compression 的允许下界（再小就没有分辨力了）。

#### `TDigest::MaxCompression`（字段）

```cpp
static constexpr double MaxCompression = 1000.0
```

compression 的允许上界（再大质心数会失控，收益也很小）。

#### `TDigest::DefaultCompression`（字段）

```cpp
static constexpr double DefaultCompression = 100.0
```

默认 compression。

#### `TDigest::TDigest`（方法）

```cpp
explicit TDigest(double compression = DefaultCompression) : compressionValue(ClampCompression(compression)) , compressThreshold(CentroidLimit())
```

构造空 digest。

- 参数 `compression`：压缩系数，越大越精确；钳制到 [20, 1000]，NaN / 非正值按 20 处理。
#### `TDigest::Add`（方法）

```cpp
void Add(double value)
```

加入一个样本。

- 参数 `value`：样本值；NaN / ±Inf 被忽略。
- 说明：摊还 O(log m)；质心数超过触发线（起步 2·compression）时做一次 O(m log m) 压缩。
#### `TDigest::Merge`（方法）

```cpp
void Merge(const TDigest& other)
```

批量合并另一个 digest（不修改 other）。

- 参数 `other`：另一个 digest；compression 不同也允许合并。
- 说明：质心直接叠加后压缩，因此合并两个已压缩的 digest 会比一次性喂入全部数据 略粗糙（经典 t-digest 的已知性质）。 与自身是 同一对象时行为未定义。
#### `TDigest::Quantile`（方法）

```cpp
double Quantile(double q) const
```

查询分位数。

- 参数 `q`：分位数；越界钳制到 [0, 1]，NaN 视为 0。q = 0 返回 Min，q = 1 返回 Max。
- 返回：估计值；空 digest 返回 0。
#### `TDigest::Median`（方法）

```cpp
double Median() const
```

中位数（= Quantile(0.5)）；空 digest 返回 0。

- 返回：中位数估计值。
#### `TDigest::Min`（方法）

```cpp
double Min() const
```

最小值；空 digest 返回 0。

- 返回：精确最小值（不经质心）。
#### `TDigest::Max`（方法）

```cpp
double Max() const
```

最大值；空 digest 返回 0。

- 返回：精确最大值（不经质心）。
#### `TDigest::Count`（方法）

```cpp
SizeType Count() const noexcept
```

样本总数（精确）。

- 返回：已加入的样本个数。
#### `TDigest::Sum`（方法）

```cpp
double Sum() const noexcept
```

样本总和（精确累加，未做补偿求和）。

- 返回：所有样本的算术和；空 digest 为 0。
#### `TDigest::CentroidCount`（方法）

```cpp
SizeType CentroidCount() const noexcept
```

当前质心数（稳态约为 8~10·compression，随数据分布浮动）。

- 返回：质心个数。
#### `TDigest::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有任何样本。

- 返回：Count() == 0 时为 true。
#### `TDigest::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有样本，保留 compression 设置。

#### `TDigest::ToText`（方法）

```cpp
String ToText() const
```

序列化为文本。

- 返回：形如 `TDigest/1\ncompression:100\ncount:3\nsum:6\nmin:1\nmax:3\n1:1\n2:1\n3:1\n` 的文本；浮点用最短往返表示，可被 `TryFromText` 精确读回。
#### `TDigest::TryFromText`（方法）

```cpp
bool TryFromText(StringView text)
```

从文本反序列化；失败时**不修改**自身。

- 参数 `text`：由 `ToText` 生成的文本（允许 CRLF 与行首尾空白）。
- 返回：格式完全合法时为 true；否则返回 false 且自身保持不变。
- 说明：严格校验：必须有魔数行、5 个头部字段、每行恰好一个 ':'、数字必须整段被消费 （不允许 "12abc"）、权重必须是 ≥1 的整数、权重之和必须等于 count、 每个质心均值必须落在 [min, max] 内、count = 0 时不得有质心。
## ASL/Mathematics/TensorDecomposition.h

#### `Tensor`（类型）

```cpp
struct Tensor {
```

张量的形状与数据（行主序扁平数组）。

- 说明：下标换算：对形状 (s₀, s₁, …, s_{N-1})，线性下标 = i₀·s₁·s₂·… + i₁·s₂·… + … + i_{N-1}。 也就是最后一维变化最快（row-major / C 顺序）。 不提供 N 维 operator()：那需要变长参数或 initializer_list， 前者在头文件库里容易退化成递归模板爆炸，后者每次调用都构造一个容器。 需要频繁访问时用 `Strides` 自己算下标，或先调用 `Unfold` 转成矩阵。
#### `Tensor::Shape`（字段）

```cpp
Collections::List<SizeType> Shape
```

每个模式的长度；空表示未初始化。

#### `Tensor::Data`（字段）

```cpp
Collections::List<T> Data
```

行主序扁平数据，长度 = ∏ Shape。

#### `Tensor::Tensor`（方法）

```cpp
Tensor()
```

构造空张量。

#### `Tensor::Tensor`（方法）

```cpp
explicit Tensor(const Collections::List<SizeType>& shape) : Shape(shape)
```

按给定形状构造零张量。

- 参数 `shape`：每个模式的长度。
#### `Tensor::Tensor`（方法）

```cpp
Tensor(const Collections::List<SizeType>& shape, const Collections::List<T>& data) : Shape(shape)
```

按给定形状与初值构造。

- 参数 `shape`：每个模式的长度。
- 参数 `data`：行主序数据；长度不足时余下补 0，超出时忽略。
#### `Tensor::Order`（方法）

```cpp
SizeType Order() const noexcept
```

阶数（模式个数）。

- 返回：Shape 的长度。
#### `Tensor::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素总数。

- 返回：Data 的长度。
#### `Tensor::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空张量（无模式或任一模式长度为 0）。

- 返回：无法安全访问任何元素时返回 true。
#### `Tensor::Strides`（方法）

```cpp
Collections::List<SizeType> Strides() const
```

按模式索引计算行主序步长。

- 返回：长度等于 Order() 的步长表；最后一维步长为 1。
#### `Tensor::At`（方法）

```cpp
T At(const Collections::List<SizeType>& indices) const
```

按多维下标读取元素。

- 参数 `indices`：长度必须等于 Order()。
- 返回：元素值；下标非法时返回 0。
#### `Tensor::Set`（方法）

```cpp
bool Set(const Collections::List<SizeType>& indices, T value)
```

按多维下标写入元素。

- 参数 `indices`：长度必须等于 Order()。
- 参数 `value`：写入值。
- 返回：下标合法且写入成功时返回 true。
#### `Tensor::FrobeniusNorm`（方法）

```cpp
T FrobeniusNorm() const
```

Frobenius 范数。

- 返回：所有元素平方和的平方根。
#### `CpDecompositionResult`（类型）

```cpp
struct CpDecompositionResult {
```

CP 分解结果。

#### `CpDecompositionResult::Factors`（字段）

```cpp
Collections::List<Matrix<T>> Factors
```

每个模式一个因子矩阵：Factor[n] 是 shape[n] × Rank。

#### `CpDecompositionResult::Weights`（字段）

```cpp
Collections::List<T> Weights
```

每个分量的权重 λ_r（降序，长度 = Rank）。

#### `CpDecompositionResult::Iterations`（字段）

```cpp
SizeType Iterations
```

实际迭代次数。

#### `CpDecompositionResult::DegenerateRanks`（字段）

```cpp
SizeType DegenerateRanks
```

被判定为退化的分量个数（0 表示没有）。

- 说明：CP-ALS 的经典失效模式：两个因子范数暴涨、第三个趋零，乘积不变 但单个因子已经没有意义。这里统计 |λ_r| 小于最大 |λ| 的 1e-6 倍 或者任一因子范数超出 1e6 的分量个数。
#### `CpDecompositionResult::Success`（字段）

```cpp
bool Success = false
```

分解是否成功（收敛或达到迭代上限且残差有限）。

#### `CpDecompositionResult::Error`（字段）

```cpp
String Error
```

失败原因（成功时为空）。

#### `CpDecompositionResult::Reconstruct`（方法）

```cpp
Tensor<T> Reconstruct(const Tensor<T>& reference) const
```

按给定秩重构完整张量。

- 参数 `reference`：参考张量（只用它的 Shape）。
- 返回：重构张量；失败或未初始化时返回空张量。
#### `TuckerDecompositionResult`（类型）

```cpp
struct TuckerDecompositionResult {
```

Tucker 分解结果。

#### `TuckerDecompositionResult::Core`（字段）

```cpp
Tensor<T> Core
```

核心张量 G（形状 = 各模式的保留秩）。

#### `TuckerDecompositionResult::Factors`（字段）

```cpp
Collections::List<Matrix<T>> Factors
```

每个模式一个正交因子矩阵：Factors[n] 是 shape[n] × rank[n]。

#### `TuckerDecompositionResult::Iterations`（字段）

```cpp
SizeType Iterations
```

实际迭代次数（HOSVD 为 0）。

#### `TuckerDecompositionResult::ExplainedEnergy`（字段）

```cpp
Collections::List<T> ExplainedEnergy
```

每个模式保留的能量比例（奇异值平方和 / 总和，降序前的原始比例）。

#### `TuckerDecompositionResult::Success`（字段）

```cpp
bool Success = false
```

分解是否成功。

#### `TuckerDecompositionResult::Error`（字段）

```cpp
String Error
```

失败原因（成功时为空）。

#### `TuckerDecompositionResult::Reconstruct`（方法）

```cpp
Tensor<T> Reconstruct(const Tensor<T>& reference) const
```

按核心张量与因子重构完整张量。

- 参数 `reference`：参考张量（只用它的 Shape）。
- 返回：重构张量；失败或未初始化时返回空张量。
#### `CpOptions`（类型）

```cpp
struct CpOptions {
```

CP-ALS 的迭代控制参数。

#### `CpOptions::Rank`（字段）

```cpp
SizeType Rank = 4
```

分量个数 R（秩）。

#### `CpOptions::MaximumIterations`（字段）

```cpp
SizeType MaximumIterations = 500
```

最大迭代轮数。

#### `CpOptions::Tolerance`（字段）

```cpp
Float64 Tolerance = 1e-9
```

相对误差改善量低于此值时判为收敛。

#### `CpOptions::Seed`（字段）

```cpp
UInt64 Seed = 0x5EED1060ULL
```

随机初值的种子（0 表示用固定默认种子，保证可复现）。

#### `CpOptions::DegenerateNormThreshold`（字段）

```cpp
Float64 DegenerateNormThreshold = 1e6
```

因子范数超过此值判为退化。

#### `CpOptions::DegenerateWeightRatio`（字段）

```cpp
Float64 DegenerateWeightRatio = 1e-6
```

|λ_r| 低于最大 |λ| 的此比例时判为退化。

#### `TuckerOptions`（类型）

```cpp
struct TuckerOptions {
```

Tucker / HOSVD 的迭代控制参数。

#### `TuckerOptions::Ranks`（字段）

```cpp
Collections::List<SizeType> Ranks
```

每个模式保留的秩；为空表示按 Tolerance 自动从奇异值确定。

#### `TuckerOptions::Tolerance`（字段）

```cpp
Float64 Tolerance = 1e-9
```

自动定秩时的奇异值能量截断阈值。

#### `TuckerOptions::MaximumIterations`（字段）

```cpp
SizeType MaximumIterations = 200
```

HOOI 最大迭代轮数（HOSVD 固定为 0）。

#### `TuckerOptions::ConvergenceTolerance`（字段）

```cpp
Float64 ConvergenceTolerance = 1e-10
```

核心张量相对变化低于此值时判为收敛。

#### `TensorDecomposition`（类型）

```cpp
class TensorDecomposition final {
```

张量分解的静态方法集合。

- 说明：全部方法都是无状态的静态函数，与 `MatrixDecomposition`、 `SubspaceMethods` 的组织方式一致。
#### `TensorDecomposition::Unfold`（方法）

```cpp
static Matrix<T> Unfold(const Tensor<T>& tensor, SizeType mode)
```

mode-n 展开（matricization）：把第 n 维放到行、其余维混合成列。

- 参数 `tensor`：输入张量，阶数 ≥ 1。
- 参数 `mode`：展开的模式下标，0 起。
- 返回：shape[mode] × (∏_{j≠mode} shape[j]) 的矩阵；参数非法时返回空矩阵。
- 说明：列下标的顺序遵循「其余维按原序、最后一维变化最快」，与 numpy 的 `np.moveaxis(X, mode, 0).reshape(shape[mode], -1)` 一致。 这个一致性是外部 oracle 比对的前提，改动前必须同步改测试。
#### `TensorDecomposition::Fold`（方法）

```cpp
static Tensor<T> Fold(const Matrix<T>& matrix, const Collections::List<SizeType>& shape, SizeType mode)
```

mode-n 展开的逆运算：把矩阵折回张量。

- 参数 `matrix`：展开后的矩阵，行数必须等于 shape[mode]。
- 参数 `shape`：目标形状。
- 参数 `mode`：折回的模式下标。
- 返回：折回的张量；行列数不匹配时返回空张量。
#### `TensorDecomposition::ModeProduct`（方法）

```cpp
static Tensor<T> ModeProduct(const Tensor<T>& tensor, const Matrix<T>& matrix, SizeType mode)
```

mode-n 乘积 X ×_n M。

- 参数 `tensor`：输入张量。
- 参数 `matrix`：左乘矩阵，列数必须等于 shape[mode]。
- 参数 `mode`：作用在哪个模式上。
- 返回：形状为「shape 但第 mode 维换成 matrix 行数」的张量；参数非法时为空。
#### `TensorDecomposition::CpAls`（方法）

```cpp
static CpDecompositionResult<T> CpAls(const Tensor<T>& tensor, const CpOptions& options)
```

CP 分解（交替最小二乘）。

- 参数 `tensor`：输入张量，阶数 ≥ 2。
- 参数 `options`：秩、迭代上限、容差、随机种子。
- 返回：因子矩阵、权重、迭代次数、相对误差与退化分量个数。
- 说明：每轮按序更新每个模式的因子矩阵：把当前模式的展开矩阵固定住、 其余因子做 Khatri-Rao 积，解一个 R 列的线性最小二乘。 用 `NumericalAlgebra::JacobiSvd` 求伪逆而不是正规方程， 因为 Khatri-Rao 积在秩接近维数时条件数很差，正规方程会把误差平方。
#### `TensorDecomposition::TuckerHooi`（方法）

```cpp
static TuckerDecompositionResult<T> TuckerHooi( const Tensor<T>& tensor, const TuckerOptions& options)
```

Tucker 分解（HOOI 迭代）。

- 参数 `tensor`：输入张量，阶数 ≥ 2。
- 参数 `options`：各模式保留秩、自动定秩阈值、迭代上限。
- 返回：核心张量、正交因子矩阵、迭代次数、相对误差与各模式解释能量比。
#### `TensorDecomposition::Hosvd`（方法）

```cpp
static TuckerDecompositionResult<T> Hosvd(const Tensor<T>& tensor, const TuckerOptions& options)
```

HOSVD：非迭代的 Tucker 初始化（各模式取展开矩阵的左奇异向量）。

- 参数 `tensor`：输入张量，阶数 ≥ 2。
- 参数 `options`：各模式保留秩或自动定秩阈值。
- 返回：核心张量、因子矩阵、各模式解释能量比。
- 说明：HOSVD 的核心张量**不是**对角/超对角的，也不保证最优截断 —— 它只是在每个 模式上单独最优。要得到最优 Tucker 需要接 HOOI 迭代。 这个区别在测试里被显式验证：HOSVD 的误差必须 ≥ HOOI 的误差。
#### `Reconstruct`（方法）

```cpp
Tensor<T> CpDecompositionResult<T>::Reconstruct(const Tensor<T>& reference) const
```

函数 `Reconstruct`：按参数完成对应操作。

- 参数 `reference`：输入参数 `reference`。
- 返回：操作结果。
#### `Reconstruct`（方法）

```cpp
Tensor<T> TuckerDecompositionResult<T>::Reconstruct(const Tensor<T>& reference) const
```

函数 `Reconstruct`：按参数完成对应操作。

- 参数 `reference`：输入参数 `reference`。
- 返回：操作结果。
#### `Unfold`（方法）

```cpp
Matrix<T> TensorDecomposition<T>::Unfold(const Tensor<T>& tensor, SizeType mode)
```

函数 `Unfold`：按参数完成对应操作。

- 参数 `tensor`：输入参数 `tensor`。
- 参数 `mode`：输入参数 `mode`。
- 返回：操作结果。
#### `Fold`（方法）

```cpp
Tensor<T> TensorDecomposition<T>::Fold(const Matrix<T>& matrix, const Collections::List<SizeType>& shape, SizeType mode)
```

函数 `Fold`：按参数完成对应操作。

- 参数 `matrix`：输入参数 `matrix`。
- 参数 `shape`：输入参数 `shape`。
- 参数 `mode`：输入参数 `mode`。
- 返回：操作结果。
#### `ModeProduct`（方法）

```cpp
Tensor<T> TensorDecomposition<T>::ModeProduct(const Tensor<T>& tensor, const Matrix<T>& matrix, SizeType mode)
```

函数 `ModeProduct`：按参数完成对应操作。

- 参数 `tensor`：输入参数 `tensor`。
- 参数 `matrix`：输入参数 `matrix`。
- 参数 `mode`：输入参数 `mode`。
- 返回：操作结果。
#### `RandomFactor`（方法）

```cpp
Matrix<T> RandomFactor(SizeType rows, SizeType columns, UInt64 seed)
```

用固定种子的 xorshift64 填一个 [0,1) 矩阵（结果可复现）。

#### `NormalizeColumns`（方法）

```cpp
Collections::List<T> NormalizeColumns(Matrix<T>& matrix)
```

把矩阵每一列归一化；返回每列的原始范数。

#### `Orthonormalize`（方法）

```cpp
void Orthonormalize(Matrix<T>& matrix)
```

把矩阵的列做成标准正交基（修正 Gram-Schmidt）。

- 说明：依赖于线性相关的列（新列在已有基上的投影几乎等于原列）会被置零后 用一个坐标轴向量补齐 —— 宁可给出一个任意的正交方向，也不要留下 一个范数接近 0 的「正交」列，那会让下游的范数计算全部失真。
#### `KhatriRao`（方法）

```cpp
Matrix<T> KhatriRao(const Matrix<T>& lhs, const Matrix<T>& rhs)
```

Khatri-Rao 积：A 是 m×r、B 是 n×r，结果是 (m·n)×r。

- 说明：行下标取 rowA·n + rowB，即 B 的行变化更快。这个顺序必须与 `TensorDecomposition::Unfold` 的「最后一维变化最快」一致， 否则 CP-ALS 的最小二乘会对错列。
#### `SolveLeastSquares`（方法）

```cpp
Matrix<T> SolveLeastSquares(const Matrix<T>& a, const Matrix<T>& b)
```

最小二乘 A·X ≈ B 的最小范数解（经 JacobiSvd 求伪逆）。

#### `RankFromSingularValues`（方法）

```cpp
SizeType RankFromSingularValues(const Collections::List<T>& values, T tolerance)
```

按能量阈值从奇异值确定保留秩。

#### `TruncateU`（方法）

```cpp
Matrix<T> TruncateU(const SvdResult<T>& svd, SizeType count)
```

取 SVD 左奇异向量的前 count 列。

#### `UnfoldAll`（方法）

```cpp
Collections::List<Matrix<T>> UnfoldAll(const Tensor<T>& tensor)
```

算出所有模式的展开矩阵。

#### `CountDegenerate`（方法）

```cpp
SizeType CountDegenerate(const Collections::List<Matrix<T>>& factors, const Collections::List<T>& weights, T normThreshold, T weightRatio)
```

统计退化分量个数。

#### `CpAls`（方法）

```cpp
CpDecompositionResult<T> TensorDecomposition<T>::CpAls(const Tensor<T>& tensor, const CpOptions& options)
```

函数 `CpAls`：按参数完成对应操作。

- 参数 `tensor`：输入参数 `tensor`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `Hosvd`（方法）

```cpp
TuckerDecompositionResult<T> TensorDecomposition<T>::Hosvd(const Tensor<T>& tensor, const TuckerOptions& options)
```

函数 `Hosvd`：按参数完成对应操作。

- 参数 `tensor`：输入参数 `tensor`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `TuckerHooi`（方法）

```cpp
TuckerDecompositionResult<T> TensorDecomposition<T>::TuckerHooi( const Tensor<T>& tensor, const TuckerOptions& options)
```

函数 `TuckerHooi`：按参数完成对应操作。

- 参数 `tensor`：输入参数 `tensor`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
## ASL/Mathematics/TimeSeries.h

#### `TrendLine`（类型）

```cpp
struct TrendLine {
```

线性趋势 y = slope·t + intercept。

#### `TrendLine::Zero`（方法）

```cpp
T Slope = ScalarTraits<T>::Zero()
```

斜率（每个时间步的变化量）。

#### `TrendLine::Zero`（方法）

```cpp
T Intercept = ScalarTraits<T>::Zero()
```

截距（t = 0 处的值）。

#### `HoltLinearResult`（类型）

```cpp
struct HoltLinearResult {
```

Holt 双指数平滑结果。

#### `HoltLinearResult::Fitted`（字段）

```cpp
Collections::List<T> Fitted
```

样本内一步预测（首项为原值）。

#### `HoltLinearResult::Zero`（方法）

```cpp
T Level = ScalarTraits<T>::Zero()
```

最终水平项。

#### `HoltLinearResult::Zero`（方法）

```cpp
T Trend = ScalarTraits<T>::Zero()
```

最终趋势项。

#### `HoltLinearResult::Zero`（方法）

```cpp
T Alpha = ScalarTraits<T>::Zero()
```

水平平滑系数。

#### `HoltLinearResult::Zero`（方法）

```cpp
T Beta = ScalarTraits<T>::Zero()
```

趋势平滑系数。

#### `HoltLinearResult::Forecast`（方法）

```cpp
Collections::List<T> Forecast(SizeType steps) const
```

向前预测若干步。

- 参数 `steps`：步数。
- 返回：预测值列表。
#### `HoltWintersResult`（类型）

```cpp
struct HoltWintersResult {
```

Holt-Winters 加法模型结果。

#### `HoltWintersResult::Fitted`（字段）

```cpp
Collections::List<T> Fitted
```

样本内一步预测（前 seasonLength 项为 NaN）。

#### `HoltWintersResult::Zero`（方法）

```cpp
T Level = ScalarTraits<T>::Zero()
```

最终水平项。

#### `HoltWintersResult::Zero`（方法）

```cpp
T Trend = ScalarTraits<T>::Zero()
```

最终趋势项。

#### `HoltWintersResult::Seasonal`（字段）

```cpp
Collections::List<T> Seasonal
```

季节项（长度 = seasonLength，和约为 0）。

#### `HoltWintersResult::Zero`（方法）

```cpp
T Alpha = ScalarTraits<T>::Zero()
```

水平平滑系数。

#### `HoltWintersResult::Zero`（方法）

```cpp
T Beta = ScalarTraits<T>::Zero()
```

趋势平滑系数。

#### `HoltWintersResult::Zero`（方法）

```cpp
T Gamma = ScalarTraits<T>::Zero()
```

季节平滑系数。

#### `HoltWintersResult::SeasonLength`（字段）

```cpp
SizeType SeasonLength
```

季节长度。

#### `HoltWintersResult::SampleCount`（字段）

```cpp
SizeType SampleCount
```

样本数（预测起点）。

#### `HoltWintersResult::Forecast`（方法）

```cpp
Collections::List<T> Forecast(SizeType steps) const
```

向前预测若干步（加法季节项）。

- 参数 `steps`：步数。
- 返回：预测值列表。
#### `TimeSeries`（类型）

```cpp
class TimeSeries final {
```

时间序列静态门面。

#### `TimeSeries::SimpleMovingAverage`（方法）

```cpp
static Collections::List<T> SimpleMovingAverage( const Collections::List<T>& values, SizeType window)
```

简单移动平均；前 window−1 项为 NaN。

- 参数 `values`：观测值。
- 参数 `window`：窗口长度，至少 1 且不超过样本数。
- 返回：与输入等长的移动平均。
#### `TimeSeries::ExponentialSmoothing`（方法）

```cpp
static Collections::List<T> ExponentialSmoothing( const Collections::List<T>& values, T alpha)
```

单指数平滑（首项取原值）。

- 参数 `values`：观测值。
- 参数 `alpha`：平滑系数，必须在 (0,1]。
- 返回：与输入等长的平滑序列。
#### `TimeSeries::HoltLinear`（方法）

```cpp
static HoltLinearResult<T> HoltLinear( const Collections::List<T>& values, T alpha, T beta)
```

Holt 双指数平滑（水平 + 趋势）。

- 参数 `values`：观测值，至少 2 项。
- 参数 `alpha`：水平平滑系数。
- 参数 `beta`：趋势平滑系数。
- 返回：拟合结果与预测参数。
#### `TimeSeries::HoltWinters`（方法）

```cpp
static HoltWintersResult<T> HoltWinters( const Collections::List<T>& values, SizeType seasonLength, T alpha, T beta, T gamma)
```

Holt-Winters 加法模型（水平 + 趋势 + 季节）。

- 参数 `values`：观测值，至少 2×seasonLength。
- 参数 `seasonLength`：季节长度，至少 2。
- 参数 `alpha`：水平平滑系数。
- 参数 `beta`：趋势平滑系数。
- 参数 `gamma`：季节平滑系数。
- 返回：拟合结果与预测参数。
#### `TimeSeries::Autocorrelation`（方法）

```cpp
static Collections::List<T> Autocorrelation( const Collections::List<T>& values, SizeType maxLag)
```

自相关函数（均值中心化，分母为总平方和）。

- 参数 `values`：观测值，至少 2 项。
- 参数 `maxLag`：最大滞后阶数，必须小于样本数。
- 返回：长度 maxLag+1 的列表，r[0] 恒为 1。
#### `TimeSeries::Difference`（方法）

```cpp
static Collections::List<T> Difference( const Collections::List<T>& values, SizeType order = 1)
```

逐阶差分。

- 参数 `values`：观测值。
- 参数 `order`：差分阶数，必须小于样本数。
- 返回：差分后的序列（长度 = 原长 − order）。
#### `TimeSeries::SeasonalIndices`（方法）

```cpp
static Collections::List<T> SeasonalIndices( const Collections::List<T>& values, SizeType seasonLength)
```

加法季节指数（去均值中心化移动平均）。

- 参数 `values`：观测值，至少 2×seasonLength。
- 参数 `seasonLength`：季节长度。
- 返回：长度 seasonLength、和约为 0 的季节指数。
#### `TimeSeries::LinearTrend`（方法）

```cpp
static TrendLine<T> LinearTrend( const Collections::List<T>& values)
```

最小二乘线性趋势。

- 参数 `values`：观测值，至少 2 项。
- 返回：斜率与截距。
## ASL/Mathematics/Triangulation.h

#### `DoubleDouble`（类型）

```cpp
struct DoubleDouble {
```

双倍精度数（高位 + 低位误差项）。

#### `DoubleDouble::High`（字段）

```cpp
Float64 High = 0.0
```

主要部分。

#### `DoubleDouble::Low`（字段）

```cpp
Float64 Low = 0.0
```

补偿项（约为 High 的 2^-53 量级）。

#### `TwoSum`（方法）

```cpp
static inline void TwoSum(Float64 left, Float64 right, Float64& sum, Float64& error) noexcept
```

无语义损失的加法（Knuth TwoSum）。

- 参数 `left`：加数。
- 参数 `right`：被加数。
- 参数 `sum`：输出：舍入后的和。
- 参数 `error`：输出：恰好丢失的尾部位。
#### `TwoDiff`（方法）

```cpp
static inline void TwoDiff(Float64 left, Float64 right, Float64& difference, Float64& error) noexcept
```

无语义损失的减法（TwoDiff）。

- 参数 `left`：被减数。
- 参数 `right`：减数。
- 参数 `difference`：输出：舍入后的差。
- 参数 `error`：输出：恰好丢失的尾部位。
#### `Split`（方法）

```cpp
static inline void Split(Float64 value, Float64& high, Float64& low) noexcept
```

把 double 拆成高位与低位两半（Dekker 拆分，常数 2^27 + 1）。

- 参数 `value`：待拆分的值。
- 参数 `high`：输出：高位。
- 参数 `low`：输出：低位。
#### `TwoProduct`（方法）

```cpp
static inline void TwoProduct(Float64 left, Float64 right, Float64& product, Float64& error) noexcept
```

无语义损失的乘法（Dekker TwoProduct）。

- 参数 `left`：乘数。
- 参数 `right`：被乘数。
- 参数 `product`：输出：舍入后的积。
- 参数 `error`：输出：恰好丢失的尾部位。
#### `Add`（方法）

```cpp
static inline DoubleDouble Add(const DoubleDouble& left, const DoubleDouble& right) noexcept
```

双倍精度加法。

- 参数 `left`：加数。
- 参数 `right`：被加数。
- 返回：和。
#### `Subtract`（方法）

```cpp
static inline DoubleDouble Subtract(const DoubleDouble& left, const DoubleDouble& right) noexcept
```

双倍精度减法。

- 参数 `left`：被减数。
- 参数 `right`：减数。
- 返回：差。
#### `Multiply`（方法）

```cpp
static inline DoubleDouble Multiply(const DoubleDouble& left, const DoubleDouble& right) noexcept
```

双倍精度乘法。

- 参数 `left`：乘数。
- 参数 `right`：被乘数。
- 返回：积。
#### `ScaleExponent`（方法）

```cpp
static inline Int32 ScaleExponent(Float64 maximum) noexcept
```

把一组差值定标：返回让最大值落在 [0.5, 1) 的二进制指数。

- 参数 `maximum`：参与判定的差值最大绝对量级。
- 返回：frexp 给出的指数；退化输入返回 0。
#### `OrientSign`（方法）

```cpp
static inline Int32 OrientSign(const Point2<Float64>& a, const Point2<Float64>& b, const Point2<Float64>& c) noexcept
```

三点方位符号：+1 逆时针，−1 顺时针，0 共线。

- 参数 `a`：点 A。
- 参数 `b`：点 B。
- 参数 `c`：点 C。
- 返回：叉积符号（自适应判定）。
- 说明：快路直接调用 ComputationalGeometry::Cross；只有落在舍入误差带内 才升级到定标 + 双倍精度精算，因此符号判定与坐标量级无关。
#### `InCircleSign`（方法）

```cpp
static inline Int32 InCircleSign(const Point2<Float64>& a, const Point2<Float64>& b, const Point2<Float64>& c, const Point2<Float64>& d) noexcept
```

内圆符号：+1 表示 D 严格在 ABC 的外接圆内。

- 参数 `a`：三角形顶点 A。
- 参数 `b`：三角形顶点 B。
- 参数 `c`：三角形顶点 C。
- 参数 `d`：待判点 D。
- 返回：+1 严格在内，−1 严格在外，0 共圆（含数值上归零）。
- 说明：推导前提是 A、B、C 逆时针；传顺时针三点会把符号整体翻过来。 三点先循环旋转成坐标字典序最小的顶点在前，使同一组三点的任意循环写法 都走完全相同的浮点序列、给出逐位相同的符号。
#### `Triangle`（类型）

```cpp
struct Triangle {
```

平面三角形，三个顶点用输入点列表里的下标表示。

- 说明：约定顶点按逆时针排列；剖分接口产出的三角形全部满足该约定， 有向面积因此恒为正。面积类函数遇到越界下标时返回 0。
#### `Triangle::A`（字段）

```cpp
Int32 A = -1
```

第一个顶点在输入点列表里的下标。

#### `Triangle::B`（字段）

```cpp
Int32 B = -1
```

第二个顶点在输入点列表里的下标。

#### `Triangle::C`（字段）

```cpp
Int32 C = -1
```

第三个顶点在输入点列表里的下标。

#### `Triangle::Triangle`（方法）

```cpp
Triangle()
```

构造三个下标都是 −1 的空三角形。

#### `Triangle::Triangle`（方法）

```cpp
Triangle(Int32 first, Int32 second, Int32 third) noexcept : A(first), B(second), C(third)
```

由三个下标构造三角形。

- 参数 `first`：顶点 A 的下标。
- 参数 `second`：顶点 B 的下标。
- 参数 `third`：顶点 C 的下标。
#### `Triangle::SignedArea`（方法）

```cpp
static Float64 SignedArea(const Point2<Float64>& a, const Point2<Float64>& b, const Point2<Float64>& c) noexcept
```

三点有向面积（逆时针为正，等于叉积的一半）。

- 参数 `a`：点 A。
- 参数 `b`：点 B。
- 参数 `c`：点 C。
- 返回：有向面积。
#### `Triangle::IsCounterClockwise`（方法）

```cpp
static bool IsCounterClockwise(const Point2<Float64>& a, const Point2<Float64>& b, const Point2<Float64>& c) noexcept
```

三点是否严格逆时针（有向面积为正）。

- 参数 `a`：点 A。
- 参数 `b`：点 B。
- 参数 `c`：点 C。
- 返回：逆时针且非退化时 true。
#### `Triangle::HasValidIndices`（方法）

```cpp
bool HasValidIndices(SizeType pointCount) const noexcept
```

三个下标是否都落在点列表范围内。

- 参数 `pointCount`：点列表的元素个数。
- 返回：全部有效时 true。
#### `Triangle::HasVertex`（方法）

```cpp
bool HasVertex(Int32 index) const noexcept
```

三角形是否以该下标为顶点。

- 参数 `index`：待查的顶点下标。
- 返回：是某个顶点时 true。
#### `Triangle::Area`（方法）

```cpp
Float64 Area(const Collections::List<Point2<Float64>>& points) const noexcept
```

绝对面积（用点列表里的坐标计算）。

- 参数 `points`：顶点坐标表，按本三角形记录的下标取值。
- 返回：绝对面积；下标非法时为 0。
#### `Triangle::SameVertices`（方法）

```cpp
bool SameVertices(const Triangle& other) const noexcept
```

两个三角形是否记录了相同的三个顶点。

- 参数 `other`：另一个三角形。
- 返回：下标集合相同时 true（不比较绕向）。
#### `TriangulationResult`（类型）

```cpp
struct TriangulationResult {
```

Delaunay 剖分结果：成功标志、三角形集合、错误文本与统计信息。

- 说明：检查顺序固定：先看 `Success`，为 false 时读 `Error`； 为 true 时 `Triangles` 一定是一个合法的 Delaunay 剖分 （可用 Delaunay::IsValid 再次审计）。
#### `TriangulationResult::Success`（字段）

```cpp
bool Success = false
```

是否成功；失败时三角形列表为空。

#### `TriangulationResult::Triangles`（字段）

```cpp
Collections::List<Triangle> Triangles
```

剖分出的三角形，顶点是输入点列表的下标，全部逆时针。

#### `TriangulationResult::Error`（字段）

```cpp
String Error
```

失败原因（中文描述）；成功时为空串。

#### `TriangulationResult::FlipCount`（字段）

```cpp
Int64 FlipCount
```

整次构造实际执行的边翻转总数（插点期的局部翻转 + 收尾的 全局合法化）。可作为输入病态程度的诊断量：共圆点集上通常是 0。

#### `TriangulationResult::PointInsertions`（字段）

```cpp
Int64 PointInsertions
```

实际插入的顶点数，即去重后的点数。欧拉计数 「三角形数 = 2 × 该值 − 2 − 凸包点数」以它为准，而不是原始输入点数。

#### `Delaunay`（类型）

```cpp
class Delaunay final {
```

Delaunay 三角剖分（增量插点 + Lawson 边翻转）与结果审计。

- 说明：方位谓词与内圆谓词都是自适应的（定标浮点滤波 + 双倍精度复查）， 对已经舍入成 double 的输入是精确的；共圆点集按「不在圆内」处理， 输出唯一确定，且仍然满足空外接圆性质。
#### `Delaunay::Triangulate`（方法）

```cpp
static TriangulationResult Triangulate( const Collections::List<Point2<Float64>>& points)
```

对点集做 Delaunay 三角剖分（增量插点 + Lawson 边翻转）。

- 参数 `points`：输入点集；允许有重合点与内部点，坐标必须有限。
- 返回：剖分结果；失败时 `Success` 为 false 并给出 `Error`。
- 说明：插入顺序按 (x, y) 预排序并去重，因此同一输入永远得到同一输出。 时间复杂度最坏 O(n²)，空间 O(n)。
#### `Delaunay::IsValid`（方法）

```cpp
static bool IsValid(const Collections::List<Point2<Float64>>& points, const Collections::List<Triangle>& triangles, String& error)
```

审计一份剖分是否满足 Delaunay 的三条性质。

- 参数 `points`：剖分所依据的点集。
- 参数 `triangles`：待审计的三角形集合。
- 参数 `error`：失败时写入第一条违例的中文说明，成功时清空。
- 返回：三条性质全部成立时 true。
- 说明：检查内容：(a) 每个三角形下标有效、三点互异、严格逆时针且面积非零， 同一组顶点不重复出现；(b) 任意两个三角形内部不相交；(c) 每个三角形的 外接圆内部不含任何非顶点。复杂度 O(m²) + O(m·k)，k 为落在某个三角形 外接圆包围盒内的候选点数。
#### `Delaunay::Boundary`（方法）

```cpp
static Collections::List<Int32> Boundary( const Collections::List<Point2<Float64>>& points, const Collections::List<Triangle>& triangles)
```

由点集直接计算凸包顶点（精确、与剖分无关的推荐入口）。

- 参数 `points`：点集；下标与三角形的下标一致。
- 参数 `triangles`：剖分结果，仅用于在点数不足时兜底，可为空。
- 返回：凸包顶点的输入下标，逆时针排列。
- 说明：与只有三角形的那个重载的区别：这个重载用 `ConvexHull`（Gift wrapping + 自适应方位谓词）直接从点集判定，因此不受剖分退化影响。 **为什么需要它**：三角形版本从「只被一个三角形使用的有向边」串出边界环。 一旦剖分在超大坐标尺度下出现谓词抖动，边界环就会把一个本不在凸包上的点 当成凸包顶点。实测（40 点、坐标尺度 1e7）：三角形版本给出 11 个凸包顶点， 但其中 9→7 与 7→24 两段的两侧都落有其它点，说明它们根本不是凸包边； 精确判定给出的正确结果是 10 个。两个公开 API 给出不同答案是不可接受的， 所以凸包点数与面积请以本重载或 `ConvexHull` 为准。
#### `Delaunay::Boundary`（方法）

```cpp
static Collections::List<Int32> Boundary( const Collections::List<Triangle>& triangles)
```

从剖分里取出凸包边界顶点（逆时针，不含闭合重复点）。

- 参数 `triangles`：剖分出的三角形集合（顶点须逆时针）。
- 返回：边界环上的顶点下标；剖分为空时返回空表。
- 说明：边界边是「只被一个三角形使用」的有向边；逆时针三角形的有向边 天然把内部留在左侧，所以顺着这些有向边走一圈就是逆时针凸包。 若结果里有多条互不相连的边界环（说明输入不是一个连通的剖分）， 只返回含最小下标的那一个环。
#### `Delaunay::ConvexHull`（方法）

```cpp
static Collections::List<Int32> ConvexHull( const Collections::List<Point2<Float64>>& points)
```

直接从点集计算凸包顶点（逆时针，不含共线的中间点）。

- 参数 `points`：点集。
- 返回：凸包顶点的输入下标，逆时针排列；点数不足 3 或全部共线时返回空表。
- 说明：为什么不复用 `Boundary(triangles)`：后者从剖分的有向边推导边界环， 一旦剖分本身有退化（大量共圆、超大坐标尺度下的谓词抖动），边界环就会 包含本不在凸包上的点，凸包点数随之偏大、总面积随之偏小。 本函数用 Gift wrapping（Jarvis 行进）+ 自适应方位谓词，直接从点集判定， 与剖分结果无关，因此可以作为「凸包到底有几个点」的独立判据。
#### `Delaunay::ConvexHullArea`（方法）

```cpp
static Float64 ConvexHullArea(const Collections::List<Point2<Float64>>& points)
```

从点集计算凸包面积（逆时针鞋带公式的绝对值）。

- 参数 `points`：点集。
- 返回：凸包面积；点数不足 3 或全部共线时为 0。
- 说明：用 `ConvexHull` 的顶点序列，与剖分无关，可作为面积覆盖率的独立真值。
#### `Voronoi`（类型）

```cpp
class Voronoi final {
```

Voronoi 图（Delaunay 剖分的对偶）。

- 说明：每个站点一个单元，单元顶点是相邻 Delaunay 三角形的外接圆心。 凸包上的站点对应无界单元：这里只记录有限的那部分顶点（按绕站点的极角 逆时针排列），并把 `Unbounded` 置 true——不会用巨大的包围盒伪造 无穷远的顶点。
#### `Voronoi::Cell`（类型）

```cpp
struct Cell {
```

一个站点的 Voronoi 单元。

#### `Voronoi::Cell::SiteIndex`（字段）

```cpp
Int32 SiteIndex = -1
```

站点在输入点列表里的下标。

#### `Voronoi::Cell::Vertices`（字段）

```cpp
Collections::List<Point2<Float64>> Vertices
```

单元顶点（外接圆心），按绕站点的极角逆时针排列。

#### `Voronoi::Cell::Unbounded`（字段）

```cpp
bool Unbounded = false
```

单元是否无界（站点落在凸包边界上）。无界单元的 `Vertices` 只含有限顶点，首尾之间那两条射线伸向无穷远。

#### `Voronoi::Build`（方法）

```cpp
static Collections::List<Cell> Build( const Collections::List<Point2<Float64>>& points, const Collections::List<Triangle>& triangles)
```

由 Delaunay 剖分构造所有站点的 Voronoi 单元。

- 参数 `points`：原始点集（下标必须与三角形的下标一致）。
- 参数 `triangles`：Delaunay 剖分（顶点须逆时针）。
- 返回：与 `points` 等长的单元列表；剖分下标非法时返回空表。
- 说明：重合点被 Delaunay 合并后不会成为三角形顶点，它们的单元存在 但 `Vertices` 为空、`Unbounded` 为 false。
#### `Voronoi::NearestSite`（方法）

```cpp
static Int32 NearestSite(const Collections::List<Point2<Float64>>& points, Float64 x, Float64 y)
```

查询离给定坐标最近的站点（暴力扫描）。

- 参数 `points`：站点集合。
- 参数 `x`：查询点的横坐标。
- 参数 `y`：查询点的纵坐标。
- 返回：最近站点的下标；点集为空或坐标非法时返回 −1。
- 说明：存在的意义是给调用方一个独立于单元构造的判定标准，用来交叉 验证 `Build` 的结果；复杂度 O(n)，不做任何加速。等距时返回 下标最小者。
#### `PolygonTriangulator`（类型）

```cpp
class PolygonTriangulator final {
```

简单多边形的三角化（耳切 + 凸多边形扇形）。

- 说明：输出三角形的顶点下标指向传入的多边形顶点表，绕向统一为逆时针； 输入非法（自交、重合顶点、面积为零）时返回空表，而不是拼出一个坏剖分。
#### `PolygonTriangulator::EarClip`（方法）

```cpp
static Collections::List<Triangle> EarClip( const Collections::List<Point2<Float64>>& polygon)
```

耳切法三角化一个简单多边形（凹多边形也可，绕向任意）。

- 参数 `polygon`：按边顺序给出的多边形顶点，首尾不要重复。
- 返回：n − 2 个逆时针三角形；输入非法时返回空表。
- 说明：共线顶点会产出零面积的退化三角形，这样三角形数仍严格是 n − 2， 且总面积与多边形的有向面积一致。支持范围仅限简单多边形：自交、重合顶点、 面积为零的输入一律返回空表。
#### `PolygonTriangulator::Fan`（方法）

```cpp
static Collections::List<Triangle> Fan( const Collections::List<Point2<Float64>>& convexPolygon)
```

凸多边形的扇形分割（从 0 号顶点向其它顶点做扇形）。

- 参数 `convexPolygon`：凸多边形的顶点，按边顺序给出，首尾不要重复。
- 返回：n − 2 个逆时针三角形；点数不足 3 时返回空表。
- 说明：**要求输入是凸多边形**：凹多边形用扇形分割会得到互相重叠的 三角形，本函数不检查凸性（需要检查请先调用 ComputationalGeometry::IsConvex）。顺时针输入会被自动翻转，以保证 输出三角形是逆时针。
#### `PolygonTriangulator::TotalArea`（方法）

```cpp
static Float64 TotalArea( const Collections::List<Point2<Float64>>& points, const Collections::List<Triangle>& triangles) noexcept
```

三角形集合的总面积（各三角形绝对面积之和）。

- 参数 `points`：顶点坐标表。
- 参数 `triangles`：三角形集合，下标索引 `points`。
- 返回：总面积；下标越界的三角形按 0 计入。
- 说明：三角形只记录下标，没有坐标就算不出面积，所以必须同时给出顶点表。