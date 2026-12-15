#pragma once

// ============================================================================
//  ASL/Buffers/VariableLength.h
//  变长整数编码（LEB128 / protobuf varint 家族）
//
//  为什么需要变长整数
//  --------------------------------------------------------------------------
//  协议里的小整数占绝大多数：字段号、长度、布尔、枚举、时间差。若一律用
//  固定 8 字节，一条 20 字节的消息能膨胀到 100 字节以上。LEB128（Little
//  Endian Base 128）把整数按 7 位一组切开，每组占一个字节，除最后一组外
//  最高位置 1 表示"后面还有"。于是：
//
//      0 .. 127          → 1 字节
//      128 .. 16383      → 2 字节
//      ...
//      2^63 .. 2^64-1    → 10 字节（64 / 7 向上取整 = 10，最坏情况比定长多 2 字节）
//
//  这正是 protobuf 的 varint 定义（protobuf 文档 "Base 128 Varints"），
//  也是 DWARF、WebAssembly、Git packfile 的整数编码。encode 300 得到
//  `ac 02`：300 = 0b1_0010_1100 → 低 7 位 010_1100 = 0x2C，置续位得 0xAC；
//  高 7 位 000_0010 = 0x02，无续位；拼起来就是 `ac 02`。
//
//  有符号数：ZigZag
//  --------------------------------------------------------------------------
//  LEB128 本身只处理无符号数。若直接把 -1 的补码 0xFFFF...FF 塞进去，会
//  占满 10 字节——小负数反而最贵。ZigZag 把符号位搬到最低位再取反：
//
//      zigzag(n) = (n << 1) ^ (n >> 63)
//
//  于是 0 → 0、-1 → 1、1 → 2、-2 → 3、…，绝对值小的数映射到小的无符号数，
//  负数与正数交替占用 1、1、2、2、3、3… 字节。protobuf 的 sint32/sint64
//  就是这套编码（int32/int64 则是不做 ZigZag 的裸 varint，负数固定 10 字节）。
//
//  解码为什么必须做溢出判定
//  --------------------------------------------------------------------------
//  64 位值最多需要 ceil(64/7) = 10 个字节。第 10 个字节只承载第 63 位有效，
//  它的低 7 位里只有 bit0 有意义，bit1..bit6 一旦置位就说明原值 >= 2^64，
//  已经无法用 UInt64 表示。此时若照常左移 63 位再与，高位移出的位会被静默
//  丢弃，解码结果与编码方写入的值不等——这是"看起来成功、数据已经错了"的
//  最坏情况，所以必须显式拒绝（返回 false），而不是给出截断值。
//
//  同理，"读完 length 个字节仍没遇到最高位为 0 的终止字节"说明数据被截断
//  （发送方还在写，或缓冲边界切断了消息），必须返回 false；把它当成
//  "值就是已读部分"会让调用方把半条消息当成完整值继续解析。
//
//  失败时的不写脏约定
//  --------------------------------------------------------------------------
//  所有 Try* 在返回 false 时**不修改** value / consumed：内部先算到局部变量，
//  成功才回写。这样调用方可以放心地把上一次的结果留在原处，也可以用
//  `if (!TryDecode(...))` 之外的分支复用同一个变量；需要确定值时由调用方
//  自行初始化（通常是 0）。编码侧同理：容量不足时一个字节都不写，避免留下
//  半截 varint 让后续字节流错位。
//
//  定宽字段
//  --------------------------------------------------------------------------
//  协议里并非所有字段都适合变长：时间戳、哈希前缀、长度前缀回填、以及与
//  硬件 / 已有二进制格式对接的字段必须是固定宽度。EncodeFixed* 只写低
//  `width` 个字节（高位被截断，这是定宽字段的既定语义，不是错误），
//  供 `width` 为 1..8 使用。
//
//  用法
//  --------------------------------------------------------------------------
//      Byte buffer[10];
//      SizeType n = Buffers::VariableLength::EncodeUnsigned(300, buffer, sizeof(buffer));
//      // buffer[0..n) == ac 02
//
//      UInt64 value = 0;
//      SizeType consumed = 0;
//      if (Buffers::VariableLength::TryDecodeUnsigned(buffer, n, value, consumed))
//      {
//          // value == 300, consumed == 2
//      }
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Buffers
{
    /// <summary>变长整数与定宽整数的字节级编解码（LEB128 / protobuf varint）。</summary>
    /// <remarks>
    /// 全部为静态函数、无状态、无分配：可直接用于解析热路径与栈上小缓冲。
    /// 编码结果与 protobuf 的 varint / sint32 / sint64 逐字节兼容。
    /// </remarks>
    class VariableLength final
    {
    public:
        /// <summary>UInt64 用 LEB128 编码后的最大字节数：ceil(64 / 7) = 10。</summary>
        static constexpr SizeType MaximumEncodedBytes = 10;

        /// <summary>定宽编解码允许的最小宽度（字节）。</summary>
        static constexpr SizeType MinimumFixedWidth = 1;

        /// <summary>定宽编解码允许的最大宽度（字节），等于 UInt64 的宽度。</summary>
        static constexpr SizeType MaximumFixedWidth = 8;

        // --------------------------------------------------------------------
        //  无符号 LEB128
        // --------------------------------------------------------------------

        /// <summary>把无符号整数编码为 LEB128（protobuf varint）字节序列。</summary>
        /// <param name="value">待编码的值。</param>
        /// <param name="output">输出缓冲起点，至少要有 <paramref name="capacity"/> 字节。</param>
        /// <param name="capacity">输出缓冲可写字节数。</param>
        /// <returns>写入的字节数；<paramref name="output"/> 为空或容量不足时返回 0，且不写入任何字节。</returns>
        /// <remarks>
        /// 先算出总长度再动手写，是为了保证"要么全写、要么不写"：varint 没有
        /// 自描述长度，半截编码会被解码方当成另一条更长的值，错误会一路传播。
        /// </remarks>
        [[nodiscard]] static SizeType EncodeUnsigned(UInt64 value, Byte* output, SizeType capacity) noexcept
        {
            if (output == nullptr)
            {
                return 0;
            }

            const SizeType required = GetUnsignedSize(value);
            if (capacity < required)
            {
                return 0;
            }

            SizeType written = 0;
            // 每轮取低 7 位，剩余部分右移 7 位；只要还有剩余，当前字节就置续位 0x80
            while (value >= 0x80u)
            {
                output[written] = static_cast<Byte>((value & 0x7Fu) | 0x80u);
                ++written;
                value >>= 7;
            }
            // 最后一组必然 < 0x80，不置续位，解码方见到它就收尾
            output[written] = static_cast<Byte>(value);
            return written + 1;
        }

        /// <summary>计算无符号整数编码后占用的字节数。</summary>
        /// <param name="value">待测量的值。</param>
        /// <returns>字节数，范围 1..10；0 也占 1 字节（编码为 <c>00</c>）。</returns>
        [[nodiscard]] static SizeType GetUnsignedSize(UInt64 value) noexcept
        {
            // 0 必须返回 1 而不是 0：零值仍需一个终止字节，否则解码方无从判断字段存在
            SizeType size = 1;
            while (value >= 0x80u)
            {
                value >>= 7;
                ++size;
            }
            return size;
        }

        /// <summary>解码 LEB128（protobuf varint）字节序列。</summary>
        /// <param name="data">输入起点，可为空（仅当 <paramref name="length"/> 为 0 时合法）。</param>
        /// <param name="length">输入可用字节数。</param>
        /// <param name="value">成功时写入解码结果；失败时保持原值不变。</param>
        /// <param name="consumed">成功时写入消耗的字节数；失败时保持原值不变。</param>
        /// <returns>成功返回 true；数据截断、超出 64 位范围或参数非法时返回 false。</returns>
        /// <remarks>
        /// 失败条件（均为 false，不做任何回写）：
        /// * <paramref name="data"/> 为空；
        /// * <paramref name="length"/> 为 0（空输入连终止字节都没有）；
        /// * 读完 <paramref name="length"/> 个字节仍无终止字节 —— 数据被截断；
        /// * 已经读到第 10 个字节却仍未终止 —— 64 位 LEB128 不可能超过 10 字节；
        /// * 第 10 个字节的低 7 位中出现 bit1..bit6 —— 原值 >= 2^64，溢出。
        /// </remarks>
        [[nodiscard]] static bool TryDecodeUnsigned(const Byte* data, SizeType length,
                                                    UInt64& value, SizeType& consumed) noexcept
        {
            if (data == nullptr || length == 0)
            {
                return false;
            }

            UInt64 result = 0;
            const SizeType limit = (length < MaximumEncodedBytes) ? length : MaximumEncodedBytes;

            for (SizeType index = 0; index < limit; ++index)
            {
                const Byte current = data[index];

                // 第 10 个字节（下标 9）只剩 bit0 对 64 位值有贡献；bit1..bit6 置位
                // 意味着原值 >= 2^64，左移 63 位会把它们静默丢弃，必须拒绝
                if (index == MaximumEncodedBytes - 1 && (current & 0x7Eu) != 0)
                {
                    return false;
                }

                result |= static_cast<UInt64>(current & 0x7Fu) << (index * 7);

                if ((current & 0x80u) == 0)
                {
                    // 见到无续位的字节即终止，后续字节属于下一个字段
                    value = result;
                    consumed = index + 1;
                    return true;
                }
            }

            // 循环走完：要么数据在终止字节之前就耗尽（截断），要么 10 个字节全是续位（溢出）
            return false;
        }

        // --------------------------------------------------------------------
        //  有符号数：ZigZag + LEB128
        // --------------------------------------------------------------------

        /// <summary>把有符号整数按"ZigZag 再 LEB128"编码（protobuf sint32 / sint64）。</summary>
        /// <param name="value">待编码的值。</param>
        /// <param name="output">输出缓冲起点。</param>
        /// <param name="capacity">输出缓冲可写字节数。</param>
        /// <returns>写入的字节数；容量不足时返回 0，且不写入任何字节。</returns>
        [[nodiscard]] static SizeType EncodeSigned(Int64 value, Byte* output, SizeType capacity) noexcept
        {
            return EncodeUnsigned(ZigZagEncode(value), output, capacity);
        }

        /// <summary>解码"ZigZag + LEB128"序列。</summary>
        /// <param name="data">输入起点。</param>
        /// <param name="length">输入可用字节数。</param>
        /// <param name="value">成功时写入解码结果；失败时保持原值不变。</param>
        /// <param name="consumed">成功时写入消耗的字节数；失败时保持原值不变。</param>
        /// <returns>成功返回 true；判定条件与 <see cref="TryDecodeUnsigned"/> 完全一致。</returns>
        [[nodiscard]] static bool TryDecodeSigned(const Byte* data, SizeType length,
                                                  Int64& value, SizeType& consumed) noexcept
        {
            UInt64 raw = 0;
            SizeType used = 0;
            if (!TryDecodeUnsigned(data, length, raw, used))
            {
                return false;
            }

            value = ZigZagDecode(raw);
            consumed = used;
            return true;
        }

        /// <summary>把有符号整数映射为无符号整数（ZigZag）：0→0、-1→1、1→2、-2→3。</summary>
        /// <param name="value">待映射的值。</param>
        /// <returns>映射后的无符号值。</returns>
        /// <remarks>
        /// 数学定义是 <c>(n &lt;&lt; 1) ^ (n &gt;&gt; 63)</c>，其中右移为算术右移（负数得全 1）。
        /// 直接这样写有两处坑：对负的有符号数左移在 C++ 里是未定义行为；有符号
        /// 右移是实现定义行为（虽然 MSVC / GCC / Clang 都是算术右移）。因此这里
        /// 先转成 UInt64 做左移（无符号移位有明确模 2^64 语义），再用
        /// <c>value &lt; 0</c> 生成全 1 掩码代替算术右移的结果，二者逐位等价。
        /// </remarks>
        [[nodiscard]] static UInt64 ZigZagEncode(Int64 value) noexcept
        {
            const UInt64 bits = static_cast<UInt64>(value);
            const UInt64 signMask = (value < 0) ? ~static_cast<UInt64>(0) : static_cast<UInt64>(0);
            return (bits << 1) ^ signMask;
        }

        /// <summary>ZigZag 逆映射：0→0、1→-1、2→1、3→-2。</summary>
        /// <param name="value">ZigZag 编码后的无符号值。</param>
        /// <returns>还原出的有符号值。</returns>
        /// <remarks>
        /// 最低位是符号位：0 表示原值非负，1 表示原值为负。右移一位得到绝对值，
        /// 负值时再按位取反（等价于 <c>-1 - (v &gt;&gt; 1)</c>）。C++20 起无符号到
        /// 有符号的转换被定义为模 2^64 映射（P0907），所以直接 static_cast 即可，
        /// 不依赖实现。
        /// </remarks>
        [[nodiscard]] static Int64 ZigZagDecode(UInt64 value) noexcept
        {
            const UInt64 magnitude = value >> 1;
            // 0 - (value & 1)：符号位为 1 时得到全 1，异或后正好是各位取反
            const UInt64 signMask = static_cast<UInt64>(0) - (value & 0x1u);
            return static_cast<Int64>(magnitude ^ signMask);
        }

        // --------------------------------------------------------------------
        //  定宽大端 / 小端
        // --------------------------------------------------------------------

        /// <summary>把整数按大端（网络字节序）写入固定宽度字段。</summary>
        /// <param name="value">待写入的值。</param>
        /// <param name="output">输出缓冲起点。</param>
        /// <param name="width">字段宽度，必须为 1..8。</param>
        /// <returns>写入的字节数（等于 <paramref name="width"/>）；宽度非法或指针为空时返回 0。</returns>
        /// <remarks>
        /// 只写低 <paramref name="width"/> 个字节，高于该宽度的高位被静默截断——
        /// 定宽字段的语义就是"值必须已经落在字段范围内"，由调用方负责范围检查；
        /// 这里再返回一次宽度，便于调用方推进写指针。
        /// </remarks>
        [[nodiscard]] static SizeType EncodeFixedBigEndian(UInt64 value, Byte* output, SizeType width) noexcept
        {
            if (output == nullptr || width < MinimumFixedWidth || width > MaximumFixedWidth)
            {
                return 0;
            }

            // 高位在前：第 0 个字节是全值中最高那一段
            for (SizeType index = 0; index < width; ++index)
            {
                const SizeType shift = (width - 1 - index) * 8;
                output[index] = static_cast<Byte>((value >> shift) & 0xFFu);
            }
            return width;
        }

        /// <summary>把整数按小端写入固定宽度字段（x86 / ARM 原生顺序）。</summary>
        /// <param name="value">待写入的值。</param>
        /// <param name="output">输出缓冲起点。</param>
        /// <param name="width">字段宽度，必须为 1..8。</param>
        /// <returns>写入的字节数（等于 <paramref name="width"/>）；宽度非法或指针为空时返回 0。</returns>
        /// <remarks>
        /// 逐字节移位而非 memcpy：结果与主机字节序无关，且不需要对齐，
        /// 可直接写进任意偏移的协议缓冲。
        /// </remarks>
        [[nodiscard]] static SizeType EncodeFixedLittleEndian(UInt64 value, Byte* output, SizeType width) noexcept
        {
            if (output == nullptr || width < MinimumFixedWidth || width > MaximumFixedWidth)
            {
                return 0;
            }

            // 低位在前：第 0 个字节就是值的最低位
            for (SizeType index = 0; index < width; ++index)
            {
                output[index] = static_cast<Byte>((value >> (index * 8)) & 0xFFu);
            }
            return width;
        }

        /// <summary>从固定宽度大端字段读取整数。</summary>
        /// <param name="data">输入起点。</param>
        /// <param name="length">输入可用字节数，必须不小于 <paramref name="width"/>。</param>
        /// <param name="width">字段宽度，必须为 1..8。</param>
        /// <param name="value">成功时写入结果；失败时保持原值不变。</param>
        /// <returns>成功返回 true；宽度非法、指针为空或数据不足时返回 false。</returns>
        /// <remarks>
        /// 定宽字段自带长度，不存在"截断也能解一半"的歧义：字节数不够就是
        /// 数据不完整，必须整体失败，因此不做部分填充。
        /// </remarks>
        [[nodiscard]] static bool TryDecodeFixedBigEndian(const Byte* data, SizeType length,
                                                          SizeType width, UInt64& value) noexcept
        {
            if (data == nullptr || width < MinimumFixedWidth || width > MaximumFixedWidth ||
                length < width)
            {
                return false;
            }

            UInt64 result = 0;
            for (SizeType index = 0; index < width; ++index)
            {
                result = (result << 8) | static_cast<UInt64>(data[index]);
            }
            value = result;
            return true;
        }

        /// <summary>从固定宽度小端字段读取整数。</summary>
        /// <param name="data">输入起点。</param>
        /// <param name="length">输入可用字节数，必须不小于 <paramref name="width"/>。</param>
        /// <param name="width">字段宽度，必须为 1..8。</param>
        /// <param name="value">成功时写入结果；失败时保持原值不变。</param>
        /// <returns>成功返回 true；宽度非法、指针为空或数据不足时返回 false。</returns>
        [[nodiscard]] static bool TryDecodeFixedLittleEndian(const Byte* data, SizeType length,
                                                             SizeType width, UInt64& value) noexcept
        {
            if (data == nullptr || width < MinimumFixedWidth || width > MaximumFixedWidth ||
                length < width)
            {
                return false;
            }

            UInt64 result = 0;
            // 从最高字节往低字节累加，最后一次移位落在 bit0 上，无需额外的字节交换
            for (SizeType index = width; index > 0; --index)
            {
                result = (result << 8) | static_cast<UInt64>(data[index - 1]);
            }
            value = result;
            return true;
        }
    };
}  // namespace ASL::Buffers
