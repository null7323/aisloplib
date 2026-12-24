// ASL/Formats/PropertiesFile.h
// Java .properties 键值文件
#ifndef ASL_FORMATS_PROPERTIESFILE_H
#define ASL_FORMATS_PROPERTIESFILE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条属性。</summary>
    struct PropertyLine
    {
        /// <summary>键。</summary>
        String Key;
        /// <summary>值。</summary>
        String Value;
    };

    /// <summary>.properties 文件摘要。</summary>
    struct PropertiesFile
    {
        /// <summary>属性列表（按出现顺序）。</summary>
        Collections::List<PropertyLine> Entries;
    };

    /// <summary>.properties 解析器。</summary>
    /// <remarks>
    /// 键值分隔符可以是 '='、':'，也可以只有空白；'#' 与 '!' 开头是注释。
    /// 行尾反斜杠表示续行，续行的前导空白会被去掉。
    /// 转义序列（\n、\t、\\ 等）在这里展开，\uXXXX 保留原文以免依赖 UTF-16 解码。
    /// </remarks>
    class PropertiesFileParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PropertiesFileParser() = delete;
        /// <summary>解析属性文件。</summary>
        /// <param name="text">文本。</param>
        /// <param name="file">输出摘要。</param>
        /// <returns>属性条数。</returns>
        static SizeType Parse(StringView text, PropertiesFile& file)
        {
            PropertiesFile result;
            const Collections::List<StringView> lines = text.Split('\n');
            String pending;
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                StringView line = lines[index].TrimStart();
                if (pending.IsEmpty())
                {
                    if (line.IsEmpty() || line.Data()[0] == '#' || line.Data()[0] == '!')
                    {
                        continue;
                    }
                }
                const bool continued = line.Length() > 0 &&
                                       line.Data()[line.Length() - 1] == '\\';
                if (continued) { line = line.SubString(0, line.Length() - 1); }
                pending.Append(line);
                if (continued) { continue; }
                PropertyLine entry;
                if (!SplitLine(pending, entry))
                {
                    pending.Clear();
                    continue;
                }
                result.Entries.PushBack(std::move(entry));
                pending.Clear();
            }
            if (!pending.IsEmpty())
            {
                PropertyLine entry;
                if (SplitLine(pending, entry)) { result.Entries.PushBack(std::move(entry)); }
            }
            file = std::move(result);
            return file.Entries.Count();
        }
        /// <summary>按键查找值。</summary>
        /// <param name="file">摘要。</param>
        /// <param name="key">键。</param>
        /// <returns>值；缺失返回空串。</returns>
        [[nodiscard]] static String ValueOf(const PropertiesFile& file, StringView key)
        {
            for (SizeType index = 0; index < file.Entries.Count(); ++index)
            {
                if (file.Entries[index].Key == String(key)) { return file.Entries[index].Value; }
            }
            return String();
        }
    private:
        /// <summary>切分键值并展开转义。</summary>
        /// <param name="line">整行文本（已拼接续行）。</param>
        /// <param name="entry">输出属性。</param>
        /// <returns>切分成功返回 true。</returns>
        static bool SplitLine(const String& line, PropertyLine& entry)
        {
            const StringView view = line.SubView(0);
            SizeType split = StringView::NPos;
            for (SizeType index = 0; index < view.Length(); ++index)
            {
                const char value = view.Data()[index];
                if (value == '\\') { ++index; continue; }
                if (value == '=' || value == ':' || value == ' ' || value == '\t')
                {
                    split = index;
                    break;
                }
            }
            String key;
            String value;
            if (split == StringView::NPos)
            {
                key = line;
            }
            else
            {
                key = String(view.SubString(0, split));
                SizeType cursor = split;
                while (cursor < view.Length() &&
                       (view.Data()[cursor] == ' ' || view.Data()[cursor] == '\t'))
                {
                    ++cursor;
                }
                if (cursor < view.Length() &&
                    (view.Data()[cursor] == '=' || view.Data()[cursor] == ':'))
                {
                    ++cursor;
                }
                while (cursor < view.Length() &&
                       (view.Data()[cursor] == ' ' || view.Data()[cursor] == '\t'))
                {
                    ++cursor;
                }
                value = String(view.SubString(cursor));
            }
            if (key.IsEmpty()) { return false; }
            entry.Key = Unescape(key.SubView(0));
            entry.Value = Unescape(value.SubView(0));
            return true;
        }
        /// <summary>展开反斜杠转义。</summary>
        /// <param name="text">文本。</param>
        /// <returns>展开后的文本。</returns>
        static String Unescape(StringView text)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char value = text.Data()[index];
                if (value != '\\' || index + 1 >= text.Length())
                {
                    result.PushBack(value);
                    continue;
                }
                const char next = text.Data()[index + 1];
                ++index;
                switch (next)
                {
                    case 'n': result.PushBack('\n'); break;
                    case 't': result.PushBack('\t'); break;
                    case 'r': result.PushBack('\r'); break;
                    case 'f': result.PushBack('\f'); break;
                    default: result.PushBack(next); break;
                }
            }
            return result;
        }
    };
}
#endif  // ASL_FORMATS_PROPERTIESFILE_H
