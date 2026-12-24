#pragma once

/// <summary>
/// ASL/Net/Http/Hpack.h —— HPACK 头部压缩（RFC 7541）编解码。
/// </summary>
/// <remarks>
/// <para>
/// 为什么需要本模块：HTTP/2 的 HEADERS / PUSH_PROMISE / CONTINUATION 帧载荷是
/// HPACK 压缩后的头部块（RFC 9113 §4.3）。帧层（Http2Framing.h）刻意只搬运
/// 不透明字节，把"压缩/解压"留白；本文件正是填补这块留白——它只处理头部块的
/// 字节语义，不碰连接、流与帧边界，因此可以被帧层、客户端、服务端以任意组合复用。
/// </para>
/// <para>
/// 三层结构，对应 RFC 7541 的三个抽象层：
/// <list type="number">
///   <item>§5.1 整数表示 与 §5.2 字符串字面量（含 Huffman）——纯静态函数，无状态；</item>
///   <item>§2.3.1 静态表（61 项，编译期常量）与 §2.3.2 动态表（FIFO，§4.4 逐出）；</item>
///   <item>§6 头部块表示法——由 <see cref="Decoder"/> / <see cref="Encoder"/> 持有
///         各自的动态表状态（HPACK 是有状态的：同一个连接内两个方向各自维护一张表）。</item>
/// </list>
/// </para>
/// <para>
/// 为什么解码器与编码器是两个对象而不是一个门面：RFC 7541 §2.2 规定动态表是
/// "每个方向一张"——请求方向与响应方向互不共享，甚至压缩/解压两侧的表内容也
/// 不必一致（编码端可以选择不索引）。两个独立对象能把这一约束表达在类型上。
/// </para>
/// <para>
/// 边界：本模块不实现 §6.3 的 SETTINGS_HEADER_TABLE_SIZE 协商流程本身（那是帧层
/// 与连接层的事），但提供了 <see cref="Encoder::SetMaxDynamicTableSize"/> 用于在
/// 收到对端 SETTINGS 后让下一个头部块以 §6.3 的动态表大小更新开头；解码端则按
/// §6.3 拒绝超过本端通告上限的更新值。
/// </para>
/// <para>
/// 依赖：仅 ASL/Core/Types.h、ASL/String.h、ASL/Collections/List.h 与标准库
/// &lt;cstdint&gt; / &lt;utility&gt; / &lt;vector&gt;。Huffman 表与静态表都是
/// inline constexpr，header-only 且无任何静态初始化顺序问题。
/// </para>
/// </remarks>

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

#include <cstdint>
#include <utility>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>
    /// 内部实现细节：Huffman 码表、解码树、整数/字符串写入原语。
    /// </summary>
    /// <remarks>
    /// 放在 <c>Implementation</c> 命名空间里，是为了让公开 API 面只暴露 RFC 概念
    /// （整数、字符串、编码器、解码器），而不把"码表长什么样""解码树怎么建"这类
    /// 可替换的实现选择泄漏给调用方。
    /// </remarks>
    namespace Implementation
    {
        /// <summary>一个 Huffman 码字：<c>Code</c> 是右对齐的码值，<c>BitLength</c> 是位长（RFC 7541 §5.2）。</summary>
        struct HuffmanCode
        {
            /// <summary>码字，按最低位对齐（对应附录 B 的 "code as hex" 列）。</summary>
            UInt32 Code;
            /// <summary>码字位长（对应附录 B 的 "len" 列），5..30。</summary>
            UInt8 BitLength;
        };

        /// <summary>
        /// RFC 7541 附录 B 的完整 Huffman 码表，共 257 项（0..255 字节 + 256 = EOS）。
        /// </summary>
        /// <remarks>
        /// <para>
        /// 来源：RFC 7541（HPACK, May 2015）附录 B "Huffman Code" 的 code as hex / len
        /// 两列，逐项录入，未做任何推导或改写。录入后做过两项机器校验：
        /// (1) 任意两项互不为前缀（前缀码合法性）；
        /// (2) Kraft 和 Σ2^-len 恰为 1.0（码树是满二叉树，因此解码时任意比特路径
        ///     都必然落到某个叶子上，不存在"死路"）。
        /// </para>
        /// <para>
        /// 为什么不用运行时构造的规范 Huffman 码：附录 B 的码表不是纯规范的
        /// （RFC 明确说 "with some tweaking to ensure that no symbol has a unique
        /// code length"），必须原样使用，否则与对端不兼容。
        /// </para>
        /// </remarks>
        inline constexpr HuffmanCode HuffmanCodes[257] =
        {
            {0x00001ff8u, 13}, {0x007fffd8u, 23}, {0x0fffffe2u, 28}, {0x0fffffe3u, 28},  // 0..3
            {0x0fffffe4u, 28}, {0x0fffffe5u, 28}, {0x0fffffe6u, 28}, {0x0fffffe7u, 28},  // 4..7
            {0x0fffffe8u, 28}, {0x00ffffeau, 24}, {0x3ffffffcu, 30}, {0x0fffffe9u, 28},  // 8..11
            {0x0fffffeau, 28}, {0x3ffffffdu, 30}, {0x0fffffebu, 28}, {0x0fffffecu, 28},  // 12..15
            {0x0fffffedu, 28}, {0x0fffffeeu, 28}, {0x0fffffefu, 28}, {0x0ffffff0u, 28},  // 16..19
            {0x0ffffff1u, 28}, {0x0ffffff2u, 28}, {0x3ffffffeu, 30}, {0x0ffffff3u, 28},  // 20..23
            {0x0ffffff4u, 28}, {0x0ffffff5u, 28}, {0x0ffffff6u, 28}, {0x0ffffff7u, 28},  // 24..27
            {0x0ffffff8u, 28}, {0x0ffffff9u, 28}, {0x0ffffffau, 28}, {0x0ffffffbu, 28},  // 28..31
            {0x00000014u,  6}, {0x000003f8u, 10}, {0x000003f9u, 10}, {0x00000ffau, 12},  // 32..35
            {0x00001ff9u, 13}, {0x00000015u,  6}, {0x000000f8u,  8}, {0x000007fau, 11},  // 36..39
            {0x000003fau, 10}, {0x000003fbu, 10}, {0x000000f9u,  8}, {0x000007fbu, 11},  // 40..43
            {0x000000fau,  8}, {0x00000016u,  6}, {0x00000017u,  6}, {0x00000018u,  6},  // 44..47
            {0x00000000u,  5}, {0x00000001u,  5}, {0x00000002u,  5}, {0x00000019u,  6},  // 48..51
            {0x0000001au,  6}, {0x0000001bu,  6}, {0x0000001cu,  6}, {0x0000001du,  6},  // 52..55
            {0x0000001eu,  6}, {0x0000001fu,  6}, {0x0000005cu,  7}, {0x000000fbu,  8},  // 56..59
            {0x00007ffcu, 15}, {0x00000020u,  6}, {0x00000ffbu, 12}, {0x000003fcu, 10},  // 60..63
            {0x00001ffau, 13}, {0x00000021u,  6}, {0x0000005du,  7}, {0x0000005eu,  7},  // 64..67
            {0x0000005fu,  7}, {0x00000060u,  7}, {0x00000061u,  7}, {0x00000062u,  7},  // 68..71
            {0x00000063u,  7}, {0x00000064u,  7}, {0x00000065u,  7}, {0x00000066u,  7},  // 72..75
            {0x00000067u,  7}, {0x00000068u,  7}, {0x00000069u,  7}, {0x0000006au,  7},  // 76..79
            {0x0000006bu,  7}, {0x0000006cu,  7}, {0x0000006du,  7}, {0x0000006eu,  7},  // 80..83
            {0x0000006fu,  7}, {0x00000070u,  7}, {0x00000071u,  7}, {0x00000072u,  7},  // 84..87
            {0x000000fcu,  8}, {0x00000073u,  7}, {0x000000fdu,  8}, {0x00001ffbu, 13},  // 88..91
            {0x0007fff0u, 19}, {0x00001ffcu, 13}, {0x00003ffcu, 14}, {0x00000022u,  6},  // 92..95
            {0x00007ffdu, 15}, {0x00000003u,  5}, {0x00000023u,  6}, {0x00000004u,  5},  // 96..99
            {0x00000024u,  6}, {0x00000005u,  5}, {0x00000025u,  6}, {0x00000026u,  6},  // 100..103
            {0x00000027u,  6}, {0x00000006u,  5}, {0x00000074u,  7}, {0x00000075u,  7},  // 104..107
            {0x00000028u,  6}, {0x00000029u,  6}, {0x0000002au,  6}, {0x00000007u,  5},  // 108..111
            {0x0000002bu,  6}, {0x00000076u,  7}, {0x0000002cu,  6}, {0x00000008u,  5},  // 112..115
            {0x00000009u,  5}, {0x0000002du,  6}, {0x00000077u,  7}, {0x00000078u,  7},  // 116..119
            {0x00000079u,  7}, {0x0000007au,  7}, {0x0000007bu,  7}, {0x00007ffeu, 15},  // 120..123
            {0x000007fcu, 11}, {0x00003ffdu, 14}, {0x00001ffdu, 13}, {0x0ffffffcu, 28},  // 124..127
            {0x000fffe6u, 20}, {0x003fffd2u, 22}, {0x000fffe7u, 20}, {0x000fffe8u, 20},  // 128..131
            {0x003fffd3u, 22}, {0x003fffd4u, 22}, {0x003fffd5u, 22}, {0x007fffd9u, 23},  // 132..135
            {0x003fffd6u, 22}, {0x007fffdau, 23}, {0x007fffdbu, 23}, {0x007fffdcu, 23},  // 136..139
            {0x007fffddu, 23}, {0x007fffdeu, 23}, {0x00ffffebu, 24}, {0x007fffdfu, 23},  // 140..143
            {0x00ffffecu, 24}, {0x00ffffedu, 24}, {0x003fffd7u, 22}, {0x007fffe0u, 23},  // 144..147
            {0x00ffffeeu, 24}, {0x007fffe1u, 23}, {0x007fffe2u, 23}, {0x007fffe3u, 23},  // 148..151
            {0x007fffe4u, 23}, {0x001fffdcu, 21}, {0x003fffd8u, 22}, {0x007fffe5u, 23},  // 152..155
            {0x003fffd9u, 22}, {0x007fffe6u, 23}, {0x007fffe7u, 23}, {0x00ffffefu, 24},  // 156..159
            {0x003fffdau, 22}, {0x001fffddu, 21}, {0x000fffe9u, 20}, {0x003fffdbu, 22},  // 160..163
            {0x003fffdcu, 22}, {0x007fffe8u, 23}, {0x007fffe9u, 23}, {0x001fffdeu, 21},  // 164..167
            {0x007fffeau, 23}, {0x003fffddu, 22}, {0x003fffdeu, 22}, {0x00fffff0u, 24},  // 168..171
            {0x001fffdfu, 21}, {0x003fffdfu, 22}, {0x007fffebu, 23}, {0x007fffecu, 23},  // 172..175
            {0x001fffe0u, 21}, {0x001fffe1u, 21}, {0x003fffe0u, 22}, {0x001fffe2u, 21},  // 176..179
            {0x007fffedu, 23}, {0x003fffe1u, 22}, {0x007fffeeu, 23}, {0x007fffefu, 23},  // 180..183
            {0x000fffeau, 20}, {0x003fffe2u, 22}, {0x003fffe3u, 22}, {0x003fffe4u, 22},  // 184..187
            {0x007ffff0u, 23}, {0x003fffe5u, 22}, {0x003fffe6u, 22}, {0x007ffff1u, 23},  // 188..191
            {0x03ffffe0u, 26}, {0x03ffffe1u, 26}, {0x000fffebu, 20}, {0x0007fff1u, 19},  // 192..195
            {0x003fffe7u, 22}, {0x007ffff2u, 23}, {0x003fffe8u, 22}, {0x01ffffecu, 25},  // 196..199
            {0x03ffffe2u, 26}, {0x03ffffe3u, 26}, {0x03ffffe4u, 26}, {0x07ffffdeu, 27},  // 200..203
            {0x07ffffdfu, 27}, {0x03ffffe5u, 26}, {0x00fffff1u, 24}, {0x01ffffedu, 25},  // 204..207
            {0x0007fff2u, 19}, {0x001fffe3u, 21}, {0x03ffffe6u, 26}, {0x07ffffe0u, 27},  // 208..211
            {0x07ffffe1u, 27}, {0x03ffffe7u, 26}, {0x07ffffe2u, 27}, {0x00fffff2u, 24},  // 212..215
            {0x001fffe4u, 21}, {0x001fffe5u, 21}, {0x03ffffe8u, 26}, {0x03ffffe9u, 26},  // 216..219
            {0x0ffffffdu, 28}, {0x07ffffe3u, 27}, {0x07ffffe4u, 27}, {0x07ffffe5u, 27},  // 220..223
            {0x000fffecu, 20}, {0x00fffff3u, 24}, {0x000fffedu, 20}, {0x001fffe6u, 21},  // 224..227
            {0x003fffe9u, 22}, {0x001fffe7u, 21}, {0x001fffe8u, 21}, {0x007ffff3u, 23},  // 228..231
            {0x003fffeau, 22}, {0x003fffebu, 22}, {0x01ffffeeu, 25}, {0x01ffffefu, 25},  // 232..235
            {0x00fffff4u, 24}, {0x00fffff5u, 24}, {0x03ffffeau, 26}, {0x007ffff4u, 23},  // 236..239
            {0x03ffffebu, 26}, {0x07ffffe6u, 27}, {0x03ffffecu, 26}, {0x03ffffedu, 26},  // 240..243
            {0x07ffffe7u, 27}, {0x07ffffe8u, 27}, {0x07ffffe9u, 27}, {0x07ffffeau, 27},  // 244..247
            {0x07ffffebu, 27}, {0x0ffffffeu, 28}, {0x07ffffecu, 27}, {0x07ffffedu, 27},  // 248..251
            {0x07ffffeeu, 27}, {0x07ffffefu, 27}, {0x07fffff0u, 27}, {0x03ffffeeu, 26},  // 252..255
            {0x3fffffffu, 30},                                                             // 256 (EOS)
        };

        /// <summary>Huffman 解码树的节点：两个孩子下标 + 叶子上的符号编号（-1 表示内部节点）。</summary>
        struct HuffmanNode
        {
            /// <summary>按下一个比特（0 / 1）分支到的子节点下标，-1 表示不存在。</summary>
            Int32 Child[2];
            /// <summary>叶子对应的符号（0..256），内部节点为 -1。</summary>
            Int32 Symbol;
        };

        /// <summary>
        /// 取得（惰性构建一次的）Huffman 解码树。
        /// </summary>
        /// <remarks>
        /// 为什么建树而不是逐比特比对 257 个码字：树查找是每比特一次数组索引，
        /// 与符号数无关；逐比特比对最坏 257 次/比特。树在首次调用时构建一次，
        /// C++11 起的函数内 static 初始化是线程安全的（魔法静态），因此本函数
        /// 可以安全地被多线程解码器并发调用。
        /// </remarks>
        /// <returns>节点数组，下标 0 为根。</returns>
        inline const std::vector<HuffmanNode>& GetHuffmanDecodeTree()
        {
            static const std::vector<HuffmanNode> tree = []
            {
                std::vector<HuffmanNode> nodes;
                nodes.push_back(HuffmanNode{{-1, -1}, -1});
                for (Int32 symbol = 0; symbol < 257; ++symbol)
                {
                    const UInt32 code = HuffmanCodes[symbol].Code;
                    const Int32 bitLength = static_cast<Int32>(HuffmanCodes[symbol].BitLength);
                    Int32 node = 0;
                    for (Int32 bitIndex = bitLength - 1; bitIndex >= 0; --bitIndex)
                    {
                        const Int32 bit = static_cast<Int32>((code >> bitIndex) & 1u);
                        if (nodes[static_cast<SizeType>(node)].Child[bit] < 0)
                        {
                            nodes[static_cast<SizeType>(node)].Child[bit] =
                                static_cast<Int32>(nodes.size());
                            nodes.push_back(HuffmanNode{{-1, -1}, -1});
                        }
                        node = nodes[static_cast<SizeType>(node)].Child[bit];
                    }
                    nodes[static_cast<SizeType>(node)].Symbol = symbol;
                }
                return nodes;
            }();
            return tree;
        }

        /// <summary>计算文本经 Huffman 编码后的字节数（不实际编码），用于判断是否值得压缩。</summary>
        /// <param name="text">待测量的文本。</param>
        /// <returns>编码后的字节数（向上取整，含末尾填充）。</returns>
        inline SizeType HuffmanEncodedLength(const String& text) noexcept
        {
            UInt64 totalBits = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const UInt32 symbol = static_cast<UInt32>(static_cast<unsigned char>(text[i]));
                totalBits += HuffmanCodes[symbol].BitLength;
            }
            return static_cast<SizeType>((totalBits + 7) / 8);
        }

        /// <summary>把文本按 RFC 7541 附录 B 的码表编码为 Huffman 位流，末尾补 1（§5.2）。</summary>
        /// <param name="text">待编码文本，按无符号字节解释。</param>
        /// <param name="output">追加写入的目标字节流。</param>
        /// <remarks>
        /// RFC 7541 §5.2 要求：字符串结尾若不足一个字节，用 EOS 码字（全 1）的
        /// <em>前缀</em> 填充，最多 7 位。全 1 填充正好满足"填充是 EOS 的前缀且
        /// 不是 EOS 本身"，因此这里直接补 1 位即可。
        /// </remarks>
        template <typename TOutput>
inline void HuffmanEncode(const String& text, TOutput& output)
        {
            UInt64 accumulator = 0;
            Int32 pendingBits = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const UInt32 symbol = static_cast<UInt32>(static_cast<unsigned char>(text[i]));
                const UInt32 code = HuffmanCodes[symbol].Code;
                const Int32 bitLength = static_cast<Int32>(HuffmanCodes[symbol].BitLength);
                accumulator = (accumulator << bitLength) | code;
                pendingBits += bitLength;
                while (pendingBits >= 8)
                {
                    pendingBits -= 8;
                    output.push_back(static_cast<Byte>((accumulator >> pendingBits) & 0xFFu));
                }
                // 清掉已输出字节残留的高位，保证 accumulator 只持有 pendingBits 个有效位，
                // 下一次左移时不会把有效位挤出 64 位窗口。
                accumulator &= (pendingBits == 0) ? 0ull : ((1ull << pendingBits) - 1ull);
            }
            if (pendingBits > 0)
            {
                const Int32 paddingBits = 8 - pendingBits;
                const UInt64 padded = (accumulator << paddingBits) | ((1ull << paddingBits) - 1ull);
                output.push_back(static_cast<Byte>(padded & 0xFFu));
            }
        }

        /// <summary>
        /// 解码 Huffman 位流，并强制执行 RFC 7541 §5.2 的填充与 EOS 规则。
        /// </summary>
        /// <param name="data">Huffman 载荷起始位置（不含长度前缀）。</param>
        /// <param name="length">载荷字节数。</param>
        /// <param name="text">成功时写入解码结果。</param>
        /// <returns>位流合法时为 true；出现 EOS 符号、非法码字或非法填充时返回 false。</returns>
        inline bool HuffmanDecode(const Byte* data, SizeType length, String& text)
        {
            const std::vector<HuffmanNode>& tree = GetHuffmanDecodeTree();
            String decoded;
            decoded.Reserve(length);
            Int32 node = 0;
            SizeType bitsSinceSymbol = 0;
            bool paddingAllOnes = true;

            for (SizeType i = 0; i < length; ++i)
            {
                const Byte octet = data[i];
                for (Int32 shift = 7; shift >= 0; --shift)
                {
                    const Int32 bit = static_cast<Int32>((octet >> shift) & 1u);
                    const Int32 next = tree[static_cast<SizeType>(node)].Child[bit];
                    if (next < 0)
                    {
                        return false;
                    }
                    node = next;
                    ++bitsSinceSymbol;
                    if (bit == 0)
                    {
                        paddingAllOnes = false;
                    }
                    const Int32 symbol = tree[static_cast<SizeType>(node)].Symbol;
                    if (symbol >= 0)
                    {
                        // §5.2：EOS（256）不得出现在字符串字面量内部。它只能作为
                        // 填充的"前缀"存在，绝不能被完整解出。
                        if (symbol == 256)
                        {
                            return false;
                        }
                        decoded.PushBack(static_cast<char>(static_cast<unsigned char>(symbol)));
                        node = 0;
                        bitsSinceSymbol = 0;
                        paddingAllOnes = true;
                    }
                }
            }

            // §5.2：结尾填充必须严格少于 8 位，且必须是 EOS 的前缀（全 1）。
            // 0 位填充（正好字节对齐）也合法。
            if (bitsSinceSymbol > 7 || !paddingAllOnes)
            {
                return false;
            }
            text = std::move(decoded);
            return true;
        }

        /// <summary>把整数按 RFC 7541 §5.1 的 N 位前缀表示追加到字节流。</summary>
        /// <param name="output">追加写入的目标字节流。</param>
        /// <param name="value">要编码的非负整数。</param>
        /// <param name="prefixBits">前缀位数 1..8。</param>
        /// <param name="prefixFlags">首字节中前缀之外的高位（如 0x80 / 0x40 / 0x20）。</param>
        /// <remarks>
        /// §5.1 的算法：值小于 2^N-1 时直接放进前缀；否则前缀全填 1，剩余值按
        /// 7 位一组、低位在前的变长续码输出，最后一组的最高位为 0。
        /// </remarks>
        template <typename TOutput>
inline void AppendInteger(TOutput& output, UInt64 value, Int32 prefixBits, Byte prefixFlags)
        {
            const UInt32 mask = (prefixBits >= 8) ? 0xFFu : ((1u << prefixBits) - 1u);
            const Byte highBits = static_cast<Byte>(prefixFlags & static_cast<Byte>(~static_cast<Byte>(mask)));
            if (value < mask)
            {
                output.push_back(static_cast<Byte>(highBits | static_cast<Byte>(value)));
                return;
            }
            output.push_back(static_cast<Byte>(highBits | static_cast<Byte>(mask)));
            value -= mask;
            while (value >= 128)
            {
                output.push_back(static_cast<Byte>((value & 0x7Fu) | 0x80u));
                value >>= 7;
            }
            output.push_back(static_cast<Byte>(value));
        }

        /// <summary>把字符串字面量按 RFC 7541 §5.2 追加到字节流（H 位 + 7 位长度 + 载荷）。</summary>
        /// <param name="output">追加写入的目标字节流。</param>
        /// <param name="text">字符串内容。</param>
        /// <param name="allowHuffman">允许时仅在 Huffman 更短的情况下才用 Huffman（§5.2 允许编码端自由选择）。</param>
        template <typename TOutput>
inline void AppendString(TOutput& output, const String& text, bool allowHuffman)
        {
            if (allowHuffman && HuffmanEncodedLength(text) < text.Length())
            {
                // 先编码到局部向量（Huffman 要先知道长度才能写 7 位前缀），
                // 再逐个 push_back。不用 insert(end(), ...) 是因为
                // ASL::Collections::List 没有迭代器区间插入。
                std::vector<Byte> encoded;
                HuffmanEncode(text, encoded);
                AppendInteger(output, encoded.size(), 7, 0x80);
                for (Byte octet : encoded)
                {
                    output.push_back(octet);
                }
                return;
            }
            AppendInteger(output, text.Length(), 7, 0x00);
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output.push_back(static_cast<Byte>(static_cast<unsigned char>(text[i])));
            }
        }

        /// <summary>比较 ASL 字符串与 C 字面量是否逐字节相等（不构造临时 String）。</summary>
        /// <param name="text">待比较的字符串。</param>
        /// <param name="literal">以 '\0' 结尾的字面量。</param>
        /// <returns>相等时为 true。</returns>
        inline bool EqualsText(const String& text, const char* literal) noexcept
        {
            SizeType index = 0;
            for (; index < text.Length(); ++index)
            {
                if (literal[index] == '\0' || text[index] != literal[index])
                {
                    return false;
                }
            }
            return literal[index] == '\0';
        }

        /// <summary>RFC 7541 附录 A 的静态表行：名字与值都是编译期字符串常量。</summary>
        struct StaticEntry
        {
            /// <summary>头部名字（小写，HTTP/2 要求，RFC 9113 §8.2.1）。</summary>
            const char* Name;
            /// <summary>头部值，空串表示该条目只有名字。</summary>
            const char* Value;
        };

        /// <summary>
        /// 静态表，61 项，索引 1..61 对应数组下标 0..60（RFC 7541 附录 A / §2.3.1）。
        /// </summary>
        /// <remarks>
        /// 顺序是协议的一部分，不能按字母序重排：对端用同一个索引号引用同一条目。
        /// 表内容与附录 A 的 Table 1 逐行一致，顺序即索引。
        /// </remarks>
        inline constexpr StaticEntry StaticTable[61] =
        {
            {":authority", ""},
            {":method", "GET"},
            {":method", "POST"},
            {":path", "/"},
            {":path", "/index.html"},
            {":scheme", "http"},
            {":scheme", "https"},
            {":status", "200"},
            {":status", "204"},
            {":status", "206"},
            {":status", "304"},
            {":status", "400"},
            {":status", "404"},
            {":status", "500"},
            {"accept-charset", ""},
            {"accept-encoding", "gzip, deflate"},
            {"accept-language", ""},
            {"accept-ranges", ""},
            {"accept", ""},
            {"access-control-allow-origin", ""},
            {"age", ""},
            {"allow", ""},
            {"authorization", ""},
            {"cache-control", ""},
            {"content-disposition", ""},
            {"content-encoding", ""},
            {"content-language", ""},
            {"content-length", ""},
            {"content-location", ""},
            {"content-range", ""},
            {"content-type", ""},
            {"cookie", ""},
            {"date", ""},
            {"etag", ""},
            {"expect", ""},
            {"expires", ""},
            {"from", ""},
            {"host", ""},
            {"if-match", ""},
            {"if-modified-since", ""},
            {"if-none-match", ""},
            {"if-range", ""},
            {"if-unmodified-since", ""},
            {"last-modified", ""},
            {"link", ""},
            {"location", ""},
            {"max-forwards", ""},
            {"proxy-authenticate", ""},
            {"proxy-authorization", ""},
            {"range", ""},
            {"referer", ""},
            {"refresh", ""},
            {"retry-after", ""},
            {"server", ""},
            {"set-cookie", ""},
            {"strict-transport-security", ""},
            {"transfer-encoding", ""},
            {"user-agent", ""},
            {"vary", ""},
            {"via", ""},
            {"www-authenticate", ""},
        };
    }

    /// <summary>
    /// HPACK（RFC 7541）编解码门面：静态原语 + 有状态的 <see cref="Decoder"/> / <see cref="Encoder"/>。
    /// </summary>
    /// <remarks>
    /// <para>
    /// 为什么整数/字符串原语是静态的：§5.1 与 §5.2 的表示法不依赖任何表状态，
    /// 把它们做成静态函数后可以单独测试、单独复用（例如调试工具解析裸字段），
    /// 也让解码器的状态只剩"动态表"一件事。
    /// </para>
    /// </remarks>
    class Hpack
    {
    public:
        /// <summary>一个头部字段（名字, 值）。用 pair 而不是自定义结构，便于与既有 HttpHeaders 互转。</summary>
        using HeaderField = std::pair<String, String>;

        /// <summary>头部字段列表类型；顺序即线上顺序，必须保持。</summary>
        using HeaderList = Collections::List<HeaderField>;

        /// <summary>动态表默认上限 4096 字节（RFC 7541 §4.2 的 SETTINGS_HEADER_TABLE_SIZE 默认值）。</summary>
        static constexpr SizeType DefaultDynamicTableSize = 4096;

        /// <summary>
        /// 每个动态表条目的固定开销 32 字节（RFC 7541 §4.1：name.size + value.size + 32）。
        /// </summary>
        /// <remarks>
        /// 这 32 字节不是实现开销，而是协议规定的记账开销，目的是让对端能预估
        /// 解析一条头部所需的缓冲区；算错会导致两侧表大小不一致、索引错位。
        /// </remarks>
        static constexpr SizeType EntryOverhead = 32;

        /// <summary>静态表条目数（RFC 7541 §2.3.1，固定 61）。</summary>
        static constexpr SizeType StaticTableSize = 61;

        /// <summary>Huffman 码表符号数（256 个字节值 + EOS）。</summary>
        static constexpr SizeType HuffmanSymbolCount = 257;

        /// <summary>
        /// 按 RFC 7541 §5.1 编码一个非负整数。
        /// </summary>
        /// <param name="value">要编码的整数。</param>
        /// <param name="prefixBits">前缀位数 1..8。</param>
        /// <param name="prefixFlags">首字节中前缀之外的高位（例如 0x80 表示索引表示法）。</param>
        /// <returns>编码后的字节序列（至少 1 字节）。</returns>
        /// <remarks>
        /// 例：<c>EncodeInteger(1337, 5, 0)</c> 得到 <c>1f 9a 0a</c>（附录 C.1.2）。
        /// </remarks>
        static Collections::List<Byte> EncodeInteger(UInt64 value, Int32 prefixBits, Byte prefixFlags)
        {
            std::vector<Byte> buffer;
            Implementation::AppendInteger(buffer, value, prefixBits, prefixFlags);
            Collections::List<Byte> result;
            for (Byte octet : buffer)
            {
                result.PushBack(octet);
            }
            return result;
        }

        /// <summary>
        /// 按 RFC 7541 §5.1 解码一个带 N 位前缀的整数。
        /// </summary>
        /// <param name="data">输入起始位置。</param>
        /// <param name="length">可读字节数。</param>
        /// <param name="prefixBits">前缀位数 1..8。</param>
        /// <param name="value">输出：解码出的值。</param>
        /// <param name="consumed">输出：实际消耗的字节数。</param>
        /// <returns>输入完整且没有溢出时为 true。</returns>
        /// <remarks>
        /// 拒绝两类输入：续码在缓冲区结束前没有终止位；续码移位超过 64 位
        /// （否则 <c>value &lt;&lt; shift</c> 是未定义行为，且必然不是合法 HPACK 值）。
        /// </remarks>
        static bool DecodeInteger(const Byte* data, SizeType length, Int32 prefixBits,
                                  UInt64& value, SizeType& consumed)
        {
            consumed = 0;
            if (data == nullptr || prefixBits < 1 || prefixBits > 8 || length == 0)
            {
                return false;
            }
            const UInt64 mask = (prefixBits >= 8) ? 0xFFull : ((1ull << prefixBits) - 1ull);
            value = static_cast<UInt64>(data[0]) & mask;
            SizeType position = 1;
            if (value < mask)
            {
                consumed = position;
                return true;
            }
            UInt64 shift = 0;
            while (true)
            {
                if (position >= length)
                {
                    return false;
                }
                const Byte octet = data[position++];
                const UInt64 chunk = static_cast<UInt64>(octet) & 0x7Full;
                if (shift >= 64 || chunk > ((~0ull) >> shift))
                {
                    return false;
                }
                value += chunk << shift;
                if ((octet & 0x80u) == 0)
                {
                    consumed = position;
                    return true;
                }
                shift += 7;
            }
        }

        /// <summary>
        /// 按 RFC 7541 §5.2 编码字符串字面量（H 位 + 7 位长度 + 载荷）。
        /// </summary>
        /// <param name="text">字符串内容（按字节解释）。</param>
        /// <param name="useHuffman">允许使用 Huffman；仅当编码后更短时才实际使用（省字节，且对端必然能解）。</param>
        /// <returns>编码后的字节序列。</returns>
        static Collections::List<Byte> EncodeString(const String& text, bool useHuffman = false)
        {
            std::vector<Byte> buffer;
            Implementation::AppendString(buffer, text, useHuffman);
            Collections::List<Byte> result;
            for (Byte octet : buffer)
            {
                result.PushBack(octet);
            }
            return result;
        }

        /// <summary>
        /// 按 RFC 7541 §5.2 解码字符串字面量。
        /// </summary>
        /// <param name="data">输入起始位置（指向 H 位所在字节）。</param>
        /// <param name="length">可读字节数。</param>
        /// <param name="text">输出：解码出的字符串。</param>
        /// <param name="consumed">输出：实际消耗的字节数（含长度前缀）。</param>
        /// <returns>长度前缀合法、载荷完整、Huffman 位流合法时为 true。</returns>
        /// <remarks>
        /// H 位为 1 时走附录 B 的 Huffman 解码，并强制 §5.2 的填充规则：
        /// 结尾填充必须少于 8 位、全为 1，且不得完整出现 EOS 符号。
        /// </remarks>
        static bool DecodeString(const Byte* data, SizeType length, String& text, SizeType& consumed)
        {
            consumed = 0;
            if (data == nullptr || length == 0)
            {
                return false;
            }
            const bool huffmanEncoded = (data[0] & 0x80u) != 0;
            UInt64 stringLength = 0;
            SizeType headerLength = 0;
            if (!DecodeInteger(data, length, 7, stringLength, headerLength))
            {
                return false;
            }
            if (stringLength > static_cast<UInt64>(length - headerLength))
            {
                return false;
            }
            const Byte* payload = data + headerLength;
            const SizeType payloadLength = static_cast<SizeType>(stringLength);
            if (huffmanEncoded)
            {
                String decoded;
                if (!Implementation::HuffmanDecode(payload, payloadLength, decoded))
                {
                    return false;
                }
                text = std::move(decoded);
            }
            else
            {
                text = String(reinterpret_cast<const char*>(payload), payloadLength);
            }
            consumed = headerLength + payloadLength;
            return true;
        }

        /// <summary>
        /// HPACK 解码器：持有一个方向的动态表，把头部块还原成头部列表。
        /// </summary>
        /// <remarks>
        /// <para>
        /// 为什么解码器必须持有状态：§2.3.2 的动态表是跨头部块累积的，索引 62
        /// 起指向"最近插入"的条目；一旦漏掉某次插入或逐出，后续所有块的索引都会错位。
        /// </para>
        /// <para>
        /// 线程模型：单个解码器实例不是线程安全的；一个 HTTP/2 连接的一个方向用
        /// 一个实例，天然串行。
        /// </para>
        /// </remarks>
        class Decoder
        {
        public:
            /// <summary>构造解码器。</summary>
            /// <param name="maxDynamicTableSize">动态表上限（默认 4096，§4.2 的默认值）。</param>
            explicit Decoder(SizeType maxDynamicTableSize = DefaultDynamicTableSize)
                : maxDynamicTableSizeValue(maxDynamicTableSize), dynamicTableSizeValue(0),
                  tableSizeUpdatePending(false)
            {
            }

            /// <summary>
            /// 调整本端允许的动态表上限，并立即按 §4.4 逐出超限条目。
            /// </summary>
            /// <param name="maxDynamicTableSize">新的上限（字节）。</param>
            /// <remarks>
            /// 本端上限通常来自 SETTINGS_HEADER_TABLE_SIZE。调整后对端必须在下一个
            /// 头部块开头发送 §6.3 的动态表大小更新，否则它后续使用的索引会基于
            /// 一张比本端更大的表——因此这里置位 <see cref="TableSizeUpdatePending"/>，
            /// 供连接层判断是否需要提醒 / 校验对端。
            /// </remarks>
            void SetMaxDynamicTableSize(SizeType maxDynamicTableSize)
            {
                maxDynamicTableSizeValue = maxDynamicTableSize;
                EvictUntilFits(0);
                tableSizeUpdatePending = true;
            }

            /// <summary>当前允许的动态表上限（字节）。</summary>
            /// <returns>上限值。</returns>
            [[nodiscard]] SizeType MaxDynamicTableSize() const noexcept
            {
                return maxDynamicTableSizeValue;
            }

            /// <summary>当前动态表占用（按 §4.1 的记账口径，含每条 32 字节开销）。</summary>
            /// <returns>占用字节数。</returns>
            [[nodiscard]] SizeType DynamicTableSize() const noexcept
            {
                return dynamicTableSizeValue;
            }

            /// <summary>当前动态表条目数（不含静态表）。</summary>
            /// <returns>条目数。</returns>
            [[nodiscard]] SizeType DynamicTableEntryCount() const noexcept
            {
                return dynamicTableEntries.size();
            }

            /// <summary>是否在上次调整上限后仍等待对端发来 §6.3 的动态表大小更新。</summary>
            /// <returns>等待中为 true。</returns>
            [[nodiscard]] bool TableSizeUpdatePending() const noexcept
            {
                return tableSizeUpdatePending;
            }

            /// <summary>清除"等待大小更新"标志（连接层在校验对端更新后调用）。</summary>
            void ClearTableSizeUpdatePending() noexcept
            {
                tableSizeUpdatePending = false;
            }

            /// <summary>
            /// 解码一个完整的头部块（RFC 7541 §6）。
            /// </summary>
            /// <param name="block">头部块字节（HEADERS / CONTINUATION 拼装后的载荷）。</param>
            /// <param name="length">字节数，可为 0（空块合法）。</param>
            /// <param name="headers">输出：追加到该列表尾部（不清空），顺序与线上一致。</param>
            /// <returns>头部块合法时为 true；任何表示法错误返回 false 且不追加任何条目。</returns>
            /// <remarks>
            /// <para>
            /// 失败时不动 <paramref name="headers"/>：内部先解到临时列表，全部成功才提交。
            /// 这样调用方不会拿到"半个头部块"，也便于把它映射成 HTTP/2 的
            /// COMPRESSION_ERROR（RFC 9113 §4.3）。
            /// </para>
            /// <para>
            /// 校验点：索引 0 与越界索引非法（§6.1 / §6.2.2）；§4.2 要求动态表大小
            /// 更新只能出现在块首、且在任一头部字段之前；更新值不得超过本端上限（§6.3）。
            /// </para>
            /// </remarks>
            bool Decode(const Byte* block, SizeType length, HeaderList& headers)
            {
                if (block == nullptr && length != 0)
                {
                    return false;
                }
                HeaderList decoded;
                SizeType position = 0;
                bool sawHeaderField = false;

                while (position < length)
                {
                    const Byte first = block[position];
                    if ((first & 0x80u) != 0)
                    {
                        // §6.1 索引头部字段：1 位 1 + 7 位索引。
                        UInt64 index = 0;
                        SizeType used = 0;
                        if (!DecodeInteger(block + position, length - position, 7, index, used))
                        {
                            return false;
                        }
                        HeaderField field;
                        if (!Lookup(index, field))
                        {
                            return false;
                        }
                        decoded.PushBack(std::move(field));
                        position += used;
                        sawHeaderField = true;
                    }
                    else if ((first & 0x40u) != 0)
                    {
                        // §6.2.1 带增量索引的字面量：01 + 6 位名字索引（或字面量名字）。
                        HeaderField field;
                        SizeType used = 0;
                        if (!DecodeLiteralField(block, length, position, 6, field, used))
                        {
                            return false;
                        }
                        position += used;
                        AddToDynamicTable(field);
                        decoded.PushBack(std::move(field));
                        sawHeaderField = true;
                    }
                    else if ((first & 0x20u) != 0)
                    {
                        // §6.3 动态表大小更新：001 + 5 位新上限。
                        if (sawHeaderField)
                        {
                            return false;
                        }
                        UInt64 newSize = 0;
                        SizeType used = 0;
                        if (!DecodeInteger(block + position, length - position, 5, newSize, used))
                        {
                            return false;
                        }
                        if (newSize > static_cast<UInt64>(maxDynamicTableSizeValue))
                        {
                            return false;
                        }
                        maxDynamicTableSizeValue = static_cast<SizeType>(newSize);
                        EvictUntilFits(0);
                        tableSizeUpdatePending = false;
                        position += used;
                    }
                    else
                    {
                        // §6.2.2 不索引 / §6.2.3 永不索引：0000 / 0001 + 4 位名字索引。
                        // 两者在解码语义上完全相同（都不改表），故合并处理。
                        HeaderField field;
                        SizeType used = 0;
                        if (!DecodeLiteralField(block, length, position, 4, field, used))
                        {
                            return false;
                        }
                        position += used;
                        decoded.PushBack(std::move(field));
                        sawHeaderField = true;
                    }
                }

                for (SizeType i = 0; i < decoded.Count(); ++i)
                {
                    headers.PushBack(decoded[i]);
                }
                return true;
            }

        private:
            /// <summary>动态表，下标 0 是最新插入（对应索引 62）。</summary>
            std::vector<HeaderField> dynamicTableEntries;

            /// <summary>本端允许的动态表上限。</summary>
            SizeType maxDynamicTableSizeValue;

            /// <summary>当前动态表占用（含每条 32 字节开销）。</summary>
            SizeType dynamicTableSizeValue;

            /// <summary>是否等待对端在下一个块首发来动态表大小更新。</summary>
            bool tableSizeUpdatePending;

            /// <summary>按 RFC 7541 §4.1 计算条目记账大小。</summary>
            /// <param name="field">头部字段。</param>
            /// <returns>name.size + value.size + 32。</returns>
            static SizeType EntrySize(const HeaderField& field) noexcept
            {
                return field.first.Length() + field.second.Length() + EntryOverhead;
            }

            /// <summary>从表尾逐出条目，直到再插入 <paramref name="additional"/> 字节也不会超限（§4.4.2）。</summary>
            /// <param name="additional">即将插入的条目大小。</param>
            void EvictUntilFits(SizeType additional)
            {
                while (dynamicTableSizeValue + additional > maxDynamicTableSizeValue &&
                       !dynamicTableEntries.empty())
                {
                    dynamicTableSizeValue -= EntrySize(dynamicTableEntries.back());
                    dynamicTableEntries.pop_back();
                }
            }

            /// <summary>把条目插到表头并逐出，遵循 §4.4 的两条规则。</summary>
            /// <param name="field">要插入的字段（不会被修改）。</param>
            void AddToDynamicTable(const HeaderField& field)
            {
                const SizeType entrySize = EntrySize(field);
                if (entrySize > maxDynamicTableSizeValue)
                {
                    // §4.4.1：条目大于上限时不是错误，而是"清空整表且不插入"。
                    dynamicTableEntries.clear();
                    dynamicTableSizeValue = 0;
                    return;
                }
                EvictUntilFits(entrySize);
                dynamicTableEntries.insert(dynamicTableEntries.begin(), field);
                dynamicTableSizeValue += entrySize;
            }

            /// <summary>按 HPACK 索引取字段（1..61 静态表，62 起动态表）。</summary>
            /// <param name="index">索引值。</param>
            /// <param name="field">输出：字段副本。</param>
            /// <returns>索引合法时为 true。</returns>
            bool Lookup(UInt64 index, HeaderField& field) const
            {
                if (index == 0)
                {
                    return false;
                }
                if (index <= static_cast<UInt64>(StaticTableSize))
                {
                    const Implementation::StaticEntry& entry =
                        Implementation::StaticTable[static_cast<SizeType>(index) - 1];
                    field.first = String(entry.Name);
                    field.second = String(entry.Value);
                    return true;
                }
                const UInt64 dynamicIndex = index - static_cast<UInt64>(StaticTableSize) - 1;
                if (dynamicIndex >= static_cast<UInt64>(dynamicTableEntries.size()))
                {
                    return false;
                }
                field = dynamicTableEntries[static_cast<SizeType>(dynamicIndex)];
                return true;
            }

            /// <summary>解码一个字面量表示的字段（§6.2.1 / §6.2.2 / §6.2.3）。</summary>
            /// <param name="block">块起始位置。</param>
            /// <param name="length">块总长。</param>
            /// <param name="offset">表示法首字节在块内的偏移。</param>
            /// <param name="namePrefixBits">名字索引前缀位数：带增量索引为 6，其余为 4。</param>
            /// <param name="field">输出：字段。</param>
            /// <param name="used">输出：整个表示法消耗的字节数。</param>
            /// <returns>合法时为 true。</returns>
            /// <remarks>
            /// 名字索引为 0 表示"新名字"，此时名字字符串紧跟表示法首字节之后；
            /// 索引非 0 时名字来自静态表或动态表（§6.2.2）。索引本身也要按 §5.1
            /// 解码，因为它可能超过前缀能直接表示的范围（63 / 15 以上的续码）。
            /// </remarks>
            bool DecodeLiteralField(const Byte* block, SizeType length, SizeType offset,
                                    Int32 namePrefixBits, HeaderField& field, SizeType& used)
            {
                used = 0;
                UInt64 nameIndex = 0;
                SizeType headerLength = 0;
                if (!DecodeInteger(block + offset, length - offset, namePrefixBits, nameIndex, headerLength))
                {
                    return false;
                }
                SizeType position = offset + headerLength;
                if (nameIndex != 0)
                {
                    HeaderField named;
                    if (!Lookup(nameIndex, named))
                    {
                        return false;
                    }
                    field.first = std::move(named.first);
                }
                else
                {
                    SizeType nameUsed = 0;
                    if (!DecodeString(block + position, length - position, field.first, nameUsed))
                    {
                        return false;
                    }
                    position += nameUsed;
                }
                SizeType valueUsed = 0;
                if (!DecodeString(block + position, length - position, field.second, valueUsed))
                {
                    return false;
                }
                position += valueUsed;
                used = position - offset;
                return true;
            }
        };

        /// <summary>
        /// HPACK 编码器：把头部列表压成一个头部块。
        /// </summary>
        /// <remarks>
        /// <para>
        /// 策略（有意简化，符合任务约定）：能在静态表找到"名字 + 值"全匹配就用
        /// §6.1 索引表示法（1 字节）；否则用 §6.2.1 "字面量 + 增量索引"（0x40），
        /// 名字能在静态表找到时复用其索引。不实现"动态表命中自动改索引"的优化，
        /// 但所有输出对任何合规解码器都可解。
        /// </para>
        /// <para>
        /// 编码器不维护动态表镜像：它从不引用 62 以上的索引，因此解码端如何增删
        /// 条目都不影响可解性。代价是压缩率略低，收益是两侧状态不必同步。
        /// </para>
        /// </remarks>
        class Encoder
        {
        public:
            /// <summary>构造编码器。</summary>
            /// <param name="useHuffman">是否在更短时使用 Huffman（默认开启）。</param>
            explicit Encoder(bool useHuffman = true) noexcept
                : useHuffmanValue(useHuffman), maxDynamicTableSizeValue(DefaultDynamicTableSize),
                  tableSizeUpdatePending(false)
            {
            }

            /// <summary>设置是否允许 Huffman（仅当更短时生效）。</summary>
            /// <param name="useHuffman">允许为 true。</param>
            void SetUseHuffman(bool useHuffman) noexcept
            {
                useHuffmanValue = useHuffman;
            }

            /// <summary>
            /// 设置动态表上限，并让下一个头部块以 §6.3 的动态表大小更新开头。
            /// </summary>
            /// <param name="maxDynamicTableSize">新上限（字节）。</param>
            /// <remarks>
            /// 对端（解码器）收到更新后会立即逐出超限条目，并据此调整后续索引的
            /// 期望值。更新必须位于块首，因此这里只置标志，真正的字节在下次
            /// <see cref="Encode"/> 时写出（§4.2）。
            /// </remarks>
            void SetMaxDynamicTableSize(SizeType maxDynamicTableSize) noexcept
            {
                maxDynamicTableSizeValue = maxDynamicTableSize;
                tableSizeUpdatePending = true;
            }

            /// <summary>当前编码器通告的动态表上限。</summary>
            /// <returns>上限值。</returns>
            [[nodiscard]] SizeType MaxDynamicTableSize() const noexcept
            {
                return maxDynamicTableSizeValue;
            }

            /// <summary>
            /// 编码一组头部字段，把字节追加到 <paramref name="block"/>。
            /// </summary>
            /// <param name="headers">头部字段列表，顺序原样保留。</param>
            /// <param name="block">输出字节流；追加写入，不清空。</param>
            void Encode(const HeaderList& headers, Collections::List<Byte>& block)
            {
                // 直接写进调用方的输出，不再经 std::vector 中转再逐字节搬一遍。
                if (tableSizeUpdatePending)
                {
                    Implementation::AppendInteger(block, maxDynamicTableSizeValue, 5, 0x20);
                    tableSizeUpdatePending = false;
                }
                for (SizeType i = 0; i < headers.Count(); ++i)
                {
                    AppendField(block, headers[i]);
                }
            }

        private:
            /// <summary>是否允许 Huffman。</summary>
            bool useHuffmanValue;

            /// <summary>通告给对端的动态表上限。</summary>
            SizeType maxDynamicTableSizeValue;

            /// <summary>是否还有待写出的 §6.3 大小更新。</summary>
            bool tableSizeUpdatePending;

            /// <summary>在静态表中查找"名字 + 值"完全匹配的索引（§2.3.1）。</summary>
            /// <param name="name">头部名字。</param>
            /// <param name="value">头部值。</param>
            /// <returns>索引 1..61，未命中为 0。</returns>
            static SizeType FindStaticIndex(const String& name, const String& value) noexcept
            {
                for (SizeType i = 0; i < StaticTableSize; ++i)
                {
                    if (Implementation::EqualsText(name, Implementation::StaticTable[i].Name) &&
                        Implementation::EqualsText(value, Implementation::StaticTable[i].Value))
                    {
                        return i + 1;
                    }
                }
                return 0;
            }

            /// <summary>在静态表中查找名字匹配的索引（值任意）。</summary>
            /// <param name="name">头部名字。</param>
            /// <returns>索引 1..61，未命中为 0。</returns>
            static SizeType FindStaticNameIndex(const String& name) noexcept
            {
                for (SizeType i = 0; i < StaticTableSize; ++i)
                {
                    if (Implementation::EqualsText(name, Implementation::StaticTable[i].Name))
                    {
                        return i + 1;
                    }
                }
                return 0;
            }

            /// <summary>编码单个字段：优先索引表示，其次带增量索引的字面量（§6.1 / §6.2.1）。</summary>
            /// <param name="buffer">输出缓冲。</param>
            /// <param name="field">待编码字段。</param>
            template <typename TOutput>
void AppendField(TOutput& buffer, const HeaderField& field) const
            {
                const SizeType exactIndex = FindStaticIndex(field.first, field.second);
                if (exactIndex != 0)
                {
                    Implementation::AppendInteger(buffer, exactIndex, 7, 0x80);
                    return;
                }
                const SizeType nameIndex = FindStaticNameIndex(field.first);
                if (nameIndex != 0)
                {
                    Implementation::AppendInteger(buffer, nameIndex, 6, 0x40);
                }
                else
                {
                    // 字面量名字：首字节 0x40 即为"带增量索引 + 新名字"，随后跟名字字符串。
                    buffer.push_back(0x40);
                    Implementation::AppendString(buffer, field.first, useHuffmanValue);
                }
                Implementation::AppendString(buffer, field.second, useHuffmanValue);
            }
        };
    };
}
