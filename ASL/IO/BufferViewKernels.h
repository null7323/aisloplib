// ASL/IO/BufferViewKernels.h
// 字节缓冲扫描与区间复制内核
#ifndef ASL_IO_BUFFERVIEWKERNELS_H
#define ASL_IO_BUFFERVIEWKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>字节缓冲扫描与区间复制内核内核。</summary>
    class BufferViewKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BufferViewKernels() = delete;
        /// <summary>查找首个匹配字节。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="needle">目标字节。</param>
        /// <returns>下标，未找到返回 length。</returns>
        [[nodiscard]] static SizeType FindByte(const UInt8* data, SizeType length, UInt8 needle) noexcept
        {
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == needle) { return i; }
            }
            return length;
        }
        /// <summary>查找字节子序列。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="needle">目标序列。</param>
        /// <param name="needleLength">目标长度。</param>
        /// <returns>起始下标，未找到返回 length。</returns>
        [[nodiscard]] static SizeType FindSequence(const UInt8* data, SizeType length, const UInt8* needle, SizeType needleLength) noexcept
        {
            if (needleLength == 0 || needleLength > length) { return length; }
            for (SizeType i = 0; i + needleLength <= length; ++i)
            {
                SizeType k = 0;
                while (k < needleLength && data[i + k] == needle[k]) { ++k; }
                if (k == needleLength) { return i; }
            }
            return length;
        }
        /// <summary>统计目标字节出现次数。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="needle">目标字节。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountByte(const UInt8* data, SizeType length, UInt8 needle) noexcept
        {
            SizeType count = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == needle) { ++count; }
            }
            return count;
        }
        /// <summary>安全复制字节区间。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="start">起始下标。</param>
        /// <param name="length">复制长度。</param>
        /// <param name="output">目标数组。</param>
        /// <param name="capacity">目标容量。</param>
        /// <returns>实际复制字节数，越界返回 0。</returns>
        static SizeType CopyRange(const UInt8* source, SizeType start, SizeType length, UInt8* output, SizeType capacity) noexcept
        {
            if (start > length || length - start > capacity) { return 0; }
            const SizeType count = length - start;
            for (SizeType i = 0; i < count; ++i) { output[i] = source[start + i]; }
            return count;
        }
    };
}
#endif  // ASL_IO_BUFFERVIEWKERNELS_H
