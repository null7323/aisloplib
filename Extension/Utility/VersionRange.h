#pragma once

// ============================================================================
//  Extension/VersionRange.h
//  VersionRange —— semver 范围约束（npm / Cargo 风格的常用子集）
//
//  支持
//  --------------------------------------------------------------------------
//    1.2.3            精确匹配
//    =1.2.3           同上
//    >1.2.3 >=1.0.0   比较运算符，空格或逗号分隔表示 AND
//    ^1.2.3           兼容范围：>=1.2.3 <2.0.0（0.x 按 npm 规则收紧）
//    ~1.2.3           补丁范围：>=1.2.3 <1.3.0；~1.2 → <1.3.0；~1 → <2.0.0
//    1.x / 1.2.x / *  通配范围
//    1.2 / 1          不足三段时按通配范围处理（>=1.2.0 <1.3.0）
//    A || B           或关系
//
//  约定
//  --------------------------------------------------------------------------
//    * 只接受不带前导 "v" 的 semver 文本；构建元数据不参与比较；
//    * 暂不实现 npm 的「预发布版本默认排除」规则：带预发布标识的版本按
//      semver 顺序参与比较，需要严格 npm 行为请在上层再过滤；
//    * TryParse 失败不修改输出；Parse 失败抛 FormatException。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/Runtime/Exceptions.h"
#include "../../ASL/String.h"
#include "SemanticVersion.h"

#include <cctype>
#include <initializer_list>
#include <string>
#include <vector>

namespace ASL::Utility
{
    /// <summary>semver 版本范围。</summary>
    class VersionRange final
    {
    private:
        /// <summary>比较运算符。</summary>
        enum class BoundOperator : UInt8
        {
            /// <summary>等于。</summary>
            Equal,
            /// <summary>大于。</summary>
            Greater,
            /// <summary>大于等于。</summary>
            GreaterEqual,
            /// <summary>小于。</summary>
            Less,
            /// <summary>小于等于。</summary>
            LessEqual
        };

        /// <summary>单个比较器。</summary>
        struct Comparator
        {
            /// <summary>运算符。</summary>
            BoundOperator Operator = BoundOperator::Equal;
            /// <summary>右操作数。</summary>
            SemanticVersion Version;

            /// <summary>版本是否满足该比较器。</summary>
            /// <param name="version">待检查版本。</param>
            /// <returns>满足时 true。</returns>
            [[nodiscard]] bool Matches(const SemanticVersion& version) const noexcept
            {
                const Int32 order = SemanticVersion::Compare(version, Version);
                switch (Operator)
                {
                    case BoundOperator::Greater: return order > 0;
                    case BoundOperator::GreaterEqual: return order >= 0;
                    case BoundOperator::Less: return order < 0;
                    case BoundOperator::LessEqual: return order <= 0;
                    case BoundOperator::Equal:
                    default: return order == 0;
                }
            }
        };

        /// <summary>一组 AND 比较器。</summary>
        using Alternative = std::vector<Comparator>;
        /// <summary>全部 OR 分支。</summary>
        std::vector<Alternative> alternatives_;

        /// <summary>去空白。</summary>
        /// <param name="text">输入。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            SizeType begin = 0;
            SizeType end = text.size();
            while (begin < end && std::isspace(static_cast<unsigned char>(text[begin])) != 0)
            {
                ++begin;
            }
            while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0)
            {
                --end;
            }
            return text.substr(begin, end - begin);
        }

        /// <summary>解析数字段（拒绝前导零与溢出）。</summary>
        /// <param name="text">数字文本。</param>
        /// <param name="value">数值输出。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool ParseNumber(const std::string& text, UInt32& value)
        {
            if (text.empty() || (text.size() > 1 && text[0] == '0')) { return false; }
            UInt64 result = 0;
            for (char character : text)
            {
                if (character < '0' || character > '9') { return false; }
                result = result * 10 + static_cast<UInt64>(character - '0');
                if (result > 0xFFFFFFFFull) { return false; }
            }
            value = static_cast<UInt32>(result);
            return true;
        }

        /// <summary>解析 1～3 段版本；不足三段补 0。</summary>
        /// <param name="text">版本片段。</param>
        /// <param name="version">版本输出。</param>
        /// <param name="parts">实际给出的核心段数。</param>
        /// <param name="wildcard">是否含通配符。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool ParsePartial(const std::string& text, SemanticVersion& version,
                                               SizeType& parts, bool& wildcard)
        {
            parts = 0;
            wildcard = false;
            if (text.empty()) { return false; }
            if (text.find('-') != std::string::npos || text.find('+') != std::string::npos)
            {
                // 带预发布 / 构建元数据时必须是完整三段，交给 SemanticVersion
                SemanticVersion parsed;
                if (!SemanticVersion::TryParse(String(text.data(), text.size()), parsed))
                {
                    return false;
                }
                version = parsed;
                parts = 3;
                return true;
            }
            UInt32 values[3] = {0, 0, 0};
            SizeType start = 0;
            SizeType index = 0;
            while (index <= text.size())
            {
                if (index == text.size() || text[index] == '.')
                {
                    const std::string part = text.substr(start, index - start);
                    if (part == "x" || part == "X" || part == "*")
                    {
                        wildcard = true;
                        break;
                    }
                    if (parts >= 3) { return false; }
                    if (!ParseNumber(part, values[parts])) { return false; }
                    ++parts;
                    start = index + 1;
                }
                ++index;
            }
            if (parts == 0 && !wildcard) { return false; }
            version = SemanticVersion(values[0], values[1], values[2]);
            return true;
        }

        /// <summary>兼容范围上界（^）。</summary>
        /// <param name="version">下界。</param>
        /// <returns>上界（不含）。</returns>
        [[nodiscard]] static SemanticVersion CaretUpper(const SemanticVersion& version) noexcept
        {
            if (version.Major > 0) { return SemanticVersion(version.Major + 1, 0, 0); }
            if (version.Minor > 0) { return SemanticVersion(0, version.Minor + 1, 0); }
            return SemanticVersion(0, 0, version.Patch + 1);
        }

        /// <summary>补丁范围上界（~）。</summary>
        /// <param name="version">下界。</param>
        /// <param name="parts">给出的核心段数。</param>
        /// <returns>上界（不含）。</returns>
        [[nodiscard]] static SemanticVersion TildeUpper(const SemanticVersion& version,
                                                        SizeType parts) noexcept
        {
            if (parts >= 2)
            {
                return SemanticVersion(version.Major, version.Minor + 1, 0);
            }
            return SemanticVersion(version.Major + 1, 0, 0);
        }

        /// <summary>把通配范围转成比较器。</summary>
        /// <param name="version">已解析的下界。</param>
        /// <param name="parts">核心段数。</param>
        /// <param name="alternative">输出比较器组。</param>
        static void AppendWildcard(const SemanticVersion& version, SizeType parts,
                                   Alternative& alternative)
        {
            Comparator lower;
            lower.Operator = BoundOperator::GreaterEqual;
            lower.Version = version;
            alternative.push_back(lower);
            Comparator upper;
            upper.Operator = BoundOperator::Less;
            if (parts <= 1) { upper.Version = SemanticVersion(version.Major + 1, 0, 0); }
            else if (parts == 2)
            {
                upper.Version = SemanticVersion(version.Major, version.Minor + 1, 0);
            }
            else
            {
                upper.Version = SemanticVersion(version.Major, version.Minor, version.Patch + 1);
            }
            alternative.push_back(upper);
        }

        /// <summary>解析一个不含 '||' 的分支。</summary>
        /// <param name="text">分支文本。</param>
        /// <param name="alternative">输出比较器组。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool ParseAlternative(const std::string& text,
                                                   Alternative& alternative)
        {
            SizeType index = 0;
            bool sawToken = false;
            while (index < text.size())
            {
                while (index < text.size() &&
                       (std::isspace(static_cast<unsigned char>(text[index])) != 0 ||
                        text[index] == ','))
                {
                    ++index;
                }
                if (index >= text.size()) { break; }
                const SizeType start = index;
                while (index < text.size() &&
                       std::isspace(static_cast<unsigned char>(text[index])) == 0 &&
                       text[index] != ',')
                {
                    ++index;
                }
                std::string token = text.substr(start, index - start);
                sawToken = true;
                if (token == "*" || token == "x" || token == "X")
                {
                    continue;                       // 匹配一切
                }
                std::string prefix;
                for (const char* candidate : {">=", "<=", ">", "<", "=", "^", "~"})
                {
                    const SizeType length = std::string(candidate).size();
                    if (token.size() >= length && token.compare(0, length, candidate) == 0)
                    {
                        prefix = candidate;
                        token = token.substr(length);
                        break;
                    }
                }
                SemanticVersion version;
                SizeType parts = 0;
                bool wildcard = false;
                if (!ParsePartial(Trim(token), version, parts, wildcard)) { return false; }
                if (prefix.empty())
                {
                    if (wildcard || parts < 3) { AppendWildcard(version, parts, alternative); }
                    else
                    {
                        Comparator exact;
                        exact.Operator = BoundOperator::Equal;
                        exact.Version = version;
                        alternative.push_back(exact);
                    }
                    continue;
                }
                if (prefix == "^" && !wildcard)
                {
                    Comparator lower;
                    lower.Operator = BoundOperator::GreaterEqual;
                    lower.Version = version;
                    Comparator upper;
                    upper.Operator = BoundOperator::Less;
                    upper.Version = CaretUpper(version);
                    alternative.push_back(lower);
                    alternative.push_back(upper);
                    continue;
                }
                if (prefix == "~" && !wildcard)
                {
                    Comparator lower;
                    lower.Operator = BoundOperator::GreaterEqual;
                    lower.Version = version;
                    Comparator upper;
                    upper.Operator = BoundOperator::Less;
                    upper.Version = TildeUpper(version, parts);
                    alternative.push_back(lower);
                    alternative.push_back(upper);
                    continue;
                }
                if (wildcard)
                {
                    return false;                   // 运算符 + 通配不支持
                }
                Comparator comparator;
                comparator.Version = version;
                if (prefix == ">=") { comparator.Operator = BoundOperator::GreaterEqual; }
                else if (prefix == ">") { comparator.Operator = BoundOperator::Greater; }
                else if (prefix == "<=") { comparator.Operator = BoundOperator::LessEqual; }
                else if (prefix == "<") { comparator.Operator = BoundOperator::Less; }
                else { comparator.Operator = BoundOperator::Equal; }
                alternative.push_back(comparator);
            }
            return sawToken;
        }

    public:
        /// <summary>构造一个匹配所有版本的区间。</summary>
        VersionRange() = default;

        /// <summary>解析版本范围。</summary>
        /// <param name="text">范围文本。</param>
        /// <param name="result">结果输出（失败时不修改）。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, VersionRange& result)
        {
            const std::string source(text.Data(), text.Length());
            std::vector<Alternative> alternatives;
            SizeType start = 0;
            while (start <= source.size())
            {
                const SizeType separator = source.find("||", start);
                const SizeType end = separator == std::string::npos ? source.size() : separator;
                const std::string part = Trim(source.substr(start, end - start));
                Alternative alternative;
                if (!part.empty() && !ParseAlternative(part, alternative)) { return false; }
                alternatives.push_back(std::move(alternative));
                if (separator == std::string::npos) { break; }
                start = separator + 2;
            }
            if (alternatives.empty()) { return false; }
            result.alternatives_ = std::move(alternatives);
            return true;
        }

        /// <summary>解析版本范围；失败抛 FormatException。</summary>
        /// <param name="text">范围文本。</param>
        /// <returns>范围。</returns>
        [[nodiscard]] static VersionRange Parse(const String& text)
        {
            VersionRange result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>版本是否落在范围内。</summary>
        /// <param name="version">待检查版本。</param>
        /// <returns>满足时 true。</returns>
        [[nodiscard]] bool Contains(const SemanticVersion& version) const noexcept
        {
            for (const Alternative& alternative : alternatives_)
            {
                bool matched = true;
                for (const Comparator& comparator : alternative)
                {
                    if (!comparator.Matches(version)) { matched = false; break; }
                }
                if (matched) { return true; }
            }
            return false;
        }

        /// <summary>OR 分支数。</summary>
        /// <returns>分支数。</returns>
        [[nodiscard]] SizeType AlternativeCount() const noexcept
        {
            return alternatives_.size();
        }
    };
}
