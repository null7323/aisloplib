// ============================================================================
//  第 337 批：HTTP/3 帧 / 无偏博弈 / 最小包围球（3 文件 / 12 能力）
//  oracle：HTTP/3 用 RFC 9114 帧布局手工向量；SG/Nim/Wythoff 与递归穷举
//  对拍；最小包围圆/球用「枚举 2/3/4 点子集」的暴力最优解对拍。
// ============================================================================
#include "../ASL/Net/Http3Frame.h"
#include "../ASL/Mathematics/ImpartialGames.h"
#include "../ASL/Geometry/MinimumEnclosingBall.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg337 final
    {
        UInt32 State = 0x33713371u;

        UInt32 Next() noexcept
        {
            State = State * 1664525u + 1013904223u;
            return State;
        }

        int NextInt(int limit) noexcept
        {
            return static_cast<int>(Next() % static_cast<UInt32>(limit));
        }
    };

    /// <summary>构造字节向量。</summary>
    std::vector<UInt8> Bytes337(std::initializer_list<int> values)
    {
        std::vector<UInt8> bytes;
        bytes.reserve(values.size());
        for (const int value : values)
        {
            bytes.push_back(static_cast<UInt8>(value));
        }
        return bytes;
    }

    /// <summary>递归计算减法游戏的 SG 值（oracle）。</summary>
    SizeType RecursiveGrundy337(SizeType stones,
                                const std::vector<SizeType>& allowed,
                                std::vector<Int32>& memo)
    {
        if (memo[stones] >= 0)
        {
            return static_cast<SizeType>(memo[stones]);
        }
        std::vector<UInt8> seen(stones + 2, 0);
        for (const SizeType move : allowed)
        {
            if (move == 0 || move > stones)
            {
                continue;
            }
            const SizeType value = RecursiveGrundy337(stones - move, allowed, memo);
            seen[value] = 1;
        }
        SizeType mex = 0;
        while (mex < seen.size() && seen[mex] != 0)
        {
            ++mex;
        }
        memo[stones] = static_cast<Int32>(mex);
        return mex;
    }

    /// <summary>Nim 必败判定（oracle，递归枚举所有走法 + 记忆化）。</summary>
    bool NimLosing337(std::vector<SizeType> piles,
                      std::map<std::vector<SizeType>, UInt8>& memo)
    {
        std::sort(piles.begin(), piles.end());
        const auto found = memo.find(piles);
        if (found != memo.end())
        {
            return found->second != 0;
        }
        if (piles.empty() || piles.back() == 0)
        {
            memo[piles] = 1;
            return true;
        }
        for (SizeType index = 0; index < piles.size(); ++index)
        {
            for (SizeType target = 0; target < piles[index]; ++target)
            {
                std::vector<SizeType> next = piles;
                next[index] = target;
                if (NimLosing337(next, memo))
                {
                    memo[piles] = 0;
                    return false;  // 存在让对手必败的走法
                }
            }
        }
        memo[piles] = 1;
        return true;
    }

    /// <summary>Wythoff 必败表（oracle，动态规划）。</summary>
    std::vector<std::vector<UInt8>> WythoffTable337(SizeType limit)
    {
        std::vector<std::vector<UInt8>> losing(
            limit + 1, std::vector<UInt8>(limit + 1, 0));
        for (SizeType a = 0; a <= limit; ++a)
        {
            for (SizeType b = 0; b <= limit; ++b)
            {
                bool allWinning = true;
                for (SizeType take = 1; take <= a && allWinning; ++take)
                {
                    if (losing[a - take][b] != 0)
                    {
                        allWinning = false;
                    }
                }
                for (SizeType take = 1; take <= b && allWinning; ++take)
                {
                    if (losing[a][b - take] != 0)
                    {
                        allWinning = false;
                    }
                }
                for (SizeType take = 1; take <= std::min(a, b) && allWinning;
                     ++take)
                {
                    if (losing[a - take][b - take] != 0)
                    {
                        allWinning = false;
                    }
                }
                losing[a][b] = allWinning ? 1 : 0;
            }
        }
        return losing;
    }

    /// <summary>暴力最小圆（枚举 2/3 点）。</summary>
    ASL::Geometry::EnclosingCircle BruteCircle337(
        const std::vector<ASL::Geometry::EnclosingPoint2>& points)
    {
        using namespace ASL::Geometry;
        const Float64 tolerance = 1e-9;
        EnclosingCircle best;
        const auto consider = [&](const EnclosingCircle& candidate)
        {
            if (!candidate.Valid)
            {
                return;
            }
            for (const EnclosingPoint2& point : points)
            {
                const Float64 dx = point.X - candidate.Center.X;
                const Float64 dy = point.Y - candidate.Center.Y;
                if (dx * dx + dy * dy
                    > (candidate.Radius + tolerance)
                          * (candidate.Radius + tolerance))
                {
                    return;
                }
            }
            if (!best.Valid || candidate.Radius < best.Radius)
            {
                best = candidate;
            }
        };
        const auto fromTwo = [](const EnclosingPoint2& a,
                                const EnclosingPoint2& b)
        {
            EnclosingCircle circle;
            circle.Center.X = 0.5 * (a.X + b.X);
            circle.Center.Y = 0.5 * (a.Y + b.Y);
            const Float64 dx = a.X - b.X;
            const Float64 dy = a.Y - b.Y;
            circle.Radius = 0.5 * std::sqrt(dx * dx + dy * dy);
            circle.Valid = true;
            return circle;
        };
        const auto fromThree = [](const EnclosingPoint2& a,
                                  const EnclosingPoint2& b,
                                  const EnclosingPoint2& c)
        {
            EnclosingCircle circle;
            const Float64 bx = b.X - a.X;
            const Float64 by = b.Y - a.Y;
            const Float64 cx = c.X - a.X;
            const Float64 cy = c.Y - a.Y;
            const Float64 determinant = 2.0 * (bx * cy - by * cx);
            if (std::fabs(determinant) < 1e-12)
            {
                return circle;
            }
            const Float64 bLength = bx * bx + by * by;
            const Float64 cLength = cx * cx + cy * cy;
            const Float64 ux = (cy * bLength - by * cLength) / determinant;
            const Float64 uy = (bx * cLength - cx * bLength) / determinant;
            circle.Center.X = a.X + ux;
            circle.Center.Y = a.Y + uy;
            circle.Radius = std::sqrt(ux * ux + uy * uy);
            circle.Valid = true;
            return circle;
        };
        for (SizeType first = 0; first < points.size(); ++first)
        {
            consider(fromTwo(points[first], points[first]));
            for (SizeType second = first + 1; second < points.size(); ++second)
            {
                consider(fromTwo(points[first], points[second]));
                for (SizeType third = second + 1; third < points.size(); ++third)
                {
                    consider(fromThree(points[first], points[second],
                                       points[third]));
                }
            }
        }
        return best;
    }

    /// <summary>暴力最小球（枚举 2/3/4 点）。</summary>
    ASL::Geometry::EnclosingSphere BruteSphere337(
        const std::vector<ASL::Geometry::EnclosingPoint3>& points)
    {
        using namespace ASL::Geometry;
        const Float64 tolerance = 1e-9;
        EnclosingSphere best;
        const auto consider = [&](const EnclosingSphere& candidate)
        {
            if (!candidate.Valid)
            {
                return;
            }
            for (const EnclosingPoint3& point : points)
            {
                const Float64 dx = point.X - candidate.Center.X;
                const Float64 dy = point.Y - candidate.Center.Y;
                const Float64 dz = point.Z - candidate.Center.Z;
                if (dx * dx + dy * dy + dz * dz
                    > (candidate.Radius + tolerance)
                          * (candidate.Radius + tolerance))
                {
                    return;
                }
            }
            if (!best.Valid || candidate.Radius < best.Radius)
            {
                best = candidate;
            }
        };
        const auto fromTwo = [](const EnclosingPoint3& a,
                                const EnclosingPoint3& b)
        {
            EnclosingSphere sphere;
            sphere.Center.X = 0.5 * (a.X + b.X);
            sphere.Center.Y = 0.5 * (a.Y + b.Y);
            sphere.Center.Z = 0.5 * (a.Z + b.Z);
            const Float64 dx = a.X - b.X;
            const Float64 dy = a.Y - b.Y;
            const Float64 dz = a.Z - b.Z;
            sphere.Radius = 0.5 * std::sqrt(dx * dx + dy * dy + dz * dz);
            sphere.Valid = true;
            return sphere;
        };
        const auto fromThree = [](const EnclosingPoint3& a,
                                  const EnclosingPoint3& b,
                                  const EnclosingPoint3& c)
        {
            EnclosingSphere sphere;
            const Float64 ax = b.X - a.X;
            const Float64 ay = b.Y - a.Y;
            const Float64 az = b.Z - a.Z;
            const Float64 bx = c.X - a.X;
            const Float64 by = c.Y - a.Y;
            const Float64 bz = c.Z - a.Z;
            const Float64 aa = ax * ax + ay * ay + az * az;
            const Float64 bb = bx * bx + by * by + bz * bz;
            const Float64 ab = ax * bx + ay * by + az * bz;
            const Float64 determinant = aa * bb - ab * ab;
            if (std::fabs(determinant) < 1e-12)
            {
                return sphere;
            }
            const Float64 rhsA = 0.5 * aa;
            const Float64 rhsB = 0.5 * bb;
            const Float64 s = (rhsA * bb - ab * rhsB) / determinant;
            const Float64 t = (aa * rhsB - ab * rhsA) / determinant;
            sphere.Center.X = a.X + s * ax + t * bx;
            sphere.Center.Y = a.Y + s * ay + t * by;
            sphere.Center.Z = a.Z + s * az + t * bz;
            const Float64 dx = sphere.Center.X - a.X;
            const Float64 dy = sphere.Center.Y - a.Y;
            const Float64 dz = sphere.Center.Z - a.Z;
            sphere.Radius = std::sqrt(dx * dx + dy * dy + dz * dz);
            sphere.Valid = true;
            return sphere;
        };
        const auto fromFour = [](const EnclosingPoint3& a,
                                 const EnclosingPoint3& b,
                                 const EnclosingPoint3& c,
                                 const EnclosingPoint3& d)
        {
            EnclosingSphere sphere;
            const Float64 ax = b.X - a.X;
            const Float64 ay = b.Y - a.Y;
            const Float64 az = b.Z - a.Z;
            const Float64 bx = c.X - a.X;
            const Float64 by = c.Y - a.Y;
            const Float64 bz = c.Z - a.Z;
            const Float64 cx = d.X - a.X;
            const Float64 cy = d.Y - a.Y;
            const Float64 cz = d.Z - a.Z;
            const Float64 determinant =
                ax * (by * cz - bz * cy) - ay * (bx * cz - bz * cx)
                + az * (bx * cy - by * cx);
            if (std::fabs(determinant) < 1e-9)
            {
                return sphere;
            }
            const Float64 rhsA = 0.5 * (ax * ax + ay * ay + az * az);
            const Float64 rhsB = 0.5 * (bx * bx + by * by + bz * bz);
            const Float64 rhsC = 0.5 * (cx * cx + cy * cy + cz * cz);
            const Float64 bcx = by * cz - bz * cy;
            const Float64 bcy = bz * cx - bx * cz;
            const Float64 bcz = bx * cy - by * cx;
            const Float64 cax = cy * az - cz * ay;
            const Float64 cay = cz * ax - cx * az;
            const Float64 caz = cx * ay - cy * ax;
            const Float64 abx = ay * bz - az * by;
            const Float64 aby = az * bx - ax * bz;
            const Float64 abz = ax * by - ay * bx;
            sphere.Center.X = a.X + (rhsA * bcx + rhsB * cax + rhsC * abx) / determinant;
            sphere.Center.Y = a.Y + (rhsA * bcy + rhsB * cay + rhsC * aby) / determinant;
            sphere.Center.Z = a.Z + (rhsA * bcz + rhsB * caz + rhsC * abz) / determinant;
            const Float64 dx = sphere.Center.X - a.X;
            const Float64 dy = sphere.Center.Y - a.Y;
            const Float64 dz = sphere.Center.Z - a.Z;
            sphere.Radius = std::sqrt(dx * dx + dy * dy + dz * dz);
            sphere.Valid = true;
            return sphere;
        };
        for (SizeType first = 0; first < points.size(); ++first)
        {
            consider(fromTwo(points[first], points[first]));
            for (SizeType second = first + 1; second < points.size(); ++second)
            {
                consider(fromTwo(points[first], points[second]));
                for (SizeType third = second + 1; third < points.size(); ++third)
                {
                    consider(fromThree(points[first], points[second],
                                       points[third]));
                    for (SizeType fourth = third + 1; fourth < points.size();
                         ++fourth)
                    {
                        consider(fromFour(points[first], points[second],
                                          points[third], points[fourth]));
                    }
                }
            }
        }
        return best;
    }
}  // namespace

void TestRound337()
{
    using namespace ::ASL;
    using namespace ::ASL::Net;
    using namespace ::ASL::Mathematics;
    using namespace ::ASL::Geometry;

    CHECK_SECTION("本体337 / HTTP/3 帧编解码");
    {
        Http3Frame frame;
        frame.Type = static_cast<UInt64>(Http3FrameType::Data);
        frame.Payload = Bytes337({1, 2, 3});
        std::vector<UInt8> bytes;
        CHECK(Http3Codec::EncodeFrame(frame, bytes));
        const std::vector<UInt8> expected = Bytes337({0x00, 0x03, 1, 2, 3});
        CHECK(bytes == expected);

        Http3Frame decoded;
        SizeType consumed = 0;
        CHECK(Http3Codec::DecodeFrame(bytes.data(), bytes.size(), decoded,
                                      consumed));
        CHECK(consumed == bytes.size());
        CHECK(decoded.Type == 0);
        CHECK(decoded.Payload == frame.Payload);

        frame.Type = static_cast<UInt64>(Http3FrameType::Headers);
        frame.Payload.clear();
        bytes.clear();
        CHECK(Http3Codec::EncodeFrame(frame, bytes));
        const std::vector<UInt8> emptyHeaders = Bytes337({0x01, 0x00});
        CHECK(bytes == emptyHeaders);

        frame.Type = 0x21;
        frame.Payload = Bytes337({0xFF});
        bytes.clear();
        CHECK(Http3Codec::EncodeFrame(frame, bytes));
        const std::vector<UInt8> unknown = Bytes337({0x21, 0x01, 0xFF});
        CHECK(bytes == unknown);
        CHECK(Http3Codec::DecodeFrame(bytes.data(), bytes.size(), decoded,
                                      consumed));
        CHECK(decoded.Type == 0x21);
        CHECK(decoded.Payload == frame.Payload);

        // 连续多帧：DecodeFrame 只消费第一帧，DecodeFrames 全部消费。
        std::vector<UInt8> combined = expected;
        combined.insert(combined.end(), unknown.begin(), unknown.end());
        CHECK(Http3Codec::DecodeFrame(combined.data(), combined.size(), decoded,
                                      consumed));
        CHECK(consumed == expected.size());
        std::vector<Http3Frame> frames;
        CHECK(Http3Codec::DecodeFrames(combined.data(), combined.size(), frames));
        CHECK(frames.size() == 2);
        CHECK(frames[0].Type == 0);
        CHECK(frames[1].Type == 0x21);

        // 长度超过剩余字节 / varint 截断 / 尾随单字节。
        const std::vector<UInt8> overrun = Bytes337({0x00, 0x05, 1, 2});
        CHECK(!Http3Codec::DecodeFrame(overrun.data(), overrun.size(), decoded,
                                       consumed));
        const std::vector<UInt8> truncated = Bytes337({0x40});
        CHECK(!Http3Codec::DecodeFrame(truncated.data(), truncated.size(),
                                       decoded, consumed));
        std::vector<UInt8> trailing = combined;
        trailing.push_back(0xFF);
        CHECK(!Http3Codec::DecodeFrames(trailing.data(), trailing.size(), frames));
        CHECK(frames.empty());

        // 大载荷。
        frame.Type = static_cast<UInt64>(Http3FrameType::Data);
        frame.Payload.assign(200, 0x5A);
        bytes.clear();
        CHECK(Http3Codec::EncodeFrame(frame, bytes));
        CHECK(bytes.size() == 1 + 2 + 200);
        CHECK(Http3Codec::DecodeFrame(bytes.data(), bytes.size(), decoded,
                                      consumed));
        CHECK(decoded.Payload.size() == 200);
        CHECK(consumed == bytes.size());
    }

    CHECK_SECTION("本体337 / HTTP/3 SETTINGS 与 GOAWAY");
    {
        const std::vector<Http3Setting> settings = {
            {0x01, 4096}, {0x06, 65536}, {0x07, 16}};
        std::vector<UInt8> payload;
        CHECK(Http3Codec::EncodeSettings(settings, payload));
        const std::vector<UInt8> expected = Bytes337({
            0x01, 0x50, 0x00,
            0x06, 0x80, 0x01, 0x00, 0x00,
            0x07, 0x10});
        CHECK(payload == expected);

        std::vector<Http3Setting> decoded;
        CHECK(Http3Codec::DecodeSettings(payload, decoded));
        CHECK(decoded.size() == 3);
        CHECK(decoded[0].Identifier == 1 && decoded[0].Value == 4096);
        CHECK(decoded[1].Identifier == 6 && decoded[1].Value == 65536);
        CHECK(decoded[2].Identifier == 7 && decoded[2].Value == 16);

        Http3Frame frame;
        CHECK(Http3Codec::BuildSettingsFrame(settings, frame));
        CHECK(frame.Type == 4);
        CHECK(frame.Payload == expected);

        const std::vector<Http3Setting> duplicate = {{1, 2}, {1, 3}};
        std::vector<UInt8> unused;
        CHECK(!Http3Codec::EncodeSettings(duplicate, unused));
        std::vector<Http3Setting> duplicateOut;
        const std::vector<UInt8> duplicatePayload = Bytes337({
            0x01, 0x02, 0x01, 0x03});
        CHECK(!Http3Codec::DecodeSettings(duplicatePayload, duplicateOut));

        std::vector<Http3Setting> empty;
        std::vector<UInt8> emptyPayload;
        CHECK(Http3Codec::EncodeSettings({}, emptyPayload));
        CHECK(emptyPayload.empty());
        CHECK(Http3Codec::DecodeSettings(emptyPayload, empty));
        CHECK(empty.empty());
        const std::vector<UInt8> half = Bytes337({0x01, 0x50});
        CHECK(!Http3Codec::DecodeSettings(half, empty));

        const std::vector<UInt8> goAway = Http3Codec::BuildGoAway(4660);
        const std::vector<UInt8> goAwayExpected = Bytes337({0x52, 0x34});
        CHECK(goAway == goAwayExpected);
        UInt64 streamId = 0;
        CHECK(Http3Codec::ParseGoAway(goAway, streamId));
        CHECK(streamId == 4660);
        CHECK(!Http3Codec::ParseGoAway(Bytes337({0x52}), streamId));
        const std::vector<UInt8> pushId = Http3Codec::BuildMaxPushId(100);
        const std::vector<UInt8> pushIdExpected = Bytes337({0x40, 0x64});
        CHECK(pushId == pushIdExpected);
    }

    CHECK_SECTION("本体337 / Sprague–Grundy 与 Nim");
    {
        const auto modulo = ImpartialGames::GrundySubtraction(30, {1, 2});
        for (SizeType index = 0; index < modulo.size(); ++index)
        {
            CHECK(modulo[index] == index % 3);
        }
        const std::vector<SizeType> allowed = {1, 3, 4};
        const auto table = ImpartialGames::GrundySubtraction(50, allowed);
        std::vector<Int32> memo(51, -1);
        for (SizeType index = 0; index < table.size(); ++index)
        {
            CHECK(table[index] == RecursiveGrundy337(index, allowed, memo));
        }
        const auto blocked = ImpartialGames::GrundySubtraction(10, {});
        for (const SizeType value : blocked)
        {
            CHECK(value == 0);
        }
        const auto blockedZero = ImpartialGames::GrundySubtraction(10, {0});
        for (const SizeType value : blockedZero)
        {
            CHECK(value == 0);
        }

        CHECK(!ImpartialGames::NimWinning(std::vector<SizeType>{}));
        CHECK(!ImpartialGames::NimWinning((std::vector<SizeType>{0, 0})));
        CHECK(!ImpartialGames::NimWinning((std::vector<SizeType>{1, 2, 3})));
        CHECK(ImpartialGames::NimWinning((std::vector<SizeType>{1, 2, 4})));
        CHECK(!ImpartialGames::NimWinning((std::vector<SizeType>{1, 2, 3, 0})));

        Lcg337 random;
        std::map<std::vector<SizeType>, UInt8> nimMemo;
        for (int round = 0; round < 60; ++round)
        {
            const SizeType count = 1 + static_cast<SizeType>(random.NextInt(4));
            std::vector<SizeType> piles;
            for (SizeType index = 0; index < count; ++index)
            {
                piles.push_back(static_cast<SizeType>(random.NextInt(7)));
            }
            CHECK(ImpartialGames::NimWinning(piles)
                  == !NimLosing337(piles, nimMemo));
            SizeType pileIndex = 0;
            SizeType newSize = 0;
            const bool hasMove = ImpartialGames::NimWinningMove(
                piles, pileIndex, newSize);
            CHECK(hasMove == ImpartialGames::NimWinning(piles));
            if (hasMove)
            {
                std::vector<SizeType> next = piles;
                next[pileIndex] = newSize;
                CHECK(!ImpartialGames::NimWinning(next));
            }
        }
    }

    CHECK_SECTION("本体337 / Wythoff 必败位置");
    {
        const auto table = WythoffTable337(25);
        for (SizeType a = 0; a <= 25; ++a)
        {
            for (SizeType b = 0; b <= 25; ++b)
            {
                CHECK(ImpartialGames::WythoffLosing(a, b)
                      == (table[a][b] != 0));
            }
        }
        const SizeType pairs[][2] = {
            {0, 0}, {1, 2}, {3, 5}, {4, 7}, {6, 10}, {8, 13}, {9, 15}};
        for (const auto& pair : pairs)
        {
            CHECK(ImpartialGames::WythoffLosing(pair[0], pair[1]));
            CHECK(ImpartialGames::WythoffLosing(pair[1], pair[0]));
        }
        CHECK(!ImpartialGames::WythoffLosing(2, 3));
        CHECK(!ImpartialGames::WythoffLosing(5, 8));
    }

    CHECK_SECTION("本体337 / 最小包围圆");
    {
        CHECK(!MinimumEnclosingBall::MinimumCircle({}).Valid);
        const EnclosingCircle single =
            MinimumEnclosingBall::MinimumCircle({{3.0, -4.0}});
        CHECK(single.Valid);
        CHECK(single.Radius == 0.0);
        CHECK(single.Center.X == 3.0 && single.Center.Y == -4.0);

        const EnclosingCircle pair = MinimumEnclosingBall::MinimumCircle(
            {{0.0, 0.0}, {4.0, 0.0}});
        CHECK(pair.Valid);
        CHECK(std::fabs(pair.Center.X - 2.0) < 1e-12);
        CHECK(std::fabs(pair.Radius - 2.0) < 1e-12);

        const EnclosingCircle triangle = MinimumEnclosingBall::MinimumCircle(
            {{0.0, 0.0}, {4.0, 0.0}, {2.0, 3.0}});
        CHECK(triangle.Valid);
        CHECK(std::fabs(triangle.Center.X - 2.0) < 1e-9);
        CHECK(std::fabs(triangle.Center.Y - 5.0 / 6.0) < 1e-9);
        CHECK(std::fabs(triangle.Radius - std::sqrt(4.0 + 25.0 / 36.0)) < 1e-9);

        const EnclosingCircle collinear = MinimumEnclosingBall::MinimumCircle(
            {{0.0, 0.0}, {1.0, 0.0}, {3.0, 0.0}});
        CHECK(collinear.Valid);
        CHECK(std::fabs(collinear.Center.X - 1.5) < 1e-12);
        CHECK(std::fabs(collinear.Radius - 1.5) < 1e-12);

        std::vector<EnclosingPoint2> ring;
        for (int index = 0; index < 8; ++index)
        {
            const Float64 angle = index * 0.7853981633974483;
            ring.push_back({5.0 * std::cos(angle), 5.0 * std::sin(angle)});
        }
        const EnclosingCircle ringCircle =
            MinimumEnclosingBall::MinimumCircle(ring);
        CHECK(ringCircle.Valid);
        CHECK(std::fabs(ringCircle.Radius - 5.0) < 1e-7);
        CHECK(std::fabs(ringCircle.Center.X) < 1e-7);
        CHECK(std::fabs(ringCircle.Center.Y) < 1e-7);

        Lcg337 random;
        for (int round = 0; round < 20; ++round)
        {
            std::vector<EnclosingPoint2> points;
            for (int index = 0; index < 12; ++index)
            {
                points.push_back({
                    static_cast<Float64>(random.NextInt(2001) - 1000) / 100.0,
                    static_cast<Float64>(random.NextInt(2001) - 1000) / 100.0});
            }
            const EnclosingCircle brute = BruteCircle337(points);
            const EnclosingCircle fast =
                MinimumEnclosingBall::MinimumCircle(points);
            CHECK(brute.Valid && fast.Valid);
            CHECK(std::fabs(brute.Radius - fast.Radius) < 1e-7);
            CHECK(std::fabs(brute.Center.X - fast.Center.X) < 1e-7);
            CHECK(std::fabs(brute.Center.Y - fast.Center.Y) < 1e-7);
        }

        std::vector<EnclosingPoint2> duplicates(5, EnclosingPoint2{1.0, 1.0});
        const EnclosingCircle duplicateCircle =
            MinimumEnclosingBall::MinimumCircle(duplicates);
        CHECK(duplicateCircle.Valid);
        CHECK(duplicateCircle.Radius == 0.0);
        CHECK(duplicateCircle.Center.X == 1.0);
    }

    CHECK_SECTION("本体337 / 最小包围球");
    {
        CHECK(!MinimumEnclosingBall::MinimumSphere({}).Valid);
        const EnclosingSphere single =
            MinimumEnclosingBall::MinimumSphere({{1.0, 2.0, 3.0}});
        CHECK(single.Valid);
        CHECK(single.Radius == 0.0);
        CHECK(single.Center.X == 1.0 && single.Center.Z == 3.0);

        const EnclosingSphere pair = MinimumEnclosingBall::MinimumSphere(
            {{0.0, 0.0, 0.0}, {2.0, 2.0, 2.0}});
        CHECK(pair.Valid);
        CHECK(std::fabs(pair.Center.X - 1.0) < 1e-12);
        CHECK(std::fabs(pair.Radius - std::sqrt(3.0)) < 1e-12);

        const std::vector<EnclosingPoint3> tetrahedron = {
            {1.0, 1.0, 1.0}, {1.0, -1.0, -1.0},
            {-1.0, 1.0, -1.0}, {-1.0, -1.0, 1.0}};
        const EnclosingSphere tetra = MinimumEnclosingBall::MinimumSphere(
            tetrahedron);
        CHECK(tetra.Valid);
        CHECK(std::fabs(tetra.Radius - std::sqrt(3.0)) < 1e-9);
        CHECK(std::fabs(tetra.Center.X) < 1e-9);
        CHECK(std::fabs(tetra.Center.Y) < 1e-9);
        CHECK(std::fabs(tetra.Center.Z) < 1e-9);

        std::vector<EnclosingPoint3> cube;
        for (int x = 0; x <= 1; ++x)
        {
            for (int y = 0; y <= 1; ++y)
            {
                for (int z = 0; z <= 1; ++z)
                {
                    cube.push_back({static_cast<Float64>(x),
                                    static_cast<Float64>(y),
                                    static_cast<Float64>(z)});
                }
            }
        }
        const EnclosingSphere cubeSphere =
            MinimumEnclosingBall::MinimumSphere(cube);
        CHECK(cubeSphere.Valid);
        CHECK(std::fabs(cubeSphere.Center.X - 0.5) < 1e-9);
        CHECK(std::fabs(cubeSphere.Radius - std::sqrt(3.0) / 2.0) < 1e-9);

        const std::vector<EnclosingPoint3> square = {
            {1.0, 1.0, 0.0}, {1.0, -1.0, 0.0},
            {-1.0, 1.0, 0.0}, {-1.0, -1.0, 0.0}};
        const EnclosingSphere flat = MinimumEnclosingBall::MinimumSphere(square);
        CHECK(flat.Valid);
        CHECK(std::fabs(flat.Radius - std::sqrt(2.0)) < 1e-9);
        CHECK(std::fabs(flat.Center.Z) < 1e-9);

        Lcg337 random;
        for (int round = 0; round < 15; ++round)
        {
            std::vector<EnclosingPoint3> points;
            for (int index = 0; index < 10; ++index)
            {
                points.push_back({
                    static_cast<Float64>(random.NextInt(1001) - 500) / 100.0,
                    static_cast<Float64>(random.NextInt(1001) - 500) / 100.0,
                    static_cast<Float64>(random.NextInt(1001) - 500) / 100.0});
            }
            const EnclosingSphere brute = BruteSphere337(points);
            const EnclosingSphere fast =
                MinimumEnclosingBall::MinimumSphere(points);
            CHECK(brute.Valid && fast.Valid);
            CHECK(std::fabs(brute.Radius - fast.Radius) < 1e-6);
            CHECK(std::fabs(brute.Center.X - fast.Center.X) < 1e-6);
            CHECK(std::fabs(brute.Center.Y - fast.Center.Y) < 1e-6);
            CHECK(std::fabs(brute.Center.Z - fast.Center.Z) < 1e-6);
        }
    }
}
