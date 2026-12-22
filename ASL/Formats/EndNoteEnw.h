// ASL/Formats/EndNoteEnw.h
// EndNote ENW 参考文献标签格式
#ifndef ASL_FORMATS_ENDNOTEENW_H
#define ASL_FORMATS_ENDNOTEENW_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ENW 摘要字段。</summary>
    struct EndNoteEnwInfo
    {
        /// <summary>文献类型（%0，如 Journal Article）。</summary>
        String Type;
        /// <summary>标题（%T）。</summary>
        String Title;
        /// <summary>全部作者（%A，可重复出现）。</summary>
        Collections::List<String> Authors;
        /// <summary>年份（%D）。</summary>
        String Year;
        /// <summary>期刊名（%J）。</summary>
        String Journal;
        /// <summary>DOI（%R）。</summary>
        String Doi;
    };

    /// <summary>EndNote ENW 解析器。</summary>
    /// <remarks>
    /// 每行形如 "%0 Journal Article"：百分号 + 单字符标签 + 空格 + 值。
    /// 同一标签可以重复出现（作者最常见），因此 %A 收进列表而不是覆盖。
    /// </remarks>
    class EndNoteEnw final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EndNoteEnw() = delete;

        /// <summary>解析 ENW 文本。</summary>
        /// <param name="text">ENW 文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>解析到的标签行条数；空文本返回 0。</returns>
        static SizeType Parse(StringView text, EndNoteEnwInfo& info)
        {
            EndNoteEnwInfo result;
            SizeType count = 0;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.Length() < 2 || line.Data()[0] != '%') { continue; }
                const char tag = line.Data()[1];
                const StringView value = line.SubString(2).Trim();
                ++count;
                if (tag == '0') { result.Type = String(value); }
                else if (tag == 'T') { result.Title = String(value); }
                else if (tag == 'A') { result.Authors.PushBack(String(value)); }
                else if (tag == 'D') { result.Year = String(value); }
                else if (tag == 'J') { result.Journal = String(value); }
                else if (tag == 'R') { result.Doi = String(value); }
            }
            info = std::move(result);
            return count;
        }

        /// <summary>判断首行是否是 "%0 类型" 形式。</summary>
        /// <param name="text">ENW 文本。</param>
        /// <returns>首行以 %0 开头返回 true。</returns>
        static bool HasTypeLine(StringView text) noexcept
        {
            const StringView first = text.TrimStart();
            return first.Length() >= 2 && first.Data()[0] == '%' && first.Data()[1] == '0';
        }

        /// <summary>判断摘要是否同时含类型与标题。</summary>
        /// <param name="info">摘要。</param>
        /// <returns>类型和标题都非空返回 true。</returns>
        [[nodiscard]] static bool IsComplete(const EndNoteEnwInfo& info) noexcept
        {
            return !info.Type.IsEmpty() && !info.Title.IsEmpty();
        }
    };
}
#endif  // ASL_FORMATS_ENDNOTEENW_H
