// ============================================================================
//  第 361 批：Radiance HDR / DDS / EBML（3 文件 / 10 能力）
//  oracle：HDR 用 8x1 手工 RLE 扫描线（RGBE 128/64/32/130）；DDS 用
//  128 字节头 + BGRA 手工像素；EBML 用 Matroska 风格 Segment/Info/Tracks。
// ============================================================================
#include "../ASL/Imaging/Hdr.h"
#include "../ASL/Formats/Dds.h"
#include "../ASL/Formats/Ebml.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

static void TestRound361()
{
    using ASL::SizeType;
    using ASL::Imaging::HdrCodec;
    using ASL::Imaging::HdrImage;
    using ASL::Formats::DdsCodec;
    using ASL::Formats::DdsImage;
    using ASL::Formats::EbmlCodec;
    using ASL::Formats::EbmlElement;

    CHECK_SECTION("本体361 / HDR 手工 RLE 扫描线");
    {
        const std::string header =
            "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 1 +X 8\n";
        std::vector<UInt8> file(header.begin(), header.end());
        const std::vector<UInt8> scanline = {
            0x02, 0x02, 0x00, 0x08,
            0x88, 0x80, 0x88, 0x40, 0x88, 0x20, 0x88, 0x82};
        file.insert(file.end(), scanline.begin(), scanline.end());

        HdrImage image;
        CHECK(HdrCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Width == 8 && image.Height == 1);
        CHECK(image.Rgb.size() == 24);
        for (SizeType index = 0; index < 8; ++index)
        {
            CHECK(std::fabs(image.Rgb[index * 3] - 2.0f) < 1e-5f);
            CHECK(std::fabs(image.Rgb[index * 3 + 1] - 1.0f) < 1e-5f);
            CHECK(std::fabs(image.Rgb[index * 3 + 2] - 0.5f) < 1e-5f);
        }

        std::vector<UInt8> encoded;
        CHECK(HdrCodec::Encode(image, encoded));
        CHECK(encoded == file);
    }

    CHECK_SECTION("本体361 / HDR 字面量与旧式原样");
    {
        HdrImage gradient;
        gradient.Width = 8;
        gradient.Height = 1;
        gradient.Rgb.resize(24);
        for (SizeType index = 0; index < 8; ++index)
        {
            gradient.Rgb[index * 3] = 0.1f * static_cast<float>(index);
            gradient.Rgb[index * 3 + 1] = 0.5f;
            gradient.Rgb[index * 3 + 2] = 0.25f;
        }
        std::vector<UInt8> encoded;
        CHECK(HdrCodec::Encode(gradient, encoded));
        HdrImage decoded;
        CHECK(HdrCodec::Decode(encoded.data(), encoded.size(), decoded));
        CHECK(decoded.Width == 8 && decoded.Height == 1);
        for (SizeType index = 0; index < 8; ++index)
        {
            CHECK(std::fabs(decoded.Rgb[index * 3]
                            - gradient.Rgb[index * 3]) < 0.02f);
            CHECK(std::fabs(decoded.Rgb[index * 3 + 1] - 0.5f) < 0.02f);
            CHECK(std::fabs(decoded.Rgb[index * 3 + 2] - 0.25f) < 0.02f);
        }

        const std::string header =
            "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 1 +X 2\n";
        std::vector<UInt8> raw(header.begin(), header.end());
        const std::vector<UInt8> pixels = {
            0x80, 0x40, 0x20, 0x82, 0x80, 0x40, 0x20, 0x82};
        raw.insert(raw.end(), pixels.begin(), pixels.end());
        CHECK(HdrCodec::Decode(raw.data(), raw.size(), decoded));
        CHECK(decoded.Width == 2 && decoded.Height == 1);
        CHECK(std::fabs(decoded.Rgb[0] - 2.0f) < 1e-5f);
        CHECK(std::fabs(decoded.Rgb[1] - 1.0f) < 1e-5f);
        CHECK(std::fabs(decoded.Rgb[2] - 0.5f) < 1e-5f);

        HdrImage tiny;
        tiny.Width = 2;
        tiny.Height = 1;
        tiny.Rgb = {2.0f, 1.0f, 0.5f, 2.0f, 1.0f, 0.5f};
        CHECK(HdrCodec::Encode(tiny, encoded));
        CHECK(encoded == raw);
    }

    CHECK_SECTION("本体361 / HDR 非法输入");
    {
        HdrImage image;
        CHECK(!HdrCodec::Decode(nullptr, 64, image));
        const std::string base =
            "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 1 +X 8\n";
        std::vector<UInt8> good(base.begin(), base.end());
        const std::vector<UInt8> scanline = {
            0x02, 0x02, 0x00, 0x08,
            0x88, 0x80, 0x88, 0x40, 0x88, 0x20, 0x88, 0x82};
        good.insert(good.end(), scanline.begin(), scanline.end());
        CHECK(HdrCodec::Decode(good.data(), good.size(), image));

        std::vector<UInt8> bad = good;
        bad[1] = 'X';
        CHECK(!HdrCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[40] = 'X';
        CHECK(!HdrCodec::Decode(bad.data(), bad.size(), image));
        const std::string xyze =
            "#?RADIANCE\nFORMAT=32-bit_rle_xyze\n\n-Y 1 +X 8\n";
        std::vector<UInt8> badFormat(xyze.begin(), xyze.end());
        badFormat.insert(badFormat.end(), scanline.begin(), scanline.end());
        CHECK(!HdrCodec::Decode(badFormat.data(), badFormat.size(), image));
        const std::string noBlank =
            "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n-Y 1 +X 8\n";
        std::vector<UInt8> badHeader(noBlank.begin(), noBlank.end());
        badHeader.insert(badHeader.end(), scanline.begin(), scanline.end());
        CHECK(!HdrCodec::Decode(badHeader.data(), badHeader.size(), image));
        const std::string badResolution =
            "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n+Y 1 +X 8\n";
        std::vector<UInt8> badRes(badResolution.begin(), badResolution.end());
        badRes.insert(badRes.end(), scanline.begin(), scanline.end());
        CHECK(!HdrCodec::Decode(badRes.data(), badRes.size(), image));

        bad = good;
        bad[base.size() + 1] = 3;
        CHECK(!HdrCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[base.size() + 3] = 7;
        CHECK(!HdrCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[base.size() + 4] = 0x7F;
        CHECK(!HdrCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad.pop_back();
        CHECK(!HdrCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad.push_back(0);
        CHECK(!HdrCodec::Decode(bad.data(), bad.size(), image));

        std::vector<UInt8> encoded;
        HdrImage invalid;
        CHECK(!HdrCodec::Encode(invalid, encoded));
        invalid.Width = 1;
        invalid.Height = 1;
        invalid.Rgb = {0, 0};
        CHECK(!HdrCodec::Encode(invalid, encoded));
        invalid.Rgb = {0, 0, std::numeric_limits<float>::quiet_NaN()};
        CHECK(!HdrCodec::Encode(invalid, encoded));
    }

    CHECK_SECTION("本体361 / DDS 32 位 BGRA 手工纹素");
    {
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            out[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            out[offset + 3] = static_cast<UInt8>(value >> 24);
        };
        std::vector<UInt8> file(128, 0);
        file[0] = 'D';
        file[1] = 'D';
        file[2] = 'S';
        file[3] = ' ';
        writeUInt32(file, 4, 124);
        writeUInt32(file, 8, 0x100Fu);
        writeUInt32(file, 12, 2);
        writeUInt32(file, 16, 2);
        writeUInt32(file, 20, 8);
        writeUInt32(file, 76, 32);
        writeUInt32(file, 80, 0x41u);
        writeUInt32(file, 84, 0);
        writeUInt32(file, 88, 32);
        writeUInt32(file, 92, 0x00FF0000u);
        writeUInt32(file, 96, 0x0000FF00u);
        writeUInt32(file, 100, 0x000000FFu);
        writeUInt32(file, 104, 0xFF000000u);
        writeUInt32(file, 108, 0x1000u);
        const std::vector<UInt8> pixels = {
            0x00, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0x00, 0xFF,
            0xFF, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
        file.insert(file.end(), pixels.begin(), pixels.end());

        DdsImage image;
        CHECK(DdsCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Width == 2 && image.Height == 2);
        CHECK(image.Rgba == std::vector<UInt8>(
                                {255, 0, 0, 255, 0, 255, 0, 255,
                                 0, 0, 255, 255, 255, 255, 255, 255}));
        std::vector<UInt8> encoded;
        CHECK(DdsCodec::Encode(image, encoded));
        CHECK(encoded == file);
    }

    CHECK_SECTION("本体361 / DDS 16/24/8 位与 alpha");
    {
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            out[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            out[offset + 3] = static_cast<UInt8>(value >> 24);
        };
        const auto makeHeader = [&](UInt32 width, UInt32 height,
                                    UInt32 bitCount, UInt32 flags,
                                    UInt32 red, UInt32 green, UInt32 blue,
                                    UInt32 alpha)
        {
            std::vector<UInt8> file(128, 0);
            file[0] = 'D';
            file[1] = 'D';
            file[2] = 'S';
            file[3] = ' ';
            writeUInt32(file, 4, 124);
            writeUInt32(file, 8, 0x100Fu);
            writeUInt32(file, 12, height);
            writeUInt32(file, 16, width);
            writeUInt32(file, 76, 32);
            writeUInt32(file, 80, flags);
            writeUInt32(file, 88, bitCount);
            writeUInt32(file, 92, red);
            writeUInt32(file, 96, green);
            writeUInt32(file, 100, blue);
            writeUInt32(file, 104, alpha);
            return file;
        };

        std::vector<UInt8> file =
            makeHeader(1, 1, 16, 0x40u, 0xF800u, 0x07E0u, 0x001Fu, 0);
        file.push_back(0x00);
        file.push_back(0xF8);
        DdsImage image;
        CHECK(DdsCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>({255, 0, 0, 255}));

        file = makeHeader(1, 1, 24, 0x40u, 0x00FF0000u, 0x0000FF00u,
                          0x000000FFu, 0);
        file.push_back(0x00);
        file.push_back(0x00);
        file.push_back(0xFF);
        CHECK(DdsCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>({255, 0, 0, 255}));

        file = makeHeader(1, 1, 8, 0x40u, 0xFFu, 0xFFu, 0xFFu, 0);
        file.push_back(0x80);
        CHECK(DdsCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>({128, 128, 128, 255}));

        file = makeHeader(1, 1, 32, 0x41u, 0x00FF0000u, 0x0000FF00u,
                          0x000000FFu, 0xFF000000u);
        file.push_back(0x00);
        file.push_back(0x00);
        file.push_back(0xFF);
        file.push_back(0x80);
        CHECK(DdsCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>({255, 0, 0, 128}));
    }

    CHECK_SECTION("本体361 / DDS 非法输入");
    {
        DdsImage image;
        CHECK(!DdsCodec::Decode(nullptr, 128, image));
        std::vector<UInt8> file(128, 0);
        file[0] = 'D';
        file[1] = 'D';
        file[2] = 'S';
        file[3] = ' ';
        CHECK(!DdsCodec::Decode(file.data(), file.size(), image));
        file[4] = 124;
        file[12] = 1;
        file[16] = 1;
        file[76] = 32;
        file[80] = 0x40;
        file[88] = 32;
        file[92] = 0x00;
        file[93] = 0x00;
        file[94] = 0xFF;
        file[95] = 0x00;
        file.push_back(0);
        file.push_back(0);
        file.push_back(0);
        file.push_back(0xFF);
        CHECK(DdsCodec::Decode(file.data(), file.size(), image));

        std::vector<UInt8> bad = file;
        bad[0] = 'X';
        CHECK(!DdsCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad[4] = 123;
        CHECK(!DdsCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad[16] = 0;
        CHECK(!DdsCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad[84] = 'D';
        bad[85] = 'X';
        bad[86] = 'T';
        bad[87] = '1';
        CHECK(!DdsCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad[80] = 0;
        CHECK(!DdsCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad[88] = 12;
        CHECK(!DdsCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad[92] = 0;
        bad[93] = 0;
        bad[94] = 0;
        bad[95] = 0;
        CHECK(!DdsCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad.pop_back();
        CHECK(!DdsCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad[16] = 0xFF;
        bad[17] = 0xFF;
        bad[18] = 0xFF;
        bad[19] = 0xFF;
        CHECK(!DdsCodec::Decode(bad.data(), bad.size(), image));

        std::vector<UInt8> encoded;
        DdsImage invalid;
        CHECK(!DdsCodec::Encode(invalid, encoded));
        invalid.Width = 1;
        invalid.Height = 1;
        invalid.Rgba = {0, 0, 0};
        CHECK(!DdsCodec::Encode(invalid, encoded));
    }

    CHECK_SECTION("本体361 / EBML ID 与长度");
    {
        const std::vector<UInt8> idOne = {0xAE};
        SizeType position = 0;
        UInt32 id = 0;
        CHECK(EbmlCodec::ReadId(idOne.data(), idOne.size(), position, id));
        CHECK(id == 0xAE && position == 1);

        const std::vector<UInt8> idFour = {0x1A, 0x45, 0xDF, 0xA3};
        position = 0;
        CHECK(EbmlCodec::ReadId(idFour.data(), idFour.size(), position, id));
        CHECK(id == 0x1A45DFA3u && position == 4);
        position = 0;
        const std::vector<UInt8> idLong = {0x08};
        CHECK(!EbmlCodec::ReadId(idLong.data(), idLong.size(), position, id));
        const std::vector<UInt8> idZero = {0x00};
        position = 0;
        CHECK(!EbmlCodec::ReadId(idZero.data(), idZero.size(), position, id));
        position = 0;
        CHECK(!EbmlCodec::ReadId(idFour.data(), 1, position, id));

        UInt64 length = 0;
        bool unknown = false;
        const std::vector<UInt8> sizeOne = {0x81};
        position = 0;
        CHECK(EbmlCodec::ReadSize(sizeOne.data(), sizeOne.size(), position,
                                  length, unknown));
        CHECK(length == 1 && !unknown);
        const std::vector<UInt8> sizeTwo = {0x41, 0x48};
        position = 0;
        CHECK(EbmlCodec::ReadSize(sizeTwo.data(), sizeTwo.size(), position,
                                  length, unknown));
        CHECK(length == 200 && !unknown);
        const std::vector<UInt8> sizeUnknown = {0xFF};
        position = 0;
        CHECK(EbmlCodec::ReadSize(sizeUnknown.data(),
                                  sizeUnknown.size(), position, length,
                                  unknown));
        CHECK(unknown && length == 0x7F);
        const std::vector<UInt8> sizeUnknown2 = {0x7F, 0xFF};
        position = 0;
        CHECK(EbmlCodec::ReadSize(sizeUnknown2.data(), sizeUnknown2.size(),
                                  position, length, unknown));
        CHECK(unknown && length == 0x1FFF);
        const std::vector<UInt8> sizeEight = {
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        position = 0;
        CHECK(EbmlCodec::ReadSize(sizeEight.data(), sizeEight.size(),
                                  position, length, unknown));
        CHECK(length == 0 && !unknown);
        position = 0;
        CHECK(!EbmlCodec::ReadSize(sizeTwo.data(), 1, position, length,
                                   unknown));
        position = 0;
        const std::vector<UInt8> sizeZero = {0x00};
        CHECK(!EbmlCodec::ReadSize(sizeZero.data(), sizeZero.size(), position,
                                   length, unknown));
    }

    CHECK_SECTION("本体361 / EBML Matroska 风格元素树");
    {
        const std::vector<UInt8> file = {
            0x1A, 0x45, 0xDF, 0xA3, 0x84, 0x42, 0x86, 0x81, 0x01,
            0x18, 0x53, 0x80, 0x67, 0x9D,
            0x15, 0x49, 0xA9, 0x66, 0x8E,
            0x2A, 0xD7, 0xB1, 0x83, 0x0F, 0x42, 0x40,
            0x44, 0x89, 0x84, 0x00, 0x01, 0x02, 0x03,
            0x16, 0x54, 0xAE, 0x6B, 0x85,
            0xAE, 0x83, 0xD7, 0x81, 0x01};
        CHECK(file.size() == 43);
        const std::vector<UInt32> masters = {
            0x18538067u, 0x1549A966u, 0x1654AE6Bu, 0xAEu};
        std::vector<EbmlElement> elements;
        CHECK(EbmlCodec::Parse(file.data(), file.size(), masters, elements));
        CHECK(elements.size() == 2);
        CHECK(elements[0].Id == 0x1A45DFA3u);
        CHECK(elements[0].DataOffset == 5 && elements[0].DataSize == 4);
        CHECK(elements[1].Id == 0x18538067u);
        CHECK(elements[1].DataOffset == 14);
        CHECK(elements[1].DataSize == 29);
        CHECK(elements[1].Children.size() == 2);
        const EbmlElement& info = elements[1].Children[0];
        CHECK(info.Id == 0x1549A966u);
        CHECK(info.DataOffset == 19 && info.DataSize == 14);
        CHECK(info.Children.size() == 2);
        CHECK(info.Children[0].Id == 0x2AD7B1u);
        CHECK(info.Children[0].DataOffset == 23);
        CHECK(file[info.Children[0].DataOffset] == 0x0F);
        CHECK(file[info.Children[0].DataOffset + 2] == 0x40);
        CHECK(info.Children[1].Id == 0x4489u);
        CHECK(info.Children[1].DataSize == 4);
        const EbmlElement& tracks = elements[1].Children[1];
        CHECK(tracks.Id == 0x1654AE6Bu);
        CHECK(tracks.Children.size() == 1);
        const EbmlElement& entry = tracks.Children[0];
        CHECK(entry.Id == 0xAEu);
        CHECK(entry.DataOffset == 40 && entry.DataSize == 3);
        CHECK(entry.Children.size() == 1);
        CHECK(entry.Children[0].Id == 0xD7u);
        CHECK(file[entry.Children[0].DataOffset] == 1);

        const std::vector<UInt8> unknownSegment = {
            0x18, 0x53, 0x80, 0x67, 0xFF,
            0x15, 0x49, 0xA9, 0x66, 0x87,
            0x2A, 0xD7, 0xB1, 0x83, 0x0F, 0x42, 0x40};
        CHECK(EbmlCodec::Parse(unknownSegment.data(), unknownSegment.size(),
                               masters, elements));
        CHECK(elements.size() == 1);
        CHECK(elements[0].UnknownSize);
        CHECK(elements[0].DataSize == 12);
        CHECK(elements[0].Children.size() == 1);
        CHECK(elements[0].Children[0].Id == 0x1549A966u);
    }

    CHECK_SECTION("本体361 / EBML 非法输入与深度");
    {
        const std::vector<UInt32> masters = {0xAEu};
        std::vector<EbmlElement> elements;
        std::vector<UInt8> empty;
        CHECK(!EbmlCodec::Parse(empty.data(), 0, masters, elements));
        const std::vector<UInt8> badId = {0x08, 0x80};
        CHECK(!EbmlCodec::Parse(badId.data(), badId.size(), masters,
                                elements));
        const std::vector<UInt8> zeroId = {0x00, 0x80};
        CHECK(!EbmlCodec::Parse(zeroId.data(), zeroId.size(), masters,
                                elements));
        const std::vector<UInt8> shortSize = {0x81, 0x40};
        CHECK(!EbmlCodec::Parse(shortSize.data(), shortSize.size(), masters,
                                elements));
        const std::vector<UInt8> overrun = {0x81, 0x85, 1, 2};
        CHECK(!EbmlCodec::Parse(overrun.data(), overrun.size(), masters,
                                elements));
        const std::vector<UInt8> leafUnknown = {0x81, 0xFF};
        CHECK(!EbmlCodec::Parse(leafUnknown.data(), leafUnknown.size(),
                                masters, elements));
        const std::vector<UInt8> bigLeaf = {
            0x81, 0x41, 0x48,
            0x01};
        CHECK(!EbmlCodec::Parse(bigLeaf.data(), bigLeaf.size(), masters,
                                elements));

        const auto appendSize = [](std::vector<UInt8>& out, UInt64 value)
        {
            SizeType bytes = 1;
            while (bytes < 8
                   && value >= (1ull << (7 * bytes)))
            {
                ++bytes;
            }
            const SizeType firstBits = 8 - bytes;
            UInt8 first = static_cast<UInt8>(1u << firstBits);
            if (firstBits > 0)
            {
                first = static_cast<UInt8>(
                    first | ((value >> (7 * (bytes - 1)))
                             & ((1u << firstBits) - 1u)));
            }
            out.push_back(first);
            for (SizeType index = bytes - 1; index > 0; --index)
            {
                out.push_back(static_cast<UInt8>(
                    (value >> (7 * (index - 1))) & 0x7Fu));
            }
        };
        std::vector<UInt8> nested;
        for (SizeType depth = 0; depth < 32; ++depth)
        {
            std::vector<UInt8> wrapped = {0xAE};
            appendSize(wrapped, nested.size());
            wrapped.insert(wrapped.end(), nested.begin(), nested.end());
            nested = std::move(wrapped);
        }
        CHECK(EbmlCodec::Parse(nested.data(), nested.size(), masters,
                               elements));
        std::vector<UInt8> tooDeep = {0xAE};
        appendSize(tooDeep, nested.size());
        tooDeep.insert(tooDeep.end(), nested.begin(), nested.end());
        CHECK(!EbmlCodec::Parse(tooDeep.data(), tooDeep.size(), masters,
                                elements));
    }
}
