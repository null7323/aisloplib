#pragma once

// ============================================================================
//  ASL/Media/WaveResampler.h
//  PCM 波形变换原语 —— 重采样 / 声道转换 / 样本位深转换 / 整体格式转换
//
//  定位
//  --------------------------------------------------------------------------
//    纯数值计算，不碰任何平台 API：不需要 ASL_ENABLE_MEDIA 之下的播放后端，
//    因此可以全平台编译与单元测试。只有 WaveFormatConverter 依赖 WaveFormat
//    （定义在 Media.h，随 ASL_ENABLE_MEDIA 开关），故该段单独受开关保护；
//    其余三个类始终可用。
//
//  与 Media.h 的关系
//  --------------------------------------------------------------------------
//    复用 Media.h 的 WaveFormat（字段：FormatTag / Channels / SampleRate /
//    ByteRate / BlockAlign / BitsPerSample），不另造格式类型。本头不修改
//    Media.h，也不参与 WAV 解析：输入一律是"裸交错样本 + 显式参数"。
//
//  精度与约定
//  --------------------------------------------------------------------------
//    * Float32 样本统一按满幅 [-1, 1] 解释；Int16 用 32768 作分母（非 32767），
//      这样 -32768 恰好映射到 -1、+32767 映射到 0.99997，往返无损；
//    * 24 位用 2^23 = 8388608 作分母，正方向最大值 0x7FFFFF 无法表示 +1.0，
//      故 ToInt24 会把 +1.0 饱和到 0x7FFFFF（约 1 LSB 的截断，属预期）；
//    * 一切夹取/钳制都不抛异常；函数在参数非法时返回空 List（或 0），
//      由调用方查 Count() 判断失败，而不是捕获异常；
//    * 交错布局约定：frame 为"同一时刻各声道"的连续一段，帧内声道顺序
//      由调用方自行约定（本头只做按位置的搬运与混音，不解释声道语义）。
//
//  算法诚实说明
//  --------------------------------------------------------------------------
//    这些是"够用的近似"，不是专业重采样器：线性插值有高频滚降，Catmull-Rom
//    有阶跃过冲，抗混叠只用了盒式（矩形窗）低通，其阻带衰减很差、会有
//    镜像与混叠残留。若需要 96 dB 级指标，应换窗函数 sinc / 多相滤波器组。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Features.h"
#include "../Core/Types.h"

#include "Media.h"   // 复用 WaveFormat（仅 WaveFormatConverter 使用）

#include <cmath>

namespace ASL::Media
{
    // ========================================================================
    //  ResampleQuality
    // ========================================================================
    /// <summary>
    /// 重采样插值质量。<c>Nearest</c> 最快但混叠最重；<c>Linear</c> 为默认折中；
    /// <c>Cubic</c> 用 Catmull-Rom 四点核，通带更平但会在阶跃处过冲（可能超过 ±1）。
    /// </summary>
    enum class ResampleQuality : UInt8
    {
        /// <summary>最近邻：取距离源坐标最近的整点样本，无插值、无滤波。</summary>
        Nearest = 0,
        /// <summary>线性插值：两点加权，单调不外扩，但高频衰减明显。</summary>
        Linear = 1,
        /// <summary>Catmull-Rom 三次插值：四点核，可能过冲（输出可超出 [-1,1]）。</summary>
        Cubic = 2,
    };

    // ========================================================================
    //  WaveResampler
    // ========================================================================
    /// <summary>
    /// 单声道 Float32 重采样。ratio = 目标采样率 / 源采样率：
    /// ratio 小于 1 为降采样，大于 1 为升采样，等于 1 为原样复制。
    /// 输出长度恒为 <c>floor(inputCount * ratio)</c>，与 ratio 是否为整数无关。
    /// </summary>
    /// <remarks>
    /// 降采样（ratio 小于 1）时 <c>Linear</c> / <c>Cubic</c> 会先对源做一次盒式低通，
    /// 窗口长度为 <c>ceil(1/ratio)</c>，用于压掉超出目标奈奎斯特频率的分量；这是
    /// 一阶矩形窗近似，旁瓣大、阻带衰减差，只保证"不出现严重的整体混叠"，
    /// 不保证专业指标。<c>Nearest</c> 故意不做滤波（保持它"最便宜"的语义）。
    /// 升采样时三种质量都不滤波（不会有混叠，只有镜像，而镜像由插值核自身抑制）。
    /// </remarks>
    class WaveResampler final
    {
    private:
        /// <summary>把源坐标钳到 [0, inputCount-1]；NaN 视作 0（比较恒假的两个分支都不命中时归零）。</summary>
        /// <param name="position">源样本坐标，允许小数。</param>
        /// <param name="inputCount">源样本个数，调用方保证大于 0。</param>
        /// <returns>落在合法区间内的坐标（double，尚未取整）。</returns>
        [[nodiscard]] static double ClampPosition(double position, SizeType inputCount) noexcept
        {
            if (!(position > 0.0))
            {
                return 0.0;
            }
            const double last = static_cast<double>(inputCount - 1);
            return (position > last) ? last : position;
        }

        /// <summary>有符号下标钳到 [0, inputCount-1]。</summary>
        /// <param name="index">可能为负、可能越上界的下标。</param>
        /// <param name="inputCount">源样本个数，调用方保证大于 0。</param>
        /// <returns>合法下标。</returns>
        [[nodiscard]] static SizeType ClampIndex(Int64 index, SizeType inputCount) noexcept
        {
            if (index < 0)
            {
                return 0;
            }
            const Int64 last = static_cast<Int64>(inputCount) - 1;
            return (index > last) ? static_cast<SizeType>(last) : static_cast<SizeType>(index);
        }

        /// <summary>盒式（矩形窗）低通：以每个样本为中心取 window 个样本求算术平均，窗口越界按端点复制。</summary>
        /// <param name="input">源样本，非空。</param>
        /// <param name="inputCount">源样本个数，大于 0。</param>
        /// <param name="window">窗长（样本数），小于等于 1 时原样复制。</param>
        /// <returns>与输入等长的新列表；复杂度 O(inputCount * window)。</returns>
        /// <remarks>
        /// 偶数窗长无法做到零相位（会引入半个样本的群延迟，对音频无害）；
        /// 累加用 double 进行，避免长窗下的 Float32 累计误差。
        /// </remarks>
        [[nodiscard]] static Collections::List<Float32> BoxFilter(const Float32* input,
                                                                  SizeType inputCount,
                                                                  SizeType window)
        {
            Collections::List<Float32> filtered;
            filtered.Reserve(inputCount);
            if (window <= 1)
            {
                for (SizeType i = 0; i < inputCount; ++i)
                {
                    filtered.PushBack(input[i]);
                }
                return filtered;
            }

            const Int64 half = static_cast<Int64>(window / 2);
            const double scale = 1.0 / static_cast<double>(window);
            for (SizeType i = 0; i < inputCount; ++i)
            {
                const Int64 begin = static_cast<Int64>(i) - half;
                double sum = 0.0;
                for (SizeType k = 0; k < window; ++k)
                {
                    sum += static_cast<double>(input[ClampIndex(begin + static_cast<Int64>(k), inputCount)]);
                }
                filtered.PushBack(static_cast<Float32>(sum * scale));
            }
            return filtered;
        }

    public:
        /// <summary>单声道 Float32 重采样；输出长度 = <c>floor(inputCount * ratio)</c>。</summary>
        /// <param name="input">源样本首地址；为 nullptr 或 inputCount 为 0 时返回空列表。</param>
        /// <param name="inputCount">源样本个数（单声道，即帧数）。</param>
        /// <param name="ratio">目标采样率 / 源采样率，必须大于 0；非正或 NaN 时返回空列表。</param>
        /// <param name="quality">插值核；降采样时 Linear/Cubic 会先做盒式低通。</param>
        /// <returns>长度为 <c>floor(inputCount * ratio)</c> 的新列表；该值小于 1 时返回空列表。</returns>
        /// <remarks>
        /// 第 i 个输出样本对应源坐标 <c>i / ratio</c>，首样本对齐源首样本，尾样本可能不覆盖
        /// 最后一个源样本（这是"先定长度再取点"的必然结果，不额外补齐）。
        /// 三次插值可能过冲，输出不做 [-1,1] 夹取，交由后续 PcmConverter 负责饱和。
        /// </remarks>
        [[nodiscard]] static Collections::List<Float32> Resample(const Float32* input, SizeType inputCount,
                                                                 double ratio, ResampleQuality quality)
        {
            Collections::List<Float32> output;
            if (input == nullptr || inputCount == 0 || !(ratio > 0.0))
            {
                return output;
            }

            const double produced = std::floor(static_cast<double>(inputCount) * ratio);
            if (!(produced >= 1.0))
            {
                return output;
            }
            const SizeType outputCount = static_cast<SizeType>(produced);
            output.Reserve(outputCount);

            // 降采样：先低通再插值。窗口取 ceil(1/ratio)，即目标采样周期内包含的源样本数。
            const Float32* source = input;
            Collections::List<Float32> filtered;
            if (quality != ResampleQuality::Nearest && ratio < 1.0)
            {
                const double reciprocal = 1.0 / ratio;
                SizeType window = static_cast<SizeType>(std::ceil(reciprocal));
                if (window < 1)
                {
                    window = 1;
                }
                filtered = BoxFilter(input, inputCount, window);
                source = filtered.Data();
            }

            for (SizeType i = 0; i < outputCount; ++i)
            {
                const double position = static_cast<double>(i) / ratio;
                switch (quality)
                {
                    case ResampleQuality::Nearest:
                    {
                        const double clamped = ClampPosition(position, inputCount);
                        const SizeType index = ClampIndex(static_cast<Int64>(clamped + 0.5), inputCount);
                        output.PushBack(source[index]);
                        break;
                    }
                    case ResampleQuality::Cubic:
                        output.PushBack(SampleCubic(source, inputCount, position));
                        break;
                    case ResampleQuality::Linear:
                    default:
                        output.PushBack(SampleLinear(source, inputCount, position));
                        break;
                }
            }
            return output;
        }

        /// <summary>线性插值取单点：position 为源样本坐标（可为小数），越界按端点钳制。</summary>
        /// <param name="input">源样本首地址；nullptr 或 inputCount 为 0 时返回 0。</param>
        /// <param name="inputCount">源样本个数。</param>
        /// <param name="position">源坐标；小于 0 钳到 0，大于 inputCount-1 钳到末尾。</param>
        /// <returns>插值结果；单样本输入时恒返回该样本。</returns>
        /// <remarks>position 为 NaN 时按 0 处理（不返回 NaN）。插值结果不会超出两端样本的范围。</remarks>
        [[nodiscard]] static Float32 SampleLinear(const Float32* input, SizeType inputCount, double position) noexcept
        {
            if (input == nullptr || inputCount == 0)
            {
                return 0.0f;
            }
            if (inputCount == 1)
            {
                return input[0];
            }

            const double clamped = ClampPosition(position, inputCount);
            const SizeType index0 = static_cast<SizeType>(clamped);
            const SizeType index1 = (index0 + 1 < inputCount) ? index0 + 1 : index0;
            const double fraction = clamped - static_cast<double>(index0);
            const double value = static_cast<double>(input[index0]) +
                                 (static_cast<double>(input[index1]) - static_cast<double>(input[index0])) * fraction;
            return static_cast<Float32>(value);
        }

        /// <summary>Catmull-Rom 四次点插值（p[-1], p[0], p[1], p[2]），越界下标按端点复制。</summary>
        /// <param name="input">源样本首地址；nullptr 或 inputCount 为 0 时返回 0。</param>
        /// <param name="inputCount">源样本个数；少于 3 个时退化为线性插值。</param>
        /// <param name="position">源坐标；越界钳到 [0, inputCount-1]。</param>
        /// <returns>插值结果。可能超出相邻样本的范围（阶跃处过冲），不在此处夹取。</returns>
        /// <remarks>
        /// 核函数为 (1/2)(2p1 + (-p0+p2)t + (2p0-5p1+4p2-p3)t^2 + (-p0+3p1-3p2+p3)t^3)，
        /// 一阶连续、二阶不连续，故极值附近会有约 6% 的过冲；用于音频可接受，
        /// 但若下游假定 |x| 小于等于 1，必须先饱和。
        /// </remarks>
        [[nodiscard]] static Float32 SampleCubic(const Float32* input, SizeType inputCount, double position) noexcept
        {
            if (input == nullptr || inputCount == 0)
            {
                return 0.0f;
            }
            if (inputCount < 3)
            {
                return SampleLinear(input, inputCount, position);
            }

            const double clamped = ClampPosition(position, inputCount);
            const Int64 centre = static_cast<Int64>(clamped);
            const double t = clamped - static_cast<double>(centre);

            const double p0 = static_cast<double>(input[ClampIndex(centre - 1, inputCount)]);
            const double p1 = static_cast<double>(input[ClampIndex(centre, inputCount)]);
            const double p2 = static_cast<double>(input[ClampIndex(centre + 1, inputCount)]);
            const double p3 = static_cast<double>(input[ClampIndex(centre + 2, inputCount)]);

            const double t2 = t * t;
            const double t3 = t2 * t;
            const double value = 0.5 * ((2.0 * p1) + (-p0 + p2) * t +
                                        (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t2 +
                                        (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t3);
            return static_cast<Float32>(value);
        }
    };

    // ========================================================================
    //  ChannelConverter
    // ========================================================================
    /// <summary>
    /// 交错 Float32 PCM 的声道数转换。只做"按位置搬运 / 等权相加"，不做
    /// 任何声道语义解释（不区分左右、不做 Dolby 矩阵、不含 HRTF）。
    /// </summary>
    /// <remarks>
    /// 规则表（source 为源声道数，target 为目标声道数）：
    /// <list type="bullet">
    /// <item>source == target：原样复制；</item>
    /// <item>target == 1：取前两个声道的平均值（source 为 1 时直接复制）；</item>
    /// <item>target == 2：source 为 1 时两声道都复制该样本，否则取前两个声道；</item>
    /// <item>target 大于 2：source 为 1 时该样本填满所有声道（同 UpmixFromMono），
    ///       否则只有前两个声道有值，第 3 声道起置 0（不臆造环绕声内容）。</item>
    /// </list>
    /// 源声道数大于 2 时只读取前两个声道，其余声道被丢弃 —— 这是刻意的简化，
    /// 避免把中置/环绕无条件混进左右声道。需要"全声道等权混音"请用 DownmixToMono。
    /// </remarks>
    class ChannelConverter final
    {
    public:
        /// <summary>交错 PCM 声道数转换；输出帧数等于输入帧数。</summary>
        /// <param name="interleaved">交错样本首地址；nullptr 或 frameCount 为 0 时返回空列表。</param>
        /// <param name="frameCount">帧数（每帧含 sourceChannels 个样本）。</param>
        /// <param name="sourceChannels">源声道数，必须大于 0。</param>
        /// <param name="targetChannels">目标声道数，必须大于 0。</param>
        /// <returns>长度为 <c>frameCount * targetChannels</c> 的新列表；任一参数非法时为空。</returns>
        /// <remarks>不做归一化：mono→stereo 复制后总功率上升 3 dB，stereo→mono 平均后下降 3 dB。</remarks>
        [[nodiscard]] static Collections::List<Float32> Convert(const Float32* interleaved, SizeType frameCount,
                                                                UInt32 sourceChannels, UInt32 targetChannels)
        {
            Collections::List<Float32> output;
            if (interleaved == nullptr || frameCount == 0 || sourceChannels == 0 || targetChannels == 0)
            {
                return output;
            }

            const SizeType source = static_cast<SizeType>(sourceChannels);
            const SizeType target = static_cast<SizeType>(targetChannels);
            output.Reserve(frameCount * target);

            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                const Float32* samples = interleaved + frame * source;
                if (source == target)
                {
                    for (SizeType channel = 0; channel < source; ++channel)
                    {
                        output.PushBack(samples[channel]);
                    }
                }
                else if (target == 1)
                {
                    if (source == 1)
                    {
                        output.PushBack(samples[0]);
                    }
                    else
                    {
                        const double mix = (static_cast<double>(samples[0]) + static_cast<double>(samples[1])) * 0.5;
                        output.PushBack(static_cast<Float32>(mix));
                    }
                }
                else if (target == 2)
                {
                    output.PushBack(samples[0]);
                    output.PushBack((source >= 2) ? samples[1] : samples[0]);
                }
                else if (source == 1)
                {
                    for (SizeType channel = 0; channel < target; ++channel)
                    {
                        output.PushBack(samples[0]);
                    }
                }
                else
                {
                    output.PushBack(samples[0]);
                    output.PushBack(samples[1]);
                    for (SizeType channel = 2; channel < target; ++channel)
                    {
                        output.PushBack(0.0f);
                    }
                }
            }
            return output;
        }

        /// <summary>交错 Float32 混音成单声道：对每帧的全部声道等权平均。</summary>
        /// <param name="interleaved">交错样本首地址；nullptr 或 frameCount 为 0 时返回空列表。</param>
        /// <param name="frameCount">帧数。</param>
        /// <param name="channels">声道数，必须大于 0；为 1 时等价于复制。</param>
        /// <returns>长度为 <c>frameCount</c> 的新列表。</returns>
        /// <remarks>
        /// 与 Convert(target=1) 的差别：这里对全部声道等权平均（含 LFE、含环绕），
        /// Convert 只取前两个声道。全幅多声道叠加可能超过 ±1，此处不做夹取。
        /// </remarks>
        [[nodiscard]] static Collections::List<Float32> DownmixToMono(const Float32* interleaved, SizeType frameCount,
                                                                      UInt32 channels)
        {
            Collections::List<Float32> output;
            if (interleaved == nullptr || frameCount == 0 || channels == 0)
            {
                return output;
            }

            const SizeType count = static_cast<SizeType>(channels);
            const double scale = 1.0 / static_cast<double>(count);
            output.Reserve(frameCount);
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                const Float32* samples = interleaved + frame * count;
                double sum = 0.0;
                for (SizeType channel = 0; channel < count; ++channel)
                {
                    sum += static_cast<double>(samples[channel]);
                }
                output.PushBack(static_cast<Float32>(sum * scale));
            }
            return output;
        }

        /// <summary>单声道扩展成 targetChannels 路交错：同一帧的所有声道取相同样本。</summary>
        /// <param name="mono">单声道样本首地址；nullptr 或 frameCount 为 0 时返回空列表。</param>
        /// <param name="frameCount">帧数。</param>
        /// <param name="targetChannels">目标声道数，必须大于 0。</param>
        /// <returns>长度为 <c>frameCount * targetChannels</c> 的新列表。</returns>
        /// <remarks>纯复制，不做衰减：把单声道铺到 N 路后总能量是 N 倍，播放端需自己降增益。</remarks>
        [[nodiscard]] static Collections::List<Float32> UpmixFromMono(const Float32* mono, SizeType frameCount,
                                                                      UInt32 targetChannels)
        {
            Collections::List<Float32> output;
            if (mono == nullptr || frameCount == 0 || targetChannels == 0)
            {
                return output;
            }

            const SizeType target = static_cast<SizeType>(targetChannels);
            output.Reserve(frameCount * target);
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                for (SizeType channel = 0; channel < target; ++channel)
                {
                    output.PushBack(mono[frame]);
                }
            }
            return output;
        }
    };

    // ========================================================================
    //  PcmConverter
    // ========================================================================
    /// <summary>
    /// 定点 PCM 与 Float32 [-1,1] 之间的逐样本互转。全部为小端字节序，
    /// 手工拼字节而不依赖宿主字节序，因此在大小端平台上行为一致。
    /// </summary>
    /// <remarks>
    /// 满幅口径：16 位除以 32768（不是 32767），24 位除以 8388608。好处是负满幅
    /// -32768 / -8388608 精确等于 -1.0，且 16 位往返严格无损；代价是 +1.0 不可达，
    /// 正向最大值为 32767/32768 = 0.99997（24 位为 0.99999988）。
    /// 反向转换统一"四舍五入 + 饱和"：超出 [-1,1] 的输入先夹取，因此上位机
    /// 传来的 Float32 即使越界也不会回绕成反相噪声。
    /// </remarks>
    class PcmConverter final
    {
    private:
        /// <summary>把 double 四舍五入并夹到 [lower, upper]。</summary>
        /// <param name="value">待取整的实数。</param>
        /// <param name="lower">下界（含）。</param>
        /// <param name="upper">上界（含）。</param>
        /// <returns>合法整数值。</returns>
        [[nodiscard]] static Int32 RoundAndClamp(double value, Int32 lower, Int32 upper) noexcept
        {
            const double rounded = std::round(value);
            if (rounded <= static_cast<double>(lower))
            {
                return lower;
            }
            if (rounded >= static_cast<double>(upper))
            {
                return upper;
            }
            return static_cast<Int32>(rounded);
        }

        /// <summary>把单个 Float32 夹到 [-1,1] 再放大 scale 倍；scale 为 2 的幂时无精度损失。</summary>
        /// <param name="sample">输入样本。</param>
        /// <param name="scale">放大倍数（32768 或 8388608）。</param>
        /// <returns>未取整的定标值；NaN 归零。</returns>
        [[nodiscard]] static double ScaleSaturated(Float32 sample, double scale) noexcept
        {
            double value = static_cast<double>(sample);
            if (!(value == value))   // NaN
            {
                return 0.0;
            }
            if (value > 1.0)
            {
                value = 1.0;
            }
            else if (value < -1.0)
            {
                value = -1.0;
            }
            return value * scale;
        }

    public:
        /// <summary>16 位小端交错样本转 Float32 [-1,1]，除以 32768。</summary>
        /// <param name="samples">16 位样本首地址；nullptr 或 count 为 0 时返回空列表。</param>
        /// <param name="count">样本个数（含全部声道，即 frameCount * channels）。</param>
        /// <returns>长度等于 count 的新列表；-32768 映射为 -1.0，32767 映射为 0.99997。</returns>
        /// <remarks>转换是精确的（除以 2 的幂只是改指数），不引入舍入误差。</remarks>
        [[nodiscard]] static Collections::List<Float32> FromInt16(const Int16* samples, SizeType count)
        {
            Collections::List<Float32> output;
            if (samples == nullptr || count == 0)
            {
                return output;
            }

            output.Reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                output.PushBack(static_cast<Float32>(static_cast<double>(samples[i]) / 32768.0));
            }
            return output;
        }

        /// <summary>Float32 转 16 位小端，四舍五入并夹到 [-32768, 32767]。</summary>
        /// <param name="samples">Float32 样本首地址；nullptr 或 count 为 0 时返回空列表。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>长度等于 count 的新列表；NaN 输出 0，越界输入饱和而非回绕。</returns>
        /// <remarks>与 FromInt16 互逆：16 位整数往返后逐样本完全相等。</remarks>
        [[nodiscard]] static Collections::List<Int16> ToInt16(const Float32* samples, SizeType count)
        {
            Collections::List<Int16> output;
            if (samples == nullptr || count == 0)
            {
                return output;
            }

            output.Reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                const double scaled = ScaleSaturated(samples[i], 32768.0);
                output.PushBack(static_cast<Int16>(RoundAndClamp(scaled, -32768, 32767)));
            }
            return output;
        }

        /// <summary>24 位小端字节流转 Float32，按 2^23 归一化。</summary>
        /// <param name="bytes">字节流首地址；nullptr 或 byteCount 小于 3 时返回空列表。</param>
        /// <param name="byteCount">字节数；不是 3 的倍数时末尾不足一个样本的字节被忽略。</param>
        /// <returns>样本个数为 <c>byteCount / 3</c> 的新列表。</returns>
        /// <remarks>符号扩展后除以 8388608：0x800000 → -1.0，0x7FFFFF → 0.99999988。</remarks>
        [[nodiscard]] static Collections::List<Float32> FromInt24(const UInt8* bytes, SizeType byteCount)
        {
            Collections::List<Float32> output;
            if (bytes == nullptr || byteCount < 3)
            {
                return output;
            }

            const SizeType sampleCount = byteCount / 3;
            output.Reserve(sampleCount);
            for (SizeType i = 0; i < sampleCount; ++i)
            {
                const UInt8* source = bytes + i * 3;
                Int32 raw = static_cast<Int32>(source[0]) |
                            (static_cast<Int32>(source[1]) << 8) |
                            (static_cast<Int32>(source[2]) << 16);
                if ((raw & 0x800000) != 0)
                {
                    raw -= 0x1000000;   // 24 位符号扩展到 32 位
                }
                output.PushBack(static_cast<Float32>(static_cast<double>(raw) / 8388608.0));
            }
            return output;
        }

        /// <summary>Float32 转 24 位小端，四舍五入并夹到 [-8388608, 8388607]。</summary>
        /// <param name="samples">Float32 样本首地址；nullptr 或 count 为 0 时返回空列表。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>长度为 <c>count * 3</c> 的字节流。</returns>
        /// <remarks>
        /// 输入 +1.0 无法用 24 位有符号数表示（最大 0.99999988），会被饱和到 0x7FFFFF，
        /// 因此往返误差在正满幅处为 1 LSB（约 1.19e-7）；其余样本往返误差不超过半个 LSB。
        /// </remarks>
        [[nodiscard]] static Collections::List<UInt8> ToInt24(const Float32* samples, SizeType count)
        {
            Collections::List<UInt8> output;
            if (samples == nullptr || count == 0)
            {
                return output;
            }

            output.Reserve(count * 3);
            for (SizeType i = 0; i < count; ++i)
            {
                const double scaled = ScaleSaturated(samples[i], 8388608.0);
                const Int32 value = RoundAndClamp(scaled, -8388608, 8388607);
                const UInt32 raw = static_cast<UInt32>(value) & 0xFFFFFFu;
                output.PushBack(static_cast<UInt8>(raw & 0xFFu));
                output.PushBack(static_cast<UInt8>((raw >> 8) & 0xFFu));
                output.PushBack(static_cast<UInt8>((raw >> 16) & 0xFFu));
            }
            return output;
        }
    };

#if ASL_ENABLE_MEDIA
    // ========================================================================
    //  WaveFormatConverter
    // ========================================================================
    /// <summary>
    /// 以 16 位交错 PCM 为公共交换格式的整体格式转换（采样率 + 声道数一次完成）。
    /// 内部流水线：Int16 → Float32 → 声道转换 → 逐声道重采样 → 重新交错 → Int16。
    /// </summary>
    /// <remarks>
    /// 顺序固定为"先声道后采样率"，理由与后果：
    /// <list type="bullet">
    /// <item>先降混/扩声可以只对目标声道数做重采样，计算量从
    ///       <c>frameCount * sourceChannels * 核长度</c> 降到
    ///       <c>frameCount * targetChannels * 核长度</c>，多声道源收益明显；</item>
    /// <item>降混与线性插值都是线性算子，理论上可交换，所以两条路径的数值结果相同；
    ///       只有中间结果被 Int16 夹取时才会出现差异 —— 本流水线全程用 Float32 中间量，
    ///       只在最后夹一次，因此差别可忽略；</item>
    /// <item>反过来先重采样再降混会先产生更多中间样本（升采样时尤其浪费），故不采用。</item>
    /// </list>
    /// 其余近似性（盒式低通、线性/三次插值、+1.0 饱和）与 WaveResampler /
    /// PcmConverter 完全一致，见各自的类注释。
    /// </remarks>
    class WaveFormatConverter final
    {
    public:
        /// <summary>一次完成采样率与声道数转换，输入输出均为 16 位交错 PCM。</summary>
        /// <param name="interleaved">源交错样本首地址；nullptr 或 frameCount 为 0 时返回空列表。</param>
        /// <param name="frameCount">源帧数（每帧含 source.Channels 个样本）。</param>
        /// <param name="source">源格式，只用 Channels 与 SampleRate（用 IsValid 校验）；</param>
        /// <param name="target">目标格式，只用 Channels 与 SampleRate；</param>
        /// <param name="quality">重采样质量，默认线性插值。</param>
        /// <returns>
        /// 目标格式的交错 Int16 样本，帧数为 <c>floor(frameCount * target.SampleRate / source.SampleRate)</c>；
        /// 采样率相同时帧数不变。任一格式非法时返回空列表。
        /// </returns>
        /// <remarks>
        /// 位深不在本函数职责内（输入输出都是 16 位）；若 target.BitsPerSample 不是 16，
        /// 该字段被忽略 —— 需要 24/32 位请配合 PcmConverter 使用。
        /// 输出帧数由整数运算与 floor 决定，不与输入帧数做任何取整补偿，因此
        /// 分多段连续转换时每段会各丢不足 1 帧（总长可能比整段转换少几帧）。
        /// </remarks>
        [[nodiscard]] static Collections::List<Int16> Convert(const Int16* interleaved, SizeType frameCount,
                                                              const WaveFormat& source, const WaveFormat& target,
                                                              ResampleQuality quality = ResampleQuality::Linear)
        {
            Collections::List<Int16> output;
            if (interleaved == nullptr || frameCount == 0 || !source.IsValid() || !target.IsValid())
            {
                return output;
            }

            // 1) Int16 → Float32（全部声道，按源交错布局）
            const SizeType sourceTotal = frameCount * static_cast<SizeType>(source.Channels);
            const Collections::List<Float32> decoded = PcmConverter::FromInt16(interleaved, sourceTotal);

            // 2) 声道数转换（仍保持交错布局）
            const Collections::List<Float32> remixed = ChannelConverter::Convert(decoded.Data(), frameCount,
                                                                                 source.Channels, target.Channels);
            const SizeType channelCount = static_cast<SizeType>(target.Channels);
            if (remixed.IsEmpty() || channelCount == 0)
            {
                return output;
            }

            const double ratio = static_cast<double>(target.SampleRate) / static_cast<double>(source.SampleRate);

            // 3) 采样率不变时直接回写，避免无谓的取整与逐声道拆解
            if (!(ratio > 0.0) || source.SampleRate == target.SampleRate)
            {
                return PcmConverter::ToInt16(remixed.Data(), remixed.Count());
            }

            const double produced = std::floor(static_cast<double>(frameCount) * ratio);
            if (!(produced >= 1.0))
            {
                return output;
            }
            const SizeType outputFrames = static_cast<SizeType>(produced);

            // 4) 逐声道重采样，再按目标布局重新交错
            Collections::List<Float32> resampled;
            resampled.Reserve(outputFrames * channelCount);
            for (SizeType i = 0; i < outputFrames * channelCount; ++i)
            {
                resampled.PushBack(0.0f);
            }

            Collections::List<Float32> mono;
            mono.Reserve(frameCount);
            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                mono.Clear();
                for (SizeType frame = 0; frame < frameCount; ++frame)
                {
                    mono.PushBack(remixed[frame * channelCount + channel]);
                }

                const Collections::List<Float32> channelData =
                    WaveResampler::Resample(mono.Data(), frameCount, ratio, quality);
                const SizeType channelFrames = (channelData.Count() < outputFrames) ? channelData.Count() : outputFrames;
                for (SizeType frame = 0; frame < channelFrames; ++frame)
                {
                    resampled[frame * channelCount + channel] = channelData[frame];
                }
            }

            // 5) 回写 16 位（含饱和）
            return PcmConverter::ToInt16(resampled.Data(), resampled.Count());
        }

        /// <summary>只改采样率，保持交错布局与声道数不变。</summary>
        /// <param name="interleaved">源交错样本首地址；nullptr 或 frameCount 为 0 时返回空列表。</param>
        /// <param name="frameCount">源帧数。</param>
        /// <param name="channels">声道数，必须大于 0。</param>
        /// <param name="sourceRate">源采样率（Hz），必须大于 0。</param>
        /// <param name="targetRate">目标采样率（Hz），必须大于 0。</param>
        /// <param name="quality">重采样质量，默认线性插值。</param>
        /// <returns>帧数为 <c>floor(frameCount * targetRate / sourceRate)</c> 的交错 Int16 样本。</returns>
        /// <remarks>
        /// 内部用一个只填 Channels / SampleRate / BitsPerSample 的最小 WaveFormat
        /// （FormatTag 置 1 表示 PCM，ByteRate / BlockAlign 留 0）转调 Convert。
        /// 逐声道独立重采样，声道间相位一致（同一 position 序列），不会破坏立体声成像。
        /// </remarks>
        [[nodiscard]] static Collections::List<Int16> ConvertSampleRate(const Int16* interleaved, SizeType frameCount,
                                                                        UInt32 channels, UInt32 sourceRate,
                                                                        UInt32 targetRate,
                                                                        ResampleQuality quality = ResampleQuality::Linear)
        {
            Collections::List<Int16> output;
            if (interleaved == nullptr || frameCount == 0 || channels == 0 || sourceRate == 0 || targetRate == 0)
            {
                return output;
            }

            WaveFormat source;
            source.FormatTag = 1;
            source.Channels = static_cast<UInt16>(channels);
            source.SampleRate = sourceRate;
            source.BitsPerSample = 16;

            WaveFormat target = source;
            target.SampleRate = targetRate;

            return Convert(interleaved, frameCount, source, target, quality);
        }
    };
#endif  // ASL_ENABLE_MEDIA
}  // namespace ASL::Media
