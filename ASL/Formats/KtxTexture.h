#pragma once

// ============================================================================
//  ASL/Formats/KtxTexture.h
//  Khronos Texture 1（KTX 11）容器读写
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法纹理返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>KTX1 头部字段。</summary>
    struct KtxHeader
    {
        /// <summary>OpenGL 类型枚举（0 表示无）。</summary>
        UInt32 GlType = 0;
        /// <summary>单类型元素字节数。</summary>
        UInt32 GlTypeSize = 1;
        /// <summary>OpenGL 格式枚举。</summary>
        UInt32 GlFormat = 0;
        /// <summary>OpenGL 内部格式枚举。</summary>
        UInt32 GlInternalFormat = 0;
        /// <summary>OpenGL 基础内部格式枚举。</summary>
        UInt32 GlBaseInternalFormat = 0;
        /// <summary>像素宽度。</summary>
        UInt32 PixelWidth = 0;
        /// <summary>像素高度（1D 为 0）。</summary>
        UInt32 PixelHeight = 0;
        /// <summary>像素深度（2D 为 0）。</summary>
        UInt32 PixelDepth = 0;
        /// <summary>数组元素数（非数组为 0）。</summary>
        UInt32 NumberOfArrayElements = 0;
        /// <summary>立方体面数（非立方体为 0）。</summary>
        UInt32 NumberOfFaces = 0;
        /// <summary>mipmap 级数（含基础级，0 视为 1）。</summary>
        UInt32 NumberOfMipmapLevels = 1;
    };

    /// <summary>KTX 键值对元数据。</summary>
    struct KtxKeyValue
    {
        /// <summary>键名（不含 NUL）。</summary>
        String Key;
        /// <summary>值文本。</summary>
        String Value;
    };

    /// <summary>KTX mip 级图像数据。</summary>
    struct KtxLevel
    {
        /// <summary>该级图像字节（不含 4 字节长度前缀）。</summary>
        String Data;
    };

    /// <summary>KTX1 纹理文档。</summary>
    struct KtxDocument
    {
        /// <summary>纹理头。</summary>
        KtxHeader Header;
        /// <summary>键值元数据。</summary>
        Collections::List<KtxKeyValue> Metadata;
        /// <summary>按尺寸递减排列的 mip 级。</summary>
        Collections::List<KtxLevel> Levels;
    };

    /// <summary>KTX 1 纹理编解码器。</summary>
    class KtxTexture final
    {
    public:
        /// <summary>解析 KTX1 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, KtxDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            static const char identifier[12] = {
                static_cast<char>(0xAB), 'K', 'T', 'X', ' ', '1', '1',
                static_cast<char>(0xBB), '\r', '\n', static_cast<char>(0x1A), '\n'
            };
            if (input.Length() < 64 ||
                !input.StartsWith(StringView(identifier, sizeof(identifier))) ||
                ReadLE32(input, 12) != 0x04030201u)
            {
                return Fail(error, "invalid KTX identifier or endianness");
            }
            KtxHeader header;
            header.GlType = ReadLE32(input, 16);
            header.GlTypeSize = ReadLE32(input, 20);
            header.GlFormat = ReadLE32(input, 24);
            header.GlInternalFormat = ReadLE32(input, 28);
            header.GlBaseInternalFormat = ReadLE32(input, 32);
            header.PixelWidth = ReadLE32(input, 36);
            header.PixelHeight = ReadLE32(input, 40);
            header.PixelDepth = ReadLE32(input, 44);
            header.NumberOfArrayElements = ReadLE32(input, 48);
            header.NumberOfFaces = ReadLE32(input, 52);
            header.NumberOfMipmapLevels = ReadLE32(input, 56);
            const UInt32 kvBytes = ReadLE32(input, 60);
            if (header.PixelWidth == 0 || header.GlTypeSize == 0)
            {
                return Fail(error, "invalid texture dimensions");
            }
            if (header.NumberOfFaces != 0 && header.NumberOfFaces != 6)
            {
                return Fail(error, "invalid face count");
            }
            const UInt64 kvStart = 64;
            if (kvStart + kvBytes > input.Length())
            {
                return Fail(error, "truncated metadata");
            }
            KtxDocument document;
            document.Header = header;
            SizeType pos = 64;
            const SizeType kvEnd = pos + kvBytes;
            while (pos < kvEnd)
            {
                if (pos + 4 > kvEnd) { return Fail(error, "truncated key size"); }
                const UInt32 keySize = ReadLE32(input, pos);
                pos += 4;
                if (keySize == 0 || keySize > kvEnd - pos ||
                    input[pos + keySize - 1] != '\0')
                {
                    return Fail(error, "invalid key");
                }
                KtxKeyValue entry;
                entry.Key = String(StringView(input.Data() + pos, keySize - 1));
                pos += keySize;
                if (pos + 4 > kvEnd) { return Fail(error, "truncated value size"); }
                const UInt32 valueSize = ReadLE32(input, pos);
                pos += 4;
                if (valueSize > kvEnd - pos) { return Fail(error, "truncated value"); }
                entry.Value = String(StringView(input.Data() + pos, valueSize));
                pos += valueSize;
                const SizeType pad = (4 - (pos % 4)) % 4;
                if (pos + pad > kvEnd) { return Fail(error, "truncated metadata padding"); }
                pos += pad;
                document.Metadata.PushBack(std::move(entry));
            }
            const UInt32 levels = header.NumberOfMipmapLevels == 0
                ? 1 : header.NumberOfMipmapLevels;
            for (UInt32 level = 0; level < levels; ++level)
            {
                if (pos + 4 > input.Length()) { return Fail(error, "missing image size"); }
                const UInt32 imageSize = ReadLE32(input, pos);
                pos += 4;
                if (imageSize > input.Length() - pos)
                {
                    return Fail(error, "truncated image data");
                }
                KtxLevel image;
                image.Data = String(StringView(input.Data() + pos, imageSize));
                document.Levels.PushBack(std::move(image));
                pos += imageSize;
                if (level + 1 < levels)
                {
                    const SizeType pad = (4 - (pos % 4)) % 4;
                    if (pos + pad > input.Length())
                    {
                        return Fail(error, "truncated image padding");
                    }
                    pos += pad;
                }
            }
            if (pos != input.Length()) { return Fail(error, "trailing bytes"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 KTX1 字节序列；非法纹理返回空串。</summary>
        [[nodiscard]] static String Write(const KtxDocument& document)
        {
            const KtxHeader& header = document.Header;
            if (header.PixelWidth == 0 || header.GlTypeSize == 0 ||
                document.Levels.IsEmpty() || header.NumberOfFaces > 6)
            {
                return String();
            }
            String kv;
            for (SizeType i = 0; i < document.Metadata.Count(); ++i)
            {
                const KtxKeyValue& entry = document.Metadata[i];
                if (entry.Key.IsEmpty() || entry.Key.Contains(StringView("\0", 1)))
                {
                    return String();
                }
                AppendLE32(static_cast<UInt32>(entry.Key.Length() + 1), kv);
                kv.Append(entry.Key);
                kv.PushBack('\0');
                AppendLE32(static_cast<UInt32>(entry.Value.Length()), kv);
                kv.Append(entry.Value);
                while (kv.Length() % 4 != 0) { kv.PushBack('\0'); }
            }
            String output;
            static const char identifier[12] = {
                static_cast<char>(0xAB), 'K', 'T', 'X', ' ', '1', '1',
                static_cast<char>(0xBB), '\r', '\n', static_cast<char>(0x1A), '\n'
            };
            output.Append(String(identifier, sizeof(identifier)));
            AppendLE32(0x04030201u, output);
            AppendLE32(header.GlType, output);
            AppendLE32(header.GlTypeSize, output);
            AppendLE32(header.GlFormat, output);
            AppendLE32(header.GlInternalFormat, output);
            AppendLE32(header.GlBaseInternalFormat, output);
            AppendLE32(header.PixelWidth, output);
            AppendLE32(header.PixelHeight, output);
            AppendLE32(header.PixelDepth, output);
            AppendLE32(header.NumberOfArrayElements, output);
            AppendLE32(header.NumberOfFaces, output);
            AppendLE32(static_cast<UInt32>(document.Levels.Count()), output);
            AppendLE32(static_cast<UInt32>(kv.Length()), output);
            output.Append(kv);
            for (SizeType i = 0; i < document.Levels.Count(); ++i)
            {
                const String& data = document.Levels[i].Data;
                AppendLE32(static_cast<UInt32>(data.Length()), output);
                output.Append(data);
                if (i + 1 < document.Levels.Count())
                {
                    while (output.Length() % 4 != 0) { output.PushBack('\0'); }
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

        [[nodiscard]] static UInt32 ReadLE32(StringView input, SizeType offset)
        {
            return static_cast<UInt32>(static_cast<unsigned char>(input[offset])) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 8) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3])) << 24);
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
