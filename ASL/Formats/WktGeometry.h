// ASL/Formats/WktGeometry.h
// WKT 几何文本的类型与坐标统计
#ifndef ASL_FORMATS_WKTGEOMETRY_H
#define ASL_FORMATS_WKTGEOMETRY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>WKT 几何摘要。</summary>
    struct WktGeometryInfo
    {
        /// <summary>几何类型名（大写，如 POINT、LINESTRING、POLYGON）。</summary>
        String Type;
        /// <summary>坐标点个数（按逗号分隔计数）。</summary>
        SizeType CoordinateCount = 0;
        /// <summary>每个坐标的分量个数，二维为 2，带高程或测量值为 3。</summary>
        SizeType Dimension = 0;
    };

    /// <summary>WKT 几何文本解析器。</summary>
    /// <remarks>
    /// WKT 以类型关键字开头，随后是可选维度标记与括号内的坐标序列，
    /// 例如 POINT (1 2)、LINESTRING (1 2, 3 4)、POINT Z (1 2 3)。
    /// 本解析器只统计类型名、坐标点个数与分量个数，不构造几何对象。
    /// </remarks>
    class WktGeometry final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WktGeometry() = delete;
        /// <summary>解析 WKT 几何文本。</summary>
        /// <param name="text">WKT 文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>存在类型名与成对括号时返回 true。</returns>
        static bool Parse(StringView text, WktGeometryInfo& info)
        {
            const String type = GeometryType(text);
            if (type.IsEmpty()) { return false; }
            const SizeType open = text.IndexOf('(');
            if (open == StringView::NPos) { return false; }
            const SizeType close = text.IndexOf(')', open + 1);
            if (close == StringView::NPos) { return false; }
            const StringView body = text.SubString(open + 1, close - open - 1).Trim();
            WktGeometryInfo result;
            result.Type = type;
            result.CoordinateCount = CountCoordinates(body);
            result.Dimension = FirstDimension(body);
            info = std::move(result);
            return true;
        }
        /// <summary>取出类型关键字。</summary>
        /// <param name="text">WKT 文本。</param>
        /// <returns>开头连续的字母组成的类型名；开头不是字母时返回空串。</returns>
        [[nodiscard]] static String GeometryType(StringView text)
        {
            const StringView trimmed = text.TrimStart();
            SizeType index = 0;
            while (index < trimmed.Length() && IsLetter(trimmed.Data()[index])) { ++index; }
            if (index == 0) { return String(); }
            return String(trimmed.SubString(0, index));
        }
        /// <summary>统计括号内以逗号分隔的坐标个数。</summary>
        /// <param name="body">括号内的正文。</param>
        /// <returns>坐标个数；正文为空时返回 0。</returns>
        [[nodiscard]] static SizeType CountCoordinates(StringView body) noexcept
        {
            if (body.IsEmpty()) { return 0; }
            SizeType count = 1;
            const SizeType bodyLength = body.Length();
            for (SizeType index = 0; index < bodyLength; ++index)
            {
                if (body.Data()[index] == ',') { ++count; }
            }
            return count;
        }
    private:
        /// <summary>统计第一个坐标的分量个数。</summary>
        /// <param name="body">括号内的正文。</param>
        /// <returns>分量个数；正文为空时返回 0。</returns>
        static SizeType FirstDimension(StringView body) noexcept
        {
            SizeType count = 0;
            bool inToken = false;
            const SizeType bodyLength = body.Length();
            for (SizeType index = 0; index < bodyLength; ++index)
            {
                const char ch = body.Data()[index];
                if (ch == ',') { break; }
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
                {
                    inToken = false;
                    continue;
                }
                if (!inToken)
                {
                    ++count;
                    inToken = true;
                }
            }
            return count;
        }
        /// <summary>判断是否为 ASCII 字母。</summary>
        /// <param name="value">字符。</param>
        /// <returns>属于 A 至 Z 或 a 至 z 返回 true。</returns>
        static bool IsLetter(char value) noexcept
        {
            const bool upper = value >= 'A' && value <= 'Z';
            const bool lower = value >= 'a' && value <= 'z';
            return upper || lower;
        }
    };
}
#endif  // ASL_FORMATS_WKTGEOMETRY_H
