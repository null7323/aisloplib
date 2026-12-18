#pragma once

// ============================================================================
//  ASL/Formats/MachOFile.h
//  Mach-O 可执行文件与 Universal（Fat）容器读写
//
//  支持：32/64 位薄 Mach-O 头、Fat 头、LC_SEGMENT_64/LC_SEGMENT/LC_SYMTAB/LC_UUID。
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Mach-O 段头。</summary>
    struct MachOSegment
    {
        /// <summary>段名称（最多 16 字节）。</summary>
        String Name;
        /// <summary>虚拟地址。</summary>
        UInt64 VirtualAddress = 0;
        /// <summary>虚拟大小。</summary>
        UInt64 VirtualSize = 0;
        /// <summary>文件偏移。</summary>
        UInt64 FileOffset = 0;
        /// <summary>文件中大小。</summary>
        UInt64 FileSize = 0;
        /// <summary>最大内存保护。</summary>
        UInt32 MaxProtection = 0;
        /// <summary>初始内存保护。</summary>
        UInt32 InitialProtection = 0;
    };

    /// <summary>Mach-O 加载命令。</summary>
    struct MachOCommand
    {
        /// <summary>命令编号（LC_SEGMENT_64=0x19，LC_SYMTAB=0x2，LC_UUID=0x1b）。</summary>
        UInt32 Command = 0;
        /// <summary>命令总字节数（4 或 8 字节对齐）。</summary>
        UInt32 CommandSize = 0;
        /// <summary>段信息（仅段命令使用）。</summary>
        MachOSegment Segment;
        /// <summary>UUID 字节（仅 LC_UUID 使用）。</summary>
        String Uuid;
        /// <summary>符号表偏移与数量（仅 LC_SYMTAB 使用）。</summary>
        UInt32 SymbolOffset = 0;
        /// <summary>符号个数。</summary>
        UInt32 SymbolCount = 0;
        /// <summary>字符串表偏移。</summary>
        UInt32 StringOffset = 0;
        /// <summary>字符串表大小。</summary>
        UInt32 StringSize = 0;
    };

    /// <summary>单个 Mach-O 切片（架构镜像）。</summary>
    struct MachOSlice
    {
        /// <summary>CPU 类型。</summary>
        Int32 CpuType = 0;
        /// <summary>CPU 子类型。</summary>
        Int32 CpuSubtype = 0;
        /// <summary>文件类型（2=可执行，6=动态库）。</summary>
        UInt32 FileType = 2;
        /// <summary>加载命令标志。</summary>
        UInt32 Flags = 0;
        /// <summary>是否为 64 位头。</summary>
        bool Is64Bit = true;
        /// <summary>加载命令列表。</summary>
        Collections::List<MachOCommand> Commands;
    };

    /// <summary>Mach-O（含 Fat）文档。</summary>
    struct MachODocument
    {
        /// <summary>架构切片列表。</summary>
        Collections::List<MachOSlice> Slices;
    };

    /// <summary>Mach-O / Fat 二进制编解码器。</summary>
    class MachOFile final
    {
    public:
        /// <summary>解析 Mach-O 或 Fat 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, MachODocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 28) { return Fail(error, "truncated header"); }
            const UInt32 magic = ReadBE32(input, 0);
            MachODocument document;
            if (magic == 0xCAFEBABEu || magic == 0xBEBAFECAu)
            {
                const UInt32 count = ReadBE32(input, 4);
                if (count == 0 || count > 64 || input.Length() < 8 + count * 20)
                {
                    return Fail(error, "invalid fat arch count");
                }
                for (UInt32 i = 0; i < count; ++i)
                {
                    const SizeType off = 8 + static_cast<SizeType>(i) * 20;
                    MachOSlice slice;
                    slice.CpuType = static_cast<Int32>(ReadBE32(input, off));
                    slice.CpuSubtype = static_cast<Int32>(ReadBE32(input, off + 4));
                    const UInt32 sliceOffset = ReadBE32(input, off + 8);
                    const UInt32 sliceSize = ReadBE32(input, off + 12);
                    if (sliceOffset > input.Length() ||
                        sliceSize > input.Length() - sliceOffset)
                    {
                        return Fail(error, "fat slice out of bounds");
                    }
                    if (!ParseThin(input.SubView(sliceOffset, sliceSize), slice, error))
                    {
                        return false;
                    }
                    document.Slices.PushBack(std::move(slice));
                }
            }
            else
            {
                MachOSlice slice;
                if (!ParseThin(input, slice, error)) { return false; }
                document.Slices.PushBack(std::move(slice));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Mach-O 字节序列；多切片输出 Fat 容器。</summary>
        [[nodiscard]] static String Write(const MachODocument& document)
        {
            if (document.Slices.IsEmpty()) { return String(); }
            if (document.Slices.Count() == 1)
            {
                return WriteThin(document.Slices[0]);
            }
            String header;
            AppendBE32(0xCAFEBABEu, header);
            AppendBE32(static_cast<UInt32>(document.Slices.Count()), header);
            String body;
            UInt32 offset = static_cast<UInt32>(8 + document.Slices.Count() * 20);
            for (SizeType i = 0; i < document.Slices.Count(); ++i)
            {
                const String thin = WriteThin(document.Slices[i]);
                if (thin.IsEmpty()) { return String(); }
                const SizeType pad = (8 - (body.Length() % 8)) % 8;
                body.Append(String(pad, '\0'));
                offset += static_cast<UInt32>(pad);
                AppendBE32(static_cast<UInt32>(document.Slices[i].CpuType), header);
                AppendBE32(static_cast<UInt32>(document.Slices[i].CpuSubtype), header);
                AppendBE32(offset, header);
                AppendBE32(static_cast<UInt32>(thin.Length()), header);
                AppendBE32(12, header);
                body.Append(thin);
                offset += static_cast<UInt32>(thin.Length());
            }
            header.Append(body);
            return header;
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

        [[nodiscard]] static UInt32 ReadLE32(StringView input, SizeType offset)
        {
            return static_cast<UInt32>(static_cast<unsigned char>(input[offset])) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 8) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3])) << 24);
        }

        [[nodiscard]] static UInt64 ReadLE64(StringView input, SizeType offset)
        {
            return static_cast<UInt64>(ReadLE32(input, offset)) |
                   (static_cast<UInt64>(ReadLE32(input, offset + 4)) << 32);
        }

        static void AppendBE32(UInt32 value, String& output)
        {
            for (SizeType shift = 24; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }

        static void AppendLE32(UInt32 value, String& output)
        {
            for (SizeType shift = 0; shift < 32; shift += 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        static void AppendLE64(UInt64 value, String& output)
        {
            AppendLE32(static_cast<UInt32>(value & 0xFFFFFFFFu), output);
            AppendLE32(static_cast<UInt32>(value >> 32), output);
        }

        [[nodiscard]] static bool ParseThin(StringView input, MachOSlice& slice,
                                            String* error)
        {
            if (input.Length() < 28) { return Fail(error, "truncated Mach-O header"); }
            const UInt32 magic = ReadLE32(input, 0);
            if (magic != 0xFEEDFACFu && magic != 0xFEEDFACEu)
            {
                return Fail(error, "invalid Mach-O magic");
            }
            slice.Is64Bit = magic == 0xFEEDFACFu;
            const SizeType headerSize = slice.Is64Bit ? 32 : 28;
            if (input.Length() < headerSize) { return Fail(error, "truncated header"); }
            slice.CpuType = static_cast<Int32>(ReadLE32(input, 4));
            slice.CpuSubtype = static_cast<Int32>(ReadLE32(input, 8));
            slice.FileType = ReadLE32(input, 12);
            const UInt32 ncmds = ReadLE32(input, 16);
            const UInt32 sizeofcmds = ReadLE32(input, 20);
            slice.Flags = ReadLE32(input, 24);
            if (static_cast<UInt64>(headerSize) + sizeofcmds > input.Length())
            {
                return Fail(error, "load commands overflow");
            }
            SizeType pos = headerSize;
            for (UInt32 i = 0; i < ncmds; ++i)
            {
                if (pos + 8 > headerSize + sizeofcmds)
                {
                    return Fail(error, "truncated load command");
                }
                MachOCommand command;
                command.Command = ReadLE32(input, pos);
                command.CommandSize = ReadLE32(input, pos + 4);
                if (command.CommandSize < 8 ||
                    command.CommandSize > headerSize + sizeofcmds - pos)
                {
                    return Fail(error, "invalid load command size");
                }
                const StringView body = input.SubView(pos + 8, command.CommandSize - 8);
                if (command.Command == 0x19 && body.Length() >= 64)
                {
                    command.Segment.Name = TrimZ(body.SubView(0, 16));
                    command.Segment.VirtualAddress = ReadLE64(body, 16);
                    command.Segment.VirtualSize = ReadLE64(body, 24);
                    command.Segment.FileOffset = ReadLE64(body, 32);
                    command.Segment.FileSize = ReadLE64(body, 40);
                    command.Segment.MaxProtection = ReadLE32(body, 48);
                    command.Segment.InitialProtection = ReadLE32(body, 52);
                }
                else if (command.Command == 0x01 && body.Length() >= 40)
                {
                    command.Segment.Name = TrimZ(body.SubView(0, 16));
                    command.Segment.VirtualAddress = ReadLE32(body, 16);
                    command.Segment.VirtualSize = ReadLE32(body, 20);
                    command.Segment.FileOffset = ReadLE32(body, 24);
                    command.Segment.FileSize = ReadLE32(body, 28);
                    command.Segment.MaxProtection = ReadLE32(body, 32);
                    command.Segment.InitialProtection = ReadLE32(body, 36);
                }
                else if (command.Command == 0x1B && body.Length() >= 16)
                {
                    command.Uuid = String(body.SubView(0, 16));
                }
                else if (command.Command == 0x02 && body.Length() >= 16)
                {
                    command.SymbolOffset = ReadLE32(body, 0);
                    command.SymbolCount = ReadLE32(body, 4);
                    command.StringOffset = ReadLE32(body, 8);
                    command.StringSize = ReadLE32(body, 12);
                }
                slice.Commands.PushBack(std::move(command));
                pos += command.CommandSize;
            }
            return true;
        }

        [[nodiscard]] static String WriteThin(const MachOSlice& slice)
        {
            if (slice.Is64Bit)
            {
                String commands;
                for (SizeType i = 0; i < slice.Commands.Count(); ++i)
                {
                    const MachOCommand& cmd = slice.Commands[i];
                    String body;
                    if (cmd.Command == 0x19)
                    {
                        FixedName(cmd.Segment.Name, 16, body);
                        AppendLE64(cmd.Segment.VirtualAddress, body);
                        AppendLE64(cmd.Segment.VirtualSize, body);
                        AppendLE64(cmd.Segment.FileOffset, body);
                        AppendLE64(cmd.Segment.FileSize, body);
                        AppendLE32(cmd.Segment.MaxProtection, body);
                        AppendLE32(cmd.Segment.InitialProtection, body);
                        AppendLE32(0, body); // nsects
                        AppendLE32(0, body); // flags
                    }
                    else if (cmd.Command == 0x1B)
                    {
                        if (cmd.Uuid.Length() != 16) { return String(); }
                        body.Append(cmd.Uuid);
                    }
                    else if (cmd.Command == 0x02)
                    {
                        AppendLE32(cmd.SymbolOffset, body);
                        AppendLE32(cmd.SymbolCount, body);
                        AppendLE32(cmd.StringOffset, body);
                        AppendLE32(cmd.StringSize, body);
                    }
                    else if (!body.IsEmpty() || cmd.Command == 0x19)
                    {
                        return String();
                    }
                    const UInt32 total = 8 + static_cast<UInt32>(body.Length());
                    AppendLE32(cmd.Command, commands);
                    AppendLE32(total, commands);
                    commands.Append(body);
                    while (commands.Length() % 8 != 0) { commands.PushBack('\0'); }
                }
                String output;
                AppendLE32(0xFEEDFACFu, output);
                AppendLE32(static_cast<UInt32>(slice.CpuType), output);
                AppendLE32(static_cast<UInt32>(slice.CpuSubtype), output);
                AppendLE32(slice.FileType, output);
                AppendLE32(static_cast<UInt32>(slice.Commands.Count()), output);
                AppendLE32(static_cast<UInt32>(commands.Length()), output);
                AppendLE32(slice.Flags, output);
                AppendLE32(0, output);
                output.Append(commands);
                return output;
            }
            String output;
            AppendLE32(0xFEEDFACEu, output);
            AppendLE32(static_cast<UInt32>(slice.CpuType), output);
            AppendLE32(static_cast<UInt32>(slice.CpuSubtype), output);
            AppendLE32(slice.FileType, output);
            AppendLE32(static_cast<UInt32>(slice.Commands.Count()), output);
            AppendLE32(0, output);
            AppendLE32(slice.Flags, output);
            return output;
        }

        static void FixedName(StringView name, SizeType width, String& output)
        {
            for (SizeType i = 0; i < name.Length() && i < width; ++i)
            {
                output.PushBack(name[i]);
            }
            while (output.Length() < width) { output.PushBack('\0'); }
        }

        [[nodiscard]] static String TrimZ(StringView text)
        {
            SizeType length = 0;
            while (length < text.Length() && text[length] != '\0') { ++length; }
            return String(text.SubView(0, length));
        }
    };
}  // namespace ASL::Formats
