// ============================================================================
//  ASL/Formats/Clustal.h
//  Clustal 多序列比对读写
//
//    * 解析 CLUSTAL/MUSCLE 头与分块序列行（按 Id 顺序拼接）；
//    * 忽略保守性标记行、空行与注释；
//    * 写出规范 60 列分块；重复 Id/无序列/缺头报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_CLUSTAL_H
#define ASL_FORMATS_CLUSTAL_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>Clustal 比对序列。</summary>
    struct ClustalRecord final
    {
        /// <summary>序列标识。</summary>
        String Id;
        /// <summary>拼接后的序列文本（含 - 空位）。</summary>
        String Sequence;
    };

    /// <summary>Clustal 比对文档。</summary>
    struct ClustalDocument final
    {
        /// <summary>比对序列列表。</summary>
        Collections::List<ClustalRecord> Records;
    };

    /// <summary>Clustal 解析与写出。</summary>
    class Clustal final
    {
    public:
        /// <summary>解析 Clustal 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, ClustalDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            ClustalDocument document;
            SizeType start = 0;
            bool sawHeader = false;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                const StringView line(text.Data() + start, end - start);
                start = end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                                text[end + 1] == '\n'
                            ? end + 2
                            : (end < text.Length() ? end + 1 : text.Length());
                if (line.IsEmpty()) { continue; }
                if (!sawHeader)
                {
                    if (!line.StartsWith(StringView("CLUSTAL")) && !line.StartsWith(StringView("MUSCLE")) &&
                        !line.StartsWith(StringView("clustal")))
                    {
                        return Fail(error, "missing CLUSTAL header");
                    }
                    sawHeader = true;
                    continue;
                }
                if (line[0] == ' ' || line[0] == '\t') { continue; }
                const SizeType split = FindSpace(line);
                if (split == InvalidIndex) { return Fail(error, "missing sequence chunk"); }
                const StringView id = StringView(line.Data(), split).Trim();
                const StringView chunk = StringView(line.Data() + split + 1,
                                                    line.Length() - split - 1).Trim();
                if (id.IsEmpty() || chunk.IsEmpty()) { return Fail(error, "invalid alignment line"); }
                ClustalRecord* target = nullptr;
                for (ClustalRecord& record : document.Records)
                {
                    if (record.Id.Equals(id)) { target = &record; break; }
                }
                if (target == nullptr)
                {
                    ClustalRecord record;
                    record.Id = String(id);
                    document.Records.PushBack(std::move(record));
                    target = &document.Records[document.Records.Count() - 1];
                }
                target->Sequence.Append(chunk);
            }
            if (!sawHeader) { return Fail(error, "empty Clustal document"); }
            if (document.Records.Count() == 0) { return Fail(error, "no sequences"); }
            SizeType length = document.Records[0].Sequence.Length();
            for (const ClustalRecord& record : document.Records)
            {
                if (record.Sequence.Length() != length)
                {
                    return Fail(error, "sequence length mismatch");
                }
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Clustal 文本（每块 60 列）。</summary>
        /// <param name="document">比对文档。</param>
        /// <returns>Clustal 文本；记录非法或长度不一致时返回空串。</returns>
        [[nodiscard]] static String Write(const ClustalDocument& document)
        {
            if (document.Records.Count() == 0) { return String(); }
            const SizeType length = document.Records[0].Sequence.Length();
            SizeType idWidth = 0;
            for (const ClustalRecord& record : document.Records)
            {
                if (record.Id.IsEmpty() || record.Sequence.Length() != length) { return String(); }
                if (record.Id.Length() > idWidth) { idWidth = record.Id.Length(); }
            }
            String output("CLUSTAL W (1.83) multiple sequence alignment\n\n");
            for (SizeType offset = 0; offset < length; offset += 60)
            {
                const SizeType count = length - offset < 60 ? length - offset : 60;
                for (const ClustalRecord& record : document.Records)
                {
                    output.Append(record.Id);
                    for (SizeType i = record.Id.Length(); i < idWidth + 2; ++i)
                    {
                        output.PushBack(' ');
                    }
                    output.Append(StringView(record.Sequence.Data() + offset, count));
                    output.PushBack('\n');
                }
                output.PushBack('\n');
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static SizeType FindSpace(StringView line)
        {
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == ' ' || line[i] == '\t') { return i; }
            }
            return InvalidIndex;
        }
    };
}  // namespace ASL::Formats
#endif
