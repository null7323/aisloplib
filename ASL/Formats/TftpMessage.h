#pragma once

// ============================================================================
//  ASL/Formats/TftpMessage.h
//  TFTP（RFC 1350/2347）报文读写：RRQ/WRQ/DATA/ACK/ERROR 与选项
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法报文返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>TFTP 选项键值对。</summary>
    struct TftpOption
    {
        /// <summary>选项名（如 blksize、tsize）。</summary>
        String Name;
        /// <summary>选项值文本。</summary>
        String Value;
    };

    /// <summary>TFTP 报文。</summary>
    struct TftpDocument
    {
        /// <summary>操作码（1=RRQ，2=WRQ，3=DATA，4=ACK，5=ERROR）。</summary>
        UInt16 Opcode = 1;
        /// <summary>请求文件名（RRQ/WRQ）。</summary>
        String Filename;
        /// <summary>传输模式（netascii/octet/mail）。</summary>
        String Mode;
        /// <summary>选项列表（RRQ/WRQ）。</summary>
        Collections::List<TftpOption> Options;
        /// <summary>数据块号（DATA/ACK）。</summary>
        UInt16 Block = 0;
        /// <summary>数据块负载（DATA，最多 512 字节）。</summary>
        String Data;
        /// <summary>错误码（ERROR）。</summary>
        UInt16 ErrorCode = 0;
        /// <summary>错误消息（ERROR）。</summary>
        String ErrorMessage;
    };

    /// <summary>TFTP 报文编解码器。</summary>
    class TftpMessage final
    {
    public:
        /// <summary>解析 TFTP 报文；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, TftpDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 4) { return Fail(error, "truncated TFTP packet"); }
            TftpDocument packet;
            packet.Opcode = ReadBE16(input, 0);
            SizeType pos = 2;
            switch (packet.Opcode)
            {
            case 1:
            case 2:
            {
                if (!ReadCString(input, pos, packet.Filename, error)) { return false; }
                if (!ReadCString(input, pos, packet.Mode, error)) { return false; }
                if (packet.Mode != String("octet") && packet.Mode != String("netascii") &&
                    packet.Mode != String("mail"))
                {
                    return Fail(error, "unsupported transfer mode");
                }
                const SizeType inputLength = input.Length();
                while (pos < inputLength)
                {
                    TftpOption option;
                    if (!ReadCString(input, pos, option.Name, error)) { return false; }
                    if (!ReadCString(input, pos, option.Value, error)) { return false; }
                    if (option.Name.IsEmpty()) { return Fail(error, "empty option name"); }
                    packet.Options.PushBack(std::move(option));
                }
                break;
            }
            case 3:
                if (input.Length() < 4) { return Fail(error, "truncated DATA"); }
                packet.Block = ReadBE16(input, 2);
                packet.Data = String(input.SubView(4));
                if (packet.Data.Length() > 512 && packet.Data.Length() != 0)
                {
                    return Fail(error, "DATA payload too large");
                }
                break;
            case 4:
                if (input.Length() != 4) { return Fail(error, "invalid ACK length"); }
                packet.Block = ReadBE16(input, 2);
                break;
            case 5:
                if (input.Length() < 5) { return Fail(error, "truncated ERROR"); }
                packet.ErrorCode = ReadBE16(input, 2);
                pos = 4;
                if (!ReadCString(input, pos, packet.ErrorMessage, error)) { return false; }
                if (pos != input.Length()) { return Fail(error, "trailing bytes"); }
                break;
            default:
                return Fail(error, "unsupported opcode");
            }
            output = std::move(packet);
            return true;
        }

        /// <summary>写出 TFTP 报文；非法报文返回空串。</summary>
        [[nodiscard]] static String Write(const TftpDocument& packet)
        {
            String output;
            AppendBE16(packet.Opcode, output);
            switch (packet.Opcode)
            {
            case 1:
            case 2:
                if (packet.Filename.IsEmpty() || packet.Mode.IsEmpty() ||
                    packet.Filename.Contains(StringView("\0", 1)))
                {
                    return String();
                }
                output.Append(packet.Filename);
                output.PushBack('\0');
                output.Append(packet.Mode);
                output.PushBack('\0');
                for (SizeType i = 0; i < packet.Options.Count(); ++i)
                {
                    if (packet.Options[i].Name.IsEmpty()) { return String(); }
                    output.Append(packet.Options[i].Name);
                    output.PushBack('\0');
                    output.Append(packet.Options[i].Value);
                    output.PushBack('\0');
                }
                return output;
            case 3:
                if (packet.Data.Length() > 512) { return String(); }
                AppendBE16(packet.Block, output);
                output.Append(packet.Data);
                return output;
            case 4:
                AppendBE16(packet.Block, output);
                return output;
            case 5:
                AppendBE16(packet.ErrorCode, output);
                output.Append(packet.ErrorMessage);
                output.PushBack('\0');
                return output;
            default:
                return String();
            }
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ReadCString(StringView input, SizeType& pos,
                                              String& output, String* error)
        {
            const SizeType start = pos;
            while (pos < input.Length() && input[pos] != '\0') { ++pos; }
            if (pos >= input.Length()) { return Fail(error, "unterminated string"); }
            output = String(input.SubView(start, pos - start));
            ++pos;
            return true;
        }

        [[nodiscard]] static UInt16 ReadBE16(StringView input, SizeType offset)
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(static_cast<unsigned char>(input[offset])) << 8) |
                static_cast<unsigned char>(input[offset + 1]));
        }

        static void AppendBE16(UInt16 value, String& output)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }
    };
}  // namespace ASL::Formats
