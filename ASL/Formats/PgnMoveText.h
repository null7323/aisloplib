// ASL/Formats/PgnMoveText.h
// PGN 棋谱的标签行与着法文本
#ifndef ASL_FORMATS_PGNMOVETEXT_H
#define ASL_FORMATS_PGNMOVETEXT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PGN 棋谱摘要。</summary>
    struct PgnMoveTextInfo
    {
        /// <summary>Event 标签的值；没有该标签时为空。</summary>
        String EventName;
        /// <summary>标签行数（每行以 '[' 开头的标签对计一条）。</summary>
        SizeType TagCount = 0;
        /// <summary>着法数（按 "数字 + 点" 的着法编号统计）。</summary>
        SizeType MoveCount = 0;
    };

    /// <summary>PGN 棋谱解析器：标签行不作着法统计，避免把标签里的数字算成着法。</summary>
    class PgnMoveText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PgnMoveText() = delete;
        /// <summary>解析 PGN 文本。</summary>
        /// <param name="text">完整棋谱文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>至少识别到一个标签或一个着法编号时返回 true。</returns>
        static bool Parse(StringView text, PgnMoveTextInfo& info)
        {
            if (text.IsEmpty()) { return false; }
            PgnMoveTextInfo result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty()) { continue; }
                if (line[0] == '[')
                {
                    ++result.TagCount;
                    if (line.StartsWith(StringView("[Event")))
                    {
                        const StringView value = ReadQuoted(line);
                        if (!value.IsEmpty()) { result.EventName = String(value); }
                    }
                    continue;
                }
                result.MoveCount += CountMoveNumbers(line);
            }
            info = std::move(result);
            return info.TagCount > 0 || info.MoveCount > 0;
        }
        /// <summary>统计一段着法文本里的着法编号个数。</summary>
        /// <param name="line">着法文本行。</param>
        /// <returns>形如 1. 或 12... 的编号个数。</returns>
        static SizeType CountMoveNumbers(StringView line) noexcept
        {
            SizeType count = 0;
            SizeType index = 0;
            const SizeType lineLength = line.Length();
            while (index < lineLength)
            {
                if (line[index] < '0' || line[index] > '9')
                {
                    ++index;
                    continue;
                }
                while (index < line.Length() && line[index] >= '0' && line[index] <= '9') { ++index; }
                if (index < line.Length() && line[index] == '.')
                {
                    ++count;
                    while (index < line.Length() && line[index] == '.') { ++index; }
                }
            }
            return count;
        }
        /// <summary>读取标签行中第一个双引号对之间的文本。</summary>
        /// <param name="line">标签行。</param>
        /// <returns>引号内文本；缺失引号时返回空视图。</returns>
        static StringView ReadQuoted(StringView line) noexcept
        {
            const SizeType begin = line.IndexOf('"');
            if (begin == StringView::NPos) { return StringView(); }
            const SizeType end = line.IndexOf('"', begin + 1);
            if (end == StringView::NPos) { return StringView(); }
            return line.SubString(begin + 1, end - begin - 1);
        }
    };
}
#endif  // ASL_FORMATS_PGNMOVETEXT_H
