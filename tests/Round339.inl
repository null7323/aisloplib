// ============================================================================
//  第 339 批：Stream VByte / 持久化向量 / 树同构（3 文件 / 11 能力）
//  oracle：Stream VByte 用规范控制字节与随机往返；持久化向量与 std::vector
//  快照对拍；树同构与 n! 置换暴力判定对拍。
// ============================================================================
#include "../ASL/Compression/StreamVByte.h"
#include "../ASL/Collections/PersistentVector.h"
#include "../ASL/Algorithms/TreeIsomorphism.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <queue>
#include <string>
#include <utility>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg339 final
    {
        UInt32 State = 0x33913391u;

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

    /// <summary>生成路径树。</summary>
    std::vector<std::vector<SizeType>> Path339(SizeType count)
    {
        std::vector<std::vector<SizeType>> adjacency(count);
        for (SizeType index = 0; index + 1 < count; ++index)
        {
            adjacency[index].push_back(index + 1);
            adjacency[index + 1].push_back(index);
        }
        return adjacency;
    }

    /// <summary>生成星形树。</summary>
    std::vector<std::vector<SizeType>> Star339(SizeType count)
    {
        std::vector<std::vector<SizeType>> adjacency(count);
        for (SizeType index = 1; index < count; ++index)
        {
            adjacency[0].push_back(index);
            adjacency[index].push_back(0);
        }
        return adjacency;
    }

    /// <summary>生成随机树（父节点编号小于子节点）。</summary>
    std::vector<std::vector<SizeType>> RandomTree339(SizeType count, Lcg339& random)
    {
        std::vector<std::vector<SizeType>> adjacency(count);
        for (SizeType node = 1; node < count; ++node)
        {
            const SizeType parent = static_cast<SizeType>(
                random.NextInt(static_cast<int>(node)));
            adjacency[parent].push_back(node);
            adjacency[node].push_back(parent);
        }
        return adjacency;
    }

    /// <summary>按置换重标号。</summary>
    std::vector<std::vector<SizeType>> Relabel339(
        const std::vector<std::vector<SizeType>>& adjacency,
        const std::vector<SizeType>& permutation)
    {
        const SizeType count = adjacency.size();
        std::vector<std::vector<SizeType>> result(count);
        for (SizeType node = 0; node < count; ++node)
        {
            for (const SizeType neighbor : adjacency[node])
            {
                if (node < neighbor)
                {
                    result[permutation[node]].push_back(permutation[neighbor]);
                    result[permutation[neighbor]].push_back(permutation[node]);
                }
            }
        }
        return result;
    }

    /// <summary>置换暴力同构判定。</summary>
    bool BruteIsomorphic339(
        const std::vector<std::vector<SizeType>>& left,
        const std::vector<std::vector<SizeType>>& right)
    {
        const SizeType count = left.size();
        if (count != right.size())
        {
            return false;
        }
        std::vector<SizeType> permutation(count);
        std::iota(permutation.begin(), permutation.end(), SizeType(0));
        std::vector<std::vector<UInt8>> matrix(
            count, std::vector<UInt8>(count, 0));
        for (SizeType node = 0; node < count; ++node)
        {
            for (const SizeType neighbor : right[node])
            {
                matrix[node][neighbor] = 1;
            }
        }
        do
        {
            bool valid = true;
            for (SizeType node = 0; node < count && valid; ++node)
            {
                for (const SizeType neighbor : left[node])
                {
                    if (matrix[permutation[node]][permutation[neighbor]] == 0)
                    {
                        valid = false;
                        break;
                    }
                }
            }
            if (valid)
            {
                return true;
            }
        } while (std::next_permutation(permutation.begin(), permutation.end()));
        return false;
    }
}  // namespace

void TestRound339()
{
    using namespace ::ASL;
    using namespace ::ASL::Compression;
    using namespace ::ASL::Collections;
    using namespace ::ASL::Algorithms;

    CHECK_SECTION("本体339 / Stream VByte 规范向量");
    {
        CHECK(StreamVByte::BytesFor(0) == 1);
        CHECK(StreamVByte::BytesFor(255) == 1);
        CHECK(StreamVByte::BytesFor(256) == 2);
        CHECK(StreamVByte::BytesFor(65535) == 2);
        CHECK(StreamVByte::BytesFor(65536) == 3);
        CHECK(StreamVByte::BytesFor(16777215) == 3);
        CHECK(StreamVByte::BytesFor(16777216) == 4);
        CHECK(StreamVByte::BytesFor(0xFFFFFFFFu) == 4);

        const std::vector<UInt32> values = {0, 1, 256, 65536};
        const std::vector<UInt8> encoded = StreamVByte::Encode(values);
        const std::vector<UInt8> expected = {
            0x90, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x01};
        CHECK(encoded == expected);
        CHECK(StreamVByte::EncodedSize(values) == expected.size());

        std::vector<UInt32> decoded;
        CHECK(StreamVByte::Decode(encoded, values.size(), decoded));
        CHECK(decoded == values);

        CHECK(StreamVByte::Encode({}).empty());
        CHECK(StreamVByte::Decode(std::vector<UInt8>{}, 0, decoded));
        CHECK(decoded.empty());
        CHECK(!StreamVByte::Decode(std::vector<UInt8>{0x00}, 0, decoded));

        const std::vector<UInt32> maximal = {0xFFFFFFFFu};
        const std::vector<UInt8> maximalBytes = StreamVByte::Encode(maximal);
        CHECK(maximalBytes == std::vector<UInt8>({0x03, 0xFF, 0xFF, 0xFF, 0xFF}));
        CHECK(StreamVByte::Decode(maximalBytes, 1, decoded));
        CHECK(decoded == maximal);
    }

    CHECK_SECTION("本体339 / Stream VByte 随机往返与截断");
    {
        Lcg339 random;
        for (int round = 0; round < 50; ++round)
        {
            const SizeType count = static_cast<SizeType>(random.NextInt(100));
            std::vector<UInt32> values;
            values.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                const int bytes = 1 + random.NextInt(4);
                UInt32 value = random.Next();
                if (bytes < 4)
                {
                    value &= (1u << (8 * bytes)) - 1u;
                }
                values.push_back(value);
            }
            const std::vector<UInt8> encoded = StreamVByte::Encode(values);
            CHECK(encoded.size() == StreamVByte::EncodedSize(values));
            std::vector<UInt32> decoded;
            CHECK(StreamVByte::Decode(encoded, count, decoded));
            CHECK(decoded == values);

            if (!encoded.empty())
            {
                std::vector<UInt8> truncated(encoded.begin(), encoded.end() - 1);
                CHECK(!StreamVByte::Decode(truncated, count, decoded));
                CHECK(!StreamVByte::Decode(encoded, count + 1, decoded));
            }
        }

        // 不足 4 项的尾组：控制字节高位为 0，解码只取 count 项。
        const std::vector<UInt32> five = {1, 2, 3, 4, 5};
        const std::vector<UInt8> fiveBytes = StreamVByte::Encode(five);
        CHECK(fiveBytes.size() == 2 + 5);
        CHECK(fiveBytes[0] == 0x00);
        CHECK(fiveBytes[1] == 0x00);
        std::vector<UInt32> fiveOut;
        CHECK(StreamVByte::Decode(fiveBytes, five.size(), fiveOut));
        CHECK(fiveOut == five);
    }

    CHECK_SECTION("本体339 / 持久化向量基础与结构共享");
    {
        PersistentVector<int> empty;
        CHECK(empty.Size() == 0);
        CHECK(empty.Empty());
        int value = 0;
        CHECK(!empty.Get(0, value));
        CHECK(empty.ToVector().empty());

        PersistentVector<int> version50;
        PersistentVector<int> current;
        for (int index = 0; index < 100; ++index)
        {
            current = current.Push(index);
            if (index == 49)
            {
                version50 = current;
            }
        }
        CHECK(current.Size() == 100);
        CHECK(version50.Size() == 50);
        for (int index = 0; index < 50; ++index)
        {
            CHECK(version50.Get(static_cast<SizeType>(index), value));
            CHECK(value == index);
        }
        for (int index = 50; index < 100; ++index)
        {
            CHECK(current.Get(static_cast<SizeType>(index), value));
            CHECK(value == index);
        }
        CHECK(!version50.Get(50, value));

        const PersistentVector<int> modified = current.Set(0, -1).Set(99, -99);
        CHECK(modified.Size() == 100);
        CHECK(modified[0] == -1);
        CHECK(modified[99] == -99);
        CHECK(current[0] == 0);
        CHECK(current[99] == 99);
        CHECK(modified.Set(1000, 7).Size() == 100);

        const PersistentVector<int> popped = current.Pop();
        CHECK(popped.Size() == 99);
        CHECK(popped[98] == 98);
        CHECK(current.Size() == 100);
        PersistentVector<int> draining = popped;
        while (!draining.Empty())
        {
            draining = draining.Pop();
        }
        CHECK(draining.Size() == 0);
        CHECK(!draining.Get(0, value));
        CHECK(draining.Push(42)[0] == 42);

        PersistentVector<std::string> words;
        words = words.Push("alpha").Push("beta").Push("gamma");
        CHECK(words.Size() == 3);
        CHECK(words[0] == "alpha");
        CHECK(words[2] == "gamma");
        const auto changed = words.Set(1, "delta");
        CHECK(changed[1] == "delta");
        CHECK(words[1] == "beta");
    }

    CHECK_SECTION("本体339 / 持久化向量跨层与随机快照");
    {
        PersistentVector<int> vector;
        for (int index = 0; index < 4000; ++index)
        {
            vector = vector.Push(index);
        }
        CHECK(vector.Size() == 4000);
        bool ordered = true;
        for (SizeType index = 0; index < 4000; ++index)
        {
            if (vector[index] != static_cast<int>(index))
            {
                ordered = false;
            }
        }
        CHECK(ordered);

        Lcg339 random;
        PersistentVector<int> persistent;
        std::vector<int> model;
        std::vector<std::pair<PersistentVector<int>, std::vector<int>>> snapshots;
        for (int operation = 0; operation < 5000; ++operation)
        {
            const int action = random.NextInt(10);
            if (action < 6 || model.empty())
            {
                const int value = random.NextInt(1000);
                persistent = persistent.Push(value);
                model.push_back(value);
            }
            else if (action < 9)
            {
                const SizeType index = static_cast<SizeType>(
                    random.NextInt(static_cast<int>(model.size())));
                const int value = random.NextInt(1000);
                persistent = persistent.Set(index, value);
                model[index] = value;
            }
            else
            {
                persistent = persistent.Pop();
                model.pop_back();
            }
            if (operation % 250 == 0)
            {
                snapshots.emplace_back(persistent, model);
            }
        }
        CHECK(persistent.Size() == model.size());
        for (SizeType index = 0; index < model.size(); ++index)
        {
            CHECK(persistent[index] == model[index]);
        }
        for (const auto& snapshot : snapshots)
        {
            CHECK(snapshot.first.Size() == snapshot.second.size());
            for (SizeType index = 0; index < snapshot.second.size(); ++index)
            {
                CHECK(snapshot.first[index] == snapshot.second[index]);
            }
        }
    }

    CHECK_SECTION("本体339 / 树中心与合法性");
    {
        CHECK(TreeIsomorphism::IsTree(Path339(5)));
        CHECK(!TreeIsomorphism::IsTree({}));
        CHECK(!TreeIsomorphism::IsTree({{1}, {0}, {3}, {2}}));
        CHECK(!TreeIsomorphism::IsTree({{1, 2}, {0, 2}, {0, 1}}));
        CHECK(!TreeIsomorphism::IsTree({{0}}));
        CHECK(TreeIsomorphism::IsTree({{}}));

        const auto path5 = TreeIsomorphism::Centers(Path339(5));
        const std::vector<SizeType> center5 = {2};
        CHECK(path5 == center5);
        const auto path4 = TreeIsomorphism::Centers(Path339(4));
        const std::vector<SizeType> center4 = {1, 2};
        CHECK(path4 == center4);
        const auto star4 = TreeIsomorphism::Centers(Star339(4));
        const std::vector<SizeType> centerStar = {0};
        CHECK(star4 == centerStar);
        const auto single = TreeIsomorphism::Centers({{}});
        const std::vector<SizeType> centerSingle = {0};
        CHECK(single == centerSingle);
        CHECK(TreeIsomorphism::Centers({}).empty());

        const auto path3 = Path339(3);
        CHECK(TreeIsomorphism::RootedCanonical(path3, 1) == "(()())");
        CHECK(TreeIsomorphism::RootedCanonical(path3, 0) == "((()))");
        CHECK(TreeIsomorphism::Canonical(path3)
              == TreeIsomorphism::Canonical(Path339(3)));
    }

    CHECK_SECTION("本体339 / 树同构与置换暴力对拍");
    {
        CHECK(TreeIsomorphism::Isomorphic(Path339(5), Star339(5)) == false);
        const std::vector<SizeType> swap = {1, 0};
        CHECK(TreeIsomorphism::Isomorphic(Path339(2), Relabel339(Path339(2), swap)));
        CHECK(TreeIsomorphism::Canonical(Path339(4))
              != TreeIsomorphism::Canonical(Path339(5)));
        CHECK(!TreeIsomorphism::Canonical({{}}).empty());

        Lcg339 random;
        const SizeType count = 7;
        for (int round = 0; round < 12; ++round)
        {
            const auto first = RandomTree339(count, random);
            std::vector<SizeType> permutation(count);
            std::iota(permutation.begin(), permutation.end(), SizeType(0));
            const int swaps = 3 + random.NextInt(6);
            for (int step = 0; step < swaps; ++step)
            {
                const SizeType a = static_cast<SizeType>(
                    random.NextInt(static_cast<int>(count)));
                const SizeType b = static_cast<SizeType>(
                    random.NextInt(static_cast<int>(count)));
                std::swap(permutation[a], permutation[b]);
            }
            const auto second = Relabel339(first, permutation);
            CHECK(TreeIsomorphism::Isomorphic(first, second));
            CHECK(TreeIsomorphism::Isomorphic(second, first));
            CHECK(BruteIsomorphic339(first, second));

            const auto other = RandomTree339(count, random);
            const bool fast = TreeIsomorphism::Isomorphic(first, other);
            const bool slow = BruteIsomorphic339(first, other);
            CHECK(fast == slow);
        }
    }
}
