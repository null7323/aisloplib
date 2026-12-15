#pragma once

// ============================================================================
//  ASL/Drawing/Codecs/PngCodec.h
//  PNG 编解码（RFC 2083）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 写：8 位 RGBA、非隔行、行过滤器 0，用库内 ZLib 压缩 + Crc32 校验。
//  2. 读：8 位 RGB(2) / RGBA(6) / 调色板(3) / 灰度(0) / 灰度+alpha(4)，
//     支持全部 5 种行过滤器；隔行（Adam7）明确拒绝。
//  3. 与 .NET 一样把 16 位/隔行等少见变体挡在外面——宁可返回 false，
//     也不要把半截图像塞给调用方。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "../../Collections/Span.h"
#include "../../IO/Compression/GZip.h"
#include "../../IO/Hashing/Hashing.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Codecs
{
    /// <summary>类型 <c>PngCodec</c>：职责与用法见下列公开成员。</summary>
    class PngCodec
    {
    private:
        /// <summary>执行 <c>WriteUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteUInt32(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(value & 0xFF));
        }

        /// <summary>执行 <c>ReadUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 ReadUInt32(const Byte* data, ASL::SizeType offset) noexcept
        {
            return (static_cast<UInt32>(data[offset]) << 24) |
                   (static_cast<UInt32>(data[offset + 1]) << 16) |
                   (static_cast<UInt32>(data[offset + 2]) << 8) |
                   static_cast<UInt32>(data[offset + 3]);
        }

        static void WriteChunk(Collections::List<Byte>& output, const char* type,
                               const Collections::List<Byte>& data)
        {
            WriteUInt32(output, static_cast<UInt32>(data.Count()));
            const ASL::SizeType typeStart = output.Count();
            for (const char* cursor = type; *cursor != '\0'; ++cursor)
            {
                output.PushBack(static_cast<Byte>(*cursor));
            }
            for (ASL::SizeType i = 0; i < data.Count(); ++i)
            {
                output.PushBack(data[i]);
            }
            Collections::List<Byte> crcInput;
            crcInput.Reserve(4 + data.Count());
            for (ASL::SizeType i = typeStart; i < output.Count(); ++i)
            {
                crcInput.PushBack(output[i]);
            }
            WriteUInt32(output, IO::Hashing::Crc32::Hash(crcInput.Data(), crcInput.Count()));
        }

        /// <summary>提供 <c>PaethPredictor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="above">其类型与用途由方法签名决定。</param>
        /// <param name="upperLeft">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 PaethPredictor(Int32 left, Int32 above, Int32 upperLeft) noexcept
        {
            Int32 estimate = left + above - upperLeft;
            Int32 distanceLeft = estimate > left ? estimate - left : left - estimate;
            Int32 distanceAbove = estimate > above ? estimate - above : above - estimate;
            Int32 distanceUpperLeft = estimate > upperLeft ? estimate - upperLeft : upperLeft - estimate;
            if (distanceLeft <= distanceAbove && distanceLeft <= distanceUpperLeft)
            {
                return left;
            }
            return distanceAbove <= distanceUpperLeft ? above : upperLeft;
        }

    public:
        /// <summary>编码为 PNG（8 位 RGBA）</summary>
        static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels,
                           Collections::List<Byte>& output)
        {
            output.Clear();
            // 防御：宽高必须为正且像素缓冲足够长，否则按 y*width+x 索引会越界。
            if (width <= 0 || height <= 0 ||
                pixels.Count() < static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height))
            {
                return;
            }

            static const Byte signature[8] = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A };
            for (Byte value : signature)
            {
                output.PushBack(value);
            }

            Collections::List<Byte> header;
            WriteUInt32(header, static_cast<UInt32>(width));
            WriteUInt32(header, static_cast<UInt32>(height));
            header.PushBack(8);    // 位深
            header.PushBack(6);    // 颜色类型：RGBA
            header.PushBack(0);    // 压缩方法：deflate
            header.PushBack(0);    // 过滤方法：自适应
            header.PushBack(0);    // 隔行：无
            WriteChunk(output, "IHDR", header);

            Collections::List<Byte> raw;
            raw.Reserve(static_cast<ASL::SizeType>(height) * (1 + static_cast<ASL::SizeType>(width) * 4));
            for (Int32 y = 0; y < height; ++y)
            {
                raw.PushBack(0);
                for (Int32 x = 0; x < width; ++x)
                {
                    UInt32 argb = pixels[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(width) +
                                         static_cast<ASL::SizeType>(x)];
                    raw.PushBack(static_cast<Byte>((argb >> 16) & 0xFF));
                    raw.PushBack(static_cast<Byte>((argb >> 8) & 0xFF));
                    raw.PushBack(static_cast<Byte>(argb & 0xFF));
                    raw.PushBack(static_cast<Byte>((argb >> 24) & 0xFF));
                }
            }

            Collections::List<Byte> compressed;
            IO::Compression::ZLib::Compress(raw.Data(), raw.Count(), compressed);
            WriteChunk(output, "IDAT", compressed);
            WriteChunk(output, "IEND", Collections::List<Byte>());
        }

        /// <summary>编码为 PNG（List 兼容入口）</summary>
        static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels,
                           Collections::List<Byte>& output)
        {
            Encode(width, height,
                   Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), output);
        }

        /// <summary>解码 PNG</summary>
        [[nodiscard]] static bool Decode(const Byte* data, ASL::SizeType length,
                                        Int32& width, Int32& height,
                                        Collections::List<UInt32>& pixels)
        {
            static const Byte signature[8] = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A };
            if (data == nullptr || length < 8)
            {
                return false;
            }
            for (int i = 0; i < 8; ++i)
            {
                if (data[i] != signature[i])
                {
                    return false;
                }
            }

            Int32 decodedWidth = 0;
            Int32 decodedHeight = 0;
            Int32 bitDepth = 0;
            Int32 colorType = 0;
            Int32 interlace = 0;
            Collections::List<Byte> idat;
            Collections::List<Byte> palette;
            Collections::List<Byte> transparency;

            ASL::SizeType offset = 8;
            while (offset + 8 <= length)
            {
                UInt32 chunkLength = ReadUInt32(data, offset);
                const char* type = reinterpret_cast<const char*>(data + offset + 4);
                if (offset + 12 + chunkLength > length)
                {
                    return false;
                }
                const Byte* chunkData = data + offset + 8;

                if (std::memcmp(type, "IHDR", 4) == 0 && chunkLength >= 13)
                {
                    decodedWidth = static_cast<Int32>(ReadUInt32(chunkData, 0));
                    decodedHeight = static_cast<Int32>(ReadUInt32(chunkData, 4));
                    bitDepth = chunkData[8];
                    colorType = chunkData[9];
                    interlace = chunkData[12];
                }
                else if (std::memcmp(type, "PLTE", 4) == 0)
                {
                    for (UInt32 i = 0; i < chunkLength; ++i)
                    {
                        palette.PushBack(chunkData[i]);
                    }
                }
                else if (std::memcmp(type, "tRNS", 4) == 0)
                {
                    for (UInt32 i = 0; i < chunkLength; ++i)
                    {
                        transparency.PushBack(chunkData[i]);
                    }
                }
                else if (std::memcmp(type, "IDAT", 4) == 0)
                {
                    for (UInt32 i = 0; i < chunkLength; ++i)
                    {
                        idat.PushBack(chunkData[i]);
                    }
                }
                else if (std::memcmp(type, "IEND", 4) == 0)
                {
                    break;
                }

                offset += 12 + chunkLength;
            }

            if (decodedWidth <= 0 || decodedHeight <= 0 || bitDepth != 8 || interlace != 0)
            {
                return false;
            }
            if (colorType != 0 && colorType != 2 && colorType != 3 && colorType != 4 && colorType != 6)
            {
                return false;
            }
            if (colorType == 3 && palette.IsEmpty())
            {
                return false;
            }
            if (idat.IsEmpty())
            {
                return false;
            }

            Collections::List<Byte> raw;
            if (!IO::Compression::ZLib::TryDecompress(idat.Data(), idat.Count(), raw))
            {
                return false;
            }

            ASL::SizeType channels = 0;
            switch (colorType)
            {
                case 0: channels = 1; break;   // 灰度
                case 2: channels = 3; break;   // RGB
                case 3: channels = 1; break;   // 调色板索引
                case 4: channels = 2; break;   // 灰度 + alpha
                default: channels = 4; break;  // RGBA
            }

            const ASL::SizeType stride = static_cast<ASL::SizeType>(decodedWidth) * channels;
            if (raw.Count() < (stride + 1) * static_cast<ASL::SizeType>(decodedHeight))
            {
                return false;
            }

            pixels.Resize(static_cast<ASL::SizeType>(decodedWidth) * static_cast<ASL::SizeType>(decodedHeight));
            Collections::List<Byte> previous(stride);
            Collections::List<Byte> current(stride);
            for (ASL::SizeType i = 0; i < stride; ++i)
            {
                previous[i] = 0;
            }

            for (Int32 y = 0; y < decodedHeight; ++y)
            {
                const ASL::SizeType rowStart = static_cast<ASL::SizeType>(y) * (stride + 1);
                const Byte filter = raw[rowStart];
                for (ASL::SizeType i = 0; i < stride; ++i)
                {
                    current[i] = raw[rowStart + 1 + i];
                }

                for (ASL::SizeType i = 0; i < stride; ++i)
                {
                    Int32 left = (i >= channels) ? current[i - channels] : 0;
                    Int32 above = previous[i];
                    Int32 upperLeft = (i >= channels) ? previous[i - channels] : 0;
                    Int32 value = current[i];
                    switch (filter)
                    {
                        case 0: break;
                        case 1: value += left; break;
                        case 2: value += above; break;
                        case 3: value += (left + above) / 2; break;
                        case 4: value += PaethPredictor(left, above, upperLeft); break;
                        default: return false;
                    }
                    current[i] = static_cast<Byte>(value & 0xFF);
                }

                for (Int32 x = 0; x < decodedWidth; ++x)
                {
                    const ASL::SizeType base = static_cast<ASL::SizeType>(x) * channels;
                    UInt32 argb = 0xFF000000u;
                    switch (colorType)
                    {
                        case 0:
                        {
                            UInt8 gray = current[base];
                            argb = 0xFF000000u | (static_cast<UInt32>(gray) << 16) |
                                   (static_cast<UInt32>(gray) << 8) | gray;
                            break;
                        }
                        case 4:
                        {
                            UInt8 gray = current[base];
                            UInt8 alpha = current[base + 1];
                            argb = (static_cast<UInt32>(alpha) << 24) | (static_cast<UInt32>(gray) << 16) |
                                   (static_cast<UInt32>(gray) << 8) | gray;
                            break;
                        }
                        case 2:
                        {
                            argb = 0xFF000000u | (static_cast<UInt32>(current[base]) << 16) |
                                   (static_cast<UInt32>(current[base + 1]) << 8) | current[base + 2];
                            break;
                        }
                        case 6:
                        {
                            argb = (static_cast<UInt32>(current[base + 3]) << 24) |
                                   (static_cast<UInt32>(current[base]) << 16) |
                                   (static_cast<UInt32>(current[base + 1]) << 8) | current[base + 2];
                            break;
                        }
                        case 3:
                        {
                            ASL::SizeType index = current[base];
                            ASL::SizeType paletteEntries = palette.Count() / 3;
                            if (index >= paletteEntries)
                            {
                                return false;
                            }
                            UInt8 alpha = index < transparency.Count()
                                              ? transparency[index]
                                              : static_cast<UInt8>(255);
                            argb = (static_cast<UInt32>(alpha) << 24) |
                                   (static_cast<UInt32>(palette[index * 3]) << 16) |
                                   (static_cast<UInt32>(palette[index * 3 + 1]) << 8) |
                                   palette[index * 3 + 2];
                            break;
                        }
                        default:
                            return false;
                    }
                    pixels[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(decodedWidth) +
                           static_cast<ASL::SizeType>(x)] = argb;
                }

                previous = current;
            }

            width = decodedWidth;
            height = decodedHeight;
            return true;
        }
    };
}  // namespace ASL::Drawing::Codecs

#endif  // ASL_ENABLE_DRAWING
