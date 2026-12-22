// ASL/Formats/PlaylistM3u.h
// M3U/M3U8 播放列表
#ifndef ASL_FORMATS_PLAYLISTM3U_H
#define ASL_FORMATS_PLAYLISTM3U_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>M3U 条目。</summary>
    struct M3uTrack
    {
        /// <summary>标题（EXTINF 逗号之后的部分）。</summary>
        String Title;
        /// <summary>媒体地址。</summary>
        String Url;
        /// <summary>时长（毫秒），0 表示未声明。</summary>
        Int64 DurationMilliseconds = 0;
    };

    /// <summary>M3U 播放列表摘要。</summary>
    struct M3uTrackList
    {
        /// <summary>是否带 #EXTM3U 头。</summary>
        bool HasHeader = false;
        /// <summary>条目列表。</summary>
        Collections::List<M3uTrack> Entries;
    };

    /// <summary>M3U 播放列表解析器。</summary>
    /// <remarks>
    /// #EXTINF 行给出时长与标题，紧随其后的非注释行才是地址；
    /// 没有 EXTINF 的裸地址也算一个无标题条目。时长写成秒（可带小数），
    /// 这里按毫秒保存整数部分，避免浮点舍入。
    /// </remarks>
    class PlaylistM3u final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PlaylistM3u() = delete;
        /// <summary>解析 M3U 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="playlist">输出摘要。</param>
        /// <returns>条目条数。</returns>
        static SizeType Parse(StringView text, M3uTrackList& playlist)
        {
            M3uTrackList result;
            M3uTrack pending;
            bool hasPending = false;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty()) { continue; }
                if (line == StringView("#EXTM3U"))
                {
                    result.HasHeader = true;
                    continue;
                }
                if (line.StartsWith(StringView("#EXTINF:")))
                {
                    const StringView body = line.SubString(8);
                    const SizeType comma = body.IndexOf(',');
                    pending = M3uTrack();
                    if (comma != StringView::NPos)
                    {
                        pending.DurationMilliseconds = ParseMilliseconds(body.SubString(0, comma));
                        pending.Title = String(body.SubString(comma + 1).Trim());
                    }
                    else
                    {
                        pending.DurationMilliseconds = ParseMilliseconds(body);
                    }
                    hasPending = true;
                    continue;
                }
                if (line.Data()[0] == '#') { continue; }
                M3uTrack entry = hasPending ? pending : M3uTrack();
                entry.Url = String(line);
                result.Entries.PushBack(std::move(entry));
                pending = M3uTrack();
                hasPending = false;
            }
            playlist = std::move(result);
            return playlist.Entries.Count();
        }
    private:
        /// <summary>把秒数文本换算成毫秒。</summary>
        /// <param name="text">文本。</param>
        /// <returns>毫秒数。</returns>
        static Int64 ParseMilliseconds(StringView text) noexcept
        {
            const StringView trimmed = text.Trim();
            Int64 seconds = 0;
            Int64 fraction = 0;
            Int64 scale = 1;
            bool afterPoint = false;
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                const char ch = trimmed.Data()[index];
                if (ch == '.')
                {
                    afterPoint = true;
                    continue;
                }
                if (ch < '0' || ch > '9') { continue; }
                if (!afterPoint)
                {
                    seconds = seconds * 10 + static_cast<Int64>(ch - '0');
                }
                else if (scale < 1000)
                {
                    fraction = fraction * 10 + static_cast<Int64>(ch - '0');
                    scale *= 10;
                }
            }
            return seconds * 1000 + fraction * (1000 / scale);
        }
    };
}
#endif  // ASL_FORMATS_PLAYLISTM3U_H
