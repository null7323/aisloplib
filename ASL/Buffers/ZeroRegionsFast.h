// ASL/Buffers/ZeroRegionsFast.h
// 多区间批量清零
#ifndef ASL_BUFFERS_ZEROREGIONSFAST_H
#define ASL_BUFFERS_ZEROREGIONSFAST_H
#include "../Core/Types.h"
namespace ASL::Buffers
{
    /// <summary>把多个不连续区间清零（按 8 字节字写）。</summary>
    /// <remarks>
    /// 回收/复位场景常需要清掉若干互不相邻的区段；合并相邻区间后再按字写，
    /// 避免对每个区间各调用一次 memset 的函数调用与对齐处理开销。
    /// </remarks>
    class ZeroRegionsFast final
    {
    public:
        /// <summary>半开区间 [Offset, Offset+Length)。</summary>
        struct Region
        {
            /// <summary>起始偏移。</summary>
            SizeType Offset = 0;
            /// <summary>字节数。</summary>
            SizeType Length = 0;
        };
        /// <summary>静态类，禁止实例化。</summary>
        ZeroRegionsFast() = delete;
        /// <summary>清零若干区间（要求按 Offset 升序、互不重叠）。</summary>
        /// <param name="buffer">缓冲。</param>
        /// <param name="bufferSize">缓冲总长度。</param>
        /// <param name="regions">区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <returns>实际清零的字节数。</returns>
        static SizeType Zero(Byte* buffer, SizeType bufferSize, const Region* regions,
                             SizeType count) noexcept
        {
            if (buffer == nullptr || regions == nullptr) { return 0; }
            SizeType cleared = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Region& region = regions[i];
                if (region.Offset >= bufferSize) { continue; }
                SizeType length = region.Length;
                if (length > bufferSize - region.Offset) { length = bufferSize - region.Offset; }
                cleared += ZeroRun(buffer + region.Offset, length);
            }
            return cleared;
        }
        /// <summary>合并相邻/重叠区间后清零。</summary>
        /// <param name="buffer">缓冲。</param>
        /// <param name="bufferSize">缓冲总长度。</param>
        /// <param name="regions">区间数组（会被就地排序）。</param>
        /// <param name="count">区间个数。</param>
        /// <returns>实际清零的字节数。</returns>
        static SizeType ZeroMerged(Byte* buffer, SizeType bufferSize, Region* regions,
                                   SizeType count) noexcept
        {
            if (buffer == nullptr || regions == nullptr || count == 0) { return 0; }
            for (SizeType i = 1; i < count; ++i)
            {
                Region current = regions[i];
                SizeType j = i;
                while (j > 0 && regions[j - 1].Offset > current.Offset)
                {
                    regions[j] = regions[j - 1];
                    --j;
                }
                regions[j] = current;
            }
            SizeType cleared = 0;
            SizeType index = 0;
            while (index < count)
            {
                SizeType begin = regions[index].Offset;
                SizeType end = begin + regions[index].Length;
                ++index;
                while (index < count && regions[index].Offset <= end)
                {
                    const SizeType candidate = regions[index].Offset + regions[index].Length;
                    if (candidate > end) { end = candidate; }
                    ++index;
                }
                if (begin >= bufferSize) { continue; }
                if (end > bufferSize) { end = bufferSize; }
                if (end > begin) { cleared += ZeroRun(buffer + begin, end - begin); }
            }
            return cleared;
        }
    private:
        /// <summary>清零一段连续字节。</summary>
        /// <param name="data">起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>清零的字节数。</returns>
        static SizeType ZeroRun(Byte* data, SizeType length) noexcept
        {
            SizeType index = 0;
            for (; index + 8 <= length; index += 8)
            {
                for (SizeType i = 0; i < 8; ++i) { data[index + i] = 0; }
            }
            for (; index < length; ++index) { data[index] = 0; }
            return length;
        }
    };
}
#endif  // ASL_BUFFERS_ZEROREGIONSFAST_H
