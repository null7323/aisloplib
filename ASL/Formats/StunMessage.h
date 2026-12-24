#pragma once

// ============================================================================
//  ASL/Formats/StunMessage.h
//  STUN（RFC 5389）消息编解码：20 字节头 + 4 字节对齐 TLV 属性
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法消息返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>STUN 消息类型。</summary>
    enum class StunType : UInt16
    {
        /// <summary>绑定请求（0x0001）。</summary>
        BindingRequest = 0x0001,
        /// <summary>绑定成功响应（0x0101）。</summary>
        BindingResponse = 0x0101,
        /// <summary>绑定错误响应（0x0111）。</summary>
        BindingError = 0x0111
    };

    /// <summary>STUN TLV 属性。</summary>
    struct StunAttribute
    {
        /// <summary>属性类型编号。</summary>
        UInt16 Type = 0;
        /// <summary>属性值字节（不含 4 字节对齐填充）。</summary>
        String Value;
    };

    /// <summary>STUN 消息。</summary>
    struct StunDocument
    {
        /// <summary>消息类型。</summary>
        StunType Type = StunType::BindingRequest;
        /// <summary>12 字节事务标识。</summary>
        String TransactionId;
        /// <summary>属性列表。</summary>
        Collections::List<StunAttribute> Attributes;
    };

    /// <summary>STUN 消息编解码器。</summary>
    class StunMessage final
    {
    public:
        /// <summary>解析 STUN 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, StunDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 20) { return Fail(error, "truncated STUN header"); }
            const UInt16 type = ReadBE16(input, 0);
            const UInt16 length = ReadBE16(input, 2);
            const UInt32 cookie = ReadBE32(input, 4);
            if (cookie != 0x2112A442u)
            {
                return Fail(error, "invalid magic cookie");
            }
            if (type != 0x0001 && type != 0x0101 && type != 0x0111)
            {
                return Fail(error, "unsupported message type");
            }
            if (length % 4 != 0 || 20ULL + length != input.Length())
            {
                return Fail(error, "invalid message length");
            }
            StunDocument document;
            document.Type = static_cast<StunType>(type);
            document.TransactionId = String(input.SubView(8, 12));
            SizeType pos = 20;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                if (pos + 4 > input.Length()) { return Fail(error, "truncated attribute"); }
                StunAttribute attribute;
                attribute.Type = ReadBE16(input, pos);
                const UInt16 size = ReadBE16(input, pos + 2);
                pos += 4;
                if (size > input.Length() - pos)
                {
                    return Fail(error, "attribute overflow");
                }
                attribute.Value = String(input.SubView(pos, size));
                pos += size;
                const SizeType pad = (4 - (size % 4)) % 4;
                if (pos + pad > input.Length()) { return Fail(error, "truncated padding"); }
                pos += pad;
                document.Attributes.PushBack(std::move(attribute));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 STUN 字节序列；非法消息返回空串。</summary>
        [[nodiscard]] static String Write(const StunDocument& document)
        {
            if (document.TransactionId.Length() != 12) { return String(); }
            const UInt16 type = static_cast<UInt16>(document.Type);
            if (type != 0x0001 && type != 0x0101 && type != 0x0111) { return String(); }
            String output;
            AppendBE16(output, type);
            UInt16 bodyLength = 0;
            for (SizeType i = 0; i < document.Attributes.Count(); ++i)
            {
                const UInt16 padded = static_cast<UInt16>(
                    (document.Attributes[i].Value.Length() + 3) & ~static_cast<SizeType>(3));
                if (static_cast<UInt32>(bodyLength) + 4 + padded > 0xFFFFu)
                {
                    return String();
                }
                bodyLength = static_cast<UInt16>(bodyLength + 4 + padded);
            }
            AppendBE16(output, bodyLength);
            AppendBE32(output, 0x2112A442u);
            output.Append(document.TransactionId);
            for (SizeType i = 0; i < document.Attributes.Count(); ++i)
            {
                const StunAttribute& attribute = document.Attributes[i];
                AppendBE16(output, attribute.Type);
                AppendBE16(output, static_cast<UInt16>(attribute.Value.Length()));
                output.Append(attribute.Value);
                while (output.Length() % 4 != 0) { output.PushBack('\0'); }
            }
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt16 ReadBE16(StringView input, SizeType offset)
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(static_cast<unsigned char>(input[offset])) << 8) |
                static_cast<unsigned char>(input[offset + 1]));
        }

        [[nodiscard]] static UInt32 ReadBE32(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
        }

        static void AppendBE16(String& output, UInt16 value)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }

        static void AppendBE32(String& output, UInt32 value)
        {
            for (SizeType shift = 24; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }
    };
}  // namespace ASL::Formats
