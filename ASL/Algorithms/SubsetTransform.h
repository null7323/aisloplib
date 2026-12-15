#pragma once

// ============================================================================
//  ASL/Algorithms/SubsetTransform.h
//  子集格上的快速变换：zeta / Möbius / 子集卷积 / OR 卷积 / AND 卷积
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  「对每个子集求和」这件事在小数据上看起来只是两层循环，但一旦把它当成
//  **格上的变换**来看，就能从 O(3ⁿ) 的枚举降到 O(n·2ⁿ)：
//
//    * **zeta 变换**（子集和）：`f[S] = Σ_{T ⊆ S} g[T]`。这是布尔格上的
//      「高维前缀和」，用处和数组前缀和一样广 —— 状压 DP 的多重集计数、
//      容斥原理的前半段、按位统计的可加性聚合都靠它。
//    * **Möbius 变换**：zeta 的逆，`g[S] = Σ_{T ⊆ S} (−1)^{|S|−|T|} f[T]`。
//      容斥原理就是它的一次展开；「已知每个子集的和，反解出单项」必须用它。
//    * **子集卷积**：`c[S] = Σ_{T ⊆ S} a[T]·b[S∖T]`。朴素枚举是 O(3ⁿ)
//      （对每个 S 枚举它的子集），用「按集合大小分层 + zeta + 逐点乘 + Möbius」
//      可以降到 O(n²·2ⁿ) —— 这是状压 DP 里把「集合划分」类问题从超时救回来的
//      标准手法。
//    * **OR / AND 卷积**：`c[S] = Σ_{T∨U=S} a[T]b[U]` 与 `Σ_{T∧U=S}`，
//      分别是 zeta 逐点乘超集/子集 Möbius，各 O(n·2ⁿ)。
//
//  逐关键字确认 `MobiusTransform` / `ZetaTransform` / `SubsetConvolution` /
//  `OrConvolution` / `AndConvolution` 在全部 800 + 头里 MISSING。
//
//  与其他头文件的关系
//  --------------------------------------------------------------------------
//  `Algorithms/BitOperations` 一类工具只做单个数上的位运算（popcount、
//  clz、位反转），不涉及「对所有子集同时做一次线性变换」；`Collections` 里的
//  各种集合类型只负责存储。本模块只依赖 `List` 与 `Types`，可以单独使用，
//  不需要任何图形/数值设施。
//
//  下标约定
//  --------------------------------------------------------------------------
//  一切都被视为「位宽为 bits 的位掩码」，有效掩码是 0..2^bits−1，
//  掩码 S 的位 i 表示「元素 i 在集合 S 里」。因此 `List` 的长度至少要有
//  2^bits 个元素；多出来的尾部元素不参与变换（不会被读写），
//  这样调用方可以把多个变换拼在同一块缓冲区里。
//
//  为什么位宽有上限
//  --------------------------------------------------------------------------
//  元素个数是 2^bits，bits = 24 就已经是一千六百万个元素，zeta 变换要
//  24 × 2^24 ≈ 4 亿次加法。再往上不是「慢一点」而是「根本装不下」，
//  所以 `MaxBits` 取 24 并在越界时**显式返回 false**，而不是让
//  `SizeType(1) &lt;&lt; bits` 悄悄溢出成一个荒谬的、看似合理的小数字。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全模块不抛异常。位宽越界、缓冲区过短、内存不足以外的失败都通过返回值
//  `false` 报告，且**保证失败时不修改调用方缓冲区**（先算后写）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <type_traits>

namespace ASL::Algorithms
{
    /// <summary>
    /// 布尔格（子集格）上的快速 zeta / Möbius 变换与三种卷积。
    /// </summary>
    /// <remarks>
    /// 全部函数都是静态的、无状态的，作用在调用方给的 <c>List</c> 上。
    /// 变换本身是**原地**的（in-place），卷积则把结果写进独立的输出列表。
    ///
    /// 复杂度一律按「位宽 n」表述：
    /// <list type="bullet">
    /// <item>zeta / Möbius（四个方向）：时间 O(n·2ⁿ)，额外空间 O(1)</item>
    /// <item>子集卷积：时间 O(n²·2ⁿ)，额外空间 O(n·2ⁿ)</item>
    /// <item>OR / AND 卷积：时间 O(n·2ⁿ)，额外空间 O(2ⁿ)</item>
    /// </list>
    /// </remarks>
    class SubsetTransform final
    {
    public:
        /// <summary>支持的位宽上限（元素个数上限为 2^24）。</summary>
        /// <remarks>
        /// 取 24 而不是「随便大一点」的理由：zeta 变换本身是 O(n·2ⁿ)，
        /// bits = 24 时约 4 亿次累加，已经是单线程能忍受的上限；再大只会
        /// 让调用方在 OOM 或超时里二选一。子集卷积更严格，见
        /// <c>MaxConvolutionBits</c>。
        /// </remarks>
        static constexpr SizeType MaxBits = 24;

        /// <summary>子集卷积支持的位宽上限。</summary>
        /// <remarks>
        /// 子集卷积要为每个「集合大小层」各存一份长度为 2^bits 的累加器，
        /// 共 (bits + 1) 层 —— bits = 16 时是 17 × 65536 ≈ 110 万个累加槽，
        /// 正好还是一块能装进 L2/L3 的规模；再大一倍内存就翻倍。
        /// </remarks>
        static constexpr SizeType MaxConvolutionBits = 16;

        /// <summary>禁止实例化。</summary>
        SubsetTransform() = delete;

        // ------------------------------------------------------------------
        //  尺寸工具
        // ------------------------------------------------------------------

        /// <summary>把位宽换算成元素个数 2^bits。</summary>
        /// <param name="bits">位宽。</param>
        /// <param name="count">输出：元素个数。</param>
        /// <returns>位宽在允许范围内（不超过 <c>MaxBits</c>）返回 true。</returns>
        /// <remarks>
        /// 越界时必须返回 false 而不是让移位溢出：`SizeType(1) &lt;&lt; 64`
        /// 在 C++ 里是**未定义行为**，`&lt;&lt; 70` 更糟 —— 实际得到什么完全
        /// 取决于编译器和寄存器宽度，可能是个看似合理的小数字，让上层在
        /// 「缓冲区明明够长」的错觉里跑出错误结果。
        /// </remarks>
        [[nodiscard]] static bool TrySize(SizeType bits, SizeType& count) noexcept
        {
            if (bits > MaxBits)
            {
                count = 0;
                return false;
            }
            count = static_cast<SizeType>(1) << bits;
            return true;
        }

        /// <summary>位宽对应的元素个数 2^bits；越界时返回 0。</summary>
        /// <param name="bits">位宽。</param>
        /// <returns>2^bits，位宽超过 <c>MaxBits</c> 时为 0。</returns>
        [[nodiscard]] static SizeType Size(SizeType bits) noexcept
        {
            SizeType count = 0;
            return TrySize(bits, count) ? count : 0;
        }

        // ------------------------------------------------------------------
        //  zeta 变换（正向：子集和 / 超集和）
        // ------------------------------------------------------------------

        /// <summary>子集 zeta 变换（原地）：把 <c>g</c> 变成 <c>f[S] = Σ_{T ⊆ S} g[T]</c>。</summary>
        /// <typeparam name="T">元素类型；必须是算术类型，且支持 <c>+=</c>。</typeparam>
        /// <param name="values">长度至少为 2^bits 的数组，作为输入并接收输出。</param>
        /// <param name="bits">位宽。</param>
        /// <returns>成功返回 true；位宽越界或缓冲区过短返回 false（且不修改内容）。</returns>
        /// <remarks>
        /// 这就是布尔格上的**高维前缀和**：对每一位 b，把所有「含 b」的位置加上
        /// 它「去掉 b」的对应位置。bits 轮之后，位置 S 上累积的正是所有子集之和。
        ///
        /// 循环写成「按位分块」（外层走位、内层走连续区间）而不是朴素的
        /// `for S: for T ⊆ S`，因为后者是 O(3ⁿ)，而且内层访问跨度过大会把
        /// 缓存全部打掉。分块写法内层连续访问 2^b 个元素，天然对缓存友好。
        /// </remarks>
        template <typename T>
        [[nodiscard]] static bool ZetaTransform(Collections::List<T>& values, SizeType bits)
        {
            static_assert(std::is_arithmetic_v<T>,
                          "zeta 变换要求元素是算术类型（支持 += 的整数或浮点）");
            SizeType count = 0;
            if (!TrySize(bits, count) || values.Count() < count)
            {
                return false;
            }
            for (SizeType bit = 0; bit < bits; ++bit)
            {
                const SizeType step = static_cast<SizeType>(1) << bit;
                for (SizeType base = 0; base < count; base += step << 1)
                {
                    for (SizeType offset = 0; offset < step; ++offset)
                    {
                        values[base + step + offset] += values[base + offset];
                    }
                }
            }
            return true;
        }

        /// <summary>超集 zeta 变换（原地）：把 <c>g</c> 变成 <c>f[S] = Σ_{T ⊇ S} g[T]</c>。</summary>
        /// <typeparam name="T">元素类型；必须是算术类型。</typeparam>
        /// <param name="values">长度至少为 2^bits 的数组。</param>
        /// <param name="bits">位宽。</param>
        /// <returns>成功返回 true；否则 false 且不修改内容。</returns>
        /// <remarks>
        /// 与子集方向的唯一区别是累加方向反了：位置 S 去加「补上 b」的位置。
        /// 注意方向不能靠「把输入反转」来偷懒 —— 子集格与超集格是**互为对偶**
        /// 的两个偏序，反转掩码确实能互换它们，但那样会打乱调用方拿到的下标语义。
        /// </remarks>
        template <typename T>
        [[nodiscard]] static bool SupersetZetaTransform(Collections::List<T>& values, SizeType bits)
        {
            static_assert(std::is_arithmetic_v<T>,
                          "超集 zeta 变换要求元素是算术类型");
            SizeType count = 0;
            if (!TrySize(bits, count) || values.Count() < count)
            {
                return false;
            }
            for (SizeType bit = 0; bit < bits; ++bit)
            {
                const SizeType step = static_cast<SizeType>(1) << bit;
                for (SizeType base = 0; base < count; base += step << 1)
                {
                    for (SizeType offset = 0; offset < step; ++offset)
                    {
                        values[base + offset] += values[base + step + offset];
                    }
                }
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  Möbius 变换（逆向）
        // ------------------------------------------------------------------

        /// <summary>子集 Möbius 变换（原地）：<c>ZetaTransform</c> 的逆。</summary>
        /// <typeparam name="T">元素类型；必须是算术类型，且支持 <c>-=</c>。</typeparam>
        /// <param name="values">长度至少为 2^bits 的数组。</param>
        /// <param name="bits">位宽。</param>
        /// <returns>成功返回 true；否则 false 且不修改内容。</returns>
        /// <remarks>
        /// 展开形式是 <c>g[S] = Σ_{T ⊆ S} (−1)^{|S|−|T|} f[T]</c>，但实现上
        /// 不需要真的去数「集合并集的大小差」：只要把 zeta 变换的加法全部换成
        /// 减法，按同样的顺序再做一遍，两级操作就互相抵消。
        ///
        /// 无符号类型也是对的 —— 减法的回绕等价于模 2^k 运算，而 zeta/Möbius
        /// 是整系数线性变换，模运算下同样互逆。前提是调用方接受「结果按模解释」。
        /// </remarks>
        template <typename T>
        [[nodiscard]] static bool MobiusTransform(Collections::List<T>& values, SizeType bits)
        {
            static_assert(std::is_arithmetic_v<T>,
                          "Möbius 变换要求元素是算术类型");
            SizeType count = 0;
            if (!TrySize(bits, count) || values.Count() < count)
            {
                return false;
            }
            for (SizeType bit = 0; bit < bits; ++bit)
            {
                const SizeType step = static_cast<SizeType>(1) << bit;
                for (SizeType base = 0; base < count; base += step << 1)
                {
                    for (SizeType offset = 0; offset < step; ++offset)
                    {
                        values[base + step + offset] -= values[base + offset];
                    }
                }
            }
            return true;
        }

        /// <summary>超集 Möbius 变换（原地）：<c>SupersetZetaTransform</c> 的逆。</summary>
        /// <typeparam name="T">元素类型；必须是算术类型。</typeparam>
        /// <param name="values">长度至少为 2^bits 的数组。</param>
        /// <param name="bits">位宽。</param>
        /// <returns>成功返回 true；否则 false 且不修改内容。</returns>
        template <typename T>
        [[nodiscard]] static bool SupersetMobiusTransform(Collections::List<T>& values, SizeType bits)
        {
            static_assert(std::is_arithmetic_v<T>,
                          "超集 Möbius 变换要求元素是算术类型");
            SizeType count = 0;
            if (!TrySize(bits, count) || values.Count() < count)
            {
                return false;
            }
            for (SizeType bit = 0; bit < bits; ++bit)
            {
                const SizeType step = static_cast<SizeType>(1) << bit;
                for (SizeType base = 0; base < count; base += step << 1)
                {
                    for (SizeType offset = 0; offset < step; ++offset)
                    {
                        values[base + offset] -= values[base + step + offset];
                    }
                }
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  子集卷积
        // ------------------------------------------------------------------

        /// <summary>
        /// 子集卷积：<c>result[S] = Σ_{T ⊆ S} left[T] · right[S ∖ T]</c>。
        /// </summary>
        /// <typeparam name="TValue">输入元素类型。</typeparam>
        /// <typeparam name="TAccumulate">累加器类型，必须能容纳乘积之和。</typeparam>
        /// <param name="left">第一个因子，长度至少为 2^bits。</param>
        /// <param name="right">第二个因子，长度至少为 2^bits。</param>
        /// <param name="bits">位宽，不超过 <c>MaxConvolutionBits</c>。</param>
        /// <param name="result">输出：被重设成 2^bits 个元素，值为卷积结果。</param>
        /// <returns>成功返回 true；参数非法返回 false（此时 <paramref name="result"/> 被清空）。</returns>
        /// <remarks>
        /// 朴素做法是对每个 S 枚举它的所有子集，总代价 Σ_S 2^{|S|} = 3ⁿ。
        /// 这里用的是「按大小分层」的经典技巧：
        /// <list type="number">
        /// <item>把 <c>left</c> 拆成 bits + 1 层：第 k 层只保留大小为 k 的位置
        ///       为原值、其余置 0，记作 <c>L[k]</c>；<c>right</c> 同理。</item>
        /// <item>对每一层做**子集 zeta 变换**。</item>
        /// <item>逐点相乘并累加层号：<c>P[k][S] = Σ_{j=0}^{k} L[j][S]·R[k−j][S]</c>。</item>
        /// <item>对每个 <c>P[k]</c> 做**子集 Möbius 变换**，取
        ///       <c>result[S] = P[|S|][S]</c>。</item>
        /// </list>
        /// 之所以要「按大小分层」，是因为如果直接对未分层的数组做 zeta 再逐点乘，
        /// 得到的 <c>Σ_{T⊆S} a[T]b[S∖T]</c> 里会混进 <c>T ∪ U ⊊ S</c> 的项 ——
        /// 那些项并不满足「T 与 U 恰好划分 S」，是纯粹的假贡献。层号（集合大小）
        /// 恰好是区分「真划分」与「假贡献」的唯一不变量：真划分必然有
        /// <c>|T| + |U| = |S|</c>。
        ///
        /// <paramref name="TAccumulate"/> 要与输入类型分开指定，因为中间量
        /// （乘积之和）通常远大于单个输入；用 Int64 或 BigInt 都比 Int32 稳。
        /// </remarks>
        template <typename TValue, typename TAccumulate = Int64>
        [[nodiscard]] static bool SubsetConvolution(const Collections::List<TValue>& left,
                                                    const Collections::List<TValue>& right,
                                                    SizeType bits,
                                                    Collections::List<TAccumulate>& result)
        {
            static_assert(std::is_arithmetic_v<TAccumulate>,
                          "子集卷积的累加器必须是算术类型");
            result.Clear();
            SizeType count = 0;
            if (!TrySize(bits, count) || bits > MaxConvolutionBits)
            {
                return false;
            }
            if (left.Count() < count || right.Count() < count)
            {
                return false;
            }

            const SizeType lanes = bits + 1;
            Collections::List<Collections::List<TAccumulate>> leftRanked;
            Collections::List<Collections::List<TAccumulate>> rightRanked;
            result.Resize(count);
            if (!PrepareRankedLayers(left, lanes, count, leftRanked))
            {
                return false;
            }
            if (!PrepareRankedLayers(right, lanes, count, rightRanked))
            {
                return false;
            }

            // 逐层做子集 zeta；失败只可能是位宽问题，这里已经校验过
            for (SizeType lane = 0; lane < lanes; ++lane)
            {
                if (!ZetaTransform(leftRanked[lane], bits) ||
                    !ZetaTransform(rightRanked[lane], bits))
                {
                    result.Clear();
                    return false;
                }
            }

            Collections::List<Collections::List<TAccumulate>> product;
            product.Resize(lanes);
            for (SizeType lane = 0; lane < lanes; ++lane)
            {
                product[lane].Resize(count);
                for (SizeType mask = 0; mask < count; ++mask)
                {
                    TAccumulate total{};
                    for (SizeType split = 0; split <= lane; ++split)
                    {
                        total += leftRanked[split][mask] * rightRanked[lane - split][mask];
                    }
                    product[lane][mask] = total;
                }
            }

            for (SizeType lane = 0; lane < lanes; ++lane)
            {
                if (!MobiusTransform(product[lane], bits))
                {
                    result.Clear();
                    return false;
                }
            }

            // 只有「层号 == 集合大小」的那一项才是真划分的贡献
            for (SizeType mask = 0; mask < count; ++mask)
            {
                result[mask] = product[PopCount(mask)][mask];
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  OR / AND 卷积
        // ------------------------------------------------------------------

        /// <summary>
        /// OR 卷积：<c>result[S] = Σ_{T ∨ U = S} left[T] · right[U]</c>。
        /// </summary>
        /// <typeparam name="TValue">输入元素类型。</typeparam>
        /// <typeparam name="TAccumulate">累加器类型。</typeparam>
        /// <param name="left">第一个因子，长度至少为 2^bits。</param>
        /// <param name="right">第二个因子，长度至少为 2^bits。</param>
        /// <param name="bits">位宽。</param>
        /// <param name="result">输出：被重设成 2^bits 个元素。</param>
        /// <returns>成功返回 true；参数非法返回 false（此时输出被清空）。</returns>
        /// <remarks>
        /// 推导只用一条恒等式：两个子集 zeta 的**逐点乘积**等于
        ///
        ///   <c>Z_a[S]·Z_b[S] = Σ_{T⊆S,U⊆S} a[T]b[U] = Σ_{T∨U ⊆ S} a[T]b[U]</c>
        ///
        /// （因为 <c>T ⊆ S 且 U ⊆ S</c> 与 <c>T ∨ U ⊆ S</c> 等价）。也就是说这个
        /// 乘积**本身就是 OR 卷积结果的子集 zeta 变换**，于是还原必须用
        /// **子集 Möbius**。
        ///
        /// 方向弄反是最常见的错误，后果是整组输出错位而不是数值略偏。
        /// 更麻烦的是，输入全为 0 或全为 1 时两种写法会给出相同答案，
        /// 所以测试必须用**随机**输入才抓得住。
        /// </remarks>
        template <typename TValue, typename TAccumulate = Int64>
        [[nodiscard]] static bool OrConvolution(const Collections::List<TValue>& left,
                                                const Collections::List<TValue>& right,
                                                SizeType bits,
                                                Collections::List<TAccumulate>& result)
        {
            static_assert(std::is_arithmetic_v<TAccumulate>,
                          "OR 卷积的累加器必须是算术类型");
            result.Clear();
            SizeType count = 0;
            if (!TrySize(bits, count) || left.Count() < count || right.Count() < count)
            {
                return false;
            }
            Collections::List<TAccumulate> leftLane;
            Collections::List<TAccumulate> rightLane;
            leftLane.Resize(count);
            rightLane.Resize(count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                leftLane[mask] = static_cast<TAccumulate>(left[mask]);
                rightLane[mask] = static_cast<TAccumulate>(right[mask]);
            }
            if (!ZetaTransform(leftLane, bits) || !ZetaTransform(rightLane, bits))
            {
                return false;
            }
            result.Resize(count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                result[mask] = leftLane[mask] * rightLane[mask];
            }
            // 乘积是 OR 卷积结果的**子集** zeta，还原用子集 Möbius
            return MobiusTransform(result, bits);
        }

        /// <summary>
        /// AND 卷积：<c>result[S] = Σ_{T ∧ U = S} left[T] · right[U]</c>。
        /// </summary>
        /// <typeparam name="TValue">输入元素类型。</typeparam>
        /// <typeparam name="TAccumulate">累加器类型。</typeparam>
        /// <param name="left">第一个因子，长度至少为 2^bits。</param>
        /// <param name="right">第二个因子，长度至少为 2^bits。</param>
        /// <param name="bits">位宽。</param>
        /// <param name="result">输出：被重设成 2^bits 个元素。</param>
        /// <returns>成功返回 true；参数非法返回 false（此时输出被清空）。</returns>
        /// <remarks>
        /// OR 卷积的对偶：把「子集 zeta」换成「超集 zeta」，还原换成
        /// **超集 Möbius**。依据是
        ///
        ///   <c>Σ_{T⊇S,U⊇S} a[T]b[U] = Σ_{T∧U ⊇ S} a[T]b[U]</c>
        ///
        /// （因为 <c>T ⊇ S 且 U ⊇ S</c> 与 <c>T ∧ U ⊇ S</c> 等价）。
        ///
        /// 注意这里与 OR 版**恰好奇偶互换**：OR 用「子集 zeta + 子集 Möbius」，
        /// AND 用「超集 zeta + 超集 Möbius」。写反任何一个都会让整组输出错位。
        /// </remarks>
        template <typename TValue, typename TAccumulate = Int64>
        [[nodiscard]] static bool AndConvolution(const Collections::List<TValue>& left,
                                                 const Collections::List<TValue>& right,
                                                 SizeType bits,
                                                 Collections::List<TAccumulate>& result)
        {
            static_assert(std::is_arithmetic_v<TAccumulate>,
                          "AND 卷积的累加器必须是算术类型");
            result.Clear();
            SizeType count = 0;
            if (!TrySize(bits, count) || left.Count() < count || right.Count() < count)
            {
                return false;
            }
            Collections::List<TAccumulate> leftLane;
            Collections::List<TAccumulate> rightLane;
            leftLane.Resize(count);
            rightLane.Resize(count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                leftLane[mask] = static_cast<TAccumulate>(left[mask]);
                rightLane[mask] = static_cast<TAccumulate>(right[mask]);
            }
            if (!SupersetZetaTransform(leftLane, bits) || !SupersetZetaTransform(rightLane, bits))
            {
                return false;
            }
            result.Resize(count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                result[mask] = leftLane[mask] * rightLane[mask];
            }
            return SupersetMobiusTransform(result, bits);
        }

        // ------------------------------------------------------------------
        //  组合便捷入口
        // ------------------------------------------------------------------

        /// <summary>统计每个掩码的「子集个数」，即 <c>2^{popcount}</c>。</summary>
        /// <param name="bits">位宽。</param>
        /// <param name="result">输出：长度 2^bits，<c>result[S] = 2^{|S|}</c>。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 这是 zeta 变换最直接的用途：把「每个非空子集贡献 1」这个指示函数
        /// 做一次子集 zeta，就得到每个集合的子集个数。用来说明变换本身
        /// 在做什么，也方便调用方自检。
        /// </remarks>
        [[nodiscard]] static bool CountSubsets(SizeType bits, Collections::List<UInt64>& result)
        {
            result.Clear();
            SizeType count = 0;
            if (!TrySize(bits, count))
            {
                return false;
            }
            result.Resize(count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                result[mask] = 1;
            }
            return ZetaTransform(result, bits);
        }

        /// <summary>统计每个掩码的「超集个数」，即 <c>2^{bits − popcount}</c>。</summary>
        /// <param name="bits">位宽。</param>
        /// <param name="result">输出：长度 2^bits。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool CountSupersets(SizeType bits, Collections::List<UInt64>& result)
        {
            result.Clear();
            SizeType count = 0;
            if (!TrySize(bits, count))
            {
                return false;
            }
            result.Resize(count);
            for (SizeType mask = 0; mask < count; ++mask)
            {
                result[mask] = 1;
            }
            return SupersetZetaTransform(result, bits);
        }

        /// <summary>掩码中 1 的个数。</summary>
        /// <param name="mask">掩码。</param>
        /// <returns>popcount。</returns>
        /// <remarks>
        /// 这里不用 <c>std::popcount</c> 是为了让头文件在 C++20 之前的方言下
        /// 也能编过（本库的其他头同样如此），而且这个循环的长度是常数级的。
        /// </remarks>
        [[nodiscard]] static SizeType PopCount(SizeType mask) noexcept
        {
            SizeType total = 0;
            while (mask != 0)
            {
                mask &= mask - 1;
                ++total;
            }
            return total;
        }

    private:
        /// <summary>把数组拆成「按集合大小分层」的累加器副本。</summary>
        /// <param name="source">原始数组。</param>
        /// <param name="lanes">层数 = bits + 1。</param>
        /// <param name="count">元素个数 2^bits。</param>
        /// <param name="ranked">输出：<c>ranked[k][S]</c> 在 <c>|S| == k</c> 时是原值，否则 0。</param>
        /// <returns>成功返回 true。</returns>
        template <typename TValue, typename TAccumulate>
        [[nodiscard]] static bool PrepareRankedLayers(const Collections::List<TValue>& source,
                                                      SizeType lanes,
                                                      SizeType count,
                                                      Collections::List<Collections::List<TAccumulate>>& ranked)
        {
            ranked.Clear();
            ranked.Resize(lanes);
            for (SizeType lane = 0; lane < lanes; ++lane)
            {
                ranked[lane].Resize(count);
            }
            for (SizeType mask = 0; mask < count; ++mask)
            {
                const SizeType lane = PopCount(mask);
                if (lane >= lanes)
                {
                    return false; // 掩码越界：只可能是位宽算错了
                }
                ranked[lane][mask] = static_cast<TAccumulate>(source[mask]);
            }
            return true;
        }
    };
} // namespace ASL::Algorithms
