// ASL/Net/HttpAcceptParse.h
// Accept 与质量值协商工具
#ifndef ASL_NET_HTTPACCEPTPARSE_H
#define ASL_NET_HTTPACCEPTPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>Accept 与质量值协商工具。</summary>
    class HttpAcceptParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpAcceptParse() = delete;

        /// <summary>解析单个带 q 参数的 Accept 媒体范围。</summary>
        /// <param name="range">形如 text/html;q=0.8 的范围。</param>
        /// <param name="type">输出主类型。</param>
        /// <param name="subtype">输出子类型。</param>
        /// <param name="quality">输出质量值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseMediaRange(StringView range, String& type, String& subtype, double& quality) noexcept
        {
            type.Clear(); subtype.Clear(); quality = 1.0;
            const SizeType semi = range.IndexOf(';');
            const StringView main = semi == InvalidIndex ? range : range.SubView(0, semi);
            const SizeType slash = main.IndexOf('/');
            if (slash == InvalidIndex || slash == 0 || slash + 1 >= main.Length()) { return false; }
            type = String(main.SubView(0, slash));
            subtype = String(main.SubView(slash + 1));
            if (semi != InvalidIndex)
            {
                const StringView param = range.SubView(semi + 1).Trim();
                if (param.Length() < 2 || param[0] != 'q' || param[1] != '=') { return false; }
                const StringView q = param.SubView(2);
                double whole = 0.0, frac = 0.0, scale = 10.0;
                bool dot = false;
                for (SizeType i = 0; i < q.Length(); ++i)
                {
                    if (q[i] >= '0' && q[i] <= '9')
                    {
                        const double digit = static_cast<double>(q[i] - '0');
                        if (dot) { frac += digit / scale; scale *= 10.0; }
                        else { whole = whole * 10.0 + digit; }
                    }
                    else if (q[i] == '.' && !dot) { dot = true; }
                    else { return false; }
                }
                quality = whole + frac;
                if (quality <= 0.0 || quality > 1.0) { return false; }
            }
            return true;
        }

        /// <summary>判断媒体范围是否匹配具体媒体类型（支持通配符）。</summary>
        /// <param name="range">媒体范围（可含 q 参数）。</param>
        /// <param name="mediaType">形如 text/html 的媒体类型。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Matches(StringView range, StringView mediaType) noexcept
        {
            const SizeType semi = range.IndexOf(';');
            const StringView main = semi == InvalidIndex ? range : range.SubView(0, semi);
            const SizeType slash = main.IndexOf('/');
            const SizeType targetSlash = mediaType.IndexOf('/');
            if (slash == InvalidIndex || targetSlash == InvalidIndex) { return false; }
            const StringView rt = main.SubView(0, slash), rs = main.SubView(slash + 1);
            const StringView mt = mediaType.SubView(0, targetSlash), ms = mediaType.SubView(targetSlash + 1);
            if (rt != StringView("*") && rt != mt) { return false; }
            return rs == StringView("*") || rs == ms;
        }

        /// <summary>计算 Accept 头对指定媒体类型的最佳质量值。</summary>
        /// <param name="header">Accept 头值。</param>
        /// <param name="mediaType">目标媒体类型。</param>
        /// <returns>最高质量值；无匹配返回 0。</returns>
        [[nodiscard]] static double QualityOf(StringView header, StringView mediaType) noexcept
        {
            double best = 0.0;
            SizeType start = 0;
            for (SizeType i = 0; i <= header.Length(); ++i)
            {
                if (i != header.Length() && header[i] != ',') { continue; }
                const StringView item = header.SubView(start, i - start).Trim();
                String type, subtype; double q = 0.0;
                if (ParseMediaRange(item, type, subtype, q) && Matches(item, mediaType) && q > best) { best = q; }
                start = i + 1;
            }
            return best;
        }

        /// <summary>在候选媒体类型中按质量值选出最优项。</summary>
        /// <param name="candidates">候选媒体类型列表。</param>
        /// <param name="header">Accept 头值。</param>
        /// <returns>质量最高的候选；全不匹配返回空视图。</returns>
        [[nodiscard]] static StringView BestOf(const Collections::List<StringView>& candidates, StringView header) noexcept
        {
            double best = 0.0;
            StringView winner;
            for (SizeType i = 0; i < candidates.Count(); ++i)
            {
                const double q = QualityOf(header, candidates[i]);
                if (q > best) { best = q; winner = candidates[i]; }
            }
            return winner;
        }

        /// <summary>解析单个 q 参数质量值。</summary>
        /// <param name="text">形如 q=0.75 或 0.75 的文本。</param>
        /// <returns>质量值 0-1；非法返回 -1。</returns>
        [[nodiscard]] static double ParseQ(StringView text) noexcept
        {
            if (text.Length() >= 2 && text[0] == 'q' && text[1] == '=') { text = text.SubView(2); }
            if (text.IsEmpty() || text.Length() > 5) { return -1.0; }
            double value = 0.0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] >= '0' && text[i] <= '9') { value = value * 10 + (text[i] - '0'); }
                else if (text[i] == '.') { continue; }
                else { return -1.0; }
            }
            return value <= 100.0 ? value / 100.0 : -1.0;
        }

    };
}
#endif  // ASL_NET_HTTPACCEPTPARSE_H
