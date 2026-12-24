// ASL/Formats/SwissProtFlat.h
// UniProt / Swiss-Prot 平文件
#ifndef ASL_FORMATS_SWISSPROTFLAT_H
#define ASL_FORMATS_SWISSPROTFLAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>UniProt 记录。</summary>
    struct SwissProtRecord
    {
        /// <summary>ID 行第一个字段（条目名）。</summary>
        String Identifier;
        /// <summary>ID 行状态（Reviewed / Unreviewed）。</summary>
        String Status;
        /// <summary>AC 行主登录号。</summary>
        String Accession;
        /// <summary>DE 行描述（多行拼接）。</summary>
        String Description;
        /// <summary>OS 行物种（多行拼接）。</summary>
        String Organism;
        /// <summary>GN 行基因名。</summary>
        String GeneName;
        /// <summary>SQ 声明的序列长度。</summary>
        SizeType DeclaredLength = 0;
        /// <summary>序列（去掉空白与数字后的大写字母）。</summary>
        String Sequence;
    };

    /// <summary>UniProt 平文件解析器。</summary>
    class SwissProtFlat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SwissProtFlat() = delete;
        /// <summary>解析第一条记录。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="record">输出记录。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, SwissProtRecord& record, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SwissProtRecord parsed;
            bool inSequence = false;
            bool sawIdentifier = false;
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
                if (line.Length() < 2) { continue; }
                const StringView key = line.SubString(0, 2);
                if (inSequence)
                {
                    if (line.StartsWith(StringView("//"))) { break; }
                    AppendLetters(line, parsed.Sequence);
                    continue;
                }
                const StringView body = line.Length() > 5 ? line.SubString(5).Trim() : StringView();
                if (key == StringView("ID"))
                {
                    sawIdentifier = true;
                    SizeType space = 0;
                    while (space < body.Length() && body.Data()[space] != ' ') { ++space; }
                    parsed.Identifier = String(body.SubString(0, space));
                    const StringView rest = body.SubString(space).Trim();
                    SizeType second = 0;
                    while (second < rest.Length() && rest.Data()[second] != ' ') { ++second; }
                    parsed.Status = String(rest.SubString(0, second));
                }
                else if (key == StringView("AC"))
                {
                    if (parsed.Accession.IsEmpty())
                    {
                        SizeType semicolon = 0;
                        while (semicolon < body.Length() && body.Data()[semicolon] != ';')
                        {
                            ++semicolon;
                        }
                        parsed.Accession = String(body.SubString(0, semicolon).Trim());
                    }
                }
                else if (key == StringView("DE")) { AppendField(parsed.Description, body); }
                else if (key == StringView("OS")) { AppendField(parsed.Organism, body); }
                else if (key == StringView("GN"))
                {
                    SizeType stop = 0;
                    while (stop < body.Length() && body.Data()[stop] != ' ' && body.Data()[stop] != ';')
                    {
                        ++stop;
                    }
                    if (parsed.GeneName.IsEmpty()) { parsed.GeneName = String(body.SubString(0, stop)); }
                }
                else if (key == StringView("SQ"))
                {
                    inSequence = true;
                    // SQ 行形如 "SEQUENCE   100 AA;"，长度是其中第一段数字。
                    SizeType digits = 0;
                    while (digits < body.Length() && (body.Data()[digits] < '0'
                                                     || body.Data()[digits] > '9'))
                    {
                        ++digits;
                    }
                    UInt64 value = 0;
                    while (digits < body.Length() && body.Data()[digits] >= '0'
                           && body.Data()[digits] <= '9')
                    {
                        value = value * 10 + static_cast<UInt64>(body.Data()[digits] - '0');
                        ++digits;
                    }
                    parsed.DeclaredLength = static_cast<SizeType>(value);
                }
            }
            if (!sawIdentifier)
            {
                if (error != nullptr) { *error = String("缺少 ID 行"); }
                return false;
            }
            record = std::move(parsed);
            return true;
        }
        /// <summary>判断序列长度是否与 SQ 声明一致。</summary>
        /// <param name="record">记录。</param>
        /// <returns>一致或未声明返回 true。</returns>
        [[nodiscard]] static bool IsLengthConsistent(const SwissProtRecord& record)
        {
            return record.DeclaredLength == 0 || record.Sequence.Length() == record.DeclaredLength;
        }
    private:
        /// <summary>追加字段文本（以空格分隔）。</summary>
        /// <param name="target">目标字符串。</param>
        /// <param name="text">新片段。</param>
        static void AppendField(String& target, StringView text)
        {
            if (!target.IsEmpty()) { target.Append(StringView(" ")); }
            target.Append(text);
        }
        /// <summary>追加序列字母。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="sequence">输出序列。</param>
        static void AppendLetters(StringView line, String& sequence)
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
#endif  // ASL_FORMATS_SWISSPROTFLAT_H
