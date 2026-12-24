// ============================================================================
//  ASL/Formats/RobotsTxt.h
//  robots.txt 解析与访问判定（RFC 9309 常用子集）。
//
//    * 分组：连续 User-agent 行共享一组规则；组内 Allow/Disallow 顺序无关；
//    * 匹配：路径按最长匹配胜出，长度相同则 Allow 优先；支持 '*' 通配与
//      结尾 '$' 锚定；User-agent 按大小写不敏感前缀匹配，'*' 为兜底；
//    * 其他：Sitemap 收集、Crawl-delay 读取；未知指令与畸形行按规范忽略。
// ============================================================================
#ifndef ASL_FORMATS_ROBOTSTXT_H
#define ASL_FORMATS_ROBOTSTXT_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>单条 Allow/Disallow 规则。</summary>
    struct RobotsRule
    {
        /// <summary>true = Allow，false = Disallow。</summary>
        bool Allow = false;
        /// <summary>路径模式（可含 '*' 与结尾 '$'）。</summary>
        String Path;
    };

    /// <summary>一组规则（共享同一批 User-agent）。</summary>
    struct RobotsGroup
    {
        /// <summary>适用的 User-agent 列表（小写保存）。</summary>
        Collections::List<String> Agents;
        /// <summary>规则列表。</summary>
        Collections::List<RobotsRule> Rules;
        /// <summary>抓取延迟（秒；0 = 未声明）。</summary>
        Float64 CrawlDelaySeconds = 0.0;
    };

    /// <summary>robots.txt 文档。</summary>
    class RobotsTxt
    {
    public:
        /// <summary>全部规则组。</summary>
        Collections::List<RobotsGroup> Groups;
        /// <summary>Sitemap 地址列表。</summary>
        Collections::List<String> Sitemaps;

        /// <summary>解析 robots.txt 文本（畸形行忽略，不返回失败）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="out">解析结果（会先清空）。</param>
        /// <returns>始终返回 true（便于链式调用）。</returns>
        static bool Parse(StringView text, RobotsTxt& out)
        {
            out.Groups.Clear();
            out.Sitemaps.Clear();
            RobotsGroup current;
            bool lastWasAgent = false;
            const auto flush = [&out, &current]()
            {
                if (current.Agents.Count() > 0 || current.Rules.Count() > 0)
                {
                    out.Groups.PushBack(current);
                }
                current = RobotsGroup();
            };
            SizeType index = 0;
            while (index <= text.Length())
            {
                // 取一行
                SizeType end = index;
                while (end < text.Length() && text.Data()[end] != '\n') { ++end; }
                String line(text.Data() + index, end - index);
                line = line.Trim();
                if (!line.IsEmpty() && line.Data()[0] != '#')
                {
                    // 去掉行内注释
                    const SizeType hash = line.IndexOf('#');
                    if (hash != InvalidIndex)
                    {
                        line = String(line.Data(), hash).Trim();
                    }
                    const SizeType colon = line.IndexOf(':');
                    if (colon != InvalidIndex)
                    {
                        String key(line.Data(), colon);
                        key = key.Trim();
                        String value(line.Data() + colon + 1,
                                     line.Length() - colon - 1);
                        value = value.Trim();
                        if (EqualsIgnoreCase(StringView(key), StringView("user-agent")))
                        {
                            if (!lastWasAgent && current.Agents.Count() > 0)
                            {
                                flush();
                            }
                            current.Agents.PushBack(Lowercase(value));
                            lastWasAgent = true;
                        }
                        else if (EqualsIgnoreCase(StringView(key), StringView("allow")) ||
                                 EqualsIgnoreCase(StringView(key), StringView("disallow")))
                        {
                            RobotsRule rule;
                            rule.Allow = EqualsIgnoreCase(StringView(key), StringView("allow"));
                            rule.Path = value;
                            current.Rules.PushBack(rule);
                            lastWasAgent = false;
                        }
                        else if (EqualsIgnoreCase(StringView(key), StringView("sitemap")))
                        {
                            if (!value.IsEmpty()) { out.Sitemaps.PushBack(value); }
                        }
                        else if (EqualsIgnoreCase(StringView(key), StringView("crawl-delay")))
                        {
                            current.CrawlDelaySeconds = ParseDouble(value);
                            lastWasAgent = false;
                        }
                    }
                }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            flush();
            return true;
        }

        /// <summary>查找适用指定 User-agent 的规则组（最长的代理名前缀优先）。</summary>
        /// <param name="userAgent">User-agent 字符串。</param>
        /// <returns>规则组指针；无匹配返回 nullptr。</returns>
        [[nodiscard]] const RobotsGroup* GroupFor(StringView userAgent) const
        {
            const String agent = Lowercase(userAgent);
            const RobotsGroup* best = nullptr;
            SizeType bestLength = 0;
            const SizeType GroupsCount = Groups.Count();
            for (SizeType index = 0; index < GroupsCount; ++index)
            {
                const RobotsGroup& group = Groups[index];
                for (SizeType agentIndex = 0; agentIndex < group.Agents.Count(); ++agentIndex)
                {
                    const String& candidate = group.Agents[agentIndex];
                    if (candidate == String("*"))
                    {
                        if (best == nullptr)
                        {
                            best = &group;
                            bestLength = 1;
                        }
                        continue;
                    }
                    if (!StartsWithIgnoreCase(agent, candidate)) { continue; }
                    if (candidate.Length() > bestLength)
                    {
                        best = &group;
                        bestLength = candidate.Length();
                    }
                }
            }
            return best;
        }

        /// <summary>读取指定 User-agent 的抓取延迟（秒）。</summary>
        /// <param name="userAgent">User-agent 字符串。</param>
        /// <returns>秒数；未声明返回 0。</returns>
        [[nodiscard]] Float64 CrawlDelaySeconds(StringView userAgent) const
        {
            const RobotsGroup* group = GroupFor(userAgent);
            return group == nullptr ? 0.0 : group->CrawlDelaySeconds;
        }

        /// <summary>判断指定 User-agent 是否允许访问路径。</summary>
        /// <param name="userAgent">User-agent 字符串。</param>
        /// <param name="path">请求路径（以 '/' 开头，可含查询串）。</param>
        /// <returns>允许返回 true。</returns>
        [[nodiscard]] bool IsAllowed(StringView userAgent, StringView path) const
        {
            const RobotsGroup* group = GroupFor(userAgent);
            if (group == nullptr) { return true; }
            Int32 bestLength = -1;
            bool bestAllow = true;
            for (SizeType index = 0; index < group->Rules.Count(); ++index)
            {
                const RobotsRule& rule = group->Rules[index];
                if (rule.Path.IsEmpty()) { continue; }
                if (!MatchPattern(StringView(rule.Path), path)) { continue; }
                const Int32 length = static_cast<Int32>(rule.Path.Length());
                if (length > bestLength || (length == bestLength && rule.Allow && !bestAllow))
                {
                    bestLength = length;
                    bestAllow = rule.Allow;
                }
            }
            if (bestLength < 0) { return true; }
            return bestAllow;
        }

        /// <summary>判断路径是否匹配规则模式（'*' 通配、结尾 '$' 锚定）。</summary>
        /// <param name="pattern">规则模式。</param>
        /// <param name="path">请求路径。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchPattern(StringView pattern, StringView path)
        {
            bool anchored = false;
            SizeType patternLength = pattern.Length();
            if (patternLength > 0 && pattern.Data()[patternLength - 1] == '$')
            {
                anchored = true;
                --patternLength;
            }
            SizeType patternIndex = 0;
            SizeType pathIndex = 0;
            SizeType starPattern = InvalidIndex;
            SizeType starPath = 0;
            const SizeType pathLength = path.Length();
            while (pathIndex < pathLength)
            {
                if (patternIndex >= patternLength)
                {
                    // 模式已消费完：未锚定时前缀匹配成功
                    return anchored ? pathIndex == path.Length() : true;
                }
                if (pattern.Data()[patternIndex] == '*')
                {
                    starPattern = patternIndex;
                    starPath = pathIndex;
                    ++patternIndex;
                    continue;
                }
                if (patternIndex < patternLength &&
                    pattern.Data()[patternIndex] == path.Data()[pathIndex])
                {
                    ++patternIndex;
                    ++pathIndex;
                    continue;
                }
                if (starPattern != InvalidIndex)
                {
                    patternIndex = starPattern + 1;
                    ++starPath;
                    pathIndex = starPath;
                    continue;
                }
                return false;
            }
            while (patternIndex < patternLength && pattern.Data()[patternIndex] == '*')
            {
                ++patternIndex;
            }
            if (patternIndex < patternLength) { return false; }
            // 未锚定时按前缀匹配（路径可以更长）；'$' 要求路径在此结束
            return anchored ? pathIndex == path.Length() : true;
        }

    private:
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                if (LowerChar(left.Data()[index]) != LowerChar(right.Data()[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>prefix 是否为 text 的大小写不敏感前缀。</summary>
        /// <param name="text">完整文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool StartsWithIgnoreCase(StringView text, StringView prefix) noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            const SizeType prefixLength = prefix.Length();
            for (SizeType index = 0; index < prefixLength; ++index)
            {
                if (LowerChar(text.Data()[index]) != LowerChar(prefix.Data()[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>ASCII 转小写。</summary>
        /// <param name="c">字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char LowerChar(char c) noexcept
        {
            return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        }

        /// <summary>转为小写文本。</summary>
        /// <param name="text">输入。</param>
        /// <returns>小写文本。</returns>
        [[nodiscard]] static String Lowercase(StringView text)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                result.PushBack(LowerChar(text.Data()[index]));
            }
            return result;
        }

        /// <summary>解析十进制定点数（失败返回 0）。</summary>
        /// <param name="text">输入。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static Float64 ParseDouble(StringView text)
        {
            Float64 value = 0.0;
            Float64 fraction = 0.1;
            bool inFraction = false;
            bool seen = false;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                if (c == '.')
                {
                    if (inFraction) { return 0.0; }
                    inFraction = true;
                    continue;
                }
                if (c < '0' || c > '9') { break; }
                seen = true;
                if (inFraction)
                {
                    value += static_cast<Float64>(c - '0') * fraction;
                    fraction *= 0.1;
                }
                else
                {
                    value = value * 10.0 + static_cast<Float64>(c - '0');
                }
            }
            return seen ? value : 0.0;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_ROBOTSTXT_H
