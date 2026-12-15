#pragma once

// ============================================================================
//  ASL/Net/Http/ConditionalRequests.h
//  服务端前置条件求值（RFC 9110 §13.1 / §13.2.2）
//
//  与 HttpCachePolicy 的分工
//  --------------------------------------------------------------------------
//    HttpCachePolicy 站在**客户端缓存**一侧：算新鲜度、判断缓存副本能否直接
//    复用、以及在回源时是否该回 304。它只用到 If-None-Match / If-Modified-Since
//    这一对「缓存验证器」。
//    本头站在**源站**一侧，补齐乐观并发控制所需的完整前置条件：
//      If-Match（强比较，PUT/DELETE 的 CAS）、If-Unmodified-Since、
//      If-None-Match（弱比较）、If-Modified-Since，以及 412 / 304 / 放行的决策。
//    If-Range 属于 RangeRequests，不在这里重复实现。
//
//  求值顺序（RFC 9110 §13.2.2，顺序错了结果就会错）
//  --------------------------------------------------------------------------
//    1. 有 If-Match 时用**强比较**；不匹配立即 412，匹配则继续；
//    2. 无 If-Match 而有 If-Unmodified-Since：表示体已变更则 412；
//    3. 有 If-None-Match 时用**弱比较**：命中 + GET/HEAD → 304，
//       命中 + 其它方法 → 412；不命中则继续；
//    4. 无 If-None-Match 而 GET/HEAD 带 If-Modified-Since：未变更 → 304；
//    5. 其余放行。
//
//  实现要点
//  --------------------------------------------------------------------------
//    * 强比较要求双方都不是 W/ 弱标签；弱比较忽略 W/；
//    * 逗号列表解析尊重引号，ETag 内部的逗号不会被误当作分隔符；
//    * "*" 表示「当前存在表示体」，资源不存在时一律不匹配；
//    * HTTP-date 只有秒精度，比较统一走 Unix 秒；非法日期按 RFC 忽略该条件；
//    * 方法名按 ASCII 大写规范化后判定 GET / HEAD。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Time/DateTime.h"
#include "HttpDate.h"

#include <string>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>前置条件求值结论。</summary>
    enum class PreconditionOutcome : UInt8
    {
        /// <summary>条件通过，继续正常处理请求。</summary>
        Proceed,
        /// <summary>命中缓存验证器，返回 304。</summary>
        NotModified,
        /// <summary>前置条件失败，返回 412。</summary>
        PreconditionFailed
    };

    /// <summary>一次请求里与前置条件相关的输入（空串表示未带该头）。</summary>
    struct ConditionalRequest
    {
        /// <summary>请求方法名。</summary>
        String Method;
        /// <summary>If-Match 头原文。</summary>
        String IfMatch;
        /// <summary>If-None-Match 头原文。</summary>
        String IfNoneMatch;
        /// <summary>If-Modified-Since 头原文。</summary>
        String IfModifiedSince;
        /// <summary>If-Unmodified-Since 头原文。</summary>
        String IfUnmodifiedSince;
    };

    /// <summary>目标资源当前表示体的状态。</summary>
    struct RepresentationState
    {
        /// <summary>资源是否存在（影响 "*" 的匹配）。</summary>
        bool Exists = true;
        /// <summary>当前 ETag，可带引号或 W/ 前缀；空串表示没有 ETag。</summary>
        String ETag;
        /// <summary>是否已知 Last-Modified。</summary>
        bool HasLastModified = false;
        /// <summary>当前表示体的最后修改时刻（UTC）。</summary>
        Time::DateTime LastModifiedUtc;
    };

    /// <summary>前置条件求值结果。</summary>
    struct PreconditionResult
    {
        /// <summary>处理结论。</summary>
        PreconditionOutcome Outcome = PreconditionOutcome::Proceed;
        /// <summary>建议的 HTTP 状态码（200 / 304 / 412）。</summary>
        Int32 StatusCode = 200;
        /// <summary>决策原因，便于日志与审计。</summary>
        String Reason;
        /// <summary>是否评估了 If-Match。</summary>
        bool EvaluatedIfMatch = false;
        /// <summary>是否评估了 If-None-Match。</summary>
        bool EvaluatedIfNoneMatch = false;
        /// <summary>是否因日期无法解析而忽略了某个日期条件。</summary>
        bool IgnoredMalformedDate = false;
    };

    /// <summary>解析后的单个实体标签。</summary>
    struct EntityTagValue
    {
        /// <summary>去掉 W/ 与引号后的标签内容。</summary>
        String Value;
        /// <summary>是否为弱标签。</summary>
        bool IsWeak = false;
        /// <summary>是否为通配符 "*"。</summary>
        bool IsWildcard = false;
        /// <summary>是否为可比较的合法标签。</summary>
        bool IsValid = false;
    };

    /// <summary>服务端前置条件求值。</summary>
    class ConditionalRequests final
    {
    private:
        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>ASCII 大写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>大写文本。</returns>
        [[nodiscard]] static std::string Upper(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (c >= 'a' && c <= 'z') { c = static_cast<char>(c - 'a' + 'A'); }
            }
            return result;
        }

        /// <summary>去掉首尾 OWS。</summary>
        /// <param name="text">文本。</param>
        /// <returns>修剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            std::string::size_type begin = 0;
            std::string::size_type end = text.size();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.substr(begin, end - begin);
        }

        /// <summary>解析单个实体标签文本。</summary>
        /// <param name="raw">标签原文（不含列表分隔符）。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static EntityTagValue ParseSingle(const std::string& raw)
        {
            EntityTagValue tag;
            std::string text = Trim(raw);
            if (text.empty()) { return tag; }
            if (text == "*")
            {
                tag.IsWildcard = true;
                tag.IsValid = true;
                return tag;
            }
            if (text.size() >= 2 &&
                (text[0] == 'w' || text[0] == 'W') && text[1] == '/')
            {
                tag.IsWeak = true;
                text = Trim(text.substr(2));
            }
            if (text.size() >= 2 && text.front() == '"' && text.back() == '"')
            {
                text = text.substr(1, text.size() - 2);
            }
            if (text.empty()) { return tag; }
            tag.Value = MakeString(text);
            tag.IsValid = true;
            return tag;
        }

        /// <summary>把一个列表条目追加进结果（跳过无效条目）。</summary>
        /// <param name="result">结果列表。</param>
        /// <param name="raw">条目原文。</param>
        static void AppendTag(Collections::List<EntityTagValue>& result,
                              const std::string& raw)
        {
            const EntityTagValue tag = ParseSingle(raw);
            if (tag.IsValid) { result.Add(tag); }
        }

        /// <summary>判断方法是否为 GET / HEAD。</summary>
        /// <param name="method">方法名。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool IsReadMethod(const String& method)
        {
            const std::string name = Upper(Trim(ToStd(method)));
            return name == "GET" || name == "HEAD";
        }

        /// <summary>把 HTTP-date 解析成 Unix 秒。</summary>
        /// <param name="text">日期头原文。</param>
        /// <param name="seconds">解析结果。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool TryDateSeconds(const String& text, Int64& seconds)
        {
            Time::DateTime value;
            if (!HttpDate::TryParse(text, value)) { return false; }
            seconds = value.ToUnixTimeSeconds();
            return true;
        }

        /// <summary>列表与当前表示体是否匹配。</summary>
        /// <param name="header">条件头原文。</param>
        /// <param name="state">当前表示体状态。</param>
        /// <param name="strong">是否使用强比较。</param>
        /// <returns>命中时 true。</returns>
        [[nodiscard]] static bool MatchList(const String& header,
                                            const RepresentationState& state, bool strong)
        {
            const Collections::List<EntityTagValue> tags = ParseETagList(header);
            if (tags.IsEmpty()) { return false; }
            const EntityTagValue current = ParseSingle(ToStd(state.ETag));
            for (SizeType i = 0; i < tags.Count(); ++i)
            {
                const EntityTagValue& candidate = tags[i];
                if (candidate.IsWildcard)
                {
                    if (state.Exists) { return true; }
                    continue;
                }
                // 资源不存在时，具体标签一律不匹配（避免 PUT 误命中并发控制）
                if (!state.Exists || !current.IsValid || current.IsWildcard) { continue; }
                if (candidate.Value != current.Value) { continue; }
                if (strong && (candidate.IsWeak || current.IsWeak)) { continue; }
                return true;
            }
            return false;
        }

        /// <summary>构造失败结论。</summary>
        /// <param name="reason">原因。</param>
        /// <returns>412 结果。</returns>
        [[nodiscard]] static PreconditionResult Failed(const String& reason)
        {
            PreconditionResult result;
            result.Outcome = PreconditionOutcome::PreconditionFailed;
            result.StatusCode = 412;
            result.Reason = reason;
            return result;
        }

        /// <summary>构造未修改结论。</summary>
        /// <param name="reason">原因。</param>
        /// <returns>304 结果。</returns>
        [[nodiscard]] static PreconditionResult NotModifiedResult(const String& reason)
        {
            PreconditionResult result;
            result.Outcome = PreconditionOutcome::NotModified;
            result.StatusCode = 304;
            result.Reason = reason;
            return result;
        }

    public:
        /// <summary>解析逗号分隔的实体标签列表（引号内的逗号不切分）。</summary>
        /// <param name="text">头原文，可含 W/ 前缀、引号与 "*"。</param>
        /// <returns>有效标签列表。</returns>
        [[nodiscard]] static Collections::List<EntityTagValue> ParseETagList(
            const String& text)
        {
            Collections::List<EntityTagValue> result;
            const std::string source = ToStd(text);
            std::string current;
            bool inQuotes = false;
            for (const char c : source)
            {
                if (c == '"')
                {
                    inQuotes = !inQuotes;
                    current += c;
                }
                else if (c == ',' && !inQuotes)
                {
                    AppendTag(result, current);
                    current.clear();
                }
                else
                {
                    current += c;
                }
            }
            AppendTag(result, current);
            return result;
        }

        /// <summary>两个实体标签的强比较（双方均非弱标签且内容相同）。</summary>
        /// <param name="left">左侧标签。</param>
        /// <param name="right">右侧标签。</param>
        /// <returns>强相等时 true。</returns>
        [[nodiscard]] static bool StrongCompare(const String& left, const String& right)
        {
            const EntityTagValue a = ParseSingle(ToStd(left));
            const EntityTagValue b = ParseSingle(ToStd(right));
            if (!a.IsValid || !b.IsValid || a.IsWildcard || b.IsWildcard) { return false; }
            return !a.IsWeak && !b.IsWeak && a.Value == b.Value;
        }

        /// <summary>两个实体标签的弱比较（忽略 W/ 前缀）。</summary>
        /// <param name="left">左侧标签。</param>
        /// <param name="right">右侧标签。</param>
        /// <returns>弱相等时 true。</returns>
        [[nodiscard]] static bool WeakCompare(const String& left, const String& right)
        {
            const EntityTagValue a = ParseSingle(ToStd(left));
            const EntityTagValue b = ParseSingle(ToStd(right));
            if (!a.IsValid || !b.IsValid || a.IsWildcard || b.IsWildcard) { return false; }
            return a.Value == b.Value;
        }

        /// <summary>按 RFC 9110 §13.2.2 顺序求值全部前置条件。</summary>
        /// <param name="request">请求里的条件头与方法。</param>
        /// <param name="state">资源当前表示体状态。</param>
        /// <returns>放行 / 304 / 412 决策及原因。</returns>
        [[nodiscard]] static PreconditionResult Evaluate(const ConditionalRequest& request,
                                                         const RepresentationState& state)
        {
            PreconditionResult result;
            const bool readMethod = IsReadMethod(request.Method);

            if (!request.IfMatch.IsEmpty())
            {
                result.EvaluatedIfMatch = true;
                if (!MatchList(request.IfMatch, state, true))
                {
                    PreconditionResult failed = Failed(String("If-Match 强比较未命中"));
                    failed.EvaluatedIfMatch = true;
                    return failed;
                }
            }
            else if (!request.IfUnmodifiedSince.IsEmpty())
            {
                Int64 since = 0;
                if (!TryDateSeconds(request.IfUnmodifiedSince, since))
                {
                    result.IgnoredMalformedDate = true;
                }
                else if (state.HasLastModified &&
                         state.LastModifiedUtc.ToUnixTimeSeconds() > since)
                {
                    PreconditionResult failed = Failed(String("If-Unmodified-Since：资源已变更"));
                    return failed;
                }
            }

            if (!request.IfNoneMatch.IsEmpty())
            {
                result.EvaluatedIfNoneMatch = true;
                if (MatchList(request.IfNoneMatch, state, false))
                {
                    if (readMethod)
                    {
                        PreconditionResult unchanged = NotModifiedResult(
                            String("If-None-Match 弱比较命中"));
                        unchanged.EvaluatedIfMatch = result.EvaluatedIfMatch;
                        unchanged.EvaluatedIfNoneMatch = true;
                        unchanged.IgnoredMalformedDate = result.IgnoredMalformedDate;
                        return unchanged;
                    }
                    PreconditionResult failed = Failed(
                        String("If-None-Match 命中但方法不是 GET/HEAD"));
                    failed.EvaluatedIfMatch = result.EvaluatedIfMatch;
                    failed.EvaluatedIfNoneMatch = true;
                    failed.IgnoredMalformedDate = result.IgnoredMalformedDate;
                    return failed;
                }
            }
            else if (readMethod && !request.IfModifiedSince.IsEmpty())
            {
                Int64 since = 0;
                if (!TryDateSeconds(request.IfModifiedSince, since))
                {
                    result.IgnoredMalformedDate = true;
                }
                else if (state.HasLastModified &&
                         state.LastModifiedUtc.ToUnixTimeSeconds() <= since)
                {
                    PreconditionResult unchanged = NotModifiedResult(
                        String("If-Modified-Since：资源未变更"));
                    unchanged.EvaluatedIfMatch = result.EvaluatedIfMatch;
                    unchanged.IgnoredMalformedDate = result.IgnoredMalformedDate;
                    return unchanged;
                }
            }

            result.Reason = String("前置条件通过");
            return result;
        }
    };
}  // namespace ASL::Net::Http
