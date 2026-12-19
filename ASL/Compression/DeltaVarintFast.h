// ============================================================================
//  ASL/Compression/DeltaVarintFast.h
//  有符号整数序列增量 + ZigZag + varint 编解码：时间序列紧凑编码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  单调或小步变化的时间戳、计数器与坐标序列若逐值 varint 编码，高位长期
//  占据多字节。先对相邻差值做 ZigZag 映射（小负数映射为小正数）再做
//  LEB128 编码，常见序列可降到每值 1–2 字节。本文件采用首值绝对值、
//  后续相邻差值的方案，环绕减法按二补码位模式定义，解码严格校验截断/溢出
//  且失败不修改输出序列。
// ============================================================================
#ifndef ASL_COMPRESSION_DELTAVARINTFAST_H
#define ASL_COMPRESSION_DELTAVARINTFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/VarintFast.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>有符号整数序列的增量 ZigZag varint 编码器。</summary>
    class DeltaVarintFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DeltaVarintFast() = delete;

        /// <summary>把整数数组编码为增量 varint 字节串。</summary>
        /// <param name="values">有符号整数序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>编码字节串；空序列返回空串。</returns>
        [[nodiscard]] static String Encode(const Int64* values,
                                            SizeType count)
        {
            String output;
            if (values == nullptr || count == 0) { return output; }
            Int64 previous = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 delta = (i == 0)
                    ? values[i]
                    : static_cast<Int64>(static_cast<UInt64>(values[i]) -
                                         static_cast<UInt64>(previous));
                previous = values[i];
                const UInt64 zigzag = Serialization::VarintFast::ZigZagEncode(delta);
                (void)Serialization::VarintFast::Append(zigzag, output);
            }
            return output;
        }

        /// <summary>单值追加到已有编码流（首值需由调用方单独调用并维护前值）。</summary>
        /// <param name="previous">前一个绝对值，首值传 0 且 <paramref name="first"/> 为 true。</param>
        /// <param name="first">是否序列首值。</param>
        /// <param name="value">当前绝对值。</param>
        /// <param name="output">追加目标。</param>
        static void Append(Int64& previous, bool first, Int64 value,
                            String& output)
        {
            const Int64 delta = first
                ? value
                : static_cast<Int64>(static_cast<UInt64>(value) -
                                     static_cast<UInt64>(previous));
            previous = value;
            (void)Serialization::VarintFast::Append(
                Serialization::VarintFast::ZigZagEncode(delta), output);
        }

        /// <summary>解码增量 varint 字节串。</summary>
        /// <param name="input">编码字节。</param>
        /// <param name="output">成功时写入解码序列（调用前清空）；失败保持不变。</param>
        /// <returns>全部字节恰好构成合法序列返回 true；截断/溢出/尾随返回 false。</returns>
        [[nodiscard]] static bool TryDecode(StringView input,
                                             Collections::List<Int64>& output)
        {
            Collections::List<Int64> decoded;
            SizeType offset = 0;
            Int64 previous = 0;
            bool first = true;
            while (offset < input.Length())
            {
                UInt64 zigzag = 0;
                const SizeType startOffset = offset;
                if (!Serialization::VarintFast::TryDecode(input, offset, zigzag))
                {
                    return false;
                }
                if (offset <= startOffset) { return false; }
                const Int64 delta = Serialization::VarintFast::ZigZagDecode(zigzag);
                const Int64 value = first
                    ? delta
                    : static_cast<Int64>(static_cast<UInt64>(previous) +
                                         static_cast<UInt64>(delta));
                decoded.PushBack(value);
                previous = value;
                first = false;
            }
            output = std::move(decoded);
            return true;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_DELTAVARINTFAST_H
