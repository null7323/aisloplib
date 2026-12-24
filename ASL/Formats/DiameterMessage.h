#pragma once

// ============================================================================
//  ASL/Formats/DiameterMessage.h
//  Diameter（RFC 6733）消息头与 AVP 读写（4 字节对齐填充）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法消息返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Diameter AVP 属性。</summary>
    struct DiameterAvp
    {
        /// <summary>AVP 代码。</summary>
        UInt32 Code = 0;
        /// <summary>AVP 标志（0x40=M，0x80=V，0x20=P）。</summary>
        UInt8 Flags = 0;
        /// <summary>厂商标识（仅 V 标志位置位时有效）。</summary>
        UInt32 VendorId = 0;
        /// <summary>AVP 原始数据（不含头部与填充）。</summary>
        String Data;
    };

    /// <summary>Diameter 消息。</summary>
    struct DiameterDocument
    {
        /// <summary>协议版本（固定为 1）。</summary>
        UInt8 Version = 1;
        /// <summary>消息标志（0x80=请求，0x40=错误，0x20=可重传）。</summary>
        UInt8 Flags = 0x80;
        /// <summary>命令代码。</summary>
        UInt32 CommandCode = 0;
        /// <summary>应用标识。</summary>
        UInt32 ApplicationId = 0;
        /// <summary>逐跳标识。</summary>
        UInt32 HopByHopId = 0;
        /// <summary>端到端标识。</summary>
        UInt32 EndToEndId = 0;
        /// <summary>AVP 列表。</summary>
        Collections::List<DiameterAvp> Avps;
    };

    /// <summary>Diameter 编解码器。</summary>
    class DiameterMessage final
    {
    public:
        /// <summary>解析 Diameter 消息；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, DiameterDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 20) { return Fail(error, "truncated Diameter header"); }
            const UInt32 length = ReadU24(input, 1);
            if (length != input.Length())
            {
                return Fail(error, "message length mismatch");
            }
            DiameterDocument message;
            message.Version = static_cast<UInt8>(input[0]);
            message.Flags = static_cast<UInt8>(input[4]);
            if (message.Version != 1)
            {
                return Fail(error, "unsupported Diameter version");
            }
            message.CommandCode = ReadU24(input, 5);
            message.ApplicationId = ReadBE32(input, 8);
            message.HopByHopId = ReadBE32(input, 12);
            message.EndToEndId = ReadBE32(input, 16);
            SizeType pos = 20;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                if (pos + 8 > input.Length()) { return Fail(error, "truncated AVP"); }
                DiameterAvp avp;
                avp.Code = ReadBE32(input, pos);
                avp.Flags = static_cast<UInt8>(input[pos + 4]);
                const UInt32 avpLength = ReadU24(input, pos + 5);
                SizeType headerSize = 8;
                if ((avp.Flags & 0x80u) != 0)
                {
                    headerSize = 12;
                    if (pos + 12 > input.Length()) { return Fail(error, "truncated AVP vendor"); }
                    avp.VendorId = ReadBE32(input, pos + 8);
                }
                if (avpLength < headerSize || avpLength > input.Length() - pos)
                {
                    return Fail(error, "invalid AVP length");
                }
                avp.Data = String(input.SubView(pos + headerSize, avpLength - headerSize));
                const SizeType padded = (avpLength + 3) & ~static_cast<SizeType>(3);
                if (padded > input.Length() - pos)
                {
                    return Fail(error, "truncated AVP padding");
                }
                pos += padded;
                message.Avps.PushBack(std::move(avp));
            }
            output = std::move(message);
            return true;
        }

        /// <summary>写出 Diameter 消息；非法消息返回空串。</summary>
        [[nodiscard]] static String Write(const DiameterDocument& message)
        {
            if (message.Version != 1 || message.Avps.Count() > 65535)
            {
                return String();
            }
            String body;
            for (SizeType i = 0; i < message.Avps.Count(); ++i)
            {
                const DiameterAvp& avp = message.Avps[i];
                const bool vendor = (avp.Flags & 0x80u) != 0;
                const UInt32 length = static_cast<UInt32>(avp.Data.Length() + (vendor ? 12 : 8));
                if (length > 0xFFFFFFu) { return String(); }
                AppendBE32(avp.Code, body);
                body.PushBack(static_cast<char>(avp.Flags));
                AppendU24(length, body);
                if (vendor) { AppendBE32(avp.VendorId, body); }
                body.Append(avp.Data);
                while (body.Length() % 4 != 0) { body.PushBack('\0'); }
            }
            const UInt32 total = static_cast<UInt32>(20 + body.Length());
            if (total > 0xFFFFFFu) { return String(); }
            String output;
            output.PushBack(static_cast<char>(message.Version));
            AppendU24(total, output);
            output.PushBack(static_cast<char>(message.Flags));
            AppendU24(message.CommandCode, output);
            AppendBE32(message.ApplicationId, output);
            AppendBE32(message.HopByHopId, output);
            AppendBE32(message.EndToEndId, output);
            output.Append(body);
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt32 ReadU24(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2]));
        }

        [[nodiscard]] static UInt32 ReadBE32(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
        }

        static void AppendU24(UInt32 value, String& output)
        {
            output.PushBack(static_cast<char>((value >> 16) & 0xFFu));
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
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
