// ============================================================================
//  ASL/Formats/Pdb.h
//  PDB（Protein Data Bank）坐标文件读写
//
//    * 解析 TITLE/HEADER 标题与 ATOM/HETATM 固定列记录；
//    * 校验序列号、残基序号、坐标与占用率/B 因子为合法数值；
//    * 写出规范固定列形式；列不足/数值非法/无原子报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_PDB_H
#define ASL_FORMATS_PDB_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <cstdio>
#include <utility>

namespace ASL::Formats
{
    /// <summary>PDB 原子记录。</summary>
    struct PdbAtom final
    {
        /// <summary>记录类型：ATOM 或 HETATM。</summary>
        String Record;
        /// <summary>原子序列号。</summary>
        Int32 Serial = 0;
        /// <summary>原子名。</summary>
        String Name;
        /// <summary>可选构象标识（A/B 等）。</summary>
        String AltLoc;
        /// <summary>残基名（三字母）。</summary>
        String ResidueName;
        /// <summary>链标识。</summary>
        String ChainId;
        /// <summary>残基序号。</summary>
        Int32 ResidueSeq = 0;
        /// <summary>X 坐标。</summary>
        double X = 0.0;
        /// <summary>Y 坐标。</summary>
        double Y = 0.0;
        /// <summary>Z 坐标。</summary>
        double Z = 0.0;
        /// <summary>占用率。</summary>
        double Occupancy = 1.0;
        /// <summary>温度因子（B 因子）。</summary>
        double TempFactor = 0.0;
        /// <summary>元素符号（可空）。</summary>
        String Element;
    };

    /// <summary>PDB 结构文档。</summary>
    struct PdbDocument final
    {
        /// <summary>标题文本（拼接 TITLE 行）。</summary>
        String Title;
        /// <summary>原子记录列表。</summary>
        Collections::List<PdbAtom> Atoms;
    };

    /// <summary>PDB 解析与写出。</summary>
    class Pdb final
    {
    public:
        /// <summary>解析 PDB 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, PdbDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            PdbDocument document;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                start = end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                                text[end + 1] == '\n' ? end + 2
                            : (end < text.Length() ? end + 1 : text.Length());
                const StringView record = Field(line, 0, 6);
                if (record == StringView("TITLE "))
                {
                    StringView body = StringView(line.Data() + 10,
                                                 line.Length() > 10 ? line.Length() - 10 : 0).Trim();
                    if (!body.IsEmpty())
                    {
                        if (!document.Title.IsEmpty()) { document.Title.PushBack(' '); }
                        document.Title.Append(body);
                    }
                    continue;
                }
                if (record == StringView("ATOM  ") || record == StringView("HETATM"))
                {
                    if (line.Length() < 66) { return Fail(error, "truncated ATOM line"); }
                    PdbAtom atom;
                    atom.Record = String(record.Trim());
                    Int32 serial = 0;
                    Int32 resSeq = 0;
                    if (!ParseInt(Field(line, 6, 11), serial) || serial < 0 ||
                        !ParseInt(Field(line, 22, 26), resSeq))
                    {
                        return Fail(error, "invalid integer column");
                    }
                    atom.Serial = serial;
                    atom.Name = String(Field(line, 12, 16).Trim());
                    atom.AltLoc = String(Field(line, 16, 17).Trim());
                    atom.ResidueName = String(Field(line, 17, 20).Trim());
                    atom.ChainId = String(Field(line, 21, 22).Trim());
                    atom.ResidueSeq = resSeq;
                    if (!ParseDouble(Field(line, 30, 38), atom.X) ||
                        !ParseDouble(Field(line, 38, 46), atom.Y) ||
                        !ParseDouble(Field(line, 46, 54), atom.Z) ||
                        !ParseDouble(Field(line, 54, 60), atom.Occupancy) ||
                        !ParseDouble(Field(line, 60, 66), atom.TempFactor))
                    {
                        return Fail(error, "invalid numeric column");
                    }
                    if (line.Length() >= 78)
                    {
                        atom.Element = String(Field(line, 76, 78).Trim());
                    }
                    document.Atoms.PushBack(std::move(atom));
                }
            }
            if (document.Atoms.Count() == 0) { return Fail(error, "no ATOM records"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 PDB 文本（含结尾 END）。</summary>
        /// <param name="document">结构文档。</param>
        /// <returns>PDB 文本；原子非法时返回空串。</returns>
        [[nodiscard]] static String Write(const PdbDocument& document)
        {
            String output;
            if (!document.Title.IsEmpty())
            {
                output.Append(String("TITLE     "));
                output.Append(document.Title);
                output.Append(String("\n"));
            }
            char buffer[128];
            for (const PdbAtom& atom : document.Atoms)
            {
                const bool hetero = atom.Record == String("HETATM");
                if (atom.Serial < 0 || atom.Name.IsEmpty() || atom.ResidueName.IsEmpty())
                {
                    return String();
                }
                char nameField[8];
                int nameLength = 0;
                if (atom.Name.Length() == 1 && atom.Element.Length() <= 1)
                {
                    nameField[nameLength++] = ' ';
                }
                for (SizeType k = 0; k < atom.Name.Length() && nameLength < 4; ++k)
                {
                    nameField[nameLength++] = atom.Name[k];
                }
                while (nameLength < 4) { nameField[nameLength++] = ' '; }
                nameField[nameLength] = '\0';
                const int written = std::snprintf(
                    buffer, sizeof(buffer),
                    "%-6s%5d %-4s%1s%3s %1s%4d    %8.3f%8.3f%8.3f%6.2f%6.2f          %2s",
                    hetero ? "HETATM" : "ATOM", atom.Serial,
                    nameField, SafeText(atom.AltLoc, " "), atom.ResidueName.Data(),
                    SafeText(atom.ChainId, " "),
                    atom.ResidueSeq, atom.X, atom.Y, atom.Z, atom.Occupancy, atom.TempFactor,
                    atom.Element.IsEmpty() ? "  " : atom.Element.Data());
                if (written < 66) { return String(); }
                output.Append(StringView(buffer, static_cast<SizeType>(written)));
                output.PushBack('\n');
            }
            output.Append(String("END\n"));
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static const char* SafeText(const String& value, const char* fallback)
        {
            return value.IsEmpty() ? fallback : value.Data();
        }

        [[nodiscard]] static StringView Field(StringView line, SizeType begin, SizeType end)
        {
            if (line.Length() <= begin) { return StringView(); }
            const SizeType stop = line.Length() < end ? line.Length() : end;
            return StringView(line.Data() + begin, stop - begin);
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& output)
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            SizeType i = 0;
            bool negative = false;
            if (trimmed[i] == '-' || trimmed[i] == '+')
            {
                negative = trimmed[i] == '-';
                ++i;
            }
            if (i >= trimmed.Length()) { return false; }
            Int64 value = 0;
            for (; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] < '0' || trimmed[i] > '9') { return false; }
                value = value * 10 + (trimmed[i] - '0');
                if (value > 2147483647LL) { return false; }
            }
            output = static_cast<Int32>(negative ? -value : value);
            return true;
        }

        [[nodiscard]] static bool ParseDouble(StringView text, double& output)
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            SizeType i = 0;
            bool negative = false;
            if (trimmed[i] == '-' || trimmed[i] == '+')
            {
                negative = trimmed[i] == '-';
                ++i;
            }
            double value = 0;
            bool digits = false;
            while (i < trimmed.Length() && trimmed[i] >= '0' && trimmed[i] <= '9')
            {
                value = value * 10.0 + (trimmed[i] - '0');
                ++i;
                digits = true;
            }
            if (i < trimmed.Length() && trimmed[i] == '.')
            {
                ++i;
                double scale = 0.1;
                while (i < trimmed.Length() && trimmed[i] >= '0' && trimmed[i] <= '9')
                {
                    value += (trimmed[i] - '0') * scale;
                    scale *= 0.1;
                    ++i;
                    digits = true;
                }
            }
            if (!digits) { return false; }
            if (i < trimmed.Length() && (trimmed[i] == 'e' || trimmed[i] == 'E'))
            {
                ++i;
                bool expNeg = false;
                if (i < trimmed.Length() && (trimmed[i] == '+' || trimmed[i] == '-'))
                {
                    expNeg = trimmed[i] == '-';
                    ++i;
                }
                int exponent = 0;
                bool expDigits = false;
                while (i < trimmed.Length() && trimmed[i] >= '0' && trimmed[i] <= '9')
                {
                    exponent = exponent * 10 + (trimmed[i] - '0');
                    ++i;
                    expDigits = true;
                }
                if (!expDigits) { return false; }
                for (int k = 0; k < exponent; ++k)
                {
                    value = expNeg ? value / 10.0 : value * 10.0;
                }
            }
            if (i != trimmed.Length()) { return false; }
            output = negative ? -value : value;
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
