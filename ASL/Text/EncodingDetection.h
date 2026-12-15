#pragma once

// ============================================================================
//  ASL/Text/EncodingDetection.h
//  文本编码嗅探与统一转 UTF-8
//
//  为什么需要
//  --------------------------------------------------------------------------
//  Encoding.h 提供的是"已知编码时的编解码原语"；现实中拿到的文件往往
//  不知道编码——Windows 记事本存的 UTF-16LE、Excel 导出的 UTF-8 BOM、
//  Linux 上的裸 UTF-8、以及历史遗留的 Latin-1/GBK 混在一起。直接按 UTF-8
//  解码 UTF-16 文件会得到一堆 NUL 字节，反之则出现替换字符。
//
//  本模块负责"识别 → 转成 UTF-8"这一步：
//
//    EncodingSniffer::Detect           BOM 优先，其次 UTF-16 零字节启发式，
//                                      最后校验 UTF-8 合法性
//    EncodingSniffer::DecodeToUtf8     识别并转换；无法识别或非法序列返回 false
//    LineEndings::Detect/Normalize     换行风格（LF / CRLF / CR / 混合）
//    LineEndings::Split                按任意换行风格切行
//
//  判定顺序与取舍
//  --------------------------------------------------------------------------
//  * BOM 是强证据，一旦命中直接采信，不再看内容；
//  * 无 BOM 时，先看是否所有字节都 &lt; 0x80（纯 ASCII，同时也是合法 UTF-8）；
//  * 再看 UTF-16 的零字节分布：ASCII 为主的 UTF-16 文本每隔一个字节就是 0，
//    这个特征比任何统计猜测都可靠；比例不足时不做判断；
//  * 最后用 Utf8Codec::IsValidUtf8 严格校验，通过才算 UTF-8；
//  * 都不满足时返回 Unknown，由调用方决定按 Latin-1 还是 GBK 兜底——
//    本模块不猜"代码页"，因为猜错比报错更糟。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Encoding.h"

#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>嗅探出的文本编码种类。</summary>
    enum class TextEncodingKind : UInt8
    {
        /// <summary>无法判定（可能是 Latin-1 / GBK 等单/多字节编码）。</summary>
        Unknown,
        /// <summary>纯 ASCII。</summary>
        Ascii,
        /// <summary>无 BOM 的 UTF-8。</summary>
        Utf8,
        /// <summary>带 UTF-8 BOM 的 UTF-8。</summary>
        Utf8Bom,
        /// <summary>UTF-16 小端。</summary>
        Utf16LE,
        /// <summary>UTF-16 大端。</summary>
        Utf16BE,
        /// <summary>UTF-32 小端。</summary>
        Utf32LE,
        /// <summary>UTF-32 大端。</summary>
        Utf32BE
    };

    /// <summary>编码嗅探结果。</summary>
    struct EncodingDetection
    {
        /// <summary>判定出的编码。</summary>
        TextEncodingKind Kind = TextEncodingKind::Unknown;
        /// <summary>BOM 字节数（无 BOM 为 0）。</summary>
        SizeType BomLength = 0;
        /// <summary>是否高置信（BOM 命中或严格校验通过）。</summary>
        bool Confident = false;
    };

    /// <summary>换行风格。</summary>
    enum class LineEndingKind : UInt8
    {
        /// <summary>没有换行符。</summary>
        None,
        /// <summary>只有 LF（Unix）。</summary>
        Lf,
        /// <summary>只有 CRLF（Windows）。</summary>
        CrLf,
        /// <summary>只有 CR（老式 Mac）。</summary>
        Cr,
        /// <summary>混合风格。</summary>
        Mixed
    };

    /// <summary>编码嗅探静态门面。</summary>
    class EncodingSniffer final
    {
    private:
        /// <summary>启发式判断 UTF-16（ASCII 为主的零字节分布）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="length">长度。</param>
        /// <param name="littleEndian">输出：是否小端。</param>
        /// <returns>像 UTF-16 时 true。</returns>
        [[nodiscard]] static bool LooksLikeUtf16(const Byte* data, SizeType length,
                                                 bool& littleEndian) noexcept
        {
            const SizeType sample = length < 512 ? length : 512;
            if (sample < 4) { return false; }
            SizeType evenZeros = 0;
            SizeType oddZeros = 0;
            for (SizeType i = 0; i < sample; ++i)
            {
                if (data[i] != 0) { continue; }
                if ((i & 1U) == 0) { ++evenZeros; }
                else { ++oddZeros; }
            }
            // ASCII 为主的 UTF-16LE：奇数字节大量为 0；BE 反之
            const SizeType pairs = sample / 2;
            if (pairs == 0) { return false; }
            const SizeType threshold = pairs / 3;   // 约 33% 的零字节即认为成立
            if (oddZeros >= threshold && evenZeros * 4 < oddZeros)
            {
                littleEndian = true;
                return true;
            }
            if (evenZeros >= threshold && oddZeros * 4 < evenZeros)
            {
                littleEndian = false;
                return true;
            }
            return false;
        }

        /// <summary>UTF-16 码元序列转 UTF-8。</summary>
        /// <param name="units">码元。</param>
        /// <param name="output">输出文本。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ConvertUtf16(const std::vector<char16_t>& units, String& output)
        {
            Collections::List<char> buffer;
            const ConversionResult result = Utf8Codec::ConvertUtf16ToUtf8(
                Collections::Span<const char16_t>(units.data(), units.size()), buffer);
            if (result != ConversionResult::Success) { return false; }
            output = buffer.Count() == 0 ? String() : String(buffer.Data(), buffer.Count());
            return true;
        }

        /// <summary>UTF-32 码点序列转 UTF-8。</summary>
        /// <param name="points">码点。</param>
        /// <param name="output">输出文本。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ConvertUtf32(const std::vector<char32_t>& points, String& output)
        {
            Collections::List<char> buffer;
            const ConversionResult result = Utf8Codec::ConvertUtf32ToUtf8(
                Collections::Span<const char32_t>(points.data(), points.size()), buffer);
            if (result != ConversionResult::Success) { return false; }
            output = buffer.Count() == 0 ? String() : String(buffer.Data(), buffer.Count());
            return true;
        }

    public:
        /// <summary>嗅探编码。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>嗅探结果。</returns>
        [[nodiscard]] static EncodingDetection Detect(const Byte* data, SizeType length) noexcept
        {
            EncodingDetection result;
            if (data == nullptr || length == 0)
            {
                result.Kind = TextEncodingKind::Ascii;
                result.Confident = false;
                return result;
            }
            // 1) BOM
            if (length >= 4 && data[0] == 0xFF && data[1] == 0xFE && data[2] == 0x00 && data[3] == 0x00)
            {
                result.Kind = TextEncodingKind::Utf32LE;
                result.BomLength = 4;
                result.Confident = true;
                return result;
            }
            if (length >= 4 && data[0] == 0x00 && data[1] == 0x00 && data[2] == 0xFE && data[3] == 0xFF)
            {
                result.Kind = TextEncodingKind::Utf32BE;
                result.BomLength = 4;
                result.Confident = true;
                return result;
            }
            if (length >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF)
            {
                result.Kind = TextEncodingKind::Utf8Bom;
                result.BomLength = 3;
                result.Confident = true;
                return result;
            }
            if (length >= 2 && data[0] == 0xFF && data[1] == 0xFE)
            {
                result.Kind = TextEncodingKind::Utf16LE;
                result.BomLength = 2;
                result.Confident = true;
                return result;
            }
            if (length >= 2 && data[0] == 0xFE && data[1] == 0xFF)
            {
                result.Kind = TextEncodingKind::Utf16BE;
                result.BomLength = 2;
                result.Confident = true;
                return result;
            }

            // 2) 纯 ASCII（含 NUL 的不算：ASCII 文本里不该出现 0x00，
            //    出现 0x00 更可能是 UTF-16/32 的高位字节）
            bool ascii = true;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] >= 0x80 || data[i] == 0)
                {
                    ascii = false;
                    break;
                }
            }
            if (ascii)
            {
                result.Kind = TextEncodingKind::Ascii;
                result.Confident = true;
                return result;
            }

            // 3) UTF-16 零字节启发式（只对还没出现 0x80 以上字节的"可疑纯零"文本有意义，
            //    但对含中文的 UTF-16 也成立：奇/偶位仍会大量出现 0）
            bool littleEndian = true;
            if (LooksLikeUtf16(data, length, littleEndian))
            {
                result.Kind = littleEndian ? TextEncodingKind::Utf16LE : TextEncodingKind::Utf16BE;
                result.Confident = false;
                return result;
            }

            // 4) 严格 UTF-8 校验
            if (Utf8Codec::IsValidUtf8(Collections::Span<const char>(
                    reinterpret_cast<const char*>(data), length)))
            {
                result.Kind = TextEncodingKind::Utf8;
                result.Confident = true;
                return result;
            }

            result.Kind = TextEncodingKind::Unknown;
            result.Confident = false;
            return result;
        }

        /// <summary>嗅探编码（Span 版本）。</summary>
        /// <param name="data">字节数据。</param>
        /// <returns>嗅探结果。</returns>
        [[nodiscard]] static EncodingDetection Detect(Collections::Span<const Byte> data) noexcept
        {
            return Detect(data.Data(), data.Count());
        }

        /// <summary>某种编码的 BOM 长度。</summary>
        /// <param name="kind">编码种类。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType BomLength(TextEncodingKind kind) noexcept
        {
            switch (kind)
            {
            case TextEncodingKind::Utf8Bom: return 3;
            case TextEncodingKind::Utf16LE:
            case TextEncodingKind::Utf16BE: return 2;
            case TextEncodingKind::Utf32LE:
            case TextEncodingKind::Utf32BE: return 4;
            default: return 0;
            }
        }

        /// <summary>识别编码并转成 UTF-8（自动去掉 BOM）。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出 UTF-8 文本。</param>
        /// <returns>识别成功且内容合法时 true。</returns>
        [[nodiscard]] static bool DecodeToUtf8(const Byte* data, SizeType length, String& output)
        {
            output = String();
            const EncodingDetection detection = Detect(data, length);
            const SizeType offset = detection.BomLength;
            if (offset > length) { return false; }
            const Byte* payload = data + offset;
            const SizeType payloadLength = length - offset;

            switch (detection.Kind)
            {
            case TextEncodingKind::Ascii:
            case TextEncodingKind::Utf8:
            case TextEncodingKind::Utf8Bom:
            {
                if (!Utf8Codec::IsValidUtf8(Collections::Span<const char>(
                        reinterpret_cast<const char*>(payload), payloadLength)))
                {
                    return false;
                }
                output = payloadLength == 0
                       ? String()
                       : String(reinterpret_cast<const char*>(payload), payloadLength);
                return true;
            }
            case TextEncodingKind::Utf16LE:
            case TextEncodingKind::Utf16BE:
            {
                if ((payloadLength % 2) != 0) { return false; }
                const bool littleEndian = detection.Kind == TextEncodingKind::Utf16LE;
                std::vector<char16_t> units(payloadLength / 2);
                for (SizeType i = 0; i < units.size(); ++i)
                {
                    const Byte low = payload[i * 2];
                    const Byte high = payload[i * 2 + 1];
                    units[i] = littleEndian
                             ? static_cast<char16_t>(low | (static_cast<UInt16>(high) << 8))
                             : static_cast<char16_t>(high | (static_cast<UInt16>(low) << 8));
                }
                return ConvertUtf16(units, output);
            }
            case TextEncodingKind::Utf32LE:
            case TextEncodingKind::Utf32BE:
            {
                if ((payloadLength % 4) != 0) { return false; }
                const bool littleEndian = detection.Kind == TextEncodingKind::Utf32LE;
                std::vector<char32_t> points(payloadLength / 4);
                for (SizeType i = 0; i < points.size(); ++i)
                {
                    UInt32 value = 0;
                    if (littleEndian)
                    {
                        value = static_cast<UInt32>(payload[i * 4]) |
                                (static_cast<UInt32>(payload[i * 4 + 1]) << 8) |
                                (static_cast<UInt32>(payload[i * 4 + 2]) << 16) |
                                (static_cast<UInt32>(payload[i * 4 + 3]) << 24);
                    }
                    else
                    {
                        value = static_cast<UInt32>(payload[i * 4 + 3]) |
                                (static_cast<UInt32>(payload[i * 4 + 2]) << 8) |
                                (static_cast<UInt32>(payload[i * 4 + 1]) << 16) |
                                (static_cast<UInt32>(payload[i * 4]) << 24);
                    }
                    points[i] = static_cast<char32_t>(value);
                }
                return ConvertUtf32(points, output);
            }
            default:
                return false;
            }
        }

        /// <summary>识别编码并转成 UTF-8（Span 版本）。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="output">输出 UTF-8 文本。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool DecodeToUtf8(Collections::Span<const Byte> data, String& output)
        {
            return DecodeToUtf8(data.Data(), data.Count(), output);
        }
    };

    /// <summary>换行风格处理。</summary>
    class LineEndings final
    {
    public:
        /// <summary>判断换行风格。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">长度。</param>
        /// <returns>换行风格。</returns>
        [[nodiscard]] static LineEndingKind Detect(const char* data, SizeType length) noexcept
        {
            SizeType crlf = 0;
            SizeType lf = 0;
            SizeType cr = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == '\r')
                {
                    if (i + 1 < length && data[i + 1] == '\n') { ++crlf; ++i; }
                    else { ++cr; }
                }
                else if (data[i] == '\n')
                {
                    ++lf;
                }
            }
            const SizeType kinds = (crlf > 0 ? 1u : 0u) + (lf > 0 ? 1u : 0u) + (cr > 0 ? 1u : 0u);
            if (kinds == 0) { return LineEndingKind::None; }
            if (kinds > 1) { return LineEndingKind::Mixed; }
            if (crlf > 0) { return LineEndingKind::CrLf; }
            if (lf > 0) { return LineEndingKind::Lf; }
            return LineEndingKind::Cr;
        }

        /// <summary>判断换行风格（String 版本）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>换行风格。</returns>
        [[nodiscard]] static LineEndingKind Detect(const String& text) noexcept
        {
            return Detect(text.Data(), text.Length());
        }

        /// <summary>把换行统一成目标风格（None 表示不变）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="target">目标风格。</param>
        /// <returns>归一化后的文本。</returns>
        [[nodiscard]] static String Normalize(const String& text, LineEndingKind target)
        {
            if (target == LineEndingKind::None) { return text; }
            const char* data = text.Data();
            const SizeType length = text.Length();
            std::string result;
            result.reserve(static_cast<size_t>(length) + length / 16);
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == '\r')
                {
                    if (i + 1 < length && data[i + 1] == '\n') { ++i; }
                    if (target == LineEndingKind::CrLf) { result += "\r\n"; }
                    else if (target == LineEndingKind::Lf) { result += '\n'; }
                    else { result += '\r'; }
                }
                else if (data[i] == '\n')
                {
                    if (target == LineEndingKind::CrLf) { result += "\r\n"; }
                    else if (target == LineEndingKind::Lf) { result += '\n'; }
                    else { result += '\r'; }
                }
                else
                {
                    result += data[i];
                }
            }
            return result.empty() ? String() : String(result.data(), result.size());
        }

        /// <summary>按任意换行风格切行（末尾换行不产生空行）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>行列表。</returns>
        [[nodiscard]] static Collections::List<String> Split(const String& text)
        {
            Collections::List<String> lines;
            const char* data = text.Data();
            const SizeType length = text.Length();
            SizeType start = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] != '\r' && data[i] != '\n') { continue; }
                lines.Add(String(data + start, i - start));
                if (data[i] == '\r' && i + 1 < length && data[i + 1] == '\n') { ++i; }
                start = i + 1;
            }
            if (start < length)
            {
                lines.Add(String(data + start, length - start));
            }
            return lines;
        }
    };
}
