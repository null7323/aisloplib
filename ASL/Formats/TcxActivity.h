// ASL/Formats/TcxActivity.h
// TCX 训练数据摘要
#ifndef ASL_FORMATS_TCXACTIVITY_H
#define ASL_FORMATS_TCXACTIVITY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>TCX 活动摘要。</summary>
    struct TcxActivityInfo
    {
        /// <summary>运动类型（Activity 元素的 Sport 属性，如 Running）。</summary>
        String Sport;
        /// <summary>Trackpoint 元素个数。</summary>
        SizeType TrackpointCount = 0;
        /// <summary>总时长秒数（TotalTimeSeconds 元素文本）。</summary>
        String TotalTimeSeconds;
        /// <summary>总距离米数（DistanceMeters 元素文本）。</summary>
        String DistanceMeters;
        /// <summary>Lap 元素个数。</summary>
        SizeType LapCount = 0;
    };

    /// <summary>TCX 训练数据解析器。</summary>
    /// <remarks>
    /// TCX（Training Center XML）是 Garmin 的训练记录格式：Activities 下每个
    /// Activity 带 Sport 属性，内含若干 Lap，Lap 里有 TotalTimeSeconds、
    /// DistanceMeters 与由 Trackpoint 组成的 Track。本类用字符串扫描取这些
    /// 摘要，逐点的心率、经纬度、时间戳不解析。
    /// </remarks>
    class TcxActivity final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TcxActivity() = delete;
        /// <summary>解析 TCX 摘要。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>含 Activities 根元素返回 true。</returns>
        static bool Parse(StringView text, TcxActivityInfo& info)
        {
            if (!IsValid(text)) { return false; }
            TcxActivityInfo result;
            result.Sport = Attribute(text, StringView("Sport"));
            result.TrackpointCount = CountTag(text, StringView("<Trackpoint"));
            result.LapCount = CountTag(text, StringView("<Lap"));
            result.TotalTimeSeconds = ElementText(text, StringView("<TotalTimeSeconds>"),
                                                  StringView("</TotalTimeSeconds>"));
            result.DistanceMeters = ElementText(text, StringView("<DistanceMeters>"),
                                                StringView("</DistanceMeters>"));
            info = std::move(result);
            return true;
        }
        /// <summary>粗略判断是否为 TCX 文档。</summary>
        /// <param name="text">文档全文。</param>
        /// <returns>含 Activities 元素返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            return text.Contains(StringView("<Activities"));
        }
        /// <summary>判断是否带距离。</summary>
        /// <param name="info">摘要。</param>
        /// <returns>距离字段非空返回 true。</returns>
        [[nodiscard]] static bool HasDistance(const TcxActivityInfo& info) noexcept
        {
            return !info.DistanceMeters.IsEmpty();
        }
    private:
        /// <summary>取元素文本。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="open">开始标签。</param>
        /// <param name="close">结束标签。</param>
        /// <returns>文本；缺失返回空串。</returns>
        static String ElementText(StringView text, StringView open, StringView close)
        {
            const SizeType start = text.IndexOf(open);
            if (start == StringView::NPos) { return String(); }
            const SizeType contentStart = start + open.Length();
            const SizeType end = text.IndexOf(close, contentStart);
            if (end == StringView::NPos) { return String(); }
            return String(text.SubView(contentStart, end - contentStart).Trim());
        }
        /// <summary>统计标签出现次数。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="tag">标签前缀。</param>
        /// <returns>出现次数。</returns>
        static SizeType CountTag(StringView text, StringView tag) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                const SizeType found = text.IndexOf(tag, start);
                if (found == StringView::NPos) { break; }
                ++count;
                start = found + tag.Length();
            }
            return count;
        }
        /// <summary>取第一个双引号包裹的属性值。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="name">属性名。</param>
        /// <returns>属性值；缺失返回空串。</returns>
        static String Attribute(StringView text, StringView name)
        {
            const SizeType pos = text.IndexOf(name);
            if (pos == StringView::NPos) { return String(); }
            const SizeType quote = text.IndexOf('"', pos + name.Length());
            if (quote == StringView::NPos) { return String(); }
            const SizeType close = text.IndexOf('"', quote + 1);
            if (close == StringView::NPos) { return String(); }
            return String(text.SubView(quote + 1, close - quote - 1));
        }
    };
}
#endif  // ASL_FORMATS_TCXACTIVITY_H
