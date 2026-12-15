#pragma once

// ============================================================================
//  ASL/Imaging/Ico.h
//  Windows ICO/CUR 容器解析、DIB 图标解码与 32 位图标编码
//
//  背景
//  --------------------------------------------------------------------------
//  ICO 文件由 6 字节目录头、每项 16 字节的目录项和若干图像数据组成。
//  图像可以是 PNG（整段透传），也可以是去掉 BITMAPFILEHEADER 的 DIB：
//  高度为实际高度的两倍，上半部分是 XOR 像素，下半部分是 1 位 AND 掩码。
//  1/4/8 位使用调色板，24 位为 BGR，32 位为 BGRA；所有行按 4 字节对齐、
//  自下而上存储。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 目录保留字段必须为 0，类型 1（图标）或 2（光标），项数 1..64；
//  * 图像偏移必须位于目录之后，且偏移加长度不得越过文件末尾；
//  * DIB 头至少 40 字节、压缩方式必须为 0、planes 为 1、位深限 1/4/8/24/32；
//  * DIB 尺寸必须与目录项的宽高（0 表示 256）一致，数据长度必须精确匹配；
//  * 32 位图标的 alpha 全为 0 时回退到 AND 掩码；其余位深直接使用掩码；
//  * 编码固定输出单个 32 位 BGRA 图标，掩码全 0。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>一个 ICO/CUR 目录项。</summary>
    struct IcoEntry final
    {
        /// <summary>实际宽度（1..256）。</summary>
        UInt32 Width = 0;
        /// <summary>实际高度（1..256）。</summary>
        UInt32 Height = 0;
        /// <summary>图标为颜色平面数，光标为热点 X。</summary>
        UInt16 Planes = 0;
        /// <summary>图标为位深，光标为热点 Y。</summary>
        UInt16 BitCount = 0;
        /// <summary>图像数据字节数。</summary>
        UInt32 BytesInRes = 0;
        /// <summary>图像数据偏移。</summary>
        UInt32 Offset = 0;
        /// <summary>数据是否为 PNG。</summary>
        bool IsPng = false;
    };

    /// <summary>ICO/CUR 目录。</summary>
    struct IcoFile final
    {
        /// <summary>1 为图标，2 为光标。</summary>
        UInt16 Type = 1;
        /// <summary>目录项。</summary>
        std::vector<IcoEntry> Entries;
    };

    /// <summary>解码后的图标图像。</summary>
    struct IcoImage final
    {
        /// <summary>宽度（1..256）。</summary>
        UInt32 Width = 0;
        /// <summary>高度（1..256）。</summary>
        UInt32 Height = 0;
        /// <summary>RGBA8 像素，长度恰为 宽*高*4。</summary>
        std::vector<UInt8> Rgba;
    };

    /// <summary>ICO/CUR 编解码。</summary>
    class IcoCodec final
    {
    public:
        /// <summary>目录项数量上限。</summary>
        static constexpr SizeType MaximumEntries = 64;
        /// <summary>目录头长度。</summary>
        static constexpr SizeType DirectorySize = 6;
        /// <summary>单个目录项长度。</summary>
        static constexpr SizeType EntrySize = 16;

        /// <summary>构造 <c>IcoCodec</c>：按参数初始化实例。</summary>
        IcoCodec() = delete;

        /// <summary>解析 ICO/CUR 目录。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="file">输出；失败时保持原值。</param>
        /// <returns>目录与每项的偏移/长度都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        IcoFile& file)
        {
            if (data == nullptr || size < DirectorySize)
            {
                return false;
            }
            if (ReadUInt16(data) != 0)
            {
                return false;
            }
            const UInt16 type = ReadUInt16(data + 2);
            const SizeType count = ReadUInt16(data + 4);
            if ((type != 1 && type != 2) || count == 0
                || count > MaximumEntries
                || size < DirectorySize + count * EntrySize)
            {
                return false;
            }
            IcoFile parsed;
            parsed.Type = type;
            const SizeType dataStart = DirectorySize + count * EntrySize;
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt8* entry = data + DirectorySize + index * EntrySize;
                if (entry[3] != 0)
                {
                    return false;
                }
                IcoEntry item;
                item.Width = entry[0] == 0 ? 256u : entry[0];
                item.Height = entry[1] == 0 ? 256u : entry[1];
                item.Planes = ReadUInt16(entry + 4);
                item.BitCount = ReadUInt16(entry + 6);
                item.BytesInRes = ReadUInt32(entry + 8);
                item.Offset = ReadUInt32(entry + 12);
                if (item.BytesInRes == 0 || item.Offset < dataStart)
                {
                    return false;
                }
                const UInt64 end = static_cast<UInt64>(item.Offset)
                                   + item.BytesInRes;
                if (end > size)
                {
                    return false;
                }
                item.IsPng = item.BytesInRes >= 8
                             && IsPngSignature(data + item.Offset);
                parsed.Entries.push_back(item);
            }
            file = std::move(parsed);
            return true;
        }

        /// <summary>取出指定项的原始图像数据（PNG 或 DIB）。</summary>
        /// <param name="file">已解析的目录。</param>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="index">目录项下标。</param>
        /// <param name="payload">输出字节（覆盖旧内容）。</param>
        /// <returns>下标与范围合法时返回 true。</returns>
        [[nodiscard]] static bool Extract(const IcoFile& file,
                                          const UInt8* data, SizeType size,
                                          SizeType index,
                                          std::vector<UInt8>& payload)
        {
            if (data == nullptr || index >= file.Entries.size())
            {
                return false;
            }
            const IcoEntry& entry = file.Entries[index];
            if (static_cast<UInt64>(entry.Offset) + entry.BytesInRes > size)
            {
                return false;
            }
            payload.assign(data + entry.Offset,
                           data + entry.Offset + entry.BytesInRes);
            return true;
        }

        /// <summary>解码指定项的 DIB 图像。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="index">目录项下标。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>该文件可解析且该项为合法 DIB 时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         SizeType index, IcoImage& image)
        {
            IcoFile file;
            if (!Parse(data, size, file) || index >= file.Entries.size())
            {
                return false;
            }
            const IcoEntry& entry = file.Entries[index];
            if (entry.IsPng)
            {
                return false;
            }
            return DecodeDib(data + entry.Offset, entry.BytesInRes, entry,
                             image);
        }

        /// <summary>编码一个 32 位 BGRA 图标。</summary>
        /// <param name="image">RGBA 图像，宽高 1..256。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>尺寸与像素数组长度合法时返回 true。</returns>
        [[nodiscard]] static bool Encode(const IcoImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Width > 256 || image.Height == 0
                || image.Height > 256)
            {
                return false;
            }
            const UInt64 pixelCount =
                static_cast<UInt64>(image.Width) * image.Height;
            if (image.Rgba.size() != static_cast<SizeType>(pixelCount) * 4)
            {
                return false;
            }
            const SizeType xorStride = image.Width * 4;
            const SizeType andStride = ((image.Width + 31) / 32) * 4;
            const SizeType xorBytes = xorStride * image.Height;
            const SizeType andBytes = andStride * image.Height;
            const SizeType dibSize = 40 + xorBytes + andBytes;
            const SizeType total = DirectorySize + EntrySize + dibSize;
            if (total > 0xFFFFFFFFu)
            {
                return false;
            }
            output.reserve(total);
            AppendUInt16(output, 0);
            AppendUInt16(output, 1);
            AppendUInt16(output, 1);
            output.push_back(static_cast<UInt8>(image.Width == 256
                                                    ? 0
                                                    : image.Width));
            output.push_back(static_cast<UInt8>(image.Height == 256
                                                    ? 0
                                                    : image.Height));
            output.push_back(0);
            output.push_back(0);
            AppendUInt16(output, 1);
            AppendUInt16(output, 32);
            AppendUInt32(output, static_cast<UInt32>(dibSize));
            AppendUInt32(output, static_cast<UInt32>(DirectorySize + EntrySize));

            std::vector<UInt8> dib(40, 0);
            WriteUInt32(dib, 0, 40);
            WriteUInt32(dib, 4, image.Width);
            WriteUInt32(dib, 8, image.Height * 2);
            WriteUInt16(dib, 12, 1);
            WriteUInt16(dib, 14, 32);
            WriteUInt32(dib, 20, static_cast<UInt32>(xorBytes));
            output.insert(output.end(), dib.begin(), dib.end());
            for (SizeType row = 0; row < image.Height; ++row)
            {
                const SizeType y = image.Height - 1 - row;
                for (SizeType x = 0; x < image.Width; ++x)
                {
                    const SizeType source = (y * image.Width + x) * 4;
                    output.push_back(image.Rgba[source + 2]);
                    output.push_back(image.Rgba[source + 1]);
                    output.push_back(image.Rgba[source]);
                    output.push_back(image.Rgba[source + 3]);
                }
            }
            output.insert(output.end(), andBytes, 0);
            return true;
        }

    private:
        /// <summary>解码去掉文件头的 DIB。</summary>
        [[nodiscard]] static bool DecodeDib(const UInt8* data, SizeType size,
                                            const IcoEntry& entry,
                                            IcoImage& image)
        {
            if (data == nullptr || size < 40)
            {
                return false;
            }
            const SizeType headerSize = ReadUInt32(data);
            const Int32 width = ReadInt32(data + 4);
            const Int32 storedHeight = ReadInt32(data + 8);
            const UInt16 planes = ReadUInt16(data + 12);
            const UInt16 bitCount = ReadUInt16(data + 14);
            const UInt32 compression = ReadUInt32(data + 16);
            if (headerSize < 40 || headerSize > size || width <= 0
                || storedHeight <= 0 || (storedHeight % 2) != 0 || planes != 1
                || compression != 0)
            {
                return false;
            }
            const SizeType height =
                static_cast<SizeType>(storedHeight) / 2;
            if (static_cast<SizeType>(width) != entry.Width
                || height != entry.Height)
            {
                return false;
            }
            if (bitCount != 1 && bitCount != 4 && bitCount != 8
                && bitCount != 24 && bitCount != 32)
            {
                return false;
            }
            SizeType paletteCount = 0;
            if (bitCount <= 8)
            {
                const UInt32 used = ReadUInt32(data + 32);
                paletteCount = used != 0 ? used : (static_cast<SizeType>(1) << bitCount);
                if (paletteCount > (static_cast<SizeType>(1) << bitCount))
                {
                    return false;
                }
            }
            const SizeType xorStride = ((static_cast<SizeType>(width) * bitCount
                                         + 31)
                                        / 32)
                                       * 4;
            const SizeType andStride = ((static_cast<SizeType>(width) + 31) / 32)
                                       * 4;
            const UInt64 pixelsStart =
                static_cast<UInt64>(headerSize) + paletteCount * 4;
            const UInt64 needed = pixelsStart
                                  + static_cast<UInt64>(xorStride) * height
                                  + static_cast<UInt64>(andStride) * height;
            if (needed != size)
            {
                return false;
            }

            IcoImage decoded;
            decoded.Width = entry.Width;
            decoded.Height = entry.Height;
            decoded.Rgba.assign(static_cast<SizeType>(width) * height * 4, 0);
            bool anyAlpha = false;
            for (SizeType row = 0; row < height; ++row)
            {
                const SizeType y = height - 1 - row;
                const UInt8* pixels =
                    data + pixelsStart + row * xorStride;
                const SizeType andOffset = static_cast<SizeType>(pixelsStart)
                                           + xorStride * height
                                           + row * andStride;
                const UInt8* mask = data + andOffset;
                for (SizeType x = 0; x < static_cast<SizeType>(width); ++x)
                {
                    UInt8 red = 0;
                    UInt8 green = 0;
                    UInt8 blue = 0;
                    UInt8 alpha = 255;
                    if (bitCount == 32)
                    {
                        const SizeType offset = x * 4;
                        blue = pixels[offset];
                        green = pixels[offset + 1];
                        red = pixels[offset + 2];
                        alpha = pixels[offset + 3];
                        anyAlpha = anyAlpha || alpha != 0;
                    }
                    else if (bitCount == 24)
                    {
                        const SizeType offset = x * 3;
                        blue = pixels[offset];
                        green = pixels[offset + 1];
                        red = pixels[offset + 2];
                    }
                    else
                    {
                        SizeType paletteIndex = 0;
                        if (bitCount == 8)
                        {
                            paletteIndex = pixels[x];
                        }
                        else if (bitCount == 4)
                        {
                            const UInt8 packed = pixels[x / 2];
                            paletteIndex = (x % 2) == 0
                                               ? static_cast<SizeType>(packed >> 4)
                                               : static_cast<SizeType>(
                                                     packed & 0x0Fu);
                        }
                        else
                        {
                            paletteIndex =
                                (pixels[x / 8] >> (7 - (x % 8))) & 1u;
                        }
                        if (paletteIndex < paletteCount)
                        {
                            const UInt8* color =
                                data + headerSize + paletteIndex * 4;
                            blue = color[0];
                            green = color[1];
                            red = color[2];
                        }
                    }
                    const bool transparent =
                        ((mask[x / 8] >> (7 - (x % 8))) & 1u) != 0;
                    if (bitCount != 32 && transparent)
                    {
                        alpha = 0;
                    }
                    const SizeType target = (y * width + x) * 4;
                    decoded.Rgba[target] = red;
                    decoded.Rgba[target + 1] = green;
                    decoded.Rgba[target + 2] = blue;
                    decoded.Rgba[target + 3] = alpha;
                }
            }
            if (bitCount == 32 && !anyAlpha)
            {
                for (SizeType row = 0; row < height; ++row)
                {
                    const SizeType y = height - 1 - row;
                    const UInt8* mask =
                        data + static_cast<SizeType>(pixelsStart)
                        + xorStride * height + row * andStride;
                    for (SizeType x = 0; x < static_cast<SizeType>(width); ++x)
                    {
                        const bool transparent =
                            ((mask[x / 8] >> (7 - (x % 8))) & 1u) != 0;
                        decoded.Rgba[(y * width + x) * 4 + 3] =
                            transparent ? 0 : 255;
                    }
                }
            }
            image = std::move(decoded);
            return true;
        }

        /// <summary>PNG 签名检查。</summary>
        [[nodiscard]] static bool IsPngSignature(const UInt8* data) noexcept
        {
            const UInt8 signature[8] = {0x89, 0x50, 0x4E, 0x47,
                                        0x0D, 0x0A, 0x1A, 0x0A};
            for (SizeType index = 0; index < 8; ++index)
            {
                if (data[index] != signature[index])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>读小端 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>(data[0]
                                       | (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>读小端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0])
                   | (static_cast<UInt32>(data[1]) << 8)
                   | (static_cast<UInt32>(data[2]) << 16)
                   | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>读小端有符号 32 位。</summary>
        [[nodiscard]] static Int32 ReadInt32(const UInt8* data) noexcept
        {
            return static_cast<Int32>(ReadUInt32(data));
        }

        /// <summary>追加小端 16 位。</summary>
        static void AppendUInt16(std::vector<UInt8>& output, UInt16 value)
        {
            output.push_back(static_cast<UInt8>(value & 0xFF));
            output.push_back(static_cast<UInt8>(value >> 8));
        }

        /// <summary>追加小端 32 位。</summary>
        static void AppendUInt32(std::vector<UInt8>& output, UInt32 value)
        {
            output.push_back(static_cast<UInt8>(value & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            output.push_back(static_cast<UInt8>(value >> 24));
        }

        /// <summary>写小端 16 位。</summary>
        static void WriteUInt16(std::vector<UInt8>& output, SizeType offset,
                                UInt16 value)
        {
            output[offset] = static_cast<UInt8>(value & 0xFF);
            output[offset + 1] = static_cast<UInt8>(value >> 8);
        }

        /// <summary>写小端 32 位。</summary>
        static void WriteUInt32(std::vector<UInt8>& output, SizeType offset,
                                UInt32 value)
        {
            output[offset] = static_cast<UInt8>(value & 0xFF);
            output[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            output[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            output[offset + 3] = static_cast<UInt8>(value >> 24);
        }
    };
}  // namespace ASL::Imaging
