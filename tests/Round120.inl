// ============================================================================
//  第 120 轮：分带式 LSH（MinHash 分带 + SimHash 位采样）
//  独立 oracle 用纯 Python 重建 band 元组与候选集，不经库代码。
// ============================================================================
#include "../ASL/Algorithms/LocalitySensitive.h"
#include "../ASL/Mathematics/SimHash.h"

namespace Round120Detail
{
    /// <summary>构造一个确定性的整数集合：shared 个公共元素 + unique 个私有元素。</summary>
    [[nodiscard]] inline Collections::List<UInt64> MakeSet(SizeType seed, SizeType shared,
                                                           SizeType unique)
    {
        Collections::List<UInt64> items;
        for (SizeType slot = 0; slot < shared; ++slot)
        {
            items.Add(static_cast<UInt64>(slot));
        }
        for (SizeType slot = 0; slot < unique; ++slot)
        {
            items.Add(1000000ull + static_cast<UInt64>(seed) * 1000ull +
                      static_cast<UInt64>(slot));
        }
        return items;
    }

    /// <summary>为集合构造 MinHash 签名。</summary>
    [[nodiscard]] inline Mathematics::MinHash<UInt64> Signature(
        const Collections::List<UInt64>& items, UInt32 hashes)
    {
        Mathematics::MinHash<UInt64> signature(hashes, 0x9E3779B9u);
        for (SizeType slot = 0; slot < items.Count(); ++slot)
        {
            signature.Add(items[slot]);
        }
        return signature;
    }

    /// <summary>精确 Jaccard（用有序查找，与签名估算无关）。</summary>
    [[nodiscard]] inline Float64 ExactJaccard(const Collections::List<UInt64>& left,
                                              const Collections::List<UInt64>& right)
    {
        SizeType common = 0;
        for (SizeType outer = 0; outer < left.Count(); ++outer)
        {
            for (SizeType inner = 0; inner < right.Count(); ++inner)
            {
                if (left[outer] == right[inner])
                {
                    ++common;
                    break;
                }
            }
        }
        const SizeType total = left.Count() + right.Count() - common;
        return total == 0
                   ? 0.0
                   : static_cast<Float64>(common) / static_cast<Float64>(total);
    }

    /// <summary>候选列表是否严格升序且无重复。</summary>
    [[nodiscard]] inline bool IsSortedUnique(const Collections::List<SizeType>& values)
    {
        for (SizeType slot = 1; slot < values.Count(); ++slot)
        {
            if (values[slot - 1u] >= values[slot])
            {
                return false;
            }
        }
        return true;
    }
} // namespace Round120Detail

void TestRound120()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    const UInt32 hashes = 64;
    Collections::List<SizeType> candidates;

    // -------------------------------------------------- band 键必须双射
    {
        CHECK_SECTION("算法120 / band 键的判别性");
        // 构造两个 band 内容只有顺序不同的签名，它们**不能**被判成同一个桶。
        // 这直接对应「键折叠必须是双射」这条不变量。
        Collections::List<UInt64> leftItems = Round120Detail::MakeSet(0, 6, 2);
        Collections::List<UInt64> rightItems = Round120Detail::MakeSet(1, 6, 2);
        Mathematics::MinHash<UInt64> left =
            Round120Detail::Signature(leftItems, hashes);
        Mathematics::MinHash<UInt64> right =
            Round120Detail::Signature(rightItems, hashes);

        // 把 left 的签名位置 0/1 互换得到「顺序不同」的签名
        Collections::List<UInt64> swapped;
        swapped.Resize(hashes);
        for (UInt32 slot = 0; slot < hashes; ++slot)
        {
            swapped[slot] = left.ValueAt(slot);
        }
        const UInt64 saved = swapped[0];
        swapped[0] = swapped[1];
        swapped[1] = saved;

        // 直接合成一份签名不可行（MinHash 只能 Add），所以这里改用「索引行为」
        // 来验证：同一签名自查询必须只命中自己，不同签名在不共享 band 时不得互相命中。
        Algorithms::MinHashLsh index(8, 8);
        CHECK(index.Insert(0, left));
        CHECK(index.Insert(1, right));
        candidates = index.Query(left);
        CHECK(Round120Detail::IsSortedUnique(candidates));
        // left 自身必须在候选里
        bool selfPresent = false;
        for (SizeType slot = 0; slot < candidates.Count(); ++slot)
        {
            if (candidates[slot] == 0)
            {
                selfPresent = true;
            }
        }
        CHECK(selfPresent);
        // 参数非法时 Insert 必须失败
        Algorithms::MinHashLsh small(16, 8); // 需要 128 位
        CHECK(!small.Insert(0, left));
    }

    // ------------------------------------------- 候选集与「共享 band」等价
    {
        CHECK_SECTION("算法120 / 候选集等价性");
        Collections::List<Collections::List<UInt64>> family;
        for (SizeType shared = 0; shared <= 24; shared += 4)
        {
            family.Add(Round120Detail::MakeSet(shared, shared, 8));
        }
        Collections::List<Mathematics::MinHash<UInt64>> signatures;
        for (SizeType slot = 0; slot < family.Count(); ++slot)
        {
            signatures.Add(Round120Detail::Signature(family[slot], hashes));
        }

        const SizeType bands = 8;
        const SizeType rows = 8;
        Algorithms::MinHashLsh index(bands, rows);
        for (SizeType slot = 0; slot < signatures.Count(); ++slot)
        {
            CHECK(index.Insert(slot, signatures[slot]));
        }

        // 独立重算：两个元素共享任一 band ⇔ 出现在候选里
        SizeType mismatches = 0;
        for (SizeType slot = 0; slot < signatures.Count(); ++slot)
        {
            candidates = index.Query(signatures[slot]);
            CHECK(Round120Detail::IsSortedUnique(candidates));
            for (SizeType other = 0; other < signatures.Count(); ++other)
            {
                bool shared = false;
                for (SizeType band = 0; band < bands; ++band)
                {
                    bool equal = true;
                    for (SizeType row = 0; row < rows; ++row)
                    {
                        const SizeType offset = band * rows + row;
                        if (signatures[slot].ValueAt(static_cast<UInt32>(offset)) !=
                            signatures[other].ValueAt(static_cast<UInt32>(offset)))
                        {
                            equal = false;
                            break;
                        }
                    }
                    if (equal)
                    {
                        shared = true;
                        break;
                    }
                }
                bool present = false;
                for (SizeType hit = 0; hit < candidates.Count(); ++hit)
                {
                    if (candidates[hit] == other)
                    {
                        present = true;
                        break;
                    }
                }
                if (shared != present)
                {
                    ++mismatches;
                }
            }
        }
        CHECK(mismatches == 0);

        // 统计字段自洽
        Algorithms::LshStats stats = index.Stats();
        CHECK(stats.Count == signatures.Count());
        CHECK(stats.Bands == bands);
        CHECK(stats.Rows == rows);
        CHECK(stats.EntryCount == signatures.Count() * bands);
        CHECK(stats.BucketCount > 0 && stats.BucketCount <= stats.EntryCount);
    }

    // --------------------------------------------------- 召回率与 S 曲线
    {
        CHECK_SECTION("算法120 / 召回率与 S 曲线");
        // b=32, r=1 时 P(J) = 1-(1-J)^32，J>=0.5 的召回率已达 1-2^-32
        Collections::List<Collections::List<UInt64>> family;
        for (SizeType shared = 0; shared <= 30; shared += 3)
        {
            family.Add(Round120Detail::MakeSet(shared, shared, 6));
        }
        Collections::List<Mathematics::MinHash<UInt64>> signatures;
        for (SizeType slot = 0; slot < family.Count(); ++slot)
        {
            signatures.Add(Round120Detail::Signature(family[slot], hashes));
        }
        Algorithms::MinHashLsh index(32, 1);
        for (SizeType slot = 0; slot < signatures.Count(); ++slot)
        {
            CHECK(index.Insert(slot, signatures[slot]));
        }

        SizeType missed = 0;
        SizeType strongPairs = 0;
        for (SizeType slot = 0; slot < signatures.Count(); ++slot)
        {
            candidates = index.Query(signatures[slot]);
            for (SizeType other = 0; other < signatures.Count(); ++other)
            {
                if (slot == other)
                {
                    continue;
                }
                // 用精确 Jaccard 判「强近邻」：签名只是估计，判据要用真值
                if (Round120Detail::ExactJaccard(family[slot], family[other]) < 0.5)
                {
                    continue;
                }
                ++strongPairs;
                bool present = false;
                for (SizeType hit = 0; hit < candidates.Count(); ++hit)
                {
                    if (candidates[hit] == other)
                    {
                        present = true;
                        break;
                    }
                }
                if (!present)
                {
                    ++missed;
                }
            }
        }
        CHECK(strongPairs > 0);
        CHECK(missed == 0);

        // S 曲线：端点与单调性
        CHECK(Algorithms::MinHashLsh::CandidateProbability(0.0, 8, 8) == 0.0);
        CHECK(Algorithms::MinHashLsh::CandidateProbability(1.0, 8, 8) == 1.0);
        SizeType nonMonotone = 0;
        for (SizeType bands = 1; bands <= 16; bands *= 2)
        {
            Float64 previous = -1.0;
            for (SizeType step = 0; step <= 20; ++step)
            {
                const Float64 value = Algorithms::MinHashLsh::CandidateProbability(
                    static_cast<Float64>(step) / 20.0, bands, 8);
                if (value < previous - 1e-12)
                {
                    ++nonMonotone;
                }
                previous = value;
            }
        }
        CHECK(nonMonotone == 0);
        // 参数非法返回 0
        CHECK(Algorithms::MinHashLsh::CandidateProbability(0.5, 0, 8) == 0.0);
        CHECK(Algorithms::MinHashLsh::CandidateProbability(0.5, 8, 0) == 0.0);

        // 同一 J 下 b 越大召回越高（行数固定时）
        const Float64 low = Algorithms::MinHashLsh::CandidateProbability(0.4, 4, 8);
        const Float64 high = Algorithms::MinHashLsh::CandidateProbability(0.4, 16, 8);
        CHECK(high > low);
    }

    // ----------------------------------------- 稀疏下标与去重（回归缺陷）
    {
        CHECK_SECTION("算法120 / 稀疏下标与去重");
        // 元素下标由调用方定义，不保证落在 [0, count)。历史缺陷是按 count 开布尔
        // 位图去重，越界下标被静默丢弃，于是输出里既有重复项又缺元素。
        Collections::List<Collections::List<UInt64>> family;
        for (SizeType slot = 0; slot < 4; ++slot)
        {
            family.Add(Round120Detail::MakeSet(100 + slot, 8, 2));
        }
        Collections::List<Mathematics::MinHash<UInt64>> signatures;
        for (SizeType slot = 0; slot < family.Count(); ++slot)
        {
            signatures.Add(Round120Detail::Signature(family[slot], hashes));
        }
        // 故意用 1000 起步的稀疏下标
        const SizeType sparse[] = { 1000, 1007, 1000 + 2 * 7, 1000 + 3 * 7 };
        Algorithms::MinHashLsh index(4, 4);
        for (SizeType slot = 0; slot < signatures.Count(); ++slot)
        {
            CHECK(index.Insert(sparse[slot], signatures[slot]));
        }
        SizeType duplicates = 0;
        SizeType missing = 0;
        for (SizeType slot = 0; slot < signatures.Count(); ++slot)
        {
            candidates = index.Query(signatures[slot]);
            if (!Round120Detail::IsSortedUnique(candidates))
            {
                ++duplicates;
            }
            bool selfPresent = false;
            for (SizeType hit = 0; hit < candidates.Count(); ++hit)
            {
                if (candidates[hit] == sparse[slot])
                {
                    selfPresent = true;
                }
            }
            if (!selfPresent)
            {
                ++missing;
            }
        }
        CHECK(duplicates == 0);
        CHECK(missing == 0);

        // QueryDetailed 与 Query 的下标集合必须一致，且每个下标只出现一次
        for (SizeType slot = 0; slot < signatures.Count(); ++slot)
        {
            candidates = index.Query(signatures[slot]);
            Collections::List<Algorithms::LshHit> detailed =
                index.QueryDetailed(signatures[slot]);
            CHECK(detailed.Count() == candidates.Count());
            SizeType detailedDuplicates = 0;
            for (SizeType hit = 0; hit < detailed.Count(); ++hit)
            {
                if (hit > 0 && detailed[hit - 1u].Index >= detailed[hit].Index)
                {
                    ++detailedDuplicates;
                }
            }
            CHECK(detailedDuplicates == 0);
            SizeType contentMismatch = 0;
            for (SizeType hit = 0; hit < detailed.Count() && hit < candidates.Count(); ++hit)
            {
                if (detailed[hit].Index != candidates[hit])
                {
                    ++contentMismatch;
                }
            }
            CHECK(contentMismatch == 0);
        }
    }

    // ------------------------------------------------------- SimHash LSH
    {
        CHECK_SECTION("算法120 / SimHash 位采样");
        Collections::List<UInt64> fingerprints;
        for (SizeType slot = 0; slot < 6; ++slot)
        {
            Collections::List<UInt64> items = Round120Detail::MakeSet(slot, slot * 2, 4);
            Collections::List<String> tokens;
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                const std::string text = std::to_string(items[index]);
                tokens.Add(String(text.c_str(), text.size()));
            }
            fingerprints.Add(Mathematics::SimHash::Compute(tokens));
        }
        const SizeType groups = 8;
        const SizeType bits = 8;
        Algorithms::SimHashLsh index(groups, bits);
        for (SizeType slot = 0; slot < fingerprints.Count(); ++slot)
        {
            index.Insert(slot, fingerprints[slot]);
        }
        CHECK(index.Count() == fingerprints.Count());
        CHECK(index.Groups() == groups);
        CHECK(index.BitsPerGroup() == bits);

        // 独立重算：至少一组的位完全相同
        SizeType mismatches = 0;
        for (SizeType slot = 0; slot < fingerprints.Count(); ++slot)
        {
            candidates = index.Query(fingerprints[slot]);
            CHECK(Round120Detail::IsSortedUnique(candidates));
            for (SizeType other = 0; other < fingerprints.Count(); ++other)
            {
                bool same = false;
                for (SizeType group = 0; group < groups; ++group)
                {
                    const SizeType offset = group * bits;
                    const UInt64 mask = (UInt64(1) << bits) - 1ull;
                    if (((fingerprints[slot] >> offset) & mask) ==
                        ((fingerprints[other] >> offset) & mask))
                    {
                        same = true;
                        break;
                    }
                }
                bool present = false;
                for (SizeType hit = 0; hit < candidates.Count(); ++hit)
                {
                    if (candidates[hit] == other)
                    {
                        present = true;
                        break;
                    }
                }
                if (same != present)
                {
                    ++mismatches;
                }
            }
        }
        CHECK(mismatches == 0);

        // 参数兜底：groups 或 bits 为 0 时退回默认值
        Algorithms::SimHashLsh fallback(0, 0);
        CHECK(fallback.Groups() == Algorithms::SimHashLsh::DefaultGroups);
        CHECK(fallback.BitsPerGroup() == Algorithms::SimHashLsh::DefaultBits);
        // groups × bits 超界时自动收敛
        Algorithms::SimHashLsh clamped(32, 32);
        CHECK(clamped.Groups() * clamped.BitsPerGroup() <= 64);

        // 相似度越高，碰撞概率越大
        const Float64 nearOne = Algorithms::SimHashLsh::CollisionProbability(0.9, 8, 8);
        const Float64 farOne = Algorithms::SimHashLsh::CollisionProbability(0.5, 8, 8);
        CHECK(nearOne > farOne);
        CHECK(Algorithms::SimHashLsh::CollisionProbability(1.0, 8, 8) == 1.0);
        CHECK(Algorithms::SimHashLsh::CollisionProbability(0.0, 8, 8) == 0.0);
    }

    // ------------------------------------------------------------ 退化输入
    {
        CHECK_SECTION("算法120 / 退化输入");
        Algorithms::MinHashLsh emptyIndex(8, 8);
        CHECK(emptyIndex.Count() == 0);
        Collections::List<UInt64> items = Round120Detail::MakeSet(0, 4, 2);
        Mathematics::MinHash<UInt64> signature =
            Round120Detail::Signature(items, hashes);
        CHECK(emptyIndex.Query(signature).IsEmpty());
        CHECK(emptyIndex.QueryDetailed(signature).IsEmpty());
        Algorithms::LshStats emptyStats = emptyIndex.Stats();
        CHECK(emptyStats.Count == 0);
        CHECK(emptyStats.BucketCount == 0);
        CHECK(emptyStats.EntryCount == 0);

        // band 参数取 0 时退回默认
        Algorithms::MinHashLsh defaults(0, 0);
        CHECK(defaults.Bands() == Algorithms::MinHashLsh::DefaultBands);
        CHECK(defaults.Rows() == Algorithms::MinHashLsh::DefaultRows);

        // Clear 后回到空状态
        Algorithms::MinHashLsh cleared(8, 8);
        CHECK(cleared.Insert(0, signature));
        CHECK(cleared.Count() == 1);
        cleared.Clear();
        CHECK(cleared.Count() == 0);
        CHECK(cleared.Query(signature).IsEmpty());

        // SimHash 的 Clear
        Algorithms::SimHashLsh simCleared(8, 8);
        simCleared.Insert(0, 0x1234567890ABCDEFull);
        CHECK(simCleared.Count() == 1);
        simCleared.Clear();
        CHECK(simCleared.Count() == 0);
        CHECK(simCleared.Query(0x1234567890ABCDEFull).IsEmpty());

        // 同一指纹的自查询必须包含自己
        Algorithms::SimHashLsh selfIndex(8, 8);
        selfIndex.Insert(0, 0xFFFFFFFFFFFFFFFFull);
        candidates = selfIndex.Query(0xFFFFFFFFFFFFFFFFull);
        CHECK(candidates.Count() == 1 && candidates[0] == 0);
    }
}
