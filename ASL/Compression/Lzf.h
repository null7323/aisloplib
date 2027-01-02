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
    /// <summary>LZF 解压状态。</summary>
    enum class LzfDecodeStatus : UInt8
    {
        /// <summary>成功。</summary>
        Ok = 0,
        /// <summary>数据损坏（截断/距离越界）。</summary>
        Malformed = 1,
        /// <summary>输出缓冲区不足（仅 DecompressInto 会返回）。</summary>
        Capacity = 2
    };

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

        /// <summary>把 LZF 压缩数据解压到列表。</summary>
        /// <param name="data">压缩数据。</param>
        /// <param name="length">压缩字节数。</param>
        /// <param name="expectedLength">期望解压字节数。</param>
        /// <param name="output">输出字节列表（先清空）。</param>
        /// <returns>解压结果与期望长度一致且格式合法返回 true。</returns>
        static bool Decompress(const void* data, SizeType length, SizeType expectedLength,
                               Collections::List<Byte>& output)
        {
            output.Clear();
            if (data == nullptr && length != 0) { return false; }
            if (length == 0)
            {
                return expectedLength == 0;
            }
            const Byte* source = static_cast<const Byte*>(data);
            if (expectedLength != 0)
            {
                Collections::List<Byte> buffer;
                buffer.ResizeUninitialized(expectedLength);
                SizeType written = 0;
                const LzfDecodeStatus status =
                    Decode(source, length, buffer.Data(), expectedLength, written);
                if (status != LzfDecodeStatus::Ok || written != expectedLength)
                {
                    return false;
                }
                output = std::move(buffer);
                return true;
            }
            // 长度未知：按容量倍增重试，避免逐字节增长
            SizeType capacity = length * 2 + 64;
            for (int attempt = 0; attempt < 24; ++attempt)
            {
                Collections::List<Byte> buffer;
                buffer.ResizeUninitialized(capacity);
                SizeType written = 0;
                const LzfDecodeStatus status =
                    Decode(source, length, buffer.Data(), capacity, written);
                if (status == LzfDecodeStatus::Ok)
                {
                    buffer.Resize(written);
                    output = std::move(buffer);
                    return true;
                }
                if (status == LzfDecodeStatus::Malformed) { return false; }
                capacity *= 2;
            }
            return false;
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
        public:
        /// <summary>解压到调用方缓冲区（零临时分配）。</summary>
        /// <param name="data">压缩数据。</param>
        /// <param name="length">压缩数据字节数。</param>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="capacity">目标容量。</param>
        /// <param name="written">输出：实际写入字节数。</param>
        /// <returns>状态码。</returns>
        static LzfDecodeStatus DecompressInto(const void* data, SizeType length,
                                              Byte* destination, SizeType capacity,
                                              SizeType& written)
        {
            written = 0;
            if (data == nullptr && length != 0) { return LzfDecodeStatus::Malformed; }
            if (destination == nullptr && capacity != 0)
            {
                return LzfDecodeStatus::Malformed;
            }
            if (length == 0) { return LzfDecodeStatus::Ok; }
            return Decode(static_cast<const Byte*>(data), length, destination, capacity,
                          written);
        }
        /// <summary>核心解码循环。</summary>
        /// <param name="source">压缩数据。</param>
        /// <param name="length">压缩数据字节数。</param>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="capacity">目标容量。</param>
        /// <param name="written">输出：写入字节数。</param>
        /// <returns>状态码。</returns>
        static LzfDecodeStatus Decode(const Byte* source, SizeType length, Byte* destination,
                                      SizeType capacity, SizeType& written)
        {
            written = 0;
            SizeType input = 0;
            SizeType produced = 0;
            while (input < length)
            {
                const UInt32 control = source[input];
                ++input;
                if (control < 32)
                {
                    const SizeType count = control + 1;
                    if (input + count > length) { return LzfDecodeStatus::Malformed; }
                    if (produced + count > capacity)
                    {
                        return LzfDecodeStatus::Capacity;
                    }
                    std::memcpy(destination + produced, source + input, count);
                    produced += count;
                    input += count;
                    continue;
                }
                SizeType copyLength = control >> 5;
                if (copyLength == 7)
                {
                    if (input >= length) { return LzfDecodeStatus::Malformed; }
                    copyLength += source[input];
                    ++input;
                }
                if (input >= length) { return LzfDecodeStatus::Malformed; }
                const SizeType distance = ((control & 0x1Fu) << 8) + source[input] + 1;
                ++input;
                const SizeType total = copyLength + 2;
                if (distance > produced) { return LzfDecodeStatus::Malformed; }
                if (produced + total > capacity) { return LzfDecodeStatus::Capacity; }
                const Byte* reference = destination + produced - distance;
                if (distance >= total)
                {
                    std::memcpy(destination + produced, reference, total);
                    produced += total;
                    continue;
                }
                // 重叠复制：逐字节向后展开
                for (SizeType index = 0; index < total; ++index)
                {
                    destination[produced + index] = reference[index];
                }
                produced += total;
            }
            written = produced;
            return LzfDecodeStatus::Ok;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_LZF_H
