// ASL/Formats/MqttTopicMatch.h
// MQTT 主题过滤器匹配（+ 单层 / # 多层）
#ifndef ASL_FORMATS_MQTTTOPICMATCH_H
#define ASL_FORMATS_MQTTTOPICMATCH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>MQTT 主题过滤器信息。</summary>
    struct MqttTopicMatchInfo
    {
        /// <summary>过滤器原文。</summary>
        String Filter;
        /// <summary>层级数，按斜杠切分。</summary>
        SizeType Depth = 0;
        /// <summary>是否含 + 或 # 通配符。</summary>
        bool HasWildcard = false;
    };

    /// <summary>MQTT 主题过滤器匹配器。</summary>
    class MqttTopicMatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MqttTopicMatch() = delete;
        /// <summary>解析过滤器。</summary>
        /// <param name="filter">过滤器文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>过滤器合法时返回 true。</returns>
        static bool Parse(StringView filter, MqttTopicMatchInfo& info)
        {
            if (!ValidateFilter(filter)) { return false; }
            MqttTopicMatchInfo result;
            result.Filter = String(filter);
            result.Depth = Depth(filter);
            result.HasWildcard = filter.Contains('+') || filter.Contains('#');
            info = std::move(result);
            return true;
        }
        /// <summary>判断主题是否命中过滤器。</summary>
        /// <param name="filter">过滤器文本。</param>
        /// <param name="topic">主题文本。</param>
        /// <returns>逐层匹配成功返回 true。</returns>
        static bool Matches(StringView filter, StringView topic) noexcept
        {
            SizeType filterPos = 0;
            SizeType topicPos = 0;
            while (true)
            {
                StringView filterLevel;
                StringView topicLevel;
                const bool hasFilter = NextLevel(filter, filterPos, filterLevel);
                const bool hasTopic = NextLevel(topic, topicPos, topicLevel);
                if (hasFilter && filterLevel.Equals(StringView("#"))) { return true; }
                if (!hasFilter && !hasTopic) { return true; }
                if (!hasFilter || !hasTopic) { return false; }
                if (!filterLevel.Equals(StringView("+")) && !filterLevel.Equals(topicLevel)) { return false; }
            }
        }
        /// <summary>校验过滤器语法。</summary>
        /// <param name="filter">过滤器文本。</param>
        /// <returns>通配符位于完整层级时返回 true。</returns>
        static bool ValidateFilter(StringView filter) noexcept
        {
            if (filter.IsEmpty()) { return false; }
            SizeType position = 0;
            StringView level;
            bool sawMulti = false;
            while (NextLevel(filter, position, level))
            {
                if (sawMulti) { return false; }
                if (level.Contains('#'))
                {
                    if (!level.Equals(StringView("#"))) { return false; }
                    sawMulti = true;
                    continue;
                }
                if (level.Contains('+') && !level.Equals(StringView("+"))) { return false; }
            }
            return true;
        }
        /// <summary>统计主题层级数。</summary>
        /// <param name="filter">过滤器或主题文本。</param>
        /// <returns>层级数。</returns>
        static SizeType Depth(StringView filter) noexcept
        {
            SizeType count = 0;
            SizeType position = 0;
            StringView level;
            while (NextLevel(filter, position, level)) { ++count; }
            return count;
        }
    private:
        /// <summary>取下一层级并推进位置。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">读写位置。</param>
        /// <param name="level">输出层级视图。</param>
        /// <returns>还有层级时返回 true。</returns>
        static bool NextLevel(StringView text, SizeType& position, StringView& level) noexcept
        {
            if (position > text.Length()) { return false; }
            const SizeType start = position;
            SizeType index = start;
            while (index < text.Length() && text[index] != '/') { ++index; }
            level = text.SubView(start, index - start);
            position = index + 1;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_MQTTTOPICMATCH_H
