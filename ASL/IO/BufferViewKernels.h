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

        public:
        /// <summary>Murmur3 64 位雪崩混合（无分支、无随机访问）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>混合后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 value) noexcept
        {
            value ^= value >> 33;
            value *= 0xFF51AFD7ED558CCDull;
            value ^= value >> 33;
            value *= 0xC4CEB9FE1A85EC53ull;
            return value ^ (value >> 33);
        }

        /// <summary>32 位整数扩位混合（低位分辨率友好）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>混合后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Mix32(UInt32 value) noexcept
        {
            UInt64 v = static_cast<UInt64>(value) * 0x9E3779B97F4A7C15ull;
            v = (v ^ (v >> 30)) * 0xBF58476D1CE4E5B9ull;
            return v ^ (v >> 27);
        }

        /// <summary>顺序敏感哈希组合（黄金比例混合）。</summary>
        /// <param name="seed">已有哈希。</param>
        /// <param name="value">待混入的值。</param>
        /// <returns>组合后的哈希。</returns>
        [[nodiscard]] static UInt64 CombineHash(UInt64 seed, UInt64 value) noexcept
        {
            return Mix64(seed ^ (value + 0x9E3779B97F4A7C15ull + (seed << 6) + (seed >> 2)));
        }

        /// <summary>短字节序列快速非密码学指纹（FNV-1a + 末尾雪崩）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">可选种子。</param>
        /// <returns>64 位指纹；空输入返回种子混合值。</returns>
        [[nodiscard]] static UInt64 HashBytesLite(const UInt8* data, SizeType length, UInt64 seed = 0) noexcept
        {
            UInt64 hash = seed == 0 ? 0xCBF29CE484222325ull : seed;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    hash = (hash ^ static_cast<UInt64>(data[i])) * 0x100000001B3ull;
                }
            }
            return Mix64(hash);
        }

        /// <summary>以空字符结尾字符串的快速指纹。</summary>
        /// <param name="text">输入 C 字符串，可为 nullptr。</param>
        /// <returns>64 位指纹。</returns>
        [[nodiscard]] static UInt64 HashStringLite(const char* text) noexcept
        {
            if (text == nullptr) { return Mix64(0xCBF29CE484222325ull); }
            UInt64 hash = 0xCBF29CE484222325ull;
            for (const char* cursor = text; *cursor != '\0'; ++cursor)
            {
                hash = (hash ^ static_cast<UInt64>(static_cast<unsigned char>(*cursor))) * 0x100000001B3ull;
            }
            return Mix64(hash);
        }

    };
}
#endif  // ASL_IO_BUFFERVIEWKERNELS_H
