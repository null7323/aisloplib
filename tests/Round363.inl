// ============================================================================
//  第 363 批：ICC 配置文件 / APEv2 标签 / Matroska 信息（3 文件 / 10 能力）
//  oracle：ICC 用 156 字节手工头+单标签；APEv2 用三个手工项+页脚；
//  Matroska 用 Python 生成的 86 字节 EBML（896x538 视频轨）。
// ============================================================================
#include "../ASL/Formats/IccProfile.h"
#include "../ASL/Formats/ApeTag.h"
#include "../ASL/Formats/MatroskaInfo.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

static void TestRound363()
{
    using ASL::SizeType;
    using ASL::Formats::IccCodec;
    using ASL::Formats::IccProfile;
    using ASL::Formats::ApeCodec;
    using ASL::Formats::ApeTag;
    using ASL::Formats::MatroskaCodec;
    using ASL::Formats::MatroskaInfo;

    CHECK_SECTION("本体363 / ICC 头与标签表");
    {
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value >> 24);
            out[offset + 1] = static_cast<UInt8>(value >> 16);
            out[offset + 2] = static_cast<UInt8>(value >> 8);
            out[offset + 3] = static_cast<UInt8>(value);
        };
        std::vector<UInt8> file(156, 0);
        writeUInt32(file, 0, 156);
        writeUInt32(file, 8, 0x04300000u);
        const std::string deviceClass = "mntr";
        const std::string colorSpace = "RGB ";
        const std::string pcs = "XYZ ";
        for (SizeType index = 0; index < 4; ++index)
        {
            file[12 + index] = static_cast<UInt8>(deviceClass[index]);
            file[16 + index] = static_cast<UInt8>(colorSpace[index]);
            file[20 + index] = static_cast<UInt8>(pcs[index]);
        }
        file[36] = 'a';
        file[37] = 'c';
        file[38] = 's';
        file[39] = 'p';
        writeUInt32(file, 64, 0);
        writeUInt32(file, 68, 0x0000F6D6u);
        writeUInt32(file, 72, 0x00010000u);
        writeUInt32(file, 76, 0x0000D32Du);
        writeUInt32(file, 128, 1);
        const std::string tagSignature = "desc";
        for (SizeType index = 0; index < 4; ++index)
        {
            file[132 + index] = static_cast<UInt8>(tagSignature[index]);
        }
        writeUInt32(file, 136, 144);
        writeUInt32(file, 140, 12);
        for (SizeType index = 0; index < 4; ++index)
        {
            file[144 + index] = static_cast<UInt8>("text"[index]);
        }

        IccProfile profile;
        CHECK(IccCodec::Parse(file.data(), file.size(), profile));
        CHECK(profile.Version == 0x04300000u);
        CHECK(profile.DeviceClass == "mntr");
        CHECK(profile.ColorSpace == "RGB ");
        CHECK(profile.Pcs == "XYZ ");
        CHECK(profile.RenderingIntent == 0);
        CHECK(std::fabs(profile.Illuminant[0]
                        - 0x0000F6D6 / 65536.0f) < 1e-6f);
        CHECK(std::fabs(profile.Illuminant[1] - 1.0f) < 1e-6f);
        CHECK(profile.Tags.size() == 1);
        CHECK(profile.Tags[0].Signature == "desc");
        CHECK(profile.Tags[0].Offset == 144);
        CHECK(profile.Tags[0].Size == 12);
    }

    CHECK_SECTION("本体363 / ICC 非法输入");
    {
        std::vector<UInt8> file(156, 0);
        file[0] = 0;
        file[1] = 0;
        file[2] = 0;
        file[3] = 156;
        file[36] = 'a';
        file[37] = 'c';
        file[38] = 's';
        file[39] = 'p';
        file[131] = 1;
        file[132] = 'd';
        file[133] = 'e';
        file[134] = 's';
        file[135] = 'c';
        file[139] = 144;
        file[143] = 12;
        IccProfile profile;
        CHECK(IccCodec::Parse(file.data(), file.size(), profile));

        CHECK(!IccCodec::Parse(nullptr, 156, profile));
        CHECK(!IccCodec::Parse(file.data(), 131, profile));
        std::vector<UInt8> bad = file;
        bad[3] = 155;
        CHECK(!IccCodec::Parse(bad.data(), bad.size(), profile));
        bad = file;
        bad[36] = 'X';
        CHECK(!IccCodec::Parse(bad.data(), bad.size(), profile));
        bad = file;
        bad[131] = 0;
        bad[130] = 1;
        bad[129] = 0;
        bad[128] = 1;
        CHECK(!IccCodec::Parse(bad.data(), bad.size(), profile));
        bad = file;
        bad[143] = 130;
        CHECK(!IccCodec::Parse(bad.data(), bad.size(), profile));
        bad = file;
        bad[143] = 7;
        CHECK(!IccCodec::Parse(bad.data(), bad.size(), profile));
        bad = file;
        bad[143] = 100;
        CHECK(!IccCodec::Parse(bad.data(), bad.size(), profile));
    }

    CHECK_SECTION("本体363 / APEv2 手工标签");
    {
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        std::vector<UInt8> file = {0xAA, 0xBB};
        const auto appendItem = [&](const std::string& key,
                                    const std::vector<UInt8>& value,
                                    UInt32 flags)
        {
            appendUInt32(file, static_cast<UInt32>(value.size()));
            appendUInt32(file, flags);
            file.insert(file.end(), key.begin(), key.end());
            file.push_back(0);
            file.insert(file.end(), value.begin(), value.end());
        };
        appendItem("ARTIST", {'A', 'l', 'i', 'c', 'e'}, 0);
        appendItem("TITLE", {'S', 'o', 'n', 'g'}, 2);
        appendItem("COVER", {0xFF, 0x00}, 2);
        CHECK(file.size() == 56);
        const std::string magic = "APETAGEX";
        file.insert(file.end(), magic.begin(), magic.end());
        appendUInt32(file, 2000);
        appendUInt32(file, 86);
        appendUInt32(file, 3);
        appendUInt32(file, 0);
        file.insert(file.end(), 8, 0);
        CHECK(file.size() == 88);

        ApeTag tag;
        CHECK(ApeCodec::Parse(file.data(), file.size(), tag));
        CHECK(tag.Version == 2000);
        CHECK(tag.Flags == 0);
        CHECK(tag.Items.size() == 3);
        CHECK(tag.Items[0].Key == "ARTIST");
        CHECK(tag.Items[0].Value
              == std::vector<UInt8>({'A', 'l', 'i', 'c', 'e'}));
        CHECK(tag.Items[0].Flags == 0);
        CHECK(tag.Items[1].Key == "TITLE");
        CHECK(tag.Items[1].Flags == 2);
        CHECK(tag.Items[2].Key == "COVER");
        CHECK(tag.Items[2].Value == std::vector<UInt8>({0xFF, 0x00}));

        std::vector<UInt8> empty(32, 0);
        for (SizeType index = 0; index < 8; ++index)
        {
            empty[index] = static_cast<UInt8>(magic[index]);
        }
        empty[8] = 0xD0;
        empty[9] = 0x07;
        empty[12] = 32;
        CHECK(ApeCodec::Parse(empty.data(), empty.size(), tag));
        CHECK(tag.Items.empty());
    }

    CHECK_SECTION("本体363 / APEv2 非法输入");
    {
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        std::vector<UInt8> file;
        const auto appendItem = [&](const std::string& key,
                                    const std::vector<UInt8>& value,
                                    UInt32 flags)
        {
            appendUInt32(file, static_cast<UInt32>(value.size()));
            appendUInt32(file, flags);
            file.insert(file.end(), key.begin(), key.end());
            file.push_back(0);
            file.insert(file.end(), value.begin(), value.end());
        };
        appendItem("ARTIST", {'A', 'l', 'i', 'c', 'e'}, 0);
        appendItem("TITLE", {'S', 'o', 'n', 'g'}, 0);
        const SizeType tagSize = file.size() + 32;
        const std::string magic = "APETAGEX";
        file.insert(file.end(), magic.begin(), magic.end());
        appendUInt32(file, 2000);
        appendUInt32(file, static_cast<UInt32>(tagSize));
        appendUInt32(file, 2);
        appendUInt32(file, 0);
        file.insert(file.end(), 8, 0);

        ApeTag tag;
        CHECK(ApeCodec::Parse(file.data(), file.size(), tag));
        CHECK(!ApeCodec::Parse(nullptr, 32, tag));
        CHECK(!ApeCodec::Parse(file.data(), 31, tag));
        std::vector<UInt8> bad = file;
        bad[0] = 'X';
        CHECK(!ApeCodec::Parse(bad.data(), bad.size(), tag));
        bad = file;
        const SizeType footer = bad.size() - 32;
        bad[footer + 8] = 0xB8;
        bad[footer + 9] = 0x0B;
        CHECK(!ApeCodec::Parse(bad.data(), bad.size(), tag));
        bad = file;
        bad[footer + 16] = 3;
        CHECK(!ApeCodec::Parse(bad.data(), bad.size(), tag));
        bad = file;
        bad[8] = '=';
        CHECK(!ApeCodec::Parse(bad.data(), bad.size(), tag));
        bad = file;
        bad[0] = 0xFF;
        bad[1] = 0xFF;
        bad[2] = 0xFF;
        bad[3] = 0x7F;
        CHECK(!ApeCodec::Parse(bad.data(), bad.size(), tag));
        bad = file;
        bad[footer + 12] = static_cast<UInt8>(tagSize + 1);
        CHECK(!ApeCodec::Parse(bad.data(), bad.size(), tag));
    }

    CHECK_SECTION("本体363 / Matroska Info 与视频轨");
    {
        const std::vector<UInt8> file = {
            0x1A, 0x45, 0xDF, 0xA3, 0x84, 0x42, 0x86, 0x81, 0x01,
            0x18, 0x53, 0x80, 0x67, 0xC8,
            0x15, 0x49, 0xA9, 0x66, 0x9A,
            0x2A, 0xD7, 0xB1, 0x83, 0x0F, 0x42, 0x40,
            0x44, 0x89, 0x84, 0x45, 0x9C, 0x40, 0x00,
            0x4D, 0x80, 0x83, 'm', 'k', 'v',
            0x57, 0x41, 0x83, 'a', 'p', 'p',
            0x16, 0x54, 0xAE, 0x6B, 0xA4,
            0xAE, 0xA2,
            0xD7, 0x81, 0x01,
            0x73, 0xC5, 0x88, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x01,
            0x83, 0x81, 0x01,
            0x86, 0x85, 'V', '_', 'U', 'N', 'P',
            0xE0, 0x88,
            0xB0, 0x82, 0x03, 0x80,
            0xBA, 0x82, 0x02, 0x1A};
        CHECK(file.size() == 86);
        MatroskaInfo info;
        CHECK(MatroskaCodec::Parse(file.data(), file.size(), info));
        CHECK(info.TimecodeScale == 1000000.0);
        CHECK(info.Duration == 5000.0);
        CHECK(info.MuxingApp == "mkv");
        CHECK(info.WritingApp == "app");
        CHECK(info.Tracks.size() == 1);
        CHECK(info.Tracks[0].Number == 1);
        CHECK(info.Tracks[0].Uid == 1);
        CHECK(info.Tracks[0].Type == 1);
        CHECK(info.Tracks[0].CodecId == "V_UNP");
        CHECK(info.Tracks[0].PixelWidth == 896);
        CHECK(info.Tracks[0].PixelHeight == 538);
        CHECK(info.Tracks[0].SamplingFrequency == 0.0);
        CHECK(info.Tracks[0].Channels == 0);
    }

    CHECK_SECTION("本体363 / Matroska 非法输入");
    {
        std::vector<UInt8> file = {
            0x1A, 0x45, 0xDF, 0xA3, 0x84, 0x42, 0x86, 0x81, 0x01,
            0x18, 0x53, 0x80, 0x67, 0xC8,
            0x15, 0x49, 0xA9, 0x66, 0x9A,
            0x2A, 0xD7, 0xB1, 0x83, 0x0F, 0x42, 0x40,
            0x44, 0x89, 0x84, 0x45, 0x9C, 0x40, 0x00,
            0x4D, 0x80, 0x83, 'm', 'k', 'v',
            0x57, 0x41, 0x83, 'a', 'p', 'p',
            0x16, 0x54, 0xAE, 0x6B, 0xA4,
            0xAE, 0xA2,
            0xD7, 0x81, 0x01,
            0x73, 0xC5, 0x88, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x01,
            0x83, 0x81, 0x01,
            0x86, 0x85, 'V', '_', 'U', 'N', 'P',
            0xE0, 0x88,
            0xB0, 0x82, 0x03, 0x80,
            0xBA, 0x82, 0x02, 0x1A};
        MatroskaInfo info;
        CHECK(MatroskaCodec::Parse(file.data(), file.size(), info));
        CHECK(!MatroskaCodec::Parse(nullptr, 86, info));
        CHECK(!MatroskaCodec::Parse(file.data(), 85, info));

        std::vector<UInt8> onlyHeader = {
            0x1A, 0x45, 0xDF, 0xA3, 0x84, 0x42, 0x86, 0x81, 0x01};
        CHECK(!MatroskaCodec::Parse(onlyHeader.data(), onlyHeader.size(),
                                    info));

        std::vector<UInt8> bad = file;
        bad[17] = 0x67;
        CHECK(!MatroskaCodec::Parse(bad.data(), bad.size(), info));
        bad = file;
        bad[23] = 0;
        bad[24] = 0;
        bad[25] = 0;
        CHECK(!MatroskaCodec::Parse(bad.data(), bad.size(), info));
        bad = file;
        bad[68] = 0;
        CHECK(!MatroskaCodec::Parse(bad.data(), bad.size(), info));
        bad = file;
        bad[68] = 9;
        CHECK(!MatroskaCodec::Parse(bad.data(), bad.size(), info));
        bad = file;
        bad[54] = 0;
        CHECK(!MatroskaCodec::Parse(bad.data(), bad.size(), info));
        bad = file;
        bad[29] = 0x7F;
        bad[30] = 0xC0;
        bad[31] = 0x00;
        bad[32] = 0x00;
        CHECK(!MatroskaCodec::Parse(bad.data(), bad.size(), info));
    }
}
