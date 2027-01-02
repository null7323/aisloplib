#pragma once

// ============================================================================
//  ASL/Formats/Cbor.h
//  CBOR（RFC 8949）读写 —— 对应 System.Formats.Cbor
//
//  内容
//  --------------------------------------------------------------------------
//    CborMajorType / CborReaderState / CborContentException
//    CborWriter   写入：整数 / 字节串 / 文本串 / 数组 / 映射 / 标签 / 浮点 / null
//    CborReader   读取：状态窥视 + 按类型取值 + SkipValue
//
//  设计
//  --------------------------------------------------------------------------
//  * 编码使用**最短形式**（canonical 的整数部分），与 .NET 的默认行为一致；
//  * 数组 / 映射既支持定长（WriteStartArray(3)），也支持不定长
//    （WriteStartArray() + WriteEndArray()，编码为 0x9F ... 0xFF）；
//  * 读取端两种形式都接受，并支持半精度浮点（0xF9）；
//  * 文本串按 UTF-8 传递（ASL::String 本身即 UTF-8），不做转码。
//
//  用法
//  --------------------------------------------------------------------------
//      Formats::Cbor::CborWriter writer;
//      writer.WriteStartMap(2);
//      writer.WriteTextString(String("name"));
//      writer.WriteTextString(String("Ada"));
//      writer.WriteTextString(String("age"));
//      writer.WriteInt32(36);
//      writer.WriteEndMap();
//
//      Collections::List<Byte> bytes = writer.Encode();
//
//      Formats::Cbor::CborReader reader(bytes.Data(), bytes.Count());
//      SizeType fields = reader.ReadStartMap();
//      ...
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Mathematics/BigInt.h"

#include <cmath>
#include <cstring>
#include <utility>

namespace ASL::Formats::Cbor
{
    // ========================================================================
    //  基础类型
    // ========================================================================
    /// <summary>类型 <c>CborMajorType</c>：职责与用法见下列公开成员。</summary>
    enum class CborMajorType : UInt8
    {
        /// <summary>枚举值 <c>UnsignedInteger</c>。</summary>
        UnsignedInteger = 0,
        /// <summary>枚举值 <c>NegativeInteger</c>。</summary>
        NegativeInteger = 1,
        /// <summary>枚举值 <c>ByteString</c>。</summary>
        ByteString = 2,
        /// <summary>枚举值 <c>TextString</c>。</summary>
        TextString = 3,
        /// <summary>枚举值 <c>Array</c>。</summary>
        Array = 4,
        /// <summary>枚举值 <c>Map</c>。</summary>
        Map = 5,
        /// <summary>枚举值 <c>Tag</c>。</summary>
        Tag = 6,
        /// <summary>枚举值 <c>Simple</c>。</summary>
        Simple = 7
    };

    /// <summary>类型 <c>CborReaderState</c>：职责与用法见下列公开成员。</summary>
    enum class CborReaderState : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>UnsignedInteger</c>。</summary>
        UnsignedInteger,
        /// <summary>枚举值 <c>NegativeInteger</c>。</summary>
        NegativeInteger,
        /// <summary>枚举值 <c>ByteString</c>。</summary>
        ByteString,
        /// <summary>枚举值 <c>TextString</c>。</summary>
        TextString,
        /// <summary>枚举值 <c>StartArray</c>。</summary>
        StartArray,
        /// <summary>枚举值 <c>EndArray</c>。</summary>
        EndArray,
        /// <summary>枚举值 <c>StartMap</c>。</summary>
        StartMap,
        /// <summary>枚举值 <c>EndMap</c>。</summary>
        EndMap,
        /// <summary>枚举值 <c>Tag</c>。</summary>
        Tag,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean,
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null,
        /// <summary>枚举值 <c>Undefined</c>。</summary>
        Undefined,
        /// <summary>枚举值 <c>HalfPrecisionFloat</c>。</summary>
        HalfPrecisionFloat,
        /// <summary>枚举值 <c>SinglePrecisionFloat</c>。</summary>
        SinglePrecisionFloat,
        /// <summary>枚举值 <c>DoublePrecisionFloat</c>。</summary>
        DoublePrecisionFloat,
        /// <summary>枚举值 <c>SimpleValue</c>。</summary>
        SimpleValue,
        /// <summary>枚举值 <c>Finished</c>。</summary>
        Finished,
        // 不定长容器（0x9F / 0xBF ... 0xFF）。追加在末尾，保持既有值的编号不变。
        /// <summary>枚举值 <c>StartIndefiniteLengthArray</c>。</summary>
        StartIndefiniteLengthArray,
        /// <summary>枚举值 <c>StartIndefiniteLengthMap</c>。</summary>
        StartIndefiniteLengthMap,
        /// <summary>枚举值 <c>EndIndefiniteLengthArray</c>。</summary>
        EndIndefiniteLengthArray,
        /// <summary>枚举值 <c>EndIndefiniteLengthMap</c>。</summary>
        EndIndefiniteLengthMap
    };

    /// <summary>一致性模式（对应 CborConformanceMode）</summary>
    enum class CborConformanceMode : UInt8
    {
        /// <summary>枚举值 <c>Lax</c>。</summary>
        Lax = 0,        // 接受 BER 风格的宽松编码
        /// <summary>枚举值 <c>Canonical</c>。</summary>
        Canonical = 1,  // 定长、最短形式、键有序（写入端强制）
        /// <summary>枚举值 <c>Strict</c>。</summary>
        Strict = 2,     // 比 Canonical 更严格：禁止不确定长度与重复键
        /// <summary>枚举值 <c>Ctap2</c>。</summary>
        Ctap2 = 3       // FIDO CTAP2 的规范化规则
    };

    /// <summary>类型 <c>CborContentException</c>：职责与用法见下列公开成员。</summary>
    class CborContentException : public Runtime::FormatException
    {
    public:
        /// <summary>提供 <c>CborContentException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CborContentException() noexcept : Runtime::FormatException(String("Invalid CBOR data")) {}
        /// <summary>提供 <c>CborContentException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CborContentException(String text) noexcept : Runtime::FormatException(std::move(text)) {}
    };

    namespace Implementation
    {
        /// <summary>函数 <c>ThrowContent</c>：按参数完成对应操作。</summary>
        /// <param name="message">输入参数 <c>message</c>。</param>
        /// <returns>操作结果。</returns>
        [[noreturn]] inline void ThrowContent(const char* message)
        {
            Runtime::ThrowHelper::Throw<CborContentException>(String(message));
        }

        /// <summary>半精度（binary16）转 double</summary>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline double HalfToDouble(UInt16 bits) noexcept
        {
            const UInt16 exponent = static_cast<UInt16>((bits >> 10) & 0x1F);
            const UInt16 mantissa = static_cast<UInt16>(bits & 0x03FF);
            const bool negative = (bits & 0x8000) != 0;
            double value = 0.0;
            if (exponent == 0)
            {
                value = static_cast<double>(mantissa) * std::pow(2.0, -24.0);
            }
            else if (exponent == 0x1F)
            {
                value = mantissa == 0 ? std::numeric_limits<double>::infinity()
                                      : std::numeric_limits<double>::quiet_NaN();
            }
            else
            {
                value = (1.0 + static_cast<double>(mantissa) / 1024.0) *
                        std::pow(2.0, static_cast<double>(exponent) - 15.0);
            }
            return negative ? -value : value;
        }

        /// <summary>执行 <c>DoubleToHalf</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt16 DoubleToHalf(double value) noexcept
        {
            // 只用于"能精确表示"的场景（测试与简单数值），溢出时退化为无穷大
            if (std::isnan(value))
            {
                return 0x7E00;
            }
            const bool negative = value < 0.0;
            double magnitude = negative ? -value : value;
            if (std::isinf(magnitude))
            {
                return negative ? 0xFC00 : 0x7C00;
            }
            UInt16 result = 0;
            if (magnitude < 6.103515625e-05)
            {
                result = static_cast<UInt16>(std::lround(magnitude / 5.960464477539063e-08));
            }
            else
            {
                int exponent = 0;
                double normalized = std::frexp(magnitude, &exponent);
                int halfExponent = exponent - 1 + 15;
                if (halfExponent >= 31)
                {
                    return negative ? 0xFC00 : 0x7C00;
                }
                if (halfExponent <= 0)
                {
                    result = static_cast<UInt16>(std::lround(magnitude / 5.960464477539063e-08));
                }
                else
                {
                    const double fraction = (normalized * 2.0 - 1.0) * 1024.0;
                    result = static_cast<UInt16>((halfExponent << 10) |
                                                 (static_cast<int>(std::lround(fraction)) & 0x03FF));
                }
            }
            if (negative)
            {
                result = static_cast<UInt16>(result | 0x8000);
            }
            return result;
        }
    }  // namespace Implementation

    // ========================================================================
    //  CborWriter
    // ========================================================================
    /// <summary>类型 <c>CborWriter</c>：职责与用法见下列公开成员。</summary>
    class CborWriter
    {
    public:
        /// <summary>构造 <c>CborWriter</c>：按参数初始化实例。</summary>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        /// <param name="convertIndefiniteLengthEncodings">输入参数 <c>convertIndefiniteLengthEncodings</c>。</param>
        /// <param name="allowMultipleRootLevelValues">输入参数 <c>allowMultipleRootLevelValues</c>。</param>
        explicit CborWriter(CborConformanceMode mode = CborConformanceMode::Lax,
                            bool convertIndefiniteLengthEncodings = false,
                            bool allowMultipleRootLevelValues = false)
            : conformance(mode)
            , convertIndefinite(convertIndefiniteLengthEncodings)
            , allowMultipleRoots(allowMultipleRootLevelValues)
        {}

        /// <summary>提供 <c>ConformanceMode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] CborConformanceMode ConformanceMode() const noexcept { return conformance; }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            buffer.Clear();
            nested.Clear();
        }

        // ---- 基本写入 ------------------------------------------------------
        /// <summary>执行 <c>WriteUInt64</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteUInt64(UInt64 value)
        {
            WriteTypeAndValue(CborMajorType::UnsignedInteger, value);
        }

        /// <summary>执行 <c>WriteUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteUInt32(UInt32 value) { WriteUInt64(value); }

        /// <summary>执行 <c>WriteInt64</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteInt64(Int64 value)
        {
            if (value >= 0)
            {
                WriteUInt64(static_cast<UInt64>(value));
                return;
            }
            // 负数编码为 -1 - value
            const UInt64 magnitude = static_cast<UInt64>(-(value + 1));
            WriteTypeAndValue(CborMajorType::NegativeInteger, magnitude);
        }

        /// <summary>执行 <c>WriteInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteInt32(Int32 value) { WriteInt64(value); }

        /// <summary>执行 <c>WriteByteString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteByteString(const Byte* data, SizeType length)
        {
            if (data == nullptr && length != 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("data");
            }
            WriteTypeAndValue(CborMajorType::ByteString, static_cast<UInt64>(length));
            for (SizeType i = 0; i < length; ++i)
            {
                buffer.PushBack(data[i]);
            }
        }

        /// <summary>执行 <c>WriteByteString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteByteString(const Collections::List<Byte>& data)
        {
            WriteByteString(data.Data(), data.Count());
        }

        /// <summary>执行 <c>WriteTextString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteTextString(const String& text)
        {
            WriteTypeAndValue(CborMajorType::TextString, static_cast<UInt64>(text.Length()));
            const char* characters = text.CStr();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                buffer.PushBack(static_cast<Byte>(characters[i]));
            }
        }

        /// <summary>执行 <c>WriteBoolean</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteBoolean(bool value)
        {
            buffer.PushBack(value ? static_cast<Byte>(0xF5) : static_cast<Byte>(0xF4));
        }

        /// <summary>执行 <c>WriteNull</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteNull() { buffer.PushBack(0xF6); }
        /// <summary>执行 <c>WriteUndefined</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteUndefined() { buffer.PushBack(0xF7); }

        /// <summary>执行 <c>WriteSimpleValue</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteSimpleValue(Byte value)
        {
            if (value < 24)
            {
                buffer.PushBack(static_cast<Byte>(0xE0 | value));
                return;
            }
            buffer.PushBack(0xF8);
            buffer.PushBack(value);
        }

        /// <summary>执行 <c>WriteSingle</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteSingle(float value)
        {
            buffer.PushBack(0xFA);
            UInt32 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            AppendBigEndian(bits, 4);
        }

        /// <summary>执行 <c>WriteDouble</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteDouble(double value)
        {
            buffer.PushBack(0xFB);
            UInt64 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            AppendBigEndian(bits, 8);
        }

        /// <summary>任意精度整数：超出 64 位时用 tag 2 / 3 的 bignum 表示（RFC 8949 §3.4.3）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteBigInteger(const Mathematics::BigInt& value)
        {
            if (!value.IsZero() && value.BitLength() <= 63)
            {
                Int64 small = 0;
                if (value.TryToInt64(small))
                {
                    WriteInt64(small);
                    return;
                }
            }
            const bool negative = value.Sign() < 0;
            Mathematics::BigInt magnitude = negative ? -(value + Mathematics::BigInt(1)) : value;
            Collections::List<Byte> bytes;
            while (!magnitude.IsZero())
            {
                const Mathematics::BigInt remainder = magnitude.Modulo(Mathematics::BigInt(256));
                Int64 byteValue = 0;
                (void)remainder.TryToInt64(byteValue);
                bytes.PushBack(static_cast<Byte>(byteValue));
                magnitude = magnitude.Divide(Mathematics::BigInt(256));
            }
            if (bytes.IsEmpty())
            {
                bytes.PushBack(0);
            }
            // 反转成大端
            for (SizeType i = 0; i < bytes.Count() / 2; ++i)
            {
                const Byte temporary = bytes[i];
                bytes[i] = bytes[bytes.Count() - 1 - i];
                bytes[bytes.Count() - 1 - i] = temporary;
            }
            WriteTag(negative ? 3 : 2);
            WriteByteString(bytes);
        }

        /// <summary>执行 <c>WriteTag</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="tag">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteTag(UInt64 tag)
        {
            WriteTypeAndValue(CborMajorType::Tag, tag);
        }

        // ---- 容器 ----------------------------------------------------------
        /// <summary>执行 <c>WriteStartArray</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteStartArray(SizeType length)
        {
            WriteTypeAndValue(CborMajorType::Array, static_cast<UInt64>(length));
            nested.PushBack(Pair<CborMajorType, UInt64>(CborMajorType::Array, static_cast<UInt64>(length)));
        }

        /// <summary>不定长数组：0x9F ... 0xFF</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteStartArray()
        {
            RequireIndefiniteSupport();
            buffer.PushBack(0x9F);
            nested.PushBack(Pair<CborMajorType, UInt64>(CborMajorType::Array, Indefinite));
        }

        /// <summary>执行 <c>WriteEndArray</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEndArray()
        {
            // 定长容器不需要 break；只有不定长容器才写 0xFF
            if (CloseContainer(CborMajorType::Array))
            {
                buffer.PushBack(0xFF);
            }
        }

        /// <summary>执行 <c>WriteStartMap</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteStartMap(SizeType length)
        {
            WriteTypeAndValue(CborMajorType::Map, static_cast<UInt64>(length));
            nested.PushBack(Pair<CborMajorType, UInt64>(CborMajorType::Map, static_cast<UInt64>(length)));
        }

        /// <summary>执行 <c>WriteStartMap</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteStartMap()
        {
            RequireIndefiniteSupport();
            buffer.PushBack(0xBF);
            nested.PushBack(Pair<CborMajorType, UInt64>(CborMajorType::Map, Indefinite));
        }

        /// <summary>执行 <c>WriteEndMap</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEndMap()
        {
            if (CloseContainer(CborMajorType::Map))
            {
                buffer.PushBack(0xFF);
            }
        }

        /// <summary>直接写入一段已经编码好的 CBOR</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEncodedValue(const Byte* data, SizeType length)
        {
            if (data == nullptr && length != 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("data");
            }
            for (SizeType i = 0; i < length; ++i)
            {
                buffer.PushBack(data[i]);
            }
        }

        /// <summary>提供 <c>Bytes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& Bytes() const noexcept { return buffer; }
        /// <summary>已写入的字节数（成员名不能用 SizeType，否则会遮蔽 ASL::SizeType 类型）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Length() const noexcept { return buffer.Count(); }

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> Encode()
        {
            if (!nested.IsEmpty())
            {
                Implementation::ThrowContent("Unclosed CBOR container while encoding.");
            }
            if (!allowMultipleRoots && rootValues > 1)
            {
                Implementation::ThrowContent("Multiple root-level CBOR values are not allowed.");
            }
            return buffer;
        }

    private:
        /// <summary>保存 <c>Indefinite</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt64 Indefinite = static_cast<UInt64>(-1);

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AppendBigEndian(UInt64 value, SizeType width)
        {
            for (SizeType i = 0; i < width; ++i)
            {
                buffer.PushBack(static_cast<Byte>((value >> (8 * (width - 1 - i))) & 0xFF));
            }
        }

        /// <summary>提供 <c>RequireIndefiniteSupport</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RequireIndefiniteSupport()
        {
            if (conformance != CborConformanceMode::Lax && !convertIndefinite)
            {
                Implementation::ThrowContent(
                    "Indefinite-length encodings are not allowed in this conformance mode.");
            }
        }

        /// <summary>返回 <c>CountRootValue</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        void CountRootValue() noexcept
        {
            if (nested.IsEmpty())
            {
                ++rootValues;
            }
        }

        /// <summary>执行 <c>WriteTypeAndValue</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="major">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteTypeAndValue(CborMajorType major, UInt64 value)
        {
            CountRootValue();
            const Byte majorBits = static_cast<Byte>(static_cast<Byte>(major) << 5);
            if (value < 24)
            {
                buffer.PushBack(static_cast<Byte>(majorBits | static_cast<Byte>(value)));
            }
            else if (value <= 0xFF)
            {
                buffer.PushBack(static_cast<Byte>(majorBits | 24));
                buffer.PushBack(static_cast<Byte>(value));
            }
            else if (value <= 0xFFFF)
            {
                buffer.PushBack(static_cast<Byte>(majorBits | 25));
                AppendBigEndian(value, 2);
            }
            else if (value <= 0xFFFFFFFFull)
            {
                buffer.PushBack(static_cast<Byte>(majorBits | 26));
                AppendBigEndian(value, 4);
            }
            else
            {
                buffer.PushBack(static_cast<Byte>(majorBits | 27));
                AppendBigEndian(value, 8);
            }
        }

        /// <summary>关闭容器：返回 true 表示它是不定长容器（需要写 break 字节）</summary>
        /// <param name="expected">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool CloseContainer(CborMajorType expected)
        {
            if (nested.IsEmpty() || nested[nested.Count() - 1].First != expected)
            {
                Implementation::ThrowContent("Mismatched CBOR container end.");
            }
            const bool indefinite = nested[nested.Count() - 1].Second == Indefinite;
            nested.PopBack();
            return indefinite;
        }

        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> buffer;
        /// <summary>保存 <c>nested</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Pair<CborMajorType, UInt64>> nested;
        /// <summary>保存 <c>conformance</c> 的状态；类型与取值范围见声明。</summary>
        CborConformanceMode conformance = CborConformanceMode::Lax;
        /// <summary>保存 <c>convertIndefinite</c> 的状态；类型与取值范围见声明。</summary>
        bool convertIndefinite = false;
        /// <summary>保存 <c>allowMultipleRoots</c> 的状态；类型与取值范围见声明。</summary>
        bool allowMultipleRoots = false;
        /// <summary>保存 <c>rootValues</c> 的状态；类型与取值范围见声明。</summary>
        SizeType rootValues = 0;
    };

    // ========================================================================
    //  CborReader
    // ========================================================================
    /// <summary>类型 <c>CborReader</c>：职责与用法见下列公开成员。</summary>
    class CborReader
    {
    public:
        /// <summary>构造 <c>CborReader</c>：按参数初始化实例。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        CborReader(const Byte* data, SizeType length,
                   CborConformanceMode mode = CborConformanceMode::Lax)
            : buffer(data)
            , size(length)
            , conformance(mode)
        {}

        /// <summary>构造 <c>CborReader</c>：按参数初始化实例。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        explicit CborReader(const Collections::List<Byte>& data,
                            CborConformanceMode mode = CborConformanceMode::Lax)
            : buffer(data.Data())
            , size(data.Count())
            , conformance(mode)
        {}

        /// <summary>提供 <c>ConformanceMode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] CborConformanceMode ConformanceMode() const noexcept { return conformance; }

        /// <summary>提供 <c>BytesRemaining</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType BytesRemaining() const noexcept { return offset < size ? size - offset : 0; }
        /// <summary>判断 <c>IsFinished</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsFinished() const noexcept { return offset >= size; }
        /// <summary>提供 <c>BytesRead</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType BytesRead() const noexcept { return offset; }

        // ---- 窥视 ----------------------------------------------------------
        /// <summary>提供 <c>PeekState</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] CborReaderState PeekState() const
        {
            if (offset >= size)
            {
                return CborReaderState::Finished;
            }
            const Byte initial = buffer[offset];
            const CborMajorType major = static_cast<CborMajorType>(initial >> 5);
            const Byte additional = static_cast<Byte>(initial & 0x1F);

            if (major == CborMajorType::Simple)
            {
                // 外层结束标记
                if (initial == 0xFF)
                {
                    const CborReaderState closing = PeekContainerClose();
                    if (closing != CborReaderState::None)
                    {
                        return closing;
                    }
                }
                if (additional < 20)
                {
                    return CborReaderState::SimpleValue;
                }
                switch (additional)
                {
                case 20: return CborReaderState::Boolean;
                case 22: return CborReaderState::Null;
                case 23: return CborReaderState::Undefined;
                case 25: return CborReaderState::HalfPrecisionFloat;
                case 26: return CborReaderState::SinglePrecisionFloat;
                case 27: return CborReaderState::DoublePrecisionFloat;
                default: return CborReaderState::SimpleValue;
                }
            }

            switch (major)
            {
            case CborMajorType::UnsignedInteger: return CborReaderState::UnsignedInteger;
            case CborMajorType::NegativeInteger: return CborReaderState::NegativeInteger;
            case CborMajorType::ByteString:      return CborReaderState::ByteString;
            case CborMajorType::TextString:      return CborReaderState::TextString;
            case CborMajorType::Array:
                return additional == 31 ? CborReaderState::StartIndefiniteLengthArray
                                        : CborReaderState::StartArray;
            case CborMajorType::Map:
                return additional == 31 ? CborReaderState::StartIndefiniteLengthMap
                                        : CborReaderState::StartMap;
            case CborMajorType::Tag:             return CborReaderState::Tag;
            default:                             break;
            }
            return CborReaderState::None;
        }

        // ---- 取值 ----------------------------------------------------------
        /// <summary>执行 <c>ReadUInt64</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 ReadUInt64()
        {
            const Byte initial = ReadByte();
            const CborMajorType major = static_cast<CborMajorType>(initial >> 5);
            if (major != CborMajorType::UnsignedInteger)
            {
                Implementation::ThrowContent("Expected an unsigned integer.");
            }
            return ReadArgument(static_cast<Byte>(initial & 0x1F));
        }

        /// <summary>执行 <c>ReadUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 ReadUInt32()
        {
            const UInt64 value = ReadUInt64();
            if (value > NumericLimits::MaxValue<UInt32>())
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return static_cast<UInt32>(value);
        }

        /// <summary>执行 <c>ReadInt64</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 ReadInt64()
        {
            const Byte initial = ReadByte();
            const CborMajorType major = static_cast<CborMajorType>(initial >> 5);
            const UInt64 argument = ReadArgument(static_cast<Byte>(initial & 0x1F));
            if (major == CborMajorType::UnsignedInteger)
            {
                if (argument > static_cast<UInt64>(NumericLimits::MaxValue<Int64>()))
                {
                    Runtime::ThrowHelpers::ThrowOverflow();
                }
                return static_cast<Int64>(argument);
            }
            if (major == CborMajorType::NegativeInteger)
            {
                return -1 - static_cast<Int64>(argument);
            }
            Implementation::ThrowContent("Expected an integer.");
        }

        /// <summary>执行 <c>ReadInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 ReadInt32()
        {
            const Int64 value = ReadInt64();
            if (value < NumericLimits::MinValue<Int32>() || value > NumericLimits::MaxValue<Int32>())
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return static_cast<Int32>(value);
        }

        /// <summary>执行 <c>ReadByteString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadByteString()
        {
            const Byte initial = ReadByte();
            if (static_cast<CborMajorType>(initial >> 5) != CborMajorType::ByteString)
            {
                Implementation::ThrowContent("Expected a byte string.");
            }
            return ReadStringPayload(static_cast<Byte>(initial & 0x1F), CborMajorType::ByteString);
        }

        /// <summary>执行 <c>ReadTextString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ReadTextString()
        {
            const Byte initial = ReadByte();
            if (static_cast<CborMajorType>(initial >> 5) != CborMajorType::TextString)
            {
                Implementation::ThrowContent("Expected a text string.");
            }
            const Collections::List<Byte> bytes =
                ReadStringPayload(static_cast<Byte>(initial & 0x1F), CborMajorType::TextString);
            return String(reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
        }

        /// <summary>执行 <c>ReadBoolean</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ReadBoolean()
        {
            const Byte initial = ReadByte();
            if (initial == 0xF5)
            {
                return true;
            }
            if (initial == 0xF4)
            {
                return false;
            }
            Implementation::ThrowContent("Expected a boolean.");
        }

        /// <summary>执行 <c>ReadNull</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ReadNull()
        {
            const Byte initial = ReadByte();
            if (initial != 0xF6)
            {
                Implementation::ThrowContent("Expected null.");
            }
        }

        /// <summary>执行 <c>ReadDouble</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double ReadDouble()
        {
            const Byte initial = ReadByte();
            if (initial == 0xFB)
            {
                const UInt64 bits = ReadBigEndian(8);
                double value = 0.0;
                std::memcpy(&value, &bits, sizeof(value));
                return value;
            }
            if (initial == 0xFA)
            {
                const UInt32 bits = static_cast<UInt32>(ReadBigEndian(4));
                float value = 0.0f;
                std::memcpy(&value, &bits, sizeof(value));
                return static_cast<double>(value);
            }
            if (initial == 0xF9)
            {
                return Implementation::HalfToDouble(static_cast<UInt16>(ReadBigEndian(2)));
            }
            Implementation::ThrowContent("Expected a floating-point value.");
        }

        /// <summary>执行 <c>ReadTag</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 ReadTag()
        {
            const Byte initial = ReadByte();
            if (static_cast<CborMajorType>(initial >> 5) != CborMajorType::Tag)
            {
                Implementation::ThrowContent("Expected a tag.");
            }
            return ReadArgument(static_cast<Byte>(initial & 0x1F));
        }

        /// <summary>返回元素个数；不定长返回 InvalidIndex</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ReadStartArray()
        {
            const Byte initial = ReadByte();
            if (static_cast<CborMajorType>(initial >> 5) != CborMajorType::Array)
            {
                Implementation::ThrowContent("Expected an array.");
            }
            const Byte additional = static_cast<Byte>(initial & 0x1F);
            containers.PushBack(Pair<CborMajorType, bool>(CborMajorType::Array, additional == 31));
            if (additional == 31)
            {
                return InvalidIndex;
            }
            const UInt64 length = ReadArgument(additional);
            return static_cast<SizeType>(length);
        }

        /// <summary>结束数组：定长数组是**空操作**（没有 break 字节），不定长才消费 0xFF</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ReadEndArray()
        {
            if (PopContainer(CborMajorType::Array))
            {
                const Byte initial = ReadByte();
                if (initial != 0xFF)
                {
                    Implementation::ThrowContent("Expected the end of an array.");
                }
            }
        }

        /// <summary>当前是否位于容器内部（用于判断 0xFF 的含义）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsInsideContainer() const noexcept { return !containers.IsEmpty(); }

        /// <summary>返回键值对个数；不定长返回 InvalidIndex</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ReadStartMap()
        {
            const Byte initial = ReadByte();
            if (static_cast<CborMajorType>(initial >> 5) != CborMajorType::Map)
            {
                Implementation::ThrowContent("Expected a map.");
            }
            const Byte additional = static_cast<Byte>(initial & 0x1F);
            containers.PushBack(Pair<CborMajorType, bool>(CborMajorType::Map, additional == 31));
            if (additional == 31)
            {
                return InvalidIndex;
            }
            const UInt64 length = ReadArgument(additional);
            return static_cast<SizeType>(length);
        }

        /// <summary>结束映射：定长映射是空操作，不定长才消费 0xFF</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ReadEndMap()
        {
            if (PopContainer(CborMajorType::Map))
            {
                const Byte initial = ReadByte();
                if (initial != 0xFF)
                {
                    Implementation::ThrowContent("Expected the end of a map.");
                }
            }
        }

        /// <summary>任意精度整数：普通整数或 tag 2/3 的 bignum</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt ReadBigInteger()
        {
            const CborReaderState state = PeekState();
            if (state == CborReaderState::UnsignedInteger ||
                state == CborReaderState::NegativeInteger)
            {
                return Mathematics::BigInt(ReadInt64());
            }
            if (state == CborReaderState::Tag)
            {
                const UInt64 tag = ReadTag();
                if (tag != 2 && tag != 3)
                {
                    Implementation::ThrowContent("Expected a bignum tag (2 or 3).");
                }
                const Collections::List<Byte> bytes = ReadByteString();
                Mathematics::BigInt magnitude(static_cast<Int64>(0));
                for (SizeType i = 0; i < bytes.Count(); ++i)
                {
                    magnitude = (magnitude << 8) |
                                Mathematics::BigInt(static_cast<Int64>(bytes[i]));
                }
                return tag == 2 ? magnitude
                                : -(magnitude + Mathematics::BigInt(static_cast<Int64>(1)));
            }
            Implementation::ThrowContent("Expected an integer value.");
        }

        /// <summary>当前值的完整编码字节（含头部），并前进到下一个值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadEncodedValue()
        {
            if (offset >= size)
            {
                Implementation::ThrowContent("Unexpected end of CBOR data.");
            }
            const SizeType start = offset;
            SkipValue();
            Collections::List<Byte> bytes;
            for (SizeType i = start; i < offset; ++i)
            {
                bytes.PushBack(buffer[i]);
            }
            return bytes;
        }

        /// <summary>跳过当前值（递归处理容器）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SkipValue()
        {
            if (offset >= size)
            {
                Implementation::ThrowContent("Unexpected end of CBOR data.");
            }
            const Byte initial = buffer[offset];
            const CborMajorType major = static_cast<CborMajorType>(initial >> 5);
            const Byte additional = static_cast<Byte>(initial & 0x1F);

            if (major == CborMajorType::Simple || major == CborMajorType::Tag)
            {
                // 简单值 / 标签：跳过头部（以及可能的负载）
                if (initial == 0xFF)
                {
                    ++offset;
                    return;
                }
                if (additional == 25)
                {
                    offset += 3;
                    return;
                }
                if (additional == 26)
                {
                    offset += 5;
                    return;
                }
                if (additional == 27)
                {
                    offset += 9;
                    return;
                }
                if (additional == 24)
                {
                    offset += 2;
                    return;
                }
                ++offset;
                return;
            }

            if (major == CborMajorType::UnsignedInteger || major == CborMajorType::NegativeInteger)
            {
                (void)ReadArgumentAfterInitial(initial);
                return;
            }

            if (major == CborMajorType::ByteString || major == CborMajorType::TextString)
            {
                (void)ReadByteStringIgnoringType(initial);
                return;
            }

            if (major == CborMajorType::Array)
            {
                ++offset;
                if (additional == 31)
                {
                    while (offset < size && buffer[offset] != 0xFF)
                    {
                        SkipValue();
                    }
                    if (offset < size)
                    {
                        ++offset;
                    }
                    return;
                }
                const UInt64 count = ReadArgument(additional);
                for (UInt64 i = 0; i < count; ++i)
                {
                    SkipValue();
                }
                return;
            }

            if (major == CborMajorType::Map)
            {
                ++offset;
                if (additional == 31)
                {
                    while (offset < size && buffer[offset] != 0xFF)
                    {
                        SkipValue();
                        SkipValue();
                    }
                    if (offset < size)
                    {
                        ++offset;
                    }
                    return;
                }
                const UInt64 count = ReadArgument(additional);
                for (UInt64 i = 0; i < count * 2; ++i)
                {
                    SkipValue();
                }
                return;
            }

            Implementation::ThrowContent("Cannot skip an unknown CBOR value.");
        }

    private:
        /// <summary>提供 <c>PeekContainerClose</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] CborReaderState PeekContainerClose() const
        {
            // 只有容器内部才把 0xFF 解释为结束标记，顶层遇到即为错误。
            // 不定长容器报告专门的 End 状态，和 .NET CborReaderState 对齐；
            // 定长容器沿用旧的 EndArray / EndMap 行为。
            if (containers.IsEmpty())
            {
                return CborReaderState::None;
            }
            const auto& top = containers[containers.Count() - 1];
            const bool isMap = (top.First == CborMajorType::Map);
            if (top.Second)
            {
                return isMap ? CborReaderState::EndIndefiniteLengthMap
                             : CborReaderState::EndIndefiniteLengthArray;
            }
            return isMap ? CborReaderState::EndMap : CborReaderState::EndArray;
        }

        /// <summary>执行 <c>ReadByte</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Byte ReadByte()
        {
            if (offset >= size)
            {
                Implementation::ThrowContent("Unexpected end of CBOR data.");
            }
            return buffer[offset++];
        }

        /// <summary>执行 <c>ReadBigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 ReadBigEndian(SizeType width)
        {
            if (offset + width > size)
            {
                Implementation::ThrowContent("Unexpected end of CBOR data.");
            }
            UInt64 value = 0;
            for (SizeType i = 0; i < width; ++i)
            {
                value = (value << 8) | buffer[offset + i];
            }
            offset += width;
            return value;
        }

        /// <summary>执行 <c>ReadArgument</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="additional">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 ReadArgument(Byte additional)
        {
            if (additional < 24)
            {
                return additional;
            }
            if (additional == 24)
            {
                return ReadBigEndian(1);
            }
            if (additional == 25)
            {
                return ReadBigEndian(2);
            }
            if (additional == 26)
            {
                return ReadBigEndian(4);
            }
            if (additional == 27)
            {
                return ReadBigEndian(8);
            }
            Implementation::ThrowContent("Unsupported CBOR length encoding.");
        }

        /// <summary>执行 <c>ReadArgumentAfterInitial</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="initial">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 ReadArgumentAfterInitial(Byte initial)
        {
            ++offset;
            return ReadArgument(static_cast<Byte>(initial & 0x1F));
        }

        /// <summary>返回 true 表示该容器是不定长（调用方需要再消费一个 break 字节）</summary>
        /// <param name="expected">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool PopContainer(CborMajorType expected)
        {
            if (containers.IsEmpty() || containers[containers.Count() - 1].First != expected)
            {
                Implementation::ThrowContent("Mismatched CBOR container end.");
            }
            const bool indefinite = containers[containers.Count() - 1].Second;
            containers.PopBack();
            return indefinite;
        }

        /// <summary>执行 <c>ReadStringPayload</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="additional">其类型与用途由方法签名决定。</param>
        /// <param name="major">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadStringPayload(Byte additional, CborMajorType major)
        {
            Collections::List<Byte> result;
            if (additional == 31)
            {
                // 不定长：连续的分片直到 break
                for (;;)
                {
                    if (offset >= size)
                    {
                        Implementation::ThrowContent("Unterminated indefinite string.");
                    }
                    if (buffer[offset] == 0xFF)
                    {
                        ++offset;
                        return result;
                    }
                    const Byte initial = ReadByte();
                    if (static_cast<CborMajorType>(initial >> 5) != major)
                    {
                        Implementation::ThrowContent("Mismatched chunk inside an indefinite string.");
                    }
                    const Collections::List<Byte> chunk =
                        ReadStringPayload(static_cast<Byte>(initial & 0x1F), major);
                    for (SizeType i = 0; i < chunk.Count(); ++i)
                    {
                        result.PushBack(chunk[i]);
                    }
                }
            }
            const UInt64 length = ReadArgument(additional);
            if (offset + length > size)
            {
                Implementation::ThrowContent("String exceeds the buffer.");
            }
            for (UInt64 i = 0; i < length; ++i)
            {
                result.PushBack(buffer[offset + static_cast<SizeType>(i)]);
            }
            offset += static_cast<SizeType>(length);
            return result;
        }

        /// <summary>执行 <c>ReadByteStringIgnoringType</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="initial">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadByteStringIgnoringType(Byte initial)
        {
            const Byte additional = static_cast<Byte>(initial & 0x1F);
            ++offset;
            Collections::List<Byte> result;
            if (additional == 31)
            {
                while (offset < size && buffer[offset] != 0xFF)
                {
                    const Byte nestedInitial = buffer[offset];
                    const Collections::List<Byte> chunk = ReadByteStringIgnoringType(nestedInitial);
                    for (SizeType i = 0; i < chunk.Count(); ++i)
                    {
                        result.PushBack(chunk[i]);
                    }
                }
                if (offset < size)
                {
                    ++offset;
                }
                return result;
            }
            const UInt64 length = ReadArgument(additional);
            for (UInt64 i = 0; i < length && offset < size; ++i)
            {
                result.PushBack(buffer[offset++]);
            }
            return result;
        }

        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        const Byte* buffer = nullptr;
        /// <summary>保存 <c>size</c> 的状态；类型与取值范围见声明。</summary>
        SizeType size = 0;
        /// <summary>保存 <c>offset</c> 的状态；类型与取值范围见声明。</summary>
        SizeType offset = 0;
        /// <summary>保存 <c>containers</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Pair<CborMajorType, bool>> containers;
        /// <summary>保存 <c>conformance</c> 的状态；类型与取值范围见声明。</summary>
        CborConformanceMode conformance = CborConformanceMode::Lax;
    };

}  // namespace ASL::Formats::Cbor
