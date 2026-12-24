// ASL/Formats/KnownHosts.h
// OpenSSH known_hosts 行
#ifndef ASL_FORMATS_KNOWNHOSTS_H
#define ASL_FORMATS_KNOWNHOSTS_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>known_hosts 条目。</summary>
    struct KnownHostEntry
    {
        /// <summary>主机模式串（逗号分隔，可能为哈希形式）。</summary>
        String Hosts;
        /// <summary>密钥类型（ssh-rsa 等）。</summary>
        String KeyType;
        /// <summary>Base64 密钥。</summary>
        String Key;
        /// <summary>注释。</summary>
        String Comment;
        /// <summary>是否带 @revoked / @cert-authority 标记。</summary>
        bool HasMarker = false;
    };

    /// <summary>known_hosts 解析器。</summary>
    class KnownHosts final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KnownHosts() = delete;
        /// <summary>解析全部有效行。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="entries">输出条目（先清空）。</param>
        /// <returns>条目个数。</returns>
        static SizeType Parse(StringView text, Collections::List<KnownHostEntry>& entries)
        {
            entries.Clear();
            entries.Reserve(text.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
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
                if (trimmed.Length() == 0 || trimmed.Data()[0] == '#') { continue; }
                KnownHostEntry entry;
                SizeType cursor = 0;
                if (trimmed.Data()[0] == '@')
                {
                    entry.HasMarker = true;
                    while (cursor < trimmed.Length() && trimmed.Data()[cursor] != ' ') { ++cursor; }
                }
                const StringView hostField = NextField(trimmed, cursor);
                const StringView typeField = NextField(trimmed, cursor);
                const StringView keyField = NextField(trimmed, cursor);
                if (hostField.Length() == 0 || typeField.Length() == 0 || keyField.Length() == 0)
                {
                    continue;
                }
                entry.Hosts = hostField.ToString();
                entry.KeyType = typeField.ToString();
                entry.Key = keyField.ToString();
                entry.Comment = trimmed.SubString(cursor).Trim().ToString();
                entries.PushBack(std::move(entry));
            }
            return entries.Count();
        }
        /// <summary>判断主机模式串是否匹配主机名。</summary>
        /// <param name="hosts">模式串（逗号分隔）。</param>
        /// <param name="host">主机名。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchesHost(StringView hosts, StringView host)
        {
            SizeType index = 0;
            while (index <= hosts.Length())
            {
                SizeType end = index;
                while (end < hosts.Length() && hosts.Data()[end] != ',') { ++end; }
                const StringView pattern = hosts.SubString(index, end - index);
                if (pattern == host) { return true; }
                if (pattern.Length() > 2 && pattern.Data()[0] == '[')
                {
                    SizeType close = 0;
                    while (close < pattern.Length() && pattern.Data()[close] != ']') { ++close; }
                    if (close < pattern.Length()
                        && pattern.SubString(1, close - 1) == host)
                    {
                        return true;
                    }
                }
                index = end + 1;
            }
            return false;
        }
    private:
        /// <summary>读取下一个以空格分隔的字段。</summary>
        /// <param name="text">文本。</param>
        /// <param name="cursor">游标（就地推进）。</param>
        /// <returns>字段视图。</returns>
        static StringView NextField(StringView text, SizeType& cursor) noexcept
        {
            while (cursor < text.Length() && text.Data()[cursor] == ' ') { ++cursor; }
            const SizeType begin = cursor;
            while (cursor < text.Length() && text.Data()[cursor] != ' ') { ++cursor; }
            return text.SubString(begin, cursor - begin);
        }
    };
}
#endif  // ASL_FORMATS_KNOWNHOSTS_H
