#pragma once

// ============================================================================
//  ASL/IO/PathTemplate.h
//  路径段模板：反向匹配（路由）与正向填充
//
//  与 UriTemplate 的分工
//  --------------------------------------------------------------------------
//    Extension/Net/UriTemplate.h 实现 RFC 6570 表达式展开（{?a,b}、{/var} 等），
//    是「正向」的；本模块处理服务端路由那种「按段匹配」的场景：
//        /api/users/{id}/orders/{orderId}
//    既能从实际路径里抽出参数，也能用参数把模板填回路径。两者不重叠。
//
//  语法
//  --------------------------------------------------------------------------
//    字面段        api、users.json
//    {name}        捕获一个路径段
//    *             匹配任意单个段（不捕获，不可展开）
//    {name*}       捕获剩余所有段（只能是最后一段，名字去掉星号）
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 前导 / 尾随 / 连续的 '/' 一律忽略；query（'?' 起）在匹配前剥离；
//    * 路径段按 RFC 3986 百分号解码后再比较或捕获，'+' 不转空格；
//    * 展开时对参数值做百分号编码，{name*} 保留值里的 '/' 作为分隔符；
//    * 字面段大小写敏感；参数名只允许 [A-Za-z0-9_] 且不可重复；
//    * 匹配失败不会修改传入的参数字典。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <string>
#include <utility>
#include <vector>

namespace ASL::IO
{
    /// <summary>路径段模板（反向匹配 + 正向填充）。</summary>
    class PathTemplate final
    {
    private:
        /// <summary>段类型。</summary>
        enum class SegmentKind : UInt8
        {
            /// <summary>字面段。</summary>
            Literal,
            /// <summary>捕获单段的参数。</summary>
            Parameter,
            /// <summary>不捕获的单段通配。</summary>
            Wildcard,
            /// <summary>捕获剩余所有段的参数。</summary>
            CatchAll
        };

        /// <summary>一个模板段。</summary>
        struct Segment
        {
            /// <summary>段类型。</summary>
            SegmentKind Kind = SegmentKind::Literal;
            /// <summary>字面文本或参数名。</summary>
            String Text;
        };

        /// <summary>段列表。</summary>
        Collections::List<Segment> segments_;
        /// <summary>原始模板文本。</summary>
        String pattern_;
        /// <summary>模板是否合法。</summary>
        bool valid_ = false;
        /// <summary>是否存在 catch-all 段。</summary>
        bool hasCatchAll_ = false;

        /// <summary>字符是否为十六进制数字。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是十六进制数字时 true。</returns>
        [[nodiscard]] static bool IsHex(char c) noexcept
        {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
                   (c >= 'A' && c <= 'F');
        }

        /// <summary>十六进制字符转数值。</summary>
        /// <param name="c">字符。</param>
        /// <returns>0..15。</returns>
        [[nodiscard]] static UInt8 HexValue(char c) noexcept
        {
            if (c >= '0' && c <= '9') { return static_cast<UInt8>(c - '0'); }
            if (c >= 'a' && c <= 'f') { return static_cast<UInt8>(c - 'a' + 10); }
            return static_cast<UInt8>(c - 'A' + 10);
        }

        /// <summary>字符是否为 RFC 3986 unreserved。</summary>
        /// <param name="c">字符。</param>
        /// <returns>可原样保留时 true。</returns>
        [[nodiscard]] static bool IsUnreserved(unsigned char c) noexcept
        {
            return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                   (c >= '0' && c <= '9') ||
                   c == '-' || c == '.' || c == '_' || c == '~';
        }

        /// <summary>按 '/' 切分并跳过空段。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="dropFromQuestionMark">是否剥离 '?' 及其后内容。</param>
        /// <returns>段列表。</returns>
        [[nodiscard]] static std::vector<std::string> SplitSegments(
            const String& text, bool dropFromQuestionMark)
        {
            const SizeType length = text.Length();
            SizeType end = length;
            if (dropFromQuestionMark)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    if (text.Data()[i] == '?') { end = i; break; }
                }
            }
            std::vector<std::string> result;
            std::string current;
            for (SizeType i = 0; i < end; ++i)
            {
                const char c = text.Data()[i];
                if (c == '/')
                {
                    if (!current.empty()) { result.push_back(current); current.clear(); }
                }
                else
                {
                    current.push_back(c);
                }
            }
            if (!current.empty()) { result.push_back(current); }
            return result;
        }

        /// <summary>百分号解码（非法转义原样保留，'+' 不转空格）。</summary>
        /// <param name="text">已编码文本。</param>
        /// <returns>解码后的字节串。</returns>
        [[nodiscard]] static std::string PercentDecode(const std::string& text)
        {
            std::string result;
            result.reserve(text.size());
            for (SizeType i = 0; i < text.size(); ++i)
            {
                if (text[i] == '%' && i + 2 < text.size() &&
                    IsHex(text[i + 1]) && IsHex(text[i + 2]))
                {
                    result.push_back(static_cast<char>(
                        (HexValue(text[i + 1]) << 4) | HexValue(text[i + 2])));
                    i += 2;
                }
                else
                {
                    result.push_back(text[i]);
                }
            }
            return result;
        }

        /// <summary>百分号编码。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="allowSlash">是否保留 '/' 不编码。</param>
        /// <returns>编码后的字节串。</returns>
        [[nodiscard]] static std::string PercentEncode(const std::string& text,
                                                       bool allowSlash)
        {
            static const char* const digits = "0123456789ABCDEF";
            std::string result;
            result.reserve(text.size());
            for (const char c : text)
            {
                const unsigned char byte = static_cast<unsigned char>(c);
                if (IsUnreserved(byte) || (allowSlash && c == '/'))
                {
                    result.push_back(c);
                }
                else
                {
                    result.push_back('%');
                    result.push_back(digits[byte >> 4]);
                    result.push_back(digits[byte & 0x0F]);
                }
            }
            return result;
        }

        /// <summary>参数名是否合法（[A-Za-z0-9_]，非空）。</summary>
        /// <param name="name">候选名字。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool IsValidName(const std::string& name) noexcept
        {
            if (name.empty()) { return false; }
            for (const char c : name)
            {
                const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                                (c >= '0' && c <= '9') || c == '_';
                if (!ok) { return false; }
            }
            return true;
        }

        /// <summary>把 std::string 转成 String（空串不触碰空指针）。</summary>
        /// <param name="text">字节串。</param>
        /// <returns>字符串。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return text.empty()
                 ? String()
                 : String(text.data(), static_cast<SizeType>(text.size()));
        }

        /// <summary>解析模板文本。</summary>
        /// <param name="pattern">模板。</param>
        /// <returns>合法时 true。</returns>
        bool Build(const String& pattern)
        {
            segments_ = Collections::List<Segment>();
            pattern_ = pattern;
            valid_ = false;
            hasCatchAll_ = false;
            const std::vector<std::string> parts = SplitSegments(pattern, false);
            std::vector<std::string> names;
            for (SizeType i = 0; i < parts.size(); ++i)
            {
                const std::string& part = parts[i];
                Segment segment;
                if (part == "*")
                {
                    segment.Kind = SegmentKind::Wildcard;
                }
                else if (part.size() >= 3 && part.front() == '{' && part.back() == '}')
                {
                    std::string name = part.substr(1, part.size() - 2);
                    if (!name.empty() && name.back() == '*')
                    {
                        name.pop_back();
                        segment.Kind = SegmentKind::CatchAll;
                    }
                    else
                    {
                        segment.Kind = SegmentKind::Parameter;
                    }
                    if (!IsValidName(name)) { return false; }
                    for (const std::string& existing : names)
                    {
                        if (existing == name) { return false; }
                    }
                    if (segment.Kind == SegmentKind::CatchAll)
                    {
                        if (i + 1 != parts.size() || hasCatchAll_) { return false; }
                        hasCatchAll_ = true;
                    }
                    names.push_back(name);
                    segment.Text = MakeString(name);
                }
                else if (part.find('{') != std::string::npos ||
                         part.find('}') != std::string::npos ||
                         part.find('*') != std::string::npos)
                {
                    return false;   // 半截花括号 / 段内通配
                }
                else
                {
                    segment.Kind = SegmentKind::Literal;
                    segment.Text = MakeString(part);
                }
                segments_.Add(segment);
            }
            valid_ = true;
            return true;
        }

    public:
        /// <summary>构造空（无效）模板。</summary>
        PathTemplate() = default;

        /// <summary>按模板文本构造；非法模板抛 ArgumentException。</summary>
        /// <param name="pattern">模板文本。</param>
        explicit PathTemplate(const String& pattern)
        {
            if (!Build(pattern))
            {
                Runtime::ThrowHelpers::ThrowArgument("invalid path template", "pattern");
            }
        }

        /// <summary>尝试解析模板。</summary>
        /// <param name="pattern">模板文本。</param>
        /// <param name="result">输出模板；失败时重置为空模板。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool TryParse(const String& pattern, PathTemplate& result)
        {
            return result.Build(pattern);
        }

        /// <summary>解析模板，失败抛 ArgumentException。</summary>
        /// <param name="pattern">模板文本。</param>
        /// <returns>模板对象。</returns>
        [[nodiscard]] static PathTemplate Parse(const String& pattern)
        {
            return PathTemplate(pattern);
        }

        /// <summary>模板是否合法可用。</summary>
        /// <returns>可用时 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid_; }

        /// <summary>原始模板文本。</summary>
        /// <returns>模板文本。</returns>
        [[nodiscard]] const String& Pattern() const noexcept { return pattern_; }

        /// <summary>模板段数（空段不计）。</summary>
        /// <returns>段数。</returns>
        [[nodiscard]] SizeType SegmentCount() const noexcept { return segments_.Count(); }

        /// <summary>是否含 catch-all 段。</summary>
        /// <returns>含 {name*} 时 true。</returns>
        [[nodiscard]] bool HasCatchAll() const noexcept { return hasCatchAll_; }

        /// <summary>列出全部参数名（按出现顺序）。</summary>
        /// <returns>参数名列表。</returns>
        [[nodiscard]] Collections::List<String> ParameterNames() const
        {
            Collections::List<String> result;
            const SizeType segments_Count = segments_.Count();
            for (SizeType i = 0; i < segments_Count; ++i)
            {
                if (segments_[i].Kind == SegmentKind::Parameter ||
                    segments_[i].Kind == SegmentKind::CatchAll)
                {
                    result.Add(segments_[i].Text);
                }
            }
            return result;
        }

        /// <summary>用模板匹配实际路径并抽取参数。</summary>
        /// <param name="path">实际路径（可带 query）。</param>
        /// <param name="values">输出参数字典；仅在成功时被清空并重写。</param>
        /// <returns>匹配成功时 true。</returns>
        [[nodiscard]] bool TryMatch(const String& path,
                                    Collections::Dictionary<String, String>& values) const
        {
            if (!valid_) { return false; }
            const std::vector<std::string> actual = SplitSegments(path, true);
            std::vector<std::pair<String, String>> captured;
            SizeType templateIndex = 0;
            for (; templateIndex < segments_.Count(); ++templateIndex)
            {
                const Segment& segment = segments_[templateIndex];
                if (segment.Kind == SegmentKind::CatchAll)
                {
                    std::string rest;
                    for (SizeType i = templateIndex; i < actual.size(); ++i)
                    {
                        if (!rest.empty()) { rest.push_back('/'); }
                        rest += actual[i];
                    }
                    captured.emplace_back(segment.Text, MakeString(PercentDecode(rest)));
                    templateIndex = segments_.Count();
                    break;
                }
                if (templateIndex >= actual.size()) { return false; }
                const std::string decoded = PercentDecode(actual[templateIndex]);
                if (segment.Kind == SegmentKind::Literal)
                {
                    const String literal = MakeString(decoded);
                    if (!(literal == segment.Text)) { return false; }
                }
                else if (segment.Kind == SegmentKind::Parameter)
                {
                    captured.emplace_back(segment.Text, MakeString(decoded));
                }
            }
            if (templateIndex < segments_.Count()) { return false; }
            if (!hasCatchAll_ && actual.size() != segments_.Count()) { return false; }
            values.Clear();
            for (const auto& item : captured) { values.TryAdd(item.first, item.second); }
            return true;
        }

        /// <summary>仅判断是否匹配（不抽取参数）。</summary>
        /// <param name="path">实际路径。</param>
        /// <returns>匹配成功时 true。</returns>
        [[nodiscard]] bool IsMatch(const String& path) const
        {
            Collections::Dictionary<String, String> ignored;
            return TryMatch(path, ignored);
        }

        /// <summary>用参数填充模板，生成路径。</summary>
        /// <param name="values">参数字典。</param>
        /// <param name="result">输出路径。</param>
        /// <returns>参数齐全且模板不含 '*' 通配段时 true。</returns>
        [[nodiscard]] bool TryExpand(const Collections::Dictionary<String, String>& values,
                                     String& result) const
        {
            if (!valid_) { return false; }
            std::string output;
            const SizeType segments_Count = segments_.Count();
            for (SizeType i = 0; i < segments_Count; ++i)
            {
                const Segment& segment = segments_[i];
                output.push_back('/');
                if (segment.Kind == SegmentKind::Literal)
                {
                    output += PercentEncode(
                        std::string(segment.Text.Data(), segment.Text.Length()), false);
                }
                else if (segment.Kind == SegmentKind::Wildcard)
                {
                    return false;   // 通配段没有可填充的值
                }
                else
                {
                    String value;
                    if (!values.TryGetValue(segment.Text, value) || value.IsEmpty())
                    {
                        return false;
                    }
                    output += PercentEncode(
                        std::string(value.Data(), value.Length()),
                        segment.Kind == SegmentKind::CatchAll);
                }
            }
            if (output.empty()) { output = "/"; }
            result = MakeString(output);
            return true;
        }
    };
}
