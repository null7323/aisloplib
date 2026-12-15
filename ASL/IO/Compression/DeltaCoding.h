#pragma once

// ============================================================================
//  ASL/IO/Compression/DeltaCoding.h
//  差分编码（delta coding）——面向时间序列 / 二进制差分压缩的前置变换
//
//  内容
//  --------------------------------------------------------------------------
//    * EncodeBytes / DecodeBytes —— 字节模 256 差分：encoded[i] = cur - prev
//    * EncodeXor   / DecodeXor   —— 异或差分：encoded[i] = cur ^ prev
//    * EncodeFixed / TryDecodeFixed —— 定宽大端整数差分（宽度 1/2/4/8，环绕）
//    * EncodeFor   / TryDecodeFor   —— Frame-of-Reference（基准 + varint 非负差）
//    * CompressionRatio —— 单调递增序列经 FOR 后的体积比
//
//  为什么差分有效
//  --------------------------------------------------------------------------
//  差分本身不压缩，它是"前置变换"：相邻样本高度相关时，差值远小于原值，
//  数据分布迅速集中到靠近 0 的小数值区间，于是 Huffman / RLE / varint 等
//  后续编码能用更少的 bit 表示绝大多数元素。时间序列（温度、计量读数、
//  递增 ID）相邻变化往往只有几个单位，原始值需要 8 字节而差值只需 1 字节，
//  这正是 delta 编码的价值所在。
//
//  XOR 差分为什么独立存在
//  --------------------------------------------------------------------------
//  减法差分对"数值上相邻"的序列最优；但浮点数、指针、网络序列号等数据
//  往往"高位几乎不变、低位抖动"，此时异或能让高位连续出现 0 字节，对 RLE / LZ
//  极友好，而减法会把高位也搅乱。两者是互补的前置变换，故都提供。
//
//  定宽环绕的语义（正确性关键）
//  --------------------------------------------------------------------------
//  宽度 w 的字段只能表示 [0, 2^(8w)) 的值。差分按模 2^(8w) 计算：cur - prev
//  为负时加上模数回绕（例如 w=1 时 10 - 250 = 16），解码端用 (prev + diff)
//  mod 2^(8w) 还原。两端必须以同一个截断后的 prev 推进，否则高位一旦溢出
//  宽度，编码器与解码器的基准就会分叉、后续全部解错。因此本实现始终用
//  value & mask 作为下一轮的基准；超出宽度的位按定宽字段的既定语义被截断。
//
//  Frame-of-Reference 为什么适合单调递增
//  --------------------------------------------------------------------------
//  差分编码仍需逐元素保存差值；FOR 则选一个基准（这里取最小值），只存
//  value - base。单调递增序列的最小差通常为 0 或个位数，varint 只需 1 字节
//  （< 128），而原始 UInt64 固定 8 字节。0..255 的序列 8*256=2048 字节，
//  FOR 后仅数百字节，压缩比一目了然。
//
//  严格解码约定
//  --------------------------------------------------------------------------
//  * 定宽：编码长度不是 width 的整数倍、宽度非法、数据为空一律 false。
//  * FOR：varint 截断、元素个数超过剩余字节数、base + diff 超过 UInt64、
//         末尾有多余字节，一律 false。
//  * 失败时 *不修改* 输出参数：先解到临时列表，全部校验通过后才移动赋值，
//    调用方可以放心地保留上一次的结果。
// ============================================================================

#include "../../Buffers/VariableLength.h"
#include "../../Collections/List.h"
#include "../../Core/Types.h"

#include <utility>

namespace ASL::IO::Compression
{
    namespace Implementation
    {
        // --------------------------------------------------------------------
        //  定宽辅助
        // --------------------------------------------------------------------

        /// <summary>宽度是否为受支持的定宽字节数（1/2/4/8）。</summary>
        /// <remarks>
        /// 只允许 2 的幂宽度，是为了与常见机器字长及已有二进制格式对齐；
        /// 宽度 3/5/6/7 既不与任何原生类型吻合，也会让 2^(8w) 的环绕掩码
        /// 变得不直观，故直接判非法，避免"看似能编、实则两端不一致"。
        /// </remarks>
        [[nodiscard]] inline bool IsValidFixedWidth(UInt32 width) noexcept
        {
            return width == 1u || width == 2u || width == 4u || width == 8u;
        }

        /// <summary>宽度 w 对应的环绕掩码：低 8w 位为 1。</summary>
        /// <remarks>
        /// width = 8 时 1 &lt;&lt; 64 是未定义行为，必须单独返回全 1；
        /// 其它宽度下 (1 &lt;&lt; 8w) - 1 正好给出模 2^(8w) 的按位与掩码。
        /// </remarks>
        [[nodiscard]] inline UInt64 FixedWidthMask(UInt32 width) noexcept
        {
            if (width == 8u)
            {
                return ~static_cast<UInt64>(0);
            }
            return (static_cast<UInt64>(1) << (width * 8u)) - static_cast<UInt64>(1);
        }

        // --------------------------------------------------------------------
        //  varint 辅助（复用 Buffers::VariableLength，确保与库内编码一致）
        // --------------------------------------------------------------------

        /// <summary>把一个 UInt64 以 LEB128 varint 追加到输出末尾。</summary>
        /// <remarks>
        /// 先在栈上小缓冲里编码再整体追加：varint 没有自描述长度，
        /// 逐字节 PushBack 也是等价的，但集中一次写出更容易保证
        /// "要么全写、要么不写"，不会在中途失败时留下半截值。
        /// </remarks>
        inline void AppendVarint(Collections::List<Byte>& output, UInt64 value)
        {
            Byte buffer[Buffers::VariableLength::MaximumEncodedBytes];
            const SizeType written = Buffers::VariableLength::EncodeUnsigned(
                value, buffer, Buffers::VariableLength::MaximumEncodedBytes);
            // UInt64 的 varint 最长 10 字节，缓冲正好够，written 必然 >= 1。
            for (SizeType index = 0; index < written; ++index)
            {
                output.PushBack(buffer[index]);
            }
        }

        /// <summary>从 encoded[offset..] 读一个 varint，成功则推进 offset。</summary>
        /// <returns>截断、越界或溢出时 false，且不修改 offset / value。</returns>
        [[nodiscard]] inline bool ReadVarint(const Collections::List<Byte>& encoded,
                                             SizeType& offset, UInt64& value) noexcept
        {
            if (offset >= encoded.Count())
            {
                return false;
            }

            UInt64 decoded = 0;
            SizeType consumed = 0;
            if (!Buffers::VariableLength::TryDecodeUnsigned(
                    encoded.Data() + offset, encoded.Count() - offset, decoded, consumed))
            {
                return false;
            }
            offset += consumed;
            value = decoded;
            return true;
        }

    }  // namespace Implementation

    // ========================================================================
    //  DeltaCoding
    // ========================================================================
    /// <summary>
    /// 无损差分前置变换集合：字节模差分、XOR 差分、定宽整数差分、
    /// Frame-of-Reference。所有方法静态无状态，可单独使用，也可串接在
    /// Huffman / LZ / RLE 之前以提高后续压缩率。
    /// </summary>
    class DeltaCoding final
    {
    public:
        // --------------------------------------------------------------------
        //  字节模 256 差分
        // --------------------------------------------------------------------

        /// <summary>
        /// 字节差分：首元素原样保留，其后 encoded[i] = (input[i] - input[i-1]) mod 256。
        /// </summary>
        /// <remarks>
        /// 保留首元素作为基准，否则解码端无从起步。用模 256 环绕而不是饱和
        /// 减法，是为了让变换双射（每个字节序列都有唯一的编码与解码），
        /// 从而保证往返无损。
        /// </remarks>
        /// <param name="input">原始字节序列；空输入返回空列表。</param>
        /// <returns>差分后的字节序列，长度与输入相同。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeBytes(const Collections::List<Byte>& input)
        {
            Collections::List<Byte> output;
            const SizeType count = input.Count();
            if (count == 0)
            {
                return output;
            }
            output.Reserve(count);
            output.PushBack(input[0]);
            for (SizeType index = 1; index < count; ++index)
            {
                // 两个 Byte 提升为 int，差值可能为负；转回 Byte 即模 256 回绕。
                const Int32 difference = static_cast<Int32>(input[index]) -
                                         static_cast<Int32>(input[index - 1]);
                output.PushBack(static_cast<Byte>(difference));
            }
            return output;
        }

        /// <summary>
        /// 字节差分逆变换：restored[i] = (encoded[i] + restored[i-1]) mod 256。
        /// </summary>
        /// <remarks>
        /// 字节序列本身没有结构性约束，任何字节串都是合法编码；
        /// 因此唯一的退化情形是空输入（返回空列表）。逐步累加同样依赖
        /// Byte 的模 256 回绕，与编码端严格对称。
        /// </remarks>
        /// <param name="encoded">差分字节序列；空输入返回空列表。</param>
        /// <returns>还原后的原始字节序列。</returns>
        [[nodiscard]] static Collections::List<Byte> DecodeBytes(const Collections::List<Byte>& encoded)
        {
            Collections::List<Byte> output;
            const SizeType count = encoded.Count();
            if (count == 0)
            {
                return output;
            }
            output.Reserve(count);
            Byte previous = encoded[0];
            output.PushBack(previous);
            for (SizeType index = 1; index < count; ++index)
            {
                previous = static_cast<Byte>(static_cast<UInt32>(previous) +
                                             static_cast<UInt32>(encoded[index]));
                output.PushBack(previous);
            }
            return output;
        }

        // --------------------------------------------------------------------
        //  XOR 差分
        // --------------------------------------------------------------------

        /// <summary>
        /// 异或差分：首元素原样保留，其后 encoded[i] = input[i] ^ input[i-1]。
        /// </summary>
        /// <remarks>
        /// XOR 差分也是双射（a ^ b 的逆仍是 a ^ b），但对"高位稳定、低位变化"
        /// 的数据更友好：相同前缀会产生大量 0 字节，利于后续 RLE / LZ。
        /// </remarks>
        /// <param name="input">原始字节序列；空输入返回空列表。</param>
        /// <returns>异或差分后的字节序列，长度与输入相同。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeXor(const Collections::List<Byte>& input)
        {
            Collections::List<Byte> output;
            const SizeType count = input.Count();
            if (count == 0)
            {
                return output;
            }
            output.Reserve(count);
            output.PushBack(input[0]);
            for (SizeType index = 1; index < count; ++index)
            {
                output.PushBack(static_cast<Byte>(static_cast<UInt32>(input[index]) ^
                                                  static_cast<UInt32>(input[index - 1])));
            }
            return output;
        }

        /// <summary>
        /// 异或差分逆变换：restored[i] = encoded[i] ^ restored[i-1]。
        /// </summary>
        /// <remarks>
        /// 与 <see cref="EncodeXor"/> 完全对称；异或自身即逆运算，
        /// 同样只需保留首元素作为递推起点。
        /// </remarks>
        /// <param name="encoded">异或差分字节序列；空输入返回空列表。</param>
        /// <returns>还原后的原始字节序列。</returns>
        [[nodiscard]] static Collections::List<Byte> DecodeXor(const Collections::List<Byte>& encoded)
        {
            Collections::List<Byte> output;
            const SizeType count = encoded.Count();
            if (count == 0)
            {
                return output;
            }
            output.Reserve(count);
            Byte previous = encoded[0];
            output.PushBack(previous);
            for (SizeType index = 1; index < count; ++index)
            {
                previous = static_cast<Byte>(static_cast<UInt32>(previous) ^
                                             static_cast<UInt32>(encoded[index]));
                output.PushBack(previous);
            }
            return output;
        }

        // --------------------------------------------------------------------
        //  定宽整数差分（大端，环绕）
        // --------------------------------------------------------------------

        /// <summary>
        /// 定宽整数差分：首元素原样写为 width 字节大端基准，其后每个元素写
        /// (values[i] - values[i-1]) mod 2^(8*width) 的 width 字节大端差值。
        /// </summary>
        /// <remarks>
        /// 大端读写直接复用 <see cref="Buffers::VariableLength::EncodeFixedBigEndian"/>，
        /// 与库内其它二进制格式保持一致。超出宽度的位按定宽字段语义截断，
        /// 两端都以截断后的值作为下一轮基准，保证往返一致。
        /// </remarks>
        /// <param name="width">字段宽度，必须为 1/2/4/8。</param>
        /// <param name="values">UInt64 序列；空输入返回空列表。</param>
        /// <returns>长度为 values.Count() * width 的字节序列；宽度非法返回空列表。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeFixed(UInt32 width,
                                                                 const Collections::List<UInt64>& values)
        {
            Collections::List<Byte> output;
            if (!Implementation::IsValidFixedWidth(width))
            {
                return output;
            }
            const SizeType count = values.Count();
            if (count == 0)
            {
                return output;
            }

            const SizeType fieldWidth = static_cast<SizeType>(width);
            const UInt64 mask = Implementation::FixedWidthMask(width);
            output.Reserve(count * fieldWidth);

            Byte buffer[Buffers::VariableLength::MaximumFixedWidth];
            UInt64 previous = values[0] & mask;
            const SizeType written = Buffers::VariableLength::EncodeFixedBigEndian(
                previous, buffer, width);
            for (SizeType index = 0; index < written; ++index)
            {
                output.PushBack(buffer[index]);
            }

            for (SizeType index = 1; index < count; ++index)
            {
                const UInt64 current = values[index] & mask;
                // 无符号减法天然模 2^64 回绕；再与掩码即得模 2^(8*width) 的差值。
                const UInt64 difference = (current - previous) & mask;
                const SizeType diffWritten = Buffers::VariableLength::EncodeFixedBigEndian(
                    difference, buffer, width);
                for (SizeType byteIndex = 0; byteIndex < diffWritten; ++byteIndex)
                {
                    output.PushBack(buffer[byteIndex]);
                }
                previous = current;
            }
            return output;
        }

        /// <summary>
        /// 定宽整数差分逆变换：逐字段还原基准与差值，以 (prev + diff) mod 2^(8*width) 递推。
        /// </summary>
        /// <remarks>
        /// 先验长度：空数据、宽度非法、长度不是 width 的整数倍全部直接 false。
        /// 全程在临时列表上解码，全部成功后才移动赋值，失败时 <paramref name="values"/>
        /// 保持原样（不写脏）。
        /// </remarks>
        /// <param name="width">字段宽度，必须为 1/2/4/8。</param>
        /// <param name="encoded">差分字节序列。</param>
        /// <param name="values">输出列表；成功时写入还原结果，失败时不修改。</param>
        /// <returns>输入合法返回 true；否则返回 false。</returns>
        [[nodiscard]] static bool TryDecodeFixed(UInt32 width,
                                                 const Collections::List<Byte>& encoded,
                                                 Collections::List<UInt64>& values)
        {
            if (!Implementation::IsValidFixedWidth(width))
            {
                return false;
            }
            const SizeType fieldWidth = static_cast<SizeType>(width);
            const SizeType total = encoded.Count();
            if (total == 0 || total % fieldWidth != 0)
            {
                return false;
            }
            const SizeType count = total / fieldWidth;

            const UInt64 mask = Implementation::FixedWidthMask(width);
            Collections::List<UInt64> restored;
            restored.Reserve(count);

            UInt64 previous = 0;
            if (!Buffers::VariableLength::TryDecodeFixedBigEndian(
                    encoded.Data(), total, width, previous))
            {
                return false;
            }
            previous &= mask;
            restored.PushBack(previous);

            SizeType offset = fieldWidth;
            for (SizeType index = 1; index < count; ++index)
            {
                UInt64 difference = 0;
                if (!Buffers::VariableLength::TryDecodeFixedBigEndian(
                        encoded.Data() + offset, total - offset, width, difference))
                {
                    return false;
                }
                // 无符号加法模 2^64 回绕；与掩码配合得到模 2^(8*width) 的结果。
                previous = (previous + difference) & mask;
                restored.PushBack(previous);
                offset += fieldWidth;
            }

            values = std::move(restored);
            return true;
        }

        // --------------------------------------------------------------------
        //  Frame-of-Reference
        // --------------------------------------------------------------------

        /// <summary>
        /// Frame-of-Reference 编码：依次写入 元素个数(varint)、最小值(varint)、
        /// 每个元素相对最小值的非负差(varint)。
        /// </summary>
        /// <remarks>
        /// 先写个数，解码端才能在读取差值前预留容量并校验后续字节是否够用；
        /// 差值非负（因为基准是最小值），所以可直接用无符号 varint，
        /// 不必像 ZigZag 那样为负数额外花费符号位。
        /// </remarks>
        /// <param name="values">UInt64 序列；空输入返回空列表。</param>
        /// <returns>[count][min][diff...] 的字节序列。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeFor(const Collections::List<UInt64>& values)
        {
            Collections::List<Byte> output;
            const SizeType count = values.Count();
            if (count == 0)
            {
                return output;
            }

            UInt64 minimum = values[0];
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < minimum)
                {
                    minimum = values[index];
                }
            }

            Implementation::AppendVarint(output, static_cast<UInt64>(count));
            Implementation::AppendVarint(output, minimum);
            for (SizeType index = 0; index < count; ++index)
            {
                // values[index] >= minimum，故差值非负，varint 长度小。
                Implementation::AppendVarint(output, values[index] - minimum);
            }
            return output;
        }

        /// <summary>
        /// Frame-of-Reference 逆变换，严格校验 varint 截断、个数越界、加法溢出与尾部垃圾。
        /// </summary>
        /// <remarks>
        /// count 必须不超过剩余字节数，因为每个差值至少占 1 字节 varint；
        /// 这条检查同时把 count 限制在 SizeType 可表示范围内，防止恶意
        /// varint 触发超大 Reserve。base + diff 用差值大于 (max - base) 判断
        /// 溢出，避免无符号回绕产生"看起来成功但值错了"的结果。
        /// </remarks>
        /// <param name="encoded">FOR 编码字节序列。</param>
        /// <param name="values">输出列表；成功时写入还原结果，失败时不修改。</param>
        /// <returns>输入合法返回 true；否则返回 false。</returns>
        [[nodiscard]] static bool TryDecodeFor(const Collections::List<Byte>& encoded,
                                               Collections::List<UInt64>& values)
        {
            SizeType offset = 0;
            UInt64 count64 = 0;
            UInt64 minimum = 0;
            if (!Implementation::ReadVarint(encoded, offset, count64))
            {
                return false;
            }
            if (!Implementation::ReadVarint(encoded, offset, minimum))
            {
                return false;
            }

            // 空序列：编码器不会产生，但容忍它并要求后面没有多余字节。
            if (count64 == 0)
            {
                if (offset != encoded.Count())
                {
                    return false;
                }
                values.Clear();
                return true;
            }

            // 每个差值至少 1 字节：个数不可能超过剩余字节数。
            if (count64 > static_cast<UInt64>(encoded.Count() - offset))
            {
                return false;
            }
            const SizeType count = static_cast<SizeType>(count64);

            Collections::List<UInt64> restored;
            restored.Reserve(count);
            const UInt64 maximum = ~static_cast<UInt64>(0);
            for (SizeType index = 0; index < count; ++index)
            {
                UInt64 difference = 0;
                if (!Implementation::ReadVarint(encoded, offset, difference))
                {
                    return false;
                }
                if (difference > maximum - minimum)
                {
                    return false;  // base + diff 溢出 UInt64
                }
                restored.PushBack(minimum + difference);
            }

            if (offset != encoded.Count())
            {
                return false;  // 尾部多余字节：格式不合法
            }
            values = std::move(restored);
            return true;
        }

        // --------------------------------------------------------------------
        //  压缩比评估
        // --------------------------------------------------------------------

        /// <summary>
        /// 评估单调递增序列经 FOR 编码后的体积比：encoded.Count() / input.Count()。
        /// </summary>
        /// <remarks>
        /// 输入按"连续的 8 字节大端 UInt64"解释（即单调递增序列被存成 UInt64
        /// 后的字节流），不足 8 字节的尾部无法构成完整元素，解码时忽略，
        /// 但按 API 约定仍计入分母。空输入返回 0.0，避免除零。
        /// </remarks>
        /// <param name="input">单调递增 UInt64 序列的大端字节表示。</param>
        /// <returns>FOR 编码体积与原字节数之比；空输入为 0.0。</returns>
        [[nodiscard]] static Float64 CompressionRatio(const Collections::List<Byte>& input)
        {
            const SizeType total = input.Count();
            if (total == 0)
            {
                return 0.0;
            }
            const SizeType count = total / 8u;
            if (count == 0)
            {
                return 0.0;
            }

            Collections::List<UInt64> values;
            values.Reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                UInt64 value = 0;
                // 8 字节必然足够，且宽度合法；此处只解完整元素，尾部忽略。
                const bool decoded = Buffers::VariableLength::TryDecodeFixedBigEndian(
                    input.Data() + index * 8u, total, 8u, value);
                (void)decoded;  // total >= 8 且 width = 8，必成功
                values.PushBack(value);
            }

            const Collections::List<Byte> encoded = EncodeFor(values);
            return static_cast<Float64>(encoded.Count()) / static_cast<Float64>(total);
        }
    };
}  // namespace ASL::IO::Compression
