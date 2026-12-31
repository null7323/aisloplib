# ASL API 参考 · SignalProcessing

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 16 |
| 类型 / 别名 | 55 |
| 方法 / 函数 | 169 |
| 字段 | 192 |
| 枚举值 | 35 |
| 符号总数 | 451 |
| 已文档化 | 451 |

## 头文件

- `ASL/SignalProcessing/AdaptiveAnalysis.h`
- `ASL/SignalProcessing/CepstralAnalysis.h`
- `ASL/SignalProcessing/DaubechiesWavelet.h`
- `ASL/SignalProcessing/DigitalFilters.h`
- `ASL/SignalProcessing/DspPerfKernels.h`
- `ASL/SignalProcessing/Filters.h`
- `ASL/SignalProcessing/PeakAnalysis.h`
- `ASL/SignalProcessing/Resampling.h`
- `ASL/SignalProcessing/SignalProcessing.h`
- `ASL/SignalProcessing/SpectralAnalysis.h`
- `ASL/SignalProcessing/SubspaceMethods.h`
- `ASL/SignalProcessing/Transforms.h`
- `ASL/SignalProcessing/WaveletDenoising.h`
- `ASL/SignalProcessing/WaveletPacket.h`
- `ASL/SignalProcessing/WaveletTransform.h`
- `ASL/SignalProcessing/Windows.h`

## ASL/SignalProcessing/AdaptiveAnalysis.h

#### `TwoPi`（字段）

```cpp
inline constexpr Float64 TwoPi = 6.283185307179586476925286766559
```

2π 的双精度常量，与库内其他头文件保持同一串数字。

#### `PiValue`（字段）

```cpp
inline constexpr Float64 PiValue = 3.141592653589793238462643383279
```

π 的双精度常量，用于相位折叠与频率换算。

#### `IsFiniteSeries`（方法）

```cpp
inline bool IsFiniteSeries(const Collections::List<Float64>& values) noexcept
```

判断整个序列是否全部为有限样本。

- 参数 `values`：待检查的序列。
- 返回：每个样本都满足 isfinite 时为 true；空序列也算 true。
#### `FindExtrema`（方法）

```cpp
inline void FindExtrema(const Collections::List<Float64>& signal, Collections::List<Int32>& maxima, Collections::List<Int32>& minima)
```

找出信号的局部极大与局部极小下标（平台合并为一个极值，取平台中点）。

- 参数 `signal`：输入信号。
- 参数 `maxima`：输出：局部极大值下标，严格递增。
- 参数 `minima`：输出：局部极小值下标，严格递增。
- 说明：与 PeakAnalysis.h 的寻峰口径一致：首尾样本永远不算极值，因此长度小于 3 的信号没有任何极值。判据是「严格高于左邻、严格高于右侧平台之后的下一项」； 平台若一直延伸到末样本则不算极值。整个过程只做一次线性扫描。
#### `BuildEnvelope`（方法）

```cpp
inline bool BuildEnvelope(const Collections::List<Float64>& signal, const Collections::List<Int32>& knots, Collections::List<Float64>& envelope)
```

用过给定结点的三次样条求包络（自然边界 + 端点线性外推）。

- 参数 `signal`：被求包络的信号。
- 参数 `knots`：样条结点下标（严格递增），通常来自 FindExtrema。
- 参数 `envelope`：输出：与 signal 等长的包络。
- 返回：结点为空时返回 false 并清空 envelope；其余情形返回 true。
- 说明：结点数 1 时输出常数包络；结点数 2 时输出两点直线（含外推斜率）； 结点数不小于 3 时交给 NaturalCubicSpline，它在 [首结点, 末结点] 之外 按端点一阶导线性外推，正是 EMD 所需要的「extrema-extrapolated」边界。
#### `SiftChangeMeasure`（方法）

```cpp
inline Float64 SiftChangeMeasure(const Collections::List<Float64>& previous, const Collections::List<Float64>& current) noexcept
```

计算 Cauchy 型筛停止指标：前后两次候选的平方差能量与前一次的平方能量之比。

- 参数 `previous`：上一次的候选分量。
- 参数 `current`：本次筛出的候选分量。
- 返回：指标值；前一次能量为 0（全零信号）时返回 0，表示已收敛。
#### `SolveLinearSystem`（方法）

```cpp
inline bool SolveLinearSystem(Collections::List<Float64>& matrix, SizeType order, Collections::List<Float64>& right)
```

就地求解 order 阶线性方程组（部分主元的高斯消元）。

- 参数 `matrix`：行主序的 order×order 系数矩阵，会被覆盖。
- 参数 `order`：方程阶数。
- 参数 `right`：右端向量，返回时被解向量覆盖。
- 返回：矩阵相对非奇异时返回 true；主元退化（小于最大元乘 1e-14）返回 false。
#### `BuildGramMatrix`（方法）

```cpp
inline bool BuildGramMatrix(const Collections::List<Float64>& abscissae, SizeType order, Collections::List<Float64>& gram)
```

构造法方程的 Gram 矩阵：gram[i][j] = Σ abscissae[n]^(i+j)。

- 参数 `abscissae`：拟合自变量的取值序列。
- 参数 `order`：多项式阶数加一（基函数个数）。
- 参数 `gram`：输出：行主序 order×order 矩阵。
- 返回：输入合法时返回 true。
#### `RemoveMean`（方法）

```cpp
inline Collections::List<Float64> RemoveMean( const Collections::List<Float64>& values)
```

去除信号均值，避免重分配与 SG 的高阶幂被直流分量放大。

- 参数 `values`：输入序列。
- 返回：与输入等长、均值归零的新序列；空输入返回空列表。
#### `ImfResult`（类型）

```cpp
struct ImfResult final {
```

经验模态分解的结果。

#### `ImfResult::Success`（字段）

```cpp
bool Success = false
```

分解是否成功；成功表示至少筛出一个 IMF。

#### `ImfResult::Imfs`（字段）

```cpp
Collections::List<Collections::List<Float64>> Imfs
```

按频率由高到低排列的本征模态函数，每个 IMF 与输入等长。

#### `ImfResult::Residual`（字段）

```cpp
Collections::List<Float64> Residual
```

残余趋势；`Imfs` 之和加上它就是原信号（失败时等于输入）。

#### `ImfResult::TotalSifts`（字段）

```cpp
Int32 TotalSifts
```

累计执行的筛（sift）迭代次数，跨所有 IMF 求和。

#### `ImfResult::Error`（字段）

```cpp
String Error
```

失败原因；成功时为空字符串。

#### `EmpiricalModeDecomposition`（类型）

```cpp
class EmpiricalModeDecomposition final {
```

经验模态分解（EMD）。静态门面，无状态。

- 说明：实现的是 Huang 等人 1998 年原文里的筛过程，而不是「减去滑动平均」这类 简化替代：每一轮筛都重新找局部极值、用三次样条连成上下包络、取两者均值 再相减，停止用 Cauchy 型指标 `Σ(h_prev − h_new)² / Σ h_prev²` 与阈值比较。 外层把当前残余当作下一轮输入，直到残余的局部极大或局部极小少于 2 个。
#### `EmpiricalModeDecomposition::EmpiricalModeDecomposition`（方法）

```cpp
EmpiricalModeDecomposition()
```

禁用实例化，全部是静态函数。

#### `EmpiricalModeDecomposition::Decompose`（方法）

```cpp
static ImfResult Decompose(const Collections::List<Float64>& signal, Int32 maxImfs, Int32 maxSifts, Float64 siftTolerance)
```

把信号分解为一组本征模态函数与一个残余趋势。

- 参数 `signal`：待分解的实值信号，长度至少 5 且样本必须全部有限。
- 参数 `maxImfs`：最多提取的 IMF 个数，必须不小于 1。
- 参数 `maxSifts`：单个 IMF 内最多迭代的筛次数，必须不小于 1。
- 参数 `siftTolerance`：筛停止阈值，必须为正的有限值；文献常用 0.2 到 0.3。
- 返回：分解结果。失败时 `Success` 为 false、`Error` 给出原因，且 `Imfs` 为空、`Residual` 等于输入，因此 Imfs 之和加 Residual 仍精确等于输入。信号没有足够的极值（常数、单调、长度不足）也视为失败。
#### `EmpiricalModeDecomposition::EnvelopeUpper`（方法）

```cpp
static Collections::List<Float64> EnvelopeUpper( const Collections::List<Float64>& signal)
```

用局部极大值拟合上包络。

- 参数 `signal`：输入信号，长度至少 3。
- 返回：与输入等长的上包络；没有局部极大值（单调或常数信号）时返回空列表。
- 说明：结点是局部极大值下标，结点之间是自然三次样条（端点二阶导为 0）， 首末结点之外按结点处的样条斜率**线性外推**。只有一个极大值时返回常数。
#### `EmpiricalModeDecomposition::EnvelopeLower`（方法）

```cpp
static Collections::List<Float64> EnvelopeLower( const Collections::List<Float64>& signal)
```

用局部极小值拟合下包络。

- 参数 `signal`：输入信号，长度至少 3。
- 返回：与输入等长的下包络；没有局部极小值（单调或常数信号）时返回空列表。
- 说明：边界规则与 EnvelopeUpper 完全相同（自然三次样条 + 端点线性外推）。
#### `EmpiricalModeDecomposition::CountExtrema`（方法）

```cpp
static Int32 CountExtrema(const Collections::List<Float64>& signal)
```

统计局部极值（极大加极小）的总个数。

- 参数 `signal`：输入信号。
- 返回：极值个数；首尾样本不算极值，长度小于 3 时返回 0。
#### `EmpiricalModeDecomposition::CountZeroCrossings`（方法）

```cpp
static Int32 CountZeroCrossings(const Collections::List<Float64>& signal)
```

统计过零点个数（相邻样本符号变化次数）。

- 参数 `signal`：输入信号。
- 返回：符号变化次数；零按非负数处理；长度小于 2 时返回 0。
- 说明：与 CountExtrema 一起构成 IMF 的定义判据：合格的 IMF 必须满足 极值个数与过零数之差不超过 1。
#### `HilbertResult`（类型）

```cpp
struct HilbertResult final {
```

解析信号分析（Hilbert 变换）的结果。

#### `HilbertResult::Amplitude`（字段）

```cpp
Collections::List<Float64> Amplitude
```

瞬时幅度 |z[n]|，与输入等长。

#### `HilbertResult::Phase`（字段）

```cpp
Collections::List<Float64> Phase
```

解缠后的瞬时相位（弧度），与输入等长，可以超出 [-π, π]。

#### `HilbertResult::InstantaneousFrequency`（字段）

```cpp
Collections::List<Float64> InstantaneousFrequency
```

瞬时频率（Hz），与输入等长；由相位差分得到。

#### `HilbertResult::Success`（字段）

```cpp
bool Success = false
```

输入合法且解析信号构造成功时为 true。

#### `HilbertResult::Error`（字段）

```cpp
String Error
```

失败原因；成功时为空字符串。

#### `HilbertTransform`（类型）

```cpp
class HilbertTransform final {
```

Hilbert 变换与解析信号。静态门面，无状态。

- 说明：解析信号按频域定义构造：对实信号做 FFT，保留直流与（偶数长度下的） Nyquist 频点、把正频率乘 2、把负频率置 0，再做逆 FFT 得到复数序列 `z[n] = x[n] + i·H(x)[n]`。瞬时频率取相位差分的导数， 内部样本用中心差分、两端用单边差分，因此两端的取值天然带端点瞬态。
#### `HilbertTransform::HilbertTransform`（方法）

```cpp
HilbertTransform()
```

禁用实例化，全部是静态函数。

#### `HilbertTransform::Analyze`（方法）

```cpp
static HilbertResult Analyze(const Collections::List<Float64>& signal, Float64 sampleRate)
```

求解析信号并给出瞬时幅度、瞬时相位与瞬时频率。

- 参数 `signal`：实值信号，长度至少 4 且样本必须全部有限。
- 参数 `sampleRate`：采样率（Hz），必须是正的有限值。
- 返回：分析结果；失败时 `Success` 为 false、三个序列均为空、`Error` 给出原因。
- 说明：相位用 std::remainder 逐点解缠，因此不会在 ±π 处跳变； 瞬时频率为 `(φ[n+1] − φ[n−1])·fs/(4π)`（两端改用单边差商）。
#### `HilbertTransform::Quadrature`（方法）

```cpp
static Collections::List<Float64> Quadrature( const Collections::List<Float64>& signal)
```

只求 Hilbert 变换（解析信号的虚部）。

- 参数 `signal`：实值信号，长度至少 2 且样本必须全部有限。
- 返回：与输入等长的正交分量；输入非法（长度小于 2、含 NaN/inf）时返回空列表。
#### `ReassignedPoint`（类型）

```cpp
struct ReassignedPoint final {
```

重分配时频图中的一个点。

#### `ReassignedPoint::Time`（字段）

```cpp
Float64 Time = 0.0
```

重分配后的时间坐标（秒）。

#### `ReassignedPoint::Frequency`（字段）

```cpp
Float64 Frequency = 0.0
```

重分配后的频率坐标（Hz）。

#### `ReassignedPoint::Magnitude`（字段）

```cpp
Float64 Magnitude = 0.0
```

该点对应的加窗 DFT 幅度（未归一化，仅供加权与阈值比较）。

#### `ReassignedSpectrogram`（类型）

```cpp
class ReassignedSpectrogram final {
```

重分配短时傅里叶变换（reassigned spectrogram）。静态门面，无状态。

- 说明：推导（本实现采用的定义，务必与公式对照阅读）。设帧起点为 s、帧内下标为 n = 0..L−1、分析窗为实对称窗 h[n]（本类固定用 Windows::Create 的 Hann， 即 h[n] = 0.5 − 0.5·cos(2πn/(L−1))，端点 h[0] = h[L−1] = 0）， 单帧的离散短时谱为 S(ω) = Σ_n x[s+n]·h[n]·exp(−iωn)。 对单频分量 x[n] = A·exp(i(θ + ω0·n)) 有 S(ω) = A·exp(iθ)·Ĥ(ω − ω0)， 其中 Ĥ(ν) = Σ_n h[n]·exp(−iνn)。于是： （一）**时间加权谱** S_T(ω) = Σ_n n·h[n]·x[n]·exp(−iωn)。 因为 Σ_n n·h[n]·exp(−iνn) = i·dĤ/dν，且 h 关于 c = (L−1)/2 对称， 可推出 S_T(ω)/S(ω) = c + i·Ĥ′(ν)/Ĥ(ν)。Ĥ 为实偶函数、 Ĥ′ 为实奇函数，故虚部为纯虚、实部恰为窗中心 c。 因此 `t̂ = s + Re{S_T(ω)/S(ω)}` 给出该分量在本帧内的 时间重心（以样本为单位）。 （二）**窗导数谱** S_D(ω) = Σ_n h′[n]·x[n]·exp(−iωn)，h′ = dh/dn。 分部积分给出 ∫h′(t)·exp(−iνt)dt = iν·Ĥ(ν)，离散求和同形， 故 S_D(ω)/S(ω) = i·(ω − ω0)，即 Im{S_D/S} = ω − ω0。 因此 `f̂ = (k − Im{S_D(ω_k)/S(ω_k)}·L/(2π))·fs/L`（单位 Hz）。 说明：教科书上常见的写法是 `t̂ = t − Re{STFT_{T_h}/STFT_h}`， 那是**全局时间约定** S(t,ω) = ∫x(τ)h(τ−t)exp(−iωτ)dτ 下的形式；本实现用的是 逐帧局部约定（复指数以帧起点计），两者相差一个 exp(iωt) 相位因子， 时间项的符号因此相反。上面两段是本实现在局部约定下的完整推导。 Hann 窗取**对称**版本（分母 L−1）而不是周期版本，正是为了让 h′ 在两端也为 0，分部积分的边界项才真正消失；周期 Hann 在 n = L−1 处 不为零，会留下一个随频率线性增长的边界误差。
#### `ReassignedSpectrogram::ReassignedSpectrogram`（方法）

```cpp
ReassignedSpectrogram()
```

禁用实例化，全部是静态函数。

#### `ReassignedSpectrogram::DefaultRelativeThreshold`（字段）

```cpp
static constexpr Float64 DefaultRelativeThreshold = 1e-3
```

相对幅度阈值：低于该帧最大幅度的频点不参与重分配。

#### `ReassignedSpectrogram::Compute`（方法）

```cpp
static Collections::List<ReassignedPoint> Compute( const Collections::List<Float64>& signal, Int32 windowSize, Int32 hopSize, Float64 sampleRate)
```

计算信号的重分配时频表示。

- 参数 `signal`：实值信号，长度不小于 windowSize 且样本全部有限。
- 参数 `windowSize`：帧长度（样本数），必须不小于 4。
- 参数 `hopSize`：帧移（样本数），必须不小于 1。
- 参数 `sampleRate`：采样率（Hz），必须是正的有限值。
- 返回：重分配点列表，按帧、帧内按频点升序排列。参数非法或信号过短时返回空列表。
- 说明：每一帧对 k = 0..windowSize/2 的所有频点求 t̂ 与 f̂；幅度低于 `DefaultRelativeThreshold` 乘该帧最大幅度的频点被丢弃（否则弱频点的 相位噪声会把点散布到整张时频平面上）。f̂ 可能落在 [0, Nyquist] 之外， 这里**不做截断**，如实报出，便于调用方按自己的口径过滤。
#### `SavitzkyGolay`（类型）

```cpp
class SavitzkyGolay final {
```

Savitzky-Golay 平滑与求导。静态门面，无状态。

- 说明：窗口长度固定为 `2·halfWidth + 1`（永远是奇数，可逆性最好）， 中心样本位于窗口正中。系数由「对窗口内样本做 degree 阶最小二乘多项式拟合、 在中心求值（或求导后求值）」得到的线性泛函确定：法方程 `G u = m!·e_m`，其中 `G[i][j] = Σ_n v_n^(i+j)`、 `v_n = (n − halfWidth)/halfWidth` 为归一化自变量， 最终 FIR 系数为 `a_n = halfWidth^(−m)·Σ_i u_i·v_n^i`。 归一化使 Gram 矩阵的条件数只随阶数增长、不随窗宽增长。 法方程**只解一次**，之后就是一次 FIR 卷积，绝不逐样本重做拟合。 边界：内部区间 [halfWidth, N−1−halfWidth] 用卷积；两端各 halfWidth 个 样本改用「对边缘 2·halfWidth+1 个样本做同阶最小二乘拟合，再对拟合多项式 求 m 阶导并求值」的规则，与 scipy.signal.savgol_filter 的默认 mode='interp' 逐点同义。 不支持的输入：窗口长度大于信号长度（返回空列表）； polynomialOrder 大于等于窗口长度（返回空列表）； derivativeOrder 大于 polynomialOrder（返回空列表，scipy 在该情形返回全零窗）。 使用者应保证 polynomialOrder 不大于 8 且 halfWidth 不大于 50， 再大时法方程的条件数会让系数失去意义。
#### `SavitzkyGolay::SavitzkyGolay`（方法）

```cpp
SavitzkyGolay()
```

禁用实例化，全部是静态函数。

#### `SavitzkyGolay::TryGetCoefficients`（方法）

```cpp
static bool TryGetCoefficients(Int32 halfWidth, Int32 polynomialOrder, Int32 derivativeOrder, Collections::List<Float64>& coefficients)
```

计算窗口长度 2·halfWidth+1 的 Savitzky-Golay FIR 系数。

- 参数 `halfWidth`：半窗宽（样本数），必须不小于 0。
- 参数 `polynomialOrder`：拟合多项式的阶数，必须小于窗口长度。
- 参数 `derivativeOrder`：求导阶数，必须不小于 0 且不大于 polynomialOrder。
- 参数 `coefficients`：输出：长度为 2·halfWidth+1 的系数，按「点积序」排列， 即 `coefficients[j]` 乘的是窗口内第 j 个样本（最左端）。 与 scipy.signal.savgol_coeffs(..., use='dot') 的顺序相同。 失败时被清空。
- 返回：参数合法且法方程非奇异时返回 true。
#### `SavitzkyGolay::Smooth`（方法）

```cpp
static Collections::List<Float64> Smooth( const Collections::List<Float64>& signal, Int32 halfWidth, Int32 polynomialOrder)
```

对信号做 Savitzky-Golay 平滑（零阶导）。

- 参数 `signal`：输入信号，长度必须不小于 2·halfWidth+1。
- 参数 `halfWidth`：半窗宽，必须不小于 0。
- 参数 `polynomialOrder`：拟合多项式阶数，必须小于窗口长度。
- 返回：与输入等长的平滑结果；参数非法或信号过短时返回空列表。
- 说明：等价于 Derivative(signal, halfWidth, polynomialOrder, 0)。
#### `SavitzkyGolay::Derivative`（方法）

```cpp
static Collections::List<Float64> Derivative( const Collections::List<Float64>& signal, Int32 halfWidth, Int32 polynomialOrder, Int32 derivativeOrder)
```

对信号做 Savitzky-Golay 求导滤波。

- 参数 `signal`：输入信号，长度必须不小于 2·halfWidth+1。
- 参数 `halfWidth`：半窗宽，必须不小于 0。
- 参数 `polynomialOrder`：拟合多项式阶数，必须小于窗口长度。
- 参数 `derivativeOrder`：求导阶数，必须不小于 0 且不大于 polynomialOrder。
- 返回：与输入等长的结果，单位是「信号单位 / 样本^derivativeOrder」； 参数非法或信号过短时返回空列表。
#### `AdaptiveAnalysis`（类型）

```cpp
class AdaptiveAnalysis final {
```

非平稳信号的自适应分析门面：主瞬时频率估计与移动中位数去趋势。

- 说明：这里只放跨模块的组合逻辑：先做 Hilbert 分析，再按瞬时幅度平方加权统计 瞬时频率的众数；以及用移动中位数估计慢变趋势。单点算法请直接用 HilbertTransform / EmpiricalModeDecomposition / SavitzkyGolay。
#### `AdaptiveAnalysis::AdaptiveAnalysis`（方法）

```cpp
AdaptiveAnalysis()
```

禁用实例化，全部是静态函数。

#### `AdaptiveAnalysis::DefaultFrequencyBins`（字段）

```cpp
static constexpr Int32 DefaultFrequencyBins = 256
```

主瞬时频率直方图的默认分层数。

#### `AdaptiveAnalysis::TryGetDominant`（方法）

```cpp
static bool TryGetDominant(const Collections::List<Float64>& signal, Float64 sampleRate, Float64& frequency, Float64& amplitude)
```

求信号的主导瞬时频率及其幅度。

- 参数 `signal`：实值信号，长度至少 4 且样本必须全部有限。
- 参数 `sampleRate`：采样率（Hz），必须是正的有限值。
- 参数 `frequency`：输出：主导瞬时频率（Hz）。
- 参数 `amplitude`：输出：主导频带内的平均瞬时幅度。
- 返回：分析成功时为 true；失败时两个输出都被置 0。
- 说明：算法：对信号做 HilbertTransform::Analyze，把瞬时频率按 [0, Nyquist] 均分成 DefaultFrequencyBins 个格子，每格累加 |幅度|² 作为权重；取权重最大的格子，再把该格子及其左右各一格内的 所有样本按 |幅度|² 加权平均，得到亚格精度的频率与平均幅度。 对单音信号它等于该音频率；对双音信号它给出能量较大的那个。
#### `AdaptiveAnalysis::Trend`（方法）

```cpp
static Collections::List<Float64> Trend(const Collections::List<Float64>& signal, Int32 window)
```

用移动中位数估计信号的慢变趋势。

- 参数 `signal`：输入信号。
- 参数 `window`：窗口长度（样本数）；偶数会被向上取成奇数，小于 1 视为 1。
- 返回：与输入等长的趋势序列；空输入返回空列表。调用方用输入减去它即完成去趋势。
- 说明：每个位置取 [i − r, i + r]（r = window/2）在数组边界处截断后的中位数； 截断后元素个数为偶数时取中间两个的平均值。中位数对尖峰不敏感， 因此比移动平均更不易把脉冲拖进趋势里。复杂度 O(N·window·log window)。
## ASL/SignalProcessing/CepstralAnalysis.h

#### `MelOptions`（类型）

```cpp
struct MelOptions {
```

Mel 滤波器的构造选项。

#### `MelOptions::SampleRate`（字段）

```cpp
Float64 SampleRate = 16000.0
```

采样率，仅用于把 Mel 刻度换算成赫兹；单位赫兹。

#### `MelOptions::FftSize`（字段）

```cpp
Int32 FftSize = 512
```

FFT 点数（滤波器组的频率分辨率）。

#### `MelOptions::FilterCount`（字段）

```cpp
Int32 FilterCount = 26
```

Mel 滤波器个数，通常 20~40。

#### `MelOptions::MinimumFrequency`（字段）

```cpp
Float64 MinimumFrequency = 0.0
```

最低截止频率（赫兹）。

#### `MelOptions::MaximumFrequency`（字段）

```cpp
Float64 MaximumFrequency = 0.0
```

最高截止频率（赫兹）；≤0 表示取采样率的一半。

#### `CepstralResult`（类型）

```cpp
struct CepstralResult {
```

倒谱分析与 Mel 频率倒谱系数的结果。

#### `CepstralResult::Coefficients`（字段）

```cpp
Collections::List<Float64> Coefficients
```

倒谱系数（或 MFCC 分量）。

#### `CepstralResult::Peaks`（字段）

```cpp
Collections::List<SizeType> Peaks
```

倒谱上的显著峰位置（样点索引）；Reconstruct 之外的诊断用。

#### `CepstralResult::Success`（字段）

```cpp
bool Success = false
```

是否计算成功。

#### `CepstralResult::Error`（字段）

```cpp
String Error
```

失败原因；成功时为空串。

#### `CepstralAnalysis`（类型）

```cpp
class CepstralAnalysis final {
```

实倒谱、Mel 滤波器组与 MFCC。

- 说明：纯静态门面，无状态。所有频率参数单位为赫兹或 rad/sample，逐处注明。
#### `CepstralAnalysis::HertzToMel`（方法）

```cpp
static Float64 HertzToMel(Float64 hertz)
```

把赫兹换算成 Mel（HTK 公式）。

- 参数 `hertz`：频率，赫兹。
- 返回：Mel 刻度值。
#### `CepstralAnalysis::MelToHertz`（方法）

```cpp
static Float64 MelToHertz(Float64 mel)
```

把 Mel 换算回赫兹（HTK 公式的逆）。

- 参数 `mel`：Mel 刻度值。
- 返回：频率，赫兹。
#### `CepstralAnalysis::RealCepstrum`（方法）

```cpp
static CepstralResult RealCepstrum(const Collections::List<Float64>& frame)
```

实倒谱：对 log|FFT(x)| 再做逆变换。

- 参数 `frame`：一帧已加窗的实信号。
- 返回：倒谱系数（长度等于输入长度）；失败时 Success=false。
- 说明：实现按 DCT 形式（与逆 FFT 的实部等价），避免引入复数容器。 系数的物理含义：c[0] 是平均对数能量，c[k] 对应「每 k 个样点一个周期」的 谱包络起伏。基频的倒频位置约等于采样率/基频（以样点为单位）。 输入全零或长度为 0 时返回失败：log(0) 无处可去，静默返回 -inf 会让 上层拿到看起来合法的数值。
#### `CepstralAnalysis::MelFilterBank`（方法）

```cpp
static Mathematics::Matrix<Float64> MelFilterBank(const MelOptions& options)
```

构造 Mel 三角滤波器组。

- 参数 `options`：采样率、FFT 点数与滤波器个数。
- 返回：FilterCount×(FftSize/2+1) 的矩阵，第 i 行是第 i 个滤波器的权重。
- 说明：三角滤波器的中心频率在 Mel 刻度上等间隔，覆盖 [MinimumFrequency, MaximumFrequency]。每行权重和为 1（在连续理想情况下； 离散化后允许 < 1，因为窄滤波器可能只覆盖一个频点）。 列数取 FftSize/2+1，与单边幅度谱对齐。
#### `CepstralAnalysis::MelFrequencyCepstrum`（方法）

```cpp
static CepstralResult MelFrequencyCepstrum( const Collections::List<Float64>& frame, const MelOptions& options, Int32 coefficientCount = 13)
```

计算 MFCC：Mel 滤波 → 对数 → DCT。

- 参数 `frame`：一帧已加窗的实信号。
- 参数 `options`：Mel 滤波器组设置。
- 参数 `coefficientCount`：保留的倒谱系数个数（含 c0）；≤0 表示全部保留。
- 返回：MFCC 系数；失败时 Success=false。
- 说明：步骤严格按 HTK 惯例： 1. 单边幅度谱 |X[k]|，k = 0..FftSize/2； 2. 用 Mel 滤波器组加权求和（不是求平均：三角滤波器已归一到峰值 1）； 3. 取自然对数（HTK 用 log，不是 log10）； 4. DCT-II（正交归一化），取前 coefficientCount 个系数。 与 numpy/scipy 的对照实验在 tests 里，逐位比对 log 滤波能量与 DCT 输出。
#### `CepstralAnalysis::FindPitchPeaks`（方法）

```cpp
static CepstralResult FindPitchPeaks(const Collections::List<Float64>& cepstrum, Int32 minimumQuefrency, Int32 maximumQuefrency, Int32 peakCount = 3)
```

在倒谱上找显著峰（用于基频估计）。

- 参数 `cepstrum`：RealCepstrum 的输出。
- 参数 `minimumQuefrency`：最小倒频（样点），通常取 2~3。
- 参数 `maximumQuefrency`：最大倒频（样点）；0 表示取长度的一半。
- 参数 `peakCount`：最多返回几个峰。
- 返回：峰位置（倒频，单位样点），按幅度降序；失败时 Success=false。
- 说明：基频的倒频 = 采样率 / 基频（以样点计）。例如 16 kHz 采样、100 Hz 基频 对应倒频 160。峰的位置就是候选周期，调用方拿它取倒数即得基频。
## ASL/SignalProcessing/DaubechiesWavelet.h

#### `IsSupportedVanishingMoments`（方法）

```cpp
inline bool IsSupportedVanishingMoments(UInt32 vanishingMoments) noexcept
```

判断消失矩是否受支持（仅 db2 / db4）。

- 参数 `vanishingMoments`：消失矩个数。
- 返回：为 2 或 4 时返回 true。
#### `LowPassTable`（方法）

```cpp
inline const std::vector<Float64>& LowPassTable(UInt32 vanishingMoments)
```

取低通尺度滤波系数 h[0..2p-1]（Daubechies causal 顺序）。 用函数内静态表避免每次变换都重新构造小数组。

- 参数 `vanishingMoments`：消失矩个数（2 或 4）。
- 返回：低通系数表的常量引用；非法输入返回空表。
#### `HighPassFromLowPass`（方法）

```cpp
inline std::vector<Float64> HighPassFromLowPass(const std::vector<Float64>& lowPass)
```

由正交镜像关系生成高通系数 g[k] = (-1)^k · h[2p-1-k]。 该镜像使滤波器组满足 QMF 条件，是完美重构的代数前提。

- 参数 `lowPass`：低通系数 h[0..2p-1]。
- 返回：等长的高通系数 g[0..2p-1]。
#### `WrapIndex`（方法）

```cpp
inline SizeType WrapIndex(Int64 index, SizeType period) noexcept
```

周期延拓索引：把可能为负的整数索引折叠到 [0, period)。 使用有符号中间量再取正模，避免无符号回绕导致错误索引。

- 参数 `index`：原始（可能有负）索引。
- 参数 `period`：周期，必须大于 0。
- 返回：[0, period) 内的等价索引。
#### `IsDivisibleByPowerOfTwo`（方法）

```cpp
inline bool IsDivisibleByPowerOfTwo(SizeType length, UInt32 layers) noexcept
```

检查 length 能否被 2^layers 整除。逐次折半而不是先算 2^layers， 避免层数很大时整数溢出；一旦出现奇数或折半到 0 即可提前判定失败。

- 参数 `length`：待检查的长度。
- 参数 `layers`：层数。
- 返回：可整除且折半后仍非空时返回 true。
#### `ForwardCore`（方法）

```cpp
inline Collections::List<Float64> ForwardCore( const Collections::List<Float64>& input, UInt32 vanishingMoments)
```

单层分析核心：周期延拓卷积 + 偶相位下采样，返回 [cA | cD]。 前半段 cA[i] = Σ_k h[k]·x[2i-k]，后半段 cD[i] = Σ_k g[k]·x[2i-k]。

- 参数 `input`：输入信号（长度必须为正偶数）。
- 参数 `vanishingMoments`：消失矩（2 或 4）。
- 返回：长度与输入相同的打包系数 [cA | cD]。
#### `InverseCore`（方法）

```cpp
inline Collections::List<Float64> InverseCore( const Collections::List<Float64>& coefficients, UInt32 vanishingMoments)
```

单层综合核心：对 cA/cD 插零上采样后与 h/g 卷积，周期延拓还原原信号。 x[n] = Σ_{n+k 偶} h[k]·cA[(n+k)/2] + g[k]·cD[(n+k)/2]； 系数下标同样按 half 取模，因为下采样后的 cA/cD 自身就是长度 half 的周期序列。

- 参数 `coefficients`：打包系数 [cA | cD]（长度必须为正偶数）。
- 参数 `vanishingMoments`：消失矩（2 或 4）。
- 返回：还原的信号，长度与 coefficients 相同。
#### `DaubechiesWavelet`（类型）

```cpp
class DaubechiesWavelet final {
```

Daubechies db2 / db4 正交离散小波变换。 全部为静态函数，不可实例化；与 Transforms 中的 Haar 模块相互独立。

#### `DaubechiesWavelet::DaubechiesWavelet`（方法）

```cpp
DaubechiesWavelet()
```

禁用实例化。

#### `DaubechiesWavelet::Forward`（方法）

```cpp
static Collections::List<Float64> Forward( const Collections::List<Float64>& input, UInt32 vanishingMoments)
```

正向单层 DWT：卷积 + 偶相位下采样，返回 [cA | cD]，各 n/2 项。 周期延拓使该变换正交，因此满足 Parseval 能量守恒。

- 参数 `input`：输入信号，长度必须为正偶数。
- 参数 `vanishingMoments`：消失矩，只能为 2（db2）或 4（db4）。
- 返回：[cA | cD]；参数非法时返回空 List。
#### `DaubechiesWavelet::Inverse`（方法）

```cpp
static Collections::List<Float64> Inverse( const Collections::List<Float64>& coefficients, UInt32 vanishingMoments)
```

反向单层 IDWT：上采样 + 卷积，拼回原信号。 与 Forward 使用同一组 h/g，故 Inverse(Forward(x)) 逐点等于 x（浮点容差内）。

- 参数 `coefficients`：Forward 输出的 [cA | cD]，长度必须为正偶数。
- 参数 `vanishingMoments`：消失矩，只能为 2 或 4。
- 返回：重构信号；参数非法时返回空 List。
#### `DaubechiesWavelet::MultiLevelForward`（方法）

```cpp
static Collections::List<Float64> MultiLevelForward( const Collections::List<Float64>& input, UInt32 vanishingMoments, UInt32 layers)
```

多层 DWT：对近似系数反复做单层分解 layers 次。 长度必须能被 2^layers 整除；返回金字塔布局 [最深 cA | 最深 cD | ... | 第 1 层 cD]，总长度等于输入长度。 layers=0 时不分解，原样返回输入。

- 参数 `input`：输入信号。
- 参数 `vanishingMoments`：消失矩，只能为 2 或 4。
- 参数 `layers`：分解层数。
- 返回：打包的多层系数；参数非法时返回空 List。
#### `DaubechiesWavelet::MultiLevelInverse`（方法）

```cpp
static Collections::List<Float64> MultiLevelInverse( const Collections::List<Float64>& coefficients, UInt32 vanishingMoments, UInt32 layers)
```

多层 IDWT：按 MultiLevelForward 的打包布局逐层由深到浅重构。 每层 cD 的长度恰等于该层近似长度，故只需 layers 与总长度即可切分。 layers=0 时原样返回 coefficients。

- 参数 `coefficients`：MultiLevelForward 输出的打包系数。
- 参数 `vanishingMoments`：消失矩，只能为 2 或 4。
- 参数 `layers`：分解时使用的层数。
- 返回：重构信号；参数非法时返回空 List。
#### `DaubechiesWavelet::LowPassCoefficients`（方法）

```cpp
static Collections::List<Float64> LowPassCoefficients( UInt32 vanishingMoments)
```

暴露低通尺度滤波系数 h[0..2p-1] 供外部核对。 db2 为解析式四项；db4 为权威表八项（∑h=√2、∑h²=1）。

- 参数 `vanishingMoments`：消失矩，只能为 2 或 4。
- 返回：低通系数列表；非法消失矩返回空 List。
## ASL/SignalProcessing/DigitalFilters.h

#### `FilterKind`（类型）

```cpp
enum class FilterKind : UInt8 {
```

滤波器类型，频响形状由归一化截止频率界定。

#### `LowPass`（枚举值）

```cpp
LowPass = 0
```

低通：直流幅度锚定为 1，节数 ceil(阶数 / 2)。

#### `HighPass`（枚举值）

```cpp
HighPass = 1
```

高通：Nyquist 幅度锚定为 1，节数 ceil(阶数 / 2)。

#### `BandPass`（枚举值）

```cpp
BandPass = 2
```

带通：通带几何中心幅度锚定为 1，节数为 2*阶数。

#### `BandStop`（枚举值）

```cpp
BandStop = 3
```

带阻：直流幅度锚定为 1，节数为 2*阶数。

#### `SosSection`（类型）

```cpp
struct SosSection final {
```

二阶节系数，按 [B0 B1 B2 A0 A1 A2] 排列且 A0 恒为 1。

#### `SosSection::B0`（字段）

```cpp
Float64 B0 = 0.0
```

前馈 B0。

#### `SosSection::B1`（字段）

```cpp
Float64 B1 = 0.0
```

前馈 B1。

#### `SosSection::B2`（字段）

```cpp
Float64 B2 = 0.0
```

前馈 B2；一阶节恒为 0。

#### `SosSection::A0`（字段）

```cpp
Float64 A0 = 1.0
```

反馈 A0；按本文件的约定恒为 1。

#### `SosSection::A1`（字段）

```cpp
Float64 A1 = 0.0
```

反馈 A1。

#### `SosSection::A2`（字段）

```cpp
Float64 A2 = 0.0
```

反馈 A2；一阶节恒为 0。

#### `SosFilter`（类型）

```cpp
struct SosFilter final {
```

二阶节级联表示的 IIR 滤波器；节数为 0 表示设计失败。

#### `SosFilter::Sections`（字段）

```cpp
Collections::List<SosSection> Sections
```

按应用顺序排列的节，前一个节的输出是后一个节的输入。

#### `SosFilter::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断设计是否失败。

- 返回：没有任何节（即参数非法）时返回 true。
#### `SosFilter::Count`（方法）

```cpp
SizeType Count() const noexcept
```

取节的个数。

- 返回：节的个数，一阶尾节也计作一节。
#### `FilterDesign`（类型）

```cpp
class FilterDesign final {
```

Butterworth / Chebyshev I / Chebyshev II 三种经典的 SOS 设计。

- 说明：三个设计族共用同一条流水线：模拟原型 → 预畸变 → 频率变换 → 双线性变换 → 共轭对分组 → 增益分摊。归一化频率一律以 Nyquist 为单位。
#### `FilterDesign::FilterDesign`（方法）

```cpp
FilterDesign()
```

禁用实例化，全部是静态函数。

#### `FilterDesign::Butterworth`（方法）

```cpp
static SosFilter Butterworth(SizeType order, Float64 cutoff, FilterKind kind)
```

Butterworth 设计（通带最平坦，截止处恒为 -3.0103 dB）。

- 参数 `order`：阶数，必须不小于 1。
- 参数 `cutoff`：归一化截止频率，取值 (0, 0.5)。
- 参数 `kind`：只能是低通或高通；带通/带阻请用四参数重载。
- 返回：SOS 级联；参数非法或 kind 是带通/带阻时 Sections 为空。
#### `FilterDesign::Butterworth`（方法）

```cpp
static SosFilter Butterworth(SizeType order, Float64 lowCutoff, Float64 highCutoff, FilterKind kind)
```

Butterworth 带通/带阻设计，显式给出通带或阻带的两个边界。

- 参数 `order`：阶数，必须不小于 1；输出节数为 2*order。
- 参数 `lowCutoff`：下边界归一化频率，取值 (0, highCutoff)。
- 参数 `highCutoff`：上边界归一化频率，取值 (lowCutoff, 0.5)。
- 参数 `kind`：四个类型都接受；低通/高通只用 lowCutoff 作截止频率。
- 返回：SOS 级联；参数非法时 Sections 为空。
#### `FilterDesign::ChebyshevI`（方法）

```cpp
static SosFilter ChebyshevI(SizeType order, Float64 rippleDb, Float64 cutoff, FilterKind kind)
```

Chebyshev I 设计（通带等波纹，过渡带比 Butterworth 更陡）。

- 参数 `order`：阶数，必须不小于 1。
- 参数 `rippleDb`：通带纹波（dB），必须大于 0；通带峰谷差恰为 rippleDb。
- 参数 `cutoff`：归一化截止频率，取值 (0, 0.5)；该处幅度首次跌到 -rippleDb。
- 参数 `kind`：只能是低通或高通。
- 返回：SOS 级联；参数非法时 Sections 为空。
#### `FilterDesign::ChebyshevI`（方法）

```cpp
static SosFilter ChebyshevI(SizeType order, Float64 rippleDb, Float64 lowCutoff, Float64 highCutoff, FilterKind kind)
```

Chebyshev I 带通/带阻设计。

- 参数 `order`：阶数，必须不小于 1；输出节数为 2*order。
- 参数 `rippleDb`：通带纹波（dB），必须大于 0。
- 参数 `lowCutoff`：下边界归一化频率，取值 (0, highCutoff)。
- 参数 `highCutoff`：上边界归一化频率，取值 (lowCutoff, 0.5)。
- 参数 `kind`：四个类型都接受；低通/高通只用 lowCutoff。
- 返回：SOS 级联；参数非法时 Sections 为空。
#### `FilterDesign::ChebyshevII`（方法）

```cpp
static SosFilter ChebyshevII(SizeType order, Float64 stopbandDb, Float64 cutoff, FilterKind kind)
```

Chebyshev II 设计（通带最平坦，阻带等波纹）。

- 参数 `order`：阶数，必须不小于 1。
- 参数 `stopbandDb`：阻带最小衰减（dB），必须大于 0。
- 参数 `cutoff`：归一化截止频率，取值 (0, 0.5)；该处幅度首次到达 -stopbandDb。
- 参数 `kind`：只能是低通或高通。
- 返回：SOS 级联；参数非法时 Sections 为空。
#### `FilterDesign::ChebyshevII`（方法）

```cpp
static SosFilter ChebyshevII(SizeType order, Float64 stopbandDb, Float64 lowCutoff, Float64 highCutoff, FilterKind kind)
```

Chebyshev II 带通/带阻设计。

- 参数 `order`：阶数，必须不小于 1；输出节数为 2*order。
- 参数 `stopbandDb`：阻带最小衰减（dB），必须大于 0。
- 参数 `lowCutoff`：下边界归一化频率，取值 (0, highCutoff)。
- 参数 `highCutoff`：上边界归一化频率，取值 (lowCutoff, 0.5)。
- 参数 `kind`：四个类型都接受；低通/高通只用 lowCutoff。
- 返回：SOS 级联；参数非法时 Sections 为空。
#### `SosFilterRunner`（类型）

```cpp
class SosFilterRunner final {
```

SOS 级联的应用与频响计算。

#### `SosFilterRunner::SosFilterRunner`（方法）

```cpp
SosFilterRunner()
```

禁用实例化，全部是静态函数。

#### `SosFilterRunner::Apply`（方法）

```cpp
static Collections::List<Float64> Apply(const SosFilter& filter, const Collections::List<Float64>& input)
```

用转置直接 II 型逐节滤波，初始状态全零（与 sosfilt 的 zi = 0 一致）。

- 参数 `filter`：SOS 级联；为空时原样返回空列表。
- 参数 `input`：输入信号。
- 返回：滤波结果，长度与 input 相同；filter 为空时返回空列表。
#### `SosFilterRunner::FrequencyResponse`（方法）

```cpp
static void FrequencyResponse(const SosFilter& filter, const Collections::List<Float64>& freqsNormalized, Collections::List<Float64>& magnitudeDb)
```

计算 H(e^{jw}) 的幅度谱，w = pi * f，f 为归一化频率。

- 参数 `filter`：SOS 级联；为空时把输出清空。
- 参数 `freqsNormalized`：归一化频率列表，0 对应直流，1 对应 Nyquist。
- 参数 `magnitudeDb`：输出幅度（dB），与输入等长并按同序对应。
## ASL/SignalProcessing/DspPerfKernels.h

#### `DspPerfKernels`（类型）

```cpp
class DspPerfKernels final {
```

信号处理窗口与缩放内核。

#### `DspPerfKernels::DspPerfKernels`（方法）

```cpp
DspPerfKernels()
```

静态类，禁止实例化。

#### `DspPerfKernels::DspPerfKernelsSlidingSum`（方法）

```cpp
static void DspPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `DspPerfKernels::DspPerfKernelsPrefixSum`（方法）

```cpp
static void DspPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
```

就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `dst`：输出前缀和数组。
- 返回：无。
#### `DspPerfKernels::DspPerfKernelsEvaluatePoly`（方法）

```cpp
static double DspPerfKernelsEvaluatePoly(double x, const double* c) noexcept
```

7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。

- 参数 `x`：求值点。
- 参数 `c`：8 项系数数组（从常数项起）。
- 返回：多项式值。
## ASL/SignalProcessing/Filters.h

#### `ConvolutionMode`（类型）

```cpp
enum class ConvolutionMode : UInt8 {
```

卷积输出模式。

#### `Full`（枚举值）

```cpp
Full = 0
```

完整卷积，长度 n + m - 1。

#### `Same`（枚举值）

```cpp
Same = 1
```

与输入等长的居中片段。

#### `Valid`（枚举值）

```cpp
Valid = 2
```

无零填充的有效卷积，长度 n - m + 1。

#### `BiquadCoefficients`（类型）

```cpp
struct BiquadCoefficients final {
```

归一化后的二阶 IIR 系数。

#### `BiquadCoefficients::B0`（字段）

```cpp
Float64 B0 = 0.0
```

前馈 b0。

#### `BiquadCoefficients::B1`（字段）

```cpp
Float64 B1 = 0.0
```

前馈 b1。

#### `BiquadCoefficients::B2`（字段）

```cpp
Float64 B2 = 0.0
```

前馈 b2。

#### `BiquadCoefficients::A1`（字段）

```cpp
Float64 A1 = 0.0
```

反馈 a1（已按 a0 归一化）。

#### `BiquadCoefficients::A2`（字段）

```cpp
Float64 A2 = 0.0
```

反馈 a2（已按 a0 归一化）。

#### `Filters`（类型）

```cpp
class Filters final {
```

线性卷积与平滑。

#### `Filters::Filters`（方法）

```cpp
Filters()
```

禁用实例化，全部是静态函数。

#### `Filters::Convolve`（方法）

```cpp
static Collections::List<Float64> Convolve( const Collections::List<Float64>& input, const Collections::List<Float64>& kernel, ConvolutionMode mode = ConvolutionMode::Same)
```

离散卷积（输入 x 与核 h）。

- 参数 `input`：输入信号。
- 参数 `kernel`：卷积核。
- 参数 `mode`：输出裁剪模式。
- 返回：卷积结果；数据为空或 Valid 长度不足时返回空列表。
#### `Filters::MovingAverage`（方法）

```cpp
static Collections::List<Float64> MovingAverage( const Collections::List<Float64>& input, SizeType radius)
```

滑动均值平滑（边界按可用样本数平均）。

- 参数 `input`：输入信号。
- 参数 `radius`：单侧半径，窗口长度 2*radius+1。
- 返回：平滑后的序列。
#### `Filters::MedianFilter`（方法）

```cpp
static Collections::List<Float64> MedianFilter( const Collections::List<Float64>& input, SizeType radius)
```

中值滤波（边界复制）。

- 参数 `input`：输入信号。
- 参数 `radius`：单侧半径。
- 返回：滤波后的序列。
#### `Fir`（类型）

```cpp
class Fir final {
```

FIR 滤波器设计（加窗 sinc）。

#### `Fir::Fir`（方法）

```cpp
Fir()
```

禁用实例化，全部是静态函数。

#### `Fir::DesignLowPass`（方法）

```cpp
static Collections::List<Float64> DesignLowPass( SizeType taps, Float64 normalizedCutoff, WindowType window = WindowType::Hamming, Float64 parameter = 0.0)
```

理想低通的加窗脉冲响应。

- 参数 `taps`：抽头数（奇数时群延迟为整数）。
- 参数 `normalizedCutoff`：归一化截止频率，取值 (0, 0.5)。
- 参数 `window`：窗类型。
- 参数 `parameter`：Kaiser 的 beta 或 Gaussian 的 sigma 比例。
- 返回：FIR 系数。
#### `Fir::DesignHighPass`（方法）

```cpp
static Collections::List<Float64> DesignHighPass( SizeType taps, Float64 normalizedCutoff, WindowType window = WindowType::Hamming, Float64 parameter = 0.0)
```

高通 FIR（由全通减去低通得到）。

- 参数 `taps`：抽头数。
- 参数 `normalizedCutoff`：归一化截止频率，取值 (0, 0.5)。
- 参数 `window`：窗类型。
- 参数 `parameter`：窗参数。
- 返回：FIR 系数。
#### `Fir::DesignBandPass`（方法）

```cpp
static Collections::List<Float64> DesignBandPass( SizeType taps, Float64 lowCutoff, Float64 highCutoff, WindowType window = WindowType::Hamming, Float64 parameter = 0.0)
```

带通 FIR（高截止低通减低截止低通）。

- 参数 `taps`：抽头数。
- 参数 `lowCutoff`：低归一化截止频率。
- 参数 `highCutoff`：高归一化截止频率。
- 参数 `window`：窗类型。
- 参数 `parameter`：窗参数。
- 返回：FIR 系数。
#### `Fir::DesignBandStop`（方法）

```cpp
static Collections::List<Float64> DesignBandStop( SizeType taps, Float64 lowCutoff, Float64 highCutoff, WindowType window = WindowType::Hamming, Float64 parameter = 0.0)
```

带阻 FIR（全通减去带通）。

- 参数 `taps`：抽头数。
- 参数 `lowCutoff`：低归一化截止频率。
- 参数 `highCutoff`：高归一化截止频率。
- 参数 `window`：窗类型。
- 参数 `parameter`：窗参数。
- 返回：FIR 系数。
#### `Fir::Apply`（方法）

```cpp
static Collections::List<Float64> Apply( const Collections::List<Float64>& input, const Collections::List<Float64>& taps, ConvolutionMode mode = ConvolutionMode::Same)
```

用 FIR 系数滤波信号。

- 参数 `input`：输入信号。
- 参数 `taps`：FIR 系数。
- 参数 `mode`：输出裁剪模式。
- 返回：滤波结果。
#### `Biquad`（类型）

```cpp
class Biquad final {
```

RBJ 双二阶滤波器系数设计与应用。

#### `Biquad::Biquad`（方法）

```cpp
Biquad()
```

禁用实例化，全部是静态函数。

#### `Biquad::LowPass`（方法）

```cpp
static BiquadCoefficients LowPass(Float64 frequency, Float64 sampleRate, Float64 q = 0.7071067811865476)
```

二阶低通。

- 参数 `frequency`：截止频率（Hz）。
- 参数 `sampleRate`：采样率（Hz）。
- 参数 `q`：品质因数。
- 返回：归一化系数。
#### `Biquad::HighPass`（方法）

```cpp
static BiquadCoefficients HighPass(Float64 frequency, Float64 sampleRate, Float64 q = 0.7071067811865476)
```

二阶高通。

- 参数 `frequency`：截止频率（Hz）。
- 参数 `sampleRate`：采样率（Hz）。
- 参数 `q`：品质因数。
- 返回：归一化系数。
#### `Biquad::BandPass`（方法）

```cpp
static BiquadCoefficients BandPass(Float64 frequency, Float64 sampleRate, Float64 q = 1.0)
```

恒峰值增益带通。

- 参数 `frequency`：中心频率（Hz）。
- 参数 `sampleRate`：采样率（Hz）。
- 参数 `q`：品质因数。
- 返回：归一化系数。
#### `Biquad::Notch`（方法）

```cpp
static BiquadCoefficients Notch(Float64 frequency, Float64 sampleRate, Float64 q = 1.0)
```

陷波（带阻）。

- 参数 `frequency`：中心频率（Hz）。
- 参数 `sampleRate`：采样率（Hz）。
- 参数 `q`：品质因数。
- 返回：归一化系数。
#### `Biquad::Peaking`（方法）

```cpp
static BiquadCoefficients Peaking(Float64 frequency, Float64 sampleRate, Float64 gainDb, Float64 q = 1.0)
```

峰值均衡（boost/cut）。

- 参数 `frequency`：中心频率（Hz）。
- 参数 `sampleRate`：采样率（Hz）。
- 参数 `gainDb`：增益（分贝）。
- 参数 `q`：品质因数。
- 返回：归一化系数。
#### `Biquad::Apply`（方法）

```cpp
static Collections::List<Float64> Apply( const Collections::List<Float64>& input, const BiquadCoefficients& coefficients)
```

应用双二阶滤波器（转置直接 II 型，零初始状态）。

- 参数 `input`：输入信号。
- 参数 `coefficients`：归一化系数。
- 返回：滤波结果。
## ASL/SignalProcessing/PeakAnalysis.h

#### `Peak`（类型）

```cpp
struct Peak final {
```

一个时域峰的完整描述，字段与 scipy 的 find_peaks 返回的 properties 一一对应。

#### `Peak::Index`（字段）

```cpp
Int32 Index
```

峰所在的下标；平台峰取平台中点（长度偶数时向下取整）。

#### `Peak::Height`（字段）

```cpp
Float64 Height = 0.0
```

峰高，等于信号在该下标处的样本值。

#### `Peak::Prominence`（字段）

```cpp
Float64 Prominence = 0.0
```

突出度，单位与信号相同；两侧谷底中较高者到峰顶的落差。

#### `Peak::LeftBase`（字段）

```cpp
Float64 LeftBase = 0.0
```

左侧谷底的样本值（自峰向左扫到的最深谷底）。

#### `Peak::RightBase`（字段）

```cpp
Float64 RightBase = 0.0
```

右侧谷底的样本值（自峰向右扫到的最深谷底）。

#### `Peak::LeftBaseIndex`（字段）

```cpp
Int32 LeftBaseIndex
```

左侧谷底所在的下标。

#### `Peak::RightBaseIndex`（字段）

```cpp
Int32 RightBaseIndex
```

右侧谷底所在的下标。

#### `Peak::Width`（字段）

```cpp
Float64 Width = 0.0
```

半高宽度（相对高度 0.5 处的宽度），单位是样本数，含线性插值的小数部分。

#### `Peak::WidthHeight`（字段）

```cpp
Float64 WidthHeight = 0.0
```

宽度所依据的评价高度，等于 `Height - 0.5 * Prominence`。

#### `Peak::LeftIp`（字段）

```cpp
Int32 LeftIp
```

左交点所在的整数样本下标（插值前的整数位置，小数部分见 Width）。

#### `Peak::RightIp`（字段）

```cpp
Int32 RightIp
```

右交点所在的整数样本下标（插值前的整数位置，小数部分见 Width）。

#### `PeakOptions`（类型）

```cpp
struct PeakOptions final {
```

寻峰条件。全部条件按「取交集」生效，顺序与 scipy 相同：高度 → 峰间距 → 突出度 → 宽度；某个条件通过 bool 关闭时其阈值完全不参与判定。

#### `PeakOptions::EnableMinimumHeight`（字段）

```cpp
bool EnableMinimumHeight = false
```

是否启用峰高下限 `MinimumHeight`。

#### `PeakOptions::MinimumHeight`（字段）

```cpp
Float64 MinimumHeight = 0.0
```

峰高下限；判定用 `Height >= MinimumHeight`，与 scipy 的闭区间一致。

#### `PeakOptions::EnableMaximumHeight`（字段）

```cpp
bool EnableMaximumHeight = false
```

是否启用峰高上限 `MaximumHeight`。

#### `PeakOptions::MaximumHeight`（字段）

```cpp
Float64 MaximumHeight = 0.0
```

峰高上限；判定用 `Height <= MaximumHeight`，与 scipy 的闭区间一致。

#### `PeakOptions::EnableMinimumProminence`（字段）

```cpp
bool EnableMinimumProminence = false
```

是否启用突出度下限 `MinimumProminence`。

#### `PeakOptions::MinimumProminence`（字段）

```cpp
Float64 MinimumProminence = 0.0
```

突出度下限；判定用 `Prominence >= MinimumProminence`。

#### `PeakOptions::EnableMinimumDistance`（字段）

```cpp
bool EnableMinimumDistance = false
```

是否启用最小峰间距 `MinimumDistance`。

#### `PeakOptions::MinimumDistance`（字段）

```cpp
Int32 MinimumDistance = 1
```

相邻峰之间至少相隔的样本数，必须不小于 1；小于 1 时该条件被忽略。

#### `PeakOptions::MinimumWidthTaps`（字段）

```cpp
Int32 MinimumWidthTaps
```

宽度下限（单位：样本，按相对高度 0.5 计算）；小于等于 0 表示不启用。 判定用 `Width >= MinimumWidthTaps`。

#### `PeakOptions::PlateauSizeTolerance`（字段）

```cpp
Float64 PlateauSizeTolerance = 0.0
```

平台判定的绝对容差：两个样本之差的绝对值不大于它时视为相等。 取 0（默认）表示按浮点严格相等判定，与 scipy 逐位一致。

#### `PeakDetector`（类型）

```cpp
class PeakDetector final {
```

通用寻峰与峰属性计算。全部是静态函数、无状态；语义按 scipy.signal 的 find_peaks / peak_prominences / peak_widths 固定，调用方不需要再做换算。

#### `PeakDetector::PeakDetector`（方法）

```cpp
PeakDetector()
```

禁用实例化，全部是静态函数。

#### `PeakDetector::DefaultRelativeHeight`（字段）

```cpp
static constexpr Float64 DefaultRelativeHeight = 0.5
```

默认宽度评价所用的相对高度，与 scipy 的 rel_height 默认值一致。

#### `PeakDetector::FindPeaks`（方法）

```cpp
static Collections::List<Int32> FindPeaks(const Collections::List<Float64>& x, const PeakOptions& options)
```

寻找所有局部极大值，并按 `PeakOptions` 过滤。

- 参数 `x`：时域信号，长度至少 3 才有峰。
- 参数 `options`：高度 / 突出度 / 峰间距 / 宽度条件与平台容差。
- 返回：按下标升序排列的峰下标列表；没有峰或输入不可用时为空列表。
- 说明：峰的定义、平台取中点、端点为峰等判定与 scipy.signal.find_peaks 一致 （见文件头）。空信号、长度 1 或 2 的信号、样本含 NaN 或 inf 时返回空列表， 因为任何比较在 NaN 下都不成立。 本函数不计算突出度/宽度，除非 `EnableMinimumProminence`、 `MinimumWidthTaps` 需要；需要完整属性请用 `FindPeaksDetailed`。
#### `PeakDetector::FindPeaksDetailed`（方法）

```cpp
static Collections::List<Peak> FindPeaksDetailed(const Collections::List<Float64>& x, const PeakOptions& options)
```

寻找局部极大值，并把突出度、两侧谷底、半高宽度与交点一并填进 `Peak` 记录。

- 参数 `x`：时域信号，长度至少 3 才有峰。
- 参数 `options`：高度 / 突出度 / 峰间距 / 宽度条件与平台容差。
- 返回：按下标升序排列的峰记录；没有峰或输入不可用时为空列表。
- 说明：下标集合与 `FindPeaks` 完全相同，只是多填了属性字段； 宽度一律按相对高度 `DefaultRelativeHeight`（0.5）计算， 需要别的相对高度请直接调用 `PeakWidths`。
#### `PeakDetector::Prominences`（方法）

```cpp
static Collections::List<Float64> Prominences(const Collections::List<Float64>& x, const Collections::List<Int32>& peaks, Collections::List<Int32>& leftBases, Collections::List<Int32>& rightBases)
```

计算每个峰的突出度，并回填左右谷底所在的下标。

- 参数 `x`：时域信号。
- 参数 `peaks`：峰下标列表，允许不是局部极大值（此时按同一地形学定义照算）。
- 参数 `leftBases`：输出：与 等长的左谷底下标。
- 参数 `rightBases`：输出：与 等长的右谷底下标。
- 返回：与 等长的突出度列表；参数非法时为空列表且两个输出也被清空。
- 说明：参数非法包括：信号为空、 为空、任一下标越界或为负、 样本含 NaN 或 inf。此时返回空列表且不写入任何半成品。复杂度 O(峰数 × 信号长度)，不做 scipy 的 `wlen` 窗口截断。
#### `PeakDetector::PeakWidths`（方法）

```cpp
static Collections::List<Float64> PeakWidths(const Collections::List<Float64>& x, const Collections::List<Int32>& peaks, Float64 relativeHeight)
```

按给定相对高度计算每个峰的宽度（半高宽度的一种推广）。

- 参数 `x`：时域信号。
- 参数 `peaks`：峰下标列表，允许不是局部极大值。
- 参数 `relativeHeight`：相对高度，0.5 即半高宽；0 得 0，1 得底宽，大于 1 时外推。
- 返回：与 等长的宽度列表（单位：样本）；参数非法时为空列表。
- 说明：宽度 = 右交点 - 左交点，交点在「评价高度穿过相邻两样本之间」时按线性插值 求取（见文件头）。相对高度为 NaN、信号为空、 为空或 下标越界时返回空列表。本重载不返回交点位置，需要可审计的中间量请用带输出 参数的重载。
#### `PeakDetector::PeakWidths`（方法）

```cpp
static Collections::List<Float64> PeakWidths(const Collections::List<Float64>& x, const Collections::List<Int32>& peaks, Float64 relativeHeight, Collections::List<Float64>& widthHeights, Collections::List<Float64>& leftIps, Collections::List<Float64>& rightIps)
```

按给定相对高度计算每个峰的宽度，并回填评价高度与左右交点的插值位置。

- 参数 `x`：时域信号。
- 参数 `peaks`：峰下标列表，允许不是局部极大值。
- 参数 `relativeHeight`：相对高度，0.5 即半高宽。
- 参数 `widthHeights`：输出：与 等长的评价高度。
- 参数 `leftIps`：输出：左交点的插值位置（样本下标，含小数）。
- 参数 `rightIps`：输出：右交点的插值位置（样本下标，含小数）。
- 返回：与 等长的宽度列表；参数非法时为空列表且三个输出也被清空。
- 说明：三个输出参数是为了可审计：`offset = RightIps[i] - Index` 与 `Index - LeftIps[i]` 就是宽度在峰两侧的分量， `WidthHeights[i]` 是那次切片的水平高度。两者之间是线性插值， 因此只要这三组量一致，宽度就不可能是算错的。
#### `PeakDetector::PlateauLength`（方法）

```cpp
static Int32 PlateauLength(const Collections::List<Float64>& x, Int32 peak) noexcept
```

计算 所在平台的样本数（含该样本本身）。

- 参数 `x`：时域信号。
- 参数 `peak`：平台内任一下标。
- 返回：包含 的「连续相等样本」游程长度；下标非法时为 0。
- 说明：相等按浮点严格相等判定（与 scipy 的 plateau_size 一致）。注意本函数只看 「值相等」，不要求该平台是局部极大值，因此坡上的重复值也会被算成一个平台， 与 find_peaks 里只对极大值统计 plateau_size 的口径不同。
#### `WaveformFeatures`（类型）

```cpp
class WaveformFeatures final {
```

波形特征量：把一条时域信号压成若干个标量描述（峰值因数、峰峰值、过零数、 过零率、主频）与一条包络峰序列。全部是静态函数、无状态。

#### `WaveformFeatures::WaveformFeatures`（方法）

```cpp
WaveformFeatures()
```

禁用实例化，全部是静态函数。

#### `WaveformFeatures::CrestFactor`（方法）

```cpp
static Float64 CrestFactor(const Collections::List<Float64>& x) noexcept
```

峰值因数：峰值绝对值与有效值之比。

- 参数 `x`：时域信号。
- 返回：`max|x| / sqrt(mean(x²))`；空信号、样本非有限或有效值为 0 时返回 0。
- 说明：有效值按整段信号（不减去均值）计算，与常见的 `peak / rms` 定义一致。 正弦波约 1.414，方波 1.0，高斯噪声约 3 以上。
#### `WaveformFeatures::PeakToPeak`（方法）

```cpp
static Float64 PeakToPeak(const Collections::List<Float64>& x) noexcept
```

峰峰值：最大值减最小值。

- 参数 `x`：时域信号。
- 返回：`max(x) - min(x)`；空信号或样本非有限时返回 0。
#### `WaveformFeatures::ZeroCrossings`（方法）

```cpp
static Int32 ZeroCrossings(const Collections::List<Float64>& x) noexcept
```

过零数：相邻样本符号翻转的次数。

- 参数 `x`：时域信号。
- 返回：符号翻转次数；空信号或样本非有限时返回 0。
- 说明：符号按「是否小于 0」判定，因此 0 与 -0 都算作非负（与 numpy 里用 `(x < 0)` 统计的口径一致；注意 `np.signbit` 会把 -0 判成负数， 两者在信号含 -0 时有差别）。长度 n 的信号最多有 n-1 次翻转。
#### `WaveformFeatures::ZeroCrossingRate`（方法）

```cpp
static Float64 ZeroCrossingRate(const Collections::List<Float64>& x, Float64 sampleRate) noexcept
```

过零率：单位时间内的过零次数（Hz）。

- 参数 `x`：时域信号。
- 参数 `sampleRate`：采样率（Hz），必须为正且有限。
- 返回：`ZeroCrossings(x) × sampleRate / (n - 1)`；信号长度小于 2 或采样率非法时返回 0。
- 说明：分母取 n-1（首尾样本之间的区间数）而不是 n，因此对纯音信号 `sin(2πft)` 恰好得到 2f：一个周期两次过零。采样率非法时返回 0， 而不是返回 inf。
#### `WaveformFeatures::DominantFrequency`（方法）

```cpp
static Float64 DominantFrequency(const Collections::List<Float64>& x, Float64 sampleRate)
```

主频：幅度谱最大谱线经抛物线插值后的频率。

- 参数 `x`：时域信号，长度至少 2。
- 参数 `sampleRate`：采样率（Hz），必须为正且有限。
- 返回：主频（Hz）；输入不可用、谱线全为 0 时返回 0。
- 说明：实现分三步，全部可复算： 1) 用 `ASL::Mathematics::Fourier::RealFft` 求单边幅度谱 `m[k] = |X[k]|`，频点 k = 0..n/2，频率 `k × sampleRate / n`； 2) 在 k = 1..n/2 中取幅度最大者（跳过直流，否则直流偏置会把主频 压成 0），得到整数谱线 `km`；若最大幅度不大于 0，返回 0； 3) 用三点抛物线插值求谱线偏移 `δ = 0.5 × (m[km-1] - m[km+1]) / (m[km-1] - 2·m[km] + m[km+1])`， δ 被夹到 [-0.5, 0.5]；分母为 0 时 δ 取 0。最终频率 `(km + δ) × sampleRate / n`。 插值用的是线性幅度而不是对数幅度：线性幅度对高斯窗形的单峰最接近 二次型，对数幅度在低旁瓣处会被噪声放大。km 落在 n/2 边界时不使用越界的 邻点，δ 取 0。
#### `WaveformFeatures::EnvelopePeaks`（方法）

```cpp
static Collections::List<Float64> EnvelopePeaks(const Collections::List<Float64>& x, Int32 smoothTaps)
```

包络的局部极大值序列：先平滑 `|x|` 得到包络，再取包络上的局部极大值。

- 参数 `x`：时域信号。
- 参数 `smoothTaps`：平滑窗长（样本），小于等于 1 表示不平滑。
- 返回：按时间顺序排列的包络峰幅度；信号为空或样本非有限时为空列表。
- 说明：包络 = `|x|` 的居中滑动均值，窗长取 ， 边界处按实际可用的样本数平均（不补零，避免端点上出现虚假的包络谷）。 随后在包络上取局部极大值：下标 0 与最后一个点不算峰，判定用严格 大于左右邻（因此等值平台不产生峰），与 `PeakDetector` 的口径 一致。返回的是这些极大值的幅度而不是下标；需要下标请对包络直接调用 `PeakDetector::FindPeaks`。
## ASL/SignalProcessing/Resampling.h

#### `ResampleKernel`（类型）

```cpp
enum class ResampleKernel : UInt8 {
```

重采样插值核。

#### `Nearest`（枚举值）

```cpp
Nearest = 0
```

最近邻。

#### `Linear`（枚举值）

```cpp
Linear = 1
```

线性插值。

#### `Cubic`（枚举值）

```cpp
Cubic = 2
```

Catmull-Rom 三次插值。

#### `Resampling`（类型）

```cpp
class Resampling final {
```

重采样。

#### `Resampling::Resampling`（方法）

```cpp
Resampling()
```

禁用实例化，全部是静态函数。

#### `Resampling::SampleAt`（方法）

```cpp
static Float64 SampleAt(const Collections::List<Float64>& input, Float64 position, ResampleKernel kernel = ResampleKernel::Linear)
```

在任意（可为小数）位置取样。

- 参数 `input`：输入信号。
- 参数 `position`：位置，取值超出范围时按边界复制。
- 参数 `kernel`：插值核。
- 返回：插值结果；空输入返回 0。
#### `Resampling::Resample`（方法）

```cpp
static Collections::List<Float64> Resample( const Collections::List<Float64>& input, SizeType outputCount, ResampleKernel kernel = ResampleKernel::Linear)
```

把信号重采样到指定长度。

- 参数 `input`：输入信号。
- 参数 `outputCount`：输出点数。
- 参数 `kernel`：插值核。
- 返回：重采样结果。
#### `Resampling::SampleRateConvert`（方法）

```cpp
static Collections::List<Float64> SampleRateConvert( const Collections::List<Float64>& input, UInt32 fromRate, UInt32 toRate, ResampleKernel kernel = ResampleKernel::Linear)
```

按整数采样率比转换（有理数比，自动计算输出长度）。

- 参数 `input`：输入信号。
- 参数 `fromRate`：原采样率。
- 参数 `toRate`：目标采样率。
- 参数 `kernel`：插值核。
- 返回：转换结果；采样率非法时返回空列表。
## ASL/SignalProcessing/SpectralAnalysis.h

#### `PsdScaling`（类型）

```cpp
enum class PsdScaling : UInt8 {
```

功率谱的缩放方式，语义与 scipy 的 `scaling` 参数完全一致。

#### `Density`（枚举值）

```cpp
Density = 0
```

功率谱密度，单位「单位²/Hz」，归一化因子 1/(fs·Σw²)。

#### `Spectrum`（枚举值）

```cpp
Spectrum = 1
```

功率谱（每频点），单位「单位²/频点」，归一化因子 1/(Σw)²。

#### `PeriodogramOptions`（类型）

```cpp
struct PeriodogramOptions final {
```

单段周期图的选项。

#### `PeriodogramOptions::Window`（字段）

```cpp
WindowType Window = WindowType::Hann
```

窗类型，默认 Hann（scipy 的默认是矩形窗；矩形窗的谱泄漏最大，这里不取它）。

#### `PeriodogramOptions::Scaling`（字段）

```cpp
PsdScaling Scaling = PsdScaling::Density
```

缩放方式，默认功率谱密度（单位²/Hz）。

#### `PeriodogramOptions::Detrend`（字段）

```cpp
bool Detrend = true
```

是否在加窗前减去分段均值（对应 scipy 的 detrend='constant'，默认开启）。

#### `PeriodogramOptions::WindowParameter`（字段）

```cpp
Float64 WindowParameter = 0.0
```

Kaiser 窗的 beta 或 Gaussian 窗的 sigma 比例，其他窗忽略此值。

#### `WelchOptions`（类型）

```cpp
struct WelchOptions final {
```

Welch 平均周期图的选项（在周期图选项之上增加分段与重叠）。

#### `WelchOptions::Window`（字段）

```cpp
WindowType Window = WindowType::Hann
```

窗类型，默认 Hann。

#### `WelchOptions::Scaling`（字段）

```cpp
PsdScaling Scaling = PsdScaling::Density
```

缩放方式，默认功率谱密度（单位²/Hz）。

#### `WelchOptions::Detrend`（字段）

```cpp
bool Detrend = true
```

是否在每个分段上加窗前减去该段均值，默认开启。

#### `WelchOptions::WindowParameter`（字段）

```cpp
Float64 WindowParameter = 0.0
```

Kaiser 窗的 beta 或 Gaussian 窗的 sigma 比例，其他窗忽略此值。

#### `WelchOptions::SegmentLength`（字段）

```cpp
SizeType SegmentLength
```

分段长度；为 0 时自动取 min(256, 信号长度)。必须不大于信号长度。

#### `WelchOptions::Overlap`（字段）

```cpp
Int32 Overlap = -1
```

相邻分段的重叠样本数；为负时取默认的 50%（即 `SegmentLength / 2`）。须小于分段长度。

#### `SpectralPeak`（类型）

```cpp
struct SpectralPeak final {
```

一个谱峰。

#### `SpectralPeak::BinIndex`（字段）

```cpp
SizeType BinIndex
```

峰值所在的频点下标（对应输入 freqs / psd 的索引）。

#### `SpectralPeak::Frequency`（字段）

```cpp
Float64 Frequency = 0.0
```

峰值频率（与输入 freqs 同单位，通常为 Hz）。

#### `SpectralPeak::Power`（字段）

```cpp
Float64 Power = 0.0
```

峰值处的谱值（与输入 psd 同单位，不取对数）。

#### `SpectralPeak::Prominence`（字段）

```cpp
Float64 Prominence = 0.0
```

峰值突出度，单位与 psd 相同（峰高减去两侧鞍部中较高者）。

#### `SpectralAnalysis`（类型）

```cpp
class SpectralAnalysis final {
```

功率谱密度估计与谱统计量。全部是静态函数，无状态； 归一化常数按 scipy.signal 的 periodogram / welch 约定固定，调用方 不需要自己再乘任何因子。

#### `SpectralAnalysis::SpectralAnalysis`（方法）

```cpp
SpectralAnalysis()
```

禁用实例化，全部是静态函数。

#### `SpectralAnalysis::DefaultSegmentLength`（字段）

```cpp
static constexpr SizeType DefaultSegmentLength = 256
```

Welch 在 SegmentLength 为 0 时采用的默认分段长度。

#### `SpectralAnalysis::PeriodicWindow`（方法）

```cpp
static Collections::List<Float64> PeriodicWindow(WindowType type, SizeType length, Float64 parameter = 0.0)
```

生成长度为 length 的周期窗（DFT-even，分母取 length 而不是 length-1）。

- 参数 `type`：窗类型。
- 参数 `length`：窗长度，0 返回空列表，1 返回 {1.0}。
- 参数 `parameter`：Kaiser 的 beta 或 Gaussian 的 sigma 比例，其他窗忽略。
- 返回：长度为 length 的窗系数；长度 0 时为空列表。
- 说明：与 `ASL::SignalProcessing::Windows::Create` 的区别只在分母： 周期窗满足 w[n] = w[n + length]，谱估计用它；对称窗满足端点相等， FIR 设计用它。Hann / Hamming / Blackman / Blackman-Harris 的系数与 scipy 的 `get_window(..., fftbins=True)` 相同；Bartlett、FlatTop、 Kaiser、Gaussian 沿用本库 Windows.h 的参数化方式，与 scipy 的同名窗 只差系数的细微约定（归一化仍按实际窗系数计算，因此不会失准）。
#### `SpectralAnalysis::Periodogram`（方法）

```cpp
static bool Periodogram(const Collections::List<Float64>& signal, Float64 sampleRate, const PeriodogramOptions& options, Collections::List<Float64>& freqs, Collections::List<Float64>& psd)
```

单段周期图（整段信号一个分段），给出单边功率谱密度或功率谱。

- 参数 `signal`：时域信号，长度至少 1。
- 参数 `sampleRate`：采样率（Hz），必须为正且有限。
- 参数 `options`：窗、缩放方式与去趋势选项。
- 参数 `freqs`：输出频率轴，长度 N/2+1，单位为 Hz。
- 参数 `psd`：输出功率谱，长度与 相同。
- 返回：成功为 true；采样率非正/非有限、信号为空、样本含 NaN 或 inf、 窗能量为 0 时为 false，此时 与 均为空。
- 说明：归一化与 scipy.signal.periodogram 的单分段路径等价： 先去趋势（可选）再加窗，做实数 FFT，|X[k]|² 乘缩放因子， 除直流与非偶数长度下的末点外，其余频点功率乘以 2。
#### `SpectralAnalysis::Welch`（方法）

```cpp
static bool Welch(const Collections::List<Float64>& signal, Float64 sampleRate, const WelchOptions& options, Collections::List<Float64>& freqs, Collections::List<Float64>& psd)
```

Welch 平均周期图：分段 → 去趋势 → 加窗 → FFT → 缩放 → 逐点取平均。

- 参数 `signal`：时域信号，长度必须不小于一个分段。
- 参数 `sampleRate`：采样率（Hz），必须为正且有限。
- 参数 `options`：分段长度、重叠、窗与缩放方式。
- 参数 `freqs`：输出频率轴，长度 SegmentLength/2+1，单位为 Hz。
- 参数 `psd`：输出平均后的功率谱，长度与 相同。
- 返回：成功为 true；采样率非正/非有限、信号为空或短于一个分段、样本含 NaN 或 inf、 重叠为负以外的非法值或重叠不小于分段长度时为 false，输出列表为空。
- 说明：只使用完整分段（分段数 = 1 + (N - SegmentLength) / 步进），不会为凑整段而 在尾部补零——补零会让最后一段被零稀释、把平均值拉低。重叠为负时取 50%， 与 scipy.signal.welch 的 noverlap=None 一致。分段不等于 2 的幂时内部走 Bluestein 变换，结果仍然正确。
#### `SpectralAnalysis::BandPower`（方法）

```cpp
static Float64 BandPower(const Collections::List<Float64>& freqs, const Collections::List<Float64>& psd, Float64 lowHz, Float64 highHz) noexcept
```

在频率轴上对功率谱做梯形积分，得到 [lowHz, highHz] 内的总功率。

- 参数 `freqs`：单调递增的频率轴（Hz）。
- 参数 `psd`：与 等长的功率谱。
- 参数 `lowHz`：积分下限（Hz）。
- 参数 `highHz`：积分上限（Hz）。
- 返回：频带功率；轴非法、长度不匹配、参数非有限或频带与轴不相交时返回 0。
- 说明：把 psd 视为频率的逐段线性函数，逐区间做梯形积分，因此部分覆盖的 频点按线性插值计入，而不是整点取舍；积分区间先被裁剪到频率轴范围， 无重叠时返回 0。 大于 时按上下限 交换处理（不报错），方便直接传「先大后小」的区间。
#### `SpectralAnalysis::FindPeaks`（方法）

```cpp
static bool FindPeaks(const Collections::List<Float64>& freqs, const Collections::List<Float64>& psd, Float64 minProminence, SizeType maxPeaks, Collections::List<SpectralPeak>& peaks)
```

拾取谱峰：局部极大值 + 突出度（prominence）过滤，按峰高降序输出。

- 参数 `freqs`：单调递增的频率轴（Hz）。
- 参数 `psd`：与 等长的功率谱。
- 参数 `minProminence`：最小突出度（与 psd 同单位），小于它的峰被丢弃。
- 参数 `maxPeaks`：最多返回的峰数；为 0 表示不限制。
- 参数 `peaks`：输出峰列表，从高到低排列（峰高相同则低频在前）。
- 返回：长度不匹配、频点少于 3 个、 为 NaN 时返回 false （输出清空）；只是没找到峰时返回 true 且输出为空。
- 说明：与 `scipy.signal.find_peaks` 的判定完全一致，可以直接对拍： 端点（首尾频点）永远不算峰；一个局部极大点是「严格高于左邻」且 「严格高于右侧平台的下一项」；若极大值是一段连续相等的平台， 只报一个峰，下标取平台中点 `(平台首 + 平台尾) / 2` （整除，与 scipy 相同）。因此长度为 n 的序列至少需要 3 个频点。 突出度用 `scipy.signal.peak_prominences` 的地形学定义： 从峰值分别向左右下坡，直到遇到严格高于峰值的样本或数组边界； 两侧各自记下沿途最低值（谷底），突出度 = 峰高 - max(左谷底, 右谷底)。 滚出数组边界时该侧取扫过的整段最小值，与 scipy 的边界处理相同。 复杂度 O(峰数 × 轴长)。 输出按峰高降序（峰高相同则低频在前）， 只保留前若干个。
#### `SpectralAnalysis::SpectralCentroid`（方法）

```cpp
static Float64 SpectralCentroid(const Collections::List<Float64>& freqs, const Collections::List<Float64>& psd) noexcept
```

谱质心：功率加权的平均频率。

- 参数 `freqs`：单调递增的频率轴（Hz）。
- 参数 `psd`：与 等长的功率谱。
- 返回：`Σ f·P / Σ P`；长度不匹配或总功率不大于 0 时返回 0。
- 说明：与 librosa.feature.spectral_centroid 的定义相同（线性频率、功率加权）。
#### `SpectralAnalysis::SpectralSpread`（方法）

```cpp
static Float64 SpectralSpread(const Collections::List<Float64>& freqs, const Collections::List<Float64>& psd) noexcept
```

谱展宽：功率加权频率分布的标准差。

- 参数 `freqs`：单调递增的频率轴（Hz）。
- 参数 `psd`：与 等长的功率谱。
- 返回：`sqrt(Σ (f-c)²·P / Σ P)`，`c` 为谱质心；长度不匹配或 总功率不大于 0 时返回 0。
- 说明：与 librosa.feature.spectral_bandwidth（p=2、不做范数归一化）的定义相同，单位为 Hz。
#### `SpectralAnalysis::SpectralRolloff`（方法）

```cpp
static Float64 SpectralRolloff(const Collections::List<Float64>& freqs, const Collections::List<Float64>& psd, Float64 fraction) noexcept
```

谱滚降：累积功率首次达到总量给定比例处的频率。

- 参数 `freqs`：单调递增的频率轴（Hz）。
- 参数 `psd`：与 等长的功率谱。
- 参数 `fraction`：比例，取值 (0, 1]；越界值会被夹到该区间。
- 返回：滚降频率（Hz）；长度不匹配或总功率不大于 0 时返回 0。
- 说明：累积功率按频点值直接累加（矩形法，与 librosa.feature.spectral_rolloff 一致）， 不用梯形法；频率轴足够密时两者差异可忽略。若累积永远到不了目标（例如 被夹到 1 但存在浮点尾差），返回最后一个频点。
#### `SpectralAnalysis::ToDecibels`（方法）

```cpp
static Collections::List<Float64> ToDecibels(const Collections::List<Float64>& psd, Float64 floorDb = -200.0)
```

把功率谱换算成 10·log10 的分贝值。

- 参数 `psd`：功率谱（线性值，非负）。
- 参数 `floorDb`：下限（dB）；非正值或非有限输入都夹到这个值，避免出现 -inf。
- 返回：与输入等长的分贝序列。
- 说明：功率量用 10·log10（不是幅度用的 20·log10）；输入为 0 时返回 ，因此结果里不会出现无穷大。
## ASL/SignalProcessing/SubspaceMethods.h

#### `SubspaceOptions`（类型）

```cpp
struct SubspaceOptions {
```

子空间类方法的公共选项。

#### `SubspaceOptions::ModelOrder`（字段）

```cpp
Int32 ModelOrder
```

模型阶数（多项式阶数）；0 表示用相对阈值自动判定。

#### `SubspaceOptions::GridPoints`（字段）

```cpp
Int32 GridPoints = 2048
```

MUSIC 伪谱的搜索网格点数。

#### `SubspaceOptions::RelativeThreshold`（字段）

```cpp
Float64 RelativeThreshold = 1e-6
```

判定信号/噪声子空间的特征值相对阈值。

#### `SubspaceOptions::SortByFrequency`（字段）

```cpp
bool SortByFrequency = true
```

是否把输出按频率升序排列。

#### `SpectralComponent`（类型）

```cpp
struct SpectralComponent {
```

一个谱分量的估计结果。

#### `SpectralComponent::Frequency`（字段）

```cpp
Float64 Frequency = 0.0
```

频率，单位 rad/sample，范围 [0, π]（实信号只有正频率有意义）。

#### `SpectralComponent::Damping`（字段）

```cpp
Float64 Damping = 0.0
```

连续时间衰减率（Prony 给出 ln|z|）；MUSIC / ESPRIT 恒为 0。

#### `SpectralComponent::Magnitude`（字段）

```cpp
Float64 Magnitude = 0.0
```

复幅值的模。

#### `SpectralComponent::Phase`（字段）

```cpp
Float64 Phase = 0.0
```

复幅值的相位，单位弧度。

#### `MusicSpectrum`（类型）

```cpp
struct MusicSpectrum {
```

MUSIC 伪谱及其诊断信息。

#### `MusicSpectrum::Values`（字段）

```cpp
Collections::List<Float64> Values
```

网格上的伪谱取值。

#### `MusicSpectrum::Frequencies`（字段）

```cpp
Collections::List<Float64> Frequencies
```

与 Values 一一对应的频率（rad/sample）。

#### `MusicSpectrum::Eigenvalues`（字段）

```cpp
Collections::List<Float64> Eigenvalues
```

自相关矩阵的特征值，降序。

#### `MusicSpectrum::ModelOrder`（字段）

```cpp
SizeType ModelOrder
```

实际使用的模型阶数。

#### `MusicSpectrum::PeakCount`（字段）

```cpp
SizeType PeakCount
```

伪谱上检测到的局部峰个数。

#### `MusicSpectrum::Success`（字段）

```cpp
bool Success = false
```

是否计算成功。

#### `MusicSpectrum::Error`（字段）

```cpp
String Error
```

失败原因；成功时为空串。

#### `MusicSpectrum::PeakFrequency`（方法）

```cpp
Float64 PeakFrequency() const
```

取伪谱最大值处的频率。

- 返回：峰值频率；伪谱为空时返回 0。
#### `ChirpZResult`（类型）

```cpp
struct ChirpZResult {
```

Chirp-Z 变换的输出。

#### `ChirpZResult::Real`（字段）

```cpp
Collections::List<Float64> Real
```

各输出点的实部。

#### `ChirpZResult::Imag`（字段）

```cpp
Collections::List<Float64> Imag
```

各输出点的虚部。

#### `ChirpZResult::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有产生任何输出。

- 返回：Real 为空时返回 true。
#### `SubspaceMethods`（类型）

```cpp
class SubspaceMethods final {
```

子空间类谱估计与参数化方法：MUSIC、ESPRIT、Prony、Chirp-Z。

- 说明：纯静态门面，无状态。公开方法都是 const 无关的纯函数。 输入全部为实数序列；实信号的正频率分量在 [0, π] 内。
#### `SubspaceMethods::MaxGridPoints`（字段）

```cpp
static constexpr Int32 MaxGridPoints = 1 << 20
```

伪谱搜索允许的最大网格点数。

#### `SubspaceMethods::AutocorrelationMatrix`（方法）

```cpp
static Mathematics::Matrix<Float64> AutocorrelationMatrix( const Collections::List<Float64>& samples, SizeType windowLength)
```

构造 Toeplitz 自相关矩阵。

- 参数 `samples`：观测序列。
- 参数 `windowLength`：矩阵阶数 M；需满足 1 ≤ M ≤ N。
- 返回：M×M 实对称 Toeplitz 矩阵；输入非法时返回空矩阵。
- 说明：用有偏估计 R[k] = (1/N)·Σ x[n]·x[n+k]（分母固定为 N）， 保证 Toeplitz 矩阵半正定，特征值不会出现负值。 不做前后向平均：那会改变特征值分布，需要单独的选项。
#### `SubspaceMethods::EstimateOrder`（方法）

```cpp
static SizeType EstimateOrder(const Mathematics::Matrix<Float64>& covariance, Float64 relativeThreshold)
```

估计自相关矩阵的秩，用于自动确定模型阶数。

- 参数 `covariance`：方阵。
- 参数 `relativeThreshold`：相对阈值，特征值低于 最大值×该值 视为噪声。
- 返回：超过阈值的特征值个数；矩阵非法时返回 0。
#### `SubspaceMethods::ComputeMusic`（方法）

```cpp
static MusicSpectrum ComputeMusic(const Collections::List<Float64>& samples, SizeType windowLength, const SubspaceOptions& options = SubspaceOptions())
```

由观测序列直接算 MUSIC 伪谱。

- 参数 `samples`：观测序列。
- 参数 `windowLength`：快拍阶数 M。
- 参数 `options`：模型阶数与网格设置。
- 返回：伪谱结果；失败时 Success=false 且 Error 非空。
#### `SubspaceMethods::ComputeMusicFromCovariance`（方法）

```cpp
static MusicSpectrum ComputeMusicFromCovariance( const Mathematics::Matrix<Float64>& covariance, const SubspaceOptions& options = SubspaceOptions())
```

在给定自相关矩阵上算 MUSIC 伪谱。

- 参数 `covariance`：方阵，通常是 AutocorrelationMatrix 的输出。
- 参数 `options`：模型阶数与网格设置。
- 返回：伪谱结果；矩阵非法时 Success=false。
- 说明：伪谱 P(ω) = 1 / Σ_{k∈噪声} |a(ω)ᵀ v_k|²，a_i(ω) = cos(ω·i)。 对实信号用实导向矢量，峰的位置与复数实现一致， 但伪谱的**绝对高度不可**与复数 MUSIC 直接比较。 因为实余弦在 ±ω 处对称，搜索范围取 [0, π] 即可覆盖全部信息。
#### `SubspaceMethods::ComputeEsprit`（方法）

```cpp
static Collections::List<SpectralComponent> ComputeEsprit( const Collections::List<Float64>& samples, SizeType windowLength, const SubspaceOptions& options = SubspaceOptions())
```

用 ESPRIT 直接估计频率，无需网格搜索。

- 参数 `samples`：观测序列。
- 参数 `windowLength`：快拍阶数 M，需 ≥ 3。
- 参数 `options`：模型阶数等设置。
- 返回：正频率分量（每个实正弦一项）；失败时返回空列表。
- 说明：旋转不变性 U₁Ψ = U₂，Ψ = (U₁ᵀU₁)⁻¹U₁ᵀU₂ 时 Ψ 的特征值就是 z = e^{jω}。 实信号下 Ψ 的复特征值成共轭对，对应的频率是 ±ω；本实现只保留 ω ≥ 0 的那一半， 方法是取特征值的实部作为 cos(ω) 再反余弦（这正是实数据下 Ψ 的对称部分）。 因此本实现给出的是**频率**估计；Enumerator 与复 ESPRIT 相比， 对单频信号的精度相当，但对相邻分量不给出幅值/相位（那需要复特征分解）。
#### `SubspaceMethods::ComputeProny`（方法）

```cpp
static Collections::List<SpectralComponent> ComputeProny( const Collections::List<Float64>& samples, SizeType modelOrder, const SubspaceOptions& options = SubspaceOptions())
```

用 Prony 方法把序列拟合为指数（实数据下为阻尼余弦）之和。

- 参数 `samples`：观测序列。
- 参数 `modelOrder`：多项式阶数 p，需满足 2p ≤ N 且 p ≥ 1。
- 参数 `options`：排序设置。
- 返回：每个共轭对一项（频率/阻尼/幅值/相位）；失败时返回空列表。
- 说明：三步：线性预测求 a_k（Σ a_k x[n-k] = x[n]）→ 解 z^p = a₁z^{p-1}+…+a_p 的根 → 实值最小二乘求每对的幅值与相位。 对实信号，根成共轭对；|z|=1 表示无阻尼，|z|<1 表示衰减。 返回的项数等于 **正频率根的个数**（= p/2，p 为偶数时）， 因为共轭对的两个成员描述的是同一个实余弦。
#### `SubspaceMethods::ComputeChirpZ`（方法）

```cpp
static ChirpZResult ComputeChirpZ(const Collections::List<Float64>& samples, Int32 pointCount, Float64 startFrequency, Float64 stepFrequency)
```

Chirp-Z 变换：在任意等间隔频率弧上求 z 变换。

- 参数 `samples`：输入序列，长度 N。
- 参数 `pointCount`：输出点数 M。
- 参数 `startFrequency`：第一个输出点的频率，rad/sample。
- 参数 `stepFrequency`：频率步长，rad/sample，可为负。
- 返回：M 个复数值；输入非法或 N·M > 2^24 时返回空结果。
- 说明：按定义直接求和：X[k] = Σ_n x[n]·e^{-j(ω₀+kΔω)n}，代价 O(N·M)。 没有走 Bluestein 卷积：那需要接触 FFT 的内存布局，会把本文件与 Transforms.h 绑死，收益（从 O(NM) 到 O((N+M)log)）只在 M、N 都很大时 才明显，而那类场景应该直接用已有 FFT。
## ASL/SignalProcessing/Transforms.h

#### `StftResult`（类型）

```cpp
struct StftResult final {
```

短时傅里叶变换结果（扁平存储的幅度矩阵）。

#### `StftResult::FrameCount`（字段）

```cpp
SizeType FrameCount
```

帧数。

#### `StftResult::BinCount`（字段）

```cpp
SizeType BinCount
```

每帧频点数（frameSize / 2 + 1）。

#### `StftResult::Magnitudes`（字段）

```cpp
Collections::List<Float64> Magnitudes
```

按行优先存放的幅度，长度 FrameCount * BinCount。

#### `Transforms`（类型）

```cpp
class Transforms final {
```

频谱与小波变换。

#### `Transforms::Transforms`（方法）

```cpp
Transforms()
```

禁用实例化，全部是静态函数。

#### `Transforms::Goertzel`（方法）

```cpp
static Float64 Goertzel(const Collections::List<Float64>& input, Float64 sampleRate, Float64 frequency)
```

Goertzel 算法：测单一频率的正弦幅度。

- 参数 `input`：输入信号。
- 参数 `sampleRate`：采样率（Hz）。
- 参数 `frequency`：目标频率（Hz）。
- 返回：归一化幅度；输入为空时返回 0。
#### `Transforms::Dct`（方法）

```cpp
static Collections::List<Float64> Dct(const Collections::List<Float64>& input)
```

正交 DCT-II。

- 参数 `input`：时域信号。
- 返回：频域系数（长度与输入相同）。
#### `Transforms::Idct`（方法）

```cpp
static Collections::List<Float64> Idct( const Collections::List<Float64>& spectrum)
```

正交 DCT-III（DCT-II 的逆）。

- 参数 `spectrum`：频域系数。
- 返回：时域信号。
#### `Transforms::AmplitudeSpectrum`（方法）

```cpp
static Collections::List<Float64> AmplitudeSpectrum( const Collections::List<Float64>& input, SizeType bins = 0)
```

单边幅度谱（直接 DFT，适合中小规模信号）。

- 参数 `input`：输入信号。
- 参数 `bins`：频点个数，0 表示取 count/2+1。
- 返回：归一化幅度序列。
#### `Transforms::Stft`（方法）

```cpp
static StftResult Stft(const Collections::List<Float64>& input, SizeType frameSize, SizeType hopSize, WindowType window = WindowType::Hann)
```

短时傅里叶变换的幅度谱图。

- 参数 `input`：输入信号。
- 参数 `frameSize`：帧长度。
- 参数 `hopSize`：帧移。
- 参数 `window`：窗类型。
- 返回：STFT 结果；参数非法时 FrameCount 为 0。
#### `Transforms::HaarForward`（方法）

```cpp
static void HaarForward(const Collections::List<Float64>& input, Collections::List<Float64>& approximation, Collections::List<Float64>& detail)
```

正交 Haar 单层分解。

- 参数 `input`：输入信号。
- 参数 `approximation`：输出低频分量。
- 参数 `detail`：输出高频分量。
#### `Transforms::HaarInverse`（方法）

```cpp
static Collections::List<Float64> HaarInverse( const Collections::List<Float64>& approximation, const Collections::List<Float64>& detail, SizeType originalCount)
```

正交 Haar 单层重构。

- 参数 `approximation`：低频分量。
- 参数 `detail`：高频分量。
- 参数 `originalCount`：原始信号长度（奇数时裁剪末样本）。
- 返回：重构信号。
#### `Transforms::HaarMultiLevel`（方法）

```cpp
static Collections::List<Float64> HaarMultiLevel( const Collections::List<Float64>& input, SizeType levels)
```

正交 Haar 多层分解（金字塔布局）。

- 参数 `input`：输入信号。
- 参数 `levels`：分解层数（按长度自动截短）。
- 返回：布局为「最深低频 + 由深到浅的各层高频」，总长度与输入相同。
#### `Transforms::HaarMultiLevelInverse`（方法）

```cpp
static Collections::List<Float64> HaarMultiLevelInverse( const Collections::List<Float64>& packed, SizeType originalCount, SizeType levels)
```

正交 Haar 多层重构。

- 参数 `packed`：HaarMultiLevel 的输出。
- 参数 `originalCount`：原始信号长度。
- 参数 `levels`：分解时使用的层数。
- 返回：重构信号。
## ASL/SignalProcessing/WaveletDenoising.h

#### `ThresholdKind`（类型）

```cpp
enum class ThresholdKind : UInt8 {
```

阈值函数类型（收缩方式）。

#### `Soft`（枚举值）

```cpp
Soft = 0
```

软阈值：|x| ≤ λ 置零，否则收缩为 sign(x)·(|x|-λ)。

#### `Hard`（枚举值）

```cpp
Hard = 1
```

硬阈值：|x| ≤ λ 置零，否则原样保留。

#### `ThresholdRule`（类型）

```cpp
enum class ThresholdRule : UInt8 {
```

阈值选取规则（λ 从哪里来）。

#### `VisuShrink`（枚举值）

```cpp
VisuShrink = 0
```

VisuShrink：全局通用阈值 λ = σ·√(2 ln N)，最保守。

#### `SureShrink`（枚举值）

```cpp
SureShrink = 1
```

SureShrink：逐层最小化 Stein 无偏风险估计（RDB 精确解）。

#### `BayesShrink`（枚举值）

```cpp
BayesShrink = 2
```

BayesShrink：逐层 λ = σ_ε²/σ_X（最大后验收缩）。

#### `WaveletDenoiseResult`（类型）

```cpp
struct WaveletDenoiseResult final {
```

去噪结果。

#### `WaveletDenoiseResult::Denoised`（字段）

```cpp
Collections::List<Float64> Denoised
```

去噪后的信号；Success=false 时为空。

#### `WaveletDenoiseResult::NoiseSigma`（字段）

```cpp
Float64 NoiseSigma = 0.0
```

估计的噪声标准差（MAD 估计）。

#### `WaveletDenoiseResult::Threshold`（字段）

```cpp
Float64 Threshold = 0.0
```

最细层（d₁）实际使用的阈值 λ；VisuShrink 下即全局 λ。

#### `WaveletDenoiseResult::LevelThresholds`（字段）

```cpp
Collections::List<Float64> LevelThresholds
```

逐层阈值，按 d_L → d_1 顺序；Success=true 时 Count()==layers。

#### `WaveletDenoiseResult::Success`（字段）

```cpp
bool Success = false
```

输入合法且重构成功时为 true。

#### `WaveletDenoising`（类型）

```cpp
class WaveletDenoising final {
```

小波阈值去噪静态门面。

#### `WaveletDenoising::WaveletDenoising`（方法）

```cpp
WaveletDenoising()
```

禁用实例化。

#### `WaveletDenoising::SoftThreshold`（方法）

```cpp
static Float64 SoftThreshold(Float64 value, Float64 threshold) noexcept
```

软阈值函数：|x| ≤ λ 置零，否则 sign(x)·(|x|-λ)。

- 参数 `value`：系数值。
- 参数 `threshold`：阈值 λ（非负）。
- 返回：阈值化后的值。
#### `WaveletDenoising::HardThreshold`（方法）

```cpp
static Float64 HardThreshold(Float64 value, Float64 threshold) noexcept
```

硬阈值函数：|x| ≤ λ 置零，否则原样保留。

- 参数 `value`：系数值。
- 参数 `threshold`：阈值 λ（非负）。
- 返回：阈值化后的值。
#### `WaveletDenoising::EstimateNoiseSigma`（方法）

```cpp
static Float64 EstimateNoiseSigma( const Collections::List<Float64>& detailCoefficients)
```

由最细层细节系数估计噪声标准差：σ = median(|d|) / 0.6745。

- 参数 `detailCoefficients`：最细层细节系数（MultiLevelForward 打包布局的最后 n/2 项）。
- 返回：σ 估计；输入为空返回 0。
#### `WaveletDenoising::ComputeSureThreshold`（方法）

```cpp
static Float64 ComputeSureThreshold( const Collections::List<Float64>& coefficients, Float64 noiseSigma = 0.0)
```

SureShrink 逐层阈值（Donoho & Johnstone 1995 式 (8) 混合规则）： 在候选集 {|wᵢ|} ∪ {λ_univ} 上精确最小化 SURE(λ) = Σ min(|wᵢ|,λ)² + 2·#{|wᵢ|>λ} − N，搜索域限制在 (0, λ_univ]（DJ 混合规则的搜索范围约束）。最优 λ 必在候选点上 达到（目标函数在相邻候选点之间单调），无需网格扫描。

- 参数 `coefficients`：一层细节系数。
- 参数 `noiseSigma`：噪声标准差（通常取最细层 MAD 估计）； 非正时改用本层 MAD 估计。
- 返回：该层的 λ；极端稀疏层（DJ 稀疏测试触发）或 SURE 求不出 比恒等更优的收缩时返回 λ_univ；输入为空返回 0。
#### `WaveletDenoising::ComputeBayesThreshold`（方法）

```cpp
static Float64 ComputeBayesThreshold( const Collections::List<Float64>& coefficients, Float64 noiseSigma)
```

BayesShrink 逐层阈值：λ = σ_ε²/σ_X，其中 σ_X 由该层系数的 鲁棒方差扣除噪声方差得到。

- 参数 `coefficients`：一层细节系数。
- 参数 `noiseSigma`：噪声标准差 σ_ε（通常取最细层 MAD 估计）。
- 返回：该层的 λ；σ_X ≤ 0（纯噪声层）退回 λ_univ；输入为空或 noiseSigma 非正返回 0。
#### `WaveletDenoising::Denoise`（方法）

```cpp
static WaveletDenoiseResult Denoise( const Collections::List<Float64>& input, UInt32 vanishingMoments, UInt32 layers, ThresholdKind kind = ThresholdKind::Soft, Float64 thresholdScale = 1.0, ThresholdRule rule = ThresholdRule::VisuShrink)
```

小波阈值去噪：分解 → 选阈值规则 → 细节系数阈值化 → 重构。

- 参数 `input`：输入信号，长度须为 2^layers 的整数倍（db 分解要求）。
- 参数 `vanishingMoments`：消失矩，2（db2）或 4（db4）。
- 参数 `layers`：分解层数（≥1；0 视为直接返回输入）。
- 参数 `kind`：软/硬阈值函数，默认软。
- 参数 `thresholdScale`：λ 的乘子（默认 1.0；0 等于恒等重构）。
- 参数 `rule`：阈值选取规则：VisuShrink（默认，全局）、 SureShrink/BayesShrink（逐层）。
- 返回：去噪结果；输入不合法时 Success=false。
- 说明：VisuShrink 是"最保守"的全局阈值——去噪后信号偏平滑（过收缩）， 这是已知特性而非缺陷；SureShrink/BayesShrink 是逐层自适应规则， 信号高频成分丰富时通常保真更好。若仍要进一步收紧/放宽，可配合 thresholdScale 使用。
## ASL/SignalProcessing/WaveletPacket.h

#### `PacketCost`（类型）

```cpp
enum class PacketCost : UInt8 {
```

最佳基选取使用的代价函数（越小越稀疏，越值得选）。

#### `Shannon`（枚举值）

```cpp
Shannon = 0
```

香农熵 Σ −p·log2(p)，p 为归一化能量占比。

#### `Threshold`（枚举值）

```cpp
Threshold = 1
```

阈值计数：统计 |c| > threshold 的系数个数。

#### `L1`（枚举值）

```cpp
L1 = 2
```

L1 范数 Σ|c|。

#### `Log`（枚举值）

```cpp
Log = 3
```

对数代价 Σ log(1 + c²)，对大幅值不敏感。

#### `PacketNode`（类型）

```cpp
struct PacketNode final {
```

小波包树的一个节点：路径、层号、系数与代价。

#### `PacketNode::Path`（字段）

```cpp
String Path
```

路径编码，`'a'` 走近似、`'d'` 走细节；根为空串。

#### `PacketNode::Level`（字段）

```cpp
Int32 Level
```

层号，根为 0。

#### `PacketNode::Coefficients`（字段）

```cpp
Collections::List<Float64> Coefficients
```

本节点的系数。

#### `PacketNode::SourceLength`（字段）

```cpp
SizeType SourceLength
```

本节点对应的源信号长度（逆变换时要截断到这一段）。

#### `PacketNode::Cost`（字段）

```cpp
Float64 Cost = 0.0
```

按建树时指定的代价函数算出的代价。

#### `BestBasisResult`（类型）

```cpp
struct BestBasisResult final {
```

最佳基的结果：选中的叶子路径与总代价。

#### `BestBasisResult::Paths`（字段）

```cpp
Collections::List<String> Paths
```

被选中的叶子路径（按层号升序、同层按字典序）。

#### `BestBasisResult::TotalCost`（字段）

```cpp
Float64 TotalCost = 0.0
```

选中叶子的代价之和。

#### `BestBasisResult::Levels`（字段）

```cpp
Int32 Levels
```

建树时实际达到的层数。

#### `BestBasisResult::NodeCount`（字段）

```cpp
SizeType NodeCount
```

整棵树共有多少节点（含根）。

#### `WaveletPacketTree`（类型）

```cpp
class WaveletPacketTree final {
```

小波包树：把近似与细节都继续分解，并支持从中选出最佳基。

- 说明：构造时一次性把整棵树建好（层数受 `MaxLevels` 限制）， 因此取节点是线性查找、最佳基是 O(节点数 · 层数)。 节点数据与 pywt.WaveletPacket（symmetric 延拓）逐位一致。
#### `WaveletPacketTree::MaxLevels`（字段）

```cpp
static constexpr Int32 MaxLevels = 12
```

允许的最大层数：再深只会让叶子短于滤波器，没有信息量。

#### `WaveletPacketTree::WaveletPacketTree`（方法）

```cpp
WaveletPacketTree() noexcept
```

构造空树。

#### `WaveletPacketTree::WaveletPacketTree`（方法）

```cpp
WaveletPacketTree(const Collections::List<Float64>& signal, WaveletFamily family, Int32 order, Int32 levels, PacketCost cost = PacketCost::Shannon, Float64 threshold = 0.0)
```

构造并立即分解。

- 参数 `signal`：输入信号，长度至少为 1。
- 参数 `family`：小波族。
- 参数 `order`：阶数，需与族匹配。
- 参数 `levels`：期望层数；会被截断到叶子不再缩短为止。
- 参数 `cost`：代价函数。
- 参数 `threshold`：`PacketCost::Threshold` 使用的阈值。
#### `WaveletPacketTree::Build`（方法）

```cpp
bool Build(const Collections::List<Float64>& signal, WaveletFamily family, Int32 order, Int32 levels, PacketCost cost = PacketCost::Shannon, Float64 threshold = 0.0)
```

分解并重建整棵树（覆盖原有内容）。

- 参数 `signal`：输入信号，长度至少为 1。
- 参数 `family`：小波族。
- 参数 `order`：阶数，需与族匹配。
- 参数 `levels`：期望层数；取 0 得只有根的树。
- 参数 `cost`：代价函数。
- 参数 `threshold`：`PacketCost::Threshold` 使用的阈值。
- 返回：成功返回 true；信号为空或滤波器不受支持时返回 false 且树被清空。
#### `WaveletPacketTree::Clear`（方法）

```cpp
void Clear() noexcept
```

清空整棵树。

#### `WaveletPacketTree::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

树里节点总数（含根）；空树返回 0。

- 返回：已建出的节点个数。
#### `WaveletPacketTree::Levels`（方法）

```cpp
Int32 Levels() const noexcept
```

实际建出的层数（可能小于请求值）。

- 返回：最深叶子的层号；空树返回 0。
#### `WaveletPacketTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

树是否为空。

- 返回：没有根节点时返回 true。
#### `WaveletPacketTree::CoefficientsAt`（方法）

```cpp
Collections::List<Float64> CoefficientsAt(const String& path) const
```

按路径取节点系数。

- 参数 `path`：路径编码；空串表示根。
- 返回：该节点的系数；路径不存在时返回空列表。
#### `WaveletPacketTree::CostAt`（方法）

```cpp
Float64 CostAt(const String& path) const
```

按路径取节点代价。

- 参数 `path`：路径编码。
- 返回：该节点的代价；路径不存在时返回 0。
#### `WaveletPacketTree::Contains`（方法）

```cpp
bool Contains(const String& path) const
```

路径是否存在。

- 参数 `path`：路径编码。
- 返回：存在返回 true。
#### `WaveletPacketTree::BestBasis`（方法）

```cpp
BestBasisResult BestBasis() const
```

用 Coifman-Wickerhauser 自底向上算法选出最佳基。

- 返回：选中叶子路径、总代价、层数与节点数。
- 说明：判据是「子节点代价之和 < 父节点代价就拆」。因为代价可加，每个内部 节点的决策彼此独立，这个自底向上的贪心给出全局最优解，不需要回溯。
#### `WaveletPacketTree::Reconstruct`（方法）

```cpp
Collections::List<Float64> Reconstruct(const BestBasisResult& basis, WaveletFamily family, Int32 order, SizeType outputLength = 0) const
```

把最佳基还原成时域信号（对选中叶子逐个逆变换后相加）。

- 参数 `basis`：最佳基结果。
- 参数 `family`：与建树时相同的小波族。
- 参数 `order`：与建树时相同的阶数。
- 参数 `outputLength`：期望输出长度；取 0 时用根的系数长度。
- 返回：重建信号；参数非法或基为空时返回空列表。
- 说明：小波包基的逆变换是「每个叶子单独做逐层逆变换、再全部相加」。小波变换 正交，不同叶子里的系数互不重叠，相加不会重复计数。每一层都按该层 记录的源长度截断 —— 否则 symmetric 延拓的回绕会让长出来的尾巴盖住 相邻频带的内容。
#### `WaveletPacketTree::CoefficientCost`（方法）

```cpp
static Float64 CoefficientCost(Float64 coefficient, PacketCost cost, Float64 threshold) noexcept
```

单个系数的代价贡献（供调用方自行组合）。

- 参数 `coefficient`：系数值。
- 参数 `cost`：代价函数。
- 参数 `threshold`：阈值代价使用的阈值。
- 返回：该系数的代价；香农熵需要归一化，单系数层面返回 0。
## ASL/SignalProcessing/WaveletTransform.h

#### `WaveletFamily`（类型）

```cpp
enum class WaveletFamily : UInt8 {
```

小波族标识。族与阶共同确定一组 QMF 滤波器。

#### `Haar`（枚举值）

```cpp
Haar = 0
```

Haar 小波，只支持 order=1（系数与 Daubechies 1 阶相同）。

#### `Daubechies`（枚举值）

```cpp
Daubechies = 1
```

Daubechies 紧支撑正交小波，支持 order=1..10。

#### `Symlet`（枚举值）

```cpp
Symlet = 2
```

Symlet 近似对称正交小波，支持 order=4..8。

#### `Coiflet`（枚举值）

```cpp
Coiflet = 3
```

Coiflet 正交小波，支持 order=1..3。

#### `Biorthogonal`（枚举值）

```cpp
Biorthogonal = 4
```

双正交小波族，order 用 10·Nr + Nd 编码（bior3.5 即 35）。

#### `WaveletFilter`（类型）

```cpp
struct WaveletFilter final {
```

一组离散小波的四条滤波器。由 `Wavelet::TryGetFilter` 填充； 四条长度都等于 FilterLength，可直接用于本文件的任何变换函数。

#### `WaveletFilter::DecompositionLow`（字段）

```cpp
Collections::List<Float64> DecompositionLow
```

分解低通 dec_lo：与信号卷积得到近似系数 cA。

#### `WaveletFilter::ReconstructionLow`（字段）

```cpp
Collections::List<Float64> ReconstructionLow
```

重构低通 rec_lo：综合端把近似系数还原成信号。

#### `WaveletFilter::DecompositionHigh`（字段）

```cpp
Collections::List<Float64> DecompositionHigh
```

分解高通 dec_hi：与信号卷积得到细节系数 cD。

#### `WaveletFilter::ReconstructionHigh`（字段）

```cpp
Collections::List<Float64> ReconstructionHigh
```

重构高通 rec_hi：综合端把细节系数还原成信号。

#### `WaveletFilter::FilterLength`（字段）

```cpp
Int32 FilterLength
```

抽头数 L，恒为正偶数（本实现里为 2..20）。

#### `WaveletFilter::VanishingMoments`（字段）

```cpp
Int32 VanishingMoments
```

小波侧消失矩个数；双正交族取 psi 侧（即 Nr）。

#### `kDecLowHaar1`（字段）

```cpp
inline constexpr Float64 kDecLowHaar1[] = { 0.7071067811865476, 0.7071067811865476 }
```

字段 `kDecLowHaar1`：保存所属类型的状态。

#### `kRecLowHaar1`（字段）

```cpp
inline constexpr Float64 kRecLowHaar1[] = { 0.7071067811865476, 0.7071067811865476 }
```

字段 `kRecLowHaar1`：保存所属类型的状态。

#### `kDecLowDb1`（字段）

```cpp
inline constexpr Float64 kDecLowDb1[] = { 0.7071067811865476, 0.7071067811865476 }
```

字段 `kDecLowDb1`：保存所属类型的状态。

#### `kRecLowDb1`（字段）

```cpp
inline constexpr Float64 kRecLowDb1[] = { 0.7071067811865476, 0.7071067811865476 }
```

字段 `kRecLowDb1`：保存所属类型的状态。

#### `kDecLowDb2`（字段）

```cpp
inline constexpr Float64 kDecLowDb2[] = { -0.12940952255126037, 0.2241438680420134, 0.8365163037378079, 0.48296291314453416, }
```

小波 Daubechies-2 的分解低通滤波器系数。

#### `kRecLowDb2`（字段）

```cpp
inline constexpr Float64 kRecLowDb2[] = { 0.48296291314453416, 0.8365163037378079, 0.2241438680420134, -0.12940952255126037, }
```

小波 Daubechies-2 的重构低通滤波器系数。

#### `kDecLowDb3`（字段）

```cpp
inline constexpr Float64 kDecLowDb3[] = { 0.03522629188570953, -0.08544127388202666, -0.13501102001025458, 0.45987750211849154, 0.8068915093110925, 0.33267055295008263, }
```

小波 Daubechies-3 的分解低通滤波器系数。

#### `kRecLowDb3`（字段）

```cpp
inline constexpr Float64 kRecLowDb3[] = { 0.33267055295008263, 0.8068915093110925, 0.45987750211849154, -0.13501102001025458, -0.08544127388202666, 0.03522629188570953, }
```

小波 Daubechies-3 的重构低通滤波器系数。

#### `kDecLowDb4`（字段）

```cpp
inline constexpr Float64 kDecLowDb4[] = { -0.010597401785069032, 0.0328830116668852, 0.030841381835560764, -0.18703481171909309, -0.027983769416859854, 0.6308807679298589, 0.7148465705529157, 0.2303778133088965, }
```

小波 Daubechies-4 的分解低通滤波器系数。

#### `kRecLowDb4`（字段）

```cpp
inline constexpr Float64 kRecLowDb4[] = { 0.2303778133088965, 0.7148465705529157, 0.6308807679298589, -0.027983769416859854, -0.18703481171909309, 0.030841381835560764, 0.0328830116668852, -0.010597401785069032, }
```

小波 Daubechies-4 的重构低通滤波器系数。

#### `kDecLowDb5`（字段）

```cpp
inline constexpr Float64 kDecLowDb5[] = { 0.0033357252854737712, -0.012580751999081999, -0.006241490212798274, 0.07757149384004572, -0.032244869584638375, -0.24229488706638203, 0.13842814590132074, 0.7243085284377729, 0.6038292697971896, 0.16010239797419293, }
```

小波 Daubechies-5 的分解低通滤波器系数。

#### `kRecLowDb5`（字段）

```cpp
inline constexpr Float64 kRecLowDb5[] = { 0.16010239797419293, 0.6038292697971896, 0.7243085284377729, 0.13842814590132074, -0.24229488706638203, -0.032244869584638375, 0.07757149384004572, -0.006241490212798274, -0.012580751999081999, 0.0033357252854737712, }
```

小波 Daubechies-5 的重构低通滤波器系数。

#### `kDecLowDb6`（字段）

```cpp
inline constexpr Float64 kDecLowDb6[] = { -0.0010773010853084796, 0.004777257510945511, 0.0005538422011614961, -0.03158203931748603, 0.027522865530305727, 0.09750160558732304, -0.12976686756726194, -0.22626469396543983, 0.31525035170919763, 0.7511339080210954, 0.49462389039845306, 0.1115407433501...
```

小波 Daubechies-6 的分解低通滤波器系数。

#### `kRecLowDb6`（字段）

```cpp
inline constexpr Float64 kRecLowDb6[] = { 0.11154074335010947, 0.49462389039845306, 0.7511339080210954, 0.31525035170919763, -0.22626469396543983, -0.12976686756726194, 0.09750160558732304, 0.027522865530305727, -0.03158203931748603, 0.0005538422011614961, 0.004777257510945511, -0.001077301085308...
```

小波 Daubechies-6 的重构低通滤波器系数。

#### `kDecLowDb7`（字段）

```cpp
inline constexpr Float64 kDecLowDb7[] = { 0.00035371379997452024, -0.0018016407040474908, 0.0004295779729213665, 0.01255099855609984, -0.01657454163066688, -0.03802993693501441, 0.08061260915108308, 0.07130921926683026, -0.22403618499387498, -0.14390600392856498, 0.4697822874051931, 0.72913209084...
```

小波 Daubechies-7 的分解低通滤波器系数。

#### `kRecLowDb7`（字段）

```cpp
inline constexpr Float64 kRecLowDb7[] = { 0.07785205408500918, 0.3965393194819173, 0.7291320908462351, 0.4697822874051931, -0.14390600392856498, -0.22403618499387498, 0.07130921926683026, 0.08061260915108308, -0.03802993693501441, -0.01657454163066688, 0.01255099855609984, 0.0004295779729213665, ...
```

小波 Daubechies-7 的重构低通滤波器系数。

#### `kDecLowDb8`（字段）

```cpp
inline constexpr Float64 kDecLowDb8[] = { -0.00011747678412476953, 0.0006754494064505693, -0.00039174037337694705, -0.004870352993451574, 0.008746094047405777, 0.013981027917398282, -0.044088253930794755, -0.017369301001807547, 0.12874742662047847, 0.0004724845739132828, -0.2840155429615469, -0.0...
```

小波 Daubechies-8 的分解低通滤波器系数。

#### `kRecLowDb8`（字段）

```cpp
inline constexpr Float64 kRecLowDb8[] = { 0.05441584224310401, 0.31287159091429995, 0.6756307362972898, 0.5853546836542067, -0.015829105256349306, -0.2840155429615469, 0.0004724845739132828, 0.12874742662047847, -0.017369301001807547, -0.044088253930794755, 0.013981027917398282, 0.008746094047405...
```

小波 Daubechies-8 的重构低通滤波器系数。

#### `kDecLowDb9`（字段）

```cpp
inline constexpr Float64 kDecLowDb9[] = { 3.9347320316271603e-05, -0.0002519631889427101, 0.00023038576352319597, 0.0018476468830562265, -0.00428150368246343, -0.004723204757751397, 0.022361662123679096, 0.00025094711483145197, -0.06763282906132997, 0.03072568147933338, 0.14854074933810638, -0.09...
```

小波 Daubechies-9 的分解低通滤波器系数。

#### `kRecLowDb9`（字段）

```cpp
inline constexpr Float64 kRecLowDb9[] = { 0.038077947363878345, 0.24383467461259034, 0.6048231236901112, 0.6572880780513005, 0.13319738582500756, -0.2932737832791749, -0.09684078322297646, 0.14854074933810638, 0.03072568147933338, -0.06763282906132997, 0.00025094711483145197, 0.022361662123679096...
```

小波 Daubechies-9 的重构低通滤波器系数。

#### `kDecLowDb10`（字段）

```cpp
inline constexpr Float64 kDecLowDb10[] = { -1.3264202894521244e-05, 9.3588670320069592e-05, -0.00011646685512928545, -0.0006858566949597116, 0.001992405295185056, 0.001395351747052901, -0.010733175483330575, 0.0036065535669561697, 0.033212674059341, -0.029457536821875813, -0.07139414716639708, 0....
```

小波 Daubechies-10 的分解低通滤波器系数。

#### `kRecLowDb10`（字段）

```cpp
inline constexpr Float64 kRecLowDb10[] = { 0.026670057900555554, 0.1881768000776915, 0.5272011889317256, 0.6884590394536035, 0.2811723436605775, -0.24984642432731538, -0.19594627437737705, 0.12736934033579325, 0.09305736460357235, -0.07139414716639708, -0.029457536821875813, 0.033212674059341, 0....
```

小波 Daubechies-10 的重构低通滤波器系数。

#### `kDecLowSym4`（字段）

```cpp
inline constexpr Float64 kDecLowSym4[] = { -0.07576571478927333, -0.02963552764599851, 0.49761866763201545, 0.8037387518059161, 0.29785779560527736, -0.09921954357684722, -0.012603967262037833, 0.0322231006040427, }
```

小波 Symlet-4 的分解低通滤波器系数。

#### `kRecLowSym4`（字段）

```cpp
inline constexpr Float64 kRecLowSym4[] = { 0.0322231006040427, -0.012603967262037833, -0.09921954357684722, 0.29785779560527736, 0.8037387518059161, 0.49761866763201545, -0.02963552764599851, -0.07576571478927333, }
```

小波 Symlet-4 的重构低通滤波器系数。

#### `kDecLowSym5`（字段）

```cpp
inline constexpr Float64 kDecLowSym5[] = { 0.027333068345077982, 0.029519490925774643, -0.039134249302383094, 0.1993975339773936, 0.7234076904024206, 0.6339789634582119, 0.01660210576452232, -0.17532808990845047, -0.021101834024758855, 0.019538882735286728, }
```

小波 Symlet-5 的分解低通滤波器系数。

#### `kRecLowSym5`（字段）

```cpp
inline constexpr Float64 kRecLowSym5[] = { 0.019538882735286728, -0.021101834024758855, -0.17532808990845047, 0.01660210576452232, 0.6339789634582119, 0.7234076904024206, 0.1993975339773936, -0.039134249302383094, 0.029519490925774643, 0.027333068345077982, }
```

小波 Symlet-5 的重构低通滤波器系数。

#### `kDecLowSym6`（字段）

```cpp
inline constexpr Float64 kDecLowSym6[] = { 0.015404109327027373, 0.0034907120842174702, -0.11799011114819057, -0.048311742585633, 0.4910559419267466, 0.787641141030194, 0.3379294217276218, -0.07263752278646252, -0.021060292512300564, 0.04472490177066578, 0.0017677118642428036, -0.0078007083250341...
```

小波 Symlet-6 的分解低通滤波器系数。

#### `kRecLowSym6`（字段）

```cpp
inline constexpr Float64 kRecLowSym6[] = { -0.007800708325034148, 0.0017677118642428036, 0.04472490177066578, -0.021060292512300564, -0.07263752278646252, 0.3379294217276218, 0.787641141030194, 0.4910559419267466, -0.048311742585633, -0.11799011114819057, 0.0034907120842174702, 0.0154041093270273...
```

小波 Symlet-6 的重构低通滤波器系数。

#### `kDecLowSym7`（字段）

```cpp
inline constexpr Float64 kDecLowSym7[] = { 0.002681814568257878, -0.0010473848886829163, -0.01263630340325193, 0.03051551316596357, 0.0678926935013727, -0.049552834937127255, 0.017441255086855827, 0.5361019170917628, 0.767764317003164, 0.2886296317515146, -0.14004724044296152, -0.1078082377038177...
```

小波 Symlet-7 的分解低通滤波器系数。

#### `kRecLowSym7`（字段）

```cpp
inline constexpr Float64 kRecLowSym7[] = { 0.010268176708511255, 0.004010244871533663, -0.10780823770381774, -0.14004724044296152, 0.2886296317515146, 0.767764317003164, 0.5361019170917628, 0.017441255086855827, -0.049552834937127255, 0.0678926935013727, 0.03051551316596357, -0.01263630340325193,...
```

小波 Symlet-7 的重构低通滤波器系数。

#### `kDecLowSym8`（字段）

```cpp
inline constexpr Float64 kDecLowSym8[] = { -0.0033824159510061256, -0.0005421323317911481, 0.03169508781149298, 0.007607487324917605, -0.1432942383508097, -0.061273359067658524, 0.4813596512583722, 0.7771857517005235, 0.3644418948353314, -0.05194583810770904, -0.027219029917056003, 0.049137179673...
```

小波 Symlet-8 的分解低通滤波器系数。

#### `kRecLowSym8`（字段）

```cpp
inline constexpr Float64 kRecLowSym8[] = { 0.0018899503327594609, -0.0003029205147213668, -0.01495225833704823, 0.003808752013890615, 0.049137179673607506, -0.027219029917056003, -0.05194583810770904, 0.3644418948353314, 0.7771857517005235, 0.4813596512583722, -0.061273359067658524, -0.1432942383...
```

小波 Symlet-8 的重构低通滤波器系数。

#### `kDecLowCoif1`（字段）

```cpp
inline constexpr Float64 kDecLowCoif1[] = { -0.015655728135791993, -0.07273261951252645, 0.3848648468648578, 0.8525720202116004, 0.3378976624574818, -0.07273261951252645, }
```

小波 Coiflet-1 的分解低通滤波器系数。

#### `kRecLowCoif1`（字段）

```cpp
inline constexpr Float64 kRecLowCoif1[] = { -0.07273261951252645, 0.3378976624574818, 0.8525720202116004, 0.3848648468648578, -0.07273261951252645, -0.015655728135791993, }
```

小波 Coiflet-1 的重构低通滤波器系数。

#### `kDecLowCoif2`（字段）

```cpp
inline constexpr Float64 kDecLowCoif2[] = { -0.000720549445520347, -0.0018232088709110323, 0.005611434819368834, 0.02368017194684777, -0.05943441864643109, -0.07648859907828076, 0.4170051844232391, 0.8127236354494135, 0.3861100668227629, -0.0673725547237256, -0.04146493678687178, 0.01638733646320...
```

小波 Coiflet-2 的分解低通滤波器系数。

#### `kRecLowCoif2`（字段）

```cpp
inline constexpr Float64 kRecLowCoif2[] = { 0.01638733646320364, -0.04146493678687178, -0.0673725547237256, 0.3861100668227629, 0.8127236354494135, 0.4170051844232391, -0.07648859907828076, -0.05943441864643109, 0.02368017194684777, 0.005611434819368834, -0.0018232088709110323, -0.000720549445520...
```

小波 Coiflet-2 的重构低通滤波器系数。

#### `kDecLowCoif3`（字段）

```cpp
inline constexpr Float64 kDecLowCoif3[] = { -3.4599773197272781e-05, -7.0983302506379004e-05, 0.0004662169598204029, 0.0011175187708306303, -0.0025745176881367972, -0.009007976136730624, 0.015880544863669452, 0.03455502757329774, -0.08230192710629983, -0.07179982161915484, 0.42848347637737, 0.793...
```

小波 Coiflet-3 的分解低通滤波器系数。

#### `kRecLowCoif3`（字段）

```cpp
inline constexpr Float64 kRecLowCoif3[] = { -0.003793512864380802, 0.007782596425672746, 0.023452696142077168, -0.06577191128146936, -0.06112339000297255, 0.40517690240911824, 0.7937772226260872, 0.42848347637737, -0.07179982161915484, -0.08230192710629983, 0.03455502757329774, 0.0158805448636694...
```

小波 Coiflet-3 的重构低通滤波器系数。

#### `kDecLowBior11`（字段）

```cpp
inline constexpr Float64 kDecLowBior11[] = { 0.7071067811865476, 0.7071067811865476 }
```

字段 `kDecLowBior11`：保存所属类型的状态。

#### `kRecLowBior11`（字段）

```cpp
inline constexpr Float64 kRecLowBior11[] = { 0.7071067811865476, 0.7071067811865476 }
```

字段 `kRecLowBior11`：保存所属类型的状态。

#### `kDecLowBior13`（字段）

```cpp
inline constexpr Float64 kDecLowBior13[] = { -0.08838834764831845, 0.08838834764831845, 0.7071067811865476, 0.7071067811865476, 0.08838834764831845, -0.08838834764831845, }
```

小波 Biorthogonal-13 的分解低通滤波器系数。

#### `kRecLowBior13`（字段）

```cpp
inline constexpr Float64 kRecLowBior13[] = { 0.0, 0.0, 0.7071067811865476, 0.7071067811865476, 0.0, 0.0, }
```

小波 Biorthogonal-13 的重构低通滤波器系数。

#### `kDecLowBior15`（字段）

```cpp
inline constexpr Float64 kDecLowBior15[] = { 0.016572815184059706, -0.016572815184059706, -0.12153397801643785, 0.12153397801643785, 0.7071067811865476, 0.7071067811865476, 0.12153397801643785, -0.12153397801643785, -0.016572815184059706, 0.016572815184059706, }
```

小波 Biorthogonal-15 的分解低通滤波器系数。

#### `kRecLowBior15`（字段）

```cpp
inline constexpr Float64 kRecLowBior15[] = { 0.0, 0.0, 0.0, 0.0, 0.7071067811865476, 0.7071067811865476, 0.0, 0.0, 0.0, 0.0, }
```

小波 Biorthogonal-15 的重构低通滤波器系数。

#### `kDecLowBior22`（字段）

```cpp
inline constexpr Float64 kDecLowBior22[] = { 0.0, -0.1767766952966369, 0.3535533905932738, 1.0606601717798212, 0.3535533905932738, -0.1767766952966369, }
```

小波 Biorthogonal-22 的分解低通滤波器系数。

#### `kRecLowBior22`（字段）

```cpp
inline constexpr Float64 kRecLowBior22[] = { 0.0, 0.3535533905932738, 0.7071067811865476, 0.3535533905932738, 0.0, 0.0, }
```

小波 Biorthogonal-22 的重构低通滤波器系数。

#### `kDecLowBior24`（字段）

```cpp
inline constexpr Float64 kDecLowBior24[] = { 0.0, 0.03314563036811941, -0.06629126073623882, -0.1767766952966369, 0.4198446513295126, 0.9943689110435825, 0.4198446513295126, -0.1767766952966369, -0.06629126073623882, 0.03314563036811941, }
```

小波 Biorthogonal-24 的分解低通滤波器系数。

#### `kRecLowBior24`（字段）

```cpp
inline constexpr Float64 kRecLowBior24[] = { 0.0, 0.0, 0.0, 0.3535533905932738, 0.7071067811865476, 0.3535533905932738, 0.0, 0.0, 0.0, 0.0, }
```

小波 Biorthogonal-24 的重构低通滤波器系数。

#### `kDecLowBior26`（字段）

```cpp
inline constexpr Float64 kDecLowBior26[] = { 0.0, -0.006905339660024878, 0.013810679320049757, 0.04695630968816917, -0.1077232986963881, -0.16987135563661201, 0.4474660099696121, 0.966747552403483, 0.4474660099696121, -0.16987135563661201, -0.1077232986963881, 0.04695630968816917, 0.0138106793200...
```

小波 Biorthogonal-26 的分解低通滤波器系数。

#### `kRecLowBior26`（字段）

```cpp
inline constexpr Float64 kRecLowBior26[] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.3535533905932738, 0.7071067811865476, 0.3535533905932738, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, }
```

小波 Biorthogonal-26 的重构低通滤波器系数。

#### `kDecLowBior28`（字段）

```cpp
inline constexpr Float64 kDecLowBior28[] = { 0.0, 0.0015105430506304422, -0.0030210861012608843, -0.012947511862546647, 0.02891610982635418, 0.05299848189069094, -0.13491307360773605, -0.16382918343409023, 0.46257144047591653, 0.9516421218971786, 0.46257144047591653, -0.16382918343409023, -0.1349...
```

小波 Biorthogonal-28 的分解低通滤波器系数。

#### `kRecLowBior28`（字段）

```cpp
inline constexpr Float64 kRecLowBior28[] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.3535533905932738, 0.7071067811865476, 0.3535533905932738, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, }
```

小波 Biorthogonal-28 的重构低通滤波器系数。

#### `kDecLowBior31`（字段）

```cpp
inline constexpr Float64 kDecLowBior31[] = { -0.3535533905932738, 1.0606601717798212, 1.0606601717798212, -0.3535533905932738, }
```

小波 Biorthogonal-31 的分解低通滤波器系数。

#### `kRecLowBior31`（字段）

```cpp
inline constexpr Float64 kRecLowBior31[] = { 0.1767766952966369, 0.5303300858899106, 0.5303300858899106, 0.1767766952966369, }
```

小波 Biorthogonal-31 的重构低通滤波器系数。

#### `kDecLowBior33`（字段）

```cpp
inline constexpr Float64 kDecLowBior33[] = { 0.06629126073623882, -0.1988737822087165, -0.15467960838455727, 0.9943689110435825, 0.9943689110435825, -0.15467960838455727, -0.1988737822087165, 0.06629126073623882, }
```

小波 Biorthogonal-33 的分解低通滤波器系数。

#### `kRecLowBior33`（字段）

```cpp
inline constexpr Float64 kRecLowBior33[] = { 0.0, 0.0, 0.1767766952966369, 0.5303300858899106, 0.5303300858899106, 0.1767766952966369, 0.0, 0.0, }
```

小波 Biorthogonal-33 的重构低通滤波器系数。

#### `kDecLowBior35`（字段）

```cpp
inline constexpr Float64 kDecLowBior35[] = { -0.013810679320049757, 0.04143203796014927, 0.052480581416189075, -0.26792717880896527, -0.07181553246425873, 0.966747552403483, 0.966747552403483, -0.07181553246425873, -0.26792717880896527, 0.052480581416189075, 0.04143203796014927, -0.01381067932004...
```

小波 Biorthogonal-35 的分解低通滤波器系数。

#### `kRecLowBior35`（字段）

```cpp
inline constexpr Float64 kRecLowBior35[] = { 0.0, 0.0, 0.0, 0.0, 0.1767766952966369, 0.5303300858899106, 0.5303300858899106, 0.1767766952966369, 0.0, 0.0, 0.0, 0.0, }
```

小波 Biorthogonal-35 的重构低通滤波器系数。

#### `kDecLowBior37`（字段）

```cpp
inline constexpr Float64 kDecLowBior37[] = { 0.0030210861012608843, -0.009063258303782653, -0.01683176542131064, 0.074663985074019, 0.03133297870736289, -0.301159125922835, -0.02649924094534547, 0.9516421218971786, 0.9516421218971786, -0.02649924094534547, -0.301159125922835, 0.03133297870736289,...
```

小波 Biorthogonal-37 的分解低通滤波器系数。

#### `kRecLowBior37`（字段）

```cpp
inline constexpr Float64 kRecLowBior37[] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.1767766952966369, 0.5303300858899106, 0.5303300858899106, 0.1767766952966369, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, }
```

小波 Biorthogonal-37 的重构低通滤波器系数。

#### `kDecLowBior39`（字段）

```cpp
inline constexpr Float64 kDecLowBior39[] = { -0.0006797443727836989, 0.002039233118351097, 0.005060319219611981, -0.020618912641105536, -0.014112787930175844, 0.09913478249423216, 0.012300136269419315, -0.32019196836077857, 0.0020500227115698858, 0.9421257006782068, 0.9421257006782068, 0.00205002...
```

小波 Biorthogonal-39 的分解低通滤波器系数。

#### `kRecLowBior39`（字段）

```cpp
inline constexpr Float64 kRecLowBior39[] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.1767766952966369, 0.5303300858899106, 0.5303300858899106, 0.1767766952966369, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, }
```

小波 Biorthogonal-39 的重构低通滤波器系数。

#### `kDecLowBior44`（字段）

```cpp
inline constexpr Float64 kDecLowBior44[] = { 0.0, 0.03782845550726404, -0.023849465019556843, -0.11062440441843718, 0.37740285561283066, 0.8526986790088938, 0.37740285561283066, -0.11062440441843718, -0.023849465019556843, 0.03782845550726404, }
```

小波 Biorthogonal-44 的分解低通滤波器系数。

#### `kRecLowBior44`（字段）

```cpp
inline constexpr Float64 kRecLowBior44[] = { 0.0, -0.06453888262869706, -0.04068941760916406, 0.41809227322161724, 0.7884856164055829, 0.41809227322161724, -0.04068941760916406, -0.06453888262869706, 0.0, 0.0, }
```

小波 Biorthogonal-44 的重构低通滤波器系数。

#### `kDecLowBior55`（字段）

```cpp
inline constexpr Float64 kDecLowBior55[] = { 0.0, 0.0, 0.03968708834740544, 0.007948108637240322, -0.05446378846823691, 0.34560528195603346, 0.7366601814282105, 0.34560528195603346, -0.05446378846823691, 0.007948108637240322, 0.03968708834740544, 0.0, }
```

小波 Biorthogonal-55 的分解低通滤波器系数。

#### `kRecLowBior55`（字段）

```cpp
inline constexpr Float64 kRecLowBior55[] = { 0.013456709459118716, -0.002694966880111507, -0.13670658466432914, -0.09350469740093886, 0.47680326579848425, 0.8995061097486484, 0.47680326579848425, -0.09350469740093886, -0.13670658466432914, -0.002694966880111507, 0.013456709459118716, 0.0, }
```

小波 Biorthogonal-55 的重构低通滤波器系数。

#### `kDecLowBior68`（字段）

```cpp
inline constexpr Float64 kDecLowBior68[] = { 0.0, 0.0019088317364812906, -0.0019142861290887667, -0.016990639867602342, 0.01193456527972926, 0.04973290349094079, -0.07726317316720414, -0.09405920349573646, 0.4207962846098268, 0.8259229974584023, 0.4207962846098268, -0.09405920349573646, -0.077263...
```

小波 Biorthogonal-68 的分解低通滤波器系数。

#### `kRecLowBior68`（字段）

```cpp
inline constexpr Float64 kRecLowBior68[] = { 0.0, 0.0, 0.0, 0.014426282505624435, 0.014467504896790148, -0.07872200106262882, -0.04036797903033992, 0.41784910915027457, 0.7589077294536541, 0.41784910915027457, -0.04036797903033992, -0.07872200106262882, 0.014467504896790148, 0.014426282505624435,...
```

小波 Biorthogonal-68 的重构低通滤波器系数。

#### `FilterCatalogEntry`（类型）

```cpp
struct FilterCatalogEntry final {
```

滤波器目录项：把（族，阶）映射到两张低通表及其元数据。

#### `FilterCatalogEntry::Family`（字段）

```cpp
WaveletFamily Family
```

所属滤波器族。

#### `FilterCatalogEntry::Order`（字段）

```cpp
Int32 Order
```

该族内的阶数；Biorthogonal 用 10·Nr + Nd 编码（bior3.5 即 35）。

#### `FilterCatalogEntry::DecLow`（字段）

```cpp
const Float64* DecLow
```

指向分解低通表首元素的常量指针。

#### `FilterCatalogEntry::RecLow`（字段）

```cpp
const Float64* RecLow
```

指向重构低通表首元素的常量指针。

#### `FilterCatalogEntry::Length`（字段）

```cpp
Int32 Length
```

抽头数，恒为正偶数。

#### `FilterCatalogEntry::VanishingMoments`（字段）

```cpp
Int32 VanishingMoments
```

小波（psi）侧消失矩个数。

#### `kFilterCatalog`（字段）

```cpp
inline constexpr FilterCatalogEntry kFilterCatalog[] = { { WaveletFamily::Haar, 1, kDecLowHaar1, kRecLowHaar1, 2, 1 }, { WaveletFamily::Daubechies, 1, kDecLowDb1, kRecLowDb1, 2, 1 }, { WaveletFamily::Daubechies, 2, kDecLowDb2, kRecLowDb2, 4, 2 }, { WaveletFamily::Daubechies, 3, kDecLowDb3, kRecLo...
```

全部 34 组受支持滤波器的目录表，按（族，阶）升序排列。

#### `sizeof`（方法）

```cpp
inline constexpr SizeType kFilterCatalogCount = sizeof(kFilterCatalog) / sizeof(kFilterCatalog[0])
```

目录表 kFilterCatalog 的表项个数。

#### `FindFilter`（方法）

```cpp
inline const FilterCatalogEntry* FindFilter(WaveletFamily family, Int32 order) noexcept
```

在目录表中线性查找（族，阶）；未收录时返回 nullptr。

- 参数 `family`：小波族。
- 参数 `order`：族内阶数。
- 返回：指向目录表内表项的指针；该组合不受支持时返回 nullptr。
#### `LevelOutputLength`（方法）

```cpp
inline SizeType LevelOutputLength(SizeType n, SizeType taps) noexcept
```

单层分解的输出长度 M = floor((n + taps - 1) / 2)，纯整数运算。 抽样核对：n=1,L=2 给 1；n=8,L=4 给 5；n=16,L=8 给 11，与 pywt 一致。

- 参数 `n`：输入长度，必须为正。
- 参数 `taps`：抽头数 L，必须为正。
- 返回：M，即近似与细节各占的项数。
#### `FoldIndex`（方法）

```cpp
inline SizeType FoldIndex(Int64 index, SizeType n) noexcept
```

symmetric（半样本）延拓的下标折叠：把任意整数下标映射回 [0, n)。 先在周期 2n 上取正模 p，p < n 时取 p，否则取 2n-1-p（端点复制的镜像）。

- 参数 `index`：可能为负的下标。
- 参数 `n`：当前层长度，必须为正。
- 返回：[0, n) 内的等价下标。
#### `Synthesize`（方法）

```cpp
inline Collections::List<Float64> Synthesize( const Collections::List<Float64>& approximation, const Collections::List<Float64>& detail, const WaveletFilter& filter)
```

单层综合内核：插零上采样后与 rec_lo / rec_hi 卷积，输出 2M-L+2 项。 x[n] = Σ_j recLo[j]·cA[(n-j+L-2)/2] + recHi[j]·cD[(n-j+L-2)/2]， 仅当 (n-j+L-2) 为偶数且商落在 [0, M) 内时计入。 该相位与 pywt.idwt 逐位一致（已用单点冲激响应逐项核对）。

- 参数 `approximation`：近似系数，M 项。
- 参数 `detail`：细节系数，必须与 approximation 等长。
- 参数 `filter`：滤波器，用其 FilterLength 及两条重构表。
- 返回：长度 2M-L+2 的重构信号；长度不足或参数非法时返回空 List。
#### `SoftThreshold`（方法）

```cpp
inline Float64 SoftThreshold(Float64 value, Float64 lambda) noexcept
```

软阈值：sign(x)·max(|x|-λ, 0)；|x| ≤ λ 时归零。

- 参数 `value`：系数值。
- 参数 `lambda`：非负阈值 λ。
- 返回：向零收缩后的值。
#### `HardThreshold`（方法）

```cpp
inline Float64 HardThreshold(Float64 value, Float64 lambda) noexcept
```

硬阈值：|x| ≤ λ 置零，否则原样保留（与 pywt 的 hard 数值等价）。

- 参数 `value`：系数值。
- 参数 `lambda`：非负阈值 λ。
- 返回：阈值化后的值。
#### `Wavelet`（类型）

```cpp
class Wavelet final {
```

通用离散小波变换引擎，全部为静态函数、不可实例化。 边界一律为 symmetric 半样本对称延拓，与 pywt 的 mode='symmetric' 相同； 多层系数的排列顺序与 pywt.wavedec 一致。

#### `Wavelet::Wavelet`（方法）

```cpp
Wavelet()
```

禁用实例化：本类型只提供静态函数。

#### `Wavelet::TryGetFilter`（方法）

```cpp
static bool TryGetFilter(WaveletFamily family, Int32 order, WaveletFilter& filter)
```

取指定（族，阶）的四条滤波器系数。 支持范围：Haar 仅 1；Daubechies 1..10；Symlet 4..8；Coiflet 1..3； Biorthogonal 为 bior1.1/1.3/1.5/2.2/2.4/2.6/2.8/3.1/3.3/3.5/3.7/3.9/ 4.4/5.5/6.8（order = 10·Nr + Nd）。不支持的组合返回 false 且不修改 filter —— 绝不用插值或其它阶的系数顶替。

- 参数 `family`：小波族。
- 参数 `order`：该族内的阶数；双正交族用 10·Nr + Nd 编码。
- 参数 `filter`：输出：成功时填成四条等长滤波器及元数据。
- 返回：该（族，阶）组合受支持时返回 true。
#### `Wavelet::FamilyName`（方法）

```cpp
static String FamilyName(WaveletFamily family)
```

小波族的可读英文名称，供日志与诊断使用。

- 参数 `family`：小波族。
- 返回：固定的英文族名；不属于任何已知族时返回 "Unknown"。
#### `Wavelet::LevelLength`（方法）

```cpp
static SizeType LevelLength(SizeType signalLength, const WaveletFilter& filter)
```

单层分解的输出长度 M = floor((signalLength + FilterLength - 1) / 2)。 这个式子正是边界约定的「指纹」：周期延拓给 ceil(N/2)，补零延拓落在 floor((N+L-1)/2) 的另一支，symmetric 给本式。近似与细节各占 M 项， 因此 Decompose1D 的输出总长为 2M。

- 参数 `signalLength`：输入信号长度 N。
- 参数 `filter`：滤波器，用其 FilterLength 字段。
- 返回：M；signalLength 为 0 或滤波器非法时返回 0。
#### `Wavelet::MaxLevels`（方法）

```cpp
static Int32 MaxLevels(SizeType signalLength, const WaveletFilter& filter)
```

标准最大分解层数 floor(log2(n / (L - 1)))，与 pywt.dwt_max_level 完全 一致（已在 n=0..199 × L=2..20 的全部组合上逐一核对，零差异）。 n < L-1、n=0 或滤波器非法时返回 0，表示一层也不该分。 注意这是保守建议值：Wavedec 允许继续分解到近似不再缩短为止，因此实际 层数可以大于本值，但那时系数基本由边界效应主导。

- 参数 `signalLength`：输入信号长度 n。
- 参数 `filter`：滤波器，用其 FilterLength 字段。
- 返回：可用的最大层数；无法分解时返回 0。
#### `Wavelet::Decompose1D`（方法）

```cpp
static Collections::List<Float64> Decompose1D( const Collections::List<Float64>& signal, const WaveletFilter& filter)
```

单层离散小波分解（symmetric 延拓 + 偶相位下采样，Mallat 快速算法）。 近似 cA[i] = Σ_k decLo[k] · x[Fold(2i+1-k)]， 细节 cD[i] = Σ_k decHi[k] · x[Fold(2i+1-k)]，i = 0..M-1， 输出布局 [cA_0 … cA_{M-1} | cD_0 … cD_{M-1}]，总长 2M。 该下标约定与 pywt.dwt(mode='symmetric') 逐位相同。

- 参数 `signal`：输入信号，长度至少为 1。
- 参数 `filter`：经 TryGetFilter 成功填充的滤波器。
- 返回：[cA | cD] 打包系数；信号为空或滤波器非法时返回空 List。
#### `Wavelet::Reconstruct1D`（方法）

```cpp
static Collections::List<Float64> Reconstruct1D( const Collections::List<Float64>& coefficients, const WaveletFilter& filter)
```

单层重构：Decompose1D 的精确逆运算，使用同一 symmetric 约定。 输入须是 [cA | cD] 且两段等长（各 M 项），输出 2M - L + 2 项。 当原信号长度 N 与 L 同奇偶时该长度恰为 N，结果逐点等于原信号。

- 参数 `coefficients`：[cA | cD] 打包系数，长度必须为正偶数。
- 参数 `filter`：与分解时使用同一组滤波器。
- 返回：重构信号；输入为空、长度为奇数或滤波器非法时返回空 List。
#### `Wavelet::Wavedec`（方法）

```cpp
static Collections::List<Collections::List<Float64>> Wavedec( const Collections::List<Float64>& signal, const WaveletFilter& filter, Int32 levels)
```

多层分解，返回顺序与 pywt.wavedec 完全一致：元素 0 为最深层近似 cA_L， 元素 1..L 依次为 cD_L, cD_{L-1}, …, cD_1（由最粗到最细），第 j 层细节 与第 j 层近似等长。每层对上一层近似重复 Decompose1D。 levels 会被截断到「近似不再缩短」为止，因此 levels 给得过大不会失败， 只是实际层数变少。levels ≤ 0 时返回只含一个元素的列表，内容即原信号 （对应 pywt 的 level=0）。

- 参数 `signal`：输入信号，长度至少为 1。
- 参数 `filter`：滤波器。
- 参数 `levels`：期望的分解层数。
- 返回：[cA_L, cD_L, …, cD_1]；信号为空或滤波器非法时返回空 List。
#### `Wavelet::Waverecon`（方法）

```cpp
static Collections::List<Float64> Waverecon( const Collections::List<Collections::List<Float64>>& coeffs, const WaveletFilter& filter)
```

多层重构：Wavedec 的逆运算。输入必须是 [cA_L, cD_L, …, cD_1] 顺序， 且相邻两层的长度差不超过 1（与 pywt.waverec 的校验同宽），否则返回空。 若某层近似比该层细节恰多 1 项，按 pywt 的做法先截掉尾部那 1 项。 返回长度为 N 或 N+1：原信号长度与 L 同奇偶时恰为 N 且逐点等于原信号， 否则多出的末项是原信号末样本的重复（前 N 项仍然精确）。

- 参数 `coeffs`：Wavedec 输出顺序的系数列表。
- 参数 `filter`：与分解时使用同一组滤波器。
- 返回：重构信号；系数为空、形状不匹配或滤波器非法时返回空 List。
#### `Wavelet::Denoise`（方法）

```cpp
static Collections::List<Float64> Denoise( const Collections::List<Float64>& signal, const WaveletFilter& filter, Int32 levels, Float64 threshold, bool softThreshold)
```

小波阈值去噪（通用阈值风格）：Wavedec → 只对细节系数施加阈值 → Waverecon。最深层近似系数原样保留，因为对它阈值化会削掉信号本身的 低频主体。阈值函数与 pywt.threshold 的 soft/hard 逐点一致：软阈值为 sign(x)·max(|x|-λ, 0)，硬阈值为 |x| < λ 时置零。 唯一差别在硬阈值的等号处：pywt 用严格小于判定置零，本实现用 |x| ≤ λ， 而 |x| == λ 时两者都保留 λ，因此数值上没有任何差异。

- 参数 `signal`：含噪输入信号，长度至少为 1。
- 参数 `filter`：滤波器。
- 参数 `levels`：分解层数，会被自动截断到可分解层数。
- 参数 `threshold`：阈值 λ，非正数按 0 处理（此时等价于纯重构）。
- 参数 `softThreshold`：true 用软阈值，false 用硬阈值。
- 返回：去噪后的信号；输入为空或滤波器非法时返回空 List。
## ASL/SignalProcessing/Windows.h

#### `WindowType`（类型）

```cpp
enum class WindowType : UInt8 {
```

窗函数类型。

#### `Rectangular`（枚举值）

```cpp
Rectangular = 0
```

矩形窗（全 1）。

#### `Bartlett`（枚举值）

```cpp
Bartlett = 1
```

Bartlett（三角）窗。

#### `Hann`（枚举值）

```cpp
Hann = 2
```

Hann（升余弦）窗。

#### `Hamming`（枚举值）

```cpp
Hamming = 3
```

Hamming 窗。

#### `Blackman`（枚举值）

```cpp
Blackman = 4
```

Blackman 窗。

#### `BlackmanHarris`（枚举值）

```cpp
BlackmanHarris = 5
```

四项 Blackman-Harris 窗（旁瓣约 -92 dB）。

#### `FlatTop`（枚举值）

```cpp
FlatTop = 6
```

五项 Flat-Top 窗（幅度精度最好、主瓣最宽）。

#### `Kaiser`（枚举值）

```cpp
Kaiser = 7
```

Kaiser 窗（parameter 为 beta）。

#### `Gaussian`（枚举值）

```cpp
Gaussian = 8
```

高斯窗（parameter 为相对标准差）。

#### `Windows`（类型）

```cpp
class Windows final {
```

窗函数的构造与应用。

#### `Windows::Windows`（方法）

```cpp
Windows()
```

禁用实例化，全部是静态函数。

#### `Windows::BesselI0`（方法）

```cpp
static Float64 BesselI0(Float64 x) noexcept
```

零阶修正贝塞尔函数 I0（Kaiser 窗用，级数求和）。

- 参数 `x`：自变量（非负亦可，实现按 x 的平方展开）。
- 返回：I0(x)。
#### `Windows::FillTrigWindow`（方法）

```cpp
static void FillTrigWindow(WindowType type, SizeType length, Float64 phaseStep, Collections::List<Float64>& out)
```

三角窗递推填充：用旋转递推生成 cos(kθ)，再用切比雪夫多项式导出各阶谐波， 把每个样本 1~4 次 `std::cos` 调用降低为常数次乘加。

- 参数 `type`：窗类型（Hann / Hamming / Blackman / BlackmanHarris / FlatTop）。
- 参数 `length`：窗长度。
- 参数 `phaseStep`：相邻样本的相位增量（2π/(N-1) 或 2π/N）。
- 参数 `out`：长度已就绪的输出数组。
- 说明：旋转矩阵正交，舍入误差随样本数线性增长（N = 10^6 时约 1e-10 相对量级）， 对窗系数的用途远小于双精度有效位；索引 0 的 cos 恒为 1，端点值仍然精确。
#### `Windows::IsTrigWindow`（方法）

```cpp
static bool IsTrigWindow(WindowType type) noexcept
```

该窗类型是否可用三角递推填充（只有纯余弦组合的窗适用）。

- 参数 `type`：窗类型。
- 返回：适用时返回 true。
#### `Windows::Create`（方法）

```cpp
static Collections::List<Float64> Create( WindowType type, SizeType length, Float64 parameter = 0.0)
```

生成长度为 length 的对称窗。

- 参数 `type`：窗类型。
- 参数 `length`：采样点数。
- 参数 `parameter`：Kaiser 的 beta 或 Gaussian 的 sigma 比例。
- 返回：窗系数列表。
#### `Windows::ApplyInPlace`（方法）

```cpp
static void ApplyInPlace(Collections::List<Float64>& samples, WindowType type, Float64 parameter = 0.0)
```

对样本原地加窗。

- 参数 `samples`：样本序列，长度保持不变。
- 参数 `type`：窗类型。
- 参数 `parameter`：Kaiser 的 beta 或 Gaussian 的 sigma 比例。
#### `Windows::CoherentGain`（方法）

```cpp
static Float64 CoherentGain(const Collections::List<Float64>& window) noexcept
```

相干增益（窗系数均值）。

- 参数 `window`：窗系数。
- 返回：均值；空窗返回 0。
#### `Windows::Energy`（方法）

```cpp
static Float64 Energy(const Collections::List<Float64>& window) noexcept
```

噪声带宽对应的能量和（系数平方和）。

- 参数 `window`：窗系数。
- 返回：平方和；空窗返回 0。