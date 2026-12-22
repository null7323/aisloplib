// ASL/Formats/MagnetLink.h
// magnet: 链接
#ifndef ASL_FORMATS_MAGNETLINK_H
#define ASL_FORMATS_MAGNETLINK_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>magnet 链接摘要。</summary>
    struct MagnetLink
    {
        /// <summary>是否带 xt=urn:btih。</summary>
        bool HasInfoHash = false;
        /// <summary>info hash（40 位十六进制或 Base32，原样保留）。</summary>
        String InfoHash;
        /// <summary>显示名（dn 参数）。</summary>
        String DisplayName;
        /// <summary>tracker 列表（tr 参数，可多次出现）。</summary>
        Collections::List<String> Trackers;

        /// <summary>解析 magnet 链接。</summary>
        /// <param name="text">链接文本。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(StringView text, MagnetLink& link)
        {
            link = MagnetLink();
            const StringView body = text.Trim();
            if (!body.StartsWith(StringView("magnet:?"))) { return false; }
            SizeType index = 8;
            while (index < body.Length())
            {
                SizeType end = index;
                while (end < body.Length() && body.Data()[end] != '&') { ++end; }
                const StringView pair = body.SubString(index, end - index);
                index = end + 1;
                const SizeType equals = pair.IndexOf(StringView("="));
                if (equals == InvalidIndex) { continue; }
                const StringView key = pair.SubString(0, equals);
                const StringView value = pair.SubString(equals + 1);
                if (key == StringView("dn"))
                {
                    link.DisplayName = value.ToString();
                }
                else if (key == StringView("tr"))
                {
                    link.Trackers.PushBack(value.ToString());
                }
                else if (key == StringView("xt"))
                {
                    if (value.StartsWith(StringView("urn:btih:")))
                    {
                        link.HasInfoHash = true;
                        link.InfoHash = value.SubString(9).ToString();
                    }
                }
            }
            return true;
        }
        /// <summary>info hash 是否为 40 位十六进制形式。</summary>
        /// <returns>是十六进制返回 true。</returns>
        [[nodiscard]] bool IsHexInfoHash() const
        {
            if (InfoHash.Length() != 40) { return false; }
            for (SizeType index = 0; index < 40; ++index)
            {
                const char ch = InfoHash[index];
                const bool hex = (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f')
                    || (ch >= 'A' && ch <= 'F');
                if (!hex) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_MAGNETLINK_H
