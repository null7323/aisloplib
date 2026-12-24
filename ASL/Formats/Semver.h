// ============================================================================
//  ASL/Formats/Semver.h
//  Semantic Versioning 2.0：解析、比较、递增与范围匹配。
//
//    * 版本：MAJOR.MINOR.PATCH[-prerelease][+build]，构建元数据不参与优先级；
//    * 比较：数字分量逐段比较；预发布版本优先级低于同号正式版；预发布标识
//      按点分段，数字段按数值比较且低于字母段，段数少者更小；
//    * 范围：支持 `||` 或、空格/逗号与、`>= <= > < =`、`^`、`~`、
//      `*`/`x` 通配与 `1.2` 前缀。
//
//  与 ASL::Version（Core/Version.h，.NET 四段版本）相互独立：本类只处理 SemVer。
// ============================================================================
#ifndef ASL_FORMATS_SEMVER_H
#define ASL_FORMATS_SEMVER_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>语义化版本（SemVer 2.0）。</summary>
    class SemanticVersion
    {
    public:
        /// <summary>主版本号。</summary>
        Int32 Major = 0;
        /// <summary>次版本号。</summary>
        Int32 Minor = 0;
        /// <summary>修订号。</summary>
        Int32 Patch = 0;
        /// <summary>预发布标识（不含前导 '-'；空 = 正式版）。</summary>
        String Prerelease;
        /// <summary>构建元数据（不含前导 '+'；不参与比较）。</summary>
        String BuildMetadata;

        /// <summary>构造 0.0.0。</summary>
        SemanticVersion() = default;

        /// <summary>构造指定版本的正式版。</summary>
        /// <param name="major">主版本号。</param>
        /// <param name="minor">次版本号。</param>
        /// <param name="patch">修订号。</param>
        SemanticVersion(Int32 major, Int32 minor, Int32 patch)
            : Major(major), Minor(minor), Patch(patch)
        {
        }

        /// <summary>解析 SemVer 文本（允许可选的前导 'v'）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="out">解析结果；失败时保持不变。</param>
        /// <returns>合法返回 true。</returns>
        static bool TryParse(StringView text, SemanticVersion& out)
        {
            String input = String(text.Data(), text.Length()).Trim();
            if (input.IsEmpty()) { return false; }
            if (input.Data()[0] == 'v' || input.Data()[0] == 'V')
            {
                input = String(input.Data() + 1, input.Length() - 1).Trim();
                if (input.IsEmpty()) { return false; }
            }
            const SizeType plus = input.IndexOf('+');
            const String core = (plus == InvalidIndex) ? input : String(input.Data(), plus);
            const String build = (plus == InvalidIndex)
                                     ? String()
                                     : String(input.Data() + plus + 1, input.Length() - plus - 1);
            if (plus != InvalidIndex && !ValidBuild(build)) { return false; }
            const SizeType dash = core.IndexOf('-');
            const String base = (dash == InvalidIndex) ? core : String(core.Data(), dash);
            const String pre = (dash == InvalidIndex)
                                   ? String()
                                   : String(core.Data() + dash + 1, core.Length() - dash - 1);
            if (dash != InvalidIndex && !ValidPrerelease(pre)) { return false; }
            Int32 major = 0;
            Int32 minor = 0;
            Int32 patch = 0;
            if (!ParseCore(base, major, minor, patch)) { return false; }
            out.Major = major;
            out.Minor = minor;
            out.Patch = patch;
            out.Prerelease = pre;
            out.BuildMetadata = build;
            return true;
        }

        /// <summary>是否为预发布版本。</summary>
        /// <returns>有预发布标识返回 true。</returns>
        [[nodiscard]] bool IsPrerelease() const noexcept { return !Prerelease.IsEmpty(); }

        /// <summary>输出 "MAJOR.MINOR.PATCH[-pre][+build]"。</summary>
        /// <returns>版本文本。</returns>
        [[nodiscard]] String ToString() const
        {
            String result;
            AppendNumber(result, Major);
            result.PushBack('.');
            AppendNumber(result, Minor);
            result.PushBack('.');
            AppendNumber(result, Patch);
            if (!Prerelease.IsEmpty())
            {
                result.PushBack('-');
                result.Append(Prerelease);
            }
            if (!BuildMetadata.IsEmpty())
            {
                result.PushBack('+');
                result.Append(BuildMetadata);
            }
            return result;
        }

        /// <summary>按 SemVer 优先级比较（忽略构建元数据）。</summary>
        /// <param name="other">另一版本。</param>
        /// <returns>小于返回 -1，相等 0，大于 1。</returns>
        [[nodiscard]] Int32 ComparePrecedence(const SemanticVersion& other) const
        {
            if (Major != other.Major) { return Major < other.Major ? -1 : 1; }
            if (Minor != other.Minor) { return Minor < other.Minor ? -1 : 1; }
            if (Patch != other.Patch) { return Patch < other.Patch ? -1 : 1; }
            return ComparePrerelease(StringView(Prerelease), StringView(other.Prerelease));
        }

        /// <summary>相等（优先级相等，构建元数据不参与）。</summary>
        /// <param name="other">另一版本。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] bool operator==(const SemanticVersion& other) const
        {
            return ComparePrecedence(other) == 0;
        }

        /// <summary>不等。</summary>
        /// <param name="other">另一版本。</param>
        /// <returns>不等返回 true。</returns>
        [[nodiscard]] bool operator!=(const SemanticVersion& other) const
        {
            return ComparePrecedence(other) != 0;
        }

        /// <summary>优先级小于。</summary>
        /// <param name="other">另一版本。</param>
        /// <returns>小于返回 true。</returns>
        [[nodiscard]] bool operator<(const SemanticVersion& other) const
        {
            return ComparePrecedence(other) < 0;
        }

        /// <summary>优先级小于等于。</summary>
        /// <param name="other">另一版本。</param>
        /// <returns>小于等于返回 true。</returns>
        [[nodiscard]] bool operator<=(const SemanticVersion& other) const
        {
            return ComparePrecedence(other) <= 0;
        }

        /// <summary>优先级大于。</summary>
        /// <param name="other">另一版本。</param>
        /// <returns>大于返回 true。</returns>
        [[nodiscard]] bool operator>(const SemanticVersion& other) const
        {
            return ComparePrecedence(other) > 0;
        }

        /// <summary>优先级大于等于。</summary>
        /// <param name="other">另一版本。</param>
        /// <returns>大于等于返回 true。</returns>
        [[nodiscard]] bool operator>=(const SemanticVersion& other) const
        {
            return ComparePrecedence(other) >= 0;
        }

        /// <summary>下一个主版本（清空预发布与构建元数据）。</summary>
        /// <returns>新版本。</returns>
        [[nodiscard]] SemanticVersion NextMajor() const
        {
            return SemanticVersion(Major + 1, 0, 0);
        }

        /// <summary>下一个次版本（清空预发布与构建元数据）。</summary>
        /// <returns>新版本。</returns>
        [[nodiscard]] SemanticVersion NextMinor() const
        {
            return SemanticVersion(Major, Minor + 1, 0);
        }

        /// <summary>下一个修订版本（清空预发布与构建元数据）。</summary>
        /// <returns>新版本。</returns>
        [[nodiscard]] SemanticVersion NextPatch() const
        {
            return SemanticVersion(Major, Minor, Patch + 1);
        }

        /// <summary>判断当前版本是否满足范围表达式。</summary>
        /// <param name="range">范围；空串表示任意版本。</param>
        /// <returns>满足返回 true。</returns>
        /// <remarks>多个范围用 <c>||</c> 分隔；同一范围内用空格或逗号分隔多个条件。</remarks>
        [[nodiscard]] bool Satisfies(StringView range) const
        {
            const String text = String(range.Data(), range.Length()).Trim();
            if (text.IsEmpty()) { return true; }
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() &&
                       !(end + 1 < text.Length() && text.Data()[end] == '|' &&
                         text.Data()[end + 1] == '|'))
                {
                    ++end;
                }
                const StringView group(text.Data() + start, end - start);
                if (GroupSatisfied(group)) { return true; }
                if (end >= text.Length()) { break; }
                start = end + 2;
            }
            return false;
        }

    private:
        /// <summary>解析三段核心数字。</summary>
        /// <param name="core">核心文本。</param>
        /// <param name="major">输出主版本。</param>
        /// <param name="minor">输出次版本。</param>
        /// <param name="patch">输出修订号。</param>
        /// <returns>合法返回 true。</returns>
        static bool ParseCore(StringView core, Int32& major, Int32& minor, Int32& patch)
        {
            Int32 values[3] = { 0, 0, 0 };
            SizeType part = 0;
            SizeType index = 0;
            while (index <= core.Length())
            {
                SizeType end = index;
                while (end < core.Length() && core.Data()[end] != '.') { ++end; }
                if (part >= 3) { return false; }
                const StringView piece(core.Data() + index, end - index);
                if (!ParseNumeric(piece, values[part])) { return false; }
                ++part;
                if (end >= core.Length()) { break; }
                index = end + 1;
            }
            if (part != 3) { return false; }
            major = values[0];
            minor = values[1];
            patch = values[2];
            return true;
        }

        /// <summary>解析非负整数（禁止前导 0，检查溢出）。</summary>
        /// <param name="text">数字文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法返回 true。</returns>
        static bool ParseNumeric(StringView text, Int32& value)
        {
            if (text.Length() == 0 || text.Length() > 10) { return false; }
            if (text.Length() > 1 && text.Data()[0] == '0') { return false; }
            Int64 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                if (c < '0' || c > '9') { return false; }
                result = result * 10 + (c - '0');
            }
            if (result > 0x7FFFFFFFLL) { return false; }
            value = static_cast<Int32>(result);
            return true;
        }

        /// <summary>预发布标识是否合法（点分段、非空、数字段无前导 0）。</summary>
        /// <param name="text">标识文本。</param>
        /// <returns>合法返回 true。</returns>
        static bool ValidPrerelease(StringView text)
        {
            if (text.Length() == 0) { return false; }
            SizeType index = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text.Data()[end] != '.') { ++end; }
                const StringView piece(text.Data() + index, end - index);
                if (piece.Length() == 0) { return false; }
                bool numeric = true;
                for (SizeType k = 0; k < piece.Length(); ++k)
                {
                    const char c = piece.Data()[k];
                    if (c < '0' || c > '9') { numeric = false; }
                    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
                          (c >= 'A' && c <= 'Z') || c == '-'))
                    {
                        return false;
                    }
                }
                if (numeric && piece.Length() > 1 && piece.Data()[0] == '0') { return false; }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            return true;
        }

        /// <summary>构建元数据是否合法（数字段允许前导 0）。</summary>
        /// <param name="text">元数据文本。</param>
        /// <returns>合法返回 true。</returns>
        static bool ValidBuild(StringView text)
        {
            if (text.Length() == 0) { return false; }
            SizeType index = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text.Data()[end] != '.') { ++end; }
                if (end == index) { return false; }
                for (SizeType k = index; k < end; ++k)
                {
                    const char c = text.Data()[k];
                    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
                          (c >= 'A' && c <= 'Z') || c == '-'))
                    {
                        return false;
                    }
                }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            return true;
        }

        /// <summary>预发布标识比较。</summary>
        /// <param name="a">左标识。</param>
        /// <param name="b">右标识。</param>
        /// <returns>-1/0/1。</returns>
        static Int32 ComparePrerelease(StringView a, StringView b)
        {
            if (a.Length() == 0 && b.Length() == 0) { return 0; }
            if (a.Length() == 0) { return 1; }
            if (b.Length() == 0) { return -1; }
            SizeType i = 0;
            SizeType j = 0;
            while (i < a.Length() && j < b.Length())
            {
                SizeType ai = i;
                while (ai < a.Length() && a.Data()[ai] != '.') { ++ai; }
                SizeType bj = j;
                while (bj < b.Length() && b.Data()[bj] != '.') { ++bj; }
                const StringView left(a.Data() + i, ai - i);
                const StringView right(b.Data() + j, bj - j);
                const bool leftNumeric = IsNumeric(left);
                const bool rightNumeric = IsNumeric(right);
                Int32 compare = 0;
                if (leftNumeric && rightNumeric)
                {
                    compare = CompareNumeric(left, right);
                }
                else if (leftNumeric)
                {
                    compare = -1;
                }
                else if (rightNumeric)
                {
                    compare = 1;
                }
                else
                {
                    compare = CompareLexical(left, right);
                }
                if (compare != 0) { return compare < 0 ? -1 : 1; }
                i = (ai < a.Length()) ? ai + 1 : ai;
                j = (bj < b.Length()) ? bj + 1 : bj;
            }
            if (i >= a.Length() && j >= b.Length()) { return 0; }
            return (i >= a.Length()) ? -1 : 1;
        }

        /// <summary>是否全为数字。</summary>
        /// <param name="text">文本。</param>
        /// <returns>全数字且非空返回 true。</returns>
        static bool IsNumeric(StringView text)
        {
            if (text.Length() == 0) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                if (c < '0' || c > '9') { return false; }
            }
            return true;
        }

        /// <summary>数字标识比较（按长度再按字典序，避免溢出）。</summary>
        /// <param name="a">左数字串。</param>
        /// <param name="b">右数字串。</param>
        /// <returns>-1/0/1。</returns>
        static Int32 CompareNumeric(StringView a, StringView b)
        {
            if (a.Length() != b.Length()) { return a.Length() < b.Length() ? -1 : 1; }
            return CompareLexical(a, b);
        }

        /// <summary>逐字节字典序比较。</summary>
        /// <param name="a">左文本。</param>
        /// <param name="b">右文本。</param>
        /// <returns>-1/0/1。</returns>
        static Int32 CompareLexical(StringView a, StringView b)
        {
            const SizeType common = a.Length() < b.Length() ? a.Length() : b.Length();
            for (SizeType index = 0; index < common; ++index)
            {
                if (a.Data()[index] == b.Data()[index]) { continue; }
                return a.Data()[index] < b.Data()[index] ? -1 : 1;
            }
            if (a.Length() == b.Length()) { return 0; }
            return a.Length() < b.Length() ? -1 : 1;
        }

        /// <summary>宽松解析范围中的版本（支持缺省段与通配）。</summary>
        /// <param name="text">版本文本。</param>
        /// <param name="result">输出版本（缺省段补 0）。</param>
        /// <param name="wildcard">通配层级：3=任意，2=仅主版本，1=主.次，0=完整。</param>
        /// <returns>合法返回 true。</returns>
        static bool ParseLoose(StringView text, SemanticVersion& result, Int32& wildcard)
        {
            wildcard = 0;
            String input = String(text.Data(), text.Length()).Trim();
            if (input.IsEmpty()) { return false; }
            if (input == String("*") || input == String("x") || input == String("X"))
            {
                wildcard = 3;
                result = SemanticVersion();
                return true;
            }
            // 去掉构建元数据（不参与比较），保留预发布标识
            const SizeType plus = input.IndexOf('+');
            if (plus != InvalidIndex) { input = String(input.Data(), plus); }
            String prerelease;
            const SizeType dash = input.IndexOf('-');
            if (dash != InvalidIndex)
            {
                prerelease = String(input.Data() + dash + 1, input.Length() - dash - 1);
                if (!ValidPrerelease(prerelease)) { return false; }
                input = String(input.Data(), dash);
            }
            Int32 values[3] = { 0, 0, 0 };
            Int32 parts = 0;
            SizeType index = 0;
            while (index <= input.Length())
            {
                SizeType end = index;
                while (end < input.Length() && input.Data()[end] != '.') { ++end; }
                const StringView piece(input.Data() + index, end - index);
                if (parts >= 3) { return false; }
                if (piece.Length() == 1 && (piece.Data()[0] == 'x' || piece.Data()[0] == 'X' ||
                                            piece.Data()[0] == '*'))
                {
                    wildcard = 3 - parts;
                    result = SemanticVersion(values[0], values[1], values[2]);
                    result.Prerelease = prerelease;
                    return true;
                }
                if (!ParseNumeric(piece, values[parts])) { return false; }
                ++parts;
                if (end >= input.Length()) { break; }
                index = end + 1;
            }
            if (parts < 1 || parts > 3) { return false; }
            result = SemanticVersion(values[0], values[1], values[2]);
            result.Prerelease = prerelease;
            wildcard = 3 - parts;
            return true;
        }

        /// <summary>单个范围分组是否满足（空格/逗号分隔的与关系）。</summary>
        /// <param name="group">分组文本。</param>
        /// <returns>满足返回 true。</returns>
        bool GroupSatisfied(StringView group) const
        {
            SizeType index = 0;
            const SizeType groupLength = group.Length();
            while (index < groupLength)
            {
                while (index < group.Length() &&
                       (group.Data()[index] == ' ' || group.Data()[index] == '\t' ||
                        group.Data()[index] == ','))
                {
                    ++index;
                }
                if (index >= group.Length()) { break; }
                String op;
                while (index < group.Length() &&
                       (group.Data()[index] == '>' || group.Data()[index] == '<' ||
                        group.Data()[index] == '=' || group.Data()[index] == '^' ||
                        group.Data()[index] == '~'))
                {
                    op.PushBack(group.Data()[index]);
                    ++index;
                }
                while (index < group.Length() &&
                       (group.Data()[index] == ' ' || group.Data()[index] == '\t'))
                {
                    ++index;
                }
                const SizeType start = index;
                while (index < group.Length() && group.Data()[index] != ' ' &&
                       group.Data()[index] != '\t' && group.Data()[index] != ',')
                {
                    ++index;
                }
                const StringView versionText(group.Data() + start, index - start);
                if (versionText.Length() == 0) { continue; }
                if (!TestComparator(op, versionText)) { return false; }
            }
            return true;
        }

        /// <summary>单个比较条件是否满足。</summary>
        /// <param name="op">操作符（空、=、&gt;、&gt;=、&lt;、&lt;=、^、~）。</param>
        /// <param name="text">版本文本（允许通配与前缀）。</param>
        /// <returns>满足返回 true。</returns>
        bool TestComparator(const String& op, StringView text) const
        {
            SemanticVersion target;
            Int32 wildcard = 0;
            if (!ParseLoose(text, target, wildcard)) { return false; }
            if (op.IsEmpty() || op == String("="))
            {
                if (wildcard == 3) { return true; }
                if (wildcard == 2) { return Major == target.Major; }
                if (wildcard == 1)
                {
                    return Major == target.Major && Minor == target.Minor;
                }
                return ComparePrecedence(target) == 0;
            }
            if (op == String("^"))
            {
                SemanticVersion upper;
                if (target.Major > 0) { upper = SemanticVersion(target.Major + 1, 0, 0); }
                else if (target.Minor > 0) { upper = SemanticVersion(0, target.Minor + 1, 0); }
                else { upper = SemanticVersion(0, 0, target.Patch + 1); }
                return ComparePrecedence(target) >= 0 && ComparePrecedence(upper) < 0;
            }
            if (op == String("~"))
            {
                SemanticVersion upper;
                if (wildcard >= 2) { upper = SemanticVersion(target.Major + 1, 0, 0); }
                else { upper = SemanticVersion(target.Major, target.Minor + 1, 0); }
                return ComparePrecedence(target) >= 0 && ComparePrecedence(upper) < 0;
            }
            if (op == String(">=")) { return ComparePrecedence(target) >= 0; }
            if (op == String(">")) { return ComparePrecedence(target) > 0; }
            if (op == String("<=")) { return ComparePrecedence(target) <= 0; }
            if (op == String("<")) { return ComparePrecedence(target) < 0; }
            return false;
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="out">输出。</param>
        /// <param name="value">整数。</param>
        static void AppendNumber(String& out, Int32 value)
        {
            if (value == 0) { out.PushBack('0'); return; }
            if (value < 0) { out.PushBack('-'); value = -value; }
            char digits[12] = {};
            Int32 count = 0;
            while (value > 0 && count < 11)
            {
                digits[count++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            while (count > 0) { out.PushBack(digits[--count]); }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_SEMVER_H
