// ASL/Formats/CpeMatch.h
// CPE 2.3 名称匹配（通配 * ? 与转义反斜杠）
#ifndef ASL_FORMATS_CPEMATCH_H
#define ASL_FORMATS_CPEMATCH_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CPE 2.3 名称字段。</summary>
    struct CpeMatchInfo
    {
        /// <summary>部件，a 应用、o 系统、h 硬件。</summary>
        String Part;
        /// <summary>供应商。</summary>
        String Vendor;
        /// <summary>产品名。</summary>
        String Product;
        /// <summary>版本。</summary>
        String Version;
        /// <summary>冒号分隔的组件总数。</summary>
        SizeType PartCount = 0;
    };

    /// <summary>CPE 2.3 名称匹配器。</summary>
    /// <remarks>
    /// 名称按冒号切成若干组件，组件内 * 匹配任意串、? 匹配单字符，
    /// 反斜杠把后一个字符转义成字面量。两个名称必须组件数相同才比较。
    /// </remarks>
    class CpeMatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CpeMatch() = delete;
        /// <summary>解析名称的各组件。</summary>
        /// <param name="name">CPE 名称。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>组件数足够且首组件为 cpe 时返回 true。</returns>
        static bool Parse(StringView name, CpeMatchInfo& info)
        {
            const Collections::List<StringView> parts = Split(name);
            if (parts.Count() < 5 || !parts[0].Equals(StringView("cpe"))) { return false; }
            CpeMatchInfo result;
            result.PartCount = parts.Count();
            result.Part = String(parts[2]);
            result.Vendor = String(parts[3]);
            result.Product = String(parts[4]);
            result.Version = parts.Count() > 5 ? String(parts[5]) : String();
            info = std::move(result);
            return true;
        }
        /// <summary>判断候选名称是否命中模式。</summary>
        /// <param name="pattern">含通配符的模式。</param>
        /// <param name="candidate">候选名称。</param>
        /// <returns>组件数相同且逐组件匹配时返回 true。</returns>
        static bool Matches(StringView pattern, StringView candidate)
        {
            const Collections::List<StringView> left = Split(pattern);
            const Collections::List<StringView> right = Split(candidate);
            if (left.Count() != right.Count()) { return false; }
            for (SizeType index = 0; index < left.Count(); ++index)
            {
                if (!MatchComponent(left[index], right[index])) { return false; }
            }
            return true;
        }
        /// <summary>校验 CPE 2.3 名称格式。</summary>
        /// <param name="name">CPE 名称。</param>
        /// <returns>带 cpe:2.3: 前缀、组件不少于 7 个且无空组件时返回 true。</returns>
        static bool Validate(StringView name)
        {
            if (!name.StartsWith(StringView("cpe:2.3:"))) { return false; }
            const Collections::List<StringView> parts = Split(name);
            if (parts.Count() < 7) { return false; }
            for (SizeType index = 0; index < parts.Count(); ++index)
            {
                if (parts[index].IsEmpty()) { return false; }
            }
            return true;
        }
    private:
        /// <summary>按冒号切分组件。</summary>
        /// <param name="text">名称文本。</param>
        /// <returns>组件列表。</returns>
        static Collections::List<StringView> Split(StringView text)
        {
            Collections::List<StringView> parts;
            SizeType start = 0;
            for (SizeType index = 0; index <= text.Length(); ++index)
            {
                if (index == text.Length() || text[index] == ':')
                {
                    parts.PushBack(text.SubView(start, index - start));
                    start = index + 1;
                }
            }
            return parts;
        }
        /// <summary>单组件通配匹配。</summary>
        /// <param name="pattern">模式组件。</param>
        /// <param name="candidate">候选组件。</param>
        /// <returns>匹配返回 true。</returns>
        static bool MatchComponent(StringView pattern, StringView candidate) noexcept
        {
            SizeType patternIndex = 0;
            SizeType candidateIndex = 0;
            SizeType starAt = StringView::NPos;
            SizeType starCandidate = 0;
            const SizeType candidateLength = candidate.Length();
            while (candidateIndex < candidateLength)
            {
                bool matched = false;
                if (patternIndex < pattern.Length())
                {
                    const char ch = pattern[patternIndex];
                    if (ch == '\\' && patternIndex + 1 < pattern.Length())
                    {
                        if (pattern[patternIndex + 1] == candidate[candidateIndex])
                        {
                            patternIndex += 2;
                            ++candidateIndex;
                            matched = true;
                        }
                    }
                    else if (ch == '?')
                    {
                        ++patternIndex;
                        ++candidateIndex;
                        matched = true;
                    }
                    else if (ch == '*')
                    {
                        starAt = patternIndex;
                        starCandidate = candidateIndex;
                        ++patternIndex;
                        matched = true;
                    }
                    else if (ch == candidate[candidateIndex])
                    {
                        ++patternIndex;
                        ++candidateIndex;
                        matched = true;
                    }
                }
                if (matched) { continue; }
                if (starAt == StringView::NPos) { return false; }
                patternIndex = starAt + 1;
                ++starCandidate;
                candidateIndex = starCandidate;
            }
            while (patternIndex < pattern.Length() && pattern[patternIndex] == '*') { ++patternIndex; }
            return patternIndex == pattern.Length();
        }
    };
}
#endif  // ASL_FORMATS_CPEMATCH_H
