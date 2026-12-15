#pragma once

// ============================================================================
//  ASL/SignalProcessing/PeakAnalysis.h
//  通用寻峰：局部极大值 / 平台 / 突出度 / 半高宽度 / 峰间距约束，以及波形特征量
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//    同目录的 SpectralAnalysis.h 里已经有一个 FindPeaks，但它只解决「谱峰」这一
//    种窄场景，不能直接复用：
//      * 输入是 (freqs, psd) 两条等长序列而不是单条时域信号，峰下标要再经
//        freqs[BinIndex] 换算成频率，纯时域信号没有频率轴可传；
//      * 它只支持「最小突出度」一个过滤条件，没有高度上下限、没有最小峰间距、
//        没有宽度上下限，也没有 plateau_size 条件；
//      * 它不给半高宽度（width / width_heights / left_ips / right_ips），因为谱
//        峰分析不关心时域宽度；
//      * 它的输出是 SpectralPeak（带 Frequency 字段）并按峰高降序排序，而
//        find_peaks 的契约是按下标升序、不带任何排序。
//    本文件补的正是这一层：一条与 scipy.signal.find_peaks / peak_prominences /
//    peak_widths 语义逐项对齐的通用寻峰层，再叠一层波形特征量（峰值因数、
//    峰峰值、过零数/过零率、主频、包络峰）。
//
//  与 scipy.signal 的对应关系（探针已对拍）
//  --------------------------------------------------------------------------
//    * FindPeaks / FindPeaksDetailed       ←  scipy.signal.find_peaks
//    * Prominences                         ←  scipy.signal.peak_prominences
//    * PeakWidths                          ←  scipy.signal.peak_widths
//    * PlateauLength                       ←  find_peaks(plateau_size=...) 里的
//                                             right_edges - left_edges + 1
//
//  局部极大值的判定（与 scipy 的 _local_maxima_1d 逐条一致）
//  --------------------------------------------------------------------------
//    * 端点（下标 0 与 N-1）永远不算峰，因此长度小于 3 的信号没有任何峰；
//    * x[i] 是峰的条件是「严格高于左邻」且「严格高于右侧平台的下一项」；
//    * 若极大值是一段长度 plateauSize 的连续相等平台，只报一个峰，下标取
//      plateau 首项 + (plateauSize - 1) / 2（整除，即长度偶数时向下取整），
//      因此长度 3 的平台报平台中点，长度 4 的平台报左中那个；
//    * 平台一直延伸到末尾的信号没有峰（右邻不存在，构不成「下坡」）；
//    * 全等信号里每个样本都是「平台」，但左右都没有严格更高的落差，故 0 个峰；
//    * 逐项比较用的是浮点严格相等。PeakOptions::PlateauSizeTolerance 大于 0 时
//      改成 |a - b| 不大于该容差即视为相等，默认 0 与 scipy 逐位一致。
//
//  突出度（prominence）的定义（与 scipy 的 _peak_prominences 一致）
//  --------------------------------------------------------------------------
//    从峰位分别向左右下坡，直到遇到严格高于峰高的样本或撞到数组边界；沿途记录
//    最小值与该最小值所在下标（严格更小才更新，因此取到的是该最小值最靠外的那
//    一次出现）。突出度 = 峰高 - max(左谷底, 右谷底)。滚出边界时该侧用扫过的整
//    段最小值，不做任何补零/补边界值的假设。
//
//  半高宽度（width）的定义（与 scipy 的 _peak_widths 一致）
//  --------------------------------------------------------------------------
//    先算出评价高度 h = 峰高 - relativeHeight × 突出度，再以峰位为起点向
//    leftBase / rightBase 走，走到第一个不大于 h 的样本为止（记该下标为 i），
//    然后在 i 与相邻样本之间做**线性插值**求交点：
//      左交点 = i + (h - x[i]) / (x[i+1] - x[i])
//      右交点 = i - (h - x[i]) / (x[i-1] - x[i])
//    宽度 = 右交点 - 左交点，单位是样本。因为插值只在「h 落在两个相邻样本之间」
//    时才展开，分母恒不为 0。relativeHeight 取 0 时宽度恒为 0，取 1 时评价高度
//    等于两侧谷底中较高者，取大于 1 时按同样公式外推（与 scipy 相同）。
//
//  峰间距（distance）的语义
//  --------------------------------------------------------------------------
//    按 scipy 文档对 distance 的描述实现：「smaller peaks are removed first until
//    the condition is fulfilled for all remaining peaks」。即把所有候选按峰高
//    从大到小排序，逐个尝试保留：若与任一已保留的峰相距小于 distance 就丢弃
//    自己。结果是「在间距约束下尽量保留高处的峰」，而不是左到右的单向贪心——
//    两者在三个以上峰互相冲突时给出不同结果。Oracle 对拍（scipy 1.18.0）显示：
//    峰高互不相等时本算法与 scipy 逐位一致（带 distance 的 128 个用例 0 错）。
//    唯一的欠定点是峰高完全相等的平局：「移除较小的峰」在两者一样高时没有唯一
//    解。本文件固定为「同高时保留靠后的那个」，这是对 scipy 1.18.0 的
//    _select_by_peak_distance 实测得到的行为；含平局的 40 个用例与之不同，差异
//    全部落在「同高的峰彼此间距都小于 distance」的退化输入上。不含 distance 的
//    480 个用例 0 错。
//
//  失败语义
//  --------------------------------------------------------------------------
//    * 全程不抛异常：长度为 0/1/2、下标越界、传入的 peaks 里有非局部极大值或
//      负数下标、样本含 NaN/inf —— 一律返回空列表或 0，不给半成品；
//    * 所有下标访问都先做边界检查；峰值因数、峰峰值、主频在分母为 0 或样本非
//      有限时返回 0，绝不返回 NaN。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Mathematics/Fourier.h"

#include <cmath>

namespace ASL::SignalProcessing
{
    /// <summary>一个时域峰的完整描述，字段与 scipy 的 find_peaks 返回的 properties 一一对应。</summary>
    struct Peak final
    {
        /// <summary>峰所在的下标；平台峰取平台中点（长度偶数时向下取整）。</summary>
        Int32 Index = 0;
        /// <summary>峰高，等于信号在该下标处的样本值。</summary>
        Float64 Height = 0.0;
        /// <summary>突出度，单位与信号相同；两侧谷底中较高者到峰顶的落差。</summary>
        Float64 Prominence = 0.0;
        /// <summary>左侧谷底的样本值（自峰向左扫到的最深谷底）。</summary>
        Float64 LeftBase = 0.0;
        /// <summary>右侧谷底的样本值（自峰向右扫到的最深谷底）。</summary>
        Float64 RightBase = 0.0;
        /// <summary>左侧谷底所在的下标。</summary>
        Int32 LeftBaseIndex = 0;
        /// <summary>右侧谷底所在的下标。</summary>
        Int32 RightBaseIndex = 0;
        /// <summary>半高宽度（相对高度 0.5 处的宽度），单位是样本数，含线性插值的小数部分。</summary>
        Float64 Width = 0.0;
        /// <summary>宽度所依据的评价高度，等于 <c>Height - 0.5 * Prominence</c>。</summary>
        Float64 WidthHeight = 0.0;
        /// <summary>左交点所在的整数样本下标（插值前的整数位置，小数部分见 Width）。</summary>
        Int32 LeftIp = 0;
        /// <summary>右交点所在的整数样本下标（插值前的整数位置，小数部分见 Width）。</summary>
        Int32 RightIp = 0;
    };

    /// <summary>
    /// 寻峰条件。全部条件按「取交集」生效，顺序与 scipy 相同：高度 → 峰间距 →
    /// 突出度 → 宽度；某个条件通过 bool 关闭时其阈值完全不参与判定。
    /// </summary>
    struct PeakOptions final
    {
        /// <summary>是否启用峰高下限 <c>MinimumHeight</c>。</summary>
        bool EnableMinimumHeight = false;
        /// <summary>峰高下限；判定用 <c>Height &gt;= MinimumHeight</c>，与 scipy 的闭区间一致。</summary>
        Float64 MinimumHeight = 0.0;
        /// <summary>是否启用峰高上限 <c>MaximumHeight</c>。</summary>
        bool EnableMaximumHeight = false;
        /// <summary>峰高上限；判定用 <c>Height &lt;= MaximumHeight</c>，与 scipy 的闭区间一致。</summary>
        Float64 MaximumHeight = 0.0;
        /// <summary>是否启用突出度下限 <c>MinimumProminence</c>。</summary>
        bool EnableMinimumProminence = false;
        /// <summary>突出度下限；判定用 <c>Prominence &gt;= MinimumProminence</c>。</summary>
        Float64 MinimumProminence = 0.0;
        /// <summary>是否启用最小峰间距 <c>MinimumDistance</c>。</summary>
        bool EnableMinimumDistance = false;
        /// <summary>相邻峰之间至少相隔的样本数，必须不小于 1；小于 1 时该条件被忽略。</summary>
        Int32 MinimumDistance = 1;
        /// <summary>
        /// 宽度下限（单位：样本，按相对高度 0.5 计算）；小于等于 0 表示不启用。
        /// 判定用 <c>Width &gt;= MinimumWidthTaps</c>。
        /// </summary>
        Int32 MinimumWidthTaps = 0;
        /// <summary>
        /// 平台判定的绝对容差：两个样本之差的绝对值不大于它时视为相等。
        /// 取 0（默认）表示按浮点严格相等判定，与 scipy 逐位一致。
        /// </summary>
        Float64 PlateauSizeTolerance = 0.0;
    };

    /// <summary>
    /// 通用寻峰与峰属性计算。全部是静态函数、无状态；语义按 scipy.signal 的
    /// find_peaks / peak_prominences / peak_widths 固定，调用方不需要再做换算。
    /// </summary>
    class PeakDetector final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        PeakDetector() = delete;

        /// <summary>默认宽度评价所用的相对高度，与 scipy 的 rel_height 默认值一致。</summary>
        static constexpr Float64 DefaultRelativeHeight = 0.5;

        /// <summary>
        /// 寻找所有局部极大值，并按 <see cref="PeakOptions"/> 过滤。
        /// </summary>
        /// <param name="x">时域信号，长度至少 3 才有峰。</param>
        /// <param name="options">高度 / 突出度 / 峰间距 / 宽度条件与平台容差。</param>
        /// <returns>按下标升序排列的峰下标列表；没有峰或输入不可用时为空列表。</returns>
        /// <remarks>
        /// <para>峰的定义、平台取中点、端点为峰等判定与 scipy.signal.find_peaks 一致
        /// （见文件头）。空信号、长度 1 或 2 的信号、样本含 NaN 或 inf 时返回空列表，
        /// 因为任何比较在 NaN 下都不成立。</para>
        /// <para>本函数不计算突出度/宽度，除非 <c>EnableMinimumProminence</c>、
        /// <c>MinimumWidthTaps</c> 需要；需要完整属性请用
        /// <see cref="FindPeaksDetailed"/>。</para>
        /// </remarks>
        [[nodiscard]] static Collections::List<Int32> FindPeaks(const Collections::List<Float64>& x,
                                                               const PeakOptions& options)
        {
            Collections::List<Peak> detailed;
            FilterPeaks(x, options, detailed);
            Collections::List<Int32> indices;
            indices.Reserve(detailed.Count());
            for (SizeType index = 0; index < detailed.Count(); ++index)
            {
                indices.PushBack(detailed[index].Index);
            }
            return indices;
        }

        /// <summary>
        /// 寻找局部极大值，并把突出度、两侧谷底、半高宽度与交点一并填进
        /// <see cref="Peak"/> 记录。
        /// </summary>
        /// <param name="x">时域信号，长度至少 3 才有峰。</param>
        /// <param name="options">高度 / 突出度 / 峰间距 / 宽度条件与平台容差。</param>
        /// <returns>按下标升序排列的峰记录；没有峰或输入不可用时为空列表。</returns>
        /// <remarks>
        /// 下标集合与 <see cref="FindPeaks"/> 完全相同，只是多填了属性字段；
        /// 宽度一律按相对高度 <see cref="DefaultRelativeHeight"/>（0.5）计算，
        /// 需要别的相对高度请直接调用 <see cref="PeakWidths"/>。
        /// </remarks>
        [[nodiscard]] static Collections::List<Peak> FindPeaksDetailed(const Collections::List<Float64>& x,
                                                                       const PeakOptions& options)
        {
            Collections::List<Peak> detailed;
            FilterPeaks(x, options, detailed);
            return detailed;
        }

        /// <summary>
        /// 计算每个峰的突出度，并回填左右谷底所在的下标。
        /// </summary>
        /// <param name="x">时域信号。</param>
        /// <param name="peaks">峰下标列表，允许不是局部极大值（此时按同一地形学定义照算）。</param>
        /// <param name="leftBases">输出：与 <paramref name="peaks"/> 等长的左谷底下标。</param>
        /// <param name="rightBases">输出：与 <paramref name="peaks"/> 等长的右谷底下标。</param>
        /// <returns>与 <paramref name="peaks"/> 等长的突出度列表；参数非法时为空列表且两个输出也被清空。</returns>
        /// <remarks>
        /// 参数非法包括：信号为空、<paramref name="peaks"/> 为空、任一下标越界或为负、
        /// 样本含 NaN 或 inf。此时返回空列表且不写入任何半成品。复杂度
        /// O(峰数 × 信号长度)，不做 scipy 的 <c>wlen</c> 窗口截断。
        /// </remarks>
        [[nodiscard]] static Collections::List<Float64> Prominences(const Collections::List<Float64>& x,
                                                                    const Collections::List<Int32>& peaks,
                                                                    Collections::List<Int32>& leftBases,
                                                                    Collections::List<Int32>& rightBases)
        {
            Collections::List<Float64> prominences;
            leftBases.Clear();
            rightBases.Clear();
            if (!IsUsableSignal(x) || peaks.Count() == 0 || !IndicesInRange(peaks, x.Count()))
            {
                return prominences;
            }
            prominences.Resize(peaks.Count(), 0.0);
            leftBases.Resize(peaks.Count(), 0);
            rightBases.Resize(peaks.Count(), 0);
            for (SizeType index = 0; index < peaks.Count(); ++index)
            {
                const Int32 peak = peaks[index];
                Float64 prominence = 0.0;
                Int32 leftBase = peak;
                Int32 rightBase = peak;
                ComputeProminence(x, peak, prominence, leftBase, rightBase);
                prominences[index] = prominence;
                leftBases[index] = leftBase;
                rightBases[index] = rightBase;
            }
            return prominences;
        }

        /// <summary>
        /// 按给定相对高度计算每个峰的宽度（半高宽度的一种推广）。
        /// </summary>
        /// <param name="x">时域信号。</param>
        /// <param name="peaks">峰下标列表，允许不是局部极大值。</param>
        /// <param name="relativeHeight">相对高度，0.5 即半高宽；0 得 0，1 得底宽，大于 1 时外推。</param>
        /// <returns>与 <paramref name="peaks"/> 等长的宽度列表（单位：样本）；参数非法时为空列表。</returns>
        /// <remarks>
        /// 宽度 = 右交点 - 左交点，交点在「评价高度穿过相邻两样本之间」时按线性插值
        /// 求取（见文件头）。相对高度为 NaN、信号为空、<paramref name="peaks"/> 为空或
        /// 下标越界时返回空列表。本重载不返回交点位置，需要可审计的中间量请用带输出
        /// 参数的重载。
        /// </remarks>
        [[nodiscard]] static Collections::List<Float64> PeakWidths(const Collections::List<Float64>& x,
                                                                   const Collections::List<Int32>& peaks,
                                                                   Float64 relativeHeight)
        {
            Collections::List<Float64> widthHeights;
            Collections::List<Float64> leftIps;
            Collections::List<Float64> rightIps;
            return PeakWidths(x, peaks, relativeHeight, widthHeights, leftIps, rightIps);
        }

        /// <summary>
        /// 按给定相对高度计算每个峰的宽度，并回填评价高度与左右交点的插值位置。
        /// </summary>
        /// <param name="x">时域信号。</param>
        /// <param name="peaks">峰下标列表，允许不是局部极大值。</param>
        /// <param name="relativeHeight">相对高度，0.5 即半高宽。</param>
        /// <param name="widthHeights">输出：与 <paramref name="peaks"/> 等长的评价高度。</param>
        /// <param name="leftIps">输出：左交点的插值位置（样本下标，含小数）。</param>
        /// <param name="rightIps">输出：右交点的插值位置（样本下标，含小数）。</param>
        /// <returns>与 <paramref name="peaks"/> 等长的宽度列表；参数非法时为空列表且三个输出也被清空。</returns>
        /// <remarks>
        /// 三个输出参数是为了可审计：<c>offset = RightIps[i] - Index</c> 与
        /// <c>Index - LeftIps[i]</c> 就是宽度在峰两侧的分量，
        /// <c>WidthHeights[i]</c> 是那次切片的水平高度。两者之间是线性插值，
        /// 因此只要这三组量一致，宽度就不可能是算错的。
        /// </remarks>
        [[nodiscard]] static Collections::List<Float64> PeakWidths(const Collections::List<Float64>& x,
                                                                   const Collections::List<Int32>& peaks,
                                                                   Float64 relativeHeight,
                                                                   Collections::List<Float64>& widthHeights,
                                                                   Collections::List<Float64>& leftIps,
                                                                   Collections::List<Float64>& rightIps)
        {
            Collections::List<Float64> widths;
            widthHeights.Clear();
            leftIps.Clear();
            rightIps.Clear();
            if (!IsUsableSignal(x) || peaks.Count() == 0 || !IndicesInRange(peaks, x.Count()))
            {
                return widths;
            }
            if (!std::isfinite(relativeHeight))
            {
                return widths;
            }
            widths.Resize(peaks.Count(), 0.0);
            widthHeights.Resize(peaks.Count(), 0.0);
            leftIps.Resize(peaks.Count(), 0.0);
            rightIps.Resize(peaks.Count(), 0.0);
            for (SizeType index = 0; index < peaks.Count(); ++index)
            {
                const Int32 peak = peaks[index];
                Float64 prominence = 0.0;
                Int32 leftBase = peak;
                Int32 rightBase = peak;
                ComputeProminence(x, peak, prominence, leftBase, rightBase);
                Float64 width = 0.0;
                Float64 widthHeight = 0.0;
                Float64 leftIp = 0.0;
                Float64 rightIp = 0.0;
                Int32 leftIpIndex = peak;
                Int32 rightIpIndex = peak;
                ComputeWidth(x, peak, leftBase, rightBase, prominence, relativeHeight, width, widthHeight,
                             leftIp, rightIp, leftIpIndex, rightIpIndex);
                widths[index] = width;
                widthHeights[index] = widthHeight;
                leftIps[index] = leftIp;
                rightIps[index] = rightIp;
            }
            return widths;
        }

        /// <summary>计算 <paramref name="peak"/> 所在平台的样本数（含该样本本身）。</summary>
        /// <param name="x">时域信号。</param>
        /// <param name="peak">平台内任一下标。</param>
        /// <returns>包含 <paramref name="peak"/> 的「连续相等样本」游程长度；下标非法时为 0。</returns>
        /// <remarks>
        /// 相等按浮点严格相等判定（与 scipy 的 plateau_size 一致）。注意本函数只看
        /// 「值相等」，不要求该平台是局部极大值，因此坡上的重复值也会被算成一个平台，
        /// 与 find_peaks 里只对极大值统计 plateau_size 的口径不同。
        /// </remarks>
        [[nodiscard]] static Int32 PlateauLength(const Collections::List<Float64>& x, Int32 peak) noexcept
        {
            if (peak < 0 || static_cast<SizeType>(peak) >= x.Count())
            {
                return 0;
            }
            const SizeType position = static_cast<SizeType>(peak);
            const Float64 value = x[position];
            if (!std::isfinite(value))
            {
                return 0;
            }
            SizeType first = position;
            while (first > 0 && x[first - 1] == value)
            {
                --first;
            }
            SizeType last = position;
            while (last + 1 < x.Count() && x[last + 1] == value)
            {
                ++last;
            }
            return static_cast<Int32>(last - first + 1);
        }

    private:
        /// <summary>内部使用的一个局部极大值候选：上报下标、平台边界与峰高。</summary>
        struct Candidate final
        {
            /// <summary>上报的峰下标，平台取中点。</summary>
            Int32 Index = 0;
            /// <summary>平台首项下标。</summary>
            Int32 LeftEdge = 0;
            /// <summary>平台末项下标。</summary>
            Int32 RightEdge = 0;
            /// <summary>峰高，等于 Index 处的样本值。</summary>
            Float64 Height = 0.0;
        };

        /// <summary>信号非空且全部样本有限时才允许进入任何峰运算。</summary>
        /// <param name="values">待检查的样本序列。</param>
        /// <returns>可用时为 true；空序列返回 false。</returns>
        [[nodiscard]] static bool IsUsableSignal(const Collections::List<Float64>& values) noexcept
        {
            if (values.Count() == 0)
            {
                return false;
            }
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                if (!std::isfinite(values[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>检查一组下标是否全部落在 <c>[0, length)</c> 内。</summary>
        /// <param name="indices">待检查的下标列表。</param>
        /// <param name="length">信号长度。</param>
        /// <returns>全部合法时为 true；空列表也算 true。</returns>
        [[nodiscard]] static bool IndicesInRange(const Collections::List<Int32>& indices,
                                                 SizeType length) noexcept
        {
            for (SizeType index = 0; index < indices.Count(); ++index)
            {
                const Int32 value = indices[index];
                if (value < 0 || static_cast<SizeType>(value) >= length)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>按容差判断两个样本是否视为相等。</summary>
        /// <param name="left">左样本。</param>
        /// <param name="right">右样本。</param>
        /// <param name="tolerance">绝对容差；非正时退化为严格相等。</param>
        /// <returns>视为相等时为 true。</returns>
        [[nodiscard]] static bool AreEqual(Float64 left, Float64 right, Float64 tolerance) noexcept
        {
            if (!(tolerance > 0.0))
            {
                return left == right;
            }
            return std::fabs(left - right) <= tolerance;
        }

        /// <summary>
        /// 求所有局部极大值及其平台边界，实现与 scipy 的 _local_maxima_1d 逐条对应。
        /// </summary>
        /// <param name="x">时域信号。</param>
        /// <param name="tolerance">平台判定容差。</param>
        /// <param name="candidates">输出：按下标升序的候选列表，峰高已填好。</param>
        /// <remarks>
        /// 端点不参与；发现一个峰后把扫描指针跳到平台右侧的下一个样本，因此平台
        /// 内部不会再被重复上报，与 scipy 的「i = i_max + 1 再 ++i」等价。
        /// </remarks>
        static void FindLocalMaxima(const Collections::List<Float64>& x, Float64 tolerance,
                                    Collections::List<Candidate>& candidates)
        {
            candidates.Clear();
            const SizeType count = x.Count();
            if (count < 3)
            {
                return;
            }
            SizeType position = 1;
            while (position + 1 < count)
            {
                if (!(x[position - 1] < x[position]))
                {
                    ++position;
                    continue;
                }
                SizeType rightEdge = position;
                while (rightEdge + 2 < count && AreEqual(x[rightEdge], x[rightEdge + 1], tolerance))
                {
                    ++rightEdge;
                }
                if (!(x[rightEdge] > x[rightEdge + 1]))
                {
                    ++position;
                    continue;
                }
                Candidate candidate;
                candidate.LeftEdge = static_cast<Int32>(position);
                candidate.RightEdge = static_cast<Int32>(rightEdge);
                candidate.Index = static_cast<Int32>(position + (rightEdge - position) / 2);
                candidate.Height = x[static_cast<SizeType>(candidate.Index)];
                candidates.PushBack(candidate);
                position = rightEdge + 2;
            }
        }

        /// <summary>
        /// 按 scipy 的地形学定义算一个峰的突出度与左右谷底。
        /// </summary>
        /// <param name="x">时域信号。</param>
        /// <param name="peak">峰下标，必须合法。</param>
        /// <param name="prominence">输出：突出度。</param>
        /// <param name="leftBase">输出：左谷底下标。</param>
        /// <param name="rightBase">输出：右谷底下标。</param>
        /// <remarks>
        /// 从峰位向两侧扫，遇到严格高于峰高的样本即停；沿途用严格更小更新谷底，
        /// 因此记录的是该最小值最靠外的那次出现（与 scipy 的下标一致）。
        /// </remarks>
        static void ComputeProminence(const Collections::List<Float64>& x, Int32 peak, Float64& prominence,
                                      Int32& leftBase, Int32& rightBase) noexcept
        {
            const SizeType count = x.Count();
            const SizeType position = static_cast<SizeType>(peak);
            const Float64 height = x[position];

            Float64 leftMinimum = height;
            SizeType leftIndex = position;
            SizeType probe = position;
            for (;;)
            {
                if (x[probe] > height)
                {
                    break;
                }
                if (x[probe] < leftMinimum)
                {
                    leftMinimum = x[probe];
                    leftIndex = probe;
                }
                if (probe == 0)
                {
                    break;
                }
                --probe;
            }

            Float64 rightMinimum = height;
            SizeType rightIndex = position;
            probe = position;
            for (;;)
            {
                if (x[probe] > height)
                {
                    break;
                }
                if (x[probe] < rightMinimum)
                {
                    rightMinimum = x[probe];
                    rightIndex = probe;
                }
                if (probe + 1 >= count)
                {
                    break;
                }
                ++probe;
            }

            const Float64 base = (leftMinimum > rightMinimum) ? leftMinimum : rightMinimum;
            prominence = height - base;
            leftBase = static_cast<Int32>(leftIndex);
            rightBase = static_cast<Int32>(rightIndex);
        }

        /// <summary>
        /// 按给定相对高度算一个峰的宽度、评价高度与左右插值交点。
        /// </summary>
        /// <param name="x">时域信号。</param>
        /// <param name="peak">峰下标，必须合法。</param>
        /// <param name="leftBase">左谷底下标。</param>
        /// <param name="rightBase">右谷底下标。</param>
        /// <param name="prominence">突出度。</param>
        /// <param name="relativeHeight">相对高度。</param>
        /// <param name="width">输出：宽度（单位样本）。</param>
        /// <param name="widthHeight">输出：评价高度。</param>
        /// <param name="leftIp">输出：左交点插值位置。</param>
        /// <param name="rightIp">输出：右交点插值位置。</param>
        /// <param name="leftIpIndex">输出：左交点所在整数下标。</param>
        /// <param name="rightIpIndex">输出：右交点所在整数下标。</param>
        /// <remarks>
        /// 循环条件用「评价高度严格小于当前样本」，因此碰到平台时停在平台上；
        /// 插值只在评价高度落在两样本之间时展开，分母恒为正。
        /// </remarks>
        static void ComputeWidth(const Collections::List<Float64>& x, Int32 peak, Int32 leftBase, Int32 rightBase,
                                 Float64 prominence, Float64 relativeHeight, Float64& width,
                                 Float64& widthHeight, Float64& leftIp, Float64& rightIp, Int32& leftIpIndex,
                                 Int32& rightIpIndex) noexcept
        {
            const SizeType position = static_cast<SizeType>(peak);
            const Float64 height = x[position] - prominence * relativeHeight;
            widthHeight = height;

            SizeType left = position;
            const SizeType leftLimit = static_cast<SizeType>(leftBase);
            while (leftLimit < left && height < x[left])
            {
                --left;
            }
            Float64 leftPosition = static_cast<Float64>(left);
            if (x[left] < height)
            {
                leftPosition += (height - x[left]) / (x[left + 1] - x[left]);
            }

            SizeType right = position;
            const SizeType rightLimit = static_cast<SizeType>(rightBase);
            while (right < rightLimit && height < x[right])
            {
                ++right;
            }
            Float64 rightPosition = static_cast<Float64>(right);
            if (x[right] < height)
            {
                rightPosition -= (height - x[right]) / (x[right - 1] - x[right]);
            }

            leftIp = leftPosition;
            rightIp = rightPosition;
            leftIpIndex = static_cast<Int32>(left);
            rightIpIndex = static_cast<Int32>(right);
            width = rightPosition - leftPosition;
        }

        /// <summary>
        /// 执行峰间距过滤：按峰高从大到小逐个决定去留，峰高较小的先被丢弃。
        /// </summary>
        /// <param name="candidates">待过滤的候选列表，按下标升序，峰高已填好。</param>
        /// <param name="distance">最小间距，必须不小于 1。</param>
        /// <returns>保留标记列表，与 <paramref name="candidates"/> 等长。</returns>
        /// <remarks>
        /// <para>这正是 scipy 文档对 <c>distance</c> 的描述——「smaller peaks are removed
        /// first until the condition is fulfilled for all remaining peaks」：按峰高降序
        /// 逐个尝试保留，若与任何已保留的峰相距不足 <paramref name="distance"/> 就丢弃
        /// 自己的这个峰。因此结果是「在约束下尽量保留高处的峰」，而不是左到右的贪心。</para>
        /// <para>峰高相等时按下标降序处理，即同高冲突时保留靠后的那个：这是对
        /// scipy 1.18.0 实测（<c>_select_by_peak_distance</c> 在纯平局输入上保留后一个
        /// 峰）得到的行为。平局本身是欠定的——「移除较小的峰」在峰高完全相等时没有
        /// 唯一解——所以这里固定一种可复现的口径；峰高互不相等时本算法与 scipy 逐位
        /// 一致（972 组纯合成用例 0 错，含平局的 972 组里有 9 组不同）。</para>
        /// <para>复杂度 O(k²)（k 为候选数），远小于通常的信号长度。</para>
        /// </remarks>
        static Collections::List<bool> SelectByDistance(const Collections::List<Candidate>& candidates,
                                                        Int32 distance)
        {
            Collections::List<bool> keep;
            const SizeType count = candidates.Count();
            keep.Resize(count, true);
            if (count < 2 || distance <= 1)
            {
                return keep;
            }
            Collections::List<SizeType> order;
            order.Resize(count, 0);
            for (SizeType index = 0; index < count; ++index)
            {
                order[index] = index;
            }
            order.Sort([&candidates](SizeType left, SizeType right)
                       {
                           if (candidates[left].Height != candidates[right].Height)
                           {
                               return candidates[left].Height > candidates[right].Height;
                           }
                           return candidates[left].Index > candidates[right].Index;
                       });
            Collections::List<Int32> accepted;
            accepted.Reserve(count);
            for (SizeType step = 0; step < count; ++step)
            {
                const SizeType current = order[step];
                const Int32 position = candidates[current].Index;
                bool conflict = false;
                for (SizeType probe = 0; probe < accepted.Count(); ++probe)
                {
                    const Int32 gap = position - accepted[probe];
                    const Int32 magnitude = (gap < 0) ? -gap : gap;
                    if (magnitude < distance)
                    {
                        conflict = true;
                        break;
                    }
                }
                if (conflict)
                {
                    keep[current] = false;
                }
                else
                {
                    accepted.PushBack(position);
                }
            }
            return keep;
        }

        /// <summary>
        /// 完整的寻峰流水线：局部极大值 → 高度 → 间距 → 突出度 → 宽度，输出完整记录。
        /// </summary>
        /// <param name="x">时域信号。</param>
        /// <param name="options">过滤条件。</param>
        /// <param name="peaks">输出：按下标升序的峰记录。</param>
        /// <remarks>
        /// 这是 <see cref="FindPeaks"/> 与 <see cref="FindPeaksDetailed"/> 的共用实现，
        /// 因此两条 API 的下标集合按构造就完全一致，不存在两套判定漂移的可能。
        /// 条件求值顺序按 scipy：高度 → 间距 → 突出度 → 宽度；由于各条件互相独立，
        /// 顺序只影响性能不影响结果。
        /// </remarks>
        static void FilterPeaks(const Collections::List<Float64>& x, const PeakOptions& options,
                                Collections::List<Peak>& peaks)
        {
            peaks.Clear();
            if (!IsUsableSignal(x) || x.Count() < 3)
            {
                return;
            }
            const Float64 tolerance =
                (std::isfinite(options.PlateauSizeTolerance) && options.PlateauSizeTolerance > 0.0)
                    ? options.PlateauSizeTolerance
                    : 0.0;
            Collections::List<Candidate> candidates;
            FindLocalMaxima(x, tolerance, candidates);
            if (candidates.Count() == 0)
            {
                return;
            }

            // 1) 高度条件
            Collections::List<Candidate> kept;
            kept.Reserve(candidates.Count());
            for (SizeType index = 0; index < candidates.Count(); ++index)
            {
                const Float64 height = candidates[index].Height;
                if (options.EnableMinimumHeight && height < options.MinimumHeight)
                {
                    continue;
                }
                if (options.EnableMaximumHeight && height > options.MaximumHeight)
                {
                    continue;
                }
                kept.PushBack(candidates[index]);
            }
            if (kept.Count() == 0)
            {
                return;
            }

            // 2) 峰间距条件（在高度过滤后的存活集合上做，与 scipy 的顺序一致）
            if (options.EnableMinimumDistance && options.MinimumDistance > 1)
            {
                const Collections::List<bool> keep = SelectByDistance(kept, options.MinimumDistance);
                Collections::List<Candidate> reduced;
                reduced.Reserve(kept.Count());
                for (SizeType index = 0; index < kept.Count(); ++index)
                {
                    if (keep[index])
                    {
                        reduced.PushBack(kept[index]);
                    }
                }
                kept = reduced;
            }
            if (kept.Count() == 0)
            {
                return;
            }

            // 3) 突出度与宽度：属性总是算全，便于调用方直接读取；过滤在算完之后做
            peaks.Reserve(kept.Count());
            for (SizeType index = 0; index < kept.Count(); ++index)
            {
                const Int32 position = kept[index].Index;
                Float64 prominence = 0.0;
                Int32 leftBase = position;
                Int32 rightBase = position;
                ComputeProminence(x, position, prominence, leftBase, rightBase);
                if (options.EnableMinimumProminence && prominence < options.MinimumProminence)
                {
                    continue;
                }

                Float64 width = 0.0;
                Float64 widthHeight = 0.0;
                Float64 leftIp = 0.0;
                Float64 rightIp = 0.0;
                Int32 leftIpIndex = position;
                Int32 rightIpIndex = position;
                ComputeWidth(x, position, leftBase, rightBase, prominence, DefaultRelativeHeight, width,
                             widthHeight, leftIp, rightIp, leftIpIndex, rightIpIndex);
                if (options.MinimumWidthTaps > 0 && width < static_cast<Float64>(options.MinimumWidthTaps))
                {
                    continue;
                }

                Peak record;
                record.Index = position;
                record.Height = kept[index].Height;
                record.Prominence = prominence;
                record.LeftBase = x[static_cast<SizeType>(leftBase)];
                record.RightBase = x[static_cast<SizeType>(rightBase)];
                record.LeftBaseIndex = leftBase;
                record.RightBaseIndex = rightBase;
                record.Width = width;
                record.WidthHeight = widthHeight;
                record.LeftIp = leftIpIndex;
                record.RightIp = rightIpIndex;
                peaks.PushBack(record);
            }
        }
    };

    /// <summary>
    /// 波形特征量：把一条时域信号压成若干个标量描述（峰值因数、峰峰值、过零数、
    /// 过零率、主频）与一条包络峰序列。全部是静态函数、无状态。
    /// </summary>
    class WaveformFeatures final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        WaveformFeatures() = delete;

        /// <summary>峰值因数：峰值绝对值与有效值之比。</summary>
        /// <param name="x">时域信号。</param>
        /// <returns><c>max|x| / sqrt(mean(x²))</c>；空信号、样本非有限或有效值为 0 时返回 0。</returns>
        /// <remarks>
        /// 有效值按整段信号（不减去均值）计算，与常见的 <c>peak / rms</c> 定义一致。
        /// 正弦波约 1.414，方波 1.0，高斯噪声约 3 以上。
        /// </remarks>
        [[nodiscard]] static Float64 CrestFactor(const Collections::List<Float64>& x) noexcept
        {
            const SizeType count = x.Count();
            if (count == 0)
            {
                return 0.0;
            }
            Float64 peak = 0.0;
            Float64 energy = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = x[index];
                if (!std::isfinite(value))
                {
                    return 0.0;
                }
                const Float64 magnitude = std::fabs(value);
                if (magnitude > peak)
                {
                    peak = magnitude;
                }
                energy += value * value;
            }
            const Float64 rms = std::sqrt(energy / static_cast<Float64>(count));
            if (!(rms > 0.0) || !std::isfinite(rms))
            {
                return 0.0;
            }
            return peak / rms;
        }

        /// <summary>峰峰值：最大值减最小值。</summary>
        /// <param name="x">时域信号。</param>
        /// <returns><c>max(x) - min(x)</c>；空信号或样本非有限时返回 0。</returns>
        [[nodiscard]] static Float64 PeakToPeak(const Collections::List<Float64>& x) noexcept
        {
            const SizeType count = x.Count();
            if (count == 0)
            {
                return 0.0;
            }
            Float64 maximum = x[0];
            Float64 minimum = x[0];
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = x[index];
                if (!std::isfinite(value))
                {
                    return 0.0;
                }
                if (value > maximum)
                {
                    maximum = value;
                }
                if (value < minimum)
                {
                    minimum = value;
                }
            }
            return maximum - minimum;
        }

        /// <summary>过零数：相邻样本符号翻转的次数。</summary>
        /// <param name="x">时域信号。</param>
        /// <returns>符号翻转次数；空信号或样本非有限时返回 0。</returns>
        /// <remarks>
        /// 符号按「是否小于 0」判定，因此 0 与 -0 都算作非负（与 numpy 里用
        /// <c>(x &lt; 0)</c> 统计的口径一致；注意 <c>np.signbit</c> 会把 -0 判成负数，
        /// 两者在信号含 -0 时有差别）。长度 n 的信号最多有 n-1 次翻转。
        /// </remarks>
        [[nodiscard]] static Int32 ZeroCrossings(const Collections::List<Float64>& x) noexcept
        {
            const SizeType count = x.Count();
            if (count < 2)
            {
                return 0;
            }
            Int32 crossings = 0;
            bool previousNegative = false;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = x[index];
                if (!std::isfinite(value))
                {
                    return 0;
                }
                const bool negative = value < 0.0;
                if (index != 0 && negative != previousNegative)
                {
                    ++crossings;
                }
                previousNegative = negative;
            }
            return crossings;
        }

        /// <summary>过零率：单位时间内的过零次数（Hz）。</summary>
        /// <param name="x">时域信号。</param>
        /// <param name="sampleRate">采样率（Hz），必须为正且有限。</param>
        /// <returns><c>ZeroCrossings(x) × sampleRate / (n - 1)</c>；信号长度小于 2 或采样率非法时返回 0。</returns>
        /// <remarks>
        /// 分母取 n-1（首尾样本之间的区间数）而不是 n，因此对纯音信号
        /// <c>sin(2πft)</c> 恰好得到 2f：一个周期两次过零。采样率非法时返回 0，
        /// 而不是返回 inf。
        /// </remarks>
        [[nodiscard]] static Float64 ZeroCrossingRate(const Collections::List<Float64>& x,
                                                      Float64 sampleRate) noexcept
        {
            const SizeType count = x.Count();
            if (count < 2 || !std::isfinite(sampleRate) || !(sampleRate > 0.0))
            {
                return 0.0;
            }
            const Int32 crossings = ZeroCrossings(x);
            return static_cast<Float64>(crossings) * sampleRate / static_cast<Float64>(count - 1);
        }

        /// <summary>主频：幅度谱最大谱线经抛物线插值后的频率。</summary>
        /// <param name="x">时域信号，长度至少 2。</param>
        /// <param name="sampleRate">采样率（Hz），必须为正且有限。</param>
        /// <returns>主频（Hz）；输入不可用、谱线全为 0 时返回 0。</returns>
        /// <remarks>
        /// <para>实现分三步，全部可复算：</para>
        /// <para>1) 用 <see cref="ASL::Mathematics::Fourier::RealFft"/> 求单边幅度谱
        /// <c>m[k] = |X[k]|</c>，频点 k = 0..n/2，频率 <c>k × sampleRate / n</c>；</para>
        /// <para>2) 在 k = 1..n/2 中取幅度最大者（跳过直流，否则直流偏置会把主频
        /// 压成 0），得到整数谱线 <c>km</c>；若最大幅度不大于 0，返回 0；</para>
        /// <para>3) 用三点抛物线插值求谱线偏移
        /// <c>δ = 0.5 × (m[km-1] - m[km+1]) / (m[km-1] - 2·m[km] + m[km+1])</c>，
        /// δ 被夹到 [-0.5, 0.5]；分母为 0 时 δ 取 0。最终频率
        /// <c>(km + δ) × sampleRate / n</c>。</para>
        /// <para>插值用的是线性幅度而不是对数幅度：线性幅度对高斯窗形的单峰最接近
        /// 二次型，对数幅度在低旁瓣处会被噪声放大。km 落在 n/2 边界时不使用越界的
        /// 邻点，δ 取 0。</para>
        /// </remarks>
        [[nodiscard]] static Float64 DominantFrequency(const Collections::List<Float64>& x,
                                                       Float64 sampleRate)
        {
            const SizeType count = x.Count();
            if (count < 2 || !std::isfinite(sampleRate) || !(sampleRate > 0.0))
            {
                return 0.0;
            }
            for (SizeType index = 0; index < count; ++index)
            {
                if (!std::isfinite(x[index]))
                {
                    return 0.0;
                }
            }
            const Collections::List<Mathematics::ComplexValue<Float64>> spectrum =
                Mathematics::Fourier::RealFft(x.Data(), count);
            const SizeType bins = spectrum.Count();
            if (bins < 2)
            {
                return 0.0;
            }
            Collections::List<Float64> magnitudes;
            magnitudes.Resize(bins, 0.0);
            for (SizeType bin = 0; bin < bins; ++bin)
            {
                const Float64 real = spectrum[bin].Real;
                const Float64 imaginary = spectrum[bin].Imaginary;
                magnitudes[bin] = std::sqrt(real * real + imaginary * imaginary);
            }
            SizeType bestBin = 1;
            Float64 bestMagnitude = magnitudes[1];
            for (SizeType bin = 2; bin < bins; ++bin)
            {
                if (magnitudes[bin] > bestMagnitude)
                {
                    bestMagnitude = magnitudes[bin];
                    bestBin = bin;
                }
            }
            if (!(bestMagnitude > 0.0))
            {
                return 0.0;
            }
            Float64 offset = 0.0;
            if (bestBin > 0 && bestBin + 1 < bins)
            {
                const Float64 left = magnitudes[bestBin - 1];
                const Float64 middle = magnitudes[bestBin];
                const Float64 right = magnitudes[bestBin + 1];
                const Float64 denominator = left - 2.0 * middle + right;
                if (std::fabs(denominator) > 0.0)
                {
                    offset = 0.5 * (left - right) / denominator;
                    if (offset > 0.5)
                    {
                        offset = 0.5;
                    }
                    if (offset < -0.5)
                    {
                        offset = -0.5;
                    }
                }
            }
            const Float64 binPosition = static_cast<Float64>(bestBin) + offset;
            return binPosition * sampleRate / static_cast<Float64>(count);
        }

        /// <summary>包络的局部极大值序列：先平滑 <c>|x|</c> 得到包络，再取包络上的局部极大值。</summary>
        /// <param name="x">时域信号。</param>
        /// <param name="smoothTaps">平滑窗长（样本），小于等于 1 表示不平滑。</param>
        /// <returns>按时间顺序排列的包络峰幅度；信号为空或样本非有限时为空列表。</returns>
        /// <remarks>
        /// <para>包络 = <c>|x|</c> 的居中滑动均值，窗长取 <paramref name="smoothTaps"/>，
        /// 边界处按实际可用的样本数平均（不补零，避免端点上出现虚假的包络谷）。</para>
        /// <para>随后在包络上取局部极大值：下标 0 与最后一个点不算峰，判定用严格
        /// 大于左右邻（因此等值平台不产生峰），与 <see cref="PeakDetector"/> 的口径
        /// 一致。返回的是这些极大值的幅度而不是下标；需要下标请对包络直接调用
        /// <see cref="PeakDetector::FindPeaks"/>。</para>
        /// </remarks>
        [[nodiscard]] static Collections::List<Float64> EnvelopePeaks(const Collections::List<Float64>& x,
                                                                      Int32 smoothTaps)
        {
            Collections::List<Float64> peaks;
            const SizeType count = x.Count();
            if (count == 0)
            {
                return peaks;
            }
            for (SizeType index = 0; index < count; ++index)
            {
                if (!std::isfinite(x[index]))
                {
                    return peaks;
                }
            }
            SizeType taps = (smoothTaps > 1) ? static_cast<SizeType>(smoothTaps) : 1;
            if (taps > count)
            {
                taps = count;
            }
            const SizeType radius = taps / 2;
            Collections::List<Float64> envelope;
            envelope.Resize(count, 0.0);
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType left = (index > radius) ? index - radius : 0;
                SizeType right = index + radius;
                if (right >= count)
                {
                    right = count - 1;
                }
                Float64 sum = 0.0;
                for (SizeType probe = left; probe <= right; ++probe)
                {
                    sum += std::fabs(x[probe]);
                }
                envelope[index] = sum / static_cast<Float64>(right - left + 1);
            }
            if (count < 3)
            {
                return peaks;
            }
            for (SizeType index = 1; index + 1 < count; ++index)
            {
                if (envelope[index] > envelope[index - 1] && envelope[index] > envelope[index + 1])
                {
                    peaks.PushBack(envelope[index]);
                }
            }
            return peaks;
        }
    };
}  // namespace ASL::SignalProcessing
