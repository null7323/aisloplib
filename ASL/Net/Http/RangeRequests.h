#pragma once

// ============================================================================
//  ASL/Net/Http/RangeRequests.h
//  Range 请求 → 206 / 416 / 200 的决策层（RFC 9110 §14）
//
//  为什么需要
//  --------------------------------------------------------------------------
//    Headers.h 已能解析 `bytes=0-499, 1000-, -200` 这种 Range 头，并生成
//    Content-Range 值对象；但「这个区间对当前资源长度是否有效、要不要合并
//    重叠区间、该回 206 还是 416、If-Range 是否允许使用 Range」仍要业务代码
//    自己算。边界（from >= length、后缀长度超过文件、to 越界、零字节资源）
//    最容易写错，本模块一次性收拢。
//
//  决策顺序
//  --------------------------------------------------------------------------
//    1. 无 Range 头 / 解析失败 / 非 bytes 单位 → FullContent（200 全量）；
//    2. If-Range 不匹配 → FullContent（按 RFC 必须忽略 Range 返回全量）；
//    3. 所有区间都不满足或资源为空 → NotSatisfiable（416，
//       Content-Range: bytes * / length）；
//    4. 合并重叠/相邻区间后 1 段 → PartialContent（206 + Content-Range）；
//    5. 多段 → MultipartRanges（调用方生成 multipart/byteranges 边界）。
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 后缀范围 -N 取最后 N 字节；N=0 视为不满足，N > 长度则取整个资源；
//    * to 超过 length-1 时钳到 length-1；from >= length 的项忽略；
//    * 重叠或相邻区间会合并，避免重复发送同一批字节；
//    * If-Range 的弱 ETag（W/）一律不匹配；日期形式按秒精度比较；
//    * ContentLength 表示实际要发送的**字节总数**（不含 multipart 边界开销）。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Time/DateTime.h"
#include "Headers.h"
#include "HttpDate.h"

#include <algorithm>
#include <limits>
#include <string>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>Range 请求的处理结论。</summary>
    enum class RangeRequestDecision : UInt8
    {
        /// <summary>返回 200 与完整资源。</summary>
        FullContent,
        /// <summary>返回 206 与单个区间。</summary>
        PartialContent,
        /// <summary>返回 206 与 multipart/byteranges。</summary>
        MultipartRanges,
        /// <summary>返回 416 与 Content-Range: bytes * / length。</summary>
        NotSatisfiable
    };

    /// <summary>规范化后的半闭区间（两端都含）。</summary>
    struct ByteRange
    {
        /// <summary>起始字节下标。</summary>
        UInt64 First = 0;
        /// <summary>结束字节下标（含）。</summary>
        UInt64 Last = 0;
    };

    /// <summary>Range 请求的完整处理结果。</summary>
    struct RangeRequestResult
    {
        /// <summary>处理结论。</summary>
        RangeRequestDecision Decision = RangeRequestDecision::FullContent;
        /// <summary>合并后要发送的区间（按起始字节升序）。</summary>
        Collections::List<ByteRange> Ranges;
        /// <summary>资源总长度。</summary>
        UInt64 TotalLength = 0;
        /// <summary>单区间或 416 时的 Content-Range 头值；多区间时为空。</summary>
        String ContentRange;
        /// <summary>实际发送的字节总数（不含 multipart 边界开销）。</summary>
        UInt64 ContentLength = 0;
    };

    /// <summary>Range 请求决策。</summary>
    class RangeRequests final
    {
    private:
        /// <summary>ASCII 小写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>小写文本。</returns>
        [[nodiscard]] static std::string Lower(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
            }
            return result;
        }

        /// <summary>去掉 ETag 的首尾引号。</summary>
        /// <param name="tag">原始 ETag。</param>
        /// <returns>引号内的值。</returns>
        [[nodiscard]] static std::string Unquote(const std::string& tag)
        {
            std::string result = tag;
            while (!result.empty() && (result.front() == ' ' || result.front() == '\t'))
            {
                result.erase(result.begin());
            }
            while (!result.empty() && (result.back() == ' ' || result.back() == '\t'))
            {
                result.pop_back();
            }
            if (result.size() >= 2 && result.front() == '"' && result.back() == '"')
            {
                result = result.substr(1, result.size() - 2);
            }
            return result;
        }

        /// <summary>把 String 转成字节串（空串不触碰空指针）。</summary>
        /// <param name="text">字符串。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return text.IsEmpty()
                 ? std::string()
                 : std::string(text.Data(), text.Length());
        }

    public:
        /// <summary>把一条 Range 项规范化为对当前资源长度有效的区间。</summary>
        /// <param name="item">Range 项。</param>
        /// <param name="totalLength">资源总长度。</param>
        /// <param name="range">输出区间。</param>
        /// <returns>可满足时 true。</returns>
        [[nodiscard]] static bool TryNormalizeItem(
            const Headers::RangeItemHeaderValue& item, UInt64 totalLength,
            ByteRange& range)
        {
            range = ByteRange();
            if (totalLength == 0) { return false; }
            const UInt64 lastIndex = totalLength - 1;
            if (item.HasFrom() && item.HasTo())
            {
                if (item.From() > item.To() || item.From() > lastIndex) { return false; }
                range.First = item.From();
                range.Last = item.To() > lastIndex ? lastIndex : item.To();
            }
            else if (item.HasFrom())
            {
                if (item.From() > lastIndex) { return false; }
                range.First = item.From();
                range.Last = lastIndex;
            }
            else if (item.HasTo())
            {
                const UInt64 suffix = item.To();
                if (suffix == 0) { return false; }
                range.First = suffix >= totalLength ? 0 : totalLength - suffix;
                range.Last = lastIndex;
            }
            else
            {
                return false;
            }
            return range.First <= range.Last;
        }

        /// <summary>生成单区间的 Content-Range 头值。</summary>
        /// <param name="range">区间。</param>
        /// <param name="totalLength">资源总长度。</param>
        /// <returns>形如 bytes 0-499/1234。</returns>
        [[nodiscard]] static String FormatContentRange(const ByteRange& range,
                                                       UInt64 totalLength)
        {
            return Headers::ContentRangeHeaderValue(range.First, range.Last,
                                                    totalLength).ToString();
        }

        /// <summary>生成 416 的 Content-Range 头值。</summary>
        /// <param name="totalLength">资源总长度。</param>
        /// <returns>形如 bytes * /1234。</returns>
        [[nodiscard]] static String FormatUnsatisfiedRange(UInt64 totalLength)
        {
            return Headers::ContentRangeHeaderValue(totalLength).ToString();
        }

        /// <summary>判断 If-Range 是否允许使用 Range。</summary>
        /// <param name="ifRange">If-Range 头值；为空表示未带（视为允许）。</param>
        /// <param name="etag">当前强 ETag（可带引号）。</param>
        /// <param name="lastModified">当前 Last-Modified。</param>
        /// <param name="hasLastModified">是否设置了 Last-Modified。</param>
        /// <returns>允许使用 Range 时 true。</returns>
        [[nodiscard]] static bool IfRangeMatches(const String& ifRange, const String& etag,
                                                 const Time::DateTime& lastModified,
                                                 bool hasLastModified)
        {
            const std::string value = ToStd(ifRange);
            if (value.empty()) { return true; }
            const std::string lower = Lower(value);
            if (lower.compare(0, 2, "w/") == 0) { return false; }   // 弱 ETag 不可用于 If-Range
            if (!value.empty() && value[0] == '"')
            {
                const std::string current = ToStd(etag);
                if (current.empty() || Lower(current).compare(0, 2, "w/") == 0)
                {
                    return false;
                }
                return Unquote(value) == Unquote(current);
            }
            Time::DateTime parsed;
            if (!HttpDate::TryParse(ifRange, parsed) || !hasLastModified) { return false; }
            return lastModified.ToUnixTimeSeconds() == parsed.ToUnixTimeSeconds();
        }

        /// <summary>综合判定一次 Range 请求该如何响应。</summary>
        /// <param name="rangeHeader">Range 头值；为空表示未带。</param>
        /// <param name="totalLength">资源总长度。</param>
        /// <param name="ifRange">If-Range 头值，可为空。</param>
        /// <param name="etag">当前强 ETag，可为空。</param>
        /// <param name="lastModified">当前 Last-Modified。</param>
        /// <param name="hasLastModified">是否设置了 Last-Modified。</param>
        /// <returns>决策结果（含规范化区间与响应头值）。</returns>
        [[nodiscard]] static RangeRequestResult Evaluate(
            const String& rangeHeader, UInt64 totalLength,
            const String& ifRange = String(), const String& etag = String(),
            const Time::DateTime& lastModified = Time::DateTime(),
            bool hasLastModified = false)
        {
            RangeRequestResult result;
            result.TotalLength = totalLength;
            result.ContentLength = totalLength;
            result.Decision = RangeRequestDecision::FullContent;
            if (rangeHeader.IsEmpty()) { return result; }

            Headers::RangeHeaderValue parsed;
            if (!Headers::RangeHeaderValue::TryParse(rangeHeader, parsed)) { return result; }
            if (Lower(ToStd(parsed.Unit())) != "bytes") { return result; }
            if (!IfRangeMatches(ifRange, etag, lastModified, hasLastModified))
            {
                return result;
            }
            if (totalLength == 0)
            {
                result.Decision = RangeRequestDecision::NotSatisfiable;
                result.ContentRange = FormatUnsatisfiedRange(0);
                result.ContentLength = 0;
                return result;
            }

            std::vector<ByteRange> normalized;
            for (SizeType i = 0; i < parsed.Ranges().Count(); ++i)
            {
                ByteRange range;
                if (TryNormalizeItem(parsed.Ranges()[i], totalLength, range))
                {
                    normalized.push_back(range);
                }
            }
            if (normalized.empty())
            {
                result.Decision = RangeRequestDecision::NotSatisfiable;
                result.ContentRange = FormatUnsatisfiedRange(totalLength);
                result.ContentLength = 0;
                return result;
            }
            std::sort(normalized.begin(), normalized.end(),
                      [](const ByteRange& left, const ByteRange& right)
                      {
                          return left.First < right.First;
                      });
            std::vector<ByteRange> merged;
            for (const ByteRange& range : normalized)
            {
                if (!merged.empty() &&
                    (range.First <= merged.back().Last ||
                     (merged.back().Last < std::numeric_limits<UInt64>::max() &&
                      range.First == merged.back().Last + 1)))
                {
                    if (range.Last > merged.back().Last) { merged.back().Last = range.Last; }
                }
                else
                {
                    merged.push_back(range);
                }
            }
            UInt64 bytes = 0;
            for (const ByteRange& range : merged)
            {
                result.Ranges.Add(range);
                bytes += range.Last - range.First + 1;
            }
            result.ContentLength = bytes;
            if (merged.size() == 1)
            {
                result.Decision = RangeRequestDecision::PartialContent;
                result.ContentRange = FormatContentRange(merged[0], totalLength);
            }
            else
            {
                result.Decision = RangeRequestDecision::MultipartRanges;
            }
            return result;
        }
    };
}
