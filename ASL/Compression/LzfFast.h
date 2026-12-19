// ============================================================================
//  ASL/Compression/LzfFast.h
//  LZF 解压快速路径：批量字面量复制 + 预分配输出 + 零分配写入
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Compression/Lzf.h 的 Decompress 逐个字节 PushBack，并且对字面量段也是
//  一次一字节追加：在 List 里意味着每个字面量都做一次容量检查与增长判断。
//  LZF 的典型负载（日志块、RPC 载荷、存档片段）字面量占比常常过半，
//  这条路径就是热点。本文件保留相同格式与错误语义，但：
//    * 字面量段整段 memcpy；
//    * 已知解压长度时一次性分配，不再逐字节增长；
//    * 提供 DecompressInto 直接写调用方缓冲区，做到零临时分配；
//    * 非重叠匹配（distance >= 长度）也走 memcpy。
//
//  错误语义（与 Lzf 对齐）
//  --------------------------------------------------------------------------
//  数据截断、距离越界、输出长度与 expectedLength 不符都返回 false 并清空输出；
//  expectedLength 为 0 表示不校验长度。
// ============================================================================
#ifndef ASL_COMPRESSION_LZFFAST_H
#define ASL_COMPRESSION_LZFFAST_H

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cstring>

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

    /// <summary>LZF 解压快速路径。</summary>
    class LzfFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LzfFast() = delete;

        /// <summary>解压到字节列表。</summary>
        /// <param name="data">压缩数据（长度非零时不可为空）。</param>
        /// <param name="length">压缩数据字节数。</param>
        /// <param name="expectedLength">期望解压长度；0 表示不校验。</param>
        /// <param name="output">输出（成功时写入，失败时清空）。</param>
        /// <returns>成功返回 true。</returns>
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
                buffer.Resize(expectedLength);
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
                buffer.Resize(capacity);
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

    private:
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

#endif  // ASL_COMPRESSION_LZFFAST_H
