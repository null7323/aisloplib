// ASL/Net/HttpRangeMerge.h
// HTTP Range 区间合并与校验工具
#ifndef ASL_NET_HTTPRANGEMERGE_H
#define ASL_NET_HTTPRANGEMERGE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "UrlSchemeValidate.h"
namespace ASL::Net
{
    /// <summary>HTTP Range 区间合并与校验工具。</summary>
    class HttpRangeMerge final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpRangeMerge() = delete;

        /// <summary>解析 bytes=start-end 形式单区间。</summary>
        /// <param name="text">Range 头值。</param>
        /// <param name="start">输出起始偏移。</param>
        /// <param name="end">输出闭区间结束偏移。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseRange(StringView text, UInt64& start, UInt64& end) noexcept
        {
            if (text.Length() < 6 || !UrlSchemeValidate::EqualsAscii(text.SubView(0, 6), StringView("bytes="))) { return false; }
            StringView body = text.SubView(6);
            const SizeType dash = body.IndexOf('-');
            if (dash == InvalidIndex || dash == 0 || dash + 1 >= body.Length()) { return false; }
            UInt64 s = 0, e = 0;
            for (SizeType i = 0; i < dash; ++i) { if (body[i] < '0' || body[i] > '9') { return false; } s = s * 10 + static_cast<UInt64>(body[i] - '0'); }
            for (SizeType i = dash + 1; i < body.Length(); ++i) { if (body[i] < '0' || body[i] > '9') { return false; } e = e * 10 + static_cast<UInt64>(body[i] - '0'); }
            if (s > e) { return false; }
            start = s; end = e;
            return true;
        }

        /// <summary>把范围结束偏移钳制到资源长度内。</summary>
        /// <param name="start">起始偏移。</param>
        /// <param name="end">请求的结束偏移。</param>
        /// <param name="totalLength">资源总长度。</param>
        /// <returns>钳制后的闭区间结束偏移；起点越界返回 start-1。</returns>
        [[nodiscard]] static UInt64 ClampEnd(UInt64 start, UInt64 end, UInt64 totalLength) noexcept
        {
            if (totalLength == 0 || start >= totalLength) { return start == 0 ? 0 : start - 1; }
            return end >= totalLength ? totalLength - 1 : end;
        }

        /// <summary>就地合并重叠或相邻的闭区间并按起点排序。</summary>
        /// <param name="ranges">待合并区间列表。</param>
        /// <returns>发生合并返回 true。</returns>
        [[nodiscard]] static bool Merge(Collections::List<std::pair<UInt64, UInt64>>& ranges) noexcept
        {
            if (ranges.Count() < 2) { return false; }
            for (SizeType i = 1; i < ranges.Count(); ++i)
            {
                for (SizeType j = i; j > 0 && ranges[j].first < ranges[j - 1].first; --j)
                {
                    const auto tmp = ranges[j]; ranges[j] = ranges[j - 1]; ranges[j - 1] = tmp;
                }
            }
            Collections::List<std::pair<UInt64, UInt64>> merged;
            merged.Add(ranges[0]);
            bool changed = false;
            for (SizeType i = 1; i < ranges.Count(); ++i)
            {
                auto& last = merged[merged.Count() - 1];
                if (ranges[i].first <= (last.second == UINT64_MAX ? UINT64_MAX : last.second + 1))
                {
                    if (ranges[i].second > last.second) { last.second = ranges[i].second; }
                    changed = true;
                }
                else { merged.Add(ranges[i]); }
            }
            if (changed) { ranges = merged; }
            return changed;
        }

        /// <summary>计算非重叠闭区间列表覆盖的总字节数。</summary>
        /// <param name="ranges">区间列表。</param>
        /// <returns>字节总数。</returns>
        [[nodiscard]] static UInt64 TotalBytes(const Collections::List<std::pair<UInt64, UInt64>>& ranges) noexcept
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < ranges.Count(); ++i)
            {
                if (ranges[i].second >= ranges[i].first) { total += ranges[i].second - ranges[i].first + 1; }
            }
            return total;
        }

        /// <summary>判断请求范围对给定资源长度是否可满足。</summary>
        /// <param name="start">起始偏移。</param>
        /// <param name="end">请求的结束偏移。</param>
        /// <param name="totalLength">资源总长度。</param>
        /// <returns>首字节落在资源内返回 true。</returns>
        [[nodiscard]] static bool IsSatisfiable(UInt64 start, UInt64 end, UInt64 totalLength) noexcept
        {
            return totalLength > 0 && start < totalLength && end >= start;
        }

    };
}
#endif  // ASL_NET_HTTPRANGEMERGE_H
