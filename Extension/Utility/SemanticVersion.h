#pragma once

// ============================================================================
//  Extension/SemanticVersion.h
//  SemanticVersion —— 语义化版本 2.0.0（semver.org）的解析、比较与格式化
//
//  严格程度
//  --------------------------------------------------------------------------
//    * 按规范**严格**解析：major/minor/patch 不接受前导零（"01" 非法）；
//      预发布号中的纯数字标识同样不接受前导零；字母只接受 [0-9A-Za-z-]。
//    * 构建元数据（+build）只参与往返，不参与优先级比较。
//    * 比较规则：先比 major.minor.patch；有预发布的版本**低于**没有预发布的
//      同号版本；预发布标识逐个比，纯数字按数值比，其余按 ASCII 逐字符比，
//      数字标识 < 字母标识；标识少的版本低于标识多的版本（前缀相同时）。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Runtime/Convert.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Core/Utility.h"
#include "../../ASL/String.h"

#include <utility>

namespace ASL::Utility
{
    /// <summary>语义化版本号（major.minor.patch[-prerelease][+build]）。</summary>
    struct SemanticVersion final
    {
        /// <summary>主版本号。</summary>
        UInt32 Major = 0;
        /// <summary>次版本号。</summary>
        UInt32 Minor = 0;
        /// <summary>修订号。</summary>
        UInt32 Patch = 0;
        /// <summary>预发布标识（"-" 之后、"+" 之前，按 "." 分隔）。</summary>
        Collections::List<String> Prerelease;
        /// <summary>构建元数据（"+" 之后，按 "." 分隔；不参与比较）。</summary>
        Collections::List<String> Build;

        /// <summary>构造 0.0.0 版本。</summary>
        SemanticVersion() = default;

        /// <summary>按主 / 次 / 修订号构造。</summary>
        /// <param name="major">主版本号。</param>
        /// <param name="minor">次版本号。</param>
        /// <param name="patch">修订号。</param>
        SemanticVersion(UInt32 major, UInt32 minor, UInt32 patch)
            : Major(major)
            , Minor(minor)
            , Patch(patch)
        {}

        /// <summary>判断是否为预发布版本。</summary>
        /// <returns>带预发布标识时 true。</returns>
        [[nodiscard]] bool IsPrerelease() const noexcept
        {
            return !Prerelease.IsEmpty();
        }

        /// <summary>解析 semver 2.0.0 文本。</summary>
        /// <param name="text">版本文本；两端可以有空白。</param>
        /// <param name="result">解析结果（成功时覆写）。</param>
        /// <returns>解析成功时 true；失败时 result 保持不变。</returns>
        static bool TryParse(StringView text, SemanticVersion& result)
        {
            // 去除两端空白
            SizeType begin = 0;
            SizeType end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
            {
                ++begin;
            }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t'))
            {
                --end;
            }
            const SizeType length = end - begin;
            if (length == 0)
            {
                return false;
            }
            const char* data = text.Data() + begin;

            // 切出 core / prerelease / build 三段
            SizeType coreEnd = 0;
            while (coreEnd < length && data[coreEnd] != '-' && data[coreEnd] != '+')
            {
                ++coreEnd;
            }
            SizeType preStart = coreEnd;
            SizeType preEnd = coreEnd;
            SizeType buildStart = length;
            if (coreEnd < length && data[coreEnd] == '-')
            {
                preStart = coreEnd + 1;
                preEnd = preStart;
                while (preEnd < length && data[preEnd] != '+')
                {
                    ++preEnd;
                }
                if (preEnd == preStart)
                {
                    return false;    // "-" 后必须有预发布标识
                }
            }
            if (preEnd < length)
            {
                if (data[preEnd] != '+')
                {
                    return false;
                }
                buildStart = preEnd + 1;
                if (buildStart == length)
                {
                    return false;    // "+" 后必须有构建标识
                }
            }

            UInt32 parsedMajor = 0;
            UInt32 parsedMinor = 0;
            UInt32 parsedPatch = 0;
            SizeType dotIndex = 0;
            while (dotIndex < coreEnd && data[dotIndex] != '.')
            {
                ++dotIndex;
            }
            if (dotIndex == coreEnd)
            {
                return false;
            }
            SizeType secondStart = dotIndex + 1;
            SizeType secondEnd = secondStart;
            while (secondEnd < coreEnd && data[secondEnd] != '.')
            {
                ++secondEnd;
            }
            if (secondEnd == coreEnd)
            {
                return false;
            }
            if (!ParseField(data, 0, dotIndex, parsedMajor) ||
                !ParseField(data, secondStart, secondEnd, parsedMinor) ||
                !ParseField(data, secondEnd + 1, coreEnd, parsedPatch))
            {
                return false;
            }

            Collections::List<String> prerelease;
            if (preEnd > preStart && !ParseIdentifiers(data + preStart, preEnd - preStart, prerelease, true))
            {
                return false;
            }
            Collections::List<String> build;
            if (buildStart < length && !ParseIdentifiers(data + buildStart, length - buildStart, build, false))
            {
                return false;
            }

            result.Major = parsedMajor;
            result.Minor = parsedMinor;
            result.Patch = parsedPatch;
            result.Prerelease = std::move(prerelease);
            result.Build = std::move(build);
            return true;
        }

        /// <summary>格式化为 "major.minor.patch[-pre][+build]"。</summary>
        /// <returns>规范文本。</returns>
        [[nodiscard]] String ToString() const
        {
            String text = Runtime::Convert::ToString(static_cast<UInt64>(Major));
            text.PushBack('.');
            text.Append(Runtime::Convert::ToString(static_cast<UInt64>(Minor)));
            text.PushBack('.');
            text.Append(Runtime::Convert::ToString(static_cast<UInt64>(Patch)));
            if (!Prerelease.IsEmpty())
            {
                text.PushBack('-');
                for (SizeType i = 0; i < Prerelease.Count(); ++i)
                {
                    if (i > 0)
                    {
                        text.PushBack('.');
                    }
                    text.Append(Prerelease[i]);
                }
            }
            if (!Build.IsEmpty())
            {
                text.PushBack('+');
                for (SizeType i = 0; i < Build.Count(); ++i)
                {
                    if (i > 0)
                    {
                        text.PushBack('.');
                    }
                    text.Append(Build[i]);
                }
            }
            return text;
        }

        /// <summary>按 semver 优先级比较（构建元数据不参与）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>小于 0 / 等于 0 / 大于 0。</returns>
        [[nodiscard]] static Int32 Compare(const SemanticVersion& left, const SemanticVersion& right)
        {
            if (left.Major != right.Major)
            {
                return left.Major < right.Major ? -1 : 1;
            }
            if (left.Minor != right.Minor)
            {
                return left.Minor < right.Minor ? -1 : 1;
            }
            if (left.Patch != right.Patch)
            {
                return left.Patch < right.Patch ? -1 : 1;
            }

            // 有预发布 < 无预发布
            if (left.Prerelease.IsEmpty() != right.Prerelease.IsEmpty())
            {
                return left.Prerelease.IsEmpty() ? 1 : -1;
            }

            // 不依赖算法库的 min：windows.h 的宏会改写它
            const SizeType leftCount = left.Prerelease.Count();
            const SizeType rightCount = right.Prerelease.Count();
            const SizeType shared = leftCount < rightCount ? leftCount : rightCount;
            for (SizeType i = 0; i < shared; ++i)
            {
                const Int32 order = CompareIdentifier(left.Prerelease[i], right.Prerelease[i]);
                if (order != 0)
                {
                    return order;
                }
            }
            if (leftCount != rightCount)
            {
                return leftCount < rightCount ? -1 : 1;
            }
            return 0;
        }

        /// <summary>优先级小于比较。</summary>
        /// <param name="other">右操作数。</param>
        /// <returns>自身优先级更低时 true。</returns>
        [[nodiscard]] bool operator<(const SemanticVersion& other) const
        {
            return Compare(*this, other) < 0;
        }

        /// <summary>优先级相等比较（忽略构建元数据）。</summary>
        /// <param name="other">右操作数。</param>
        /// <returns>优先级相同时 true。</returns>
        [[nodiscard]] bool operator==(const SemanticVersion& other) const
        {
            return Compare(*this, other) == 0;
        }

    private:
        /// <summary>解析 [start, end) 内的十进制数；前导零视为非法（"0" 除外）。</summary>
        /// <param name="data">文本起始。</param>
        /// <param name="start">段起点。</param>
        /// <param name="end">段终点。</param>
        /// <param name="out">输出值。</param>
        /// <returns>合法时 true。</returns>
        static bool ParseField(const char* data, SizeType start, SizeType end, UInt32& out)
        {
            if (start >= end)
            {
                return false;
            }
            if (end - start > 1 && data[start] == '0')
            {
                return false;    // 前导零
            }
            UInt32 value = 0;
            for (SizeType i = start; i < end; ++i)
            {
                const char c = data[i];
                if (c < '0' || c > '9')
                {
                    return false;
                }
                const UInt32 digit = static_cast<UInt32>(c - '0');
                if (value > (0xFFFFFFFFu - digit) / 10u)
                {
                    return false;    // 溢出
                }
                value = value * 10u + digit;
            }
            out = value;
            return true;
        }

        /// <summary>解析点分隔的标识列表（预发布或构建）。</summary>
        /// <param name="data">段起始。</param>
        /// <param name="length">段长度。</param>
        /// <param name="out">输出列表。</param>
        /// <param name="isPrerelease">预发布标识禁止纯数字前导零。</param>
        /// <returns>合法时 true。</returns>
        static bool ParseIdentifiers(const char* data, SizeType length, Collections::List<String>& out, bool isPrerelease)
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= length; ++i)
            {
                if (i == length || data[i] == '.')
                {
                    if (i == start)
                    {
                        return false;    // 空标识
                    }
                    const char* piece = data + start;
                    const SizeType pieceLength = i - start;
                    bool numeric = true;
                    for (SizeType k = 0; k < pieceLength; ++k)
                    {
                        const char c = piece[k];
                        const bool legal = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
                                           (c >= 'a' && c <= 'z') || c == '-';
                        if (!legal)
                        {
                            return false;
                        }
                        if (c < '0' || c > '9')
                        {
                            numeric = false;
                        }
                    }
                    if (isPrerelease && numeric && pieceLength > 1 && piece[0] == '0')
                    {
                        return false;    // 预发布的数字标识禁止前导零
                    }
                    out.Add(String(piece, pieceLength));
                    start = i + 1;
                }
            }
            return true;
        }

        /// <summary>比较单个预发布标识：数字按数值，其余按 ASCII 逐字符；数字标识低于字母标识。</summary>
        /// <param name="left">左标识。</param>
        /// <param name="right">右标识。</param>
        /// <returns>小于 0 / 等于 0 / 大于 0。</returns>
        static Int32 CompareIdentifier(const String& left, const String& right)
        {
            const bool leftNumeric = IsNumeric(left);
            const bool rightNumeric = IsNumeric(right);
            if (leftNumeric != rightNumeric)
            {
                return leftNumeric ? -1 : 1;    // 数字标识优先级低于字母标识
            }
            if (leftNumeric)
            {
                // 等值的数字标识无前导零问题（解析已拒绝），先比长度再比字典序
                if (left.Length() != right.Length())
                {
                    return left.Length() < right.Length() ? -1 : 1;
                }
            }
            for (SizeType i = 0; i < left.Length() && i < right.Length(); ++i)
            {
                if (left[i] != right[i])
                {
                    return left[i] < right[i] ? -1 : 1;
                }
            }
            if (left.Length() != right.Length())
            {
                return left.Length() < right.Length() ? -1 : 1;
            }
            return 0;
        }

        /// <summary>判断标识是否为纯数字。</summary>
        /// <param name="identifier">标识。</param>
        /// <returns>全部为数字时 true。</returns>
        static bool IsNumeric(const String& identifier)
        {
            if (identifier.IsEmpty())
            {
                return false;
            }
            for (SizeType i = 0; i < identifier.Length(); ++i)
            {
                if (identifier[i] < '0' || identifier[i] > '9')
                {
                    return false;
                }
            }
            return true;
        }
    };
}
