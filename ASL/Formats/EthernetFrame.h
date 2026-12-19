#pragma once

// ============================================================================
//  ASL/Formats/EthernetFrame.h
//  Ethernet II / 802.1Q 帧读写与 MAC 地址文本转换
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法帧返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>以太网帧。</summary>
    struct EthernetDocument
    {
        /// <summary>目的 MAC（6 字节原始值）。</summary>
        String Destination;
        /// <summary>源 MAC（6 字节原始值）。</summary>
        String Source;
        /// <summary>上层 EtherType（如 0x0800=IPv4，0x0806=ARP）。</summary>
        UInt16 EtherType = 0x0800;
        /// <summary>是否包含 802.1Q VLAN 标签。</summary>
        bool HasVlan = false;
        /// <summary>VLAN 标签控制信息（优先级/DEI/VID）。</summary>
        UInt16 VlanTci = 0;
        /// <summary>帧负载。</summary>
        String Payload;
    };

    /// <summary>以太网帧编解码器。</summary>
    class EthernetFrame final
    {
    public:
        /// <summary>将 6 字节 MAC 格式化为 aa:bb:cc:dd:ee:ff。</summary>
        [[nodiscard]] static String FormatAddress(StringView bytes)
        {
            if (bytes.Length() != 6) { return String(); }
            static const char* digits = "0123456789abcdef";
            String text;
            for (SizeType i = 0; i < 6; ++i)
            {
                if (i > 0) { text.PushBack(':'); }
                const unsigned char byte = static_cast<unsigned char>(bytes[i]);
                text.PushBack(digits[byte >> 4]);
                text.PushBack(digits[byte & 0x0Fu]);
            }
            return text;
        }

        /// <summary>解析 aa:bb:cc:dd:ee:ff 或 aa-bb-... 为 6 字节 MAC。</summary>
        [[nodiscard]] static bool ParseAddress(StringView text, String& output)
        {
            if (text.Length() != 17) { return false; }
            String bytes;
            for (SizeType i = 0; i < 6; ++i)
            {
                const SizeType at = i * 3;
                const int hi = HexDigit(text[at]);
                const int lo = HexDigit(text[at + 1]);
                if (hi < 0 || lo < 0) { return false; }
                if (i < 5)
                {
                    const char separator = text[at + 2];
                    if (separator != ':' && separator != '-') { return false; }
                }
                bytes.PushBack(static_cast<char>((hi << 4) | lo));
            }
            output = std::move(bytes);
            return true;
        }

        /// <summary>解析以太网帧；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, EthernetDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 14) { return Fail(error, "truncated Ethernet header"); }
            EthernetDocument frame;
            frame.Destination = String(input.SubView(0, 6));
            frame.Source = String(input.SubView(6, 6));
            UInt16 type = ReadBE16(input, 12);
            SizeType pos = 14;
            if (type == 0x8100 || type == 0x88A8)
            {
                if (input.Length() < 18) { return Fail(error, "truncated VLAN tag"); }
                frame.HasVlan = true;
                frame.VlanTci = ReadBE16(input, 14);
                type = ReadBE16(input, 16);
                pos = 18;
            }
            frame.EtherType = type;
            frame.Payload = String(input.SubView(pos));
            output = std::move(frame);
            return true;
        }

        /// <summary>写出以太网帧；非法帧返回空串。</summary>
        [[nodiscard]] static String Write(const EthernetDocument& frame)
        {
            if (frame.Destination.Length() != 6 || frame.Source.Length() != 6)
            {
                return String();
            }
            String output;
            output.Append(frame.Destination);
            output.Append(frame.Source);
            if (frame.HasVlan)
            {
                AppendBE16(0x8100, output);
                AppendBE16(frame.VlanTci, output);
            }
            AppendBE16(frame.EtherType, output);
            output.Append(frame.Payload);
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static int HexDigit(char ch)
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return 10 + (ch - 'a'); }
            if (ch >= 'A' && ch <= 'F') { return 10 + (ch - 'A'); }
            return -1;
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
