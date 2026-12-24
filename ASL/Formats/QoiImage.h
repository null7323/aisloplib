#pragma once

// ============================================================================
//  ASL/Formats/QoiImage.h
//  QOI（Quite OK Image）无损图像编解码（RGB/RGBA）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法图像返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>QOI 图像头。</summary>
    struct QoiHeader
    {
        /// <summary>图像宽度（像素）。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度（像素）。</summary>
        UInt32 Height = 0;
        /// <summary>每像素通道数（3 或 4）。</summary>
        UInt8 Channels = 4;
        /// <summary>色彩空间（0=sRGB，1=线性）。</summary>
        UInt8 Colorspace = 0;
    };

    /// <summary>QOI 解码后的 RGBA 图像。</summary>
    struct QoiImage
    {
        /// <summary>图像头。</summary>
        QoiHeader Header;
        /// <summary>按行排列的 RGBA 像素（Width * Height * 4 字节）。</summary>
        String Pixels;
    };

    /// <summary>QOI 编解码器。</summary>
    class QoiCodec final
    {
    public:
        /// <summary>解析 QOI 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, QoiImage& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 22 || !input.StartsWith(StringView("qoif")))
            {
                return Fail(error, "invalid QOI magic");
            }
            QoiHeader header;
            header.Width = ReadBE32(input, 4);
            header.Height = ReadBE32(input, 8);
            header.Channels = static_cast<UInt8>(input[12]);
            header.Colorspace = static_cast<UInt8>(input[13]);
            if (header.Width == 0 || header.Height == 0 ||
                header.Channels < 3 || header.Channels > 4 || header.Colorspace > 1)
            {
                return Fail(error, "invalid QOI header");
            }
            const UInt64 pixelCount = static_cast<UInt64>(header.Width) * header.Height;
            if (pixelCount > (0xFFFFFFFFULL / 4))
            {
                return Fail(error, "image too large");
            }
            Pixel pixel{0, 0, 0, 255};
            Pixel index[64] = {};
            String pixels;
            pixels.Reserve(static_cast<SizeType>(pixelCount * 4));
            SizeType pos = 14;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                if (input.SubView(pos).StartsWith(StringView(
                        "\x00\x00\x00\x00\x00\x00\x01", 7)))
                {
                    if (pixels.Length() != pixelCount * 4)
                    {
                        return Fail(error, "pixel count mismatch");
                    }
                    if (pos + 7 != input.Length())
                    {
                        return Fail(error, "trailing bytes");
                    }
                    QoiImage image;
                    image.Header = header;
                    image.Pixels = std::move(pixels);
                    output = std::move(image);
                    return true;
                }
                const UInt8 tag = static_cast<UInt8>(input[pos++]);
                if (tag == 0xFE)
                {
                    if (pos + 3 > input.Length()) { return Fail(error, "truncated RGB"); }
                    pixel.R = static_cast<UInt8>(input[pos]);
                    pixel.G = static_cast<UInt8>(input[pos + 1]);
                    pixel.B = static_cast<UInt8>(input[pos + 2]);
                    pos += 3;
                    Append(pixel, pixels);
                }
                else if (tag == 0xFF)
                {
                    if (pos + 4 > input.Length()) { return Fail(error, "truncated RGBA"); }
                    pixel.R = static_cast<UInt8>(input[pos]);
                    pixel.G = static_cast<UInt8>(input[pos + 1]);
                    pixel.B = static_cast<UInt8>(input[pos + 2]);
                    pixel.A = static_cast<UInt8>(input[pos + 3]);
                    pos += 4;
                    Append(pixel, pixels);
                }
                else if ((tag & 0xC0u) == 0x00u)
                {
                    pixel = index[tag & 0x3Fu];
                    Append(pixel, pixels);
                }
                else if ((tag & 0xC0u) == 0x40u)
                {
                    pixel.R += static_cast<UInt8>(((tag >> 4) & 0x03u) - 2);
                    pixel.G += static_cast<UInt8>(((tag >> 2) & 0x03u) - 2);
                    pixel.B += static_cast<UInt8>((tag & 0x03u) - 2);
                    Append(pixel, pixels);
                }
                else if ((tag & 0xC0u) == 0x80u)
                {
                    if (pos >= input.Length()) { return Fail(error, "truncated LUMA"); }
                    const UInt8 luma = static_cast<UInt8>(input[pos++]);
                    const Int32 dg = static_cast<Int32>(luma >> 4) - 8;
                    const Int32 drdg = static_cast<Int32>((luma >> 2) & 0x03u) - 2;
                    const Int32 dbdg = static_cast<Int32>(luma & 0x03u) - 2;
                    pixel.R += static_cast<UInt8>(dg + drdg);
                    pixel.G += static_cast<UInt8>(dg);
                    pixel.B += static_cast<UInt8>(dg + dbdg);
                    Append(pixel, pixels);
                }
                else
                {
                    const UInt8 run = static_cast<UInt8>(tag & 0x3Fu) + 1;
                    if (pixels.Length() + static_cast<SizeType>(run) * 4 > pixelCount * 4)
                    {
                        return Fail(error, "run overflow");
                    }
                    for (UInt8 i = 0; i < run; ++i) { Append(pixel, pixels); }
                }
                index[Hash(pixel)] = pixel;
            }
            return Fail(error, "missing end marker");
        }

        /// <summary>写出 QOI 字节序列；非法图像返回空串。</summary>
        [[nodiscard]] static String Write(const QoiImage& image)
        {
            const QoiHeader& header = image.Header;
            if (header.Width == 0 || header.Height == 0 ||
                header.Channels < 3 || header.Channels > 4 || header.Colorspace > 1)
            {
                return String();
            }
            const SizeType pixelCount = static_cast<SizeType>(header.Width) * header.Height;
            if (image.Pixels.Length() != pixelCount * 4) { return String(); }
            String output;
            output.Append(String("qoif"));
            AppendBE32(header.Width, output);
            AppendBE32(header.Height, output);
            output.PushBack(static_cast<char>(header.Channels));
            output.PushBack(static_cast<char>(header.Colorspace));
            Pixel previous{0, 0, 0, 255};
            Pixel index[64] = {};
            UInt8 run = 0;
            for (SizeType i = 0; i < pixelCount; ++i)
            {
                const SizeType offset = i * 4;
                Pixel pixel{
                    static_cast<UInt8>(image.Pixels[offset]),
                    static_cast<UInt8>(image.Pixels[offset + 1]),
                    static_cast<UInt8>(image.Pixels[offset + 2]),
                    static_cast<UInt8>(image.Pixels[offset + 3])
                };
                if (pixel == previous)
                {
                    ++run;
                    if (run == 62)
                    {
                        output.PushBack(static_cast<char>(0xC0u | (run - 1)));
                        run = 0;
                        previous = pixel;
                    }
                    continue;
                }
                if (run > 0)
                {
                    output.PushBack(static_cast<char>(0xC0u | (run - 1)));
                    run = 0;
                }
                const SizeType idx = Hash(pixel);
                if (index[idx] == pixel)
                {
                    output.PushBack(static_cast<char>(idx));
                }
                else
                {
                    index[idx] = pixel;
                    const Int32 dr = static_cast<Int32>(pixel.R) - previous.R;
                    const Int32 dg = static_cast<Int32>(pixel.G) - previous.G;
                    const Int32 db = static_cast<Int32>(pixel.B) - previous.B;
                    const Int32 da = static_cast<Int32>(pixel.A) - previous.A;
                    if (da == 0 && dr >= -2 && dr <= 1 && dg >= -2 && dg <= 1 &&
                        db >= -2 && db <= 1)
                    {
                        const UInt8 tag = static_cast<UInt8>(0x40u |
                            ((dr + 2) << 4) | ((dg + 2) << 2) | (db + 2));
                        output.PushBack(static_cast<char>(tag));
                    }
                    else
                    {
                        const Int32 vg = dr - dg;
                        const Int32 ub = db - dg;
                        if (da == 0 && dg >= -8 && dg <= 7 && vg >= -8 && vg <= 7 &&
                            ub >= -8 && ub <= 7)
                        {
                            output.PushBack(static_cast<char>(0x80u | (dg + 8)));
                            output.PushBack(static_cast<char>(((vg + 8) << 4) | (ub + 8)));
                        }
                        else if (da == 0)
                        {
                            output.PushBack(static_cast<char>(0xFE));
                            output.PushBack(static_cast<char>(pixel.R));
                            output.PushBack(static_cast<char>(pixel.G));
                            output.PushBack(static_cast<char>(pixel.B));
                        }
                        else
                        {
                            output.PushBack(static_cast<char>(0xFF));
                            output.PushBack(static_cast<char>(pixel.R));
                            output.PushBack(static_cast<char>(pixel.G));
                            output.PushBack(static_cast<char>(pixel.B));
                            output.PushBack(static_cast<char>(pixel.A));
                        }
                    }
                }
                previous = pixel;
            }
            if (run > 0) { output.PushBack(static_cast<char>(0xC0u | (run - 1))); }
            output.Append(String("\x00\x00\x00\x00\x00\x00\x01", 7));
            return output;
        }

    private:
        struct Pixel
        {
            UInt8 R;
            UInt8 G;
            UInt8 B;
            UInt8 A;
            [[nodiscard]] bool operator==(const Pixel& other) const
            {
                return R == other.R && G == other.G && B == other.B && A == other.A;
            }
        };

        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static SizeType Hash(const Pixel& p)
        {
            return (static_cast<SizeType>(p.R) * 3 + p.G * 5 + p.B * 7 + p.A * 11) % 64;
        }

        static void Append(const Pixel& p, String& output)
        {
            output.PushBack(static_cast<char>(p.R));
            output.PushBack(static_cast<char>(p.G));
            output.PushBack(static_cast<char>(p.B));
            output.PushBack(static_cast<char>(p.A));
        }

        [[nodiscard]] static UInt32 ReadBE32(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
        }

        static void AppendBE32(UInt32 value, String& output)
        {
            for (SizeType shift = 24; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }
    };
}  // namespace ASL::Formats
