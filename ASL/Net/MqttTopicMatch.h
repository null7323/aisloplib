// ASL/Net/MqttTopicMatch.h
// MQTT 主题过滤与通配符匹配工具
#ifndef ASL_NET_MQTTTOPICMATCH_H
#define ASL_NET_MQTTTOPICMATCH_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>MQTT 主题过滤与通配符匹配工具。</summary>
    class MqttTopicMatch final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        MqttTopicMatch() = delete;

        /// <summary>按 MQTT 单级 + 与多级 # 通配符匹配主题。</summary>
        /// <param name="filter">订阅过滤器。</param>
        /// <param name="topic">发布主题。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView filter, StringView topic) noexcept
        {
            SizeType f = 0, t = 0;
            SizeType starF = InvalidIndex, starT = 0;
            while (t < topic.Length())
            {
                if (f < filter.Length() && (filter[f] == '+' || filter[f] == topic[t]))
                {
                    if (filter[f] == '+')
                    {
                        while (t < topic.Length() && topic[t] != '/') { ++t; }
                    }
                    else { ++t; }
                    ++f;
                    continue;
                }
                if (f < filter.Length() && filter[f] == '#')
                {
                    return f == 0 || filter[f - 1] == '/';
                }
                if (starF != InvalidIndex)
                {
                    f = starF + 1;
                    t = ++starT;
                    continue;
                }
                return false;
            }
            while (f < filter.Length() && (filter[f] == '/' || filter[f] == '#')) { ++f; }
            return f == filter.Length();
        }

        /// <summary>校验 MQTT 订阅过滤器通配符用法。</summary>
        /// <param name="filter">过滤器文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidFilter(StringView filter) noexcept
        {
            if (filter.IsEmpty()) { return false; }
            for (SizeType i = 0; i < filter.Length(); ++i)
            {
                if (filter[i] == '+')
                {
                    if (i > 0 && filter[i - 1] != '/') { return false; }
                    if (i + 1 < filter.Length() && filter[i + 1] != '/') { return false; }
                }
                else if (filter[i] == '#')
                {
                    if (i + 1 != filter.Length()) { return false; }
                    if (i > 0 && filter[i - 1] != '/') { return false; }
                }
                else if (filter[i] == 0) { return false; }
            }
            return true;
        }

        /// <summary>校验 MQTT 发布主题（不允许通配符）。</summary>
        /// <param name="topic">主题文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidTopic(StringView topic) noexcept
        {
            if (topic.IsEmpty()) { return false; }
            for (SizeType i = 0; i < topic.Length(); ++i)
            {
                if (topic[i] == '+' || topic[i] == '#' || topic[i] == 0) { return false; }
            }
            return true;
        }

        /// <summary>统计 MQTT 主题层级数。</summary>
        /// <param name="topic">主题文本。</param>
        /// <returns>层级数量。</returns>
        [[nodiscard]] static SizeType LevelCount(StringView topic) noexcept
        {
            if (topic.IsEmpty()) { return 0; }
            SizeType count = 1;
            for (SizeType i = 0; i < topic.Length(); ++i) { if (topic[i] == '/') { ++count; } }
            return count;
        }

        /// <summary>判断是否为系统主题（以 $SYS/ 开头）。</summary>
        /// <param name="topic">主题文本。</param>
        /// <returns>系统主题返回 true。</returns>
        [[nodiscard]] static bool IsSystemTopic(StringView topic) noexcept
        {
            return topic.StartsWith(StringView("$SYS/"));
        }

    };
}
#endif  // ASL_NET_MQTTTOPICMATCH_H
