#pragma once

// ============================================================================
//  ASL/Formats/GifImage.h
//  GIF87a/89a 图像读写，含 LZW 编解码与扩展块/多帧支持
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <unordered_map>

namespace ASL::Formats
{
    /// <summary>GIF 扩展块。</summary>
    struct GifExtension
    {
        /// <summary>扩展标签（0xF9 图形控制，0xFF 应用，0xFE 注释）。</summary>
        UInt8 Label = 0;
        /// <summary>扩展子块负载（不含子块长度字节与终止 0）。</summary>
        String Data;
    };

    /// <summary>GIF 单帧图像。</summary>
    struct GifFrame
    {
        /// <summary>帧左偏移。</summary>
        UInt16 Left = 0;
        /// <summary>帧上偏移。</summary>
        UInt16 Top = 0;
        /// <summary>帧宽度。</summary>
        UInt16 Width = 0;
        /// <summary>帧高度。</summary>
        UInt16 Height = 0;
        /// <summary>描述符打包位（局部色表、隔行等）。</summary>
        UInt8 Packed = 0;
        /// <summary>LZW 最小代码位数（2..8）。</summary>
        UInt8 LzwMinCodeSize = 8;
        /// <summary>局部颜色表原始字节。</summary>
        String LocalColorTable;
        /// <summary>解码后的调色板索引序列（Width * Height 字节）。</summary>
        String Indices;
    };

    /// <summary>GIF 文档。</summary>
    struct GifDocument
    {
        /// <summary>版本标识（GIF87a 或 GIF89a）。</summary>
        String Version = String("GIF89a");
        /// <summary>逻辑屏幕宽度。</summary>
        UInt16 Width = 0;
        /// <summary>逻辑屏幕高度。</summary>
        UInt16 Height = 0;
        /// <summary>逻辑屏幕打包位。</summary>
        UInt8 Packed = 0;
        /// <summary>背景色索引。</summary>
        UInt8 Background = 0;
        /// <summary>像素宽高比。</summary>
        UInt8 AspectRatio = 0;
        /// <summary>全局颜色表原始字节。</summary>
        String GlobalColorTable;
        /// <summary>扩展块列表。</summary>
        Collections::List<GifExtension> Extensions;
        /// <summary>帧列表。</summary>
        Collections::List<GifFrame> Frames;
    };

    /// <summary>GIF 编解码器。</summary>
    class GifImage final
    {
    public:
        /// <summary>解码 GIF LZW 子块负载；失败时写入 error。</summary>
        [[nodiscard]] static bool LzwDecode(StringView data, UInt8 minCodeSize,
                                            SizeType expectedPixels, String& output,
                                            String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (minCodeSize < 2 || minCodeSize > 8)
            {
                return Fail(error, "invalid LZW min code size");
            }
            const Int32 clearCode = 1 << minCodeSize;
            const Int32 endCode = clearCode + 1;
            Int32 codeSize = minCodeSize + 1;
            Int32 nextCode = endCode + 1;
            Collections::List<String> table;
            for (Int32 i = 0; i < clearCode; ++i)
            {
                String entry(1, static_cast<char>(i));
                table.PushBack(std::move(entry));
            }
            table.PushBack(String());
            table.PushBack(String());
            String previous;
            String result;
            UInt32 bitBuffer = 0;
            int bitCount = 0;
            SizeType pos = 0;
            bool ended = false;
            while (!ended)
            {
                while (bitCount < codeSize)
                {
                    if (pos >= data.Length()) { return Fail(error, "truncated LZW stream"); }
                    bitBuffer |= static_cast<UInt32>(static_cast<unsigned char>(data[pos++]))
                                 << bitCount;
                    bitCount += 8;
                }
                const Int32 code = static_cast<Int32>(bitBuffer & ((1u << codeSize) - 1));
                bitBuffer >>= codeSize;
                bitCount -= codeSize;
                if (code == clearCode)
                {
                    codeSize = minCodeSize + 1;
                    nextCode = endCode + 1;
                    while (table.Count() > static_cast<SizeType>(endCode + 1))
                    {
                        table.RemoveAt(static_cast<Int32>(table.Count() - 1));
                    }
                    previous = String();
                    continue;
                }
                if (code == endCode) { ended = true; break; }
                String entry;
                if (code < static_cast<Int32>(table.Count()) && !table[code].IsEmpty())
                {
                    entry = table[code];
                }
                else if (code == nextCode && !previous.IsEmpty())
                {
                    entry = previous + String(1, previous[0]);
                }
                else
                {
                    return Fail(error, "invalid LZW code");
                }
                result.Append(entry);
                if (!previous.IsEmpty() && nextCode < 4096)
                {
                    table.PushBack(previous + String(1, entry[0]));
                    ++nextCode;
                    if (nextCode == (1 << codeSize) && codeSize < 12)
                    {
                        ++codeSize;
                    }
                }
                previous = std::move(entry);
                if (result.Length() > expectedPixels + 1)
                {
                    return Fail(error, "LZW output overflow");
                }
            }
            if (result.Length() != expectedPixels)
            {
                return Fail(error, "decoded pixel count mismatch");
            }
            output = std::move(result);
            return true;
        }

        /// <summary>将调色板索引编码为 GIF LZW 子块负载。</summary>
        [[nodiscard]] static String LzwEncode(StringView indices, UInt8 minCodeSize)
        {
            if (minCodeSize < 2 || minCodeSize > 8) { return String(); }
            const Int32 clearCode = 1 << minCodeSize;
            const Int32 endCode = clearCode + 1;
            Int32 codeSize = minCodeSize + 1;
            Int32 nextCode = endCode + 1;
            std::unordered_map<UInt32, Int32> dict;
            String bits;
            UInt32 bitBuffer = 0;
            int bitCount = 0;
            auto emit = [&](Int32 code)
            {
                bitBuffer |= static_cast<UInt32>(code) << bitCount;
                bitCount += codeSize;
                while (bitCount >= 8)
                {
                    bits.PushBack(static_cast<char>(bitBuffer & 0xFFu));
                    bitBuffer >>= 8;
                    bitCount -= 8;
                }
            };
            emit(clearCode);
            if (!indices.IsEmpty())
            {
                Int32 prefix = static_cast<unsigned char>(indices[0]);
                for (SizeType i = 1; i < indices.Length(); ++i)
                {
                    const Int32 value = static_cast<unsigned char>(indices[i]);
                    const UInt32 key = (static_cast<UInt32>(prefix) << 8) |
                                       static_cast<UInt32>(value);
                    const auto found = dict.find(key);
                    if (found != dict.end())
                    {
                        prefix = found->second;
                        continue;
                    }
                    emit(prefix);
                    if (nextCode < 4096)
                    {
                        dict.emplace(key, nextCode++);
                        if (nextCode == (1 << codeSize) + 1 && codeSize < 12)
                        {
                            ++codeSize;
                        }
                    }
                    else
                    {
                        emit(clearCode);
                        dict.clear();
                        codeSize = minCodeSize + 1;
                        nextCode = endCode + 1;
                    }
                    prefix = value;
                }
                emit(prefix);
            }
            emit(endCode);
            if (bitCount > 0)
            {
                bits.PushBack(static_cast<char>(bitBuffer & 0xFFu));
            }
            return bits;
        }

        /// <summary>解析 GIF 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, GifDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 13 ||
                (!input.StartsWith(StringView("GIF87a")) &&
                 !input.StartsWith(StringView("GIF89a"))))
            {
                return Fail(error, "invalid GIF header");
            }
            GifDocument document;
            document.Version = String(input.SubView(0, 6));
            document.Width = ReadLE16(input, 6);
            document.Height = ReadLE16(input, 8);
            document.Packed = static_cast<UInt8>(input[10]);
            document.Background = static_cast<UInt8>(input[11]);
            document.AspectRatio = static_cast<UInt8>(input[12]);
            if (document.Width == 0 || document.Height == 0)
            {
                return Fail(error, "invalid canvas size");
            }
            SizeType pos = 13;
            if ((document.Packed & 0x80u) != 0)
            {
                const SizeType size = 3ULL * (1ULL << ((document.Packed & 7u) + 1));
                if (pos + size > input.Length()) { return Fail(error, "truncated palette"); }
                document.GlobalColorTable = String(input.SubView(pos, size));
                pos += size;
            }
            for (;;)
            {
                if (pos >= input.Length()) { return Fail(error, "missing trailer"); }
                const UInt8 introducer = static_cast<UInt8>(input[pos++]);
                if (introducer == 0x3B)
                {
                    if (pos != input.Length()) { return Fail(error, "trailing bytes"); }
                    output = std::move(document);
                    return true;
                }
                if (introducer == 0x21)
                {
                    if (pos >= input.Length()) { return Fail(error, "missing extension label"); }
                    GifExtension extension;
                    extension.Label = static_cast<UInt8>(input[pos++]);
                    if (!ReadSubBlocks(input, pos, extension.Data, error)) { return false; }
                    document.Extensions.PushBack(std::move(extension));
                    continue;
                }
                if (introducer == 0x2C)
                {
                    if (pos + 9 > input.Length()) { return Fail(error, "truncated frame"); }
                    GifFrame frame;
                    frame.Left = ReadLE16(input, pos);
                    frame.Top = ReadLE16(input, pos + 2);
                    frame.Width = ReadLE16(input, pos + 4);
                    frame.Height = ReadLE16(input, pos + 6);
                    frame.Packed = static_cast<UInt8>(input[pos + 8]);
                    pos += 9;
                    if (frame.Width == 0 || frame.Height == 0)
                    {
                        return Fail(error, "invalid frame size");
                    }
                    if ((frame.Packed & 0x80u) != 0)
                    {
                        const SizeType size = 3ULL * (1ULL << ((frame.Packed & 7u) + 1));
                        if (pos + size > input.Length())
                        {
                            return Fail(error, "truncated local palette");
                        }
                        frame.LocalColorTable = String(input.SubView(pos, size));
                        pos += size;
                    }
                    if (pos >= input.Length()) { return Fail(error, "missing LZW size"); }
                    frame.LzwMinCodeSize = static_cast<UInt8>(input[pos++]);
                    String compressed;
                    if (!ReadSubBlocks(input, pos, compressed, error)) { return false; }
                    const SizeType expected =
                        static_cast<SizeType>(frame.Width) * frame.Height;
                    if (!LzwDecode(StringView(compressed), frame.LzwMinCodeSize,
                                   expected, frame.Indices, error))
                    {
                        return false;
                    }
                    document.Frames.PushBack(std::move(frame));
                    continue;
                }
                return Fail(error, "unknown GIF block");
            }
        }

        /// <summary>写出 GIF 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const GifDocument& document)
        {
            if (document.Version != String("GIF87a") &&
                document.Version != String("GIF89a"))
            {
                return String();
            }
            if (document.Width == 0 || document.Height == 0) { return String(); }
            const SizeType globalSize = (document.Packed & 0x80u) != 0
                ? 3ULL * (1ULL << ((document.Packed & 7u) + 1)) : 0;
            if (document.GlobalColorTable.Length() != globalSize) { return String(); }
            String output;
            output.Append(document.Version);
            AppendLE16(output, document.Width);
            AppendLE16(output, document.Height);
            output.PushBack(static_cast<char>(document.Packed));
            output.PushBack(static_cast<char>(document.Background));
            output.PushBack(static_cast<char>(document.AspectRatio));
            output.Append(document.GlobalColorTable);
            for (SizeType i = 0; i < document.Extensions.Count(); ++i)
            {
                output.PushBack(0x21);
                output.PushBack(static_cast<char>(document.Extensions[i].Label));
                WriteSubBlocks(document.Extensions[i].Data, output);
            }
            for (SizeType i = 0; i < document.Frames.Count(); ++i)
            {
                const GifFrame& frame = document.Frames[i];
                if (frame.Width == 0 || frame.Height == 0 ||
                    frame.LzwMinCodeSize < 2 || frame.LzwMinCodeSize > 8)
                {
                    return String();
                }
                const SizeType localSize = (frame.Packed & 0x80u) != 0
                    ? 3ULL * (1ULL << ((frame.Packed & 7u) + 1)) : 0;
                if (frame.LocalColorTable.Length() != localSize ||
                    frame.Indices.Length() !=
                        static_cast<SizeType>(frame.Width) * frame.Height)
                {
                    return String();
                }
                output.PushBack(0x2C);
                AppendLE16(output, frame.Left);
                AppendLE16(output, frame.Top);
                AppendLE16(output, frame.Width);
                AppendLE16(output, frame.Height);
                output.PushBack(static_cast<char>(frame.Packed));
                output.Append(frame.LocalColorTable);
                output.PushBack(static_cast<char>(frame.LzwMinCodeSize));
                WriteSubBlocks(LzwEncode(StringView(frame.Indices),
                                         frame.LzwMinCodeSize), output);
            }
            output.PushBack(0x3B);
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

        static void AppendLE16(String& output, UInt16 value)
        {
            output.PushBack(static_cast<char>(value & 0xFFu));
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
        }

        [[nodiscard]] static bool ReadSubBlocks(StringView input, SizeType& pos,
                                                String& output, String* error)
        {
            String data;
            for (;;)
            {
                if (pos >= input.Length()) { return Fail(error, "truncated sub-block"); }
                const UInt8 size = static_cast<UInt8>(input[pos++]);
                if (size == 0) { break; }
                if (size > input.Length() - pos)
                {
                    return Fail(error, "sub-block overflow");
                }
                data.Append(String(input.SubView(pos, size)));
                pos += size;
            }
            output = std::move(data);
            return true;
        }

        static void WriteSubBlocks(StringView data, String& output)
        {
            SizeType pos = 0;
            const SizeType dataLength = data.Length();
            while (pos < dataLength)
            {
                const SizeType chunk = data.Length() - pos > 255 ? 255 : data.Length() - pos;
                output.PushBack(static_cast<char>(chunk));
                output.Append(String(data.SubView(pos, chunk)));
                pos += chunk;
            }
            output.PushBack('\0');
        }
    };
}  // namespace ASL::Formats
