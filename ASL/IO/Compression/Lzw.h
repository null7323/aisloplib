#pragma once

// ============================================================================
//  ASL/IO/Compression/Lzw.h
//  LZW 字典压缩（Welch 1984；GIF / TIFF 的 LZW 变体）
//
//  内容
//  --------------------------------------------------------------------------
//    * Lzw —— 12 位上限的可变码宽 LZW：
//               码字 0..255  字面量（单字节）
//               码字 256     ClearCode（重置字典）
//               码字 257     EndCode（结束）
//               码字 258 起  动态字典项，每项 = (前缀码, 后缀字节)
//             码宽 9 → 10 → 11 → 12，按 MSB-first 打包成字节流。
//
//  依据
//  --------------------------------------------------------------------------
//  * Terry A. Welch, "A Technique for High-Performance Data Compression",
//    IEEE Computer 17(6), 1984：把 LZ78 的显式 (前缀, 后缀) 对替换成"码字即
//    字典下标"。解码端不需要任何额外信息就能重建同样的字典，因为每读到一个
//    码字就能补上"上一个码字 + 当前串首字节"这一条新项。
//  * GIF89a 规范 Appendix F、TIFF 6.0 Section 13：8 位字面量 + 12 位上限 +
//    Clear/End 两个保留码，本实现的码表布局与保留码取值来自这两个格式。
//
//  码宽增长（两端必须严格同步，这是最容易写错的地方）
//  --------------------------------------------------------------------------
//  * 编码端：每新增一个码字后，若 nextCode 超过当前码宽能表示的最大值
//    （9 位 → 511、10 位 → 1023、11 位 → 2047），就把码宽 +1，上限 12 位。
//    也就是说 9 位能装 0..511，nextCode 到 512 时下一个码字用 10 位。
//  * 解码端：它的码表永远比编码端"晚一格"——编码端在"发出码字后"加新项，
//    解码端要到"读到下一个码字时"才能补上同一个新项。因此解码端不能用
//    nextCode 本身算码宽，而要用 nextCode + 1，否则恰好在 512 / 1024 / 2048
//    这三个边界上会错开一位，位流立刻解体（这就是 GIF 里著名的
//    early-change / late-change 问题）。
//  * 结束码 EndCode 同样按"解码端下一次读码的码宽"写出：读到最后一个数据
//    码字时解码端刚好补完最后一条字典项，两端 nextCode 追平，所以写 EndCode
//    要用 nextCode + 1 对应的码宽，而不是最后一个数据码字的码宽。
//
//  字典重置（正确性关键）
//  --------------------------------------------------------------------------
//  字典容量 MaxCodes = 4096。当 nextCode 已经到 4096、再也分配不出新码字时，
//  编码端必须写出 ClearCode 并把字典清空、nextCode 复位到 258、码宽回到 9 位；
//  解码端读到 ClearCode 做同样的重置。不输出 Clear 而继续编码就会产生
//  "码字 = 字典下标却指不到任何项"的非法流，解码必然失败或产出错误字节。
//  本实现在"字典刚满的那一次不匹配"处立刻重置，属于最直接的整表清空策略
//  （GIF 允许的两种做法之一；另一种是延迟到编码端主动选择时再清）。
//
//  流首不写 ClearCode
//  --------------------------------------------------------------------------
//  标准做法是初始字典（0..255 字面量 + 256/257 保留 + nextCode = 258）在两端
//  隐式已知，因此流首不必再写一个 ClearCode。本实现遵循这一点：码流第一个码字
//  就是数据码字。解码端仍然完整支持流中间出现的 ClearCode（重置）与 EndCode
//  （结束），因为其它实现可能选择流首显式写 Clear。
//
//  与教材算例的编号差异
//  --------------------------------------------------------------------------
//  Wikipedia "Lempel–Ziv–Welch" 词条的经典算例把第一个可分配码字定为 256
//  （该示例不保留 Clear/End），所以它的码字序列里会出现 256、258、260 …
//  本实现按 GIF/TIFF 保留 256 = Clear、257 = End，动态字典从 258 开始，
//  同一输入得到的码字序列因此整体后移 2（结构、长度、切分完全相同）：
//      Wikipedia : 84 79 66 69 79 82 78 79 84 256 258 260 265 259 261 263
//      本实现    : 84 79 66 69 79 82 78 79 84 258 260 262 267 261 263 265
//  即：把教材序列里 >= 256 的码字整体 +2 就得到本实现的序列，码字个数、串切分、
//  字典增长节奏完全一致；两者不能互相解码，差别仅是码表起始编号（教材示例没有
//  保留 Clear/End 两个码字）。
//
//  格式与健壮性
//  --------------------------------------------------------------------------
//  * Compress 的位流总以 EndCode 结尾，因此"流被截断"与"码字非法"都能被
//    解码端稳定识别为失败（没有结束码就没有合法结尾）。
//  * CompressToCodes 返回的是不带 EndCode 的纯数据码字序列（便于和教材算例
//    逐项对照）；Compress 在此基础上多写一个 EndCode。
//  * 解码端拒绝：码字 > nextCode（除 Clear/End）、字典为空时的非字面量首码、
//    缺失 EndCode、EndCode 之后还有整字节垃圾、以及超出输出上限的膨胀。
//  * 输出上限默认 64 MB（DefaultMaxOutputSize），用于抵御解压炸弹；传 0 表示
//    不限制（与 Snappy 的约定一致）。
//  * 失败时 <paramref name="output"/> 保持原样（先解到临时列表，成功才移动）。
//
//  用法
//  --------------------------------------------------------------------------
//      Collections::List<Byte> packed = IO::Compression::Lzw::Compress(bytes.Data(), bytes.Count());
//      Collections::List<Byte> restored;
//      if (!IO::Compression::Lzw::TryDecompress(packed.Data(), packed.Count(), restored)) { ... }
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ASL::IO::Compression
{
    namespace Implementation
    {
        // --------------------------------------------------------------------
        //  MSB-first 位写入器
        //
        //  LZW 的码字是"高位先出"的定长片段（GIF/TIFF 同样如此），与 DEFLATE
        //  的低位先出相反，所以这里不能复用 DeflateBitWriter：那条路径会把每个
        //  码字逐位反转后再写，白白多一遍循环。
        // --------------------------------------------------------------------
        /// <summary>类型 <c>LzwBitWriter</c>：职责与用法见下列公开成员。</summary>
        class LzwBitWriter
        {
        private:
            /// <summary>目标字节列表（引用，不拥有）。</summary>
            Collections::List<Byte>& output;
            /// <summary>未写满一字节的残余位，靠低 <c>bufferedBits</c> 位有效。</summary>
            UInt32 buffer;
            /// <summary>残余位数（0..7）。</summary>
            Int32 bufferedBits;

        public:
            /// <summary>构造。</summary>
            /// <param name="destination">接收字节的输出列表。</param>
            explicit LzwBitWriter(Collections::List<Byte>& destination) noexcept
                : output(destination)
                , buffer(0)
                , bufferedBits(0)
            {}

            /// <summary>写入一个码字的高 <paramref name="count"/> 位（MSB-first）。</summary>
            /// <param name="code">码字值（0..4095）。</param>
            /// <param name="count">码宽，9..12。</param>
            void Write(UInt16 code, SizeType count)
            {
                // 残余最多 7 位 + 码宽最多 12 位 = 19 位，UInt32 足够，不会溢出。
                buffer = (buffer << count) | code;
                bufferedBits += static_cast<Int32>(count);
                while (bufferedBits >= 8)
                {
                    bufferedBits -= 8;
                    output.PushBack(static_cast<Byte>((buffer >> bufferedBits) & 0xFFu));
                }
                // 清掉已经写出的高位，保证 buffer 里只剩有效残余位。
                buffer &= (bufferedBits > 0) ? ((1u << bufferedBits) - 1u) : 0u;
            }

            /// <summary>把不足一字节的残余位补 0 后写出（解码端按同样的 0 填充校验）。</summary>
            void Flush()
            {
                if (bufferedBits > 0)
                {
                    output.PushBack(static_cast<Byte>((buffer << (8 - bufferedBits)) & 0xFFu));
                    buffer = 0;
                    bufferedBits = 0;
                }
            }
        };

    }  // namespace Implementation

    // ========================================================================
    //  Lzw
    // ========================================================================
    /// <summary>LZW 字典压缩（Welch 1984，GIF/TIFF 码表布局，12 位码宽上限）。</summary>
    class Lzw final
    {
    public:
        /// <summary>重置字典的保留码字。</summary>
        static constexpr UInt16 ClearCode = 256;
        /// <summary>结束码字；Compress 的位流总是以它收尾。</summary>
        static constexpr UInt16 EndCode = 257;
        /// <summary>第一个可分配的动态字典码字。</summary>
        static constexpr UInt16 FirstFreeCode = 258;
        /// <summary>码宽上限（12 位，4096 个码字）。</summary>
        static constexpr SizeType MaxBits = 12;
        /// <summary>码字总数上限；字典满时编码端写 ClearCode 并重置。</summary>
        static constexpr SizeType MaxCodes = static_cast<SizeType>(1) << MaxBits;
        /// <summary>解码输出的默认上限（64 MB），用于抵御解压炸弹。</summary>
        static constexpr SizeType DefaultMaxOutputSize = 64u * 1024u * 1024u;

    private:
        /// <summary>字面量码字个数；小于它的码字一律是单字节。</summary>
        static constexpr UInt16 RootCount = 256;
        /// <summary>"还没有上一个码字"的哨兵（紧跟在流首或 ClearCode 之后）。</summary>
        static constexpr UInt16 NoCode = 0xFFFFu;

        // --------------------------------------------------------------------
        //  码宽推导
        // --------------------------------------------------------------------
        /// <summary>编码端码宽：nextCode 超过当前码宽能表示的最大值就加宽。</summary>
        /// <param name="nextCode">下一个可分配的码字（258..4096）。</param>
        /// <returns>9..12。</returns>
        [[nodiscard]] static constexpr SizeType EncoderWidth(SizeType nextCode) noexcept
        {
            SizeType width = 9;
            while (width < MaxBits && nextCode > ((static_cast<SizeType>(1) << width) - 1))
            {
                ++width;
            }
            return width;
        }

        /// <summary>解码端码宽：比编码端晚一格，故按 nextCode + 1 推导。</summary>
        /// <param name="nextCode">解码端下一个可分配的码字（258..4096）。</param>
        /// <returns>9..12。</returns>
        [[nodiscard]] static constexpr SizeType DecoderWidth(SizeType nextCode) noexcept
        {
            return EncoderWidth(nextCode + 1);
        }

        // --------------------------------------------------------------------
        //  编码核心
        // --------------------------------------------------------------------
        /// <summary>把输入切成 LZW 码字，逐个交给 <paramref name="sink"/>。</summary>
        /// <typeparam name="CodeSink">可调用体，签名 void(UInt16 code, SizeType width)。</typeparam>
        /// <param name="data">原始数据起点（长度 0 时可为 nullptr）。</param>
        /// <param name="length">原始字节数。</param>
        /// <param name="sink">码字消费者：打包器或码字收集器。</param>
        /// <param name="writeEndCode">是否在末尾追加 EndCode。</param>
        template <typename CodeSink>
        static void EncodeCore(const Byte* data, SizeType length, CodeSink& sink, bool writeEndCode)
        {
            SizeType nextCode = FirstFreeCode;
            if (length == 0)
            {
                // 空输入没有数据码字；位流只剩一个 EndCode（保持"以 EndCode 收尾"的格式不变）。
                // 解码端此时 nextCode 仍是 258，故按 DecoderWidth(258) 的同一规则取宽度。
                if (writeEndCode)
                {
                    sink(EndCode, EncoderWidth(nextCode + 1));
                }
                return;
            }

            // key = (前缀码 << 8) | 后缀字节：前缀最多 4095，键最多 20 位，不会撞。
            std::unordered_map<UInt32, UInt16> dictionary;
            dictionary.reserve(MaxCodes);

            UInt16 current = data[0];   // 当前正在匹配的串（用它的码字表示）
            for (SizeType index = 1; index < length; ++index)
            {
                const Byte next = data[index];
                const UInt32 key = (static_cast<UInt32>(current) << 8) | next;
                const auto found = dictionary.find(key);
                if (found != dictionary.end())
                {
                    current = found->second;
                    continue;
                }

                // 串不再变长：输出当前串的码字，然后把 "当前串 + next" 登记为新项。
                sink(current, EncoderWidth(nextCode));
                if (nextCode < MaxCodes)
                {
                    dictionary.emplace(key, static_cast<UInt16>(nextCode));
                    ++nextCode;
                }
                else
                {
                    // 字典已满（4096 个码字全部占用）：必须让解码端同步重置，
                    // 否则接下来的码字既可能是旧项也可能是新项，无法区分。
                    // 先用当前码宽写出 ClearCode，再清表并把 nextCode / 码宽复位。
                    sink(ClearCode, EncoderWidth(nextCode));
                    dictionary.clear();
                    nextCode = FirstFreeCode;
                    // 清表后没有"当前串"可续接，从单字节 next 重新开始；
                    // 下一次输出的必然是字面量码字，正好满足"Clear 之后首码必为字面量"。
                }
                current = next;
            }

            // 尾部残余串。
            sink(current, EncoderWidth(nextCode));
            if (writeEndCode)
            {
                // 见文件头说明：解码端读完最后一个数据码字后刚好补完最后一条字典项，
                // 两端 nextCode 追平，因此结束码要用 nextCode + 1 对应的码宽。
                sink(EndCode, EncoderWidth(nextCode + 1));
            }
        }

    public:
        /// <summary>压缩为码字序列（9..12 位，MSB-first 打包）。</summary>
        /// <param name="data">原始数据起点（长度 0 时可为 nullptr）。</param>
        /// <param name="length">原始字节数。</param>
        /// <returns>压缩后的字节流；末尾恒为 EndCode，空输入时只有一个 EndCode。</returns>
        [[nodiscard]] static Collections::List<Byte> Compress(const Byte* data, SizeType length)
        {
            Collections::List<Byte> output;
            output.Reserve(length / 2u + 16u);

            Implementation::LzwBitWriter writer(output);
            auto sink = [&writer](UInt16 code, SizeType width)
            {
                writer.Write(code, width);
            };
            EncodeCore(data, length, sink, true);
            writer.Flush();
            return output;
        }

        /// <summary>压缩并返回原始码字序列（不打包，便于与教材算例逐项对照）。</summary>
        /// <param name="data">原始数据起点（长度 0 时可为 nullptr）。</param>
        /// <param name="length">原始字节数。</param>
        /// <returns>数据码字序列；不含 EndCode（空输入返回空列表）。</returns>
        [[nodiscard]] static Collections::List<UInt16> CompressToCodes(const Byte* data, SizeType length)
        {
            Collections::List<UInt16> codes;
            codes.Reserve(length + 16u);
            auto sink = [&codes](UInt16 code, SizeType)
            {
                codes.PushBack(code);
            };
            EncodeCore(data, length, sink, false);
            return codes;
        }

        /// <summary>解压。</summary>
        /// <param name="data">压缩数据起点（长度 0 时可为 nullptr）。</param>
        /// <param name="length">压缩字节数。</param>
        /// <param name="output">输出列表；失败时不修改。</param>
        /// <param name="maxOutputSize">允许的最大解压字节数，0 表示不限制。</param>
        /// <returns>格式非法、位流被截断或超出输出上限时 false。</returns>
        [[nodiscard]] static bool TryDecompress(const Byte* data, SizeType length,
                                                Collections::List<Byte>& output,
                                                SizeType maxOutputSize = DefaultMaxOutputSize)
        {
            Collections::List<Byte> restored;
            if (length == 0)
            {
                // 空流视作"没有数据"：合法（Compress 对空输入也会产出非空流，
                // 但外部调用方把空缓冲区当空结果更符合直觉）。
                output = std::move(restored);
                return true;
            }
            if (data == nullptr)
            {
                return false;
            }

            // 字典项用"前缀码 + 末字节"表示：解码端只需沿前缀链回溯即可展开，
            // 不必保存每个串的完整内容（Welch 1984 的核心技巧）。
            std::vector<UInt16> prefixes(MaxCodes, static_cast<UInt16>(0));
            std::vector<Byte> suffixes(MaxCodes, static_cast<Byte>(0));
            std::vector<Byte> scratch;
            scratch.reserve(MaxCodes);

            const SizeType totalBits = length * 8u;
            SizeType bitPosition = 0;

            /// 读一个 MSB-first 定长码字；剩余位数不足返回 false（视为截断）。
            auto readCode = [&data, totalBits, &bitPosition](SizeType width, UInt16& code) noexcept
            {
                if (width > totalBits - bitPosition)
                {
                    return false;
                }
                UInt32 value = 0;
                for (SizeType offset = 0; offset < width; ++offset)
                {
                    const SizeType bit = bitPosition + offset;
                    value = (value << 1) | ((static_cast<UInt32>(data[bit >> 3]) >>
                                             (7u - static_cast<UInt32>(bit & 7u))) & 1u);
                }
                bitPosition += width;
                code = static_cast<UInt16>(value);
                return true;
            };

            /// 展开一个已存在的码字到 <paramref name="scratch"/>（正序）。
            auto expand = [&prefixes, &suffixes, &scratch](UInt16 code)
            {
                scratch.clear();
                UInt16 cursor = code;
                while (cursor >= RootCount)
                {
                    // 每一项的前缀码都严格小于自身，回溯必然终止（链长 <= 4096）。
                    scratch.push_back(suffixes[cursor]);
                    cursor = prefixes[cursor];
                }
                scratch.push_back(static_cast<Byte>(cursor));
                // 回溯得到的是逆序，原地翻转为正序。
                for (SizeType left = 0, right = scratch.size() - 1; left < right; ++left, --right)
                {
                    const Byte temp = scratch[left];
                    scratch[left] = scratch[right];
                    scratch[right] = temp;
                }
            };

            SizeType nextCode = FirstFreeCode;
            UInt16 previous = NoCode;
            for (;;)
            {
                UInt16 code = 0;
                if (!readCode(DecoderWidth(nextCode), code))
                {
                    return false;   // 位流在中途用完：缺少 EndCode 或数据被截断
                }
                if (code == ClearCode)
                {
                    // 重置：字典清空、码宽回 9 位；紧随其后的码字必须重新从字面量起步。
                    nextCode = FirstFreeCode;
                    previous = NoCode;
                    continue;
                }
                if (code == EndCode)
                {
                    break;
                }

                if (previous == NoCode)
                {
                    // 流首或 Clear 之后：字典是空的，只可能是字面量。
                    if (code >= RootCount)
                    {
                        return false;
                    }
                    restored.PushBack(static_cast<Byte>(code));
                    previous = code;
                    continue;
                }

                Byte first = 0;
                if (code < nextCode)
                {
                    expand(code);
                    first = scratch[0];
                }
                else if (code == nextCode)
                {
                    // KwKwK 情形（Welch 1984 里 "cScSc" 的自引用）：编码端刚登记的
                    // 新项就是"上一串 + 上一串首字节"，解码端超前用它一次。
                    expand(previous);
                    first = scratch[0];
                    scratch.push_back(first);
                }
                else
                {
                    // 码字指向字典里还不存在的项：非法（比 nextCode 还大）。
                    return false;
                }

                for (const Byte value : scratch)
                {
                    restored.PushBack(value);
                }
                if (nextCode < MaxCodes)
                {
                    prefixes[nextCode] = previous;
                    suffixes[nextCode] = first;
                    ++nextCode;
                }
                previous = code;

                if (maxOutputSize != 0 && restored.Count() > maxOutputSize)
                {
                    return false;   // 解压炸弹保护
                }
            }

            // EndCode 之后只允许不足一字节的 0 填充；还有整字节残余说明流被污染。
            if (totalBits - bitPosition >= 8u)
            {
                return false;
            }
            for (SizeType bit = bitPosition; bit < totalBits; ++bit)
            {
                if (((static_cast<UInt32>(data[bit >> 3]) >>
                      (7u - static_cast<UInt32>(bit & 7u))) & 1u) != 0u)
                {
                    return false;
                }
            }

            output = std::move(restored);
            return true;
        }
    };
}  // namespace ASL::IO::Compression
