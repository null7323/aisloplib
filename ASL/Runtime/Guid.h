#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Runtime/Guid.h
//  全局唯一标识符（对应 System.Guid）
//
//  内部存储严格按 RFC 4122 的字段顺序：
//    Data1(4) Data2(2) Data3(2) Data4(8)
//  第 3 组的最高 4 位是版本号，第 4 组最高 2 位是变体，所以 NewGuid 生成的是
//  标准 v4（随机）UUID，能被任何语言/数据库识别。
//
//  文本格式（与 .NET 一致）：
//    "D"  xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx   （默认）
//    "N"  xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
//    "B"  {xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx}
//    "P"  (xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx)
//    "X"  {0xdddddddd,0xdddd,0xdddd,{0xdd,..,0xdd}}
//
//  字节序（.NET 8+ 的 Guid(ReadOnlySpan<byte>, bool bigEndian) 口径）：
//  内部字节是"文本顺序"（= bigEndian），而 ToByteArray() 返回的是混合端序：
//  前 4 字节反序、第 5/6 与第 7/8 字节各交换一次，后 8 字节不变。这个置换
//  是自身的逆，因此读和写共用同一个 ReorderBytes。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Hash.h"
#include "../Core/Types.h"
#include "../Cryptography/Random.h"
#include "../String.h"
#include "Exceptions.h"

#include <cstring>

namespace ASL::Runtime
{
    /// <summary>类型 <c>Guid</c>：职责与用法见下列公开成员。</summary>
    class Guid final
    {
    private:
        Byte bytes[16];

        /// <summary>提供 <c>HexValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static int HexValue(char character) noexcept
        {
            if (character >= '0' && character <= '9') { return character - '0'; }
            if (character >= 'a' && character <= 'f') { return character - 'a' + 10; }
            if (character >= 'A' && character <= 'F') { return character - 'A' + 10; }
            return -1;
        }

        /// <summary>执行 <c>WriteHex</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteHex(StringBuilder& builder, Byte value)
        {
            const char* digits = "0123456789abcdef";
            builder.Append(digits[(value >> 4) & 0x0F]);
            builder.Append(digits[value & 0x0F]);
        }

        /// <summary>ASCII 空白（.NET 的 Guid.Parse 会先裁掉首尾空白）。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IsWhiteSpace(char character) noexcept
        {
            return character == ' ' || character == '\t' || character == '\r' ||
                   character == '\n' || character == '\v' || character == '\f';
        }

        /// <summary>混合端序 ↔ 文本顺序的字节置换（自身为逆）。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ReorderBytes(Byte destination[16], const Byte source[16]) noexcept
        {
            destination[0] = source[3];
            destination[1] = source[2];
            destination[2] = source[1];
            destination[3] = source[0];
            destination[4] = source[5];
            destination[5] = source[4];
            destination[6] = source[7];
            destination[7] = source[6];
            for (int i = 8; i < 16; ++i)
            {
                destination[i] = source[i];
            }
        }

        /// <summary>把 32 个十六进制字符解码成 16 字节（文本顺序）。</summary>
        /// <param name="digits">其类型与用途由方法签名决定。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool DecodeDigits(const char digits[32], Byte output[16]) noexcept
        {
            for (int i = 0; i < 16; ++i)
            {
                const int high = HexValue(digits[i * 2]);
                const int low = HexValue(digits[i * 2 + 1]);
                if (high < 0 || low < 0)
                {
                    return false;
                }
                output[i] = static_cast<Byte>((high << 4) | low);
            }
            return true;
        }

        /// <summary>按指定格式严格解析（不修改 result，除非成功）。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="format">目标格式。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool TryParseExactCore(StringView text, char format, Guid& result) noexcept
        {
            const char* data = text.Data();
            SizeType length = text.Length();
            if (data == nullptr)
            {
                return false;
            }

            SizeType start = 0;
            SizeType end = length;
            while (start < end && IsWhiteSpace(data[start])) { ++start; }
            while (end > start && IsWhiteSpace(data[end - 1])) { --end; }

            char specifier = format;
            if (specifier >= 'a' && specifier <= 'z')
            {
                specifier = static_cast<char>(specifier - 'a' + 'A');
            }
            if (specifier != 'D' && specifier != 'N' &&
                specifier != 'B' && specifier != 'P' && specifier != 'X')
            {
                return false;
            }

            const char* body = data + start;
            const SizeType count = end - start;
            char digits[32] = {};
            SizeType digitCount = 0;

            if (specifier == 'X')
            {
                static constexpr char mask[] =
                    "{0xhhhhhhhh,0xhhhh,0xhhhh,{0xhh,0xhh,0xhh,0xhh,0xhh,0xhh,0xhh,0xhh}}";
                constexpr SizeType maskLength = sizeof(mask) - 1;
                if (count != maskLength)
                {
                    return false;
                }
                for (SizeType i = 0; i < maskLength; ++i)
                {
                    if (mask[i] == 'h')
                    {
                        if (HexValue(body[i]) < 0 || digitCount >= 32)
                        {
                            return false;
                        }
                        digits[digitCount++] = body[i];
                    }
                    else if (body[i] != mask[i])
                    {
                        return false;
                    }
                }
            }
            else
            {
                const bool dashed = (specifier != 'N');
                SizeType expected = dashed ? 36 : 32;
                char open = 0;
                char close = 0;
                if (specifier == 'B') { open = '{'; close = '}'; expected = 38; }
                else if (specifier == 'P') { open = '('; close = ')'; expected = 38; }

                if (count != expected)
                {
                    return false;
                }
                if (open != 0)
                {
                    if (body[0] != open || body[count - 1] != close)
                    {
                        return false;
                    }
                    ++body;
                }
                if (dashed && (body[8] != '-' || body[13] != '-' ||
                               body[18] != '-' || body[23] != '-'))
                {
                    return false;
                }

                const SizeType bodyLength = dashed ? 36 : 32;
                for (SizeType i = 0; i < bodyLength; ++i)
                {
                    if (body[i] == '-')
                    {
                        if (!dashed || (i != 8 && i != 13 && i != 18 && i != 23))
                        {
                            return false;
                        }
                        continue;
                    }
                    if (HexValue(body[i]) < 0 || digitCount >= 32)
                    {
                        return false;
                    }
                    digits[digitCount++] = body[i];
                }
            }

            if (digitCount != 32)
            {
                return false;
            }
            Byte parsed[16] = {};
            if (!DecodeDigits(digits, parsed))
            {
                return false;
            }
            result = Guid(parsed);
            return true;
        }

        /// <summary>格式化时把无效格式符挡在门外（.NET 抛 FormatException）。</summary>
        /// <param name="format">目标格式。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static char NormalizeFormat(char format)
        {
            char specifier = format;
            if (specifier >= 'a' && specifier <= 'z')
            {
                specifier = static_cast<char>(specifier - 'a' + 'A');
            }
            if (specifier != 'D' && specifier != 'N' &&
                specifier != 'B' && specifier != 'P' && specifier != 'X')
            {
                Runtime::ThrowHelper::Throw<FormatException>(String("Guid format specifier is not recognized"));
            }
            return specifier;
        }

    public:
        /// <summary>全零 Guid（对应 Guid.Empty）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Guid() noexcept
            : bytes{}
        {}

        /// <summary>构造 <c>Guid</c>：按参数初始化实例。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        explicit Guid(const Byte source[16]) noexcept
        {
            std::memcpy(bytes, source, 16);
        }

        /// <summary>构造 <c>Guid</c>：按参数初始化实例。</summary>
        /// <param name="first">输入参数 <c>first</c>。</param>
        /// <param name="second">输入参数 <c>second</c>。</param>
        /// <param name="third">输入参数 <c>third</c>。</param>
        /// <param name="fourth">输入参数 <c>fourth</c>。</param>
        /// <param name="fifth">输入参数 <c>fifth</c>。</param>
        /// <param name="sixth">输入参数 <c>sixth</c>。</param>
        /// <param name="seventh">输入参数 <c>seventh</c>。</param>
        /// <param name="eighth">输入参数 <c>eighth</c>。</param>
        /// <param name="ninth">输入参数 <c>ninth</c>。</param>
        /// <param name="tenth">输入参数 <c>tenth</c>。</param>
        /// <param name="eleventh">输入参数 <c>eleventh</c>。</param>
        Guid(UInt32 first, UInt16 second, UInt16 third,
             Byte fourth, Byte fifth, Byte sixth, Byte seventh,
             Byte eighth, Byte ninth, Byte tenth, Byte eleventh) noexcept
        {
            bytes[0] = static_cast<Byte>(first >> 24);
            bytes[1] = static_cast<Byte>(first >> 16);
            bytes[2] = static_cast<Byte>(first >> 8);
            bytes[3] = static_cast<Byte>(first);
            bytes[4] = static_cast<Byte>(second >> 8);
            bytes[5] = static_cast<Byte>(second);
            bytes[6] = static_cast<Byte>(third >> 8);
            bytes[7] = static_cast<Byte>(third);
            bytes[8] = fourth;
            bytes[9] = fifth;
            bytes[10] = sixth;
            bytes[11] = seventh;
            bytes[12] = eighth;
            bytes[13] = ninth;
            bytes[14] = tenth;
            bytes[15] = eleventh;
        }

        /// <summary>从 16 字节构造；bigEndian 表示输入是文本顺序（对应 Guid(ReadOnlySpan&lt;byte&gt;, bool)）。</summary>
        /// <param name="source">恰好 16 字节的视图。</param>
        /// <param name="bigEndian">true 表示输入为文本顺序，false 为 .NET 混合端序。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Guid(Collections::Span<const Byte> source, bool bigEndian = false)
        {
            if (source.Count() != 16)
            {
                Runtime::ThrowHelper::Throw<ArgumentException>(String("Guid byte span must contain exactly 16 bytes"));
            }
            AssignBytes(source.Data(), bigEndian);
        }

        /// <summary>从「指针 + 长度」构造，避免为了 16 字节再包一层 Span。</summary>
        /// <param name="source">字节起始位置。</param>
        /// <param name="length">字节数，必须为 16。</param>
        /// <param name="bigEndian">true 表示输入为文本顺序。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Guid(const Byte* source, SizeType length, bool bigEndian = false)
        {
            if (source == nullptr || length != 16)
            {
                Runtime::ThrowHelper::Throw<ArgumentException>(String("Guid byte array must contain exactly 16 bytes"));
            }
            AssignBytes(source, bigEndian);
        }

        /// <summary>生成 v4（随机）Guid</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Guid NewGuid()
        {
            Guid result;
            Cryptography::Random random;
            random.FillBytes(result.bytes, 16);

            // 版本号 = 4，变体 = 10xx
            result.bytes[6] = static_cast<Byte>((result.bytes[6] & 0x0F) | 0x40);
            result.bytes[8] = static_cast<Byte>((result.bytes[8] & 0x3F) | 0x80);
            return result;
        }

        /// <summary>提供 <c>Empty</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const Guid& Empty() noexcept
        {
            static const Guid empty;
            return empty;
        }

        /// <summary>提供 <c>Data</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Byte* Data() const noexcept
        {
            return bytes;
        }

        /// <summary>对应 Guid.GetHashCode：把混合端序布局的 16 字节按 4 个 32 位字异或。</summary>
        /// <remarks>
        /// 与 .NET 一致，此值由 Guid 的全部位决定且不带随机盐；ASL::Hash&lt;Guid&gt;
        /// 仍保留更适合哈希表桶分布的 64 位混合算法。
        /// </remarks>
        /// <returns>32 位哈希码。</returns>
        [[nodiscard]] Int32 GetHashCode() const noexcept
        {
            const UInt32 first  = static_cast<UInt32>(bytes[3]) |
                                  (static_cast<UInt32>(bytes[2]) << 8) |
                                  (static_cast<UInt32>(bytes[1]) << 16) |
                                  (static_cast<UInt32>(bytes[0]) << 24);
            const UInt32 second = static_cast<UInt32>(bytes[5]) |
                                  (static_cast<UInt32>(bytes[4]) << 8) |
                                  (static_cast<UInt32>(bytes[7]) << 16) |
                                  (static_cast<UInt32>(bytes[6]) << 24);
            const UInt32 third  = static_cast<UInt32>(bytes[8]) |
                                  (static_cast<UInt32>(bytes[9]) << 8) |
                                  (static_cast<UInt32>(bytes[10]) << 16) |
                                  (static_cast<UInt32>(bytes[11]) << 24);
            const UInt32 fourth = static_cast<UInt32>(bytes[12]) |
                                  (static_cast<UInt32>(bytes[13]) << 8) |
                                  (static_cast<UInt32>(bytes[14]) << 16) |
                                  (static_cast<UInt32>(bytes[15]) << 24);
            return static_cast<Int32>(first ^ second ^ third ^ fourth);
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            for (int i = 0; i < 16; ++i)
            {
                if (bytes[i] != 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>版本号（v4 返回 4；非 RFC 4122 变体返回 0）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] int Version() const noexcept
        {
            if ((bytes[8] & 0xC0) != 0x80)
            {
                return 0;
            }
            return (bytes[6] >> 4) & 0x0F;
        }

        /// <summary>按指定端序写入内部字节。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="bigEndian">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void AssignBytes(const Byte* source, bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                std::memcpy(bytes, source, 16);
            }
            else
            {
                ReorderBytes(bytes, source);
            }
        }

        /// <summary>按指定端序导出内部字节。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="bigEndian">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void CopyBytes(Byte* destination, bool bigEndian) const noexcept
        {
            if (bigEndian)
            {
                std::memcpy(destination, bytes, 16);
            }
            else
            {
                ReorderBytes(destination, bytes);
            }
        }

        // --------------------------------------------------------------------
        //  字节数组（.NET 8+）
        // --------------------------------------------------------------------
        /// <summary>ToByteArray：bigEndian=false 返回混合端序（对应 .NET 默认）。</summary>
        /// <param name="bigEndian">true 返回文本顺序字节。</param>
        /// <returns>16 字节的列表。</returns>
        [[nodiscard]] Collections::List<Byte> ToByteArray(bool bigEndian = false) const
        {
            Byte ordered[16] = {};
            CopyBytes(ordered, bigEndian);
            Collections::List<Byte> result;
            result.Reserve(16);
            for (int i = 0; i < 16; ++i)
            {
                result.PushBack(ordered[i]);
            }
            return result;
        }

        /// <summary>TryWriteBytes：缓冲区不足时返回 false 且不写入。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <returns>写入成功时为 true。</returns>
        [[nodiscard]] bool TryWriteBytes(Collections::Span<Byte> destination) const noexcept
        {
            return TryWriteBytes(destination, false);
        }

        /// <summary>TryWriteBytes：支持指定端序并回报写入长度。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="bigEndian">true 写文本顺序字节。</param>
        /// <param name="bytesWritten">成功时写入的字节数。</param>
        /// <returns>写入成功时为 true。</returns>
        [[nodiscard]] bool TryWriteBytes(Collections::Span<Byte> destination,
                                        bool bigEndian, SizeType& bytesWritten) const noexcept
        {
            if (destination.Count() < 16 || destination.Data() == nullptr)
            {
                bytesWritten = 0;
                return false;
            }
            CopyBytes(destination.Data(), bigEndian);
            bytesWritten = 16;
            return true;
        }

        /// <summary>TryWriteBytes：支持指定端序（不回报长度）。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="bigEndian">true 写文本顺序字节。</param>
        /// <returns>写入成功时为 true。</returns>
        [[nodiscard]] bool TryWriteBytes(Collections::Span<Byte> destination,
                                        bool bigEndian) const noexcept
        {
            SizeType written = 0;
            return TryWriteBytes(destination, bigEndian, written);
        }

        // --------------------------------------------------------------------
        //  文本
        // --------------------------------------------------------------------
        /// <summary>format 取 'D' / 'N' / 'B' / 'P' / 'X'（大小写均可），非法格式抛 FormatException。</summary>
        /// <param name="format">目标格式。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String ToString(char format = 'D') const
        {
            const char specifier = NormalizeFormat(format);
            StringBuilder builder;
            if (specifier == 'X')
            {
                builder.Append('{');
                builder.Append("0x");
                for (int i = 0; i < 4; ++i) { WriteHex(builder, bytes[i]); }
                builder.Append(",0x");
                for (int i = 4; i < 6; ++i) { WriteHex(builder, bytes[i]); }
                builder.Append(",0x");
                for (int i = 6; i < 8; ++i) { WriteHex(builder, bytes[i]); }
                builder.Append(",{");
                for (int i = 8; i < 16; ++i)
                {
                    if (i != 8) { builder.Append(','); }
                    builder.Append("0x");
                    WriteHex(builder, bytes[i]);
                }
                builder.Append("}}");
                return builder.ToStringMove();
            }

            if (specifier == 'B')
            {
                builder.Append('{');
            }
            else if (specifier == 'P')
            {
                builder.Append('(');
            }

            for (int i = 0; i < 16; ++i)
            {
                WriteHex(builder, bytes[i]);
                if (specifier != 'N' &&
                    (i == 3 || i == 5 || i == 7 || i == 9))
                {
                    builder.Append('-');
                }
            }

            if (specifier == 'B')
            {
                builder.Append('}');
            }
            else if (specifier == 'P')
            {
                builder.Append(')');
            }
            return builder.ToStringMove();
        }

        /// <summary>ToString 的字符串格式重载（对应 Guid.ToString(string)）。</summary>
        /// <param name="format">单字符格式串：D/N/B/P/X。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String ToString(StringView format) const
        {
            if (format.Length() != 1 || format.Data() == nullptr)
            {
                Runtime::ThrowHelper::Throw<FormatException>(String("Guid format specifier is not recognized"));
            }
            return ToString(format[0]);
        }

        /// <summary>TryFormat：把格式化结果写进调用方给的缓冲区。</summary>
        /// <param name="destination">目标字符缓冲区。</param>
        /// <param name="charactersWritten">成功时写入的字符数。</param>
        /// <param name="format">格式符 D/N/B/P/X。</param>
        /// <returns>缓冲区足够时为 true。</returns>
        [[nodiscard]] bool TryFormat(Collections::Span<char> destination,
                                    SizeType& charactersWritten, char format = 'D') const
        {
            const String formatted = ToString(format);
            if (destination.Data() == nullptr || destination.Count() < formatted.Length())
            {
                charactersWritten = 0;
                return false;
            }
            std::memcpy(destination.Data(), formatted.CStr(), formatted.Length());
            charactersWritten = formatted.Length();
            return true;
        }

        /// <summary>解析任意一种标准格式；失败返回 false</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <param name="roundTrip">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool TryParse(StringView text, Guid& result, bool* roundTrip = nullptr)
        {
            // .NET 的 Guid.Parse 依次接受 D / N / B / P / X 五种格式，
            // 首尾空白会被忽略；这样比"忽略所有连字符"更严格，也能挡住畸形输入。
            static constexpr char formats[] = { 'D', 'N', 'B', 'P', 'X' };
            if (roundTrip != nullptr)
            {
                *roundTrip = false;
            }
            for (char format : formats)
            {
                Guid candidate;
                if (!TryParseExactCore(text, format, candidate))
                {
                    continue;
                }
                result = candidate;
                if (roundTrip != nullptr)
                {
                    const String canonical = candidate.ToString(format);
                    StringView trimmed = TrimView(text);
                    *roundTrip = EqualsIgnoreCase(trimmed, StringView(canonical));
                }
                return true;
            }
            return false;
        }

        /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <param name="roundTrip">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryParse(const String& text, Guid& result, bool* roundTrip = nullptr)
        {
            return TryParse(StringView(text), result, roundTrip);
        }

        /// <summary>TryParse 的 C 字符串重载（不构造 String）。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const char* text, Guid& result)
        {
            return TryParse(StringView(text), result);
        }

        /// <summary>去掉视图首尾的 ASCII 空白。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static StringView TrimView(StringView text) noexcept
        {
            const char* data = text.Data();
            if (data == nullptr)
            {
                return StringView();
            }
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && IsWhiteSpace(data[start])) { ++start; }
            while (end > start && IsWhiteSpace(data[end - 1])) { --end; }
            return StringView(data + start, end - start);
        }

        /// <summary>忽略 ASCII 大小写的序数相等比较。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length())
            {
                return false;
            }
            const char* a = left.Data();
            const char* b = right.Data();
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char x = a[i];
                char y = b[i];
                if (x >= 'A' && x <= 'Z') { x = static_cast<char>(x - 'A' + 'a'); }
                if (y >= 'A' && y <= 'Z') { y = static_cast<char>(y - 'A' + 'a'); }
                if (x != y)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Guid Parse(StringView text)
        {
            Guid result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelper::Throw<FormatException>(String("Guid string is not in a recognized format"));
            }
            return result;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Guid Parse(const String& text)
        {
            return Parse(StringView(text));
        }

        /// <summary>Parse 的 C 字符串重载（不构造 String）。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Guid Parse(const char* text)
        {
            return Parse(StringView(text));
        }

        /// <summary>按指定格式严格解析（对应 Guid.ParseExact）。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">单字符格式串 D/N/B/P/X。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Guid ParseExact(StringView text, StringView format)
        {
            Guid result;
            if (!TryParseExact(text, format, result))
            {
                Runtime::ThrowHelper::Throw<FormatException>(String("Guid string is not in the expected format"));
            }
            return result;
        }

        /// <summary>从输入构造或解析出 <c>ParseExact</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="format">目标格式。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Guid ParseExact(const String& text, const char* format)
        {
            return ParseExact(StringView(text), StringView(format));
        }

        /// <summary>按指定格式严格解析；失败时 result 不变。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">单字符格式串 D/N/B/P/X。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParseExact(StringView text, StringView format, Guid& result) noexcept
        {
            if (format.Length() != 1 || format.Data() == nullptr)
            {
                return false;
            }
            return TryParseExactCore(text, format[0], result);
        }

        /// <summary>尝试完成 <c>TryParseExact</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="format">目标格式。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryParseExact(const String& text, const char* format, Guid& result) noexcept
        {
            return TryParseExact(StringView(text), StringView(format), result);
        }

        /// <summary>TryParseExact 的 C 字符串重载。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">单字符格式串。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParseExact(const char* text, const char* format, Guid& result) noexcept
        {
            return TryParseExact(StringView(text), StringView(format), result);
        }

        // --------------------------------------------------------------------
        //  比较
        // --------------------------------------------------------------------
        /// <summary>提供 <c>CompareTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] int CompareTo(const Guid& other) const noexcept
        {
            return std::memcmp(bytes, other.bytes, 16);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Guid& other) const noexcept
        {
            return std::memcmp(bytes, other.bytes, 16) == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Guid& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const Guid& other) const noexcept
        {
            return CompareTo(other) < 0;
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator>(const Guid& other) const noexcept
        {
            return CompareTo(other) > 0;
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator<=(const Guid& other) const noexcept
        {
            return CompareTo(other) <= 0;
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator>=(const Guid& other) const noexcept
        {
            return CompareTo(other) >= 0;
        }
    };
}  // namespace ASL::Runtime

namespace ASL
{
    template <>
    /// <summary>类型 <c>Hash</c>：职责与用法见下列公开成员。</summary>
    struct Hash<Runtime::Guid>
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType operator()(const Runtime::Guid& value) const noexcept
        {
            // 16 字节按两个 64 位字混合；Guid 是随机值，不需要再打散
            UInt64 low = 0;
            UInt64 high = 0;
            std::memcpy(&low, value.Data(), 8);
            std::memcpy(&high, value.Data() + 8, 8);
            UInt64 mixed = low ^ (high + 0x9E3779B97F4A7C15ull + (low << 6) + (low >> 2));
            return static_cast<SizeType>(mixed ^ (mixed >> 32));
        }
    };
}  // namespace ASL
