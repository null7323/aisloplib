// ASL/Formats/GenBankFlat.h
// GenBank 平文件（LOCUS / FEATURES / ORIGIN）
#ifndef ASL_FORMATS_GENBANKFLAT_H
#define ASL_FORMATS_GENBANKFLAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>GenBank 记录。</summary>
    struct GenBankRecord
    {
        /// <summary>LOCUS 行首字段（序列标识）。</summary>
        String Locus;
        /// <summary>序列长度（LOCUS 行第二字段）。</summary>
        SizeType Length = 0;
        /// <summary>ACCESSION 行内容。</summary>
        String Accession;
        /// <summary>VERSION 行内容。</summary>
        String Version;
        /// <summary>DEFINITION 行内容（多行拼接）。</summary>
        String Definition;
        /// <summary>ORGANISM 行内容。</summary>
        String Organism;
        /// <summary>ORIGIN 段拼出的序列（小写字母转大写，去掉数字与空白）。</summary>
        String Sequence;
        /// <summary>FEATURES 段的原始行数。</summary>
        SizeType FeatureLines = 0;
    };

    /// <summary>GenBank 平文件解析器。</summary>
    class GenBankFlat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GenBankFlat() = delete;
        /// <summary>解析第一条 GenBank 记录。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="record">输出记录；失败时保持原值。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, GenBankRecord& record, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            GenBankRecord parsed;
            bool inOrigin = false;
            bool sawLocus = false;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                SizeType end = index;
                while (end < text.Length() && text.Data()[end] != '\n' && text.Data()[end] != '\r')
                {
                    ++end;
                }
                const StringView line = text.SubString(index, end - index);
                index = end;
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                if (line.Length() == 0) { continue; }
                if (inOrigin)
                {
                    if (line.StartsWith(StringView("//"))) { break; }
                    AppendSequence(line, parsed.Sequence);
                    continue;
                }
                const StringView key = line.SubString(0, line.Length() < 5 ? line.Length() : 5);
                if (key == StringView("LOCUS"))
                {
                    sawLocus = true;
                    const StringView body = line.SubString(5).Trim();
                    SizeType space = 0;
                    while (space < body.Length() && body.Data()[space] != ' ') { ++space; }
                    parsed.Locus = String(body.SubString(0, space));
                    const StringView rest = body.SubString(space).Trim();
                    SizeType digits = 0;
                    UInt64 lengthValue = 0;
                    while (digits < rest.Length() && rest.Data()[digits] >= '0'
                           && rest.Data()[digits] <= '9')
                    {
                        lengthValue = lengthValue * 10 + static_cast<UInt64>(rest.Data()[digits] - '0');
                        ++digits;
                    }
                    parsed.Length = static_cast<SizeType>(lengthValue);
                }
                else if (key == StringView("ACCES")) { parsed.Accession = line.SubString(12).Trim().ToString(); }
                else if (key == StringView("VERSI")) { parsed.Version = line.SubString(12).Trim().ToString(); }
                else if (key == StringView("DEFIN")) { parsed.Definition = line.SubString(12).Trim().ToString(); }
                else if (key == StringView("ORGAN")) { parsed.Organism = line.SubString(12).Trim().ToString(); }
                else if (key == StringView("ORIGI")) { inOrigin = true; }
                else if (key == StringView("FEATU")) { ++parsed.FeatureLines; }
                else if (line.StartsWith(StringView("     ")) && parsed.Definition.Length() > 0
                         && parsed.FeatureLines == 0)
                {
                    parsed.Definition.Append(StringView(" "));
                    parsed.Definition.Append(line.SubString(5).Trim());
                }
            }
            if (!sawLocus)
            {
                if (error != nullptr) { *error = String("缺少 LOCUS 行"); }
                return false;
            }
            record = std::move(parsed);
            return true;
        }
        /// <summary>统计文本中的记录条数（按 LOCUS 行计数）。</summary>
        /// <param name="text">文件文本。</param>
        /// <returns>记录条数。</returns>
        [[nodiscard]] static SizeType RecordCount(StringView text)
        {
            SizeType total = 0;
            SizeType index = 0;
            while (index + 5 <= text.Length())
            {
                if (text.Data()[index] == 'L' && text.SubString(index, 5) == StringView("LOCUS"))
                {
                    ++total;
                }
                ++index;
            }
            return total;
        }
    private:
        /// <summary>把 ORIGIN 行中的碱基追加到序列（跳过数字与空白）。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="sequence">输出序列。</param>
        static void AppendSequence(StringView line, String& sequence)
        {
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                char ch = line.Data()[i];
                if (ch >= 'a' && ch <= 'z') { ch = static_cast<char>(ch - 'a' + 'A'); }
                if (ch >= 'A' && ch <= 'Z') { sequence.PushBack(ch); }
            }
        }
    };
}
#endif  // ASL_FORMATS_GENBANKFLAT_H
