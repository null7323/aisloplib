#pragma once

// ============================================================================
//  ASL/Formats/BgpMessage.h
//  BGP-4（RFC 4271）消息读写：OPEN / UPDATE / NOTIFICATION / KEEPALIVE
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法消息返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>BGP 路径属性。</summary>
    struct BgpPathAttribute
    {
        /// <summary>属性标志（0x80=可选，0x40=传递，0x10=扩展长度）。</summary>
        UInt8 Flags = 0x40;
        /// <summary>属性类型（1=ORIGIN，2=AS_PATH，4=MULTI_EXIT_DISC，8=COMMUNITY）。</summary>
        UInt8 Type = 0;
        /// <summary>属性值原始字节。</summary>
        String Value;
    };

    /// <summary>BGP-4 消息。</summary>
    struct BgpDocument
    {
        /// <summary>消息类型（1=OPEN，2=UPDATE，3=NOTIFICATION，4=KEEPALIVE）。</summary>
        UInt8 Type = 4;
        /// <summary>OPEN：协议版本（4）。</summary>
        UInt8 Version = 4;
        /// <summary>OPEN：本地 AS 号。</summary>
        UInt16 MyAs = 0;
        /// <summary>OPEN：保持时间（秒）。</summary>
        UInt16 HoldTime = 90;
        /// <summary>OPEN：BGP 标识（IPv4 地址）。</summary>
        String Identifier;
        /// <summary>OPEN：可选参数原始字节。</summary>
        String OpenParameters;
        /// <summary>UPDATE：撤销路由原始字节。</summary>
        String WithdrawnRoutes;
        /// <summary>UPDATE：路径属性列表。</summary>
        Collections::List<BgpPathAttribute> PathAttributes;
        /// <summary>UPDATE：NLRI 原始字节。</summary>
        String Nlri;
        /// <summary>NOTIFICATION：错误码。</summary>
        UInt8 ErrorCode = 0;
        /// <summary>NOTIFICATION：错误子码。</summary>
        UInt8 ErrorSubcode = 0;
        /// <summary>NOTIFICATION：错误数据。</summary>
        String ErrorData;
    };

    /// <summary>BGP-4 消息编解码器。</summary>
    class BgpMessage final
    {
    public:
        /// <summary>解析 BGP 消息；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, BgpDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 19) { return Fail(error, "truncated BGP header"); }
            for (SizeType i = 0; i < 16; ++i)
            {
                if (static_cast<UInt8>(input[i]) != 0xFF)
                {
                    return Fail(error, "invalid BGP marker");
                }
            }
            const UInt16 length = ReadBE16(input, 16);
            if (length < 19 || length > 4096 || length != input.Length())
            {
                return Fail(error, "invalid BGP length");
            }
            BgpDocument message;
            message.Type = static_cast<UInt8>(input[18]);
            const StringView body = input.SubView(19);
            if (message.Type == 1)
            {
                if (body.Length() < 10) { return Fail(error, "truncated OPEN"); }
                message.Version = static_cast<UInt8>(body[0]);
                if (message.Version != 4) { return Fail(error, "unsupported BGP version"); }
                message.MyAs = ReadBE16(body, 1);
                message.HoldTime = ReadBE16(body, 3);
                message.Identifier = String(body.SubView(5, 4));
                const UInt8 paramLength = static_cast<UInt8>(body[9]);
                if (static_cast<SizeType>(paramLength) + 10 != body.Length())
                {
                    return Fail(error, "invalid OPEN parameter length");
                }
                message.OpenParameters = String(body.SubView(10, paramLength));
            }
            else if (message.Type == 2)
            {
                if (body.Length() < 4) { return Fail(error, "truncated UPDATE"); }
                const UInt16 withdrawnLength = ReadBE16(body, 0);
                if (static_cast<SizeType>(withdrawnLength) + 4 > body.Length())
                {
                    return Fail(error, "withdrawn routes overflow");
                }
                message.WithdrawnRoutes = String(body.SubView(2, withdrawnLength));
                SizeType pos = 2 + withdrawnLength;
                const UInt16 attributeLength = ReadBE16(body, pos);
                pos += 2;
                if (static_cast<SizeType>(attributeLength) + pos > body.Length())
                {
                    return Fail(error, "path attributes overflow");
                }
                const SizeType attributesEnd = pos + attributeLength;
                while (pos < attributesEnd)
                {
                    if (pos + 3 > attributesEnd)
                    {
                        return Fail(error, "truncated path attribute");
                    }
                    BgpPathAttribute attribute;
                    attribute.Flags = static_cast<UInt8>(body[pos]);
                    attribute.Type = static_cast<UInt8>(body[pos + 1]);
                    SizeType valueLength = 0;
                    if ((attribute.Flags & 0x10u) != 0)
                    {
                        if (pos + 4 > attributesEnd)
                        {
                            return Fail(error, "truncated extended attribute");
                        }
                        valueLength = ReadBE16(body, pos + 2);
                        pos += 4;
                    }
                    else
                    {
                        valueLength = static_cast<UInt8>(body[pos + 2]);
                        pos += 3;
                    }
                    if (valueLength > attributesEnd - pos)
                    {
                        return Fail(error, "attribute value overflow");
                    }
                    attribute.Value = String(body.SubView(pos, valueLength));
                    pos += valueLength;
                    message.PathAttributes.PushBack(std::move(attribute));
                }
                message.Nlri = String(body.SubView(attributesEnd));
            }
            else if (message.Type == 3)
            {
                if (body.Length() < 2) { return Fail(error, "truncated NOTIFICATION"); }
                message.ErrorCode = static_cast<UInt8>(body[0]);
                message.ErrorSubcode = static_cast<UInt8>(body[1]);
                message.ErrorData = String(body.SubView(2));
            }
            else if (message.Type == 4)
            {
                if (!body.IsEmpty()) { return Fail(error, "KEEPALIVE must be empty"); }
            }
            else
            {
                return Fail(error, "unsupported BGP message type");
            }
            output = std::move(message);
            return true;
        }

        /// <summary>写出 BGP 消息；非法消息返回空串。</summary>
        [[nodiscard]] static String Write(const BgpDocument& message)
        {
            String body;
            switch (message.Type)
            {
            case 1:
                if (message.Version != 4 || message.Identifier.Length() != 4 ||
                    message.OpenParameters.Length() > 255)
                {
                    return String();
                }
                body.PushBack(static_cast<char>(message.Version));
                AppendBE16(message.MyAs, body);
                AppendBE16(message.HoldTime, body);
                body.Append(message.Identifier);
                body.PushBack(static_cast<char>(message.OpenParameters.Length()));
                body.Append(message.OpenParameters);
                break;
            case 2:
            {
                if (message.WithdrawnRoutes.Length() > 65535) { return String(); }
                AppendBE16(static_cast<UInt16>(message.WithdrawnRoutes.Length()), body);
                body.Append(message.WithdrawnRoutes);
                String attributes;
                for (SizeType i = 0; i < message.PathAttributes.Count(); ++i)
                {
                    const BgpPathAttribute& attribute = message.PathAttributes[i];
                    const bool extended = attribute.Value.Length() > 255;
                    const UInt8 flags = static_cast<UInt8>(
                        extended ? (attribute.Flags | 0x10u) : (attribute.Flags & ~0x10u));
                    attributes.PushBack(static_cast<char>(flags));
                    attributes.PushBack(static_cast<char>(attribute.Type));
                    if (extended)
                    {
                        AppendBE16(static_cast<UInt16>(attribute.Value.Length()), attributes);
                    }
                    else
                    {
                        attributes.PushBack(static_cast<char>(attribute.Value.Length()));
                    }
                    attributes.Append(attribute.Value);
                }
                if (attributes.Length() > 65535) { return String(); }
                AppendBE16(static_cast<UInt16>(attributes.Length()), body);
                body.Append(attributes);
                body.Append(message.Nlri);
                break;
            }
            case 3:
                body.PushBack(static_cast<char>(message.ErrorCode));
                body.PushBack(static_cast<char>(message.ErrorSubcode));
                body.Append(message.ErrorData);
                break;
            case 4:
                break;
            default:
                return String();
            }
            const SizeType total = 19 + body.Length();
            if (total > 4096) { return String(); }
            String output;
            output.Append(String(16, static_cast<char>(0xFF)));
            AppendBE16(static_cast<UInt16>(total), output);
            output.PushBack(static_cast<char>(message.Type));
            output.Append(body);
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

        static void AppendBE16(UInt16 value, String& output)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }
    };
}  // namespace ASL::Formats
