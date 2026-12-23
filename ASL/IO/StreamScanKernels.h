// ASL/IO/StreamScanKernels.h
// 字节流扫描内核
#ifndef ASL_IO_STREAMSCANKERNELS_H
#define ASL_IO_STREAMSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>字节流扫描内核工具。</summary>
    class StreamScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StreamScanKernels() = delete;
        /// <summary>统计指定字节出现次数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">目标字节。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountByte(const UInt8* data, SizeType length, UInt8 value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < length; ++i) { if (data[i] == value) { ++total; } }
            return total;
        }
        /// <summary>查找字节首次出现位置。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">目标字节。</param>
        /// <returns>下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindByte(const UInt8* data, SizeType length, UInt8 value) noexcept
        {
            if (data == nullptr) { return InvalidIndex; }
            for (SizeType i = 0; i < length; ++i) { if (data[i] == value) { return i; } }
            return InvalidIndex;
        }
        /// <summary>查找字节序列首次出现位置。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="needle">模式字节。</param>
        /// <param name="needleLength">模式长度。</param>
        /// <returns>下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindSequence(const UInt8* data, SizeType length,
                                                     const UInt8* needle, SizeType needleLength) noexcept
        {
            if (needleLength == 0) { return 0; }
            if (data == nullptr || needle == nullptr || needleLength > length) { return InvalidIndex; }
            for (SizeType i = 0; i + needleLength <= length; ++i)
            {
                SizeType k = 0;
                while (k < needleLength && data[i + k] == needle[k]) { ++k; }
                if (k == needleLength) { return i; }
            }
            return InvalidIndex;
        }
        /// <summary>从指定位置跳过 ASCII 空白。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>首个非空白下标。</returns>
        [[nodiscard]] static SizeType SkipWhitespace(const UInt8* data, SizeType length,
                                                       SizeType start) noexcept
        {
            if (data == nullptr || start > length) { return start; }
            SizeType index = start;
            while (index < length &&
                   (data[index] == ' ' || data[index] == '\t' ||
                    data[index] == '\r' || data[index] == '\n')) { ++index; }
            return index;
        }
        /// <summary>按小端序读取 32 位无符号整数。</summary>
        /// <param name="data">至少 4 字节输入。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 ReadUInt32LE(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_IO_STREAMSCANKERNELS_H
