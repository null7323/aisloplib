// ============================================================================
//  第 343 批：Digest 认证 / 矩阵剖面 / HNSW（3 文件 / 11 能力）
//  oracle：Digest 用 RFC 2617 响应向量；矩阵剖面与逐元素 z 距离暴力对拍；
//  HNSW 用精确暴力 top-k 计算召回率。
// ============================================================================
#include "../ASL/Net/DigestAuth.h"
#include "../ASL/Mathematics/MatrixProfile.h"
#include "../ASL/MachineLearning/HnswIndex.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <set>
#include <string>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg343 final
    {
        UInt32 State = 0x34313431u;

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

    /// <summary>MD5 十六进制（测试辅助）。</summary>
    std::string Md5Hex343(const std::string& text)
    {
        const auto digest = ASL::Cryptography::Md5::Compute(text.data(),
                                                            text.size());
        static const char* digits = "0123456789abcdef";
        std::string hex;
        for (SizeType index = 0; index < digest.Count(); ++index)
        {
            const UInt8 byte = digest[index];
            hex.push_back(digits[(byte >> 4) & 0x0F]);
            hex.push_back(digits[byte & 0x0F]);
        }
        return hex;
    }

    /// <summary>逐元素 z-normalized 距离（暴力）。</summary>
    ASL::Float64 BruteZDistance343(const std::vector<ASL::Float64>& series,
                                   SizeType window, SizeType left,
                                   SizeType right)
    {
        ASL::Float64 leftMean = 0.0;
        ASL::Float64 rightMean = 0.0;
        for (SizeType offset = 0; offset < window; ++offset)
        {
            leftMean += series[left + offset];
            rightMean += series[right + offset];
        }
        leftMean /= static_cast<ASL::Float64>(window);
        rightMean /= static_cast<ASL::Float64>(window);
        ASL::Float64 leftDeviation = 0.0;
        ASL::Float64 rightDeviation = 0.0;
        for (SizeType offset = 0; offset < window; ++offset)
        {
            const ASL::Float64 a = series[left + offset] - leftMean;
            const ASL::Float64 b = series[right + offset] - rightMean;
            leftDeviation += a * a;
            rightDeviation += b * b;
        }
        leftDeviation = std::sqrt(leftDeviation
                                  / static_cast<ASL::Float64>(window));
        rightDeviation = std::sqrt(rightDeviation
                                   / static_cast<ASL::Float64>(window));
        ASL::Float64 sum = 0.0;
        for (SizeType offset = 0; offset < window; ++offset)
        {
            const ASL::Float64 a =
                (series[left + offset] - leftMean) / leftDeviation;
            const ASL::Float64 b =
                (series[right + offset] - rightMean) / rightDeviation;
            const ASL::Float64 delta = a - b;
            sum += delta * delta;
        }
        return std::sqrt(sum);
    }

    /// <summary>精确平方距离。</summary>
    ASL::Float64 SquaredDistance343(const std::vector<ASL::Float64>& left,
                                    const std::vector<ASL::Float64>& right)
    {
        ASL::Float64 sum = 0.0;
        for (SizeType index = 0; index < left.size(); ++index)
        {
            const ASL::Float64 delta = left[index] - right[index];
            sum += delta * delta;
        }
        return sum;
    }
}  // namespace

void TestRound343()
{
    using namespace ::ASL;
    using namespace ::ASL::Net;
    using namespace ::ASL::Mathematics;
    using namespace ::ASL::MachineLearning;

    CHECK_SECTION("本体343 / Digest 认证 RFC 2617 向量");
    {
        const std::string header =
            "Digest realm=\"testrealm@host.com\", "
            "qop=\"auth,auth-int\", "
            "nonce=\"dcd98b7102dd2f0e8b11d0f600bfb0c093\", "
            "opaque=\"5ccc069c403ebaf9f0171e9517f40e41\"";
        DigestChallenge challenge;
        CHECK(DigestAuth::ParseChallenge(header, challenge));
        CHECK(challenge.Realm == "testrealm@host.com");
        CHECK(challenge.Qop == "auth");
        CHECK(challenge.Opaque == "5ccc069c403ebaf9f0171e9517f40e41");
        CHECK(challenge.Algorithm == "MD5");

        DigestCredentials credentials;
        credentials.Username = "Mufasa";
        credentials.Password = "Circle Of Life";
        credentials.Method = "GET";
        credentials.Uri = "/dir/index.html";
        credentials.Cnonce = "0a4f113b";
        credentials.NonceCount = 1;
        CHECK(DigestAuth::ComputeResponse(challenge, credentials)
              == "6629fae49393a05397450978507c4ef1");

        std::string authorization;
        CHECK(DigestAuth::BuildAuthorization(challenge, credentials,
                                             authorization));
        CHECK(authorization.find("Digest username=\"Mufasa\"") == 0);
        CHECK(authorization.find("realm=\"testrealm@host.com\"")
              != std::string::npos);
        CHECK(authorization.find("response=\"6629fae49393a05397450978507c4ef1\"")
              != std::string::npos);
        CHECK(authorization.find("qop=auth") != std::string::npos);
        CHECK(authorization.find("nc=00000001") != std::string::npos);
        CHECK(authorization.find("cnonce=\"0a4f113b\"") != std::string::npos);
        CHECK(authorization.find("opaque=\"5ccc069c403ebaf9f0171e9517f40e41\"")
              != std::string::npos);
    }

    CHECK_SECTION("本体343 / Digest 无 qop 与 MD5-sess");
    {
        DigestChallenge challenge;
        CHECK(DigestAuth::ParseChallenge(
            "digest realm=\"r\", nonce=\"n\"", challenge));
        CHECK(challenge.Qop.empty());
        DigestCredentials credentials;
        credentials.Username = "u";
        credentials.Password = "p";
        credentials.Method = "POST";
        credentials.Uri = "/x";
        const std::string ha1 = Md5Hex343("u:r:p");
        const std::string ha2 = Md5Hex343("POST:/x");
        CHECK(DigestAuth::ComputeResponse(challenge, credentials)
              == Md5Hex343(ha1 + ":n:" + ha2));
        std::string authorization;
        CHECK(DigestAuth::BuildAuthorization(challenge, credentials,
                                             authorization));
        CHECK(authorization.find("qop=") == std::string::npos);

        DigestChallenge session;
        CHECK(DigestAuth::ParseChallenge(
            "Digest realm=\"r\", nonce=\"n\", algorithm=MD5-sess", session));
        CHECK(session.Algorithm == "MD5-sess");
        credentials.Cnonce = "abc";
        const std::string sessionHa1 =
            Md5Hex343(Md5Hex343("u:r:p") + ":n:abc");
        CHECK(DigestAuth::ComputeResponse(session, credentials)
              == Md5Hex343(sessionHa1 + ":n:" + ha2));
        CHECK(DigestAuth::BuildAuthorization(session, credentials,
                                             authorization));
        CHECK(authorization.find("algorithm=md5-sess") != std::string::npos);

        DigestChallenge escaped;
        CHECK(DigestAuth::ParseChallenge(
            "Digest realm=\"a\\\"b\", nonce=\"n\"", escaped));
        CHECK(escaped.Realm == "a\"b");

        DigestChallenge invalid;
        CHECK(!DigestAuth::ParseChallenge("Digest realm=\"r\"", invalid));
        CHECK(!DigestAuth::ParseChallenge("Digest nonce=\"n\"", invalid));
        DigestChallenge unsupported;
        CHECK(DigestAuth::ParseChallenge(
            "Digest realm=\"r\", nonce=\"n\", algorithm=SHA-256",
            unsupported));
        CHECK(!DigestAuth::BuildAuthorization(unsupported, credentials,
                                              authorization));
        DigestChallenge qopOnly;
        CHECK(!DigestAuth::ParseChallenge(
            "Digest realm=\"r\", nonce=\"n\", qop=\"auth-int\"", qopOnly));
        DigestChallenge noCnonce;
        CHECK(DigestAuth::ParseChallenge(
            "Digest realm=\"r\", nonce=\"n\", qop=\"auth\"", noCnonce));
        DigestCredentials missing;
        missing.Username = "u";
        missing.Password = "p";
        missing.Method = "GET";
        missing.Uri = "/";
        CHECK(!DigestAuth::BuildAuthorization(noCnonce, missing, authorization));
    }

    CHECK_SECTION("本体343 / 矩阵剖面基础");
    {
        const std::vector<Float64> series = {
            0, 1, 2, 3, 4, 0, 1, 2, 3, 4, 9, 8, 7, 6, 5};
        const MatrixProfileResult result = MatrixProfile::Compute(series, 4, 2);
        CHECK(result.Window == 4);
        CHECK(result.Profile.size() == 12);
        CHECK(result.Profile[0] < 1e-6);
        CHECK(result.Index[0] == 5);
        CHECK(result.Profile[5] < 1e-6);
        CHECK(result.Index[5] == 0);

        const std::vector<Float64> constant(20, 7.0);
        const MatrixProfileResult flat = MatrixProfile::Compute(constant, 3);
        CHECK(!flat.Profile.empty());
        for (const Float64 distance : flat.Profile)
        {
            CHECK(distance < 1e-9);
        }

        const MatrixProfileResult impossible =
            MatrixProfile::Compute(series, 4, 100);
        CHECK(!impossible.Profile.empty());
        for (const Float64 distance : impossible.Profile)
        {
            CHECK(std::isinf(distance));
        }

        CHECK(MatrixProfile::Compute(series, 1).Profile.empty());
        CHECK(MatrixProfile::Compute(series, series.size()).Profile.empty());
        std::vector<Float64> nonfinite = series;
        nonfinite[3] = std::numeric_limits<Float64>::quiet_NaN();
        CHECK(MatrixProfile::Compute(nonfinite, 4).Profile.empty());
    }

    CHECK_SECTION("本体343 / 矩阵剖面随机暴力对拍");
    {
        Lcg343 random;
        for (int round = 0; round < 12; ++round)
        {
            const SizeType length = 30 + static_cast<SizeType>(random.NextInt(30));
            std::vector<Float64> series(length);
            for (Float64& value : series)
            {
                value = static_cast<Float64>(random.NextInt(2001) - 1000) / 100.0;
            }
            const SizeType window = 4 + static_cast<SizeType>(random.NextInt(6));
            const SizeType exclusion = 1 + static_cast<SizeType>(random.NextInt(4));
            const MatrixProfileResult result =
                MatrixProfile::Compute(series, window, exclusion);
            CHECK(result.Profile.size() == length - window + 1);
            const SizeType windows = result.Profile.size();
            for (SizeType left = 0; left < windows; ++left)
            {
                Float64 expected = std::numeric_limits<Float64>::infinity();
                for (SizeType right = 0; right < windows; ++right)
                {
                    if (left == right)
                    {
                        continue;
                    }
                    if ((right > left ? right - left : left - right) <= exclusion)
                    {
                        continue;
                    }
                    expected = std::min(
                        expected,
                        BruteZDistance343(series, window, left, right));
                }
                CHECK(std::fabs(result.Profile[left] - expected) < 1e-7);
                if (std::isfinite(expected))
                {
                    CHECK(result.Index[left] < windows);
                    CHECK(std::fabs(
                              BruteZDistance343(series, window, left,
                                                result.Index[left])
                              - expected)
                          < 1e-7);
                }
            }
        }
    }

    CHECK_SECTION("本体343 / HNSW 精确查询与召回");
    {
        HnswIndex empty(8);
        CHECK(empty.Search({0, 0, 0, 0, 0, 0, 0, 0}, 5).empty());
        CHECK(!empty.Add({0, 0, 0}));  // 维度不符
        CHECK(!empty.Add({0, 0, 0}));
        CHECK(!empty.Add({0, 0, 0, 0, 0, 0, 0,
                          std::numeric_limits<Float64>::quiet_NaN()}));

        HnswIndex small(2, 8, 40);
        CHECK(small.Add({0.0, 0.0}));
        CHECK(small.Add({1.0, 0.0}));
        CHECK(small.Add({5.0, 0.0}));
        CHECK(small.Size() == 3);
        const auto nearest = small.Search({0.1, 0.0}, 2);
        CHECK(nearest.size() == 2);
        CHECK(nearest[0] == 0);
        CHECK(nearest[1] == 1);

        Lcg343 random;
        std::vector<std::vector<Float64>> points;
        const Float64 centers[4][3] = {
            {-10.0, -10.0, 0.0}, {10.0, -10.0, 0.0},
            {-10.0, 10.0, 0.0}, {10.0, 10.0, 0.0}};
        for (int index = 0; index < 240; ++index)
        {
            std::vector<Float64> point(6);
            const int cluster = random.NextInt(4);
            for (int dimension = 0; dimension < 3; ++dimension)
            {
                point[static_cast<SizeType>(dimension)] =
                    centers[cluster][dimension]
                    + static_cast<Float64>(random.NextInt(200) - 100) / 50.0;
            }
            for (int dimension = 3; dimension < 6; ++dimension)
            {
                point[static_cast<SizeType>(dimension)] =
                    static_cast<Float64>(random.NextInt(200) - 100) / 50.0;
            }
            points.push_back(std::move(point));
        }
        HnswIndex index(6, 12, 120, 0x1234ABCDu);
        for (const auto& point : points)
        {
            CHECK(index.Add(point));
        }
        CHECK(index.Size() == points.size());
        index.SetEfSearch(100);

        int hits = 0;
        int total = 0;
        for (int query = 0; query < 40; ++query)
        {
            const auto& target = points[static_cast<SizeType>(query * 5)];
            std::vector<std::pair<Float64, SizeType>> brute;
            for (SizeType candidate = 0; candidate < points.size(); ++candidate)
            {
                brute.emplace_back(SquaredDistance343(target, points[candidate]),
                                   candidate);
            }
            std::sort(brute.begin(), brute.end());
            std::set<SizeType> expected;
            for (SizeType item = 0; item < 10; ++item)
            {
                expected.insert(brute[item].second);
            }
            const auto actual = index.Search(target, 10);
            CHECK(actual.size() == 10);
            Float64 previous = -1.0;
            bool ordered = true;
            for (const SizeType id : actual)
            {
                const Float64 distance = SquaredDistance343(target, points[id]);
                if (distance < previous)
                {
                    ordered = false;
                }
                previous = distance;
                if (expected.count(id) != 0)
                {
                    ++hits;
                }
                ++total;
            }
            CHECK(ordered);
        }
        const Float64 recall = static_cast<Float64>(hits)
                               / static_cast<Float64>(total);
        CHECK(recall > 0.8);

        // 查询已插入的点，应把自身排在第一（距离 0）。
        const auto same = index.Search(points[0], 1);
        CHECK(same.size() == 1);
        CHECK(SquaredDistance343(points[0], points[same[0]]) < 1e-9);
    }

    CHECK_SECTION("本体343 / HNSW 确定性");
    {
        Lcg343 random;
        std::vector<std::vector<Float64>> points;
        for (int index = 0; index < 80; ++index)
        {
            points.push_back({
                static_cast<Float64>(random.NextInt(100)),
                static_cast<Float64>(random.NextInt(100))});
        }
        HnswIndex first(2, 8, 60, 0xCAFEBABEu);
        HnswIndex second(2, 8, 60, 0xCAFEBABEu);
        for (const auto& point : points)
        {
            CHECK(first.Add(point));
            CHECK(second.Add(point));
        }
        const std::vector<Float64> query = {50.0, 50.0};
        const auto left = first.Search(query, 8);
        const auto right = second.Search(query, 8);
        CHECK(left == right);
    }
}
