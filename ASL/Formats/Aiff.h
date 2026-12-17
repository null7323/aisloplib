// ============================================================================
//  ASL/Formats/Aiff.h
//  AIFF（Audio Interchange File Format）容器读写
//
//    * 解析 FORM/AIFF、COMM（含 80 位 IEEE 扩展浮点采样率）与 SSND；
//    * 支持奇数长度块填充字节，写出时重算 FORM/COMM/SSND 长度；
//    * 魔数/截断/缺失必需块报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_AIFF_H
#define ASL_FORMATS_AIFF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <cmath>
#include <utility>

namespace ASL::Formats
{
    /// <summary>AIFF 音频文档。</summary>
    struct AiffDocument final
    {
        /// <summary>声道数。</summary>
        UInt16 Channels = 1;
        /// <summary>每声道采样帧数。</summary>
        UInt32 SampleFrames = 0;
        /// <summary>每采样位宽（通常 8/16/24/32）。</summary>
        UInt16 SampleSize = 16;
        /// <summary>采样率（Hz）。</summary>
        double SampleRate = 44100.0;
        /// <summary>SSND 偏移字段。</summary>
        UInt32 SsndOffset = 0;
        /// <summary>SSND 块对齐字段。</summary>
        UInt32 SsndBlockSize = 0;
        /// <summary>交错采样数据字节。</summary>
        Collections::List<Byte> SampleData;
    };

    /// <summary>AIFF 解析与写出。</summary>
    class Aiff final
    {
    public:
        /// <summary>解析 AIFF 二进制。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const void* data, SizeType length,
                                        AiffDocument& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const Byte* bytes = static_cast<const Byte*>(data);
            if (bytes == nullptr || length < 12) { return Fail(error, "truncated FORM"); }
            if (!Match(bytes, "FORM") || !Match(bytes + 8, "AIFF"))
            {
                return Fail(error, "bad FORM/AIFF magic");
            }
            const UInt32 formSize = ReadUInt32BE(bytes + 4);
            if (formSize < 4ull || static_cast<UInt64>(formSize) + 8ull > length)
            {
                return Fail(error, "invalid FORM size");
            }
            AiffDocument document;
            bool sawComm = false;
            bool sawSsnd = false;
            SizeType offset = 12;
            const SizeType limit = static_cast<SizeType>(formSize) + 8ull;
            while (offset < limit)
            {
                if (limit - offset < 8) { return Fail(error, "truncated chunk header"); }
                const UInt32 size = ReadUInt32BE(bytes + offset + 4);
                if (static_cast<UInt64>(size) > static_cast<UInt64>(limit - offset - 8))
                {
                    return Fail(error, "chunk size overflow");
                }
                const Byte* body = bytes + offset + 8;
                if (Match(bytes + offset, "COMM"))
                {
                    if (size < 18 || sawComm) { return Fail(error, "invalid COMM chunk"); }
                    document.Channels = ReadUInt16BE(body);
                    document.SampleFrames = ReadUInt32BE(body + 2);
                    document.SampleSize = ReadUInt16BE(body + 6);
                    document.SampleRate = DecodeExtended80(body + 8);
                    if (document.Channels == 0 || document.SampleSize == 0 ||
                        document.SampleRate <= 0)
                    {
                        return Fail(error, "invalid COMM parameters");
                    }
                    sawComm = true;
                }
                else if (Match(bytes + offset, "SSND"))
                {
                    if (size < 8 || sawSsnd) { return Fail(error, "invalid SSND chunk"); }
                    document.SsndOffset = ReadUInt32BE(body);
                    document.SsndBlockSize = ReadUInt32BE(body + 4);
                    const SizeType count = static_cast<SizeType>(size - 8u);
                    for (SizeType i = 0; i < count; ++i)
                    {
                        document.SampleData.PushBack(body[8 + i]);
                    }
                    sawSsnd = true;
                }
                offset += 8u + static_cast<SizeType>(size) + ((size & 1u) != 0u ? 1u : 0u);
            }
            if (offset != limit) { return Fail(error, "FORM size mismatch"); }
            if (!sawComm || !sawSsnd) { return Fail(error, "missing COMM or SSND"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 AIFF 二进制。</summary>
        /// <param name="document">音频文档。</param>
        /// <param name="output">输出字节（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>写出成功返回 true。</returns>
        [[nodiscard]] static bool Write(const AiffDocument& document,
                                        Collections::List<Byte>& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (document.Channels == 0 || document.SampleSize == 0 ||
                document.SampleRate <= 0.0 || document.SampleRate > 1e18)
            {
                return Fail(error, "invalid COMM parameters");
            }
            const UInt32 ssndSize = 8u + static_cast<UInt32>(document.SampleData.Count());
            const UInt32 ssndPadded = ssndSize + ((ssndSize & 1u) != 0u ? 1u : 0u);
            const UInt64 formSize = 4ull + 8ull + 18ull + 8ull + ssndPadded;
            if (formSize > 0xFFFFFFFFull) { return Fail(error, "AIFF too large"); }
            Collections::List<Byte> bytes;
            AppendAscii(bytes, "FORM");
            AppendUInt32BE(bytes, static_cast<UInt32>(formSize));
            AppendAscii(bytes, "AIFF");
            AppendAscii(bytes, "COMM");
            AppendUInt32BE(bytes, 18);
            AppendUInt16BE(bytes, document.Channels);
            AppendUInt32BE(bytes, document.SampleFrames);
            AppendUInt16BE(bytes, document.SampleSize);
            if (!EncodeExtended80(document.SampleRate, bytes))
            {
                return Fail(error, "invalid sample rate");
            }
            AppendAscii(bytes, "SSND");
            AppendUInt32BE(bytes, ssndSize);
            AppendUInt32BE(bytes, document.SsndOffset);
            AppendUInt32BE(bytes, document.SsndBlockSize);
            bytes.AddRange(document.SampleData);
            if ((ssndSize & 1u) != 0u) { bytes.PushBack(0); }
            output = std::move(bytes);
            return true;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool Match(const Byte* bytes, const char* text)
        {
            for (SizeType i = 0; text[i] != '\0'; ++i)
            {
                if (bytes[i] != static_cast<Byte>(text[i])) { return false; }
            }
            return true;
        }

        static void AppendAscii(Collections::List<Byte>& bytes, const char* text)
        {
            for (SizeType i = 0; text[i] != '\0'; ++i)
            {
                bytes.PushBack(static_cast<Byte>(text[i]));
            }
        }

        [[nodiscard]] static UInt16 ReadUInt16BE(const Byte* p)
        {
            return static_cast<UInt16>((static_cast<UInt16>(p[0]) << 8) | p[1]);
        }

        [[nodiscard]] static UInt32 ReadUInt32BE(const Byte* p)
        {
            return (static_cast<UInt32>(p[0]) << 24) | (static_cast<UInt32>(p[1]) << 16) |
                   (static_cast<UInt32>(p[2]) << 8) | static_cast<UInt32>(p[3]);
        }

        [[nodiscard]] static UInt64 ReadUInt64BE(const Byte* p)
        {
            UInt64 value = 0;
            for (SizeType i = 0; i < 8; ++i) { value = (value << 8) | p[i]; }
            return value;
        }

        static void AppendUInt16BE(Collections::List<Byte>& b, UInt16 v)
        {
            b.PushBack(static_cast<Byte>(v >> 8));
            b.PushBack(static_cast<Byte>(v & 0xFFu));
        }

        static void AppendUInt32BE(Collections::List<Byte>& b, UInt32 v)
        {
            b.PushBack(static_cast<Byte>(v >> 24));
            b.PushBack(static_cast<Byte>(v >> 16));
            b.PushBack(static_cast<Byte>(v >> 8));
            b.PushBack(static_cast<Byte>(v & 0xFFu));
        }

        [[nodiscard]] static double DecodeExtended80(const Byte* p)
        {
            const int exponent = ReadUInt16BE(p) & 0x7FFF;
            const UInt64 mantissa = ReadUInt64BE(p + 2);
            if (exponent == 0 || mantissa == 0) { return 0.0; }
            const double fraction = static_cast<double>(mantissa) / 9223372036854775808.0;
            return std::ldexp(fraction, exponent - 16383);
        }

        [[nodiscard]] static bool EncodeExtended80(double value,
                                                   Collections::List<Byte>& output)
        {
            if (!(value > 0.0)) { return false; }
            int exponent = 0;
            double normalized = value;
            while (normalized >= 2.0) { normalized *= 0.5; ++exponent; }
            while (normalized < 1.0) { normalized *= 2.0; --exponent; }
            if (exponent > 16383 || exponent < -16382) { return false; }
            const UInt64 mantissa = static_cast<UInt64>(
                normalized * 9223372036854775808.0);
            AppendUInt16BE(output, static_cast<UInt16>(16383 + exponent));
            for (int shift = 56; shift >= 0; shift -= 8)
            {
                output.PushBack(static_cast<Byte>(mantissa >> shift));
            }
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
