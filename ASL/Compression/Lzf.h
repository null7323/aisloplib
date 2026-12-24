// ============================================================================
//  ASL/Compression/Lzf.h
//  LZF（liblzf）块压缩：LZ77 + 16 位哈希，13 位窗口、最长 264 字节匹配。
//
//  流格式（与 liblzf 一致）
//  --------------------------------------------------------------------------
//  * 控制字节 c < 32：其后跟 c+1 个原文字节；
//  * c >= 32：低 5 位是距离高 5 位、高 3 位是长度码 len = c >> 5；
//    len == 7 时再读一字节并累加；随后一字节给出距离低 8 位；
//    距离 = (((c & 0x1f) << 8) | 低字节) + 1，复制 len+2 个字节（可重叠）。
//
//  压缩端为贪心匹配（匹配长度 >= 3），哈希表记录 3 字节前缀的最近位置；
//  解压端严格校验截断、越界回引用与期望长度。
// ============================================================================
#ifndef ASL_COMPRESSION_LZF_H
#define ASL_COMPRESSION_LZF_H

#include "../Core/Types.h"
#include "../Collections/List.h"

#include <utility>

namespace ASL::Compression
{
    /// <summary>LZF 块压缩器。</summary>
    class Lzf final
    {
    public:
        /// <summary>窗口大小（最大回引用距离）。</summary>
        static constexpr SizeType MaxOffset = 8192;
        /// <summary>单次匹配最大长度。</summary>
        static constexpr SizeType MaxMatch = 264;
        /// <summary>最小可编码匹配长度。</summary>
        static constexpr SizeType MinMatch = 3;
        /// <summary>哈希表槽位数量。</summary>
        static constexpr SizeType HashSize = 1u << 16;

        /// <summary>压缩数据。</summary>
        /// <param name="data">输入指针（可为空，长度须为 0）。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="output">输出缓冲（会先清空）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Compress(const void* data, SizeType length, Collections::List<Byte>& output)
        {
            output.Clear();
            output.Reserve(length);
            if (data == nullptr && length != 0) { return false; }
            const Byte* bytes = static_cast<const Byte*>(data);
            if (length == 0) { return true; }

            // 哈希表存"位置 + 1"，0 表示空槽
            Collections::List<UInt32> table;
            table.Reserve(HashSize);
            for (SizeType index = 0; index < HashSize; ++index) { table.PushBack(0); }

            Collections::List<Byte> literals;
            const auto flushLiterals = [&output, &literals]()
            {
                SizeType start = 0;
                while (start < literals.Count())
                {
                    const SizeType count = literals.Count() - start < 32
                                               ? literals.Count() - start
                                               : 32;
                    output.PushBack(static_cast<Byte>(count - 1));
                    for (SizeType index = 0; index < count; ++index)
                    {
                        output.PushBack(literals[start + index]);
                    }
                    start += count;
                }
                literals.Clear();
            };

            SizeType position = 0;
            while (position + 2 < length)
            {
                const UInt32 hash = Hash(bytes, position);
                const UInt32 reference = table[hash];
                table[hash] = static_cast<UInt32>(position + 1);
                SizeType matchLength = 0;
                if (reference != 0)
                {
                    const SizeType referencePosition = static_cast<SizeType>(reference) - 1;
                    if (referencePosition < position &&
                        position - referencePosition - 1 < MaxOffset)
                    {
                        const SizeType limit = length - position < MaxMatch
                                                   ? length - position
                                                   : MaxMatch;
                        while (matchLength < limit &&
                               bytes[referencePosition + matchLength] ==
                                   bytes[position + matchLength])
                        {
                            ++matchLength;
                        }
                        if (matchLength < MinMatch) { matchLength = 0; }
                    }
                }
                if (matchLength >= MinMatch)
                {
                    flushLiterals();
                    const SizeType distance = position - (static_cast<SizeType>(reference) - 1);
                    const UInt32 offset = static_cast<UInt32>(distance - 1);
                    UInt32 code = static_cast<UInt32>(matchLength - 2);
                    if (code < 7)
                    {
                        output.PushBack(static_cast<Byte>((code << 5) | ((offset >> 8) & 0x1Fu)));
                    }
                    else
                    {
                        output.PushBack(static_cast<Byte>((7u << 5) | ((offset >> 8) & 0x1Fu)));
                        output.PushBack(static_cast<Byte>(code - 7));
                    }
                    output.PushBack(static_cast<Byte>(offset & 0xFFu));
                    // 更新匹配区间内的哈希，改善后续匹配率
                    const SizeType end = position + matchLength;
                    for (SizeType probe = position + 1; probe < end && probe + 2 < length;
                         ++probe)
                    {
                        table[Hash(bytes, probe)] = static_cast<UInt32>(probe + 1);
                    }
                    position = end;
                    continue;
                }
                literals.PushBack(bytes[position]);
                ++position;
            }
            while (position < length)
            {
                literals.PushBack(bytes[position]);
                ++position;
            }
            flushLiterals();
            return true;
        }

        /// <summary>解压数据。</summary>
        /// <param name="data">压缩数据指针（可为空，长度须为 0）。</param>
        /// <param name="length">压缩数据字节数。</param>
        /// <param name="expectedLength">期望解压长度；0 表示不校验。</param>
        /// <param name="output">输出缓冲（会先清空）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Decompress(const void* data, SizeType length, SizeType expectedLength,
                               Collections::List<Byte>& output)
        {
            output.Clear();
            output.Reserve(length);
            if (data == nullptr && length != 0) { return false; }
            const Byte* bytes = static_cast<const Byte*>(data);
            SizeType position = 0;
            Collections::List<Byte> result;
            while (position < length)
            {
                const UInt32 control = bytes[position++];
                if (control < 32)
                {
                    const SizeType count = control + 1;
                    if (position + count > length) { output.Clear(); return false; }
                    for (SizeType index = 0; index < count; ++index)
                    {
                        result.PushBack(bytes[position + index]);
                    }
                    position += count;
                    continue;
                }
                SizeType copyLength = control >> 5;
                if (copyLength == 7)
                {
                    if (position >= length) { output.Clear(); return false; }
                    copyLength += bytes[position++];
                }
                if (position >= length) { output.Clear(); return false; }
                const SizeType offset = ((control & 0x1Fu) << 8) + bytes[position++];
                const SizeType distance = offset + 1;
                if (distance > result.Count()) { output.Clear(); return false; }
                const SizeType total = copyLength + 2;
                for (SizeType index = 0; index < total; ++index)
                {
                    result.PushBack(result[result.Count() - distance]);
                }
            }
            if (expectedLength != 0 && result.Count() != expectedLength)
            {
                output.Clear();
                return false;
            }
            output = std::move(result);
            return true;
        }

    private:
        /// <summary>计算 3 字节前缀哈希。</summary>
        /// <param name="bytes">数据。</param>
        /// <param name="position">位置。</param>
        /// <returns>哈希槽位。</returns>
        static UInt32 Hash(const Byte* bytes, SizeType position) noexcept
        {
            const UInt32 a = bytes[position];
            const UInt32 b = bytes[position + 1];
            const UInt32 c = bytes[position + 2];
            return ((a << 16) | (b << 8) | c) * 2654435761u >> 16 & (HashSize - 1);
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_LZF_H
