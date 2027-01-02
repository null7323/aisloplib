#pragma once

// ============================================================================
//  ASL/Cryptography/Asn1.h
//  ASN.1 DER 读写 —— 对应 System.Formats.Asn1
//
//  内容
//  --------------------------------------------------------------------------
//    TagClass / UniversalTag / Asn1Exception
//    DerReader —— 按 TLV 解析：BOOLEAN / INTEGER / OID / OCTET STRING /
//                 BIT STRING / 字符串 / 时间 / SEQUENCE / SET / 上下文标签
//    DerWriter —— 生成 DER：同样的一组 WriteXxx
//
//  说明
//  --------------------------------------------------------------------------
//  * 只实现 **DER**（可辨别编码规则）：长度必须是最短形式，INTEGER 必须是最短
//    补码；读到 BER 的定长/不定长变体会抛 Asn1Exception；
//  * 时间统一转成 ISO 8601 文本（UTCTime 的两位年份按 RFC 5280 规则展开）；
//  * 写入端长度自动回填（先写占位长度，再回填）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Mathematics/BigInt.h"
#include "../Runtime/Convert.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cstdlib>
#include <functional>
#include <utility>

namespace ASL::Cryptography::Asn1
{
    // ========================================================================
    //  标签
    // ========================================================================
    /// <summary>类型 <c>TagClass</c>：职责与用法见下列公开成员。</summary>
    enum class TagClass : UInt8
    {
        /// <summary>枚举值 <c>Universal</c>。</summary>
        Universal = 0,
        /// <summary>枚举值 <c>Application</c>。</summary>
        Application = 1,
        /// <summary>枚举值 <c>ContextSpecific</c>。</summary>
        ContextSpecific = 2,
        /// <summary>枚举值 <c>Private</c>。</summary>
        Private = 3
    };

    /// <summary>类型 <c>UniversalTag</c>：职责与用法见下列公开成员。</summary>
    enum class UniversalTag : UInt8
    {
        /// <summary>枚举值 <c>EndOfContents</c>。</summary>
        EndOfContents = 0,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean = 1,
        /// <summary>枚举值 <c>Integer</c>。</summary>
        Integer = 2,
        /// <summary>枚举值 <c>BitString</c>。</summary>
        BitString = 3,
        /// <summary>枚举值 <c>OctetString</c>。</summary>
        OctetString = 4,
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null = 5,
        /// <summary>枚举值 <c>ObjectIdentifier</c>。</summary>
        ObjectIdentifier = 6,
        /// <summary>枚举值 <c>ObjectDescriptor</c>。</summary>
        ObjectDescriptor = 7,
        /// <summary>枚举值 <c>External</c>。</summary>
        External = 8,
        /// <summary>枚举值 <c>Real</c>。</summary>
        Real = 9,
        /// <summary>枚举值 <c>Enumerated</c>。</summary>
        Enumerated = 10,
        /// <summary>枚举值 <c>Utf8String</c>。</summary>
        Utf8String = 12,
        /// <summary>枚举值 <c>RelativeObjectIdentifier</c>。</summary>
        RelativeObjectIdentifier = 13,
        /// <summary>枚举值 <c>Sequence</c>。</summary>
        Sequence = 16,
        /// <summary>枚举值 <c>Set</c>。</summary>
        Set = 17,
        /// <summary>枚举值 <c>NumericString</c>。</summary>
        NumericString = 18,
        /// <summary>枚举值 <c>PrintableString</c>。</summary>
        PrintableString = 19,
        /// <summary>枚举值 <c>T61String</c>。</summary>
        T61String = 20,
        /// <summary>枚举值 <c>VideotexString</c>。</summary>
        VideotexString = 21,
        /// <summary>枚举值 <c>Ia5String</c>。</summary>
        Ia5String = 22,
        /// <summary>枚举值 <c>UtcTime</c>。</summary>
        UtcTime = 23,
        /// <summary>枚举值 <c>GeneralizedTime</c>。</summary>
        GeneralizedTime = 24,
        /// <summary>枚举值 <c>GraphicString</c>。</summary>
        GraphicString = 25,
        /// <summary>枚举值 <c>VisibleString</c>。</summary>
        VisibleString = 26,
        /// <summary>枚举值 <c>GeneralString</c>。</summary>
        GeneralString = 27,
        /// <summary>枚举值 <c>UniversalString</c>。</summary>
        UniversalString = 28,
        /// <summary>枚举值 <c>BmpString</c>。</summary>
        BmpString = 30
    };

    /// <summary>类型 <c>Asn1Exception</c>：职责与用法见下列公开成员。</summary>
    class Asn1Exception : public Runtime::FormatException
    {
    public:
        /// <summary>提供 <c>Asn1Exception</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Asn1Exception() noexcept : Runtime::FormatException(String("Invalid ASN.1 data")) {}
        /// <summary>提供 <c>Asn1Exception</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Asn1Exception(String text) noexcept : Runtime::FormatException(std::move(text)) {}
    };

    namespace Implementation
    {
        /// <summary>函数 <c>ThrowAsn1</c>：按参数完成对应操作。</summary>
        /// <param name="message">输入参数 <c>message</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] inline void ThrowAsn1(const char* message)
        {
            Runtime::ThrowHelper::Throw<Asn1Exception>(String(message));
        }

        /// <summary>从输入构造或解析出 <c>FromBigEndian</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Mathematics::BigInt FromBigEndian(const Byte* data, SizeType length)
        {
            Mathematics::BigInt result(static_cast<Int64>(0));
            for (SizeType i = 0; i < length; ++i)
            {
                result = (result << 8) | Mathematics::BigInt(static_cast<Int64>(data[i]));
            }
            return result;
        }

        /// <summary>最短补码编码（大端）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Collections::List<Byte> ToTwosComplement(const Mathematics::BigInt& value)
        {
            Collections::List<Byte> bytes;
            if (value.IsZero())
            {
                bytes.PushBack(0);
                return bytes;
            }
            const bool negative = value.Sign() < 0;
            Mathematics::BigInt magnitude = negative ? -value : value;
            while (!magnitude.IsZero())
            {
                const Mathematics::BigInt remainder = magnitude.Modulo(Mathematics::BigInt(256));
                Int64 byteValue = 0;
                (void)remainder.TryToInt64(byteValue);
                bytes.PushBack(static_cast<Byte>(byteValue));
                magnitude = magnitude.Divide(Mathematics::BigInt(256));
            }
            // 反转成大端
            for (SizeType i = 0; i < bytes.Count() / 2; ++i)
            {
                const Byte temporary = bytes[i];
                bytes[i] = bytes[bytes.Count() - 1 - i];
                bytes[bytes.Count() - 1 - i] = temporary;
            }
            if (negative)
            {
                // 取反加一
                Int32 carry = 1;
                for (SizeType i = bytes.Count(); i > 0; --i)
                {
                    const Int32 updated = (static_cast<Int32>(static_cast<Byte>(~bytes[i - 1])) & 0xFF) + carry;
                    bytes[i - 1] = static_cast<Byte>(updated & 0xFF);
                    carry = updated >> 8;
                }
                if ((bytes[0] & 0x80) == 0)
                {
                    bytes.Insert(0, static_cast<Byte>(0xFF));
                }
            }
            else if ((bytes[0] & 0x80) != 0)
            {
                bytes.Insert(0, static_cast<Byte>(0));
            }
            return bytes;
        }
    }  // namespace Implementation

    // ========================================================================
    //  DerReader
    // ========================================================================
    /// <summary>类型 <c>DerReader</c>：职责与用法见下列公开成员。</summary>
    class DerReader
    {
    public:
        /// <summary>类型 <c>Header</c>：职责与用法见下列公开成员。</summary>
        struct Header
        {
            /// <summary>保存 <c>Class</c> 的状态；类型与取值范围见声明。</summary>
            TagClass Class = TagClass::Universal;
            /// <summary>保存 <c>Constructed</c> 的状态；类型与取值范围见声明。</summary>
            bool Constructed = false;
            /// <summary>保存 <c>TagNumber</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 TagNumber = 0;
            /// <summary>保存 <c>HeaderSize</c> 的状态；类型与取值范围见声明。</summary>
            SizeType HeaderSize = 0;
            /// <summary>保存 <c>ContentLength</c> 的状态；类型与取值范围见声明。</summary>
            SizeType ContentLength = 0;

            /// <summary>提供 <c>TotalSize</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
            [[nodiscard]] SizeType TotalSize() const noexcept { return HeaderSize + ContentLength; }
        };

        /// <summary>提供 <c>DerReader</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DerReader() = default;
        /// <summary>提供 <c>DerReader</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DerReader(const Byte* data, SizeType length) noexcept
            : dataPointer(data)
            , totalSize(data == nullptr ? 0 : length)
        {}

        /// <summary>提供 <c>DerReader</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DerReader(const Collections::List<Byte>& data) noexcept
            : DerReader(data.Data(), data.Count())
        {}

        /// <summary>判断当前对象是否具有 <c>HasData</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasData() const noexcept { return offset < totalSize; }
        /// <summary>提供 <c>Remaining</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Remaining() const noexcept
        {
            return offset < totalSize ? totalSize - offset : 0;
        }
        /// <summary>提供 <c>Position</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Position() const noexcept { return offset; }

        // ---- 头部 ----------------------------------------------------------
        /// <summary>提供 <c>Peek</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Header Peek() const
        {
            SizeType cursor = offset;
            return ParseHeader(cursor);
        }

        /// <summary>执行 <c>ReadHeader</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Header ReadHeader()
        {
            const Header header = ParseHeader(offset);
            offset += header.HeaderSize;
            return header;
        }

        // ---- 基本类型 ------------------------------------------------------
        /// <summary>执行 <c>ReadBoolean</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ReadBoolean()
        {
            const DerReader content = OpenPrimitive(TagClass::Universal, UniversalTag::Boolean);
            if (content.totalSize != 1)
            {
                Implementation::ThrowAsn1("BOOLEAN must encode exactly one byte.");
            }
            return content.dataPointer[0] != 0;
        }

        /// <summary>执行 <c>ReadInteger</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt ReadInteger()
        {
            const DerReader content = OpenPrimitive(TagClass::Universal, UniversalTag::Integer);
            return DecodeInteger(content);
        }

        /// <summary>原始补码字节（用于序列号等需要原样展示的场景）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadIntegerBytes()
        {
            const DerReader content = OpenPrimitive(TagClass::Universal, UniversalTag::Integer);
            Collections::List<Byte> bytes;
            for (SizeType i = 0; i < content.totalSize; ++i)
            {
                bytes.PushBack(content.dataPointer[i]);
            }
            return bytes;
        }

        /// <summary>执行 <c>ReadObjectIdentifier</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ReadObjectIdentifier()
        {
            const DerReader content = OpenPrimitive(TagClass::Universal,
                                                    UniversalTag::ObjectIdentifier);
            if (content.totalSize == 0)
            {
                Implementation::ThrowAsn1("OID cannot be empty.");
            }
            StringBuilder builder;
            UInt64 value = 0;
            bool first = true;
            for (SizeType i = 0; i < content.totalSize; ++i)
            {
                const Byte current = content.dataPointer[i];
                value = (value << 7) | static_cast<UInt64>(current & 0x7F);
                if ((current & 0x80) != 0)
                {
                    continue;
                }
                if (first)
                {
                    const UInt64 arc1 = value < 40 ? 0 : (value < 80 ? 1 : 2);
                    const UInt64 arc2 = value - arc1 * 40;
                    builder.Append(Runtime::Convert::ToString(static_cast<Int64>(arc1)));
                    builder.Append('.');
                    builder.Append(Runtime::Convert::ToString(static_cast<Int64>(arc2)));
                    first = false;
                }
                else
                {
                    builder.Append('.');
                    builder.Append(Runtime::Convert::ToString(static_cast<Int64>(value)));
                }
                value = 0;
            }
            if (first)
            {
                Implementation::ThrowAsn1("Truncated OID.");
            }
            return builder.ToStringMove();
        }

        /// <summary>执行 <c>ReadOctetString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadOctetString()
        {
            const DerReader content = OpenPrimitive(TagClass::Universal, UniversalTag::OctetString);
            Collections::List<Byte> bytes;
            for (SizeType i = 0; i < content.totalSize; ++i)
            {
                bytes.PushBack(content.dataPointer[i]);
            }
            return bytes;
        }

        /// <summary>去掉未使用位数后的比特串内容</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadBitString()
        {
            const DerReader content = OpenPrimitive(TagClass::Universal, UniversalTag::BitString);
            if (content.totalSize == 0)
            {
                Implementation::ThrowAsn1("BIT STRING is missing the unused-bits octet.");
            }
            const Byte unusedBits = content.dataPointer[0];
            if (unusedBits > 7)
            {
                Implementation::ThrowAsn1("Invalid unused-bits count.");
            }
            Collections::List<Byte> bytes;
            for (SizeType i = 1; i < content.totalSize; ++i)
            {
                bytes.PushBack(content.dataPointer[i]);
            }
            if (unusedBits != 0 && !bytes.IsEmpty())
            {
                bytes[bytes.Count() - 1] = static_cast<Byte>(bytes[bytes.Count() - 1] &
                                                            (0xFF << unusedBits));
            }
            return bytes;
        }

        /// <summary>执行 <c>ReadBitStringUnusedBits</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Byte ReadBitStringUnusedBits()
        {
            const DerReader content = OpenPrimitive(TagClass::Universal, UniversalTag::BitString);
            if (content.totalSize == 0)
            {
                Implementation::ThrowAsn1("BIT STRING is missing the unused-bits octet.");
            }
            return content.dataPointer[0];
        }

        /// <summary>字符串：UTF8String / PrintableString / IA5String / VisibleString / T61String</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ReadCharacterString()
        {
            const Header header = Peek();
            if (header.Class != TagClass::Universal)
            {
                Implementation::ThrowAsn1("Expected a character string.");
            }
            switch (static_cast<UniversalTag>(header.TagNumber))
            {
            case UniversalTag::Utf8String:
            case UniversalTag::PrintableString:
            case UniversalTag::Ia5String:
            case UniversalTag::VisibleString:
            case UniversalTag::T61String:
            case UniversalTag::NumericString:
            case UniversalTag::GeneralString:
                break;
            default:
                Implementation::ThrowAsn1("Expected a character string.");
            }
            const DerReader content = OpenPrimitive(header.Class, header.TagNumber,
                                                    header.Constructed);
            return String(reinterpret_cast<const char*>(content.dataPointer), content.totalSize);
        }

        /// <summary>UTCTime / GeneralizedTime → ISO 8601（"YYYY-MM-DDTHH:MM:SSZ"）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ReadTimeString()
        {
            const Header header = Peek();
            if (header.Class != TagClass::Universal)
            {
                Implementation::ThrowAsn1("Expected a time value.");
            }
            const bool utc = header.TagNumber == static_cast<UInt32>(UniversalTag::UtcTime);
            const bool generalized =
                header.TagNumber == static_cast<UInt32>(UniversalTag::GeneralizedTime);
            if (!utc && !generalized)
            {
                Implementation::ThrowAsn1("Expected UTCTime or GeneralizedTime.");
            }
            const DerReader content = OpenPrimitive(header.Class, header.TagNumber,
                                                    header.Constructed);
            const String raw(reinterpret_cast<const char*>(content.dataPointer), content.totalSize);

            SizeType index = 0;
            String year;
            if (utc)
            {
                if (raw.Length() < 11)
                {
                    Implementation::ThrowAsn1("Truncated UTCTime.");
                }
                const int shortYear = std::atoi(raw.SubString(0, 2).CStr());
                year = Runtime::Convert::ToString(static_cast<Int64>(shortYear < 50 ? 2000 + shortYear
                                                                                  : 1900 + shortYear));
                index = 2;
            }
            else
            {
                if (raw.Length() < 13)
                {
                    Implementation::ThrowAsn1("Truncated GeneralizedTime.");
                }
                year = raw.SubString(0, 4);
                index = 4;
            }

            const String month = raw.SubString(index, 2);
            const String day = raw.SubString(index + 2, 2);
            const String hour = raw.SubString(index + 4, 2);
            const String minute = raw.SubString(index + 6, 2);
            String second = String("00");
            if (raw.Length() >= index + 10 && raw[index + 8] >= '0' && raw[index + 8] <= '9')
            {
                second = raw.SubString(index + 8, 2);
            }

            StringBuilder builder;
            builder.Append(year);
            builder.Append('-');
            builder.Append(month);
            builder.Append('-');
            builder.Append(day);
            builder.Append('T');
            builder.Append(hour);
            builder.Append(':');
            builder.Append(minute);
            builder.Append(':');
            builder.Append(second);
            builder.Append('Z');
            return builder.ToStringMove();
        }

        /// <summary>执行 <c>ReadNull</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ReadNull()
        {
            const DerReader content = OpenPrimitive(TagClass::Universal, UniversalTag::Null);
            if (content.totalSize != 0)
            {
                Implementation::ThrowAsn1("NULL must have empty content.");
            }
        }

        // ---- 容器 ----------------------------------------------------------
        /// <summary>执行 <c>ReadSequence</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DerReader ReadSequence()
        {
            return OpenConstructed(TagClass::Universal, static_cast<UInt32>(UniversalTag::Sequence));
        }

        /// <summary>执行 <c>ReadSet</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DerReader ReadSet()
        {
            return OpenConstructed(TagClass::Universal, static_cast<UInt32>(UniversalTag::Set));
        }

        /// <summary>上下文标签：[n] EXPLICIT 或隐式原始内容</summary>
        /// <param name="tagNumber">其类型与用途由方法签名决定。</param>
        /// <param name="constructed">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DerReader ReadContextSpecific(UInt32 tagNumber, bool* constructed = nullptr)
        {
            const Header header = ParseHeader(offset);
            if (header.Class != TagClass::ContextSpecific || header.TagNumber != tagNumber)
            {
                Implementation::ThrowAsn1("Unexpected context-specific tag.");
            }
            if (constructed != nullptr)
            {
                *constructed = header.Constructed;
            }
            offset += header.HeaderSize;
            const DerReader content(dataPointer + offset, header.ContentLength);
            offset += header.ContentLength;
            return content;
        }

        /// <summary>完整 TLV 的原始字节</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadEncodedValue()
        {
            const Header header = ParseHeader(offset);
            Collections::List<Byte> bytes;
            const SizeType total = header.TotalSize();
            for (SizeType i = 0; i < total; ++i)
            {
                bytes.PushBack(dataPointer[offset + i]);
            }
            offset += total;
            return bytes;
        }

        /// <summary>提供 <c>Skip</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Skip()
        {
            const Header header = ParseHeader(offset);
            offset += header.TotalSize();
        }

        /// <summary>剩余内容的原始视图（不做标签检查）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadRemaining()
        {
            Collections::List<Byte> bytes;
            while (offset < totalSize)
            {
                bytes.PushBack(dataPointer[offset++]);
            }
            return bytes;
        }

    private:
        /// <summary>内部：读头部并把 offset 推进到内容之后，返回内容视图</summary>
        /// <param name="expectedClass">其类型与用途由方法签名决定。</param>
        /// <param name="expectedTag">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DerReader OpenPrimitive(TagClass expectedClass, UniversalTag expectedTag)
        {
            return OpenPrimitive(expectedClass, static_cast<UInt32>(expectedTag), false);
        }

        [[nodiscard]] DerReader OpenPrimitive(TagClass expectedClass, UInt32 expectedTag,
                                              bool constructed)
        {
            const Header header = ReadHeader();
            if (header.Class != expectedClass || header.TagNumber != expectedTag)
            {
                Implementation::ThrowAsn1("Unexpected ASN.1 tag.");
            }
            if (header.Constructed != constructed)
            {
                Implementation::ThrowAsn1("Unexpected ASN.1 encoding (constructed bit).");
            }
            if (offset + header.ContentLength > totalSize)
            {
                Implementation::ThrowAsn1("Truncated ASN.1 content.");
            }
            const DerReader content(dataPointer + offset, header.ContentLength);
            offset += header.ContentLength;
            return content;
        }

        /// <summary>执行 <c>OpenConstructed</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="expectedClass">其类型与用途由方法签名决定。</param>
        /// <param name="expectedTag">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DerReader OpenConstructed(TagClass expectedClass, UInt32 expectedTag)
        {
            const Header header = ReadHeader();
            if (header.Class != expectedClass || header.TagNumber != expectedTag ||
                !header.Constructed)
            {
                Implementation::ThrowAsn1("Expected a constructed ASN.1 value.");
            }
            if (offset + header.ContentLength > totalSize)
            {
                Implementation::ThrowAsn1("Truncated ASN.1 content.");
            }
            const DerReader content(dataPointer + offset, header.ContentLength);
            offset += header.ContentLength;
            return content;
        }

        /// <summary>从 start 处解析 TLV 头部（不移动游标）</summary>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Header ParseHeader(SizeType start) const
        {
            Header header;
            SizeType cursor = start;
            if (cursor >= totalSize)
            {
                Implementation::ThrowAsn1("Unexpected end of ASN.1 data.");
            }
            const Byte initial = dataPointer[cursor++];
            header.Class = static_cast<TagClass>((initial >> 6) & 0x03);
            header.Constructed = (initial & 0x20) != 0;
            header.TagNumber = initial & 0x1F;
            if (header.TagNumber == 0x1F)
            {
                header.TagNumber = 0;
                while (true)
                {
                    if (cursor >= totalSize)
                    {
                        Implementation::ThrowAsn1("Truncated high-tag-number form.");
                    }
                    const Byte value = dataPointer[cursor++];
                    header.TagNumber = (header.TagNumber << 7) | (value & 0x7F);
                    if ((value & 0x80) == 0)
                    {
                        break;
                    }
                }
            }

            if (cursor >= totalSize)
            {
                Implementation::ThrowAsn1("Truncated ASN.1 length.");
            }
            const Byte lengthByte = dataPointer[cursor++];
            if (lengthByte == 0x80)
            {
                Implementation::ThrowAsn1("Indefinite lengths are not valid DER.");
            }
            if (lengthByte < 0x80)
            {
                header.ContentLength = lengthByte;
            }
            else
            {
                const SizeType byteCount = lengthByte & 0x7F;
                if (byteCount > 4)
                {
                    Implementation::ThrowAsn1("ASN.1 length is too large.");
                }
                SizeType length = 0;
                for (SizeType i = 0; i < byteCount; ++i)
                {
                    if (cursor >= totalSize)
                    {
                        Implementation::ThrowAsn1("Truncated ASN.1 length.");
                    }
                    length = (length << 8) | dataPointer[cursor++];
                }
                header.ContentLength = length;
            }
            header.HeaderSize = cursor - start;
            if (cursor + header.ContentLength > totalSize)
            {
                Implementation::ThrowAsn1("ASN.1 content exceeds the buffer.");
            }
            return header;
        }

        /// <summary>提供 <c>DecodeInteger</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="content">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Mathematics::BigInt DecodeInteger(const DerReader& content)
        {
            if (content.totalSize == 0)
            {
                Implementation::ThrowAsn1("INTEGER cannot be empty.");
            }
            const Byte first = content.dataPointer[0];
            if ((first & 0x80) == 0)
            {
                return Implementation::FromBigEndian(content.dataPointer, content.totalSize);
            }
            // 负数：按补码转换
            Mathematics::BigInt magnitude(static_cast<Int64>(0));
            for (SizeType i = 0; i < content.totalSize; ++i)
            {
                magnitude = (magnitude << 8) |
                            Mathematics::BigInt(static_cast<Int64>(
                                static_cast<Byte>(~content.dataPointer[i])));
            }
            return -(magnitude + Mathematics::BigInt(static_cast<Int64>(1)));
        }

        /// <summary>保存 <c>dataPointer</c> 的状态；类型与取值范围见声明。</summary>
        const Byte* dataPointer = nullptr;
        /// <summary>保存 <c>totalSize</c> 的状态；类型与取值范围见声明。</summary>
        SizeType totalSize = 0;
        /// <summary>保存 <c>offset</c> 的状态；类型与取值范围见声明。</summary>
        SizeType offset = 0;
    };

    // ========================================================================
    //  DerWriter
    // ========================================================================
    /// <summary>类型 <c>DerWriter</c>：职责与用法见下列公开成员。</summary>
    class DerWriter
    {
    public:
        /// <summary>别名 <c>BodyWriter</c>：等价于声明中的目标类型。</summary>
        using BodyWriter = Delegate<void(DerWriter&)>;

        /// <summary>提供 <c>DerWriter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DerWriter() = default;

        /// <summary>提供 <c>Bytes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& Bytes() const noexcept { return buffer; }
        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Length() const noexcept { return buffer.Count(); }
        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> Encode() const { return buffer; }
        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept { buffer.Clear(); }

        /// <summary>执行 <c>WriteNull</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteNull() { WriteTagAndLength(TagClass::Universal, UniversalTag::Null, false, 0); }

        /// <summary>执行 <c>WriteBoolean</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteBoolean(bool value)
        {
            WriteTagAndLength(TagClass::Universal, UniversalTag::Boolean, false, 1);
            buffer.PushBack(value ? static_cast<Byte>(0xFF) : static_cast<Byte>(0x00));
        }

        /// <summary>执行 <c>WriteInteger</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteInteger(const Mathematics::BigInt& value)
        {
            const Collections::List<Byte> encoded = Implementation::ToTwosComplement(value);
            WriteTagAndLength(TagClass::Universal, UniversalTag::Integer, false, encoded.Count());
            for (SizeType i = 0; i < encoded.Count(); ++i)
            {
                buffer.PushBack(encoded[i]);
            }
        }

        /// <summary>执行 <c>WriteInteger</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteInteger(Int64 value)
        {
            WriteInteger(Mathematics::BigInt(value));
        }

        /// <summary>执行 <c>WriteOctetString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteOctetString(const Byte* data, SizeType length)
        {
            WriteTagAndLength(TagClass::Universal, UniversalTag::OctetString, false, length);
            for (SizeType i = 0; i < length; ++i)
            {
                buffer.PushBack(data[i]);
            }
        }

        /// <summary>执行 <c>WriteOctetString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteOctetString(const Collections::List<Byte>& data)
        {
            WriteOctetString(data.Data(), data.Count());
        }

        /// <summary>执行 <c>WriteBitString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="unusedBits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteBitString(const Byte* data, SizeType length, Byte unusedBits = 0)
        {
            WriteTagAndLength(TagClass::Universal, UniversalTag::BitString, false, length + 1);
            buffer.PushBack(unusedBits);
            for (SizeType i = 0; i < length; ++i)
            {
                buffer.PushBack(data[i]);
            }
        }

        /// <summary>执行 <c>WriteBitString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="unusedBits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteBitString(const Collections::List<Byte>& data, Byte unusedBits = 0)
        {
            WriteBitString(data.Data(), data.Count(), unusedBits);
        }

        /// <summary>执行 <c>WriteObjectIdentifier</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="oid">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteObjectIdentifier(const String& oid)
        {
            // 先把点分文本拆成整数序列
            Collections::List<UInt64> arcs;
            SizeType start = 0;
            while (start <= oid.Length())
            {
                const SizeType dot = oid.IndexOf('.', start);
                const String part = dot == InvalidIndex ? oid.SubString(start, oid.Length() - start)
                                                        : oid.SubString(start, dot - start);
                if (!part.IsEmpty())
                {
                    char* end = nullptr;
                    const unsigned long long value = std::strtoull(part.CStr(), &end, 10);
                    if (end == part.CStr())
                    {
                        Implementation::ThrowAsn1("Invalid OID component.");
                    }
                    arcs.PushBack(static_cast<UInt64>(value));
                }
                if (dot == InvalidIndex)
                {
                    break;
                }
                start = dot + 1;
            }
            if (arcs.Count() < 2)
            {
                Implementation::ThrowAsn1("OID needs at least two components.");
            }

            Collections::List<Byte> encoded;
            EncodeBase128(arcs[0] * 40 + arcs[1], encoded);
            for (SizeType i = 2; i < arcs.Count(); ++i)
            {
                EncodeBase128(arcs[i], encoded);
            }

            WriteTagAndLength(TagClass::Universal, UniversalTag::ObjectIdentifier, false,
                              encoded.Count());
            for (SizeType i = 0; i < encoded.Count(); ++i)
            {
                buffer.PushBack(encoded[i]);
            }
        }

        /// <summary>执行 <c>WriteUtf8String</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteUtf8String(const String& text)
        {
            WriteTagAndLength(TagClass::Universal, UniversalTag::Utf8String, false, text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                buffer.PushBack(static_cast<Byte>(text[i]));
            }
        }

        /// <summary>ISO 8601（"2024-01-01T00:00:00Z"）-&gt; UTCTime（"240101000000Z"）</summary>
        /// <param name="isoTime">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteUtcTime(const String& isoTime)
        {
            StringBuilder digitBuilder;
            const SizeType isoTimeLength = isoTime.Length();
            for (SizeType i = 0; i < isoTimeLength; ++i)
            {
                const char value = isoTime[i];
                if (value >= '0' && value <= '9')
                {
                    digitBuilder.Append(value);
                }
            }
            const String digits = digitBuilder.ToString();
            if (digits.Length() < 14)
            {
                Implementation::ThrowAsn1("Invalid ISO time for UTCTime.");
            }
            const String text = digits.SubString(2, 12) + String("Z");
            WriteTagAndLength(TagClass::Universal, UniversalTag::UtcTime, false, text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                buffer.PushBack(static_cast<Byte>(text[i]));
            }
        }

        /// <summary>ISO 8601 -&gt; GeneralizedTime（"20240101000000Z"）</summary>
        /// <param name="isoTime">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteGeneralizedTime(const String& isoTime)
        {
            StringBuilder digits;
            const SizeType isoTimeLength = isoTime.Length();
            for (SizeType i = 0; i < isoTimeLength; ++i)
            {
                const char value = isoTime[i];
                if (value >= '0' && value <= '9')
                {
                    digits.Append(value);
                }
            }
            const String text = digits.ToString() + String("Z");
            WriteTagAndLength(TagClass::Universal, UniversalTag::GeneralizedTime, false,
                              text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                buffer.PushBack(static_cast<Byte>(text[i]));
            }
        }

        /// <summary>执行 <c>WritePrintableString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WritePrintableString(const String& text)
        {
            WriteTagAndLength(TagClass::Universal, UniversalTag::PrintableString, false,
                              text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                buffer.PushBack(static_cast<Byte>(text[i]));
            }
        }

        /// <summary>执行 <c>WriteSequence</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteSequence(const BodyWriter& body)
        {
            WriteConstructed(TagClass::Universal, static_cast<UInt32>(UniversalTag::Sequence), body);
        }

        /// <summary>执行 <c>WriteSet</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteSet(const BodyWriter& body)
        {
            WriteConstructed(TagClass::Universal, static_cast<UInt32>(UniversalTag::Set), body);
        }

        /// <summary>执行 <c>WriteContextSpecific</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="tagNumber">其类型与用途由方法签名决定。</param>
        /// <param name="constructed">其类型与用途由方法签名决定。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteContextSpecific(UInt32 tagNumber, bool constructed, const BodyWriter& body)
        {
            WriteConstructed(TagClass::ContextSpecific, tagNumber, body, constructed);
        }

        /// <summary>直接写入一段已经编码好的 TLV</summary>
        /// <param name="encoded">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEncodedValue(const Collections::List<Byte>& encoded)
        {
            for (SizeType i = 0; i < encoded.Count(); ++i)
            {
                buffer.PushBack(encoded[i]);
            }
        }

    private:
        /// <summary>提供 <c>EncodeBase128</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void EncodeBase128(UInt64 value, Collections::List<Byte>& output)
        {
            Byte temporary[10];
            SizeType count = 0;
            do
            {
                temporary[count++] = static_cast<Byte>(value & 0x7F);
                value >>= 7;
            } while (value != 0);
            while (count > 0)
            {
                --count;
                Byte current = temporary[count];
                if (count > 0)
                {
                    current = static_cast<Byte>(current | 0x80);
                }
                output.PushBack(current);
            }
        }

        /// <summary>执行 <c>WriteTagAndLength</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="tagClass">其类型与用途由方法签名决定。</param>
        /// <param name="tag">其类型与用途由方法签名决定。</param>
        /// <param name="constructed">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteTagAndLength(TagClass tagClass, UniversalTag tag, bool constructed, SizeType length)
        {
            WriteTagAndLength(tagClass, static_cast<UInt32>(tag), constructed, length);
        }

        /// <summary>执行 <c>WriteTagAndLength</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="tagClass">其类型与用途由方法签名决定。</param>
        /// <param name="tagNumber">其类型与用途由方法签名决定。</param>
        /// <param name="constructed">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteTagAndLength(TagClass tagClass, UInt32 tagNumber, bool constructed, SizeType length)
        {
            const Byte initial = static_cast<Byte>((static_cast<Byte>(tagClass) << 6) |
                                                   (constructed ? 0x20 : 0x00) |
                                                   (tagNumber < 31 ? static_cast<Byte>(tagNumber) : 0x1F));
            buffer.PushBack(initial);
            if (tagNumber >= 31)
            {
                Byte temporary[5];
                SizeType count = 0;
                UInt32 value = tagNumber;
                do
                {
                    temporary[count++] = static_cast<Byte>(value & 0x7F);
                    value >>= 7;
                } while (value != 0);
                while (count > 0)
                {
                    --count;
                    Byte current = temporary[count];
                    if (count > 0)
                    {
                        current = static_cast<Byte>(current | 0x80);
                    }
                    buffer.PushBack(current);
                }
            }

            if (length < 0x80)
            {
                buffer.PushBack(static_cast<Byte>(length));
                return;
            }
            Byte temporary[8];
            SizeType count = 0;
            SizeType value = length;
            while (value != 0)
            {
                temporary[count++] = static_cast<Byte>(value & 0xFF);
                value >>= 8;
            }
            buffer.PushBack(static_cast<Byte>(0x80 | count));
            while (count > 0)
            {
                --count;
                buffer.PushBack(temporary[count]);
            }
        }

        void WriteConstructed(TagClass tagClass, UInt32 tagNumber, const BodyWriter& body,
                              bool constructed = true)
        {
            DerWriter nested;
            body(nested);
            WriteTagAndLength(tagClass, tagNumber, constructed, nested.buffer.Count());
            for (SizeType i = 0; i < nested.buffer.Count(); ++i)
            {
                buffer.PushBack(nested.buffer[i]);
            }
        }

        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> buffer;
    };

}  // namespace ASL::Cryptography::Asn1
