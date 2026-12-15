#pragma once

// ============================================================================
//  ASL/IO/Compression/Rle.h
//  行程编码（RLE）三件套
//
//  内容
//  --------------------------------------------------------------------------
//    PackBits  —— Apple PackBits（also MacPaint），TGA/TIFF 的压缩基元：
//                 1 个控制字节 + 数据，正数表示"原样输出 n+1 字节"，
//                 负数表示"下一字节重复 1-n 次"，0x80 是空操作
//    TgaRle    —— TGA 的 RLE 包格式：位 7 区分 raw / run，低 7 位是 count-1
//    RunLength —— 最朴素的 [count-1][value] 成对编码，便于自己实现的分块格式
//
//  适用场景
//  --------------------------------------------------------------------------
//  RLE 在低位深位图、传真、图标、调色板索引、稀疏掩码上仍然很有用：实现简单、
//  解码极快、无需字典。对文本或已压缩数据不要用它（会变大）。
//
//  设计
//  --------------------------------------------------------------------------
//  * 三个编码器都保证 Decode(Encode(x)) == x（对任意字节序列，含全零与随机）；
//  * PackBits 的 run 只接受长度 >= 3，长度 1 和 2 并进原样段，符合参考实现；
//  * 所有解码器都对"控制字节声明的长度超出剩余输入"返回 false，且不追加
//    部分结果，避免调用方拿到半截数据；
//  * 解码输出追加到调用方提供的列表，支持把多段编码结果拼在一起。
//
//  用法
//  --------------------------------------------------------------------------
//      Collections::List<Byte> packed;
//      IO::Compression::PackBits::Encode(pixels.Data(), pixels.Count(), packed);
//
//      Collections::List<Byte> restored;
//      if (!IO::Compression::PackBits::Decode(packed.Data(), packed.Count(), restored)) { ... }
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"

namespace ASL::IO::Compression
{
    namespace RleImplementation
    {
        /// <summary>计算从 <paramref name="data"/> 起连续相同字节的长度（上限 128）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">可用字节数。</param>
        /// <returns>run 长度，1 到 128。</returns>
        [[nodiscard]] inline SizeType RunLength(const Byte* data, SizeType length) noexcept
        {
            SizeType run = 1;
            while (run < length && run < 128 && data[run] == data[0])
            {
                ++run;
            }
            return run;
        }
    }  // namespace RleImplementation

    // ========================================================================
    //  PackBits
    // ========================================================================
    /// <summary>Apple PackBits 编解码。</summary>
    class PackBits final
    {
    public:
        /// <summary>编码，结果追加到 <paramref name="output"/>。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出列表。</param>
        /// <returns>本次追加的字节数。</returns>
        static SizeType Encode(const void* data, SizeType length, Collections::List<Byte>& output)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            const SizeType start = output.Count();
            SizeType index = 0;
            while (index < length)
            {
                const SizeType run = RleImplementation::RunLength(bytes + index, length - index);
                if (run >= 3)
                {
                    // 控制字节 = 1 - run（作为有符号字节写出）
                    output.PushBack(static_cast<Byte>(1 - static_cast<Int32>(run)));
                    output.PushBack(bytes[index]);
                    index += run;
                    continue;
                }

                // 原样段：最多 128 字节，遇到长度 >= 3 的 run 就停下
                const SizeType literalStart = index;
                while (index < length && (index - literalStart) < 128)
                {
                    const SizeType probe =
                        RleImplementation::RunLength(bytes + index, length - index);
                    if (probe >= 3)
                    {
                        break;
                    }
                    ++index;
                }
                const SizeType literalLength = index - literalStart;
                output.PushBack(static_cast<Byte>(literalLength - 1));
                for (SizeType offset = 0; offset < literalLength; ++offset)
                {
                    output.PushBack(bytes[literalStart + offset]);
                }
            }
            return output.Count() - start;
        }

        /// <summary>编码。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Encode(const void* data, SizeType length)
        {
            Collections::List<Byte> output;
            Encode(data, length, output);
            return output;
        }

        /// <summary>解码，结果追加到 <paramref name="output"/>。</summary>
        /// <param name="data">编码数据起点。</param>
        /// <param name="length">编码字节数。</param>
        /// <param name="output">输出列表；失败时不修改。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool Decode(const void* data, SizeType length,
                                         Collections::List<Byte>& output)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            Collections::List<Byte> decoded;
            decoded.Reserve(length * 2);
            SizeType index = 0;
            while (index < length)
            {
                const Int32 control = static_cast<Int8>(bytes[index]);
                ++index;
                if (control >= 0)
                {
                    const SizeType count = static_cast<SizeType>(control) + 1;
                    if (count > length - index)
                    {
                        return false;
                    }
                    for (SizeType offset = 0; offset < count; ++offset)
                    {
                        decoded.PushBack(bytes[index + offset]);
                    }
                    index += count;
                }
                else if (control != -128)
                {
                    if (index >= length)
                    {
                        return false;
                    }
                    const SizeType count = static_cast<SizeType>(-control) + 1;
                    for (SizeType offset = 0; offset < count; ++offset)
                    {
                        decoded.PushBack(bytes[index]);
                    }
                    ++index;
                }
                // control == -128（0x80）是空操作
            }
            output.AddRange(decoded);
            return true;
        }

        /// <summary>解码到新列表。</summary>
        /// <param name="data">编码数据起点。</param>
        /// <param name="length">编码字节数。</param>
        /// <param name="decoded">输出；失败时不修改。</param>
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

    // ========================================================================
    //  TgaRle
    // ========================================================================
    /// <summary>TGA 的 RLE 包格式（每个包最多 128 个元素）。</summary>
    class TgaRle final
    {
    public:
        /// <summary>编码，结果追加到 <paramref name="output"/>。</summary>
        /// <param name="data">数据起点（像素或字节）。</param>
        /// <param name="length">元素字节数。</param>
        /// <param name="output">输出列表。</param>
        /// <returns>本次追加的字节数。</returns>
        static SizeType Encode(const void* data, SizeType length, Collections::List<Byte>& output)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            const SizeType start = output.Count();
            SizeType index = 0;
            while (index < length)
            {
                const SizeType run = RleImplementation::RunLength(bytes + index, length - index);
                if (run >= 2)
                {
                    output.PushBack(static_cast<Byte>(0x80u | (run - 1)));
                    output.PushBack(bytes[index]);
                    index += run;
                    continue;
                }
                // 原样段：长度 >= 2 的 run 就断开
                const SizeType literalStart = index;
                while (index < length && (index - literalStart) < 128)
                {
                    if ((index - literalStart) > 0 &&
                        RleImplementation::RunLength(bytes + index, length - index) >= 2)
                    {
                        break;
                    }
                    ++index;
                }
                const SizeType literalLength = index - literalStart;
                output.PushBack(static_cast<Byte>(literalLength - 1));
                for (SizeType offset = 0; offset < literalLength; ++offset)
                {
                    output.PushBack(bytes[literalStart + offset]);
                }
            }
            return output.Count() - start;
        }

        /// <summary>编码。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">元素字节数。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Encode(const void* data, SizeType length)
        {
            Collections::List<Byte> output;
            Encode(data, length, output);
            return output;
        }

        /// <summary>解码，结果追加到 <paramref name="output"/>。</summary>
        /// <param name="data">编码数据起点。</param>
        /// <param name="length">编码字节数。</param>
        /// <param name="output">输出列表；失败时不修改。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool Decode(const void* data, SizeType length,
                                         Collections::List<Byte>& output)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            Collections::List<Byte> decoded;
            decoded.Reserve(length * 2);
            SizeType index = 0;
            while (index < length)
            {
                const Byte header = bytes[index];
                ++index;
                const SizeType count = static_cast<SizeType>(header & 0x7Fu) + 1;
                if ((header & 0x80u) != 0)
                {
                    if (index >= length)
                    {
                        return false;
                    }
                    for (SizeType offset = 0; offset < count; ++offset)
                    {
                        decoded.PushBack(bytes[index]);
                    }
                    ++index;
                }
                else
                {
                    if (count > length - index)
                    {
                        return false;
                    }
                    for (SizeType offset = 0; offset < count; ++offset)
                    {
                        decoded.PushBack(bytes[index + offset]);
                    }
                    index += count;
                }
            }
            output.AddRange(decoded);
            return true;
        }

        /// <summary>解码到新列表。</summary>
        /// <param name="data">编码数据起点。</param>
        /// <param name="length">编码字节数。</param>
        /// <param name="decoded">输出；失败时不修改。</param>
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

    // ========================================================================
    //  RunLength
    // ========================================================================
    /// <summary>最朴素的 [count-1][value] 成对行程编码。</summary>
    class RunLength final
    {
    public:
        /// <summary>编码，结果追加到 <paramref name="output"/>。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出列表。</param>
        /// <returns>本次追加的字节数。</returns>
        static SizeType Encode(const void* data, SizeType length, Collections::List<Byte>& output)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            const SizeType start = output.Count();
            SizeType index = 0;
            while (index < length)
            {
                SizeType run = 1;
                while (run < length - index && run < 256 && bytes[index + run] == bytes[index])
                {
                    ++run;
                }
                output.PushBack(static_cast<Byte>(run - 1));
                output.PushBack(bytes[index]);
                index += run;
            }
            return output.Count() - start;
        }

        /// <summary>编码。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Encode(const void* data, SizeType length)
        {
            Collections::List<Byte> output;
            Encode(data, length, output);
            return output;
        }

        /// <summary>解码，结果追加到 <paramref name="output"/>。</summary>
        /// <param name="data">编码数据起点。</param>
        /// <param name="length">编码字节数。</param>
        /// <param name="output">输出列表；失败时不修改。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool Decode(const void* data, SizeType length,
                                         Collections::List<Byte>& output)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            if (length % 2 != 0)
            {
                return false;
            }
            Collections::List<Byte> decoded;
            decoded.Reserve(length);
            for (SizeType index = 0; index < length; index += 2)
            {
                const SizeType count = static_cast<SizeType>(bytes[index]) + 1;
                for (SizeType offset = 0; offset < count; ++offset)
                {
                    decoded.PushBack(bytes[index + 1]);
                }
            }
            output.AddRange(decoded);
            return true;
        }

        /// <summary>解码到新列表。</summary>
        /// <param name="data">编码数据起点。</param>
        /// <param name="length">编码字节数。</param>
        /// <param name="decoded">输出；失败时不修改。</param>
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
}  // namespace ASL::IO::Compression
