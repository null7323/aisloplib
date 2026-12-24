#pragma once

// ============================================================================
//  ASL/Formats/GerberLayer.h
//  Gerber RS-274X 光绘文件读写（FS/MO/AD 指令与 D01/D02/D03 操作）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Gerber 光圈定义（%ADD）。</summary>
    struct GerberAperture
    {
        /// <summary>光圈编号（通常 &gt;= 10）。</summary>
        Int32 Code = 10;
        /// <summary>形状与参数文本（如 "C,0.5" 或 "R,1.0X0.5"）。</summary>
        String Definition;
    };

    /// <summary>Gerber 绘制操作（坐标 + D 码）。</summary>
    struct GerberOp
    {
        /// <summary>坐标命令原文（如 "X10000Y20000"；可为空）。</summary>
        String Coordinates;
        /// <summary>D 码（1=画线，2=移动，3=曝光）。</summary>
        UInt8 DCode = 1;
        /// <summary>当前光圈编号（0 表示未选择）。</summary>
        Int32 Aperture = 0;
    };

    /// <summary>Gerber 图层文档。</summary>
    struct GerberDocument
    {
        /// <summary>单位（MM 或 IN）。</summary>
        String Units = String("MM");
        /// <summary>坐标格式（如 "LAX36Y36"）。</summary>
        String Format = String("LAX36Y36");
        /// <summary>光圈定义列表。</summary>
        Collections::List<GerberAperture> Apertures;
        /// <summary>绘制操作列表。</summary>
        Collections::List<GerberOp> Operations;
        /// <summary>G04 注释列表。</summary>
        Collections::List<String> Comments;
    };

    /// <summary>Gerber RS-274X 编解码器。</summary>
    class GerberLayer final
    {
    public:
        /// <summary>解析 Gerber 文本；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, GerberDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!input.Contains(StringView("M02*")) && !input.Contains(StringView("M00*")))
            {
                return Fail(error, "missing M02 end command");
            }
            GerberDocument document;
            Int32 currentAperture = 0;
            SizeType pos = 0;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                while (pos < input.Length() &&
                       (input[pos] == ' ' || input[pos] == '\n' || input[pos] == '\r' ||
                        input[pos] == '\t'))
                {
                    ++pos;
                }
                if (pos >= input.Length()) { break; }
                if (input[pos] == '%')
                {
                    const SizeType close = input.IndexOf('%', pos + 1);
                    if (close == InvalidIndex) { return Fail(error, "unclosed extended command"); }
                    StringView block = input.SubView(pos + 1, close - pos - 1).Trim();
                    if (block.EndsWith(StringView("*")))
                    {
                        block = block.SubView(0, block.Length() - 1);
                    }
                    pos = close + 1;
                    if (block.StartsWith(StringView("FS")))
                    {
                        document.Format = String(block.SubView(2));
                    }
                    else if (block.Equals(StringView("MOMM")) ||
                             block.Equals(StringView("MOIN")))
                    {
                        document.Units = String(block.SubView(2));
                    }
                    else if (block.StartsWith(StringView("AD")))
                    {
                        const SizeType add = block.IndexOf(StringView("ADD"));
                        if (add == InvalidIndex) { return Fail(error, "invalid AD command"); }
                        const StringView rest = block.SubView(add + 3);
                        SizeType codeEnd = 0;
                        while (codeEnd < rest.Length() && rest[codeEnd] >= '0' &&
                               rest[codeEnd] <= '9')
                        {
                            ++codeEnd;
                        }
                        if (codeEnd == 0) { return Fail(error, "invalid aperture code"); }
                        GerberAperture aperture;
                        aperture.Code = ToInt(rest.SubView(0, codeEnd));
                        aperture.Definition = String(rest.SubView(codeEnd));
                        if (aperture.Definition.IsEmpty())
                        {
                            return Fail(error, "missing aperture definition");
                        }
                        document.Apertures.PushBack(std::move(aperture));
                    }
                    continue;
                }
                const SizeType star = input.IndexOf('*', pos);
                if (star == InvalidIndex) { return Fail(error, "unterminated command"); }
                const StringView command = input.SubView(pos, star - pos).Trim();
                pos = star + 1;
                if (command.IsEmpty()) { continue; }
                if (command.StartsWith(StringView("G04")))
                {
                    document.Comments.PushBack(String(command.SubView(3).Trim()));
                }
                else if (command.Equals(StringView("M02")) || command.Equals(StringView("M00")))
                {
                    break;
                }
                else if (command[0] == 'D' && command.Length() >= 3)
                {
                    Int32 code = 0;
                    if (!ParseDigits(command.SubView(1), code))
                    {
                        return Fail(error, "invalid D command");
                    }
                    if (code >= 10)
                    {
                        currentAperture = code;
                    }
                    else if (code == 1 || code == 2 || code == 3)
                    {
                        GerberOp op;
                        op.DCode = static_cast<UInt8>(code);
                        op.Aperture = currentAperture;
                        document.Operations.PushBack(std::move(op));
                    }
                    else
                    {
                        return Fail(error, "invalid D code");
                    }
                }
                else if (command[0] == 'X' || command[0] == 'Y' || command[0] == 'I' ||
                         command[0] == 'J')
                {
                    SizeType dPos = command.Length();
                    for (SizeType i = 0; i < command.Length(); ++i)
                    {
                        if (command[i] == 'D') { dPos = i; break; }
                    }
                    if (dPos == command.Length() || dPos + 1 >= command.Length())
                    {
                        return Fail(error, "coordinate without D code");
                    }
                    GerberOp op;
                    op.Coordinates = String(command.SubView(0, dPos));
                    Int32 code = 0;
                    if (!ParseDigits(command.SubView(dPos + 1), code) ||
                        code < 1 || code > 3)
                    {
                        return Fail(error, "invalid operation D code");
                    }
                    op.DCode = static_cast<UInt8>(code);
                    op.Aperture = currentAperture;
                    document.Operations.PushBack(std::move(op));
                }
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Gerber 文本；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const GerberDocument& document)
        {
            if (document.Units != String("MM") && document.Units != String("IN"))
            {
                return String();
            }
            if (document.Format.IsEmpty()) { return String(); }
            String output;
            output.Append(String("%FS") + document.Format + String("*%\n"));
            output.Append(String("%MO") + document.Units + String("*%\n"));
            for (SizeType i = 0; i < document.Comments.Count(); ++i)
            {
                output.Append(String("G04 ") + document.Comments[i] + String("*\n"));
            }
            for (SizeType i = 0; i < document.Apertures.Count(); ++i)
            {
                const GerberAperture& aperture = document.Apertures[i];
                if (aperture.Code < 10 || aperture.Definition.IsEmpty())
                {
                    return String();
                }
                output.Append(String("%ADD") + Int(aperture.Code) + aperture.Definition +
                              String("*%\n"));
            }
            Int32 lastAperture = 0;
            for (SizeType i = 0; i < document.Operations.Count(); ++i)
            {
                const GerberOp& op = document.Operations[i];
                if (op.DCode < 1 || op.DCode > 3) { return String(); }
                if (op.Aperture >= 10 && op.Aperture != lastAperture)
                {
                    output.Append(String("D") + Int(op.Aperture) + String("*\n"));
                    lastAperture = op.Aperture;
                }
                if (!op.Coordinates.IsEmpty())
                {
                    output.Append(op.Coordinates);
                }
                output.Append(String("D0") + Int(op.DCode) + String("*\n"));
            }
            output.Append(String("M02*\n"));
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

        [[nodiscard]] static bool ParseDigits(StringView text, Int32& value)
        {
            if (text.IsEmpty()) { return false; }
            Int32 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                result = result * 10 + (text[i] - '0');
                if (result > 100000000) { return false; }
            }
            value = result;
            return true;
        }

        [[nodiscard]] static Int32 ToInt(StringView text)
        {
            Int32 value = 0;
            ParseDigits(text, value);
            return value;
        }
    };
}  // namespace ASL::Formats
