// ASL/Formats/PlsPlaylist.h
// PLS 播放列表
#ifndef ASL_FORMATS_PLSPLAYLIST_H
#define ASL_FORMATS_PLSPLAYLIST_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PLS 条目。</summary>
    struct PlsTrack
    {
        /// <summary>媒体地址（FileN）。</summary>
        String File;
        /// <summary>标题（TitleN）。</summary>
        String Title;
        /// <summary>时长秒数（LengthN），-1 表示未知。</summary>
        Int64 Length = -1;
    };

    /// <summary>PLS 播放列表摘要。</summary>
    struct PlsTrackList
    {
        /// <summary>声明的条目总数（NumberOfEntries），0 表示未声明。</summary>
        SizeType DeclaredCount = 0;
        /// <summary>条目列表。</summary>
        Collections::List<PlsTrack> Entries;
    };

    /// <summary>PLS 播放列表解析器。</summary>
    /// <remarks>
    /// PLS 是 INI 风格：键名后缀是条目序号，FileN / TitleN / LengthN 需要按序号
    /// 归并到同一条目。序号可能不连续，因此用"序号到条目下标"的线性查找归并，
    /// 条目数量通常在几十条以内，线性查找比建表更省。
    /// </remarks>
    class PlsPlaylistParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PlsPlaylistParser() = delete;
        /// <summary>解析 PLS 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="playlist">输出摘要。</param>
        /// <returns>条目条数。</returns>
        static SizeType Parse(StringView text, PlsTrackList& playlist)
        {
            PlsTrackList result;
            Collections::List<SizeType> order;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty() || line.Data()[0] == '[' || line.Data()[0] == ';')
                {
                    continue;
                }
                const SizeType equals = line.IndexOf('=');
                if (equals == StringView::NPos) { continue; }
                const StringView key = line.SubString(0, equals).Trim();
                const StringView value = line.SubString(equals + 1).Trim();
                if (key == StringView("NumberOfEntries"))
                {
                    result.DeclaredCount = static_cast<SizeType>(ParseInt(value));
                    continue;
                }
                StringView prefix = key;
                while (prefix.Length() > 0 && prefix.Data()[prefix.Length() - 1] >= '0' &&
                       prefix.Data()[prefix.Length() - 1] <= '9')
                {
                    prefix = prefix.SubString(0, prefix.Length() - 1);
                }
                SizeType number = 0;
                for (SizeType cursor = prefix.Length(); cursor < key.Length(); ++cursor)
                {
                    number = number * 10 +
                             static_cast<SizeType>(key.Data()[cursor] - '0');
                }
                if (number == 0) { continue; }
                SizeType slot = order.Count();
                for (SizeType cursor = 0; cursor < order.Count(); ++cursor)
                {
                    if (order[cursor] == number)
                    {
                        slot = cursor;
                        break;
                    }
                }
                if (slot == order.Count())
                {
                    order.PushBack(number);
                    result.Entries.PushBack(PlsTrack());
                }
                PlsTrack& entry = result.Entries[slot];
                if (prefix == StringView("File")) { entry.File = String(value); }
                else if (prefix == StringView("Title")) { entry.Title = String(value); }
                else if (prefix == StringView("Length")) { entry.Length = ParseInt(value); }
            }
            playlist = std::move(result);
            return playlist.Entries.Count();
        }
    private:
        /// <summary>解析整数字本。</summary>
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
#endif  // ASL_FORMATS_PLSPLAYLIST_H
