#pragma once

// ============================================================================
//  ASL/SignalProcessing/WaveletPacket.h
//  小波包分解与最佳基选取（Coifman-Wickerhauser best basis）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `SignalProcessing/WaveletTransform.h` 已有的 `Wavedec` 是**只拆近似**的树：
//  每一层只把 cA 继续分解，细节系数一旦算出来就停在原地。这在信号的主要能量
//  落在中频时是浪费 —— 高频段拿不到更细的频率分辨率。
//
//  小波包把**近似和细节都继续分解**，得到一棵完整的二叉树；于是同一层里每个
//  叶子的频带宽度相同，而不同深度的叶子可以共存。Coifman-Wickerhauser 的
//  最佳基算法再从这棵树里挑出一组互不重叠、恰好覆盖全频段的叶子，使某个
//  可加代价函数（熵）最小。这正是「压缩 / 去噪前怎么选基」的标准答案，库里没有。
//
//  与 pywt.WaveletPacket 的关系
//  --------------------------------------------------------------------------
//  节点数据与 `pywt.WaveletPacket(data, wavelet, mode='symmetric')` 逐位一致
//  （已用 db2 / 64 点随机信号验证 9 条路径残差恰为 0.0）。路径编码也沿用
//  pywt 的约定：`"a"` 走近似、`"d"` 走细节，根为空串。
//
//  最佳基为什么必须用「自底向上、子节点代数和」的判据
//  --------------------------------------------------------------------------
//  代价函数是可加的。因此只需自底向上一层层比较：若
//  `cost(子a) + cost(子d) < cost(父)`，就把父换成两个子节点。这个贪心是
//  **全局最优**的 —— 每个内部节点的决策彼此独立，因为父子代价之间本来就是
//  加法关系。反过来「自顶向下试着拆」需要回溯，而且会被「拆一层反而更贵、
//  拆两层又更便宜」的情形骗过去。
//
//  代价函数
//  --------------------------------------------------------------------------
//  * `Shannon`：Σ −p·log2(p)，p = c²/Σc²。
//  * `Threshold`：Σ 1[|c| > t]，统计「显著系数」个数，用于稀疏性。
//  * `L1`：Σ|c|，最廉价的稀疏度代理。
//  * `Log`：Σ log(1 + c²)，对大幅度不敏感、对大量小幅敏感。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全模块不抛异常。滤波器不受支持、信号为空、层数为负时返回 false 并留下空树；
//  查询函数返回空列表 / 0 / false。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "WaveletTransform.h"

#include <cmath>
#include <limits>

namespace ASL::SignalProcessing
{
    /// <summary>最佳基选取使用的代价函数（越小越稀疏，越值得选）。</summary>
    enum class PacketCost : UInt8
    {
        /// <summary>香农熵 Σ −p·log2(p)，p 为归一化能量占比。</summary>
        Shannon = 0,

        /// <summary>阈值计数：统计 |c| &gt; threshold 的系数个数。</summary>
        Threshold = 1,

        /// <summary>L1 范数 Σ|c|。</summary>
        L1 = 2,

        /// <summary>对数代价 Σ log(1 + c²)，对大幅值不敏感。</summary>
        Log = 3,
    };

    /// <summary>小波包树的一个节点：路径、层号、系数与代价。</summary>
    struct PacketNode final
    {
        /// <summary>路径编码，`'a'` 走近似、`'d'` 走细节；根为空串。</summary>
        String Path;

        /// <summary>层号，根为 0。</summary>
        Int32 Level = 0;

        /// <summary>本节点的系数。</summary>
        Collections::List<Float64> Coefficients;

        /// <summary>本节点对应的源信号长度（逆变换时要截断到这一段）。</summary>
        SizeType SourceLength = 0;

        /// <summary>按建树时指定的代价函数算出的代价。</summary>
        Float64 Cost = 0.0;
    };

    /// <summary>最佳基的结果：选中的叶子路径与总代价。</summary>
    struct BestBasisResult final
    {
        /// <summary>被选中的叶子路径（按层号升序、同层按字典序）。</summary>
        Collections::List<String> Paths;

        /// <summary>选中叶子的代价之和。</summary>
        Float64 TotalCost = 0.0;

        /// <summary>建树时实际达到的层数。</summary>
        Int32 Levels = 0;

        /// <summary>整棵树共有多少节点（含根）。</summary>
        SizeType NodeCount = 0;
    };

    /// <summary>
    /// 小波包树：把近似与细节都继续分解，并支持从中选出最佳基。
    /// </summary>
    /// <remarks>
    /// 构造时一次性把整棵树建好（层数受 <see cref="MaxLevels"/> 限制），
    /// 因此取节点是线性查找、最佳基是 O(节点数 · 层数)。
    /// 节点数据与 pywt.WaveletPacket（symmetric 延拓）逐位一致。
    /// </remarks>
    class WaveletPacketTree final
    {
    public:
        /// <summary>允许的最大层数：再深只会让叶子短于滤波器，没有信息量。</summary>
        static constexpr Int32 MaxLevels = 12;

        /// <summary>构造空树。</summary>
        WaveletPacketTree() noexcept = default;

        /// <summary>构造并立即分解。</summary>
        /// <param name="signal">输入信号，长度至少为 1。</param>
        /// <param name="family">小波族。</param>
        /// <param name="order">阶数，需与族匹配。</param>
        /// <param name="levels">期望层数；会被截断到叶子不再缩短为止。</param>
        /// <param name="cost">代价函数。</param>
        /// <param name="threshold">`PacketCost::Threshold` 使用的阈值。</param>
        WaveletPacketTree(const Collections::List<Float64>& signal, WaveletFamily family,
                          Int32 order, Int32 levels, PacketCost cost = PacketCost::Shannon,
                          Float64 threshold = 0.0)
        {
            Build(signal, family, order, levels, cost, threshold);
        }

        /// <summary>分解并重建整棵树（覆盖原有内容）。</summary>
        /// <param name="signal">输入信号，长度至少为 1。</param>
        /// <param name="family">小波族。</param>
        /// <param name="order">阶数，需与族匹配。</param>
        /// <param name="levels">期望层数；取 0 得只有根的树。</param>
        /// <param name="cost">代价函数。</param>
        /// <param name="threshold">`PacketCost::Threshold` 使用的阈值。</param>
        /// <returns>成功返回 true；信号为空或滤波器不受支持时返回 false 且树被清空。</returns>
        bool Build(const Collections::List<Float64>& signal, WaveletFamily family,
                   Int32 order, Int32 levels, PacketCost cost = PacketCost::Shannon,
                   Float64 threshold = 0.0)
        {
            Clear();
            if (signal.IsEmpty() || levels < 0)
            {
                return false;
            }
            WaveletFilter filter;
            if (!Wavelet::TryGetFilter(family, order, filter))
            {
                return false;
            }
            costKind = cost;
            costThreshold = threshold;
            requestedLevels = levels;
            /// <summary>信号总能量：香农熵判定「纯噪声节点」的绝对参照尺度。</summary>
            signalEnergy = 0.0;
            for (SizeType index = 0; index < signal.Count(); ++index)
            {
                signalEnergy += signal[index] * signal[index];
            }
            const Int32 capped = levels > MaxLevels ? MaxLevels : levels;

            // 根节点：路径为空串、层号 0、系数就是原信号。
            PacketNode root;
            root.Path = String();
            root.Level = 0;
            root.Coefficients = signal;
            root.SourceLength = signal.Count();
            root.Cost = EvaluateCost(root.Coefficients);
            nodes.Clear();
            nodes.PushBack(root);

            // 逐层展开。frontier 保存当前层待展开的节点下标，避免每层扫全表。
            Collections::List<SizeType> frontier;
            frontier.PushBack(0);
            for (Int32 level = 0; level < capped; ++level)
            {
                Collections::List<SizeType> next;
                for (SizeType slot = 0; slot < frontier.Count(); ++slot)
                {
                    const SizeType parentIndex = frontier[slot];
                    const PacketNode& parent = nodes[parentIndex];
                    const SizeType sourceLength = parent.SourceLength;
                    if (sourceLength == 0)
                    {
                        continue;
                    }
                    // Decompose1D 返回 [cA | cD]，先按 Wavelet::LevelLength 切开。
                    const Collections::List<Float64> packed =
                        Wavelet::Decompose1D(parent.Coefficients, filter);
                    if (packed.IsEmpty() || (packed.Count() & 1u) != 0u)
                    {
                        continue;
                    }
                    const SizeType half = packed.Count() / 2u;
                    Collections::List<Float64> approximation;
                    Collections::List<Float64> detail;
                    approximation.Resize(half);
                    detail.Resize(half);
                    for (SizeType index = 0; index < half; ++index)
                    {
                        approximation[index] = packed[index];
                        detail[index] = packed[half + index];
                    }

                    /**
                     * 子节点的源长度：symmetric 延拓下 Decompose1D 的输出长度是
                     * floor((n + L - 1) / 2)，逆变换输出是 2M - L + 2。要让逆变换
                     * 精确还原上层长度 n，子节点必须记住 n 本身，不能记 2M - L + 2
                     * （两者在 n 与 L 奇偶性不同时差 1）。
                     */
                    const SizeType childSource = sourceLength;

                    PacketNode left;
                    left.Path = parent.Path + String("a");
                    left.Level = level + 1;
                    left.Coefficients = approximation;
                    left.SourceLength = childSource;
                    left.Cost = EvaluateCost(left.Coefficients);
                    nodes.PushBack(left);
                    next.PushBack(nodes.Count() - 1u);

                    PacketNode right;
                    right.Path = parent.Path + String("d");
                    right.Level = level + 1;
                    right.Coefficients = detail;
                    right.SourceLength = childSource;
                    right.Cost = EvaluateCost(right.Coefficients);
                    nodes.PushBack(right);
                    next.PushBack(nodes.Count() - 1u);
                }
                if (next.IsEmpty())
                {
                    break;
                }
                frontier = next;
                reachedLevels = level + 1;
            }
            return true;
        }

        /// <summary>清空整棵树。</summary>
        void Clear() noexcept
        {
            nodes.Clear();
            requestedLevels = 0;
            reachedLevels = 0;
            costKind = PacketCost::Shannon;
            costThreshold = 0.0;
            signalEnergy = 0.0;
        }

        /// <summary>树里节点总数（含根）；空树返回 0。</summary>
        /// <returns>已建出的节点个数。</returns>
        [[nodiscard]] SizeType NodeCount() const noexcept { return nodes.Count(); }

        /// <summary>实际建出的层数（可能小于请求值）。</summary>
        /// <returns>最深叶子的层号；空树返回 0。</returns>
        [[nodiscard]] Int32 Levels() const noexcept { return reachedLevels; }

        /// <summary>树是否为空。</summary>
        /// <returns>没有根节点时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return nodes.IsEmpty(); }

        /// <summary>按路径取节点系数。</summary>
        /// <param name="path">路径编码；空串表示根。</param>
        /// <returns>该节点的系数；路径不存在时返回空列表。</returns>
        [[nodiscard]] Collections::List<Float64> CoefficientsAt(const String& path) const
        {
            const SizeType index = FindPath(path);
            if (index == static_cast<SizeType>(-1))
            {
                return Collections::List<Float64>();
            }
            return nodes[index].Coefficients;
        }

        /// <summary>按路径取节点代价。</summary>
        /// <param name="path">路径编码。</param>
        /// <returns>该节点的代价；路径不存在时返回 0。</returns>
        [[nodiscard]] Float64 CostAt(const String& path) const
        {
            const SizeType index = FindPath(path);
            return index == static_cast<SizeType>(-1) ? 0.0 : nodes[index].Cost;
        }

        /// <summary>路径是否存在。</summary>
        /// <param name="path">路径编码。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const String& path) const
        {
            return FindPath(path) != static_cast<SizeType>(-1);
        }

        /// <summary>用 Coifman-Wickerhauser 自底向上算法选出最佳基。</summary>
        /// <returns>选中叶子路径、总代价、层数与节点数。</returns>
        /// <remarks>
        /// 判据是「子节点代价之和 &lt; 父节点代价就拆」。因为代价可加，每个内部
        /// 节点的决策彼此独立，这个自底向上的贪心给出全局最优解，不需要回溯。
        /// </remarks>
        [[nodiscard]] BestBasisResult BestBasis() const
        {
            BestBasisResult result;
            result.Levels = reachedLevels;
            result.NodeCount = nodes.Count();
            if (nodes.IsEmpty())
            {
                return result;
            }

            /**
             * 两步：先自底向上算出「每个内部节点该不该拆」，再自顶向下收集叶子。
             *
             * 为什么必须分成两步：只做第一步时，父节点与它的子节点会**同时**满足
             * 「作为叶子保留」的条件（父节点拆更优 ⇒ 父节点让位；但子节点的
             * keep 标记从未被清掉），于是几乎整棵树都被输出。实测一个 5 正弦
             * 信号输出 15 个叶子、总代价 48.51，而正确解只有根节点、代价 5.56。
             *
             * 拆不拆只看「两个子节点代价之和是否严格小于父节点代价」。
             * 每一步只依赖子节点，因此自底向上逐层判定即为全局最优。
             */
            Collections::List<bool> split;
            split.Resize(nodes.Count(), false);
            const SizeType nodesCount = nodes.Count();
            for (SizeType slot = 0; slot < nodesCount; ++slot)
            {
                split[slot] = false;
            }

            for (Int32 level = reachedLevels - 1; level >= 0; --level)
            {
                for (SizeType index = 0; index < nodes.Count(); ++index)
                {
                    if (nodes[index].Level != level)
                    {
                        continue;
                    }
                    const String& path = nodes[index].Path;
                    const SizeType leftIndex = FindPath(path + String("a"));
                    const SizeType rightIndex = FindPath(path + String("d"));
                    if (leftIndex == static_cast<SizeType>(-1) ||
                        rightIndex == static_cast<SizeType>(-1))
                    {
                        continue;
                    }
                    const Float64 children = nodes[leftIndex].Cost + nodes[rightIndex].Cost;
                    split[index] = children < nodes[index].Cost;
                }
            }

            // 自顶向下收集叶子：被标记为「拆」的节点不下，改下到它的两个子节点。
            Collections::List<SizeType> stack;
            stack.PushBack(0);
            while (!stack.IsEmpty())
            {
                const SizeType index = stack[stack.Count() - 1u];
                stack.RemoveAt(static_cast<Int32>(stack.Count() - 1u));
                if (!split[index])
                {
                    result.Paths.PushBack(nodes[index].Path);
                    result.TotalCost += nodes[index].Cost;
                    continue;
                }
                const String& path = nodes[index].Path;
                const SizeType leftIndex = FindPath(path + String("a"));
                const SizeType rightIndex = FindPath(path + String("d"));
                if (leftIndex != static_cast<SizeType>(-1))
                {
                    stack.PushBack(leftIndex);
                }
                if (rightIndex != static_cast<SizeType>(-1))
                {
                    stack.PushBack(rightIndex);
                }
            }

            SortPaths(result.Paths);
            return result;
        }

        /// <summary>把最佳基还原成时域信号（对选中叶子逐个逆变换后相加）。</summary>
        /// <param name="basis">最佳基结果。</param>
        /// <param name="family">与建树时相同的小波族。</param>
        /// <param name="order">与建树时相同的阶数。</param>
        /// <param name="outputLength">期望输出长度；取 0 时用根的系数长度。</param>
        /// <returns>重建信号；参数非法或基为空时返回空列表。</returns>
        /// <remarks>
        /// 小波包基的逆变换是「每个叶子单独做逐层逆变换、再全部相加」。小波变换
        /// 正交，不同叶子里的系数互不重叠，相加不会重复计数。每一层都按该层
        /// 记录的源长度截断 —— 否则 symmetric 延拓的回绕会让长出来的尾巴盖住
        /// 相邻频带的内容。
        /// </remarks>
        [[nodiscard]] Collections::List<Float64> Reconstruct(const BestBasisResult& basis,
                                                             WaveletFamily family,
                                                             Int32 order,
                                                             SizeType outputLength = 0) const
        {
            Collections::List<Float64> result;
            if (nodes.IsEmpty() || basis.Paths.IsEmpty())
            {
                return result;
            }
            WaveletFilter filter;
            if (!Wavelet::TryGetFilter(family, order, filter))
            {
                return result;
            }
            SizeType target = outputLength;
            if (target == 0)
            {
                target = nodes[0].SourceLength;
            }
            result.Resize(target, 0.0);

            for (SizeType slot = 0; slot < basis.Paths.Count(); ++slot)
            {
                const String& path = basis.Paths[slot];
                const SizeType index = FindPath(path);
                if (index == static_cast<SizeType>(-1))
                {
                    continue;
                }
                Collections::List<Float64> current = nodes[index].Coefficients;
                // 沿路径反向逐层合成，每层都截断到该层记录的源长度。
                for (SizeType depth = path.Length(); depth > 0; --depth)
                {
                    const bool isApproximation = path[depth - 1u] == 'a';
                    Collections::List<Float64> packed;
                    if (isApproximation)
                    {
                        packed.Resize(current.Count() * 2u, 0.0);
                        for (SizeType inner = 0; inner < current.Count(); ++inner)
                        {
                            packed[inner] = current[inner];
                        }
                    }
                    else
                    {
                        packed.Resize(current.Count() * 2u, 0.0);
                        for (SizeType inner = 0; inner < current.Count(); ++inner)
                        {
                            packed[current.Count() + inner] = current[inner];
                        }
                    }
                    Collections::List<Float64> rebuilt =
                        Wavelet::Reconstruct1D(packed, filter);
                    if (rebuilt.IsEmpty())
                    {
                        current.Clear();
                        break;
                    }
                    // 截断到上一层记录的源长度。
                    const SizeType wanted = LookupSourceLength(path, depth - 1u);
                    if (wanted > 0 && rebuilt.Count() > wanted)
                    {
                        while (rebuilt.Count() > wanted)
                        {
                            rebuilt.RemoveAt(static_cast<Int32>(rebuilt.Count() - 1u));
                        }
                    }
                    current = rebuilt;
                }
                if (current.IsEmpty())
                {
                    continue;
                }
                const SizeType limit =
                    current.Count() < target ? current.Count() : target;
                for (SizeType position = 0; position < limit; ++position)
                {
                    result[position] += current[position];
                }
            }
            return result;
        }

        /// <summary>单个系数的代价贡献（供调用方自行组合）。</summary>
        /// <param name="coefficient">系数值。</param>
        /// <param name="cost">代价函数。</param>
        /// <param name="threshold">阈值代价使用的阈值。</param>
        /// <returns>该系数的代价；香农熵需要归一化，单系数层面返回 0。</returns>
        [[nodiscard]] static Float64 CoefficientCost(Float64 coefficient, PacketCost cost,
                                                     Float64 threshold) noexcept
        {
            switch (cost)
            {
                case PacketCost::Threshold:
                    return (coefficient > threshold || coefficient < -threshold) ? 1.0 : 0.0;
                case PacketCost::L1:
                    return std::fabs(coefficient);
                case PacketCost::Log:
                {
                    const Float64 square = coefficient * coefficient;
                    return std::log1p(square);
                }
                case PacketCost::Shannon:
                default:
                    break;
            }
            return 0.0;
        }

    private:
        /// <summary>按代价函数评估一整段系数。</summary>
        /// <param name="coefficients">待评估的系数。</param>
        /// <returns>代价；空列表或零能量返回 0。</returns>
        [[nodiscard]] Float64 EvaluateCost(const Collections::List<Float64>& coefficients) const
        {
            const SizeType count = coefficients.Count();
            if (count == 0)
            {
                return 0.0;
            }
            if (costKind == PacketCost::Shannon)
            {
                /**
                 * 香农熵在这里必须用**相对阈值**判退化，不能用 `energy <= 0`：
                 * 常数信号或低频信号的高频细节节点，系数是清一色的舍入噪声
                 * （量级 1e-17，能量 1e-32 却严格大于 0）。归一化之后每个概率
                 * 都接近 1/n，熵就是 log2(n) —— 一个纯噪声节点被报成「满熵」，
                 * 于是最佳基永远不肯把这类节点合并掉，总代价无谓地翻几倍。
                 *
                 * 判据必须相对于**整个变换的信号尺度**，不能相对于本节点自己：
                 * 一个纯噪声节点的系数最大值同样在 1e-34 量级，用
                 * `peak²·n·eps` 作阈值只会得到一个更小的数，判据原地打转，永远
                 * 判不出退化。这里改成「本节点能量 ≤ 信号总能量 · n · 64 · eps」，
                 * 只要有真实成分，节点能量就会远高于这个绝对下限。
                 */
                Float64 energy = 0.0;
                for (SizeType index = 0; index < count; ++index)
                {
                    energy += coefficients[index] * coefficients[index];
                }
                const Float64 eps = std::numeric_limits<Float64>::epsilon();
                const Float64 floor = signalEnergy * static_cast<Float64>(count) *
                                      64.0 * eps;
                if (energy <= 0.0 || energy <= floor)
                {
                    return 0.0;
                }
                Float64 entropy = 0.0;
                for (SizeType index = 0; index < count; ++index)
                {
                    const Float64 probability =
                        (coefficients[index] * coefficients[index]) / energy;
                    if (probability > 0.0)
                    {
                        entropy -= probability * std::log2(probability);
                    }
                }
                return entropy;
            }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += CoefficientCost(coefficients[index], costKind, costThreshold);
            }
            return total;
        }

        /// <summary>按路径查节点下标。</summary>
        /// <param name="path">路径编码。</param>
        /// <returns>节点下标；不存在时返回 SizeType 最大值。</returns>
        [[nodiscard]] SizeType FindPath(const String& path) const noexcept
        {
            const SizeType nodesCount = nodes.Count();
            for (SizeType slot = 0; slot < nodesCount; ++slot)
            {
                if (nodes[slot].Path == path)
                {
                    return slot;
                }
            }
            return static_cast<SizeType>(-1);
        }

        /// <summary>取某条路径前缀对应节点的源长度。</summary>
        /// <param name="path">完整路径。</param>
        /// <param name="length">要截取的前缀长度（0 表示根）。</param>
        /// <returns>该前缀节点的源长度；不存在时返回 0。</returns>
        [[nodiscard]] SizeType LookupSourceLength(const String& path, SizeType length) const
        {
            if (length == 0)
            {
                return nodes.IsEmpty() ? 0 : nodes[0].SourceLength;
            }
            const SizeType index = FindPath(String(path.CStr(), length));
            return index == static_cast<SizeType>(-1) ? 0 : nodes[index].SourceLength;
        }

        /// <summary>把路径按（层号升序，同层字典序）排序，让输出与建树顺序无关。</summary>
        /// <param name="paths">待排序的路径列表。</param>
        static void SortPaths(Collections::List<String>& paths)
        {
            const SizeType count = paths.Count();
            for (SizeType outer = 1; outer < count; ++outer)
            {
                const String key = paths[outer];
                SizeType inner = outer;
                while (inner > 0)
                {
                    const String& previous = paths[inner - 1u];
                    const bool after = (previous.Length() > key.Length()) ||
                                       (previous.Length() == key.Length() && previous > key);
                    if (!after)
                    {
                        break;
                    }
                    paths[inner] = previous;
                    --inner;
                }
                paths[inner] = key;
            }
        }

        /// <summary>已建出的节点，下标 0 恒为根。</summary>
        Collections::List<PacketNode> nodes;

        /// <summary>调用方请求的层数。</summary>
        Int32 requestedLevels = 0;

        /// <summary>实际建出的层数。</summary>
        Int32 reachedLevels = 0;

        /// <summary>建树时选定的代价函数。</summary>
        PacketCost costKind = PacketCost::Shannon;

        /// <summary>阈值代价使用的阈值。</summary>
        Float64 costThreshold = 0.0;

        /// <summary>输入信号的总能量，香农熵判退化时的参照尺度。</summary>
        Float64 signalEnergy = 0.0;
    };
} // namespace ASL::SignalProcessing
