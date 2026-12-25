// ASL/Net/HeaderQuality.h
// HTTP q 值解析工具
#ifndef ASL_NET_HEADERQUALITY_H
#define ASL_NET_HEADERQUALITY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP q 值解析工具。</summary>
    class HeaderQuality final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderQuality() = delete;
        /// <summary>解析 q 参数值（0 到 1，非法返回 -1）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>质量值或 -1。</returns>
        [[nodiscard]] static double Parse(StringView text) noexcept
        {
                if (text.IsEmpty() || text[0] != 'q') { return -1.0; }
                SizeType pos = 1;
                while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\t')) { ++pos; }
                if (pos >= text.Length() || text[pos] != '=') { return -1.0; }
                ++pos;
                while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\t')) { ++pos; }
                double value = 0.0;
                SizeType digits = 0;
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
                {
                    value = value * 10.0 + (text[pos] - '0');
                    ++pos; ++digits;
                    if (value > 1.0) { return -1.0; }
                }
                if (digits == 0) { return -1.0; }
                if (pos < text.Length() && text[pos] == '.')
                {
                    ++pos;
                    double scale = 0.1;
                    while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
                    {
                        value += (text[pos] - '0') * scale;
                        scale *= 0.1;
                        ++pos;
                    }
                }
                return value <= 1.0 ? value : -1.0;
        }
        /// <summary>判定 q 值是否达到阈值。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>达到阈值返回 true。</returns>
        [[nodiscard]] static bool IsAcceptable(StringView text, double threshold) noexcept
        {
            const double q = Parse(text); return q >= 0.0 && q >= threshold;
        }
        /// <summary>无 q 参数时返回默认质量 1.0，否则返回解析值。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>质量值。</returns>
        [[nodiscard]] static double Default(StringView text) noexcept
        {
            return text.IsEmpty() ? 1.0 : Parse(text);
        }
        /// <summary>判定文本是否含 q 参数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>包含 q= 前缀返回 true。</returns>
        [[nodiscard]] static bool HasQuality(StringView text) noexcept
        {
            return !text.IsEmpty() && text[0] == 'q' && text.Contains(StringView("q="));
        }
    };
}
#endif  // ASL_NET_HEADERQUALITY_H
