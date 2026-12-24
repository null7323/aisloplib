#pragma once

// ============================================================================
//  ASL/Formats/AfmMetrics.h
//  Adobe Font Metrics（AFM）字体度量文件读写
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>AFM 字体级度量。</summary>
    struct AfmFontMetrics
    {
        /// <summary>PostScript 字体名。</summary>
        String FontName;
        /// <summary>完整名称。</summary>
        String FullName;
        /// <summary>家族名。</summary>
        String FamilyName;
        /// <summary>字重（如 Regular、Bold）。</summary>
        String Weight;
        /// <summary>包围盒（左下 x、左下 y、右上 x、右上 y）。</summary>
        Int32 FontBBox[4] = {0, 0, 0, 0};
        /// <summary>大写高度。</summary>
        Int32 CapHeight = 0;
        /// <summary>x 高度。</summary>
        Int32 XHeight = 0;
        /// <summary>上伸部。</summary>
        Int32 Ascender = 0;
        /// <summary>下伸部。</summary>
        Int32 Descender = 0;
        /// <summary>斜体角度（度）。</summary>
        double ItalicAngle = 0.0;
        /// <summary>编码方案。</summary>
        String EncodingScheme;
    };

    /// <summary>AFM 字符度量。</summary>
    struct AfmCharMetric
    {
        /// <summary>字符编码（-1 表示无编码）。</summary>
        Int32 Code = -1;
        /// <summary>字符宽度。</summary>
        double Width = 0.0;
        /// <summary>字形名。</summary>
        String Name;
        /// <summary>字形包围盒。</summary>
        Int32 BBox[4] = {0, 0, 0, 0};
    };

    /// <summary>AFM 字距对。</summary>
    struct AfmKernPair
    {
        /// <summary>左字形名。</summary>
        String Left;
        /// <summary>右字形名。</summary>
        String Right;
        /// <summary>字距调整量。</summary>
        double Adjustment = 0.0;
    };

    /// <summary>AFM 文档。</summary>
    struct AfmDocument
    {
        /// <summary>字体级度量。</summary>
        AfmFontMetrics Metrics;
        /// <summary>字符度量列表。</summary>
        Collections::List<AfmCharMetric> Chars;
        /// <summary>字距对列表。</summary>
        Collections::List<AfmKernPair> KernPairs;
    };

    /// <summary>AFM 度量编解码器。</summary>
    class AfmMetrics final
    {
    public:
        /// <summary>解析 AFM 文本；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, AfmDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            AfmDocument document;
            bool sawStart = false;
            bool sawEnd = false;
            bool inChars = false;
            bool inKernPairs = false;
            SizeType start = 0;
            const SizeType inputLength = input.Length();
            while (start < inputLength)
            {
                SizeType end = start;
                while (end < input.Length() && input[end] != '\n') { ++end; }
                StringView line(input.Data() + start, end - start);
                if (!line.IsEmpty() && line[line.Length() - 1] == '\r')
                {
                    line = line.SubView(0, line.Length() - 1);
                }
                start = end < input.Length() ? end + 1 : input.Length();
                line = line.Trim();
                if (line.IsEmpty()) { continue; }
                if (line.StartsWith(StringView("StartFontMetrics")))
                {
                    sawStart = true;
                    continue;
                }
                if (line.Equals(StringView("EndFontMetrics")))
                {
                    sawEnd = true;
                    break;
                }
                if (line.StartsWith(StringView("StartCharMetrics")))
                {
                    inChars = true;
                    continue;
                }
                if (line.Equals(StringView("EndCharMetrics")))
                {
                    inChars = false;
                    continue;
                }
                if (line.Equals(StringView("StartKernPairs")) ||
                    line.StartsWith(StringView("StartKernPairs ")))
                {
                    inKernPairs = true;
                    continue;
                }
                if (line.Equals(StringView("EndKernPairs")))
                {
                    inKernPairs = false;
                    continue;
                }
                if (inChars)
                {
                    AfmCharMetric metric;
                    if (!ParseCharMetric(line, metric)) { return Fail(error, "invalid char metric"); }
                    document.Chars.PushBack(std::move(metric));
                    continue;
                }
                if (inKernPairs)
                {
                    if (!line.StartsWith(StringView("KPX ")))
                    {
                        return Fail(error, "invalid kern pair");
                    }
                    const StringView parts = line.SubView(4).Trim();
                    const SizeType firstSpace = parts.IndexOf(' ');
                    if (firstSpace == InvalidIndex) { return Fail(error, "invalid kern pair"); }
                    AfmKernPair pair;
                    pair.Left = String(parts.SubView(0, firstSpace));
                    const StringView rest = parts.SubView(firstSpace + 1).Trim();
                    const SizeType secondSpace = rest.IndexOf(' ');
                    if (secondSpace == InvalidIndex) { return Fail(error, "invalid kern pair"); }
                    pair.Right = String(rest.SubView(0, secondSpace));
                    if (!ParseDouble(rest.SubView(secondSpace + 1).Trim(), pair.Adjustment))
                    {
                        return Fail(error, "invalid kern adjustment");
                    }
                    document.KernPairs.PushBack(std::move(pair));
                    continue;
                }
                const SizeType space = line.IndexOf(' ');
                if (space == InvalidIndex) { continue; }
                const StringView key = line.SubView(0, space);
                const StringView rest = line.SubView(space + 1).Trim();
                AfmFontMetrics& m = document.Metrics;
                if (key.Equals(StringView("FontName"))) { m.FontName = String(rest); }
                else if (key.Equals(StringView("FullName"))) { m.FullName = String(rest); }
                else if (key.Equals(StringView("FamilyName"))) { m.FamilyName = String(rest); }
                else if (key.Equals(StringView("Weight"))) { m.Weight = String(rest); }
                else if (key.Equals(StringView("EncodingScheme"))) { m.EncodingScheme = String(rest); }
                else if (key.Equals(StringView("FontBBox")))
                {
                    if (!ParseFourInts(rest, m.FontBBox)) { return Fail(error, "invalid FontBBox"); }
                }
                else if (key.Equals(StringView("CapHeight"))) { m.CapHeight = ToInt(rest); }
                else if (key.Equals(StringView("XHeight"))) { m.XHeight = ToInt(rest); }
                else if (key.Equals(StringView("Ascender"))) { m.Ascender = ToInt(rest); }
                else if (key.Equals(StringView("Descender"))) { m.Descender = ToInt(rest); }
                else if (key.Equals(StringView("ItalicAngle"))) { (void)ParseDouble(rest, m.ItalicAngle); }
            }
            if (!sawStart || !sawEnd || document.Metrics.FontName.IsEmpty())
            {
                return Fail(error, "incomplete AFM");
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 AFM 文本；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const AfmDocument& document)
        {
            const AfmFontMetrics& m = document.Metrics;
            if (m.FontName.IsEmpty()) { return String(); }
            String output = String("StartFontMetrics 4.1\n");
            output.Append(String("FontName ") + m.FontName + String("\n"));
            if (!m.FullName.IsEmpty()) { output.Append(String("FullName ") + m.FullName + String("\n")); }
            if (!m.FamilyName.IsEmpty()) { output.Append(String("FamilyName ") + m.FamilyName + String("\n")); }
            if (!m.Weight.IsEmpty()) { output.Append(String("Weight ") + m.Weight + String("\n")); }
            output.Append(String("FontBBox ") + Int(m.FontBBox[0]) + String(" ") +
                          Int(m.FontBBox[1]) + String(" ") + Int(m.FontBBox[2]) +
                          String(" ") + Int(m.FontBBox[3]) + String("\n"));
            output.Append(String("CapHeight ") + Int(m.CapHeight) + String("\n"));
            output.Append(String("XHeight ") + Int(m.XHeight) + String("\n"));
            output.Append(String("Ascender ") + Int(m.Ascender) + String("\n"));
            output.Append(String("Descender ") + Int(m.Descender) + String("\n"));
            output.Append(String("ItalicAngle ") + Real(m.ItalicAngle) + String("\n"));
            if (!m.EncodingScheme.IsEmpty())
            {
                output.Append(String("EncodingScheme ") + m.EncodingScheme + String("\n"));
            }
            output.Append(String("StartCharMetrics ") + Int(static_cast<Int32>(document.Chars.Count())) +
                          String("\n"));
            for (SizeType i = 0; i < document.Chars.Count(); ++i)
            {
                const AfmCharMetric& c = document.Chars[i];
                if (c.Name.IsEmpty()) { return String(); }
                output.Append(String("C ") + Int(c.Code) + String(" ; WX ") + Real(c.Width) +
                              String(" ; N ") + c.Name + String(" ; B ") +
                              Int(c.BBox[0]) + String(" ") + Int(c.BBox[1]) + String(" ") +
                              Int(c.BBox[2]) + String(" ") + Int(c.BBox[3]) + String(" ;\n"));
            }
            output.Append(String("EndCharMetrics\n"));
            if (!document.KernPairs.IsEmpty())
            {
                output.Append(String("StartKernData\n"));
                output.Append(String("StartKernPairs ") +
                              Int(static_cast<Int32>(document.KernPairs.Count())) + String("\n"));
                for (SizeType i = 0; i < document.KernPairs.Count(); ++i)
                {
                    const AfmKernPair& pair = document.KernPairs[i];
                    if (pair.Left.IsEmpty() || pair.Right.IsEmpty()) { return String(); }
                    output.Append(String("KPX ") + pair.Left + String(" ") + pair.Right +
                                  String(" ") + Real(pair.Adjustment) + String("\n"));
                }
                output.Append(String("EndKernPairs\n"));
                output.Append(String("EndKernData\n"));
            }
            output.Append(String("EndFontMetrics\n"));
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static String Int(Int32 value)
        {
            return String(std::to_string(value).c_str());
        }

        [[nodiscard]] static String Real(double value)
        {
            if (value == static_cast<Int64>(value))
            {
                return Int(static_cast<Int32>(value));
            }
            const Int64 scaled = static_cast<Int64>(value * 1000.0 + (value >= 0 ? 0.5 : -0.5));
            String text = Int(static_cast<Int32>(scaled / 1000));
            if (value < 0.0 && text == String("0")) { text = String("-0"); }
            Int32 fraction = static_cast<Int32>(scaled % 1000);
            if (fraction < 0) { fraction = -fraction; }
            if (fraction == 0) { return text; }
            String digits = Int(fraction);
            while (digits.Length() < 3) { digits = String("0") + digits; }
            while (digits.EndsWith(StringView("0"))) { digits = digits.SubString(0, digits.Length() - 1); }
            return text + String(".") + digits;
        }

        [[nodiscard]] static bool ParseDouble(StringView text, double& value)
        {
            if (text.IsEmpty()) { return false; }
            SizeType i = 0;
            bool negative = false;
            if (text[i] == '-' || text[i] == '+') { negative = text[i] == '-'; ++i; }
            double result = 0.0;
            bool digits = false;
            while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
            {
                result = result * 10.0 + (text[i] - '0');
                ++i;
                digits = true;
            }
            if (i < text.Length() && text[i] == '.')
            {
                ++i;
                double scale = 0.1;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    result += (text[i] - '0') * scale;
                    scale *= 0.1;
                    ++i;
                    digits = true;
                }
            }
            if (!digits || i != text.Length()) { return false; }
            value = negative ? -result : result;
            return true;
        }

        [[nodiscard]] static Int32 ToInt(StringView text)
        {
            double value = 0.0;
            return ParseDouble(text, value) ? static_cast<Int32>(value) : 0;
        }

        [[nodiscard]] static bool ParseFourInts(StringView text, Int32* output)
        {
            Int32 values[4] = {0, 0, 0, 0};
            int count = 0;
            SizeType pos = 0;
            while (pos < text.Length() && count < 4)
            {
                while (pos < text.Length() && text[pos] == ' ') { ++pos; }
                if (pos >= text.Length()) { break; }
                const SizeType begin = pos;
                while (pos < text.Length() && text[pos] != ' ') { ++pos; }
                const StringView token = text.SubView(begin, pos - begin);
                double value = 0.0;
                if (!ParseDouble(token, value)) { return false; }
                values[count++] = static_cast<Int32>(value);
            }
            if (count != 4) { return false; }
            for (int i = 0; i < 4; ++i) { output[i] = values[i]; }
            return true;
        }

        [[nodiscard]] static bool ParseCharMetric(StringView line, AfmCharMetric& metric)
        {
            bool hasName = false;
            SizeType pos = 0;
            const SizeType lineLength = line.Length();
            while (pos < lineLength)
            {
                const SizeType semi = line.IndexOf(';', pos);
                const StringView part = (semi == InvalidIndex
                    ? line.SubView(pos) : line.SubView(pos, semi - pos)).Trim();
                pos = semi == InvalidIndex ? line.Length() : semi + 1;
                if (part.IsEmpty()) { continue; }
                const SizeType space = part.IndexOf(' ');
                const StringView key = space == InvalidIndex ? part : part.SubView(0, space);
                const StringView rest = space == InvalidIndex
                    ? StringView() : part.SubView(space + 1).Trim();
                if (key.Equals(StringView("C")))
                {
                    double value = 0.0;
                    if (!ParseDouble(rest, value)) { return false; }
                    metric.Code = static_cast<Int32>(value);
                }
                else if (key.Equals(StringView("WX")))
                {
                    if (!ParseDouble(rest, metric.Width)) { return false; }
                }
                else if (key.Equals(StringView("N")))
                {
                    if (rest.IsEmpty()) { return false; }
                    metric.Name = String(rest);
                    hasName = true;
                }
                else if (key.Equals(StringView("B")))
                {
                    if (!ParseFourInts(rest, metric.BBox)) { return false; }
                }
            }
            return hasName;
        }
    };
}  // namespace ASL::Formats
