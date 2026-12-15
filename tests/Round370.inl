// ============================================================================
//  第 370 批：BWT 逆变换改 LF 映射（O(n³) → O(n)）
//  与定义式重建实现随机串对拍，确认重复字符顺序一致。
// ============================================================================
#include "../ASL/Algorithms/AdvancedStringAlgorithms.h"

#include <algorithm>
#include <vector>

namespace
{
    /// <summary>旧版定义式重建（保留在测试里做对拍基准）。</summary>
    std::vector<char> BwtInverseReference(const std::vector<char>& transformed)
    {
        using ASL::SizeType;
        const SizeType count = transformed.size();
        if (count < 2) { return {}; }
        std::vector<std::vector<char>> rows(count, std::vector<char>());
        for (SizeType round = 0; round < count; ++round)
        {
            for (SizeType index = 0; index < count; ++index)
            {
                rows[index].insert(rows[index].begin(), transformed[index]);
            }
            std::sort(rows.begin(), rows.end());
        }
        for (const auto& row : rows)
        {
            if (row.size() == count && row[count - 1] == '$')
            {
                return std::vector<char>(row.begin(), row.begin() + count - 1);
            }
        }
        return {};
    }
}

void TestRound370()
{
    using namespace ::ASL;

    CHECK_SECTION("本体370 / BWT 已知串往返");
    {
        const char* samples[] = {"ab", "banana", "mississippi", "aaaa", "abcabc"};
        for (const char* sample : samples)
        {
            const std::vector<char> text(sample, sample + std::strlen(sample));
            const auto transformed = Algorithms::BurrowsWheeler::Transform(text);
            CHECK(Algorithms::BurrowsWheeler::Inverse(transformed) == text);
            CHECK(Algorithms::BurrowsWheeler::Inverse(transformed)
                  == BwtInverseReference(transformed));
        }
    }

    CHECK_SECTION("本体370 / 随机串与旧实现对拍");
    {
        UInt32 seed = 12345u;
        for (int trial = 0; trial < 60; ++trial)
        {
            const SizeType length = 2 + (seed % 24u);
            std::vector<char> text;
            for (SizeType index = 0; index < length; ++index)
            {
                seed = seed * 1664525u + 1013904223u;
                text.push_back(static_cast<char>('a' + ((seed >> 16) % 4)));
            }
            const auto transformed = Algorithms::BurrowsWheeler::Transform(text);
            CHECK(Algorithms::BurrowsWheeler::Inverse(transformed) == text);
            CHECK(Algorithms::BurrowsWheeler::Inverse(transformed)
                  == BwtInverseReference(transformed));
        }
    }

    CHECK_SECTION("本体370 / 边界");
    {
        CHECK(Algorithms::BurrowsWheeler::Inverse({}).empty());
        CHECK(Algorithms::BurrowsWheeler::Inverse({'$'}).empty());
        // 缺哨兵：失败返回空
        CHECK(Algorithms::BurrowsWheeler::Inverse({'a', 'b', 'c'}).empty());
    }
}
