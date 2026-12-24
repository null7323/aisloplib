#pragma once

// ============================================================================
//  ASL/Formats/PngChunks.h
//  PNG 块容器读写（IHDR/PLTE/IDAT/IEND/tEXt 等）与 CRC-32 校验
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>PNG 块。</summary>
    struct PngChunk
    {
        /// <summary>4 字符块类型（如 IHDR、IDAT、IEND）。</summary>
        String Type;
        /// <summary>块数据（不含长度、类型与 CRC）。</summary>
        String Data;
    };

    /// <summary>PNG 文档。</summary>
    struct PngDocument
    {
        /// <summary>块列表（按文件顺序）。</summary>
        Collections::List<PngChunk> Chunks;
    };

    /// <summary>PNG 块编解码器。</summary>
    class PngChunks final
    {
    public:
        /// <summary>计算 PNG CRC-32（多项式 0xEDB88320）。</summary>
        [[nodiscard]] static UInt32 Crc32(StringView data)
        {
            UInt32 crc = 0xFFFFFFFFu;
            const SizeType dataLength = data.Length();
            for (SizeType i = 0; i < dataLength; ++i)
            {
                crc ^= static_cast<UInt32>(static_cast<unsigned char>(data[i]));
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc & 1u) != 0 ? (crc >> 1) ^ 0xEDB88320u : (crc >> 1);
                }
            }
            return ~crc;
        }

        /// <summary>解析 PNG 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, PngDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            static const char signature[8] = {
                static_cast<char>(0x89), 'P', 'N', 'G', '\r', '\n',
                static_cast<char>(0x1A), '\n'
            };
            if (input.Length() < 8 ||
                !input.StartsWith(StringView(signature, sizeof(signature))))
            {
                return Fail(error, "invalid PNG signature");
            }
            PngDocument document;
            SizeType pos = 8;
            bool sawHeader = false;
            bool sawEnd = false;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                if (pos + 12 > input.Length())
                {
                    return Fail(error, "truncated chunk header");
                }
                const UInt32 length = ReadBE32(input, pos);
                if (length > 0x7FFFFFFFu || length > input.Length() - pos - 12)
                {
                    return Fail(error, "chunk length overflow");
                }
                PngChunk chunk;
                chunk.Type = String(input.SubView(pos + 4, 4));
                chunk.Data = String(input.SubView(pos + 8, length));
                const UInt32 expected = ReadBE32(input, pos + 8 + length);
                String crcInput;
                crcInput.Append(chunk.Type);
                crcInput.Append(chunk.Data);
                if (Crc32(StringView(crcInput)) != expected)
                {
                    return Fail(error, "CRC mismatch");
                }
                document.Chunks.PushBack(std::move(chunk));
                if (document.Chunks.Count() == 1)
                {
                    if (document.Chunks[0].Type != String("IHDR") ||
                        document.Chunks[0].Data.Length() != 13)
                    {
                        return Fail(error, "invalid IHDR");
                    }
                    sawHeader = true;
                }
                const bool isEnd = document.Chunks.Back().Type == String("IEND");
                pos += 12 + length;
                if (isEnd)
                {
                    sawEnd = true;
                    if (pos != input.Length()) { return Fail(error, "trailing bytes"); }
                    break;
                }
            }
            if (!sawHeader || !sawEnd) { return Fail(error, "missing IHDR or IEND"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 PNG 字节序列（自动计算 CRC）；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const PngDocument& document)
        {
            if (document.Chunks.IsEmpty()) { return String(); }
            if (document.Chunks[0].Type != String("IHDR") ||
                document.Chunks[0].Data.Length() != 13 ||
                document.Chunks.Back().Type != String("IEND") ||
                !document.Chunks.Back().Data.IsEmpty())
            {
                return String();
            }
            static const char signature[8] = {
                static_cast<char>(0x89), 'P', 'N', 'G', '\r', '\n',
                static_cast<char>(0x1A), '\n'
            };
            String output;
            output.Append(String(signature, sizeof(signature)));
            for (SizeType i = 0; i < document.Chunks.Count(); ++i)
            {
                const PngChunk& chunk = document.Chunks[i];
                if (chunk.Type.Length() != 4 ||
                    chunk.Data.Length() > 0x7FFFFFFF)
                {
                    return String();
                }
                AppendBE32(static_cast<UInt32>(chunk.Data.Length()), output);
                output.Append(chunk.Type);
                output.Append(chunk.Data);
                String crcInput;
                crcInput.Append(chunk.Type);
                crcInput.Append(chunk.Data);
                AppendBE32(Crc32(StringView(crcInput)), output);
            }
            return output;
        }

        /// <summary>读取 IHDR 中的宽高（需先成功解析）。</summary>
        [[nodiscard]] static bool ReadDimensions(const PngDocument& document,
                                                UInt32& width, UInt32& height)
        {
            if (document.Chunks.IsEmpty()) { return false; }
            const PngChunk& header = document.Chunks[0];
            if (header.Type != String("IHDR") || header.Data.Length() != 13)
            {
                return false;
            }
            width = ReadBE32(header.Data, 0);
            height = ReadBE32(header.Data, 4);
            return width > 0 && height > 0;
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
