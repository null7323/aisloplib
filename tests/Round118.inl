// ============================================================================
//  第 118 轮：小波包分解与最佳基（Coifman-Wickerhauser）
//  独立 oracle 见 detect 侧的工具：用 pywt.dwt/idwt 逐层复算，不经库代码。
// ============================================================================
#include "../ASL/SignalProcessing/WaveletPacket.h"

namespace Round118Detail
{
    /// <summary>确定性信号：单频正弦，能量集中在少数频带。</summary>
    [[nodiscard]] inline Collections::List<Float64> Sine(SizeType count, Float64 cycles)
    {
        Collections::List<Float64> signal;
        signal.Resize(count);
        for (SizeType index = 0; index < count; ++index)
        {
            const Float64 angle = 6.28318530717958647692 * cycles *
                                  static_cast<Float64>(index) /
                                  static_cast<Float64>(count);
            signal[index] = std::sin(angle);
        }
        return signal;
    }

    /// <summary>把系数与原始信号逐点比较，返回最大绝对差。</summary>
    [[nodiscard]] inline Float64 MaxAbsDiff(const Collections::List<Float64>& left,
                                            const Collections::List<Float64>& right)
    {
        const SizeType count = left.Count() < right.Count() ? left.Count() : right.Count();
        Float64 worst = 0.0;
        for (SizeType index = 0; index < count; ++index)
        {
            const Float64 delta = left[index] - right[index];
            const Float64 magnitude = delta < 0.0 ? -delta : delta;
            if (magnitude > worst)
            {
                worst = magnitude;
            }
        }
        return worst;
    }

    /// <summary>校验一组叶子是否构成互不重叠、恰好覆盖全频段的基。</summary>
    [[nodiscard]] inline bool IsValidBasis(const Collections::List<String>& paths)
    {
        if (paths.IsEmpty())
        {
            return false;
        }
        // 任一叶子不能是另一叶子的前缀（否则频带重叠）
        for (SizeType outer = 0; outer < paths.Count(); ++outer)
        {
            for (SizeType inner = 0; inner < paths.Count(); ++inner)
            {
                if (outer == inner)
                {
                    continue;
                }
                // 空路径（根）是任何路径的前缀，必须单独排除：根与任何叶子
                // 同时入选才是真正的重叠。长度相等时也不是前缀关系。
                const SizeType shorter =
                    paths[outer].Length() < paths[inner].Length() ? paths[outer].Length()
                                                                  : paths[inner].Length();
                if (shorter == paths[outer].Length() && shorter == paths[inner].Length())
                {
                    continue;
                }
                // 空路径（根）与任何叶子的比较：shorter == 0 时下面的循环一次都不
                // 执行，prefix 会保持 true 而被误判成重叠。空路径只有在另一条也
                // 为空时才算重叠，那种情形上一步已经跳过了。
                if (shorter == 0)
                {
                    continue;
                }
                bool prefix = true;
                for (SizeType slot = 0; slot < shorter; ++slot)
                {
                    if (paths[outer][slot] != paths[inner][slot])
                    {
                        prefix = false;
                        break;
                    }
                }
                if (prefix)
                {
                    return false;
                }
            }
        }
        // 覆盖数：每个叶子按 2^(最深层-层号) 计数，总和应等于 2^最深层
        SizeType deepest = 0;
        for (SizeType outer = 0; outer < paths.Count(); ++outer)
        {
            if (paths[outer].Length() > deepest)
            {
                deepest = paths[outer].Length();
            }
        }
        SizeType covered = 0;
        for (SizeType outer = 0; outer < paths.Count(); ++outer)
        {
            covered += static_cast<SizeType>(1) << (deepest - paths[outer].Length());
        }
        return covered == (static_cast<SizeType>(1) << deepest);
    }
} // namespace Round118Detail

void TestRound118()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // ------------------------------------------------------- 树结构与节点
    {
        CHECK_SECTION("信号处理118 / 小波包树结构");
        Collections::List<Float64> signal = Round118Detail::Sine(64, 5.0);
        SignalProcessing::WaveletPacketTree tree(
            signal, SignalProcessing::WaveletFamily::Daubechies, 2, 3);
        CHECK(!tree.IsEmpty());
        CHECK(tree.Levels() == 3);
        // 满二叉树的节点数 2^(levels+1) - 1 = 15
        CHECK(tree.NodeCount() == 15);

        // 根节点系数就是原信号
        Collections::List<Float64> root = tree.CoefficientsAt(String());
        CHECK(root.Count() == signal.Count());
        CHECK(Round118Detail::MaxAbsDiff(root, signal) == 0.0);

        // 两条 1 层路径都在
        CHECK(tree.Contains(String("a")));
        CHECK(tree.Contains(String("d")));
        CHECK(tree.Contains(String("aaa")));
        CHECK(!tree.Contains(String("aaaa")));
        CHECK(!tree.Contains(String("x")));

        // 子节点系数长度应为 floor((n + L - 1) / 2)，db2 的 L = 4
        Collections::List<Float64> approximation = tree.CoefficientsAt(String("a"));
        CHECK(approximation.Count() == 33);

        // 不存在的路径返回空
        CHECK(tree.CoefficientsAt(String("zzz")).IsEmpty());
        CHECK(tree.CostAt(String("zzz")) == 0.0);
    }

    // ------------------------------------------------------- 最佳基合法性
    {
        CHECK_SECTION("信号处理118 / 最佳基覆盖性");
        const SizeType lengths[] = { 32, 48, 64, 100 };
        SizeType invalid = 0;
        SizeType nonFinite = 0;
        for (SizeType outer = 0; outer < 4; ++outer)
        {
            Collections::List<Float64> signal =
                Round118Detail::Sine(lengths[outer], 3.0 + static_cast<Float64>(outer));
            SignalProcessing::WaveletPacketTree tree(
                signal, SignalProcessing::WaveletFamily::Daubechies, 2, 3);
            SignalProcessing::BestBasisResult basis = tree.BestBasis();
            if (!Round118Detail::IsValidBasis(basis.Paths))
            {
                ++invalid;
            }
            if (!(basis.TotalCost >= 0.0))
            {
                ++nonFinite;
            }
        }
        CHECK(invalid == 0);
        CHECK(nonFinite == 0);
    }

    // --------------------------------------------- 最佳基不劣于任一固定层
    {
        CHECK_SECTION("信号处理118 / 最佳基优于固定层");
        Collections::List<Float64> signal = Round118Detail::Sine(64, 5.0);
        SignalProcessing::WaveletPacketTree tree(
            signal, SignalProcessing::WaveletFamily::Daubechies, 2, 3);
        SignalProcessing::BestBasisResult basis = tree.BestBasis();

        // 固定在第 3 层的代价（全部最深叶子）
        Float64 deepestCost = 0.0;
        const char* letters = "ad";
        for (SizeType outer = 0; outer < 8; ++outer)
        {
            String path;
            for (Int32 slot = 2; slot >= 0; --slot)
            {
                path += letters[(outer >> slot) & 1u];
            }
            deepestCost += tree.CostAt(path);
        }
        /**
         * 最佳基是「在该代价下最小」的那组叶子，所以它必须同时不劣于
         * 「整棵树只取最深层全部叶子」和「只取根」这两个极端选择。
         * 注意方向：最佳基的代价应当**小于等于**两者。
         */
        CHECK(basis.TotalCost <= deepestCost + 1e-12);
        CHECK(basis.TotalCost <= tree.CostAt(String()) + 1e-12);
        // 这一组数据的实际形态是「根比 a+d 更便宜」，因此只选根：
        // 这里把那个事实写成显式断言，避免以后把判据改坏还看不出来。
        CHECK(deepestCost > tree.CostAt(String()));
    }

    // ------------------------------------------------- 常数信号的退化处理
    {
        CHECK_SECTION("信号处理118 / 常数信号退化");
        Collections::List<Float64> signal;
        signal.Resize(32, 1.0);
        SignalProcessing::WaveletPacketTree tree(
            signal, SignalProcessing::WaveletFamily::Daubechies, 2, 3);
        CHECK(tree.NodeCount() == 15);

        // 常数信号的细节节点系数全是舍入噪声，代价必须被判定为 0
        SizeType noisyNonZero = 0;
        Collections::List<Float64> detail = tree.CoefficientsAt(String("d"));
        CHECK(!detail.IsEmpty());
        if (tree.CostAt(String("d")) != 0.0)
        {
            ++noisyNonZero;
        }
        // 深层的纯噪声节点同样应为 0 代价
        if (tree.CostAt(String("ddd")) != 0.0)
        {
            ++noisyNonZero;
        }
        CHECK(noisyNonZero == 0);

        SignalProcessing::BestBasisResult basis = tree.BestBasis();
        CHECK(Round118Detail::IsValidBasis(basis.Paths));
        // 常数信号里细节侧的代价都是 0，拆开后总代价不会高于根，因此根会被拆掉
        CHECK(basis.TotalCost <= tree.CostAt(String()) + 1e-12);
        CHECK(basis.Paths.Count() >= 1);
    }

    // -------------------------------------------------------- 重建一致性
    {
        CHECK_SECTION("信号处理118 / 重建");
        const SizeType lengths[] = { 32, 64 };
        SizeType lengthMismatches = 0;
        SizeType bigErrors = 0;
        for (SizeType outer = 0; outer < 2; ++outer)
        {
            Collections::List<Float64> signal =
                Round118Detail::Sine(lengths[outer], 4.0);
            SignalProcessing::WaveletPacketTree tree(
                signal, SignalProcessing::WaveletFamily::Daubechies, 2, 3);
            SignalProcessing::BestBasisResult basis = tree.BestBasis();
            Collections::List<Float64> rebuilt = tree.Reconstruct(
                basis, SignalProcessing::WaveletFamily::Daubechies, 2, signal.Count());
            if (rebuilt.Count() != signal.Count())
            {
                ++lengthMismatches;
            }
            if (rebuilt.Count() == signal.Count() &&
                Round118Detail::MaxAbsDiff(rebuilt, signal) > 1e-9)
            {
                ++bigErrors;
            }
        }
        CHECK(lengthMismatches == 0);
        CHECK(bigErrors == 0);
    }

    // --------------------------------------------------------- 代价函数
    {
        CHECK_SECTION("信号处理118 / 代价函数");
        // 阈值代价：统计显著系数个数
        CHECK(SignalProcessing::WaveletPacketTree::CoefficientCost(
                  0.5, SignalProcessing::PacketCost::Threshold, 0.4) == 1.0);
        CHECK(SignalProcessing::WaveletPacketTree::CoefficientCost(
                  0.3, SignalProcessing::PacketCost::Threshold, 0.4) == 0.0);
        CHECK(SignalProcessing::WaveletPacketTree::CoefficientCost(
                  -0.5, SignalProcessing::PacketCost::Threshold, 0.4) == 1.0);
        // L1
        CHECK(SignalProcessing::WaveletPacketTree::CoefficientCost(
                  -2.5, SignalProcessing::PacketCost::L1, 0.0) == 2.5);
        // 对数代价 log1p(c²)
        const Float64 logarithmic = SignalProcessing::WaveletPacketTree::CoefficientCost(
            2.0, SignalProcessing::PacketCost::Log, 0.0);
        CHECK(logarithmic > 1.6 && logarithmic < 1.7);
        // 香农熵在单系数层面返回 0（需要归一化）
        CHECK(SignalProcessing::WaveletPacketTree::CoefficientCost(
                  1.0, SignalProcessing::PacketCost::Shannon, 0.0) == 0.0);
    }

    // --------------------------------------------------------- 其它代价选基
    {
        CHECK_SECTION("信号处理118 / 其它代价函数选基");
        Collections::List<Float64> signal = Round118Detail::Sine(64, 5.0);
        SignalProcessing::PacketCost kinds[] = {
            SignalProcessing::PacketCost::Threshold,
            SignalProcessing::PacketCost::L1,
            SignalProcessing::PacketCost::Log,
        };
        SizeType invalid = 0;
        for (SizeType outer = 0; outer < 3; ++outer)
        {
            SignalProcessing::WaveletPacketTree tree(
                signal, SignalProcessing::WaveletFamily::Daubechies, 2, 3, kinds[outer], 0.1);
            SignalProcessing::BestBasisResult basis = tree.BestBasis();
            if (!Round118Detail::IsValidBasis(basis.Paths))
            {
                ++invalid;
            }
        }
        CHECK(invalid == 0);
    }

    // ------------------------------------------------------------ 退化输入
    {
        CHECK_SECTION("信号处理118 / 退化输入");
        Collections::List<Float64> empty;
        SignalProcessing::WaveletPacketTree emptyTree(
            empty, SignalProcessing::WaveletFamily::Daubechies, 2, 3);
        CHECK(emptyTree.IsEmpty());
        CHECK(emptyTree.NodeCount() == 0);
        CHECK(emptyTree.BestBasis().Paths.IsEmpty());
        CHECK(emptyTree.CoefficientsAt(String()).IsEmpty());

        // 不支持的滤波器组合
        Collections::List<Float64> signal = Round118Detail::Sine(16, 1.0);
        SignalProcessing::WaveletPacketTree badFilter(
            signal, SignalProcessing::WaveletFamily::Daubechies, 99, 2);
        CHECK(badFilter.IsEmpty());

        // 层数为 0：只有根
        SignalProcessing::WaveletPacketTree rootOnly(
            signal, SignalProcessing::WaveletFamily::Daubechies, 2, 0);
        CHECK(rootOnly.NodeCount() == 1);
        CHECK(rootOnly.Levels() == 0);
        CHECK(rootOnly.BestBasis().Paths.Count() == 1);

        // 负层数被拒绝
        SignalProcessing::WaveletPacketTree negative(
            signal, SignalProcessing::WaveletFamily::Daubechies, 2, -1);
        CHECK(negative.IsEmpty());

        // Clear 后完全回到空状态
        SignalProcessing::WaveletPacketTree cleared(
            signal, SignalProcessing::WaveletFamily::Daubechies, 2, 2);
        cleared.Clear();
        CHECK(cleared.IsEmpty());
        CHECK(cleared.NodeCount() == 0);
        CHECK(!cleared.Contains(String("a")));
        CHECK(cleared.BestBasis().Paths.IsEmpty());
    }
}
