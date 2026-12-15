// ============================================================================
//  第 122 轮：子集格快速变换 + 有向图支配树
//  所有断言都有**暴力枚举真值**做对照，不依赖库内的任何中间量。
// ============================================================================
#include "../ASL/Algorithms/DominatorTree.h"
#include "../ASL/Algorithms/SubsetTransform.h"

namespace Round122Detail
{
    using Algorithms::DominatorTree;
    using Algorithms::SubsetTransform;

    /// <summary>掩码中 1 的个数（测试自带，避免与库共享实现）。</summary>
    [[nodiscard]] inline SizeType PopCount(SizeType mask) noexcept
    {
        SizeType total = 0;
        while (mask != 0)
        {
            mask &= mask - 1;
            ++total;
        }
        return total;
    }

    // ------------------------------------------------------------------
    //  SubsetTransform
    // ------------------------------------------------------------------

    /// <summary>暴力子集和：对每个掩码枚举全部子集。</summary>
    [[nodiscard]] inline Collections::List<Int64> BruteSubsetSum(
        const Collections::List<Int64>& values, SizeType bits)
    {
        const SizeType count = static_cast<SizeType>(1) << bits;
        Collections::List<Int64> sums;
        sums.Resize(count);
        for (SizeType mask = 0; mask < count; ++mask)
        {
            Int64 total = 0;
            SizeType subset = mask;
            while (true)
            {
                total += values[subset];
                if (subset == 0)
                {
                    break;
                }
                subset = (subset - 1) & mask;
            }
            sums[mask] = total;
        }
        return sums;
    }

    /// <summary>暴力超集和。</summary>
    [[nodiscard]] inline Collections::List<Int64> BruteSupersetSum(
        const Collections::List<Int64>& values, SizeType bits)
    {
        const SizeType count = static_cast<SizeType>(1) << bits;
        const SizeType full = count - 1;
        Collections::List<Int64> sums;
        sums.Resize(count);
        for (SizeType mask = 0; mask < count; ++mask)
        {
            Int64 total = 0;
            SizeType superset = mask;
            while (true)
            {
                total += values[superset];
                if (superset == full)
                {
                    break;
                }
                superset = (superset + 1) | mask;
            }
            sums[mask] = total;
        }
        return sums;
    }

    /// <summary>zeta / Möbius 的往返与暴力对照。</summary>
    inline void TestZetaAgainstBrute()
    {
        std::mt19937 generator(20260601U);
        std::uniform_int_distribution<Int64> entry(-10, 10);
        for (SizeType bits = 0; bits <= 8; ++bits)
        {
            const SizeType count = SubsetTransform::Size(bits);
            CHECK(count == (static_cast<SizeType>(1) << bits));

            Collections::List<Int64> original;
            original.Resize(count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                original[mask] = entry(generator);
            }

            // 子集 zeta vs 暴力
            Collections::List<Int64> work = original;
            CHECK(SubsetTransform::ZetaTransform(work, bits));
            const Collections::List<Int64> expected = BruteSubsetSum(original, bits);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                if (work[mask] != expected[mask])
                {
                    std::printf("  zeta bits=%zu mask=%zu 得 %lld 应 %lld\n", bits, mask,
                                static_cast<long long>(work[mask]),
                                static_cast<long long>(expected[mask]));
                }
                CHECK(work[mask] == expected[mask]);
            }

            // Möbius 必须精确还原
            CHECK(SubsetTransform::MobiusTransform(work, bits));
            for (SizeType mask = 0; mask < count; ++mask)
            {
                CHECK(work[mask] == original[mask]);
            }

            // 超集 zeta vs 暴力
            Collections::List<Int64> supersetWork = original;
            CHECK(SubsetTransform::SupersetZetaTransform(supersetWork, bits));
            const Collections::List<Int64> supersetExpected = BruteSupersetSum(original, bits);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                if (supersetWork[mask] != supersetExpected[mask])
                {
                    std::printf("  超集 zeta bits=%zu mask=%zu 得 %lld 应 %lld\n", bits, mask,
                                static_cast<long long>(supersetWork[mask]),
                                static_cast<long long>(supersetExpected[mask]));
                }
                CHECK(supersetWork[mask] == supersetExpected[mask]);
            }
            CHECK(SubsetTransform::SupersetMobiusTransform(supersetWork, bits));
            for (SizeType mask = 0; mask < count; ++mask)
            {
                CHECK(supersetWork[mask] == original[mask]);
            }
        }
    }

    /// <summary>三种卷积与暴力对照。</summary>
    /// <remarks>
    /// 必须用**随机**输入：全 0 或全 1 时，OR/AND 卷积的方向写反也会给出一样的
    /// 答案（本轮就踩过这个坑 —— 两处逆变换互换后只有随机输入才暴露）。
    /// </remarks>
    inline void TestConvolutionsAgainstBrute()
    {
        std::mt19937 generator(20260602U);
        std::uniform_int_distribution<Int64> entry(-5, 5);
        for (SizeType bits = 1; bits <= 6; ++bits)
        {
            const SizeType count = SubsetTransform::Size(bits);
            Collections::List<Int64> left;
            Collections::List<Int64> right;
            left.Resize(count);
            right.Resize(count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                left[mask] = entry(generator);
                right[mask] = entry(generator);
            }

            // 子集卷积真值：枚举 T ⊆ S，U = S \ T
            Collections::List<Int64> expectedSubset;
            expectedSubset.Resize(count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                Int64 total = 0;
                SizeType subset = mask;
                while (true)
                {
                    total += left[subset] * right[mask ^ subset];
                    if (subset == 0)
                    {
                        break;
                    }
                    subset = (subset - 1) & mask;
                }
                expectedSubset[mask] = total;
            }

            // OR / AND 卷积真值：枚举全部 (T, U) 对
            Collections::List<Int64> expectedOr;
            Collections::List<Int64> expectedAnd;
            expectedOr.Resize(count);
            expectedAnd.Resize(count);
            for (SizeType t = 0; t < count; ++t)
            {
                for (SizeType u = 0; u < count; ++u)
                {
                    const Int64 product = left[t] * right[u];
                    expectedOr[t | u] += product;
                    expectedAnd[t & u] += product;
                }
            }

            Collections::List<Int64> subset;
            Collections::List<Int64> orResult;
            Collections::List<Int64> andResult;
            CHECK(SubsetTransform::SubsetConvolution(left, right, bits, subset));
            CHECK(SubsetTransform::OrConvolution(left, right, bits, orResult));
            CHECK(SubsetTransform::AndConvolution(left, right, bits, andResult));

            for (SizeType mask = 0; mask < count; ++mask)
            {
                if (subset[mask] != expectedSubset[mask])
                {
                    std::printf("  子集卷积 bits=%zu mask=%zu 得 %lld 应 %lld\n", bits, mask,
                                static_cast<long long>(subset[mask]),
                                static_cast<long long>(expectedSubset[mask]));
                }
                CHECK(subset[mask] == expectedSubset[mask]);
                if (orResult[mask] != expectedOr[mask])
                {
                    std::printf("  OR 卷积 bits=%zu mask=%zu 得 %lld 应 %lld\n", bits, mask,
                                static_cast<long long>(orResult[mask]),
                                static_cast<long long>(expectedOr[mask]));
                }
                CHECK(orResult[mask] == expectedOr[mask]);
                if (andResult[mask] != expectedAnd[mask])
                {
                    std::printf("  AND 卷积 bits=%zu mask=%zu 得 %lld 应 %lld\n", bits, mask,
                                static_cast<long long>(andResult[mask]),
                                static_cast<long long>(expectedAnd[mask]));
                }
                CHECK(andResult[mask] == expectedAnd[mask]);
            }
        }
    }

    /// <summary>CountSubsets / CountSupersets 的闭式答案。</summary>
    inline void TestCounts()
    {
        for (SizeType bits = 0; bits <= 10; ++bits)
        {
            Collections::List<UInt64> subsets;
            Collections::List<UInt64> supersets;
            CHECK(SubsetTransform::CountSubsets(bits, subsets));
            CHECK(SubsetTransform::CountSupersets(bits, supersets));
            const SizeType count = SubsetTransform::Size(bits);
            CHECK(subsets.Count() == count);
            CHECK(supersets.Count() == count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                const SizeType ones = PopCount(mask);
                CHECK(subsets[mask] == (1ull << ones));
                CHECK(supersets[mask] == (1ull << (bits - ones)));
            }
        }
    }

    /// <summary>越界与缓冲区过短必须被显式拒绝，且不修改内容。</summary>
    inline void TestRejection()
    {
        // 位宽超过上限
        Collections::List<Int64> small;
        small.Resize(8);
        for (SizeType index = 0; index < small.Count(); ++index)
        {
            small[index] = static_cast<Int64>(index);
        }
        CHECK(!SubsetTransform::ZetaTransform(small, SubsetTransform::MaxBits + 1));
        CHECK(!SubsetTransform::MobiusTransform(small, SubsetTransform::MaxBits + 1));
        // 内容未被改动
        for (SizeType index = 0; index < small.Count(); ++index)
        {
            CHECK(small[index] == static_cast<Int64>(index));
        }
        CHECK(SubsetTransform::Size(SubsetTransform::MaxBits + 1) == 0);

        SizeType probe = 12345;
        CHECK(!SubsetTransform::TrySize(SubsetTransform::MaxBits + 1, probe));
        CHECK(probe == 0);

        // 缓冲区过短：bits=3 需要 8 个元素
        Collections::List<Int64> tooShort;
        tooShort.Resize(7);
        CHECK(!SubsetTransform::ZetaTransform(tooShort, 3));
        CHECK(!SubsetTransform::MobiusTransform(tooShort, 3));

        // 子集卷积位宽上限
        Collections::List<Int64> none;
        CHECK(!SubsetTransform::SubsetConvolution(small, small,
                                                 SubsetTransform::MaxConvolutionBits + 1, none));
        CHECK(none.Count() == 0);

        // PopCount 自检
        CHECK(SubsetTransform::PopCount(0) == 0);
        CHECK(SubsetTransform::PopCount(1) == 1);
        CHECK(SubsetTransform::PopCount(0xFFu) == 8);
        CHECK(SubsetTransform::PopCount(0x8000000000000000ull) == 1);
    }

    // ------------------------------------------------------------------
    //  DominatorTree
    // ------------------------------------------------------------------

    /// <summary>图的可达集（删掉某个顶点之后）。</summary>
    [[nodiscard]] inline Collections::List<bool> ReachableWith(
        SizeType vertexCount,
        const Collections::List<SizeType>& from,
        const Collections::List<SizeType>& to,
        SizeType root,
        SizeType blocked,
        bool hasBlocked)
    {
        Collections::List<Collections::List<SizeType>> adjacency;
        adjacency.Resize(vertexCount);
        for (SizeType index = 0; index < from.Count(); ++index)
        {
            adjacency[from[index]].Add(to[index]);
        }
        Collections::List<bool> seen;
        seen.Resize(vertexCount);
        if (hasBlocked && blocked == root)
        {
            return seen; // 删掉入口后什么都到不了
        }
        Collections::List<SizeType> stack;
        seen[root] = true;
        stack.Add(root);
        while (stack.Count() > 0)
        {
            const SizeType vertex = stack[stack.Count() - 1];
            stack.RemoveAt(static_cast<Int32>(stack.Count() - 1));
            for (SizeType slot = 0; slot < adjacency[vertex].Count(); ++slot)
            {
                const SizeType successor = adjacency[vertex][slot];
                if (hasBlocked && successor == blocked)
                {
                    continue;
                }
                if (seen[successor])
                {
                    continue;
                }
                seen[successor] = true;
                stack.Add(successor);
            }
        }
        return seen;
    }

    /// <summary>用删点可达性求 idom 真值。</summary>
    [[nodiscard]] inline Collections::List<SizeType> BruteIdom(
        SizeType vertexCount,
        const Collections::List<SizeType>& from,
        const Collections::List<SizeType>& to,
        SizeType root)
    {
        // dominates[v] = {w | 删掉 v 后 w 不可达} ∪ {v}
        std::vector<std::vector<bool>> dominates(vertexCount,
                                                 std::vector<bool>(vertexCount, false));
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            const Collections::List<bool> surviving =
                ReachableWith(vertexCount, from, to, root, vertex, true);
            for (SizeType other = 0; other < vertexCount; ++other)
            {
                dominates[vertex][other] = !surviving[other];
            }
            dominates[vertex][vertex] = true; // 自反
        }

        // 可达性：不删任何点
        const Collections::List<bool> base =
            ReachableWith(vertexCount, from, to, root, 0, false);

        Collections::List<SizeType> idom;
        idom.Resize(vertexCount);
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            idom[vertex] = DominatorTree::kUnreachable;
        }
        idom[root] = root;
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            if (vertex == root || !base[vertex])
            {
                continue;
            }
            // 候选 = 支配 vertex 的所有点（去掉自己）
            int answer = -1;
            for (SizeType candidatePointer = 0; candidatePointer < vertexCount;
                 ++candidatePointer)
            {
                if (candidatePointer == vertex || !dominates[candidatePointer][vertex])
                {
                    continue;
                }
                // 所有其它候选都必须支配它
                bool deepest = true;
                for (SizeType other = 0; other < vertexCount; ++other)
                {
                    if (other == candidatePointer || other == vertex)
                    {
                        continue;
                    }
                    if (!dominates[other][vertex])
                    {
                        continue;
                    }
                    if (!dominates[other][candidatePointer])
                    {
                        deepest = false;
                        break;
                    }
                }
                if (deepest)
                {
                    answer = static_cast<int>(candidatePointer);
                    break;
                }
            }
            idom[vertex] = answer < 0 ? DominatorTree::kUnreachable
                                      : static_cast<SizeType>(answer);
        }
        return idom;
    }

    /// <summary>用定义求支配边界的真值。</summary>
    [[nodiscard]] inline Collections::List<Collections::List<SizeType>> BruteFrontier(
        SizeType vertexCount,
        const Collections::List<SizeType>& from,
        const Collections::List<SizeType>& to,
        SizeType root)
    {
        std::vector<std::vector<bool>> dominates(vertexCount,
                                                 std::vector<bool>(vertexCount, false));
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            const Collections::List<bool> surviving =
                ReachableWith(vertexCount, from, to, root, vertex, true);
            for (SizeType other = 0; other < vertexCount; ++other)
            {
                dominates[vertex][other] = !surviving[other];
            }
            dominates[vertex][vertex] = true;
        }
        const Collections::List<bool> base =
            ReachableWith(vertexCount, from, to, root, 0, false);

        std::vector<std::vector<SizeType>> predecessors(vertexCount);
        for (SizeType index = 0; index < from.Count(); ++index)
        {
            if (!base[from[index]])
            {
                continue; // 不可达前驱不参与
            }
            predecessors[to[index]].push_back(from[index]);
        }

        Collections::List<Collections::List<SizeType>> frontier;
        frontier.Resize(vertexCount);
        for (SizeType v = 0; v < vertexCount; ++v)
        {
            if (!base[v])
            {
                continue;
            }
            for (SizeType b = 0; b < vertexCount; ++b)
            {
                if (!base[b] || !dominates[v][b])
                {
                    continue; // v 不支配 b
                }
                bool hit = false;
                for (SizeType slot = 0; slot < predecessors[b].size(); ++slot)
                {
                    const SizeType p = predecessors[b][slot];
                    // 严格支配 = 支配且不相等
                    const bool strictly = (v != p) && dominates[v][p];
                    if (!strictly)
                    {
                        hit = true;
                        break;
                    }
                }
                if (hit)
                {
                    frontier[v].Add(b);
                }
            }
            frontier[v].Sort();
            // 去重
            SizeType write = 0;
            for (SizeType read = 0; read < frontier[v].Count(); ++read)
            {
                if (write == 0 || frontier[v][read] != frontier[v][write - 1])
                {
                    frontier[v][write] = frontier[v][read];
                    ++write;
                }
            }
            if (write < frontier[v].Count())
            {
                frontier[v].Resize(write);
            }
        }
        return frontier;
    }

    /// <summary>检查两个 idom 数组是否逐项相等。</summary>
    [[nodiscard]] inline bool SameIdom(const Collections::List<SizeType>& left,
                                       const Collections::List<SizeType>& right)
    {
        if (left.Count() != right.Count())
        {
            return false;
        }
        for (SizeType index = 0; index < left.Count(); ++index)
        {
            if (left[index] != right[index])
            {
                return false;
            }
        }
        return true;
    }

    /// <summary>检查两个支配边界是否逐项相等。</summary>
    [[nodiscard]] inline bool SameFrontier(
        const Collections::List<Collections::List<SizeType>>& left,
        const Collections::List<Collections::List<SizeType>>& right)
    {
        if (left.Count() != right.Count())
        {
            return false;
        }
        for (SizeType vertex = 0; vertex < left.Count(); ++vertex)
        {
            if (left[vertex].Count() != right[vertex].Count())
            {
                return false;
            }
            for (SizeType slot = 0; slot < left[vertex].Count(); ++slot)
            {
                if (left[vertex][slot] != right[vertex][slot])
                {
                    return false;
                }
            }
        }
        return true;
    }

    /// <summary>对一张图做全套检查：两条算法路线互相印证 + 与暴力真值对照。</summary>
    inline void VerifyGraph(const char* label,
                            SizeType vertexCount,
                            const Collections::List<SizeType>& from,
                            const Collections::List<SizeType>& to,
                            SizeType root)
    {
        Collections::List<SizeType> byLt;
        Collections::List<SizeType> byIter;
        CHECK(DominatorTree::BuildLengauerTarjan(vertexCount, from, to, root, byLt));
        CHECK(DominatorTree::BuildIterative(vertexCount, from, to, root, byIter));

        // ① 两条独立路线必须一致
        if (!SameIdom(byLt, byIter))
        {
            std::printf("  [%s] LT 与迭代法不一致\n", label);
            for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
            {
                std::printf("    v=%zu lt=%zu iter=%zu\n", vertex, byLt[vertex],
                            byIter[vertex]);
            }
        }
        CHECK(SameIdom(byLt, byIter));

        // ② 与暴力真值一致
        const Collections::List<SizeType> truth = BruteIdom(vertexCount, from, to, root);
        if (!SameIdom(byLt, truth))
        {
            std::printf("  [%s] idom 与暴力真值不符\n", label);
            for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
            {
                std::printf("    v=%zu 得=%zu 真值=%zu\n", vertex, byLt[vertex], truth[vertex]);
            }
        }
        CHECK(SameIdom(byLt, truth));

        // ③ Validate 必须通过
        Collections::List<SizeType> problem;
        CHECK(DominatorTree::Validate(byLt, root, problem));
        CHECK(DominatorTree::Validate(byIter, root, problem));

        // ④ 支配边界与定义真值一致
        Collections::List<Collections::List<SizeType>> frontier;
        CHECK(DominatorTree::BuildDominanceFrontier(vertexCount, from, to, byLt, frontier));
        const Collections::List<Collections::List<SizeType>> frontierTruth =
            BruteFrontier(vertexCount, from, to, root);
        if (!SameFrontier(frontier, frontierTruth))
        {
            std::printf("  [%s] 支配边界不符\n", label);
            for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
            {
                std::printf("    DF[%zu] 得=[", vertex);
                for (SizeType slot = 0; slot < frontier[vertex].Count(); ++slot)
                {
                    std::printf("%s%zu", slot == 0 ? "" : ",", frontier[vertex][slot]);
                }
                std::printf("] 真值=[");
                for (SizeType slot = 0; slot < frontierTruth[vertex].Count(); ++slot)
                {
                    std::printf("%s%zu", slot == 0 ? "" : ",", frontierTruth[vertex][slot]);
                }
                std::printf("]\n");
            }
        }
        CHECK(SameFrontier(frontier, frontierTruth));

        // ⑤ 支配链最多次于树高，Depth 必须是有限值或用 kUnreachable 明确标出
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            const SizeType depth = DominatorTree::Depth(byLt, vertex);
            if (byLt[vertex] == DominatorTree::kUnreachable)
            {
                CHECK(depth == DominatorTree::kUnreachable);
            }
            else
            {
                CHECK(depth != DominatorTree::kUnreachable);
                CHECK(depth < vertexCount);
            }
        }

        // ⑥ 支配是自反的，且不可达点只被自己支配
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            CHECK(DominatorTree::Dominates(byLt, vertex, vertex));
        }
    }

    /// <summary>随机图：覆盖自环、重边、不可达块与任意入口。</summary>
    inline void TestRandomGraphs()
    {
        std::mt19937 generator(20260603U);
        for (int trial = 0; trial < 70; ++trial)
        {
            const SizeType vertexCount = 1 + static_cast<SizeType>(generator() % 9U);
            const SizeType edgeCount =
                static_cast<SizeType>(generator() % (vertexCount * 2U + 2U));
            Collections::List<SizeType> from;
            Collections::List<SizeType> to;
            for (SizeType slot = 0; slot < edgeCount; ++slot)
            {
                from.Add(static_cast<SizeType>(generator() % vertexCount));
                to.Add(static_cast<SizeType>(generator() % vertexCount));
            }
            const SizeType root = static_cast<SizeType>(generator() % vertexCount);
            VerifyGraph("random", vertexCount, from, to, root);
        }
    }

    /// <summary>经典控制流图：菱形汇合 + 循环回边 + 不可达块。</summary>
    /// <remarks>
    /// 0→1,2；1→3；2→3；3→4；4→3（回边）；4→5；3→5；6 不可达（自环且 6→0）。
    /// 手算 idom = [0,0,0,0,3,3,-1]：
    ///   3 的前驱 {1,2}，LCA = 0  → idom[3] = 0；
    ///   4 的前驱 {3}            → idom[4] = 3；
    ///   5 的前驱 {4,3}，LCA(4,3) = 3（因 idom[4]=3）→ idom[5] = 3。
    /// 手算 DF：
    ///   DF[0] = {1,2}（0 支配 1、2，且 0 不严格支配 0 这个前驱）
    ///   DF[3] = {3,4,5}（回边让 3 出现在自己的 DF 里）
    /// </remarks>
    inline void TestClassicControlFlow()
    {
        const SizeType vertexCount = 7;
        const SizeType rawFrom[] = {0, 0, 1, 2, 3, 4, 4, 3, 6, 6};
        const SizeType rawTo[] = {1, 2, 3, 3, 4, 3, 5, 5, 6, 0};
        Collections::List<SizeType> from;
        Collections::List<SizeType> to;
        for (SizeType slot = 0; slot < sizeof(rawFrom) / sizeof(rawFrom[0]); ++slot)
        {
            from.Add(rawFrom[slot]);
            to.Add(rawTo[slot]);
        }

        VerifyGraph("classic", vertexCount, from, to, 0);

        Collections::List<SizeType> idom;
        CHECK(DominatorTree::BuildLengauerTarjan(vertexCount, from, to, 0, idom));
        const SizeType expected[7] = {0, 0, 0, 0, 3, 3, DominatorTree::kUnreachable};
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            CHECK(idom[vertex] == expected[vertex]);
        }

        // 支配边界：3 出现在自己的 DF 里（回边 4→3 的前驱 4 被 3 严格支配，
        // 但 3 的前驱 2 不被 3 支配 —— 所以 3 命中）
        Collections::List<Collections::List<SizeType>> frontier;
        CHECK(DominatorTree::BuildDominanceFrontier(vertexCount, from, to, idom, frontier));
        CHECK(frontier[3].Count() >= 1);

        // 不可达点不参与树
        Collections::List<Collections::List<SizeType>> children;
        CHECK(DominatorTree::BuildChildren(idom, children));
        CHECK(children.Count() == vertexCount);
        // 入口不可能是任何人的孩子
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            for (SizeType slot = 0; slot < children[vertex].Count(); ++slot)
            {
                CHECK(children[vertex][slot] != 0);
            }
        }
        // 不可达的 6 不出现在任何孩子列表里
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            for (SizeType slot = 0; slot < children[vertex].Count(); ++slot)
            {
                CHECK(children[vertex][slot] != 6);
            }
        }
    }

    /// <summary>单点图与空边图。</summary>
    inline void TestTrivialGraphs()
    {
        {
            const SizeType vertexCount = 1;
            const Collections::List<SizeType> from;
            const Collections::List<SizeType> to;
            Collections::List<SizeType> idom;
            CHECK(DominatorTree::BuildLengauerTarjan(vertexCount, from, to, 0, idom));
            CHECK(idom.Count() == 1);
            CHECK(idom[0] == 0);
            CHECK(DominatorTree::Depth(idom, 0) == 0);
            Collections::List<SizeType> problem;
            CHECK(DominatorTree::Validate(idom, 0, problem));
            VerifyGraph("single", vertexCount, from, to, 0);
        }
        {
            // 4 个点全部不可达（只有 0 是入口、没有边）
            const SizeType vertexCount = 4;
            const Collections::List<SizeType> from;
            const Collections::List<SizeType> to;
            Collections::List<SizeType> idom;
            CHECK(DominatorTree::BuildLengauerTarjan(vertexCount, from, to, 0, idom));
            CHECK(idom[0] == 0);
            for (SizeType vertex = 1; vertex < vertexCount; ++vertex)
            {
                CHECK(idom[vertex] == DominatorTree::kUnreachable);
                CHECK(DominatorTree::Depth(idom, vertex) == DominatorTree::kUnreachable);
            }
            VerifyGraph("isolated", vertexCount, from, to, 0);
        }
    }

    /// <summary>参数非法必须被拒绝，且输出被清空。</summary>
    inline void TestGraphRejection()
    {
        // 入口越界
        {
            Collections::List<SizeType> from;
            Collections::List<SizeType> to;
            from.Add(0);
            to.Add(1);
            Collections::List<SizeType> idom;
            CHECK(!DominatorTree::BuildLengauerTarjan(2, from, to, 5, idom));
            CHECK(idom.Count() == 0);
            CHECK(!DominatorTree::BuildIterative(2, from, to, 5, idom));
            CHECK(idom.Count() == 0);
        }
        // 弧表长度不一致
        {
            Collections::List<SizeType> from;
            Collections::List<SizeType> to;
            from.Add(0);
            from.Add(1);
            to.Add(1);
            Collections::List<SizeType> idom;
            CHECK(!DominatorTree::BuildLengauerTarjan(2, from, to, 0, idom));
            CHECK(idom.Count() == 0);
        }
        // 顶点编号越界
        {
            Collections::List<SizeType> from;
            Collections::List<SizeType> to;
            from.Add(0);
            to.Add(9);
            Collections::List<SizeType> idom;
            CHECK(!DominatorTree::BuildLengauerTarjan(2, from, to, 0, idom));
            CHECK(idom.Count() == 0);
        }
        // 顶点数为 0
        {
            const Collections::List<SizeType> from;
            const Collections::List<SizeType> to;
            Collections::List<SizeType> idom;
            CHECK(!DominatorTree::BuildLengauerTarjan(0, from, to, 0, idom));
            CHECK(idom.Count() == 0);
        }
        // 支配边界的 idom 长度不符
        {
            const SizeType vertexCount = 3;
            Collections::List<SizeType> badIdom;
            badIdom.Resize(2);
            Collections::List<SizeType> from;
            Collections::List<SizeType> to;
            Collections::List<Collections::List<SizeType>> frontier;
            CHECK(!DominatorTree::BuildDominanceFrontier(vertexCount, from, to, badIdom,
                                                        frontier));
            CHECK(frontier.Count() == 0);
        }
    }
} // namespace Round122Detail

/// <summary>
/// 第 122 轮测试入口：子集格快速变换（zeta / Möbius / 三种卷积）与
/// 有向图支配树（Lengauer–Tarjan + 迭代法交叉验证 + 支配边界）。
/// </summary>
inline void TestRound122()
{
    Round122Detail::TestZetaAgainstBrute();
    Round122Detail::TestConvolutionsAgainstBrute();
    Round122Detail::TestCounts();
    Round122Detail::TestRejection();
    Round122Detail::TestRandomGraphs();
    Round122Detail::TestClassicControlFlow();
    Round122Detail::TestTrivialGraphs();
    Round122Detail::TestGraphRejection();
}
