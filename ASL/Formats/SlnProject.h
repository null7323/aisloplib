// ASL/Formats/SlnProject.h
// Visual Studio 解决方案（.sln）
#ifndef ASL_FORMATS_SLNPROJECT_H
#define ASL_FORMATS_SLNPROJECT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>.sln 中的工程条目。</summary>
    struct SlnProjectEntry
    {
        /// <summary>工程类型 GUID（不带花括号）。</summary>
        String TypeGuid;
        /// <summary>工程名。</summary>
        String Name;
        /// <summary>工程文件相对路径。</summary>
        String Path;
        /// <summary>工程 GUID（不带花括号）。</summary>
        String Guid;
    };

    /// <summary>.sln 解析器。</summary>
    class SlnProject final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SlnProject() = delete;
        /// <summary>提取工程条目与版本行。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="projects">输出工程（先清空）。</param>
        /// <param name="formatVersion">输出版本行（可为空指针）。</param>
        /// <returns>工程个数。</returns>
        static SizeType Parse(StringView text, Collections::List<SlnProjectEntry>& projects,
                              String* formatVersion = nullptr)
        {
            projects.Clear();
            projects.Reserve(text.Length());
            if (formatVersion != nullptr) { formatVersion->Clear(); }
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n'
                       && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin);
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                const StringView trimmed = line.Trim();
                if (trimmed.StartsWith(StringView("Project(")))
                {
                    SlnProjectEntry entry;
                    SizeType cursor = 0;
                    if (ExtractQuoted(trimmed, cursor, entry.TypeGuid)
                        && ExtractQuoted(trimmed, cursor, entry.Name)
                        && ExtractQuoted(trimmed, cursor, entry.Path)
                        && ExtractQuoted(trimmed, cursor, entry.Guid))
                    {
                        projects.PushBack(std::move(entry));
                    }
                }
                else if (formatVersion != nullptr
                         && trimmed.StartsWith(StringView("Microsoft Visual Studio Solution File")))
                {
                    *formatVersion = trimmed.ToString();
                }
            }
            return projects.Count();
        }
        /// <summary>按扩展名统计工程个数。</summary>
        /// <param name="projects">工程列表。</param>
        /// <param name="extension">扩展名（不含点，大小写不敏感）。</param>
        /// <returns>个数。</returns>
        static SizeType CountByExtension(const Collections::List<SlnProjectEntry>& projects,
                                         StringView extension)
        {
            SizeType total = 0;
            for (SizeType index = 0; index < projects.Count(); ++index)
            {
                const String& path = projects[index].Path;
                SizeType dot = InvalidIndex;
                for (SizeType i = path.Length(); i > 0; --i)
                {
                    if (path[i - 1] == '.')
                    {
                        dot = i - 1;
                        break;
                    }
                }
                if (dot == InvalidIndex) { continue; }
                const StringView suffix(path.Data() + dot + 1, path.Length() - dot - 1);
                if (suffix.Length() == extension.Length()
                    && EqualsIgnoreCase(suffix, extension))
                {
                    ++total;
                }
            }
            return total;
        }
    private:
        /// <summary>从 cursor 起提取下一个双引号字段。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="cursor">游标（就地推进）。</param>
        /// <param name="value">输出字段。</param>
        /// <returns>成功返回 true。</returns>
        static bool ExtractQuoted(StringView line, SizeType& cursor, String& value)
        {
            const StringView rest = line.SubString(cursor);
            const SizeType open = rest.IndexOf(StringView("\""));
            if (open == InvalidIndex) { return false; }
            const StringView afterOpen = rest.SubString(open + 1);
            const SizeType close = afterOpen.IndexOf(StringView("\""));
            if (close == InvalidIndex) { return false; }
            value = afterOpen.SubString(0, close).ToString();
            cursor += open + close + 2;
            return true;
        }
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相同返回 true。</returns>
        static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left.Data()[index];
                char b = right.Data()[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_SLNPROJECT_H
