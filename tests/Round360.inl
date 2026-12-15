// ============================================================================
//  第 360 批：MIDI / GLB / Simplex 噪声（3 文件 / 11 能力）
//  oracle：MIDI 用逐字节拼出的双轨 SMF（含运行状态与 VLQ 480）；GLB 用
//  手工 JSON/BIN 块与 4 字节对齐；Simplex 用格点零值与确定性/范围统计。
// ============================================================================
#include "../ASL/Formats/MidiFile.h"
#include "../ASL/Formats/GlbFile.h"
#include "../ASL/Algorithms/SimplexNoise.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

static void TestRound360()
{
    using ASL::SizeType;
    using ASL::Formats::MidiCodec;
    using ASL::Formats::MidiFile;
    using ASL::Formats::GlbCodec;
    using ASL::Formats::GlbFile;
    using ASL::Algorithms::SimplexNoise;

    CHECK_SECTION("本体360 / MIDI 双轨手工文件");
    {
        const auto appendUInt16 = [](std::vector<UInt8>& out, UInt16 value)
        {
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value & 0xFF));
        };
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value >> 24));
            out.push_back(static_cast<UInt8>(value >> 16));
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value & 0xFF));
        };
        const auto appendId = [](std::vector<UInt8>& out, const char* id)
        {
            for (SizeType index = 0; index < 4; ++index)
            {
                out.push_back(static_cast<UInt8>(id[index]));
            }
        };
        const std::vector<UInt8> track0 = {
            0x00, 0xFF, 0x51, 0x03, 0x07, 0xA1, 0x20,
            0x00, 0xC0, 0x05,
            0x83, 0x60, 0x90, 0x3C, 0x64,
            0x00, 0x3E, 0x50,
            0x83, 0x60, 0x80, 0x3C, 0x40,
            0x00, 0xFF, 0x2F, 0x00};
        const std::vector<UInt8> track1 = {
            0x00, 0xF0, 0x03, 0x01, 0x02, 0x03,
            0x00, 0xFF, 0x01, 0x02, 'h', 'i',
            0x00, 0xFF, 0x2F, 0x00};
        std::vector<UInt8> file;
        appendId(file, "MThd");
        appendUInt32(file, 6);
        appendUInt16(file, 1);
        appendUInt16(file, 2);
        appendUInt16(file, 480);
        appendId(file, "MTrk");
        appendUInt32(file, static_cast<UInt32>(track0.size()));
        file.insert(file.end(), track0.begin(), track0.end());
        appendId(file, "MTrk");
        appendUInt32(file, static_cast<UInt32>(track1.size()));
        file.insert(file.end(), track1.begin(), track1.end());
        CHECK(file.size() == 73);

        MidiFile midi;
        CHECK(MidiCodec::Parse(file.data(), file.size(), midi));
        CHECK(midi.Format == 1 && midi.Division == 480);
        CHECK(midi.Tracks.size() == 2);
        CHECK(midi.Tracks[0].Events.size() == 6);
        CHECK(midi.Tracks[0].Events[0].Status == 0xFF);
        CHECK(midi.Tracks[0].Events[0].MetaType == 0x51);
        CHECK(midi.Tracks[0].Events[0].Data
              == std::vector<UInt8>({0x07, 0xA1, 0x20}));
        CHECK(midi.Tracks[0].Events[1].Status == 0xC0);
        CHECK(midi.Tracks[0].Events[1].Data == std::vector<UInt8>({0x05}));
        CHECK(midi.Tracks[0].Events[2].Delta == 480);
        CHECK(midi.Tracks[0].Events[3].Status == 0x90);
        CHECK(midi.Tracks[0].Events[3].Delta == 0);
        CHECK(midi.Tracks[0].Events[3].Data
              == std::vector<UInt8>({0x3E, 0x50}));
        CHECK(midi.Tracks[0].Events[4].Status == 0x80);
        CHECK(midi.Tracks[0].Events[4].Delta == 480);
        CHECK(midi.Tracks[0].Events[5].MetaType == 0x2F);
        CHECK(midi.Tracks[1].Events.size() == 3);
        CHECK(midi.Tracks[1].Events[0].Status == 0xF0);
        CHECK(midi.Tracks[1].Events[0].Data
              == std::vector<UInt8>({1, 2, 3}));
        CHECK(midi.Tracks[1].Events[1].MetaType == 0x01);
        CHECK(midi.Tracks[1].Events[1].Data
              == std::vector<UInt8>({'h', 'i'}));

        std::vector<UInt8> written;
        CHECK(MidiCodec::Write(midi, written));
        MidiFile again;
        CHECK(MidiCodec::Parse(written.data(), written.size(), again));
        CHECK(again.Format == 1 && again.Division == 480);
        CHECK(again.Tracks.size() == 2);
        CHECK(again.Tracks[0].Events.size() == 6);
        for (SizeType index = 0; index < 6; ++index)
        {
            const auto& left = midi.Tracks[0].Events[index];
            const auto& right = again.Tracks[0].Events[index];
            CHECK(left.Delta == right.Delta);
            CHECK(left.Status == right.Status);
            CHECK(left.MetaType == right.MetaType);
            CHECK(left.Data == right.Data);
        }
    }

    CHECK_SECTION("本体360 / MIDI SMPTE 与非法输入");
    {
        const auto appendUInt16 = [](std::vector<UInt8>& out, UInt16 value)
        {
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value & 0xFF));
        };
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value >> 24));
            out.push_back(static_cast<UInt8>(value >> 16));
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value & 0xFF));
        };
        const auto makeMidi = [&](UInt16 format, UInt16 division,
                                  const std::vector<std::vector<UInt8>>& tracks)
        {
            std::vector<UInt8> file;
            const char header[4] = {'M', 'T', 'h', 'd'};
            file.insert(file.end(), header, header + 4);
            appendUInt32(file, 6);
            appendUInt16(file, format);
            appendUInt16(file, static_cast<UInt16>(tracks.size()));
            appendUInt16(file, division);
            for (const auto& track : tracks)
            {
                const char id[4] = {'M', 'T', 'r', 'k'};
                file.insert(file.end(), id, id + 4);
                appendUInt32(file, static_cast<UInt32>(track.size()));
                file.insert(file.end(), track.begin(), track.end());
            }
            return file;
        };

        const std::vector<UInt8> endTrack = {0x00, 0xFF, 0x2F, 0x00};
        const std::vector<UInt8> smpte =
            makeMidi(0, 0xE728, {endTrack});
        MidiFile midi;
        CHECK(MidiCodec::Parse(smpte.data(), smpte.size(), midi));
        CHECK((midi.Division & 0x8000u) != 0);
        CHECK(midi.Division == 0xE728);

        CHECK(!MidiCodec::Parse(nullptr, 14, midi));
        CHECK(!MidiCodec::Parse(smpte.data(), 13, midi));
        std::vector<UInt8> bad = smpte;
        bad[0] = 'X';
        CHECK(!MidiCodec::Parse(bad.data(), bad.size(), midi));
        bad = smpte;
        bad[7] = 5;
        CHECK(!MidiCodec::Parse(bad.data(), bad.size(), midi));
        bad = smpte;
        bad[8] = 3;
        CHECK(!MidiCodec::Parse(bad.data(), bad.size(), midi));
        bad = smpte;
        bad[10] = 0;
        bad[11] = 0;
        CHECK(!MidiCodec::Parse(bad.data(), bad.size(), midi));
        bad = smpte;
        bad[12] = 0;
        bad[13] = 0;
        CHECK(!MidiCodec::Parse(bad.data(), bad.size(), midi));
        bad = makeMidi(0, 480, {endTrack, endTrack});
        CHECK(!MidiCodec::Parse(bad.data(), bad.size(), midi));
        bad = smpte;
        bad[14] = 'X';
        CHECK(!MidiCodec::Parse(bad.data(), bad.size(), midi));
        bad = smpte;
        bad[18] = 100;
        CHECK(!MidiCodec::Parse(bad.data(), bad.size(), midi));
        bad = smpte;
        bad.push_back(0);
        CHECK(!MidiCodec::Parse(bad.data(), bad.size(), midi));

        const std::vector<UInt8> longVlq = {
            0x80, 0x80, 0x80, 0x80, 0x00, 0xFF, 0x2F, 0x00};
        const std::vector<UInt8> longVlqFile = makeMidi(0, 480, {longVlq});
        CHECK(!MidiCodec::Parse(longVlqFile.data(), longVlqFile.size(),
                                midi));
        const std::vector<std::vector<UInt8>> invalidTracks = {
            {0x00, 0x90, 0x3C, 0x80},
            {0x00, 0xF1, 0x00},
            {0x00, 0x3C, 0x64},
            {0x00, 0xFF, 0x01, 0x05, 0x00, 0x00, 0x00},
            {0x00, 0xF0, 0x05, 0x01, 0x02}};
        for (const auto& track : invalidTracks)
        {
            const std::vector<UInt8> data = makeMidi(0, 480, {track});
            CHECK(!MidiCodec::Parse(data.data(), data.size(), midi));
        }

        MidiFile output;
        output.Format = 0;
        output.Division = 480;
        output.Tracks.resize(2);
        std::vector<UInt8> bytes;
        CHECK(!MidiCodec::Write(output, bytes));
        output.Tracks.resize(1);
        output.Division = 0;
        CHECK(!MidiCodec::Write(output, bytes));
        output.Division = 480;
        output.Tracks[0].Events.push_back({0, 0x90, 0, {0x3C}});
        CHECK(!MidiCodec::Write(output, bytes));
        output.Tracks[0].Events[0].Data.push_back(0x64);
        output.Tracks[0].Events[0].Data[0] = 0x80;
        CHECK(!MidiCodec::Write(output, bytes));
        output.Tracks[0].Events[0].Data[0] = 0x3C;
        output.Tracks[0].Events[0].Status = 0xF1;
        CHECK(!MidiCodec::Write(output, bytes));
        output.Tracks[0].Events[0].Status = 0xFF;
        output.Tracks[0].Events[0].Data.clear();
        output.Tracks[0].Events[0].Delta = 0x10000000u;
        CHECK(!MidiCodec::Write(output, bytes));
    }

    CHECK_SECTION("本体360 / GLB JSON 与 BIN 块");
    {
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        const auto makeGlb = [&](const std::string& json,
                                 const std::vector<UInt8>& binary,
                                 bool hasBinary)
        {
            const SizeType jsonLength = (json.size() + 3) / 4 * 4;
            const SizeType binLength = (binary.size() + 3) / 4 * 4;
            const UInt32 total = static_cast<UInt32>(
                12 + 8 + jsonLength
                + (hasBinary ? 8 + binLength : 0));
            std::vector<UInt8> file;
            appendUInt32(file, GlbCodec::Magic);
            appendUInt32(file, 2);
            appendUInt32(file, total);
            appendUInt32(file, static_cast<UInt32>(jsonLength));
            appendUInt32(file, GlbCodec::JsonType);
            file.insert(file.end(), json.begin(), json.end());
            file.insert(file.end(), jsonLength - json.size(), ' ');
            if (hasBinary)
            {
                appendUInt32(file, static_cast<UInt32>(binLength));
                appendUInt32(file, GlbCodec::BinType);
                file.insert(file.end(), binary.begin(), binary.end());
                file.insert(file.end(), binLength - binary.size(), 0);
            }
            return file;
        };

        const std::string json = "{\"asset\":{\"version\":\"2.0\"}}";
        const std::vector<UInt8> jsonFile = makeGlb(json, {}, false);
        GlbFile glb;
        CHECK(GlbCodec::Parse(jsonFile.data(), jsonFile.size(), glb));
        CHECK(glb.Json == json);
        CHECK(!glb.HasBinary && glb.Binary.empty());
        std::vector<UInt8> written;
        CHECK(GlbCodec::Write(glb, written));
        CHECK(written == jsonFile);

        const std::vector<UInt8> binFile = makeGlb("{}", {1, 2, 3}, true);
        CHECK(binFile.size() == 36);
        CHECK(GlbCodec::Parse(binFile.data(), binFile.size(), glb));
        CHECK(glb.Json == "{}");
        CHECK(glb.HasBinary);
        CHECK(glb.Binary == std::vector<UInt8>({1, 2, 3, 0}));
        CHECK(GlbCodec::Write(glb, written));
        CHECK(written == binFile);

        std::vector<UInt8> custom = makeGlb("{}", {}, false);
        const std::vector<UInt8> unknown = {
            0x04, 0x00, 0x00, 0x00, 0x78, 0x56, 0x34, 0x12,
            1, 2, 3, 4};
        custom.insert(custom.end(), unknown.begin(), unknown.end());
        custom[8] = static_cast<UInt8>(custom.size());
        CHECK(GlbCodec::Parse(custom.data(), custom.size(), glb));
        CHECK(glb.Json == "{}" && !glb.HasBinary);
    }

    CHECK_SECTION("本体360 / GLB 非法输入");
    {
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        const auto makeGlb = [&](const std::string& json,
                                 const std::vector<UInt8>& binary,
                                 bool hasBinary)
        {
            const SizeType jsonLength = (json.size() + 3) / 4 * 4;
            const SizeType binLength = (binary.size() + 3) / 4 * 4;
            const UInt32 total = static_cast<UInt32>(
                12 + 8 + jsonLength
                + (hasBinary ? 8 + binLength : 0));
            std::vector<UInt8> file;
            appendUInt32(file, GlbCodec::Magic);
            appendUInt32(file, 2);
            appendUInt32(file, total);
            appendUInt32(file, static_cast<UInt32>(jsonLength));
            appendUInt32(file, GlbCodec::JsonType);
            file.insert(file.end(), json.begin(), json.end());
            file.insert(file.end(), jsonLength - json.size(), ' ');
            if (hasBinary)
            {
                appendUInt32(file, static_cast<UInt32>(binLength));
                appendUInt32(file, GlbCodec::BinType);
                file.insert(file.end(), binary.begin(), binary.end());
                file.insert(file.end(), binLength - binary.size(), 0);
            }
            return file;
        };

        const std::vector<UInt8> good = makeGlb("{}", {1, 2}, true);
        GlbFile glb;
        CHECK(!GlbCodec::Parse(nullptr, 20, glb));
        CHECK(!GlbCodec::Parse(good.data(), 11, glb));
        std::vector<UInt8> bad = good;
        bad[0] = 0;
        CHECK(!GlbCodec::Parse(bad.data(), bad.size(), glb));
        bad = good;
        bad[4] = 1;
        CHECK(!GlbCodec::Parse(bad.data(), bad.size(), glb));
        bad = good;
        bad[8] += 4;
        CHECK(!GlbCodec::Parse(bad.data(), bad.size(), glb));
        bad = good;
        bad[12] = 3;
        CHECK(!GlbCodec::Parse(bad.data(), bad.size(), glb));
        bad = good;
        bad[12] = 100;
        CHECK(!GlbCodec::Parse(bad.data(), bad.size(), glb));
        bad = good;
        bad[16] = static_cast<UInt8>(GlbCodec::BinType & 0xFF);
        bad[17] = static_cast<UInt8>((GlbCodec::BinType >> 8) & 0xFF);
        bad[18] = static_cast<UInt8>((GlbCodec::BinType >> 16) & 0xFF);
        bad[19] = static_cast<UInt8>(GlbCodec::BinType >> 24);
        CHECK(!GlbCodec::Parse(bad.data(), bad.size(), glb));

        const std::vector<UInt8> arrayJson = makeGlb("[]", {}, false);
        CHECK(!GlbCodec::Parse(arrayJson.data(), arrayJson.size(), glb));
        const std::vector<UInt8> spacesJson = makeGlb("   ", {}, false);
        CHECK(!GlbCodec::Parse(spacesJson.data(), spacesJson.size(), glb));
        const std::vector<UInt8> emptyJson = makeGlb("", {}, false);
        CHECK(!GlbCodec::Parse(emptyJson.data(), emptyJson.size(), glb));

        std::vector<UInt8> duplicate = makeGlb("{}", {}, false);
        std::vector<UInt8> jsonChunk;
        appendUInt32(jsonChunk, 4);
        appendUInt32(jsonChunk, GlbCodec::JsonType);
        jsonChunk.insert(jsonChunk.end(), 4, ' ');
        duplicate.insert(duplicate.end(), jsonChunk.begin(), jsonChunk.end());
        duplicate[8] = static_cast<UInt8>(duplicate.size());
        CHECK(!GlbCodec::Parse(duplicate.data(), duplicate.size(), glb));

        std::vector<UInt8> twoBin = good;
        std::vector<UInt8> binChunk;
        appendUInt32(binChunk, 4);
        appendUInt32(binChunk, GlbCodec::BinType);
        binChunk.insert(binChunk.end(), 4, 0);
        twoBin.insert(twoBin.end(), binChunk.begin(), binChunk.end());
        twoBin[8] = static_cast<UInt8>(twoBin.size());
        CHECK(!GlbCodec::Parse(twoBin.data(), twoBin.size(), glb));

        std::vector<UInt8> binAfterUnknown = makeGlb("{}", {}, false);
        const std::vector<UInt8> unknown = {
            0x04, 0x00, 0x00, 0x00, 0x78, 0x56, 0x34, 0x12,
            0, 0, 0, 0};
        binAfterUnknown.insert(binAfterUnknown.end(), unknown.begin(),
                               unknown.end());
        const std::vector<UInt8> bin = {
            0x04, 0x00, 0x00, 0x00, 0x42, 0x49, 0x4E, 0x00, 1, 0, 0, 0};
        binAfterUnknown.insert(binAfterUnknown.end(), bin.begin(), bin.end());
        binAfterUnknown[8] = static_cast<UInt8>(binAfterUnknown.size());
        CHECK(!GlbCodec::Parse(binAfterUnknown.data(), binAfterUnknown.size(),
                               glb));

        std::vector<UInt8> trailing = makeGlb("{}", {}, false);
        trailing.insert(trailing.end(), 4, 0);
        trailing[8] = static_cast<UInt8>(trailing.size());
        CHECK(!GlbCodec::Parse(trailing.data(), trailing.size(), glb));

        std::vector<UInt8> bytes;
        GlbFile invalid;
        CHECK(!GlbCodec::Write(invalid, bytes));
        invalid.Json = "[]";
        CHECK(!GlbCodec::Write(invalid, bytes));
    }

    CHECK_SECTION("本体360 / Simplex 噪声确定性与范围");
    {
        SimplexNoise first(12345);
        SimplexNoise same(12345);
        SimplexNoise other(54321);
        CHECK(first.Noise2(0.0f, 0.0f) == 0.0f);
        CHECK(std::fabs(first.Noise2(1.0f, 0.0f)) < 1e-6f);
        CHECK(first.Noise3(0.0f, 0.0f, 0.0f) == 0.0f);
        CHECK(std::fabs(first.Noise3(1.0f, 2.0f, 3.0f)) < 1e-6f);

        const float sample = first.Noise2(0.3f, 0.7f);
        CHECK(first.Noise2(0.3f, 0.7f) == sample);
        CHECK(same.Noise2(0.3f, 0.7f) == sample);
        CHECK(std::fabs(other.Noise2(0.3f, 0.7f) - sample) > 1e-6f);

        bool inRange = true;
        for (float x = -8.0f; x <= 8.0f; x += 0.31f)
        {
            for (float y = -8.0f; y <= 8.0f; y += 0.31f)
            {
                const float value = first.Noise2(x, y);
                if (value < -1.05f || value > 1.05f)
                {
                    inRange = false;
                }
            }
        }
        CHECK(inRange);

        inRange = true;
        for (float x = -2.0f; x <= 2.0f; x += 0.41f)
        {
            for (float y = -2.0f; y <= 2.0f; y += 0.41f)
            {
                for (float z = -2.0f; z <= 2.0f; z += 0.41f)
                {
                    const float value = first.Noise3(x, y, z);
                    if (value < -1.05f || value > 1.05f)
                    {
                        inRange = false;
                    }
                }
            }
        }
        CHECK(inRange);

        const float near = first.Noise2(0.5f, 0.5f);
        const float shifted = first.Noise2(0.501f, 0.5f);
        CHECK(std::fabs(near - shifted) < 0.2f);
    }

    CHECK_SECTION("本体360 / Simplex 分形叠加");
    {
        SimplexNoise noise(777);
        const float base = noise.Noise2(0.37f, -0.21f);
        const float single = noise.Fractal2(0.37f, -0.21f, 1);
        CHECK(std::fabs(single - base) < 1e-6f);
        const float flat = noise.Fractal2(0.37f, -0.21f, 4, 2.0f, 0.0f);
        CHECK(std::fabs(flat - base) < 1e-6f);
        CHECK(noise.Fractal2(0.37f, -0.21f, 0)
              == noise.Fractal2(0.37f, -0.21f, 1));
        CHECK(noise.Fractal2(0.37f, -0.21f, 20)
              == noise.Fractal2(0.37f, -0.21f, 16));

        bool inRange = true;
        for (float x = -3.0f; x <= 3.0f; x += 0.43f)
        {
            for (float y = -3.0f; y <= 3.0f; y += 0.43f)
            {
                const float value = noise.Fractal2(x, y, 4);
                if (value < -1.05f || value > 1.05f)
                {
                    inRange = false;
                }
                const float value3 = noise.Fractal3(x, y, 0.5f, 3);
                if (value3 < -1.05f || value3 > 1.05f)
                {
                    inRange = false;
                }
            }
        }
        CHECK(inRange);
        CHECK(noise.Fractal3(0.2f, 0.3f, 0.4f, 5)
              == noise.Fractal3(0.2f, 0.3f, 0.4f, 5));
    }
}
