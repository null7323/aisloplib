// ASL/Formats/GeoUri.h
// geo: URI
#ifndef ASL_FORMATS_GEOURI_H
#define ASL_FORMATS_GEOURI_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>geo URI 摘要。</summary>
    struct GeoUri
    {
        /// <summary>纬度。</summary>
        double Latitude = 0.0;
        /// <summary>经度。</summary>
        double Longitude = 0.0;
        /// <summary>海拔（未提供时为 0）。</summary>
        double Altitude = 0.0;
        /// <summary>是否带海拔。</summary>
        bool HasAltitude = false;
        /// <summary>不确定性（u 参数，米）。</summary>
        double Uncertainty = 0.0;
        /// <summary>是否有不确定性参数。</summary>
        bool HasUncertainty = false;

        /// <summary>解析 geo URI。</summary>
        /// <param name="text">URI 文本。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(StringView text, GeoUri& uri)
        {
            uri = GeoUri();
            const StringView body = text.Trim();
            if (!body.StartsWith(StringView("geo:"))) { return false; }
            SizeType index = 4;
            SizeType end = index;
            while (end < body.Length() && body.Data()[end] != ';') { ++end; }
            const StringView coordinates = body.SubString(index, end - index);
            double values[3] = {0.0, 0.0, 0.0};
            SizeType count = 0;
            SizeType cursor = 0;
            while (cursor <= coordinates.Length() && count < 3)
            {
                SizeType comma = cursor;
                while (comma < coordinates.Length() && coordinates.Data()[comma] != ',') { ++comma; }
                double value = 0.0;
                if (!ParseDouble(coordinates.SubString(cursor, comma - cursor), value)) { return false; }
                values[count++] = value;
                if (comma >= coordinates.Length()) { break; }
                cursor = comma + 1;
            }
            if (count < 2) { return false; }
            uri.Latitude = values[0];
            uri.Longitude = values[1];
            if (count >= 3)
            {
                uri.Altitude = values[2];
                uri.HasAltitude = true;
            }
            while (end < body.Length())
            {
                const SizeType paramBegin = end + 1;
                SizeType paramEnd = paramBegin;
                while (paramEnd < body.Length() && body.Data()[paramEnd] != ';') { ++paramEnd; }
                const StringView parameter = body.SubString(paramBegin, paramEnd - paramBegin);
                if (parameter.StartsWith(StringView("u=")))
                {
                    double value = 0.0;
                    if (ParseDouble(parameter.SubString(2), value))
                    {
                        uri.Uncertainty = value;
                        uri.HasUncertainty = true;
                    }
                }
                end = paramEnd;
            }
            return true;
        }
    private:
        /// <summary>解析十进制小数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseDouble(StringView text, double& value) noexcept
        {
            value = 0.0;
            if (text.Length() == 0) { return false; }
            SizeType index = 0;
            bool negative = false;
            if (text.Data()[0] == '-' || text.Data()[0] == '+')
            {
                negative = text.Data()[0] == '-';
                ++index;
            }
            double result = 0.0;
            SizeType digits = 0;
            while (index < text.Length() && text.Data()[index] >= '0' && text.Data()[index] <= '9')
            {
                result = result * 10.0 + static_cast<double>(text.Data()[index] - '0');
                ++index;
                ++digits;
            }
            if (index < text.Length() && text.Data()[index] == '.')
            {
                ++index;
                double scale = 1.0;
                while (index < text.Length() && text.Data()[index] >= '0'
                       && text.Data()[index] <= '9')
                {
                    result = result * 10.0 + static_cast<double>(text.Data()[index] - '0');
                    scale *= 10.0;
                    ++index;
                    ++digits;
                }
                result /= scale;
            }
            if (digits == 0) { return false; }
            value = negative ? -result : result;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_GEOURI_H
