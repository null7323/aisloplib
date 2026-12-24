// ASL/Net/AcceptLanguageParse.h
// Accept-Language 质量值解析工具
#ifndef ASL_NET_ACCEPTLANGUAGEPARSE_H
#define ASL_NET_ACCEPTLANGUAGEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>Accept-Language 质量值解析工具内核。</summary>
    class AcceptLanguageParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AcceptLanguageParse() = delete;
        /// <summary>解析单个语言标签及 q 权重。</summary>
        /// <param name="tag">单个标签文本。</param>
        /// <param name="language">输出语言标签。</param>
        /// <param name="quality">输出权重 0..1。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool ParseTag(StringView tag, StringView& language, double& quality)
        {
            quality = 1.0;
            SizeType semi = 0;
            while (semi < tag.Length() && tag[semi] != ';') { ++semi; }
            SizeType end = semi;
            while (end > 0 && tag[end - 1] == ' ') { --end; }
            SizeType begin = 0;
            while (begin < end && tag[begin] == ' ') { ++begin; }
            if (begin >= end) { return false; }
            language = tag.SubView(begin, end - begin);
            if (semi >= tag.Length()) { return true; }
            ++semi;
            while (semi < tag.Length() && tag[semi] == ' ') { ++semi; }
            if (semi + 2 >= tag.Length() || tag[semi] != 'q' || tag[semi + 1] != '=') { return false; }
            semi += 2;
            SizeType digits = 0;
            UInt32 whole = 0;
            while (semi < tag.Length() && tag[semi] >= '0' && tag[semi] <= '9')
            {
                whole = whole * 10u + static_cast<UInt32>(tag[semi] - '0');
                ++semi; ++digits;
                if (whole > 1u) { return false; }
            }
            if (digits == 0 || whole > 1u) { return false; }
            UInt32 frac = 0; SizeType fracDigits = 0;
            if (semi < tag.Length() && tag[semi] == '.')
            {
                ++semi;
                while (semi < tag.Length() && tag[semi] >= '0' && tag[semi] <= '9')
                {
                    if (fracDigits < 3) { frac = frac * 10u + static_cast<UInt32>(tag[semi] - '0'); ++fracDigits; }
                    ++semi;
                }
            }
            if (fracDigits == 0) { return false; }
            while (fracDigits < 3) { frac *= 10u; ++fracDigits; }
            const UInt32 scaled = whole * 1000u + frac;
            if (scaled > 1000u) { return false; }
            quality = static_cast<double>(scaled) / 1000.0;
            return true;
        }
        /// <summary>解析完整 Accept-Language 头并按权重不作排序输出。</summary>
        /// <param name="header">头值文本。</param>
        /// <param name="languages">输出语言数组。</param>
        /// <param name="qualities">输出权重数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>条目数，格式非法返回 0。</returns>
        static SizeType Parse(StringView header, StringView* languages, double* qualities, SizeType capacity)
        {
            SizeType count = 0, i = 0;
            const SizeType headerLength = header.Length();
            while (i < headerLength)
            {
                SizeType end = i;
                while (end < header.Length() && header[end] != ',') { ++end; }
                StringView lang; double q = 0.0;
                if (!ParseTag(header.SubView(i, end - i), lang, q)) { return 0; }
                if (count >= capacity) { return 0; }
                languages[count] = lang; qualities[count] = q; ++count;
                i = (end < header.Length()) ? end + 1 : end;
            }
            return count;
        }
        /// <summary>返回权重最高的条目下标（并列取靠前）。</summary>
        /// <param name="qualities">权重数组。</param>
        /// <param name="count">条目数。</param>
        /// <returns>下标。</returns>
        [[nodiscard]] static SizeType BestIndex(const double* qualities, SizeType count) noexcept
        {
            if (count == 0) { return 0; }
            SizeType best = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                if (qualities[i] > qualities[best]) { best = i; }
            }
            return best;
        }
    };
}
#endif  // ASL_NET_ACCEPTLANGUAGEPARSE_H
