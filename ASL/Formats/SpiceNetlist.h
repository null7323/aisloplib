#pragma once

// ============================================================================
//  ASL/Formats/SpiceNetlist.h
//  SPICE 电路网表读写：标题、元件、.model/.subckt/.param 指令与注释
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>SPICE 元件行。</summary>
    struct SpiceElement
    {
        /// <summary>元件名（如 R1、M1、XU1）。</summary>
        String Name;
        /// <summary>元件类别首字母（R/C/L/D/Q/M/X/V/I 等）。</summary>
        char Kind = 'R';
        /// <summary>连接节点列表。</summary>
        Collections::List<String> Nodes;
        /// <summary>值或模型名（行尾记号）。</summary>
        String Value;
    };

    /// <summary>SPICE .model 定义。</summary>
    struct SpiceModel
    {
        /// <summary>模型名。</summary>
        String Name;
        /// <summary>模型类型（如 NMOS、D、PNP）。</summary>
        String Type;
        /// <summary>参数文本（括号内）。</summary>
        String Parameters;
    };

    /// <summary>SPICE 子电路。</summary>
    struct SpiceSubckt
    {
        /// <summary>子电路名。</summary>
        String Name;
        /// <summary>端口节点列表。</summary>
        Collections::List<String> Ports;
        /// <summary>内部元件列表。</summary>
        Collections::List<SpiceElement> Elements;
    };

    /// <summary>SPICE 网表文档。</summary>
    struct SpiceNetlistDocument
    {
        /// <summary>首行标题。</summary>
        String Title;
        /// <summary>顶层元件列表。</summary>
        Collections::List<SpiceElement> Elements;
        /// <summary>模型定义列表。</summary>
        Collections::List<SpiceModel> Models;
        /// <summary>子电路列表。</summary>
        Collections::List<SpiceSubckt> Subckts;
    };

    /// <summary>SPICE 网表编解码器。</summary>
    class SpiceNetlist final
    {
    public:
        /// <summary>解析 SPICE 网表文本；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, SpiceNetlistDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SpiceNetlistDocument document;
            bool sawTitle = false;
            SpiceSubckt* current = nullptr;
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
                if (!sawTitle)
                {
                    document.Title = String(line.Trim());
                    sawTitle = true;
                    continue;
                }
                line = line.Trim();
                if (line.IsEmpty() || line[0] == '*') { continue; }
                const SizeType semicolon = line.IndexOf(';');
                if (semicolon != InvalidIndex) { line = line.SubView(0, semicolon).Trim(); }
                if (line.IsEmpty()) { continue; }
                if (line[0] == '+')
                {
                    return Fail(error, "continuation line not supported");
                }
                if (line[0] == '.')
                {
                    Collections::List<String> tokens;
                    Tokenize(line, tokens);
                    if (tokens.IsEmpty()) { continue; }
                    const StringView keyword = StringView(tokens[0]);
                    if (keyword.Equals(StringView(".END")) ||
                        keyword.Equals(StringView(".end")))
                    {
                        break;
                    }
                    if (keyword.Equals(StringView(".MODEL")) ||
                        keyword.Equals(StringView(".model")))
                    {
                        if (tokens.Count() < 3) { return Fail(error, "invalid .model"); }
                        SpiceModel model;
                        model.Name = tokens[1];
                        const StringView typeToken = StringView(tokens[2]);
                        const SizeType paren = typeToken.IndexOf('(');
                        if (paren != InvalidIndex)
                        {
                            model.Type = String(typeToken.SubView(0, paren));
                            StringView rest = typeToken.SubView(paren + 1);
                            if (rest.EndsWith(StringView(")")))
                            {
                                rest = rest.SubView(0, rest.Length() - 1);
                            }
                            model.Parameters = String(rest);
                            for (SizeType i = 3; i < tokens.Count(); ++i)
                            {
                                model.Parameters.Append(String(" ") + tokens[i]);
                            }
                        }
                        else
                        {
                            model.Type = tokens[2];
                            for (SizeType i = 3; i < tokens.Count(); ++i)
                            {
                                if (!model.Parameters.IsEmpty()) { model.Parameters.PushBack(' '); }
                                model.Parameters.Append(tokens[i]);
                            }
                        }
                        document.Models.PushBack(std::move(model));
                    }
                    else if (keyword.Equals(StringView(".SUBCKT")) ||
                             keyword.Equals(StringView(".subckt")))
                    {
                        if (current != nullptr || tokens.Count() < 3)
                        {
                            return Fail(error, "invalid .subckt");
                        }
                        SpiceSubckt subckt;
                        subckt.Name = tokens[1];
                        for (SizeType i = 2; i < tokens.Count(); ++i)
                        {
                            subckt.Ports.PushBack(tokens[i]);
                        }
                        document.Subckts.PushBack(std::move(subckt));
                        current = &document.Subckts[document.Subckts.Count() - 1];
                    }
                    else if (keyword.Equals(StringView(".ENDS")) ||
                             keyword.Equals(StringView(".ends")))
                    {
                        if (current == nullptr) { return Fail(error, "unmatched .ends"); }
                        current = nullptr;
                    }
                    continue;
                }
                SpiceElement element;
                if (!ParseElement(line, element)) { return Fail(error, "invalid element"); }
                if (current != nullptr)
                {
                    current->Elements.PushBack(std::move(element));
                }
                else
                {
                    document.Elements.PushBack(std::move(element));
                }
            }
            if (!sawTitle || current != nullptr)
            {
                return Fail(error, "incomplete netlist");
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 SPICE 网表文本；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const SpiceNetlistDocument& document)
        {
            if (document.Title.IsEmpty()) { return String(); }
            String output = document.Title + String("\n");
            for (SizeType i = 0; i < document.Elements.Count(); ++i)
            {
                if (!WriteElement(document.Elements[i], output)) { return String(); }
            }
            for (SizeType i = 0; i < document.Models.Count(); ++i)
            {
                const SpiceModel& model = document.Models[i];
                if (model.Name.IsEmpty() || model.Type.IsEmpty()) { return String(); }
                output.Append(String(".model ") + model.Name + String(" ") +
                              model.Type + String("(") + model.Parameters + String(")\n"));
            }
            for (SizeType i = 0; i < document.Subckts.Count(); ++i)
            {
                const SpiceSubckt& subckt = document.Subckts[i];
                if (subckt.Name.IsEmpty() || subckt.Ports.IsEmpty()) { return String(); }
                output.Append(String(".subckt ") + subckt.Name);
                for (SizeType k = 0; k < subckt.Ports.Count(); ++k)
                {
                    output.Append(String(" ") + subckt.Ports[k]);
                }
                output.Append(String("\n"));
                for (SizeType k = 0; k < subckt.Elements.Count(); ++k)
                {
                    if (!WriteElement(subckt.Elements[k], output)) { return String(); }
                }
                output.Append(String(".ends ") + subckt.Name + String("\n"));
            }
            output.Append(String(".end\n"));
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        static void Tokenize(StringView line, Collections::List<String>& tokens)
        {
            SizeType pos = 0;
            const SizeType lineLength = line.Length();
            while (pos < lineLength)
            {
                while (pos < line.Length() &&
                       (line[pos] == ' ' || line[pos] == '\t')) { ++pos; }
                if (pos >= line.Length()) { break; }
                const SizeType begin = pos;
                while (pos < line.Length() && line[pos] != ' ' && line[pos] != '\t') { ++pos; }
                tokens.PushBack(String(line.SubView(begin, pos - begin)));
            }
        }

        [[nodiscard]] static bool ParseElement(StringView line, SpiceElement& element)
        {
            Collections::List<String> tokens;
            Tokenize(line, tokens);
            if (tokens.Count() < 3 || tokens[0].IsEmpty()) { return false; }
            element.Name = tokens[0];
            element.Kind = element.Name[0];
            for (SizeType i = 1; i + 1 < tokens.Count(); ++i)
            {
                element.Nodes.PushBack(tokens[i]);
            }
            element.Value = tokens[tokens.Count() - 1];
            return element.Nodes.Count() > 0;
        }

        [[nodiscard]] static bool WriteElement(const SpiceElement& element, String& output)
        {
            if (element.Name.IsEmpty() || element.Nodes.IsEmpty() || element.Value.IsEmpty())
            {
                return false;
            }
            output.Append(element.Name);
            for (SizeType i = 0; i < element.Nodes.Count(); ++i)
            {
                output.Append(String(" ") + element.Nodes[i]);
            }
            output.Append(String(" ") + element.Value + String("\n"));
            return true;
        }
    };
}  // namespace ASL::Formats
