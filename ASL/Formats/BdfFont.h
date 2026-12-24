#pragma once

// ============================================================================
//  ASL/Formats/BdfFont.h
//  BDF（Glyph Bitmap Distribution Format）位图字体读写
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>BDF 字体属性。</summary>
    struct BdfProperty
    {
        /// <summary>属性名。</summary>
        String Name;
        /// <summary>属性值文本。</summary>
        String Value;
    };

    /// <summary>BDF 字形。</summary>
    struct BdfGlyph
    {
        /// <summary>字符名（如 A、space）。</summary>
        String Name;
        /// <summary>字符编码（-1 表示不可编码）。</summary>
        Int32 Encoding = -1;
        /// <summary>设备宽度。</summary>
        Int32 DWidth = 0;
        /// <summary>位图宽。</summary>
        Int32 Width = 0;
        /// <summary>位图高。</summary>
        Int32 Height = 0;
        /// <summary>位图 X 偏移。</summary>
        Int32 XOffset = 0;
        /// <summary>位图 Y 偏移。</summary>
        Int32 YOffset = 0;
        /// <summary>按行十六进制文本（每字节两个十六进制字符）。</summary>
        Collections::List<String> Rows;
    };

    /// <summary>BDF 字体文档。</summary>
    struct BdfFontDocument
    {
        /// <summary>BDF 版本（如 2.1）。</summary>
        String Version = String("2.1");
        /// <summary>字体名（FONT）。</summary>
        String FontName;
        /// <summary>点大小。</summary>
        Int32 PointSize = 0;
        /// <summary>水平分辨率。</summary>
        Int32 XResolution = 75;
        /// <summary>垂直分辨率。</summary>
        Int32 YResolution = 75;
        /// <summary>字体包围盒宽。</summary>
        Int32 BoundWidth = 0;
        /// <summary>字体包围盒高。</summary>
        Int32 BoundHeight = 0;
        /// <summary>字体包围盒 X 偏移。</summary>
        Int32 BoundXOffset = 0;
        /// <summary>字体包围盒 Y 偏移。</summary>
        Int32 BoundYOffset = 0;
        /// <summary>字体属性列表。</summary>
        Collections::List<BdfProperty> Properties;
        /// <summary>字形列表。</summary>
        Collections::List<BdfGlyph> Glyphs;
    };

    /// <summary>BDF 字体编解码器。</summary>
    class BdfFont final
    {
    public:
        /// <summary>解析 BDF 文本；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, BdfFontDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            BdfFontDocument document;
            bool sawStart = false;
            bool sawEnd = false;
            bool inGlyph = false;
            bool inBitmap = false;
            BdfGlyph glyph;
            SizeType start = 0;
            Int32 lineNumber = 0;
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
                ++lineNumber;
                line = line.Trim();
                if (line.IsEmpty()) { continue; }
                if (inBitmap)
                {
                    if (line.Equals(StringView("ENDCHAR")))
                    {
                        if (static_cast<Int32>(glyph.Rows.Count()) != glyph.Height)
                        {
                            return Fail(error, "bitmap row count mismatch");
                        }
                        document.Glyphs.PushBack(std::move(glyph));
                        glyph = BdfGlyph();
                        inBitmap = false;
                        inGlyph = false;
                        continue;
                    }
                    if (glyph.Rows.Count() >= static_cast<SizeType>(glyph.Height))
                    {
                        return Fail(error, "too many bitmap rows");
                    }
                    if (!ValidHexRow(line)) { return Fail(error, "invalid bitmap row"); }
                    glyph.Rows.PushBack(String(line));
                    continue;
                }
                const SizeType space = line.IndexOf(' ');
                const StringView key = space == InvalidIndex
                    ? line : line.SubView(0, space);
                const StringView rest = space == InvalidIndex
                    ? StringView() : line.SubView(space + 1).Trim();
                if (key.Equals(StringView("STARTFONT")))
                {
                    if (sawStart || rest.IsEmpty()) { return Fail(error, "invalid STARTFONT"); }
                    document.Version = String(rest);
                    sawStart = true;
                }
                else if (key.Equals(StringView("FONT")))
                {
                    document.FontName = String(rest);
                }
                else if (key.Equals(StringView("SIZE")))
                {
                    Int32 values[3] = {0, 0, 0};
                    const int count = ParseInts(rest, values, 3);
                    if (count < 1) { return Fail(error, "invalid SIZE"); }
                    document.PointSize = values[0];
                    if (count >= 2) { document.XResolution = values[1]; }
                    if (count >= 3) { document.YResolution = values[2]; }
                }
                else if (key.Equals(StringView("FONTBOUNDINGBOX")))
                {
                    Int32 values[4] = {0, 0, 0, 0};
                    if (ParseInts(rest, values, 4) != 4)
                    {
                        return Fail(error, "invalid FONTBOUNDINGBOX");
                    }
                    document.BoundWidth = values[0];
                    document.BoundHeight = values[1];
                    document.BoundXOffset = values[2];
                    document.BoundYOffset = values[3];
                }
                else if (key.Equals(StringView("STARTPROPERTIES")))
                {
                    // 属性逐行读取直到 ENDPROPERTIES。
                    for (;;)
                    {
                        if (start >= input.Length()) { return Fail(error, "unclosed properties"); }
                        SizeType end2 = start;
                        while (end2 < input.Length() && input[end2] != '\n') { ++end2; }
                        StringView prop(input.Data() + start, end2 - start);
                        if (!prop.IsEmpty() && prop[prop.Length() - 1] == '\r')
                        {
                            prop = prop.SubView(0, prop.Length() - 1);
                        }
                        start = end2 < input.Length() ? end2 + 1 : input.Length();
                        prop = prop.Trim();
                        if (prop.Equals(StringView("ENDPROPERTIES"))) { break; }
                        const SizeType indent = prop.IndexOf(' ');
                        if (indent == InvalidIndex)
                        {
                            return Fail(error, "invalid property line");
                        }
                        BdfProperty item;
                        item.Name = String(prop.SubView(0, indent));
                        item.Value = String(prop.SubView(indent + 1).Trim());
                        document.Properties.PushBack(std::move(item));
                    }
                }
                else if (key.Equals(StringView("STARTCHAR")))
                {
                    if (inGlyph) { return Fail(error, "nested STARTCHAR"); }
                    if (rest.IsEmpty()) { return Fail(error, "empty glyph name"); }
                    glyph = BdfGlyph();
                    glyph.Name = String(rest);
                    inGlyph = true;
                }
                else if (key.Equals(StringView("ENCODING")))
                {
                    if (!inGlyph) { return Fail(error, "ENCODING outside glyph"); }
                    Int32 value = -1;
                    if (ParseInts(rest, &value, 1) != 1)
                    {
                        return Fail(error, "invalid ENCODING");
                    }
                    glyph.Encoding = value;
                }
                else if (key.Equals(StringView("DWIDTH")))
                {
                    if (!inGlyph) { return Fail(error, "DWIDTH outside glyph"); }
                    Int32 value = 0;
                    if (ParseInts(rest, &value, 1) < 1) { return Fail(error, "invalid DWIDTH"); }
                    glyph.DWidth = value;
                }
                else if (key.Equals(StringView("BBX")))
                {
                    if (!inGlyph) { return Fail(error, "BBX outside glyph"); }
                    Int32 values[4] = {0, 0, 0, 0};
                    if (ParseInts(rest, values, 4) != 4) { return Fail(error, "invalid BBX"); }
                    glyph.Width = values[0];
                    glyph.Height = values[1];
                    glyph.XOffset = values[2];
                    glyph.YOffset = values[3];
                    if (glyph.Width < 0 || glyph.Height < 0)
                    {
                        return Fail(error, "negative BBX");
                    }
                }
                else if (key.Equals(StringView("BITMAP")))
                {
                    if (!inGlyph || glyph.Height < 0)
                    {
                        return Fail(error, "BITMAP outside glyph");
                    }
                    inBitmap = true;
                }
                else if (key.Equals(StringView("ENDFONT")))
                {
                    if (inGlyph || inBitmap) { return Fail(error, "unclosed glyph"); }
                    sawEnd = true;
                    break;
                }
            }
            if (!sawStart || !sawEnd || document.FontName.IsEmpty())
            {
                return Fail(error, "incomplete BDF");
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 BDF 文本；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const BdfFontDocument& document)
        {
            if (document.FontName.IsEmpty() || document.Version.IsEmpty())
            {
                return String();
            }
            String output;
            output.Append(String("STARTFONT ") + document.Version + String("\n"));
            output.Append(String("FONT ") + document.FontName + String("\n"));
            output.Append(String("SIZE ") + Int(document.PointSize) + String(" ") +
                          Int(document.XResolution) + String(" ") +
                          Int(document.YResolution) + String("\n"));
            output.Append(String("FONTBOUNDINGBOX ") + Int(document.BoundWidth) + String(" ") +
                          Int(document.BoundHeight) + String(" ") +
                          Int(document.BoundXOffset) + String(" ") +
                          Int(document.BoundYOffset) + String("\n"));
            if (!document.Properties.IsEmpty())
            {
                output.Append(String("STARTPROPERTIES ") +
                              Int(static_cast<Int32>(document.Properties.Count())) +
                              String("\n"));
                for (SizeType i = 0; i < document.Properties.Count(); ++i)
                {
                    output.Append(String(document.Properties[i].Name) + String(" ") +
                                  document.Properties[i].Value + String("\n"));
                }
                output.Append(String("ENDPROPERTIES\n"));
            }
            output.Append(String("CHARS ") +
                          Int(static_cast<Int32>(document.Glyphs.Count())) + String("\n"));
            for (SizeType i = 0; i < document.Glyphs.Count(); ++i)
            {
                const BdfGlyph& glyph = document.Glyphs[i];
                if (glyph.Name.IsEmpty() || glyph.Width < 0 || glyph.Height < 0 ||
                    static_cast<Int32>(glyph.Rows.Count()) != glyph.Height)
                {
                    return String();
                }
                for (SizeType r = 0; r < glyph.Rows.Count(); ++r)
                {
                    if (!ValidHexRow(StringView(glyph.Rows[r]))) { return String(); }
                }
                output.Append(String("STARTCHAR ") + glyph.Name + String("\n"));
                output.Append(String("ENCODING ") + Int(glyph.Encoding) + String("\n"));
                output.Append(String("DWIDTH ") + Int(glyph.DWidth) + String(" 0\n"));
                output.Append(String("BBX ") + Int(glyph.Width) + String(" ") +
                              Int(glyph.Height) + String(" ") + Int(glyph.XOffset) +
                              String(" ") + Int(glyph.YOffset) + String("\n"));
                output.Append(String("BITMAP\n"));
                for (SizeType r = 0; r < glyph.Rows.Count(); ++r)
                {
                    output.Append(glyph.Rows[r] + String("\n"));
                }
                output.Append(String("ENDCHAR\n"));
            }
            output.Append(String("ENDFONT\n"));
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

        [[nodiscard]] static bool ValidHexRow(StringView row)
        {
            if (row.IsEmpty() || row.Length() % 2 != 0) { return false; }
            const SizeType rowLength = row.Length();
            for (SizeType i = 0; i < rowLength; ++i)
            {
                const char ch = row[i];
                const bool digit = ch >= '0' && ch <= '9';
                const bool hex = (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
                if (!digit && !hex) { return false; }
            }
            return true;
        }

        [[nodiscard]] static int ParseInts(StringView text, Int32* output, int capacity)
        {
            int count = 0;
            SizeType pos = 0;
            while (pos < text.Length() && count < capacity)
            {
                while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\t')) { ++pos; }
                if (pos >= text.Length()) { break; }
                bool negative = false;
                if (text[pos] == '-' || text[pos] == '+')
                {
                    negative = text[pos] == '-';
                    ++pos;
                }
                if (pos >= text.Length() || text[pos] < '0' || text[pos] > '9') { return -1; }
                Int32 value = 0;
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
                {
                    value = value * 10 + (text[pos] - '0');
                    ++pos;
                }
                output[count++] = negative ? -value : value;
                while (pos < text.Length() && text[pos] != ' ' && text[pos] != '\t')
                {
                    return -1;
                }
            }
            return count;
        }
    };
}  // namespace ASL::Formats
