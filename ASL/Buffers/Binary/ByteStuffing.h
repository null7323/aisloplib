#pragma once

// ============================================================================
//  ASL/Buffers/Binary/ByteStuffing.h
//  COBS（Consistent Overhead Byte Stuffing，RFC 未收录但广泛使用的帧编码）
//
//  用途
//  --------------------------------------------------------------------------
//  串口 / 分包传输 / 低层协议常常用 0x00 作为"帧结束"标记，但载荷本身可能
//  含 0x00。COBS 把载荷改写成**不含 0x00** 的字节序列，用 1 字节长度前缀
//  取代每一个 0x00，接收端见到 0x00 就知道帧结束了。
//
//  编码规则
//  --------------------------------------------------------------------------
//  * 把输入按 0 切块，每块最多 254 字节；
//  * 每块前面写一个长度字节 = 块长 + 1；块长 254 时长度字节为 0xFF；
//  * 输入中的 0 只作为分块点，不写入输出；
//  * 解码时遇到长度字节 < 0xFF 且后面还有数据，就在块后补一个 0。
//
//  开销
//  --------------------------------------------------------------------------
//  最长输出为 length + length / 254 + 1 字节，即每 254 字节最多多 1 字节，
//  最坏 0.4%；全零输入的开销最大（每个字节都要一个长度前缀）。
//
//  设计
//  --------------------------------------------------------------------------
//  * 编码/解码都是单遍、无递归、无动态分配热点（目标 List 可复用）；
//  * 解码失败（出现 0x00 长度字节、长度字节声明的内容超出输入）返回 false，
//    且不向目标追加任何字节，避免调用方拿到半截数据；
//  * 解码只接受严格合法的 COBS 流：长度为 0 的字节（0x00）一律视为错误。
//
//  用法
//  --------------------------------------------------------------------------
//      Collections::List<Byte> encoded;
//      Buffers::Binary::Cobs::Encode(payload, length, encoded);
//      // ... 发送 encoded，接收端以 0x00 分帧 ...
//      Collections::List<Byte> decoded;
//      if (!Buffers::Binary::Cobs::Decode(frame.Data(), frame.Count(), decoded)) { ... }
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"

#include <utility>

namespace ASL::Buffers::Binary
{
    /// <summary>COBS 帧编码。</summary>
    class Cobs final
    {
    public:
        /// <summary>单个长度前缀能表达的最大块长。</summary>
        static constexpr SizeType MaximumBlock = 254;

        /// <summary>编码后长度的上界（真实长度可能更小）。</summary>
        /// <param name="length">原始字节数。</param>
        /// <returns>最坏情况下的编码长度。</returns>
        [[nodiscard]] static SizeType MaxEncodedLength(SizeType length) noexcept
        {
            return length + length / MaximumBlock + 1;
        }

        /// <summary>把数据编码为不含 0x00 的字节序列，追加到 <paramref name="output"/>。</summary>
        /// <param name="data">原始数据起点，可为空（此时按空输入处理）。</param>
        /// <param name="length">原始字节数。</param>
        /// <param name="output">输出列表，追加写入。</param>
        /// <returns>本次追加的字节数。</returns>
        static SizeType Encode(const void* data, SizeType length,
                               Collections::List<Byte>& output)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            const SizeType start = output.Count();

            // 预留一个长度字节的位置，最后回填
            output.PushBack(0);
            SizeType codeIndex = start;
            Byte code = 1;

            for (SizeType index = 0; index < length; ++index)
            {
                const Byte value = bytes[index];
                if (value == 0)
                {
                    output[codeIndex] = code;
                    output.PushBack(0);
                    codeIndex = output.Count() - 1;
                    code = 1;
                    continue;
                }
                output.PushBack(value);
                ++code;
                // 攒满 254 字节时必须开新块，但只在后面确实还有数据时才开，
                // 否则输入恰好 254 字节时会多出一个空的长度前缀（违反最小开销）
                if (code == 0xFF && index + 1 < length)
                {
                    output[codeIndex] = code;
                    output.PushBack(0);
                    codeIndex = output.Count() - 1;
                    code = 1;
                }
            }
            output[codeIndex] = code;
            return output.Count() - start;
        }

        /// <summary>把数据编码为不含 0x00 的字节序列。</summary>
        /// <param name="data">原始数据起点。</param>
        /// <param name="length">原始字节数。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Encode(const void* data, SizeType length)
        {
            Collections::List<Byte> output;
            output.Reserve(MaxEncodedLength(length));
            Encode(data, length, output);
            return output;
        }

        /// <summary>解码 COBS 数据，追加到 <paramref name="output"/>；失败时不追加任何字节。</summary>
        /// <param name="data">编码数据起点。</param>
        /// <param name="length">编码字节数。</param>
        /// <param name="output">输出列表，成功时追加写入。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool Decode(const void* data, SizeType length,
                                         Collections::List<Byte>& output)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            Collections::List<Byte> decoded;
            decoded.Reserve(length);
            SizeType index = 0;
            while (index < length)
            {
                const SizeType code = bytes[index];
                if (code == 0)
                {
                    return false;  // 长度字节不能为 0
                }
                ++index;
                const SizeType blockLength = code - 1;
                if (blockLength > length - index)
                {
                    return false;  // 声明的块长超出剩余输入
                }
                for (SizeType offset = 0; offset < blockLength; ++offset)
                {
                    decoded.PushBack(bytes[index + offset]);
                }
                index += blockLength;
                // 长度字节 < 0xFF 表示后面原本有一个 0（末尾块除外）
                if (code < 0xFF && index < length)
                {
                    decoded.PushBack(0);
                }
            }
            output.AddRange(decoded);
            return true;
        }

        /// <summary>解码 COBS 数据到新列表。</summary>
        /// <param name="data">编码数据起点。</param>
        /// <param name="length">编码字节数。</param>
        /// <param name="decoded">输出列表；失败时不修改。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool TryDecode(const void* data, SizeType length,
                                            Collections::List<Byte>& decoded)
        {
            Collections::List<Byte> result;
            if (!Decode(data, length, result))
            {
                return false;
            }
            decoded = std::move(result);
            return true;
        }
    };
}  // namespace ASL::Buffers::Binary
