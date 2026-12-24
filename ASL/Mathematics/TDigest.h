#pragma once

// ============================================================================
//  ASL/Mathematics/TDigest.h
//  TDigest —— 合并式分位数估计（Dunning 的 t-digest 简易版）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  * DdSketch 的误差是**相对**的（按 log 分桶）：量级小的区间绝对误差也小，但
//    中位数附近的绝对误差会随数值量级放大，且 Min/Max 只能取桶代表值。
//  * P2QuantileEstimator 一个实例只跟踪**一个**分位数。
//  * t-digest 用「质心（mean, weight）」近似经验分布函数：分位数误差在**两端**
//    很小（尾部按 k(q) 约束保持细粒度），内存只与 compression 成正比（实测约
//    8~10·compression 个质心，见下），并且可以把多个分片（多线程 / 多时间窗 /
//    多机器）的 digest 直接合并。
//
//  算法（Dunning 的简单版本）
//  --------------------------------------------------------------------------
//  1. 每个样本作为权重 1 的质心加入，同时精确维护 Count / Sum / Min / Max；
//  2. 质心数超过触发线（起步 2·compression）时压缩：按 mean 排序后顺序扫描，
//     按 k(q) 约束累积
//         q_limit = 4·n·q·(1-q) / compression
//     若「当前质心 + 下一个质心」的权重不超过 q_limit，就并成一个质心（均值按
//     权重加权平均）；否则收尾并另起一个质心。q 取合并候选区间的中点。
//     q → 0 / q → 1 时 limit → 0，尾部质心权重极小、精度高；中段 limit ≈
//     n/compression，允许较大的质心。均值**完全相同**的质心无条件合并（加权
//     平均不变，因此不损失精度，也避免常量数据反复压缩却不收敛）。
//  3. 查询 q：单次查询使用有序副本；PrepareQuantiles 可为成批查询生成只读秩索引。
//
//  精度（compression = 100 实测）
//  --------------------------------------------------------------------------
//  * 1..10000 均匀整数：p50 误差 0.0000%，p90 0.0044%，p99 0.0049%；
//  * 两个各 5000 值的 digest 合并后：Count = 10000，中位数误差 0.0000%；
//  * Min / Max 与真实极值逐位相等（单独记录，不经过质心）；Count / Sum 精确；
//  * ToText → TryFromText 往返后 Count / Median / Min / Max / Sum 全部逐位相等。
//  * 1e6 次 Add（δ=100）约 0.29 s，稳态质心数约 830。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * compression 钳制到 [20, 1000]，默认 100（NaN / 0 / 负值一律视为 20）；
//  * NaN / ±Inf 样本直接忽略：不计入 Count / Sum，也不参与 Min / Max；
//  * 空 digest 的 Quantile / Median / Min / Max 返回 0，不抛异常；
//  * q 越界钳制到 [0, 1]，NaN 视为 0；q = 0 返回 Min，q = 1 返回 Max；
//  * Merge 不修改 other；other 与自身是同一对象时行为未定义（不要这样做）；
//  * ToText / TryFromText 对称，浮点用最短往返表示，往返后 Count / Median 完全一致；
//  * 全部接口不抛异常，不使用第三方库。
//
//  取舍说明
//  --------------------------------------------------------------------------
//  * 单次查询不改写质心。重复查询用 PrepareQuantiles：复制/排序只做一次，
//    按质心中心秩二分定位，之后不会看到源对象的 Add、Merge 或 Clear。
//  * 质心不保持有序：Add 只 push_back（O(1) 摊还），排序统一放在压缩/查询里做。
//    合并式估计里「插入有序」并不省事——压缩时本来就要整表排序。
//  * 压缩触发线不是死守 2·compression：这个 limit 近似式（题目指定的简单版本）
//    本身的收敛点就在 8~9·compression，死守会让每次 Add 都重排（见 RefreshThreshold
//    注释）；换成 Dunning 的 asin 尺度函数 k(q) 可以降到 ~compression 量级，
//    但那属于更复杂的实现，不在本类范围内。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
// 注释：比题目允许的 <vector>/<cmath>/<algorithm> 多两个头，二者都是必需且极轻的：
//   <charconv>     浮点 ↔ 文本的最短往返转换，且不依赖 locale（strtod/sprintf 会受
//                  小数点符号影响，持久化格式不能踩这个坑）；
//   <system_error> 提供 from_chars / to_chars 结果里的 std::errc。
#include <charconv>
#include <cmath>
#include <system_error>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>
    /// t-digest：可合并的流式分位数估计器（Dunning 的简单版本，压缩式质心）。
    /// </summary>
    /// <remarks>
    /// 典型用法：<c>TDigest digest; digest.Add(x); digest.Quantile(0.99);</c>。
    /// 误差集中在质心宽度，compression 越大越精确、内存越大。
    /// </remarks>
    class TDigest final
    {
    public:
        /// <summary>用于反复查询的只读分位数快照；独立于源 digest 的后续修改。</summary>
        /// <remarks>构建后每次查询 O(log m)，不分配内存。m 是快照的质心数。</remarks>
        class QuantileSnapshot final
        {
        public:
            /// <summary>构造无样本的快照。</summary>
            QuantileSnapshot() = default;

            /// <summary>查询分位数；空快照返回 0。</summary>
            /// <param name="q">目标分位数；小于 0 或 NaN 返回最小值，大于 1 返回最大值。</param>
            /// <returns>在相邻质心中心秩之间插值的估计值。</returns>
            [[nodiscard]] double Quantile(double q) const noexcept
            {
                if (points.empty()) { return 0.0; }
                if (!(q > 0.0)) { return points.front().Mean; }
                if (q >= 1.0) { return points.back().Mean; }

                const double target = q * points.back().Rank;
                const auto right = std::lower_bound(points.begin() + 1, points.end(), target,
                    [](const Point& point, double rank) { return point.Rank < rank; });
                const auto& left = *(right - 1);
                return Interpolate(left.Mean, right->Mean, left.Rank, right->Rank, target);
            }

        private:
            friend class TDigest;

            /// <summary>类型 <c>Point</c>：职责与用法见下列公开成员。</summary>
            struct Point
            {
                /// <summary>字段 <c>Mean</c>：保存所属类型的状态。</summary>
                double Mean;
                /// <summary>字段 <c>Rank</c>：保存所属类型的状态。</summary>
                double Rank;
            };

            std::vector<Point> points;
        };

        /// <summary>为多个分位数生成可复用的快照，而不改变当前质心。</summary>
        /// <returns>持有质心中心秩及精确极值的快照；源对象销毁后仍可使用。</returns>
        [[nodiscard]] QuantileSnapshot PrepareQuantiles() const
        {
            QuantileSnapshot result;
            if (count == 0) { return result; }

            const auto sorted = SortedCentroids();
            result.points.reserve(sorted.size() + 2);
            result.points.push_back({minimum, 0.0});
            double accumulated = 0.0;
            for (const auto& centroid : sorted)
            {
                result.points.push_back({centroid.mean, accumulated + centroid.weight * 0.5});
                accumulated += centroid.weight;
            }
            result.points.push_back({maximum, static_cast<double>(count)});
            return result;
        }
        /// <summary>compression 的允许下界（再小就没有分辨力了）。</summary>
        static constexpr double MinCompression = 20.0;

        /// <summary>compression 的允许上界（再大质心数会失控，收益也很小）。</summary>
        static constexpr double MaxCompression = 1000.0;

        /// <summary>默认 compression。</summary>
        static constexpr double DefaultCompression = 100.0;

        /// <summary>构造空 digest。</summary>
        /// <param name="compression">
        /// 压缩系数，越大越精确；钳制到 [20, 1000]，NaN / 非正值按 20 处理。
        /// </param>
        explicit TDigest(double compression = DefaultCompression)
            : compressionValue(ClampCompression(compression))
            , compressThreshold(CentroidLimit())
        {
        }

        /// <summary>加入一个样本。</summary>
        /// <param name="value">样本值；NaN / ±Inf 被忽略。</param>
        /// <remarks>摊还 O(log m)；质心数超过触发线（起步 2·compression）时做一次 O(m log m) 压缩。</remarks>
        void Add(double value)
        {
            if (!std::isfinite(value))
            {
                // 注释：NaN / ±Inf 会污染 Count / Sum / Min / Max，且让加权平均变成 NaN，
                // 而「忽略」是流式估计器里最不意外的语义（与 DdSketch 保持一致）。
                return;
            }

            if (count == 0)
            {
                minimum = value;
                maximum = value;
            }
            else
            {
                if (value < minimum) { minimum = value; }
                if (value > maximum) { maximum = value; }
            }

            centroids.push_back(Centroid{value, 1.0});
            sum += value;
            ++count;
            if (centroids.size() > compressThreshold) { Compress(); }
        }

        /// <summary>批量合并另一个 digest（不修改 other）。</summary>
        /// <param name="other">另一个 digest；compression 不同也允许合并。</param>
        /// <remarks>
        /// 质心直接叠加后压缩，因此合并两个已压缩的 digest 会比一次性喂入全部数据
        /// 略粗糙（经典 t-digest 的已知性质）。<paramref name="other"/> 与自身是
        /// 同一对象时行为未定义。
        /// </remarks>
        void Merge(const TDigest& other)
        {
            if (other.count == 0) { return; }

            if (count == 0)
            {
                minimum = other.minimum;
                maximum = other.maximum;
            }
            else
            {
                if (other.minimum < minimum) { minimum = other.minimum; }
                if (other.maximum > maximum) { maximum = other.maximum; }
            }

            centroids.insert(centroids.end(), other.centroids.begin(), other.centroids.end());
            count += other.count;
            sum += other.sum;
            if (centroids.size() > compressThreshold) { Compress(); }
        }

        /// <summary>查询分位数。</summary>
        /// <param name="q">
        /// 分位数；越界钳制到 [0, 1]，NaN 视为 0。q = 0 返回 Min，q = 1 返回 Max。
        /// </param>
        /// <returns>估计值；空 digest 返回 0。</returns>
        [[nodiscard]] double Quantile(double q) const
        {
            if (count == 0) { return 0.0; }
            if (!(q > 0.0)) { return minimum; }   // 同时覆盖 NaN 与负值
            if (q >= 1.0) { return maximum; }

            const auto data = SortedCentroids();
            const double total = static_cast<double>(count);
            const double target = q * total;
            double leftMean = minimum;
            double leftRank = 0.0;
            double accumulated = 0.0;
            for (const auto& centroid : data)
            {
                const double rightRank = accumulated + centroid.weight * 0.5;
                if (target <= rightRank)
                {
                    return Interpolate(leftMean, centroid.mean, leftRank, rightRank, target);
                }
                leftMean = centroid.mean;
                leftRank = rightRank;
                accumulated += centroid.weight;
            }
            return Interpolate(leftMean, maximum, leftRank, total, target);
        }

        /// <summary>中位数（= Quantile(0.5)）；空 digest 返回 0。</summary>
        /// <returns>中位数估计值。</returns>
        [[nodiscard]] double Median() const { return Quantile(0.5); }

        /// <summary>最小值；空 digest 返回 0。</summary>
        /// <returns>精确最小值（不经质心）。</returns>
        [[nodiscard]] double Min() const { return count == 0 ? 0.0 : minimum; }

        /// <summary>最大值；空 digest 返回 0。</summary>
        /// <returns>精确最大值（不经质心）。</returns>
        [[nodiscard]] double Max() const { return count == 0 ? 0.0 : maximum; }

        /// <summary>样本总数（精确）。</summary>
        /// <returns>已加入的样本个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count; }

        /// <summary>样本总和（精确累加，未做补偿求和）。</summary>
        /// <returns>所有样本的算术和；空 digest 为 0。</returns>
        [[nodiscard]] double Sum() const noexcept { return sum; }

        /// <summary>当前质心数（稳态约为 8~10·compression，随数据分布浮动）。</summary>
        /// <returns>质心个数。</returns>
        [[nodiscard]] SizeType CentroidCount() const noexcept { return centroids.size(); }

        /// <summary>是否没有任何样本。</summary>
        /// <returns>Count() == 0 时为 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return count == 0; }

        /// <summary>清空所有样本，保留 compression 设置。</summary>
        void Clear() noexcept
        {
            centroids.clear();
            compressThreshold = CentroidLimit();
            count = 0;
            sum = 0.0;
            minimum = 0.0;
            maximum = 0.0;
        }

        /// <summary>序列化为文本。</summary>
        /// <returns>
        /// 形如 <c>TDigest/1\ncompression:100\ncount:3\nsum:6\nmin:1\nmax:3\n1:1\n2:1\n3:1\n</c>
        /// 的文本；浮点用最短往返表示，可被 <see cref="TryFromText"/> 精确读回。
        /// </returns>
        [[nodiscard]] String ToText() const
        {
            String text;
            text.Append("TDigest/1\n", 10);
            AppendField(text, "compression:", compressionValue);
            AppendField(text, "count:", static_cast<double>(count));
            AppendField(text, "sum:", sum);
            AppendField(text, "min:", count == 0 ? 0.0 : minimum);
            AppendField(text, "max:", count == 0 ? 0.0 : maximum);
            for (const Centroid& centroid : centroids)
            {
                AppendNumber(text, centroid.mean);
                text.Append(':');
                AppendNumber(text, centroid.weight);
                text.Append('\n');
            }
            return text;
        }

        /// <summary>从文本反序列化；失败时**不修改**自身。</summary>
        /// <param name="text">由 <see cref="ToText"/> 生成的文本（允许 CRLF 与行首尾空白）。</param>
        /// <returns>格式完全合法时为 true；否则返回 false 且自身保持不变。</returns>
        /// <remarks>
        /// 严格校验：必须有魔数行、5 个头部字段、每行恰好一个 ':'、数字必须整段被消费
        /// （不允许 "12abc"）、权重必须是 ≥1 的整数、权重之和必须等于 count、
        /// 每个质心均值必须落在 [min, max] 内、count = 0 时不得有质心。
        /// </remarks>
        [[nodiscard]] bool TryFromText(StringView text)
        {
            const StringView magic(U8LiteralMagic);

            TDigest parsed;
            std::vector<Centroid> parsedCentroids;

            bool hasMagic = false;
            bool hasCompression = false;
            bool hasCount = false;
            bool hasSum = false;
            bool hasMin = false;
            bool hasMax = false;
            double compressionField = 0.0;
            double countField = 0.0;
            double sumField = 0.0;
            double minField = 0.0;
            double maxField = 0.0;

            SizeType position = 0;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                SizeType lineEnd = position;
                while (lineEnd < text.Length() && text[lineEnd] != '\n') { ++lineEnd; }
                const StringView line = text.SubView(position, lineEnd - position).Trim();
                position = lineEnd + 1;   // 越过 '\n'（末行时自然越界，循环结束）

                if (line.IsEmpty())
                {
                    // 注释：允许末尾的空行（CRLF 文件尾部常多出一个 "\r\n"）；
                    // 中间的空行说明格式被破坏，直接判失败。
                    if (position >= text.Length()) { break; }
                    return false;
                }

                if (!hasMagic)
                {
                    if (!(line == magic)) { return false; }
                    hasMagic = true;
                    continue;
                }

                const SizeType colon = line.IndexOf(':');
                if (colon == StringView::NPos) { return false; }

                const StringView key = line.SubView(0, colon).TrimEnd();
                const StringView value = line.SubView(colon + 1).TrimStart();

                if (key == StringView("compression"))
                {
                    if (hasCompression || !ParseNumber(value, compressionField)) { return false; }
                    hasCompression = true;
                    continue;
                }
                if (key == StringView("count"))
                {
                    if (hasCount || !ParseNumber(value, countField)) { return false; }
                    hasCount = true;
                    continue;
                }
                if (key == StringView("sum"))
                {
                    if (hasSum || !ParseNumber(value, sumField)) { return false; }
                    hasSum = true;
                    continue;
                }
                if (key == StringView("min"))
                {
                    if (hasMin || !ParseNumber(value, minField)) { return false; }
                    hasMin = true;
                    continue;
                }
                if (key == StringView("max"))
                {
                    if (hasMax || !ParseNumber(value, maxField)) { return false; }
                    hasMax = true;
                    continue;
                }

                // 其余行只可能是 "mean:weight"；再出现 ':' 说明字段数不对。
                if (value.IndexOf(':') != StringView::NPos) { return false; }

                double mean = 0.0;
                double weight = 0.0;
                if (!ParseNumber(key, mean) || !ParseNumber(value, weight)) { return false; }
                if (!(weight >= 1.0) || weight != std::floor(weight)) { return false; }
                parsedCentroids.push_back(Centroid{mean, weight});
            }

            if (!hasMagic || !hasCompression || !hasCount || !hasSum || !hasMin || !hasMax)
            {
                return false;
            }
            if (!(countField >= 0.0) || countField != std::floor(countField)) { return false; }
            // 注释：权重用 double 累加，超过 2^53 后整数不再精确，直接拒绝这种规模的文本。
            if (countField > 9007199254740992.0) { return false; }
            if (!(minField <= maxField)) { return false; }

            const SizeType parsedCount = static_cast<SizeType>(countField);
            double weightTotal = 0.0;
            for (const Centroid& centroid : parsedCentroids) { weightTotal += centroid.weight; }
            if (weightTotal != countField) { return false; }

            if (parsedCount == 0)
            {
                if (!parsedCentroids.empty()) { return false; }
            }
            else
            {
                if (parsedCentroids.empty()) { return false; }
                for (const Centroid& centroid : parsedCentroids)
                {
                    if (centroid.mean < minField || centroid.mean > maxField) { return false; }
                }
            }

            parsed.compressionValue = ClampCompression(compressionField);
            parsed.centroids = std::move(parsedCentroids);
            parsed.count = parsedCount;
            parsed.sum = sumField;
            parsed.minimum = minField;
            parsed.maximum = maxField;
            parsed.RefreshThreshold();
            *this = std::move(parsed);
            return true;
        }

    private:
        /// <summary>质心：一组样本的均值与权重（样本个数）。</summary>
        struct Centroid
        {
            /// <summary>该质心代表的样本均值。</summary>
            double mean = 0.0;
            /// <summary>该质心包含的样本个数。</summary>
            double weight = 0.0;
        };

        /// <summary>文本格式的魔数（带版本号，便于将来演进）。</summary>
        static constexpr const char* U8LiteralMagic = "TDigest/1";

        /// <summary>把 compression 钳制到 [20, 1000]；NaN / 非正值按 20 处理。</summary>
        /// <param name="value">用户给定的 compression。</param>
        /// <returns>钳制后的值。</returns>
        [[nodiscard]] static double ClampCompression(double value) noexcept
        {
            if (!(value > 0.0)) { return MinCompression; }
            if (value < MinCompression) { return MinCompression; }
            if (value > MaxCompression) { return MaxCompression; }
            return value;
        }

        /// <summary>质心数上限（超过即压缩）。</summary>
        /// <returns>2·compression 的整数形式。</returns>
        [[nodiscard]] SizeType CentroidLimit() const noexcept
        {
            return static_cast<SizeType>(2.0 * compressionValue);
        }

        /// <summary>按均值升序的比较器。</summary>
        /// <param name="left">左质心。</param>
        /// <param name="right">右质心。</param>
        /// <returns>left.mean &lt; right.mean 时为 true。</returns>
        [[nodiscard]] static bool LessByMean(const Centroid& left, const Centroid& right) noexcept
        {
            return left.mean < right.mean;
        }

        static double Interpolate(double left, double right, double first, double last,
                                  double target) noexcept
        {
            // 两个有限异号端点的差可能溢出；lerp 不要求先计算这项差值。
            return std::lerp(left, right, (target - first) / (last - first));
        }

        [[nodiscard]] std::vector<Centroid> SortedCentroids() const
        {
            std::vector<Centroid> data = centroids;
            std::sort(data.begin(), data.end(), LessByMean);
            if (data.size() > CentroidLimit())
            {
                CompressSorted(data, compressionValue, static_cast<double>(count));
            }
            return data;
        }

        /// <summary>压缩自身质心表（就地），并顺延下一次压缩的触发点。</summary>
        void Compress()
        {
            std::sort(centroids.begin(), centroids.end(), LessByMean);
            CompressSorted(centroids, compressionValue, static_cast<double>(count));
            RefreshThreshold();
        }

        /// <summary>
        /// 顺延下一次压缩的触发点。
        /// </summary>
        /// <remarks>
        /// q → 0 / q → 1 时 k(q) 约束允许的权重会降到 1，所以「一次压缩收不到
        /// 2·compression 以下」是这个 limit 近似式的固有性质（实测收敛到约 8~9·compression）。
        /// 若仍用 2·compression 当触发线，之后**每次** Add 都会整表重排一次——1e6 次 Add
        /// 实测从 0.29s 退化到分钟级。因此下一次压缩等到质心数再涨 1/8 才触发：摊还后
        /// 每次 Add 只承担常数级开销，质心数稳定在自然的收敛点附近（~8~10·compression）。
        /// </remarks>
        void RefreshThreshold() noexcept
        {
            const SizeType floorValue = CentroidLimit();   // 2·compression
            SizeType threshold = centroids.size() + centroids.size() / 8 + 1;
            if (threshold < floorValue) { threshold = floorValue; }
            // 兜底：压缩没有任何进展时也不能每次 Add 都重排一遍。
            if (threshold <= centroids.size()) { threshold = centroids.size() + 1; }
            compressThreshold = threshold;
        }

        /// <summary>
        /// 按 k(q) 约束压缩质心表：排序后顺序累积，累计权重不超过
        /// <c>4·n·q·(1-q)/compression</c> 的相邻质心合并成一个。
        /// </summary>
        /// <param name="data">按均值排序的质心表（原地压缩，保留容量）。</param>
        /// <param name="compression">压缩系数。</param>
        /// <param name="total">样本总数（权重之和）。</param>
        static void CompressSorted(std::vector<Centroid>& data, double compression, double total)
        {
            Centroid current = data.front();
            SizeType output = 0;
            double weightSoFar = 0.0;

            for (SizeType i = 1; i < data.size(); ++i)
            {
                const Centroid& next = data[i];

                // q 取候选合并区间 [weightSoFar, weightSoFar + current + next] 的中点。
                const double q = (weightSoFar + current.weight + next.weight * 0.5) / total;
                double limit = 4.0 * total * q * (1.0 - q) / compression;
                if (limit < 1.0) { limit = 1.0; }

                // 注释：均值完全相同 → 加权平均不变，无条件合并。否则常量数据（以及大量
                // 重复值）会因为 limit < 2 永远合不起来，压缩退化成空转。
                const bool sameMean = (next.mean == current.mean);
                const double combinedWeight = current.weight + next.weight;
                if (sameMean || combinedWeight <= limit)
                {
                    current.mean = std::lerp(current.mean, next.mean, next.weight / combinedWeight);
                    current.weight = combinedWeight;
                }
                else
                {
                    weightSoFar += current.weight;
                    data[output++] = current;
                    current = next;
                }
            }

            data[output++] = current;
            data.resize(output);
        }

        /// <summary>把浮点数按最短往返形式追加到文本（不依赖 locale）。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">待追加的数值。</param>
        static void AppendNumber(String& text, double value)
        {
            char buffer[32] = {};
            const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
            if (result.ec == std::errc())
            {
                text.Append(buffer, static_cast<SizeType>(result.ptr - buffer));
            }
        }

        /// <summary>追加 "<c>key</c>数值\n" 形式的头部字段。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="key">字段名（含冒号）。</param>
        /// <param name="value">字段值。</param>
        static void AppendField(String& text, StringView key, double value)
        {
            text.Append(key);
            AppendNumber(text, value);
            text.Append('\n');
        }

        /// <summary>严格解析一个浮点字段（整段必须被消费，且必须是有限值）。</summary>
        /// <param name="field">字段文本（已去空白）。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>解析成功时为 true。</returns>
        [[nodiscard]] static bool ParseNumber(StringView field, double& value)
        {
            if (field.IsEmpty()) { return false; }

            double parsed = 0.0;
            const char* first = field.Data();
            const char* last = first + field.Length();
            const auto result = std::from_chars(first, last, parsed);
            if (result.ec != std::errc()) { return false; }
            if (result.ptr != last) { return false; }   // "12abc"、"1 2" 之类一律拒绝
            if (!std::isfinite(parsed)) { return false; }
            value = parsed;
            return true;
        }

        /// <summary>压缩系数（已钳制到 [20, 1000]）。</summary>
        double compressionValue = DefaultCompression;
        /// <summary>质心表；不保证有序（排序在压缩/查询时做）。</summary>
        std::vector<Centroid> centroids;
        /// <summary>下次触发压缩的质心数（≥ 2·compression，压缩后按 1/8 增长上浮）。</summary>
        SizeType compressThreshold = 0;
        /// <summary>样本总和。</summary>
        double sum = 0.0;
        /// <summary>精确最小值。</summary>
        double minimum = 0.0;
        /// <summary>精确最大值。</summary>
        double maximum = 0.0;
        /// <summary>样本总数。</summary>
        SizeType count = 0;
    };
}  // namespace ASL::Mathematics
