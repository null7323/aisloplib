// ASL/Formats/NetscapeCookies.h
// Netscape 格式 cookie 文件
#ifndef ASL_FORMATS_NETSCAPECOOKIES_H
#define ASL_FORMATS_NETSCAPECOOKIES_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 cookie 记录。</summary>
    struct CookieRecord
    {
        /// <summary>域。</summary>
        String Domain;
        /// <summary>是否仅对该域生效（TRUE/FALSE）。</summary>
        bool HostOnly = false;
        /// <summary>路径。</summary>
        String Path;
        /// <summary>是否仅 HTTPS。</summary>
        bool Secure = false;
        /// <summary>过期时间（Unix 秒）。</summary>
        Int64 Expires = 0;
        /// <summary>名称。</summary>
        String Name;
        /// <summary>值。</summary>
        String Value;
        /// <summary>是否带 HttpOnly 前缀。</summary>
        bool HttpOnly = false;
    };

    /// <summary>Netscape cookie 文件解析器。</summary>
    /// <remarks>
    /// 每行七个制表符分隔字段；以 #HttpOnly_ 开头的行不是注释，
    /// 而是带 HttpOnly 标记的记录，去前缀后照常解析。
    /// 用制表符而不是空格分隔，是因为值里可能含空格。
    /// </remarks>
    class NetscapeCookies final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NetscapeCookies() = delete;
        /// <summary>解析 cookie 文件。</summary>
        /// <param name="text">文本。</param>
        /// <param name="cookies">输出记录列表。</param>
        /// <returns>记录条数。</returns>
        static SizeType Parse(StringView text, Collections::List<CookieRecord>& cookies)
        {
            Collections::List<CookieRecord> result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                StringView line = lines[index];
                if (!line.IsEmpty() && line.Data()[line.Length() - 1] == '\r')
                {
                    line = line.SubString(0, line.Length() - 1);
                }
                bool httpOnly = false;
                if (line.StartsWith(StringView("#HttpOnly_")))
                {
                    httpOnly = true;
                    line = line.SubString(10);
                }
                else if (line.IsEmpty() || line.Data()[0] == '#')
                {
                    continue;
                }
                const Collections::List<StringView> fields = line.Split('\t');
                if (fields.Count() < 7) { continue; }
                CookieRecord record;
                record.HttpOnly = httpOnly;
                record.Domain = String(fields[0].Trim());
                record.HostOnly = fields[1].Trim() == StringView("FALSE");
                record.Path = String(fields[2].Trim());
                record.Secure = fields[3].Trim() == StringView("TRUE");
                record.Expires = ParseInt(fields[4]);
                record.Name = String(fields[5].Trim());
                record.Value = String(fields[6]);
                result.PushBack(std::move(record));
            }
            cookies = std::move(result);
            return cookies.Count();
        }
        /// <summary>按名称查找 cookie。</summary>
        /// <param name="cookies">记录列表。</param>
        /// <param name="name">名称。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const CookieRecord* Find(const Collections::List<CookieRecord>& cookies,
                                                      StringView name)
        {
            for (SizeType index = 0; index < cookies.Count(); ++index)
            {
                if (cookies[index].Name == String(name)) { return &cookies[index]; }
            }
            return nullptr;
        }
    private:
        /// <summary>解析整数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>整数值。</returns>
        static Int64 ParseInt(StringView text) noexcept
        {
            const StringView trimmed = text.Trim();
            bool negative = false;
            Int64 value = 0;
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                const char ch = trimmed.Data()[index];
                if (ch == '-' && index == 0) { negative = true; continue; }
                if (ch < '0' || ch > '9') { continue; }
                value = value * 10 + static_cast<Int64>(ch - '0');
            }
            return negative ? -value : value;
        }
    };
}
#endif  // ASL_FORMATS_NETSCAPECOOKIES_H
