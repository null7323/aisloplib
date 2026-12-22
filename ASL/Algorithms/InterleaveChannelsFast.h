// ASL/Algorithms/InterleaveChannelsFast.h
// 声道交织
#ifndef ASL_ALGORITHMS_INTERLEAVECHANNELSFAST_H
#define ASL_ALGORITHMS_INTERLEAVECHANNELSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把分离声道的样本交织成一帧挨一帧的布局。</summary>
    /// <remarks>
    /// 输出顺序为帧优先：同一帧的所有声道相邻，这是绝大多数音频设备要求的
    /// 交织格式。任一通道指针为空时整体放弃写入，避免只写一半造成的错位。
    /// </remarks>
    class InterleaveChannelsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InterleaveChannelsFast() = delete;
        /// <summary>交织全部分帧。</summary>
        /// <param name="destination">目标数组，长度不小于 channelCount * frameCount。</param>
        /// <param name="channels">各声道起始指针数组，长度不小于 channelCount。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="frameCount">每声道帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Interleave(Float32* destination, const Float32* const* channels,
                                   SizeType channelCount, SizeType frameCount) noexcept
        {
            if (destination == nullptr || channels == nullptr || channelCount == 0) { return 0; }
            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                if (channels[channel] == nullptr) { return 0; }
            }
            SizeType written = 0;
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    destination[written] = channels[channel][frame];
                    ++written;
                }
            }
            return written;
        }
        /// <summary>双声道交织。</summary>
        /// <param name="destination">目标数组，长度不小于 2 * frameCount。</param>
        /// <param name="left">左声道。</param>
        /// <param name="right">右声道。</param>
        /// <param name="frameCount">帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Stereo(Float32* destination, const Float32* left, const Float32* right,
                               SizeType frameCount) noexcept
        {
            if (destination == nullptr || left == nullptr || right == nullptr) { return 0; }
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                destination[2 * frame] = left[frame];
                destination[2 * frame + 1] = right[frame];
            }
            return 2 * frameCount;
        }
        /// <summary>只交织一段帧区间（便于分块处理）。</summary>
        /// <param name="destination">目标数组，长度不小于 channelCount * frameCount。</param>
        /// <param name="channels">各声道起始指针数组。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="firstFrame">本块起始帧下标。</param>
        /// <param name="frameCount">本块帧数。</param>
        /// <returns>写入的样本总数。</returns>
        static SizeType Block(Float32* destination, const Float32* const* channels,
                              SizeType channelCount, SizeType firstFrame,
                              SizeType frameCount) noexcept
        {
            if (destination == nullptr || channels == nullptr || channelCount == 0) { return 0; }
            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                if (channels[channel] == nullptr) { return 0; }
            }
            SizeType written = 0;
            for (SizeType offset = 0; offset < frameCount; ++offset)
            {
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    destination[written] = channels[channel][firstFrame + offset];
                    ++written;
                }
            }
            return written;
        }
    };
}
#endif  // ASL_ALGORITHMS_INTERLEAVECHANNELSFAST_H
