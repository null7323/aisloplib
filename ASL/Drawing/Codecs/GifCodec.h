#pragma once

// ============================================================================
//  ASL/Drawing/Codecs/GifCodec.h
//  GIF 解码（GIF87a / GIF89a，LZW 压缩）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 解码与编码都支持：编码端做调色板量化（精确调色板 / 中位切分）、
//     可选透明色、LZW 压缩；解码端覆盖全局/局部调色板、隔行、透明色。
//  2. 完整支持：全局 / 局部调色板、隔行（Adam7 之前的 4-pass 隔行）、
//     LZW 变长码、透明色（Graphic Control Extension）。
//     多帧 GIF 只取第一帧（与 .NET 用 Bitmap 打开 GIF 时的行为一致）。
//  3. LZW 解码按 GIF 规范实现：clear code / end code、可变码长（最多 12 位）、
//     code table 重置，子块（sub-block）链式读取。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "../../Collections/Dictionary.h"
#include "../../Collections/Span.h"

#include <algorithm>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Codecs
{
    /// <summary>类型 <c>GifCodec</c>：职责与用法见下列公开成员。</summary>
    class GifCodec
    {
    private:
        /// <summary>执行 <c>ReadUInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(data[0] | (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>子块链：[长度][数据...] 重复，长度 0 结束；把数据追加到 output</summary>
        [[nodiscard]] static bool ReadSubBlocks(const Byte* data, ASL::SizeType length, ASL::SizeType& offset,
                                                Collections::List<Byte>& output)
        {
            while (offset < length)
            {
                const Byte blockSize = data[offset++];
                if (blockSize == 0)
                {
                    return true;
                }
                if (offset + blockSize > length)
                {
                    return false;
                }
                for (Byte i = 0; i < blockSize; ++i)
                {
                    output.PushBack(data[offset + i]);
                }
                offset += blockSize;
            }
            return false;
        }

        /// <summary>LZW 解码：输出调色板索引</summary>
        [[nodiscard]] static bool DecodeLzw(const Collections::List<Byte>& compressed, Int32 minCodeSize,
                                            ASL::SizeType expectedPixels, Collections::List<Byte>& indices)
        {
            if (minCodeSize < 2 || minCodeSize > 11)
            {
                return false;
            }

            constexpr Int32 MaxCodes = 4096;
            const Int32 clearCode = 1 << minCodeSize;
            const Int32 endCode = clearCode + 1;

            // 字典：prefix[code] + suffix[code]
            Collections::List<Int32> prefix;
            Collections::List<Byte> suffix;
            prefix.Resize(MaxCodes);
            suffix.Resize(MaxCodes);
            for (Int32 i = 0; i < clearCode; ++i)
            {
                prefix[i] = -1;
                suffix[i] = static_cast<Byte>(i);
            }

            indices.Clear();
            indices.Reserve(expectedPixels);

            Int32 codeSize = minCodeSize + 1;
            Int32 nextCode = clearCode + 2;
            Int32 previousCode = -1;
            UInt32 bitBuffer = 0;
            Int32 bitsInBuffer = 0;
            ASL::SizeType position = 0;

            Collections::List<Byte> stack;

            while (true)
            {
                while (bitsInBuffer < codeSize)
                {
                    if (position >= compressed.Count())
                    {
                        return indices.Count() >= expectedPixels;
                    }
                    bitBuffer |= static_cast<UInt32>(compressed[position++]) << bitsInBuffer;
                    bitsInBuffer += 8;
                }
                const Int32 code = static_cast<Int32>(bitBuffer & ((1u << codeSize) - 1u));
                bitBuffer >>= codeSize;
                bitsInBuffer -= codeSize;

                if (code == endCode)
                {
                    break;
                }
                if (code == clearCode)
                {
                    codeSize = minCodeSize + 1;
                    nextCode = clearCode + 2;
                    previousCode = -1;
                    continue;
                }

                Int32 current = code;
                stack.Clear();
                if (code > nextCode)
                {
                    return false;   // 非法码字
                }
                if (code == nextCode)
                {
                    // KwKwK 特例：先用上一个码字展开，再补一个首字符
                    if (previousCode < 0)
                    {
                        return false;
                    }
                    current = previousCode;
                }

                while (current >= 0)
                {
                    stack.PushBack(suffix[current]);
                    if (current < clearCode)
                    {
                        break;
                    }
                    current = prefix[current];
                }

                // 反序写回
                for (ASL::SizeType i = stack.Count(); i > 0; --i)
                {
                    if (indices.Count() >= expectedPixels)
                    {
                        break;
                    }
                    indices.PushBack(stack[i - 1]);
                }
                if (code == nextCode)
                {
                    if (indices.Count() >= expectedPixels)
                    {
                        break;
                    }
                    indices.PushBack(stack[stack.Count() - 1]);
                }

                if (previousCode >= 0 && nextCode < MaxCodes)
                {
                    prefix[nextCode] = previousCode;
                    suffix[nextCode] = stack[stack.Count() - 1];
                    ++nextCode;
                    if (nextCode == (1 << codeSize) && codeSize < 12)
                    {
                        ++codeSize;
                    }
                }
                previousCode = code;
            }

            return indices.Count() >= expectedPixels || indices.Count() > 0;
        }

    public:

        // ---- 编码 ----------------------------------------------------------
        /// <summary>颜色量化结果</summary>
        struct QuantizedImage
        {
            /// <summary>字段 <c>x00RRGGBB</c>：保存所属类型的状态。</summary>
            Collections::List<UInt32> palette;      // 0x00RRGGBB
            /// <summary>保存 <c>indices</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> indices;
            /// <summary>保存 <c>hasTransparency</c> 的状态；类型与取值范围见声明。</summary>
            bool hasTransparency = false;
            /// <summary>保存 <c>transparentIndex</c> 的状态；类型与取值范围见声明。</summary>
            Byte transparentIndex = 0;
        };

        /// <summary>收集唯一颜色；超过上限时用中位切分（median cut）压缩到 limit 种</summary>
        [[nodiscard]] static QuantizedImage Quantize(Collections::Span<const UInt32> pixels,
                                                     ASL::SizeType limit)
        {
            QuantizedImage result;
            Collections::Dictionary<UInt32, Byte> seen;

            // 先判断是否能精确表示
            bool exact = true;
            for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
            {
                const UInt32 color = pixels[i] & 0x00FFFFFFu;
                if (!seen.ContainsKey(color))
                {
                    if (seen.Count() >= limit)
                    {
                        exact = false;
                        break;
                    }
                    seen.Add(color, static_cast<Byte>(seen.Count()));
                }
            }

            if (exact)
            {
                // Dictionary 的迭代顺序不稳定，按像素首次出现顺序建立索引表
                seen.Clear();
                for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
                {
                    const UInt32 color = pixels[i] & 0x00FFFFFFu;
                    if (!seen.ContainsKey(color))
                    {
                        seen.Add(color, static_cast<Byte>(result.palette.Count()));
                        result.palette.PushBack(color);
                    }
                }
                result.indices.Resize(pixels.Count());
                for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
                {
                    result.indices[i] = *seen.TryGetValue(pixels[i] & 0x00FFFFFFu);
                }
                return result;
            }

            // 中位切分：把颜色按最大跨度通道反复对半切
            struct Box
            {
                /// <summary>保存 <c>Begin</c> 的状态；类型与取值范围见声明。</summary>
                ASL::SizeType Begin;
                /// <summary>保存 <c>End</c> 的状态；类型与取值范围见声明。</summary>
                ASL::SizeType End;
                Byte Channel;   // 0=R 1=G 2=B
                /// <summary>保存 <c>Spread</c> 的状态；类型与取值范围见声明。</summary>
                Int32 Spread;
            };
            Collections::List<UInt32> colors;
            colors.Reserve(seen.Count());
            {
                Collections::Dictionary<UInt32, Byte> unique;
                for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
                {
                    const UInt32 color = pixels[i] & 0x00FFFFFFu;
                    if (!unique.ContainsKey(color))
                    {
                        unique.Add(color, 0);
                        colors.PushBack(color);
                    }
                }
            }

            auto channelValue = [](UInt32 color, Byte channel) -> Int32
            {
                if (channel == 0) { return static_cast<Int32>((color >> 16) & 0xFF); }
                if (channel == 1) { return static_cast<Int32>((color >> 8) & 0xFF); }
                return static_cast<Int32>(color & 0xFF);
            };
            auto computeSpread = [&](Box& box)
            {
                Int32 minimum[3] = { 255, 255, 255 };
                Int32 maximum[3] = { 0, 0, 0 };
                for (ASL::SizeType i = box.Begin; i < box.End; ++i)
                {
                    for (Byte c = 0; c < 3; ++c)
                    {
                        const Int32 value = channelValue(colors[i], c);
                        if (value < minimum[c]) { minimum[c] = value; }
                        if (value > maximum[c]) { maximum[c] = value; }
                    }
                }
                Byte best = 0;
                Int32 spread = -1;
                for (Byte c = 0; c < 3; ++c)
                {
                    const Int32 range = maximum[c] - minimum[c];
                    if (range > spread)
                    {
                        spread = range;
                        best = c;
                    }
                }
                box.Channel = best;
                box.Spread = spread;
            };

            Collections::List<Box> boxes;
            Box initial{ 0, colors.Count(), 0, 0 };
            computeSpread(initial);
            boxes.PushBack(initial);

            while (boxes.Count() < limit)
            {
                // 选择跨度最大的盒子切分
                ASL::SizeType target = InvalidIndex;
                Int32 bestSpread = 0;
                for (ASL::SizeType i = 0; i < boxes.Count(); ++i)
                {
                    if (boxes[i].End - boxes[i].Begin > 1 && boxes[i].Spread > bestSpread)
                    {
                        bestSpread = boxes[i].Spread;
                        target = i;
                    }
                }
                if (target == InvalidIndex)
                {
                    break;
                }

                Box current = boxes[target];
                const Byte channel = current.Channel;
                UInt32* begin = colors.Data() + current.Begin;
                UInt32* end = colors.Data() + current.End;
                std::sort(begin, end, [channel, &channelValue](UInt32 left, UInt32 right)
                {
                    return channelValue(left, channel) < channelValue(right, channel);
                });
                const ASL::SizeType middle = current.Begin + (current.End - current.Begin) / 2;
                Box left{ current.Begin, middle, 0, 0 };
                Box right{ middle, current.End, 0, 0 };
                computeSpread(left);
                computeSpread(right);
                boxes[target] = left;
                boxes.PushBack(right);
            }

            // 每个盒子取平均色作为调色板项
            for (ASL::SizeType b = 0; b < boxes.Count(); ++b)
            {
                UInt64 red = 0;
                UInt64 green = 0;
                UInt64 blue = 0;
                const ASL::SizeType count = boxes[b].End - boxes[b].Begin;
                for (ASL::SizeType i = boxes[b].Begin; i < boxes[b].End; ++i)
                {
                    red += (colors[i] >> 16) & 0xFF;
                    green += (colors[i] >> 8) & 0xFF;
                    blue += colors[i] & 0xFF;
                }
                const UInt32 color = static_cast<UInt32>(((red / count) << 16) |
                                                         ((green / count) << 8) |
                                                         (blue / count));
                result.palette.PushBack(color);
            }

            // 最近色查找：5-5-5 查找表加速
            Collections::List<Byte> lookup;
            lookup.Resize(32768, static_cast<Byte>(0));
            for (Int32 r = 0; r < 32; ++r)
            {
                for (Int32 g = 0; g < 32; ++g)
                {
                    for (Int32 b = 0; b < 32; ++b)
                    {
                        const Int32 rv = r * 8 + 4;
                        const Int32 gv = g * 8 + 4;
                        const Int32 bv = b * 8 + 4;
                        Int32 best = 0;
                        Int32 bestDistance = 1 << 30;
                        for (ASL::SizeType p = 0; p < result.palette.Count(); ++p)
                        {
                            const Int32 dr = rv - static_cast<Int32>((result.palette[p] >> 16) & 0xFF);
                            const Int32 dg = gv - static_cast<Int32>((result.palette[p] >> 8) & 0xFF);
                            const Int32 db = bv - static_cast<Int32>(result.palette[p] & 0xFF);
                            const Int32 distance = dr * dr + dg * dg + db * db;
                            if (distance < bestDistance)
                            {
                                bestDistance = distance;
                                best = static_cast<Int32>(p);
                            }
                        }
                        lookup[(r << 10) | (g << 5) | b] = static_cast<Byte>(best);
                    }
                }
            }

            result.indices.Resize(pixels.Count());
            for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
            {
                const UInt32 color = pixels[i] & 0x00FFFFFFu;
                const Int32 r = static_cast<Int32>((color >> 19) & 0x1F);
                const Int32 g = static_cast<Int32>((color >> 11) & 0x1F);
                const Int32 b = static_cast<Int32>((color >> 3) & 0x1F);
                result.indices[i] = lookup[(r << 10) | (g << 5) | b];
            }
            return result;
        }

        /// <summary>收集唯一颜色（List 兼容入口）</summary>
        [[nodiscard]] static QuantizedImage Quantize(const Collections::List<UInt32>& pixels,
                                                     ASL::SizeType limit)
        {
            return Quantize(Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), limit);
        }

        /// <summary>LZW 编码为 GIF 的子块序列</summary>
        static void EncodeLzw(const Collections::List<Byte>& indices, Int32 minCodeSize,
                              Collections::List<Byte>& output)
        {
            const Int32 clearCode = 1 << minCodeSize;
            const Int32 endCode = clearCode + 1;
            Int32 codeSize = minCodeSize + 1;
            Int32 nextCode = endCode + 1;

            Collections::Dictionary<UInt32, Int32> dictionary;
            Collections::List<Byte> block;
            UInt32 bitBuffer = 0;
            Int32 bitCount = 0;

            auto flushBlock = [&]()
            {
                while (!block.IsEmpty())
                {
                    const ASL::SizeType chunk = block.Count() > 255 ? 255 : block.Count();
                    output.PushBack(static_cast<Byte>(chunk));
                    for (ASL::SizeType i = 0; i < chunk; ++i)
                    {
                        output.PushBack(block[i]);
                    }
                    block.RemoveRange(0, static_cast<Int32>(chunk));
                }
                output.PushBack(0);
            };
            auto emit = [&](Int32 code)
            {
                bitBuffer |= static_cast<UInt32>(code) << bitCount;
                bitCount += codeSize;
                while (bitCount >= 8)
                {
                    block.PushBack(static_cast<Byte>(bitBuffer & 0xFF));
                    bitBuffer >>= 8;
                    bitCount -= 8;
                }
            };

            emit(clearCode);
            if (!indices.IsEmpty())
            {
                Int32 prefix = indices[0];
                for (ASL::SizeType i = 1; i < indices.Count(); ++i)
                {
                    const Int32 suffix = indices[i];
                    const UInt32 key = (static_cast<UInt32>(prefix) << 8) |
                                       static_cast<UInt32>(suffix);
                    const Int32* existing = dictionary.TryGetValue(key);
                    if (existing != nullptr)
                    {
                        prefix = *existing;
                        continue;
                    }
                    emit(prefix);
                    if (nextCode < 4096)
                    {
                        dictionary.Add(key, nextCode);
                        ++nextCode;
                        if (nextCode > (1 << codeSize) && codeSize < 12)
                        {
                            ++codeSize;
                        }
                    }
                    else
                    {
                        emit(clearCode);
                        dictionary.Clear();
                        codeSize = minCodeSize + 1;
                        nextCode = endCode + 1;
                    }
                    prefix = suffix;
                }
                emit(prefix);
            }
            emit(endCode);
            if (bitCount > 0)
            {
                block.PushBack(static_cast<Byte>(bitBuffer & 0xFF));
            }
            flushBlock();
        }

        /// <summary>编码 GIF89a（单帧、可选透明色）</summary>
        static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels,
                           Collections::List<Byte>& output)
        {
            output.Clear();
            if (width <= 0 || height <= 0 || pixels.Count() < static_cast<ASL::SizeType>(width) *
                                                              static_cast<ASL::SizeType>(height))
            {
                return;
            }

            // 透明色：alpha < 128 视为透明
            bool hasTransparency = false;
            for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
            {
                if (((pixels[i] >> 24) & 0xFF) < 128)
                {
                    hasTransparency = true;
                    break;
                }
            }

            const ASL::SizeType limit = hasTransparency ? 255 : 256;
            QuantizedImage quantized = Quantize(pixels, limit);

            Byte transparentIndex = 0;
            if (hasTransparency)
            {
                transparentIndex = static_cast<Byte>(quantized.palette.Count());
                quantized.palette.PushBack(0x000000);
                for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
                {
                    if (((pixels[i] >> 24) & 0xFF) < 128)
                    {
                        quantized.indices[i] = transparentIndex;
                    }
                }
            }

            // 调色板大小必须为 2 的幂（至少 2）
            ASL::SizeType paletteBits = 1;
            while ((static_cast<ASL::SizeType>(1) << paletteBits) < quantized.palette.Count())
            {
                ++paletteBits;
            }
            if (paletteBits > 8)
            {
                paletteBits = 8;
            }
            const ASL::SizeType paletteSize = static_cast<ASL::SizeType>(1) << paletteBits;

            // 文件头
            const char* signature = "GIF89a";
            for (Int32 i = 0; i < 6; ++i)
            {
                output.PushBack(static_cast<Byte>(signature[i]));
            }
            output.PushBack(static_cast<Byte>(width & 0xFF));
            output.PushBack(static_cast<Byte>((width >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(height & 0xFF));
            output.PushBack(static_cast<Byte>((height >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(0xF0 | (paletteBits - 1)));   // GCT + 色彩深度
            output.PushBack(0);                                            // 背景色索引
            output.PushBack(0);                                            // 像素宽高比

            for (ASL::SizeType i = 0; i < paletteSize; ++i)
            {
                const UInt32 color = i < quantized.palette.Count() ? quantized.palette[i] : 0;
                output.PushBack(static_cast<Byte>((color >> 16) & 0xFF));
                output.PushBack(static_cast<Byte>((color >> 8) & 0xFF));
                output.PushBack(static_cast<Byte>(color & 0xFF));
            }

            if (hasTransparency)
            {
                // Graphic Control Extension
                output.PushBack(0x21);
                output.PushBack(0xF9);
                output.PushBack(0x04);
                output.PushBack(0x01);                    // 透明色标志
                output.PushBack(0x00);
                output.PushBack(0x00);
                output.PushBack(transparentIndex);
                output.PushBack(0x00);
            }

            // Image Descriptor
            output.PushBack(0x2C);
            output.PushBack(0);
            output.PushBack(0);
            output.PushBack(0);
            output.PushBack(0);
            output.PushBack(static_cast<Byte>(width & 0xFF));
            output.PushBack(static_cast<Byte>((width >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(height & 0xFF));
            output.PushBack(static_cast<Byte>((height >> 8) & 0xFF));
            output.PushBack(0x00);                            // 无局部调色板、非隔行

            const Int32 minCodeSize = static_cast<Int32>(paletteBits < 2 ? 2 : paletteBits);
            output.PushBack(static_cast<Byte>(minCodeSize));
            EncodeLzw(quantized.indices, minCodeSize, output);

            output.PushBack(0x3B);                            // trailer
        }

        /// <summary>编码 GIF89a（List 兼容入口）</summary>
        static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels,
                           Collections::List<Byte>& output)
        {
            Encode(width, height,
                   Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), output);
        }

        /// <summary>解码 GIF 第一帧</summary>
        [[nodiscard]] static bool Decode(const Byte* data, ASL::SizeType length,
                                        Int32& width, Int32& height,
                                        Collections::List<UInt32>& pixels)
        {
            if (data == nullptr || length < 13)
            {
                return false;
            }
            if (std::memcmp(data, "GIF87a", 6) != 0 && std::memcmp(data, "GIF89a", 6) != 0)
            {
                return false;
            }

            const Int32 screenWidth = ReadUInt16(data + 6);
            const Int32 screenHeight = ReadUInt16(data + 8);
            const Byte packed = data[10];
            const bool hasGlobalTable = (packed & 0x80) != 0;
            const Int32 globalTableSize = hasGlobalTable ? (2 << (packed & 0x07)) : 0;

            ASL::SizeType offset = 13;
            Collections::List<UInt32> globalPalette;
            if (hasGlobalTable)
            {
                if (offset + static_cast<ASL::SizeType>(globalTableSize) * 3 > length)
                {
                    return false;
                }
                for (Int32 i = 0; i < globalTableSize; ++i)
                {
                    const Byte* entry = data + offset + static_cast<ASL::SizeType>(i) * 3;
                    globalPalette.PushBack(0xFF000000u | (static_cast<UInt32>(entry[0]) << 16) |
                                           (static_cast<UInt32>(entry[1]) << 8) | entry[2]);
                }
                offset += static_cast<ASL::SizeType>(globalTableSize) * 3;
            }

            // 透明色信息（GCE）
            Int32 transparentIndex = -1;

            while (offset < length)
            {
                const Byte blockType = data[offset++];
                if (blockType == 0x3B)
                {
                    break;   // trailer
                }

                if (blockType == 0x21)   // extension
                {
                    if (offset >= length)
                    {
                        return false;
                    }
                    const Byte label = data[offset++];
                    Collections::List<Byte> payload;
                    if (!ReadSubBlocks(data, length, offset, payload))
                    {
                        return false;
                    }
                    if (label == 0xF9 && payload.Count() >= 4)
                    {
                        const Byte flags = payload[0];
                        if ((flags & 0x01) != 0)
                        {
                            transparentIndex = payload[3];
                        }
                    }
                    continue;
                }

                if (blockType != 0x2C)   // 未知块：跳过
                {
                    return false;
                }

                // ---- 图像描述符 ----
                if (offset + 9 > length)
                {
                    return false;
                }
                const Int32 imageLeft = ReadUInt16(data + offset);
                const Int32 imageTop = ReadUInt16(data + offset + 2);
                const Int32 imageWidth = ReadUInt16(data + offset + 4);
                const Int32 imageHeight = ReadUInt16(data + offset + 6);
                const Byte imagePacked = data[offset + 8];
                offset += 9;

                if (imageWidth <= 0 || imageHeight <= 0)
                {
                    return false;
                }

                const bool hasLocalTable = (imagePacked & 0x80) != 0;
                const bool interlaced = (imagePacked & 0x40) != 0;
                const Int32 localTableSize = hasLocalTable ? (2 << (imagePacked & 0x07)) : 0;

                Collections::List<UInt32> localPalette;
                if (hasLocalTable)
                {
                    if (offset + static_cast<ASL::SizeType>(localTableSize) * 3 > length)
                    {
                        return false;
                    }
                    for (Int32 i = 0; i < localTableSize; ++i)
                    {
                        const Byte* entry = data + offset + static_cast<ASL::SizeType>(i) * 3;
                        localPalette.PushBack(0xFF000000u | (static_cast<UInt32>(entry[0]) << 16) |
                                              (static_cast<UInt32>(entry[1]) << 8) | entry[2]);
                    }
                    offset += static_cast<ASL::SizeType>(localTableSize) * 3;
                }

                if (offset >= length)
                {
                    return false;
                }
                const Int32 minCodeSize = data[offset++];
                Collections::List<Byte> compressed;
                if (!ReadSubBlocks(data, length, offset, compressed))
                {
                    return false;
                }

                const Collections::List<UInt32>& palette = hasLocalTable ? localPalette : globalPalette;
                if (palette.IsEmpty())
                {
                    return false;
                }

                Collections::List<Byte> indices;
                if (!DecodeLzw(compressed, minCodeSize,
                               static_cast<ASL::SizeType>(imageWidth) * static_cast<ASL::SizeType>(imageHeight),
                               indices))
                {
                    return false;
                }

                // 画布按逻辑屏幕尺寸创建（与 .NET 一致：不裁剪到图像描述符）
                width = screenWidth > 0 ? screenWidth : imageWidth;
                height = screenHeight > 0 ? screenHeight : imageHeight;
                pixels.Resize(static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height));
                for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
                {
                    pixels[i] = 0;   // 未覆盖区域保持透明
                }

                // 隔行：4 遍扫描
                Collections::List<Int32> rowOrder;
                rowOrder.Reserve(static_cast<ASL::SizeType>(imageHeight));
                if (interlaced)
                {
                    const Int32 startRows[4] = { 0, 4, 2, 1 };
                    const Int32 stepRows[4] = { 8, 8, 4, 2 };
                    for (Int32 passIndex = 0; passIndex < 4; ++passIndex)
                    {
                        for (Int32 row = startRows[passIndex]; row < imageHeight; row += stepRows[passIndex])
                        {
                            rowOrder.PushBack(row);
                        }
                    }
                }
                else
                {
                    for (Int32 row = 0; row < imageHeight; ++row)
                    {
                        rowOrder.PushBack(row);
                    }
                }

                for (Int32 sourceRow = 0; sourceRow < imageHeight; ++sourceRow)
                {
                    const Int32 targetRow = rowOrder[static_cast<ASL::SizeType>(sourceRow)] + imageTop;
                    for (Int32 x = 0; x < imageWidth; ++x)
                    {
                        const ASL::SizeType index = static_cast<ASL::SizeType>(sourceRow) *
                                                    static_cast<ASL::SizeType>(imageWidth) +
                                                static_cast<ASL::SizeType>(x);
                        if (index >= indices.Count())
                        {
                            continue;
                        }
                        const Byte paletteIndex = indices[index];
                        const Int32 targetX = x + imageLeft;
                        if (targetX < 0 || targetX >= width || targetRow < 0 || targetRow >= height)
                        {
                            continue;
                        }
                        if (static_cast<Int32>(paletteIndex) == transparentIndex)
                        {
                            continue;   // 透明像素保持未覆盖状态
                        }
                        const UInt32 color = paletteIndex < palette.Count()
                                                 ? palette[paletteIndex]
                                                 : 0xFF000000u;
                        pixels[static_cast<ASL::SizeType>(targetRow) * static_cast<ASL::SizeType>(width) +
                               static_cast<ASL::SizeType>(targetX)] = color;
                    }
                }

                return true;   // 只取第一帧
            }

            return false;
        }
    };
}  // namespace ASL::Drawing::Codecs

#endif  // ASL_ENABLE_DRAWING
