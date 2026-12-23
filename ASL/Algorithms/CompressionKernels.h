// ASL/Algorithms/CompressionKernels.h
// 游程编码与压缩内核
#ifndef ASL_ALGORITHMS_COMPRESSIONKERNELS_H
#define ASL_ALGORITHMS_COMPRESSIONKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>游程编码与压缩内核工具。</summary>
    class CompressionKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CompressionKernels() = delete;
        /// <summary>字节游程编码为 (值, 数量) 对（单段最多 255）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="count">字节数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">输出容量。</param>
        /// <param name="written">写入字节数。</param>
        /// <returns>容量足够返回 true。</returns>
        [[nodiscard]] static bool RleEncode(const UInt8* data, SizeType count,
                                            UInt8* output, SizeType capacity,
                                            SizeType& written) noexcept
        {
            written = 0;
            if (count > 0 && (data == nullptr || output == nullptr)) { return false; }
            SizeType i = 0;
            while (i < count)
            {
                const UInt8 value = data[i];
                SizeType run = 1;
                while (i + run < count && data[i + run] == value && run < 255) { ++run; }
                if (written + 2 > capacity) { written = 0; return false; }
                output[written++] = value;
                output[written++] = static_cast<UInt8>(run);
                i += run;
            }
            return true;
        }
        /// <summary>解码游程对。</summary>
        /// <param name="pairs">输入字节对。</param>
        /// <param name="pairBytes">输入字节数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">输出容量。</param>
        /// <param name="written">写入字节数。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool RleDecode(const UInt8* pairs, SizeType pairBytes,
                                            UInt8* output, SizeType capacity,
                                            SizeType& written) noexcept
        {
            written = 0;
            if ((pairBytes % 2u) != 0u) { return false; }
            for (SizeType i = 0; i < pairBytes; i += 2)
            {
                const UInt8 value = pairs[i];
                const SizeType run = pairs[i + 1];
                if (run == 0 || written + run > capacity) { written = 0; return false; }
                for (SizeType k = 0; k < run; ++k) { output[written++] = value; }
            }
            return true;
        }
        /// <summary>有序数组原地去重。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>去重后个数。</returns>
        static SizeType DedupSorted(const Int32* data, SizeType count, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || count == 0) { return 0; }
            SizeType used = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (used == 0 || output[used - 1] != data[i]) { output[used++] = data[i]; }
            }
            return used;
        }
        /// <summary>压缩掉所有 0 元素。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>输出个数。</returns>
        static SizeType CompactNonZero(const Int32* data, SizeType count, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            SizeType used = 0;
            for (SizeType i = 0; i < count; ++i) { if (data[i] != 0) { output[used++] = data[i]; } }
            return used;
        }
        /// <summary>统计字节序列中相等相邻段的个数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="count">字节数。</param>
        /// <returns>游程段数；空输入返回 0。</returns>
        [[nodiscard]] static SizeType CountRuns(const UInt8* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType runs = 1;
            for (SizeType i = 1; i < count; ++i) { if (data[i] != data[i - 1]) { ++runs; } }
            return runs;
        }
    };
}
#endif  // ASL_ALGORITHMS_COMPRESSIONKERNELS_H
