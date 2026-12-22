// ASL/Formats/SvgViewBox.h
// SVG 根标签的 viewBox 与宽高属性
#ifndef ASL_FORMATS_SVGVIEWBOX_H
#define ASL_FORMATS_SVGVIEWBOX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SVG 根标签字段。</summary>
    struct SvgViewBoxInfo
    {
        /// <summary>viewBox 属性原文。</summary>
        String ViewBox;
        /// <summary>viewBox 的最小 x。</summary>
        Float64 MinX = 0;
        /// <summary>viewBox 的最小 y。</summary>
        Float64 MinY = 0;
        /// <summary>viewBox 的宽度。</summary>
        Float64 BoxWidth = 0;
        /// <summary>viewBox 的高度。</summary>
        Float64 BoxHeight = 0;
        /// <summary>width 属性原文。</summary>
        String WidthAttribute;
        /// <summary>height 属性原文。</summary>
        String HeightAttribute;
    };

    /// <summary>SVG 根标签解析器。</summary>
    class SvgViewBox final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SvgViewBox() = delete;
        /// <summary>解析根标签属性。</summary>
        /// <param name="svg">SVG 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>存在 svg 标签且带 viewBox 时返回 true。</returns>
        static bool Parse(StringView svg, SvgViewBoxInfo& info)
        {
            if (!svg.Contains(StringView("<svg"))) { return false; }
            SvgViewBoxInfo result;
            result.ViewBox = String(Attribute(svg, StringView("viewBox")));
            result.WidthAttribute = String(Attribute(svg, StringView("width")));
            result.HeightAttribute = String(Attribute(svg, StringView("height")));
            if (result.ViewBox.IsEmpty())
            {
                info = std::move(result);
                return false;
            }
            ReadBox(result.ViewBox, result);
            info = std::move(result);
            return true;
        }
        /// <summary>取属性值。</summary>
        /// <param name="text">标签文本。</param>
        /// <param name="name">属性名。</param>
        /// <returns>属性值；未找到返回空视图。</returns>
        static StringView Attribute(StringView text, StringView name)
        {
            const SizeType at = text.IndexOf(name);
            if (at == StringView::NPos) { return StringView(); }
            SizeType index = at + name.Length();
            while (index < text.Length() && (text[index] == ' ' || text[index] == '=')) { ++index; }
            if (index >= text.Length()) { return StringView(); }
            const char quote = text[index];
            if (quote != '"' && quote != '\'') { return StringView(); }
            const SizeType start = index + 1;
            const SizeType end = text.IndexOf(quote, start);
            if (end == StringView::NPos) { return StringView(); }
            return text.SubView(start, end - start);
        }
    private:
        /// <summary>把 viewBox 的四个数值写入字段。</summary>
        /// <param name="text">viewBox 原文。</param>
        /// <param name="info">输出字段。</param>
        static void ReadBox(StringView text, SvgViewBoxInfo& info) noexcept
        {
            SizeType index = 0;
            info.MinX = NextNumber(text, index);
            info.MinY = NextNumber(text, index);
            info.BoxWidth = NextNumber(text, index);
            info.BoxHeight = NextNumber(text, index);
        }
        /// <summary>取下一个数值并推进下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="index">读写下标。</param>
        /// <returns>数值；没有数字返回 0。</returns>
        static Float64 NextNumber(StringView text, SizeType& index) noexcept
        {
            while (index < text.Length()
                   && !((text[index] >= '0' && text[index] <= '9') || text[index] == '-')) { ++index; }
            bool negative = false;
            if (index < text.Length() && text[index] == '-')
            {
                negative = true;
                ++index;
            }
            Float64 value = 0;
            while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
            {
                value = value * 10 + static_cast<Float64>(text[index] - '0');
                ++index;
            }
            if (index < text.Length() && text[index] == '.')
            {
                ++index;
                Float64 scale = 0.1;
                while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
                {
                    value += static_cast<Float64>(text[index] - '0') * scale;
                    scale *= 0.1;
                    ++index;
                }
            }
            return negative ? -value : value;
        }
    };
}
#endif  // ASL_FORMATS_SVGVIEWBOX_H
