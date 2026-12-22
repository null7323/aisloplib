// ASL/Algorithms/DeinterleaveChannelsFast.h
// 声道解交织
#ifndef ASL_ALGORITHMS_DEINTERLEAVECHANNELSFAST_H
#define ASL_ALGORITHMS_DEINTERLEAVECHANNELSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把交织布局拆回分离声道。</summary>
    /// <remarks>
    /// 与 InterleaveChannelsFast 互为逆操作：帧优先读取，第 channel 个样本写进
    /// 第 channel 条声道。任一目标指针为空时整体放弃写入，保持数据一致。
    /// </remarks>
    class DeinterleaveChannelsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DeinterleaveChannelsFast() = delete;
        /// <summary>拆分全部分帧。</summary>
        /// <param name="channels">各声道目标指针数组，长度不小于 channelCount。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="source">交织源数据，长度不小于 channelCount * frameCount。</param>
        /// <param name="frameCount">每声道帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Deinterleave(Float32* const* channels, SizeType channelCount,
                                     const Float32* source, SizeType frameCount) noexcept
        {
            if (channels == nullptr || source == nullptr || channelCount == 0) { return 0; }
            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                if (channels[channel] == nullptr) { return 0; }
            }
            SizeType consumed = 0;
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    channels[channel][frame] = source[consumed];
                    ++consumed;
                }
            }
            return consumed;
        }
        /// <summary>双声道拆分。</summary>
        /// <param name="left">左声道目标数组，长度不小于 frameCount。</param>
        /// <param name="right">右声道目标数组，长度不小于 frameCount。</param>
        /// <param name="source">交织源数据，长度不小于 2 * frameCount。</param>
        /// <param name="frameCount">帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Stereo(Float32* left, Float32* right, const Float32* source,
                               SizeType frameCount) noexcept
        {
            if (left == nullptr || right == nullptr || source == nullptr) { return 0; }
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                left[frame] = source[2 * frame];
                right[frame] = source[2 * frame + 1];
            }
            return 2 * frameCount;
        }
        /// <summary>只拆分一段帧区间（便于分块处理）。</summary>
        /// <param name="channels">各声道目标指针数组。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="source">交织源数据。</param>
        /// <param name="firstFrame">本块在目标声道中的起始帧下标。</param>
        /// <param name="frameCount">本块帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Block(Float32* const* channels, SizeType channelCount,
                              const Float32* source, SizeType firstFrame,
                              SizeType frameCount) noexcept
        {
            if (channels == nullptr || source == nullptr || channelCount == 0) { return 0; }
            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                if (channels[channel] == nullptr) { return 0; }
            }
            SizeType consumed = 0;
            for (SizeType offset = 0; offset < frameCount; ++offset)
            {
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    channels[channel][firstFrame + offset] = source[consumed];
                    ++consumed;
                }
            }
            return consumed;
        }
    };
}
#endif  // ASL_ALGORITHMS_DEINTERLEAVECHANNELSFAST_H
