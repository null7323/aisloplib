// ============================================================================
//  第 362 批：Ogg / FLAC 元数据 / PFM（3 文件 / 11 能力）
//  oracle：Ogg 用 Python 独立算出的 CRC 0x1B74B419 与 33 字节手工页；
//  FLAC 用手工 STREAMINFO（44100Hz/2ch/16bit/441000 样本）+ 注释 + 图片；
//  PFM 用 2x2 小端、1x1 大端与灰度手写文件。
// ============================================================================
#include "../ASL/Formats/OggPage.h"
#include "../ASL/Formats/FlacMetadata.h"
#include "../ASL/Imaging/Pfm.h"

#include <bit>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

static void TestRound362()
{
    using ASL::SizeType;
    using ASL::Formats::OggCodec;
    using ASL::Formats::OggPage;
    using ASL::Formats::FlacCodec;
    using ASL::Formats::FlacMetadata;
    using ASL::Imaging::PfmCodec;
    using ASL::Imaging::PfmImage;

    CHECK_SECTION("本体362 / Ogg 手工页与 CRC");
    {
        const std::vector<UInt8> file = {
            0x4F, 0x67, 0x67, 0x53, 0x00, 0x02,
            0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11,
            0x78, 0x56, 0x34, 0x12,
            0x01, 0x00, 0x00, 0x00,
            0x19, 0xB4, 0x74, 0x1B,
            0x01, 0x05, 'h', 'e', 'l', 'l', 'o'};
        CHECK(file.size() == 33);
        OggPage page;
        SizeType position = 0;
        CHECK(OggCodec::Parse(file.data(), file.size(), position, page));
        CHECK(position == file.size());
        CHECK(page.HeaderType == 0x02);
        CHECK(page.GranulePosition == 0x1122334455667788ull);
        CHECK(page.Serial == 0x12345678u);
        CHECK(page.Sequence == 1);
        CHECK(page.Lacing == std::vector<UInt8>({5}));
        CHECK(page.Payload == std::vector<UInt8>({'h', 'e', 'l', 'l', 'o'}));

        std::vector<UInt8> written;
        CHECK(OggCodec::Write(page, written));
        CHECK(written == file);
    }

    CHECK_SECTION("本体362 / Ogg 多页、多段与空页");
    {
        OggPage first;
        first.HeaderType = OggCodec::FlagBeginOfStream;
        first.GranulePosition = 0;
        first.Serial = 7;
        first.Sequence = 0;
        first.Lacing = {255, 5};
        first.Payload.assign(260, 0x5A);
        std::vector<UInt8> firstBytes;
        CHECK(OggCodec::Write(first, firstBytes));

        OggPage second;
        second.HeaderType = OggCodec::FlagEndOfStream;
        second.GranulePosition = 12345;
        second.Serial = 7;
        second.Sequence = 1;
        std::vector<UInt8> secondBytes;
        CHECK(OggCodec::Write(second, secondBytes));
        CHECK(secondBytes.size() == 27);

        std::vector<UInt8> all = firstBytes;
        all.insert(all.end(), secondBytes.begin(), secondBytes.end());
        std::vector<OggPage> pages;
        CHECK(OggCodec::ParseAll(all.data(), all.size(), pages));
        CHECK(pages.size() == 2);
        CHECK(pages[0].Lacing.size() == 2);
        CHECK(pages[0].Payload.size() == 260);
        CHECK(pages[1].HeaderType == OggCodec::FlagEndOfStream);
        CHECK(pages[1].GranulePosition == 12345);

        const std::vector<UInt8> crcPage = {
            0x4F, 0x67, 0x67, 0x53, 0x00, 0x02,
            0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11,
            0x78, 0x56, 0x34, 0x12,
            0x01, 0x00, 0x00, 0x00,
            0x19, 0xB4, 0x74, 0x1B,
            0x01, 0x05, 'h', 'e', 'l', 'l', 'o'};
        std::vector<UInt8> crcZeroed = crcPage;
        crcZeroed[22] = 0;
        crcZeroed[23] = 0;
        crcZeroed[24] = 0;
        crcZeroed[25] = 0;
        CHECK(OggCodec::Crc32(crcZeroed.data(), crcZeroed.size())
              == 0x1B74B419u);
    }

    CHECK_SECTION("本体362 / Ogg 非法输入");
    {
        OggPage page;
        SizeType position = 0;
        const std::vector<UInt8> good = {
            0x4F, 0x67, 0x67, 0x53, 0x00, 0x02,
            0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11,
            0x78, 0x56, 0x34, 0x12,
            0x01, 0x00, 0x00, 0x00,
            0x19, 0xB4, 0x74, 0x1B,
            0x01, 0x05, 'h', 'e', 'l', 'l', 'o'};
        CHECK(!OggCodec::Parse(nullptr, 33, position, page));
        CHECK(!OggCodec::Parse(good.data(), 26, position, page));
        std::vector<UInt8> bad = good;
        bad[0] = 'X';
        CHECK(!OggCodec::Parse(bad.data(), bad.size(), position, page));
        bad = good;
        bad[4] = 1;
        CHECK(!OggCodec::Parse(bad.data(), bad.size(), position, page));
        bad = good;
        bad[5] = 0x08;
        CHECK(!OggCodec::Parse(bad.data(), bad.size(), position, page));
        bad = good;
        bad[22] ^= 0xFF;
        CHECK(!OggCodec::Parse(bad.data(), bad.size(), position, page));
        bad = good;
        bad[26] = 2;
        CHECK(!OggCodec::Parse(bad.data(), bad.size(), position, page));
        bad = good;
        bad.pop_back();
        CHECK(!OggCodec::Parse(bad.data(), bad.size(), position, page));

        std::vector<OggPage> pages;
        bad = good;
        bad.push_back(0);
        CHECK(!OggCodec::ParseAll(bad.data(), bad.size(), pages));
        CHECK(!OggCodec::ParseAll(nullptr, 33, pages));

        OggPage invalid;
        invalid.Lacing = {5};
        invalid.Payload = {1, 2, 3, 4};
        std::vector<UInt8> bytes;
        CHECK(!OggCodec::Write(invalid, bytes));
        invalid.Payload.assign(5, 0);
        invalid.HeaderType = 0x08;
        CHECK(!OggCodec::Write(invalid, bytes));
        invalid.HeaderType = 0;
        invalid.Lacing.assign(256, 0);
        CHECK(!OggCodec::Write(invalid, bytes));
    }

    CHECK_SECTION("本体362 / FLAC STREAMINFO 与注释/图片");
    {
        const auto appendBE32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value >> 24));
            out.push_back(static_cast<UInt8>(value >> 16));
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value));
        };
        const auto appendLE32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value));
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value >> 16));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        const auto appendBlock = [&](std::vector<UInt8>& out, UInt8 typeByte,
                                     const std::vector<UInt8>& payload)
        {
            out.push_back(typeByte);
            out.push_back(static_cast<UInt8>(payload.size() >> 16));
            out.push_back(static_cast<UInt8>(payload.size() >> 8));
            out.push_back(static_cast<UInt8>(payload.size()));
            out.insert(out.end(), payload.begin(), payload.end());
        };

        const std::vector<UInt8> streamInfo = {
            0x10, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x0A, 0xC4, 0x42, 0xF0, 0x00, 0x06, 0xBA, 0xA8,
            0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
            0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F};
        CHECK(streamInfo.size() == 34);

        std::vector<UInt8> comment;
        appendLE32(comment, 4);
        const std::string vendor = "test";
        comment.insert(comment.end(), vendor.begin(), vendor.end());
        appendLE32(comment, 2);
        const std::string entry1 = "ARTIST=Alice";
        const std::string entry2 = "TITLE=Song";
        appendLE32(comment, static_cast<UInt32>(entry1.size()));
        comment.insert(comment.end(), entry1.begin(), entry1.end());
        appendLE32(comment, static_cast<UInt32>(entry2.size()));
        comment.insert(comment.end(), entry2.begin(), entry2.end());
        CHECK(comment.size() == 42);

        std::vector<UInt8> picture;
        appendBE32(picture, 3);
        const std::string mime = "image/png";
        const std::string description = "cover";
        appendBE32(picture, static_cast<UInt32>(mime.size()));
        picture.insert(picture.end(), mime.begin(), mime.end());
        appendBE32(picture, static_cast<UInt32>(description.size()));
        picture.insert(picture.end(), description.begin(), description.end());
        appendBE32(picture, 100);
        appendBE32(picture, 100);
        appendBE32(picture, 24);
        appendBE32(picture, 0);
        appendBE32(picture, 4);
        picture.insert(picture.end(), {1, 2, 3, 4});
        CHECK(picture.size() == 50);

        std::vector<UInt8> file = {'f', 'L', 'a', 'C'};
        appendBlock(file, 0x00, streamInfo);
        appendBlock(file, 0x04, comment);
        appendBlock(file, 0x86, picture);
        file.push_back(0xAA);
        file.push_back(0xBB);
        CHECK(file.size() == 144);

        FlacMetadata metadata;
        CHECK(FlacCodec::Parse(file.data(), file.size(), metadata));
        CHECK(metadata.HasStreamInfo);
        CHECK(metadata.StreamInfo.MinBlockSize == 4096);
        CHECK(metadata.StreamInfo.MaxBlockSize == 4096);
        CHECK(metadata.StreamInfo.SampleRate == 44100);
        CHECK(metadata.StreamInfo.Channels == 2);
        CHECK(metadata.StreamInfo.BitsPerSample == 16);
        CHECK(metadata.StreamInfo.TotalSamples == 441000);
        CHECK(metadata.StreamInfo.Md5[0] == 0x00);
        CHECK(metadata.StreamInfo.Md5[15] == 0x0F);
        CHECK(metadata.Comments.size() == 1);
        CHECK(metadata.Comments[0].Vendor == "test");
        CHECK(metadata.Comments[0].Entries.size() == 2);
        CHECK(metadata.Comments[0].Entries[0] == "ARTIST=Alice");
        CHECK(metadata.Comments[0].Entries[1] == "TITLE=Song");
        CHECK(metadata.Pictures.size() == 1);
        CHECK(metadata.Pictures[0].Type == 3);
        CHECK(metadata.Pictures[0].MimeType == "image/png");
        CHECK(metadata.Pictures[0].Description == "cover");
        CHECK(metadata.Pictures[0].Width == 100);
        CHECK(metadata.Pictures[0].Depth == 24);
        CHECK(metadata.Pictures[0].Data == std::vector<UInt8>({1, 2, 3, 4}));
        CHECK(metadata.AudioOffset == 142);
    }

    CHECK_SECTION("本体362 / FLAC 非法输入");
    {
        std::vector<UInt8> file(42, 0);
        file[0] = 'f';
        file[1] = 'L';
        file[2] = 'a';
        file[3] = 'C';
        file[4] = 0x80;
        file[7] = 34;
        const std::vector<UInt8> streamInfo = {
            0x10, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x0A, 0xC4, 0x42, 0xF0, 0x00, 0x06, 0xBA, 0xA8,
            0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
            0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F};
        for (SizeType index = 0; index < 34; ++index)
        {
            file[8 + index] = streamInfo[index];
        }
        FlacMetadata metadata;
        CHECK(FlacCodec::Parse(file.data(), file.size(), metadata));
        CHECK(metadata.AudioOffset == 42);

        std::vector<UInt8> bad = file;
        bad[0] = 'X';
        CHECK(!FlacCodec::Parse(bad.data(), bad.size(), metadata));
        bad = file;
        bad[4] = 0x01;
        CHECK(!FlacCodec::Parse(bad.data(), bad.size(), metadata));
        bad = file;
        bad[7] = 33;
        CHECK(!FlacCodec::Parse(bad.data(), bad.size(), metadata));
        bad = file;
        bad[5] = 0xFF;
        bad[6] = 0xFF;
        bad[7] = 0xFF;
        CHECK(!FlacCodec::Parse(bad.data(), bad.size(), metadata));
        bad = file;
        bad[8] = 0;
        bad[9] = 0;
        CHECK(!FlacCodec::Parse(bad.data(), bad.size(), metadata));
        bad = file;
        for (SizeType index = 18; index < 26; ++index)
        {
            bad[index] = 0;
        }
        CHECK(!FlacCodec::Parse(bad.data(), bad.size(), metadata));

        std::vector<UInt8> duplicate = {'f', 'L', 'a', 'C'};
        duplicate.push_back(0x00);
        duplicate.push_back(0x00);
        duplicate.push_back(0x00);
        duplicate.push_back(34);
        duplicate.insert(duplicate.end(), streamInfo.begin(),
                         streamInfo.end());
        duplicate.push_back(0x80);
        duplicate.push_back(0x00);
        duplicate.push_back(0x00);
        duplicate.push_back(34);
        duplicate.insert(duplicate.end(), streamInfo.begin(),
                         streamInfo.end());
        CHECK(!FlacCodec::Parse(duplicate.data(), duplicate.size(),
                                metadata));

        std::vector<UInt8> commentFile = {'f', 'L', 'a', 'C'};
        const auto appendBE32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value >> 24));
            out.push_back(static_cast<UInt8>(value >> 16));
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value));
        };
        const auto appendLE32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value));
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value >> 16));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        const auto appendBlock = [&](std::vector<UInt8>& out, UInt8 typeByte,
                                     const std::vector<UInt8>& payload)
        {
            out.push_back(typeByte);
            out.push_back(static_cast<UInt8>(payload.size() >> 16));
            out.push_back(static_cast<UInt8>(payload.size() >> 8));
            out.push_back(static_cast<UInt8>(payload.size()));
            out.insert(out.end(), payload.begin(), payload.end());
        };
        appendBlock(commentFile, 0x00, streamInfo);
        std::vector<UInt8> comment;
        appendLE32(comment, 4);
        comment.insert(comment.end(), {'t', 'e', 's', 't'});
        appendLE32(comment, 0);
        appendBlock(commentFile, 0x84, comment);
        CHECK(FlacCodec::Parse(commentFile.data(), commentFile.size(),
                               metadata));
        std::vector<UInt8> badComment = commentFile;
        const SizeType commentOffset = 4 + 4 + 34 + 4;
        badComment[commentOffset] = 0xFF;
        CHECK(!FlacCodec::Parse(badComment.data(), badComment.size(),
                                metadata));
        badComment = commentFile;
        badComment[commentOffset + 4 + 4] = 0xFF;
        CHECK(!FlacCodec::Parse(badComment.data(), badComment.size(),
                                metadata));

        std::vector<UInt8> pictureFile = {'f', 'L', 'a', 'C'};
        appendBlock(pictureFile, 0x00, streamInfo);
        std::vector<UInt8> picture;
        appendBE32(picture, 3);
        appendBE32(picture, 100);
        appendBlock(pictureFile, 0x86, picture);
        CHECK(!FlacCodec::Parse(pictureFile.data(), pictureFile.size(),
                                metadata));
    }

    CHECK_SECTION("本体362 / PFM 小端彩色与大端/灰度");
    {
        const auto appendFloat = [](std::vector<UInt8>& out, float value,
                                    bool littleEndian)
        {
            const UInt32 bits = std::bit_cast<UInt32>(value);
            if (littleEndian)
            {
                out.push_back(static_cast<UInt8>(bits & 0xFF));
                out.push_back(static_cast<UInt8>((bits >> 8) & 0xFF));
                out.push_back(static_cast<UInt8>((bits >> 16) & 0xFF));
                out.push_back(static_cast<UInt8>(bits >> 24));
            }
            else
            {
                out.push_back(static_cast<UInt8>(bits >> 24));
                out.push_back(static_cast<UInt8>((bits >> 16) & 0xFF));
                out.push_back(static_cast<UInt8>((bits >> 8) & 0xFF));
                out.push_back(static_cast<UInt8>(bits & 0xFF));
            }
        };
        const std::string header = "PF\n2 2\n-1.0\n";
        std::vector<UInt8> file(header.begin(), header.end());
        for (SizeType index = 0; index < 12; ++index)
        {
            appendFloat(file, static_cast<float>(index + 1), true);
        }
        PfmImage image;
        CHECK(PfmCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Width == 2 && image.Height == 2 && image.Color);
        CHECK(std::fabs(image.Scale - 1.0f) < 1e-6f);
        CHECK(image.Rgb.size() == 12);
        for (SizeType index = 0; index < 6; ++index)
        {
            CHECK(image.Rgb[index] == static_cast<float>(index + 7));
            CHECK(image.Rgb[index + 6] == static_cast<float>(index + 1));
        }
        std::vector<UInt8> encoded;
        CHECK(PfmCodec::Encode(image, encoded));
        CHECK(encoded == file);

        const std::string bigHeader = "PF\n1 1\n1.0\n";
        std::vector<UInt8> big(bigHeader.begin(), bigHeader.end());
        appendFloat(big, 1.5f, false);
        appendFloat(big, 2.5f, false);
        appendFloat(big, 3.5f, false);
        CHECK(PfmCodec::Decode(big.data(), big.size(), image));
        CHECK(image.Color && image.Height == 1);
        CHECK(image.Rgb[0] == 1.5f && image.Rgb[1] == 2.5f
              && image.Rgb[2] == 3.5f);

        const std::string grayHeader = "Pf\n2 1\n-1.0\n";
        std::vector<UInt8> gray(grayHeader.begin(), grayHeader.end());
        appendFloat(gray, 0.25f, true);
        appendFloat(gray, 0.75f, true);
        CHECK(PfmCodec::Decode(gray.data(), gray.size(), image));
        CHECK(!image.Color);
        CHECK(image.Rgb == std::vector<float>({0.25f, 0.25f, 0.25f,
                                               0.75f, 0.75f, 0.75f}));

        PfmImage outGray;
        outGray.Width = 2;
        outGray.Height = 1;
        outGray.Color = false;
        outGray.Rgb = {1.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f};
        CHECK(PfmCodec::Encode(outGray, encoded));
        CHECK(PfmCodec::Decode(encoded.data(), encoded.size(), image));
        CHECK(image.Rgb == std::vector<float>({1.0f, 1.0f, 1.0f,
                                               2.0f, 2.0f, 2.0f}));
    }

    CHECK_SECTION("本体362 / PFM 非法输入");
    {
        PfmImage image;
        const std::string header = "PF\n1 1\n-1.0\n";
        std::vector<UInt8> file(header.begin(), header.end());
        const UInt32 one = std::bit_cast<UInt32>(1.0f);
        file.push_back(static_cast<UInt8>(one & 0xFF));
        file.push_back(static_cast<UInt8>((one >> 8) & 0xFF));
        file.push_back(static_cast<UInt8>((one >> 16) & 0xFF));
        file.push_back(static_cast<UInt8>(one >> 24));
        file.push_back(static_cast<UInt8>(one & 0xFF));
        file.push_back(static_cast<UInt8>((one >> 8) & 0xFF));
        file.push_back(static_cast<UInt8>((one >> 16) & 0xFF));
        file.push_back(static_cast<UInt8>(one >> 24));
        file.push_back(static_cast<UInt8>(one & 0xFF));
        file.push_back(static_cast<UInt8>((one >> 8) & 0xFF));
        file.push_back(static_cast<UInt8>((one >> 16) & 0xFF));
        file.push_back(static_cast<UInt8>(one >> 24));
        CHECK(PfmCodec::Decode(file.data(), file.size(), image));

        CHECK(!PfmCodec::Decode(nullptr, 32, image));
        std::vector<UInt8> bad = file;
        bad[0] = 'P';
        bad[1] = 'X';
        CHECK(!PfmCodec::Decode(bad.data(), bad.size(), image));
        const std::string zero = "PF\n0 1\n-1.0\n";
        std::vector<UInt8> zeroFile(zero.begin(), zero.end());
        const SizeType dataSize = file.size() - header.size();
        for (SizeType index = 0; index < dataSize; ++index)
        {
            zeroFile.push_back(file[header.size() + index]);
        }
        CHECK(!PfmCodec::Decode(zeroFile.data(), zeroFile.size(), image));
        const std::string negative = "PF\n-1 1\n-1.0\n";
        std::vector<UInt8> negativeFile(negative.begin(), negative.end());
        CHECK(!PfmCodec::Decode(negativeFile.data(), negativeFile.size(),
                                image));
        const std::string zeroScale = "PF\n1 1\n0\n";
        std::vector<UInt8> zeroScaleFile(zeroScale.begin(), zeroScale.end());
        CHECK(!PfmCodec::Decode(zeroScaleFile.data(), zeroScaleFile.size(),
                                image));
        const std::string nanScale = "PF\n1 1\nnan\n";
        std::vector<UInt8> nanFile(nanScale.begin(), nanScale.end());
        CHECK(!PfmCodec::Decode(nanFile.data(), nanFile.size(), image));
        const std::string huge = "PF\n1000001 1\n-1.0\n";
        std::vector<UInt8> hugeFile(huge.begin(), huge.end());
        CHECK(!PfmCodec::Decode(hugeFile.data(), hugeFile.size(), image));

        bad = file;
        bad.pop_back();
        CHECK(!PfmCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad.push_back(0);
        CHECK(!PfmCodec::Decode(bad.data(), bad.size(), image));
        bad = file;
        bad[header.size()] = 0x00;
        bad[header.size() + 1] = 0x00;
        bad[header.size() + 2] = 0x80;
        bad[header.size() + 3] = 0x7F;
        CHECK(!PfmCodec::Decode(bad.data(), bad.size(), image));

        std::vector<UInt8> encoded;
        PfmImage invalid;
        CHECK(!PfmCodec::Encode(invalid, encoded));
        invalid.Width = 1;
        invalid.Height = 1;
        invalid.Rgb = {0, 0};
        CHECK(!PfmCodec::Encode(invalid, encoded));
    }
}
