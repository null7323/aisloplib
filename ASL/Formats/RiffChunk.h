#pragma once

// ============================================================================
//  ASL/Formats/RiffChunk.h
//  RIFF / RIFX 通用块容器读写（含 LIST 递归与偶数字节填充）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>RIFF 块（数据或 LIST 容器）。</summary>
    struct RiffNode
    {
        /// <summary>4 字符块标识。</summary>
        String Id;
        /// <summary>是否为 LIST 容器。</summary>
        bool IsList = false;
        /// <summary>LIST 的表类型（如 INFO、pdta）。</summary>
        String ListType;
        /// <summary>非 LIST 块的原始数据。</summary>
        String Data;
        /// <summary>LIST 块的子节点。</summary>
        Collections::List<RiffNode> Children;
    };

    /// <summary>RIFF / RIFX 文档。</summary>
    struct RiffDocument
    {
        /// <summary>表单类型（如 WAVE、sfbk、AVI）。</summary>
        String FormType;
        /// <summary>是否使用大端 RIFX 字节序。</summary>
        bool BigEndian = false;
        /// <summary>顶层块列表。</summary>
        Collections::List<RiffNode> Chunks;
    };

    /// <summary>RIFF 容器编解码器。</summary>
    class RiffChunk final
    {
    public:
        /// <summary>解析 RIFF/RIFX 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, RiffDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 12 ||
                (!input.StartsWith(StringView("RIFF")) &&
                 !input.StartsWith(StringView("RIFX"))))
            {
                return Fail(error, "invalid RIFF magic");
            }
            const bool bigEndian = input.StartsWith(StringView("RIFX"));
            const UInt32 size = Read32(input, 4, bigEndian);
            if (size < 4 || 8ULL + size > input.Length())
            {
                return Fail(error, "invalid RIFF size");
            }
            RiffDocument document;
            document.BigEndian = bigEndian;
            document.FormType = String(input.SubView(8, 4));
            SizeType pos = 12;
            const SizeType end = 8 + static_cast<SizeType>(size);
            if (!ParseChildren(input, pos, end, document.Chunks, bigEndian, error, 0))
            {
                return false;
            }
            if (pos != end) { return Fail(error, "trailing bytes in RIFF"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 RIFF/RIFX 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const RiffDocument& document)
        {
            if (document.FormType.Length() != 4) { return String(); }
            String body = String(document.FormType);
            for (SizeType i = 0; i < document.Chunks.Count(); ++i)
            {
                if (!WriteNode(document.Chunks[i], document.BigEndian, body))
                {
                    return String();
                }
            }
            String output;
            output.Append(String(document.BigEndian ? "RIFX" : "RIFF"));
            Append32(static_cast<UInt32>(body.Length()), document.BigEndian, output);
            output.Append(body);
            return output;
        }

    private:
        static constexpr SizeType MaxDepth = 64;

        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt32 Read32(StringView input, SizeType offset,
                                           bool bigEndian)
        {
            if (bigEndian)
            {
                return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                       (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                       (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                       static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
            }
            return static_cast<UInt32>(static_cast<unsigned char>(input[offset])) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 8) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3])) << 24);
        }

        static void Append32(UInt32 value, bool bigEndian, String& output)
        {
            if (bigEndian)
            {
                for (SizeType shift = 24; ; shift -= 8)
                {
                    output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                    if (shift == 0) { break; }
                }
            }
            else
            {
                for (SizeType shift = 0; shift < 32; shift += 8)
                {
                    output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                }
            }
        }

        [[nodiscard]] static bool ParseChildren(StringView input, SizeType& pos,
                                                SizeType end,
                                                Collections::List<RiffNode>& out,
                                                bool bigEndian, String* error,
                                                SizeType depth)
        {
            if (depth > MaxDepth) { return Fail(error, "nesting too deep"); }
            while (pos < end)
            {
                if (end - pos < 8) { return Fail(error, "truncated chunk header"); }
                RiffNode node;
                node.Id = String(input.SubView(pos, 4));
                const UInt32 size = Read32(input, pos + 4, bigEndian);
                pos += 8;
                if (size > end - pos) { return Fail(error, "chunk overflow"); }
                const SizeType bodyEnd = pos + size;
                if (node.Id == StringView("LIST"))
                {
                    if (size < 4) { return Fail(error, "truncated LIST type"); }
                    node.IsList = true;
                    node.ListType = String(input.SubView(pos, 4));
                    pos += 4;
                    if (!ParseChildren(input, pos, bodyEnd, node.Children, bigEndian,
                                       error, depth + 1))
                    {
                        return false;
                    }
                }
                else
                {
                    node.Data = String(input.SubView(pos, size));
                    pos = bodyEnd;
                }
                const SizeType pad = size % 2;
                if (pos + pad > end) { return Fail(error, "truncated chunk padding"); }
                pos += pad;
                out.PushBack(std::move(node));
            }
            return true;
        }

        [[nodiscard]] static bool WriteNode(const RiffNode& node, bool bigEndian,
                                            String& output)
        {
            if (node.Id.Length() != 4) { return false; }
            String body;
            if (node.IsList)
            {
                if (node.ListType.Length() != 4) { return false; }
                body.Append(node.ListType);
                for (SizeType i = 0; i < node.Children.Count(); ++i)
                {
                    if (!WriteNode(node.Children[i], bigEndian, body)) { return false; }
                }
            }
            else
            {
                body = node.Data;
            }
            output.Append(node.Id);
            Append32(static_cast<UInt32>(body.Length()), bigEndian, output);
            output.Append(body);
            if (body.Length() % 2 != 0) { output.PushBack('\0'); }
            return true;
        }
    };
}  // namespace ASL::Formats
