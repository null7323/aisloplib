// ASL/Formats/HlsPlaylist.h
// HLS 媒体播放列表
#ifndef ASL_FORMATS_HLSPLAYLIST_H
#define ASL_FORMATS_HLSPLAYLIST_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>HLS 分片。</summary>
    struct HlsSegment
    {
        /// <summary>分片地址。</summary>
        String Uri;
        /// <summary>时长（秒）。</summary>
        Float64 Duration = 0.0;
        /// <summary>是否为不连续序列的起点。</summary>
        bool Discontinuity = false;
    };

    /// <summary>HLS 媒体播放列表摘要。</summary>
    struct HlsMediaPlaylist
    {
        /// <summary>是否以 #EXTM3U 开头。</summary>
        bool HasHeader = false;
        /// <summary>EXT-X-VERSION。</summary>
        UInt32 Version = 0;
        /// <summary>EXT-X-TARGETDURATION（秒）。</summary>
        UInt32 TargetDuration = 0;
        /// <summary>EXT-X-MEDIA-SEQUENCE。</summary>
        UInt64 MediaSequence = 0;
        /// <summary>是否为点播（存在 EXT-X-ENDLIST）。</summary>
        bool HasEndList = false;
        /// <summary>分片列表。</summary>
        Collections::List<HlsSegment> Segments;
    };

    /// <summary>HLS 媒体播放列表解析器。</summary>
    /// <remarks>
    /// #EXTINF 行给出时长（秒，可带小数）与可选标题，紧随其后的地址行
    /// 才是分片 URI；#EXT-X-DISCONTINUITY 标记会作用到下一个分片上。
    /// 主播放列表（含 EXT-X-STREAM-INF）在这里按普通行忽略，只统计分片。
    /// </remarks>
    class HlsPlaylist final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HlsPlaylist() = delete;
        /// <summary>解析播放列表。</summary>
        /// <param name="text">M3U8 文本。</param>
        /// <param name="playlist">输出摘要。</param>
        /// <returns>分片条数。</returns>
        static SizeType Parse(StringView text, HlsMediaPlaylist& playlist)
        {
            HlsMediaPlaylist result;
            Float64 pendingDuration = 0.0;
            bool pendingDiscontinuity = false;
            bool hasPending = false;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty()) { continue; }
                if (line.StartsWith(StringView("#EXTM3U")))
                {
                    result.HasHeader = true;
                }
                else if (line.StartsWith(StringView("#EXT-X-VERSION:")))
                {
                    result.Version = static_cast<UInt32>(ParseNumber(line.SubString(15)));
                }
                else if (line.StartsWith(StringView("#EXT-X-TARGETDURATION:")))
                {
                    result.TargetDuration = static_cast<UInt32>(ParseNumber(line.SubString(22)));
                }
                else if (line.StartsWith(StringView("#EXT-X-MEDIA-SEQUENCE:")))
                {
                    result.MediaSequence = ParseNumber(line.SubString(22));
                }
                else if (line.StartsWith(StringView("#EXT-X-DISCONTINUITY")))
                {
                    pendingDiscontinuity = true;
                }
                else if (line.StartsWith(StringView("#EXT-X-ENDLIST")))
                {
                    result.HasEndList = true;
                }
                else if (line.StartsWith(StringView("#EXTINF:")))
                {
                    const StringView body = line.SubString(8);
                    const SizeType comma = body.IndexOf(',');
                    pendingDuration = ParseDouble(comma == StringView::NPos
                                                     ? body
                                                     : body.SubString(0, comma));
                    hasPending = true;
                }
                else if (line.Data()[0] != '#')
                {
                    HlsSegment segment;
                    segment.Uri = String(line);
                    segment.Duration = hasPending ? pendingDuration : 0.0;
                    segment.Discontinuity = pendingDiscontinuity;
                    result.Segments.PushBack(std::move(segment));
                    pendingDuration = 0.0;
                    pendingDiscontinuity = false;
                    hasPending = false;
                }
            }
            playlist = std::move(result);
            return playlist.Segments.Count();
        }
    private:
        /// <summary>解析无符号数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值。</returns>
        static UInt64 ParseNumber(StringView text) noexcept
        {
            const StringView trimmed = text.Trim();
            UInt64 value = 0;
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                const char ch = trimmed.Data()[index];
                if (ch < '0' || ch > '9') { continue; }
                value = value * 10 + static_cast<UInt64>(ch - '0');
            }
            return value;
        }
        /// <summary>解析时长（整数与小数部分）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>秒数。</returns>
        static Float64 ParseDouble(StringView text) noexcept
        {
            const StringView trimmed = text.Trim();
            Float64 value = 0.0;
            Float64 scale = 0.1;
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
                if (!afterPoint) { value = value * 10.0 + static_cast<Float64>(ch - '0'); }
                else
                {
                    value += static_cast<Float64>(ch - '0') * scale;
                    scale *= 0.1;
                }
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_HLSPLAYLIST_H
