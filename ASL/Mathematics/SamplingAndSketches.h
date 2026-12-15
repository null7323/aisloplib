#pragma once

// ============================================================================
//  ASL/Mathematics/SamplingAndSketches.h
//  采样与草图：CountSketch / ReservoirSampler / MonteCarlo / MatrixProfile
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  四种结构都以「用有界内存近似统计」为目标：Count-Sketch 估频率矩、蓄水池均匀采样、蒙特卡洛积分、矩阵轮廓。
//  共享确定性随机源与容量策略。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Cryptography/Random.h"

#include <algorithm>
#include <vector>
#include <cmath>
#include <cstddef>
#include <limits>

namespace ASL::Mathematics
{
    // ========================================================================
    //  //  ASL/Mathematics/CountSketch.h
    //  //  CountSketch：有符号计数草图，O(1) 更新/点查询，亚线性空间估计频率
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Mathematics/CountMinSketch.h 全为无符号计数，点查询恒高估（只能取各行最小值）；
    //  //  CountSketch 用哈希符号 (±1) 做有符号累加，点查询是各桶符号加权平均，
    //  //  无系统性强偏（无偏估计），在重击手识别、内积估计、流式矩估计里更常用。
    //  //  两者算法不同，本文件不替代 CountMinSketch。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * width 列、depth 行；哈希 h1(key)=key%width 定位列，h2(key)=1+((7·key+3)
    //  //    mod (width-1)) 决定符号（h2 偶为 +、奇为 -），第 i 行用 (h1+i·h2) mod width；
    //  //  * Update(key, delta) 在每行对应列加 ±delta；Estimate(key) 取各行符号加权值
    //  //    的中位数，抗离群；
    //  //  * 哈希是确定性的、无随机数——便于复现与对拍，代价是抗 adversarial 输入弱于
    //  //    随机哈希，需要强抗碰撞时可换哈希器。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  width>=2、depth>=1；Estimate 返回 Int64（有符号）；哈希冲突时结果为近似值，
    //  //  无碰撞时精确等于真实计数。
    // ========================================================================


    /// <summary>CountSketch：有符号频率估计草图。</summary>
    class CountSketch final
    {
    private:
        /// <summary>列数。</summary>
        SizeType width_ = 2;
        /// <summary>行数。</summary>
        SizeType depth_ = 1;
        /// <summary>计数表，按行优先。</summary>
        std::vector<Int64> table_;
        /// <summary>已累加的更新次数。</summary>
        UInt64 updates_ = 0;

        /// <summary>列哈希。</summary>
        /// <param name="key">键。</param>
        /// <returns>列下标。</returns>
        [[nodiscard]] SizeType Column(UInt64 key) const noexcept
        {
            return static_cast<SizeType>(key % width_);
        }

        /// <summary>第二个哈希，取值 [1, width-1]，同时决定符号与行偏移。</summary>
        /// <param name="key">键。</param>
        /// <returns>偶数为正号、奇数为负号。</returns>
        [[nodiscard]] UInt64 SecondHash(UInt64 key) const noexcept
        {
            return 1 + ((7 * key + 3) % (width_ - 1));
        }

        /// <summary>计算某键在某行的桶下标。</summary>
        /// <param name="key">键。</param>
        /// <param name="row">行号。</param>
        /// <param name="h2">第二哈希值。</param>
        /// <returns>列下标。</returns>
        [[nodiscard]] SizeType IndexAt(UInt64 key, SizeType row, UInt64 h2) const noexcept
        {
            const SizeType column = Column(key);
            const SizeType shift = static_cast<SizeType>((h2 * (static_cast<UInt64>(row) + 1)) % width_);
            return (column + shift) % width_;
        }

    public:
        /// <summary>构造草图。</summary>
        /// <param name="width">列数，至少 2。</param>
        /// <param name="depth">行数，至少 1。</param>
        CountSketch(SizeType width, SizeType depth)
            : width_(width < 2 ? 2 : width)
            , depth_(depth < 1 ? 1 : depth)
        {
            table_.assign(width_ * depth_, 0);
        }

        /// <summary>累加一次更新。</summary>
        /// <param name="key">键。</param>
        /// <param name="delta">增量（可负）。</param>
        void Update(UInt64 key, Int64 delta)
        {
            const UInt64 h2 = SecondHash(key);
            const bool positive = (h2 & 1ull) == 0;
            for (SizeType row = 0; row < depth_; ++row)
            {
                const SizeType index = IndexAt(key, row, h2);
                table_[row * width_ + index] += positive ? delta : -delta;
            }
            ++updates_;
        }

        /// <summary>估计键的频率（各行中位数）。</summary>
        /// <param name="key">键。</param>
        /// <returns>频率估计值。</returns>
        [[nodiscard]] Int64 Estimate(UInt64 key) const
        {
            const UInt64 h2 = SecondHash(key);
            const bool positive = (h2 & 1ull) == 0;
            std::vector<Int64> samples;
            samples.reserve(depth_);
            for (SizeType row = 0; row < depth_; ++row)
            {
                const SizeType index = IndexAt(key, row, h2);
                const Int64 signedValue = table_[row * width_ + index];
                samples.push_back(positive ? signedValue : -signedValue);
            }
            std::sort(samples.begin(), samples.end());
            return samples[samples.size() / 2];
        }

        /// <summary>更新次数。</summary>
        /// <returns>已执行的 Update 次数。</returns>
        [[nodiscard]] UInt64 UpdateCount() const noexcept
        {
            return updates_;
        }

        /// <summary>清空草图。</summary>
        void Clear()
        {
            std::fill(table_.begin(), table_.end(), 0);
            updates_ = 0;
        }
    };

    // ========================================================================
    //  ReservoirSampler
    // ========================================================================


    /// <summary>等概率蓄水池抽样器（Algorithm R，splitmix64 驱动的确定性随机数）。</summary>
    /// <typeparam name="T">元素类型，需可拷贝赋值。</typeparam>
    /// <remarks>
    /// 只保留 <c>capacity</c> 个样本，内存为 O(capacity)，可单遍处理任意长数据流。
    /// 除 <c>std::vector</c> 分配失败外，所有成员函数都不抛异常。
    /// </remarks>
    template <typename T>
    class UniformReservoirSampler final
    {
    private:
        /// <summary>默认种子，也用作 <c>seed == 0</c> 时的替代值（splitmix64 的黄金比例增量）。</summary>
        static constexpr UInt64 DefaultSeed = 0x9E3779B97F4A7C15ULL;

        /// <summary>当前样本，按槽位顺序保存。</summary>
        std::vector<T> sample_;
        /// <summary>样本容量，0 表示只计数不保留样本。</summary>
        SizeType capacity_ = 0;
        /// <summary>已喂入元素总数，含未被保留的。</summary>
        UInt64 seen_ = 0;
        /// <summary>splitmix64 内部状态。</summary>
        UInt64 state_ = DefaultSeed;

        /// <summary>推进 splitmix64 并返回 64 位输出（标准参考实现）。</summary>
        /// <param name="state">内部状态，调用后自增一个黄金比例增量。</param>
        /// <returns>混淆后的 64 位随机位。</returns>
        [[nodiscard]] static UInt64 NextBits(UInt64& state) noexcept
        {
            state += 0x9E3779B97F4A7C15ULL;
            UInt64 bits = state;
            bits = (bits ^ (bits >> 30)) * 0xBF58476D1CE4E5B9ULL;
            bits = (bits ^ (bits >> 27)) * 0x94D049BB133111EBULL;
            return bits ^ (bits >> 31);
        }

        /// <summary>推进内部状态并返回下一个 64 位随机位。</summary>
        /// <returns>随机位。</returns>
        [[nodiscard]] UInt64 NextBits() noexcept { return NextBits(state_); }

        /// <summary>无偏地生成 <c>[0, bound)</c> 内的整数（拒绝采样消除取模偏差）。</summary>
        /// <param name="bound">上界，必须非零。</param>
        /// <returns>均匀分布于 <c>[0, bound)</c> 的整数。</returns>
        [[nodiscard]] UInt64 NextBelow(UInt64 bound) noexcept
        {
            // (2^64 - bound) mod bound == 2^64 mod bound，即需要丢弃的最小前缀长度。
            const UInt64 threshold = (0ULL - bound) % bound;
            UInt64 bits = NextBits();
            while (bits < threshold) { bits = NextBits(); }
            return bits % bound;
        }

    public:
        /// <summary>按容量与种子构造。</summary>
        /// <param name="capacity">样本容量；为 0 时不保留样本，仅继续计数。</param>
        /// <param name="seed">随机种子；为 0 时替换为默认常量。</param>
        /// <exception cref="std::bad_alloc">容量过大导致预分配失败时抛出。</exception>
        explicit UniformReservoirSampler(SizeType capacity, UInt64 seed = DefaultSeed)
            : capacity_(capacity), state_(seed == 0 ? DefaultSeed : seed)
        {
            sample_.reserve(capacity_);
        }

        /// <summary>样本容量。</summary>
        /// <returns>构造时给定的容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>已喂入元素总数，包含被丢弃的元素。</summary>
        /// <returns>计数。</returns>
        [[nodiscard]] UInt64 Seen() const noexcept { return seen_; }

        /// <summary>当前样本数量。</summary>
        /// <returns>样本数量，不超过 <c>Capacity()</c>；容量为 0 时恒为 0。</returns>
        [[nodiscard]] SizeType SampleCount() const noexcept { return sample_.size(); }

        /// <summary>样本是否为空。</summary>
        /// <returns>样本为空时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return sample_.empty(); }

        /// <summary>流式喂入一个元素。</summary>
        /// <param name="value">元素。</param>
        /// <remarks>前 capacity 个直接入槽；其后按 capacity/n 的概率替换随机槽位。不抛异常。</remarks>
        void Add(const T& value)
        {
            ++seen_;
            if (capacity_ == 0) { return; }
            if (sample_.size() < capacity_)
            {
                sample_.push_back(value);
                return;
            }
            const UInt64 slot = NextBelow(seen_);
            if (slot < capacity_)
            {
                sample_[static_cast<SizeType>(slot)] = value;
            }
        }

        /// <summary>批量喂入元素，等价于按顺序逐个调用 <c>Add</c>。</summary>
        /// <param name="values">元素列表，允许为空。</param>
        void AddRange(const Collections::List<T>& values)
        {
            const SizeType count = values.Count();
            for (SizeType i = 0; i < count; ++i) { Add(values[i]); }
        }

        /// <summary>取当前样本的副本。</summary>
        /// <returns>按槽位顺序排列的样本；不保证原始输入顺序。</returns>
        [[nodiscard]] Collections::List<T> Sample() const
        {
            Collections::List<T> result;
            result.Reserve(sample_.size());
            for (const T& item : sample_) { result.Add(item); }
            return result;
        }

        /// <summary>清空样本与计数，可继续使用。</summary>
        /// <remarks>随机数状态保持不变，因此清空后继续喂入不会重放构造以来的旧随机序列。</remarks>
        void Clear() noexcept
        {
            sample_.clear();
            seen_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Mathematics/MonteCarlo.h
    //  //  蒙特卡洛方法：投点估计 π、均值法求定积分、样本均值的标准误
    //  //
    //  //  为什么提供本模块
    //  //  --------------------------------------------------------------------------
    //  //  Statistics.h / StreamingStatistics.h 处理的是「已经拿到手的样本」，本模块
    //  //  处理的是「如何用随机采样凭空产生估计量」——即 Numerical Recipes 第 3 版
    //  //  Ch.7《Random Numbers》里 Monte Carlo 一节的两类基本应用：
    //  //    1. 几何概率（投点法求 π）：把面积比转成伯努利试验的频率估计；
    //  //    2. 均值法积分：把 ∫f 转成 E[f(U)] 的样本均值乘区间宽度。
    //  //  两者都用大数定律 / 中心极限定理保证收敛，并用 σ/√n 给出误差量级。
    //  //
    //  //  随机源的选择
    //  //  --------------------------------------------------------------------------
    //  //  不自己写 std::mt19937 + uniform_real_distribution，而是复用库内的
    //  //  Cryptography::Random（底层 Xoshiro256**，SplitMix64 播种，周期 2^256、
    //  //  通过 BigCrush）。理由：与 Runtime::Random / Bootstrap 保持同一统计质量，
    //  //  且它的构造函数直接吃 UInt64 种子，避免 Int64 往返的窄化转换。
    //  //  Xoshiro 是非密码学 PRNG：这里只做数值模拟，不用于密钥 / nonce。
    //  //
    //  //  可复现性与线程安全（关键设计）
    //  //  --------------------------------------------------------------------------
    //  //  MonteCarlo 对外是 const 方法，因此不得持有可变 RNG 状态。本实现把种子
    //  //  存成不可变成员，每次调用在栈上重新构造引擎；不同方法用固定的「流编号」
    //  //  （stream id）异或种子来去相关。注意流编号是编译期常量，不是运行期递增的
    //  //  调用计数——后者会让「同参数两次调用」得到不同结果，破坏可复现性。
    //  //  由此同时得到：同 seed + 同参数 ⇒ 逐位相同的结果；无共享可变状态 ⇒ 线程安全。
    //  //
    //  //  边界约定
    //  //  --------------------------------------------------------------------------
    //  //  samples == 0 时估计无定义，返回 0 而不做 0/0；EstimateMean 空样本返回
    //  //  {0,0}，单样本的标准误（n-1 分母）无定义，返回 {mean,0}。
    // ========================================================================


    /// <summary>
    /// 蒙特卡洛估计器。
    /// 固定 seed 构造后可反复调用；所有方法无副作用、可复现、线程安全。
    /// </summary>
    class MonteCarlo final
    {
    private:
        /// <summary>构造时固定的种子；不可变，保证每次调用从同一起点播种。</summary>
        const UInt64 seedValue;

        /// <summary>投点法流的固定编号；与积分流异或不同常数以去相关。</summary>
        static constexpr UInt64 PiStream = 0x9E3779B97F4A7C15ull;

        /// <summary>均值积分流的固定编号。</summary>
        static constexpr UInt64 IntegrationStream = 0xBF58476D1CE4E5B9ull;

        /// <summary>
        /// 在栈上按「种子 ⊕ 流编号」构造一个新引擎。
        /// 为什么每次重建而不是缓存可变引擎：方法声明为 const，且要保证
        /// 同参数调用结果逐位一致、多线程并发互不干扰（无数据竞争）。
        /// </summary>
        /// <param name="stream">区分不同方法的固定流编号。</param>
        /// <returns>已播种的库内 PRNG。</returns>
        [[nodiscard]] Cryptography::Random CreateEngine(UInt64 stream) const noexcept
        {
            return Cryptography::Random(seedValue ^ stream);
        }

    public:
        /// <summary>用给定种子构造估计器。</summary>
        /// <param name="seed">随机种子；相同种子产生完全相同的采样序列。</param>
        explicit MonteCarlo(UInt64 seed) noexcept
            : seedValue(seed)
        {}

        /// <summary>
        /// 在 [-1,1]² 内均匀投点，用圆内频率估计 π。
        /// 为什么乘 4：单位圆面积 π 与正方形面积 4 之比为 π/4，
        /// 故 π ≈ 4·inside/total（Numerical Recipes Ch.7，几何概率示例）。
        /// 频率估计的标准误 ~ sqrt(p(1-p)/n)，n=1e6 时约 1.6e-3。
        /// </summary>
        /// <param name="samples">投点总数；0 时返回 0。</param>
        /// <returns>π 的估计值。</returns>
        [[nodiscard]] Float64 EstimatePi(UInt64 samples) const
        {
            if (samples == 0)
            {
                return 0.0;
            }

            Cryptography::Random engine = CreateEngine(PiStream);
            UInt64 inside = 0;
            for (UInt64 i = 0; i < samples; ++i)
            {
                // NextDouble() ∈ [0,1)，线性映射到 [-1,1)
                const Float64 x = 2.0 * engine.NextDouble() - 1.0;
                const Float64 y = 2.0 * engine.NextDouble() - 1.0;
                if (x * x + y * y <= 1.0)
                {
                    ++inside;
                }
            }

            return 4.0 * static_cast<Float64>(inside) / static_cast<Float64>(samples);
        }

        /// <summary>
        /// 均值法求定积分：∫[a,b] f(x)dx ≈ (b-a)/n · Σ f(x_i)，x_i 在 [a,b) 均匀。
        /// 为什么成立：令 U~U(a,b)，则 E[f(U)] = ∫f/(b-a)，样本均值依大数定律
        /// 收敛到它，乘区间宽度即得积分（Numerical Recipes Ch.7 Monte Carlo 积分）。
        /// 单次调用固定使用积分流，保证同参数结果一致。
        /// </summary>
        /// <param name="function">被积函数指针（不得为空）。</param>
        /// <param name="a">积分下界。</param>
        /// <param name="b">积分上界。</param>
        /// <param name="samples">采样点数；0 时返回 0。</param>
        /// <returns>定积分估计值。</returns>
        [[nodiscard]] Float64 Integrate(Float64 (*function)(Float64), Float64 a, Float64 b, UInt64 samples) const
        {
            if (samples == 0 || function == nullptr)
            {
                return 0.0;
            }

            Cryptography::Random engine = CreateEngine(IntegrationStream);
            const Float64 width = b - a;
            Float64 sum = 0.0;
            for (UInt64 i = 0; i < samples; ++i)
            {
                sum += function(a + width * engine.NextDouble());
            }

            return (width / static_cast<Float64>(samples)) * sum;
        }

        /// <summary>样本均值估计及其标准误。</summary>
        struct Estimate final
        {
            /// <summary>算术平均。</summary>
            Float64 Mean;
            /// <summary>标准误 σ/√n。</summary>
            Float64 StdError;
        };

        /// <summary>
        /// 计算样本均值与标准误。
        /// 为什么用两遍法（先求均值再求离差平方和）而不是递推：本模块处理的是
        /// 现成的 Float64 样本，两遍法数值上更稳定，且与文档公式逐项对齐。
        /// 标准误 = sqrt(Σ(x-mean)²/(n-1)) / sqrt(n)：σ 用样本标准差（n-1 分母，
        /// 无偏方差），再除以 √n 得到均值估计的标准误（Numerical Recipes Ch.7）。
        /// </summary>
        /// <param name="samples">样本集合；空集合返回 {0,0}。</param>
        /// <returns>均值与标准误。</returns>
        [[nodiscard]] Estimate EstimateMean(const Collections::List<Float64>& samples) const
        {
            const SizeType count = samples.Count();
            if (count == 0)
            {
                return Estimate{0.0, 0.0};
            }

            Float64 sum = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                sum += samples[i];
            }
            const Float64 mean = sum / static_cast<Float64>(count);

            if (count == 1)
            {
                // n-1 == 0，样本方差无定义；无误差估计可给。
                return Estimate{mean, 0.0};
            }

            Float64 squaredDeviations = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 deviation = samples[i] - mean;
                squaredDeviations += deviation * deviation;
            }

            const Float64 variance = squaredDeviations / static_cast<Float64>(count - 1);
            const Float64 stdError = std::sqrt(variance) / std::sqrt(static_cast<Float64>(count));
            return Estimate{mean, stdError};
        }
    };

    // ========================================================================
    //  //  ASL/Mathematics/MatrixProfile.h
    //  //  时间序列矩阵剖面：每个子序列最近的 z-normalized 邻居
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  矩阵剖面（Matrix Profile）是模体发现/异常检测的基础：对长度 m 的每个
    //  //  滑窗，求它与「非平凡邻居」的最小 z-normalized 欧氏距离。模体对应两个
    //  //  距离接近 0 的窗口，异常（discord）对应距离最大的窗口。
    //  //  本模块用 O(W²) 的两两比较（W = n−m+1），内层用点积公式
    //  //      d² = 2m − 2m·(Σab − m·μa·μb)/(σa·σb)
    //  //  避免逐元素归一化；实现简单、结果与逐元素定义一致。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 窗口长度必须 ≥2 且 ≤ n−1；否则返回空结果；
    //  //  * 排除区默认 m/4（至少 1），避免把自身或高度重叠的窗口当成邻居；
    //  //  * 某窗口没有可用邻居时 Profile 为 +∞、Index 为无效值；
    //  //  * 常量窗口（σ≈0）改用普通欧氏距离，避免除零；
    //  //  * 输入含非有限值返回空结果。
    //  //
    //  //  复杂度
    //  //  --------------------------------------------------------------------------
    //  //  O(W²·m) 时间、O(W) 空间；W 较大时请改用 STOMP/SCAMP 的增量点积版本。
    // ========================================================================


    /// <summary>矩阵剖面结果。</summary>
    struct MatrixProfileResult final
    {
        /// <summary>每个窗口到最近邻居的 z-normalized 距离。</summary>
        std::vector<Float64> Profile;
        /// <summary>最近邻居窗口下标（无邻居时为无效值）。</summary>
        std::vector<SizeType> Index;
        /// <summary>窗口长度。</summary>
        SizeType Window = 0;
    };

    /// <summary>矩阵剖面计算。</summary>
    class MatrixProfile final
    {
    public:
        /// <summary>构造 <c>MatrixProfile</c>：按参数初始化实例。</summary>
        MatrixProfile() = delete;

        /// <summary>计算矩阵剖面；参数非法返回空结果。</summary>
        [[nodiscard]] static MatrixProfileResult Compute(
            const std::vector<Float64>& series, SizeType window,
            SizeType exclusionZone = 0)
        {
            MatrixProfileResult result;
            const SizeType length = series.size();
            if (window < 2 || window >= length || length < window + 1)
            {
                return result;
            }
            for (const Float64 value : series)
            {
                if (!std::isfinite(value))
                {
                    return result;
                }
            }
            const SizeType windows = length - window + 1;
            SizeType exclusion = (exclusionZone == 0) ? window / 4
                                                      : exclusionZone;
            if (exclusion == 0)
            {
                exclusion = 1;
            }
            std::vector<Float64> means(windows, 0.0);
            std::vector<Float64> deviations(windows, 0.0);
            for (SizeType start = 0; start < windows; ++start)
            {
                Float64 sum = 0.0;
                for (SizeType offset = 0; offset < window; ++offset)
                {
                    sum += series[start + offset];
                }
                const Float64 mean = sum / static_cast<Float64>(window);
                Float64 variance = 0.0;
                for (SizeType offset = 0; offset < window; ++offset)
                {
                    const Float64 delta = series[start + offset] - mean;
                    variance += delta * delta;
                }
                means[start] = mean;
                deviations[start] = std::sqrt(variance);
            }
            result.Window = window;
            result.Profile.assign(
                windows, std::numeric_limits<Float64>::infinity());
            result.Index.assign(windows, static_cast<SizeType>(-1));
            for (SizeType left = 0; left < windows; ++left)
            {
                for (SizeType right = left + 1; right < windows; ++right)
                {
                    if (right - left <= exclusion)
                    {
                        continue;
                    }
                    const Float64 distance = Distance(
                        series, window, left, right, means[left], means[right],
                        deviations[left], deviations[right]);
                    if (distance < result.Profile[left])
                    {
                        result.Profile[left] = distance;
                        result.Index[left] = right;
                    }
                    if (distance < result.Profile[right])
                    {
                        result.Profile[right] = distance;
                        result.Index[right] = left;
                    }
                }
            }
            return result;
        }

    private:
        /// <summary>两个窗口的 z-normalized 距离。</summary>
        [[nodiscard]] static Float64 Distance(
            const std::vector<Float64>& series, SizeType window,
            SizeType left, SizeType right, Float64 leftMean, Float64 rightMean,
            Float64 leftDeviation, Float64 rightDeviation) noexcept
        {
            const Float64 epsilon = 1e-12;
            if (leftDeviation < epsilon || rightDeviation < epsilon)
            {
                Float64 sum = 0.0;
                for (SizeType offset = 0; offset < window; ++offset)
                {
                    const Float64 delta =
                        series[left + offset] - series[right + offset];
                    sum += delta * delta;
                }
                return std::sqrt(sum);
            }
            Float64 dot = 0.0;
            for (SizeType offset = 0; offset < window; ++offset)
            {
                dot += series[left + offset] * series[right + offset];
            }
            const Float64 covariance =
                dot - static_cast<Float64>(window) * leftMean * rightMean;
            Float64 squared = 2.0 * static_cast<Float64>(window)
                              - 2.0 * static_cast<Float64>(window) * covariance
                                    / (leftDeviation * rightDeviation);
            if (squared < 0.0)
            {
                squared = 0.0;
            }
            return std::sqrt(squared);
        }
    };

}  // namespace ASL::Mathematics
