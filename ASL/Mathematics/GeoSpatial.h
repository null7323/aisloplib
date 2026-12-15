#pragma once

// ============================================================================
//  ASL/Mathematics/GeoSpatial.h
//  地理空间计算（球面几何 + WGS-84 椭球 + Geohash）
//
//    * GeoPoint        —— 经纬度点（度）与有效性检查
//    * GeoDistance     —— 球面距离：Haversine / 球面余弦 / 等距矩形近似
//    * GeoVincenty     —— WGS-84 椭球反解（Vincenty 1975 inverse formula）
//    * GeoBearing      —— 初始方位角 / 目标点 / 中点
//    * GeoBBox         —— 给定半径的经纬度包围盒（做索引粗筛）
//    * GeoHash         —— Geohash 编解码 + 精度表 + 八邻域
//    * GeoMercator     —— Web Mercator（EPSG:3857）正反投影
//    * GeoFormat       —— 十进制度 ↔ 度分秒（DMS）文本
//
//  单位约定：角度一律用十进制度，距离一律用米。
//  测试向量：Rosetta Code haversine（BNA→LAX，R=6372.8 km → 2887.2599506 km）、
//  赤道四分之一周长（Vincenty / WGS-84 = 10 018 754.17 m）、经典 Geohash
//  "u4pruydqqvj"（57.64911°N, 10.40744°E）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <cmath>

namespace ASL::Mathematics
{
    /// <summary>经纬度点（单位：度；南纬/西经为负）。</summary>
    struct GeoPoint
    {
        /// <summary>纬度（-90..90）。</summary>
        double Latitude = 0.0;
        /// <summary>经度（-180..180）。</summary>
        double Longitude = 0.0;
    };

    // ========================================================================
    //  GeoDistance —— 球面距离
    // ========================================================================
    /// <summary>类型 <c>GeoDistance</c>：职责与用法见下列公开成员。</summary>
    class GeoDistance final
    {
    public:
        /// <summary>默认地球平均半径（IUGG，米）。</summary>
        static constexpr double MeanRadiusMeters = 6371008.8;

        /// <summary>构造 <c>GeoDistance</c>：按参数初始化实例。</summary>
        GeoDistance() = delete;

        /// <summary>把角度从度转弧度。</summary>
        /// <param name="degrees">角度（度）。</param>
        /// <returns>弧度。</returns>
        [[nodiscard]] static double ToRadians(double degrees) noexcept
        {
            return degrees * 0.017453292519943295;   // π / 180
        }

        /// <summary>把角度从弧度转度。</summary>
        /// <param name="radians">弧度。</param>
        /// <returns>度。</returns>
        [[nodiscard]] static double ToDegrees(double radians) noexcept
        {
            return radians * 57.29577951308232;      // 180 / π
        }

        /// <summary>Haversine 大圆距离（球面模型）。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="radiusMeters">球半径（米）；默认地球平均半径。</param>
        /// <returns>两点间球面距离（米）。</returns>
        [[nodiscard]] static double Haversine(const GeoPoint& from, const GeoPoint& to,
                                              double radiusMeters = MeanRadiusMeters) noexcept
        {
            const double latDelta = ToRadians(to.Latitude - from.Latitude);
            const double lonDelta = ToRadians(to.Longitude - from.Longitude);
            const double sinLat = std::sin(latDelta / 2.0);
            const double sinLon = std::sin(lonDelta / 2.0);
            const double a = sinLat * sinLat +
                             std::cos(ToRadians(from.Latitude)) *
                             std::cos(ToRadians(to.Latitude)) * sinLon * sinLon;
            return 2.0 * radiusMeters * std::asin(std::sqrt(a));
        }

        /// <summary>球面余弦距离（数值上与 Haversine 等价，极小距离时精度较差）。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="radiusMeters">球半径（米）。</param>
        /// <returns>两点间球面距离（米）。</returns>
        [[nodiscard]] static double SphericalLawOfCosines(const GeoPoint& from,
                                                          const GeoPoint& to,
                                                          double radiusMeters = MeanRadiusMeters) noexcept
        {
            const double lonDelta = ToRadians(to.Longitude - from.Longitude);
            const double central = std::acos(
                std::sin(ToRadians(from.Latitude)) * std::sin(ToRadians(to.Latitude)) +
                std::cos(ToRadians(from.Latitude)) * std::cos(ToRadians(to.Latitude)) *
                std::cos(lonDelta));
            return central * radiusMeters;
        }

        /// <summary>等距矩形近似距离（小范围粗筛用，O(1) 无超越函数）。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="radiusMeters">球半径（米）。</param>
        /// <returns>近似距离（米）。</returns>
        [[nodiscard]] static double Equirectangular(const GeoPoint& from, const GeoPoint& to,
                                                    double radiusMeters = MeanRadiusMeters) noexcept
        {
            const double latDelta = ToRadians(to.Latitude - from.Latitude);
            const double lonDelta = ToRadians(to.Longitude - from.Longitude);
            const double meanLat = ToRadians((from.Latitude + to.Latitude) / 2.0);
            const double x = lonDelta * std::cos(meanLat);
            return radiusMeters * std::sqrt(x * x + latDelta * latDelta);
        }

        /// <summary>两点间大圆中心角（弧度）。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <returns>中心角。</returns>
        [[nodiscard]] static double CentralAngle(const GeoPoint& from, const GeoPoint& to) noexcept
        {
            return Haversine(from, to, 1.0);
        }
    };

    // ========================================================================
    //  GeoVincenty —— WGS-84 椭球反解（Vincenty 1975）
    // ========================================================================
    /// <summary>类型 <c>GeoVincenty</c>：职责与用法见下列公开成员。</summary>
    class GeoVincenty final
    {
    public:
        /// <summary>WGS-84 长半轴（米）。</summary>
        static constexpr double SemiMajorAxis = 6378137.0;
        /// <summary>WGS-84 扁率倒数。</summary>
        static constexpr double InverseFlattening = 298.257223563;
        /// <summary>扁率。</summary>
        static constexpr double Flattening = 1.0 / InverseFlattening;

        /// <summary>构造 <c>GeoVincenty</c>：按参数初始化实例。</summary>
        GeoVincenty() = delete;

        /// <summary>Vincenty 逆公式：椭球面上两点间的测地距离。</summary>
        /// <param name="from">起点（度）。</param>
        /// <param name="to">终点（度）。</param>
        /// <returns>测地距离（米）；迭代不收敛（近对跖点）时返回 -1。</returns>
        [[nodiscard]] static double Distance(const GeoPoint& from, const GeoPoint& to) noexcept
        {
            const double lat1 = GeoDistance::ToRadians(from.Latitude);
            const double lat2 = GeoDistance::ToRadians(to.Latitude);
            const double lonDelta = GeoDistance::ToRadians(to.Longitude - from.Longitude);

            const double f = Flattening;
            const double reduced1 = (1.0 - f) * std::tan(lat1);
            const double reduced2 = (1.0 - f) * std::tan(lat2);
            const double u1 = std::atan(reduced1);
            const double u2 = std::atan(reduced2);
            const double sinU1 = std::sin(u1);
            const double cosU1 = std::cos(u1);
            const double sinU2 = std::sin(u2);
            const double cosU2 = std::cos(u2);

            double lambda = lonDelta;
            double lambdaDifference = 0.0;
            const double tolerance = 1e-12;

            for (int iteration = 0; iteration < 200; ++iteration)
            {
                const double sinLambda = std::sin(lambda);
                const double cosLambda = std::cos(lambda);
                const double sinSigma =
                    std::sqrt(cosU2 * sinLambda * (cosU2 * sinLambda) +
                              (cosU1 * sinU2 - sinU1 * cosU2 * cosLambda) *
                              (cosU1 * sinU2 - sinU1 * cosU2 * cosLambda));
                if (sinSigma == 0.0)
                {
                    return 0.0;   // 两点重合
                }
                const double cosSigma = sinU1 * sinU2 + cosU1 * cosU2 * cosLambda;
                const double sigma = std::atan2(sinSigma, cosSigma);
                const double sinAlpha = cosU1 * cosU2 * sinLambda / sinSigma;
                const double cosAlphaSquare = 1.0 - sinAlpha * sinAlpha;
                const double cos2SigmaMid =
                    (cosAlphaSquare != 0.0)
                        ? (cosSigma - 2.0 * sinU1 * sinU2 / cosAlphaSquare)
                        : 0.0;
                const double c = f / 16.0 * cosAlphaSquare * (4.0 + f * (4.0 - 3.0 * cosAlphaSquare));

                lambdaDifference = lambda;
                lambda = lonDelta + (1.0 - c) * f * sinAlpha *
                         (sigma + c * sinSigma *
                          (cos2SigmaMid + c * cosSigma *
                           (-1.0 + 2.0 * cos2SigmaMid * cos2SigmaMid)));
                if (std::fabs(lambda - lambdaDifference) < tolerance)
                {
                    // 收敛：计算最终距离
                    //   u² = cos²α · (a² − b²) / b²，b = a(1−f)
                    //   s  = b · A · (σ − Δσ)
                    const double semiMinor = SemiMajorAxis * (1.0 - Flattening);
                    const double uSquare = cosAlphaSquare *
                                           (SemiMajorAxis * SemiMajorAxis - semiMinor * semiMinor) /
                                           (semiMinor * semiMinor);
                    const double vincentyA = 1.0 + uSquare / 16384.0 *
                                     (4096.0 + uSquare * (-768.0 + uSquare * (320.0 - 175.0 * uSquare)));
                    const double vincentyB = uSquare / 1024.0 *
                                     (256.0 + uSquare * (-128.0 + uSquare * (74.0 - 47.0 * uSquare)));
                    const double deltaSigma = vincentyB * sinSigma *
                                              (cos2SigmaMid + vincentyB / 4.0 *
                                               (cosSigma * (-1.0 + 2.0 * cos2SigmaMid * cos2SigmaMid) -
                                                vincentyB / 6.0 * cos2SigmaMid *
                                                (-3.0 + 4.0 * sinSigma * sinSigma) *
                                                (-3.0 + 4.0 * cos2SigmaMid * cos2SigmaMid)));
                    return semiMinor * vincentyA * (sigma - deltaSigma);
                }
            }
            return -1.0;   // 近对跖点不收敛
        }
    };

    // ========================================================================
    //  GeoBearing —— 方位角 / 目标点 / 中点
    // ========================================================================
    /// <summary>类型 <c>GeoBearing</c>：职责与用法见下列公开成员。</summary>
    class GeoBearing final
    {
    public:
        /// <summary>构造 <c>GeoBearing</c>：按参数初始化实例。</summary>
        GeoBearing() = delete;

        /// <summary>从起点看终点的初始方位角（真北起顺时针，单位度）。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <returns>方位角（0..360）。</returns>
        [[nodiscard]] static double InitialBearing(const GeoPoint& from, const GeoPoint& to) noexcept
        {
            const double lat1 = GeoDistance::ToRadians(from.Latitude);
            const double lat2 = GeoDistance::ToRadians(to.Latitude);
            const double lonDelta = GeoDistance::ToRadians(to.Longitude - from.Longitude);
            const double y = std::sin(lonDelta) * std::cos(lat2);
            const double x = std::cos(lat1) * std::sin(lat2) -
                             std::sin(lat1) * std::cos(lat2) * std::cos(lonDelta);
            const double degrees = GeoDistance::ToDegrees(std::atan2(y, x));
            return NormalizeDegrees(degrees);
        }

        /// <summary>终点看起点的最终方位角（度）。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <returns>方位角（0..360）。</returns>
        [[nodiscard]] static double FinalBearing(const GeoPoint& from, const GeoPoint& to) noexcept
        {
            GeoPoint reversed;
            reversed.Latitude = to.Latitude;
            reversed.Longitude = to.Longitude;
            GeoPoint origin;
            origin.Latitude = from.Latitude;
            origin.Longitude = from.Longitude;
            return NormalizeDegrees(InitialBearing(reversed, origin) + 180.0);
        }

        /// <summary>从起点沿给定方位角移动给定大圆距离后的目标点。</summary>
        /// <param name="from">起点。</param>
        /// <param name="bearingDegrees">方位角（度）。</param>
        /// <param name="distanceMeters">大圆距离（米）。</param>
        /// <param name="radiusMeters">球半径（米）。</param>
        /// <returns>目标点。</returns>
        [[nodiscard]] static GeoPoint Destination(const GeoPoint& from, double bearingDegrees,
                                                  double distanceMeters,
                                                  double radiusMeters = GeoDistance::MeanRadiusMeters) noexcept
        {
            const double angular = distanceMeters / radiusMeters;
            const double lat1 = GeoDistance::ToRadians(from.Latitude);
            const double lon1 = GeoDistance::ToRadians(from.Longitude);
            const double theta = GeoDistance::ToRadians(bearingDegrees);
            const double sinLat2 =
                std::sin(lat1) * std::cos(angular) +
                std::cos(lat1) * std::sin(angular) * std::cos(theta);
            const double lat2 = std::asin(sinLat2);
            const double lon2 = lon1 + std::atan2(
                std::sin(theta) * std::sin(angular) * std::cos(lat1),
                std::cos(angular) - std::sin(lat1) * sinLat2);
            GeoPoint result;
            result.Latitude = GeoDistance::ToDegrees(lat2);
            result.Longitude = NormalizeLongitude(GeoDistance::ToDegrees(lon2));
            return result;
        }

        /// <summary>两点大圆路径的中点。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <returns>中点。</returns>
        [[nodiscard]] static GeoPoint Midpoint(const GeoPoint& from, const GeoPoint& to) noexcept
        {
            const double lat1 = GeoDistance::ToRadians(from.Latitude);
            const double lon1 = GeoDistance::ToRadians(from.Longitude);
            const double lat2 = GeoDistance::ToRadians(to.Latitude);
            const double lonDelta = GeoDistance::ToRadians(to.Longitude - from.Longitude);
            const double bx = std::cos(lat2) * std::cos(lonDelta);
            const double by = std::cos(lat2) * std::sin(lonDelta);
            const double latMid = std::atan2(std::sin(lat1) + std::sin(lat2),
                                             std::sqrt((std::cos(lat1) + bx) * (std::cos(lat1) + bx) +
                                                       by * by));
            const double lonMid = lon1 + std::atan2(by, std::cos(lat1) + bx);
            GeoPoint result;
            result.Latitude = GeoDistance::ToDegrees(latMid);
            result.Longitude = NormalizeLongitude(GeoDistance::ToDegrees(lonMid));
            return result;
        }

        /// <summary>把方位角归一化到 0..360。</summary>
        /// <param name="degrees">任意角度（度）。</param>
        /// <returns>归一化角度。</returns>
        [[nodiscard]] static double NormalizeDegrees(double degrees) noexcept
        {
            double value = std::fmod(degrees, 360.0);
            if (value < 0.0)
            {
                value += 360.0;
            }
            return value;
        }

        /// <summary>把经度归一化到 -180..180（跨日期变更线）。</summary>
        /// <param name="degrees">任意经度（度）。</param>
        /// <returns>归一化经度。</returns>
        [[nodiscard]] static double NormalizeLongitude(double degrees) noexcept
        {
            double value = std::fmod(degrees + 180.0, 360.0) - 180.0;
            if (value <= -180.0)
            {
                value += 360.0;
            }
            return value;
        }
    };

    // ========================================================================
    //  GeoBBox —— 半径包围盒
    // ========================================================================

    /// <summary>经纬度包围盒。</summary>
    struct GeoBoundingBox
    {
        /// <summary>最小纬度。</summary>
        double MinLatitude = 0.0;
        /// <summary>最小经度。</summary>
        double MinLongitude = 0.0;
        /// <summary>最大纬度。</summary>
        double MaxLatitude = 0.0;
        /// <summary>最大经度。</summary>
        double MaxLongitude = 0.0;

        /// <summary>判断点是否落在包围盒内（含边界）。</summary>
        /// <param name="point">待测点。</param>
        /// <returns>是否包含。</returns>
        [[nodiscard]] bool Contains(const GeoPoint& point) const noexcept
        {
            return point.Latitude >= MinLatitude && point.Latitude <= MaxLatitude &&
                   point.Longitude >= MinLongitude && point.Longitude <= MaxLongitude;
        }
    };

    /// <summary>类型 <c>GeoBBox</c>：职责与用法见下列公开成员。</summary>
    class GeoBBox final
    {
    public:
        /// <summary>构造 <c>GeoBBox</c>：按参数初始化实例。</summary>
        GeoBBox() = delete;

        /// <summary>计算包含中心点给定球面距离的经纬度包围盒（索引粗筛用）。</summary>
        /// <param name="center">中心点。</param>
        /// <param name="radiusMeters">半径（米）。</param>
        /// <param name="sphereRadius">球半径（米）。</param>
        /// <returns>包围盒；纬度方向钳制到 ±90。</returns>
        [[nodiscard]] static GeoBoundingBox OfRadius(const GeoPoint& center, double radiusMeters,
                                                     double sphereRadius = GeoDistance::MeanRadiusMeters) noexcept
        {
            const double angular = radiusMeters / sphereRadius;
            const double latitudeDelta = GeoDistance::ToDegrees(angular);
            // 经度方向按最坏情况（最高纬度处）收缩
            double cosLat = std::cos(GeoDistance::ToRadians(center.Latitude));
            // 靠近极点时 cos→0，包围盒经度取全范围
            GeoBoundingBox box;
            box.MinLatitude = center.Latitude - latitudeDelta;
            box.MaxLatitude = center.Latitude + latitudeDelta;
            if (box.MinLatitude <= -90.0 || box.MaxLatitude >= 90.0 || cosLat <= 1e-12)
            {
                box.MinLatitude = std::max(box.MinLatitude, -90.0);
                box.MaxLatitude = std::min(box.MaxLatitude, 90.0);
                box.MinLongitude = -180.0;
                box.MaxLongitude = 180.0;
                return box;
            }
            const double longitudeDelta = GeoDistance::ToDegrees(angular / cosLat);
            box.MinLongitude = GeoBearing::NormalizeLongitude(center.Longitude - longitudeDelta);
            box.MaxLongitude = GeoBearing::NormalizeLongitude(center.Longitude + longitudeDelta);
            // 跨日期变更线时展开为连续区间
            if (box.MinLongitude > box.MaxLongitude)
            {
                box.MaxLongitude += 360.0;
            }
            return box;
        }

        /// <summary>判断点是否落在包围盒内（自动处理跨日期变更线的展开区间）。</summary>
        /// <param name="box">包围盒。</param>
        /// <param name="point">待测点。</param>
        /// <returns>是否包含。</returns>
        [[nodiscard]] static bool ContainsWrapped(const GeoBoundingBox& box,
                                                  const GeoPoint& point) noexcept
        {
            if (point.Latitude < box.MinLatitude || point.Latitude > box.MaxLatitude)
            {
                return false;
            }
            if (box.MaxLongitude > 180.0)
            {
                // 展开区间：经度按 360 度平移比较
                double longitude = point.Longitude;
                if (longitude < box.MinLongitude)
                {
                    longitude += 360.0;
                }
                return longitude >= box.MinLongitude && longitude <= box.MaxLongitude;
            }
            return point.Longitude >= box.MinLongitude && point.Longitude <= box.MaxLongitude;
        }
    };

    // ========================================================================
    //  GeoHash —— Geohash 编解码
    // ========================================================================
    /// <summary>类型 <c>GeoHash</c>：职责与用法见下列公开成员。</summary>
    class GeoHash final
    {
    public:
        /// <summary>Geohash Base32 字母表（不含 a/i/l/o）。</summary>
        static constexpr const char* Alphabet = "0123456789bcdefghjkmnpqrstuvwxyz";
        /// <summary>支持的最大精度（字符数）。</summary>
        static constexpr SizeType MaxPrecision = 12;

        /// <summary>构造 <c>GeoHash</c>：按参数初始化实例。</summary>
        GeoHash() = delete;

        /// <summary>把经纬度编码为 Geohash。</summary>
        /// <param name="point">经纬度点。</param>
        /// <param name="precision">精度（1..12 字符；超出按 12 处理）。</param>
        /// <returns>Geohash 文本；纬度出界返回空串。</returns>
        [[nodiscard]] static String Encode(const GeoPoint& point, SizeType precision = 8)
        {
            if (precision == 0 || precision > MaxPrecision)
            {
                precision = MaxPrecision;
            }
            if (point.Latitude < -90.0 || point.Latitude > 90.0 ||
                point.Longitude < -180.0 || point.Longitude > 180.0)
            {
                return String();
            }

            double latMin = -90.0;
            double latMax = 90.0;
            double lonMin = -180.0;
            double lonMax = 180.0;
            bool isLongitude = true;
            int bit = 0;
            int characterIndex = 0;
            String result;

            while (result.Length() < precision)
            {
                if (isLongitude)
                {
                    const double mid = (lonMin + lonMax) / 2.0;
                    if (point.Longitude >= mid)
                    {
                        characterIndex = (characterIndex << 1) | 1;
                        lonMin = mid;
                    }
                    else
                    {
                        characterIndex = characterIndex << 1;
                        lonMax = mid;
                    }
                }
                else
                {
                    const double mid = (latMin + latMax) / 2.0;
                    if (point.Latitude >= mid)
                    {
                        characterIndex = (characterIndex << 1) | 1;
                        latMin = mid;
                    }
                    else
                    {
                        characterIndex = characterIndex << 1;
                        latMax = mid;
                    }
                }
                isLongitude = !isLongitude;
                ++bit;
                if (bit == 5)
                {
                    result.Append(Alphabet[characterIndex]);
                    characterIndex = 0;
                    bit = 0;
                }
            }
            return result;
        }

        /// <summary>解码 Geohash 的包围盒。</summary>
        /// <param name="hash">Geohash 文本（大小写不敏感）。</param>
        /// <param name="box">输出包围盒。</param>
        /// <returns>是否为合法 Geohash。</returns>
        [[nodiscard]] static bool TryDecodeBox(const StringView& hash, GeoBoundingBox& box)
        {
            double latMin = -90.0;
            double latMax = 90.0;
            double lonMin = -180.0;
            double lonMax = 180.0;
            bool isLongitude = true;

            for (SizeType index = 0; index < hash.Length(); ++index)
            {
                const int alphabetIndex = AlphabetIndex(hash[index]);
                if (alphabetIndex < 0)
                {
                    return false;
                }
                for (int bit = 4; bit >= 0; --bit)
                {
                    const bool one = ((alphabetIndex >> bit) & 1) != 0;
                    if (isLongitude)
                    {
                        const double mid = (lonMin + lonMax) / 2.0;
                        if (one) { lonMin = mid; } else { lonMax = mid; }
                    }
                    else
                    {
                        const double mid = (latMin + latMax) / 2.0;
                        if (one) { latMin = mid; } else { latMax = mid; }
                    }
                    isLongitude = !isLongitude;
                }
            }
            box.MinLatitude = latMin;
            box.MaxLatitude = latMax;
            box.MinLongitude = lonMin;
            box.MaxLongitude = lonMax;
            return true;
        }

        /// <summary>解码 Geohash 为单元中心点。</summary>
        /// <param name="hash">Geohash 文本。</param>
        /// <param name="point">输出中心点。</param>
        /// <returns>是否为合法 Geohash。</returns>
        [[nodiscard]] static bool TryDecode(const StringView& hash, GeoPoint& point)
        {
            GeoBoundingBox box;
            if (!TryDecodeBox(hash, box))
            {
                return false;
            }
            point.Latitude = (box.MinLatitude + box.MaxLatitude) / 2.0;
            point.Longitude = (box.MinLongitude + box.MaxLongitude) / 2.0;
            return true;
        }

        /// <summary>取八邻域中某一方向的 Geohash（近似算法：中心点按单元尺寸平移后重新编码）。</summary>
        /// <param name="hash">原 Geohash。</param>
        /// <param name="latitudeStep">纬度方向平移量（-1 / 0 / 1，以单元高度为单位）。</param>
        /// <param name="longitudeStep">经度方向平移量（-1 / 0 / 1，以单元宽度为单位）。</param>
        /// <returns>邻域 Geohash；越出极点返回空串。</returns>
        [[nodiscard]] static String Neighbor(const StringView& hash,
                                             int latitudeStep, int longitudeStep)
        {
            GeoBoundingBox box;
            if (!TryDecodeBox(hash, box))
            {
                return String();
            }
            GeoPoint center;
            center.Latitude = (box.MinLatitude + box.MaxLatitude) / 2.0;
            center.Longitude = (box.MinLongitude + box.MaxLongitude) / 2.0;
            const double height = box.MaxLatitude - box.MinLatitude;
            const double width = box.MaxLongitude - box.MinLongitude;
            const double latitude = center.Latitude + latitudeStep * height;
            if (latitude < -90.0 || latitude > 90.0)
            {
                return String();
            }
            double longitude = center.Longitude + longitudeStep * width;
            longitude = GeoBearing::NormalizeLongitude(longitude);
            GeoPoint target;
            target.Latitude = latitude;
            target.Longitude = longitude;
            return Encode(target, hash.Length());
        }

    private:
        /// <summary>字符在 Geohash 字母表中的下标（大小写不敏感）。</summary>
        /// <param name="character">输入字符。</param>
        /// <returns>0..31；不在字母表返回 -1。</returns>
        [[nodiscard]] static int AlphabetIndex(char character) noexcept
        {
            if (character >= 'A' && character <= 'Z')
            {
                character = static_cast<char>(character - 'A' + 'a');
            }
            for (int index = 0; index < 32; ++index)
            {
                if (Alphabet[index] == character)
                {
                    return index;
                }
            }
            return -1;
        }
    };

    // ========================================================================
    //  GeoMercator —— Web Mercator（EPSG:3857）
    // ========================================================================
    /// <summary>类型 <c>GeoMercator</c>：职责与用法见下列公开成员。</summary>
    class GeoMercator final
    {
    public:
        /// <summary>3857 使用的球半径（WGS-84 长半轴，米）。</summary>
        static constexpr double Radius = 6378137.0;
        /// <summary>投影允许的最大纬度（度）。</summary>
        static constexpr double MaxLatitude = 85.051128779806589;

        /// <summary>构造 <c>GeoMercator</c>：按参数初始化实例。</summary>
        GeoMercator() = delete;

        /// <summary>经纬度 → Web Mercator 平面坐标（米）。</summary>
        /// <param name="point">经纬度点。</param>
        /// <param name="x">输出东向坐标（米）。</param>
        /// <param name="y">输出北向坐标（米）。</param>
        /// <returns>纬度超出 ±MaxLatitude 时 false。</returns>
        [[nodiscard]] static bool TryForward(const GeoPoint& point, double& x, double& y) noexcept
        {
            if (point.Latitude < -MaxLatitude || point.Latitude > MaxLatitude ||
                point.Longitude < -180.0 || point.Longitude > 180.0)
            {
                return false;
            }
            x = Radius * GeoDistance::ToRadians(point.Longitude);
            const double clamped = std::max(-MaxLatitude, std::min(MaxLatitude, point.Latitude));
            const double latitudeRad = GeoDistance::ToRadians(clamped);
            y = Radius * std::log(std::tan(0.7853981633974483 + latitudeRad / 2.0));   // π/4
            return true;
        }

        /// <summary>Web Mercator 平面坐标 → 经纬度。</summary>
        /// <param name="x">东向坐标（米）。</param>
        /// <param name="y">北向坐标（米）。</param>
        /// <returns>经纬度点。</returns>
        [[nodiscard]] static GeoPoint Inverse(double x, double y) noexcept
        {
            GeoPoint point;
            point.Longitude = GeoDistance::ToDegrees(x / Radius);
            point.Latitude = GeoDistance::ToDegrees(2.0 * std::atan(std::exp(y / Radius)) -
                                                    1.5707963267948966);   // π/2
            return point;
        }
    };

    // ========================================================================
    //  GeoFormat —— DMS 文本
    // ========================================================================
    /// <summary>类型 <c>GeoFormat</c>：职责与用法见下列公开成员。</summary>
    class GeoFormat final
    {
    public:
        /// <summary>构造 <c>GeoFormat</c>：按参数初始化实例。</summary>
        GeoFormat() = delete;

        /// <summary>纬度 → DMS 文本（如 "37°46'22.2\"N"）。</summary>
        /// <param name="latitude">纬度（度）。</param>
        /// <param name="seconds">小数秒位数（0..6）。</param>
        /// <returns>DMS 文本。</returns>
        [[nodiscard]] static String FormatLatitude(double latitude, int seconds = 1)
        {
            const char hemisphere = latitude >= 0.0 ? 'N' : 'S';
            return FormatCoordinate(std::fabs(latitude), seconds, hemisphere);
        }

        /// <summary>经度 → DMS 文本（如 "122°25'12.6\"W"）。</summary>
        /// <param name="longitude">经度（度）。</param>
        /// <param name="seconds">小数秒位数（0..6）。</param>
        /// <returns>DMS 文本。</returns>
        [[nodiscard]] static String FormatLongitude(double longitude, int seconds = 1)
        {
            const char hemisphere = longitude >= 0.0 ? 'E' : 'W';
            return FormatCoordinate(std::fabs(longitude), seconds, hemisphere);
        }

        /// <summary>解析 "DD°MM'SS.sss"H 形式的 DMS 文本。</summary>
        /// <param name="text">DMS 文本。</param>
        /// <param name="value">输出十进制度。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool TryParse(const StringView& text, double& value)
        {
            // 形式：数字[°数字['数字[.小数]"]]H
            SizeType index = 0;
            double degrees = 0.0;
            if (!ReadNumber(text, index, degrees))
            {
                return false;
            }
            double minutes = 0.0;
            double seconds = 0.0;
            const bool hasDegreeSign =
                (index + 1 < text.Length() &&
                 text[index] == static_cast<char>(0xC2) &&
                 text[index + 1] == static_cast<char>(0xB0));
            if (hasDegreeSign)
            {
                index += 2;
                if (!ReadNumber(text, index, minutes))
                {
                    return false;
                }
                if (index < text.Length() && text[index] == '\'')
                {
                    ++index;
                    // 秒可选（"37°46'N" 也合法）
                    if (index < text.Length() &&
                        ((text[index] >= '0' && text[index] <= '9') || text[index] == '.'))
                    {
                        if (!ReadNumber(text, index, seconds))
                        {
                            return false;
                        }
                    }
                }
            }
            // 跳过可选的秒符号双引号
            if (index < text.Length() && text[index] == '"')
            {
                ++index;
            }
            if (index >= text.Length())
            {
                return false;
            }
            const char hemisphere = text[index];
            ++index;
            if (index != text.Length())
            {
                return false;
            }
            if (hemisphere != 'N' && hemisphere != 'S' && hemisphere != 'E' && hemisphere != 'W')
            {
                return false;
            }
            const bool isNegative = (hemisphere == 'S' || hemisphere == 'W');
            double result = degrees + minutes / 60.0 + seconds / 3600.0;
            if (isNegative)
            {
                result = -result;
            }
            value = result;
            return true;
        }

    private:
        /// <summary>从当前位置读一个十进制数（支持小数点）。</summary>
        /// <param name="text">完整文本。</param>
        /// <param name="index">读写位置。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>是否读到至少一个数字。</returns>
        [[nodiscard]] static bool ReadNumber(const StringView& text, SizeType& index, double& value)
        {
            const SizeType start = index;
            while (index < text.Length() &&
                   ((text[index] >= '0' && text[index] <= '9') || text[index] == '.'))
            {
                ++index;
            }
            if (index == start)
            {
                return false;
            }
            // 手写十进制求值，避免依赖全局 locale
            double result = 0.0;
            bool afterPoint = false;
            double scale = 0.1;
            for (SizeType i = start; i < index; ++i)
            {
                if (text[i] == '.')
                {
                    afterPoint = true;
                    continue;
                }
                const int digit = text[i] - '0';
                if (!afterPoint)
                {
                    result = result * 10.0 + digit;
                }
                else
                {
                    result += digit * scale;
                    scale *= 0.1;
                }
            }
            value = result;
            return true;
        }

        /// <summary>按 度/分/秒/半球 拼装 DMS 文本。</summary>
        /// <param name="absolute">绝对值（度）。</param>
        /// <param name="secondsDigits">小数秒位数。</param>
        /// <param name="hemisphere">半球字符。</param>
        /// <returns>DMS 文本。</returns>
        [[nodiscard]] static String FormatCoordinate(double absolute, int secondsDigits,
                                                     char hemisphere)
        {
            if (secondsDigits < 0 || secondsDigits > 6)
            {
                secondsDigits = 1;
            }
            const int totalDegrees = static_cast<int>(absolute);
            const double minutesTotal = (absolute - totalDegrees) * 60.0;
            const int minutes = static_cast<int>(minutesTotal);
            const double seconds = (minutesTotal - minutes) * 60.0;

            String result;
            char buffer[32];
            // 度
            {
                int length = 0;
                int temp = totalDegrees;
                if (temp == 0)
                {
                    buffer[length++] = '0';
                }
                char reversed[12];
                int reversedLength = 0;
                while (temp > 0)
                {
                    reversed[reversedLength++] = static_cast<char>('0' + temp % 10);
                    temp /= 10;
                }
                while (reversedLength > 0)
                {
                    buffer[length++] = reversed[--reversedLength];
                }
                result.Append(buffer, static_cast<SizeType>(length));
            }
            result.Append("°");
            // 分（两位）
            result.Append(static_cast<char>('0' + (minutes / 10) % 10));
            result.Append(static_cast<char>('0' + minutes % 10));
            result.Append(static_cast<char>(0x27));   // 分符号 '
            // 秒（整数两位 + 指定小数位）
            const double scale = std::pow(10.0, secondsDigits);
            const double roundedSeconds = std::round(seconds * scale) / scale;
            const int wholeSeconds = static_cast<int>(roundedSeconds);
            result.Append(static_cast<char>('0' + (wholeSeconds / 10) % 10));
            result.Append(static_cast<char>('0' + wholeSeconds % 10));
            if (secondsDigits > 0)
            {
                result.Append('.');
                double fraction = roundedSeconds - wholeSeconds;
                for (int digitIndex = 0; digitIndex < secondsDigits; ++digitIndex)
                {
                    fraction *= 10.0;
                    const int digit = static_cast<int>(fraction) % 10;
                    result.Append(static_cast<char>('0' + digit));
                    fraction -= static_cast<int>(fraction);
                }
            }
            result.Append('"');
            result.Append(hemisphere);
            return result;
        }
    };
}  // namespace ASL::Mathematics
