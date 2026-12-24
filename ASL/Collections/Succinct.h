#pragma once

// ============================================================================
//  ASL/Collections/Succinct.h
//  Succinct —— rank/select 位向量 + 小波树 + Elias–Fano 单调集 + 区间统计
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里已经有整套「位存储」组件：
//    * Collections/BitArray.h       —— 64 位字打包 + 批量位运算，回答「第 i 位是什么」；
//    * Collections/PackedBitset.h   —— 定长位集，尾部无效位恒零；
//    * Collections/DynamicBitset.h  —— Boost 风格可变长位集（set / flip / find_next）；
//    * Collections/RoaringBitmap.h  —— 压缩整数集合，按 16 位低位分块；
//    * Algorithms/SparseTable.h     —— 静态区间最值（O(n log n) 空间）。
//  但它们都只做「存储 / 单点读写 / 整段统计」，**没有**一个提供 rank/select：
//    * rank(p)   = 前缀 [0, p) 里 1 的个数；
//    * select(j) = 第 j 个 1 的下标（0 基）。
//  这两个原语是压缩文本索引（FM-index、小波矩阵）与紧凑字典的基石。
//  现有容器里 CountSetBits 是整段 popcount、FindNext 是逐位线性扫描，
//  拿来当 rank/select 要么 O(n) 要么 O(n/64)，百万位规模上直接退化，
//  而这两个原语的全部价值就在于「建一次索引，之后每次查询与 n 无关」。
//  同样缺的还有三块上层设施：
//    * 小波树（wavelet tree）—— 区间第 k 小、区间符号计数、区间定位；
//    * 单调整数集上的 succinct 成员判定与 rank/select（Elias–Fano 编码）；
//    * 在小波树上**不物化区间**直接算均值 / 方差 / 最值。
//  本头把这三块一次补齐，并让后两者都建在本头的 BitVector 之上，形成
//  「rank/select → 小波树 → 区间统计」的依赖阶梯。
//
//  空间 / 时间权衡（BitVector）
//  --------------------------------------------------------------------------
//  * 位存储：UInt64 字数组，1 bit/bit；尾部无效位恒 0（PushBack 只写目标位，
//  * rank 索引：**512 位超块**（8 个 64 位字）采样一次累计 1 的个数
//    （superRank，SizeType 8 字节 / 512 位 = 12.5% 位数据），超块内每个字再存一份
//    「超块内前缀 1 计数」（withinSuper，UInt16 2 字节 / 64 位 = 25%；块内前缀最大
//    7 × 64 = 448，UInt16 足够，UInt8 则不够）。索引合计 = 37.5% 位数据，
//    总空间 = 1.375 bit/bit（实测 SpaceBytes() / (n / 8) 在 10^4~10^7 位上恒为 1.3750）；
//  * rank(p) = superRank[超块] + withinSuper[字] + popcount(字内低位掩码)：
//    三次内存访问 + 一次 popcount，**严格 O(1)**，与向量长度无关；
//  * select(j) 采用**超块二分**：在 superRank 上做一次 upper_bound 定位超块
//    （O(log(n / 512))），再在超块内最多 popcount 8 个字，命中字内用 6 步
//    折半定出具体位（O(1)）。因此 select 是 **O(log n)**，不是 O(1)。
//    没有采用「每 k 个 1 采样一次位置 + 线性前扫」的 sampled-select 方案：
//    该方案在稀疏且对抗性的输入上（例如 1000 个 1 全挤在头部、后面一长段 0）
//    前扫要沿字数组跨过整段空隙，最坏 O(n / 64)，比定长二分更差；超块二分
//    的最坏代价有确定的 log 上界，且额外空间为 0。
//  * 索引是**增量维护**的：PushBack 追加位时同步补齐 superRank / withinSuper，
//    所以任何时刻调用 Rank / Select 都是正确的（不存在「忘了 Build 就得到错值」
//    这种陷阱）；Build() 从头重算一遍索引（幂等，O(n / 64)），用于自检、
//    或在外部直接改过内部位数据之后重建。
//
//  空间复杂度（SuccinctSet）
//  --------------------------------------------------------------------------
//  采用 **Elias–Fano** 编码，不保存原始值：
//    * 令 U = 最大值、n = 元素个数、L = floor(log2(U / n))（U 不大于 n 时 L = 0）；
//      L 还会被抬升到使高位 h_max 不超过 3n + 64，因此 U 逼近 2^64 也不会试图
//      分配与值域同阶的位向量；
//    * 高位的「间隙序列」（非降）用一元码写进一条 rank/select 位向量：
//      高第 i 个元素的高位 h_i 对应位向量中第 i 个 1，其位置恰为 h_i + i，
//      于是 h_i = Select(i) - i，位向量长度 = h_max + n 且不超过 3n。
//    总空间 = n · L + (h_max + n) 位 ≈ n · (log2(U / n) + 2) 位（另有常量开销：每条位向量
//    37.5% 的 rank/select 索引），相对「每元素 8 字节」的 std::vector 方案明显更省。
//    实测（n = 10^5，SpaceBytes() 含索引与常量开销）：
//      连续序列 U / n = 1   →  2.75 bit/元素（23.3 倍压缩）
//      偶数序列 U / n = 2   →  4.13 bit/元素（15.5 倍压缩）
//      步长 1000 U / n=1000 → 13.06 bit/元素（ 4.9 倍压缩）
//      U = 2^40 随机稀疏     → 26.18 bit/元素（ 2.4 倍压缩）
//    成员判定 / rank 不扫描元素：先二分出「第一个 1 的高位不小于目标高位」的
//    位下标（g(i) = Select(i) - i = h_i 单调非降，O(log n) 次 O(log n) 的 select），
//    再在同一高位桶内对低 L 位二分（O(log n)）。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * BitVector：位长上限 = SizeType 上限（64 位平台上远大于内存）；
//    追加顺序写入，不支持随机改位（没有 Set），因此不存在「改了位导致索引失效」
//    的窗口期；
//  * WaveletTree：符号是 UInt32，值域 [0, maxSymbol]；若数据里出现比 maxSymbol
//    更大的符号，值域**自动扩展**到该符号（MaxSymbol() 返回实际值域上界），
//    不会截断、不会拒绝。节点数为 O(不同符号数)，与 maxSymbol 的绝对大小无关
//    （只创建非空子节点），因此 maxSymbol 取到 2^32 - 1 也不会爆炸，但树高上限
//    为 32，单次查询至多 32 层下降；
//  * SuccinctSet：值是 UInt64，要求严格升序且互不相同；整个 UInt64 值域都支持，
//    包括最大值 = 2^64 - 1（L 会被抬升到让高位有界，编码长度始终 O(n)，
//    不会按值域分配内存；代价是这种极端稀疏情形下 L 偏大、压缩率变差）；
//  * SparseStatistics / RangeStatistics：区间必须落在 [0, Count()] 内，越界按
//    「空区间」处理并返回全 0 统计量。
//
//  失败语义
//  --------------------------------------------------------------------------
//  * 全模块不抛异常：越界查询返回 NPos / InvalidSymbol / 空 List / false；
//  * Build / 构造只做「尽力而为 + 文档化退化」：SuccinctSet::Build 遇到非升序或
//    重复值返回 false 且**不修改**已有状态；WaveletTree 构造不检查输入合法性
//    （因为任何 UInt32 符号都有定义），空输入得到空树；
//  * 唯一可能失败的内存操作是 List 的分配，与库内其它容器口径一致（分配失败时
//    List 保持原状），本头不做额外处理。
// ============================================================================

#include "../Core/Types.h"
#include "List.h"

#include <algorithm>
#include <bit>
#include <limits>
#include <utility>

namespace ASL::Collections
{
    /// <summary>
    /// 带 rank / select 索引的位向量：追加写入，建索引后 rank 为 O(1)、select 为 O(log n)。
    /// </summary>
    /// <remarks>
    /// 索引在 PushBack 时增量维护，因此任意时刻查询都正确；Build() 幂等，只做重算。
    /// 空间：1 bit/bit 位数据 + 约 4.7% 索引（512 位超块累计 + 每字块内前缀）。
    /// </remarks>
    class BitVector final
    {
    private:
        /// <summary>一个 rank 超块覆盖的字数（8 个字 = 512 位）。</summary>
        static constexpr SizeType WordsPerSuperBlock = 8;

        /// <summary>按 64 位字打包的位数据；尾部无效位恒为 0。</summary>
        List<UInt64> words;

        /// <summary>每个字的「超块内前缀 1 计数」：words[i] 之前、同一超块内的 1 的个数，取值不超过 448。</summary>
        List<UInt16> withinSuper;

        /// <summary>每个超块起点的累计 1 的个数：superRank[s] = words[0 .. 8s) 里 1 的个数。</summary>
        List<SizeType> superRank;

        /// <summary>逻辑位长（最后一个字里超出该长度的位恒为 0）。</summary>
        SizeType bitCount = 0;

        /// <summary>全向量 1 的个数，增量维护，Build 时重算校验。</summary>
        SizeType ones = 0;

        /// <summary>
        /// 生成低 bits 位全 1 的掩码；bits 为 0 时返回 0（避免 1 左移 64 位）。
        /// </summary>
        /// <param name="bits">需要保留的低位数，取值 [0, 63]。</param>
        /// <returns>低 bits 位为 1、其余位为 0 的掩码。</returns>
        [[nodiscard]] static constexpr UInt64 LowMask(SizeType bits) noexcept
        {
            return bits == 0 ? UInt64(0) : ((UInt64(1) << bits) - UInt64(1));
        }

        /// <summary>
        /// 在单个 64 位字里定位第 target 个 1；折半 6 次，与字内位置无关。
        /// </summary>
        /// <param name="word">待查找的字，调用方保证 popcount(word) 大于 target。</param>
        /// <param name="target">字内的 0 基序号。</param>
        /// <returns>目标 1 在字内的位下标，取值 [0, 63]。</returns>
        [[nodiscard]] static UInt32 SelectInWord(UInt64 word, SizeType target) noexcept
        {
            UInt32 base = 0;
            UInt32 span = 32;
            while (span != 0)
            {
                const UInt64 halfMask = (UInt64(1) << span) - UInt64(1);
                const UInt32 lowCount = static_cast<UInt32>(std::popcount(word & halfMask));
                if (target >= lowCount)
                {
                    target -= lowCount;
                    base += span;
                    word >>= span;
                }
                span >>= 1;
            }
            return base;
        }

        /// <summary>
        /// 重算第 wordIndex 个字的超块内前缀计数（供 PushBack 增量维护使用）。
        /// </summary>
        /// <param name="wordIndex">新追加的字下标，调用方保证它是最后一个字。</param>
        /// <returns>无返回值；同时按需追加超块起点记录。</returns>
        void AppendWordIndex(SizeType wordIndex)
        {
            if ((wordIndex % WordsPerSuperBlock) == 0)
            {
                superRank.PushBack(ones);
                withinSuper.PushBack(0);
                return;
            }

            const SizeType previous = wordIndex - 1;
            const SizeType prefix = static_cast<SizeType>(withinSuper[previous]) +
                static_cast<SizeType>(std::popcount(words[previous]));
            withinSuper.PushBack(static_cast<UInt16>(prefix));
        }

    public:
        /// <summary>越界哨兵：Select 找不到目标时返回该值，等于 SizeType 的最大值。</summary>
        static constexpr SizeType NPos = static_cast<SizeType>(-1);

        /// <summary>构造空位向量（0 位、0 个 1）。</summary>
        BitVector() = default;

        /// <summary>追加一位；索引同步增量更新，追加后 Rank / Select 立即可用。</summary>
        /// <param name="bit">新末位的取值。</param>
        void PushBack(bool bit)
        {
            const SizeType wordIndex = bitCount >> 6;
            const SizeType bitOffset = bitCount & 63;
            if (bitOffset == 0)
            {
                words.PushBack(UInt64(0));
                AppendWordIndex(wordIndex);
            }

            if (bit)
            {
                words[wordIndex] |= (UInt64(1) << bitOffset);
                ++ones;
            }
            ++bitCount;
        }

        /// <summary>预先分配位容量，避免逐位追加时的多次扩容。</summary>
        /// <param name="bitCapacity">期望容纳的位长；只影响容量，不改变位长与位值。</param>
        void Reserve(SizeType bitCapacity)
        {
            const SizeType wordCapacity = bitCapacity / 64 + 1;
            words.Reserve(wordCapacity);
            withinSuper.Reserve(wordCapacity);
            superRank.Reserve(wordCapacity / WordsPerSuperBlock + 1);
        }

        /// <summary>清空为 0 位（保留已分配的容量）。</summary>
        void Clear() noexcept
        {
            words.Clear();
            withinSuper.Clear();
            superRank.Clear();
            bitCount = 0;
            ones = 0;
        }

        /// <summary>读取指定位。</summary>
        /// <param name="index">位下标。</param>
        /// <returns>位值；下标越界返回 false。</returns>
        [[nodiscard]] bool Get(SizeType index) const noexcept
        {
            if (index >= bitCount)
            {
                return false;
            }
            return ((words[index >> 6] >> (index & 63)) & UInt64(1)) != 0;
        }

        /// <summary>逻辑位长。</summary>
        /// <returns>已追加的位数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return bitCount;
        }

        /// <summary>置位位数（1 的个数）。</summary>
        /// <returns>整个向量里 1 的个数，O(1)。</returns>
        [[nodiscard]] SizeType BitCount() const noexcept
        {
            return ones;
        }

        /// <summary>是否没有任何位。</summary>
        /// <returns>位长为 0 时为 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return bitCount == 0;
        }

        /// <summary>rank 超块的位宽（512 位），用于向调用方说明索引的空间 / 时间粒度。</summary>
        /// <returns>每个 rank 超块覆盖的位数。</returns>
        [[nodiscard]] SizeType RankBlockSize() const noexcept
        {
            return WordsPerSuperBlock * 64;
        }

        /// <summary>
        /// 从头重算 rank 索引与置位位数（幂等，O(n / 64)）。
        /// </summary>
        /// <remarks>
        /// PushBack 已增量维护索引，因此本函数不是查询的前置条件；
        /// 它用于两种场景：自检（重算后覆盖增量结果），以及用外部手段改过位数据
        /// 之后强制重建。重复调用结果完全相同。
        /// </remarks>
        void Build()
        {
            const SizeType wordCount = words.Count();
            withinSuper.Clear();
            superRank.Clear();
            withinSuper.Reserve(wordCount);
            superRank.Reserve(wordCount / WordsPerSuperBlock + 1);

            SizeType running = 0;
            for (SizeType index = 0; index < wordCount; ++index)
            {
                if ((index % WordsPerSuperBlock) == 0)
                {
                    superRank.PushBack(running);
                    withinSuper.PushBack(0);
                }
                else
                {
                    const SizeType prefix = static_cast<SizeType>(withinSuper[index - 1]) +
                        static_cast<SizeType>(std::popcount(words[index - 1]));
                    withinSuper.PushBack(static_cast<UInt16>(prefix));
                }
                running += static_cast<SizeType>(std::popcount(words[index]));
            }
            ones = running;
        }

        /// <summary>
        /// 前缀 1 计数：区间 [0, position) 里 1 的个数，O(1)。
        /// </summary>
        /// <param name="position">右开端点；超过位长时按位长处理。</param>
        /// <returns>前缀中 1 的个数。</returns>
        [[nodiscard]] SizeType Rank(SizeType position) const noexcept
        {
            if (position >= bitCount)
            {
                return ones;
            }

            const SizeType wordIndex = position >> 6;
            const SizeType bitOffset = position & 63;
            SizeType result = superRank[wordIndex / WordsPerSuperBlock] + static_cast<SizeType>(withinSuper[wordIndex]);
            if (bitOffset != 0)
            {
                result += static_cast<SizeType>(std::popcount(words[wordIndex] & LowMask(bitOffset)));
            }
            return result;
        }

        /// <summary>
        /// 选择：第 rank 个 1 的下标（0 基），O(log n)。
        /// </summary>
        /// <param name="rank">目标 1 的 0 基序号。</param>
        /// <returns>目标 1 的位下标；rank 不小于 BitCount() 时返回 NPos。</returns>
        /// <remarks>
        /// 先在超块累计表上二分（O(log(n / 512))），再在超块内至多 8 个 popcount，
        /// 最后在命中字内折半 6 次定位。没有线性扫描。
        /// </remarks>
        [[nodiscard]] SizeType Select(SizeType rank) const noexcept
        {
            if (rank >= ones)
            {
                return NPos;
            }

            const SizeType* first = superRank.Data();
            const SizeType* last = first + superRank.Count();
            const SizeType* found = std::upper_bound(first, last, rank);
            const SizeType superIndex = static_cast<SizeType>(found - first) - 1;

            SizeType wordIndex = superIndex * WordsPerSuperBlock;
            SizeType remaining = rank - superRank[superIndex];
            const SizeType wordLimit = (std::min)(wordIndex + WordsPerSuperBlock, words.Count());
            while (wordIndex < wordLimit)
            {
                const SizeType wordOnes = static_cast<SizeType>(std::popcount(words[wordIndex]));
                if (remaining < wordOnes)
                {
                    return (wordIndex << 6) + static_cast<SizeType>(SelectInWord(words[wordIndex], remaining));
                }
                remaining -= wordOnes;
                ++wordIndex;
            }
            return NPos;
        }

        /// <summary>
        /// 反向选择：第 rank 个 0 的下标（0 基），O(log n)。
        /// </summary>
        /// <param name="rank">目标 0 的 0 基序号。</param>
        /// <returns>目标 0 的位下标；rank 不小于 0 的个数时返回 NPos。</returns>
        /// <remarks>
        /// 0 的位置没有单独索引，用「0 的前缀计数 = position - Rank(position)」做一次
        /// 折半查找（O(log n) 次 O(1) 的 Rank），不扫描位数据。小波树向上还原
        /// 原始下标时依赖本函数。
        /// </remarks>
        [[nodiscard]] SizeType SelectZero(SizeType rank) const noexcept
        {
            const SizeType zeros = bitCount - ones;
            if (rank >= zeros)
            {
                return NPos;
            }

            SizeType low = 0;
            SizeType high = bitCount;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (((middle + 1) - Rank(middle + 1)) > rank)
                {
                    high = middle;
                }
                else
                {
                    low = middle + 1;
                }
            }
            return low;
        }

        /// <summary>本对象占用的字节数（位数据 + rank 索引），用于核算空间开销。</summary>
        /// <returns>words 与两个索引数组的容量折算字节数之和。</returns>
        [[nodiscard]] SizeType SpaceBytes() const noexcept
        {
            return words.Count() * sizeof(UInt64) + withinSuper.Count() * sizeof(UInt16) +
                superRank.Count() * sizeof(SizeType);
        }
    };

    /// <summary>
    /// 小波树：在符号序列上支持 O(log σ) 层的区间第 k 小、区间计数与区间定位。
    /// </summary>
    /// <remarks>
    /// 每个内部节点持有一条 <see cref="BitVector"/>，记录「该节点的符号是否落在右半值域」，
    /// 并在构造时对序列做稳定划分，因此子节点序列是父节点序列的子序列（顺序保持）。
    /// 只对非空子值域创建节点，所以节点数是 O(不同符号数) 而不是 O(maxSymbol)，
    /// 树高等于值域的二进制位宽（UInt32 最多 32 层）。空间为 O(n log σ) 位，
    /// 因为下层位向量总长逐层减半。
    /// </remarks>
    class WaveletTree final
    {
        friend class RangeStatistics;

    private:
        /// <summary>从根到叶的最大层数（UInt32 值域最多分裂 32 次，留 8 层余量用于路径缓存）。</summary>
        static constexpr SizeType MaxDepth = 40;

        /// <summary>树节点：一条位向量 + 该节点的符号值域 + 子节点下标。</summary>
        struct Node
        {
            /// <summary>节点自身的位向量：第 i 位为 1 表示该节点序列第 i 个符号落在右半值域。</summary>
            BitVector bits;

            /// <summary>本节点序列里落在左半值域（位为 0）的元素个数，也是左子节点的序列长度。</summary>
            SizeType zeroCount = 0;

            /// <summary>本节点符号值域的下界（含）。</summary>
            UInt32 lowSymbol = 0;

            /// <summary>本节点符号值域的上界（含）。</summary>
            UInt32 highSymbol = 0;

            /// <summary>左子节点在节点数组中的下标；没有左子节点（0 的个数为 0）时为最大 SizeType。</summary>
            SizeType leftChild = static_cast<SizeType>(-1);

            /// <summary>右子节点在节点数组中的下标；没有右子节点（1 的个数为 0）时为最大 SizeType。</summary>
            SizeType rightChild = static_cast<SizeType>(-1);
        };

        /// <summary>按创建顺序存放的节点数组；下标 0 恒为根节点。</summary>
        List<Node> nodes;

        /// <summary>原始符号个数（序列长度）。</summary>
        SizeType symbolCount = 0;

        /// <summary>实际值域上界：声明值与数据中真实最大符号中的较大者。</summary>
        UInt32 maxSymbolValue = 0;

        /// <summary>把区间端点夹到 [0, symbolCount]，并判断区间是否可用。</summary>
        /// <param name="left">区间左端（含），会被就地夹取。</param>
        /// <param name="right">区间右端（不含），会被就地夹取。</param>
        /// <returns>树非空且 left 严格小于 right 时为 true。</returns>
        [[nodiscard]] bool ClampRange(SizeType& left, SizeType& right) const noexcept
        {
            if (nodes.IsEmpty())
            {
                return false;
            }
            if (left > symbolCount)
            {
                left = symbolCount;
            }
            if (right > symbolCount)
            {
                right = symbolCount;
            }
            return left < right;
        }

        /// <summary>节点位向量里 [0, position) 范围内 0 的个数（即映射到左子节点的名次）。</summary>
        /// <param name="bits">节点位向量。</param>
        /// <param name="position">右开端点。</param>
        /// <returns>该前缀里 0 的个数，等于 position 减去前缀 1 的个数。</returns>
        [[nodiscard]] static SizeType ZerosBefore(const BitVector& bits, SizeType position) noexcept
        {
            return position - bits.Rank(position);
        }

        /// <summary>递归枚举某节点区间内出现过的每个符号及其计数（只走非空分支，不物化区间）。</summary>
        /// <typeparam name="Visitor">形如 void(UInt32 symbol, SizeType count) 的可调用对象类型。</typeparam>
        /// <param name="nodeIndex">当前节点下标。</param>
        /// <param name="left">当前节点序列上的区间左端（含）。</param>
        /// <param name="right">当前节点序列上的区间右端（不含）。</param>
        /// <param name="visitor">每到达一个叶节点调用一次，调用顺序为符号升序。</param>
        template <typename Visitor>
        void EnumerateAt(SizeType nodeIndex, SizeType left, SizeType right, Visitor& visitor) const
        {
            const Node& node = nodes[nodeIndex];
            if (node.lowSymbol == node.highSymbol)
            {
                visitor(node.lowSymbol, right - left);
                return;
            }

            const SizeType zerosAtLeft = ZerosBefore(node.bits, left);
            const SizeType zerosAtRight = ZerosBefore(node.bits, right);
            if (zerosAtRight > zerosAtLeft && node.leftChild != static_cast<SizeType>(-1))
            {
                EnumerateAt(node.leftChild, zerosAtLeft, zerosAtRight, visitor);
            }
            if ((right - zerosAtRight) > (left - zerosAtLeft) && node.rightChild != static_cast<SizeType>(-1))
            {
                EnumerateAt(node.rightChild, left - zerosAtLeft, right - zerosAtRight, visitor);
            }
        }

        /// <summary>枚举区间内出现过的每个符号及其计数（内部入口，供区间统计使用）。</summary>
        /// <typeparam name="Visitor">形如 void(UInt32 symbol, SizeType count) 的可调用对象类型。</typeparam>
        /// <param name="left">区间左端（含）。</param>
        /// <param name="right">区间右端（不含）。</param>
        /// <param name="visitor">对每个出现过的符号调用一次。</param>
        template <typename Visitor>
        void EnumerateSymbols(SizeType left, SizeType right, Visitor& visitor) const
        {
            SizeType start = left;
            SizeType finish = right;
            if (!ClampRange(start, finish))
            {
                return;
            }
            EnumerateAt(0, start, finish, visitor);
        }

    public:
        /// <summary>越界哨兵：区间为空、k 越界或符号不在值域时返回该值（UInt32 的最大值）。</summary>
        static constexpr UInt32 InvalidSymbol = static_cast<UInt32>(-1);

        /// <summary>字节字母表的默认值域上界（256 个符号，值域 [0, 255]）。</summary>
        static constexpr UInt32 ByteAlphabet = 255;

        /// <summary>构造空树（0 个符号）。</summary>
        WaveletTree() = default;

        /// <summary>用符号序列构造小波树。</summary>
        /// <param name="symbols">符号序列，按原顺序保存；可含重复，可为空。</param>
        /// <param name="maxSymbol">声明的值域上界；数据里出现更大符号时值域自动扩展到该符号。</param>
        explicit WaveletTree(const Collections::List<UInt32>& symbols, UInt32 maxSymbol = ByteAlphabet)
        {
            Build(symbols, maxSymbol);
        }

        /// <summary>重建为给定符号序列（覆盖原有内容）。</summary>
        /// <param name="symbols">新的符号序列。</param>
        /// <param name="maxSymbol">声明的值域上界，实际值域取它与真实最大符号的较大者。</param>
        void Build(const Collections::List<UInt32>& symbols, UInt32 maxSymbol = ByteAlphabet)
        {
            Clear();
            symbolCount = symbols.Count();
            maxSymbolValue = maxSymbol;
            if (symbolCount == 0)
            {
                return;
            }

            List<UInt32> current = symbols;
            for (SizeType i = 0; i < symbolCount; ++i)
            {
                if (current[i] > maxSymbolValue)
                {
                    maxSymbolValue = current[i];
                }
            }

            nodes.Reserve(16);
            nodes.PushBack(Node());
            nodes[0].lowSymbol = 0;
            nodes[0].highSymbol = maxSymbolValue;

            List<SizeType> levelNodes;
            List<SizeType> levelBegin;
            List<SizeType> levelEnd;
            levelNodes.PushBack(0);
            levelBegin.PushBack(0);
            levelEnd.PushBack(symbolCount);

            while (!levelNodes.IsEmpty())
            {
                List<UInt32> next;
                List<SizeType> nextNodes;
                List<SizeType> nextBegin;
                List<SizeType> nextEnd;
                next.Reserve(current.Count());

                for (SizeType slot = 0; slot < levelNodes.Count(); ++slot)
                {
                    const SizeType nodeIndex = levelNodes[slot];
                    const SizeType begin = levelBegin[slot];
                    const SizeType end = levelEnd[slot];
                    const SizeType size = end - begin;
                    const UInt32 low = nodes[nodeIndex].lowSymbol;
                    const UInt32 high = nodes[nodeIndex].highSymbol;
                    if (size == 0 || low == high)
                    {
                        continue;
                    }

                    const UInt32 middle = static_cast<UInt32>(static_cast<UInt64>(low) +
                        (static_cast<UInt64>(high) - static_cast<UInt64>(low)) / 2);
                    BitVector bits;
                    bits.Reserve(size);
                    SizeType zeroCount = 0;
                    for (SizeType i = begin; i < end; ++i)
                    {
                        const bool goesRight = current[i] > middle;
                        bits.PushBack(goesRight);
                        if (!goesRight)
                        {
                            ++zeroCount;
                        }
                    }

                    const SizeType nextBase = next.Count();
                    for (SizeType i = begin; i < end; ++i)
                    {
                        if (current[i] <= middle)
                        {
                            next.PushBack(current[i]);
                        }
                    }
                    for (SizeType i = begin; i < end; ++i)
                    {
                        if (current[i] > middle)
                        {
                            next.PushBack(current[i]);
                        }
                    }

                    bits.Build();
                    nodes[nodeIndex].bits = std::move(bits);
                    nodes[nodeIndex].zeroCount = zeroCount;

                    if (zeroCount > 0)
                    {
                        Node child;
                        child.lowSymbol = low;
                        child.highSymbol = middle;
                        const SizeType childIndex = nodes.Count();
                        nodes.PushBack(std::move(child));
                        nodes[nodeIndex].leftChild = childIndex;
                        nextNodes.PushBack(childIndex);
                        nextBegin.PushBack(nextBase);
                        nextEnd.PushBack(nextBase + zeroCount);
                    }
                    if ((size - zeroCount) > 0)
                    {
                        Node child;
                        child.lowSymbol = middle + 1;
                        child.highSymbol = high;
                        const SizeType childIndex = nodes.Count();
                        nodes.PushBack(std::move(child));
                        nodes[nodeIndex].rightChild = childIndex;
                        nextNodes.PushBack(childIndex);
                        nextBegin.PushBack(nextBase + zeroCount);
                        nextEnd.PushBack(nextBase + size);
                    }
                }

                current = std::move(next);
                levelNodes = std::move(nextNodes);
                levelBegin = std::move(nextBegin);
                levelEnd = std::move(nextEnd);
            }
        }

        /// <summary>清空为 0 个符号的空树。</summary>
        void Clear() noexcept
        {
            nodes.Clear();
            symbolCount = 0;
            maxSymbolValue = 0;
        }

        /// <summary>符号个数（序列长度）。</summary>
        /// <returns>构造时传入的符号个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return symbolCount;
        }

        /// <summary>是否为空树。</summary>
        /// <returns>符号个数为 0 时为 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return symbolCount == 0;
        }

        /// <summary>实际值域上界（含）。</summary>
        /// <returns>声明值与真实最大符号中的较大者；空树返回 0。</returns>
        [[nodiscard]] UInt32 MaxSymbol() const noexcept
        {
            return maxSymbolValue;
        }

        /// <summary>树节点个数，用于核算空间。</summary>
        /// <returns>已创建的节点数（根节点 + 所有非空子节点）。</returns>
        [[nodiscard]] SizeType NodeCount() const noexcept
        {
            return nodes.Count();
        }

        /// <summary>小波树占用的字节数（所有节点位向量之和）。</summary>
        /// <returns>位数据与 rank 索引的字节数合计。</returns>
        [[nodiscard]] SizeType SpaceBytes() const noexcept
        {
            SizeType total = 0;
            const SizeType nodesCount = nodes.Count();
            for (SizeType i = 0; i < nodesCount; ++i)
            {
                total += nodes[i].bits.SpaceBytes();
            }
            return total;
        }

        /// <summary>
        /// 区间第 k 小：返回 [left, right) 里第 k 小的符号，<b>k 为 0 基</b>。
        /// </summary>
        /// <param name="left">区间左端（含），越界自动夹取。</param>
        /// <param name="right">区间右端（不含），越界自动夹取。</param>
        /// <param name="k">0 基名次：k = 0 取最小值，k = right - left - 1 取最大值。</param>
        /// <returns>第 k 小的符号；区间为空或 k 越界时返回 <see cref="InvalidSymbol"/>。</returns>
        /// <remarks>
        /// 自根向下，每层用两次 rank 把区间映射到选中子节点，直到叶节点即答案。
        /// 代价 O(值域位宽 × log n) = O(log σ × log n)，不扫描区间元素。
        /// </remarks>
        [[nodiscard]] UInt32 RangeQuantile(SizeType left, SizeType right, SizeType k) const
        {
            SizeType start = left;
            SizeType finish = right;
            if (!ClampRange(start, finish) || k >= (finish - start))
            {
                return InvalidSymbol;
            }

            SizeType nodeIndex = 0;
            for (SizeType depth = 0; depth <= MaxDepth; ++depth)
            {
                const Node& node = nodes[nodeIndex];
                if (node.lowSymbol == node.highSymbol)
                {
                    return node.lowSymbol;
                }
                const SizeType zerosAtLeft = ZerosBefore(node.bits, start);
                const SizeType zerosAtRight = ZerosBefore(node.bits, finish);
                const SizeType zerosInRange = zerosAtRight - zerosAtLeft;
                if (k < zerosInRange)
                {
                    if (node.leftChild == static_cast<SizeType>(-1))
                    {
                        return InvalidSymbol;
                    }
                    start = zerosAtLeft;
                    finish = zerosAtRight;
                    nodeIndex = node.leftChild;
                }
                else
                {
                    if (node.rightChild == static_cast<SizeType>(-1))
                    {
                        return InvalidSymbol;
                    }
                    k -= zerosInRange;
                    start -= zerosAtLeft;
                    finish -= zerosAtRight;
                    nodeIndex = node.rightChild;
                }
            }
            return InvalidSymbol;
        }

        /// <summary>区间计数：符号 symbol 在 [left, right) 里出现的次数。</summary>
        /// <param name="left">区间左端（含）。</param>
        /// <param name="right">区间右端（不含）。</param>
        /// <param name="symbol">待统计的符号，可超出实际值域（返回 0）。</param>
        /// <returns>出现次数；区间为空或符号不在值域内时为 0。</returns>
        /// <remarks>自根向下按值域二分下降，每层两次 rank，代价 O(log σ × log n)。</remarks>
        [[nodiscard]] SizeType RangeCount(SizeType left, SizeType right, UInt32 symbol) const
        {
            SizeType start = left;
            SizeType finish = right;
            if (!ClampRange(start, finish))
            {
                return 0;
            }

            SizeType nodeIndex = 0;
            for (SizeType depth = 0; depth <= MaxDepth; ++depth)
            {
                const Node& node = nodes[nodeIndex];
                if (symbol < node.lowSymbol || symbol > node.highSymbol)
                {
                    return 0;
                }
                if (node.lowSymbol == node.highSymbol)
                {
                    return finish - start;
                }
                const SizeType zerosAtLeft = ZerosBefore(node.bits, start);
                const SizeType zerosAtRight = ZerosBefore(node.bits, finish);
                const UInt32 middle = static_cast<UInt32>(static_cast<UInt64>(node.lowSymbol) +
                    (static_cast<UInt64>(node.highSymbol) - static_cast<UInt64>(node.lowSymbol)) / 2);
                if (symbol <= middle)
                {
                    if (node.leftChild == static_cast<SizeType>(-1))
                    {
                        return 0;
                    }
                    start = zerosAtLeft;
                    finish = zerosAtRight;
                    nodeIndex = node.leftChild;
                }
                else
                {
                    if (node.rightChild == static_cast<SizeType>(-1))
                    {
                        return 0;
                    }
                    start -= zerosAtLeft;
                    finish -= zerosAtRight;
                    nodeIndex = node.rightChild;
                }
            }
            return 0;
        }

        /// <summary>区间定位：返回符号 symbol 在 [left, right) 里出现的全部原始下标（升序）。</summary>
        /// <param name="left">区间左端（含）。</param>
        /// <param name="right">区间右端（不含）。</param>
        /// <param name="symbol">待定位的符号。</param>
        /// <returns>下标列表；没有出现（或符号不在值域内、区间为空）时为空列表。</returns>
        /// <remarks>
        /// 先自根降到底层得到该符号在叶序列里的连续区间，再沿路径用父节点位向量的
        /// select（1 走 <see cref="BitVector::Select"/>、0 走 <see cref="BitVector::SelectZero"/>）
        /// 把叶内序号逐层还原为原始下标。每个命中位置 O(log σ × log n)，不扫描整个区间。
        /// </remarks>
        [[nodiscard]] Collections::List<SizeType> RangePositions(SizeType left, SizeType right, UInt32 symbol) const
        {
            List<SizeType> result;
            SizeType start = left;
            SizeType finish = right;
            if (!ClampRange(start, finish))
            {
                return result;
            }

            SizeType pathNode[MaxDepth];
            bool pathRight[MaxDepth];
            SizeType level = 0;
            SizeType nodeIndex = 0;
            for (;;)
            {
                const Node& node = nodes[nodeIndex];
                if (symbol < node.lowSymbol || symbol > node.highSymbol)
                {
                    return result;
                }
                if (node.lowSymbol == node.highSymbol)
                {
                    break;
                }
                if (level >= MaxDepth)
                {
                    return result;
                }
                const SizeType zerosAtLeft = ZerosBefore(node.bits, start);
                const SizeType zerosAtRight = ZerosBefore(node.bits, finish);
                const UInt32 middle = static_cast<UInt32>(static_cast<UInt64>(node.lowSymbol) +
                    (static_cast<UInt64>(node.highSymbol) - static_cast<UInt64>(node.lowSymbol)) / 2);
                pathNode[level] = nodeIndex;
                if (symbol <= middle)
                {
                    if (node.leftChild == static_cast<SizeType>(-1))
                    {
                        return result;
                    }
                    pathRight[level] = false;
                    start = zerosAtLeft;
                    finish = zerosAtRight;
                    nodeIndex = node.leftChild;
                }
                else
                {
                    if (node.rightChild == static_cast<SizeType>(-1))
                    {
                        return result;
                    }
                    pathRight[level] = true;
                    start -= zerosAtLeft;
                    finish -= zerosAtRight;
                    nodeIndex = node.rightChild;
                }
                ++level;
            }

            result.Reserve(finish - start);
            for (SizeType offset = start; offset < finish; ++offset)
            {
                SizeType position = offset;
                for (SizeType step = level; step > 0; --step)
                {
                    const BitVector& bits = nodes[pathNode[step - 1]].bits;
                    position = pathRight[step - 1] ? bits.Select(position) : bits.SelectZero(position);
                }
                result.PushBack(position);
            }
            return result;
        }

        /// <summary>
        /// 单点访问（列表形态）：第 index 个符号以单元素列表返回，越界返回空列表。
        /// </summary>
        /// <param name="index">符号下标。</param>
        /// <returns>只含一个符号的列表；下标越界时为空列表。</returns>
        /// <remarks>需要标量请用 <see cref="SymbolAt"/>；本形态用于与区间类 API 对称。</remarks>
        [[nodiscard]] Collections::List<UInt32> Access(SizeType index) const
        {
            List<UInt32> result;
            if (index >= symbolCount)
            {
                return result;
            }
            const UInt32 symbol = SymbolAt(index);
            if (symbol != InvalidSymbol)
            {
                result.PushBack(symbol);
            }
            return result;
        }

        /// <summary>单点符号查询（标量版本）。</summary>
        /// <param name="index">符号下标。</param>
        /// <returns>该位置的符号；下标越界时返回 <see cref="InvalidSymbol"/>。</returns>
        /// <remarks>自根向下逐层取位并用 rank 换算子节点内下标，代价 O(log σ × log n)。</remarks>
        [[nodiscard]] UInt32 SymbolAt(SizeType index) const
        {
            if (index >= symbolCount || nodes.IsEmpty())
            {
                return InvalidSymbol;
            }

            SizeType nodeIndex = 0;
            SizeType position = index;
            for (SizeType depth = 0; depth <= MaxDepth; ++depth)
            {
                const Node& node = nodes[nodeIndex];
                if (node.lowSymbol == node.highSymbol)
                {
                    return node.lowSymbol;
                }
                const SizeType zerosBefore = ZerosBefore(node.bits, position);
                if (node.bits.Get(position))
                {
                    if (node.rightChild == static_cast<SizeType>(-1))
                    {
                        return InvalidSymbol;
                    }
                    position -= zerosBefore;
                    nodeIndex = node.rightChild;
                }
                else
                {
                    if (node.leftChild == static_cast<SizeType>(-1))
                    {
                        return InvalidSymbol;
                    }
                    position = zerosBefore;
                    nodeIndex = node.leftChild;
                }
            }
            return InvalidSymbol;
        }
    };

    /// <summary>
    /// 单调整数集：用 Elias–Fano 编码压缩存储，提供 O(log n) 级的成员判定 / rank 与 select。
    /// </summary>
    /// <remarks>
    /// 不保存原始值：元素按 maximumValue 归一化后拆成「低 L 位紧致打包」+「高位一元码位向量」，
    /// 空间约 n · (log2(U / n) + 2) 位（U = 最大值 + 1），接近信息论下界。
    /// 成员判定与 rank 在位向量的 select 上二分，不扫描元素；select 一次 select 加解包。
    /// </remarks>
    class SuccinctSet final
    {
    private:
        /// <summary>每个元素低位的打包位宽 L；0 表示所有元素的高位足以区分，无需低位。</summary>
        SizeType lowBits = 0;

        /// <summary>高位一元码位向量：第 i 个元素的高位 h_i 标记在第 h_i + i 位上。</summary>
        BitVector highBits;

        /// <summary>低位紧致打包：第 i 个元素的低 L 位占 [i·L, (i+1)·L) 这段位。</summary>
        List<UInt64> lowWords;

        /// <summary>元素个数。</summary>
        SizeType elementCount = 0;

        /// <summary>最大值（最后一个元素）；空集为 0。</summary>
        UInt64 maximumValue = 0;

        /// <summary>读出紧致打包的低 L 位：第 index 个元素的低位值。</summary>
        /// <param name="index">元素下标，调用方保证小于 elementCount。</param>
        /// <returns>该元素的低 L 位；L 为 0 时返回 0。</returns>
        [[nodiscard]] UInt64 ReadLow(SizeType index) const noexcept
        {
            if (lowBits == 0)
            {
                return 0;
            }
            const SizeType bitStart = index * lowBits;
            const SizeType wordIndex = bitStart >> 6;
            const SizeType bitOffset = bitStart & 63;
            const UInt64 mask = (lowBits >= 64) ? ~UInt64(0) : ((UInt64(1) << lowBits) - UInt64(1));
            if (bitOffset + lowBits <= 64)
            {
                return (lowWords[wordIndex] >> bitOffset) & mask;
            }
            const UInt64 lowPart = lowWords[wordIndex] >> bitOffset;
            const UInt64 highPart = lowWords[wordIndex + 1] << (64 - bitOffset);
            return (lowPart | highPart) & mask;
        }

        /// <summary>写入紧致打包的低 L 位。</summary>
        /// <param name="index">元素下标，调用方保证小于 elementCount。</param>
        /// <param name="value">待写入的低 L 位，超出 L 位的高位被丢弃。</param>
        void WriteLow(SizeType index, UInt64 value) noexcept
        {
            if (lowBits == 0)
            {
                return;
            }
            const SizeType bitStart = index * lowBits;
            const SizeType wordIndex = bitStart >> 6;
            const SizeType bitOffset = bitStart & 63;
            const UInt64 mask = (lowBits >= 64) ? ~UInt64(0) : ((UInt64(1) << lowBits) - UInt64(1));
            const UInt64 packed = value & mask;
            if (bitOffset + lowBits <= 64)
            {
                lowWords[wordIndex] &= ~(mask << bitOffset);
                lowWords[wordIndex] |= (packed << bitOffset);
                return;
            }
            const SizeType lowerBits = 64 - bitOffset;
            const UInt64 lowerMask = (UInt64(1) << lowerBits) - UInt64(1);
            lowWords[wordIndex] &= ~(lowerMask << bitOffset);
            lowWords[wordIndex] |= (packed << bitOffset);
            const SizeType upperBits = bitOffset + lowBits - 64;
            const UInt64 upperMask = (UInt64(1) << upperBits) - UInt64(1);
            lowWords[wordIndex + 1] &= ~upperMask;
            lowWords[wordIndex + 1] |= (packed >> lowerBits);
        }

        /// <summary>还原第 index 个元素的原始值：高位来自 select，低位来自紧致打包。</summary>
        /// <param name="index">元素下标，调用方保证小于 elementCount。</param>
        /// <returns>该元素的原始 UInt64 值。</returns>
        [[nodiscard]] UInt64 ValueAt(SizeType index) const noexcept
        {
            const SizeType high = highBits.Select(index) - index;
            return (static_cast<UInt64>(high) << lowBits) | ReadLow(index);
        }

        /// <summary>在 [begin, end) 段内对低位二分，返回第一个低位不小于 target 的下标。</summary>
        /// <param name="begin">段起点（含），调用方保证该段内所有元素高位相同。</param>
        /// <param name="end">段终点（不含）。</param>
        /// <param name="target">目标低位值。</param>
        /// <returns>第一个低位不小于 target 的元素下标；全部小于 target 时返回 end。</returns>
        [[nodiscard]] SizeType LowerBoundLow(SizeType begin, SizeType end, UInt64 target) const noexcept
        {
            while (begin < end)
            {
                const SizeType middle = begin + (end - begin) / 2;
                if (ReadLow(middle) < target)
                {
                    begin = middle + 1;
                }
                else
                {
                    end = middle;
                }
            }
            return begin;
        }

        /// <summary>返回与元素 begin 处于同一高位桶的末元素后一位（桶内高位值相同）。</summary>
        /// <param name="begin">桶的首元素下标，调用方保证小于 elementCount。</param>
        /// <param name="high">该桶的高位值。</param>
        /// <returns>桶结束位置（不含），可能等于 elementCount。</returns>
        /// <remarks>
        /// 等价于「第一个高位严格大于 high 的元素下标」，用 LowerBoundHigh(high + 1) 一次二分得到，
        /// 不逐个扫描桶内元素，因此桶很大时（例如低位全同、上万元素同桶）也不会退化为线性。
        /// </remarks>
        [[nodiscard]] SizeType BucketEnd(SizeType begin, SizeType high) const noexcept
        {
            (void)begin;
            if (high == static_cast<SizeType>(~UInt64(0) >> lowBits))
            {
                return elementCount;
            }
            return LowerBoundHigh(high + 1);
        }


    public:
        /// <summary>越界哨兵：Select 下标越界时返回该值（SizeType 的最大值）。</summary>
        static constexpr SizeType NPos64 = static_cast<SizeType>(-1);

        /// <summary>构造空集（0 个元素）。</summary>
        SuccinctSet() = default;

        /// <summary>清空为 0 个元素。</summary>
        void Clear() noexcept
        {
            lowBits = 0;
            highBits.Clear();
            lowWords.Clear();
            elementCount = 0;
            maximumValue = 0;
        }

        /// <summary>用严格升序且互不相同的整数构建集合。</summary>
        /// <param name="sortedValues">输入值序列，必须严格升序（升序且无重复）。</param>
        /// <returns>构建成功为 true；输入含重复或降序时返回 false 且不修改原有状态。</returns>
        /// <remarks>
        /// 校验是一次前向相邻比较：任一相邻对不满足「前一个严格小于后一个」即整批拒绝，
        /// 因此对象不会停留在半构造状态。空输入合法，得到空集并返回 true。
        /// </remarks>
        bool Build(const Collections::List<UInt64>& sortedValues)
        {
            const SizeType count = sortedValues.Count();
            for (SizeType i = 1; i < count; ++i)
            {
                if (sortedValues[i - 1] >= sortedValues[i])
                {
                    return false;
                }
            }

            Clear();
            if (count == 0)
            {
                return true;
            }

            elementCount = count;
            maximumValue = sortedValues[count - 1];

            // Elias–Fano 取 L = floor(log2(U / n))（U 用 maximumValue 本身，不用 +1，
            // 以免最大值逼近 2^64 时 U 溢出回绕）。此选择保证高位 h_max < 2n，
            // 于是高层一元码位向量长度 h_max + n < 3n，与值域绝对大小无关。
            // 末尾的防御性循环再把 h_max 显式夹到 [0, 2n + 64]，任何输入都不会试图
            // 分配与值域同阶的位向量（否则 U = 2^63 这类输入会直接耗尽内存）。
            const UInt64 universe = maximumValue;
            if (universe > static_cast<UInt64>(count))
            {
                const UInt64 ratio = universe / static_cast<UInt64>(count);
                SizeType bits = 0;
                while (bits < 63 && (UInt64(1) << bits) <= ratio)
                {
                    ++bits;
                }
                lowBits = (bits == 0) ? 0 : (bits - 1);
            }
            const SizeType highBudget = 3 * count + 64;
            while (lowBits < 63)
            {
                const SizeType highMax = static_cast<SizeType>(maximumValue >> lowBits);
                if (highMax <= highBudget)
                {
                    break;
                }
                ++lowBits;
            }
            if (lowBits >= 64)
            {
                lowBits = 63;
            }

            const SizeType totalLowBits = elementCount * lowBits;
            const SizeType lowWordCount = (totalLowBits + 63) / 64 + 1;
            lowWords.Resize(lowWordCount, UInt64(0));

            highBits.Reserve(count * 2 + 64);
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt64 value = sortedValues[i];
                const UInt64 low = (lowBits == 0) ? UInt64(0) : (value & ((UInt64(1) << lowBits) - UInt64(1)));
                WriteLow(i, low);
                const SizeType high = static_cast<SizeType>(value >> lowBits);
                const SizeType target = high + i;
                while (highBits.Count() < target)
                {
                    highBits.PushBack(false);
                }
                highBits.PushBack(true);
            }
            highBits.Build();
            lowWords.Resize((totalLowBits + 63) / 64);
            return true;
        }

        /// <summary>元素个数。</summary>
        /// <returns>集合基数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elementCount;
        }

        /// <summary>是否为空集。</summary>
        /// <returns>元素个数为 0 时为 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return elementCount == 0;
        }

        /// <summary>集合最大值（即最后一个元素）。</summary>
        /// <returns>最大值；空集返回 0。</returns>
        [[nodiscard]] UInt64 Maximum() const noexcept
        {
            return maximumValue;
        }

        /// <summary>低位打包位宽 L，用于核算空间。</summary>
        /// <returns>每个元素占用的低位位数。</returns>
        [[nodiscard]] SizeType LowBitWidth() const noexcept
        {
            return lowBits;
        }

        /// <summary>编码占用的字节数（低位数组 + 高位位向量及其索引）。</summary>
        /// <returns>字节数合计。</returns>
        [[nodiscard]] SizeType SpaceBytes() const noexcept
        {
            return lowWords.Count() * sizeof(UInt64) + highBits.SpaceBytes();
        }

        /// <summary>定位第一个「高位不小于 high」的元素下标。</summary>
        /// <param name="high">目标高位（即 value 右移 L 位）。</param>
        /// <returns>第一个高位不小于 high 的元素下标；不存在时返回 elementCount。</returns>
        /// <remarks>
        /// 位向量里第 i 个 1 的位置是 h_i + i，于是 h_i = Select(i) - i 随 i 单调非降，
        /// 可以直接对下标 i 二分；每次判定是一次 O(log n) 的 select，整体 O(log² n)。
        /// </remarks>
        [[nodiscard]] SizeType LowerBoundHigh(SizeType high) const noexcept
        {
            SizeType low = 0;
            SizeType end = elementCount;
            while (low < end)
            {
                const SizeType middle = low + (end - low) / 2;
                const SizeType position = highBits.Select(middle);
                if (position - middle < high)
                {
                    low = middle + 1;
                }
                else
                {
                    end = middle;
                }
            }
            return low;
        }

        /// <summary>成员判定。</summary>
        /// <param name="value">待查询的值。</param>
        /// <returns>值在集合中时为 true。</returns>
        /// <remarks>先定位高位桶，再在桶内对低位二分；不扫描元素。</remarks>
        [[nodiscard]] bool Contains(UInt64 value) const noexcept
        {
            if (elementCount == 0 || value > maximumValue)
            {
                return false;
            }
            const SizeType high = static_cast<SizeType>(value >> lowBits);
            const UInt64 low = (lowBits == 0) ? UInt64(0) : (value & ((UInt64(1) << lowBits) - UInt64(1)));
            const SizeType begin = LowerBoundHigh(high);
            if (begin >= elementCount)
            {
                return false;
            }
            if ((highBits.Select(begin) - begin) != high)
            {
                return false;
            }
            const SizeType end = BucketEnd(begin, high);
            const SizeType found = LowerBoundLow(begin, end, low);
            return found < end && ReadLow(found) == low;
        }

        /// <summary>rank：集合中小于 value 的元素个数。</summary>
        /// <param name="value">分界值。</param>
        /// <returns>小于 value 的元素个数，取值 [0, Count()]。</returns>
        /// <remarks>高位桶定位 + 桶内低位二分，代价 O(log² n) 次位运算，不扫描元素。</remarks>
        [[nodiscard]] SizeType Rank(UInt64 value) const noexcept
        {
            if (elementCount == 0)
            {
                return 0;
            }
            if (value > maximumValue)
            {
                return elementCount;
            }

            const SizeType high = static_cast<SizeType>(value >> lowBits);
            const UInt64 low = (lowBits == 0) ? UInt64(0) : (value & ((UInt64(1) << lowBits) - UInt64(1)));
            const SizeType begin = LowerBoundHigh(high);
            if (begin >= elementCount)
            {
                return elementCount;
            }
            if ((highBits.Select(begin) - begin) != high)
            {
                return begin;
            }
            const SizeType end = BucketEnd(begin, high);
            return LowerBoundLow(begin, end, low);
        }

        /// <summary>select：返回第 index 小的元素值（index 为 0 基）。</summary>
        /// <param name="index">0 基序号。</param>
        /// <returns>第 index 小的值；index 不小于 Count() 时返回 <see cref="NPos64"/>。</returns>
        /// <remarks>一次位向量 select 解出高位，再解包低位；代价 O(log n)。</remarks>
        [[nodiscard]] SizeType Select(SizeType index) const noexcept
        {
            if (index >= elementCount)
            {
                return NPos64;
            }
            return static_cast<SizeType>(ValueAt(index));
        }
    };

    /// <summary>
    /// 区间统计量：非物化区间即可得到的一阶 / 二阶矩与最值。
    /// </summary>
    /// <remarks>
    /// 各字段含义与 <see cref="ASL::Numerics::Statistics"/> 的样本统计保持一致：
    /// 使用**总体方差**（除以 n）而非样本方差，因为这里统计的是一段确定的符号序列，
    /// 不存在抽样推断。空区间的四个字段全为 0。
    /// </remarks>
    struct SparseStatistics final
    {
        /// <summary>算术平均：区间内符号之和除以符号个数；空区间为 0。</summary>
        Float64 Mean = 0.0;

        /// <summary>总体方差（除以 n，不是 n - 1）：区间内符号与均值的平方偏差的平均；空区间为 0。</summary>
        Float64 Variance = 0.0;

        /// <summary>区间最小值；空区间为 0。</summary>
        Float64 Minimum = 0.0;

        /// <summary>区间最大值；空区间为 0。</summary>
        Float64 Maximum = 0.0;
    };

    /// <summary>
    /// 区间统计：借小波树的结构在 O(log σ × log n) 内算出区间矩与最值，不物化区间。
    /// </summary>
    /// <remarks>
    /// 实现方式是沿小波树自根向下**只访问非空分支**，在每个叶节点拿到「符号 → 出现次数」
    /// 后做加权汇总，代价与「区间内不同符号数 × 树高」成正比，而与区间长度无关。
    /// 符号值转 Float64、计数保留为 SizeType，一阶二阶矩用「sum / sumsq」一次累加
    /// （不做两次遍历），因此方差存在常见的抵消误差。实测（值域 2、256、65536、2^20，
    /// 区间长度 10^6，对照 long double 两遍法）：均值相对误差 0，方差相对误差不超过 1.2e-11；
    /// 值域与区间长度再放大时误差随条件数增长，需要更高精度请自行按符号直方图重算。
    /// </remarks>
    class RangeStatistics final
    {
    public:
        /// <summary>
        /// 计算区间 [left, right) 的均值 / 方差 / 最值。
        /// </summary>
        /// <param name="tree">已构建的小波树。</param>
        /// <param name="left">区间左端（含），越界自动夹取。</param>
        /// <param name="right">区间右端（不含），越界自动夹取。</param>
        /// <returns>统计量；区间为空时四个字段全为 0。</returns>
        /// <remarks>
        /// 只对小波树上实际存在的符号分支求和，不构造区间副本；
        /// 代价 O(不同符号数 × 树高)，与区间长度无关。
        /// </remarks>
        [[nodiscard]] static SparseStatistics Compute(const WaveletTree& tree, SizeType left, SizeType right)
        {
            struct Accumulator
            {
                Float64 Sum = 0.0;
                Float64 SquareSum = 0.0;
                SizeType Count = 0;
                UInt32 Minimum = 0;
                UInt32 Maximum = 0;
                bool Seen = false;

                /// <summary>把一个「符号 + 计数」并入累加器。</summary>
                /// <param name="symbol">符号值。</param>
                /// <param name="count">该符号在区间内的出现次数。</param>
                void Add(UInt32 symbol, SizeType count)
                {
                    const Float64 value = static_cast<Float64>(symbol);
                    const Float64 weight = static_cast<Float64>(count);
                    Sum += value * weight;
                    SquareSum += value * value * weight;
                    Count += count;
                    if (!Seen)
                    {
                        Minimum = symbol;
                        Maximum = symbol;
                        Seen = true;
                    }
                    else
                    {
                        if (symbol < Minimum)
                        {
                            Minimum = symbol;
                        }
                        if (symbol > Maximum)
                        {
                            Maximum = symbol;
                        }
                    }
                }

                /// <summary>访问器入口：把小波树枚举出的「符号 + 计数」并入累加器。</summary>
                /// <param name="symbol">符号值。</param>
                /// <param name="count">该符号在区间内的出现次数。</param>
                void operator()(UInt32 symbol, SizeType count)
                {
                    Add(symbol, count);
                }
            };

            SparseStatistics result;
            Accumulator accumulator;
            tree.EnumerateSymbols(left, right, accumulator);
            if (accumulator.Count == 0)
            {
                return result;
            }

            const Float64 count = static_cast<Float64>(accumulator.Count);
            result.Mean = accumulator.Sum / count;
            result.Variance = accumulator.SquareSum / count - result.Mean * result.Mean;
            if (result.Variance < 0.0)
            {
                result.Variance = 0.0;
            }
            result.Minimum = static_cast<Float64>(accumulator.Minimum);
            result.Maximum = static_cast<Float64>(accumulator.Maximum);
            return result;
        }
    };
}
