#pragma once

//   MemoryExtensions —— Span 上的查找 / 比较 / 折叠（对应 System.MemoryExtensions）
// ============================================================================
//  ASL/Buffers/Buffers.h
//  Buffers 门类汇总头（对应 System.Buffers）
//
//    * ArrayPool.h             —— ArrayPool<T, Allocator>（2 的幂分桶共享池）
//    * MemoryPool.h            —— IMemoryOwner<T> / MemoryPool<T, Allocator>
//    * ArrayPoolBufferWriter.h —— 基于池的可增长写入缓冲（透传 Allocator）
//    * OperationStatus.h       —— Done / DestinationTooSmall / NeedMoreData / InvalidData
//    * Sequence.h              —— ReadOnlySequence<T> / SequenceReader<T>（多段只读序列）
//    * ArrayBufferWriter.h     —— 自持数组的可增长写入缓冲（Clear 后复用容量）
//    * SearchValues.h          —— 预计算的多值查找表（256 位位图，与候选数无关）
//    * Binary/                 —— BinaryPrimitives（字节序读写）
//    * Text/                   —— Base64 / Utf8Formatter / Utf8Parser
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Buffers.ArrayPool<T>       → Buffers::ArrayPool<T, Allocator = DefaultAllocator<T>>
//    System.Buffers.MemoryPool<T>      → Buffers::MemoryPool<T, Allocator = DefaultAllocator<T>>
//    System.Buffers.IMemoryOwner<T>    → Buffers::IMemoryOwner<T>
//    System.Buffers.IBufferWriter<T>   → Buffers::ArrayPoolBufferWriter<T, Allocator = DefaultAllocator<T>>
//
//  比 .NET 多出来的那个模板参数是分配器：.NET 的池只能从 GC 堆拿内存，
//  这里可以换成 Memory::PoolAllocator / ArenaAllocator / 自己的分配器，
//  写法与容器完全一致（只写类型，不传对象）。
// ============================================================================

#include "ArrayPool.h"
#include "MemoryExtensions.h"
#include "OperationStatus.h"
#include "Sequence.h"
#include "ArrayBufferWriter.h"
#include "SearchValues.h"
#include "Binary/Binary.h"
#include "Text/Text.h"
#include "ArrayPoolBufferWriter.h"
#include "MemoryPool.h"
#include "VariableLength.h"
#include "ScopedBuffer.h"

// ---- 合并自 Buffers/BufferDiff.h ----
// ============================================================================
//  ASL/Buffers/BufferDiff.h
//  字节缓冲差异定位快速路径：公共前后缀、首个不同位置与重叠长度
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  增量同步、快照比较与文本补丁常先求出两个缓冲的公共前缀/后缀，再从
//  中间比较差异区间。逐字节构造临时切片并无必要；本文件直接以指针比较，
//  并额外提供"A 的后缀等于 B 的前缀"的最大重叠长度，供分块拼接去重使用。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Buffers
{
    /// <summary>字节缓冲差异与重叠长度计算工具。</summary>
    class BufferDiff final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BufferDiff() = delete;

        /// <summary>计算两个缓冲的公共前缀字节数。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>公共前缀长度；空指针按长度 0 处理。</returns>
        [[nodiscard]] static SizeType CommonPrefix(const UInt8* left, SizeType leftLength,
                                                    const UInt8* right,
                                                    SizeType rightLength) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            const SizeType limit = leftLength < rightLength ? leftLength : rightLength;
            SizeType i = 0;
            while (i < limit && left[i] == right[i]) { ++i; }
            return i;
        }

        /// <summary>计算两个缓冲的公共后缀字节数。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>公共后缀长度；空指针按长度 0 处理。</returns>
        [[nodiscard]] static SizeType CommonSuffix(const UInt8* left, SizeType leftLength,
                                                    const UInt8* right,
                                                    SizeType rightLength) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            const SizeType limit = leftLength < rightLength ? leftLength : rightLength;
            SizeType i = 0;
            while (i < limit && left[leftLength - 1 - i] == right[rightLength - 1 - i])
            {
                ++i;
            }
            return i;
        }

        /// <summary>返回两个缓冲首个不同字节的位置。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>首个不同下标；一方为另一方前缀时返回较短长度。</returns>
        [[nodiscard]] static SizeType FirstDifference(const UInt8* left,
                                                       SizeType leftLength,
                                                       const UInt8* right,
                                                       SizeType rightLength) noexcept
        {
            return CommonPrefix(left, leftLength, right, rightLength);
        }

        /// <summary>判断两个缓冲长度与内容是否完全相等。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>完全相等返回 true；两个空缓冲视为相等。</returns>
        [[nodiscard]] static bool Equal(const UInt8* left, SizeType leftLength,
                                         const UInt8* right, SizeType rightLength) noexcept
        {
            if (leftLength != rightLength) { return false; }
            if (leftLength == 0) { return true; }
            if (left == nullptr || right == nullptr) { return false; }
            return CommonPrefix(left, leftLength, right, rightLength) == leftLength;
        }

        /// <summary>计算左缓冲后缀与右缓冲前缀的最大重叠长度。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>最大重叠字节数；无重叠或空指针返回 0。</returns>
        [[nodiscard]] static SizeType SuffixPrefixOverlap(const UInt8* left,
                                                            SizeType leftLength,
                                                            const UInt8* right,
                                                            SizeType rightLength) noexcept
        {
            if (left == nullptr || right == nullptr || leftLength == 0 ||
                rightLength == 0)
            {
                return 0;
            }
            const SizeType limit = leftLength < rightLength ? leftLength : rightLength;
            for (SizeType candidate = limit; candidate > 0; --candidate)
            {
                bool matched = true;
                const SizeType start = leftLength - candidate;
                for (SizeType i = 0; i < candidate; ++i)
                {
                    if (left[start + i] != right[i])
                    {
                        matched = false;
                        break;
                    }
                }
                if (matched) { return candidate; }
            }
            return 0;
        }
    };
}  // namespace ASL::Buffers

// ---- 合并自 Buffers/BufferRepeat.h ----
// ============================================================================
//  ASL/Buffers/BufferRepeat.h
//  周期缓冲填充与最小周期计算：KMP 前缀函数 + 按模复制
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  测试数据铺设、纹理填充与块重复检测需要判断缓冲的最短周期并生成周期
//  内容。逐候选周期暴力比较是 O(n²)；本文件用 KMP 前缀函数一次求出最小
//  周期，再按周期下标批量写入目标缓冲，并支持整段单字节填充。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Buffers
{
    /// <summary>周期缓冲填充与周期长度计算工具。</summary>
    class BufferRepeat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BufferRepeat() = delete;

        /// <summary>把模式重复写入目标缓冲，末尾不足一个周期时截断。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="length">要写入的字节数。</param>
        /// <param name="pattern">周期模式。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>写入字节数（等于 length）；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Repeat(UInt8* destination, SizeType length,
                                              const UInt8* pattern,
                                              SizeType patternLength) noexcept
        {
            if (destination == nullptr || pattern == nullptr || patternLength == 0)
            {
                return 0;
            }
            SizeType p = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                destination[i] = pattern[p];
                if (++p == patternLength) { p = 0; }
            }
            return length;
        }

        /// <summary>计算缓冲的最小周期长度（允许末尾为不完整周期）。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>最小周期；空缓冲返回 0。</returns>
        [[nodiscard]] static SizeType MinimalPeriod(const UInt8* data, SizeType length)
        {
            if (data == nullptr || length == 0) { return 0; }
            if (length == 1) { return 1; }
            Collections::List<SizeType> prefix;
            prefix.Resize(length);
            prefix[0] = 0;
            for (SizeType i = 1; i < length; ++i)
            {
                SizeType j = prefix[i - 1];
                while (j > 0 && data[i] != data[j]) { j = prefix[j - 1]; }
                if (data[i] == data[j]) { ++j; }
                prefix[i] = j;
            }
            return length - prefix[length - 1];
        }

        /// <summary>判断缓冲是否由长度 unitLength 的重复单元组成。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="unitLength">单元长度，必须为 0 到 length 之间。</param>
        /// <returns>每个字节都等于 data[i % unitLength] 时返回 true。</returns>
        [[nodiscard]] static bool IsRepeating(const UInt8* data, SizeType length,
                                                SizeType unitLength) noexcept
        {
            if (data == nullptr) { return length == 0; }
            if (unitLength == 0 || unitLength > length) { return false; }
            for (SizeType i = unitLength; i < length; ++i)
            {
                if (data[i] != data[i % unitLength]) { return false; }
            }
            return true;
        }

        /// <summary>用单字节值填充整个缓冲。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">填充字节。</param>
        /// <returns>写入字节数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Fill(UInt8* destination, SizeType length,
                                            UInt8 value) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i) { destination[i] = value; }
            return length;
        }
    };
}  // namespace ASL::Buffers

// ---- 合并自 Buffers/BytePattern.h ----
// ============================================================================
//  ASL/Buffers/BytePattern.h
//  字节模式与批量变换快速路径：单遍查找、重复填充与密钥异或
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  协议拆包、填充区检查与简单混淆常在字节缓冲上执行单字节查找、重复
//  模式填充与异或。逐次调用高级容器接口会引入迭代器与边界检查开销；
//  本文件直接以指针与长度推进，FindAny 先用 256 项位图标记目标字节，
//  填充与检查按周期下标取模，全部无分配。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Buffers
{
    /// <summary>字节缓冲查找、周期填充与异或工具。</summary>
    class BytePattern final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BytePattern() = delete;

        /// <summary>查找指定字节首次出现位置。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">目标字节。</param>
        /// <returns>首次出现的下标；未找到或空缓冲返回 length。</returns>
        [[nodiscard]] static SizeType FindByte(const UInt8* data, SizeType length,
                                                UInt8 value) noexcept
        {
            if (data == nullptr) { return length; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == value) { return i; }
            }
            return length;
        }

        /// <summary>查找任意目标字节首次出现位置（目标集合构建 256 项位图）。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="needles">目标字节数组。</param>
        /// <param name="needleCount">目标字节个数。</param>
        /// <returns>首次命中下标；未命中、空输入或空集合返回 length。</returns>
        [[nodiscard]] static SizeType FindAny(const UInt8* data, SizeType length,
                                               const UInt8* needles,
                                               SizeType needleCount) noexcept
        {
            if (data == nullptr || needles == nullptr || needleCount == 0)
            {
                return length;
            }
            bool table[256] = {};
            for (SizeType i = 0; i < needleCount; ++i) { table[needles[i]] = true; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (table[data[i]]) { return i; }
            }
            return length;
        }

        /// <summary>统计指定字节在缓冲中的出现次数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">目标字节。</param>
        /// <returns>出现次数；空缓冲返回 0。</returns>
        [[nodiscard]] static SizeType CountByte(const UInt8* data, SizeType length,
                                                 UInt8 value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == value) { ++count; }
            }
            return count;
        }

        /// <summary>用周期模式重复填充目标缓冲。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="length">目标字节数。</param>
        /// <param name="pattern">周期模式字节。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>写入字节数（等于 length）；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType FillPattern(UInt8* destination, SizeType length,
                                                    const UInt8* pattern,
                                                    SizeType patternLength) noexcept
        {
            if (destination == nullptr || pattern == nullptr || patternLength == 0)
            {
                return 0;
            }
            SizeType p = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                destination[i] = pattern[p];
                if (++p == patternLength) { p = 0; }
            }
            return length;
        }

        /// <summary>检查缓冲是否完全由周期模式重复组成（末周期可截断）。</summary>
        /// <param name="data">待检查缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="pattern">周期模式字节。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>完全匹配返回 true；参数非法或空模式返回 false。</returns>
        [[nodiscard]] static bool CheckPattern(const UInt8* data, SizeType length,
                                                 const UInt8* pattern,
                                                 SizeType patternLength) noexcept
        {
            if (data == nullptr || pattern == nullptr || patternLength == 0)
            {
                return false;
            }
            SizeType p = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] != pattern[p]) { return false; }
                if (++p == patternLength) { p = 0; }
            }
            return true;
        }

        /// <summary>原地反转字节顺序。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        static void Reverse(UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 2) { return; }
            SizeType left = 0;
            SizeType right = length - 1;
            while (left < right)
            {
                const UInt8 temp = data[left];
                data[left] = data[right];
                data[right] = temp;
                ++left;
                --right;
            }
        }

        /// <summary>原地用单字节密钥异或缓冲。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="key">异或密钥。</param>
        /// <returns>处理的字节数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType XorInPlace(UInt8* data, SizeType length,
                                                   UInt8 key) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i) { data[i] ^= key; }
            return length;
        }
    };
}  // namespace ASL::Buffers

// ---- 合并自 Buffers/ByteReader.h ----
// ============================================================================
//  ASL/Buffers/ByteReader.h
//  定宽整数与字节切片顺序读取：单游标、大小端、失败不推进
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  解析二进制头时，逐字段检查剩余长度并移位拼接样板代码多且易漏判；
//  一旦失败却已经推进游标，会让错误恢复和后续诊断失准。本文件提供
//  单游标读取器：先检查剩余字节数，足量才读取并推进偏移，任何截断都
//  保持游标与输出参数不变，便于外层直接返回解析失败。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Buffers
{
    /// <summary>顺序读取定宽整数的边界安全游标。</summary>
    class ByteReader final
    {
    public:
        /// <summary>读取状态：源字节视图与当前偏移。</summary>
        struct Cursor
        {
            /// <summary>待读取的完整字节缓冲。</summary>
            StringView Source;
            /// <summary>下一个待读字节偏移。</summary>
            SizeType Offset = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        ByteReader() = delete;

        /// <summary>创建指向缓冲起点的读取游标。</summary>
        /// <param name="source">源字节缓冲。</param>
        /// <returns>初始游标。</returns>
        [[nodiscard]] static Cursor Begin(StringView source) noexcept
        {
            return Cursor{source, 0};
        }

        /// <summary>剩余未读字节数。</summary>
        /// <param name="cursor">读取游标。</param>
        /// <returns>Source.Length() - Offset（Offset 超界时为 0）。</returns>
        [[nodiscard]] static SizeType Remaining(const Cursor& cursor) noexcept
        {
            return cursor.Offset >= cursor.Source.Length()
                       ? 0
                       : cursor.Source.Length() - cursor.Offset;
        }

        /// <summary>读取 1 字节。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU8(Cursor& cursor, UInt8& value) noexcept
        {
            if (Remaining(cursor) < 1) { return false; }
            value = static_cast<UInt8>(cursor.Source[cursor.Offset]);
            ++cursor.Offset;
            return true;
        }

        /// <summary>读取小端 16 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU16LE(Cursor& cursor, UInt16& value) noexcept
        {
            if (Remaining(cursor) < 2) { return false; }
            const unsigned char b0 = static_cast<unsigned char>(cursor.Source[cursor.Offset]);
            const unsigned char b1 = static_cast<unsigned char>(cursor.Source[cursor.Offset + 1]);
            value = static_cast<UInt16>(b0 | (static_cast<UInt16>(b1) << 8));
            cursor.Offset += 2;
            return true;
        }

        /// <summary>读取大端 16 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU16BE(Cursor& cursor, UInt16& value) noexcept
        {
            if (Remaining(cursor) < 2) { return false; }
            const unsigned char b0 = static_cast<unsigned char>(cursor.Source[cursor.Offset]);
            const unsigned char b1 = static_cast<unsigned char>(cursor.Source[cursor.Offset + 1]);
            value = static_cast<UInt16>((static_cast<UInt16>(b0) << 8) | b1);
            cursor.Offset += 2;
            return true;
        }

        /// <summary>读取小端 32 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU32LE(Cursor& cursor, UInt32& value) noexcept
        {
            if (Remaining(cursor) < 4) { return false; }
            UInt32 result = 0;
            for (SizeType i = 0; i < 4; ++i)
            {
                result |= static_cast<UInt32>(
                              static_cast<unsigned char>(cursor.Source[cursor.Offset + i]))
                          << (i * 8);
            }
            value = result;
            cursor.Offset += 4;
            return true;
        }

        /// <summary>读取大端 32 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU32BE(Cursor& cursor, UInt32& value) noexcept
        {
            if (Remaining(cursor) < 4) { return false; }
            UInt32 result = 0;
            for (SizeType i = 0; i < 4; ++i)
            {
                result = (result << 8) | static_cast<UInt32>(
                                             static_cast<unsigned char>(cursor.Source[cursor.Offset + i]));
            }
            value = result;
            cursor.Offset += 4;
            return true;
        }

        /// <summary>读取小端 64 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU64LE(Cursor& cursor, UInt64& value) noexcept
        {
            if (Remaining(cursor) < 8) { return false; }
            UInt64 result = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                result |= static_cast<UInt64>(
                              static_cast<unsigned char>(cursor.Source[cursor.Offset + i]))
                          << (i * 8);
            }
            value = result;
            cursor.Offset += 8;
            return true;
        }

        /// <summary>读取大端 64 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU64BE(Cursor& cursor, UInt64& value) noexcept
        {
            if (Remaining(cursor) < 8) { return false; }
            UInt64 result = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                result = (result << 8) | static_cast<UInt64>(
                                             static_cast<unsigned char>(cursor.Source[cursor.Offset + i]));
            }
            value = result;
            cursor.Offset += 8;
            return true;
        }

        /// <summary>读取原始字节切片视图。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="count">要读取的字节数。</param>
        /// <param name="bytes">成功时写入切片视图；失败保持不变。</param>
        /// <returns>剩余字节足够返回 true。</returns>
        static bool ReadBytes(Cursor& cursor, SizeType count,
                              StringView& bytes) noexcept
        {
            if (Remaining(cursor) < count) { return false; }
            bytes = cursor.Source.SubView(cursor.Offset, count);
            cursor.Offset += count;
            return true;
        }

        /// <summary>跳过指定字节数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="count">要跳过的字节数。</param>
        /// <returns>剩余字节足够并完成推进返回 true；否则游标不变。</returns>
        static bool Skip(Cursor& cursor, SizeType count) noexcept
        {
            if (Remaining(cursor) < count) { return false; }
            cursor.Offset += count;
            return true;
        }
    };
}  // namespace ASL::Buffers

// ---- 合并自 Buffers/ByteSwap.h ----
// ============================================================================
//  ASL/Buffers/ByteSwap.h
//  字节序翻转快速路径：16/32/64 位纯移位实现与数组批量翻转
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  解析大端网络字段、读取小端文件头以及跨平台哈希时需要在两种字节序间
//  转换。编译器内建函数在不同工具链名称不一；本文件用常量移位与掩码
//  实现无分支翻转，并给出数组批量版本，避免逐元素函数调用开销。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Buffers
{
    /// <summary>16/32/64 位整数字节序翻转工具。</summary>
    class ByteSwap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteSwap() = delete;

        /// <summary>翻转 16 位整数的高低字节。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节序翻转后的值。</returns>
        [[nodiscard]] static UInt16 Swap16(UInt16 value) noexcept
        {
            return static_cast<UInt16>((value >> 8) | (value << 8));
        }

        /// <summary>翻转 32 位整数的四个字节。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节序翻转后的值。</returns>
        [[nodiscard]] static UInt32 Swap32(UInt32 value) noexcept
        {
            return ((value & 0x000000FFu) << 24) |
                   ((value & 0x0000FF00u) << 8) |
                   ((value & 0x00FF0000u) >> 8) |
                   ((value & 0xFF000000u) >> 24);
        }

        /// <summary>翻转 64 位整数的八个字节。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节序翻转后的值。</returns>
        [[nodiscard]] static UInt64 Swap64(UInt64 value) noexcept
        {
            value = ((value & 0x00FF00FF00FF00FFull) << 8) |
                    ((value & 0xFF00FF00FF00FF00ull) >> 8);
            value = ((value & 0x0000FFFF0000FFFFull) << 16) |
                    ((value & 0xFFFF0000FFFF0000ull) >> 16);
            return (value << 32) | (value >> 32);
        }

        /// <summary>原地翻转 16 位整型数组的每个元素。</summary>
        /// <param name="values">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Swap16Array(UInt16* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { values[i] = Swap16(values[i]); }
            return count;
        }

        /// <summary>原地翻转 32 位整型数组的每个元素。</summary>
        /// <param name="values">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Swap32Array(UInt32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { values[i] = Swap32(values[i]); }
            return count;
        }

        /// <summary>原地翻转 64 位整型数组的每个元素。</summary>
        /// <param name="values">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Swap64Array(UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { values[i] = Swap64(values[i]); }
            return count;
        }
    };
}  // namespace ASL::Buffers

// ---- 合并自 Buffers/ByteWriter.h ----
// ============================================================================
//  ASL/Buffers/ByteWriter.h
//  定宽整数字节写出快速路径：一次预留 + 小端/大端直接写 + 原位补写
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  二进制封装（头字段、校验和、长度回填）频繁向 String 追加 1/2/4/8 字节
//  定宽整数。逐字节 PushBack 会反复检查容量，用移位再 PushBack 也带来
//  多次分支。本文件按总需求一次 Reserve 后直接用下标写入各字节，
//  并提供对已写缓冲的偏移补写与零填充，越界补写返回 false 不改数据。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Buffers
{
    /// <summary>向字符串追加定宽整数的快速写出工具。</summary>
    class ByteWriter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteWriter() = delete;

        /// <summary>追加 1 个字节。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">字节值。</param>
        static void AppendU8(String& output, UInt8 value)
        {
            output.PushBack(static_cast<char>(value));
        }

        /// <summary>追加小端 16 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU16LE(String& output, UInt16 value)
        {
            output.Reserve(output.Length() + 2);
            output.PushBack(static_cast<char>(value & 0xFFu));
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
        }

        /// <summary>追加大端 16 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU16BE(String& output, UInt16 value)
        {
            output.Reserve(output.Length() + 2);
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }

        /// <summary>追加小端 32 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU32LE(String& output, UInt32 value)
        {
            output.Reserve(output.Length() + 4);
            for (int shift = 0; shift < 32; shift += 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>追加大端 32 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU32BE(String& output, UInt32 value)
        {
            output.Reserve(output.Length() + 4);
            for (int shift = 24; shift >= 0; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>追加小端 64 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU64LE(String& output, UInt64 value)
        {
            output.Reserve(output.Length() + 8);
            for (int shift = 0; shift < 64; shift += 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>追加大端 64 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU64BE(String& output, UInt64 value)
        {
            output.Reserve(output.Length() + 8);
            for (int shift = 56; shift >= 0; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>追加一段原始字节。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="bytes">字节视图。</param>
        static void AppendBytes(String& output, StringView bytes)
        {
            output.Append(bytes);
        }

        /// <summary>追加指定个数的零字节。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="count">零字节个数。</param>
        static void AppendZeros(String& output, SizeType count)
        {
            if (count == 0) { return; }
            output.Reserve(output.Length() + count);
            for (SizeType i = 0; i < count; ++i) { output.PushBack('\0'); }
        }

        /// <summary>在指定偏移原位写入小端 16 位整数（用于回填长度/校验）。</summary>
        /// <param name="output">已有缓冲。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="value">写入值。</param>
        /// <returns>偏移与长度在范围内返回 true；否则不改缓冲返回 false。</returns>
        static bool PatchU16LE(String& output, SizeType offset, UInt16 value)
        {
            if (offset + 2 > output.Length()) { return false; }
            output[offset] = static_cast<char>(value & 0xFFu);
            output[offset + 1] = static_cast<char>((value >> 8) & 0xFFu);
            return true;
        }

        /// <summary>在指定偏移原位写入大端 32 位整数。</summary>
        /// <param name="output">已有缓冲。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="value">写入值。</param>
        /// <returns>偏移与长度在范围内返回 true；否则不改缓冲返回 false。</returns>
        static bool PatchU32BE(String& output, SizeType offset, UInt32 value)
        {
            if (offset + 4 > output.Length()) { return false; }
            output[offset] = static_cast<char>((value >> 24) & 0xFFu);
            output[offset + 1] = static_cast<char>((value >> 16) & 0xFFu);
            output[offset + 2] = static_cast<char>((value >> 8) & 0xFFu);
            output[offset + 3] = static_cast<char>(value & 0xFFu);
            return true;
        }

        /// <summary>在指定偏移原位写入小端 32 位整数。</summary>
        /// <param name="output">已有缓冲。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="value">写入值。</param>
        /// <returns>偏移与长度在范围内返回 true；否则不改缓冲返回 false。</returns>
        static bool PatchU32LE(String& output, SizeType offset, UInt32 value)
        {
            if (offset + 4 > output.Length()) { return false; }
            for (int i = 0; i < 4; ++i)
            {
                output[offset + static_cast<SizeType>(i)] =
                    static_cast<char>((value >> (i * 8)) & 0xFFu);
            }
            return true;
        }
    };
}  // namespace ASL::Buffers

// ---- 合并自 Buffers/CompareBytesFast.h（已移除 Fast 后缀）----
namespace ASL::Buffers
{
    /// <summary>字节序列比较（按 8 字节块跳过相同前缀）。</summary>
    /// <remarks>
    /// 相同前缀是常见情形（路径、键名、UTF-8 文本），
    /// 按机器字比较可把"逐字节相等"的判断成本降到 1/8，
    /// 命中差异后再用尾随零定位首个不同字节。
    /// </remarks>
    class CompareBytes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CompareBytes() = delete;
        /// <summary>计算公共前缀长度。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">比较的字节数。</param>
        /// <returns>公共前缀字节数。</returns>
        [[nodiscard]] static SizeType CommonPrefix(const Byte* left, const Byte* right,
                                                   SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType index = 0;
            while (index + 8 <= count)
            {
                const UInt64 a = Read64(left + index);
                const UInt64 b = Read64(right + index);
                if (a != b)
                {
                    return index + FirstDifferingByte(a ^ b);
                }
                index += 8;
            }
            while (index < count && left[index] == right[index]) { ++index; }
            return index;
        }
        /// <summary>三值比较（字典序）。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="leftCount">左长度。</param>
        /// <param name="rightCount">右长度。</param>
        /// <returns>左小返回 -1，相等返回 0，左大返回 1。</returns>
        [[nodiscard]] static int Compare(const Byte* left, SizeType leftCount,
                                         const Byte* right, SizeType rightCount) noexcept
        {
            const SizeType shorter = leftCount < rightCount ? leftCount : rightCount;
            const SizeType prefix = CommonPrefix(left, right, shorter);
            if (prefix < shorter)
            {
                return left[prefix] < right[prefix] ? -1 : 1;
            }
            if (leftCount == rightCount) { return 0; }
            return leftCount < rightCount ? -1 : 1;
        }
        /// <summary>判断两段字节是否完全相同。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool Equal(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            return CommonPrefix(left, right, count) == count;
        }
    private:
        /// <summary>按小端读 8 字节。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i)
            {
                value = (value << 8) | source[i];
            }
            return value;
        }
        /// <summary>差异值中最低置位的字节偏移。</summary>
        /// <param name="difference">异或结果（非 0）。</param>
        /// <returns>0-7。</returns>
        [[nodiscard]] static SizeType FirstDifferingByte(UInt64 difference) noexcept
        {
            SizeType index = 0;
            while (index < 8)
            {
                if (((difference >> (index * 8)) & 0xFFull) != 0) { return index; }
                ++index;
            }
            return 8;
        }
    };
}

// ---- 合并自 Buffers/CopySmallFast.h（已移除 Fast 后缀）----
namespace ASL::Buffers
{
    /// <summary>小尺寸（1/2/4/8 字节）复制的分派。</summary>
    /// <remarks>
    /// 长度已知且较小时，按机器字长分派到定长整型读写，
    /// 比通用 memcpy 的运行时分支更短；非对齐访问按字节回退。
    /// </remarks>
    class CopySmall final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CopySmall() = delete;
        /// <summary>复制不超过 8 字节的数据。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="source">源缓冲。</param>
        /// <param name="count">字节数（0-8）。</param>
        /// <returns>实际复制的字节数。</returns>
        static SizeType Copy(Byte* destination, const Byte* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            if (count > 8) { count = 8; }
            switch (count)
            {
            case 1:
                destination[0] = source[0];
                return 1;
            case 2:
                Write16(destination, Read16(source));
                return 2;
            case 3:
                Write16(destination, Read16(source));
                destination[2] = source[2];
                return 3;
            case 4:
                Write32(destination, Read32(source));
                return 4;
            case 5:
                Write32(destination, Read32(source));
                destination[4] = source[4];
                return 5;
            case 6:
                Write32(destination, Read32(source));
                Write16(destination + 4, Read16(source + 4));
                return 6;
            case 7:
                Write32(destination, Read32(source));
                Write16(destination + 4, Read16(source + 4));
                destination[6] = source[6];
                return 7;
            case 8:
                Write64(destination, Read64(source));
                return 8;
            default:
                return 0;
            }
        }
        /// <summary>判断两个不超过 8 字节的缓冲是否相等。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">字节数（0-8）。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool Equals(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            if (count > 8) { count = 8; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (left[i] != right[i]) { return false; }
            }
            return true;
        }
    private:
        /// <summary>读 16 位（字节拼接，避免非对齐访问）。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt16 Read16(const Byte* source) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(source[0])
                                       | (static_cast<UInt16>(source[1]) << 8));
        }
        /// <summary>读 32 位。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
        /// <summary>读 64 位。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            return static_cast<UInt64>(Read32(source))
                | (static_cast<UInt64>(Read32(source + 4)) << 32);
        }
        /// <summary>写 16 位。</summary>
        /// <param name="destination">目标指针。</param>
        /// <param name="value">写入值。</param>
        static void Write16(Byte* destination, UInt16 value) noexcept
        {
            destination[0] = static_cast<Byte>(value & 0xFF);
            destination[1] = static_cast<Byte>((value >> 8) & 0xFF);
        }
        /// <summary>写 32 位。</summary>
        /// <param name="destination">目标指针。</param>
        /// <param name="value">写入值。</param>
        static void Write32(Byte* destination, UInt32 value) noexcept
        {
            destination[0] = static_cast<Byte>(value & 0xFF);
            destination[1] = static_cast<Byte>((value >> 8) & 0xFF);
            destination[2] = static_cast<Byte>((value >> 16) & 0xFF);
            destination[3] = static_cast<Byte>((value >> 24) & 0xFF);
        }
        /// <summary>写 64 位。</summary>
        /// <param name="destination">目标指针。</param>
        /// <param name="value">写入值。</param>
        static void Write64(Byte* destination, UInt64 value) noexcept
        {
            Write32(destination, static_cast<UInt32>(value & 0xFFFFFFFFu));
            Write32(destination + 4, static_cast<UInt32>(value >> 32));
        }
    };
}

// ---- 合并自 Buffers/ExpandBitsFast.h（已移除 Fast 后缀）----
namespace ASL::Buffers
{
    /// <summary>把打包位展开为 0/1 字节序列。</summary>
    /// <remarks>
    /// 位图可视化、掩码导出常用"一位一字节"的形式；
    /// 展开时先取整字节再按位移出，避免每次测试单个位。
    /// </remarks>
    class ExpandBits final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ExpandBits() = delete;
        /// <summary>展开单个字节的 8 位。</summary>
        /// <param name="value">位字节。</param>
        /// <param name="output">输出 8 个字节。</param>
        /// <returns>写入的字节数（8）。</returns>
        static SizeType Expand8(Byte value, Byte* output) noexcept
        {
            if (output == nullptr) { return 0; }
            for (SizeType bit = 0; bit < 8; ++bit)
            {
                output[bit] = static_cast<Byte>((value >> bit) & 1u);
            }
            return 8;
        }
        /// <summary>展开整段打包位（低位在前）。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="bytes">打包字节数。</param>
        /// <param name="output">输出缓冲，长度不小于 bytes*8。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType Expand(const Byte* packed, SizeType bytes, Byte* output) noexcept
        {
            if (packed == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < bytes; ++i)
            {
                Expand8(packed[i], output + i * 8);
            }
            return bytes * 8;
        }
        /// <summary>统计展开后 1 的个数。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="bytes">打包字节数。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static SizeType CountSet(const Byte* packed, SizeType bytes) noexcept
        {
            if (packed == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < bytes; ++i)
            {
                Byte value = packed[i];
                while (value != 0)
                {
                    value = static_cast<Byte>(value & static_cast<Byte>(value - 1));
                    ++total;
                }
            }
            return total;
        }
        /// <summary>按位下标取 0/1 字节。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="bytes">打包字节数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>0 或 1；越界返回 0。</returns>
        [[nodiscard]] static Byte At(const Byte* packed, SizeType bytes, SizeType index) noexcept
        {
            if (packed == nullptr || index / 8 >= bytes) { return 0; }
            return static_cast<Byte>((packed[index / 8] >> (index % 8)) & 1u);
        }
    };
}

// ---- 合并自 Buffers/FillPatternFast.h（已移除 Fast 后缀）----
namespace ASL::Buffers
{
    /// <summary>用短周期模式填充缓冲。</summary>
    /// <remarks>
    /// 先把模式按 2 的幂次倍增扩展到不超过 8 字节，再按机器字写出，
    /// 尾部不足一个字的字节逐个补齐；适合位图、掩码与调试图案。
    /// </remarks>
    class FillPattern final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FillPattern() = delete;
        /// <summary>用模式重复填充。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="pattern">模式字节。</param>
        /// <param name="patternLength">模式长度（1-8）。</param>
        /// <returns>填充的字节数。</returns>
        static SizeType Fill(Byte* destination, SizeType count, const Byte* pattern,
                             SizeType patternLength) noexcept
        {
            if (destination == nullptr || pattern == nullptr) { return 0; }
            if (patternLength == 0 || patternLength > 8) { return 0; }
            SizeType written = 0;
            if (patternLength == 1)
            {
                const Byte value = pattern[0];
                for (; written + 8 <= count; written += 8)
                {
                    for (SizeType i = 0; i < 8; ++i) { destination[written + i] = value; }
                }
                for (; written < count; ++written) { destination[written] = value; }
                return written;
            }
            for (; written < count; ++written)
            {
                destination[written] = pattern[written % patternLength];
            }
            return written;
        }
        /// <summary>用单字节值填充。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="value">填充值。</param>
        /// <returns>填充的字节数。</returns>
        static SizeType FillByte(Byte* destination, SizeType count, Byte value) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { destination[i] = value; }
            return count;
        }
        /// <summary>检查缓冲是否为给定模式的周期重复。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="patternLength">模式长度。</param>
        /// <returns>完全匹配返回 true。</returns>
        [[nodiscard]] static bool Matches(const Byte* data, SizeType count, const Byte* pattern,
                                          SizeType patternLength) noexcept
        {
            if (data == nullptr || pattern == nullptr || patternLength == 0) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] != pattern[i % patternLength]) { return false; }
            }
            return true;
        }
    };
}

// ---- 合并自 Buffers/PackBitsFast.h（已移除 Fast 后缀）----
namespace ASL::Buffers
{
    /// <summary>把 0/1 字节序列打包成位。</summary>
    /// <remarks>
    /// 每个输入字节只取最低位；按 8 个一组累加，尾部不足一组时补零，
    /// 因此输出长度恒为 (count+7)/8，调用方可以精确分配。
    /// </remarks>
    class PackBitsOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PackBitsOps() = delete;
        /// <summary>所需输出字节数。</summary>
        /// <param name="count">输入元素个数。</param>
        /// <returns>(count+7)/8。</returns>
        [[nodiscard]] static SizeType PackedSize(SizeType count) noexcept
        {
            return (count + 7) / 8;
        }
        /// <summary>打包 0/1 序列（低位在前）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">输出容量（字节）。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType Pack(const Byte* values, SizeType count, Byte* output,
                             SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr) { return 0; }
            const SizeType needed = PackedSize(count);
            if (capacity < needed) { return 0; }
            for (SizeType i = 0; i < needed; ++i) { output[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if ((values[i] & 1u) == 0) { continue; }
                output[i / 8] = static_cast<Byte>(output[i / 8] | (1u << (i % 8)));
            }
            return needed;
        }
        /// <summary>设置指定位。</summary>
        /// <param name="data">位缓冲。</param>
        /// <param name="bytes">缓冲字节数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>写入成功返回 true。</returns>
        static bool SetBit(Byte* data, SizeType bytes, SizeType index) noexcept
        {
            if (data == nullptr || index / 8 >= bytes) { return false; }
            data[index / 8] = static_cast<Byte>(data[index / 8] | (1u << (index % 8)));
            return true;
        }
        /// <summary>清除指定位。</summary>
        /// <param name="data">位缓冲。</param>
        /// <param name="bytes">缓冲字节数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>操作成功返回 true。</returns>
        static bool ClearBit(Byte* data, SizeType bytes, SizeType index) noexcept
        {
            if (data == nullptr || index / 8 >= bytes) { return false; }
            data[index / 8] = static_cast<Byte>(data[index / 8] & ~(1u << (index % 8)));
            return true;
        }
        /// <summary>读取指定位。</summary>
        /// <param name="data">位缓冲。</param>
        /// <param name="bytes">缓冲字节数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>0 或 1；越界返回 0。</returns>
        [[nodiscard]] static Byte TestBit(const Byte* data, SizeType bytes, SizeType index) noexcept
        {
            if (data == nullptr || index / 8 >= bytes) { return 0; }
            return static_cast<Byte>((data[index / 8] >> (index % 8)) & 1u);
        }
    };
}

// ---- 合并自 Buffers/ZeroRegionsFast.h（已移除 Fast 后缀）----
namespace ASL::Buffers
{
    /// <summary>把多个不连续区间清零（按 8 字节字写）。</summary>
    /// <remarks>
    /// 回收/复位场景常需要清掉若干互不相邻的区段；合并相邻区间后再按字写，
    /// 避免对每个区间各调用一次 memset 的函数调用与对齐处理开销。
    /// </remarks>
    class ZeroRegions final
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
        ZeroRegions() = delete;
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
