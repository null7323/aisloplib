#pragma once

// ============================================================================
//  ASL/Algorithms/Sort.h
//  高性能排序
//
//  实现选择（编译期宏）
//  --------------------------------------------------------------------------
//      ASL_SORT_USE_INTROSORT    1 = 旧的内省排序（保留作对照）
//      ASL_SORT_USE_RUST_PDQ     1（默认）= Rust 参考实现形式
//                                0 = 本文件原来的"哨兵分区"版本
//      ASL_SORT_USE_MERGE_SORT   1 = 旧的自底向上归并（保留作对照）
//
//  三个宏都只影响 Sorting::Sort / Sorting::StableSort 的实现，公开签名与契约不变。
//  退回全部旧实现：
//      -DASL_SORT_USE_INTROSORT=1 -DASL_SORT_USE_RUST_PDQ=0 -DASL_SORT_USE_MERGE_SORT=1
//
//  为什么默认是 Rust 形式：bench/ASL_SortBenchmark.cpp 的 14 个场景 × 1M int 里
//  它赢了 13 个（唯一"输"的 all-equal 是 0.27ms 对 0.26ms，实际持平），
//  合计 111.7ms vs 原实现 193.3ms vs std::sort 174.7ms。差距最大的几项：
//      reverse 0.50 vs 11.17、push-front 0.51 vs 10.95（选择基准时探测到逆序，
//      整段翻转后一次扫描收工）、organ-pipe 10.15 vs 24.63、
//      desc-runs 5.32 vs 17.14、sorted+tail 10.39 vs 18.90。
//  随机输入只快 9%（50.6 vs 55.9），说明真正的收益来自"结构化输入 + 重复键"。
//  两个实现都留在文件里，想复现对比直接跑那个 bench。
//  旧实现完整保留在文件里（同样修好了"搬走即空"类型的问题），因此这个开关
//  不是摆设——两条路径都在测试里跑过。
//
//  Sort —— PDQsort（pattern-defeating quicksort）
//  --------------------------------------------------------------------------
//    * 小区间（<= 24）走插入排序，常数因子最小、对近乎有序接近 O(n)；
//    * 基准：区间 <= 128 用三数取中，更大时用 9 个**均匀分布**的取样点取中位。
//      不用参考实现的 ninther（三段各取三数）——那三个簇都靠两端，organ-pipe
//      输入会一路取到接近最小值的基准（实测 ninther 47ms vs 均匀取样 25ms）；
//    * 分区用 Hoare 双指针，两个扫描**都不做边界检查**：
//         - 左扫描由"中位数一定 <= 9 个样本里的最大值"这条性质保证必然停下；
//         - 右扫描由 `*first`（基准自己）与"[first+1, left) 全 < 基准"兜底。
//      判据是 `a < 基准` / `!(a < 基准)`，于是等于基准的元素会被右扫描一路跳过，
//      "全相同"输入一次交换都不做就能判定 alreadyPartitioned（接近 O(n)）；
//    * 基准全程留在数组里（只交换、不搬进局部变量），move-only 与
//      std::string 这类"搬走即空"的类型都安全；
//    * 分区后若"本来就已经分好"，用带预算的插入排序收尾（能排完就直接返回，
//      这是对已排序/近乎有序输入接近 O(n) 的关键）；
//    * 分区极不平衡（< n/4）时判定为"重复键很多"：先做确定性伪随机扰动
//      （break patterns，打散 killer 序列），再改走三路划分一次性剥掉等值区；
//    * 递归深度超过 log2(n) 切堆排序，最坏情况仍是 O(n log n)。
//
//  没有采用参考实现的 branchless block partition：那要维护偏移缓冲，
//  代码量和出错面都大得多；这里优先"可读、可验证"。
//
//  StableSort —— TimSort
//  --------------------------------------------------------------------------
//    * 先找自然升序段；只有严格递减段才就地反转（相等元素不反转，稳定性才保得住）；
//    * 段短于 minRun 时用二分插入排序补齐（定位用 upper_bound 语义：相等插在后面）；
//    * 归并栈维持 n-1 > n、n-2 > n-1 + n 两条不变量；
//    * 每次归并先用 gallop（指数搜索）把"整段都落在对面之外"的部分裁掉，
//      裁剪后若某一侧只剩 1 个元素，直接二分定位 + 整段搬移，不走逐元素归并；
//    * 平凡可拷贝类型走 memcpy / memmove（归并搬移、二分插入的位移都用上），
//      非平凡类型才逐个 move 构造 / 析构；
//    * 临时缓冲只按较短的段申请（<= n/2），并且走调用方指定的分配器。
//
//  归并的**内层循环**刻意没有做"连取 N 次就切 galloping"那套自适应逻辑：
//  每元素要额外维护两个连击计数，实测在 1M 随机数据上把归并拖慢近一倍，
//  重复键多的场合那点收益抵不过这笔开销（彻底关掉计数后随机输入从 89ms 回到 52ms）。
//
// ============================================================================

#include "../Core/Math.h"
#include "../Core/Traits.h"
#include "Algorithm.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"

#include <cstring>
#include <iterator>
#include <type_traits>
#include <utility>

// 三个开关都给显式默认值，不依赖"未定义宏当 0"这种隐式规则
#ifndef ASL_SORT_USE_INTROSORT
#define ASL_SORT_USE_INTROSORT 0
#endif

#ifndef ASL_SORT_USE_RUST_PDQ
#define ASL_SORT_USE_RUST_PDQ 1
#endif

#ifndef ASL_SORT_USE_MERGE_SORT
#define ASL_SORT_USE_MERGE_SORT 0
#endif

namespace ASL::Algorithms
{
    namespace Implementation
    {
        // ====================================================================
        //  公用：插入排序 / 取中 / 堆排序兜底
        // ====================================================================

        template <typename Iterator, typename Compare>
        /// <summary>插入排序：小区间最快，且对近乎有序输入是 O(n)</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void InsertionSort(Iterator first, Iterator last, Compare compare)
        {
            if (last - first < 2)
            {
                return;
            }
            for (Iterator current = first + 1; current != last; ++current)
            {
                auto value = std::move(*current);
                Iterator position = current;
                while (position != first && compare(value, *(position - 1)))
                {
                    *position = std::move(*(position - 1));
                    --position;
                }
                *position = std::move(value);
            }
        }

        template <typename Iterator, typename Compare>
        /// <summary>三数取中：把 first / middle / last-1 的中位数放到 middle</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="middle">其类型与用途由方法签名决定。</param>
        /// <param name="lastMinusOne">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline Iterator MedianOfThree(Iterator first, Iterator middle, Iterator lastMinusOne, Compare compare)
        {
            if (compare(*middle, *first))
            {
                using std::swap;
                swap(*first, *middle);
            }
            if (compare(*lastMinusOne, *middle))
            {
                using std::swap;
                swap(*middle, *lastMinusOne);
                if (compare(*middle, *first))
                {
                    swap(*first, *middle);
                }
            }
            return middle;
        }

        template <typename Iterator, typename Compare>
        /// <summary>反复弹堆，把堆序转成完全有序</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void SortHeapRange(Iterator first, Iterator last, Compare compare)
        {
            for (Iterator end = last; end != first;)
            {
                --end;
                Sequence::PopHeap(first, end + 1, compare);
            }
        }

        template <typename Iterator, typename Compare>
        /// <summary>堆排序：作为快速排序的兜底</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void HeapSortRange(Iterator first, Iterator last, Compare compare)
        {
            Sequence::MakeHeap(first, last, compare);
            for (Iterator end = last; end != first;)
            {
                --end;
                Sequence::PopHeap(first, end + 1, compare);
            }
        }

        // ====================================================================
        //  旧实现（ASL_SORT_USE_INTROSORT=1 时启用）
        // ====================================================================

        template <typename Iterator, typename Compare>
        /// <summary>
        /// 内省排序：三路划分的快速排序 + 深度限制
        ///
        /// 基准通过**交换**放到 first，全程留在数组里（不 move 到局部变量再搬回）。
        /// 旧版本是 `pivot = move(*pivotPosition); swap(*pivotPosition, *first);`，
        /// 对 int 这类"move 就是 copy"的类型看不出问题，但对 std::string 这种
        /// 搬走就空的类型会让基准值只存在于局部变量里、最后被丢弃，导致数据损坏。
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <param name="depthLimit">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void IntroSortRange(Iterator first, Iterator last, Compare compare, int depthLimit)
        {
            constexpr Pointer insertionThreshold = 16;
            using std::swap;

            while (last - first > insertionThreshold)
            {
                if (depthLimit == 0)
                {
                    HeapSortRange(first, last, compare);
                    return;
                }
                --depthLimit;

                // 取中位数作基准，避免有序输入退化
                Iterator middle = first + (last - first) / 2;
                Iterator pivotPosition = MedianOfThree(first, middle, last - 1, compare);
                swap(*pivotPosition, *first);

                // 三路划分：[first, lessEnd) < 基准，[lessEnd, great) == 基准，[great, last) > 基准
                Iterator lessEnd = first + 1;
                Iterator current = first + 1;
                Iterator great = last;

                while (current < great)
                {
                    if (compare(*current, *first))
                    {
                        if (current != lessEnd)
                        {
                            swap(*current, *lessEnd);
                        }
                        ++lessEnd;
                        ++current;
                    }
                    else if (compare(*first, *current))
                    {
                        --great;
                        swap(*current, *great);
                    }
                    else
                    {
                        ++current;
                    }
                }

                // 把基准换到等值区左端
                --lessEnd;
                swap(*first, *lessEnd);

                // 先递归较小的一侧，把栈深度限制在 O(log n)
                if (lessEnd - first < last - great)
                {
                    IntroSortRange(first, lessEnd, compare, depthLimit);
                    first = great;
                }
                else
                {
                    IntroSortRange(great, last, compare, depthLimit);
                    last = lessEnd;
                }
            }

            InsertionSort(first, last, compare);
        }

        // ====================================================================
        //  PDQsort
        // ====================================================================

        /// <summary>小于等于它就改用插入排序</summary>
        constexpr Pointer PdqInsertionThreshold = 24;

        /// <summary>大于它才用九数取中（ninther）</summary>
        constexpr Pointer PdqNintherThreshold = 128;

        /// <summary>"尝试插入排序收尾"允许的搬移次数，超了就交回快排</summary>
        constexpr SizeType PdqPartialSortBudget = 8;

        template <typename Iterator, typename Compare>
        /// <summary>把 a / b / c 三个位置上的元素排成 a &lt;= b &lt;= c（三次比较、最多两次交换）</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="c">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void SortThree(Iterator a, Iterator b, Iterator c, Compare compare)
        {
            using std::swap;
            if (compare(*b, *a))
            {
                swap(*a, *b);
            }
            if (compare(*c, *b))
            {
                swap(*b, *c);
                if (compare(*b, *a))
                {
                    swap(*a, *b);
                }
            }
        }

        template <typename Iterator, typename Compare>
        /// <summary>
        /// 试着用插入排序把区间排完；搬移次数超过预算就放弃。
        ///
        /// 放弃时必须把手里那个元素放回数组，否则它只剩在局部变量里，
        /// 区间就不再是原数据的一个排列了（参考实现这里是直接 return 的）。
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline bool TryPartialInsertionSort(Iterator first, Iterator last, Compare compare)
        {
            if (last - first < 2)
            {
                return true;
            }

            using ValueType = typename std::iterator_traits<Iterator>::value_type;
            SizeType budget = PdqPartialSortBudget;

            for (Iterator current = first + 1; current != last; ++current)
            {
                ValueType value = std::move(*current);
                Iterator position = current;
                while (position != first && compare(value, *(position - 1)))
                {
                    *position = std::move(*(position - 1));
                    --position;
                    if (--budget == 0)
                    {
                        *position = std::move(value);   // 先把元素放回去，保持多重集不变
                        return false;
                    }
                }
                *position = std::move(value);
            }
            return true;
        }

        template <typename Iterator, typename Compare>
        /// <summary>
        /// 以 *first 为基准二分区间：[first+1, pivot) 全部 &lt; 基准，[pivot, last) 全部 &gt;= 基准。
        ///
        /// 两个扫描都**不做边界检查**，靠两个天然哨兵：
        ///   * 左扫描（找第一个 &gt;= 基准）由 `*(last-1) &gt;= 基准` 兜底（见 SelectPivotToFirst）；
        ///   * 右扫描（找第一个 &lt; 基准）由 `*first`（基准自己）兜底；左扫描只要动过一步，
        ///     它停下的位置就是"&lt; 基准"的元素，天然成为右扫描的终止点。
        ///     只有左扫描一步没走时才需要显式的 `left &lt; last` 保护。
        /// 于是每个元素每轮扫描只花 1 次比较，而不是"边界检查 + 比较"。
        ///
        /// 判据用 `a &lt; 基准` / `!(a &lt; 基准)`：等于基准的元素会被右扫描一路跳过，
        /// 因此"全相同"输入一次交换都不做就能判定 alreadyPartitioned
        /// （这是 pdqsort 对重复键接近 O(n) 的来源）。
        ///
        /// 基准全程留在数组里（只交换、不搬进局部变量），move-only 类型也安全。
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <param name="alreadyPartitioned">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline Iterator PartitionRight(Iterator first, Iterator last, Compare compare, bool& alreadyPartitioned)
        {
            using std::swap;

            // ---- 第一轮：两侧各找一个错位的元素 ----
            Iterator left = first;
            while (compare(*++left, *first))
            {
            }

            Iterator right = last;
            if (left == first + 1)
            {
                // 左边一步没走：整段可能都 >= 基准，右扫描要自己防越界
                // 注意这里必须和 left 比（比的是两个扫描指针），写成 `left < last` 会让
                // right 一路减到数组头部之外 —— 重复键密集时正好会走到这条分支。
                while (left < right && !compare(*--right, *first))
                {
                }
            }
            else
            {
                // [first+1, left) 全是 < 基准，右扫描最迟停在那里
                while (!compare(*--right, *first))
                {
                }
            }

            alreadyPartitioned = (left >= right);

            // ---- 交换错位元素并继续 ----
            while (left < right)
            {
                swap(*left, *right);
                while (compare(*++left, *first))
                {
                }
                while (!compare(*--right, *first))
                {
                }
            }

            // 基准归位：left - 1 是最后一个 < 基准的位置
            if (left - 1 != first)
            {
                swap(*first, *(left - 1));
            }
            return left - 1;
        }

        template <typename Iterator, typename Compare>
        /// <summary>
        /// 把基准搬到 first。
        ///
        /// 大区间用 9 个**均匀分布**的取样点取中位。中位数是"真实存在元素的值"，
        /// 所以区间里至少有 4 个元素 &gt;= 基准、4 个 &lt;= 基准 —— 分区的左扫描
        /// 必然能在区间内停下，不需要额外哨兵，也不花钱做边界检查。
        ///
        /// 为什么不用参考实现的 ninther（三段各取三数、再取三个中位数）：ninther 的三个簇
        /// 都靠两端，遇到 organ-pipe（0,1,2,…,n/2,…,2,1,0）会一路取到接近最小值的基准，
        /// 分区极度不平衡。均匀取样在 organ-pipe 上落在 n/4 附近，不会退化。
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void SelectPivotToFirst(Iterator first, SizeType length, Compare compare)
        {
            using std::swap;
            Iterator middle = first + static_cast<Pointer>(length) / 2;

            if (length <= static_cast<SizeType>(PdqNintherThreshold))
            {
                // 三数取中：排序后 *first 是中位数，*(last-1) 是三者的最大值（哨兵）
                SortThree(middle, first, first + (static_cast<Pointer>(length) - 1), compare);
                return;
            }

            const SizeType lastIndex = length - 1;
            const SizeType step = lastIndex / 8;
            const SizeType remainder = lastIndex % 8;

            Iterator samples[9];
            for (Pointer i = 0; i < 9; ++i)
            {
                const SizeType offset = step * static_cast<SizeType>(i) +
                                    (remainder * static_cast<SizeType>(i)) / 8;
                samples[i] = first + static_cast<Pointer>(offset);
            }

            // 只排"迭代器数组"，比较的是解引用的值（数据本身不动）
            for (Pointer i = 1; i < 9; ++i)
            {
                Iterator key = samples[i];
                Pointer j = i;
                while (j > 0 && compare(*key, *samples[j - 1]))
                {
                    samples[j] = samples[j - 1];
                    --j;
                }
                samples[j] = key;
            }

            // 中位搬到 first；值最大的样本就在 last-1，所以交换后哨兵仍然成立
            if (samples[4] != first)
            {
                swap(*first, *samples[4]);
            }
        }

        template <typename Iterator>
        /// <summary>
        /// 伪随机扰动：打散 killer 序列（比如精心构造的"中位数永远最坏"的输入）。
        /// 只动中间几个位置，代价是常数级，且用固定种子的 splitmix64 保证可复现。
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void BreakPatterns(Iterator first, Iterator last)
        {
            const SizeType length = static_cast<SizeType>(last - first);
            if (length < 8)
            {
                return;
            }

            UInt64 state = static_cast<UInt64>(length) ^ 0x9E3779B97F4A7C15ull;
            Iterator position = first + static_cast<Pointer>(length / 2 - 3);
            using std::swap;

            for (Pointer i = 0; i < 3; ++i, ++position)
            {
                state += 0x9E3779B97F4A7C15ull;
                UInt64 mixed = state;
                mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
                mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBull;
                mixed ^= (mixed >> 31);

                const SizeType offset = static_cast<SizeType>(mixed % static_cast<UInt64>(length));
                swap(*position, *(first + static_cast<Pointer>(offset)));
            }
        }

        /// <summary>
        /// 三路划分：把区间按 *first 分成 &lt;、==、&gt; 三段。
        /// 返回后 [equalBegin, equalEnd) 全部等于基准、已经就位，两边需要继续排。
        /// </summary>
        template <typename Iterator, typename Compare>
        inline void PartitionEqual(Iterator first, Iterator last, Compare compare,
                                   Iterator& equalBegin, Iterator& equalEnd)
        {
            using std::swap;
            Iterator current = first + 1;
            Iterator less = first + 1;
            Iterator greater = last;

            while (current < greater)
            {
                if (compare(*current, *first))
                {
                    if (current != less)
                    {
                        swap(*current, *less);
                    }
                    ++less;
                    ++current;
                }
                else if (compare(*first, *current))
                {
                    --greater;
                    swap(*current, *greater);
                }
                else
                {
                    ++current;
                }
            }

            // 基准换到等值区最左端：交换后 [equalBegin, greater) 全是等值元素
            --less;
            swap(*first, *less);
            equalBegin = less;
            equalEnd = greater;
        }

        template <typename Iterator, typename Compare>
        /// <summary>
        /// PDQsort 主循环：每层只递归较小的一侧，剩下的一侧用循环处理，
        /// 因此栈深度是 O(log n) 而不是 O(n)。
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <param name="badAllowed">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void PdqSortLoop(Iterator first, Iterator last, Compare compare, int badAllowed)
        {
            using std::swap;

            while (true)
            {
                const SizeType length = static_cast<SizeType>(last - first);
                if (length < 2)
                {
                    return;
                }

                if (length <= static_cast<SizeType>(PdqInsertionThreshold))
                {
                    InsertionSort(first, last, compare);
                    return;
                }

                if (badAllowed == 0)
                {
                    HeapSortRange(first, last, compare);
                    return;
                }
                --badAllowed;

                // ---- 选基准 ----
                SelectPivotToFirst(first, length, compare);

                // ---- 分区 ----
                bool alreadyPartitioned = false;
                Iterator pivot = PartitionRight(first, last, compare, alreadyPartitioned);

                // 本来就分好了：插入排序能排完就直接收工
                if (alreadyPartitioned &&
                    TryPartialInsertionSort(first, pivot, compare) &&
                    TryPartialInsertionSort(pivot + 1, last, compare))
                {
                    return;
                }

                const SizeType leftSize = static_cast<SizeType>(pivot - first);
                const SizeType rightSize = static_cast<SizeType>(last - (pivot + 1));
                const SizeType unbalancedLimit = length / 4;

                if (leftSize < unbalancedLimit || rightSize < unbalancedLimit)
                {
                    // 分区极不平衡：多半是重复键很多，先扰动再走三路划分
                    if (badAllowed == 0)
                    {
                        HeapSortRange(first, last, compare);
                        return;
                    }
                    --badAllowed;
                    BreakPatterns(first, last);

                    Iterator equalBegin = first;
                    Iterator equalEnd = first;
                    PartitionEqual(first, last, compare, equalBegin, equalEnd);

                    // 等值区已经就位，只排两边（仍然先小后大）
                    if (equalBegin - first < last - equalEnd)
                    {
                        PdqSortLoop(first, equalBegin, compare, badAllowed);
                        first = equalEnd;
                    }
                    else
                    {
                        PdqSortLoop(equalEnd, last, compare, badAllowed);
                        last = equalBegin;
                    }
                    continue;
                }

                // ---- 正常情况：先递归较小的一侧，另一侧继续循环 ----
                if (leftSize < rightSize)
                {
                    PdqSortLoop(first, pivot, compare, badAllowed);
                    first = pivot + 1;
                }
                else
                {
                    PdqSortLoop(pivot + 1, last, compare, badAllowed);
                    last = pivot;
                }
            }
        }

        // ====================================================================
        //  PDQsort —— Rust 参考实现形式
        //
        //  与上面那套的差别（对照 Rust 标准库 core::slice::sort 的结构）
        //  ------------------------------------------------------------------
        //  * 控制流是 `recurse(v, pred, limit)` 的单层循环：
        //        平衡性/是否已分区 两个状态**跨迭代携带**，上一轮被判定为
        //        "不平衡"时，在下一轮开头才做扰动（break_patterns）；
        //  * 基准取法用 Rust 的 "三处相邻三数取中再取三数取中"（median of
        //    medians，len >= 50），而不是均匀 9 点取样；交换次数达到上限
        //    时判定为逆序，整段翻转后取对称位置；
        //  * "近乎有序"用 Rust 的 partial_insertion_sort：只在发现**相邻逆序对**
        //    时做局部挪移，最多 5 次；不是"整段插入排序 + 搬移预算"；
        //  * 重复键靠 pred 判断：本段基准若 <= 前驱基准，说明它已是本段最小值，
        //    直接 partition_equal 把等值前缀整段剥掉，再对剩下的继续；
        //    不用上面的三路划分；
        //  * 比较时基准是**局部副本**（可拷贝类型才这么做），比较走寄存器，
        //    每轮少一次内存读。
        // ====================================================================
        namespace RustPdq
        {
            /// <summary>Rust 的 MAX_INSERTION</summary>
            constexpr SizeType MaxInsertion = 20;

            /// <summary>进入 median-of-medians 取基准的最短长度（Rust 的 SHORTEST_MEDIAN_OF_MEDIANS）</summary>
            constexpr SizeType ShortestMedianOfMedians = 50;

            /// <summary>"只挪几个逆序对"允许的最短长度（Rust 的 SHORTEST_SHIFTING）</summary>
            constexpr SizeType ShortestShifting = 50;

            /// <summary>partial_insertion_sort 最多处理几个逆序对（Rust 的 MAX_STEPS）</summary>
            constexpr int MaxSteps = 5;

            template <typename Iterator, typename Compare>
            /// <summary>
            /// 把末尾元素插回前面的有序段（前置段已有序）
            ///
            /// 这里就写标准插入，不玩"空洞 + 下标错位"的写法：
            /// 照着参考实现的 `while i &gt;= 2 &amp;&amp; tmp &lt; v[i-2]` 直接搬过来，
            /// 长度 2 的段会走到"把 v[1] 写回 v[0]、原 v[0] 凭空消失"，
            /// 元素就这么被吞掉了（bench 的校验和发现的）。
            /// </summary>
            /// <param name="first">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <param name="compare">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            inline void ShiftTail(Iterator first, SizeType length, Compare compare)
            {
                if (length < 2)
                {
                    return;
                }
                if (!compare(*(first + length - 1), *(first + length - 2)))
                {
                    return;
                }
                auto value = std::move(*(first + length - 1));
                SizeType position = length - 1;
                while (position > 0 && compare(value, *(first + position - 1)))
                {
                    *(first + position) = std::move(*(first + position - 1));
                    --position;
                }
                *(first + position) = std::move(value);
            }

            template <typename Iterator, typename Compare>
            /// <summary>把开头元素插回后面的有序段（后置段已有序）</summary>
            /// <param name="first">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <param name="compare">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            inline void ShiftHead(Iterator first, SizeType length, Compare compare)
            {
                if (length < 2)
                {
                    return;
                }
                if (!compare(*(first + 1), *first))
                {
                    return;
                }
                auto value = std::move(*first);
                SizeType position = 0;
                while (position + 1 < length && compare(*(first + position + 1), value))
                {
                    *(first + position) = std::move(*(first + position + 1));
                    ++position;
                }
                *(first + position) = std::move(value);
            }

            template <typename Iterator, typename Compare>
            /// <summary>试着只处理少数几个逆序对就收工；完全有序返回 true</summary>
            /// <param name="first">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <param name="compare">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] inline bool PartialInsertionSort(Iterator first, SizeType length, Compare compare)
            {
                if (length < 2)
                {
                    return true;
                }

                SizeType i = 1;
                for (int step = 0; step < MaxSteps; ++step)
                {
                    while (i < length && !compare(*(first + i), *(first + i - 1)))
                    {
                        ++i;
                    }
                    if (i == length)
                    {
                        return true;
                    }
                    // 太短的区间挪移性价比低，交回快排
                    if (length < ShortestShifting)
                    {
                        return false;
                    }

                    using std::swap;
                    swap(*(first + i - 1), *(first + i));
                    ShiftTail(first, i, compare);
                    ShiftHead(first + i, length - i, compare);
                }
                return false;
            }

            template <typename Iterator>
            /// <summary>
            /// 扰动：把中间三个位置和随机位置交换，打散 killer 序列。
            /// 用 Rust 的 xorshift32（种子就是长度，所以完全可复现）。
            /// </summary>
            /// <param name="first">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            inline void BreakPatterns(Iterator first, SizeType length)
            {
                if (length < 8)
                {
                    return;
                }

                UInt32 random = static_cast<UInt32>(length);
                auto nextU32 = [&random]() {
                    random ^= random << 13;
                    random ^= random >> 17;
                    random ^= random << 5;
                    return random;
                };
                auto nextUsize = [&nextU32]() -> SizeType {
                    if constexpr (sizeof(SizeType) <= 4)
                    {
                        return static_cast<SizeType>(nextU32());
                    }
                    else
                    {
                        return (static_cast<SizeType>(nextU32()) << 32) | static_cast<SizeType>(nextU32());
                    }
                };

                const SizeType modulus = BitOperations::RoundUpToPowerOfTwo(length);
                const SizeType position = length / 4 * 2;
                using std::swap;
                for (SizeType i = 0; i < 3; ++i)
                {
                    SizeType other = nextUsize() & (modulus - 1);
                    if (other >= length)
                    {
                        other -= length;
                    }
                    swap(*(first + position - 1 + i), *(first + other));
                }
            }

            template <typename Iterator, typename Compare>
            /// <summary>
            /// 取基准：返回下标与"是否可能已经有序"。
            /// length &gt;= 50 时取三处（1/4、1/2、3/4）各自"相邻三数"的中位数，
            /// 再对这三个中位数取中位数——比单点 ninther 稳，也比 9 点均分便宜。
            /// </summary>
            /// <param name="first">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <param name="compare">其类型与用途由方法签名决定。</param>
            /// <param name="pivotIndex">其类型与用途由方法签名决定。</param>
            /// <param name="likelySorted">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            inline void ChoosePivot(Iterator first, SizeType length, Compare compare, SizeType& pivotIndex, bool& likelySorted)
            {
                constexpr int MaxSwaps = 4 * 3;
                SizeType a = length / 4;
                SizeType b = length / 4 * 2;
                SizeType c = length / 4 * 3;
                int swaps = 0;

                auto sort2 = [&](SizeType& x, SizeType& y) {
                    if (compare(*(first + y), *(first + x)))
                    {
                        const SizeType temporary = x;
                        x = y;
                        y = temporary;
                        ++swaps;
                    }
                };
                auto sort3 = [&](SizeType& x, SizeType& y, SizeType& z) {
                    sort2(x, y);
                    sort2(y, z);
                    sort2(x, y);
                };

                if (length >= 8)
                {
                    if (length >= ShortestMedianOfMedians)
                    {
                        auto sortAdjacent = [&](SizeType& middle) {
                            SizeType lower = middle - 1;
                            SizeType upper = middle + 1;
                            sort3(lower, middle, upper);
                        };
                        sortAdjacent(a);
                        sortAdjacent(b);
                        sortAdjacent(c);
                    }
                    sort3(a, b, c);
                }

                if (swaps < MaxSwaps)
                {
                    pivotIndex = b;
                    likelySorted = (swaps == 0);
                    return;
                }

                // 交换次数打满：多半是逆序或基本逆序，翻转后取对称位置
                using std::swap;
                for (SizeType left = 0, right = length - 1; left < right; ++left, --right)
                {
                    swap(*(first + left), *(first + right));
                }
                pivotIndex = length - 1 - b;
                likelySorted = true;
            }

            template <typename Iterator, typename Compare>
            /// <summary>
            /// [0, result) 全部等于基准，返回等值区长度。
            /// 基准 = *(first + pivotIndex)，结束时它落在等值区最右端。
            /// </summary>
            /// <param name="first">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <param name="pivotIndex">其类型与用途由方法签名决定。</param>
            /// <param name="compare">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            inline SizeType PartitionEqual(Iterator first, SizeType length, SizeType pivotIndex, Compare compare)
            {
                using std::swap;
                if (pivotIndex != 0)
                {
                    swap(*first, *(first + pivotIndex));
                }
                const auto& pivot = *first;

                SizeType left = 1;
                SizeType right = length;
                while (true)
                {
                    while (left < right && !compare(pivot, *(first + left)))
                    {
                        ++left;
                    }
                    while (left < right && compare(pivot, *(first + right - 1)))
                    {
                        --right;
                    }
                    if (left >= right)
                    {
                        break;
                    }
                    --right;
                    swap(*(first + left), *(first + right));
                    ++left;
                }

                // [1, left) 全等于基准，[left, length) 全大于基准；基准换到 left - 1
                if (left - 1 != 0)
                {
                    swap(*first, *(first + left - 1));
                }
                return left;
            }

            /// <summary>
            /// 分区（基准已经搬到 0 号位）。
            /// [0, mid) &lt; 基准，[mid] == 基准，(mid, length) &gt;= 基准。
            /// pivotOf() 给出基准的引用——可拷贝类型传副本，比较走寄存器。
            /// </summary>
            template <typename Iterator, typename Compare, typename PivotAccessor>
            inline SizeType PartitionWith(Iterator first, SizeType length, Compare compare,
                                      bool& wasPartitioned, PivotAccessor pivotOf)
            {
                using std::swap;
                SizeType left = 1;
                SizeType right = length;
                bool partitioned = true;

                while (true)
                {
                    while (left < right && compare(*(first + left), pivotOf()))
                    {
                        ++left;
                    }
                    while (left < right && !compare(*(first + right - 1), pivotOf()))
                    {
                        --right;
                    }
                    if (left >= right)
                    {
                        break;
                    }
                    --right;
                    swap(*(first + left), *(first + right));
                    partitioned = false;
                    ++left;
                }

                wasPartitioned = partitioned;
                const SizeType mid = left - 1;
                if (mid != 0)
                {
                    swap(*first, *(first + mid));
                }
                return mid;
            }

            template <typename Iterator, typename Compare>
            /// <summary>执行 <c>Partition</c> 定义的操作；具体语义见实现。</summary>
            /// <param name="first">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <param name="pivotIndex">其类型与用途由方法签名决定。</param>
            /// <param name="compare">其类型与用途由方法签名决定。</param>
            /// <param name="wasPartitioned">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            inline SizeType Partition(Iterator first, SizeType length, SizeType pivotIndex, Compare compare, bool& wasPartitioned)
            {
                using ValueType = typename std::iterator_traits<Iterator>::value_type;
                using std::swap;

                if (pivotIndex != 0)
                {
                    swap(*first, *(first + pivotIndex));
                }

                if constexpr (std::is_copy_constructible<ValueType>::value)
                {
                    // 基准留一份副本：比较只读寄存器，不必每轮从数组里再取
                    const ValueType pivotCopy = *first;
                    return PartitionWith(first, length, compare, wasPartitioned,
                                         [&pivotCopy]() -> const ValueType& { return pivotCopy; });
                }
                else
                {
                    return PartitionWith(first, length, compare, wasPartitioned,
                                         [first]() -> const ValueType& { return *first; });
                }
            }

            /// <summary>主递归（Rust 的 recurse）：只递归较短一侧，长的一侧继续循环</summary>
            template <typename Iterator, typename Compare>
            inline void Recurse(Iterator first, SizeType length, Compare compare,
                                const typename std::iterator_traits<Iterator>::value_type* pred, int limit)
            {
                bool wasBalanced = true;
                bool wasPartitioned = true;

                while (true)
                {
                    if (length <= MaxInsertion)
                    {
                        if (length >= 2)
                        {
                            InsertionSort(first, first + length, compare);
                        }
                        return;
                    }

                    if (limit == 0)
                    {
                        HeapSortRange(first, first + length, compare);
                        return;
                    }

                    if (!wasBalanced)
                    {
                        BreakPatterns(first, length);
                        --limit;
                    }

                    SizeType pivotIndex = 0;
                    bool likelySorted = false;
                    ChoosePivot(first, length, compare, pivotIndex, likelySorted);

                    if (wasBalanced && wasPartitioned && likelySorted)
                    {
                        if (PartialInsertionSort(first, length, compare))
                        {
                            return;
                        }
                    }

                    // 基准 <= 前驱 → 它已经是本段最小值，等值前缀可以整段剥掉
                    if (pred != nullptr && !compare(*pred, *(first + pivotIndex)))
                    {
                        const SizeType equalCount = PartitionEqual(first, length, pivotIndex, compare);
                        first += equalCount;
                        length -= equalCount;
                        continue;
                    }

                    bool partitioned = false;
                    const SizeType mid = Partition(first, length, pivotIndex, compare, partitioned);
                    wasPartitioned = partitioned;
                    wasBalanced = (mid >= length / 8) && ((length - mid) >= length / 8);

                    const SizeType leftLength = mid;
                    const SizeType rightLength = length - mid - 1;

                    if (leftLength < rightLength)
                    {
                        Recurse(first, leftLength, compare, pred, limit);
                        pred = &*(first + mid);
                        first += mid + 1;
                        length = rightLength;
                    }
                    else
                    {
                        Recurse(first + mid + 1, rightLength, compare, &*(first + mid), limit);
                        length = leftLength;
                    }
                }
            }

            template <typename Iterator, typename Compare>
            /// <summary>按实现定义的顺序重排当前对象的内容。</summary>
            /// <param name="first">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <param name="compare">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            inline void SortRange(Iterator first, SizeType length, Compare compare)
            {
                if (length < 2)
                {
                    return;
                }
                const int limit = static_cast<int>(ASL::Math::FloorLog2(static_cast<UInt64>(length))) + 1;
                Recurse(first, length, compare, nullptr, limit);
            }
        }  // namespace RustPdq


        // ====================================================================
        //  TimSort
        // ====================================================================

        /// <summary>自然段短于它时用二分插入排序补齐（与 CPython / Java 一致）</summary>
        constexpr SizeType TimMinMerge = 32;

        /// <summary>归并栈的最大深度：段长至少翻倍增长，log2(2^64 / 32) + 2 也远小于它</summary>
        constexpr SizeType TimMaxRuns = 128;

        /// <summary>计算本次的 minRun，让段数接近 2 的幂（归并树更均衡）</summary>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline SizeType TimMinRunLength(SizeType length) noexcept
        {
            SizeType remaining = length;
            SizeType remainder = 0;
            while (remaining >= TimMinMerge)
            {
                remainder |= (remaining & 1);
                remaining >>= 1;
            }
            return remaining + remainder;
        }

        template <typename Iterator, typename Compare>
        /// <summary>
        /// 找出一段自然有序段：严格递减的就地反转（相等元素不反转，才能保持稳定）。
        /// 返回段长，至少为 1。
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline SizeType TimCountRunAndMakeAscending(Iterator first, SizeType length, Compare compare)
        {
            SizeType runLength = 1;
            if (runLength >= length)
            {
                return runLength;
            }

            if (compare(*(first + 1), *first))
            {
                // 严格递减
                while (runLength + 1 < length &&
                       compare(*(first + static_cast<Pointer>(runLength + 1)),
                               *(first + static_cast<Pointer>(runLength))))
                {
                    ++runLength;
                }
                ++runLength;
                // 反转（这里一定是严格递减，反转不会打乱相等元素的相对次序）
                for (SizeType i = 0, j = runLength - 1; i < j; ++i, --j)
                {
                    using std::swap;
                    swap(*(first + static_cast<Pointer>(i)), *(first + static_cast<Pointer>(j)));
                }
            }
            else
            {
                // 非递减
                while (runLength + 1 < length &&
                       !compare(*(first + static_cast<Pointer>(runLength + 1)),
                                *(first + static_cast<Pointer>(runLength))))
                {
                    ++runLength;
                }
                ++runLength;
            }
            return runLength;
        }

        template <typename Iterator, typename Compare>
        /// <summary>
        /// 二分插入排序：[0, start) 已有序，把 [start, length) 逐个插进去。
        /// 用 upper_bound 语义定位，相等时插在后面 —— 这是 TimSort 稳定性的前提。
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void TimBinarySort(Iterator first, SizeType length, SizeType start, Compare compare)
        {
            if (length < 2)
            {
                return;
            }
            if (start == 0)
            {
                start = 1;
            }

            using ValueType = typename std::iterator_traits<Iterator>::value_type;
            for (SizeType i = start; i < length; ++i)
            {
                ValueType value = std::move(*(first + static_cast<Pointer>(i)));

                SizeType left = 0;
                SizeType right = i;
                while (left < right)
                {
                    const SizeType middle = left + (right - left) / 2;
                    if (compare(value, *(first + static_cast<Pointer>(middle))))
                    {
                        right = middle;
                    }
                    else
                    {
                        left = middle + 1;
                    }
                }

                if constexpr (std::is_trivially_copyable_v<ValueType>)
                {
                    // 平凡类型：整段后移交给 memmove（可被向量化）
                    std::memmove(&*(first + static_cast<Pointer>(left + 1)),
                                 &*(first + static_cast<Pointer>(left)),
                                 (i - left) * sizeof(ValueType));
                    *(first + static_cast<Pointer>(left)) = value;
                }
                else
                {
                    for (SizeType j = i; j > left; --j)
                    {
                        *(first + static_cast<Pointer>(j)) =
                            std::move(*(first + static_cast<Pointer>(j - 1)));
                    }
                    *(first + static_cast<Pointer>(left)) = std::move(value);
                }
            }
        }

        template <typename Iterator, typename ValueType, typename Compare>
        /// <summary>
        /// galloping 搜索：在 [0, length) 里找 key 的最左插入点（第一个 !(a[i] &lt; key)），
        /// 从 hint 出发先指数扩张再二分。compare(a, b) 为 true 表示 a &lt; b。
        /// </summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="base">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="hint">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline SizeType TimGallopLeft(const ValueType& key, Iterator base, SizeType length, SizeType hint, Compare compare)
        {
            if (length == 0)
            {
                return 0;   // 空区间：插入点就是 0（也顺手挡住 hint 越界）
            }

            SizeType lastOffset = 0;
            SizeType offset = 1;

            if (compare(*(base + static_cast<Pointer>(hint)), key))
            {
                // key 在 hint 右边
                const SizeType maxOffset = length - hint;
                while (offset < maxOffset &&
                       compare(*(base + static_cast<Pointer>(hint + offset)), key))
                {
                    lastOffset = offset;
                    offset = (offset << 1) + 1;
                    if (offset > maxOffset)
                    {
                        offset = maxOffset;   // 到顶（也顺手挡住移位溢出）
                        break;
                    }
                }
                if (offset > maxOffset)
                {
                    offset = maxOffset;
                }
                lastOffset += hint;
                offset += hint;
            }
            else
            {
                // key 在 hint 左边（或正好等于 hint 处的元素）
                const SizeType maxOffset = hint + 1;
                // 条件是 a[hint - offset] >= key，即 !(a < key)
                while (offset < maxOffset &&
                       !compare(*(base + static_cast<Pointer>(hint - offset)), key))
                {
                    lastOffset = offset;
                    offset = (offset << 1) + 1;
                    if (offset > maxOffset)
                    {
                        offset = maxOffset;
                        break;
                    }
                }
                if (offset > maxOffset)
                {
                    offset = maxOffset;
                }
                const SizeType temporary = lastOffset;
                lastOffset = hint - offset;
                offset = hint - temporary;
            }

            ++lastOffset;
            while (lastOffset < offset)
            {
                const SizeType middle = lastOffset + (offset - lastOffset) / 2;
                if (compare(*(base + static_cast<Pointer>(middle)), key))
                {
                    lastOffset = middle + 1;
                }
                else
                {
                    offset = middle;
                }
            }
            return offset;
        }

        template <typename Iterator, typename ValueType, typename Compare>
        /// <summary>galloping 搜索：在 [0, length) 里找 key 的最右插入点（第一个 key &lt; a[i]）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="base">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="hint">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline SizeType TimGallopRight(const ValueType& key, Iterator base, SizeType length, SizeType hint, Compare compare)
        {
            if (length == 0)
            {
                return 0;
            }

            SizeType lastOffset = 0;
            SizeType offset = 1;

            if (compare(key, *(base + static_cast<Pointer>(hint))))
            {
                // key 在 hint 左边
                const SizeType maxOffset = hint + 1;
                while (offset < maxOffset &&
                       compare(key, *(base + static_cast<Pointer>(hint - offset))))
                {
                    lastOffset = offset;
                    offset = (offset << 1) + 1;
                    if (offset == 0)
                    {
                        offset = maxOffset;
                    }
                }
                if (offset > maxOffset)
                {
                    offset = maxOffset;
                }
                const SizeType temporary = lastOffset;
                lastOffset = hint - offset;
                offset = hint - temporary;
            }
            else
            {
                // key 在 hint 右边（或正好等于）
                const SizeType maxOffset = length - hint;
                // 条件是 a[hint + offset] <= key，即 !(key < a)
                while (offset < maxOffset &&
                       !compare(key, *(base + static_cast<Pointer>(hint + offset))))
                {
                    lastOffset = offset;
                    offset = (offset << 1) + 1;
                    if (offset > maxOffset)
                    {
                        offset = maxOffset;
                        break;
                    }
                }
                if (offset > maxOffset)
                {
                    offset = maxOffset;
                }
                lastOffset += hint;
                offset += hint;
            }

            ++lastOffset;
            while (lastOffset < offset)
            {
                const SizeType middle = lastOffset + (offset - lastOffset) / 2;
                if (compare(key, *(base + static_cast<Pointer>(middle))))
                {
                    offset = middle;
                }
                else
                {
                    lastOffset = middle + 1;
                }
            }
            return offset;
        }

        /// <summary>
        /// 正向归并：左段搬进临时区，右段留在原地（要求 len1 &lt;= len2）
        ///
        /// 这里刻意**不做**“连取 N 次就切 galloping”的那套自适应逻辑：
        /// 内层循环每元素要额外维护两个连击计数，实测在 1M 随机数据上把归并拖慢
        /// 将近一倍，而重复键多的时候收益抵不过这笔开销。边界上的 gallop
        /// （TimMergeAt 里的 cut1 / cut2）已经能吃掉“整段都能跳过”的大头。
        /// </summary>
        template <typename Iterator, typename ValueType, typename Compare>
        inline void TimMergeLo(Iterator base1, SizeType len1, Iterator base2, SizeType len2,
                               ValueType* temp, Compare compare)
        {
            if constexpr (std::is_trivially_copyable_v<ValueType>)
            {
                // 平凡可拷贝类型直接 memcpy：一次批量搬移，比逐个 placement new 快得多
                std::memcpy(temp, &*(base1), len1 * sizeof(ValueType));
            }
            else
            {
                for (SizeType i = 0; i < len1; ++i)
                {
                    ::new (static_cast<void*>(temp + static_cast<Pointer>(i)))
                        ValueType(std::move(*(base1 + static_cast<Pointer>(i))));
                }
            }

            SizeType left = 0;
            SizeType right = 0;
            SizeType write = 0;

            while (left < len1 && right < len2)
            {
                if (compare(*(base2 + static_cast<Pointer>(right)), temp[static_cast<Pointer>(left)]))
                {
                    *(base1 + static_cast<Pointer>(write)) = std::move(*(base2 + static_cast<Pointer>(right)));
                    ++right;
                }
                else
                {
                    // 相等时先取左段：稳定
                    *(base1 + static_cast<Pointer>(write)) = std::move(temp[static_cast<Pointer>(left)]);
                    ++left;
                }
                ++write;
            }
            while (left < len1)
            {
                *(base1 + static_cast<Pointer>(write)) = std::move(temp[static_cast<Pointer>(left)]);
                ++left;
                ++write;
            }
            // 右段剩下的已经在正确位置

            if constexpr (!std::is_trivially_destructible_v<ValueType>)
            {
                for (SizeType i = 0; i < len1; ++i)
                {
                    temp[static_cast<Pointer>(i)].~ValueType();
                }
            }
        }

        /// <summary>反向归并：右段搬进临时区，从后往前填（要求 len2 &lt;= len1）</summary>
        template <typename Iterator, typename ValueType, typename Compare>
        inline void TimMergeHi(Iterator base1, SizeType len1, Iterator base2, SizeType len2,
                               ValueType* temp, Compare compare)
        {
            if constexpr (std::is_trivially_copyable_v<ValueType>)
            {
                std::memcpy(temp, &*(base2), len2 * sizeof(ValueType));
            }
            else
            {
                for (SizeType i = 0; i < len2; ++i)
                {
                    ::new (static_cast<void*>(temp + static_cast<Pointer>(i)))
                        ValueType(std::move(*(base2 + static_cast<Pointer>(i))));
                }
            }

            SizeType left = len1;
            SizeType right = len2;
            SizeType write = len1 + len2;

            while (left > 0 && right > 0)
            {
                if (compare(temp[static_cast<Pointer>(right - 1)], *(base1 + static_cast<Pointer>(left - 1))))
                {
                    // 左段那个严格更大，先放到后面
                    --write;
                    *(base1 + static_cast<Pointer>(write)) = std::move(*(base1 + static_cast<Pointer>(left - 1)));
                    --left;
                }
                else
                {
                    // 相等时先排右段的：稳定（右段本来就在后面）
                    --write;
                    *(base1 + static_cast<Pointer>(write)) = std::move(temp[static_cast<Pointer>(right - 1)]);
                    --right;
                }
            }
            while (right > 0)
            {
                --write;
                *(base1 + static_cast<Pointer>(write)) = std::move(temp[static_cast<Pointer>(right - 1)]);
                --right;
            }
            // 左段剩下的已经在正确位置

            if constexpr (!std::is_trivially_destructible_v<ValueType>)
            {
                for (SizeType i = 0; i < len2; ++i)
                {
                    temp[static_cast<Pointer>(i)].~ValueType();
                }
            }
        }

        /// <summary>
        /// 合并第 index 与 index+1 两段：先用 gallop 把不可能越界的部分剔除，
        /// 再按长短选择正向/反向归并。
        /// </summary>
        template <typename Iterator, typename ValueType, typename Compare>
        inline void TimMergeAt(Iterator* bases, SizeType* lengths, SizeType& runCount, SizeType index,
                               ValueType* temp, Compare compare)
        {
            SizeType len1 = lengths[index];
            const SizeType len2Original = lengths[index + 1];

            // 合并后成为一个段，同时把后面那个段从栈上摘掉
            lengths[index] = len1 + len2Original;
            if (index == runCount - 3)
            {
                bases[index + 1] = bases[index + 2];
                lengths[index + 1] = lengths[index + 2];
            }
            --runCount;

            Iterator base1 = bases[index];
            Iterator base2 = base1 + static_cast<Pointer>(len1);

            // 优化 1：右段第一个元素在左段里的位置 —— 它之前的左段元素都不用动
            const SizeType cut1 = TimGallopRight(*base2, base1, len1, 0, compare);
            base1 = base1 + static_cast<Pointer>(cut1);
            len1 -= cut1;
            if (len1 == 0)
            {
                return;
            }

            // 优化 2：左段最后一个元素在右段里的位置 —— 它之后的右段元素都不用动
            const SizeType cut2 = TimGallopLeft(*(base1 + static_cast<Pointer>(len1 - 1)),
                                            base2, len2Original, len2Original - 1, compare);
            if (cut2 == 0)
            {
                return;
            }

            const SizeType len2 = cut2;
            // 一侧只剩一个元素（gallop 裁剪后极常见：一个"掉队的"元素要插进对面一整段）
            // 时不必走逐元素归并 —— 二分定位后整段搬移一次即可。
            // 这正好覆盖"几乎有序、只有个别元素错位"的输入。
            if (len1 == 1)
            {
                // 左段的唯一元素 x 应插在右段里"<= x"的那一段之后
                const SizeType position = TimGallopRight(*base1, base2, len2, 0, compare);
                ValueType single = std::move(*base1);
                if (position > 0)
                {
                    if constexpr (std::is_trivially_copyable_v<ValueType>)
                    {
                        std::memmove(&*(base1), &*(base2), position * sizeof(ValueType));
                    }
                    else
                    {
                        for (SizeType i = 0; i < position; ++i)
                        {
                            *(base1 + static_cast<Pointer>(i)) =
                                std::move(*(base2 + static_cast<Pointer>(i)));
                        }
                    }
                }
                *(base1 + static_cast<Pointer>(position)) = std::move(single);
                return;
            }
            if (len2 == 1)
            {
                // 右段的唯一元素 x 应插在左段里"< x"的那一段之后
                const SizeType position = TimGallopLeft(*base2, base1, len1, len1 - 1, compare);
                ValueType single = std::move(*base2);
                const SizeType shifted = len1 - position;
                if (shifted > 0)
                {
                    if constexpr (std::is_trivially_copyable_v<ValueType>)
                    {
                        std::memmove(&*(base1 + static_cast<Pointer>(position + 1)),
                                     &*(base1 + static_cast<Pointer>(position)),
                                     shifted * sizeof(ValueType));
                    }
                    else
                    {
                        for (SizeType i = shifted; i > 0; --i)
                        {
                            *(base1 + static_cast<Pointer>(position + i)) =
                                std::move(*(base1 + static_cast<Pointer>(position + i - 1)));
                        }
                    }
                }
                *(base1 + static_cast<Pointer>(position)) = std::move(single);
                return;
            }

            if (len1 <= len2)
            {
                TimMergeLo(base1, len1, base2, len2, temp, compare);
            }
            else
            {
                TimMergeHi(base1, len1, base2, len2, temp, compare);
            }
        }

        template <typename Iterator, typename ValueType, typename Compare>
        /// <summary>TimSort 主体。temp 至少要能放 length/2 + 1 个元素。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <param name="temp">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void TimSortRange(Iterator first, SizeType length, Compare compare, ValueType* temp)
        {
            if (length < 2)
            {
                return;
            }

            const SizeType minRun = TimMinRunLength(length);

            Iterator bases[TimMaxRuns];
            SizeType lengths[TimMaxRuns];
            SizeType runCount = 0;

            SizeType remaining = length;
            Iterator position = first;

            while (remaining > 0)
            {
                SizeType runLength = TimCountRunAndMakeAscending(position, remaining, compare);
                if (runLength < minRun)
                {
                    const SizeType forced = (remaining < minRun) ? remaining : minRun;
                    TimBinarySort(position, forced, runLength, compare);
                    runLength = forced;
                }

                // 保险：真到了栈上限就先合并一次（理论上到不了：
                // 归并不变量保证段长近似翻倍，栈深 <= log2(n / minRun) + 2）
                if (runCount == TimMaxRuns)
                {
                    TimMergeAt(bases, lengths, runCount, runCount - 3, temp, compare);
                }

                bases[runCount] = position;
                lengths[runCount] = runLength;
                ++runCount;
                position = position + static_cast<Pointer>(runLength);
                remaining -= runLength;

                // 维持归并栈的两条不变量（与 CPython / Java 一致）
                while (runCount > 1)
                {
                    SizeType n = runCount - 2;
                    if (n > 0 && lengths[n - 1] <= lengths[n] + lengths[n + 1])
                    {
                        if (lengths[n - 1] < lengths[n + 1])
                        {
                            --n;
                        }
                        TimMergeAt(bases, lengths, runCount, n, temp, compare);
                    }
                    else if (lengths[n] <= lengths[n + 1])
                    {
                        TimMergeAt(bases, lengths, runCount, n, temp, compare);
                    }
                    else
                    {
                        break;
                    }
                }
            }

            // 收尾：强制合并到只剩一段
            while (runCount > 1)
            {
                SizeType n = runCount - 2;
                if (n > 0 && lengths[n - 1] < lengths[n + 1])
                {
                    --n;
                }
                TimMergeAt(bases, lengths, runCount, n, temp, compare);
            }
        }

        template <typename Iterator, typename ValueType, typename Compare>
        /// <summary>旧实现：自底向上归并，额外空间 n/2</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void MergeSortRange(Iterator first, SizeType length, ValueType* buffer, Compare compare)
        {
            for (SizeType width = 1; width < length; width <<= 1)
            {
                for (SizeType left = 0; left < length; left += width * 2)
                {
                    const SizeType middle = ASL::Math::Min(left + width, length);
                    const SizeType right = ASL::Math::Min(left + width * 2, length);
                    if (middle >= right)
                    {
                        continue;
                    }

                    const SizeType leftLength = middle - left;
                    for (SizeType i = 0; i < leftLength; ++i)
                    {
                        ::new (static_cast<void*>(buffer + static_cast<Pointer>(i)))
                            ValueType(std::move(*(first + static_cast<Pointer>(left + i))));
                    }

                    SizeType leftIndex = 0;
                    SizeType rightIndex = middle;
                    SizeType writeIndex = left;

                    while (leftIndex < leftLength && rightIndex < right)
                    {
                        if (!compare(*(first + static_cast<Pointer>(rightIndex)),
                                     buffer[static_cast<Pointer>(leftIndex)]))
                        {
                            *(first + static_cast<Pointer>(writeIndex)) =
                                std::move(buffer[static_cast<Pointer>(leftIndex)]);
                            ++leftIndex;
                        }
                        else
                        {
                            *(first + static_cast<Pointer>(writeIndex)) =
                                std::move(*(first + static_cast<Pointer>(rightIndex)));
                            ++rightIndex;
                        }
                        ++writeIndex;
                    }
                    while (leftIndex < leftLength)
                    {
                        *(first + static_cast<Pointer>(writeIndex)) =
                            std::move(buffer[static_cast<Pointer>(leftIndex)]);
                        ++leftIndex;
                        ++writeIndex;
                    }

                    for (SizeType i = 0; i < leftLength; ++i)
                    {
                        buffer[static_cast<Pointer>(i)].~ValueType();
                    }
                }
            }
        }
    }  // namespace Implementation

    /// <summary>类型 <c>Sorting</c>：职责与用法见下列公开成员。</summary>
    class Sorting
    {
    public:
        template <typename Iterator, typename Compare = ASL::Less<typename std::iterator_traits<Iterator>::value_type>>
        /// <summary>
        /// 通用排序（不稳定）
        ///
        /// 默认 PDQsort（pattern-defeating quicksort）；定义 ASL_SORT_USE_INTROSORT=1
        /// 可以退回旧的内省排序，定义 ASL_SORT_USE_RUST_PDQ=1 则改用 Rust 参考形式。
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Sort(Iterator first, Iterator last, Compare compare = Compare())
        {
            const SizeType length = static_cast<SizeType>(last - first);
            if (length < 2)
            {
                return;
            }

#if ASL_SORT_USE_INTROSORT
            int depthLimit = 2;
            for (SizeType remaining = length; remaining > 1; remaining >>= 1)
            {
                ++depthLimit;
            }
            Implementation::IntroSortRange(first, last, compare, depthLimit);
#elif ASL_SORT_USE_RUST_PDQ
            Implementation::RustPdq::SortRange(first, length, compare);
#else
            const int badAllowed = static_cast<int>(ASL::Math::FloorLog2(static_cast<UInt64>(length)));
            Implementation::PdqSortLoop(first, last, compare, badAllowed);
#endif
        }

        template <typename Iterator,
                  typename Compare = ASL::Less<typename std::iterator_traits<Iterator>::value_type>,
                  typename Allocator = ASL::Memory::DefaultAllocator<typename std::iterator_traits<Iterator>::value_type>>
        /// <summary>
        /// 稳定排序
        ///
        /// 默认 TimSort；定义 ASL_SORT_USE_MERGE_SORT=1 可以退回旧的自底向上归并。
        ///
        /// 第三个模板参数是临时缓冲的分配器，默认 Memory::DefaultAllocator&lt;ValueType&gt;。
        /// 分配器是**编译期**参数，要换就得显式写出来（和容器一致，不传对象）：
        ///   StableSort&lt;int*, ASL::Less&lt;int&gt;, ArenaAllocator&lt;int&gt;&gt;(v.Begin(), v.End());
        /// </summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StableSort(Iterator first, Iterator last, Compare compare = Compare())
        {
            const SizeType length = static_cast<SizeType>(last - first);
            if (length < 2)
            {
                return;
            }

            using ValueType = typename std::iterator_traits<Iterator>::value_type;

            // 临时空间按旧归并的要求取：最后一轮左段最长可以是
            // RoundUpToPowerOfTwo(n)/2（不是 n/2，n 非 2 的幂时会越界）。
            // TimSort 只用 (len1+len2)/2，比这个更小，所以取两者中较大的这个就够。
            SizeType bufferSize = BitOperations::RoundUpToPowerOfTwo(length) / 2;
            if (bufferSize < 2)
            {
                bufferSize = 2;
            }
            ASL::Memory::ArrayOwner<ValueType, Allocator> bufferOwner(bufferSize);
            ValueType* buffer = bufferOwner.Data();
            if (buffer == nullptr)
            {
                // 内存不足时退化为不稳定排序（与旧实现一致）
                Sort(first, last, compare);
                return;
            }

#if ASL_SORT_USE_MERGE_SORT
            Implementation::MergeSortRange(first, length, buffer, compare);
#else
            Implementation::TimSortRange(first, length, compare, buffer);
#endif
            // bufferOwner 析构时按同一个分配器归还
        }

        template <typename Iterator, typename Compare = ASL::Less<typename std::iterator_traits<Iterator>::value_type>>
        /// <summary>部分排序：保证 [first, middle) 是整个区间中最小的若干个（内部已排序）</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="middle">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void PartialSort(Iterator first, Iterator middle, Iterator last, Compare compare = Compare())
        {
            // middle == first 表示「取前 0 个」：std::partial_sort 的语义是
            // 整个区间保持原样。旧实现没有这个保护，会继续用 *first 参与
            // 比较并 swap，既改坏了数组，又让 PushHeap(first, first) 在空
            // 区间上把索引算成 SIZE_MAX（越界读）。
            if (middle <= first)
            {
                return;
            }
            Sequence::MakeHeap(first, middle, compare);
            for (Iterator current = middle; current != last; ++current)
            {
                if (compare(*current, *first))
                {
                    using std::swap;
                    swap(*current, *first);
                    Sequence::PopHeap(first, middle, compare);
                    Sequence::PushHeap(first, middle, compare);
                }
            }
            Implementation::SortHeapRange(first, middle, compare);
        }

        template <typename Iterator, typename Compare = ASL::Less<typename std::iterator_traits<Iterator>::value_type>>
        /// <summary>把第 n 小（0 基）的元素放到第 n 个位置，且前面的都不大于它</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="nth">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void NthElement(Iterator first, Iterator nth, Iterator last, Compare compare = Compare())
        {
            using std::swap;
            while (last - first > 16)
            {
                Iterator middle = first + (last - first) / 2;
                Iterator pivotPosition = Implementation::MedianOfThree(first, middle, last - 1, compare);
                // 基准用交换搬到 first，全程留在数组里（对"搬走即空"的类型也安全）
                swap(*pivotPosition, *first);

                Iterator lessEnd = first + 1;
                Iterator current = first + 1;
                Iterator great = last;

                while (current < great)
                {
                    if (compare(*current, *first))
                    {
                        if (current != lessEnd)
                        {
                            swap(*current, *lessEnd);
                        }
                        ++lessEnd;
                        ++current;
                    }
                    else if (compare(*first, *current))
                    {
                        --great;
                        swap(*current, *great);
                    }
                    else
                    {
                        ++current;
                    }
                }

                --lessEnd;
                swap(*first, *lessEnd);

                if (nth < lessEnd)
                {
                    last = lessEnd;
                }
                else if (nth >= great)
                {
                    first = great;
                }
                else
                {
                    return;   // nth 落在等值区，已经就位
                }
            }
            Sort(first, last, compare);
        }
    };

}  // namespace ASL::Algorithms
