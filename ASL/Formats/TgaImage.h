#pragma once

// ============================================================================
//  ASL/Formats/TgaImage.h
//  Truevision TGA（TARGA）图像读写，含 PackBits 风格 RLE 编解码
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法图像返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>TGA 图像头（18 字节）。</summary>
    struct TgaHeader
    {
        /// <summary>图像标识字段长度。</summary>
        UInt8 IdLength = 0;
        /// <summary>颜色表类型（0=无，1=有）。</summary>
        UInt8 ColorMapType = 0;
        /// <summary>图像类型（1/2 未压缩，9/10 RLE）。</summary>
        UInt8 ImageType = 2;
        /// <summary>颜色表首项索引。</summary>
        UInt16 ColorMapFirst = 0;
        /// <summary>颜色表项数。</summary>
        UInt16 ColorMapLength = 0;
        /// <summary>颜色表每位数（8/15/16/24/32）。</summary>
        UInt8 ColorMapDepth = 0;
        /// <summary>左下角 X 坐标。</summary>
        UInt16 XOrigin = 0;
        /// <summary>左下角 Y 坐标。</summary>
        UInt16 YOrigin = 0;
        /// <summary>图像宽度。</summary>
        UInt16 Width = 0;
        /// <summary>图像高度。</summary>
        UInt16 Height = 0;
        /// <summary>每像素位数（8/16/24/32）。</summary>
        UInt8 PixelDepth = 24;
        /// <summary>图像描述符（高 4 位属性位，bit5 垂直翻转）。</summary>
        UInt8 Descriptor = 0;
    };

    /// <summary>TGA 图像文档。</summary>
    struct TgaDocument
    {
        /// <summary>图像头。</summary>
        TgaHeader Header;
        /// <summary>图像标识文本。</summary>
        String ImageId;
        /// <summary>颜色表原始字节。</summary>
        String ColorMap;
        /// <summary>解码后的像素原始字节。</summary>
        String Pixels;
    };

    /// <summary>TGA 图像编解码器。</summary>
    class TgaImage final
    {
    public:
        /// <summary>解析 TGA 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, TgaDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 18) { return Fail(error, "truncated TGA header"); }
            TgaHeader header;
            header.IdLength = static_cast<UInt8>(input[0]);
            header.ColorMapType = static_cast<UInt8>(input[1]);
            header.ImageType = static_cast<UInt8>(input[2]);
            header.ColorMapFirst = ReadLE16(input, 3);
            header.ColorMapLength = ReadLE16(input, 5);
            header.ColorMapDepth = static_cast<UInt8>(input[7]);
            header.XOrigin = ReadLE16(input, 8);
            header.YOrigin = ReadLE16(input, 10);
            header.Width = ReadLE16(input, 12);
            header.Height = ReadLE16(input, 14);
            header.PixelDepth = static_cast<UInt8>(input[16]);
            header.Descriptor = static_cast<UInt8>(input[17]);
            if (header.IdLength > 255 || header.ColorMapType > 1 ||
                (header.ImageType != 1 && header.ImageType != 2 &&
                 header.ImageType != 9 && header.ImageType != 10))
            {
                return Fail(error, "unsupported TGA type");
            }
            if (header.Width == 0 || header.Height == 0 ||
                (header.PixelDepth != 8 && header.PixelDepth != 16 &&
                 header.PixelDepth != 24 && header.PixelDepth != 32))
            {
                return Fail(error, "invalid TGA dimensions");
            }
            if (header.ColorMapType == 1 &&
                (header.ColorMapLength == 0 || header.ColorMapDepth == 0))
            {
                return Fail(error, "invalid color map");
            }
            SizeType pos = 18;
            if (pos + header.IdLength > input.Length())
            {
                return Fail(error, "truncated image id");
            }
            const String imageId(StringView(input.Data() + pos, header.IdLength));
            pos += header.IdLength;
            const SizeType colorMapBytes =
                static_cast<SizeType>(header.ColorMapLength) *
                ((header.ColorMapDepth + 7) / 8);
            if (pos + colorMapBytes > input.Length())
            {
                return Fail(error, "truncated color map");
            }
            const String colorMap(StringView(input.Data() + pos, colorMapBytes));
            pos += colorMapBytes;
            const SizeType pixelBytes = header.PixelDepth / 8;
            const SizeType expected =
                static_cast<SizeType>(header.Width) * header.Height * pixelBytes;
            StringView body(input.Data() + pos, input.Length() - pos);
            String pixels;
            if (header.ImageType == 9 || header.ImageType == 10)
            {
                SizeType offset = 0;
                while (pixels.Length() < expected)
                {
                    if (offset >= body.Length())
                    {
                        return Fail(error, "truncated RLE data");
                    }
                    const UInt8 packet = static_cast<UInt8>(body[offset++]);
                    const SizeType count = static_cast<SizeType>(packet & 0x7Fu) + 1;
                    if ((packet & 0x80u) != 0)
                    {
                        if (offset + pixelBytes > body.Length())
                        {
                            return Fail(error, "truncated RLE pixel");
                        }
                        if (pixels.Length() + count * pixelBytes > expected)
                        {
                            return Fail(error, "RLE overflow");
                        }
                        const StringView value(body.Data() + offset, pixelBytes);
                        offset += pixelBytes;
                        for (SizeType i = 0; i < count; ++i)
                        {
                            pixels.Append(String(value));
                        }
                    }
                    else
                    {
                        const SizeType need = count * pixelBytes;
                        if (offset + need > body.Length())
                        {
                            return Fail(error, "truncated RLE literal");
                        }
                        if (pixels.Length() + need > expected)
                        {
                            return Fail(error, "RLE overflow");
                        }
                        pixels.Append(String(body.SubView(offset, need)));
                        offset += need;
                    }
                }
                if (offset != body.Length()) { return Fail(error, "trailing bytes"); }
            }
            else
            {
                if (body.Length() != expected)
                {
                    return Fail(error, "pixel data length mismatch");
                }
                pixels = String(body);
            }
            TgaDocument document;
            document.Header = header;
            document.ImageId = imageId;
            document.ColorMap = colorMap;
            document.Pixels = std::move(pixels);
            output = std::move(document);
            return true;
        }

        /// <summary>写出 TGA 字节序列；非法图像返回空串。</summary>
        [[nodiscard]] static String Write(const TgaDocument& document)
        {
            const TgaHeader& header = document.Header;
            if (header.Width == 0 || header.Height == 0 ||
                (header.ImageType != 1 && header.ImageType != 2 &&
                 header.ImageType != 9 && header.ImageType != 10) ||
                header.ColorMapType > 1 ||
                (header.PixelDepth != 8 && header.PixelDepth != 16 &&
                 header.PixelDepth != 24 && header.PixelDepth != 32))
            {
                return String();
            }
            const SizeType pixelBytes = header.PixelDepth / 8;
            if (document.ImageId.Length() > 255 ||
                document.Pixels.Length() !=
                    static_cast<SizeType>(header.Width) * header.Height * pixelBytes ||
                document.ColorMap.Length() !=
                    static_cast<SizeType>(header.ColorMapLength) *
                    ((header.ColorMapDepth + 7) / 8))
            {
                return String();
            }
            String output;
            output.PushBack(static_cast<char>(document.ImageId.Length()));
            output.PushBack(static_cast<char>(header.ColorMapType));
            output.PushBack(static_cast<char>(header.ImageType));
            AppendLE16(output, header.ColorMapFirst);
            AppendLE16(output, header.ColorMapLength);
            output.PushBack(static_cast<char>(header.ColorMapDepth));
            AppendLE16(output, header.XOrigin);
            AppendLE16(output, header.YOrigin);
            AppendLE16(output, header.Width);
            AppendLE16(output, header.Height);
            output.PushBack(static_cast<char>(header.PixelDepth));
            output.PushBack(static_cast<char>(header.Descriptor));
            output.Append(document.ImageId);
            output.Append(document.ColorMap);
            if (header.ImageType == 1 || header.ImageType == 2)
            {
                output.Append(document.Pixels);
            }
            else
            {
                const SizeType count = document.Pixels.Length() / pixelBytes;
                SizeType i = 0;
                while (i < count)
                {
                    SizeType run = 1;
                    while (i + run < count && run < 128 &&
                           SamePixel(document.Pixels, (i + run) * pixelBytes,
                                     i * pixelBytes, pixelBytes))
                    {
                        ++run;
                    }
                    if (run >= 2)
                    {
                        output.PushBack(static_cast<char>(0x80u | (run - 1)));
                        output.Append(StringView(document.Pixels.Data() + i * pixelBytes,
                                                 pixelBytes));
                        i += run;
                        continue;
                    }
                    const SizeType start = i;
                    ++i;
                    while (i < count && i - start < 128)
                    {
                        SizeType nextRun = 1;
                        while (i + nextRun < count && nextRun < 2 &&
                               SamePixel(document.Pixels, (i + nextRun) * pixelBytes,
                                         i * pixelBytes, pixelBytes))
                        {
                            ++nextRun;
                        }
                        if (nextRun >= 2) { break; }
                        ++i;
                    }
                    output.PushBack(static_cast<char>(i - start - 1));
                    output.Append(StringView(document.Pixels.Data() + start * pixelBytes,
                                             (i - start) * pixelBytes));
                }
            }
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt16 ReadLE16(StringView input, SizeType offset)
        {
            return static_cast<UInt16>(
                static_cast<unsigned char>(input[offset]) |
                (static_cast<UInt16>(static_cast<unsigned char>(input[offset + 1])) << 8));
        }

        static void AppendLE16(String& output, UInt16 value)
        {
            output.PushBack(static_cast<char>(value & 0xFFu));
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
        }

        [[nodiscard]] static bool SamePixel(StringView data, SizeType a, SizeType b,
                                            SizeType width)
        {
            for (SizeType i = 0; i < width; ++i)
            {
                if (data[a + i] != data[b + i]) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Formats
