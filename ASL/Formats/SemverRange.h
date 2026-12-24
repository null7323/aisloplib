#pragma once

// ============================================================================
//  ASL/Formats/SemverRange.h
//  SemVer 2.0 版本范围（npm 风格）解析与匹配
//
//  支持：|| 或组、空格与组、= > >= < <=、^ 插入号、~ 波浪号、x/* 通配符、
//        连字符区间与预发布版本比较。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>SemVer 版本号。</summary>
    struct SemverVersion
    {
        /// <summary>主版本号。</summary>
        UInt64 Major = 0;
        /// <summary>次版本号。</summary>
        UInt64 Minor = 0;
        /// <summary>修订号。</summary>
        UInt64 Patch = 0;
        /// <summary>预发布标识（不含前导 '-'）。</summary>
        String Prerelease;
        /// <summary>构建元数据（比较时忽略）。</summary>
        String Build;
    };

    /// <summary>单个比较条件。</summary>
    struct SemverComparator
    {
        /// <summary>运算符（""、"="、"&gt;"、"&gt;="、"&lt;"、"&lt;="、"^"、"~"）。</summary>
        String Operator;
        /// <summary>比较基准版本。</summary>
        SemverVersion Version;
        /// <summary>通配符层级（0=无，1=主版本任意，2=次版本任意，3=修订任意）。</summary>
        Int32 Wildcard = 0;
    };

    /// <summary>SemVer 范围匹配器。</summary>
    class SemverRange final
    {
    public:
        /// <summary>解析单个 SemVer 版本号；失败时写入 error。</summary>
        [[nodiscard]] static bool ParseVersion(StringView text, SemverVersion& output,
                                               String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SemverVersion version;
            if (!ParseCore(text, version, error)) { return false; }
            output = std::move(version);
            return true;
        }

        /// <summary>解析版本范围（支持 || 与空格分隔的与组）；失败不改 output。</summary>
        [[nodiscard]] static bool Parse(StringView text,
                                        Collections::List<Collections::List<SemverComparator>>& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (text.Trim().IsEmpty()) { return Fail(error, "empty range"); }
            Collections::List<Collections::List<SemverComparator>> orGroups;
            SizeType start = 0;
            while (start <= text.Length())
            {
                const SizeType bar = text.IndexOf("||", start);
                const StringView groupText = bar == InvalidIndex
                    ? text.SubView(start) : text.SubView(start, bar - start);
                Collections::List<SemverComparator> andGroup;
                if (!ParseAndGroup(groupText, andGroup, error)) { return false; }
                orGroups.PushBack(std::move(andGroup));
                if (bar == InvalidIndex) { break; }
                start = bar + 2;
            }
            output = std::move(orGroups);
            return true;
        }

        /// <summary>判断版本号是否命中范围表达式。</summary>
        [[nodiscard]] static bool Matches(StringView range, StringView version)
        {
            SemverVersion target;
            if (!ParseVersion(version, target, nullptr)) { return false; }
            Collections::List<Collections::List<SemverComparator>> groups;
            if (!Parse(range, groups, nullptr)) { return false; }
            for (SizeType i = 0; i < groups.Count(); ++i)
            {
                if (MatchesGroup(groups[i], target)) { return true; }
            }
            return false;
        }

        /// <summary>比较两个 SemVer 版本号，返回 -1/0/1（忽略构建元数据）。</summary>
        [[nodiscard]] static Int32 Compare(const SemverVersion& left,
                                           const SemverVersion& right)
        {
            if (left.Major != right.Major) { return left.Major < right.Major ? -1 : 1; }
            if (left.Minor != right.Minor) { return left.Minor < right.Minor ? -1 : 1; }
            if (left.Patch != right.Patch) { return left.Patch < right.Patch ? -1 : 1; }
            if (left.Prerelease.IsEmpty() && right.Prerelease.IsEmpty()) { return 0; }
            if (left.Prerelease.IsEmpty()) { return 1; }
            if (right.Prerelease.IsEmpty()) { return -1; }
            Collections::List<String> a;
            Collections::List<String> b;
            SplitDots(left.Prerelease, a);
            SplitDots(right.Prerelease, b);
            const SizeType count = a.Count() < b.Count() ? a.Count() : b.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                bool aNum = IsDigits(a[i]);
                bool bNum = IsDigits(b[i]);
                if (aNum && bNum)
                {
                    const UInt64 av = ToUInt(a[i]);
                    const UInt64 bv = ToUInt(b[i]);
                    if (av != bv) { return av < bv ? -1 : 1; }
                }
                else if (aNum != bNum)
                {
                    return aNum ? -1 : 1;
                }
                else if (a[i] != b[i])
                {
                    return a[i] < b[i] ? -1 : 1;
                }
            }
            if (a.Count() == b.Count()) { return 0; }
            return a.Count() < b.Count() ? -1 : 1;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool IsDigits(StringView text)
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
            }
            return true;
        }

        [[nodiscard]] static UInt64 ToUInt(StringView text)
        {
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                value = value * 10 + static_cast<UInt64>(text[i] - '0');
            }
            return value;
        }

        static void SplitDots(StringView text, Collections::List<String>& output)
        {
            SizeType start = 0;
            while (start <= text.Length())
            {
                const SizeType dot = text.IndexOf('.', start);
                output.PushBack(String(dot == InvalidIndex
                    ? text.SubView(start) : text.SubView(start, dot - start)));
                if (dot == InvalidIndex) { break; }
                start = dot + 1;
            }
        }

        [[nodiscard]] static bool ParseCore(StringView text, SemverVersion& output,
                                            String* error)
        {
            if (text.StartsWith(StringView("v")) || text.StartsWith(StringView("=")))
            {
                text = text.SubView(1);
            }
            const SizeType plus = text.IndexOf('+');
            if (plus != InvalidIndex)
            {
                output.Build = String(text.SubView(plus + 1));
                text = text.SubView(0, plus);
            }
            const SizeType dash = text.IndexOf('-');
            if (dash != InvalidIndex)
            {
                output.Prerelease = String(text.SubView(dash + 1));
                if (output.Prerelease.IsEmpty()) { return Fail(error, "empty prerelease"); }
                text = text.SubView(0, dash);
            }
            Collections::List<String> parts;
            SplitDots(text, parts);
            if (parts.Count() != 3 || !IsDigits(parts[0]) || !IsDigits(parts[1]) ||
                !IsDigits(parts[2]))
            {
                return Fail(error, "invalid SemVer version");
            }
            output.Major = ToUInt(StringView(parts[0]));
            output.Minor = ToUInt(StringView(parts[1]));
            output.Patch = ToUInt(StringView(parts[2]));
            return true;
        }

        [[nodiscard]] static bool ParsePartial(StringView token, SemverComparator& comp,
                                               String* error)
        {
            if (token.Equals(StringView("*")) || token.Equals(StringView("x")) ||
                token.Equals(StringView("X")))
            {
                comp.Wildcard = 1;
                return true;
            }
            Collections::List<String> parts;
            SplitDots(token, parts);
            if (parts.IsEmpty() || parts.Count() > 3) { return Fail(error, "invalid range version"); }
            UInt64 numbers[3] = {0, 0, 0};
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                const StringView part = StringView(parts[i]);
                if (part.Equals(StringView("*")) || part.Equals(StringView("x")) ||
                    part.Equals(StringView("X")))
                {
                    comp.Wildcard = static_cast<Int32>(i + 1);
                    break;
                }
                if (!IsDigits(part)) { return Fail(error, "invalid range number"); }
                numbers[i] = ToUInt(part);
            }
            comp.Version.Major = numbers[0];
            comp.Version.Minor = numbers[1];
            comp.Version.Patch = numbers[2];
            return true;
        }

        [[nodiscard]] static bool ParseAndGroup(StringView text,
                                                Collections::List<SemverComparator>& output,
                                                String* error)
        {
            String trimmed = String(text.Trim());
            if (trimmed.IsEmpty()) { return Fail(error, "empty comparator set"); }
            const SizeType hyphen = trimmed.IndexOf(StringView(" - "));
            if (hyphen != InvalidIndex)
            {
                const String lowText = String(trimmed.SubString(0, hyphen).Trim());
                SemverComparator low;
                low.Operator = String(">=");
                if (!ParsePartial(StringView(lowText), low, error))
                {
                    return false;
                }
                const String highText = String(trimmed.SubString(hyphen + 3).Trim());
                SemverComparator high;
                high.Operator = String("<=");
                if (!ParsePartial(StringView(highText), high, error))
                {
                    return false;
                }
                output.PushBack(std::move(low));
                output.PushBack(std::move(high));
                return true;
            }
            SizeType start = 0;
            while (start <= trimmed.Length())
            {
                while (start < trimmed.Length() &&
                       (trimmed[start] == ' ' || trimmed[start] == '\t')) { ++start; }
                if (start >= trimmed.Length()) { break; }
                const SizeType begin = start;
                while (start < trimmed.Length() &&
                       trimmed[start] != ' ' && trimmed[start] != '\t') { ++start; }
                const String tokenText = trimmed.SubString(begin, start - begin);
                StringView token = StringView(tokenText);
                SemverComparator comp;
                if (token.StartsWith(StringView(">=")) ||
                    token.StartsWith(StringView("<=")))
                {
                    comp.Operator = String(token.SubView(0, 2));
                    token = token.SubView(2);
                }
                else if (token[0] == '>' || token[0] == '<' || token[0] == '=' ||
                         token[0] == '^' || token[0] == '~')
                {
                    comp.Operator = String(token.SubView(0, 1));
                    token = token.SubView(1);
                }
                if (!ParsePartial(token, comp, error)) { return false; }
                output.PushBack(std::move(comp));
            }
            return !output.IsEmpty();
        }

        [[nodiscard]] static bool MatchesGroup(
            const Collections::List<SemverComparator>& group, const SemverVersion& v)
        {
            for (SizeType i = 0; i < group.Count(); ++i)
            {
                if (!MatchesOne(group[i], v)) { return false; }
            }
            return true;
        }

        [[nodiscard]] static bool MatchesOne(const SemverComparator& comp,
                                             const SemverVersion& v)
        {
            if (comp.Wildcard == 1) { return true; }
            if (comp.Wildcard == 2) { return v.Major == comp.Version.Major; }
            if (comp.Wildcard == 3)
            {
                return v.Major == comp.Version.Major &&
                       v.Minor == comp.Version.Minor;
            }
            const Int32 cmp = Compare(v, comp.Version);
            if (comp.Operator.IsEmpty() || comp.Operator == StringView("="))
            {
                return cmp == 0;
            }
            if (comp.Operator == StringView(">")) { return cmp > 0; }
            if (comp.Operator == StringView(">=")) { return cmp >= 0; }
            if (comp.Operator == StringView("<")) { return cmp < 0; }
            if (comp.Operator == StringView("<=")) { return cmp <= 0; }
            if (comp.Operator == StringView("^"))
            {
                if (cmp < 0) { return false; }
                if (comp.Version.Major > 0) { return v.Major == comp.Version.Major; }
                if (comp.Version.Minor > 0)
                {
                    return v.Major == 0 && v.Minor == comp.Version.Minor;
                }
                return v.Major == 0 && v.Minor == 0 && v.Patch == comp.Version.Patch;
            }
            if (comp.Operator == StringView("~"))
            {
                return cmp >= 0 && v.Major == comp.Version.Major &&
                       v.Minor == comp.Version.Minor;
            }
            return false;
        }
    };
}  // namespace ASL::Formats
