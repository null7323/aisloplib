#pragma once

// ============================================================================
//  ASL/Formats/WavAudio.h
//  RIFF WAVE 音频容器读写（PCM 格式）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>WAVE fmt 块信息。</summary>
    struct WavFormat
    {
        /// <summary>编码格式（1=PCM）。</summary>
        UInt16 FormatTag = 1;
        /// <summary>声道数。</summary>
        UInt16 Channels = 1;
        /// <summary>采样率（Hz）。</summary>
        UInt32 SampleRate = 44100;
        /// <summary>每秒字节数。</summary>
        UInt32 ByteRate = 88200;
        /// <summary>每帧字节对齐数。</summary>
        UInt16 BlockAlign = 2;
        /// <summary>每样本位数（8/16/24/32）。</summary>
        UInt16 BitsPerSample = 16;
    };

    /// <summary>WAVE 音频文档。</summary>
    struct WavDocument
    {
        /// <summary>格式信息。</summary>
        WavFormat Format;
        /// <summary>data 块的原始采样字节。</summary>
        String Data;
    };

    /// <summary>RIFF WAVE 编解码器。</summary>
    class WavAudio final
    {
    public:
        /// <summary>解析 WAVE 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, WavDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 12 || !input.StartsWith(StringView("RIFF")) ||
                !input.SubView(8, 4).Equals(StringView("WAVE")))
            {
                return Fail(error, "invalid WAVE header");
            }
            const UInt32 riffSize = ReadLE32(input, 4);
            if (riffSize < 4 || 8ULL + riffSize > input.Length())
            {
                return Fail(error, "invalid RIFF size");
            }
            const SizeType end = 8 + static_cast<SizeType>(riffSize);
            SizeType pos = 12;
            bool hasFormat = false;
            bool hasData = false;
            WavDocument document;
            while (pos + 8 <= end)
            {
                const StringView id = input.SubView(pos, 4);
                const UInt32 size = ReadLE32(input, pos + 4);
                pos += 8;
                if (size > end - pos) { return Fail(error, "chunk overflow"); }
                if (id.Equals(StringView("fmt ")))
                {
                    if (size < 16) { return Fail(error, "truncated fmt chunk"); }
                    document.Format.FormatTag = ReadLE16(input, pos);
                    document.Format.Channels = ReadLE16(input, pos + 2);
                    document.Format.SampleRate = ReadLE32(input, pos + 4);
                    document.Format.ByteRate = ReadLE32(input, pos + 8);
                    document.Format.BlockAlign = ReadLE16(input, pos + 12);
                    document.Format.BitsPerSample = ReadLE16(input, pos + 14);
                    hasFormat = true;
                }
                else if (id.Equals(StringView("data")))
                {
                    document.Data = String(input.SubView(pos, size));
                    hasData = true;
                }
                pos += size + (size % 2);
                if (pos > end) { return Fail(error, "truncated chunk padding"); }
            }
            if (!hasFormat || !hasData) { return Fail(error, "missing fmt or data chunk"); }
            if (!ValidFormat(document.Format))
            {
                return Fail(error, "invalid PCM format");
            }
            if (document.Data.Length() % document.Format.BlockAlign != 0)
            {
                return Fail(error, "data not aligned to block size");
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 WAVE 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const WavDocument& document)
        {
            if (!ValidFormat(document.Format) ||
                document.Data.Length() % document.Format.BlockAlign != 0)
            {
                return String();
            }
            String output;
            output.Append(String("RIFF"));
            AppendLE32(static_cast<UInt32>(4 + 24 + 8 + document.Data.Length() +
                                           (document.Data.Length() % 2)), output);
            output.Append(String("WAVE"));
            output.Append(String("fmt "));
            AppendLE32(16, output);
            AppendLE16(document.Format.FormatTag, output);
            AppendLE16(document.Format.Channels, output);
            AppendLE32(document.Format.SampleRate, output);
            AppendLE32(document.Format.ByteRate, output);
            AppendLE16(document.Format.BlockAlign, output);
            AppendLE16(document.Format.BitsPerSample, output);
            output.Append(String("data"));
            AppendLE32(static_cast<UInt32>(document.Data.Length()), output);
            output.Append(document.Data);
            if (document.Data.Length() % 2 != 0) { output.PushBack('\0'); }
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ValidFormat(const WavFormat& format)
        {
            if (format.FormatTag != 1 || format.Channels == 0 ||
                format.SampleRate == 0 || format.BitsPerSample != 8 &&
                format.BitsPerSample != 16 && format.BitsPerSample != 24 &&
                format.BitsPerSample != 32)
            {
                return false;
            }
            const UInt32 expectedAlign =
                static_cast<UInt32>(format.Channels) * (format.BitsPerSample / 8);
            if (format.BlockAlign != expectedAlign) { return false; }
            return format.ByteRate == format.SampleRate * expectedAlign;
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

        static void AppendLE16(UInt16 value, String& output)
        {
            output.PushBack(static_cast<char>(value & 0xFFu));
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
        }

        static void AppendLE32(UInt32 value, String& output)
        {
            for (SizeType shift = 0; shift < 32; shift += 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }
    };
}  // namespace ASL::Formats
