#pragma once

// ============================================================================
//  Extension/PathRouteTable.h
//  多模式路径路由表（GlobPattern + PathTemplate 的组合层）
//
//  为什么放在 Extension 而不是本体
//  --------------------------------------------------------------------------
//    本模块把「本体 ASL/IO/PathTemplate.h」与「Extension/IO/Glob.h」组合起来；
//    本体不能反向依赖 Extension，所以组合层只能放 Extension。命名空间仍按
//    功能走 ASL::IO，不带 Extension。
//
//  解决什么
//  --------------------------------------------------------------------------
//    GlobPattern 已经能匹配单条 src/**/*.h，PathTemplate 能匹配单条
//    /api/users/{id} 并抽出参数，但真实路由是「一组模式」：/api/users/me
//    必须先于 /api/users/{id}，/api/** 必须兜底。逐个 if 判断既容易写错
//    顺序，也无法在多处复用。本模块把模式预编译 + 按 specificity 排序 +
//    首个命中返回这三件事收拢。
//
//  优先级（specificity）
//  --------------------------------------------------------------------------
//    纯字面段 > 含 * / ? / [] 的段 > {参数} 段 > {name*} / ** 兜底；
//    段数越多越具体；字面段越长分越高；** 与 catch-all 有额外惩罚。
//    同分时按注册顺序（先注册者优先）。
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 含 '{' 的模式按 PathTemplate 解析（可抽参数），其余按 GlobPattern；
//    * 模板解析失败或重复模式 Add 返回 false；
//    * 匹配前剥离路径里的 query（'?' 起）；glob 与模板一致；
//    * 只有模板路由会填参数字典；glob 路由不抽参数；
//    * TryMatch 按优先级返回首个命中，MatchAll 返回全部命中。
//
//  字面首段索引
//  --------------------------------------------------------------------------
//    默认开启：按「第一个字面段」把路由分桶，首段含通配/参数的路由放进
//    全检查候选。匹配时只验证桶内 + 全检查候选，避免每条路径都跑完整表。
//    用桶而不是 Trie：路径按「段」全匹配，Trie 的字节前缀语义会把 users
//    与 users2 误判为相关，反而要额外回验；桶是精确相等，O(1) 且无误命中。
//    SetIndexEnabled(false) 可退回全表扫描，两条路径结果必须一致。
// ============================================================================

#include "../../ASL/Collections/Dictionary.h"
#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/IO/PathTemplate.h"
#include "../../ASL/String.h"
#include "../IO/Glob.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace ASL::IO
{
    /// <summary>一条路由命中结果。</summary>
    /// <typeparam name="TValue">路由绑定的值类型。</typeparam>
    template <typename TValue>
    struct PathRouteMatch
    {
        /// <summary>命中的模式串。</summary>
        String Pattern;
        /// <summary>该模式绑定的值。</summary>
        TValue Value{};
    };

    /// <summary>按 specificity 排序的多模式路径路由表。</summary>
    /// <typeparam name="TValue">路由绑定的值类型（需可拷贝）。</typeparam>
    template <typename TValue>
    class PathRouteTable final
    {
    private:
        /// <summary>一条已注册的路由。</summary>
        struct Route
        {
            /// <summary>模式串。</summary>
            String Pattern;
            /// <summary>模板形式（仅模板路由有效）。</summary>
            PathTemplate Template;
            /// <summary>是否为模板路由。</summary>
            bool IsTemplate = false;
            /// <summary>优先级分数。</summary>
            Int32 Specificity = 0;
            /// <summary>注册顺序。</summary>
            SizeType Order = 0;
            /// <summary>绑定的值。</summary>
            TValue Value{};
        };

        /// <summary>已注册路由（按优先级排序）。</summary>
        std::vector<Route> routes_;
        /// <summary>下一个注册序号。</summary>
        SizeType nextOrder_ = 0;
        /// <summary>glob 匹配是否忽略 ASCII 大小写。</summary>
        bool ignoreCase_ = false;
        /// <summary>字面首段 → 已排序的路由下标。</summary>
        std::unordered_map<std::string, std::vector<SizeType>> literalIndex_;
        /// <summary>首段含通配/参数、必须每次都检查的路由下标。</summary>
        std::vector<SizeType> wildcardCandidates_;
        /// <summary>是否启用字面首段索引。</summary>
        bool useIndex_ = true;

        /// <summary>按 '/' 切分并跳过空段。</summary>
        /// <param name="text">文本。</param>
        /// <returns>段列表。</returns>
        [[nodiscard]] static std::vector<std::string> SplitSegments(const String& text)
        {
            std::vector<std::string> result;
            std::string current;
            for (SizeType i = 0; i < text.Length(); ++i)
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

        /// <summary>段是否为纯字面（不含通配字符与花括号）。</summary>
        /// <param name="segment">单个路径段。</param>
        /// <returns>是字面段时 true。</returns>
        [[nodiscard]] static bool IsLiteralSegment(const std::string& segment) noexcept
        {
            for (const char c : segment)
            {
                if (c == '*' || c == '?' || c == '[' || c == '{' || c == '}')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>按需把段小写化（索引键与路径首段用同一规则）。</summary>
        /// <param name="segment">单个路径段。</param>
        /// <returns>索引键。</returns>
        [[nodiscard]] std::string NormalizeSegment(const std::string& segment) const
        {
            std::string result = segment;
            if (ignoreCase_)
            {
                for (char& c : result)
                {
                    if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                }
            }
            return result;
        }

        /// <summary>按当前 routes_ 的顺序重建索引（下标即优先级顺序）。</summary>
        void RebuildIndex()
        {
            literalIndex_.clear();
            wildcardCandidates_.clear();
            for (SizeType i = 0; i < routes_.size(); ++i)
            {
                const std::vector<std::string> segments =
                    SplitSegments(routes_[i].Pattern);
                if (segments.empty() || !IsLiteralSegment(segments[0]))
                {
                    wildcardCandidates_.push_back(i);
                }
                else
                {
                    literalIndex_[NormalizeSegment(segments[0])].push_back(i);
                }
            }
        }

        /// <summary>给出本次匹配需要验证的路由下标（升序去重）。</summary>
        /// <param name="cleanPath">已剥离 query 的路径。</param>
        /// <returns>候选下标列表。</returns>
        [[nodiscard]] std::vector<SizeType> CandidatesFor(const String& cleanPath) const
        {
            std::vector<SizeType> result;
            if (!useIndex_)
            {
                result.reserve(routes_.size());
                for (SizeType i = 0; i < routes_.size(); ++i) { result.push_back(i); }
                return result;
            }
            result = wildcardCandidates_;
            const std::vector<std::string> segments = SplitSegments(cleanPath);
            if (!segments.empty())
            {
                const auto found = literalIndex_.find(NormalizeSegment(segments[0]));
                if (found != literalIndex_.end())
                {
                    result.insert(result.end(), found->second.begin(), found->second.end());
                }
            }
            std::sort(result.begin(), result.end());
            result.erase(std::unique(result.begin(), result.end()), result.end());
            return result;
        }

        /// <summary>剥离路径中的 query 部分。</summary>
        /// <param name="path">原始路径。</param>
        /// <returns>不含 query 的路径。</returns>
        [[nodiscard]] static String StripQuery(const String& path)
        {
            for (SizeType i = 0; i < path.Length(); ++i)
            {
                if (path.Data()[i] == '?')
                {
                    return path.SubString(0, i);
                }
            }
            return path;
        }

        /// <summary>计算模式的优先级分数。</summary>
        /// <param name="pattern">模式串。</param>
        /// <returns>分数；越大越具体。</returns>
        [[nodiscard]] static Int32 Score(const String& pattern)
        {
            const std::vector<std::string> segments = SplitSegments(pattern);
            Int32 score = static_cast<Int32>(segments.size()) * 2;
            for (const std::string& segment : segments)
            {
                if (segment == "**")
                {
                    score -= 20;
                    continue;
                }
                bool wildcard = false;
                bool parameter = false;
                bool catchAll = false;
                for (const char c : segment)
                {
                    if (c == '*' || c == '?' || c == '[') { wildcard = true; }
                    if (c == '{') { parameter = true; }
                }
                catchAll = parameter && segment.find('*') != std::string::npos;
                if (catchAll) { score -= 10; }
                else if (parameter) { score += 2; }
                else if (wildcard) { score += 4; }
                else { score += 20 + static_cast<Int32>(segment.size()); }
            }
            return score;
        }

        /// <summary>按优先级重排路由（同分保持注册顺序）。</summary>
        void Sort()
        {
            std::stable_sort(routes_.begin(), routes_.end(),
                             [](const Route& left, const Route& right)
                             {
                                 if (left.Specificity != right.Specificity)
                                 {
                                     return left.Specificity > right.Specificity;
                                 }
                                 return left.Order < right.Order;
                             });
        }

    public:
        /// <summary>构造路由表。</summary>
        /// <param name="ignoreCase">glob 匹配是否忽略 ASCII 大小写。</param>
        explicit PathRouteTable(bool ignoreCase = false)
            : ignoreCase_(ignoreCase)
        {}

        /// <summary>注册一条路由。</summary>
        /// <param name="pattern">glob 模式或路径模板。</param>
        /// <param name="value">绑定的值。</param>
        /// <returns>成功时 true；重复模式或非法模板返回 false。</returns>
        bool Add(const String& pattern, const TValue& value)
        {
            for (const Route& route : routes_)
            {
                if (route.Pattern == pattern) { return false; }
            }
            Route route;
            route.Pattern = pattern;
            route.Value = value;
            route.Order = nextOrder_++;
            route.Specificity = Score(pattern);
            const bool looksLikeTemplate =
                pattern.IndexOf('{') != InvalidIndex ||
                pattern.IndexOf('}') != InvalidIndex;
            if (looksLikeTemplate)
            {
                if (!PathTemplate::TryParse(pattern, route.Template)) { return false; }
                route.IsTemplate = true;
            }
            routes_.push_back(route);
            Sort();
            RebuildIndex();
            return true;
        }

        /// <summary>删除一条路由。</summary>
        /// <param name="pattern">模式串。</param>
        /// <returns>存在并删除时 true。</returns>
        bool Remove(const String& pattern)
        {
            for (SizeType i = 0; i < routes_.size(); ++i)
            {
                if (routes_[i].Pattern == pattern)
                {
                    routes_.erase(routes_.begin() + static_cast<std::ptrdiff_t>(i));
                    RebuildIndex();
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部路由。</summary>
        void Clear() noexcept
        {
            routes_.clear();
            nextOrder_ = 0;
            literalIndex_.clear();
            wildcardCandidates_.clear();
        }

        /// <summary>开关字面首段索引（关闭后退化为全表扫描）。</summary>
        /// <param name="enabled">是否启用。</param>
        void SetIndexEnabled(bool enabled)
        {
            useIndex_ = enabled;
            if (enabled) { RebuildIndex(); }
        }

        /// <summary>索引是否启用。</summary>
        /// <returns>启用时 true。</returns>
        [[nodiscard]] bool IsIndexEnabled() const noexcept { return useIndex_; }

        /// <summary>索引中的字面首段桶数。</summary>
        /// <returns>桶数。</returns>
        [[nodiscard]] SizeType IndexSize() const noexcept
        {
            return static_cast<SizeType>(literalIndex_.size());
        }

        /// <summary>已注册路由数。</summary>
        /// <returns>路由数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return static_cast<SizeType>(routes_.size());
        }

        /// <summary>按优先级列出全部模式。</summary>
        /// <returns>模式列表。</returns>
        [[nodiscard]] Collections::List<String> Patterns() const
        {
            Collections::List<String> result;
            for (const Route& route : routes_) { result.Add(route.Pattern); }
            return result;
        }

        /// <summary>查询模式的优先级分数（不注册）。</summary>
        /// <param name="pattern">模式串。</param>
        /// <returns>分数。</returns>
        [[nodiscard]] static Int32 SpecificityOf(const String& pattern)
        {
            return Score(pattern);
        }

        /// <summary>按优先级返回首个命中的路由。</summary>
        /// <param name="path">待匹配路径（可带 query）。</param>
        /// <param name="value">输出：命中路由绑定的值。</param>
        /// <param name="matchedPattern">输出：命中的模式串。</param>
        /// <param name="parameters">可选输出：模板路由抽出的参数；失败时不清空。</param>
        /// <returns>有命中时 true。</returns>
        [[nodiscard]] bool TryMatch(const String& path, TValue& value,
                                    String& matchedPattern,
                                    Collections::Dictionary<String, String>* parameters = nullptr) const
        {
            const String cleanPath = StripQuery(path);
            for (const SizeType index : CandidatesFor(cleanPath))
            {
                const Route& route = routes_[index];
                if (route.IsTemplate)
                {
                    Collections::Dictionary<String, String> captured;
                    if (!route.Template.TryMatch(cleanPath, captured)) { continue; }
                    if (parameters != nullptr)
                    {
                        parameters->Clear();
                        const Collections::List<String> names = route.Template.ParameterNames();
                        for (SizeType i = 0; i < names.Count(); ++i)
                        {
                            String item;
                            if (captured.TryGetValue(names[i], item))
                            {
                                parameters->TryAdd(names[i], item);
                            }
                        }
                    }
                    value = route.Value;
                    matchedPattern = route.Pattern;
                    return true;
                }
                if (GlobPattern::Match(route.Pattern, cleanPath, ignoreCase_))
                {
                    if (parameters != nullptr) { parameters->Clear(); }
                    value = route.Value;
                    matchedPattern = route.Pattern;
                    return true;
                }
            }
            return false;
        }

        /// <summary>返回全部命中路由（按优先级）。</summary>
        /// <param name="path">待匹配路径（可带 query）。</param>
        /// <returns>命中列表。</returns>
        [[nodiscard]] Collections::List<PathRouteMatch<TValue>> MatchAll(const String& path) const
        {
            const String cleanPath = StripQuery(path);
            Collections::List<PathRouteMatch<TValue>> result;
            for (const SizeType index : CandidatesFor(cleanPath))
            {
                const Route& route = routes_[index];
                bool matched = false;
                if (route.IsTemplate)
                {
                    Collections::Dictionary<String, String> ignored;
                    matched = route.Template.TryMatch(cleanPath, ignored);
                }
                else
                {
                    matched = GlobPattern::Match(route.Pattern, cleanPath, ignoreCase_);
                }
                if (matched)
                {
                    PathRouteMatch<TValue> item;
                    item.Pattern = route.Pattern;
                    item.Value = route.Value;
                    result.Add(item);
                }
            }
            return result;
        }
    };
}
