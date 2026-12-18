#pragma once

// ============================================================================
//  ASL/Formats/AuSound.h
//  Sun/NeXT AU 音频容器读写（.snd）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法参数返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>AU 音频编码类型。</summary>
    enum class AuEncoding : UInt32
    {
        /// <summary>8 位 mu-law 压缩。</summary>
        MuLaw = 1,
        /// <summary>8 位线性 PCM。</summary>
        Pcm8 = 2,
        /// <summary>16 位大端 PCM。</summary>
        Pcm16 = 3,
        /// <summary>24 位大端 PCM。</summary>
        Pcm24 = 4,
        /// <summary>32 位大端 PCM。</summary>
        Pcm32 = 5,
        /// <summary>32 位 IEEE 浮点。</summary>
        Float32 = 6,
        /// <summary>64 位 IEEE 浮点。</summary>
        Float64 = 7
    };

    /// <summary>AU 文件头。</summary>
    struct AuHeader
    {
        /// <summary>音频数据相对文件起始的字节偏移（4 字节对齐，至少 24）。</summary>
        UInt32 DataOffset = 24;
        /// <summary>音频数据字节数；0xFFFFFFFF 表示未知长度。</summary>
        UInt32 DataSize = 0;
        /// <summary>音频编码编号。</summary>
        AuEncoding Encoding = AuEncoding::Pcm16;
        /// <summary>采样率（Hz）。</summary>
        UInt32 SampleRate = 8000;
        /// <summary>声道数。</summary>
        UInt32 Channels = 1;
        /// <summary>注释文本（不含尾部 NUL 填充）。</summary>
        String Annotation;
    };

    /// <summary>AU 音频文档。</summary>
    struct AuDocument
    {
        /// <summary>文件头。</summary>
        AuHeader Header;
        /// <summary>原始音频数据字节。</summary>
        String Data;
    };

    /// <summary>Sun/NeXT AU 音频容器编解码器。</summary>
    class AuSound final
    {
    public:
        /// <summary>解析 AU 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, AuDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 24 || !input.StartsWith(StringView(".snd")))
            {
                return Fail(error, "invalid AU magic");
            }
            AuHeader header;
            header.DataOffset = ReadBE32(input, 4);
            header.DataSize = ReadBE32(input, 8);
            const UInt32 encoding = ReadBE32(input, 12);
            header.SampleRate = ReadBE32(input, 16);
            header.Channels = ReadBE32(input, 20);
            if (header.DataOffset < 24 || header.DataOffset > input.Length())
            {
                return Fail(error, "invalid data offset");
            }
            if (encoding < 1 || encoding > 7)
            {
                return Fail(error, "unsupported encoding");
            }
            header.Encoding = static_cast<AuEncoding>(encoding);
            if (header.SampleRate == 0 || header.Channels == 0)
            {
                return Fail(error, "invalid audio parameters");
            }
            const SizeType annotationLength = static_cast<SizeType>(header.DataOffset) - 24;
            SizeType textLength = annotationLength;
            while (textLength > 0 && input[23 + textLength] == '\0') { --textLength; }
            header.Annotation = String(StringView(input.Data() + 24, textLength));
            String payload;
            if (header.DataSize == 0xFFFFFFFFu)
            {
                payload = String(StringView(input.Data() + header.DataOffset,
                                            input.Length() - header.DataOffset));
                header.DataSize = static_cast<UInt32>(payload.Length());
            }
            else
            {
                if (header.DataOffset + header.DataSize > input.Length())
                {
                    return Fail(error, "truncated audio data");
                }
                payload = String(StringView(input.Data() + header.DataOffset, header.DataSize));
                if (header.DataOffset + header.DataSize != input.Length())
                {
                    return Fail(error, "trailing bytes");
                }
            }
            AuDocument document;
            document.Header = std::move(header);
            document.Data = std::move(payload);
            output = std::move(document);
            return true;
        }

        /// <summary>写出 AU 字节序列；参数非法时返回空串。</summary>
        [[nodiscard]] static String Write(const AuDocument& document)
        {
            const AuHeader& header = document.Header;
            if (header.SampleRate == 0 || header.Channels == 0) { return String(); }
            if (static_cast<UInt32>(header.Encoding) < 1 ||
                static_cast<UInt32>(header.Encoding) > 7) { return String(); }
            SizeType annotationLength = header.Annotation.Length() + 1;
            const SizeType offset = 24 + ((annotationLength + 3) & ~static_cast<SizeType>(3));
            if (offset > 0xFFFFFFFFu || document.Data.Length() > 0xFFFFFFFFu)
            {
                return String();
            }
            String output;
            output.Reserve(offset + document.Data.Length());
            output.Append(String(".snd"));
            AppendBE32(static_cast<UInt32>(offset), output);
            AppendBE32(static_cast<UInt32>(document.Data.Length()), output);
            AppendBE32(static_cast<UInt32>(header.Encoding), output);
            AppendBE32(header.SampleRate, output);
            AppendBE32(header.Channels, output);
            output.Append(header.Annotation);
            output.PushBack('\0');
            while (output.Length() < offset) { output.PushBack('\0'); }
            output.Append(document.Data);
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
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
