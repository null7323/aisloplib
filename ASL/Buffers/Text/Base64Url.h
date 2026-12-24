#pragma once

// ============================================================================
//  ASL/Buffers/Text/Base64Url.h
//  URL 安全 Base64（对应 System.Buffers.Text.Base64Url）
//
//  与标准 Base64 的区别（RFC 4648 §5）
//  --------------------------------------------------------------------------
//    '+' → '-'，'/' → '_'，并且**不带** '=' 填充。
//  这样结果可以直接放进 URL 路径、查询串与文件名，不需要百分号编码。
//
//  用法
//  --------------------------------------------------------------------------
//      String encoded = Base64Url::Encode(bytes.Data(), bytes.Count());
//      Collections::List<Byte> decoded;
//      if (Base64Url::TryDecode(encoded, decoded)) { ... }
//
//  说明
//  --------------------------------------------------------------------------
//  * 解码同时接受 '-'/'_' 与 '+'/'/'，也接受带 '=' 填充的输入（宽松解析）；
//  * 空白字符（空格、\t、\r、\n）会被跳过，方便处理折行的文本。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"

namespace ASL::Buffers::Text
{
    /// <summary>类型 <c>Base64Url</c>：职责与用法见下列公开成员。</summary>
    class Base64Url
    {
    private:
        static constexpr char EncodeTable[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

        /// <summary>字符 → 6 位值；非法返回 -1，空白返回 -2，填充返回 -3</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 DecodeCharacter(char character) noexcept
        {
            if (character >= 'A' && character <= 'Z')
            {
                return character - 'A';
            }
            if (character >= 'a' && character <= 'z')
            {
                return character - 'a' + 26;
            }
            if (character >= '0' && character <= '9')
            {
                return character - '0' + 52;
            }
            if (character == '-' || character == '+')
            {
                return 62;
            }
            if (character == '_' || character == '/')
            {
                return 63;
            }
            if (character == '=')
            {
                return -3;
            }
            if (character == ' ' || character == '\t' || character == '\r' || character == '\n')
            {
                return -2;
            }
            return -1;
        }

    public:
        /// <summary>提供 <c>Base64Url</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Base64Url() = delete;

        /// <summary>编码为 URL 安全字符串（无填充）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            StringBuilder builder;
            SizeType index = 0;
            while (index + 2 < length)
            {
                UInt32 value = (static_cast<UInt32>(bytes[index]) << 16) |
                               (static_cast<UInt32>(bytes[index + 1]) << 8) |
                               static_cast<UInt32>(bytes[index + 2]);
                builder.Append(EncodeTable[(value >> 18) & 0x3F]);
                builder.Append(EncodeTable[(value >> 12) & 0x3F]);
                builder.Append(EncodeTable[(value >> 6) & 0x3F]);
                builder.Append(EncodeTable[value & 0x3F]);
                index += 3;
            }
            SizeType remaining = length - index;
            if (remaining == 1)
            {
                UInt32 value = static_cast<UInt32>(bytes[index]) << 16;
                builder.Append(EncodeTable[(value >> 18) & 0x3F]);
                builder.Append(EncodeTable[(value >> 12) & 0x3F]);
            }
            else if (remaining == 2)
            {
                UInt32 value = (static_cast<UInt32>(bytes[index]) << 16) |
                               (static_cast<UInt32>(bytes[index + 1]) << 8);
                builder.Append(EncodeTable[(value >> 18) & 0x3F]);
                builder.Append(EncodeTable[(value >> 12) & 0x3F]);
                builder.Append(EncodeTable[(value >> 6) & 0x3F]);
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const Collections::List<Byte>& data)
        {
            return Encode(data.Data(), data.Count());
        }

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const String& text)
        {
            return Encode(text.CStr(), text.Length());
        }

        /// <summary>解码；遇到非法字符返回 false</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool TryDecode(const String& text, Collections::List<Byte>& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            UInt32 buffer = 0;
            Int32 bits = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                Int32 value = DecodeCharacter(text[i]);
                if (value == -2)
                {
                    continue;
                }
                if (value == -3)
                {
                    break;   // 填充之后的内容忽略
                }
                if (value < 0)
                {
                    output.Clear();
                    return false;
                }
                buffer = (buffer << 6) | static_cast<UInt32>(value);
                bits += 6;
                if (bits >= 8)
                {
                    bits -= 8;
                    output.PushBack(static_cast<Byte>((buffer >> bits) & 0xFF));
                }
            }
            return true;
        }

        /// <summary>解码失败时抛 FormatException 的便捷重载</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> Decode(const String& text)
        {
            Collections::List<Byte> output;
            if (!TryDecode(text, output))
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(
                    String("Invalid Base64Url string"));
            }
            return output;
        }
    };
}  // namespace ASL::Buffers::Text
