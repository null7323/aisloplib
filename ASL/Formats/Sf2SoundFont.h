#pragma once

// ============================================================================
//  ASL/Formats/Sf2SoundFont.h
//  SoundFont 2（RIFF sfbk）结构读写：INFO / sdta / pdta 三段
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>SoundFont 2 库信息。</summary>
    struct Sf2Info
    {
        /// <summary>格式主版本号（通常为 2）。</summary>
        UInt16 VersionMajor = 2;
        /// <summary>格式次版本号（通常为 1）。</summary>
        UInt16 VersionMinor = 1;
        /// <summary>音色库名称。</summary>
        String Name;
        /// <summary>声音引擎名称。</summary>
        String Engine;
    };

    /// <summary>SoundFont 2 预设头（phdr，38 字节）。</summary>
    struct Sf2Preset
    {
        /// <summary>预设名称（最多 20 字节）。</summary>
        String Name;
        /// <summary>预设编号。</summary>
        UInt16 Preset = 0;
        /// <summary>库编号。</summary>
        UInt16 Bank = 0;
        /// <summary>生成器区间起始索引。</summary>
        UInt16 GenIndex = 0;
        /// <summary>库索引编号。</summary>
        UInt16 LibraryIndex = 0;
        /// <summary>库标识。</summary>
        UInt32 Library = 0;
        /// <summary>风格标识。</summary>
        UInt32 Genre = 0;
        /// <summary>形态标识。</summary>
        UInt32 Morphology = 0;
    };

    /// <summary>SoundFont 2 样本头（shdr，46 字节）。</summary>
    struct Sf2Sample
    {
        /// <summary>样本名称（最多 20 字节）。</summary>
        String Name;
        /// <summary>起始采样偏移。</summary>
        UInt32 Start = 0;
        /// <summary>结束采样偏移。</summary>
        UInt32 End = 0;
        /// <summary>循环起点偏移。</summary>
        UInt32 LoopStart = 0;
        /// <summary>循环终点偏移。</summary>
        UInt32 LoopEnd = 0;
        /// <summary>采样率。</summary>
        UInt32 SampleRate = 44100;
        /// <summary>原始 MIDI 音高。</summary>
        UInt8 OriginalPitch = 60;
        /// <summary>音高修正（音分）。</summary>
        Int8 PitchCorrection = 0;
        /// <summary>样本链接索引。</summary>
        UInt16 SampleLink = 0;
        /// <summary>样本类型。</summary>
        UInt16 SampleType = 1;
    };

    /// <summary>SoundFont 2 文档。</summary>
    struct Sf2Document
    {
        /// <summary>库信息。</summary>
        Sf2Info Info;
        /// <summary>smpl 样本数据原始字节。</summary>
        String SampleData;
        /// <summary>预设头列表。</summary>
        Collections::List<Sf2Preset> Presets;
        /// <summary>样本头列表。</summary>
        Collections::List<Sf2Sample> Samples;
    };

    /// <summary>SoundFont 2 编解码器。</summary>
    class Sf2SoundFont final
    {
    public:
        /// <summary>解析 RIFF sfbk 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, Sf2Document& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 12 || !input.StartsWith(StringView("RIFF")) ||
                !input.SubView(8, 4).Equals(StringView("sfbk")))
            {
                return Fail(error, "invalid sfbk header");
            }
            const UInt32 riffSize = ReadLE32(input, 4);
            if (static_cast<UInt64>(riffSize) + 8 > input.Length())
            {
                return Fail(error, "truncated RIFF body");
            }
            StringView body(input.Data() + 12, riffSize - 4);
            SizeType pos = 0;
            Sf2Document document;
            bool seenInfo = false;
            bool seenSdta = false;
            bool seenPdta = false;
            while (pos + 8 <= body.Length())
            {
                const StringView id = body.SubView(pos, 4);
                const UInt32 size = ReadLE32(body, pos + 4);
                pos += 8;
                if (size > body.Length() - pos) { return Fail(error, "chunk overflow"); }
                const StringView data = body.SubView(pos, size);
                pos += size + (size % 2);
                if (pos > body.Length()) { return Fail(error, "truncated chunk padding"); }
                if (!id.Equals(StringView("LIST")) || size < 4)
                {
                    continue;
                }
                const StringView listType = data.SubView(0, 4);
                StringView inner = data.SubView(4);
                if (listType.Equals(StringView("INFO")))
                {
                    seenInfo = true;
                    if (!ParseInfo(inner, document.Info, error)) { return false; }
                }
                else if (listType.Equals(StringView("sdta")))
                {
                    seenSdta = true;
                    if (!ParseSdta(inner, document.SampleData, error)) { return false; }
                }
                else if (listType.Equals(StringView("pdta")))
                {
                    seenPdta = true;
                    if (!ParsePdta(inner, document, error)) { return false; }
                }
            }
            if (!seenInfo || !seenSdta || !seenPdta)
            {
                return Fail(error, "missing required LIST");
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 RIFF sfbk 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const Sf2Document& document)
        {
            String version;
            AppendLE16(version, document.Info.VersionMajor);
            AppendLE16(version, document.Info.VersionMinor);
            String info;
            AppendChunk(info, "ifil", version);
            AppendChunk(info, "isng", document.Info.Engine + String("\0", 1));
            AppendChunk(info, "INAM", document.Info.Name + String("\0", 1));
            String sdta;
            AppendChunk(sdta, "smpl", document.SampleData);

            String phdr;
            for (SizeType i = 0; i < document.Presets.Count(); ++i)
            {
                const Sf2Preset& preset = document.Presets[i];
                String record = FixedName(preset.Name);
                AppendLE16(record, preset.Preset);
                AppendLE16(record, preset.Bank);
                AppendLE16(record, preset.GenIndex);
                AppendLE16(record, preset.LibraryIndex);
                AppendLE32(record, preset.Library);
                AppendLE32(record, preset.Genre);
                AppendLE32(record, preset.Morphology);
                if (record.Length() != 40) { return String(); }
                phdr.Append(record);
            }
            String shdr;
            for (SizeType i = 0; i < document.Samples.Count(); ++i)
            {
                const Sf2Sample& sample = document.Samples[i];
                String record = FixedName(sample.Name);
                AppendLE32(record, sample.Start);
                AppendLE32(record, sample.End);
                AppendLE32(record, sample.LoopStart);
                AppendLE32(record, sample.LoopEnd);
                AppendLE32(record, sample.SampleRate);
                record.PushBack(static_cast<char>(sample.OriginalPitch));
                record.PushBack(static_cast<char>(sample.PitchCorrection));
                AppendLE16(record, sample.SampleLink);
                AppendLE16(record, sample.SampleType);
                if (record.Length() != 46) { return String(); }
                shdr.Append(record);
            }
            String pdta;
            AppendChunk(pdta, "phdr", phdr);
            AppendChunk(pdta, "shdr", shdr);

            String content;
            AppendList(content, "INFO", info);
            AppendList(content, "sdta", sdta);
            AppendList(content, "pdta", pdta);
            String output;
            output.Append(String("RIFF"));
            AppendLE32(output, static_cast<UInt32>(4 + content.Length()));
            output.Append(String("sfbk"));
            output.Append(content);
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

        [[nodiscard]] static UInt32 ReadLE32(StringView input, SizeType offset)
        {
            return static_cast<UInt32>(static_cast<unsigned char>(input[offset])) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 8) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3])) << 24);
        }

        static void AppendLE16(String& output, UInt16 value)
        {
            output.PushBack(static_cast<char>(value & 0xFFu));
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
        }

        static void AppendLE32(String& output, UInt32 value)
        {
            for (SizeType shift = 0; shift < 32; shift += 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        static String FixedName(StringView name)
        {
            String result;
            for (SizeType i = 0; i < name.Length() && i < 19; ++i)
            {
                result.PushBack(name[i]);
            }
            while (result.Length() < 20) { result.PushBack('\0'); }
            return result;
        }

        static String TrimZ(StringView text)
        {
            SizeType length = 0;
            while (length < text.Length() && text[length] != '\0') { ++length; }
            return String(StringView(text.Data(), length));
        }

        static void AppendChunk(String& output, const char* id, StringView data)
        {
            output.Append(String(id));
            AppendLE32(output, static_cast<UInt32>(data.Length()));
            output.Append(String(data));
            if (data.Length() % 2 != 0) { output.PushBack('\0'); }
        }

        static void AppendList(String& output, const char* type, StringView data)
        {
            output.Append(String("LIST"));
            AppendLE32(output, static_cast<UInt32>(4 + data.Length()));
            output.Append(String(type));
            output.Append(String(data));
            if (data.Length() % 2 != 0) { output.PushBack('\0'); }
        }

        [[nodiscard]] static bool ParseInfo(StringView inner, Sf2Info& info,
                                            String* error)
        {
            SizeType pos = 0;
            while (pos + 8 <= inner.Length())
            {
                const StringView id = inner.SubView(pos, 4);
                const UInt32 size = ReadLE32(inner, pos + 4);
                pos += 8;
                if (size > inner.Length() - pos) { return Fail(error, "INFO chunk overflow"); }
                const StringView data = inner.SubView(pos, size);
                pos += size + (size % 2);
                if (pos > inner.Length()) { return Fail(error, "INFO padding overflow"); }
                if (id.Equals(StringView("ifil")) && size >= 4)
                {
                    info.VersionMajor = ReadLE16(data, 0);
                    info.VersionMinor = ReadLE16(data, 2);
                }
                else if (id.Equals(StringView("INAM")))
                {
                    info.Name = TrimZ(data);
                }
                else if (id.Equals(StringView("isng")))
                {
                    info.Engine = TrimZ(data);
                }
            }
            return true;
        }

        [[nodiscard]] static bool ParseSdta(StringView inner, String& data,
                                            String* error)
        {
            SizeType pos = 0;
            while (pos + 8 <= inner.Length())
            {
                const StringView id = inner.SubView(pos, 4);
                const UInt32 size = ReadLE32(inner, pos + 4);
                pos += 8;
                if (size > inner.Length() - pos) { return Fail(error, "sdta chunk overflow"); }
                if (id.Equals(StringView("smpl")))
                {
                    data = String(inner.SubView(pos, size));
                }
                pos += size + (size % 2);
                if (pos > inner.Length()) { return Fail(error, "sdta padding overflow"); }
            }
            return true;
        }

        [[nodiscard]] static bool ParsePdta(StringView inner, Sf2Document& document,
                                            String* error)
        {
            SizeType pos = 0;
            while (pos + 8 <= inner.Length())
            {
                const StringView id = inner.SubView(pos, 4);
                const UInt32 size = ReadLE32(inner, pos + 4);
                pos += 8;
                if (size > inner.Length() - pos) { return Fail(error, "pdta chunk overflow"); }
                const StringView data = inner.SubView(pos, size);
                pos += size + (size % 2);
                if (pos > inner.Length()) { return Fail(error, "pdta padding overflow"); }
                if (id.Equals(StringView("phdr")))
                {
                    if (size % 40 != 0) { return Fail(error, "invalid phdr size"); }
                    for (SizeType offset = 0; offset < size; offset += 40)
                    {
                        StringView record = data.SubView(offset, 40);
                        Sf2Preset preset;
                        preset.Name = TrimZ(record.SubView(0, 20));
                        preset.Preset = ReadLE16(record, 20);
                        preset.Bank = ReadLE16(record, 22);
                        preset.GenIndex = ReadLE16(record, 24);
                        preset.LibraryIndex = ReadLE16(record, 26);
                        preset.Library = ReadLE32(record, 28);
                        preset.Genre = ReadLE32(record, 32);
                        preset.Morphology = ReadLE32(record, 36);
                        document.Presets.PushBack(std::move(preset));
                    }
                }
                else if (id.Equals(StringView("shdr")))
                {
                    if (size % 46 != 0) { return Fail(error, "invalid shdr size"); }
                    for (SizeType offset = 0; offset < size; offset += 46)
                    {
                        StringView record = data.SubView(offset, 46);
                        Sf2Sample sample;
                        sample.Name = TrimZ(record.SubView(0, 20));
                        sample.Start = ReadLE32(record, 20);
                        sample.End = ReadLE32(record, 24);
                        sample.LoopStart = ReadLE32(record, 28);
                        sample.LoopEnd = ReadLE32(record, 32);
                        sample.SampleRate = ReadLE32(record, 36);
                        sample.OriginalPitch = static_cast<UInt8>(record[40]);
                        sample.PitchCorrection = static_cast<Int8>(record[41]);
                        sample.SampleLink = ReadLE16(record, 42);
                        sample.SampleType = ReadLE16(record, 44);
                        document.Samples.PushBack(std::move(sample));
                    }
                }
            }
            return true;
        }
    };
}  // namespace ASL::Formats
